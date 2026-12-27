#include "encoder.h"

#include <Arduino.h>

#include "board_pins.h"

namespace {
constexpr uint32_t PUSH_DEBOUNCE_MS = 8;
}

void Encoder::begin() {
  pinMode(ENC_A, INPUT_PULLUP);
  pinMode(ENC_B, INPUT_PULLUP);
  pinMode(ENC_SW, INPUT_PULLUP);
  const uint8_t a = digitalRead(ENC_A);
  const uint8_t b = digitalRead(ENC_B);
  lastState_ = (uint8_t)((a << 1) | b);
  pushRaw_ = pushStable_ = !digitalRead(ENC_SW);
}

int8_t Encoder::poll() {
  const uint8_t a = digitalRead(ENC_A);
  const uint8_t b = digitalRead(ENC_B);
  const uint8_t state = (uint8_t)((a << 1) | b);

  if (state != lastState_) {
    // Gray-code full-step table for the EC11E18244AU (18 pulses /
    // 36 detents): each detent is one edge, so every valid edge is one
    // count. Invalid transitions (both lines changed at once) are ignored.
    static const int8_t STEP[16] = {
        0, -1, +1, 0,
        +1, 0, 0, -1,
        -1, 0, 0, +1,
        0, +1, -1, 0,
    };
    acc_ += STEP[(lastState_ << 2) | state];
    lastState_ = state;
  }

  const int8_t out = acc_;
  acc_ = 0;
  return out;
}

bool Encoder::pushClicked() {
  const bool raw = !digitalRead(ENC_SW);
  const uint32_t now = millis();

  if (raw != pushRaw_) {
    pushRaw_ = raw;
    pushChange_ = now;
  }

  if (pushRaw_ != pushStable_ && (now - pushChange_) >= PUSH_DEBOUNCE_MS) {
    pushStable_ = pushRaw_;
    return pushStable_;  // report the press, not the release
  }
  return false;
}
