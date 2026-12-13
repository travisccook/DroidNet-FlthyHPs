#!/usr/bin/env bash
# Part of the DroidNet Flthy HPs fork's test harness. Copyright (c) 2026 Travis Cook.
# SPDX-License-Identifier: MIT
#
# Checks on the BUILT ESP32 image (env FlthyHPs-qtpys3) that a successful link cannot prove.
# The Arduino-ESP32 3.x core accepts Wire.begin(addr) (I2C slave) and serialEvent(), so the
# old Pro Mini command paths would compile and link without complaint. On this board commands
# come ONLY from the WCB mesh (spec: docs/superpowers/specs/2026-12-12-esp32-wcb-port-design.md),
# so those paths must be absent from the image.
#
# Checked on the OBJECT file src/main.cpp.o, not the linked ELF: the linker strips any function
# nothing calls, so an ungated serialEvent() would vanish from the ELF and a check there could never
# fail (the final review proved exactly that). In the object file every definition is still present.
#
# Usage: esp32_build_checks.sh [path/to/main.cpp.o]   (run after `pio run -e FlthyHPs-qtpys3`)
set -e
cd "$(dirname "$0")"
OBJ="${1:-../../.pio/build/FlthyHPs-qtpys3/src/main.cpp.o}"
NM="$(ls "$HOME"/.platformio/packages/toolchain-xtensa-esp*/bin/*-nm 2>/dev/null | head -1)"
if [ ! -f "$OBJ" ] || [ -z "$NM" ]; then
  echo "FAIL: need $OBJ and an xtensa nm (build the FlthyHPs-qtpys3 env first)"; exit 1
fi
SYMS="$("$NM" -C --defined-only "$OBJ")"
fail=0
forbid() {  # $1 = regex over `nm -C --defined-only` output, $2 = why
  if grep -qE "$1" <<<"$SYMS"; then echo "FAIL: $2"; grep -E "$1" <<<"$SYMS" | head -3; fail=1; fi
}
forbid ' i2cEvent\(int\)'      'i2cEvent() is defined: the I2C-slave command intake must not exist on ESP32'
forbid ' serialEvent\(\)'      'serialEvent() is defined: USB serial is debug output only on ESP32'
require() {  # $1 = regex that must match, $2 = why
  if ! grep -qE "$1" <<<"$SYMS"; then echo "FAIL: $2"; fail=1; fi
}
require ' verifyRollbackLater' 'verifyRollbackLater() not defined: the core would mark every OTA image valid at boot'
# The image marker must be in the linked image: the board's own receiver refuses an update
# without it, so an image that lost it could be flashed by USB but never updated over the mesh.
BIN="$(dirname "$OBJ")/../firmware.bin"
if [ ! -f "$BIN" ] || ! grep -qa 'DROIDNET-IMAGE:FlthyHPs:qtpys3' "$BIN"; then
  echo "FAIL: firmware.bin lacks DROIDNET-IMAGE:FlthyHPs:qtpys3 (src/ota/ota_core.h IMAGE_MARKER)"; fail=1
fi
[ $fail -eq 0 ] && echo "ESP32 image checks OK (no I2C-slave or serial command intake; OTA rollback gate and image marker present)"
exit $fail
