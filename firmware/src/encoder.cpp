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
  lastA_ = digitalRead(ENC_A);
  pushRaw_ = pushStable_ = !digitalRead(ENC_SW);
}

int8_t Encoder::poll() {
  const bool a = digitalRead(ENC_A);
  const bool b = digitalRead(ENC_B);

  // Count on the A falling edge, direction from B. One quadrature period per
  // two detents, so this yields one count per detent on the EC11E18244AU.
  if (a != lastA_ && !a) {
    acc_ += b ? 1 : -1;
  }
  lastA_ = a;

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
