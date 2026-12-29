# Using eLink Dev: read the car, look at the bus over USB

## A few readings of a VF 3, VF 6 or VF 7

Pick the car once, with a button on the [eLink Dev page](https://quanta.anyware.vn/dev/); the board keeps it. Or over USB: `Q1` finds out by itself, `Q3` for a VF 3, `Q7` for a VF 6 or VF 7, `Q0` for off. `q` shows the battery
in %, the kilometres, and whether the car is on.

- **While it is on the board sends frames to the car**: one question a second, a few fixed ones, all "read data by
  identifier". They change nothing in the car.
- **Only while parked, with the car on.** When the car is not on for a minute, or does not answer, the board stops asking, so
  that it does not keep the car awake. Plug it in again to go on.
- `Q1` goes by which computer of the car answers; it does not read the VIN. It cannot tell a VF 6 from a VF 7, and another
  VinFast can be taken for one of them.
- Pick the right car. Do not turn it on in a car of another make.
- The battery can differ a little from the cluster. The code is `firmware/main/car.c`.
- **This firmware has not run in a car yet.** The VF 6 is read like a VF 7, and was not compared with its cluster either.

## Look at the bus over USB

Linux, with `can-utils` (500 kbit/s is `-s6`):

```sh
sudo slcand -o -c -s6 /dev/ttyACM0 can0
sudo ip link set can0 up
candump -t a can0
```

Any system, with Python:

```sh
pip install "python-can[serial,viewer]"
python -m can.viewer -i slcan -c /dev/ttyACM0 -b 500000
```

By hand, in a serial terminal: type `i` and Enter (as CR) for a line about the state of the board, `O` to start, `C` to
stop.

| Command | Meaning |
|---|---|
| `S0` .. `S8` | bitrate: 10, 20, 50, 100, 125, 250, 500, 800, 1000 kbit/s; only while closed and with no car picked; kept without power |
| `O`, `L` | start; both only listen |
| `C` | stop |
| `Z0`, `Z1` | without, with a time stamp: 4 hex digits, ms, from 0 again every minute |
| `V`, `N`, `F` | version, serial number, flags (always 0) |
| `i` | state for people: received, dropped, bus errors, 12 V |
| `t`, `T`, `r`, `R` | **refused** (answer BEL): no frame from the PC is ever sent |

## Limits

- A full USB or Bluetooth link loses frames. USB counts them (`i`); Bluetooth does not.
- Classic CAN only. The ESP32-C3 has no CAN FD.
