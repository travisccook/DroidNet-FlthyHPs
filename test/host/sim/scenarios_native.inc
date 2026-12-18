// Part of the DroidNet Driveable-Animation Contract test harness — an additive layer
// bolted onto Ryan Sondgeroth's FlthyHPs firmware. Copyright (c) 2026 Travis Cook.
// SPDX-License-Identifier: MIT
//
// Stock behaviour that must never change (v1.3 section 11: every native command still works).
SCENARIO(native_boot_auto_twitch) {
  run(10);                                           // the stock LED and servo twitches start about 4 s after boot
  for (int hp = 0; hp < HPCOUNT; hp++) CHECK(LED_command[hp].LEDFunction >= 1 && LED_command[hp].LEDFunction <= 7);
  CHECK(g_servoMoves >= 12);                         // setup() centres 3 HPs (6 moveTo), the boot twitch moves them again
  run(600);
  CHECK(twitches() >= 9);                            // and they keep coming, 45-180 s apart
  CHECK(g_servoMoves >= 24);
}
SCENARIO(native_led_commands) {
  run(1);
  line("F0055\r");  CHECK_EQ(LED_command[0].LEDFunction, 5);  CHECK(latched(0) == (RGB3{0, 0, 100}));   // blue at BRIGHT 100
  line("A006|2\r"); for (int hp = 0; hp < HPCOUNT; hp++) CHECK_EQ(LED_command[hp].LEDFunction, 6);
  run(2.5);                                          // the |2 timer ends it: back to each HP's off colour {4,9,5}
  for (int hp = 0; hp < HPCOUNT; hp++) CHECK_EQ(LED_command[hp].LEDFunction, 100);
  CHECK(latched(0) == (RGB3{0, 100, 100}));  CHECK(latched(1) == (RGB3{100, 100, 100}));  CHECK(latched(2) == (RGB3{0, 0, 100}));
  line("A096\r");   for (int hp = 0; hp < HPCOUNT; hp++) { CHECK_EQ(enableTwitchLED[hp], 0); CHECK(offcoloroverride[hp]); }
  line("R0053\n");  CHECK(latched(1) == (RGB3{0, 100, 0}));                                           // \n ends a line too
  line("T0051\r\n"); CHECK(latched(2) == (RGB3{100, 0, 0}));
}
SCENARIO(native_servo_commands) {
  run(1); long m = g_servoMoves;
  line("F1013\r");  CHECK_EQ(g_servoMoves - m, 2);   // front HP to position 3: its two servos
  m = g_servoMoves; line("A105|2\r"); run(3);        // wag all three for 2 s
  CHECK(g_servoMoves - m >= 12);
  for (int hp = 0; hp < HPCOUNT; hp++) CHECK_EQ(HP_command[hp].HPFunction, 255);
  line("A198\r");   for (int hp = 0; hp < HPCOUNT; hp++) CHECK(!enableTwitchHP[hp]);
  m = g_servoMoves; run(400); CHECK_EQ(g_servoMoves - m, 0);
  line("A199\r");   for (int hp = 0; hp < HPCOUNT; hp++) CHECK(enableTwitchHP[hp]);
}
SCENARIO(native_i2c_command) {
  run(1); i2c("F0055"); run(0.1);
  CHECK_EQ(LED_command[0].LEDFunction, 5);  CHECK(latched(0) == (RGB3{0, 0, 100}));
  long m = g_servoMoves; i2c("R1012"); run(0.1); CHECK_EQ(g_servoMoves - m, 2);
}
SCENARIO(native_brightness_command) {
  run(1); line("F0059\r"); CHECK(latched(0) == (RGB3{100, 100, 100}));
  line("HFB200\r"); CHECK_EQ(neoStrips[0].getBrightness(), 200); CHECK_EQ(neoStrips[1].getBrightness(), 100);
  run(0.1); CHECK(latched(0) == (RGB3{200, 200, 200}));
  line("HFB0\r");   CHECK_EQ(neoStrips[0].getBrightness(), 200);                                      // 0 is refused
}

#ifdef DN_LOOP_PROBE
// The bench build (pio run -e FlthyHPs_probe): SIM_DEFS=-DDN_LOOP_PROBE ./run_sim.sh builds it into the simulation.
SCENARIO(probe_reports_the_loop_pass_time) {         // the simulation's passes are a fixed 2 ms
  run(6); Serial.tx.clear(); run(2.5);
  CHECK(Serial.tx.find("#lp n=500 max_us=2000\r\n") != std::string::npos);
}
#endif

// ---- holo aim (<unit>107XXXYYYS, <unit>108): a holo follows a joystick ----------------------
static uint aimTarget(int hp, int servo, int pos) { return (uint)mapPulselength(pgm_read_word(&(HPpos[hp][pos][servo]))); }
SCENARIO(aim_puts_the_front_holo_where_the_stick_points) {
  run(1); long m = g_servoMoves, rear = hpMoves(1) + hpMoves(2);
  line("F1070001280\r", 0.05);                        // stick hard left
  CHECK_EQ(g_servoMoves - m, 2);                      // the front holo's two servos, nothing else
  CHECK_EQ(hpMoves(1) + hpMoves(2), rear);
  for (int s = 0; s < 2; s++) { CHECK_EQ(g_servoPinTarget[HPpins[0][s]], aimTarget(0, s, 3)); CHECK_EQ(g_servoPinTime[HPpins[0][s]], (ulong)AIM_GLIDE_MS); }
  CHECK_EQ(HP_command[0].HPFunction, 7);
  line("F1072550001\r", 0.05);                        // upper right
  for (int s = 0; s < 2; s++) CHECK_EQ(g_servoPinTarget[HPpins[0][s]], aimTarget(0, s, 7));
  line("F1071281282\r", 0.05);                        // let go of the stick: center
  for (int s = 0; s < 2; s++) CHECK_EQ(g_servoPinTarget[HPpins[0][s]], aimTarget(0, s, 1));
  CHECK_EQ(g_servoMoves - m, 6);
}
SCENARIO(aim_holds_the_twitch_off_and_keeps_the_servos_powered) {
  run(1);
  uint64_t end = us + 60000000ull; int q = 0; long m = hpMoves(0); long lines = 0; bool powered = true;
  while (us < end) {                                  // a minute of aim, a line every 250 ms (the sender's keep-alive)
    char l[16]; snprintf(l, sizeof l, "F107100100%d\r", q); q = (q + 1) % 10; lines++;
    line(l, 0.25);
    if (!OEFlag) powered = false;
  }
  CHECK(powered);                                     // OE never dropped between two lines
  CHECK_EQ(hpMoves(0) - m, 2 * lines);                // every move was an aim line's: no twitch on the aimed holo
  CHECK(hpMoves(1) > 0 && hpMoves(2) > 0);            // the other two twitched as they always do
  CHECK_EQ(HP_command[0].HPFunction, 7);
}
SCENARIO(aim_ends_by_itself_when_the_lines_stop) {
  run(1); line("F1070001280\r", 0.1); CHECK_EQ(HP_command[0].HPFunction, 7);
  long m = hpMoves(0);
  run(0.3); CHECK_EQ(HP_command[0].HPFunction, 7);    // 400 ms since the line: still aimed
  run(0.2); CHECK_EQ(HP_command[0].HPFunction, 255);  // 600 ms: let go, and it did not move
  CHECK(!dnAim[0].active); CHECK_EQ(hpMoves(0), m);
  run(1); CHECK(!OEFlag);                             // the servos are switched off again
  CHECK(twitchHPTime[0] > millis());                  // the twitch timer started afresh...
  run(200); CHECK(hpMoves(0) > m);                    // ...and the twitch is back
}
SCENARIO(aim_done_lets_go_at_once) {
  run(1); line("F1070001280\r", 0.1); long m = hpMoves(0);
  line("F108\r", 0.05);
  CHECK_EQ(HP_command[0].HPFunction, 255); CHECK(!dnAim[0].active); CHECK_EQ(hpMoves(0), m);
  line("F1070001280\r", 0.05);                        // the next aim starts with any counter
  CHECK_EQ(HP_command[0].HPFunction, 7); CHECK_EQ(hpMoves(0), m + 2);
}
SCENARIO(aim_done_leaves_another_servo_command_alone) {
  run(1); line("F105\r", 0.1);                        // the front holo wags
  line("F108\r", 0.1); CHECK_EQ(HP_command[0].HPFunction, 5);   // "aim done" with no aim: nothing
  line("F1070001280\r", 0.1); line("F106\r", 0.1);    // aimed, then a wag takes the holo
  line("F108\r", 0.1); CHECK_EQ(HP_command[0].HPFunction, 6);
  run(0.6); CHECK_EQ(HP_command[0].HPFunction, 6);    // and the deadman doesn't end the wag either
}
SCENARIO(aim_drops_old_and_repeated_lines) {
  run(1); line("F1070001285\r", 0.05); long m = hpMoves(0);
  line("F1072551285\r", 0.05); CHECK_EQ(hpMoves(0), m);          // the same counter again
  line("F1072551284\r", 0.05); CHECK_EQ(hpMoves(0), m);          // an older line, late
  for (int s = 0; s < 2; s++) CHECK_EQ(g_servoPinTarget[HPpins[0][s]], aimTarget(0, s, 3));
  line("F1072551286\r", 0.05); CHECK_EQ(hpMoves(0), m + 2);
}
SCENARIO(aim_ignores_what_is_not_a_whole_aim_line) {
  run(1); long m = g_servoMoves;
  const char* bad[] = {"F107\r", "F107000\r", "F107000128\r", "F10700012801\r", "F1072561280\r", "F10700a1280\r",
                       "A1070001280\r", "X1070001280\r", "Y1070001280\r", "Z1070001280\r", "F1070001280|5\r", "A108\r", "F0070001280\r"};
  for (const char* b : bad) {
    line(b, 0.05);
    for (int hp = 0; hp < HPCOUNT; hp++) { CHECK(HP_command[hp].HPFunction > 99); CHECK(!dnAim[hp].active); }
  }
  CHECK_EQ(g_servoMoves, m);                          // nothing moved, and no holo is held off its twitch
}
SCENARIO(aim_works_on_the_rear_and_top_holos_and_over_i2c) {
  run(1); long f = hpMoves(0), r = hpMoves(1), t = hpMoves(2);
  line("R1071280000\r", 0.05); line("T1071282550\r", 0.05);
  CHECK_EQ(hpMoves(0), f); CHECK_EQ(hpMoves(1), r + 2); CHECK_EQ(hpMoves(2), t + 2);
  for (int s = 0; s < 2; s++) { CHECK_EQ(g_servoPinTarget[HPpins[1][s]], aimTarget(1, s, 2)); CHECK_EQ(g_servoPinTarget[HPpins[2][s]], aimTarget(2, s, 0)); }
  i2c("F1070001280"); run(0.05); CHECK_EQ(hpMoves(0), f + 2);
}
SCENARIO(aim_follows_twenty_lines_a_second) {
  run(1); long m = hpMoves(0);
  for (int i = 0; i < 100; i++) {                     // five seconds of a stick sweeping left to right and back
    int x = i < 50 ? i * 5 : (99 - i) * 5; char l[16]; snprintf(l, sizeof l, "F107%03d128%d\r", x, i % 10);
    line(l, 0.05);
  }
  CHECK_EQ(hpMoves(0) - m, 200);                      // every line was applied: none lost, none dropped as old
  CHECK_EQ(rxOverruns, 0);
}
