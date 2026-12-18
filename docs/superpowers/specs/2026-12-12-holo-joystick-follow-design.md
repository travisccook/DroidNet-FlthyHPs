# Holoprojector follows the SHADOW joystick: design

Date: 2026-12-12, revised 2026-12-18 · Status: **built and host-tested on both sides. Never run on
hardware.** SHADOW ships with it switched off until its route is set (see "Turning it on").

## Goal

While the operator holds L1 on the dome controller, that controller's stick stops rotating the dome and
aims the front holoprojector live: the holo follows the stick. Releasing L1 gives the stick back to the
dome and the holo back to its normal twitch.

## What changed from the 2026-12-12 draft

- **Every build has it, not only the ESP32 one.** The aim command is native grammar in the common
  parser, so it reaches a Pro Mini or a Mega over serial or I2C the same way it reaches the QT Py over
  the mesh. The Pro Mini in the droid today can do it: the build grew by 1,224 B, to 21,754 B of its
  28,672 B limit. The ESP32 port is no longer a prerequisite.
- **Aim starts when the stick moves, not when L1 goes down.** Otherwise holding L1 and pressing a d-pad
  direction would put the holo on its preset and the next keep-alive would pull it back to Center.
- **A mapped button ends aim.** L1 + a direction, L3 or PS hands the holo to that combo's command.
- **The address is a route string, not a device ID**, because a serial-wired board needs `;W<n>;S<p>`.
- **The servo glides between positions** using the SlowServo library the firmware already has, in place
  of a new easing loop.
- **Two axes use all nine calibrated positions** (below). RC mode's mapping only uses two for one axis.
- 20 lines a second at most, not 25.

## How the operator uses it

SHADOW's default map already makes dome L1 the front holo's modifier, so this extends a pattern the
operator knows:

| Hold L1 and… | Result |
|---|---|
| press a d-pad direction | front holo jumps to that preset (as before) |
| click the stick (L3) | front holo recenters (as before) |
| **move the stick** | **front holo follows the stick (new)** |
| hold still | the dome stops, the holo stays where it is |

The stick's corners are the holo's corner positions; the middle is Center.

## The chain

```
PS3 dome controller stick (8-bit X and Y)
   │  Bluetooth, about 10 ms a report
SHADOW (Mega): L1 held, stick moved → "<route>F107XXXYYYS\r", at most 20 a second
   │  Serial1 → WCB 1 at 9600 baud: 18 bytes with a 6-character route, about 19 ms a line
WCB: routes it to the HP board (a serial port, or the mesh for the ESP32 build)
   │
HP board: newest position → the servo glides there over 60 ms
   │  I2C
PCA9685 (refreshes servos about 60 times a second) → front holo servos
```

**Delay:** an estimate of 40 to 70 ms from the stick to the servo starting to move, more if the board
hangs off a second 9600 baud serial port. Nothing has measured it.

**Link use:** 20 lines of 18 bytes is 360 of the link's 960 bytes a second, under 40%, and only while
the stick is moving. A still stick sends 4 lines a second.

## Message format

Two native servo functions, 07 and 08, in Flthy's `DT##` grammar (01 to 06, 98 and 99 are taken):

| Command | Meaning |
|---|---|
| `F107XXXYYYS` | Aim the front holo. `XXX` and `YYY` are the stick's X and Y, `000` to `255`, three digits each. 128 is the middle, X 0 is left, Y 0 is up. `S` is a rolling counter, `0` to `9`. |
| `F108` | Aim done: the holo stays where it is and goes back to the normal twitch. |

- `R` and `T` work the same way. `A`, `X`, `Y` and `Z` (several holos) are ignored for both commands.
- A line that isn't exactly this (another length, a value over 255, a character that is no digit, a
  `|<n>` suffix) does nothing at all.
- A board without this firmware (stock v1.81, or an older build of this fork) doesn't move, but it
  stores 7 as that holo's servo function, which holds the holo's auto twitch off until the next servo
  command for it. Flash the board before setting SHADOW's route.
- 11 characters, so it fits the I2C intake too (`MAXCOMMANDLENGTH` 12).

## SHADOW side

`lib/ShadowMap/src/sm_holo_aim.*` (`sm::HoloAim`, no Arduino in it) and a few lines in `src/main.cpp`.
SHADOW's own write-up is `WIPDocs/HOLO_AIM_DESIGN.md` in that repository.

1. **L1 held on the dome controller:** the dome stick reads as centered, which stops the dome if it was
   turning. Dome automation is left alone.
2. **Aim starts** when the stick leaves its dead zone (10 counts either axis) with L1 held and no
   direction, L3 or PS pressed. Outside the dead zone the travel is stretched to cover 0 to 255, so the
   holo doesn't jump as the stick leaves the middle.
3. **While aiming:** one line when the stick has moved 2 counts on either axis, at most every 50 ms,
   and one every 250 ms whatever the stick does.
4. **Aim ends** when L1 is let go, when a direction, L3 or PS goes down (that combo's command has the
   holo), or when the dome controller is gone. SHADOW sends `F108` once, and keeps it until it goes.
5. **Release lockout:** after L1 is let go the stick doesn't turn the dome until it is back inside the
   dome's dead zone (X only, as the dome reads it).
6. **Never in the way of a button.** Aim lines go through `sm::TxQueue` and only into room beyond what a
   button command needs; not in a pass that fired a press or handled an `@SM` request; and an aim line
   that can't go is dropped, since the next one carries a newer position.
7. **The route** is `SHADOW_HOLO_AIM_ROUTE` in `include/config.h`. The build refuses one that is bare,
   or holds `^` or `;T`.

## HP board side

`src/aim/holo_aim.h` (grammar, counter, deadman, the stick-to-servo math; no Arduino) and
`aimCommand()` in `src/main.cpp`.

1. **Mapping.** Each servo's pulse is the bilinear blend of the four calibrated positions around the
   stick's quarter of the square: Center, the Left or Right position, the Up or Down position, and that
   corner's position (`HPpos`). So the middle of the stick is exactly Center, the ends of an axis are
   exactly Left, Right, Up and Down, the corners are the corner positions, and no pulse lies outside
   the positions the twitch already visits. `AIM_INVERT_X` and `AIM_INVERT_Y` in `src/main.cpp` flip an
   axis.
2. **Movement.** Each applied line starts a 60 ms glide (`AIM_GLIDE_MS`) from wherever the servo is.
   That is a little more than the 50 ms between two lines, so the servo is still moving when the next
   one lands.
3. **Ordering.** A line whose counter is 1 to 5 ahead of the last one applied is newer. Anything else
   is a repeat or a late arrival and is dropped. The first line of an aim always counts.
4. **Servo power and twitch.** The holo's servo function is 7 while aimed, which keeps the auto twitch
   off it, and every line keeps OE on (it drops 400 ms after the last one, as after any move).
5. **Deadman.** No aim line for 500 ms (`AIM_DEADMAN_MS`): aim is over, the holo stays where it is, the
   twitch timer starts afresh. `F108` does the same at once.
6. **Other servo commands win.** A preset, a wag or a sequence that arrives mid-aim takes the holo;
   `F108` and the deadman then leave that command alone. The next aim line takes it back.
7. **ESP32 build:** the Wi-Fi task puts aim lines in a newest-wins slot per holo
   (`src/mesh/aim_slot.h`) and not in the line queue, so a backlog can't play out old stick positions.
   `F108` empties the slot and travels in the queue.
8. **Never the contract layer.** Aim is a native servo command. The LED-only guards in
   `test/host/run.sh` pass unchanged. Aim doesn't touch the LEDs.
9. **No aim with Basic Positioning** (`ENABLEBASICHP`): there are no calibrated positions to blend.

## Checks

- HP board, `bash test/host/run.sh`: stage 6a (48 checks of the core), stage 6s (32 checks of the
  ESP32 slots), and nine `aim_*` scenarios in the whole-firmware simulation (stage 2b), which run the
  real `src/main.cpp`: targets at the calibrated points, a minute of aim with the twitch held off and
  the servos powered, the deadman, `F108`, old and repeated lines, 13 malformed lines, the rear and top
  holos and I2C, and 20 lines a second with none lost. The Mega, Pro Mini and ESP32 builds compile;
  the Pro Mini stays inside its size margin.
- SHADOW: `test_holo_aim` (18 tests, on the host and on the emulated ATmega2560) and
  `test_avr_timing_aim`: aim adds at most 9.5 us to every pass and 79 us to a pass that sends a line.

## Turning it on

The step-by-step guide, with first-session checks and a fault table, is in DroidNet-SHADOW-C2B5:
[`WIPDocs/HOLO_AIM_ENABLE_GUIDE.md`](https://github.com/travisccook/DroidNet-SHADOW-C2B5/blob/main/WIPDocs/HOLO_AIM_ENABLE_GUIDE.md).
In short:

1. Flash the HP board with this firmware.
2. Set `SHADOW_HOLO_AIM_ROUTE` in SHADOW's `include/config.h` to the board's route and flash SHADOW:
   `";W2;S3"` for serial port 3 of WCB 2, `";W20,"` for an ESP32 build on the mesh as device 20.

## Bench list (not run)

1. Hold L1 and sweep the stick: the holo follows, to each corner, without hitting the cowl. Check the
   front holo's Lower Right position first: its calibrated pulses (1864, 1332) sit next to Lower Left's
   (1844, 1454), far from Right's (1154, 1289), so the bottom right quarter may swing the wrong way.
2. If the holo goes the wrong way on an axis, flip it on DroidNet's Flthy tab (`H<u>I<x><y>`), or set
   `AIM_INVERT_X` or `AIM_INVERT_Y`.
3. Let go of L1 with the stick pushed over: the dome doesn't move until the stick is centered.
4. L1 + a d-pad direction with the stick untouched: the holo goes to the preset and stays there.
5. Switch off the dome controller mid-aim: the twitch is back within about half a second.
6. Hold L1 for minutes while sending other combos: nothing gets stuck, driving feels unchanged.
7. Judge the delay and the smoothness. The knobs are SHADOW's 50 ms interval and this board's 60 ms
   glide. If the servos buzz while aimed and held still, that is OE staying on by design.
8. ESP32 build only: what text reaches the mesh callback. The aim slot looks for `F107` at the very
   start of the line, like the rest of the intake (bench checklist step 4).

## Open questions

1. **If the bench shows lag:** SHADOW's rule is 9600 baud between boards, because higher rates proved
   unreliable in the droid, so the first answers are a shorter route and the HP board on WCB 1 itself.
2. Should the holo ease back to Center on release? Today it stays where it was aimed until the next
   twitch.

## Later

- **Rear and top holos.** The board takes `R107` and `T107` already; SHADOW only sends `F`. One way to
  pick the holo is a double tap of L1.
- A DroidNet toggle to turn aim on or off, and to set the route, without reflashing SHADOW.
- The DroidNet command library could list `107` and `108`; nothing needs it to.
