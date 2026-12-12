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
# Usage: esp32_build_checks.sh [path/to/firmware.elf]   (run after `pio run -e FlthyHPs-qtpys3`)
set -e
cd "$(dirname "$0")"
ELF="${1:-../../.pio/build/FlthyHPs-qtpys3/firmware.elf}"
NM="$(ls "$HOME"/.platformio/packages/toolchain-xtensa-esp*/bin/*-nm 2>/dev/null | head -1)"
if [ ! -f "$ELF" ] || [ -z "$NM" ]; then
  echo "FAIL: need $ELF and an xtensa nm (build the FlthyHPs-qtpys3 env first)"; exit 1
fi
SYMS="$("$NM" -C "$ELF")"
fail=0
forbid() {  # $1 = regex over `nm -C` output, $2 = why
  if grep -qE "$1" <<<"$SYMS"; then echo "FAIL: $2"; grep -E "$1" <<<"$SYMS" | head -3; fail=1; fi
}
forbid ' i2cEvent\('           'i2cEvent() is linked: the I2C-slave command intake must not exist on ESP32'
# (TwoWire::onReceive itself stays linked from the core's own Wire library whatever we do, so the
#  check is on OUR handler: with i2cEvent absent, nothing registers an I2C-slave receive.)
forbid ' T serialEvent\(\)'    'serialEvent() is defined: USB serial is debug output only on ESP32'
[ $fail -eq 0 ] && echo "ESP32 image checks OK (no I2C-slave or serial command intake)"
exit $fail
