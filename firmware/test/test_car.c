/* cc -Wall -Wextra -I firmware/test/stub -I firmware/main firmware/test/test_car.c firmware/main/car.c -o t && ./t */
#include <stdio.h>
#include <string.h>

#include "car.h"

static int s_failed;
#define CHECK(x) ((x) ? (void)0 : (void)(s_failed++, printf("line %d: %s\n", __LINE__, #x)))

static void answer(car_t *car, uint32_t id, const char *bytes, uint8_t len)
{
    can_frame_t f = {.id = id, .len = 8};
    memcpy(f.data, bytes, len);
    car_on_frame(car, &f);
}

/* Up to the first question. Returns the time. */
static uint32_t start(car_t *car, uint32_t model, uint32_t now)
{
    car_read_t read;
    CHECK(car_select(car, model, now));
    CHECK(car->state == CAR_CHECKING);
    CHECK(!car_poll(car, now + 1999, &read) && car->state == CAR_CHECKING);
    CHECK(!car_poll(car, now + 2000, &read) && car->state == (model == CAR_AUTO ? CAR_FINDING : CAR_ASKING));
    return now + 2000;
}

int main(void)
{
    car_t car;
    car_read_t r;

    /* off: never a question */
    CHECK(car_select(&car, CAR_NONE, 0) && car.state == CAR_OFF);
    for (uint32_t t = 0; t < 200000; t += 100) {
        CHECK(!car_poll(&car, t, &r));
    }
    CHECK(!car_select(&car, 5, 0));

    /* only these three questions, never more than one a second, also over the wrap of the clock */
    uint32_t now = start(&car, CAR_VF7, 0xFFFFF000u);
    static const car_read_t WANT[] = {{0x681, 0xF123}, {0x6AC, 0x0146}, {0x681, 0xF123}, {0x681, 0xF121}};
    int asked = 0;
    for (int i = 1; i <= 120000; i++) {
        if (car_poll(&car, now + i, &r)) {
            CHECK(i >= (asked + 1) * 1000);
            CHECK(r.request == WANT[asked % 4].request && r.did == WANT[asked % 4].did);
            asked++;
            answer(&car, 0x601, "\x04\x62\xF1\x23\x02", 5);
        }
    }
    CHECK(asked == 120 && car.state == CAR_ASKING && car.power == 2);

    /* values: VF 7 */
    answer(&car, 0x62C, "\x07\x62\x01\x46\x00\x00\x02\xF8", 8);
    CHECK(car.soc == 760);
    answer(&car, 0x601, "\x06\x62\xF1\x21\x00\x99\x7F", 7);
    CHECK(car.odometer == 39295);
    /* refused by the car, not a value, from the wrong computer, cut off */
    answer(&car, 0x62C, "\x03\x7F\x22\x31", 4);
    answer(&car, 0x62C, "\x05\x62\x01\x46\x01\x00", 6);
    answer(&car, 0x601, "\x07\x62\x01\x46\x00\x00\x00\x01", 8);
    answer(&car, 0x601, "\x05\x62\xF1\x21\x00\x01", 6);
    answer(&car, 0x601, "\x10\x20\x62\xF1\x21\x00\x01\x02", 8);
    CHECK(car.soc == 760 && car.odometer == 39295);
    answer(&car, 0x62C, "\x07\x62\x01\x46\x00\x00\xFF\xFF", 8);
    CHECK(car.soc == CAR_SOC_UNKNOWN);

    /* values: VF 3 */
    now = start(&car, CAR_VF3, 0);
    CHECK(car_poll(&car, now + 1000, &r) && car_poll(&car, now + 2000, &r) && r.request == 0x6BA);
    answer(&car, 0x63A, "\x05\x62\x01\x46\x03\x35", 6);
    CHECK(car.soc == 821);

    /* nobody answers: ten questions, then silence */
    now = start(&car, CAR_VF7, 0);
    asked = 0;
    for (uint32_t t = 0; t < 300000; t += 10) {
        asked += car_poll(&car, now + t, &r);
    }
    CHECK(asked == 10 && car.state == CAR_NO_ANSWER);

    /* the car is switched off: a minute later nothing is sent any more */
    now = start(&car, CAR_VF7, 0);
    asked = 0;
    for (uint32_t t = 0; t < 300000; t += 10) {
        if (car_poll(&car, now + t, &r)) {
            asked++;
            answer(&car, 0x601, t < 30000 ? "\x04\x62\xF1\x23\x02" : "\x04\x62\xF1\x23\x01", 5);
        }
    }
    CHECK(car.state == CAR_NOT_ON && asked >= 88 && asked <= 91);

    /* finds a VF 7: the first answer decides, and is a value already */
    now = start(&car, CAR_AUTO, 0);
    CHECK(car_poll(&car, now + 1000, &r) && r.request == 0x6AC && r.did == 0x0146);
    answer(&car, 0x63A, "\x05\x62\x01\x46\x03\x35", 6); /* not the one that was asked */
    answer(&car, 0x601, "\x04\x62\xF1\x23\x02", 5);
    CHECK(car.state == CAR_FINDING && car.power == CAR_POWER_UNKNOWN);
    answer(&car, 0x62C, "\x07\x62\x01\x46\x00\x00\x02\xF8", 8);
    CHECK(car.model == CAR_VF7 && car.picked == CAR_AUTO && car.state == CAR_ASKING && car.soc == 760);
    CHECK(car_poll(&car, now + 2000, &r) && r.request == 0x681 && r.did == 0xF123);

    /* finds a VF 3: nobody at 0x6AC */
    now = start(&car, CAR_AUTO, 0);
    CHECK(car_poll(&car, now + 1000, &r) && car_poll(&car, now + 2000, &r) && r.request == 0x6AC);
    CHECK(car_poll(&car, now + 3000, &r) && r.request == 0x6BA);
    answer(&car, 0x63A, "\x05\x62\x01\x46\x03\x35", 6);
    CHECK(car.model == CAR_VF3 && car.state == CAR_ASKING && car.soc == 821);

    /* finds nothing: ten questions, then silence */
    now = start(&car, CAR_AUTO, 0);
    asked = 0;
    for (uint32_t t = 0; t < 300000; t += 10) {
        asked += car_poll(&car, now + t, &r);
    }
    CHECK(asked == 10 && car.state == CAR_NO_ANSWER && car.model == CAR_AUTO);

    /* a busy bus: not one question */
    CHECK(car_select(&car, CAR_VF3, 0));
    for (int i = 0; i < 401; i++) {
        answer(&car, 0x100, "", 0);
    }
    for (uint32_t t = 0; t < 100000; t += 100) {
        CHECK(!car_poll(&car, t, &r));
    }
    CHECK(car.state == CAR_WRONG_BUS);

    puts(s_failed ? "car: FAILED" : "car: all passed");
    return s_failed != 0;
}
