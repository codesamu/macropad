// matrix.h - debounced 3x4 key matrix scan.
#pragma once

#include <stdint.h>

#include "board_pins.h"

class Matrix {
 public:
  void begin();

  // Scans all rows, debounces, and returns a 12-bit mask of the keys that are
  // stably pressed. Bit position is KEY_INDEX(row, col). Call every ~1 ms.
  uint16_t scan();

 private:
  struct KeyState {
    bool raw = false;
    bool stable = false;
    uint32_t lastChange = 0;
  };

  KeyState keys_[KEY_COUNT];
};
