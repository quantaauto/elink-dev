# Safety and responsibility

**QUANTA sells the hardware only.** The firmware here is a free sample, provided as is, **without any warranty**. Plugging the
board into a car, turning on the questions to the car, and flashing or changing the firmware are your decisions, and **you are
responsible** for the result: damage, faults, accidents, a lost warranty of the car.

QUANTA answers for defects of the board as delivered. A board damaged by your own firmware, wrong wiring or a changed circuit
is not covered.

A CAN bus connects the parts of a car that steer, brake and drive it. A wrong frame at the wrong moment can hurt people.

**What this firmware does by default.** It runs the CAN controller in listen-only mode and does not connect it to the transmit pin.
That pin is held high, the state in which the transceiver leaves the bus alone. The SLCAN commands that send are refused.

**With a car picked** (`Q1`, `Q3`, `Q7`, or in an app) it is no longer listen-only: it sends one question a second to the car, a few fixed ones, all "read data
by identifier". They are not meant to change anything, but it is still a transmission on the car's bus, not approved by the maker
of the car. Use it only while parked, with the right car picked. `Q0` turns it off.

**What it cannot do.** The board itself has no lock against transmitting. Change the firmware and it can send. The
listen-only behaviour is a property of this code, not of the hardware.

**If you change it:**

- Try everything on a bench first, with a CAN bus of your own.
- Do not transmit on a car that moves, or on a car that is not yours.
- Your changes are your responsibility: damage, faults, and the warranty of the car.

**In the car:**

- Plug it in and look at it while parked. Do not use it while you drive.
- Unplug it when you leave: it does not sleep and slowly drains the 12 V battery.
- Unplug it before the car goes to a workshop.
- If a warning appears on the dashboard, unplug it.

**Privacy.** Recordings of a CAN bus can contain the vehicle identification number and where and how the car was driven.
Look before you share one. Bluetooth pairing needs no code: anyone close to the powered board can
pair with it, see the data and pick a car. One more reason to unplug it.
