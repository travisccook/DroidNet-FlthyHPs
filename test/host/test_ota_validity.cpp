// Host unit tests for src/ota/ota_validity.h — the 30 s keep-or-roll-back gate for a new image.
// Copyright (c) 2026 Travis Cook. SPDX-License-Identifier: MIT
#include "../../src/ota/ota_validity.h"
#include <cstdio>
#include <initializer_list>

using namespace flthyota;

static int g_fail = 0, g_total = 0;
#define CHECK(cond) do { g_total++; if(!(cond)){ g_fail++; \
  printf("FAIL %s:%d  %s\n", __FILE__, __LINE__, #cond);} } while(0)

static void test_not_pending_never_fires() {
  ValidityGate g; g.begin(false, 0);
  CHECK(!g.armed());
  g.meshHeard();
  for (uint32_t t : {0u, 30001u, 120000u, 180000u, 1000000u}) CHECK(g.poll(t, true) == Verdict::NONE);
}

static void test_heard_both_ways_valid_once_after_the_minimum() {
  ValidityGate g; g.begin(true, 0);
  g.meshHeard();
  CHECK(g.poll(10, true) == Verdict::NONE);            // too soon: it may still crash
  CHECK(g.poll(119999, true) == Verdict::NONE);
  CHECK(g.poll(120000, true) == Verdict::VALID);
  CHECK(!g.armed());
  CHECK(g.poll(120001, true) == Verdict::NONE);
  CHECK(g.poll(200000, false) == Verdict::NONE);
}

static void test_hears_but_is_not_heard_invalid() {    // the 20 dBm fault of 2026-12-18
  ValidityGate g; g.begin(true, 0);
  g.meshHeard();
  CHECK(g.poll(8000, true) == Verdict::NONE);          // heard for the first seconds, then not
  CHECK(g.poll(120000, false) == Verdict::NONE);
  CHECK(g.poll(179999, false) == Verdict::NONE);
  CHECK(g.poll(180000, false) == Verdict::INVALID);
  CHECK(g.poll(180001, true) == Verdict::NONE);
}

static void test_heard_late_but_before_the_deadline_valid() {
  ValidityGate g; g.begin(true, 0);
  g.meshHeard();
  CHECK(g.poll(150000, false) == Verdict::NONE);
  CHECK(g.poll(170000, true) == Verdict::VALID);
}

static void test_silent_window_invalid() {
  ValidityGate g; g.begin(true, 0);
  CHECK(g.poll(29999, false) == Verdict::NONE);
  CHECK(g.poll(30000, false) == Verdict::INVALID);
  CHECK(g.poll(30001, false) == Verdict::NONE);
  g.meshHeard();
  CHECK(g.poll(120000, true) == Verdict::NONE);
}

static void test_wraps() {
  ValidityGate g; g.begin(true, 0xFFFFF000u);
  CHECK(g.poll(0x00000100u, false) == Verdict::NONE);
  CHECK(g.poll(0x00007000u, false) == Verdict::INVALID);
}

int main() {
  test_not_pending_never_fires();
  test_heard_both_ways_valid_once_after_the_minimum();
  test_hears_but_is_not_heard_invalid();
  test_heard_late_but_before_the_deadline_valid();
  test_silent_window_invalid();
  test_wraps();
  if (g_fail) { printf("FAILED %d/%d checks\n", g_fail, g_total); return 1; }
  printf("OK  %d/%d checks passed\n", g_total, g_total);
  return 0;
}
