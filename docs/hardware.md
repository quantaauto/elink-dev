# Hardware

Board: eLink revision 0.1. Module: ESP32-C3 SuperMini, 4 MB flash, no PSRAM.

## Pins

| GPIO | Net | Connected to |
|---|---|---|
| 0 | VBAT_SENSE | 12 V through 1 MΩ / 100 kΩ (x 1/11), ADC1 channel 0 |
| 3 | CAN_TXD | TJA1042T/3 pin 1 |
| 4 | CAN_RXD | TJA1042T/3 pin 4 |
| 20 | CAN_STB | TJA1042T/3 pin 8: high = standby, low = on |
| 8 | LED | blue LED of the module; also a strapping pin |
| 9 | BOOT | button of the module: low at reset = download mode |
| 18, 19 | USB | USB-C of the module |

GPIO20 is also the default receive pin of the UART console. Leave that console off, as `sdkconfig.defaults` does, or the
transceiver goes to standby at random. The other pins of the module are not connected.

## CAN

- High-speed CAN, pins 6 (CAN-H) and 14 (CAN-L) of the OBD-II plug.
- **No 120 Ω termination**: a car has its own. On a bench, add one at each end of the bus.
- In standby the transceiver pulls RXD low when the bus wakes up. GPIO4 can wake the chip from deep sleep, so a firmware
  that sleeps is possible. This one does not.

## Power

- 12 V from OBD-II pin 16, which is live also when the car is off. Range 9 to 16 V, with a resettable fuse and
  protection against surges and reverse polarity.
- USB-C alone also runs the board. Both at once are allowed.
- The measured voltage is a little lower than the battery: a diode and the fuse come before the divider. On USB alone
  the firmware reports 0.
