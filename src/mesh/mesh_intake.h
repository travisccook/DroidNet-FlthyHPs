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
#include <WiFi.h>
#include <esp_wifi.h>
// main.cpp (upstream) defines VERSION as a macro; WCB_Client's headers declare a constant of that
// name. Hide the macro for this include only, rather than renaming upstream's.
#pragma push_macro("VERSION")
#undef VERSION
#include <WCB_Client.h>
#pragma pop_macro("VERSION")
#include "line_queue.h"
#include "aim_slot.h"
#include "mesh_fingerprint.h"
#include "mesh_reply.h"
#include "../wdp/wdp_fork.h"   // WDP_FORK_CAPS: what this build can do, the same tags the wired builds announce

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
// Holo aim lines ("F107...", up to 20 a second): only the newest one a holo is kept (aim_slot.h).
static AimSlots<Esp32Lock, INPUTBUFFERLEN> gAimSlots;

// Wi-Fi task: copy and return. No Serial, no String, no allocation here.
static void onWcbCommand(uint8_t sender, const char* cmd) {
  if (gAimSlots.offer(sender, cmd)) return;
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

// WCB_Client keeps 48 characters of the caps (WCBNeighbor::capTags[49]) and cuts a longer string silently.
static_assert(sizeof(WDP_FORK_CAPS) <= 49, "WDP_FORK_CAPS is longer than the 48 characters the mesh keeps");

static WCB_Client wcb(MESH_MAC_OCT2, MESH_MAC_OCT3, MESH_PASSWORD, MESH_WCB_QUANTITY,
                      MESH_DEVICE_ID, onWcbCommand);

void meshOtaAttach();   // src/mesh/mesh_ota.h: registers the OTA raw-packet hook

// Transmit watchdog (WCB_Client): a radio can wedge so that it says every frame went out and sends none. The library
// asks the mesh every 30 s whether it still hears this board and restarts ESP-NOW by itself when three asks go
// unanswered. Level 2 means that restart did not help: meshService() restarts the board once it is idle.
static volatile uint8_t gTxStall = 0;
static void onMeshTxStall(uint8_t level, uint32_t stalledMs) {   // loop task, from update()
  gTxStall = level;
  Serial.printf("[mesh] transmit watchdog level %u, %lu ms unheard\n", (unsigned)level, (unsigned long)stalledMs);
}
static unsigned long gLastMeshLineMs = 0;

// The contract layer's two hooks (declared in src/contract/ContractFlthy.h). A verb-Q reply goes back
// over the mesh: to the WCB its r= names, or for r=0 to the WCB the query came from, as the ";S0!..."
// command that WCB prints on its USB port (src/mesh/mesh_reply.h). Loop task, like every send here.
static uint8_t gMeshLineSender = 0;       // the WCB the line main.cpp is handling came from; 0: none yet
uint8_t meshLineSender() { return gMeshLineSender; }
bool meshQueryReply(const char* reply, uint8_t len, uint8_t sender) {
  char cmd[CONTRACT_REPLY_MAX + 1];
  const uint8_t target = meshReplySplit(reply, len, sender, cmd, sizeof cmd);
  const bool ok = target != 0 && wcb.send(target, cmd);
  Serial.printf("[mesh] Q reply to W%u: %s%s\n", (unsigned)target, cmd, ok ? "" : " (NOT SENT)");
  return ok;
}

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
  // The caps are the wired builds' (src/wdp/wdp_fork.h): this build carries the whole contract layer, and
  // the Booster sends contract commands only to a board that announces droidnet.contract.
  wcb.setIdentity("FlthyHPs", MESH_FW_VERSION, "qtpys3", WDP_FORK_CAPS);
  meshOtaAttach();                       // before begin(): OTA frames can arrive as soon as we join
  wcb.setTxWatchdog(true);
  wcb.onTxStall(onMeshTxStall);
#if defined(FLTHY_ROLLBACK_TEST)
  // Bench-only image (env FlthyHPs-qtpys3-rollbacktest): never joins the mesh, so after an OTA the
  // validity gate must roll it back within 30 s.
  Serial.println(F("[test] ROLLBACK TEST IMAGE: mesh deliberately not started"));
  return;
#endif
  // No modem sleep: a sleeping radio misses ESP-NOW frames. The library turns it off only when a SoftAP runs, and
  // the core may set it again once the station starts, to what it was told here.
  WiFi.setSleep(WIFI_PS_NONE);
  if (!wcb.begin()) { Serial.println(F("[mesh] begin failed")); return; }
  esp_wifi_set_ps(WIFI_PS_NONE);
  Serial.printf("[mesh] joined as device %u\n", (unsigned)MESH_DEVICE_ID);
}

// Call on EVERY loop() pass: wcb.update() drives heartbeats, channel sync and retries.
// Takes one queued line into `out` only when canTake (the parser has finished the last one);
// returns true when it did.
// Throw away commands that arrived while an OTA transfer held the loop, so a failed or aborted update
// isn't followed by a burst of stale moves. Returns how many were discarded.
static uint8_t meshDiscardBacklog() {
  uint8_t n = (uint8_t)(gMeshQueue.clear() + gAimSlots.clear());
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
  if (!canTake) return false;               // false during an OTA transfer too
  // The watchdog gave up: restart, but not within 5 s of a command, so a move it started can finish.
  if (gTxStall >= 2 && millis() - gLastMeshLineMs >= 5000) {
    Serial.println(F("[mesh] the radio still sends nothing after an ESP-NOW restart: restarting"));
    Serial.flush();
    delay(100);
    ESP.restart();
  }
  char line[INPUTBUFFERLEN];
  uint8_t sender = 0;
  const bool queued = gMeshQueue.pop(line, &sender);
  if (!queued && !gAimSlots.take(line, &sender)) return false;   // the queue first: commands keep their order
  gLastMeshLineMs = millis();
  gMeshLineSender = sender;
  if (queued) Serial.printf("[mesh] W%u: %s\n", (unsigned)sender, line);   // not for aim lines: 20 a second
  out = line;
  return true;
}
