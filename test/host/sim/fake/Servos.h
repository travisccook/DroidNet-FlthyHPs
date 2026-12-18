// Part of the DroidNet Driveable-Animation Contract test harness — an additive layer
// bolted onto Ryan Sondgeroth's FlthyHPs firmware. Copyright (c) 2026 Travis Cook.
// SPDX-License-Identifier: MIT
//
// The servo board, reduced to a tripwire: every moveTo() is counted (g_servoMoves, and per pin). Nothing moves.
#pragma once
#include "Arduino.h"
extern long g_servoMoves;
extern long g_servoPinMoves[16];                        // the same, per servo pin (two pins a holoprojector)
extern uint g_servoPinTarget[16];                       // where each pin was last told to go, and
extern ulong g_servoPinTime[16];                        // how long it was given to get there
struct Servos { Servos(uint8_t = 0x40) {} static void move(ulong) {}
  void moveTo(byte pin, ulong t, uint to) { g_servoMoves++; g_servoPinMoves[pin & 15]++; g_servoPinTarget[pin & 15] = to; g_servoPinTime[pin & 15] = t; }
  void moveTo(byte pin, ulong t, uint, uint to) { moveTo(pin, t, to); } };
