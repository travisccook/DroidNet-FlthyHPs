// Holo aim: a holoprojector follows a joystick. Copyright (c) 2026 Travis Cook.
// SPDX-License-Identifier: MIT
//
// Two native servo commands (docs/superpowers/specs/2026-12-12-holo-joystick-follow-design.md):
//   <F|R|T>107XXXYYYS   aim that holo: XXX and YYY are the stick's X and Y, 000-255 (128 is the
//                       middle, X 0 is left, Y 0 is up), S a rolling counter 0-9
//   <F|R|T>108          aim done: back to the normal twitch
// This file is the part with no Arduino in it, so it is unit-tested on the host
// (test/host/test_holo_aim.cpp): the line's grammar, which lines count, when aim ends by itself,
// and where a stick position puts a servo. Integer math only. src/main.cpp does the servo calls.
#pragma once
#include <stdint.h>

// Aim ends by itself when no aim line arrived for this long: the sender repeats one every 250 ms
// while the modifier is held, so two in a row were lost, or the controller is gone.
static const uint16_t AIM_DEADMAN_MS = 500;
// How long a servo takes to reach each new position. A little more than the 50 ms between two
// lines from the sender, so the servo is still gliding when the next one lands and never steps.
static const uint16_t AIM_GLIDE_MS = 60;

static const uint8_t AIM_LINE_LEN = 11;   // "F107XXXYYYS" (the same as MAXCOMMANDLENGTH - 1)

// The stick values of an aim line whose first four characters ("<unit>107") the caller has already
// matched. False for any other length, a character that is no digit, or a value over 255.
inline bool aimParse(const char* line, uint8_t len, uint8_t& x, uint8_t& y, uint8_t& seq) {
  if (len != AIM_LINE_LEN) return false;
  uint16_t v[2];
  for (uint8_t a = 0; a < 2; a++) {
    v[a] = 0;
    for (uint8_t i = 0; i < 3; i++) {
      const char c = line[4 + a * 3 + i];
      if (c < '0' || c > '9') return false;
      v[a] = (uint16_t)(v[a] * 10 + (c - '0'));
    }
    if (v[a] > 255) return false;
  }
  const char s = line[10];
  if (s < '0' || s > '9') return false;
  x = (uint8_t)v[0]; y = (uint8_t)v[1]; seq = (uint8_t)(s - '0');
  return true;
}

// One holoprojector's aim: whether it is being aimed, and which lines count.
struct AimState {
  bool active = false;
  uint8_t lastSeq = 0;
  uint32_t lastMs = 0;

  // An aim line with counter `seq` arrived at `nowMs`: true when it is the newest and should be
  // applied. The counter goes 0-9 and round again; a line 1 to 5 steps ahead of the last one
  // applied is newer, anything else is a repeat or an older line that arrived late (a mesh retry)
  // and is dropped. The first line of an aim always counts.
  bool accept(uint8_t seq, uint32_t nowMs) {
    if (active) {
      const uint8_t ahead = (uint8_t)((seq + 10 - lastSeq) % 10);
      if (ahead < 1 || ahead > 5) return false;
    }
    active = true; lastSeq = seq; lastMs = nowMs;
    return true;
  }
  // Every pass while active: true once, when the deadman time has run out (aim is then over).
  bool expired(uint32_t nowMs) {
    if (!active || (uint32_t)(nowMs - lastMs) < AIM_DEADMAN_MS) return false;
    active = false;
    return true;
  }
  void done() { active = false; }
};

// Where a stick position puts ONE servo, in microseconds. `p` holds that servo's nine calibrated
// pulses in HPpos order: down, center, up, left, upper left, lower left, right, upper right,
// lower right. The stick's square is four quarters around the center; in each the pulse is the
// blend of its four calibrated corners (bilinear), so the middle of the stick is exactly Center,
// each end of an axis is exactly Left, Right, Up or Down, each corner is exactly that corner's
// position, and nothing lies outside the positions the twitch already uses.
inline uint16_t aimPulse(const uint16_t p[9], uint8_t x, uint8_t y, bool invertX, bool invertY) {
  if (invertX) x = (uint8_t)(255 - x);
  if (invertY) y = (uint8_t)(255 - y);
  // 0..256 along each axis from the center (128) to the end: 128 steps to the left or up, 127 to
  // the right or down.
  const bool left = x < 128, up = y < 128;
  const int32_t tx = left ? (128 - x) * 2 : ((int32_t)(x - 128) * 256 + 63) / 127;
  const int32_t ty = up ? (128 - y) * 2 : ((int32_t)(y - 128) * 256 + 63) / 127;
  const int32_t c = p[1];
  const int32_t h = p[left ? 3 : 6];
  const int32_t v = p[up ? 2 : 0];
  const int32_t k = p[left ? (up ? 4 : 5) : (up ? 7 : 8)];
  const int32_t near = c * 256 + (h - c) * tx;          // along the center row, times 256
  const int32_t far = v * 256 + (k - v) * tx;           // along the top or bottom row, times 256
  return (uint16_t)((near * 256 + (far - near) * ty + 32768) / 65536);
}
