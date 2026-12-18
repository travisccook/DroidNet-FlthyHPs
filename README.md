# DroidNet-FlthyHPs

Firmware that runs your droid's three holoprojectors: the lights inside them and the servos that move them.

It is built on [FlthyHPs](https://github.com/ryan-sondgeroth/FlthyHPs) by **Ryan Sondgeroth (FlthyMcNsty)**. The twitches,
the Leia effect and the commands are his work. Please visit his project and support it.

> **Made for the DroidNet Signal Booster. Not intended for standalone use.** You set it up and control it from the
> [DroidNet Signal Booster](https://github.com/travisccook/DroidNetSignalBooster-releases), a Raspberry Pi in your droid.
> If you don't use one, use Ryan's [original FlthyHPs](https://github.com/ryan-sondgeroth/FlthyHPs) instead.

DroidNet is a collection of droid projects. The Signal Booster is one of them, and so is this firmware.

## What you get

- **Everything FlthyHPs does:** random twitches, the Leia hologram effect, colors, rainbow and preset positions.
- **Aim a holo with your controller.** Hold L1 on the dome controller and move the stick, and the front holo follows.
- **Calibrate from a web page.** Move each holo with sliders until it points the right way, then save. No code to edit.
- **Lights that follow the music** when the Signal Booster plays a show.
- **No wires to the rest of the droid for commands.** The recommended board gets them by radio, and its updates too.

## Which board?

| Board | Use it if | Good to know |
| --- | --- | --- |
| **Adafruit QT Py ESP32-S3** (product 5700) | You are setting this up now. **Recommended.** | Gets its commands and updates by radio. This is the one in our droid |
| Arduino Mega | You already run your holos from a Mega | Needs a serial wire from a WCB |
| Arduino Pro Mini | You want to keep the Pro Mini in your Flthy BreakOut | Needs a serial wire from a WCB. No music lighting and no web page calibration |

**We run this in our own droid.** Every droid is different, so your mileage may vary. It comes with no warranty, and you
use it at your own risk.

The rest of this page is for the QT Py. For a Mega, see [`firmware/README.md`](firmware/README.md).

## What you need

- A **DroidNet Signal Booster** with the **Flthy** tab. Release 3.0.0 doesn't have it yet; it comes in a later release.
- At least one **[WCB](https://github.com/greghulette/Wireless_Communication_Board-WCB/wiki)** (Wireless Communication
  Board) connected to the Signal Booster by USB, on WCB firmware 6.0 or later.
- An **Adafruit QT Py ESP32-S3**, product 5700. The similar 5426 won't work.
- Ryan's **Flthy BreakOut v2.1** board, or your own wiring.
- An **Adafruit PCA9685** 16-channel servo board, and two servos for each holo.
- A **7-LED NeoPixel jewel** for each holo.
- A computer with **[PlatformIO](https://platformio.org/platformio-ide)** for the first install.
- For controller aiming: [DroidNet-SHADOW-C2B5](https://github.com/travisccook/DroidNet-SHADOW-C2B5) on your main controller.

## Set it up

### 1. Put your droid's radio settings in

The board has to know your WCBs' radio settings. Copy `include/mesh_config.example.h` to a new file,
`include/mesh_config.h`, and open the new file.

Send `?BACKUP` to one of your WCBs, from the Signal Booster's **WCB** tab. It lists the WCB's settings. Copy these:

| In the list | Goes into |
| --- | --- |
| `?MAC,2,D3` | `MESH_MAC_OCT2`, written as `0xD3` |
| `?MAC,3,3B` | `MESH_MAC_OCT3`, written as `0x3B` |
| `?EPASS,...` | `MESH_PASSWORD`, inside the quotes |
| `?WCBQ,8` | `MESH_WCB_QUANTITY`, the number |

Your values will differ from these examples. Then choose `MESH_DEVICE_ID`: a number from 1 up to that quantity that **no
other board uses**.

> **Don't type `?WCBQ` by itself.** It looks like a question, but it can set your WCB's board count to 0.

Your password is now in that file, and in the firmware you build from it. Don't share either one.

### 2. Install the firmware

Do this before the board goes into the droid. Plug the QT Py into your computer by USB, open a terminal in this folder
and run:

```bash
pio run -e FlthyHPs-qtpys3 -t upload
```

### 3. Wire it

**Turn the droid off first.** Follow the [wiring guide](docs/hardware/flthy-breakout-qtpy-socket.md), which has a diagram
and covers every connection. Two mistakes can damage the QT Py:

- **Never put 5 V on the servo board's `VCC` pin.** It takes 3.3 V from the QT Py. Only `V+`, the servo power, gets 5 V.
- **Leave the QT Py's `5V` and `A3` pins out of the socket.**

### 4. Check that it joined

Turn the droid on and send `?WDP,LIST` to a WCB. `FlthyHPs` should be in the list. Then send `;W6,F0055`, with your own
device ID in place of the 6. The front holo should turn blue. Send `;W6,S5` to go back to normal.

### 5. Calibrate

In the Signal Booster, turn on **Config → Optional Features → Flthy Holoprojectors**, choose **on the mesh** and enter
your device ID. In the **Flthy** tab, pick a position, move the sliders until the holo points the right way, and save.
Start with Center. **Move in small steps:** a servo pushed against the holo's housing buzzes and can overheat.

### 6. Aim with your controller (optional)

Follow the [holo aim guide](https://github.com/travisccook/DroidNet-SHADOW-C2B5/blob/main/WIPDocs/HOLO_AIM_ENABLE_GUIDE.md)
in DroidNet-SHADOW-C2B5. If the holo goes the wrong way, tick a swap box in the Flthy tab.

## Useful commands

Send these through a WCB, with `;W6,` (your device ID) in front, or save them as buttons in the Signal Booster.

| Command | What happens |
| --- | --- |
| `S1` | Leia: the front holo points down and plays the hologram effect |
| `A006` | Rainbow on all holos |
| `A0055` | All holos solid blue |
| `F1011` | Front holo to its center position |
| `A198` / `A199` | Stop / start the random movement |
| `HAB128` | Brightness for all holos, 1 to 255 |
| `S4` | Lights off, and no random movement or lights |
| `S5` | Back to normal |

The first letter picks the holo: `F` front, `R` rear, `T` top, `A` all. Add `|25` to run a light effect for 25 seconds.
The full list is at the top of [`src/main.cpp`](src/main.cpp) and in Ryan's manual.

## If something isn't right

| What you see | What to try |
| --- | --- |
| The board isn't in `?WDP,LIST` | Check the settings in step 1, above all the password and that no other board has the same device ID. After a USB install, unplug the board and plug it in again. |
| It is listed but ignores commands | Every WCB needs checksums on: its `?BACKUP` list should show `?ETM,CHKSM,ON`. |
| Lights work, servos don't | Check the servo board's 5 V on `V+`, 3.3 V on `VCC`, and the two data wires. |
| The holo moves while you calibrate | Turn the random movement off in the Flthy tab, or send `A198`. |
| Servos hum when still | The optional `OE` wire lets the board switch them off between moves. See the wiring guide. |
| The holo sags while you calibrate | Update the board. Versions before `9d35f9d` cut the servo power too early. |

Still stuck? [Open an issue](https://github.com/travisccook/DroidNet-FlthyHPs/issues) and say which board you have and what
you see.

**Going back:** install Ryan's original firmware on an Arduino. It doesn't run on the QT Py.

## Digging deeper

- [Wiring guide](docs/hardware/flthy-breakout-qtpy-socket.md): the QT Py in the Flthy BreakOut
- [First power-up checklist](docs/hardware/esp32-bench-checklist.md)
- [Technical reference](docs/TECHNICAL_REFERENCE.md): every command in detail, updates by radio, the builds and the tests
- [Developer notes](DROIDNET_FORK.md)

## License

The parts we added are [MIT licensed](LICENSE-DroidNet-Contract). The servo library is
[GPL 3.0 or later](lib/Servos/LICENSE). Ryan's repository doesn't state a license for FlthyHPs, so ask him before you use
his work in something of your own, above all something you sell. It comes without any warranty.

## Credits

- **Ryan Sondgeroth** (FlthyMcNsty): FlthyHPs: the firmware, the command language, the twitch
  system, the manual. All of it.
- **LostRebel** and **Knightshade**: significant input on both the general functions of the system
  and the code (credited by Ryan).
- **skelmir**: bug fix identified in v1.7 (credited by Ryan).
- **IOIIOOO (Jason Cross)**: the custom "off colors" feature in v1.8 (credited by Ryan).
- **Graham Short** ("Big Happy Dude"): the SlowServo / Servos library, (c) 2013, GPL-3.0-or-later.
- **Adafruit**: the NeoPixel and PWM Servo Driver libraries.
- **Travis Cook**: the DroidNet additions.
