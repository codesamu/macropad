// hid.h - BLE HID keyboard + media keys.
//
// The ESP32-C6 has no USB-OTG, only USB Serial/JTAG, so the pad talks to the
// host as a Bluetooth Low Energy keyboard.
#pragma once

#include <stdint.h>

namespace hid {

bool begin(const char *deviceName);
bool connected();
bool capsLock();

void press(uint8_t mod, uint16_t code);
void release(uint8_t mod, uint16_t code);
void releaseAll();

// One short media-key burst (ignores keyboard codes).
void pulse(uint16_t code, uint16_t ms);

// Call from loop(): releases finished media bursts.
void tick();

}  // namespace hid
