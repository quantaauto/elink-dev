/* A few readings of a VinFast car. Off until the user picks the car with the USB command Q.
 *
 * With it the board is no longer listen-only: it asks the car a few fixed questions, "read data by identifier"
 * (UDS service 0x22), one a second. It cannot change anything in the car. No hardware in here: tested on the PC. */
#pragma once

#include <stdbool.h>
#include <stdint.h>

#include "can.h"

#define CAR_BITRATE 500000

typedef enum {
    CAR_NONE = 0,
    CAR_AUTO = 1, /* finds out which of the two below it is */
    CAR_VF3 = 3,
    CAR_VF7 = 7, /* also the VF 6 */
} car_model_t;

typedef enum {
    CAR_OFF = 0,        /* no car picked: listen only */
    CAR_CHECKING = 1,   /* listens first: is this a quiet diagnostic port? */
    CAR_ASKING = 2,
    CAR_NOT_ON = 3,     /* stopped: the car was not on for a minute, asking on could keep it awake */
    CAR_NO_ANSWER = 4,  /* stopped */
    CAR_WRONG_BUS = 5,  /* stopped before the first question: too many frames, not the port of these cars */
    CAR_FINDING = 6,    /* CAR_AUTO: asks, and sees which computer answers */
} car_state_t;

#define CAR_POWER_UNKNOWN    0xFF
#define CAR_SOC_UNKNOWN      0xFFFF
#define CAR_ODOMETER_UNKNOWN 0xFFFFFFFF

typedef struct {
    car_model_t picked; /* by the user */
    car_model_t model;  /* the car that is read; CAR_AUTO until it is found */
    car_state_t state;
    uint8_t power;     /* 0 off, 1 accessory, 2 on */
    uint16_t soc;      /* 0.1 %, as the car's computer has it: the cluster can show a little less or more */
    uint32_t odometer; /* km */
    /* private */
    uint32_t since_ms;    /* start of the check */
    uint32_t next_ms;     /* time of the next question */
    uint32_t last_on_ms;  /* the car was on, or the asking started */
    uint32_t frames;      /* seen during the check */
    uint16_t asked; /* the last request */
    uint8_t turn;
    uint8_t unanswered;
} car_t;

typedef struct {
    uint16_t request; /* CAN identifier; the answer comes from request - 0x80 */
    uint16_t did;
} car_read_t;

/* Picks the car, or CAR_NONE. False when the model is not known. */
bool car_select(car_t *car, uint32_t model, uint32_t now_ms);

/* Every received frame. */
void car_on_frame(car_t *car, const can_frame_t *frame);

/* Call it often. True when a question is due. See car_may_ask(). */
bool car_poll(car_t *car, uint32_t now_ms, car_read_t *read);

/* The states that need a bus that may transmit. */
bool car_may_ask(const car_t *car);
