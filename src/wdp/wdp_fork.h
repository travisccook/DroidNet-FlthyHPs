// src/wdp/wdp_fork.h — the FlthyHPs adapter for the shared WDP device announce core
// (wdp_announce_core.h, byte-identical across the RSeries, PSI Pro and FlthyHPs forks).
// Every 25-30 s the board tells the WCB on its serial port what it is:
//
//     @WDP1 {"type":"Flthy HP Controller","fw":"<commit>","caps":["droidnet.contract","contract.1.4","hp.servo","hp.led"]}
//
// It goes out on Serial (UART0, D0/D1, 9600 baud), the WCB's port, which is also the Mega's USB
// serial. The line leaves in pieces no bigger than the room in Serial's TX buffer (63 bytes when
// empty, and the line is longer), so loop() never waits on it. Every other write to Serial after
// setup() keeps out of an announce: RCHP's "No RC Input Detected!" in main.cpp calls wdpFinish()
// first, and the verb-Q reply in ContractFlthy.h waits while wdpInFlight(). main.cpp's DEBUG prints do not;
// DEBUG is off (commented out) in this build.
//
// Part of the DroidNet board forks. Copyright (c) 2026 Travis Cook.
// SPDX-License-Identifier: MIT
#pragma once
#include "wdp_announce_core.h"

// The commit this was built from, set by scripts/wdp_fw.py (platformio.ini extra_scripts).
#ifndef WDP_FW
#define WDP_FW "unknown"
#endif

#define WDP_FORK_TYPE     "Flthy HP Controller"                 // the WCB's shared device name
#if defined(DN_PROMINI)
#define WDP_FORK_CAPS     "hp.servo hp.led"   // the Pro Mini build has no contract layer (src/contract/contract_stub.h)
#else
#define WDP_FORK_CAPS     "droidnet.contract contract.1.4 hp.servo hp.led"   // space-separated tags; contract.<version>
#endif
                                                                             // is spec section 12 (the line is 122 bytes at most)
#define WDP_FORK_SEED_PIN 3   // A3: nothing in this sketch uses it (main.cpp seeds random() from it too)

static WdpAnnouncer gWdp;

// Once, in setup() after the boot banner. The seed must differ board to board, or boards that
// power up together announce in lockstep: 16 reads of the floating A3 (about 1.8 ms), folded
// FNV-1a style over micros().
inline void wdpForkSetup() {
  uint32_t seed = 2166136261u ^ (uint32_t)micros();
  for (uint8_t i = 0; i < 16; i++)
    seed = (seed ^ (uint32_t)analogRead(WDP_FORK_SEED_PIN)) * 16777619u;
  wdpInit(gWdp, seed, (uint32_t)millis());
}

// Every loop() pass: writes what the core hands out, never more than Serial can take now.
inline void wdpForkTick() {
  const char* chunk = 0;
  uint8_t n = wdpTick(gWdp, (uint32_t)millis(), WDP_FORK_TYPE, WDP_FW, WDP_FORK_CAPS,
                      Serial.availableForWrite(), &chunk);
  if (n) Serial.write((const uint8_t*)chunk, n);
}

// Is an announce line partly sent? A writer that must never wait (the verb-Q reply) holds its own
// line back while this is true, instead of calling wdpFinish().
inline bool wdpInFlight() { return gWdp.len != 0; }

// Before any other write to Serial: sends the rest of a line in flight, if there is one. This can
// wait for room in the TX buffer: at most the time to send that rest, about 0.1 s at 9600 baud.
inline void wdpFinish() {
  const char* chunk = 0;
  uint8_t n = wdpRest(gWdp, &chunk);
  if (n) Serial.write((const uint8_t*)chunk, n);
}
