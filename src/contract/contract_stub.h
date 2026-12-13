// Part of the DroidNet Flthy HPs fork. Copyright (c) 2026 Travis Cook. SPDX-License-Identifier: MIT
//
// The Pro Mini build (env FlthyHPs-promini, -DDN_PROMINI) carries no contract layer: the
// ATmega328P has 2 KB of SRAM and the contract's score buffer alone is 2,112 B, and its code is
// about 15 KB of the 30 KB the stock bootloader leaves. So main.cpp includes this in place of
// ContractFlthy.h, and each hook it calls does what the stock firmware did without the contract:
// nothing is held, nothing is taken over, '!' lines are ignored. The board also stops advertising
// the contract in its WDP caps (src/wdp/wdp_fork.h), so the Booster doesn't send it contract
// commands. Never included by the other builds.
#pragma once

inline void contractHandle(const char*) {}                      // '!' lines: no contract here
inline void contractBeatTick() {}
inline void contractRenderHP(uint8_t) {}                        // functions 116-118 draw nothing
inline void contractNativeTakeover(uint8_t) {}
inline void contractOwnerServoTwitch(uint8_t, bool) {}
inline void contractOwnerBrightness(uint8_t, uint8_t) {}        // setBrightness() alone is the level
inline bool contractServoTwitchHeld(uint8_t) { return false; }  // twitch runs as in stock
inline bool contractLedTwitchHeld(uint8_t) { return false; }

// No S9 onset gate without the contract: every frame goes to the LEDs as it is drawn.
inline void DnStrip::show() { Adafruit_NeoPixel::show(); }
