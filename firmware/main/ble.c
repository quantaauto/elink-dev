#include "ble.h"

#include "sdkconfig.h"

#if CONFIG_DEV_BLE

#include <stdatomic.h>
#include <stdio.h>
#include <string.h>

#include "esp_check.h"
#include "esp_mac.h"
#include "host/ble_hs.h"
#include "host/util/util.h"
#include "nimble/nimble_port.h"
#include "nimble/nimble_port_freertos.h"
#include "services/gap/ble_svc_gap.h"
#include "services/gatt/ble_svc_gatt.h"
#include "vbat.h"

/* a6da80xx-9898-4869-b65a-1685d87968d4 */
#define UUID(n) \
    BLE_UUID128_INIT(0xd4, 0x68, 0x79, 0xd8, 0x85, 0x16, 0x5a, 0xb6, 0x69, 0x48, 0x98, 0x98, (n), 0x80, 0xda, 0xa6)

#define STATUS_VERSION 1
#define CAR_VERSION    1
#define RECORD_MAX     17 /* time, identifier, length, 8 bytes */
#define PACKET_MAX     244

void ble_store_config_init(void); /* NimBLE has no header for it */

static const char *TAG = "ble";
static const ble_uuid128_t SERVICE = UUID(0x00);
static const ble_uuid128_t FRAMES = UUID(0x01);
static const ble_uuid128_t STATUS = UUID(0x02);
static const ble_uuid128_t CAR = UUID(0x03);
static atomic_int s_picked = -1; /* the model the phone wrote, taken by the main task */
static const car_t *s_car; /* written by the main task; every value is read in one access */

static uint16_t s_frames_handle;
static uint8_t s_address_type;
static volatile uint16_t s_conn = BLE_HS_CONN_HANDLE_NONE;
static volatile bool s_subscribed;
static uint8_t s_packet[PACKET_MAX];
static size_t s_used;

static void advertise(void);

static uint8_t *put32(uint8_t *p, uint32_t v)
{
    for (int i = 0; i < 4; i++) {
        *p++ = (uint8_t)(v >> (8 * i));
    }
    return p;
}

static int on_access(uint16_t conn, uint16_t handle, struct ble_gatt_access_ctxt *ctxt, void *arg)
{
    (void)conn;
    (void)handle;
    (void)arg;
    if (ctxt->op == BLE_GATT_ACCESS_OP_WRITE_CHR && ble_uuid_cmp(ctxt->chr->uuid, &CAR.u) == 0) {
        uint8_t model;
        if (OS_MBUF_PKTLEN(ctxt->om) != 1 || os_mbuf_copydata(ctxt->om, 0, 1, &model) != 0) {
            return BLE_ATT_ERR_INVALID_ATTR_VALUE_LEN;
        }
        if (model != CAR_NONE && model != CAR_AUTO && model != CAR_VF3 && model != CAR_VF7) {
            return BLE_ATT_ERR_UNLIKELY;
        }
        atomic_store(&s_picked, model);
        return 0;
    }
    if (ctxt->op != BLE_GATT_ACCESS_OP_READ_CHR) {
        return BLE_ATT_ERR_UNLIKELY;
    }
    if (ble_uuid_cmp(ctxt->chr->uuid, &CAR.u) == 0) {
        uint8_t car[12];
        uint8_t *q = put32(car, CAR_VERSION | (uint32_t)s_car->model << 16 | (uint32_t)s_car->state << 24);
        q = put32(q, s_car->power | (uint32_t)s_car->picked << 8 | (uint32_t)s_car->soc << 16);
        put32(q, s_car->odometer);
        return os_mbuf_append(ctxt->om, car, sizeof(car)) == 0 ? 0 : BLE_ATT_ERR_INSUFFICIENT_RES;
    }
    if (ble_uuid_cmp(ctxt->chr->uuid, &STATUS.u) != 0) {
        return BLE_ATT_ERR_UNLIKELY;
    }
    can_stats_t stats;
    can_stats(&stats);
    uint8_t out[20];
    uint8_t *p = put32(out, STATUS_VERSION | vbat_read_mv() << 16);
    p = put32(p, stats.bitrate);
    p = put32(p, stats.received);
    p = put32(p, stats.dropped);
    put32(p, stats.bus_errors);
    return os_mbuf_append(ctxt->om, out, sizeof(out)) == 0 ? 0 : BLE_ATT_ERR_INSUFFICIENT_RES;
}

static const struct ble_gatt_svc_def SERVICES[] = {
    {
        .type = BLE_GATT_SVC_TYPE_PRIMARY,
        .uuid = &SERVICE.u,
        .characteristics =
            (struct ble_gatt_chr_def[]){
                {
                    .uuid = &FRAMES.u,
                    .access_cb = on_access,
                    .val_handle = &s_frames_handle,
                    .flags = BLE_GATT_CHR_F_NOTIFY | BLE_GATT_CHR_F_NOTIFY_INDICATE_ENC,
                },
                {
                    .uuid = &STATUS.u,
                    .access_cb = on_access,
                    .flags = BLE_GATT_CHR_F_READ | BLE_GATT_CHR_F_READ_ENC,
                },
                {
                    .uuid = &CAR.u,
                    .access_cb = on_access,
                    .flags = BLE_GATT_CHR_F_READ | BLE_GATT_CHR_F_READ_ENC | BLE_GATT_CHR_F_WRITE |
                             BLE_GATT_CHR_F_WRITE_ENC,
                },
                {0},
            },
    },
    {0},
};

static int on_gap(struct ble_gap_event *event, void *arg)
{
    (void)arg;
    struct ble_gap_conn_desc desc;
    switch (event->type) {
    case BLE_GAP_EVENT_CONNECT:
        if (event->connect.status == 0) {
            s_conn = event->connect.conn_handle;
        } else {
            advertise();
        }
        break;
    case BLE_GAP_EVENT_DISCONNECT:
        s_conn = BLE_HS_CONN_HANDLE_NONE;
        s_subscribed = false;
        advertise();
        break;
    case BLE_GAP_EVENT_SUBSCRIBE:
        if (event->subscribe.attr_handle == s_frames_handle) {
            s_subscribed = event->subscribe.cur_notify;
        }
        break;
    case BLE_GAP_EVENT_REPEAT_PAIRING:
        /* The phone forgot the board: drop the old bond and pair again. */
        if (ble_gap_conn_find(event->repeat_pairing.conn_handle, &desc) == 0) {
            ble_store_util_delete_peer(&desc.peer_id_addr);
        }
        return BLE_GAP_REPEAT_PAIRING_RETRY;
    default:
        break;
    }
    return 0;
}

static void advertise(void)
{
    const char *name = ble_svc_gap_device_name();
    const struct ble_hs_adv_fields fields = {
        .flags = BLE_HS_ADV_F_DISC_GEN | BLE_HS_ADV_F_BREDR_UNSUP,
        .uuids128 = &SERVICE,
        .num_uuids128 = 1,
        .uuids128_is_complete = 1,
    };
    const struct ble_hs_adv_fields answer = {
        .name = (const uint8_t *)name,
        .name_len = (uint8_t)strlen(name),
        .name_is_complete = 1,
    };
    const struct ble_gap_adv_params params = {
        .conn_mode = BLE_GAP_CONN_MODE_UND,
        .disc_mode = BLE_GAP_DISC_MODE_GEN,
    };
    if (ble_gap_adv_set_fields(&fields) == 0 && ble_gap_adv_rsp_set_fields(&answer) == 0) {
        ble_gap_adv_start(s_address_type, NULL, BLE_HS_FOREVER, &params, on_gap, NULL);
    }
}

static void on_sync(void)
{
    if (ble_hs_util_ensure_addr(0) == 0 && ble_hs_id_infer_auto(0, &s_address_type) == 0) {
        advertise();
    }
}

static void host_task(void *arg)
{
    (void)arg;
    nimble_port_run();
    nimble_port_freertos_deinit();
}

bool ble_car_picked(uint32_t *model)
{
    const int picked = atomic_exchange(&s_picked, -1);
    *model = picked < 0 ? CAR_NONE : (uint32_t)picked;
    return picked >= 0;
}

esp_err_t ble_start(const car_t *car)
{
    s_car = car;
    ESP_RETURN_ON_ERROR(nimble_port_init(), TAG, "nimble");

    ble_hs_cfg.sync_cb = on_sync;
    ble_hs_cfg.store_status_cb = ble_store_util_status_rr;
    ble_hs_cfg.sm_io_cap = BLE_SM_IO_CAP_NO_IO;
    ble_hs_cfg.sm_bonding = 1;
    ble_hs_cfg.sm_sc = 1;
    ble_hs_cfg.sm_our_key_dist = BLE_SM_PAIR_KEY_DIST_ENC | BLE_SM_PAIR_KEY_DIST_ID;
    ble_hs_cfg.sm_their_key_dist = BLE_SM_PAIR_KEY_DIST_ENC | BLE_SM_PAIR_KEY_DIST_ID;
    ble_store_config_init();

    ble_svc_gap_init();
    ble_svc_gatt_init();
    uint8_t mac[6];
    char name[20];
    ESP_RETURN_ON_ERROR(esp_read_mac(mac, ESP_MAC_BT), TAG, "mac");
    snprintf(name, sizeof(name), "eLink-Dev-%02X%02X", mac[4], mac[5]);
    if (ble_gatts_count_cfg(SERVICES) != 0 || ble_gatts_add_svcs(SERVICES) != 0 ||
        ble_svc_gap_device_name_set(name) != 0) {
        return ESP_FAIL;
    }
    nimble_port_freertos_init(host_task);
    return ESP_OK;
}

void ble_flush(void)
{
    const uint16_t conn = s_conn;
    if (s_used > 0 && s_subscribed && conn != BLE_HS_CONN_HANDLE_NONE) {
        struct os_mbuf *om = ble_hs_mbuf_from_flat(s_packet, (uint16_t)s_used);
        if (om) {
            ble_gatts_notify_custom(conn, s_frames_handle, om); /* frees om; a full link loses the packet */
        }
    }
    s_used = 0;
}

void ble_add(const can_frame_t *f)
{
    const uint16_t conn = s_conn;
    if (!s_subscribed || conn == BLE_HS_CONN_HANDLE_NONE) {
        return;
    }
    const uint16_t mtu = ble_att_mtu(conn);
    size_t room = mtu > 3 ? mtu - 3u : 0;
    if (room > PACKET_MAX) {
        room = PACKET_MAX;
    }
    if (s_used + RECORD_MAX > room) {
        ble_flush();
    }
    uint8_t *p = put32(s_packet + s_used, f->time_ms);
    p = put32(p, f->id | (f->ext ? 1UL << 31 : 0) | (f->rtr ? 1UL << 30 : 0));
    *p++ = f->len;
    if (!f->rtr) {
        memcpy(p, f->data, f->len);
        p += f->len;
    }
    s_used = (size_t)(p - s_packet);
}

#else

esp_err_t ble_start(const car_t *car)
{
    (void)car;
    return ESP_OK;
}
bool ble_car_picked(uint32_t *model)
{
    (void)model;
    return false;
}
void ble_add(const can_frame_t *frame)
{
    (void)frame;
}
void ble_flush(void)
{
}

#endif
