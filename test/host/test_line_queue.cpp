// Host unit tests for src/mesh/line_queue.h — the hand-off from WCB_Client's Wi-Fi-task
// callback to loop(). Copyright (c) 2026 Travis Cook. SPDX-License-Identifier: MIT
#include "../../src/mesh/line_queue.h"
#include <cstdio>
#include <cstring>
#include <string>

static int g_fail = 0, g_total = 0;
#define CHECK(cond) do { g_total++; if(!(cond)){ g_fail++; \
  printf("FAIL %s:%d  %s\n", __FILE__, __LINE__, #cond);} } while(0)

typedef LineQueue<NoLock, 4, 96> Q;

static void test_fifo_order() {
  Q q; char out[96]; uint8_t s = 0;
  CHECK(q.push(1, "F0011"));
  CHECK(q.push(2, "R0021"));
  CHECK(q.push(3, "!HFE:x"));
  CHECK(q.pop(out, &s) && strcmp(out, "F0011") == 0 && s == 1);
  CHECK(q.pop(out, &s) && strcmp(out, "R0021") == 0 && s == 2);
  CHECK(q.pop(out, &s) && strcmp(out, "!HFE:x") == 0 && s == 3);
}

static void test_empty_pop_false() {
  Q q; char out[96]; uint8_t s = 0;
  CHECK(!q.pop(out, &s));
}

static void test_full_drops_newest() {
  Q q; char out[96]; uint8_t s = 0;
  CHECK(q.push(1, "L1")); CHECK(q.push(1, "L2")); CHECK(q.push(1, "L3")); CHECK(q.push(1, "L4"));
  CHECK(!q.push(1, "L5"));
  CHECK(q.dropped() == 1);
  CHECK(q.pop(out, &s) && strcmp(out, "L1") == 0);
  CHECK(q.pop(out, &s) && strcmp(out, "L2") == 0);
  CHECK(q.pop(out, &s) && strcmp(out, "L3") == 0);
  CHECK(q.pop(out, &s) && strcmp(out, "L4") == 0);
  CHECK(!q.pop(out, &s));
}

static void test_truncates_at_95() {
  Q q; char out[96]; uint8_t s = 0;
  std::string longLine(200, 'x');
  for (int i = 0; i < 200; i++) longLine[i] = (char)('a' + i % 26);
  CHECK(q.push(1, longLine.c_str()));
  CHECK(q.pop(out, &s));
  CHECK(strlen(out) == 95);
  CHECK(std::string(out) == longLine.substr(0, 95));
}

static void test_stops_at_crlf() {
  Q q; char out[96]; uint8_t s = 0;
  CHECK(q.push(1, "F0011\r\nT0021"));
  CHECK(q.pop(out, &s) && strcmp(out, "F0011") == 0);
  CHECK(!q.pop(out, &s));
}

static void test_empty_line_ignored() {
  Q q; char out[96]; uint8_t s = 0;
  CHECK(!q.push(1, ""));
  CHECK(!q.push(1, "\r"));
  CHECK(!q.push(1, "\n"));
  CHECK(!q.pop(out, &s));
  CHECK(q.dropped() == 0);
}

static void test_wraps_indices() {
  Q q; char out[96]; uint8_t s = 0;
  for (int i = 0; i < 10; i++) {
    char line[8]; snprintf(line, sizeof(line), "C%d", i);
    CHECK(q.push((uint8_t)i, line));
    CHECK(q.pop(out, &s) && strcmp(out, line) == 0 && s == (uint8_t)i);
  }
}

static void test_dropped_saturates() {
  Q q;
  q.push(1, "A"); q.push(1, "B"); q.push(1, "C"); q.push(1, "D");
  for (long i = 0; i < 70000; i++) q.push(1, "E");
  CHECK(q.dropped() == 65535);
}

static void test_clear_discards_and_counts() {
  Q q; char out[96]; uint8_t s = 0;
  CHECK(q.clear() == 0);
  q.push(1, "A"); q.push(2, "B"); q.push(3, "C");
  CHECK(q.clear() == 3);
  CHECK(!q.pop(out, &s));
  CHECK(q.push(4, "D") && q.pop(out, &s) && strcmp(out, "D") == 0 && s == 4);   // usable after clear
}

int main() {
  test_clear_discards_and_counts();
  test_fifo_order();
  test_empty_pop_false();
  test_full_drops_newest();
  test_truncates_at_95();
  test_stops_at_crlf();
  test_empty_line_ignored();
  test_wraps_indices();
  test_dropped_saturates();
  if (g_fail) { printf("FAILED %d/%d\n", g_fail, g_total); return 1; }
  printf("OK  %d/%d checks passed\n", g_total, g_total);
  return 0;
}
