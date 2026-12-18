// Host unit tests for src/droidnet/command_guard.h. Copyright (c) 2026 Travis Cook. SPDX-License-Identifier: MIT
#include "../../src/droidnet/command_guard.h"
#include <cstdio>
#include <initializer_list>
static int g_fail = 0, g_total = 0;
#define CHECK(cond) do { g_total++; if(!(cond)){ g_fail++; printf("FAIL %s:%d  %s\n", __FILE__, __LINE__, #cond);} } while(0)

int main() {
  for (int p = 0; p <= 8; p++) CHECK(dnCommandValid(1, 1, p, -1));
  for (int p : {9, 10, 17, 74, -1, -15, 207}) CHECK(!dnCommandValid(1, 1, p, -1));   // F1019, F101A, F101z, F101/...
  for (int f = 0; f < 255; f++) CHECK(dnCommandValid(1, (uint8_t)f, 1, -1) == (f <= 8 || f == 98 || f == 99));
  CHECK(dnCommandValid(1, 255, 1, -1));                       // "F1" has no function
  CHECK(dnCommandValid(1, 4, 9, -1));                         // only function 1 takes a position
  for (int c = -1; c <= 9; c++) CHECK(dnCommandValid(0, 5, c, -1));
  for (int c : {10, 17, 74}) CHECK(!dnCommandValid(0, 5, c, -1));
  CHECK(dnCommandValid(0, 3, 5, 9) && !dnCommandValid(0, 3, 5, 10));                 // dim pulse speed
  CHECK(dnCommandValid(0, 5, 5, 40));                         // ignored by every other look
  CHECK(dnCommandValid(255, 255, -1, -1));
  printf("command guard: %d/%d checks passed\n", g_total - g_fail, g_total);
  return g_fail ? 1 : 0;
}
