// main.cpp - the whole loop: scan keys, turn the knob, switch layers, show the
// current mode, send HID, serve the config GUI.
#include <Arduino.h>
#include <WiFi.h>

#include "board_pins.h"
#include "config.h"
#include "display.h"
#include "encoder.h"
#include "hid.h"
#include "hid_keys.h"
#include "matrix.h"
#include "webui.h"

namespace {

Matrix matrix;
Encoder encoder;

uint16_t lastMask = 0;
uint8_t currentLayer = 0;
uint8_t volume = 50;
bool lastBleState = false;

struct PendingTap {
  bool active = false;
  uint8_t mod = 0;
  uint16_t code = KEY_NONE;
  uint32_t releaseAt = 0;
};
PendingTap tap;

uint32_t lastScanMs = 0;
uint32_t lastEncoderMs = 0;
uint32_t lastStateMs = 0;
uint32_t lastBeatMs = 0;

const Layer &activeLayer() {
  const Config &cfg = config::get();
  const uint8_t idx = (currentLayer < cfg.layerCount) ? currentLayer : 0;
  return cfg.layers[idx];
}

void drawCurrent() {

  const Config &cfg = config::get();
  const uint8_t idx = (currentLayer < cfg.layerCount) ? currentLayer : 0;
  disp::drawLayer(idx, cfg.layers[idx].name, cfg.layers[idx].keys);
}

void applyLayer(uint8_t index) {
  const Config &cfg = config::get();
  if (cfg.layerCount == 0) return;
  if (index >= cfg.layerCount) index = cfg.layerCount - 1;

  // Never carry a held key across a layer change: its slot now means
  // something else.
  hid::releaseAll();
  tap.active = false;

  currentLayer = index;
  drawCurrent();
}

// Keep the on-screen volume honest without reading anything back from the
// host: HID only offers "volume up/down", so this is a local estimate.
void trackVolume(uint16_t code) {
  if (code == MEDIA_VOL_UP) {
    volume = (volume > 95) ? 100 : volume + 5;
  } else if (code == MEDIA_VOL_DN) {
    volume = (volume < 5) ? 0 : volume - 5;
  } else if (code == MEDIA_MUTE) {
    volume = (volume == 0) ? 50 : 0;
  } else {
    return;
  }
  disp::setVolume(volume);
}

// Momentary action: knob turns and knob clicks.
void actuate(const KeySlot &s) {
  if (s.code == KEY_NONE) return;

  if (IS_LAYER_ACT(s.code)) {
    if (s.code == ACT_LAYER_UP) {
      const uint8_t next = (currentLayer + 1 >= config::get().layerCount) ? 0 : currentLayer + 1;
      applyLayer(next);
    } else if (s.code == ACT_LAYER_DN) {
      const uint8_t prev =
          (currentLayer == 0) ? config::get().layerCount - 1 : currentLayer - 1;
      applyLayer(prev);
    } else {
      applyLayer((uint8_t)(s.code & 0x0F));
    }
    return;
  }

  if (IS_CONSUMER(s.code)) {
    hid::pulse(s.code, 30);
    trackVolume(s.code);
    return;
  }

  // Release a still-pending tap first: two fast detents must not leave the
  // first key stuck down.
  if (tap.active) {
    hid::release(tap.mod, tap.code);
    tap.active = false;
  }

  hid::press(s.mod, s.code);
  tap.active = true;
  tap.mod = s.mod;
  tap.code = s.code;
  tap.releaseAt = millis() + 25;
}

// Matrix key, press and release.
void fireKey(const KeySlot &s, bool pressed) {
  if (s.code == KEY_NONE) return;

  if (IS_LAYER_ACT(s.code)) {
    if (pressed) actuate(s);  // layer keys act on press only
    return;
  }

  if (IS_CONSUMER(s.code)) {
    if (pressed) {
      hid::press(s.mod, s.code);
      trackVolume(s.code);
    } else {
      hid::release(s.mod, s.code);
    }
    return;
  }

  if (pressed) {
    hid::press(s.mod, s.code);
  } else {
    hid::release(s.mod, s.code);
  }
}

void scanKeys() {
  const uint16_t mask = matrix.scan();
  const uint16_t changed = mask ^ lastMask;

  if (changed != 0) {
    const Layer &layer = activeLayer();
    for (uint8_t i = 0; i < KEY_COUNT; i++) {
      const uint16_t bit = (uint16_t)1u << i;
      if ((changed & bit) == 0) continue;
      const bool pressed = (mask & bit) != 0;
      disp::setKeyPressed(i, pressed);
      fireKey(layer.keys[i], pressed);
    }
    lastMask = mask;
  }
}

void pollEncoder() {
  const int8_t steps = encoder.poll();
  if (steps != 0) {
    Serial.printf("[enc] steps=%d\n", (int)steps);
    const Layer &layer = activeLayer();
    const KeySlot &s = (steps > 0) ? layer.cw : layer.ccw;
    int8_t count = (steps > 0) ? steps : (int8_t)-steps;
    if (count > 4) count = 4;  // a fast flick shouldn't block the loop
    for (int8_t i = 0; i < count; i++) actuate(s);
  }

  if (encoder.pushClicked()) {
    actuate(activeLayer().press);
  }
}

}  // namespace

void setup() {
  Serial.begin(115200);

  config::begin();
  matrix.begin();
  encoder.begin();

  const Config &cfg = config::get();
  disp::begin(cfg.brightness);
  disp::setBtEnabled(cfg.btEnabled);
  applyLayer(0);
  disp::setVolume(volume);

  // Bluetooth is on by default; it can be turned off from the web GUI.
  bool bleOk = false;
  if (cfg.btEnabled) {
    bleOk = hid::begin(cfg.deviceName);
    if (!bleOk) disp::toast("BLE start failed");
  }

  webui::begin();

  Serial.printf("[boot] BT %s, AP \"%s\" at %s, config \"%s\"\n",
                cfg.btEnabled ? (bleOk ? "advertising" : "FAILED") : "off",
                cfg.apSsid, WiFi.softAPIP().toString().c_str(), cfg.deviceName);
  Serial.printf("[web] captive portal on: every DNS name -> %s, GUI at http://%s/\n",
                WiFi.softAPIP().toString().c_str(), WiFi.softAPIP().toString().c_str());

#ifdef MACROPAD_DISPLAY_SELFTEST
  // Bring-up aid: build with -DMACROPAD_DISPLAY_SELFTEST=1 to walk every draw
  // path once (highlights, volume bar, toast, all layers) and prove the panel
  // and the loop survive it. Off by default.
  Serial.println("[test] display self-test start");
  for (uint8_t i = 0; i < KEY_COUNT; i++) {
    disp::setKeyPressed(i, true);
    delay(70);
  }
  for (uint8_t i = 0; i < KEY_COUNT; i++) {
    disp::setKeyPressed(i, false);
    delay(70);
  }
  for (uint8_t v = 0; v <= 100; v += 10) {
    disp::setVolume(v);
    delay(80);
  }
  disp::toast("self-test ok");
  disp::setBleConnected(true);
  for (uint8_t l = 0; l < cfg.layerCount; l++) {
    applyLayer(l);
    delay(400);
  }
  applyLayer(0);
  disp::setVolume(50);
  Serial.println("[test] display self-test done");
#endif
}

void loop() {
  const uint32_t now = millis();

  if (now - lastScanMs >= 1) {
    lastScanMs = now;
    scanKeys();
  }

  if (now - lastEncoderMs >= 1) {
    lastEncoderMs = now;
    pollEncoder();
  }

  if (tap.active && (int32_t)(now - tap.releaseAt) >= 0) {
    hid::release(tap.mod, tap.code);
    tap.active = false;
  }

  const int8_t requested = webui::takeLayerRequest();
  if (requested >= 0) applyLayer((uint8_t)requested);

  if (webui::takeConfigChanged()) {
    disp::setBrightness(config::get().brightness);
    if (currentLayer >= config::get().layerCount) applyLayer(0);
    else drawCurrent();
  }

  const bool bleNow = hid::connected();
  if (bleNow != lastBleState) {
    lastBleState = bleNow;
    disp::setBleConnected(bleNow);
  }

  if (now - lastStateMs >= 500) {
    lastStateMs = now;
    webui::setState(currentLayer, bleNow);
  }

  // Heartbeat so bring-up over USB shows the loop is alive.
  if (now - lastBeatMs >= 5000) {
    lastBeatMs = now;
    Serial.printf("[beat] layer=%u ble=%d heap=%u\n", currentLayer, (int)bleNow,
                  (unsigned)ESP.getFreeHeap());
  }

  hid::tick();
  disp::tick();
  webui::tick();
}
