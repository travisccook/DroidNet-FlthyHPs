#!/usr/bin/env bash
# Prove a change leaves the AVR (ATmega2560) image byte-identical to a base commit's.
# Copyright (c) 2026 Travis Cook. SPDX-License-Identifier: MIT
#
#   test/host/avr_identity.sh <base-ref>        e.g.  test/host/avr_identity.sh origin/main
#
# For ESP32-only work: every ESP32 change sits behind #if defined(ARDUINO_ARCH_ESP32), and this checks
# that held. A plain hash can't: scripts/wdp_fw.py stamps the commit (and "-dirty") into every image.
# So both trees are built with the same stamp (WDP_FW_PIN; a base that predates that variable gets the
# same stamp patched into a throwaway copy of its script), and the two .hex files are compared.
# The base is built in a temporary git worktree that is removed on exit; the working tree is built as is.
set -euo pipefail
BASE="${1:?usage: avr_identity.sh <base-ref>}"
ROOT="$(cd "$(dirname "$0")/../.." && pwd)"
PIO="${PIO:-$HOME/.platformio/penv/bin/pio}"
[ -x "$PIO" ] || PIO="$(command -v pio)"
PIN="avrcmp0"
WT="$(mktemp -d "${TMPDIR:-/tmp}/flthy-avr-base.XXXXXX")"
trap 'git -C "$ROOT" worktree remove --force "$WT" >/dev/null 2>&1 || rm -rf "$WT"' EXIT
git -C "$ROOT" worktree add -q --detach "$WT" "$BASE"
if [ -f "$WT/scripts/wdp_fw.py" ] && ! grep -q WDP_FW_PIN "$WT/scripts/wdp_fw.py"; then
  python3 - "$WT/scripts/wdp_fw.py" "$PIN" <<'PY'
import sys
p, pin = sys.argv[1], sys.argv[2]
s = open(p).read()
a = 'env.Append(CPPDEFINES=[("WDP_FW", env.StringifyMacro(fw))])'
assert a in s, "unexpected wdp_fw.py in the base"
open(p, "w").write(s.replace(a, 'fw = "%s"\n' % pin + a))
PY
fi
( cd "$WT"   && WDP_FW_PIN="$PIN" "$PIO" run -e FlthyHPs ) > "$WT.base.log" 2>&1 || { cat "$WT.base.log"; echo "FAIL: the base ($BASE) did not build"; exit 1; }
( cd "$ROOT" && WDP_FW_PIN="$PIN" "$PIO" run -e FlthyHPs ) > "$WT.head.log" 2>&1 || { cat "$WT.head.log"; echo "FAIL: the working tree did not build"; exit 1; }
B="$(shasum "$WT/.pio/build/FlthyHPs/firmware.hex" | cut -d' ' -f1)"
H="$(shasum "$ROOT/.pio/build/FlthyHPs/firmware.hex" | cut -d' ' -f1)"
rm -f "$WT.base.log" "$WT.head.log"
if [ "$B" = "$H" ]; then
  echo "AVR image byte-identical to $BASE ($H, stamp \"$PIN\")"
else
  echo "FAIL: the AVR image differs from $BASE's ($B -> $H, both stamped \"$PIN\")"; exit 1
fi
