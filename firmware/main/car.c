#include "car.h"

#define CHECK_MS       2000
#define CHECK_FRAMES   400  /* the port of these cars is almost silent; a bus of a car has thousands */
#define PERIOD_MS      1000
#define NOT_ON_MS      60000
#define UNANSWERED_MAX 10

#define BODY           0x681
#define DID_ODOMETER   0xF121 /* 3 bytes, km */
#define DID_POWER      0xF123 /* 1 byte */
#define DID_SOC        0x0146 /* VF 3: 2 bytes; VF 6, VF 7: the last 2 of 4 bytes; 0.1 % */
#define VCU_VF3        0x6BA
#define VCU_VF7        0x6AC

static car_read_t question(const car_t *car)
{
    if (car->model == CAR_AUTO) { /* a VF 3 has nothing at 0x6AC */
        return (car_read_t){car->turn < 2 ? VCU_VF7 : VCU_VF3, DID_SOC};
    }
    switch (car->turn) {
    case 1:
        return (car_read_t){car->model == CAR_VF3 ? VCU_VF3 : VCU_VF7, DID_SOC};
    case 3:
        return (car_read_t){BODY, DID_ODOMETER};
    default:
        return (car_read_t){BODY, DID_POWER};
    }
}

bool car_select(car_t *car, uint32_t model, uint32_t now_ms)
{
    if (model != CAR_NONE && model != CAR_AUTO && model != CAR_VF3 && model != CAR_VF7) {
        return false;
    }
    *car = (car_t){
        .picked = (car_model_t)model,
        .model = (car_model_t)model,
        .state = model == CAR_NONE ? CAR_OFF : CAR_CHECKING,
        .power = CAR_POWER_UNKNOWN,
        .soc = CAR_SOC_UNKNOWN,
        .odometer = CAR_ODOMETER_UNKNOWN,
        .since_ms = now_ms,
    };
    return true;
}

static void decode(car_t *car, uint16_t did, const uint8_t *d, uint8_t len)
{
    if (did == DID_POWER && len >= 1 && d[0] <= 2) {
        car->power = d[0];
    } else if (did == DID_ODOMETER && len >= 3) {
        car->odometer = (uint32_t)d[0] << 16 | (uint32_t)d[1] << 8 | d[2];
    } else if (did == DID_SOC && len >= (car->model == CAR_VF3 ? 2 : 4)) {
        const uint8_t *v = car->model == CAR_VF3 ? d : d + 2;
        const uint16_t soc = (uint16_t)(v[0] << 8 | v[1]);
        car->soc = soc <= 1000 ? soc : CAR_SOC_UNKNOWN;
    }
}

bool car_may_ask(const car_t *car)
{
    return car->state == CAR_ASKING || car->state == CAR_FINDING;
}

/* The computer that answers tells the car: only a VF 6 or VF 7 has one at 0x6AC. */
static void find(car_t *car, uint32_t id)
{
    car->model = id == VCU_VF7 - 0x80 ? CAR_VF7 : CAR_VF3;
    car->state = CAR_ASKING;
    car->turn = 0;
}

void car_on_frame(car_t *car, const can_frame_t *f)
{
    if (car->state == CAR_CHECKING) {
        car->frames++;
    }
    if (!car_may_ask(car) || f->ext || f->rtr || f->len < 4) {
        return;
    }
    const uint8_t len = f->data[0]; /* these answers fit in one frame */
    if (len < 3 || len >= f->len) {
        return;
    }
    if (car->state == CAR_FINDING) {
        const bool answer = (f->data[1] == 0x7F && f->data[2] == 0x22) ||
                            (f->data[1] == 0x62 && (f->data[2] << 8 | f->data[3]) == DID_SOC);
        if (!answer || f->id != car->asked - 0x80u) {
            return;
        }
        find(car, f->id);
    }
    const uint32_t vcu = car->model == CAR_VF3 ? VCU_VF3 : VCU_VF7;
    if (f->id != BODY - 0x80 && f->id != vcu - 0x80) {
        return;
    }
    if (f->data[1] == 0x7F && f->data[2] == 0x22) { /* it is there, but has no value now */
        car->unanswered = 0;
        return;
    }
    const uint16_t did = (uint16_t)(f->data[2] << 8 | f->data[3]);
    const bool from_vcu = f->id == vcu - 0x80;
    if (f->data[1] != 0x62 || len < 4 || from_vcu != (did == DID_SOC)) {
        return;
    }
    car->unanswered = 0;
    decode(car, did, f->data + 4, len - 3);
}

bool car_poll(car_t *car, uint32_t now, car_read_t *read)
{
    if (car->state == CAR_CHECKING) {
        if (car->frames > CHECK_FRAMES) {
            car->state = CAR_WRONG_BUS;
        } else if (now - car->since_ms >= CHECK_MS) {
            car->state = car->model == CAR_AUTO ? CAR_FINDING : CAR_ASKING;
            car->last_on_ms = now;
            car->next_ms = now + PERIOD_MS;
        }
        return false;
    }
    if (!car_may_ask(car)) {
        return false;
    }
    if (car->power == 2) {
        car->last_on_ms = now;
    }
    if (now - car->last_on_ms >= NOT_ON_MS) {
        car->state = CAR_NOT_ON;
        return false;
    }
    if ((int32_t)(now - car->next_ms) < 0) {
        return false;
    }
    if (car->unanswered >= UNANSWERED_MAX) {
        car->state = CAR_NO_ANSWER;
        return false;
    }
    *read = question(car);
    car->asked = read->request;
    car->turn = (car->turn + 1) % 4;
    car->unanswered++;
    car->next_ms = now + PERIOD_MS;
    return true;
}
