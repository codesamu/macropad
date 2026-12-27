// Arduino.h - minimal host stand-in for the parts display.cpp touches.
#pragma once

#include <stdarg.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "emu.h"

#define OUTPUT 0x03
#define INPUT 0x01
#define INPUT_PULLUP 0x05
#define HIGH 0x1
#define LOW 0x0

// config.h declares `String asJson();`; display.cpp never uses String.
class String {
 public:
  String() {}
  const char *c_str() const { return ""; }
};

inline uint32_t millis() { return emu::clock_ms; }
inline void delay(uint32_t ms) { emu::clock_ms += ms; }
inline void pinMode(int, int) {}
inline void digitalWrite(int, int) {}
inline void ledcAttach(int, int, int) {}
inline void ledcWrite(int, int) {}

struct EmuSerial {
  void begin(unsigned long) {}
  void printf(const char *, ...) {}
  void print(const char *) {}
  void println(const char *) {}
};

inline EmuSerial Serial;
