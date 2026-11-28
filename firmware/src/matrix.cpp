// matrix.cpp - drive one row LOW at a time, read the columns with pull-ups.
// The diodes point column -> switch -> row, so a closed key pulls its column
// LOW while its row is driven LOW.
#include "matrix.h"

#include <Arduino.h>

namespace {
constexpr uint32_t DEBOUNCE_MS = 6;
constexpr uint32_t SETTLE_US = 30;  // let the row line settle before reading
}  // namespace

void Matrix::begin() {
  for (uint8_t r = 0; r < ROW_COUNT; r++) {
    pinMode(ROW_PINS[r], OUTPUT);
    digitalWrite(ROW_PINS[r], HIGH);  // idle: no diode conducts
  }
  for (uint8_t c = 0; c < COL_COUNT; c++) {
    pinMode(COL_PINS[c], INPUT_PULLUP);
  }
}

uint16_t Matrix::scan() {
  const uint32_t now = millis();
  uint16_t stableMask = 0;

  for (uint8_t r = 0; r < ROW_COUNT; r++) {
    digitalWrite(ROW_PINS[r], LOW);
    delayMicroseconds(SETTLE_US);

    for (uint8_t c = 0; c < COL_COUNT; c++) {
      const uint8_t idx = KEY_INDEX(r, c);
      KeyState &k = keys_[idx];
      const bool raw = (digitalRead(COL_PINS[c]) == LOW);

      if (raw != k.raw) {
        k.raw = raw;
        k.lastChange = now;
      } else if (raw != k.stable && (now - k.lastChange) >= DEBOUNCE_MS) {
        k.stable = raw;
      }

      if (k.stable) stableMask |= (uint16_t)1u << idx;
    }

    digitalWrite(ROW_PINS[r], HIGH);
  }

  return stableMask;
}
