// What survives a restart the board makes itself, and how often it may make one. Copyright (c) 2026 Travis Cook.
// SPDX-License-Identifier: MIT
//
// The owner's twitch settings (S4, S7, A198...) live in RAM, so a restart used to set the holos moving again after
// they were told to keep still. WarmState sits in RTC memory, which a restart or a crash leaves alone and a power
// cycle does not; the checksum tells the two apart. It also counts the transmit watchdog's restarts, so a board the
// mesh can't hear stops restarting for ever. Arduino-free: test/host/test_warm_state.cpp.
#pragma once
#include <stdint.h>
#include <string.h>

constexpr uint32_t WARM_MAGIC = 0x464C5731;               // "FLW1": change it when the struct changes
constexpr uint8_t  WARM_UNITS = 3;

struct WarmState {
  uint32_t magic;
  uint8_t  restarts;                                      // watchdog restarts in a row
  uint8_t  twitchHP[WARM_UNITS], twitchLED[WARM_UNITS], offOverride[WARM_UNITS];
  uint16_t sum;
};

inline uint16_t warmSum(const WarmState& w) {
  uint16_t s = (uint16_t)(0x5A5A ^ w.restarts);
  for (uint8_t i = 0; i < WARM_UNITS; i++)
    s = (uint16_t)(s * 31u + w.twitchHP[i] * 9u + w.twitchLED[i] * 3u + w.offOverride[i] + 1u);
  return s;
}
inline void warmSeal(WarmState& w) { w.magic = WARM_MAGIC; w.sum = warmSum(w); }
inline bool warmValid(const WarmState& w) {
  if (w.magic != WARM_MAGIC || w.sum != warmSum(w)) return false;
  for (uint8_t i = 0; i < WARM_UNITS; i++)
    if (w.twitchHP[i] > 1 || w.twitchLED[i] > 2 || w.offOverride[i] > 1) return false;
  return true;
}

// Two restarts in a row, then one an hour.
constexpr uint8_t  WATCHDOG_FREE_RESTARTS = 2;
constexpr uint32_t WATCHDOG_BACKOFF_MS    = 3600000UL;
inline bool watchdogMayRestart(uint8_t restarts, uint32_t uptimeMs) {
  return restarts < WATCHDOG_FREE_RESTARTS || uptimeMs >= WATCHDOG_BACKOFF_MS;
}
// The count starts over only when the mesh still hears the board ten minutes on: a bad link can work for the first
// seconds after a boot and then go, which must not look like a cure.
constexpr uint32_t WATCHDOG_CURED_MS = 600000UL;
inline bool watchdogCured(uint32_t uptimeMs, uint8_t level, uint32_t sinceProofMs) {
  return uptimeMs >= WATCHDOG_CURED_MS && level == 0 && sinceProofMs < 60000UL;
}
// A restart waits for a show, a timed look or a servo move to end, but not for ever.
constexpr uint32_t WATCHDOG_BUSY_MAX_MS = 1800000UL;
inline bool watchdogMayInterrupt(bool busy, uint32_t stalledForMs) { return !busy || stalledForMs >= WATCHDOG_BUSY_MAX_MS; }
