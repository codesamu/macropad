// webui.h - the configuration GUI: a WiFi access point serving a small web app.
#pragma once

#include <stdint.h>

namespace webui {

// Brings up the AP "MacroPad-Setup" and the HTTP server. Call after config::begin().
void begin();

// Call from loop().
void tick();

// Layer the browser asked to switch to, or -1.
int8_t takeLayerRequest();

// True once after the browser saved a new config.
bool takeConfigChanged();

// Live values for GET /api/state.
void setState(uint8_t layerIndex, bool bleConnected);

}  // namespace webui
