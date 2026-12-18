// Host unit tests for src/mesh/aim_slot.h: the ESP32 build keeps only the newest aim line a holo.
// Copyright (c) 2026 Travis Cook. SPDX-License-Identifier: MIT
#include "../../src/mesh/line_queue.h"
#include "../../src/mesh/aim_slot.h"
#include <cstdio>
#include <cstring>

static int g_fail = 0, g_total = 0;
#define CHECK(cond) do { g_total++; if(!(cond)){ g_fail++; \
  printf("FAIL %s:%d  %s\n", __FILE__, __LINE__, #cond);} } while(0)

typedef AimSlots<NoLock, 32> S;

static void test_which_lines() {
  CHECK(aimLineUnit("F1071281280", '7') == 0);
  CHECK(aimLineUnit("R1071281280", '7') == 1);
  CHECK(aimLineUnit("T107", '7') == 2);
  CHECK(aimLineUnit("A1071281280", '7') == -1);   // several holos: no aim
  CHECK(aimLineUnit("F1011", '7') == -1);
  CHECK(aimLineUnit("F0071", '7') == -1);         // an LED command
  CHECK(aimLineUnit("", '7') == -1);
  CHECK(aimLineUnit("F", '7') == -1);
  CHECK(aimLineUnit("F10", '7') == -1);
  CHECK(aimLineUnit("!HFL:c=1", '7') == -1);
  CHECK(aimLineUnit("F108", '8') == 0 && aimLineUnit("F108", '7') == -1);
}

static void test_newest_wins() {
  S s; char out[32]; uint8_t from = 0;
  CHECK(!s.take(out, &from));
  CHECK(s.offer(1, "F1070000001"));
  CHECK(s.offer(1, "F1070100002"));
  CHECK(s.offer(2, "F1070200003\r"));             // the terminator is cut
  CHECK(s.take(out, &from) && strcmp(out, "F1070200003") == 0 && from == 2);
  CHECK(!s.take(out, &from));                     // one line, not three
}

static void test_other_lines_go_to_the_queue() {
  S s; char out[32]; uint8_t from = 0;
  CHECK(!s.offer(1, "F1012"));
  CHECK(!s.offer(1, "A0055"));
  CHECK(!s.offer(1, "A1071281280"));              // the parser ignores it; it is not aim traffic
  CHECK(!s.take(out, &from));
}

static void test_done_empties_the_slot() {
  S s; char out[32]; uint8_t from = 0;
  CHECK(s.offer(1, "F1070000001"));
  CHECK(s.offer(1, "R1070000001"));
  CHECK(!s.offer(1, "F108"));                     // "aim done" goes in the queue itself...
  CHECK(s.take(out, &from) && out[0] == 'R');     // ...and the front holo's waiting line is gone
  CHECK(!s.take(out, &from));
}

static void test_a_newer_servo_command_drops_the_waiting_line() {
  struct { const char* line; int left; } cases[] = {
    {"S4", 0}, {"S1|5", 0}, {"A198", 0}, {"F1011", 2}, {"R104", 2}, {"T199", 2}, {"X198", 1}, {"Y1011", 1}, {"Z198", 1},
    {"A0055", 3}, {"F003", 3}, {"!HFL:c=1", 3}, {"HAB90", 3}, {"F", 3}, {"", 3}};
  for (auto& c : cases) {
    S s;
    s.offer(1, "F1070000001"); s.offer(1, "R1070000001"); s.offer(1, "T1070000001");
    CHECK(!s.offer(1, c.line));
    CHECK(s.clear() == c.left);
  }
  S s; char out[32]; uint8_t from = 0;                 // an aim line that comes after the command still runs
  s.offer(1, "F1070000001"); s.offer(1, "F1011"); CHECK(s.offer(1, "F1070000002"));
  CHECK(s.take(out, &from) && strcmp(out, "F1070000002") == 0);
}

static void test_holos_take_turns() {
  S s; char out[32]; uint8_t from = 0;
  s.offer(1, "F1070000001"); s.offer(1, "T1070000001");
  CHECK(s.take(out, &from) && out[0] == 'F');
  s.offer(1, "F1070000002");                      // the front holo is refilled before the top one is taken
  CHECK(s.take(out, &from) && out[0] == 'T');
  CHECK(s.take(out, &from) && out[0] == 'F');
  s.offer(1, "F1070000003"); s.offer(1, "R1070000001");
  CHECK(s.clear() == 2 && !s.take(out, &from));
}

static void test_long_line_is_cut() {
  S s; char out[32]; uint8_t from = 0;
  char big[80]; memset(big, '5', sizeof big); memcpy(big, "F107", 4); big[79] = '\0';
  CHECK(s.offer(1, big));
  CHECK(s.take(out, &from) && strlen(out) == 31);
}

int main() {
  test_which_lines(); test_newest_wins(); test_other_lines_go_to_the_queue();
  test_done_empties_the_slot(); test_a_newer_servo_command_drops_the_waiting_line(); test_holos_take_turns(); test_long_line_is_cut();
  CHECK(servoLineUnits("HFJ15001500") == 1 && servoLineUnits("HRJ15001500") == 2 && servoLineUnits("HTJ15001500") == 4);
  CHECK(servoLineUnits("HFB5") == 0 && servoLineUnits("HFQ00") == 0 && servoLineUnits("H") == 0 && servoLineUnits("HF") == 0);
  printf("aim slots: %d/%d checks passed\n", g_total - g_fail, g_total);
  return g_fail ? 1 : 0;
}
