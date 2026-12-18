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

// ---- DroidNet saved calibration (src/cal/holo_cal.h): H<unit> J E W I D Q ----
static std::string calAnswer(const char* ask) {       // the one answer line an ask gets, without its \r
  Serial.tx.clear(); line(ask, 0.4);
  const size_t a = Serial.tx.find(";S0@HC"), e = Serial.tx.find('\r', a == std::string::npos ? 0 : a);
  if (a == std::string::npos || e == std::string::npos) return "";
  const size_t s = Serial.tx.rfind('\n', a);
  return Serial.tx.substr(s == std::string::npos ? 0 : s + 1, e - (s == std::string::npos ? 0 : s + 1));
}
SCENARIO(cal_starts_on_the_built_in_table) {
  run(1);
  for (int hp = 0; hp < HPCOUNT; hp++) for (int p = 0; p < HPPOSITIONS; p++) for (int s = 0; s < 2; s++) CHECK_EQ(dnCal.pos[hp][p][s], HPpos[hp][p][s]);
  CHECK_EQ(EEPROM.writes, 0);                         // and a boot writes nothing
  CHECK(calAnswer("HFQ00\r") == ";S0@HCF:v=1,d=1,s=1,i=00,p=16551460,14451092,12180800,17881006,13780800,18441454,11541289,09030933,18641332");
}
SCENARIO(cal_jog_moves_the_holo_and_holds_it_off_its_twitch) {
  run(1); long f = hpMoves(0);
  line("HFJ12001700\r", 0.3);
  CHECK_EQ(hpMoves(0), f + 2); CHECK_EQ(HP_command[0].HPFunction, 7); CHECK(dnCalHold[0].active);
  CHECK_EQ(g_servoPinTarget[HPpins[0][0]], (uint)mapPulselength(1200)); CHECK_EQ(g_servoPinTarget[HPpins[0][1]], (uint)mapPulselength(1700));
  CHECK_EQ(g_servoPinTime[HPpins[0][0]], (ulong)CAL_JOG_MS);
  CHECK_EQ(EEPROM.writes, 0);                         // a jog saves nothing
  run(15); CHECK_EQ(hpMoves(0), f + 2);               // held: no twitch for the hold time...
  run(6); CHECK(!dnCalHold[0].active); CHECK_EQ(HP_command[0].HPFunction, 255);   // ...then let go by itself
  run(200); CHECK(hpMoves(0) > f + 2);                // and the twitch is back
}
SCENARIO(cal_hold_keeps_the_servos_powered_between_jog_lines) {
  run(1); line("HFJ12341567\r", 0.1); CHECK(OEFlag);
  bool powered = true;
  for (int i = 0; i < 150; i++) { run(0.1); if (!OEFlag) powered = false; }   // 15 s without a line: the tab sends one every 8 s
  CHECK(powered); CHECK(dnCalHold[0].active);
  line("HFE\r", 0.1); run(0.2); CHECK(!OEFlag);       // let go: switched off again
  line("HFJ12341567\r", 0.1); run(19); CHECK(OEFlag);
  run(2); CHECK(!dnCalHold[0].active); CHECK(!OEFlag); // and when the hold runs out by itself
  run(1); line("F1013\r", 0.1); run(1); CHECK(!OEFlag); // a stock move still powers down after itself
}
SCENARIO(cal_end_lets_go_at_once_and_leaves_another_command_alone) {
  run(1); line("HRJ15001500\r", 0.2); CHECK_EQ(HP_command[1].HPFunction, 7);
  line("HRE\r", 0.1); CHECK_EQ(HP_command[1].HPFunction, 255); CHECK(!dnCalHold[1].active);
  line("HRJ15001500\r", 0.2); line("R105\r", 0.1);    // jogged, then a wag takes the holo
  line("HRE\r", 0.1); CHECK_EQ(HP_command[1].HPFunction, 5);
  line("HTE\r", 0.1); CHECK(HP_command[2].HPFunction > 99);   // "end" with no jog: nothing
}
SCENARIO(cal_write_is_used_at_once_and_survives_a_restart) {
  run(1); long m = g_servoMoves;
  line("HFW312341567\r", 0.3);                        // Left, front holo
  CHECK_EQ(g_servoMoves, m);                          // a save moves nothing
  CHECK(EEPROM.writes >= CAL_BLOB_LEN - 3);           // the first save writes the whole table
  CHECK(dnCalSaveOk);
  line("F1013\r", 0.3);                               // the stock "go Left" uses the saved pair
  CHECK_EQ(g_servoPinTarget[HPpins[0][0]], (uint)mapPulselength(1234)); CHECK_EQ(g_servoPinTarget[HPpins[0][1]], (uint)mapPulselength(1567));
  const long w = EEPROM.writes;
  line("HFW312341567\r", 0.3); CHECK_EQ(EEPROM.writes, w);          // the same pair again: no write
  line("HFW312351567\r", 0.3); CHECK(EEPROM.writes - w <= 4);       // one pulse changed: that byte and the CRC
  memset(&dnCal, 0, sizeof dnCal); calLoad();         // what a restart does
  CHECK_EQ(dnCal.pos[0][3][0], 1235); CHECK_EQ(dnCal.pos[0][3][1], 1567);
  CHECK_EQ(dnCal.pos[0][1][0], HPpos[0][1][0]); CHECK_EQ(dnCal.pos[2][8][1], HPpos[2][8][1]);   // the rest is as built
  std::string a = calAnswer("HFQ00\r");
  CHECK(a.find("d=0,s=1") != std::string::npos); CHECK(a.find(",12351567,") != std::string::npos);
  CHECK(calAnswer("HRQ00\r").find("d=1") != std::string::npos);     // the rear holo is still on the built-in table
}
SCENARIO(cal_aim_uses_the_saved_table_and_the_saved_invert) {
  run(1); line("HFW310001100\r", 0.3); line("HFW620002100\r", 0.3);
  line("F1070001280\r", 0.1);                         // stick hard left: the saved Left
  CHECK_EQ(g_servoPinTarget[HPpins[0][0]], (uint)mapPulselength(1000)); CHECK_EQ(g_servoPinTarget[HPpins[0][1]], (uint)mapPulselength(1100));
  line("F108\r", 0.1); line("HFI10\r", 0.3);          // X the other way round, saved
  line("F1070001280\r", 0.1);                         // stick hard left now goes to the saved Right
  CHECK_EQ(g_servoPinTarget[HPpins[0][0]], (uint)mapPulselength(2000)); CHECK_EQ(g_servoPinTarget[HPpins[0][1]], (uint)mapPulselength(2100));
  memset(&dnCal, 0, sizeof dnCal); calLoad(); CHECK_EQ(dnCal.flags[0], CAL_INVERT_X);
  CHECK(calAnswer("HFQ00\r").find("i=10") != std::string::npos);
}
SCENARIO(cal_aim_and_jog_take_the_holo_from_each_other) {
  run(1); line("HFJ15001500\r", 0.1); line("F1070001280\r", 0.1);
  CHECK(dnAim[0].active); CHECK(!dnCalHold[0].active);
  run(0.6); CHECK_EQ(HP_command[0].HPFunction, 255);  // aim's own deadman ends it: the jog hold is gone
  line("F1070001281\r", 0.1); line("HFJ15001500\r", 0.1);
  CHECK(!dnAim[0].active); CHECK(dnCalHold[0].active);
  run(0.6); CHECK_EQ(HP_command[0].HPFunction, 7);    // the jog holds on past aim's deadman
  line("F108\r", 0.1); CHECK_EQ(HP_command[0].HPFunction, 7);       // "aim done" doesn't end a jog
}
SCENARIO(cal_defaults_puts_one_holo_back) {
  run(1); line("HFW310001100\r", 0.3); line("HRW310001100\r", 0.3); line("HRI11\r", 0.3);
  line("HRD\r", 0.3);
  for (int p = 0; p < HPPOSITIONS; p++) for (int s = 0; s < 2; s++) CHECK_EQ(dnCal.pos[1][p][s], HPpos[1][p][s]);
  CHECK_EQ(dnCal.flags[1], 0); CHECK_EQ(dnCal.pos[0][3][0], 1000);  // the front holo keeps its saved pair
  memset(&dnCal, 0, sizeof dnCal); calLoad();
  CHECK_EQ(dnCal.pos[1][3][0], HPpos[1][3][0]); CHECK_EQ(dnCal.pos[0][3][0], 1000);
}
SCENARIO(cal_a_damaged_store_falls_back_to_the_built_in_table) {
  run(1); line("HFW310001100\r", 0.3);
  EEPROM.cell[40] ^= 0x01;                            // one flipped bit in the saved table
  memset(&dnCal, 0, sizeof dnCal); calLoad();
  for (int hp = 0; hp < HPCOUNT; hp++) for (int p = 0; p < HPPOSITIONS; p++) for (int s = 0; s < 2; s++) CHECK_EQ(dnCal.pos[hp][p][s], HPpos[hp][p][s]);
}
SCENARIO(cal_answer_is_routed_and_never_lands_in_an_announce) {
  run(1);
  CHECK(calAnswer("HTQ07\r").rfind(";W7,;S0@HCT:v=1,", 0) == 0);    // another WCB's Booster
  CHECK(calAnswer("HTQ12\r").rfind(";W12,;S0@HCT:v=1,", 0) == 0);
  Serial.tx.clear();                                  // all three asked at once: three whole lines
  say("HFQ00\rHRQ00\rHTQ00\r"); run(1);
  for (const char* u : {";S0@HCF:", ";S0@HCR:", ";S0@HCT:"}) CHECK(Serial.tx.find(u) != std::string::npos);
  // Ask across four minutes of announces: every answer and every announce is a whole line.
  Serial.tx.clear(); int asked = 0;
  for (int i = 0; i < 480; i++) { say("HFQ00\r"); asked++; run(0.5); }
  int answers = 0; size_t p = 0, lineStart = 0;
  int announces = 0;
  while ((p = Serial.tx.find_first_of("\r\n", lineStart)) != std::string::npos) {   // an answer ends in \r, an announce in \n
    std::string l = Serial.tx.substr(lineStart, p - lineStart); lineStart = p + 1;
    if (l.find("@HC") != std::string::npos) { answers++; CHECK(l.rfind(";S0@HCF:v=1,d=1,s=1,i=00,p=", 0) == 0); CHECK_EQ((int)l.size(), 3 + CAL_REPLY_MAX - 1); }
    else if (l.find("@WDP") != std::string::npos) { announces++; CHECK(l.rfind("@WDP", 0) == 0); CHECK(l.back() == '}'); }
  }
  CHECK_EQ(answers, asked); CHECK(announces >= 6);
}
SCENARIO(cal_ignores_what_is_not_a_whole_calibration_line) {
  run(1); long m = g_servoMoves; Serial.tx.clear();
  const char* bad[] = {"HFJ\r", "HFJ1445109\r", "HFJ04991092\r", "HFJ14452501\r", "HAJ14451092\r", "HXD\r", "HFW914451092\r", "HFW31445109\r",
                       "HFI2\r", "HFI12\r", "HFD0\r", "HFQ\r", "HFQ0\r", "HFQ000\r", "HFJ14451092|5\r", "HFD|1\r", "FJ14451092\r", "FW314451092\r", "FD\r", "FQ00\r"};
  for (const char* b : bad) {
    line(b, 0.05);
    for (int hp = 0; hp < HPCOUNT; hp++) { CHECK(HP_command[hp].HPFunction > 99); CHECK(!dnCalHold[hp].active); }
  }
  run(1);
  CHECK_EQ(g_servoMoves, m); CHECK_EQ(EEPROM.writes, 0); CHECK(Serial.tx.find("@HC") == std::string::npos);
  line("HFB128\r", 0.1); CHECK_EQ(EEPROM.writes, 0);  // brightness is still brightness
}
