# Flashing and recovery

The easiest way is from the web page: see the [README](../README.en.md#2-flash-firmware).

**Build it yourself** with [ESP-IDF](https://docs.espressif.com/projects/esp-idf/en/stable/esp32c3/get-started/) 6.1:

```sh
cd firmware
idf.py build
idf.py merge-bin -o elink-dev.bin   # makes build/elink-dev.bin, the file for the web page
idf.py -p /dev/ttyACM0 flash        # or flash it directly. Windows: -p COM5, macOS: -p /dev/cu.usbmodem*
```

The board has a USB port of its own in the chip: no driver on Linux, macOS and Windows 10 or newer.

**The port does not appear**

1. Try another cable. Many USB-C cables only charge.
2. Hold the BOOT button of the module, plug the cable in, let go. The chip now waits for the flasher and runs no
   firmware, so this works whatever is on it.

**Start from nothing**

```sh
cd firmware
idf.py -p /dev/ttyACM0 erase-flash
idf.py -p /dev/ttyACM0 flash
```

This also removes the Bluetooth pairings. Remove the board from the Bluetooth settings of the phone too.

**Do not lock the chip by accident.** The options "Secure Boot" and "flash encryption" of ESP-IDF burn fuses in the chip
for good. With them, a board can no longer be flashed freely, and nobody can undo it.
