// Newest-wins slots for holo aim lines on the ESP32 build. Copyright (c) 2026 Travis Cook.
// SPDX-License-Identifier: MIT
//
// Aim lines ("F107XXXYYYS", src/aim/holo_aim.h) arrive up to 20 times a second and only the newest
// one matters. In the line queue a backlog would play out old stick positions one pass at a time,
// so the Wi-Fi task puts an aim line here instead: one slot a holoprojector, each new line
// replacing the one before it. "Aim done" ("F108") empties that holo's slot and travels in the
// queue with every other command, so an aim line that was still waiting can't start aim again
// after it. Arduino-free and unit-tested on the host (test/host/test_aim_slot.cpp); the lock is
// the one LineQueue uses.
#pragma once
#include <stdint.h>
#include <string.h>

// 0, 1 or 2 (front, rear, top) for a line that starts "<F|R|T>10<fn>", -1 for any other. `fn` is
// '7' for an aim line and '8' for "aim done".
inline int8_t aimLineUnit(const char* line, char fn) {
  if (line[0] == '\0' || line[1] != '1' || line[2] != '0' || line[3] != fn) return -1;
  return line[0] == 'F' ? 0 : line[0] == 'R' ? 1 : line[0] == 'T' ? 2 : -1;
}

// The holos (bit 0 front, 1 rear, 2 top) whose servos a line commands: "<F|R|T|X|Y|Z|A>1..." any "S" sequence, or a jog.
inline uint8_t servoLineUnits(const char* line) {
  if (line[0] == 'S') return 7;
  if (line[0] == 'H' && line[1] != '\0' && line[2] == 'J')             // a calibration jog, "H<F|R|T>J..." (src/cal/holo_cal.h)
    return line[1] == 'F' ? 1 : line[1] == 'R' ? 2 : line[1] == 'T' ? 4 : 0;
  if (line[0] == '\0' || line[1] != '1') return 0;
  switch (line[0]) {
    case 'F': return 1;
    case 'R': return 2;
    case 'T': return 4;
    case 'X': return 3;
    case 'Y': return 5;
    case 'Z': return 6;
    case 'A': return 7;
    default:  return 0;
  }
}

template <typename Lock, uint8_t LEN>
class AimSlots {
 public:
  // Wi-Fi task. True when the slots took the line (an aim line) and it must NOT go in the queue.
  bool offer(uint8_t sender, const char* line) {
    const int8_t unit = aimLineUnit(line, '7');
    if (unit < 0) {
      // Any other servo command ("aim done", a position, a stop) is newer than the aim line that waits: drop that
      // line, or it would run after the command and move the holo once more. The queue carries the command itself.
      const uint8_t units = servoLineUnits(line);
      if (units) {
        _lock.lock();
        for (uint8_t i = 0; i < 3; i++) if (units & (1u << i)) _full[i] = false;
        _lock.unlock();
      }
      return false;
    }
    uint8_t n = 0;
    while (n < LEN - 1 && line[n] != '\0' && line[n] != '\r' && line[n] != '\n') n++;
    _lock.lock();
    memcpy(_lines[unit], line, n);
    _lines[unit][n] = '\0';
    _senders[unit] = sender;
    _full[unit] = true;
    _lock.unlock();
    return true;
  }

  // Loop task, when the queue is empty: the newest aim line, if one waits.
  bool take(char* out, uint8_t* sender) {
    _lock.lock();
    bool ok = false;
    for (uint8_t i = 0; i < 3 && !ok; i++) {
      const uint8_t unit = (uint8_t)((_next + i) % 3);  // in turn, so one holo can't starve another
      if (!_full[unit]) continue;
      memcpy(out, _lines[unit], LEN);
      *sender = _senders[unit];
      _full[unit] = false;
      _next = (uint8_t)((unit + 1) % 3);
      ok = true;
    }
    _lock.unlock();
    return ok;
  }

  // Discard what waits; returns how many lines that was.
  uint8_t clear() {
    _lock.lock();
    uint8_t n = 0;
    for (uint8_t i = 0; i < 3; i++) { if (_full[i]) n++; _full[i] = false; }
    _lock.unlock();
    return n;
  }

 private:
  Lock _lock;
  char _lines[3][LEN] = {};
  uint8_t _senders[3] = {};
  bool _full[3] = {};
  uint8_t _next = 0;
};
