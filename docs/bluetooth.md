# Bluetooth

Name `eLink-Dev-XXXX`. One connection at a time. All numbers are little endian.

| | UUID | |
|---|---|---|
| Service | `a6da8000-9898-4869-b65a-1685d87968d4` | in the advertising data |
| Frames | `a6da8001-9898-4869-b65a-1685d87968d4` | notify |
| Status | `a6da8002-9898-4869-b65a-1685d87968d4` | read |

Both need an encrypted link. The phone or computer pairs by itself at the first read, without a code ("Just Works").

## Frames

A notification holds one or more whole records, sent at least every 50 ms while there are frames.

| Bytes | What |
|---|---|
| 4 | time in ms since the start of the board |
| 4 | identifier; bit 31 set: 29-bit identifier; bit 30 set: remote frame |
| 1 | length, 0 to 8 |
| length | data; none in a remote frame |

Bit 29 of the identifier is always 0. The time starts again from 0 after about 49 days.

With the smallest Bluetooth packet (MTU 23) one record fits. Ask for an MTU of 247 where the system lets you.

## Status

| Bytes | What |
|---|---|
| 2 | version of this format: 1 |
| 2 | 12 V of the car in mV, 0 = not measured |
| 4 | bitrate in bit/s |
| 4 | frames received |
| 4 | frames dropped in the board |
| 4 | bus errors |

The counters run since the start of the board; bus errors start again when the bitrate changes. Refuse a version you do not
know; a later one of version 1 may be longer.

The bitrate cannot be set over Bluetooth, except by picking a car. Set it once over USB (`S0` .. `S8`): the board keeps it.

## Car values

`a6da8003-9898-4869-b65a-1685d87968d4`, read, write, encrypted.

**Write** one byte to pick the car: 0 none, 1 = find it, 3 = VF 3, 7 = VF 6 or VF 7. The board keeps it, sets the bitrate to 500 kbit/s and
starts to ask the car. Tell the user before you write 1, 3 or 7 that the board will then send questions to the car. **Read**:

| Bytes | What |
|---|---|
| 2 | version of this format: 1 |
| 1 | the car that is read: 0 none, 1 not found yet, 3 = VF 3, 7 = VF 6 or VF 7 |
| 1 | state: 0 off, 1 checking, 2 asking, 3 stopped: car not on, 4 stopped: no answer, 5 stopped: wrong bus, 6 finding the car |
| 1 | power: 0 off, 1 accessory, 2 on, 0xFF unknown |
| 1 | what the user picked: 0, 1, 3 or 7 |
| 2 | battery in 0.1 %, 0xFFFF unknown |
| 4 | kilometres, 0xFFFFFFFF unknown |

In the states 3 to 5 the values are the last ones, not the current ones.
