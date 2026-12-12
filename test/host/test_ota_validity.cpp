// Host unit tests for src/ota/ota_validity.h — the 30 s keep-or-roll-back gate for a new image.
// Copyright (c) 2026 Travis Cook. SPDX-License-Identifier: MIT
#include "../../src/ota/ota_validity.h"
#include <cstdio>

using namespace flthyota;

static int g_fail = 0, g_total = 0;
#define CHECK(cond) do { g_total++; if(!(cond)){ g_fail++; \
  printf("FAIL %s:%d  %s\n", __FILE__, __LINE__, #cond);} } while(0)

static void test_not_pending_never_fires() {
  ValidityGate g; g.begin(false, 0);
  CHECK(g.poll(0) == Verdict::NONE);
  CHECK(g.poll(30001) == Verdict::NONE);
  g.meshHeard();
  CHECK(g.poll(1000000) == Verdict::NONE);
}

static void test_heard_in_window_valid_once() {
  ValidityGate g; g.begin(true, 0);
  g.meshHeard();
  CHECK(g.poll(10) == Verdict::VALID);
  CHECK(g.poll(20) == Verdict::NONE);
  CHECK(g.poll(40000) == Verdict::NONE);
}

static void test_silent_window_invalid() {
  ValidityGate g; g.begin(true, 0);
  CHECK(g.poll(29999) == Verdict::NONE);
  CHECK(g.poll(30000) == Verdict::INVALID);
  CHECK(g.poll(30001) == Verdict::NONE);
}

static void test_heard_late_still_invalid() {
  ValidityGate g; g.begin(true, 0);
  CHECK(g.poll(30000) == Verdict::INVALID);
  g.meshHeard();
  CHECK(g.poll(30010) == Verdict::NONE);
}

static void test_wraps() {
  ValidityGate g; g.begin(true, 0xFFFFF000u);
  CHECK(g.poll(0x00000100u) == Verdict::NONE);
  CHECK(g.poll(0x00007000u) == Verdict::INVALID);
}

int main() {
  test_not_pending_never_fires();
  test_heard_in_window_valid_once();
  test_silent_window_invalid();
  test_heard_late_still_invalid();
  test_wraps();
  if (g_fail) { printf("FAILED %d/%d checks\n", g_fail, g_total); return 1; }
  printf("OK  %d/%d checks passed\n", g_total, g_total);
  return 0;
}
