// WCB mesh settings for the ESP32 (FlthyHPs-qtpys3) build. Copyright (c) 2026 Travis Cook.
// SPDX-License-Identifier: MIT
//
// Copy this file to include/mesh_config.h (gitignored: it holds your mesh password) and fill it in
// from any WCB over its USB serial console:
//   ?WCBM  -> MESH_MAC_OCT2 and MESH_MAC_OCT3 (the 2nd and 3rd octets of the mesh's MAC scheme)
//   ?WCBP  -> MESH_PASSWORD
//   ?WCBQ  -> MESH_WCB_QUANTITY
// MESH_DEVICE_ID is this board's slot on the mesh: a number from 1 to MESH_WCB_QUANTITY that no
// WCB uses, or 20 (the out-of-band slot, which needs ?SPECIAL,ON on the WCBs). Never give two
// devices the same ID: they would get the same MAC address.
#pragma once

#define MESH_MAC_OCT2      0x00
#define MESH_MAC_OCT3      0x00
#define MESH_PASSWORD      "change-me"
#define MESH_WCB_QUANTITY  1
#define MESH_DEVICE_ID     20
