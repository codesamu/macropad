// hid_keys.cpp - name table for every code the GUI and the display can show.
#include "hid_keys.h"

#include <stdio.h>
#include <string.h>

const HidKeyDef HID_KEY_TABLE[] = {
    {KEY_NONE, "-"},

    // letters
    {0x04, "A"}, {0x05, "B"}, {0x06, "C"}, {0x07, "D"}, {0x08, "E"},
    {0x09, "F"}, {0x0A, "G"}, {0x0B, "H"}, {0x0C, "I"}, {0x0D, "J"},
    {0x0E, "K"}, {0x0F, "L"}, {0x10, "M"}, {0x11, "N"}, {0x12, "O"},
    {0x13, "P"}, {0x14, "Q"}, {0x15, "R"}, {0x16, "S"}, {0x17, "T"},
    {0x18, "U"}, {0x19, "V"}, {0x1A, "W"}, {0x1B, "X"}, {0x1C, "Y"},
    {0x1D, "Z"},

    // digits
    {0x1E, "1"}, {0x1F, "2"}, {0x20, "3"}, {0x21, "4"}, {0x22, "5"},
    {0x23, "6"}, {0x24, "7"}, {0x25, "8"}, {0x26, "9"}, {0x27, "0"},

    // control and punctuation
    {0x28, "Enter"}, {0x29, "Esc"}, {0x2A, "Backspace"}, {0x2B, "Tab"},
    {0x2C, "Space"}, {0x2D, "-"}, {0x2E, "="}, {0x2F, "["}, {0x30, "]"},
    {0x31, "\\"}, {0x33, ";"}, {0x34, "'"}, {0x35, "`"}, {0x36, ","},
    {0x37, "."}, {0x38, "/"}, {0x39, "Caps Lock"},

    // function keys
    {0x3A, "F1"}, {0x3B, "F2"}, {0x3C, "F3"}, {0x3D, "F4"}, {0x3E, "F5"},
    {0x3F, "F6"}, {0x40, "F7"}, {0x41, "F8"}, {0x42, "F9"}, {0x43, "F10"},
    {0x44, "F11"}, {0x45, "F12"},

    // navigation and editing
    {0x46, "Print Screen"}, {0x47, "Scroll Lock"}, {0x48, "Pause"},
    {0x49, "Insert"}, {0x4A, "Home"}, {0x4B, "Page Up"}, {0x4C, "Delete"},
    {0x4D, "End"}, {0x4E, "Page Down"}, {0x4F, "Right"}, {0x50, "Left"},
    {0x51, "Down"}, {0x52, "Up"}, {0x53, "Num Lock"},

    // keypad
    {0x54, "KP /"}, {0x55, "KP *"}, {0x56, "KP -"}, {0x57, "KP +"},
    {0x58, "KP Enter"}, {0x59, "KP 1"}, {0x5A, "KP 2"}, {0x5B, "KP 3"},
    {0x5C, "KP 4"}, {0x5D, "KP 5"}, {0x5E, "KP 6"}, {0x5F, "KP 7"},
    {0x60, "KP 8"}, {0x61, "KP 9"}, {0x62, "KP 0"}, {0x63, "KP ."},
    {0x65, "Menu"}, {0x67, "KP ="},

    // modifiers as keys of their own
    {KEY_LCTRL, "L-Ctrl"}, {KEY_LSHIFT, "L-Shift"}, {KEY_LALT, "L-Alt"},
    {KEY_LGUI, "L-GUI"}, {KEY_RCTRL, "R-Ctrl"}, {KEY_RSHIFT, "R-Shift"},
    {KEY_RALT, "R-Alt"}, {KEY_RGUI, "R-GUI"},

    // media / consumer page
    {MEDIA_VOL_UP, "Vol +"}, {MEDIA_VOL_DN, "Vol -"}, {MEDIA_MUTE, "Mute"},
    {MEDIA_PLAY, "Play/Pause"}, {MEDIA_NEXT, "Next Track"},
    {MEDIA_PREV, "Prev Track"}, {MEDIA_STOP, "Stop"},
    {CONSUMER(0x006F), "Bright +"}, {CONSUMER(0x0070), "Bright -"},

    // layer actions
    {ACT_LAYER_DN, "Layer -"}, {ACT_LAYER_UP, "Layer +"},
    {ACT_LAYER(0), "Layer 1"}, {ACT_LAYER(1), "Layer 2"},
    {ACT_LAYER(2), "Layer 3"}, {ACT_LAYER(3), "Layer 4"},
    {ACT_LAYER(4), "Layer 5"}, {ACT_LAYER(5), "Layer 6"},
};

const size_t HID_KEY_TABLE_LEN = sizeof(HID_KEY_TABLE) / sizeof(HID_KEY_TABLE[0]);

const char *hidKeyName(uint16_t code) {
  for (size_t i = 0; i < HID_KEY_TABLE_LEN; i++) {
    if (HID_KEY_TABLE[i].code == code) return HID_KEY_TABLE[i].name;
  }
  return "?";
}

const char *hidKeyLabel(uint8_t mod, uint16_t code, char *buf, size_t bufLen) {
  if (code == KEY_NONE && mod == 0) {
    snprintf(buf, bufLen, "-");
    return buf;
  }

  // Single modifier gets a readable prefix, several get compact ones so the
  // label still fits a 80 px display cell.
  struct {
    uint8_t bit;
    const char *name;
  } static const MODS[] = {
      {MOD_LCTRL, "Ctrl"},  {MOD_RCTRL, "RCtrl"}, {MOD_LSHIFT, "Shift"},
      {MOD_RSHIFT, "RShift"}, {MOD_LALT, "Alt"},  {MOD_RALT, "RAlt"},
      {MOD_LGUI, "GUI"},    {MOD_RGUI, "RGUI"},
  };

  int modCount = 0;
  for (auto &m : MODS) {
    if (mod & m.bit) modCount++;
  }

  buf[0] = '\0';
  size_t used = 0;
  if (modCount > 0 && code != KEY_NONE) {
    for (auto &m : MODS) {
      if (!(mod & m.bit)) continue;
      const char *sep = (used == 0) ? "" : "+";
      int n = snprintf(buf + used, bufLen - used, "%s%s", sep, m.name);
      if (n > 0) used += (size_t)n;
      if (used >= bufLen) break;
    }
    if (used < bufLen - 1) {
      buf[used++] = '+';
      buf[used] = '\0';
    }
  }

  const char *name = hidKeyName(code);
  if (code == KEY_NONE) name = "";
  snprintf(buf + used, bufLen - used, "%s", name);
  if (buf[0] == '\0') snprintf(buf, bufLen, "-");
  return buf;
}
