// Host unit tests for src/aim/holo_aim.h: the aim line's grammar, which lines count, the deadman,
// and where a stick position puts a servo. Copyright (c) 2026 Travis Cook. SPDX-License-Identifier: MIT
#include "../../src/aim/holo_aim.h"
#include <cstdio>
#include <cstring>

static int g_fail = 0, g_total = 0;
#define CHECK(cond) do { g_total++; if(!(cond)){ g_fail++; \
  printf("FAIL %s:%d  %s\n", __FILE__, __LINE__, #cond);} } while(0)

static bool parse(const char* s, uint8_t& x, uint8_t& y, uint8_t& q) { return aimParse(s, (uint8_t)strlen(s), x, y, q); }

static void test_parse() {
  uint8_t x = 1, y = 2, q = 3;
  CHECK(parse("F1070002559", x, y, q) && x == 0 && y == 255 && q == 9);
  CHECK(parse("T1071281280", x, y, q) && x == 128 && y == 128 && q == 0);
  x = 7; y = 8; q = 9;
  CHECK(!parse("F107", x, y, q));                 // no values
  CHECK(!parse("F107000255", x, y, q));           // no counter
  CHECK(!parse("F10700025599", x, y, q));         // too long
  CHECK(!parse("F1072560000", x, y, q));          // X over 255
  CHECK(!parse("F1070009990", x, y, q));          // Y over 255
  CHECK(!parse("F10700a2550", x, y, q));          // not a digit
  CHECK(!parse("F107000 550", x, y, q));
  CHECK(!parse("F107000255x", x, y, q));
  CHECK(!parse("F107-012550", x, y, q));
  CHECK(x == 7 && y == 8 && q == 9);              // a refused line leaves the outputs alone
}

static void test_counter_order() {
  AimState a;
  CHECK(a.accept(7, 1000) && a.active);           // the first line always counts
  CHECK(a.accept(8, 1050));
  CHECK(!a.accept(8, 1060));                      // the same line again (a retry)
  CHECK(!a.accept(7, 1070));                      // an older one arriving late
  CHECK(a.accept(9, 1100));
  CHECK(a.accept(0, 1150));                       // round again
  CHECK(!a.accept(9, 1160));
  CHECK(a.accept(3, 1200));                       // lines 1 and 2 were lost
  CHECK(a.accept(8, 1250));                       // five ahead is still newer
  CHECK(!a.accept(4, 1300));                      // six ahead is four behind
  CHECK(a.lastSeq == 8 && a.lastMs == 1250);      // a dropped line doesn't feed the deadman
}

static void test_deadman() {
  AimState a;
  CHECK(!a.expired(5000));                        // not aiming: nothing to end
  a.accept(1, 1000);
  CHECK(!a.expired(1000 + AIM_DEADMAN_MS - 1));
  CHECK(a.expired(1000 + AIM_DEADMAN_MS) && !a.active);
  CHECK(!a.expired(1000 + AIM_DEADMAN_MS + 1));   // once
  CHECK(a.accept(1, 3000));                       // a new aim starts with any counter, the old one too
  a.done();
  CHECK(!a.active && !a.expired(9000));
  AimState w;                                     // millis() wrapping in the middle of an aim
  w.accept(0, 0xFFFFFF00u);
  CHECK(!w.expired(0x00000010u));                 // 272 ms later
  CHECK(w.expired(0x00000100u));                  // 512 ms later
}

// The front holo's first servo, as calibrated in src/main.cpp (HPpos order).
static const uint16_t P[9] = {1655, 1445, 1218, 1788, 1378, 1844, 1154, 903, 1864};
static uint16_t at(uint8_t x, uint8_t y) { return aimPulse(P, x, y, false, false); }

static void test_calibrated_points() {
  CHECK(at(128, 128) == P[1]);                    // center
  CHECK(at(0, 128) == P[3]);                      // left
  CHECK(at(255, 128) == P[6]);                    // right
  CHECK(at(128, 0) == P[2]);                      // up
  CHECK(at(128, 255) == P[0]);                    // down
  CHECK(at(0, 0) == P[4]);                        // upper left
  CHECK(at(0, 255) == P[5]);                      // lower left
  CHECK(at(255, 0) == P[7]);                      // upper right
  CHECK(at(255, 255) == P[8]);                    // lower right
}

static void test_between_points() {
  CHECK(at(64, 128) == (P[1] + P[3]) / 2 || at(64, 128) == (P[1] + P[3] + 1) / 2);   // halfway to the left
  CHECK(at(128, 64) == (P[1] + P[2]) / 2 || at(128, 64) == (P[1] + P[2] + 1) / 2);   // halfway up
  // Every stick position lies inside its quarter's four calibrated corners, and one step of the
  // stick never moves the servo further than that quarter's widest edge allows.
  uint16_t lo = 65535, hi = 0;
  for (int i = 0; i < 9; i++) { if (P[i] < lo) lo = P[i]; if (P[i] > hi) hi = P[i]; }
  int worst = 0;
  for (int y = 0; y < 256; y++)
    for (int x = 0; x < 256; x++) {
      const uint16_t v = at((uint8_t)x, (uint8_t)y);
      if (v < lo || v > hi) { CHECK(false); return; }
      if (x) { int d = (int)v - (int)at((uint8_t)(x - 1), (uint8_t)y); if (d < 0) d = -d; if (d > worst) worst = d; }
      if (y) { int d = (int)v - (int)at((uint8_t)x, (uint8_t)(y - 1)); if (d < 0) d = -d; if (d > worst) worst = d; }
    }
  CHECK(worst <= (hi - lo) / 127 + 2);            // no jump where two quarters meet (the widest edge a step, and rounding)
}

static void test_invert() {
  CHECK(aimPulse(P, 0, 128, true, false) == P[6]);     // stick left, holo right
  CHECK(aimPulse(P, 255, 128, true, false) == P[3]);
  CHECK(aimPulse(P, 128, 0, false, true) == P[0]);     // stick up, holo down
  CHECK(aimPulse(P, 0, 0, true, true) == P[8]);
  CHECK(aimPulse(P, 128, 128, true, true) == at(127, 127));   // the middle lands one step off center
}

int main() {
  test_parse(); test_counter_order(); test_deadman();
  test_calibrated_points(); test_between_points(); test_invert();
  printf("holo aim core: %d/%d checks passed\n", g_total - g_fail, g_total);
  return g_fail ? 1 : 0;
}
