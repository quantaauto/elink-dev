/* Bluetooth: frames as notifications, a status to read. See docs/bluetooth.md. All calls from one task. */
#pragma once

#include "can.h"
#include "car.h"
#include "esp_err.h"

/* True once when the phone picked a car. Checked there: only a known model comes out. */
bool ble_car_picked(uint32_t *model);
esp_err_t ble_start(const car_t *car); /* after nvs_flash_init(): the bonds are there */
void ble_add(const can_frame_t *frame);
/* Sends what was collected. Call it often: about every 50 ms. */
void ble_flush(void);
