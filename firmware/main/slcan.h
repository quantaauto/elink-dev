/* SLCAN (Lawicel) text protocol, the receiving half. No hardware in here: tested on the PC. */
#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "can.h"

#define SLCAN_OK    '\r'
#define SLCAN_ERROR '\a'
#define SLCAN_FRAME_MAX 32 /* T + 8 + 1 + 16 + 4 + CR + NUL */

typedef enum {
    SLCAN_CMD_NONE,    /* empty line: answer OK */
    SLCAN_CMD_OPEN,    /* O, L: both only listen */
    SLCAN_CMD_CLOSE,   /* C */
    SLCAN_CMD_BITRATE, /* S0..S8, value = bit/s */
    SLCAN_CMD_STAMPS,  /* Z0, Z1, value = 0 or 1 */
    SLCAN_CMD_VERSION, /* V */
    SLCAN_CMD_SERIAL,  /* N */
    SLCAN_CMD_FLAGS,   /* F */
    SLCAN_CMD_INFO,    /* i: a line for people, not part of SLCAN */
    SLCAN_CMD_CAR,     /* Q0, Q1, Q3, Q7, value = the digit: not part of SLCAN, see car.h */
    SLCAN_CMD_CAR_INFO, /* q: a line for people */
    SLCAN_CMD_REFUSED, /* everything else, above all t T r R: no frame of the PC is ever sent */
} slcan_cmd_t;

slcan_cmd_t slcan_parse(const char *line, uint32_t *value);

/* One frame with its CR. Returns the length. */
size_t slcan_format(const can_frame_t *frame, bool stamp, char out[SLCAN_FRAME_MAX]);
