#include "can.h"

#include <string.h>

#include "board.h"
#include "driver/gpio.h"
#include "esp_attr.h"
#include "esp_check.h"
#include "esp_timer.h"
#include "esp_twai.h"
#include "esp_twai_onchip.h"
#include "freertos/FreeRTOS.h"
#include "freertos/queue.h"

#define QUEUE_FRAMES 256

static const char *TAG = "can";
static QueueHandle_t s_queue;
static twai_node_handle_t s_node;
static uint32_t s_bitrate;
static bool s_reads; /* may transmit */
static volatile uint32_t s_received;
static volatile uint32_t s_dropped;

static bool IRAM_ATTR on_rx(twai_node_handle_t node, const twai_rx_done_event_data_t *event, void *arg)
{
    (void)event;
    (void)arg;
    BaseType_t woken = pdFALSE;
    uint8_t data[8] = {0};
    twai_frame_t rx = {.buffer = data, .buffer_len = sizeof(data)};
    if (twai_node_receive_from_isr(node, &rx) != ESP_OK) {
        return false;
    }
    can_frame_t f = {
        .id = rx.header.id,
        .time_ms = (uint32_t)(esp_timer_get_time() / 1000),
        .ext = rx.header.ide,
        .rtr = rx.header.rtr,
        .len = rx.header.dlc > 8 ? 8 : (uint8_t)rx.header.dlc,
    };
    if (!f.rtr) {
        memcpy(f.data, data, f.len);
    }
    s_received++;
    if (xQueueSendFromISR(s_queue, &f, &woken) != pdTRUE) {
        s_dropped++;
    }
    return woken == pdTRUE;
}

/* Listen only: TXD is not given to the CAN controller. A plain output that stays high cannot put a bit on the bus. */
static esp_err_t pins_init(void)
{
    ESP_RETURN_ON_ERROR(gpio_set_level(PIN_CAN_TXD, 1), TAG, "TXD");
    ESP_RETURN_ON_ERROR(gpio_set_level(PIN_CAN_STB, 0), TAG, "STB");
    const gpio_config_t out = {
        .pin_bit_mask = 1ULL << PIN_CAN_TXD | 1ULL << PIN_CAN_STB,
        .mode = GPIO_MODE_OUTPUT,
    };
    return gpio_config(&out);
}

static esp_err_t node_start(uint32_t bitrate)
{
    const twai_onchip_node_config_t config = {
        .io_cfg = {.tx = s_reads ? PIN_CAN_TXD : -1, .rx = PIN_CAN_RXD, .quanta_clk_out = -1, .bus_off_indicator = -1},
        .bit_timing = {.bitrate = bitrate},
        .tx_queue_depth = 1,
        .fail_retry_cnt = 0, /* nobody there: do not repeat it */
        .flags = {.enable_listen_only = !s_reads},
    };
    const twai_event_callbacks_t callbacks = {.on_rx_done = on_rx};
    twai_node_handle_t node;
    ESP_RETURN_ON_ERROR(twai_new_node_onchip(&config, &node), TAG, "new node");
    esp_err_t err = twai_node_register_event_callbacks(node, &callbacks, NULL);
    if (err == ESP_OK) {
        err = twai_node_enable(node);
    }
    if (err != ESP_OK) {
        twai_node_delete(node);
        return err;
    }
    s_node = node;
    s_bitrate = bitrate;
    return ESP_OK;
}

esp_err_t can_start(uint32_t bitrate)
{
    if (!s_queue) {
        s_queue = xQueueCreate(QUEUE_FRAMES, sizeof(can_frame_t));
        ESP_RETURN_ON_FALSE(s_queue, ESP_ERR_NO_MEM, TAG, "queue");
        ESP_RETURN_ON_ERROR(pins_init(), TAG, "pins");
    }
    if (s_node) {
        twai_node_disable(s_node);
        ESP_RETURN_ON_ERROR(twai_node_delete(s_node), TAG, "delete");
        s_node = NULL;
        ESP_RETURN_ON_ERROR(pins_init(), TAG, "pins"); /* the driver let go of TXD */
    }
    const esp_err_t err = node_start(bitrate);
    if (err != ESP_OK && s_bitrate && s_bitrate != bitrate) {
        node_start(s_bitrate);
    }
    return err;
}

esp_err_t can_allow_reads(bool allow)
{
    if (allow == s_reads) {
        return ESP_OK;
    }
    s_reads = allow;
    const esp_err_t err = can_start(s_bitrate);
    if (err != ESP_OK && allow) {
        s_reads = false;
        can_start(s_bitrate);
    }
    return err;
}

esp_err_t can_send_read(uint16_t request, uint16_t did)
{
    ESP_RETURN_ON_FALSE(s_reads && s_node, ESP_ERR_INVALID_STATE, TAG, "listen only");
    static uint8_t data[8]; /* the driver reads it later */
    static twai_frame_t frame;
    memcpy(data, (uint8_t[8]){0x03, 0x22, (uint8_t)(did >> 8), (uint8_t)did}, sizeof(data));
    frame = (twai_frame_t){.header = {.id = request, .dlc = 8}, .buffer = data, .buffer_len = sizeof(data)};
    return twai_node_transmit(s_node, &frame, 0);
}

bool can_receive(can_frame_t *frame, uint32_t timeout_ms)
{
    return xQueueReceive(s_queue, frame, pdMS_TO_TICKS(timeout_ms)) == pdTRUE;
}

void can_stats(can_stats_t *stats)
{
    twai_node_record_t record = {0};
    if (s_node) {
        twai_node_get_info(s_node, NULL, &record);
    }
    *stats = (can_stats_t){
        .received = s_received,
        .dropped = s_dropped,
        .bus_errors = record.bus_err_num,
        .bitrate = s_bitrate,
    };
}
