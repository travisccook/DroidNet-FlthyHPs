// Pin map for the Adafruit QT Py ESP32-S3 (Adafruit #5700: 4 MB flash, 2 MB PSRAM) build of the Flthy HPs fork.
// Copyright (c) 2026 Travis Cook. SPDX-License-Identifier: MIT
//
// The QT Py sits in the Pro Mini socket of Ryan Sondgeroth's Flthy BreakOut v2.1, in the seven positions of
// each row at the screw-terminal end (USB-C toward the terminal). Each pin below is chosen by the socket pin it
// lands on. Guide and wiring: docs/hardware/flthy-breakout-qtpy-socket.md and its diagram
// docs/hardware/flthy-breakout-qtpy-socket.html. A QT Py wired by hand, off the breakout, uses the same pins.
//
// GPIO numbers are from the Arduino-ESP32 core's variants/adafruit_qtpy_esp32s3_n4r2/pins_arduino.h
// (identical to the no-PSRAM #5426 for every pin used here; the two need different builds all the same).
// None of these is a boot-strapping pin (those are 0, 3, 45 and 46 on the S3). To move to another board,
// change only this file.
//
//   QT Py pin   GPIO  socket  job
//   SDA          7    2       front jewel data (the breakout's pin-2 jewel header)
//   SCL          6    3       rear jewel data
//   TX           5    4       top jewel data
//   MI          37    A3      I2C SDA to the PCA9685: a jumper from the A3 header's S pin to the A4/A5 header's A4
//   SCK         36    A2      I2C SCL: a jumper from the A2 header's S pin to A5
//   RX          16    A1      PCA9685 OE: a jumper from the A1 header's S pin to the pin-10 header's S pin (optional)
//   A0          18    TX      RC input (optional): a jumper from the pin-9 header's S pin to the serial header's Tx
//   A3           8    GND     NEVER DRIVEN: it sits on a ground pin of the socket. Leave its header pin out.
//   A1, A2   17, 9    RX, RST not used
//
// I2C is on MI/SCK, not on the QT Py's own SDA/SCL pins (those land on the jewel sockets), so the pins are set
// with Wire.setPins() before anything starts the bus. The STEMMA QT plug is a separate bus (Wire1, GPIO 41/40)
// and is not used. The status LED is the onboard NeoPixel (PIN_NEOPIXEL, power on NEOPIXEL_POWER), both defined
// by the core's variant header.
#pragma once

#define QTPY_PIN_JEWEL_FRONT  7  // SDA label, socket 2
#define QTPY_PIN_JEWEL_REAR   6  // SCL label, socket 3
#define QTPY_PIN_JEWEL_TOP    5  // TX label,  socket 4
#define QTPY_PIN_I2C_SDA     37  // MI label,  socket A3, jumper to A4
#define QTPY_PIN_I2C_SCL     36  // SCK label, socket A2, jumper to A5
#define QTPY_PIN_OE          16  // RX label,  socket A1, jumper to pin 10: PCA9685 output enable
#define QTPY_PIN_RC          18  // A0 label,  socket TX: optional RC receiver input, 3.3 V signal only
#define QTPY_PIN_ON_GROUND    8  // A3 label,  socket GND: nothing may drive it (checked below)

#if QTPY_PIN_JEWEL_FRONT == QTPY_PIN_ON_GROUND || QTPY_PIN_JEWEL_REAR == QTPY_PIN_ON_GROUND || \
    QTPY_PIN_JEWEL_TOP == QTPY_PIN_ON_GROUND || QTPY_PIN_I2C_SDA == QTPY_PIN_ON_GROUND ||   \
    QTPY_PIN_I2C_SCL == QTPY_PIN_ON_GROUND || QTPY_PIN_OE == QTPY_PIN_ON_GROUND ||          \
    QTPY_PIN_RC == QTPY_PIN_ON_GROUND
#error "GPIO 8 sits on a ground pin of the Flthy BreakOut socket: no function may use it"
#endif
