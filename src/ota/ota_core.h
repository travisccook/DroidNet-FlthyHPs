// ota_core.h — target side of the WCB relay OTA protocol, as pure C++ over a flash interface.
//
// Ported from Greg Hulette's NaviCore navicore_ota.h (MIT License, Copyright (c) Greg Hulette),
// itself a port of the WCB firmware's WCB_OTA. The wire format is byte-for-byte the WCB's, so a WCB
// relay (driven by its ?OTA,* serial commands) can update this board exactly as it updates a WCB.
// Serial output, globals and the radio are taken out: the ESP32 glue (src/mesh/mesh_ota.h) sends the
// Reply and does the logging. Host-tested in test/host/test_ota_core.cpp.
// Port and adaptation Copyright (c) 2026 Travis Cook. SPDX-License-Identifier: MIT
#pragma once
#include <cstdint>
#include <cstring>

namespace flthyota {

constexpr uint8_t  PT_BEGIN = 20;   // relay -> target: start (size, chip family)
constexpr uint8_t  PT_DATA  = 21;   // relay -> target: one firmware fragment
constexpr uint8_t  PT_ACK   = 22;   // target -> relay: write cursor + status
constexpr uint8_t  PT_END   = 23;   // relay -> target: finalize, verify, reboot
constexpr uint8_t  PT_ABORT = 24;   // relay -> target: tear down
constexpr uint8_t  ST_OK    = 0;
constexpr uint8_t  ST_ERR   = 1;
constexpr uint16_t DATA_PAYLOAD       = 192;
constexpr uint32_t SESSION_TIMEOUT_MS = 30000;

// Control packet: BEGIN / END / ABORT / ACK. 55 B, a size unique on the mesh.
struct __attribute__((packed)) CtrlPkt {
  char     structPassword[40];
  uint8_t  packetType;
  uint8_t  targetWCB;
  uint8_t  sourceWCB;
  uint8_t  chipFamily;
  uint8_t  status;
  uint16_t sessionId;
  uint32_t imageSize;
  uint32_t ackedOffset;
};

// Data packet: one firmware fragment. 243 B, a size unique on the mesh.
struct __attribute__((packed)) DataPkt {
  char     structPassword[40];
  uint8_t  packetType;
  uint8_t  targetWCB;
  uint8_t  sourceWCB;
  uint16_t sessionId;
  uint16_t dataLen;
  uint32_t fragOffset;
  uint8_t  data[DATA_PAYLOAD];
};

static_assert(sizeof(CtrlPkt) == 55,  "OTA control struct must stay 55 B (WCB wire format)");
static_assert(sizeof(DataPkt) == 243, "OTA data struct must stay 243 B (WCB wire format)");

// The two OTA frame sizes. The raw-packet hook keeps only these (both are unique on the mesh).
constexpr bool isOtaFrameLength(int len) {
  return len == (int)sizeof(CtrlPkt) || len == (int)sizeof(DataPkt);
}

struct Reply {
  bool    send;     // send `ack` to ack.targetWCB (the relay)
  CtrlPkt ack;
  bool    reboot;   // END verified and the boot slot switched: restart after the ACK has gone
};

// This firmware's marker. END accepts only an image that holds it: the chip family alone would
// let another DroidNet ESP32-S3 board's image in (a PSI Pro's holds DROIDNET-IMAGE:PSI:qtpys3).
// The scanner reads it, so it is linked into every OTA build, and so into every image this
// firmware sends out; tools/release_esp32.py and esp32_build_checks.sh check that it is there.
__attribute__((used)) static const char IMAGE_MARKER[] = "DROIDNET-IMAGE:FlthyHPs:qtpys3";
constexpr uint8_t IMAGE_MARKER_LEN = sizeof IMAGE_MARKER - 1;

// Finds IMAGE_MARKER in an image that arrives in pieces (Knuth-Morris-Pratt, without a table:
// the marker is short, and fallback is computed when a byte breaks a partial match).
class MarkerScan {
 public:
  void reset() { _n = 0; _found = false; }
  bool found() const { return _found; }
  void feed(const uint8_t* p, uint16_t len) {
    for (uint16_t i = 0; i < len && !_found; i++) {
      while (_n && p[i] != (uint8_t)IMAGE_MARKER[_n]) _n = fallback(_n);
      if (p[i] == (uint8_t)IMAGE_MARKER[_n]) _n++;
      _found = _n == IMAGE_MARKER_LEN;
    }
  }

 private:
  // The longest proper prefix of IMAGE_MARKER[0..n) that is also its suffix.
  static uint8_t fallback(uint8_t n) {
    for (uint8_t k = n - 1; k; k--)
      if (memcmp(IMAGE_MARKER, IMAGE_MARKER + n - k, k) == 0) return k;
    return 0;
  }
  uint8_t _n = 0;
  bool _found = false;
};

// Flash: uint32_t slotSize(); bool begin(uint32_t); bool write(const uint8_t*, uint16_t);
//        bool end() (verify + set boot partition); void abort().
template <class Flash>
class Session {
 public:
  Session(Flash& flash, uint8_t chipFamily, uint8_t myId, const char* password)
      : _flash(flash), _family(chipFamily), _id(myId) {
    memset(_pw, 0, sizeof _pw);
    strncpy(_pw, password, sizeof _pw - 1);
  }

  bool     active()  const { return _active; }
  uint32_t written() const { return _active ? _written : 0; }

  // Restart the idle window now. The glue calls it after a BEGIN returns, because the slot erase inside
  // begin() blocks for seconds and must not come out of the first 30 s. No-op without a session.
  void touch(uint32_t nowMs) { if (_active) _lastMs = nowMs; }

  // Idle reaper: a session with no in-session frame for SESSION_TIMEOUT_MS is aborted.
  void tick(uint32_t nowMs) {
    if (_active && (uint32_t)(nowMs - _lastMs) > SESSION_TIMEOUT_MS) teardown();
  }

  Reply onPacket(const uint8_t* raw, uint16_t len, uint32_t nowMs) {
    Reply r; memset(&r, 0, sizeof r);
    if (!raw) return r;
    if (len == sizeof(DataPkt)) {
      DataPkt p; memcpy(&p, raw, sizeof p);
      p.structPassword[sizeof p.structPassword - 1] = '\0';
      if (p.packetType != PT_DATA || !auth(p.structPassword, p.targetWCB)) return r;
      onData(p, nowMs);
      // State read AFTER the write: a frame that tore the session down is answered ERR.
      bool live = _active && p.sessionId == _session;
      return ack(p.sourceWCB, p.sessionId, live ? ST_OK : ST_ERR, written());
    }
    if (len != sizeof(CtrlPkt)) return r;
    CtrlPkt p; memcpy(&p, raw, sizeof p);
    p.structPassword[sizeof p.structPassword - 1] = '\0';
    if (!auth(p.structPassword, p.targetWCB)) return r;
    switch (p.packetType) {
      case PT_BEGIN: {
        bool ok = begin(p.sessionId, p.imageSize, p.chipFamily, nowMs);
        return ack(p.sourceWCB, p.sessionId, ok ? ST_OK : ST_ERR, written());
      }
      case PT_END: {
        bool ok = end(p.sessionId);
        // An END answer always carries offset 0: that zero is what separates it from a late DATA
        // cursor ACK, so a lost or failed END can never read as a verified update. (An END for
        // another session leaves the live one running; its answer is still ERR with 0.)
        Reply e = ack(p.sourceWCB, p.sessionId, ok ? ST_OK : ST_ERR, 0);
        e.reboot = ok;
        return e;
      }
      case PT_ABORT:
        // A stale or resent ABORT for another session must not kill the live one.
        if (!_active || p.sessionId == _session) teardown();
        return ack(p.sourceWCB, p.sessionId, ST_OK, 0);
      default:
        return r;   // PT_ACK is relay-side; this board is never a relay
    }
  }

 private:
  bool auth(const char* pw, uint8_t target) const {
    return target == _id && strncmp(pw, _pw, sizeof _pw) == 0;
  }

  Reply ack(uint8_t relay, uint16_t session, uint8_t status, uint32_t offset) const {
    Reply r; memset(&r, 0, sizeof r);
    r.send = true;
    memcpy(r.ack.structPassword, _pw, sizeof r.ack.structPassword);
    r.ack.packetType  = PT_ACK;
    r.ack.targetWCB   = relay;
    r.ack.sourceWCB   = _id;
    r.ack.status      = status;
    r.ack.sessionId   = session;
    r.ack.ackedOffset = offset;
    return r;
  }

  void teardown() {
    if (_active) _flash.abort();
    _active = false; _session = 0; _size = 0; _written = 0;
  }

  bool begin(uint16_t session, uint32_t size, uint8_t family, uint32_t nowMs) {
    if (_active) teardown();                       // supersede a stale session
    if (family != _family) return false;           // brick guard: wrong chip
    uint32_t slot = _flash.slotSize();
    if (slot == 0 || size == 0 || size > slot) return false;
    if (!_flash.begin(size)) return false;         // erases the inactive slot
    _active = true; _session = session; _size = size; _written = 0; _lastMs = nowMs;
    _marker.reset();
    return true;
  }

  void onData(const DataPkt& p, uint32_t nowMs) {
    if (!_active || p.sessionId != _session) return;
    _lastMs = nowMs;                               // any in-session frame keeps the session alive
    if (p.fragOffset != _written) return;          // dup or gap: the ACK tells the relay where we are
    uint16_t n = p.dataLen > DATA_PAYLOAD ? DATA_PAYLOAD : p.dataLen;
    if (_written + n > _size) { teardown(); return; }
    if (!_flash.write(p.data, n)) { teardown(); return; }
    _marker.feed(p.data, n);
    _written += n;
  }

  bool end(uint16_t session) {
    if (!_active || session != _session) return false;
    if (_written != _size || !_marker.found()) { teardown(); return false; }   // whole, and ours
    _active = false;                               // the handle is consumed by end(), never aborted
    _session = 0; _size = 0; _written = 0;
    return _flash.end();
  }

  Flash&   _flash;
  uint8_t  _family, _id;
  char     _pw[40];
  bool     _active  = false;
  uint16_t _session = 0;
  uint32_t _size = 0, _written = 0, _lastMs = 0;
  MarkerScan _marker;
};

}  // namespace flthyota
