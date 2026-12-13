// WCB mesh intake for the ESP32 (FlthyHPs-qtpys3) build. Copyright (c) 2026 Travis Cook.
// SPDX-License-Identifier: MIT
//
// Commands reach this board ONLY over the WCB ESP-NOW mesh, through Greg Hulette's WCB_Client
// library. WCB_Client delivers each command on the Wi-Fi task, so the callback only copies it into
// a spinlock-guarded LineQueue; loop() takes lines off it into main.cpp's existing
// inputString/stringComplete path, so the native parser and the contract layer are unchanged.
// Spec: docs/superpowers/specs/2026-12-12-esp32-wcb-port-design.md
//
// Included by main.cpp after INPUTBUFFERLEN is defined, under #if defined(ARDUINO_ARCH_ESP32).
#pragma once

#if __has_include("mesh_config.h")
  #include "mesh_config.h"
#elif defined(MESH_USE_EXAMPLE_CONFIG)
  #include "mesh_config.example.h"
#else
  #error "Copy include/mesh_config.example.h to include/mesh_config.h and fill it in from ?WCBM, ?WCBP and ?WCBQ on any WCB."
#endif

#if !defined(MESH_USE_EXAMPLE_CONFIG)
// A copied-but-unedited mesh_config.h would build and flash a board that can never join the mesh.
constexpr bool meshStrEq(const char* a, const char* b) {
  return *a == *b && (*a == '\0' || meshStrEq(a + 1, b + 1));
}
static_assert(!meshStrEq(MESH_PASSWORD, "change-me"),
              "include/mesh_config.h still has the example values: fill it in from ?WCBM, ?WCBP and ?WCBQ on any WCB.");
#endif

#include <Arduino.h>
#include <Preferences.h>
// main.cpp (upstream) defines VERSION as a macro; WCB_Client's headers declare a constant of that
// name. Hide the macro for this include only, rather than renaming upstream's.
#pragma push_macro("VERSION")
#undef VERSION
#include <WCB_Client.h>
#pragma pop_macro("VERSION")
#include "line_queue.h"
#include "mesh_fingerprint.h"

// The version the board announces (?WDP,LIST) and the release manifest carries: the base, then
// the commit it was built from, as scripts/wdp_fw.py stamps it (plus "-dirty" for an uncommitted
// tree), e.g. 1.1.0-esp32-c1d025e. Two builds never share one, so checking the version after an
// update says whether it took. Bump the base for a release worth naming. WCB_Client keeps 27
// characters of it; tools/release_esp32.py refuses a longer one.
#define MESH_FW_BASE "1.1.0-esp32"
#ifndef WDP_FW
#define WDP_FW "unknown"
#endif
#define MESH_FW_VERSION MESH_FW_BASE "-" WDP_FW

// Spinlock for the queue: push() runs on the Wi-Fi task, pop() on the loop task, possibly on the
// other core.
struct Esp32Lock {
  portMUX_TYPE mux = portMUX_INITIALIZER_UNLOCKED;
  void lock()   { portENTER_CRITICAL(&mux); }
  void unlock() { portEXIT_CRITICAL(&mux); }
};

static LineQueue<Esp32Lock, 8, INPUTBUFFERLEN> gMeshQueue;

// Wi-Fi task: copy and return. No Serial, no String, no allocation here.
static void onWcbCommand(uint8_t sender, const char* cmd) {
  gMeshQueue.push(sender, cmd);
}

// Loop task (WCB_Client calls it from update()), so the NVS write is safe. Save the mesh's new
// channel so the next boot starts there; return false so the library moves the radio live
// (this board runs no SoftAP).
static const uint32_t kMeshFingerprint = meshFingerprint(MESH_MAC_OCT2, MESH_MAC_OCT3, MESH_PASSWORD);

static bool onMeshChannelMove(uint8_t channel) {
  Preferences prefs;
  prefs.begin("flthymesh", false);
  prefs.putUChar("ch", channel);
  prefs.putULong("fp", kMeshFingerprint);   // the channel belongs to these mesh settings
  prefs.end();
  Serial.printf("[mesh] channel moved to %u (saved)\n", channel);
  return false;
}

static WCB_Client wcb(MESH_MAC_OCT2, MESH_MAC_OCT3, MESH_PASSWORD, MESH_WCB_QUANTITY,
                      MESH_DEVICE_ID, onWcbCommand);

void meshOtaAttach();   // src/mesh/mesh_ota.h: registers the OTA raw-packet hook

static void meshBegin() {
  Preferences prefs;
  prefs.begin("flthymesh", false);
  uint8_t ch = prefs.getUChar("ch", 0);   // 0 = never moved: use the library default
  if (ch && prefs.getULong("fp", 0) != kMeshFingerprint) {
    // Saved under other mesh settings (a reflash for another mesh): start on the default channel.
    Serial.printf("[mesh] saved channel %u belongs to other mesh settings: ignored\n", (unsigned)ch);
    prefs.remove("ch");
    prefs.remove("fp");
    ch = 0;
  }
  prefs.end();
  if (ch) wcb.setMeshChannel(ch);
  wcb.onChannelMove(onMeshChannelMove);
  wcb.setIdentity("FlthyHPs", MESH_FW_VERSION, "qtpys3", "hp.servo hp.led");
  meshOtaAttach();                       // before begin(): OTA frames can arrive as soon as we join
#if defined(FLTHY_ROLLBACK_TEST)
  // Bench-only image (env FlthyHPs-qtpys3-rollbacktest): never joins the mesh, so after an OTA the
  // validity gate must roll it back within 30 s.
  Serial.println(F("[test] ROLLBACK TEST IMAGE: mesh deliberately not started"));
  return;
#endif
  if (!wcb.begin()) Serial.println(F("[mesh] begin failed"));
  else Serial.printf("[mesh] joined as device %u\n", (unsigned)MESH_DEVICE_ID);
}

// Call on EVERY loop() pass: wcb.update() drives heartbeats, channel sync and retries.
// Takes one queued line into `out` only when canTake (the parser has finished the last one);
// returns true when it did.
// Throw away commands that arrived while an OTA transfer held the loop, so a failed or aborted update
// isn't followed by a burst of stale moves. Returns how many were discarded.
static uint8_t meshDiscardBacklog() {
  uint8_t n = gMeshQueue.clear();
  if (n) Serial.printf("[mesh] discarded %u command(s) received during the OTA transfer\n", (unsigned)n);
  return n;
}

static bool meshService(String& out, bool canTake) {
  wcb.update();
  static uint16_t lastDropped = 0;
  uint16_t dropped = gMeshQueue.dropped();
  if (dropped != lastDropped) {
    Serial.printf("[mesh] dropped %u\n", (unsigned)dropped);
    lastDropped = dropped;
  }
  if (!canTake) return false;
  char line[INPUTBUFFERLEN];
  uint8_t sender = 0;
  if (!gMeshQueue.pop(line, &sender)) return false;
  Serial.printf("[mesh] W%u: %s\n", (unsigned)sender, line);
  out = line;
  return true;
}
