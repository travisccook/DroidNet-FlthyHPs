// mesh_ota.h — ESP32 glue for firmware updates over the WCB mesh (ESP32 build only).
//
// A relay WCB, driven by its ?OTA,* serial commands, streams the image to this board with the WCB's
// own ESP-NOW OTA packets. The decisions live in pure, host-tested headers:
//   src/ota/ota_core.h      the target-side session (ported from Greg Hulette's NaviCore, MIT)
//   src/ota/ota_validity.h  a new image keeps itself only if it hears the mesh, stays up and is heard
// This file only moves bytes: WCB_Client's raw-packet hook (Wi-Fi task) copies OTA-sized packets into
// a FreeRTOS queue and returns; loop() drains it through meshOtaService(), where esp_ota_* may block.
// Include after mesh/mesh_intake.h (it uses `wcb` and the MESH_* settings).
// Copyright (c) 2026 Travis Cook. SPDX-License-Identifier: MIT
#pragma once
#if defined(ARDUINO_ARCH_ESP32)

#include <Arduino.h>
#include <esp_ota_ops.h>
#include <freertos/FreeRTOS.h>
#include <freertos/queue.h>
#include "../ota/ota_core.h"
#include "../ota/ota_validity.h"

// The Arduino core calls this at boot and, if it returns false, marks the running image valid at
// once. Returning true leaves a freshly OTA'd image in PENDING_VERIFY for the gate below to decide.
extern "C" bool verifyRollbackLater() { return true; }

static void otaServosOff() {
  if (OUTPUT_ENABLED_ON) digitalWrite(OUTPUT_ENABLED_PIN, HIGH);   // HIGH = PCA9685 outputs off
}

// esp_ota_* behind the Flash interface ota_core.h expects. Writes only the inactive slot.
class EspOtaFlash {
 public:
  uint32_t slotSize() {
    const esp_partition_t* p = esp_ota_get_next_update_partition(NULL);
    return p ? p->size : 0;
  }
  bool begin(uint32_t imageSize) {
    _part = esp_ota_get_next_update_partition(NULL);
    if (!_part) return false;
    otaServosOff();                                        // first: nothing steps a servo during the erase
    esp_err_t e = esp_ota_begin(_part, imageSize, &_h);   // erases the slot: blocks for seconds
    if (e != ESP_OK) { Serial.printf("[ota] esp_ota_begin: %s\n", esp_err_to_name(e)); _h = 0; return false; }
    return true;
  }
  bool write(const uint8_t* d, uint16_t n) {
    esp_err_t e = esp_ota_write(_h, d, n);
    if (e != ESP_OK) Serial.printf("[ota] esp_ota_write: %s\n", esp_err_to_name(e));
    return e == ESP_OK;
  }
  bool end() {
    esp_err_t e = esp_ota_end(_h);                          // checks magic + SHA-256; consumes the handle
    _h = 0;
    if (e != ESP_OK) { Serial.printf("[ota] verify failed: %s (current app intact)\n", esp_err_to_name(e)); return false; }
    e = esp_ota_set_boot_partition(_part);
    if (e != ESP_OK) { Serial.printf("[ota] set boot partition: %s\n", esp_err_to_name(e)); return false; }
    return true;
  }
  void abort() {
    if (_h) esp_ota_abort(_h);
    _h = 0;
    Serial.println(F("[ota] aborted (current app intact)"));
  }
 private:
  esp_ota_handle_t       _h = 0;
  const esp_partition_t* _part = nullptr;
};

constexpr uint8_t OTA_CHIP_FAMILY_S3 = 1;
struct OtaPktSlot { uint8_t buf[244]; uint16_t len; };

static EspOtaFlash                       gOtaFlash;
static flthyota::Session<EspOtaFlash>    gOtaSession(gOtaFlash, OTA_CHIP_FAMILY_S3, MESH_DEVICE_ID, MESH_PASSWORD);
static flthyota::ValidityGate            gOtaGate;
static QueueHandle_t                     gOtaQueue = nullptr;

// Wi-Fi task: copy and return. Never blocks; a full queue drops and the relay resends from its cursor.
static void otaRawHook(const uint8_t* /*mac*/, const uint8_t* data, int len) {
  if (!gOtaQueue || !data) return;
  if (!flthyota::isOtaFrameLength(len)) return;
  OtaPktSlot s;
  memcpy(s.buf, data, (size_t)len);
  s.len = (uint16_t)len;
  xQueueSend(gOtaQueue, &s, 0);
}

// Called from meshBegin() before wcb.begin().
void meshOtaAttach() {
  if (!gOtaQueue) gOtaQueue = xQueueCreate(12, sizeof(OtaPktSlot));
  if (!gOtaQueue) { Serial.println(F("[ota] DISABLED: could not create the OTA packet queue (out of memory)")); return; }
  wcb.onRawPacket(otaRawHook);
}

// Called from setup() after meshBegin(): arm the validity gate if this image is new.
static void meshOtaBegin() {
  const esp_partition_t* run = esp_ota_get_running_partition();
  esp_ota_img_states_t st = ESP_OTA_IMG_UNDEFINED;
  bool pending = run && esp_ota_get_state_partition(run, &st) == ESP_OK && st == ESP_OTA_IMG_PENDING_VERIFY;
  gOtaGate.begin(pending, millis());
  Serial.printf("[ota] running %s, fw %s\n", run ? run->label : "?", MESH_FW_VERSION);
  if (pending) {
    wcb.setTxWatchdog(true, 10000);        // ask the mesh often while the gate waits for its answer
    Serial.println(F("[ota] new image: must hear the mesh within 30 s, and be heard after 2 minutes, or it rolls back"));
  }
}

static void otaSend(const flthyota::CtrlPkt& ack) {
  wcb.sendRawPacket(ack.targetWCB, (const uint8_t*)&ack, sizeof ack);
}

// Call on EVERY loop() pass, before meshService(). Returns true while a transfer is live.
static bool meshOtaService() {
  static uint32_t lastPrint = 0;
  OtaPktSlot s;
  while (gOtaQueue && xQueueReceive(gOtaQueue, &s, 0) == pdTRUE) {
    bool wasActive = gOtaSession.active();
    uint8_t type = s.buf[40];
    flthyota::Reply r = gOtaSession.onPacket(s.buf, s.len, millis());
    if (type == flthyota::PT_BEGIN) gOtaSession.touch(millis());   // the erase must not eat the idle window
    if (!r.send) continue;
    otaSend(r.ack);
    if (type == flthyota::PT_BEGIN) {
      if (r.ack.status == flthyota::ST_OK) lastPrint = 0;
      Serial.printf("[ota] BEGIN session %u from W%u: %s\n", (unsigned)r.ack.sessionId,
                    (unsigned)r.ack.targetWCB, r.ack.status == flthyota::ST_OK ? "ok" : "refused");
    } else if (type == flthyota::PT_DATA && gOtaSession.active()
               && gOtaSession.written() - lastPrint >= 65536) {
      lastPrint = gOtaSession.written();
      Serial.printf("[ota] %u B received\n", (unsigned)lastPrint);
    } else if (type == flthyota::PT_END) {
      Serial.printf("[ota] END: %s\n", r.reboot ? "verified, rebooting into the new image" : "refused");
    } else if (wasActive && !gOtaSession.active()) {
      Serial.println(F("[ota] session ended"));
    }
    if (r.reboot) {
      for (int i = 0; i < 3; i++) { delay(80); otaSend(r.ack); }   // one lost ACK must not read as a failure
      delay(150);                                                   // let the last ACK leave the radio
      ESP.restart();
    }
  }
  gOtaSession.tick(millis());

  // Any WCB heard since boot counts, including a learned one above the configured quantity.
  for (uint8_t n = 1; n <= WCB_MAX_BOARDS; n++) {
    if (wcb.isOnline(n)) { gOtaGate.meshHeard(); break; }
  }
  const bool hearsUs = gOtaGate.armed() && wcb.getTxWatchStatus().sinceProofMs < 45000UL;   // "never" is the largest value
  switch (gOtaGate.poll(millis(), hearsUs)) {
    case flthyota::Verdict::VALID:
      esp_ota_mark_app_valid_cancel_rollback();
      wcb.setTxWatchdog(true);             // back to the normal pace
      Serial.println(F("[ota] new image marked valid"));
      break;
    case flthyota::Verdict::INVALID:
      Serial.println(F("[ota] the mesh was not heard, or does not hear this image: rolling back"));
      otaServosOff();
      delay(100);
      {
        esp_err_t e = esp_ota_mark_app_invalid_rollback_and_reboot();   // returns only if it failed
        Serial.printf("[ota] ROLLBACK FAILED: %s (staying on this image)\n", esp_err_to_name(e));
      }
      break;
    case flthyota::Verdict::NONE:
      break;
  }
  return gOtaSession.active();
}

#endif  // ARDUINO_ARCH_ESP32
