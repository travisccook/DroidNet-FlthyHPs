#!/usr/bin/env bash
# Part of the DroidNet Flthy HPs fork's test harness. Copyright (c) 2026 Travis Cook.
# SPDX-License-Identifier: MIT
#
# The Pro Mini build (env FlthyHPs-promini, ATmega328P) must keep a margin, not just link:
#   flash (.text + .data)  <= PROMINI_FLASH_MAX  (default 28672: 2 KB under the 30,720 B the stock
#                                                 bootloader leaves)
#   static RAM (.data+.bss) <= PROMINI_RAM_MAX   (default 1536: at least 512 B of the 2 KB for the
#                                                 stack and the heap)
# and the static stack bound (stack_report.py) must say it fits. The linker only fails at 100%,
# far too late for a 2 KB part; this fails at the margin. Run after `pio run -e FlthyHPs-promini`.
set -e
cd "$(dirname "$0")"
ELF="${1:-../../.pio/build/FlthyHPs-promini/firmware.elf}"
FLASH_MAX="${PROMINI_FLASH_MAX:-28672}"
RAM_MAX="${PROMINI_RAM_MAX:-1536}"
SIZE="$(ls "$HOME"/.platformio/packages/toolchain-atmelavr/bin/avr-size 2>/dev/null | head -1)"
if [ ! -f "$ELF" ] || [ -z "$SIZE" ]; then
  echo "FAIL: need $ELF and avr-size (build the FlthyHPs-promini env first)"; exit 1
fi
read -r text data bss _ < <("$SIZE" -B "$ELF" | tail -1)
flash=$((text + data)); ram=$((data + bss)); fail=0
if [ "$flash" -gt "$FLASH_MAX" ]; then echo "FAIL: Pro Mini flash $flash B > $FLASH_MAX B"; fail=1; fi
if [ "$ram" -gt "$RAM_MAX" ]; then echo "FAIL: Pro Mini static RAM $ram B > $RAM_MAX B"; fail=1; fi
if ! python3 stack_report.py --elf "$ELF" --mcu atmega328p | grep -q "VERDICT: FITS"; then
  echo "FAIL: stack_report.py says the Pro Mini stack does not fit"; fail=1
fi
[ $fail -eq 0 ] && echo "Pro Mini size OK: flash $flash/$FLASH_MAX B, static RAM $ram/$RAM_MAX B, stack fits"
exit $fail
