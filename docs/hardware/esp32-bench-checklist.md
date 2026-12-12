# ESP32 (QT Py ESP32-S3) bench checklist

First power-up of the `FlthyHPs-qtpys3` build. Nothing here has run on hardware before, so do this on
the bench with jewels and servos **not** installed in the dome. Wiring:
`docs/hardware/qtpy-esp32s3-pinout.html`. Spec: `docs/superpowers/specs/2026-12-12-esp32-wcb-port-design.md`.

Before you start: every WCB on firmware 6.0 or later; `include/mesh_config.h` filled in from `?WCBM`,
`?WCBP` and `?WCBQ`; the device ID is free (or 20 with `?SPECIAL,ON` on the WCBs).
Keep `pio device monitor -e FlthyHPs-qtpys3` open throughout.

- [ ] **1. Boots and talks over USB.** Flash with `pio run -e FlthyHPs-qtpys3 -t upload`.
  Pass: the monitor shows the `FlthyHPs, Sketch Version` banner, then `[mesh] joined as device <id>`.
  If USB shows nothing at all, the USB-CDC flag isn't applied; check the env's `build_flags`.
- [ ] **2. On the mesh.** On any WCB, run `?WDP,LIST`.
  Pass: a `FlthyHPs` entry with firmware `1.0.0-esp32` at this board's device ID.
- [ ] **3. Native commands run.** From a WCB, send a front-holo LED command to this board's ID
  (for example a stored command that sends `F0055`, front jewel solid blue).
  Pass: the monitor prints `[mesh] W<n>: F0055`, the status LED blinks green, and the front jewel lights.
- [ ] **4. Prefix capture.** Copy the exact `[mesh] W<n>: …` line from step 3 into the spec's
  "Prefix handling" bullet. If anything precedes the command (for example `;` or `:H`), the intake
  needs a strip step, which is a follow-up change. Pass: the spec records what actually arrives.
- [ ] **5. Jewels on 3.3 V data.** Run a colour sequence on all three (for example `A0055`, all blue; then a rainbow
  `A006`). Pass: correct colours, no flicker. If one flickers, put a 1N4001 in that jewel's 5 V wire.
- [ ] **6. Servos through the PCA9685.** Send `F1011` (front holo to center), then `A104` (random positions).
  Pass: the servos move, and go quiet (OE off) shortly after each move.
- [ ] **7. Contract show.** Run a short DroidNet contract show aimed at this board.
  Pass: it plays, and the holos go back to normal twitching when it ends.
- [ ] **8. Burst.** Send 10 commands back to back.
  Pass: all 10 print in order, with no `[mesh] dropped` line. (Eight queue slots, so a drop here
  means a WCB burst is faster than the loop; note it.)
- [ ] **9. Channel move.** Move the mesh with `?WCBCH`, wait for `[mesh] channel moved to <n> (saved)`,
  then reset the board.
  Pass: after the reboot it shows `[mesh] joined…` and step 3 still works.
- [ ] **10. Delay feel.** Fire a command from the WCB console and watch the jewel.
  Pass: it feels immediate. Note anything that seems slow.

Record results (and the date) at the bottom of this file when done.
