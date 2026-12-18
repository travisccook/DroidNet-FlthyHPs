// Host tests for src/mesh/mesh_reply.h: where a verb-Q reply goes on the mesh (ESP32 build).
// The replies are made by the shared core's own formatter, so the two cannot drift apart.
// Copyright (c) 2026 Travis Cook. SPDX-License-Identifier: MIT
#include <cstdio>
#include <cstring>
#include "../../src/contract/contract_core.h"
#include "../../src/mesh/mesh_reply.h"

static int gRun = 0, gFail = 0;
#define CHECK(c) do { gRun++; if (!(c)) { gFail++; printf("FAIL line %d: %s\n", __LINE__, #c); } } while (0)

int main() {
  char reply[CONTRACT_REPLY_MAX], out[CONTRACT_REPLY_MAX + 1];

  // r=0: back to the WCB the query came from, as ";S0!..." without the '\r'.
  uint8_t n = contractFormatQuery(reply, sizeof reply, 0, 'H', 'F', 32, 7, 1, 120);
  CHECK(n > 0 && reply[n - 1] == '\r');
  CHECK(meshReplySplit(reply, n, 3, out, sizeof out) == 3);
  CHECK(strcmp(out, ";S0!HFq:ver=" CONTRACT_VERSION ",rel=2,cap=32,n=7,ok=1,bpm=120") == 0);
  CHECK(strchr(out, '\r') == nullptr);

  // r=0 with no known sender: nowhere to send.
  CHECK(meshReplySplit(reply, n, 0, out, sizeof out) == 0);
  CHECK(out[0] == '\0');

  // r=<n>: straight to WCB <n>, whoever sent the query; the ";W<n>," hop is this board's own.
  n = contractFormatQuery(reply, sizeof reply, 2, 'H', 'T', 32, 0, 0, 0);
  CHECK(meshReplySplit(reply, n, 5, out, sizeof out) == 2);
  CHECK(strncmp(out, ";S0!HTq:ver=", 12) == 0);
  CHECK(strstr(out, ";W") == nullptr);
  CHECK(meshReplySplit(reply, n, 0, out, sizeof out) == 2);     // the sender does not matter with a route

  // Two-digit route, and the longest reply the core makes fits the buffer main code uses.
  n = contractFormatQuery(reply, sizeof reply, 20, 'H', 'R', 32, 32, 2, 999);
  CHECK(meshReplySplit(reply, n, 1, out, sizeof out) == 20);
  CHECK(strcmp(out, ";S0!HRq:ver=" CONTRACT_VERSION ",rel=2,cap=32,n=32,ok=2,bpm=999") == 0);
  n = contractFormatQuery(reply, sizeof reply, CONTRACT_ROUTE_MAX, 'H', 'R', 32, 32, 2, 999);
  CHECK(n <= CONTRACT_REPLY_MAX);
  CHECK(meshReplySplit(reply, n, 1, out, sizeof out) == CONTRACT_ROUTE_MAX);
  CHECK(strlen(out) < sizeof out);

  // Every route the core can format comes back as that route, with the same command.
  for (unsigned r = 1; r <= CONTRACT_ROUTE_MAX; r++) {
    n = contractFormatQuery(reply, sizeof reply, (uint8_t)r, 'H', 'F', 32, 1, 1, 60);
    CHECK(meshReplySplit(reply, n, 9, out, sizeof out) == r);
    CHECK(strcmp(out, ";S0!HFq:ver=" CONTRACT_VERSION ",rel=2,cap=32,n=1,ok=1,bpm=60") == 0);
  }

  // Refused, and out left empty: nothing, a null, a bare route, a route of 0, no comma, not a ";S" command.
  CHECK(meshReplySplit("", 0, 3, out, sizeof out) == 0);
  CHECK(meshReplySplit(nullptr, 5, 3, out, sizeof out) == 0);
  CHECK(meshReplySplit(";S0!x", 5, 3, nullptr, 8) == 0);
  CHECK(meshReplySplit(";W2,", 4, 3, out, sizeof out) == 0);
  CHECK(meshReplySplit(";W0,;S0!x", 9, 3, out, sizeof out) == 0);
  CHECK(meshReplySplit(";W,;S0!x", 8, 3, out, sizeof out) == 0);
  CHECK(meshReplySplit(";W2;S0!x", 8, 3, out, sizeof out) == 0);
  CHECK(meshReplySplit(";W999,;S0!x", 11, 3, out, sizeof out) == 0);
  CHECK(meshReplySplit(";W1234,;S0!x", 12, 3, out, sizeof out) == 0);
  CHECK(meshReplySplit("?REBOOT", 7, 3, out, sizeof out) == 0);
  CHECK(meshReplySplit(";W2,?REBOOT", 11, 3, out, sizeof out) == 0);
  CHECK(meshReplySplit("\r\n", 2, 3, out, sizeof out) == 0);
  CHECK(out[0] == '\0');

  // A command that does not fit is refused, never cut; one that fits exactly is taken.
  char small[6];
  CHECK(meshReplySplit(";S0!x", 5, 3, small, 5) == 0);
  CHECK(small[0] == '\0');
  CHECK(meshReplySplit(";S0!x\r", 6, 3, small, 6) == 3);
  CHECK(strcmp(small, ";S0!x") == 0);

  if (gFail) { printf("FAILED %d of %d checks\n", gFail, gRun); return 1; }
  printf("OK  %d/%d checks passed\n", gRun, gRun);
  return 0;
}
