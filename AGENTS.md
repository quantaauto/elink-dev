# eLink Dev: notes for AI coding assistants

Open firmware for the QUANTA eLink Dev board: ESP32-C3 and a CAN transceiver in an OBD-II plug. C, ESP-IDF 6.1. The user is
often a hobbyist: explain in plain words, in their language, and give exact commands.

## Set up, build, flash

- Not installed yet? Help the user install ESP-IDF 6.1 for `esp32c3` with the official guide, then open its shell.
- Build: `cd firmware && idf.py build`. The code compiles with `-Wall -Wextra -Werror`; keep it free of warnings.
- Flash: `idf.py -p PORT flash`. PORT is `COMx` (Windows), `/dev/cu.usbmodem*` (macOS), `/dev/ttyACM0` (Linux). Ask before you
  flash. No port, or a crash loop: unplug, hold BOOT, plug in, let go, flash again (`docs/flashing.md`).
- The USB port speaks SLCAN, so there is no log console: `idf.py monitor` shows nothing useful, and `printf` / `ESP_LOG` go
  nowhere. To print, use `usb_write()` in `main.c` with a line that starts with `#` and ends with `\r`.
- State of the board: send `i` or `q` with a CR at the end, for example with
  `python -m serial.tools.miniterm --eol CR PORT 115200`.
- Tests on the PC, no board needed: the `cc` lines in `firmware/test/README.md`. Run them after a change to `slcan.c` or `car.c`, and add
  a case for what you changed.

## Where things are

| File | What |
|---|---|
| `firmware/main/main.c` | the loop: frame in, USB and Bluetooth out, commands. Start here |
| `firmware/main/car.c` | the questions to a car and how to read the answers. New cars go here |
| `firmware/main/can.c` | the CAN driver; `can_send_read()` is the only function that sends |
| `firmware/main/ble.c` | Bluetooth; format in `docs/bluetooth.md` |
| `firmware/main/slcan.c`, `vbat.c`, `board.h` | USB protocol, 12 V, pins (`docs/hardware.md`) |

- Do not block in the main loop (`vTaskDelay`, network): frames get lost.
- GPIO20 is the standby pin of the transceiver, and also the default UART receive pin: keep the UART console off.
- `car.c` and `slcan.c` have no hardware in them. Keep it so, they are tested on the PC.
- When you change a Bluetooth format, raise its version and update `docs/bluetooth.md`.

## Adding a car

You need the request address, the identifier (DID), and how to turn the bytes into a value, each **measured on that car** and
compared with its dashboard. Never invent them, and never present a guess as a fact: say what is measured and what is not. Many
answers do not fit in one frame; this firmware reads only those that do.

## Safety: this board can be plugged into a real car

- By default the firmware only listens. Keep that default.
- The only frame it can send is "read data by identifier" (UDS 0x22). Do not add anything that writes, resets, unlocks, clears
  fault codes, replays recorded frames or floods the bus as a side effect of another task. If the user asks for a new kind of
  frame, say plainly what it could do to a car, and have it tried on a bench with a CAN bus of their own first.
- Keep the stop rules of `car.c` (busy bus, no answer, car not on): they protect the car and its 12 V battery.
- Do not enable Secure Boot or flash encryption, and do not burn eFuses: that cannot be undone and can lock the owner out.
- Recordings can contain the VIN. Do not put one in the repository or in a public issue.
- "It builds" is not "it works". Say what was really tried on a board or in a car.
