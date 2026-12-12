# Holoprojector follows the SHADOW joystick: design

Date: 2026-12-12 · Status: **parked for later pickup.** Build it after the ESP32 port
(`2026-12-12-esp32-wcb-port-design.md`) is running on hardware.

## Goal

While the operator holds a modifier button on the dome controller, that controller's stick stops
rotating the dome and aims a holoprojector live: the holo follows the stick. Releasing the button gives
the stick back to the dome and the holo back to its normal twitch.

## Scope

- **ESP32 build only** (`FlthyHPs-qtpys3`). The stripped-down Pro Mini build has neither the room nor
  the mesh intake, and it ignores the aim command.
- Front holo first. Rear and top come later (see "Later").
- Touches two repositories: **DroidNet-SHADOW-C2B5** (the mode and the sending side) and **this
  repository** (the aim command and the servo side). No WCB firmware change.

## Prerequisites

1. The ESP32 port is flashed and verified, with the board on the mesh under a known WCB device ID.
2. Every WCB is on firmware 6.0 or later (already required by the port).

## How the operator uses it

**The modifier is L1 on the dome controller.** SHADOW's default map already makes L1 the front holo's
modifier (`src/default_mappings.cpp:86-90` in SHADOW), so this extends a pattern the operator knows:

| Hold L1 and… | Result |
|---|---|
| press a d-pad direction | front holo jumps to that preset (exists today) |
| click the stick (L3) | front holo recenters (exists today) |
| **move the stick** | **front holo follows the stick (new)** |

SHADOW already has the same trick in another place: holding L2 on the *foot* controller makes the foot
stick rotate the dome (`src/main.cpp:716` in SHADOW). Holding L1 on its own fires no mapped command
today, so nothing has to move.

## The chain

```
PS3 dome controller stick (8-bit X and Y)
   │  Bluetooth, about 10 ms a report
SHADOW (Mega): aim mode while L1 is held → ";W<id>F107XXXYYYS\r"
   │  Serial1 → WCB 1 (9600 baud today: about 17 ms a line)
WCB 1: routes ;W<id> to the HP board's mesh ID
   │  ESP-NOW, a few ms
HP board (QT Py ESP32-S3): newest position only → smoothing → servo pulse
   │  I2C
PCA9685 (refreshes servos about 60 times a second) → front holo servos
```

**Delay estimate:** about 40–60 ms from the stick to the servo command, plus the servo's own travel. This
is an estimate, not a measurement. People notice lag above about 100 ms.

**Link capacity:** at 25 updates a second, a 16-byte line uses about 40% of the 9600 baud
SHADOW-to-WCB link, which it shares with button commands and DroidNet's `@SM` mapping traffic. See the
open question on raising the baud rate.

## Message format

The aim command uses Flthy's existing native grammar (`DT##…`), as two new servo sequences. Numbers
101–106, 198 and 199 are already taken.

| Command | Meaning |
|---|---|
| `F107XXXYYYS` | Aim the front holo. `XXX` and `YYY` are the stick's X and Y, `000`–`255`, three digits each. `S` is a rolling counter, `0`–`9`. |
| `F108` | Aim done: release the holo and go back to the normal twitch. |

- 11 characters, within `MAXCOMMANDLENGTH` (12).
- `R`/`T` designators work the same way later. `A`/`X`/`Y`/`Z` (several holos) are rejected for aim.
- No `|` runtime suffix on aim commands.
- On the wire SHADOW sends `;W<id>F107…\r`. SHADOW's rules forbid sending a bare line, because the WCB
  broadcasts it to every board. The payload contains no `^` and no `;T`.
- Because it's native grammar, the DroidNet command library can list these, though nothing needs to.

## SHADOW side

All of this goes in `domeDrive()` and a small aim helper.

1. **While dome-controller L1 is held:**
   - stop the dome motor (SyRen), the same way the existing stop path does;
   - read `LeftHatX` and `LeftHatY`;
   - send `F107…` at most 25 times a second, and only when either axis has moved by more than a small
     dead band (a few counts) since the last send;
   - also send about every 250 ms while held, even if the stick hasn't moved, so the HP board knows
     aim is still active.
2. **On L1 release:** send `F108` once.
3. **Release lockout (required):** after L1 is released, dome rotation stays off until the stick returns
   inside the dome dead zone. Otherwise, letting go of L1 with the stick still pushed over would spin
   the dome. In the same way, pressing L1 while the dome is rotating stops the dome first.
4. Aim updates go through `sm::TxQueue`, like everything else SHADOW sends after `setup()`, so they
   never land in the middle of an `@SM` reply line.
5. The WCB device ID of the HP board is a config value in `config.cpp`.
6. **Disconnect:** if the dome controller drops while L1 is held, send `F108` once the drop is detected.
   The HP board's timeout covers this if that send never arrives.

## HP board side (ESP32 build)

1. **Intake.** The WCB_Client callback (which runs on the Wi-Fi task) recognises `?107…` and `?108` and
   writes them to a **single newest-wins slot** (spinlock-guarded), not the command queue that carries
   other lines. A backlog must never play out old stick positions.
2. **Ordering.** Ignore an `F107` whose counter `S` is older than the last one applied (mod-10 window).
   This guards against a retried packet arriving after a newer one.
3. **Mapping.** Reuse the RC-mode mapping (`RCHP`): X maps onto the holo's calibrated left/right range
   and Y onto its up/down range, from the `HPpos` table. That's the same thing RC mode does for one axis
   from a `pulseIn`.
4. **Smoothing.** Each pass through `loop()`, move the servo target part of the way toward the newest
   position (a simple exponential ease, tuned on the bench), so 25 updates a second don't make the holo
   step visibly.
5. **Servo enable.** Keep OE enabled while aim is active, and pause the auto-twitch for that holo.
6. **Deadman timeout.** If no aim command arrives for 500 ms, hold the current position, switch the
   servos off with OE, and go back to the normal twitch. `F108` does the same at once.
7. **Contract layer.** Aim is a **native servo command and never part of the contract layer**, which
   may only touch LEDs. The static source guard in `test/host/run.sh` must keep passing unchanged.
8. **LEDs.** Aim doesn't change the holo's LEDs. An optional later touch: light the front jewel while
   aiming.

## Checks

- Host tests (no hardware):
  - parsing `F107`/`F108`, including bad lengths, out-of-range values and multi-holo designators;
  - the newest-wins slot under a burst of updates;
  - counter ordering and wrap-around;
  - deadman timing;
  - that aim never reaches the contract layer.
- SHADOW: a host test of the aim send timing and the release lockout, factored so it compiles without
  Arduino. SHADOW's per-pass timing budget (under 1 ms a pass on the emulated Mega) must still hold.
- Bench:
  1. Hold L1 and sweep the stick; the holo follows.
  2. Release with the stick still pushed over; the dome doesn't move until the stick is centered.
  3. Switch off the dome controller mid-aim; the holo stops within about half a second.
  4. Hold L1 for minutes while sending other button combos; nothing gets stuck.
  5. Measure the actual delay.

## Open questions

1. **Raise the SHADOW-to-WCB baud rate?** 38400 would cut the line time by 4× and remove the capacity
   concern. The WCB stores a per-port baud setting; SHADOW has `marcDuinoBaudRate`. SHADOW's Serial1
   timing analysis was done at 9600 and has to be re-checked.
2. Should either axis be inverted? This depends on how the holo is mounted.
3. Release behavior: does the holo hold its aimed position until the next twitch, or ease back to
   center?
4. Update rate: 25 updates a second is a starting point, to be tuned on the bench.

## Later

- **Rear and top holos:** tap L1 twice to cycle which holo the stick aims, confirmed by the controller's
  LED or a short sound. This fits SHADOW's existing double-tap slots.
- A DroidNet toggle to turn aim mode on or off without reflashing SHADOW.
