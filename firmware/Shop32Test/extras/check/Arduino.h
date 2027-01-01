#pragma once
// Minimal pin, time and serial substitutes. Host checks only.
#include <cassert>
#include <cstdint>
#include <cstdio>
#include <string>
#include <vector>
constexpr int HIGH=1, LOW=0, INPUT_PULLUP=2, OUTPUT=3;
uint32_t tick = 0;
uint32_t millis() { return tick; }
void delay(uint32_t n) { tick += n; }
int runPin = -1, buttonPin = -1, runOut = -1, buttonLevel = HIGH;
void pinMode(int p, int mode) {
  if (mode == OUTPUT) runPin = p;
  if (mode == INPUT_PULLUP) buttonPin = p;
}
void digitalWrite(int p, int val) { assert(p == runPin); runOut = val; }
int digitalRead(int p) { assert(p == buttonPin); return buttonLevel; }
struct FakeSerial {
  std::string input;
  void begin(int baud) { assert(baud == 115200); }
  void println(const char *) {}
  void printf(const char *, ...) {}
  int read() {
    if (input.empty()) return -1;
    int c = input.front();
    input.erase(0,1);
    return c;
  }
} Serial;
