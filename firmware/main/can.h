/* CAN receiver. Listen only: it neither transmits nor acknowledges, until can_allow_reads(true). */
#pragma once

#include <stdbool.h>
#include <stdint.h>

#include "esp_err.h"

typedef struct {
    uint32_t id;
    uint32_t time_ms; /* since the start of the board */
    bool ext;         /* 29-bit identifier */
    bool rtr;
    uint8_t len; /* 0..8 */
    uint8_t data[8];
} can_frame_t;

typedef struct {
    uint32_t received;
    uint32_t dropped; /* the queue was full */
    uint32_t bus_errors;
    uint32_t bitrate;
} can_stats_t;

/* Starts to listen, also again with another bitrate. When that fails it listens with the old one again. */
esp_err_t can_start(uint32_t bitrate);
/* true: the controller gets the transmit pin, for can_send_read() only. false: listen only again. */
esp_err_t can_allow_reads(bool allow);
/* The only frame this firmware can send: "read data by identifier" (UDS 0x22). It changes nothing in a car. */
esp_err_t can_send_read(uint16_t request, uint16_t did);
bool can_receive(can_frame_t *frame, uint32_t timeout_ms);
void can_stats(can_stats_t *stats);
