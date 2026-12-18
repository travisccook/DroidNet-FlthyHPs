# Saved servo calibration: design

Date: 2026-12-18 · Status: **built, host-tested and simulated. Never run on a board.**

## Goal

A holoprojector's nine servo positions are set from DroidNet's Flthy tab, over the WCB link, and kept
by the board. Until now they lived in the `HPpos` table in `src/main.cpp`: find the pulses with a servo
tester, edit the table, reflash.

## Approaches considered

1. **Commands that write the table to the board's own storage** (chosen). The board owns its
   calibration; any sender can set it; it survives a restart and a reflash. Costs RAM for the table
   (111 bytes) and a small parser.
2. **DroidNet keeps the table and sends it at boot.** Nothing stored on the board, but a holo is on
   the wrong positions until a Booster has spoken to it, and never right without one.
3. **DroidNet builds and flashes firmware with the table in it.** The ESP32 build can take an update
   over the mesh, but a calibration session is dozens of small changes, each a build and a flash, and
   the wired builds can't be flashed in the droid at all.

## What the board does

The table in use (`dnCal`, `src/main.cpp`) starts as `HPpos`, then the saved table replaces it if one
is stored and whole. Everything that reads a position reads `dnCal` through `DN_POS`: the position
command, the twitch, RC mode and holo aim. Holo aim's two invert switches are in the same store, per
holo; `AIM_INVERT_X` and `AIM_INVERT_Y` are their built-in values.

| Build | Store | Notes |
| --- | --- | --- |
| ESP32 (`FlthyHPs-qtpys3`) | NVS, namespace `flthycal`, key `t` | survives a reflash |
| Mega (`FlthyHPs`) | EEPROM from address 0, 116 bytes | only changed bytes are written |
| Pro Mini | none | no RAM for the table: it keeps `HPpos` in flash, and ignores the commands |

The saved form is `'H' 'C'`, a version byte, 54 pulses (little endian), three switch bytes and a
CRC-16. A store that is blank, cut short, of another version, or holds a pulse outside 500 to 2500
is ignored, and the board runs on `HPpos`.

## Commands

The whole line; `<u>` is `F`, `R` or `T` (one holo a line). Core: `src/cal/holo_cal.h`.

| Line | What it does |
| --- | --- |
| `H<u>J<pppp><tttt>` | Jog: both servos glide (150 ms) to these pulses. The holo is held off its twitch. Nothing is saved. |
| `H<u>E` | End the jog hold now. |
| `H<u>W<n><pppp><tttt>` | Save position `n`: 0 down, 1 center, 2 up, 3 left, 4 upper left, 5 lower left, 6 right, 7 upper right, 8 lower right. Moves nothing. |
| `H<u>I<x><y>` | Save the aim invert switches, each `0` or `1`. |
| `H<u>D` | Put that holo's built-in positions and switches back, and save. |
| `H<u>Q<rr>` | Ask. `<rr>` routes the answer, like the contract's `Q:r=`: `00` to the WCB the ask came through, `01`-`99` to that WCB. |

Pulses are four digits, microseconds, 500 to 2500. A line that is not exactly one of these forms, or
is piped (`|5`), does nothing. They share the `H` prefix with the brightness command, whose verb is
`B`; the verbs here are `J E W I D Q`. All are above `9`, so a line that lost its `H` has a type the
stock parser never acts on.

**The answer** is one line, always 104 characters:

```text
@HC<u>:v=1,d=<0|1>,s=<0|1>,i=<x><y>,p=<pppptttt>,<pppptttt>,... (nine pairs, position 0 first)
```

`d` is 1 while that holo is on the built-in table. `s` is 0 when the last save did not read back from
the store. A wired build writes `;S0<answer>` (or `;W<rr>,;S0<answer>`) to Serial, whole and never
inside a WDP announce, so its WCB hands the line to the Booster's USB port. The ESP32 build sends
`;S0<answer>` over the mesh to WCB `<rr>`, or to the WCB the ask came through.

## The jog hold

A jogged holo is held the way an aimed one is (servo function 7): no twitch. It ends on `H<u>E`, or
20 s (`CAL_HOLD_MS`) after the last jog line, so a browser that goes away can't leave a holo frozen.
The Flthy tab re-sends the position every 8 s while it is open. An aim line takes a jogged holo and a
jog takes an aimed one; any other servo command takes it from either.

A save changes the table at once, so the next position command, twitch or aim line uses it.

## Checks

- `test/host/test_holo_cal.cpp` (stage 6c, 489 checks, ASan/UBSan): the grammar and every refusal,
  the saved form against every single damaged byte, what a save changes, the answer line, the hold.
- Ten `cal_*` scenarios in the whole-firmware simulation (stage 2b): the built-in table at first
  boot with nothing written, jog and its hold, save and restart, aim using the saved table and
  switches, a damaged store, the routed answer across four minutes of WDP announces.
- Mega, Pro Mini and ESP32 cross-compile. Mega: 51,662 B of flash, 4,876 B of RAM. Pro Mini: unchanged.

## Not checked, and open

1. **Nothing here has run on a board.** In particular the ESP32 answer path: `wcb.send(<WCB>,
   ";S0@HC...")` relies on the WCB treating a line from a mesh device as a command and writing the
   rest to its USB port. If the Flthy tab moves the holo but reports no answer, this is where to look;
   the answer is also printed on the board's USB serial (`[cal] W<n>: ...`).
2. The Mega writes its 108-byte answer in one `Serial.write`, which waits about 45 ms for the 64-byte
   TX ring to drain at 9600 baud. Servo glides pause for that long. It happens only on an ask.
3. A first save on the Mega writes the whole 116-byte table (about 0.4 s of EEPROM time); later saves
   write the few bytes that changed.
4. A reflash with a different `HPpos` does not change a board that has a saved table: `H<u>D` does.
