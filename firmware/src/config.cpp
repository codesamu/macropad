// config.cpp - factory layout + JSON persistence.
#include "config.h"

#include <ArduinoJson.h>
#include <LittleFS.h>

#include <string.h>

namespace {

constexpr const char *CONFIG_PATH = "/config.json";

Config cfg;

KeySlot slot(uint8_t mod, uint16_t code) {
  KeySlot s;
  s.mod = mod;
  s.code = code;
  return s;
}

// Only codes the firmware knows reach the keymap: anything else becomes
// "nothing" instead of a key that silently does the wrong thing.
uint16_t sanitizeCode(uint16_t code) {
  if (code == KEY_NONE) return KEY_NONE;
  for (size_t i = 0; i < HID_KEY_TABLE_LEN; i++) {
    if (HID_KEY_TABLE[i].code == code) return code;
  }
  return KEY_NONE;
}

void copyName(char *dst, size_t dstLen, const char *src) {
  if (src == nullptr) src = "";
  strncpy(dst, src, dstLen - 1);
  dst[dstLen - 1] = '\0';
}

KeySlot parseSlot(JsonVariantConst v) {
  KeySlot s;
  if (v.is<JsonObjectConst>()) {
    s.mod = (uint8_t)(v["m"] | 0);
    s.code = sanitizeCode((uint16_t)(v["k"] | 0));
    copyName(s.label, sizeof(s.label), v["l"] | "");
  }
  return s;
}

void writeSlot(JsonObject parent, const char *key, const KeySlot &s) {
  JsonObject o = parent[key].to<JsonObject>();
  o["m"] = s.mod;
  o["k"] = s.code;
  if (s.label[0] != '\0') o["l"] = s.label;
}

// A key with a display label ("Wire") in place of the key name ("W").
KeySlot slotLabeled(uint8_t mod, uint16_t code, const char *label) {
  KeySlot s = slot(mod, code);
  copyName(s.label, sizeof(s.label), label);
  return s;
}

void setLayer(Layer &l, const char *name, const KeySlot *keys) {
  copyName(l.name, sizeof(l.name), name);
  for (uint8_t i = 0; i < KEY_COUNT; i++) l.keys[i] = keys[i];
  l.cw = slot(0, MEDIA_VOL_UP);
  l.ccw = slot(0, MEDIA_VOL_DN);
  l.press = slot(0, MEDIA_MUTE);
}

}  // namespace

void config::loadDefaults() {
  // Shared knobs: the encoder always drives the host volume, on every layer.
  memset(&cfg, 0, sizeof(cfg));
  copyName(cfg.deviceName, sizeof(cfg.deviceName), "MacroPad");
  copyName(cfg.apSsid, sizeof(cfg.apSsid), "MacroPad-Setup");
  copyName(cfg.apPass, sizeof(cfg.apPass), "macropad");
  cfg.brightness = 150;  // dimmer: the backlight runs cooler
  cfg.btEnabled = true;
  cfg.layerCount = 3;

  // --------------------------------------------------------------- media ---
  // Layer 1.
  const KeySlot media[KEY_COUNT] = {
      slot(0, MEDIA_VOL_DN), slot(0, MEDIA_VOL_UP), slot(0, MEDIA_MUTE),
      slot(0, MEDIA_PLAY), slot(0, MEDIA_PREV), slot(0, MEDIA_NEXT),
      slot(0, MEDIA_STOP), slot(0, CONSUMER(0x006F)),
      slot(0, CONSUMER(0x0070)), slot(0, KEY_ESC),
      slot(0, ACT_LAYER_DN), slot(0, ACT_LAYER_UP),
  };
  setLayer(cfg.layers[1], "Media", media);

  // ------------------------------------------------------------- desktop ---
  // Layer 0, the default at boot. Row 1 holds the Zones window shortcuts.
  // A Magic Mouse handles desktop switching, Mission Control and App Exposé
  // by swipe, so the Cmd + arrow keys are not here.
  const KeySlot desktop[KEY_COUNT] = {
      slotLabeled(MOD_LCTRL | MOD_LALT, KEY_F, "Full Screen"),
      slotLabeled(MOD_LCTRL | MOD_LALT, KEY_5, "Triple Split"),
      slotLabeled(MOD_LCTRL | MOD_LALT, KEY_4, "Quad Split"),
      slotLabeled(MOD_LCTRL | MOD_LALT, KEY_Z, "Zones"),
      slot(MOD_LGUI, KEY_TAB), slot(MOD_LALT, KEY_SPACE),
      slot(MOD_LGUI, KEY_W), slotLabeled(MOD_LCTRL, KEY_SPACE, "Lang"),
      slot(MOD_LGUI, KEY_C), slot(MOD_LGUI, KEY_V),
      slot(0, ACT_LAYER_DN), slot(0, ACT_LAYER_UP),
  };
  setLayer(cfg.layers[0], "Desktop", desktop);

  // ---------------------------------------------------------------- kicad ---
  // Layer 2. PCB and schematic tools on one layer, labelled with what they
  // do. Last two keys of the bottom row are the layer shifter, so you can
  // always get back.
  const KeySlot kicad[KEY_COUNT] = {
      slotLabeled(0, KEY_W, "Wire"),
      slotLabeled(0, KEY_L, "Label"),
      slotLabeled(MOD_LCTRL, KEY_L, "Global Label"),
      slotLabeled(0, KEY_H, "Hier Label"),
      slotLabeled(0, KEY_J, "Net Join"),
      slotLabeled(0, KEY_Q, "No Conn"),
      slotLabeled(0, KEY_V, "Via"),
      slotLabeled(0, KEY_X, "Route"),
      slotLabeled(0, KEY_F, "Flip"),
      slotLabeled(0, KEY_B, "Fill Zones"),
      slot(0, ACT_LAYER_DN), slot(0, ACT_LAYER_UP),
  };
  setLayer(cfg.layers[2], "KiCad", kicad);
}

void config::begin() {
  if (!LittleFS.begin(true)) {
    loadDefaults();
    return;
  }

  File f = LittleFS.open(CONFIG_PATH, "r");
  if (!f) {
    loadDefaults();
    save();
    return;
  }

  // Read into a buffer and go through the same validated path the GUI uses.
  String body = f.readString();
  f.close();
  if (body.isEmpty() || !applyJson((const uint8_t *)body.c_str(), body.length())) {
    loadDefaults();
    save();
  }
}

Config &config::get() { return cfg; }

String config::asJson() {
  JsonDocument doc;
  doc["name"] = cfg.deviceName;
  doc["brightness"] = cfg.brightness;
  doc["bt"] = cfg.btEnabled;
  doc["apSsid"] = cfg.apSsid;

  JsonArray layers = doc["layers"].to<JsonArray>();
  for (uint8_t i = 0; i < cfg.layerCount; i++) {
    const Layer &l = cfg.layers[i];
    JsonObject o = layers.add<JsonObject>();
    o["name"] = l.name;

    JsonArray keys = o["keys"].to<JsonArray>();
    for (uint8_t k = 0; k < KEY_COUNT; k++) {
      JsonObject ks = keys.add<JsonObject>();
      ks["m"] = l.keys[k].mod;
      ks["k"] = l.keys[k].code;
      if (l.keys[k].label[0] != '\0') ks["l"] = l.keys[k].label;
    }

    JsonObject knob = o["knob"].to<JsonObject>();
    writeSlot(knob, "cw", l.cw);
    writeSlot(knob, "ccw", l.ccw);
    writeSlot(knob, "press", l.press);
  }

  String out;
  serializeJson(doc, out);
  return out;
}

bool config::applyJson(const uint8_t *data, size_t len) {
  JsonDocument doc;
  if (deserializeJson(doc, data, len) != DeserializationError::Ok) return false;

  Config next;
  memset(&next, 0, sizeof(next));
  copyName(next.deviceName, sizeof(next.deviceName), doc["name"] | "MacroPad");
  copyName(next.apSsid, sizeof(next.apSsid), doc["apSsid"] | "MacroPad-Setup");
  copyName(next.apPass, sizeof(next.apPass), cfg.apPass);  // not editable via JSON yet
  int bright = doc["brightness"] | 150;
  next.brightness = (uint8_t)constrain(bright, 10, 255);
  next.btEnabled = doc["bt"] | true;

  JsonArray layers = doc["layers"];
  uint8_t count = 0;
  for (JsonObject l : layers) {
    if (count >= MAX_LAYERS) break;
    Layer &dst = next.layers[count];

    const char *n = l["name"] | "";
    if (n[0] == '\0') snprintf(dst.name, sizeof(dst.name), "Layer %u", count + 1);
    else copyName(dst.name, sizeof(dst.name), n);

    uint8_t i = 0;
    JsonArray keys = l["keys"].as<JsonArray>();
    for (JsonObject k : keys) {
      if (i >= KEY_COUNT) break;
      dst.keys[i++] = parseSlot(k);
    }

    JsonObject knob = l["knob"];
    dst.cw = parseSlot(knob["cw"]);
    dst.ccw = parseSlot(knob["ccw"]);
    dst.press = parseSlot(knob["press"]);
    count++;
  }

  if (count == 0) return false;  // never accept a config without layers

  next.layerCount = count;
  cfg = next;
  save();
  return true;
}

void config::save() {
  File f = LittleFS.open(CONFIG_PATH, "w");
  if (!f) return;
  f.print(asJson());
  f.close();
}
