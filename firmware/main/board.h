/* Pins of the eLink board, revision 0.1. See docs/hardware.md. */
#pragma once

#define PIN_CAN_TXD 3   /* transceiver TXD; held high (recessive) by this firmware */
#define PIN_CAN_RXD 4   /* transceiver RXD */
#define PIN_CAN_STB 20  /* transceiver standby: high = standby, low = on */
#define PIN_VBAT    0   /* 12 V through 1M / 100k, ADC1 channel 0 */
#define VBAT_RATIO  11
