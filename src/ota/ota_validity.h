// ota_validity.h — keep-or-roll-back gate for a freshly OTA'd image.
//
// A new image boots in the bootloader's PENDING_VERIFY state. It keeps itself only if it hears the
// mesh (a WCB heartbeat) within VALIDITY_WINDOW_MS; otherwise the glue rolls back to the previous
// image. A board that is not pending (a USB flash, or an image already marked valid) never fires.
// Same rule as HoloLifter 1.0.2. Host-tested in test/host/test_ota_validity.cpp.
// Copyright (c) 2026 Travis Cook. SPDX-License-Identifier: MIT
#pragma once
#include <cstdint>

namespace flthyota {

enum class Verdict : uint8_t { NONE, VALID, INVALID };

constexpr uint32_t VALIDITY_WINDOW_MS = 30000;

class ValidityGate {
 public:
  void begin(bool pendingVerify, uint32_t nowMs) {
    _armed = pendingVerify; _heard = false; _startMs = nowMs;
  }
  void meshHeard() { if (_armed) _heard = true; }

  // VALID or INVALID exactly once, then NONE forever.
  Verdict poll(uint32_t nowMs) {
    if (!_armed) return Verdict::NONE;
    if (_heard) { _armed = false; return Verdict::VALID; }
    if ((uint32_t)(nowMs - _startMs) >= VALIDITY_WINDOW_MS) { _armed = false; return Verdict::INVALID; }
    return Verdict::NONE;
  }

 private:
  bool     _armed = false, _heard = false;
  uint32_t _startMs = 0;
};

}  // namespace flthyota
