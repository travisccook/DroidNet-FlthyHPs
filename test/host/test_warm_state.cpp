// Host unit tests for src/mesh/warm_state.h. Copyright (c) 2026 Travis Cook. SPDX-License-Identifier: MIT
#include "../../src/mesh/warm_state.h"
#include <cstdio>
static int g_fail = 0, g_total = 0;
#define CHECK(cond) do { g_total++; if(!(cond)){ g_fail++; printf("FAIL %s:%d  %s\n", __FILE__, __LINE__, #cond);} } while(0)

static WarmState made() {
  WarmState w; memset(&w, 0, sizeof w);
  w.twitchLED[0] = 1; w.twitchLED[1] = 2; w.twitchLED[2] = 2; w.twitchHP[1] = 1; w.offOverride[2] = 1; w.restarts = 1;
  warmSeal(w); return w;
}
int main() {
  CHECK(warmValid(made()));
  WarmState z; memset(&z, 0, sizeof z); CHECK(!warmValid(z));          // power-up noise
  memset(&z, 0xFF, sizeof z); CHECK(!warmValid(z));
  { WarmState w = made(); w.restarts ^= 1; CHECK(!warmValid(w)); }      // any field that changed without a seal
  for (int i = 0; i < 3; i++) {
    { WarmState w = made(); w.twitchHP[i] ^= 1;    CHECK(!warmValid(w)); }
    { WarmState w = made(); w.twitchLED[i] ^= 1;   CHECK(!warmValid(w)); }
    { WarmState w = made(); w.offOverride[i] ^= 1; CHECK(!warmValid(w)); }
  }
  { WarmState w = made(); w.twitchLED[0] = 7; warmSeal(w); CHECK(!warmValid(w)); }   // sealed, but no such setting
  CHECK(watchdogMayRestart(0, 1000) && watchdogMayRestart(1, 1000));
  CHECK(!watchdogMayRestart(2, 1000) && !watchdogMayRestart(2, 3599999) && watchdogMayRestart(2, 3600000));
  CHECK(!watchdogMayRestart(200, 1000) && watchdogMayRestart(200, 3600000));
  CHECK(!watchdogCured(8000, 0, 100));                                  // heard just after a boot: no cure
  CHECK(watchdogCured(600000, 0, 100));
  CHECK(!watchdogCured(600000, 1, 100) && !watchdogCured(600000, 0, 60000) && !watchdogCured(600000, 0, 0xFFFFFFFFu));
  CHECK(watchdogMayInterrupt(false, 0) && !watchdogMayInterrupt(true, 1799999) && watchdogMayInterrupt(true, 1800000));
  printf("warm state: %d/%d checks passed\n", g_total - g_fail, g_total);
  return g_fail ? 1 : 0;
}
