// The ESP32 build's first servo move goes straight to its target: it never starts from stock's 150 ticks (about
// 680 us), below every calibrated position. Copyright (c) 2026 Travis Cook. SPDX-License-Identifier: MIT
#define ARDUINO_ARCH_ESP32
#include "../../lib/Servos/SlowServo.cpp"
#include <cstdio>
static unsigned long g_now = 1000;
unsigned long millis() { return g_now; }
static int g_fail = 0, g_total = 0;
#define CHECK(cond) do { g_total++; if(!(cond)){ g_fail++; printf("FAIL %s:%d  %s\n", __FILE__, __LINE__, #cond);} } while(0)
int main() {
  Adafruit_PWMServoDriver pwm; SlowServo s; s.setPwmNu(&pwm, 0);
  for (int i = 0; i < 50; i++) s.move(++g_now);
  CHECK(pwm.sent.empty());                              // nothing is written before the first move
  s.moveTo(300, s.currentPos(), 319);
  for (int i = 0; i < 400; i++) s.move(++g_now);
  CHECK(!pwm.sent.empty());
  for (int v : pwm.sent) CHECK(v == 319);
  pwm.sent.clear();
  s.moveTo(300, s.currentPos(), 400);                   // later moves glide from where the servo is
  for (int i = 0; i < 400; i++) s.move(++g_now);
  CHECK(pwm.sent.size() > 5 && pwm.sent.front() == 319 && pwm.sent.back() == 400);
  for (size_t i = 1; i < pwm.sent.size(); i++) CHECK(pwm.sent[i] >= pwm.sent[i - 1]);
  printf("slow servo: %d/%d checks passed\n", g_total - g_fail, g_total);
  return g_fail ? 1 : 0;
}
