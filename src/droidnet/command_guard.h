// Which native servo and LED commands the ESP32 build runs. Copyright (c) 2026 Travis Cook.
// SPDX-License-Identifier: MIT
//
// Stock v1.81 uses a command's digits unchecked: "F1019" indexes past the front holo's nine positions into the
// rear holo's row, "T1019" past the whole table, and an unknown servo function ("A109") parks a holo so that it
// never twitches again. A command refused here does nothing. Arduino-free: test/host/test_command_guard.cpp.
#pragma once
#include <stdint.h>

constexpr int DN_POSITIONS = 9;    // the rows of HPpos: 0 (down) to 8 (lower right)
constexpr int DN_DIGIT_MAX = 9;    // colours 0-9 (the rows of basicColors), speeds 0-9

// type 0 = LED, 1 = servo; fn 255 = the line carried no function; opt, opt2 below 0 = not given.
inline bool dnCommandValid(uint8_t type, uint8_t fn, int opt, int opt2) {
  if (type == 1) {
    if (fn == 255) return true;                                  // "F1": only clears the holo's command, as in stock
    if (fn > 8 && fn != 98 && fn != 99) return false;
    return fn != 1 || (opt >= 0 && opt < DN_POSITIONS);
  }
  if (type == 0) return opt <= DN_DIGIT_MAX && (fn != 3 || opt2 <= DN_DIGIT_MAX);
  return true;
}
