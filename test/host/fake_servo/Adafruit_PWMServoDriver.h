// Records the pulses SlowServo writes (test_slow_servo.cpp).
#pragma once
#include <cstdint>
#include <cstdlib>
#include <vector>
struct Adafruit_PWMServoDriver {
  std::vector<int> sent;
  void setPWM(uint8_t, uint16_t, uint16_t off) { sent.push_back(off); }
};
unsigned long millis();
