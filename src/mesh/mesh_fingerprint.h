// mesh_fingerprint.h — which mesh a saved radio channel belongs to.
//
// The ESP32 build saves the channel the mesh last moved to (NVS "flthymesh"/"ch") so it rejoins after a
// reboot. NVS survives a reflash, so a board flashed for a different mesh (other MAC octets or password)
// would start on the old mesh's channel. The channel is saved with this fingerprint of the settings it
// was saved under, and used only when the fingerprint still matches. FNV-1a 32 over oct2, oct3 and the
// password; never 0, which means "nothing saved". Host-tested in test/host/test_mesh_fingerprint.cpp.
// Copyright (c) 2026 Travis Cook. SPDX-License-Identifier: MIT
#pragma once
#include <stdint.h>

inline uint32_t meshFingerprint(uint8_t oct2, uint8_t oct3, const char* password) {
  uint32_t h = 0x811c9dc5u;
  h = (h ^ oct2) * 0x01000193u;
  h = (h ^ oct3) * 0x01000193u;
  for (const char* p = password; *p; p++) h = (h ^ (uint8_t)*p) * 0x01000193u;
  return h ? h : 1u;
}
