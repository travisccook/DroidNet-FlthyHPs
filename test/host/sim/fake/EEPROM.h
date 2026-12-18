// Fake EEPROM for the whole-firmware simulation: 4 KB like the Mega's, blank (0xFF) at start.
// update() counts the cells it really wrote, as the board would spend 3.3 ms on each.
#pragma once
#include <stdint.h>
#include <string.h>
struct FakeEEPROM {
  uint8_t cell[4096]; long writes = 0;
  FakeEEPROM() { memset(cell, 0xFF, sizeof cell); }
  uint8_t read(int a) { return cell[a & 4095]; }
  void update(int a, uint8_t v) { if (cell[a & 4095] != v) { cell[a & 4095] = v; writes++; } }
};
extern FakeEEPROM EEPROM;
