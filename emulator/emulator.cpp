// emulator.cpp - host binary that compiles the real firmware/src/display.cpp
// against the stubs in emulator/stubs and writes the panel as raw RGB888
// (172 x 320 x 3 bytes) to stdout. serve.py wraps this into PNG frames and
// drives it from the browser UI.
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "config.h"
#include "display.h"
#include "emu.h"
#include "hid_keys.h"

namespace emu {
uint16_t fb[PANEL_H][PANEL_W];
uint32_t clock_ms = 0;
}  // namespace emu

namespace {

KeySlot parseSlot(const char *s) {
  KeySlot k;
  k.mod = 0;
  k.code = KEY_NONE;
  const char *colon = strchr(s, ':');
  if (colon != nullptr) {
    k.mod = (uint8_t)strtol(s, nullptr, 0);
    k.code = (uint16_t)strtol(colon + 1, nullptr, 0);
    const char *colon2 = strchr(colon + 1, ':');
    if (colon2 != nullptr) snprintf(k.label, sizeof(k.label), "%s", colon2 + 1);
  } else {
    k.code = (uint16_t)strtol(s, nullptr, 0);
  }
  return k;
}

}  // namespace

int main(int argc, char **argv) {
  int layer = 0;
  const char *name = "Layer";
  KeySlot keys[KEY_COUNT];
  for (int i = 0; i < KEY_COUNT; i++) {
    keys[i].mod = 0;
    keys[i].code = KEY_NONE;
  }
  const char *pressed = "";
  int volume = 50;
  int bt = 0;
  int ble = 0;
  const char *toast = "";
  bool raw = false;

  for (int i = 1; i < argc; i++) {
    const char *a = argv[i];
    auto next = [&]() -> const char * { return (i + 1 < argc) ? argv[++i] : ""; };
    if (!strcmp(a, "--layer")) {
      layer = atoi(next());
    } else if (!strcmp(a, "--name")) {
      name = next();
    } else if (!strcmp(a, "--keys")) {
      char buf[2048];
      snprintf(buf, sizeof(buf), "%s", next());
      int idx = 0;
      char *save = nullptr;
      for (char *tok = strtok_r(buf, ",", &save); tok != nullptr && idx < KEY_COUNT;
           tok = strtok_r(nullptr, ",", &save)) {
        keys[idx++] = parseSlot(tok);
      }
    } else if (!strcmp(a, "--pressed")) {
      pressed = next();
    } else if (!strcmp(a, "--volume")) {
      volume = atoi(next());
    } else if (!strcmp(a, "--bt")) {
      bt = atoi(next());
    } else if (!strcmp(a, "--ble")) {
      ble = atoi(next());
    } else if (!strcmp(a, "--toast")) {
      toast = next();
    } else if (!strcmp(a, "--raw")) {
      raw = true;
    }
  }

  disp::begin(255);
  disp::drawLayer((uint8_t)layer, name, keys);
  disp::setBtEnabled(bt != 0);
  disp::setBleConnected(ble != 0);
  if (volume < 0) volume = 0;
  if (volume > 100) volume = 100;
  disp::setVolume((uint8_t)volume);

  if (pressed[0] != '\0') {
    char buf[256];
    snprintf(buf, sizeof(buf), "%s", pressed);
    char *save = nullptr;
    for (char *tok = strtok_r(buf, ",", &save); tok != nullptr;
         tok = strtok_r(nullptr, ",", &save)) {
      const int idx = atoi(tok);
      if (idx >= 0 && idx < KEY_COUNT) disp::setKeyPressed((uint8_t)idx, true);
    }
  }

  // millis() starts at 0 in the emulator, so a toast stays visible until the
  // frame is rendered (serve.py expires it itself).
  emu::clock_ms = 0;
  if (toast[0] != '\0') disp::toast(toast);

  if (raw) {
    for (int y = 0; y < emu::PANEL_H; y++) {
      for (int x = 0; x < emu::PANEL_W; x++) {
        const uint16_t c = emu::fb[y][x];
        const uint8_t px[3] = {
            (uint8_t)(((c >> 11) & 0x1F) * 255 / 31),
            (uint8_t)(((c >> 5) & 0x3F) * 255 / 63),
            (uint8_t)((c & 0x1F) * 255 / 31),
        };
        fwrite(px, 1, 3, stdout);
      }
    }
  }

  return 0;
}
