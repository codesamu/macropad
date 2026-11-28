// hid_keys.h - the 16-bit "action code" model shared by the keymap, the
// display and the web config GUI.
//
//   0x0000          nothing
//   0x0004..0x00E7  USB HID keyboard usage (page 0x07)
//   0x1000 | usage  USB HID consumer usage (page 0x0C) - volume, media, ...
//   0x2000 | n      switch to layer n
//   0x2100          next layer ("layer up")
//   0x2200          previous layer ("layer down")
#pragma once

#include <stddef.h>
#include <stdint.h>

#define KEY_NONE     0x0000u
#define CONSUMER(u)  (0x1000u | (uint16_t)(u))
#define ACT_LAYER(n) (0x2000u | (uint16_t)(n))
#define ACT_LAYER_UP 0x2100u
#define ACT_LAYER_DN 0x2200u

#define IS_CONSUMER(c)  (((c) & 0xF000u) == 0x1000u)
#define IS_LAYER_ACT(c) (((c) & 0xF000u) == 0x2000u)
#define IS_MODIFIER(c)  ((c) >= 0xE0u && (c) <= 0xE7u)

// HID boot-keyboard modifier bits.
#define MOD_LCTRL  0x01
#define MOD_LSHIFT 0x02
#define MOD_LALT   0x04
#define MOD_LGUI   0x08
#define MOD_RCTRL  0x10
#define MOD_RSHIFT 0x20
#define MOD_RALT   0x40
#define MOD_RGUI   0x80

// Keyboard usages used by the default layouts.
enum : uint16_t {
  KEY_A = 0x04, KEY_B, KEY_C, KEY_D, KEY_E, KEY_F, KEY_G, KEY_H, KEY_I,
  KEY_J, KEY_K, KEY_L, KEY_M, KEY_N, KEY_O, KEY_P, KEY_Q, KEY_R, KEY_S,
  KEY_T, KEY_U, KEY_V, KEY_W, KEY_X, KEY_Y, KEY_Z,
  KEY_1 = 0x1E, KEY_2, KEY_3, KEY_4, KEY_5, KEY_6, KEY_7, KEY_8, KEY_9,
  KEY_0 = 0x27,
  KEY_ENTER = 0x28, KEY_ESC, KEY_BACKSPACE, KEY_TAB, KEY_SPACE,
  KEY_MINUS, KEY_EQUAL, KEY_LBRACKET, KEY_RBRACKET, KEY_BACKSLASH,
  KEY_SEMICOLON = 0x33, KEY_QUOTE, KEY_GRAVE, KEY_COMMA, KEY_PERIOD,
  KEY_SLASH, KEY_CAPSLOCK,
  KEY_F1 = 0x3A, KEY_F2, KEY_F3, KEY_F4, KEY_F5, KEY_F6, KEY_F7, KEY_F8,
  KEY_F9, KEY_F10, KEY_F11, KEY_F12,
  KEY_PRTSC = 0x46, KEY_SCRLK, KEY_PAUSE, KEY_INSERT, KEY_HOME, KEY_PGUP,
  KEY_DELETE, KEY_END, KEY_PGDN, KEY_RIGHT, KEY_LEFT, KEY_DOWN, KEY_UP,
  KEY_NUMLOCK = 0x53,
  KEY_LCTRL = 0xE0, KEY_LSHIFT, KEY_LALT, KEY_LGUI,
  KEY_RCTRL, KEY_RSHIFT, KEY_RALT, KEY_RGUI
};

// Consumer usages used by the default layouts.
#define MEDIA_VOL_UP    CONSUMER(0x00E9)
#define MEDIA_VOL_DN    CONSUMER(0x00EA)
#define MEDIA_MUTE      CONSUMER(0x00E2)
#define MEDIA_PLAY      CONSUMER(0x00CD)
#define MEDIA_NEXT      CONSUMER(0x00B5)
#define MEDIA_PREV      CONSUMER(0x00B6)
#define MEDIA_STOP      CONSUMER(0x00B7)

struct HidKeyDef {
  uint16_t code;
  const char *name;
};

extern const HidKeyDef HID_KEY_TABLE[];
extern const size_t HID_KEY_TABLE_LEN;

// Name of a code, or "?" when unknown.
const char *hidKeyName(uint16_t code);

// Label for a slot: modifiers in front of the key name ("Ctrl+Shift+Z").
// Returns buf.
const char *hidKeyLabel(uint8_t mod, uint16_t code, char *buf, size_t bufLen);
