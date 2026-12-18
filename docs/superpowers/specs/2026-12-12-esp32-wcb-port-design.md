# Flthy HPs on an ESP32, controlled over the WCB mesh: design

Date: 2026-12-12 · Status: draft, not started

## Goal

Replace the Arduino Pro Mini in the droid with a small ESP32-S3 board that takes commands **only from the WCB ESP-NOW
mesh**, so no serial line has to run to the holoprojectors. It must drive the same three NeoPixel jewels and
the same six servos through the **existing PCA9685 board and wiring**, and keep everything this fork
adds today: the command language, the twitch system, and the DroidNet contract layer.

## Non-goals

- Joystick aim (the holo follows the SHADOW stick). It has its own spec,
  `2026-12-12-holo-joystick-follow-design.md`, for later; this port only leaves room for it.
- Commands over I2C (the existing address-0x19 slave mode) or over a wired serial line. USB serial stays
  for debug and flashing only.
- Driving servos straight from ESP32 pins. The PCA9685 stays.
- Updating firmware over Wi-Fi. That would mean joining an access point, which conflicts with ESP-NOW;
  WCB_Client's raw-packet hook leaves the door open for a mesh-based update later.
- Any change to the WCB firmware.

## Prior art and why we don't start from it

Greg Hulette's `HP_Controller` (github.com/greghulette/Arduino-Code, `HP_Controller/`) is an ESP32 Flthy
derivative. It keeps Flthy's command vocabulary but:

- runs on Greg's own ETM ESP-NOW network (`ETM_Droid.h`: his own MAC table, password and packet layout), not
  the WCB mesh;
- replaces Flthy's LED and servo code with ReelTwo `HoloLights` and `ServoDispatchPCA9685`, so it has none
  of this fork's contract layer, effects or fixes;
- joins a Wi-Fi access point to do over-the-air updates.

We use it as a reference for ESP32 wiring only. One field data point from Greg: he drives the jewels from
3.3 V ESP32 pins with **no level shifter** and has no problems.

The mesh side comes from Greg's **WCB_Client** library (github.com/greghulette/WCBClient, v1.20.0 at time
of writing). It lets any ESP32 join a WCB network as a full peer.

## Hardware

### Board: Adafruit QT Py ESP32-S3, 4 MB flash, 2 MB PSRAM (Adafruit #5700)

- 21.6 × 17.8 mm. Same footprint and pinout as the Seeed XIAO.
- **Changed on 2026-12-12 from #5426** (8 MB flash, no PSRAM). Adafruit had only two #5426 left, and those go
  to the front and rear PSIs so that both run the same firmware file. Nothing here needs the PSRAM.
- Size, header pins and GPIO numbers are the same on both versions, so wiring doesn't change. Only the
  PlatformIO `board` setting does. Don't flash a build for one version onto the other.
- 4 MB is enough. The build uses the `min_spiffs` partition table: two 1,920 KB OTA app slots and no factory
  partition (see "OTA updates"). The image is about 1,040 KB, 53% of a slot.
- Adafruit showed 8 of #5700 in stock on 2026-12-12; confirm on adafruit.com before ordering.
- Same size alternative: **Seeed XIAO ESP32-S3**. Larger alternative: a Feather-format ESP32-S3.
- Keep all pin choices in one header file so changing boards means editing only that file.

### Footprint compared with what it replaces

| Board | Size (mm) | Area (mm²) |
|---|---|---|
| Arduino Pro Mini (**installed today**) | ~33 × 18 | ~595 |
| Arduino Mega ADK (this fork's AVR build target) | 101.6 × 53.3 | ~5,400 |
| QT Py ESP32-S3 | 21.7 × 17.8 | ~386, **about 65% of the Pro Mini** |
| PCA9685 board (unchanged, stays) | 62.5 × 25.4 | ~1,590 |

Against the Pro Mini that is actually installed, the QT Py is about two-thirds of the area: slightly
narrower and noticeably shorter. Height is 5.7 mm before headers.

### Pin map (QT Py ESP32-S3)

**Changed on 2026-12-18:** the QT Py goes into the Pro Mini socket of Ryan Sondgeroth's Flthy BreakOut v2.1
instead of being wired to the PCA9685 by hand. Each pin is chosen by the socket pin it lands on. Guide and
wiring: `docs/hardware/flthy-breakout-qtpy-socket.md` (traced from the board's Eagle file) and its diagram
`docs/hardware/flthy-breakout-qtpy-socket.html`. The pins are in `src/board/pins_qtpys3.h`.

GPIO numbers are from the Arduino-ESP32 core's `variants/adafruit_qtpy_esp32s3_n4r2/pins_arduino.h`.

| Function | Pin label | GPIO | Socket pin it lands on | Was on Pro Mini |
|---|---|---|---|---|
| Front jewel data | SDA | 7 | 2 | 2 |
| Rear jewel data | SCL | 6 | 3 | 3 |
| Top jewel data | TX | 5 | 4 | 4 |
| I2C SDA → PCA9685 | MI | 37 | A3, jumper to A4 | A4 |
| I2C SCL → PCA9685 | SCK | 36 | A2, jumper to A5 | A5 |
| PCA9685 OE | RX | 16 | A1, jumper to 10 (optional) | 10 |
| RC input (optional) | A0 | 18 | TX, jumper from 9 | 9 |
| **Never driven** | A3 | 8 | GND | — |
| Unused | A1, A2, MO | 17, 9, 35 | RX, RST, VCC | — |
| Status LED | onboard NeoPixel | 39 (power on 38) | — | 13 |

- None of these pins is a boot-strapping pin on the S3 (the strapping pins are 0, 3, 45 and 46).
- **GPIO 8 sits on a ground pin of the socket.** `pins_qtpys3.h` stops the build if any function is set to it.
- **I2C is on MI/SCK, set with `Wire.setPins(37, 36)` before the bus starts.** The QT Py's own SDA/SCL pins
  land on the jewel sockets. The vendored `Servos` library builds `Adafruit_PWMServoDriver(addr)`, which
  always uses `Wire` and calls `Wire.begin()` itself; with the pins set first, that begin reuses them. The
  STEMMA QT plug is a separate bus (`Wire1`, GPIO 41/40) and is not used.
- The first pin map (jewels on A0–A2, OE on A3, RC on RX, I2C on SDA/SCL, all hand-wired) was never built
  into a released image.

### Electrical

- **Jewel data: direct 3.3 V, no level shifter.** If a jewel flickers or shows wrong colors, the
  fallback is one diode in the jewels' 5 V supply wire. It lowers their supply to about 4.3 V, so 3.3 V
  data clears the input threshold. Use **one 1N4001 per jewel** (Adafruit #755, 10-pack): each jewel
  draws at most about 420 mA at full white, well inside the 1N4001's 1 A rating. A single shared diode
  would carry up to about 1.3 A and would need a 1N5400-class part.
- **PCA9685 logic power (VCC) from the QT Py's 3V pin.** The board pulls I2C up to VCC, so VCC at 5 V
  would put 5 V on the ESP32's pins. On the breakout the servo header's Vcc is the 5 V rail, so that wire
  comes out of the 6-pin cable. Servo power stays on the separate V+ terminal, as today.
- **Board power.** Adafruit says that feeding the 5V pin from an outside supply needs a series diode,
  anode to supply and cathode to the 5V pin. Two cleaner options to check on the bench:
  - Use the BAT pads, which take 3–6 V and already have diode protection.
  - Feed it through the USB-C port.

  Whichever is used, check whether the board can stay powered by the droid while USB is plugged in for
  debugging.
- **Power budget.** The 3.3 V regulator gives 600 mA peak. Radio peaks plus PCA9685 logic leave plenty of
  margin. Expect the board to run warm, because the radio stays on to receive mesh traffic. One
  CircuitPython report measured about 140 mA and a hot regulator at idle. Make sure there is some airflow
  around it.
- **Mounting.** The QT Py has **no mounting holes**. Solder it to a small perfboard with screw holes, or
  hold it in a printed clip. Don't rely on tape alone in a droid that moves.

## Firmware

### Build

**Two builds are maintained from here on**, both from one `src/main.cpp` with `#if` on the target:

| Env | Board | What it carries |
|---|---|---|
| `FlthyHPs-qtpys3` (new) | QT Py ESP32-S3 | Everything: native sequences, twitch, the full contract layer, WCB mesh intake, and later the joystick aim |
| `FlthyHPs-promini` (replaces the Mega env) | Arduino Pro Mini (ATmega328P, the board installed today) | A **stripped-down** build that fits. Serial and I2C intake as today, no mesh |

The current `FlthyHPs` env targets a Mega ADK that no droid here uses, so it's retired once the Pro Mini
env builds. Nothing has ever been flashed from it.

**Status 2026-12-12:** `FlthyHPs-promini` builds and fits (20,536 B of flash, 1,273 B of static RAM,
stack bound 146 B). Measured, the contract layer can't fit: its score buffer is 2,112 B, more than the
part's SRAM. So the Pro Mini build has no contract layer (`src/contract/contract_stub.h`) and drops
`droidnet.contract` from its WDP caps. The Mega env is **not retired yet**: its name is wired into CI,
`firmware/build-image.sh`, run.sh stage 7 and `avr_identity.sh`, so retiring it is a separate change.

**What the Pro Mini build must fit:** 32 KB of flash, less the bootloader (2 KB with the stock Pro Mini
bootloader, 0.5 KB with Optiboot), and 2 KB of SRAM. Today's build needs 32,826 B of flash and 2,332 B of
SRAM, so it's over on both. Targets: flash under the usable limit with some margin, and static RAM low
enough to leave at least about 500 B for the stack (the measured worst case is 386 B). What gets cut is
decided by measuring what's large, not by guessing. The likely candidates are the contract effects the Pro
Mini doesn't need and the 96-byte line buffer. Cuts are `#if`'d out on the Pro Mini only and never change
behavior on the ESP32 build.

The ESP32 env:

- New PlatformIO env `FlthyHPs-qtpys3`.
  - `platform = espressif32` on an Arduino-ESP32 3.x core (WCB_Client needs the 3.x core).
  - `board = adafruit_qtpy_esp32s3_n4r2`.
- **Set `-DARDUINO_USB_CDC_ON_BOOT=1` explicitly.** The core's board definition has a menu default that
  differs from its build default. The RSeries S3 env was caught by exactly this: without the flag,
  `Serial` lands on UART0 and the board looks dead over USB.
- Dependencies: WCB_Client (pin a version), Adafruit NeoPixel, Adafruit PWM Servo Driver. The vendored
  `lib/Servos` stays.
- `#if` on the target in `main.cpp` keeps both envs building from one source file.

### Command intake

- `WCB_Client wcb(MAC_OCT2, MAC_OCT3, PASSWORD, WCB_QUANTITY, DEVICE_ID, onWcbCommand)` is set up in
  `setup()`, and `wcb.update()` is called every pass through `loop()`.
- **Threading.** WCB_Client calls the command callback from the **Wi-Fi receive task** (from
  `_handleReceive`, which runs inside the ESP-NOW receive callback), not the loop task. The callback must
  not touch `inputString`, a non-thread-safe `String`.
  - `onWcbCommand` copies the line into a small fixed ring buffer of `INPUTBUFFERLEN` slots, guarded by a
    spinlock, and returns.
  - `loop()` takes one line at a time and feeds it to the existing parser through the same path
    `serialEvent()` uses: fill `inputString`, set `stringComplete`. Everything after that is unchanged.
- **Line length.** WCB mesh commands can be up to 200 bytes, and the fork's buffer is `INPUTBUFFERLEN`
  (96). Keep the existing policy for lines that are too long: drop the trailing bytes and never wrap.
- **Prefix handling.** Decide on the bench exactly what text reaches the callback when a WCB stored
  command targets this board, for example whether a leading `;` or `:H` survives. Then strip only what is
  needed.
- **Removed on this target:** `Wire.begin(I2CADDRESS)` slave mode and `i2cEvent`. `Wire.begin()` runs as
  master only. `serialEvent()` command input is off, but USB `Serial` keeps printing debug output.
- **Network settings** (oct2, oct3, password, quantity, device ID) are compile-time defines in the first
  version, read from any WCB's `?BACKUP` (never a bare `?WCBQ`: it can store 0 boards). Saving them in NVS can come later.
- `wcb.setIdentity(...)` makes the board show up in `?WDP,LIST` and the config tool by name and firmware
  version.

### What doesn't change

- Every native sequence, the twitch system, the contract layer (`src/contract/`), and the `Servos`/
  PCA9685 movement path.
- `PROGMEM`/`pgm_read_word` do nothing on ESP32, so they need no change.
- The contract layer was already written to work with both 16-bit and 32-bit `int`, and is tested on the
  host at 32-bit.

## OTA updates through the SignalBooster (designed, not built)

Requirement (2026-12-12): after the first USB flash, the board can be updated from the DroidNet SignalBooster
without opening the dome.

### Transport: the WCB's own ESP-NOW relay OTA

Decided 2026-12-12: the WCB firmware relay, over HoloLifter's Wi-Fi maintenance mode.

- The board implements the **target side** of the WCB relay OTA protocol, byte-for-byte the same as the WCB:
  - packet types OTA_BEGIN 20, DATA 21, ACK 22, END 23, ABORT 24;
  - a 55-byte control struct and a 243-byte data struct carrying 192 firmware bytes each.
- A relay WCB sends the frames when it gets `?OTA,BEGIN|DATA|END|ABORT` lines on its USB serial. The Booster
  already owns that serial line, so no WCB change is needed.
- Port it from Greg's NaviCore `navicore_ota.h` (MIT; keep the attribution). NaviCore runs exactly this
  protocol on top of WCB_Client's `onRawPacket` / `sendRawPacket`.
- Rejected alternative: the HoloLifter/HoloFan Wi-Fi maintenance mode (`docs/MAINTENANCE_API.md` in
  DroidNet-HoloLifter). It needs Wi-Fi credentials on the board, takes the board off the mesh, and needs an
  access point reachable through the aluminum dome. The relay keeps everything on the mesh.

### Rules for the firmware side

- **Never touch flash in the radio callback.** `esp_ota_begin` erases the whole slot and blocks for seconds.
  The raw-packet hook only enqueues; `loop()` drains and runs the handlers. This is the same hand-off
  pattern the command queue uses.
- **Guards at BEGIN:**
  - the chip family is 1 (ESP32-S3);
  - the image fits the inactive slot;
  - the password and the target ID match.
  Anything else is answered with a non-zero status and nothing is written.
- **Brick safety:** write only the inactive slot. `esp_ota_end` checks the image (magic and SHA-256) before
  the boot slot is switched. Any failure, abort or 30 s stall calls `esp_ota_abort`, and the board stays on
  its current firmware.
- **During a transfer:** turn the servos off (OE) and hold the lights. Run no sequences until the transfer
  ends or aborts.
- **Rollback:** follow HoloLifter 1.0.2. A new image has to hear the mesh within 30 s of booting, or it marks
  itself invalid and rolls back. First check how HoloLifter's build gets a bootloader with app rollback
  enabled; the stock Arduino bootloader doesn't have it.
- **Partition table:** `min_spiffs`, fixed before the first USB flash, because OTA can't change it. The
  board's default `tinyuf2` table has a UF2 factory partition. The Booster's flasher blanks otadata on every
  flash, and with that table a blank otadata boots the factory partition, not this firmware.

### Booster side (DroidNetSignalBooster, separate plan)

- **Not part of the WCB Wizard, and not built on it.** The Wizard is a straight port of Greg's WCB
  management and stays unmodified. It isn't extended to update other nodes. HoloLifter updates don't go
  through it either.
- A Booster feature of its own, "Update a mesh node", server-side in the Booster:
  - Input: a device ID, a relay WCB, and a .bin with its manifest (size and SHA-256, as in HoloLifter's
    `release/`).
  - It writes the `?OTA,BEGIN|DATA|END|ABORT` lines to the relay WCB's serial port itself, ACK-paced. Those
    commands belong to the WCB firmware, not the Wizard.
  - It refuses a .bin whose chip family or size doesn't match.
- This firmware's release step writes `firmware.bin` plus that manifest.

### Open

- Transfer time for about 1 MB at 192 bytes a frame: minutes, to be measured on the bench.

## Checks

- `test/host/run.sh` stays green. Add an ESP32 cross-compile stage next to the AVR one.
- Host test for the ring buffer that carries commands from the receive task to the loop: fills,
  overflows, drops long lines, preserves order.
- Size guard on the Pro Mini env: the build fails if flash or static RAM goes over its target, and the
  static stack check (`test/host/stack_report.py`) is re-run against the Pro Mini's 2 KB.
- `test/host/run.sh` cross-compiles both envs.
- Bench checklist, which needs hardware:
  1. Boots, and USB serial output appears.
  2. Joins the mesh and appears in `?WDP,LIST`.
  3. `F0011`-style commands from a WCB run.
  4. All three jewels light correctly on 3.3 V data.
  5. Servos move through the PCA9685, and OE cuts them off after a move.
  6. Contract-mode show runs.
  7. The board survives a WCB channel move.

## Open questions

1. WCB firmware: is every WCB on 6.0 or later? WCB_Client needs that.
2. Which slot does the board take: a number up to `wcb_quantity`, or special slot 20 (which needs
   `?SPECIAL,ON` on the WCBs)?
3. ~~Which controller is installed?~~ **Answered: an Arduino Pro Mini.** The QT Py is about 65% of
   its area. Note that this fork's AVR build (about 32.5 KB, for the Mega ADK) does not fit the Pro Mini's
   32 KB of flash, so the ESP32 env is the first build of this fork that targets the installed droid.
4. Is RC input used? If not, drop it.
5. Board power: BAT pads, USB-C, or 5V pin with a diode. Decide on the bench. (In the breakout socket the 5V pin
   must not be fitted: it lands on RAW, the 5 V rail.)
