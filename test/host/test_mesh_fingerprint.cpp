// Host tests for src/mesh/mesh_fingerprint.h: a saved mesh channel is only trusted for the mesh
// settings it was saved under. Copyright (c) 2026 Travis Cook. SPDX-License-Identifier: MIT
#include "../../src/mesh/mesh_fingerprint.h"
#include <cstdio>

static int g_fail = 0, g_total = 0;
#define CHECK(cond) do { g_total++; if(!(cond)){ g_fail++; \
  printf("FAIL %s:%d  %s\n", __FILE__, __LINE__, #cond);} } while(0)

int main() {
  const uint32_t a = meshFingerprint(0x12, 0x34, "secret");
  CHECK(a == meshFingerprint(0x12, 0x34, "secret"));          // stable
  CHECK(a != meshFingerprint(0x13, 0x34, "secret"));          // MAC octet 2
  CHECK(a != meshFingerprint(0x12, 0x35, "secret"));          // MAC octet 3
  CHECK(a != meshFingerprint(0x12, 0x34, "secreT"));          // password
  CHECK(a != meshFingerprint(0x12, 0x34, "secret2"));         // password length
  CHECK(meshFingerprint(0x34, 0x12, "") != meshFingerprint(0x12, 0x34, ""));   // octet order matters
  CHECK(a != 0);                                              // 0 is "never saved"
  // FNV-1a 32 over the bytes {0x00, 0x00} (computed independently in Python)
  CHECK(meshFingerprint(0x00, 0x00, "") == 0x117697cdu);
  if (g_fail) { printf("FAILED %d/%d checks\n", g_fail, g_total); return 1; }
  printf("OK  %d/%d checks passed\n", g_total, g_total);
  return 0;
}
