// Host unit tests for src/cal/holo_cal.h: the calibration commands' grammar, the saved form and
// what refuses it, what a save changes, and the answer line.
// Copyright (c) 2026 Travis Cook. SPDX-License-Identifier: MIT
#include "../../src/cal/holo_cal.h"
#include <cstdio>
#include <cstring>

static int g_fail = 0, g_total = 0;
#define CHECK(cond) do { g_total++; if(!(cond)){ g_fail++; \
  printf("FAIL %s:%d  %s\n", __FILE__, __LINE__, #cond);} } while(0)

static bool parse(const char* s, CalCmd& c, bool piped = false) { return calParse(s, (uint8_t)strlen(s), piped, c); }

static CalData table() {
  CalData d;
  for (int hp = 0; hp < 3; hp++) {
    for (int p = 0; p < 9; p++) for (int s = 0; s < 2; s++) d.pos[hp][p][s] = (uint16_t)(1000 + hp * 300 + p * 20 + s);
    d.flags[hp] = 0;
  }
  return d;
}

static void test_parse() {
  CalCmd c;
  CHECK(parse("HFJ14451092", c) && c.verb == CAL_JOG && c.hp == 0 && c.pulse[0] == 1445 && c.pulse[1] == 1092);
  CHECK(parse("HRJ05002500", c) && c.hp == 1 && c.pulse[0] == 500 && c.pulse[1] == 2500);
  CHECK(parse("HTW812341567", c) && c.verb == CAL_WRITE && c.hp == 2 && c.pos == 8 && c.pulse[0] == 1234 && c.pulse[1] == 1567);
  CHECK(parse("HFW010001000", c) && c.pos == 0);
  CHECK(parse("HFI10", c) && c.verb == CAL_INVERT && c.flags == CAL_INVERT_X);
  CHECK(parse("HFI01", c) && c.flags == CAL_INVERT_Y);
  CHECK(parse("HFI11", c) && c.flags == (CAL_INVERT_X | CAL_INVERT_Y));
  CHECK(parse("HFI00", c) && c.flags == 0);
  CHECK(parse("HRD", c) && c.verb == CAL_DEFAULTS && c.hp == 1);
  CHECK(parse("HTE", c) && c.verb == CAL_END && c.hp == 2);
  CHECK(parse("HFQ00", c) && c.verb == CAL_QUERY && c.route == 0);
  CHECK(parse("HFQ07", c) && c.route == 7);
  CHECK(parse("HFQ99", c) && c.route == 99);
}

static void test_refused() {
  const char* bad[] = {
    "", "H", "HF", "HFJ", "HFJ1445109", "HFJ144510921", "HFJ04991092", "HFJ14452501", "HFJ1445a092", "HFJ-4451092",
    "HAJ14451092", "HXJ14451092", "HfJ14451092", "hFJ14451092", "FJ14451092", "HFj14451092",
    "HFW14451092", "HFW9144510920", "HFW914451092", "HFWa14451092", "HFW31445109", "HFW3144510921", "HFW304991092", "HFW314452501",
    "HFI", "HFI1", "HFI12", "HFI111", "HFIxy", "HFD0", "HFDD", "HFE0", "HFQ", "HFQ0", "HFQ000", "HFQa0", "HFQ0a",
    "HFB128", "HFK", "HFZ00", "HF 14451092", " HFD"};
  for (const char* b : bad) {
    CalCmd c; c.verb = CAL_QUERY; c.hp = 9; c.route = 42;
    CHECK(!parse(b, c));
    CHECK(c.verb == CAL_QUERY && c.hp == 9 && c.route == 42);     // a refused line leaves the output alone
  }
  CalCmd c;
  CHECK(!parse("HFJ14451092", c, true));                          // a piped line is refused whatever it says
  CHECK(!parse("HFD", c, true));
  CHECK(!calParse(nullptr, 5, false, c));
  CHECK(!calParse("HFD", 2, false, c));                           // the length given is the line's length
  for (char ch = 0; ch < 127; ch++)                               // the verbs, and only the verbs
    CHECK(calIsVerb(ch) == (ch == 'J' || ch == 'E' || ch == 'W' || ch == 'I' || ch == 'D' || ch == 'Q'));
  CHECK(!calIsVerb('B'));                                         // brightness keeps its own branch
}

static void test_saved_form() {
  CalData d = table(); d.flags[1] = CAL_INVERT_X; d.flags[2] = CAL_INVERT_X | CAL_INVERT_Y;
  uint8_t blob[CAL_BLOB_LEN];
  calEncode(d, blob);
  CHECK(blob[0] == 'H' && blob[1] == 'C' && blob[2] == CAL_BLOB_VER);
  CHECK(blob[3] == (1000 & 0xFF) && blob[4] == (1000 >> 8));      // little endian, whatever the processor
  CalData r; memset(&r, 0, sizeof r);
  CHECK(calDecode(blob, r) && memcmp(&r, &d, sizeof d) == 0);

  CalData keep = table(); keep.pos[0][0][0] = 777;
  for (int i = 0; i < CAL_BLOB_LEN; i++) {                        // any one damaged byte: refused, table untouched
    uint8_t x[CAL_BLOB_LEN]; memcpy(x, blob, sizeof x); x[i] ^= 0x10;
    CalData t = keep;
    CHECK(!calDecode(x, t) && memcmp(&t, &keep, sizeof t) == 0);
  }
  uint8_t blank[CAL_BLOB_LEN]; memset(blank, 0xFF, sizeof blank); // a blank EEPROM
  CalData t = keep; CHECK(!calDecode(blank, t) && memcmp(&t, &keep, sizeof t) == 0);
  memset(blank, 0, sizeof blank); CHECK(!calDecode(blank, t));

  // A table with a pulse out of range, or an unknown switch, is refused even with a good CRC.
  CalData bad = table(); bad.pos[2][8][1] = 2501; calEncode(bad, blob); CHECK(!calDecode(blob, t));
  bad = table(); bad.pos[0][0][0] = 499; calEncode(bad, blob); CHECK(!calDecode(blob, t));
  bad = table(); bad.flags[0] = 4; calEncode(bad, blob); CHECK(!calDecode(blob, t));
  bad = table(); bad.pos[0][0][0] = 500; bad.pos[2][8][1] = 2500; calEncode(bad, blob); CHECK(calDecode(blob, t));
  calEncode(d, blob); blob[2] = CAL_BLOB_VER + 1;                 // another version
  CHECK(!calDecode(blob, t));
  CHECK(calCrc((const uint8_t*)"123456789", 9) == 0x29B1);        // CRC-16/CCITT-FALSE's check value
}

static void test_apply() {
  const CalData builtIn = table();
  CalData d = builtIn; CalCmd c;
  CHECK(parse("HRW315001600", c) && calApply(c, d, builtIn));
  CHECK(d.pos[1][3][0] == 1500 && d.pos[1][3][1] == 1600);
  CHECK(!calApply(c, d, builtIn));                                // the same values again: nothing to save
  CalData other = d; other.pos[1][3][0] = builtIn.pos[1][3][0]; other.pos[1][3][1] = builtIn.pos[1][3][1];
  CHECK(memcmp(&other, &builtIn, sizeof other) == 0);             // and only that pair changed
  CHECK(!calIsBuiltIn(1, d, builtIn) && calIsBuiltIn(0, d, builtIn) && calIsBuiltIn(2, d, builtIn));

  CHECK(parse("HRI10", c) && calApply(c, d, builtIn) && d.flags[1] == CAL_INVERT_X && !calApply(c, d, builtIn));
  CHECK(parse("HFW011001200", c) && calApply(c, d, builtIn));
  CHECK(parse("HRD", c) && calApply(c, d, builtIn));              // the rear holo's built-in values are back...
  CHECK(calIsBuiltIn(1, d, builtIn) && d.flags[1] == 0);
  CHECK(d.pos[0][0][0] == 1100 && !calIsBuiltIn(0, d, builtIn));  // ...and the front holo's saved one stays
  CHECK(!calApply(c, d, builtIn));
  CHECK(parse("HFJ14451092", c) && !calApply(c, d, builtIn));     // a jog, an ask and an end save nothing
  CHECK(parse("HFQ00", c) && !calApply(c, d, builtIn));
  CHECK(parse("HFE", c) && !calApply(c, d, builtIn));
  c.verb = CAL_WRITE; c.hp = 3; CHECK(!calApply(c, d, builtIn));  // never outside the table
  c.hp = 0; c.pos = 9; CHECK(!calApply(c, d, builtIn));
}

static void test_reply() {
  CalData d = table(); d.flags[0] = CAL_INVERT_Y;
  char out[CAL_REPLY_MAX + 8]; memset(out, '#', sizeof out);
  const uint8_t n = calReply(out, CAL_REPLY_MAX, 0, d, false, true);
  CHECK(n == strlen(out) && n == CAL_REPLY_MAX - 1 && out[CAL_REPLY_MAX] == '#');
  CHECK(strcmp(out, "@HCF:v=1,d=0,s=1,i=01,p=10001001,10201021,10401041,10601061,10801081,11001101,11201121,11401141,11601161") == 0);
  CHECK(calReply(out, CAL_REPLY_MAX, 1, d, true, false) && strncmp(out, "@HCR:v=1,d=1,s=0,i=00,p=13001301,", 33) == 0);
  CHECK(calReply(out, CAL_REPLY_MAX, 2, d, true, true) && strncmp(out, "@HCT:", 5) == 0);
  for (int hp = 0; hp < 3; hp++) for (int p = 0; p < 9; p++) for (int s = 0; s < 2; s++) d.pos[hp][p][s] = 2500;
  d.flags[2] = 3;
  CHECK(calReply(out, CAL_REPLY_MAX, 2, d, false, false) == CAL_REPLY_MAX - 1);   // every answer is the same length
  CHECK(strlen(out) == CAL_REPLY_MAX - 1 && out[CAL_REPLY_MAX] == '#');
  for (const char* p = out; *p; p++) CHECK(*p != ';' && *p != '^' && *p != '?' && *p != '|' && *p != ' ');           // nothing a WCB acts on
  CHECK(calReply(out, CAL_REPLY_MAX - 1, 0, d, false, true) == 0);                                                  // too small a buffer
  CHECK(calReply(out, CAL_REPLY_MAX, 3, d, false, true) == 0);
}

static void test_hold() {
  CalHold h;
  CHECK(!h.active && !h.expired(1000000));
  h.jog(5000); CHECK(h.active && !h.expired(5000) && !h.expired(5000 + CAL_HOLD_MS - 1) && h.expired(5000 + CAL_HOLD_MS));
  h.jog(5000 + CAL_HOLD_MS - 1); CHECK(!h.expired(5000 + CAL_HOLD_MS));       // each jog line starts the time again
  h.done(); CHECK(!h.active && !h.expired(0xFFFFFFFFu));
  h.jog(0xFFFFFF00u); CHECK(!h.expired(100) && h.expired((uint32_t)(0xFFFFFF00u + CAL_HOLD_MS)));   // across millis() rolling over
}

int main() {
  test_parse(); test_refused(); test_saved_form(); test_apply(); test_reply(); test_hold();
  printf("holo cal core: %d/%d checks passed\n", g_total - g_fail, g_total);
  return g_fail ? 1 : 0;
}
