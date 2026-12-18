# A QT Py ESP32-S3 in the Flthy BreakOut socket

**Not built or tested.** These notes come from the board file and the source code only. Diagram:
[`flthy-breakout-qtpy-socket.html`](flthy-breakout-qtpy-socket.html), drawn to scale from the board file.

This is an alternative to the wiring in `qtpy-esp32s3-pinout.html`. The QT Py goes into the Pro Mini socket of
Ryan Sondgeroth's Flthy BreakOut, as the PSI Pro mod puts it into the Pro Micro socket. That keeps the
breakout's jewel headers, screw-terminal power, servo header and mounting. It still needs a few wires, and a pin
map of its own. **Today's `FlthyHPs-qtpys3` image must not go in this socket:** it drives GPIO 8 as OE, and here
GPIO 8 sits on a ground pin.

## Source

The Flthy BreakOut v2.1 Eagle board file (Eagle 7.3, "Ryan Sondgeroth, 2016"), shared by its author on OSH Park:
<https://oshpark.com/shared_projects/EGLjaD6I>. No licence is given, so the file isn't kept here. Every net
below was traced from its copper. Nothing was found for v1 or v2, or a schematic; 2geekswebdesign.com returned 503
when it was tried (2026-12-17).

## What the board is

- 40.2 × 52.4 mm, two layers, no parts other than headers and a 5 mm screw terminal. No regulator, no resistors.
- **Pro Mini socket:** two rows of 12 at 0.6" (the QT Py's row spacing). TX, RX, RST, GND, 2 to 9 on one row,
  RAW, GND, RST, VCC, A3 to A0, 13 to 10 on the other. TX and RAW are at the screw-terminal end.
- **The 5 V terminal goes straight to RAW**, and to every V pin: the jewel and analog/digital headers, both I2C
  headers, and the servo header's Vcc and V.
- **The socket's RST and VCC pins go nowhere.**
- **Servo header**, 6 pins: G, OE (pin 10), C (A5), D (A4), Vcc (5 V), V (5 V).
- **A4/A5** go to two inner socket pads, a two-pin header at the pin 10 end, the servo header and both I2C
  headers.
- **Headers with S/V/G:** 2 to 9 (the jewels use 2, 3 and 4), 10 to 13, A0 to A3. Each S pin is joined only to its
  socket pin, and pin 10's also to the servo header's OE.

## Where each QT Py pin lands

QT Py face up, its USB-C at the screw-terminal end. If the power column lands on the other row, mount it face
down: that swaps the columns and keeps the USB end.

| QT Py pin | Socket | Fit | Job |
| --- | --- | --- | --- |
| A0 · 18 | TX | may | none; unplug the serial cable |
| A1 · 17 | RX | may | none; unplug the serial cable |
| A2 · 9 | RST | may | none; RST goes nowhere |
| A3 · 8 | GND | **no** | it would short to ground |
| SDA · 7 | 2 | yes | front jewel data |
| SCL · 6 | 3 | yes | rear jewel data |
| TX · 5 | 4 | yes | top jewel data |
| 5V | RAW | **no** | power comes in by a wire, through a diode |
| GND | GND | yes | ground |
| 3V | RST | may | 3.3 V out to the PCA9685's VCC, by a wire |
| MO · 35 | VCC | may | none; VCC goes nowhere |
| MI · 37 | A3 | yes | I2C SDA, by a jumper to A4 |
| SCK · 36 | A2 | yes | I2C SCL, by a jumper to A5 |
| RX · 16 | A1 | yes | PCA9685 OE, by a jumper to 10 (optional) |

"May" means the socket pin under it goes nowhere, so it may be fitted only to hold the board.

## Wires to add

1. **SDA:** a jumper from the S pin of the A3 header to the A4 pin of the two-pin A4/A5 header.
2. **SCL:** a jumper from the S pin of the A2 header to the A5 pin.
3. **OE (optional):** a jumper from the S pin of the A1 header to the S pin of the 10 header.
4. **5 V:** from any V pin to the QT Py's 5V pin through a Schottky diode (1N5817), band toward the QT Py; or to
   the BAT pad with no diode, as in the PSI Pro's `docs/ESP32_SETUP.md`. Don't fit the 5V pin: RAW is the 5 V
   rail itself, and USB on the QT Py would feed the droid's 5 V.
5. **3.3 V for the PCA9685's logic:** take the Vcc wire out of the 6-pin servo cable and run a wire from the QT
   Py's 3V pin to the PCA9685's VCC. The Adafruit board pulls SDA and SCL up to its VCC, which on this header
   is 5 V. Servo power on V+ stays at 5 V.

Also unplug the serial header and anything on the two I2C headers: a MarcDuino there brings its own 5 V
pull-ups.

### The A0 to A3 headers are free

Nothing in Ryan's firmware or this fork uses them as inputs or outputs. The Pro Mini build only reads the empty A3
to seed `random()` (`src/main.cpp`, `src/wdp/wdp_fork.h`). On the ESP32 build `analogRead(3)` reads GPIO 3, which
isn't on a QT Py pin, and the ESP32 has a hardware random number generator. Unplug anything a previous owner put
on the A1, A2 or A3 headers.

### The OE jumper

OE switches all sixteen PCA9685 outputs on (low) or off (high). The firmware enables the outputs just before a
holoprojector servo moves and disables them once the move has had time to finish, so the servos go quiet between
moves (`OUTPUT_ENABLED_ON`, on the Pro Mini's pin 10). Pin 10 is the twelfth socket pin, past the QT Py's reach,
hence the jumper. Without it, Adafruit's board holds OE low itself: outputs stay on, servos hold position and may
hum, and moves work the same. That build would then set `OUTPUT_ENABLED_ON false`.

## Firmware pin map (sketch, not built)

A separate pin header and build, so today's `FlthyHPs-qtpys3` stays as it is.

```cpp
// QT Py ESP32-S3 in the Flthy BreakOut v2.1 Pro Mini socket
#define QTPY_PIN_JEWEL_FRONT  7  // SDA label, socket 2
#define QTPY_PIN_JEWEL_REAR   6  // SCL label, socket 3
#define QTPY_PIN_JEWEL_TOP    5  // TX label,  socket 4
#define QTPY_PIN_I2C_SDA     37  // MI,  socket A3, jumper to A4
#define QTPY_PIN_I2C_SCL     36  // SCK, socket A2, jumper to A5
#define QTPY_PIN_OE          16  // RX,  socket A1, jumper to 10
// GPIO 8 (A3) sits on GND: never drive it.
// main.cpp: Wire.begin(QTPY_PIN_I2C_SDA, QTPY_PIN_I2C_SCL);
```

## Check on the bench first

1. With no board in the socket, check the pin order against the drawing.
2. Measure RAW to GND: about 5 V. The socket's RST and VCC pins should read nothing.
3. The inner A4/A5 pads sit under the QT Py. If a socket strip is soldered there, take it out or tape it.
4. See whether a USB-C plug clears the screw terminal and the I2C headers. After the first flash, updates can go
   over the mesh.
5. All of this is v2.1. A v1 or v2 board needs its own check.
