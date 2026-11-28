// display.h - the 320x172 landscape UI drawn on the module's 1.47" panel.
#pragma once

#include <stdint.h>

#include "config.h"

namespace disp {

void begin(uint8_t brightness);
void setBrightness(uint8_t brightness);

// Full repaint: header with the layer name, the 4x3 grid of key labels.
void drawLayer(uint8_t layerIndex, const char *layerName, const KeySlot *keys);

void setKeyPressed(uint8_t index, bool pressed);
void setBtEnabled(bool enabled);
void setBleConnected(bool connected);
void setVolume(uint8_t percent);

// Short message in the header, e.g. "BLE start failed".
void toast(const char *text);
void tick();

}  // namespace disp
