// mesh_reply.h — where a contract verb-Q reply goes on the WCB mesh (ESP32 build).
//
// The shared core formats the reply for a board WIRED to a WCB's serial port (contract_core.h,
// contractFormatQuery):  ";S0!H<u>q:...\r"  for r=0,  ";W<n>,;S0!H<u>q:...\r"  for r=<n>.
// The wired WCB runs that line: ";S0<text>" prints <text> on its USB port, where the host listens, and
// ";W<n>,<cmd>" passes <cmd> on to WCB <n>. On the mesh this board is a node itself, and a WCB runs a
// command it receives over ESP-NOW exactly as one typed at it (Greg Hulette's WCB firmware,
// espNowReceiveCallback -> parseCommandsAndEnqueue -> ";S<port>" in processSerialMessage). So:
//   r=<n>  the ";S0..." part is sent straight to WCB <n> (this board does its own ";W<n>," hop);
//   r=0    "the WCB I am wired to" is the WCB the query arrived from: the ";S0..." part goes back to it.
// The trailing '\r' is the wire's line end and is not part of a mesh command.
// Arduino-free, host-tested in test/host/test_mesh_reply.cpp.
// Copyright (c) 2026 Travis Cook. SPDX-License-Identifier: MIT
#pragma once
#include <stdint.h>
#include <string.h>

// Splits a formatted reply (len bytes, no NUL needed) into the WCB to send to and the command for it,
// written NUL-terminated into out[outCap]. sender is the WCB the query came from. Returns the WCB
// number (1 or more), or 0 when the reply cannot be sent: empty, malformed, a route of 0 or past 255,
// no known sender for r=0, or a command that does not fit out.
inline uint8_t meshReplySplit(const char* reply, uint8_t len, uint8_t sender, char* out, uint8_t outCap) {
  if (!reply || !out || outCap == 0) return 0;
  out[0] = '\0';
  while (len && (reply[len - 1] == '\r' || reply[len - 1] == '\n')) len--;
  uint8_t i = 0;
  uint16_t target = sender;
  if (len >= 2 && reply[0] == ';' && reply[1] == 'W') {
    i = 2; target = 0;
    uint8_t digits = 0;
    while (i < len && reply[i] >= '0' && reply[i] <= '9' && digits < 3) {
      target = (uint16_t)(target * 10u + (uint16_t)(reply[i] - '0'));
      i++; digits++;
    }
    if (digits == 0 || i >= len || reply[i] != ',') return 0;
    i++;
  }
  if (target == 0 || target > 255u) return 0;
  const uint8_t n = (uint8_t)(len - i);
  if (n < 3 || reply[i] != ';' || reply[i + 1] != 'S') return 0;   // only a ";S<port>..." command is ever sent
  if ((uint16_t)n + 1u > outCap) return 0;
  memcpy(out, reply + i, n);
  out[n] = '\0';
  return (uint8_t)target;
}
