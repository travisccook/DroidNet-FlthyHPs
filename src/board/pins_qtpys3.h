// Pin map for the Adafruit QT Py ESP32-S3 (Adafruit #5700: 4 MB flash, 2 MB PSRAM) build of the Flthy HPs fork.
// Copyright (c) 2026 Travis Cook. SPDX-License-Identifier: MIT
//
// GPIO numbers are from the Arduino-ESP32 core's variants/adafruit_qtpy_esp32s3_n4r2/pins_arduino.h
// (identical to the no-PSRAM #5426 for every pin used here; the two need different builds all the same).
// Wiring diagram: docs/hardware/qtpy-esp32s3-pinout.html. None of these is a boot-strapping pin
// (those are 0, 3, 45 and 46 on the S3). To move to another board, change only this file.
//
// I2C to the PCA9685 uses the header SDA/SCL pins (GPIO 7/6), which are the core's default `Wire`
// pins, so main.cpp calls Wire.begin() with no arguments. The STEMMA QT plug is a separate bus
// (Wire1, GPIO 41/40) and is not used. The status LED is the onboard NeoPixel (PIN_NEOPIXEL, power
// on NEOPIXEL_POWER), both defined by the core's variant header.
#pragma once

#define QTPY_PIN_JEWEL_FRONT 18  // A0
#define QTPY_PIN_JEWEL_REAR  17  // A1
#define QTPY_PIN_JEWEL_TOP    9  // A2
#define QTPY_PIN_OE           8  // A3: PCA9685 output enable
#define QTPY_PIN_RC          16  // RX: optional RC receiver input
