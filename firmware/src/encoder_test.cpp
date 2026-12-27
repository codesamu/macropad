// encoder_test.cpp - standalone bring-up test for the EC11 encoder.
//
// Build and flash with:  pio run -e enctest -t upload
// Then open the serial console at 115200 and turn / press the knob.
// Every level change on any free header pin prints one line, so if the
// encoder is wired to different GPIOs than expected it shows here.
// This does not load the config, display or BLE.
#include <Arduino.h>

#include "board_pins.h"
#include "encoder.h"

namespace {

Encoder encoder;

// Every header GPIO we can safely watch. 12/13 are USB D-/D+ and must not be
// touched or the serial console dies.
const uint8_t WATCH_PINS[] = {
    0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 14, 15, 16, 17, 18, 19, 20, 21, 22, 23,
};
constexpr uint8_t WATCH_COUNT = sizeof(WATCH_PINS) / sizeof(WATCH_PINS[0]);
uint8_t lastLevel[WATCH_COUNT];

uint32_t lastPollMs = 0;
uint32_t lastBeatMs = 0;
uint32_t changes = 0;
int32_t totalSteps = 0;

}  // namespace

void setup() {
  Serial.begin(115200);
  delay(500);

  for (uint8_t i = 0; i < WATCH_COUNT; i++) {
    pinMode(WATCH_PINS[i], INPUT_PULLUP);
  }
  encoder.begin();
  delay(5);

  for (uint8_t i = 0; i < WATCH_COUNT; i++) {
    lastLevel[i] = digitalRead(WATCH_PINS[i]);
  }

  Serial.println();
  Serial.printf("[enctest] expected A=IO%d B=IO%d SW=IO%d, watching %u header pins\n",
                ENC_A, ENC_B, ENC_SW, WATCH_COUNT);
  for (uint8_t i = 0; i < WATCH_COUNT; i++) {
    Serial.printf("[enctest] IO%-2u = %u\n", WATCH_PINS[i], lastLevel[i]);
  }
  Serial.println("[enctest] ready: turn the knob and press it");
}

void loop() {
  const uint32_t now = millis();

  if (now - lastPollMs >= 1) {
    lastPollMs = now;

    for (uint8_t i = 0; i < WATCH_COUNT; i++) {
      const uint8_t level = digitalRead(WATCH_PINS[i]);
      if (level != lastLevel[i]) {
        Serial.printf("[scan] t=%lu IO%u %u->%u\n", (unsigned long)now, WATCH_PINS[i],
                      lastLevel[i], level);
        lastLevel[i] = level;
        changes++;
      }
    }

    const int steps = encoder.poll();
    if (steps != 0) {
      totalSteps += steps;
      Serial.printf("[enc] t=%lu step=%d total=%ld\n", (unsigned long)now, steps,
                    (long)totalSteps);
    }
  }

  if (now - lastBeatMs >= 2000) {
    lastBeatMs = now;
    Serial.printf("[enctest] idle A=%u B=%u SW=%u changes=%lu steps=%ld\n",
                  digitalRead(ENC_A), digitalRead(ENC_B), digitalRead(ENC_SW),
                  (unsigned long)changes, (long)totalSteps);
  }
}
