![QUANTA eLink Dev: plug in, see the data, write your firmware](docs/images/banner-en.png)

# QUANTA eLink Dev

Plug it into the car and see its data on a phone or a computer. If you like, write your own software for it.

### 👉 [Start here: quanta.anyware.vn/dev](https://quanta.anyware.vn/dev/)

No board yet? The page has a demo. · [Tiếng Việt](README.md)

> **Draft:** not tried on a real board or in a car yet.

## 1. See the data of the car

1. Park. Plug the board into the OBD-II port under the dashboard. Turn the car on.
2. Open the [eLink Dev page](https://quanta.anyware.vn/dev/) in **Chrome**, on a computer or an Android phone.
3. Press **Connect by Bluetooth** and pick **eLink-Dev**.
4. Press **Find my car** to see the battery and the kilometres (VF 3, VF 6, VF 7).

![The data page](docs/images/viewer.png)

*The numbers in the picture are made up.*

## 2. Flash firmware

Firmware is the software inside the board. Flash it from the web, **nothing to install**.

1. Take the board out of the car and plug it into a **computer** with a USB cable.
2. Open the [flashing page](https://quanta.anyware.vn/dev/flash) in **Chrome**.
3. Press **Flash my own file** and choose a `.bin` file.
4. Tick **My board is an eLink Dev**, press **Flash this file**, pick the port **USB JTAG/serial**.

## 3. Write your own

You need not be a good programmer. Download the repository, open it with an AI coding tool (Claude Code, Cursor, Copilot…) and say
what you want, for example:

> *"Install what is needed, then make the light on the board blink whenever there is data."*

The repository tells the AI about the board. To build it by hand: [see here](docs/flashing.md).

## Common questions

| What | Do this |
|---|---|
| Connected, but the table is empty | normal, many cars only answer when asked; press **Find my car** |
| The computer does not see the board | try another USB cable, many only charge |
| Still nothing | unplug, hold **BOOT** on the board, plug in, let go |
| Flashed the wrong file | just flash another one |
| On an iPhone | the web page only runs the demo there, use another device |

## Three things to remember

1. **Unplug it when you leave the car**, or it slowly drains the battery.
2. **Use it only while parked.**
3. **QUANTA sells the hardware only.** The software is a free sample; using it in a car is your own responsibility. [More](SAFETY.md)

---

**For technical people:** [USB and commands](docs/usage.md) · [Bluetooth](docs/bluetooth.md) · [hardware](docs/hardware.md) ·
[rescue](docs/flashing.md) · [notes for AI](AGENTS.md)

This is not the normal eLink: that one is locked and cannot take this firmware. The code is under [Apache-2.0](LICENSE); names, logos and
pictures belong to QUANTA. Not a VinFast product.
