// Host unit tests for src/ota/ota_core.h — the target side of the WCB relay OTA protocol.
// Copyright (c) 2026 Travis Cook. SPDX-License-Identifier: MIT
#include "../../src/ota/ota_core.h"
#include <cstdio>
#include <cstring>
#include <vector>

using namespace flthyota;

static int g_fail = 0, g_total = 0;
#define CHECK(cond) do { g_total++; if(!(cond)){ g_fail++; \
  printf("FAIL %s:%d  %s\n", __FILE__, __LINE__, #cond);} } while(0)

struct FakeFlash {
  uint32_t slot = 1966080;
  bool failBegin = false, failWrite = false, failEnd = false;
  int beginCalls = 0, writeCalls = 0, endCalls = 0, abortCalls = 0;
  std::vector<uint8_t> bytes;
  uint32_t slotSize() { return slot; }
  bool begin(uint32_t) { beginCalls++; bytes.clear(); return !failBegin; }
  bool write(const uint8_t* d, uint16_t n) {
    writeCalls++; if (failWrite) return false; bytes.insert(bytes.end(), d, d + n); return true;
  }
  bool end() { endCalls++; return !failEnd; }
  void abort() { abortCalls++; }
};

static CtrlPkt ctrl(uint8_t type, uint8_t target, uint8_t source, uint8_t family,
                    uint16_t session, uint32_t size, const char* pw = "pw") {
  CtrlPkt p; memset(&p, 0, sizeof p);
  strncpy(p.structPassword, pw, sizeof p.structPassword - 1);
  p.packetType = type; p.targetWCB = target; p.sourceWCB = source; p.chipFamily = family;
  p.sessionId = session; p.imageSize = size;
  return p;
}
// The test image: a byte pattern with g_mark written at g_markAt (none when g_mark is null).
// By default it holds this firmware's marker inside the first frame, as a real image does.
static const char* g_mark = "DROIDNET-IMAGE:FlthyHPs:qtpys3";
static uint32_t g_markAt = 100;
static uint8_t imageByte(uint32_t off) {
  if (g_mark && off >= g_markAt && off < g_markAt + strlen(g_mark)) return (uint8_t)g_mark[off - g_markAt];
  return (uint8_t)off;
}
static void markerDefaults() { g_mark = "DROIDNET-IMAGE:FlthyHPs:qtpys3"; g_markAt = 100; }

static DataPkt data(uint8_t target, uint8_t source, uint16_t session, uint32_t offset, uint16_t len,
                    const char* pw = "pw") {
  DataPkt p; memset(&p, 0, sizeof p);
  strncpy(p.structPassword, pw, sizeof p.structPassword - 1);
  p.packetType = PT_DATA; p.targetWCB = target; p.sourceWCB = source;
  p.sessionId = session; p.dataLen = len; p.fragOffset = offset;
  for (int i = 0; i < DATA_PAYLOAD; i++) p.data[i] = imageByte(offset + i);
  return p;
}
template <class P> static Reply feed(Session<FakeFlash>& s, const P& p, uint32_t now = 0) {
  return s.onPacket((const uint8_t*)&p, sizeof p, now);
}
#define MAKE FakeFlash f; Session<FakeFlash> s(f, 1, 20, "pw")

static void test_sizes() {
  CHECK(sizeof(CtrlPkt) == 55);
  CHECK(sizeof(DataPkt) == 243);
}

static void test_begin_ok() {
  MAKE;
  Reply r = feed(s, ctrl(PT_BEGIN, 20, 3, 1, 7, 1000));
  CHECK(r.send && r.ack.packetType == PT_ACK && r.ack.status == ST_OK && r.ack.ackedOffset == 0);
  CHECK(r.ack.targetWCB == 3 && r.ack.sourceWCB == 20 && r.ack.sessionId == 7);
  CHECK(strcmp(r.ack.structPassword, "pw") == 0 && s.active() && !r.reboot);
}

static void test_begin_wrong_family() {
  MAKE;
  Reply r = feed(s, ctrl(PT_BEGIN, 20, 3, 0, 7, 1000));
  CHECK(r.send && r.ack.status == ST_ERR && f.beginCalls == 0 && !s.active());
}

static void test_begin_too_big_and_zero() {
  { MAKE; Reply r = feed(s, ctrl(PT_BEGIN, 20, 3, 1, 7, f.slot + 1));
    CHECK(r.send && r.ack.status == ST_ERR && f.beginCalls == 0 && !s.active()); }
  { MAKE; Reply r = feed(s, ctrl(PT_BEGIN, 20, 3, 1, 7, 0));
    CHECK(r.send && r.ack.status == ST_ERR && f.beginCalls == 0 && !s.active()); }
  { MAKE; f.slot = 0; Reply r = feed(s, ctrl(PT_BEGIN, 20, 3, 1, 7, 10));
    CHECK(r.send && r.ack.status == ST_ERR && f.beginCalls == 0); }
}

static void test_begin_flash_fails() {
  MAKE; f.failBegin = true;
  Reply r = feed(s, ctrl(PT_BEGIN, 20, 3, 1, 7, 1000));
  CHECK(r.send && r.ack.status == ST_ERR && !s.active());
}

static void test_ignores_wrong_password_or_target() {
  { MAKE; Reply r = feed(s, ctrl(PT_BEGIN, 20, 3, 1, 7, 1000, "nope"));
    CHECK(!r.send && f.beginCalls == 0 && !s.active()); }
  { MAKE; Reply r = feed(s, ctrl(PT_BEGIN, 19, 3, 1, 7, 1000));
    CHECK(!r.send && f.beginCalls == 0); }
  { MAKE; feed(s, ctrl(PT_BEGIN, 20, 3, 1, 7, 1000));
    Reply r = feed(s, data(20, 3, 7, 0, 192, "nope"));
    CHECK(!r.send && f.writeCalls == 0); }
  { MAKE; CtrlPkt p = ctrl(PT_BEGIN, 20, 3, 1, 7, 1000, "pwX");   // prefix of ours must not pass
    Reply r = feed(s, p); CHECK(!r.send); }
}

static void test_ignores_other_lengths_and_ack_type() {
  MAKE;
  CtrlPkt p = ctrl(PT_BEGIN, 20, 3, 1, 7, 1000);
  Reply r = s.onPacket((const uint8_t*)&p, 54, 0);
  CHECK(!r.send && f.beginCalls == 0);
  r = feed(s, ctrl(PT_ACK, 20, 3, 1, 7, 1000));
  CHECK(!r.send);
  r = s.onPacket(nullptr, 0, 0);
  CHECK(!r.send);
}

static void test_data_in_order() {
  MAKE;
  feed(s, ctrl(PT_BEGIN, 20, 3, 1, 7, 384));
  Reply r = feed(s, data(20, 3, 7, 0, 192));
  CHECK(r.send && r.ack.status == ST_OK && r.ack.ackedOffset == 192 && r.ack.targetWCB == 3);
  CHECK(s.written() == 192 && f.bytes.size() == 192 && f.bytes[5] == 5);
}

static void test_data_dup_and_gap() {
  MAKE;
  feed(s, ctrl(PT_BEGIN, 20, 3, 1, 7, 1000));
  feed(s, data(20, 3, 7, 0, 192));
  Reply r1 = feed(s, data(20, 3, 7, 0, 192));
  Reply r2 = feed(s, data(20, 3, 7, 384, 192));
  CHECK(f.writeCalls == 1);
  CHECK(r1.send && r1.ack.status == ST_OK && r1.ack.ackedOffset == 192);
  CHECK(r2.send && r2.ack.status == ST_OK && r2.ack.ackedOffset == 192);
}

static void test_data_keepalive() {
  MAKE;
  feed(s, ctrl(PT_BEGIN, 20, 3, 1, 7, 100000), 0);
  feed(s, data(20, 3, 7, 0, 192), 0);
  for (uint32_t t = 20000; t <= 100000; t += 20000) {
    feed(s, data(20, 3, 7, 0, 192), t);          // a dup: rejected, but in-session
    s.tick(t);
  }
  CHECK(s.active());
}

static void test_data_overrun_tears_down_and_errs() {
  MAKE;
  feed(s, ctrl(PT_BEGIN, 20, 3, 1, 7, 100));
  Reply r = feed(s, data(20, 3, 7, 0, 192));
  CHECK(r.send && r.ack.status == ST_ERR && r.ack.ackedOffset == 0);
  CHECK(f.abortCalls == 1 && !s.active());
}

static void test_data_write_fail_errs() {
  MAKE; f.failWrite = true;
  feed(s, ctrl(PT_BEGIN, 20, 3, 1, 7, 1000));
  Reply r = feed(s, data(20, 3, 7, 0, 192));
  CHECK(r.send && r.ack.status == ST_ERR && !s.active() && f.abortCalls == 1);
}

static void test_data_clamps_len() {
  MAKE;
  feed(s, ctrl(PT_BEGIN, 20, 3, 1, 7, 1000));
  feed(s, data(20, 3, 7, 0, 500));
  CHECK(f.bytes.size() <= 192 && s.written() == 192);
}

static void test_data_no_session_errs() {
  MAKE;
  Reply r = feed(s, data(20, 3, 7, 0, 192));
  CHECK(r.send && r.ack.status == ST_ERR && r.ack.ackedOffset == 0 && f.writeCalls == 0);
}

static void test_data_other_session_errs() {
  MAKE;
  feed(s, ctrl(PT_BEGIN, 20, 3, 1, 7, 1000));
  Reply r = feed(s, data(20, 3, 8, 0, 192));
  CHECK(r.send && r.ack.status == ST_ERR && r.ack.sessionId == 8 && s.active() && f.writeCalls == 0);
}

static void write_all(Session<FakeFlash>& s, uint32_t size) {
  for (uint32_t off = 0; off < size; off += 192) {
    uint16_t n = (uint16_t)((size - off) < 192 ? (size - off) : 192);
    feed(s, data(20, 3, 7, off, n));
  }
}

static void test_end_ok_reboots() {
  MAKE;
  feed(s, ctrl(PT_BEGIN, 20, 3, 1, 7, 400));
  write_all(s, 400);
  CHECK(s.written() == 400);
  Reply r = feed(s, ctrl(PT_END, 20, 3, 0, 7, 0));
  CHECK(r.send && r.ack.status == ST_OK && r.ack.ackedOffset == 0 && r.reboot);
  CHECK(f.endCalls == 1 && !s.active());
}

static void test_end_incomplete() {
  MAKE;
  feed(s, ctrl(PT_BEGIN, 20, 3, 1, 7, 400));
  feed(s, data(20, 3, 7, 0, 192));
  Reply r = feed(s, ctrl(PT_END, 20, 3, 0, 7, 0));
  CHECK(r.send && r.ack.status == ST_ERR && !r.reboot && f.abortCalls == 1 && f.endCalls == 0);
}

static void test_end_verify_fails() {
  MAKE; f.failEnd = true;
  feed(s, ctrl(PT_BEGIN, 20, 3, 1, 7, 192));
  write_all(s, 192);
  Reply r = feed(s, ctrl(PT_END, 20, 3, 0, 7, 0));
  CHECK(r.send && r.ack.status == ST_ERR && r.ack.ackedOffset == 0 && !r.reboot && !s.active());
}

static void test_end_resent_after_clear() {
  MAKE;
  feed(s, ctrl(PT_BEGIN, 20, 3, 1, 7, 192));
  write_all(s, 192);
  feed(s, ctrl(PT_END, 20, 3, 0, 7, 0));
  Reply r = feed(s, ctrl(PT_END, 20, 3, 0, 7, 0));
  CHECK(r.send && r.ack.status == ST_ERR && r.ack.ackedOffset == 0 && !r.reboot && f.endCalls == 1);
}

static void test_abort_packet() {
  MAKE;
  feed(s, ctrl(PT_BEGIN, 20, 3, 1, 7, 1000));
  feed(s, data(20, 3, 7, 0, 192));
  Reply r = feed(s, ctrl(PT_ABORT, 20, 3, 0, 7, 0));
  CHECK(r.send && r.ack.status == ST_OK && r.ack.ackedOffset == 0);
  CHECK(f.abortCalls == 1 && !s.active());
}

static void test_timeout_reaps() {
  MAKE;
  feed(s, ctrl(PT_BEGIN, 20, 3, 1, 7, 1000), 0);
  s.tick(29999); CHECK(s.active());
  s.tick(30001); CHECK(!s.active() && f.abortCalls == 1);
}

static void test_timeout_wraps() {
  MAKE;
  feed(s, ctrl(PT_BEGIN, 20, 3, 1, 7, 1000), 0xFFFFF000u);
  s.tick(0x00000100u);
  CHECK(s.active());
}

static void test_begin_supersedes() {
  MAKE;
  feed(s, ctrl(PT_BEGIN, 20, 3, 1, 7, 1000));
  feed(s, data(20, 3, 7, 0, 192));
  Reply r = feed(s, ctrl(PT_BEGIN, 20, 3, 1, 9, 500));
  CHECK(f.abortCalls == 1 && r.ack.status == ST_OK && r.ack.sessionId == 9 && s.active() && s.written() == 0);
}

static void test_touch_restarts_idle_window() {
  MAKE;
  feed(s, ctrl(PT_BEGIN, 20, 3, 1, 7, 1000), 0);
  s.touch(8000);                      // the glue re-stamps after the slot erase returns
  s.tick(37999); CHECK(s.active());
  s.tick(38001); CHECK(!s.active());
  s.touch(50000); CHECK(!s.active()); // no-op without a session
}

static void test_end_mismatched_session_offset_zero() {
  MAKE;
  feed(s, ctrl(PT_BEGIN, 20, 3, 1, 7, 1000));
  feed(s, data(20, 3, 7, 0, 192));
  Reply r = feed(s, ctrl(PT_END, 20, 3, 0, 8, 0));
  CHECK(r.send && r.ack.status == ST_ERR && r.ack.ackedOffset == 0 && !r.reboot);
  CHECK(s.active() && s.written() == 192);   // the live session is untouched
}

static void test_abort_other_session_ignored() {
  MAKE;
  feed(s, ctrl(PT_BEGIN, 20, 3, 1, 7, 1000));
  feed(s, data(20, 3, 7, 0, 192));
  Reply r = feed(s, ctrl(PT_ABORT, 20, 3, 0, 8, 0));
  CHECK(r.send && r.ack.status == ST_OK && r.ack.ackedOffset == 0 && r.ack.sessionId == 8);
  CHECK(s.active() && s.written() == 192 && f.abortCalls == 0);
}

static void test_marker_constant() {
  CHECK(strcmp(IMAGE_MARKER, "DROIDNET-IMAGE:FlthyHPs:qtpys3") == 0);
}

// END needs this firmware's marker in the image: the chip family alone would let another
// DroidNet ESP32-S3 board's image in (a PSI's, sent to the wrong number).
static void test_end_without_marker_refused() {
  MAKE; g_mark = nullptr;
  feed(s, ctrl(PT_BEGIN, 20, 3, 1, 7, 400));
  write_all(s, 400);
  Reply r = feed(s, ctrl(PT_END, 20, 3, 0, 7, 0));
  CHECK(r.send && r.ack.status == ST_ERR && r.ack.ackedOffset == 0 && !r.reboot);
  CHECK(f.endCalls == 0 && f.abortCalls == 1 && !s.active());
  markerDefaults();
}

static void test_end_other_boards_marker_refused() {
  MAKE; g_mark = "DROIDNET-IMAGE:PSI:qtpys3";
  feed(s, ctrl(PT_BEGIN, 20, 3, 1, 7, 400));
  write_all(s, 400);
  Reply r = feed(s, ctrl(PT_END, 20, 3, 0, 7, 0));
  CHECK(r.ack.status == ST_ERR && !r.reboot && f.endCalls == 0);
  markerDefaults();
}

static void test_marker_split_across_frames() {
  MAKE; g_markAt = 180;   // 12 bytes in the first frame, the rest in the second
  feed(s, ctrl(PT_BEGIN, 20, 3, 1, 7, 400));
  write_all(s, 400);
  Reply r = feed(s, ctrl(PT_END, 20, 3, 0, 7, 0));
  CHECK(r.ack.status == ST_OK && r.reboot && f.endCalls == 1);
  markerDefaults();
}

static void test_marker_after_a_false_start() {
  MAKE; g_mark = "DROIDNET-DROIDNET-IMAGE:FlthyHPs:qtpys3";   // a partial match, then the marker
  feed(s, ctrl(PT_BEGIN, 20, 3, 1, 7, 400));
  write_all(s, 400);
  Reply r = feed(s, ctrl(PT_END, 20, 3, 0, 7, 0));
  CHECK(r.ack.status == ST_OK && r.reboot);
  markerDefaults();
}

static void test_marker_scan_restarts_with_begin() {
  MAKE;
  feed(s, ctrl(PT_BEGIN, 20, 3, 1, 7, 400));
  write_all(s, 192);                               // the marker has gone by in this session...
  g_mark = nullptr;
  feed(s, ctrl(PT_BEGIN, 20, 3, 1, 8, 400));       // ...and a new one supersedes it
  for (uint32_t off = 0; off < 400; off += 192)
    feed(s, data(20, 3, 8, off, (uint16_t)((400 - off) < 192 ? (400 - off) : 192)));
  Reply r = feed(s, ctrl(PT_END, 20, 3, 0, 8, 0));
  CHECK(r.ack.status == ST_ERR && !r.reboot && f.endCalls == 0);
  markerDefaults();
}

static void test_frame_length_filter() {
  CHECK(isOtaFrameLength(55) && isOtaFrameLength(243));
  CHECK(!isOtaFrameLength(0) && !isOtaFrameLength(54) && !isOtaFrameLength(56));
  CHECK(!isOtaFrameLength(242) && !isOtaFrameLength(244) && !isOtaFrameLength(252) && !isOtaFrameLength(-1));
}

int main() {
  test_touch_restarts_idle_window();
  test_end_mismatched_session_offset_zero();
  test_abort_other_session_ignored();
  test_frame_length_filter();
  test_marker_constant();
  test_end_without_marker_refused();
  test_end_other_boards_marker_refused();
  test_marker_split_across_frames();
  test_marker_after_a_false_start();
  test_marker_scan_restarts_with_begin();
  test_sizes();
  test_begin_ok();
  test_begin_wrong_family();
  test_begin_too_big_and_zero();
  test_begin_flash_fails();
  test_ignores_wrong_password_or_target();
  test_ignores_other_lengths_and_ack_type();
  test_data_in_order();
  test_data_dup_and_gap();
  test_data_keepalive();
  test_data_overrun_tears_down_and_errs();
  test_data_write_fail_errs();
  test_data_clamps_len();
  test_data_no_session_errs();
  test_data_other_session_errs();
  test_end_ok_reboots();
  test_end_incomplete();
  test_end_verify_fails();
  test_end_resent_after_clear();
  test_abort_packet();
  test_timeout_reaps();
  test_timeout_wraps();
  test_begin_supersedes();
  if (g_fail) { printf("FAILED %d/%d checks\n", g_fail, g_total); return 1; }
  printf("OK  %d/%d checks passed\n", g_total, g_total);
  return 0;
}
