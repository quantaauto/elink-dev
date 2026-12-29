/* eLink Dev: what is on the CAN bus, on USB (SLCAN) and over Bluetooth. It only listens, until a car is picked. */
#include <stdio.h>
#include <string.h>

#include "ble.h"
#include "can.h"
#include "car.h"
#include "driver/usb_serial_jtag.h"
#include "esp_app_desc.h"
#include "esp_mac.h"
#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "nvs.h"
#include "nvs_flash.h"
#include "sdkconfig.h"
#include "slcan.h"
#include "vbat.h"

#define USB_TX_BYTES 8192
#define USB_WAIT_MS  20
#define FLUSH_MS     50

static bool s_open;   /* the PC asked for frames */
static bool s_stamps; /* with the time */
static uint32_t s_usb_lost;
static car_t s_car;

/* The bitrate and the car are kept without power. */
static uint32_t setting_load(const char *key, uint32_t value)
{
    nvs_handle_t nvs;
    if (nvs_open("dev", NVS_READONLY, &nvs) == ESP_OK) {
        nvs_get_u32(nvs, key, &value); /* unchanged when there is none */
        nvs_close(nvs);
    }
    return value;
}

static void setting_save(const char *key, uint32_t value)
{
    nvs_handle_t nvs;
    if (nvs_open("dev", NVS_READWRITE, &nvs) == ESP_OK) {
        if (nvs_set_u32(nvs, key, value) == ESP_OK) { /* writes only a change */
            nvs_commit(nvs);
        }
        nvs_close(nvs);
    }
}

static esp_err_t nvs_start(void)
{
    const esp_err_t err = nvs_flash_init();
    if (err != ESP_ERR_NVS_NO_FREE_PAGES && err != ESP_ERR_NVS_NEW_VERSION_FOUND) {
        return err;
    }
    ESP_ERROR_CHECK(nvs_flash_erase());
    return nvs_flash_init();
}

static bool usb_write(const char *data, size_t len)
{
    return usb_serial_jtag_write_bytes(data, len, pdMS_TO_TICKS(USB_WAIT_MS)) == (int)len;
}

static void answer(char c)
{
    usb_write(&c, 1);
}

static void info(void)
{
    can_stats_t c;
    can_stats(&c);
    char line[192];
    const int n = snprintf(line, sizeof(line),
                           "# elink-dev %s, %s, %lu bit/s, received %lu, dropped %lu, usb lost %lu, "
                           "bus errors %lu, 12 V: %lu mV\r",
                           esp_app_get_description()->version, car_may_ask(&s_car) ? "asks the car" : "listen only",
                           (unsigned long)c.bitrate, (unsigned long)c.received,
                           (unsigned long)c.dropped, (unsigned long)s_usb_lost, (unsigned long)c.bus_errors,
                           (unsigned long)vbat_read_mv());
    usb_write(line, n < (int)sizeof(line) ? (size_t)n : sizeof(line) - 1);
}

static uint32_t now_ms(void)
{
    return (uint32_t)(esp_timer_get_time() / 1000);
}

static bool pick_car(uint32_t model)
{
    can_stats_t c;
    can_stats(&c);
    if (can_allow_reads(false) != ESP_OK) {
        return false;
    }
    /* a question at the wrong bitrate would disturb the bus */
    if (model != CAR_NONE && c.bitrate != CAR_BITRATE && can_start(CAR_BITRATE) != ESP_OK) {
        return false;
    }
    return car_select(&s_car, model, now_ms());
}

static void car_info(void)
{
    static const char *const STATES[] = {"off", "checking", "asking", "stopped, car not on", "stopped, no answer",
                                         "stopped, wrong bus", "finding the car"};
    char line[128];
    int n = snprintf(line, sizeof(line), "# car %s%s, %s", s_car.picked == CAR_AUTO ? "auto " : "",
                     s_car.model == CAR_VF3 ? "VF3" : s_car.model == CAR_VF7 ? "VF7" : "none", STATES[s_car.state]);
    if (s_car.power != CAR_POWER_UNKNOWN) {
        n += snprintf(line + n, sizeof(line) - n, ", power %u", s_car.power);
    }
    if (s_car.soc != CAR_SOC_UNKNOWN) {
        n += snprintf(line + n, sizeof(line) - n, ", battery %u.%u %%", s_car.soc / 10, s_car.soc % 10);
    }
    if (s_car.odometer != CAR_ODOMETER_UNKNOWN) {
        n += snprintf(line + n, sizeof(line) - n, ", %lu km", (unsigned long)s_car.odometer);
    }
    line[n++] = '\r';
    usb_write(line, n);
}

/* The questions to the car, and listen only again as soon as there are none. */
static void car_run(void)
{
    uint32_t model;
    if (ble_car_picked(&model) && pick_car(model)) {
        setting_save("car", model);
    }
    car_read_t read;
    const bool due = car_poll(&s_car, now_ms(), &read);
    if (can_allow_reads(car_may_ask(&s_car)) == ESP_OK && due) {
        can_send_read(read.request, read.did);
    }
}

static void run(const char *line)
{
    uint32_t value;
    char text[16];
    uint8_t mac[6] = {0};
    switch (slcan_parse(line, &value)) {
    case SLCAN_CMD_OPEN:
        s_open = true;
        break;
    case SLCAN_CMD_CLOSE:
        s_open = false;
        break;
    case SLCAN_CMD_BITRATE:
        if (s_open || s_car.model != CAR_NONE || can_start(value) != ESP_OK) {
            answer(SLCAN_ERROR);
            return;
        }
        setting_save("bitrate", value);
        break;
    case SLCAN_CMD_CAR:
        if (!pick_car(value)) {
            answer(SLCAN_ERROR);
            return;
        }
        setting_save("car", value);
        break;
    case SLCAN_CMD_CAR_INFO:
        car_info();
        return;
    case SLCAN_CMD_STAMPS:
        s_stamps = value;
        break;
    case SLCAN_CMD_VERSION:
        usb_write("V0101", 5);
        break;
    case SLCAN_CMD_SERIAL:
        esp_read_mac(mac, ESP_MAC_BT);
        snprintf(text, sizeof(text), "N%02X%02X", mac[4], mac[5]);
        usb_write(text, 5);
        break;
    case SLCAN_CMD_FLAGS:
        usb_write("F00", 3);
        break;
    case SLCAN_CMD_INFO:
        info();
        return;
    case SLCAN_CMD_NONE:
        break;
    default:
        answer(SLCAN_ERROR);
        return;
    }
    answer(SLCAN_OK);
}

static void read_commands(void)
{
    static char line[32];
    static size_t used;
    char in[64];
    const int n = usb_serial_jtag_read_bytes(in, sizeof(in), 0);
    for (int i = 0; i < n; i++) {
        if (in[i] == '\r') {
            line[used] = '\0';
            run(line);
            used = 0;
        } else if (in[i] != '\n' && used < sizeof(line) - 1) {
            line[used++] = in[i];
        }
    }
}

void app_main(void)
{
    usb_serial_jtag_driver_config_t usb = {.tx_buffer_size = USB_TX_BYTES, .rx_buffer_size = 512};
    ESP_ERROR_CHECK(usb_serial_jtag_driver_install(&usb));
    ESP_ERROR_CHECK(nvs_start());
    vbat_init();
    if (can_start(setting_load("bitrate", CONFIG_DEV_CAN_BITRATE)) != ESP_OK) {
        ESP_ERROR_CHECK(can_start(CONFIG_DEV_CAN_BITRATE));
    }
    if (!pick_car(setting_load("car", CAR_NONE))) {
        pick_car(CAR_NONE);
    }
    ESP_ERROR_CHECK(ble_start(&s_car));

    int64_t flushed = 0;
    for (;;) {
        can_frame_t frame;
        if (can_receive(&frame, 5)) {
            if (s_open) {
                char text[SLCAN_FRAME_MAX];
                const size_t len = slcan_format(&frame, s_stamps, text);
                if (!usb_write(text, len)) {
                    s_usb_lost++;
                }
            }
            car_on_frame(&s_car, &frame);
            ble_add(&frame);
        }
        read_commands();
        car_run();
        if (esp_timer_get_time() - flushed >= FLUSH_MS * 1000) {
            flushed = esp_timer_get_time();
            ble_flush();
        }
    }
}
