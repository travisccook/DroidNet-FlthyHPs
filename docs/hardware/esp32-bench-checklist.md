# ESP32 (QT Py ESP32-S3) bench checklist

First power-up of the `FlthyHPs-qtpys3` build. We run this build in our own droid, but every droid is different.
Do this on the bench with jewels and servos **not** installed in the dome. Wiring: the QT Py in the Flthy BreakOut's
Pro Mini socket, `docs/hardware/flthy-breakout-qtpy-socket.md` (diagram: `flthy-breakout-qtpy-socket.html`).
Flash it before it goes into the socket. Spec: `docs/superpowers/specs/2026-12-12-esp32-wcb-port-design.md`.

Before you start: every WCB on firmware 6.0 or later, with ETM on and checksums on (`?ETM,CHKSM` on; WCB_Client
checksums every command by default, and a mesh with checksums off drops them, with only a USB log line to show for it); `include/mesh_config.h` filled in from a
WCB's `?BACKUP` (never send `?WCBQ` with no number: it can store 0 boards); the device ID is free (or 20 with `?SPECIAL,ON` on the WCBs).
Power: the QT Py's 5V pin is not fitted in the socket (it would land on RAW, the 5 V rail). If a wire feeds it, put a diode in that wire: anode to the droid's 5 V,
cathode to the 5V pin, as Adafruit's QT Py ESP32-S3 pinout page asks. Otherwise, with USB plugged in for
the monitor, USB power reaches the droid's 5 V wiring. A 1N4001 from the 10-pack works (about 0.7 V
drop, fine for the 3.3 V regulator); a Schottky such as a 1N5817 drops less.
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
  `A006`). Pass: correct colours, no flicker. If one flickers, first suspect the driver, not the voltage: NeoPixel 1.16 drives
  all three jewels from one RMT channel and sets it up again whenever it switches pins. Note whether the flicker
  follows a jewel or happens on every frame, and report it. Only if it follows one jewel, put a 1N4001 in that
  jewel's 5 V wire.
- [ ] **6. Servos through the PCA9685.** Send `F1011` (front holo to center), then `A104` (random positions).
  Pass: the servos move, and go quiet (OE off) shortly after each move. Without the OE jumper (A1 to 10) they
  move but stay powered between moves. If nothing moves, check the SDA and SCL jumpers (A3 to A4, A2 to A5) and
  that the PCA9685's VCC comes from the QT Py's 3V pin.
- [ ] **7. Contract show.** Run a short DroidNet contract show aimed at this board.
  Pass: it plays, and the holos go back to normal twitching when it ends. (`?WDP,LIST` on a WCB
  should list the board with the caps `droidnet.contract contract.1.4 hp.servo hp.led`. Then send
  `!HFQ:r=0` from the WCB the host is on: `!HFq:ver=1.4,rel=2,...` should print on that WCB's USB port,
  and `[mesh] Q reply to W<n>: ;S0!HFq:...` in this board's debug log.)
- [ ] **8. Burst.** Send 10 commands back to back.
  Pass: all 10 print in order, with no `[mesh] dropped` line. (Eight queue slots, so a drop here
  means a WCB burst is faster than the loop; note it.)
- [ ] **9. Channel move.** Move the mesh with `?WCBCH`, wait for `[mesh] channel moved to <n> (saved)`,
  then reset the board.
  Pass: after the reboot it shows `[mesh] joined…` and step 3 still works.
- [ ] **9b. Channel after a reflash for another mesh.** After step 9, change `MESH_MAC_OCT3` (or the password)
  in `mesh_config.h`, flash by USB, then put it back and flash again.
  Pass: the first boot logs `saved channel <n> belongs to other mesh settings: ignored`; the board starts on
  the default channel.
- [ ] **10. Delay feel.** Fire a command from the WCB console and watch the jewel.
  Pass: it feels immediate. Note anything that seems slow.

### Updates over the mesh (needs the SignalBooster's "Update a mesh node" feature)

- [ ] **11. OTA update.** Commit any change (the version is `MESH_FW_BASE` plus the commit, e.g.
  `1.1.0-esp32-c1d025e`, so a new commit is a new version), build, run
  `python3 tools/release_esp32.py`, copy `release/esp32/` to the Booster, and there run
  `python3 tools/mesh_ota_send.py --wcb <relay WCB port> --target <device ID> manifest.json`.
  Pass: the log shows `[ota] BEGIN … ok`, progress every 64 KB, `[ota] END: verified, rebooting`, then
  `[ota] new image: must hear the mesh…` and, 2 to 3 minutes later, `[ota] new image marked valid`. `?WDP,LIST` shows the new
  version, with the new commit.
- [ ] **12. Servos during OTA.** Watch the holos during step 11.
  Pass: the servos go limp at BEGIN and stay off until the reboot. No sequence runs mid-transfer.
- [ ] **13. Rollback.** Build `pio run -e FlthyHPs-qtpys3-rollbacktest`, package it with
  `python3 tools/release_esp32.py --env FlthyHPs-qtpys3-rollbacktest` (its version ends `-rollbacktest`),
  and send it with `tools/mesh_ota_send.py` as in step 11 (over the mesh, never by cable).
  Pass: it boots with `[test] ROLLBACK TEST IMAGE`, and about 30 s later shows `rolling back`. The board
  then reboots into the previous version: `[ota] running <other slot>`, back on `?WDP,LIST`.
- [ ] **14. BEGIN time.** Note the time from the Booster sending BEGIN to the BEGIN ACK; this is the slot
  erase, and it blocks the board. `mesh_ota_send.py` waits 20 s for it (`--begin-timeout`); it must be
  longer than this.

Record results (and the date) at the bottom of this file when done.
