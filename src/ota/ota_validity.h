// ota_validity.h — keep-or-roll-back gate for a freshly OTA'd image.
//
// A new image boots in the bootloader's PENDING_VERIFY state. It keeps itself only if
//   1. it hears the mesh (a WCB heartbeat) within VALIDITY_WINDOW_MS,
//   2. it is still running after VALIDITY_MIN_UPTIME_MS (a crash or restart before that rolls back by itself), and
//   3. the mesh then hears IT: hearing alone proves nothing, an image can receive and not be heard (2026-12-18).
// If that has not happened by VALIDITY_DEADLINE_MS the glue rolls back to the previous image. A board that is not
// pending (a USB flash, or an image already marked valid) never fires. Host-tested in test/host/test_ota_validity.cpp.
// Copyright (c) 2026 Travis Cook. SPDX-License-Identifier: MIT
#pragma once
#include <cstdint>

namespace flthyota {

enum class Verdict : uint8_t { NONE, VALID, INVALID };

constexpr uint32_t VALIDITY_WINDOW_MS     = 30000;
constexpr uint32_t VALIDITY_MIN_UPTIME_MS = 120000;
constexpr uint32_t VALIDITY_DEADLINE_MS   = 180000;

class ValidityGate {
 public:
  void begin(bool pendingVerify, uint32_t nowMs) {
    _armed = pendingVerify; _heard = false; _startMs = nowMs;
  }
  void meshHeard() { if (_armed) _heard = true; }
  bool armed() const { return _armed; }

  // VALID or INVALID exactly once, then NONE forever. hearsUs: the mesh has lately shown that it hears this board.
  Verdict poll(uint32_t nowMs, bool hearsUs) {
    if (!_armed) return Verdict::NONE;
    const uint32_t up = (uint32_t)(nowMs - _startMs);
    if (_heard && hearsUs && up >= VALIDITY_MIN_UPTIME_MS && up < VALIDITY_DEADLINE_MS) { _armed = false; return Verdict::VALID; }
    if ((!_heard && up >= VALIDITY_WINDOW_MS) || up >= VALIDITY_DEADLINE_MS) { _armed = false; return Verdict::INVALID; }
    return Verdict::NONE;
  }

 private:
  bool     _armed = false, _heard = false;
  uint32_t _startMs = 0;
};

}  // namespace flthyota
