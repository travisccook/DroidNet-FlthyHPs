// WCB mesh settings for the ESP32 (FlthyHPs-qtpys3) build. Copyright (c) 2026 Travis Cook.
// SPDX-License-Identifier: MIT
//
// Copy this file to include/mesh_config.h (gitignored: it holds your mesh password) and fill it in
// from any WCB: send it ?BACKUP, which lists its settings, and copy these:
//   ?MAC,2,D3   -> MESH_MAC_OCT2, as 0xD3
//   ?MAC,3,3B   -> MESH_MAC_OCT3, as 0x3B
//   ?EPASS,...  -> MESH_PASSWORD
//   ?WCBQ,8     -> MESH_WCB_QUANTITY
// Don't send ?WCBQ by itself: it is a setting, not a question, and can store 0 boards.
// MESH_DEVICE_ID is this board's slot on the mesh: a number from 1 to MESH_WCB_QUANTITY that no
// WCB uses, or 20 (the out-of-band slot, which needs ?SPECIAL,ON on the WCBs). Never give two
// devices the same ID: they would get the same MAC address.
#pragma once

#define MESH_MAC_OCT2      0x00
#define MESH_MAC_OCT3      0x00
#define MESH_PASSWORD      "change-me"
#define MESH_WCB_QUANTITY  1
#define MESH_DEVICE_ID     20
