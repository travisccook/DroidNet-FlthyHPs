// Part of the DroidNet FlthyHPs fork's saved servo calibration -- an additive layer bolted onto
// Ryan Sondgeroth's FlthyHPs firmware. Copyright (c) 2026 Travis Cook.
// SPDX-License-Identifier: MIT
//
// src/cal/holo_cal.h -- the nine servo position pairs of each holoprojector (and its two holo aim
// invert switches), kept where a reflash doesn't lose them and set by commands, so a holo is
// calibrated from DroidNet's Flthy tab instead of by editing HPpos and reflashing.
// No Arduino includes: the host suite tests it (test/host/test_holo_cal.cpp).
// Design: docs/superpowers/specs/2026-12-18-saved-calibration-design.md
//
// Commands, the whole line after loop()'s trim(). One holo a line: <u> is F, R or T.
//
//   H<u>J<pppp><tttt>      jog: both servos go to these pulses (microseconds, four digits each)
//                          and the holo is held off its twitch for CAL_HOLD_MS. Nothing is saved.
//   H<u>E                  end the jog hold now
//   H<u>W<n><pppp><tttt>   save position n (0 down, 1 center, 2 up, 3 left, 4 upper left,
//                          5 lower left, 6 right, 7 upper right, 8 lower right)
//   H<u>I<x><y>            save the aim invert switches, each 0 or 1
//   H<u>D                  put this holo's built-in positions and switches back, and save
//   H<u>Q<rr>              ask: the board answers with one calReply() line. <rr> is where the
//                          answer goes, as in the contract's Q:r=: 00 the WCB the ask came through,
//                          01-99 that WCB.
//
// A pulse outside CAL_PULSE_MIN..CAL_PULSE_MAX, a piped line (H..|5), any extra or missing
// character: the line does nothing. The verb letters are all above '9', so a line that lost its H
// ("FJ14451092") has a type the stock parser never acts on.
#pragma once
#include <stdint.h>

#define CAL_HPCOUNT    3
#define CAL_POSITIONS  9
#define CAL_PULSE_MIN  500
#define CAL_PULSE_MAX  2500
#define CAL_HOLD_MS    20000UL   // a jogged holo twitches again this long after the last jog line
#define CAL_JOG_MS     150       // servo glide of one jog step
#define CAL_BLOB_LEN   116       // 'H' 'C' version, 108 bytes of pulses, 3 of switches, CRC-16
#define CAL_BLOB_VER   1
#define CAL_REPLY_MAX  105       // every calReply() line is 104 characters; with its NUL
#define CAL_INVERT_X   0x01
#define CAL_INVERT_Y   0x02

struct CalData {
  uint16_t pos[CAL_HPCOUNT][CAL_POSITIONS][2];   // [holo][position][servo], pulses in microseconds
  uint8_t  flags[CAL_HPCOUNT];                   // CAL_INVERT_X | CAL_INVERT_Y
};

enum CalVerb : uint8_t { CAL_NONE = 0, CAL_JOG, CAL_END, CAL_WRITE, CAL_INVERT, CAL_DEFAULTS, CAL_QUERY };

struct CalCmd {
  CalVerb  verb;
  uint8_t  hp;        // 0 front, 1 rear, 2 top
  uint8_t  pos;       // CAL_WRITE
  uint16_t pulse[2];  // CAL_JOG, CAL_WRITE
  uint8_t  flags;     // CAL_INVERT
  uint8_t  route;     // CAL_QUERY
};

inline bool calPulseOk(uint16_t p) { return p >= CAL_PULSE_MIN && p <= CAL_PULSE_MAX; }

// True when the line's third character is one of this layer's verbs: main.cpp's test for whether an
// 'H' line is a calibration line or the brightness command (verb B).
inline bool calIsVerb(char c) { return c == 'J' || c == 'E' || c == 'W' || c == 'I' || c == 'D' || c == 'Q'; }

inline bool calDigits4(const char* s, uint16_t& out) {
  uint16_t v = 0;
  for (uint8_t i = 0; i < 4; i++) {
    if (s[i] < '0' || s[i] > '9') return false;
    v = (uint16_t)(v * 10u + (uint16_t)(s[i] - '0'));
  }
  out = v;
  return true;
}

// Parses one whole line of `len` characters. False (and `c` untouched) for anything that is not
// exactly one of the commands above.
inline bool calParse(const char* line, uint8_t len, bool piped, CalCmd& c) {
  if (piped || line == nullptr || len < 3 || line[0] != 'H') return false;
  CalCmd r = {CAL_NONE, 0, 0, {0, 0}, 0, 0};
  if      (line[1] == 'F') r.hp = 0;
  else if (line[1] == 'R') r.hp = 1;
  else if (line[1] == 'T') r.hp = 2;
  else return false;
  const char* a = line + 3;
  const uint8_t n = (uint8_t)(len - 3);
  switch (line[2]) {
    case 'J':
      if (n != 8 || !calDigits4(a, r.pulse[0]) || !calDigits4(a + 4, r.pulse[1])) return false;
      if (!calPulseOk(r.pulse[0]) || !calPulseOk(r.pulse[1])) return false;
      r.verb = CAL_JOG; break;
    case 'W':
      if (n != 9 || a[0] < '0' || a[0] > '8') return false;
      if (!calDigits4(a + 1, r.pulse[0]) || !calDigits4(a + 5, r.pulse[1])) return false;
      if (!calPulseOk(r.pulse[0]) || !calPulseOk(r.pulse[1])) return false;
      r.pos = (uint8_t)(a[0] - '0'); r.verb = CAL_WRITE; break;
    case 'I':
      if (n != 2 || (a[0] != '0' && a[0] != '1') || (a[1] != '0' && a[1] != '1')) return false;
      r.flags = (uint8_t)((a[0] == '1' ? CAL_INVERT_X : 0) | (a[1] == '1' ? CAL_INVERT_Y : 0));
      r.verb = CAL_INVERT; break;
    case 'Q':
      if (n != 2 || a[0] < '0' || a[0] > '9' || a[1] < '0' || a[1] > '9') return false;
      r.route = (uint8_t)((a[0] - '0') * 10 + (a[1] - '0'));
      r.verb = CAL_QUERY; break;
    case 'E': if (n != 0) return false; r.verb = CAL_END; break;
    case 'D': if (n != 0) return false; r.verb = CAL_DEFAULTS; break;
    default: return false;
  }
  c = r;
  return true;
}

// CRC-16/CCITT-FALSE, bitwise (no table: this runs at boot and on a save only).
inline uint16_t calCrc(const uint8_t* p, uint8_t n) {
  uint16_t crc = 0xFFFF;
  while (n--) {
    crc ^= (uint16_t)((uint16_t)*p++ << 8);
    for (uint8_t b = 0; b < 8; b++) crc = (crc & 0x8000) ? (uint16_t)((crc << 1) ^ 0x1021) : (uint16_t)(crc << 1);
  }
  return crc;
}

// The saved form: byte order fixed (little endian), so it does not depend on the processor.
inline void calEncode(const CalData& d, uint8_t out[CAL_BLOB_LEN]) {
  uint8_t i = 0;
  out[i++] = 'H'; out[i++] = 'C'; out[i++] = CAL_BLOB_VER;
  for (uint8_t hp = 0; hp < CAL_HPCOUNT; hp++)
    for (uint8_t p = 0; p < CAL_POSITIONS; p++)
      for (uint8_t s = 0; s < 2; s++) { out[i++] = (uint8_t)(d.pos[hp][p][s] & 0xFF); out[i++] = (uint8_t)(d.pos[hp][p][s] >> 8); }
  for (uint8_t hp = 0; hp < CAL_HPCOUNT; hp++) out[i++] = d.flags[hp];
  const uint16_t crc = calCrc(out, i);
  out[i++] = (uint8_t)(crc & 0xFF); out[i++] = (uint8_t)(crc >> 8);
}

// False, with `d` untouched, unless the bytes are a whole saved table of this version whose every
// pulse is in range: a blank or half-written store leaves the built-in positions in use.
inline bool calDecode(const uint8_t in[CAL_BLOB_LEN], CalData& d) {
  if (in[0] != 'H' || in[1] != 'C' || in[2] != CAL_BLOB_VER) return false;
  const uint16_t crc = calCrc(in, CAL_BLOB_LEN - 2);
  if (in[CAL_BLOB_LEN - 2] != (uint8_t)(crc & 0xFF) || in[CAL_BLOB_LEN - 1] != (uint8_t)(crc >> 8)) return false;
  CalData r;
  uint8_t i = 3;
  for (uint8_t hp = 0; hp < CAL_HPCOUNT; hp++)
    for (uint8_t p = 0; p < CAL_POSITIONS; p++)
      for (uint8_t s = 0; s < 2; s++) {
        r.pos[hp][p][s] = (uint16_t)(in[i] | ((uint16_t)in[i + 1] << 8)); i = (uint8_t)(i + 2);
        if (!calPulseOk(r.pos[hp][p][s])) return false;
      }
  for (uint8_t hp = 0; hp < CAL_HPCOUNT; hp++) {
    r.flags[hp] = in[i++];
    if (r.flags[hp] & (uint8_t)~(CAL_INVERT_X | CAL_INVERT_Y)) return false;
  }
  d = r;
  return true;
}

// Applies a W, I or D to the table. `builtIn` is the table the firmware was built with (D copies
// that holo's part of it). Returns true when the table changed, which is when it must be saved.
inline bool calApply(const CalCmd& c, CalData& d, const CalData& builtIn) {
  if (c.hp >= CAL_HPCOUNT) return false;
  bool changed = false;
  if (c.verb == CAL_WRITE && c.pos < CAL_POSITIONS) {
    for (uint8_t s = 0; s < 2; s++)
      if (d.pos[c.hp][c.pos][s] != c.pulse[s]) { d.pos[c.hp][c.pos][s] = c.pulse[s]; changed = true; }
  } else if (c.verb == CAL_INVERT) {
    if (d.flags[c.hp] != c.flags) { d.flags[c.hp] = c.flags; changed = true; }
  } else if (c.verb == CAL_DEFAULTS) {
    for (uint8_t p = 0; p < CAL_POSITIONS; p++)
      for (uint8_t s = 0; s < 2; s++)
        if (d.pos[c.hp][p][s] != builtIn.pos[c.hp][p][s]) { d.pos[c.hp][p][s] = builtIn.pos[c.hp][p][s]; changed = true; }
    if (d.flags[c.hp] != builtIn.flags[c.hp]) { d.flags[c.hp] = builtIn.flags[c.hp]; changed = true; }
  }
  return changed;
}

inline bool calIsBuiltIn(uint8_t hp, const CalData& d, const CalData& builtIn) {
  for (uint8_t p = 0; p < CAL_POSITIONS; p++)
    for (uint8_t s = 0; s < 2; s++)
      if (d.pos[hp][p][s] != builtIn.pos[hp][p][s]) return false;
  return d.flags[hp] == builtIn.flags[hp];
}

inline uint8_t calPut4(char* out, uint8_t i, uint16_t v) {
  out[i + 3] = (char)('0' + v % 10); v /= 10;
  out[i + 2] = (char)('0' + v % 10); v /= 10;
  out[i + 1] = (char)('0' + v % 10); v /= 10;
  out[i]     = (char)('0' + v % 10);
  return (uint8_t)(i + 4);
}

// The answer to H<u>Q, NUL-terminated, without its route:
//   @HC<u>:v=1,d=<0|1>,s=<0|1>,i=<x><y>,p=<pppptttt>,<pppptttt>,... (nine pairs, position 0 first)
// d is 1 while the holo uses the built-in table, s is 0 when the last save could not be read back.
// Returns the length without the NUL, or 0 when `outLen` is under CAL_REPLY_MAX.
inline uint8_t calReply(char* out, uint8_t outLen, uint8_t hp, const CalData& d, bool builtIn, bool saveOk) {
  if (outLen < CAL_REPLY_MAX || hp >= CAL_HPCOUNT) return 0;
  uint8_t i = 0;
  out[i++] = '@'; out[i++] = 'H'; out[i++] = 'C'; out[i++] = hp == 0 ? 'F' : hp == 1 ? 'R' : 'T';
  out[i++] = ':'; out[i++] = 'v'; out[i++] = '='; out[i++] = (char)('0' + CAL_BLOB_VER);
  out[i++] = ','; out[i++] = 'd'; out[i++] = '='; out[i++] = builtIn ? '1' : '0';
  out[i++] = ','; out[i++] = 's'; out[i++] = '='; out[i++] = saveOk ? '1' : '0';
  out[i++] = ','; out[i++] = 'i'; out[i++] = '=';
  out[i++] = (d.flags[hp] & CAL_INVERT_X) ? '1' : '0';
  out[i++] = (d.flags[hp] & CAL_INVERT_Y) ? '1' : '0';
  out[i++] = ','; out[i++] = 'p'; out[i++] = '=';
  for (uint8_t p = 0; p < CAL_POSITIONS; p++) {
    if (p) out[i++] = ',';
    i = calPut4(out, i, d.pos[hp][p][0]);
    i = calPut4(out, i, d.pos[hp][p][1]);
  }
  out[i] = '\0';
  return i;
}

// The jog hold of one holo: held from a jog line until CAL_HOLD_MS after the last one, or H<u>E.
struct CalHold {
  bool     active = false;
  uint32_t lastMs = 0;
  void jog(uint32_t now) { active = true; lastMs = now; }
  bool expired(uint32_t now) const { return active && (uint32_t)(now - lastMs) >= CAL_HOLD_MS; }
  void done() { active = false; }
};
