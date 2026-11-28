// encoder.h - EC11 quadrature + push switch, all three lines active LOW.
#pragma once

#include <stdint.h>

class Encoder {
 public:
  void begin();

  // Detents turned since the last call: positive = clockwise.
  // The board's EC11 gives one count per detent with A-falling-edge decoding.
  int8_t poll();

  // True exactly once per debounced press of the shaft.
  bool pushClicked();

 private:
  bool lastA_ = true;
  bool pushRaw_ = false;
  bool pushStable_ = false;
  uint32_t pushChange_ = 0;
  int8_t acc_ = 0;
};
