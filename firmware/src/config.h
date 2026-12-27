// config.h - the whole user configuration: layers, key slots, knob, radio and
// display settings. Persisted as JSON on LittleFS so the web GUI can edit it.
#pragma once

#include <Arduino.h>
#include <stdint.h>

#include "board_pins.h"
#include "hid_keys.h"

#define MAX_LAYERS 6

struct KeySlot {
  uint8_t mod = 0;          // HID modifier bits, see MOD_*
  uint16_t code = KEY_NONE; // action code, see hid_keys.h
  char label[16] = "";      // optional display text; empty = derive from the key
};

struct Layer {
  char name[20] = "";
  KeySlot keys[KEY_COUNT];  // row-major, index = row * COL_COUNT + col
  KeySlot cw;               // knob clockwise
  KeySlot ccw;              // knob counter-clockwise
  KeySlot press;            // knob push
};

struct Config {
  char deviceName[24] = "MacroPad";
  char apSsid[24] = "MacroPad";
  char apPass[20] = "macropad";
  uint8_t brightness = 255;
  bool btEnabled = true;   // BLE HID is on by default
  uint8_t layerCount = 3;
  Layer layers[MAX_LAYERS];
};

namespace config {

// Mounts LittleFS and loads /config.json, writing the factory layout the first
// time the device boots.
void begin();

Config &get();

void save();
void loadDefaults();

// JSON for the web GUI (GET /api/config).
String asJson();

// Applies and saves a config posted by the GUI. Invalid or unknown entries are
// clamped/dropped rather than rejected, so a typo can never brick the pad.
bool applyJson(const uint8_t *data, size_t len);

}  // namespace config
