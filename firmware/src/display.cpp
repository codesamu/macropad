// display.cpp - portrait panel (172 x 320), brutalist theme: black ground,
// white type and 2 px frames, one red accent (#FA0511), and a dark red spider
// lily watermark behind the key grid. The key grid keeps the pad's real shape:
// 4 columns across, 3 rows down. Shortcuts with a known icon draw the icon
// instead of the label.
#include "display.h"

#include <Adafruit_GFX.h>
#include <Adafruit_ST7789.h>
#include <Arduino.h>
#include <SPI.h>

#include <string.h>

#include "board_pins.h"
#include "hid_keys.h"
#include "label_font.h"
#include "lily.h"
#include "script_font.h"

namespace {

Adafruit_ST7789 tft(&SPI, LCD_CS, LCD_DC, LCD_RST);

constexpr int16_t W = 172;
constexpr int16_t H = 320;
constexpr int16_t HEADER_H = 54;
constexpr int16_t GRID_Y = 60;
constexpr int16_t FOOTER_Y = 268;

constexpr int16_t COL_W = W / COL_COUNT;                    // 43
constexpr int16_t ROW_H = (FOOTER_Y - GRID_Y) / ROW_COUNT;  // 69
constexpr int16_t BORDER = 2;
constexpr int16_t INNER_W = COL_W - 2 * BORDER;             // 39
constexpr int16_t LABEL_MAX_W = INNER_W - 2;                // 37, 1 px clear of the frame

constexpr uint16_t rgb565(uint8_t r, uint8_t g, uint8_t b) {
  return (uint16_t)(((r & 0xF8) << 8) | ((g & 0xFC) << 3) | (b >> 3));
}

constexpr uint16_t C_BLACK = rgb565(0, 0, 0);
constexpr uint16_t C_WHITE = rgb565(255, 255, 255);
constexpr uint16_t C_GREY = rgb565(150, 150, 150);
constexpr uint16_t C_RED = rgb565(250, 5, 17);  // #FA0511

// Sharpen 4-bit alpha to a hard edge: crisp 1-bit text with no grey blur.
inline uint8_t hardAlpha(uint8_t a) { return a >= 5 ? 15 : 0; }

// ---- icon set (14 x 14 bitmaps, drawn at 2x) -------------------------------
enum IconId : uint8_t {
  ICON_NONE = 0,
  ICON_ARROW_RIGHT, ICON_ARROW_LEFT, ICON_ARROW_UP, ICON_ARROW_DOWN,
  ICON_DESKTOP_RIGHT, ICON_DESKTOP_LEFT, ICON_MISSION, ICON_EXPOSE,
  ICON_ENTER,
  ICON_VOL_UP, ICON_VOL_DN, ICON_MUTE, ICON_PLAY, ICON_PREV, ICON_NEXT, ICON_STOP,
  ICON_BRIGHT_UP, ICON_BRIGHT_DN,
  ICON_LAYER_UP, ICON_LAYER_DN,
  ICON_FULLSCREEN, ICON_SPLIT3, ICON_SPLIT4, ICON_UNDO,
  ICON_SWITCH, ICON_SEARCH, ICON_CLOSE, ICON_QUIT, ICON_COPY, ICON_PASTE,
  ICON_TAG, ICON_NOCONN, ICON_VIA,
  ICON_COUNT
};

static const uint16_t ICON_BITS[ICON_COUNT][14] = {
    // ICON_NONE
    {0},
    // ARROW_RIGHT
    {0x0000, 0x0000, 0x0020, 0x0060, 0x01E0, 0x07E0, 0x1FFF, 0x1FFF, 0x07E0, 0x01E0, 0x0060, 0x0020, 0x0000, 0x0000},
    // ARROW_LEFT
    {0x0000, 0x0000, 0x0100, 0x0180, 0x01E0, 0x01F8, 0x3FFE, 0x3FFE, 0x01F8, 0x01E0, 0x0180, 0x0100, 0x0000, 0x0000},
    // ARROW_UP
    {0x00C0, 0x01E0, 0x03F0, 0x07F8, 0x0FFC, 0x0FFC, 0x1FFE, 0x00C0, 0x00C0, 0x00C0, 0x00C0, 0x00C0, 0x00C0, 0x00C0},
    // ARROW_DOWN
    {0x00C0, 0x00C0, 0x00C0, 0x00C0, 0x00C0, 0x00C0, 0x00C0, 0x1FFE, 0x0FFC, 0x0FFC, 0x07F8, 0x03F0, 0x01E0, 0x00C0},
    // DESKTOP_RIGHT
    {0x0000, 0x3FFF, 0x2001, 0x2041, 0x20C1, 0x21C1, 0x27FD, 0x27FD, 0x21C1, 0x20C1, 0x2041, 0x3FFF, 0x01E0, 0x07F8},
    // DESKTOP_LEFT
    {0x0000, 0x3FFF, 0x2001, 0x2081, 0x20C1, 0x20E1, 0x2FF9, 0x2FF9, 0x20E1, 0x20C1, 0x2081, 0x3FFF, 0x01E0, 0x07F8},
    // MISSION
    {0x0000, 0x0000, 0x1F3E, 0x1122, 0x1122, 0x1F3E, 0x0000, 0x0000, 0x1FFE, 0x1002, 0x1002, 0x1FFE, 0x0000, 0x0000},
    // EXPOSE
    {0x0000, 0x03FE, 0x0202, 0x0202, 0x1FF2, 0x1212, 0x1212, 0x1212, 0x13FE, 0x1010, 0x1010, 0x1FF0, 0x0000, 0x0000},
    // ENTER
    {0x0000, 0x0000, 0x0000, 0x0000, 0x1FF8, 0x1FF8, 0x1800, 0x1800, 0x1820, 0x1830, 0x183C, 0x1FFC, 0x1FF8, 0x0020},
    // VOL_UP
    {0x0000, 0x0000, 0x0640, 0x0660, 0x0670, 0x1FFE, 0x1FFF, 0x067F, 0x067E, 0x0670, 0x0660, 0x0040, 0x0000, 0x0000},
    // VOL_DN
    {0x0000, 0x0000, 0x0040, 0x0060, 0x0070, 0x3F7E, 0x3F7F, 0x007F, 0x007E, 0x0070, 0x0060, 0x0040, 0x0000, 0x0000},
    // MUTE
    {0x0000, 0x0000, 0x0040, 0x3360, 0x1E70, 0x0C7E, 0x1E7F, 0x337F, 0x007E, 0x0070, 0x0060, 0x0040, 0x0000, 0x0000},
    // PLAY
    {0x0000, 0x0000, 0x3601, 0x3603, 0x360F, 0x361F, 0x367F, 0x367F, 0x361F, 0x360F, 0x3603, 0x3601, 0x0000, 0x0000},
    // PREV
    {0x0000, 0x0000, 0x0803, 0x0C03, 0x0F03, 0x0FC3, 0x0FF3, 0x0FF3, 0x0FC3, 0x0F03, 0x0C03, 0x0803, 0x0000, 0x0000},
    // NEXT
    {0x0000, 0x0000, 0x3004, 0x300C, 0x303C, 0x30FC, 0x33FC, 0x33FC, 0x30FC, 0x303C, 0x300C, 0x3004, 0x0000, 0x0000},
    // STOP
    {0x0000, 0x0000, 0x0FFC, 0x0FFC, 0x0FFC, 0x0FFC, 0x0FFC, 0x0FFC, 0x0FFC, 0x0FFC, 0x0FFC, 0x0FFC, 0x0000, 0x0000},
    // BRIGHT_UP
    {0x0000, 0x1800, 0x1810, 0x1810, 0x3E00, 0x3E82, 0x1838, 0x187C, 0x19FF, 0x187C, 0x0038, 0x0082, 0x0010, 0x0010},
    // BRIGHT_DN
    {0x0000, 0x0000, 0x0010, 0x0010, 0x3E00, 0x3E82, 0x0038, 0x007C, 0x01FF, 0x007C, 0x0038, 0x0082, 0x0010, 0x0010},
    // LAYER_UP
    {0x1800, 0x3CFF, 0x3EFF, 0x3F00, 0x1800, 0x1800, 0x18FF, 0x18FF, 0x1800, 0x1800, 0x1800, 0x18FF, 0x18FF, 0x0000},
    // LAYER_DN
    {0x0000, 0x18FF, 0x18FF, 0x1800, 0x1800, 0x1800, 0x18FF, 0x18FF, 0x1800, 0x1800, 0x1800, 0x3CFF, 0x3EFF, 0x3F00},
    // FULLSCREEN
    {0x3807, 0x2001, 0x2001, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x2001, 0x2001, 0x2001, 0x3807},
    // SPLIT3
    {0x3FFF, 0x2221, 0x2221, 0x2221, 0x2221, 0x2221, 0x2221, 0x2221, 0x2221, 0x2221, 0x2221, 0x2221, 0x2221, 0x3FFF},
    // SPLIT4
    {0x3FFF, 0x2081, 0x2081, 0x2081, 0x2081, 0x2081, 0x2081, 0x3FFF, 0x2081, 0x2081, 0x2081, 0x2081, 0x2081, 0x3FFF},
    // UNDO
    {0x0000, 0x0000, 0x0000, 0x0010, 0x0008, 0x0FFC, 0x0808, 0x0810, 0x0800, 0x0800, 0x0FFC, 0x0000, 0x0000, 0x0000},
    // SWITCH
    {0x0000, 0x0000, 0x07F0, 0x0410, 0x0410, 0x04FE, 0x0482, 0x0E82, 0x0082, 0x0082, 0x0082, 0x00FE, 0x0000, 0x0000},
    // SEARCH
    {0x0000, 0x00F0, 0x0108, 0x0204, 0x0204, 0x0204, 0x0108, 0x00F0, 0x0180, 0x0300, 0x0600, 0x0C00, 0x0000, 0x0000},
    // CLOSE
    {0x0000, 0x1FFE, 0x1002, 0x1502, 0x1202, 0x1502, 0x1FFE, 0x1002, 0x1002, 0x1002, 0x1002, 0x1002, 0x1FFE, 0x0000},
    // QUIT
    {0x0000, 0x0000, 0x001E, 0x0002, 0x0202, 0x0602, 0x0E02, 0x1FFA, 0x1FFA, 0x0E02, 0x0602, 0x0202, 0x001E, 0x0000},
    // COPY
    {0x0000, 0x07F0, 0x0410, 0x0410, 0x04FE, 0x04BA, 0x0482, 0x0782, 0x00BA, 0x0082, 0x00BA, 0x00FE, 0x0000, 0x0000},
    // PASTE
    {0x0000, 0x00F0, 0x0108, 0x07FE, 0x0402, 0x05FA, 0x0402, 0x05FA, 0x0402, 0x05FA, 0x0402, 0x07FE, 0x0000, 0x0000},
    // TAG
    {0x0000, 0x0000, 0x07FE, 0x0C02, 0x181A, 0x381A, 0x1802, 0x0C02, 0x07FE, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000},
    // NOCONN
    {0x0000, 0x0000, 0x1806, 0x0C0C, 0x0618, 0x0330, 0x00C0, 0x00C0, 0x0330, 0x0618, 0x0C0C, 0x1806, 0x0000, 0x0000},
    // VIA
    {0x0000, 0x03F0, 0x0C0C, 0x1002, 0x1002, 0x1002, 0x1002, 0x1002, 0x1002, 0x1002, 0x1002, 0x0C0C, 0x03F0, 0x0000},
};

uint8_t iconFor(uint8_t mod, uint16_t code) {
  if (code == KEY_NONE) return ICON_NONE;
  if (code == ACT_LAYER_UP) return ICON_LAYER_UP;
  if (code == ACT_LAYER_DN) return ICON_LAYER_DN;

  if ((code & 0xF000) == 0x1000) {
    if (mod != 0) return ICON_NONE;
    switch (code) {
      case MEDIA_VOL_UP: return ICON_VOL_UP;
      case MEDIA_VOL_DN: return ICON_VOL_DN;
      case MEDIA_MUTE: return ICON_MUTE;
      case MEDIA_PLAY: return ICON_PLAY;
      case MEDIA_PREV: return ICON_PREV;
      case MEDIA_NEXT: return ICON_NEXT;
      case MEDIA_STOP: return ICON_STOP;
      case CONSUMER(0x006F): return ICON_BRIGHT_UP;
      case CONSUMER(0x0070): return ICON_BRIGHT_DN;
      default: return ICON_NONE;
    }
  }

  // Cmd shortcuts: app and window actions on Desktop.
  const bool cmd = (mod == MOD_LGUI || mod == MOD_RGUI);
  const bool ctrl = (mod == MOD_LCTRL || mod == MOD_RCTRL);
  if (cmd) {
    switch (code) {
      case KEY_TAB: return ICON_SWITCH;
      case KEY_SPACE: return ICON_SEARCH;
      case KEY_W: return ICON_CLOSE;
      case KEY_Q: return ICON_QUIT;
      case KEY_C: return ICON_COPY;
      case KEY_V: return ICON_PASTE;
      default: break;
    }
  }

  // Option + Space (macOS) opens the same launcher as the search icon.
  if (mod == MOD_LALT && code == KEY_SPACE) return ICON_SEARCH;

  // Cmd/Ctrl + arrow: desktop and window shortcuts.
  if (cmd || ctrl) {
    switch (code) {
      case KEY_LEFT: return ICON_DESKTOP_LEFT;
      case KEY_RIGHT: return ICON_DESKTOP_RIGHT;
      case KEY_UP: return ICON_MISSION;
      case KEY_DOWN: return ICON_EXPOSE;
      default: return ICON_NONE;
    }
  }

  if (mod == 0) {
    switch (code) {
      case KEY_LEFT: return ICON_ARROW_LEFT;
      case KEY_RIGHT: return ICON_ARROW_RIGHT;
      case KEY_UP: return ICON_ARROW_UP;
      case KEY_DOWN: return ICON_ARROW_DOWN;
      case KEY_ENTER: return ICON_ENTER;
      default: break;
    }
  }
  return ICON_NONE;
}

// Icons for keys that carry a label (the default Desktop and KiCad keys).
uint8_t iconForLabel(const char *label) {
  if (label == nullptr || label[0] == '\0') return ICON_NONE;
  struct {
    const char *text;
    uint8_t icon;
  } static const LABELS[] = {
      {"Full Screen", ICON_FULLSCREEN}, {"Triple Split", ICON_SPLIT3},
      {"Quad Split", ICON_SPLIT4},      {"Zones", ICON_UNDO},
      {"Label", ICON_TAG},              {"No Conn", ICON_NOCONN},
      {"Via", ICON_VIA},
  };
  for (const auto &e : LABELS) {
    if (strcmp(label, e.text) == 0) return e.icon;
  }
  return ICON_NONE;
}

KeySlot keys[KEY_COUNT];
bool pressed[KEY_COUNT] = {false};
char layerName[20] = "";
bool btEnabled = false;
bool bleConnected = false;
uint8_t volumePercent = 50;

char toastText[24] = "";
uint32_t toastUntil = 0;

void cellOrigin(uint8_t idx, int16_t &x, int16_t &y) {
  x = (int16_t)(idx % COL_COUNT) * COL_W;
  y = (int16_t)(GRID_Y + (idx / COL_COUNT) * ROW_H);
}

// Switzer label text: ink width and height for centering and wrapping.
void measureLabel(const char *text, int16_t &w, int16_t &h) {
  int16_t pen = 0, minX = 32767, maxX = -32768, minY = 32767, maxY = -32768;
  for (const char *p = text; *p; p++) {
    const uint8_t ch = (uint8_t)*p;
    if (ch < LABEL_FIRST || ch > LABEL_LAST) { pen += 5; continue; }
    const LabelGlyph &g = LABEL_GLYPHS[ch - LABEL_FIRST];
    if (g.w > 0 && g.h > 0) {
      const int16_t l = (int16_t)(pen + g.bx);
      const int16_t r = (int16_t)(l + g.w);
      const int16_t t = g.by;
      const int16_t b = (int16_t)(t + g.h);
      if (l < minX) minX = l;
      if (r > maxX) maxX = r;
      if (t < minY) minY = t;
      if (b > maxY) maxY = b;
    }
    pen += g.adv;
  }
  w = (minX == 32767) ? 0 : (int16_t)(maxX - minX);
  h = (minY == 32767) ? 0 : (int16_t)(maxY - minY);
}

int16_t labelWidth(const char *text) {
  int16_t w, h;
  measureLabel(text, w, h);
  return w;
}

// Draw Switzer text with its ink box's left/top at (left, top), hard edge.
void drawLabelInk(const char *text, int16_t left, int16_t top, uint16_t fg) {
  int16_t minX = 32767, minY = 32767;
  int16_t pen = 0;
  for (const char *p = text; *p; p++) {
    const uint8_t ch = (uint8_t)*p;
    if (ch < LABEL_FIRST || ch > LABEL_LAST) { pen += 5; continue; }
    const LabelGlyph &g = LABEL_GLYPHS[ch - LABEL_FIRST];
    if (g.w > 0 && g.h > 0) {
      if (pen + g.bx < minX) minX = (int16_t)(pen + g.bx);
      if (g.by < minY) minY = g.by;
    }
    pen += g.adv;
  }
  if (minX == 32767) return;

  int16_t x = (int16_t)(left - minX);
  const int16_t baseline = (int16_t)(top - minY);
  for (const char *p = text; *p; p++) {
    const uint8_t ch = (uint8_t)*p;
    if (ch < LABEL_FIRST || ch > LABEL_LAST) { x += 5; continue; }
    const LabelGlyph &g = LABEL_GLYPHS[ch - LABEL_FIRST];
    if (g.w > 0 && g.h > 0) {
      const int16_t gx = (int16_t)(x + g.bx);
      const int16_t gy = (int16_t)(baseline + g.by);
      const uint8_t rowBytes = (uint8_t)((g.w + 1) / 2);
      const uint8_t *bits = LABEL_BITS + g.off;
      for (uint8_t row = 0; row < g.h; row++) {
        const int16_t sy = (int16_t)(gy + row);
        if (sy < 0 || sy >= H) continue;
        const uint8_t *rowBits = bits + row * rowBytes;
        for (uint8_t col = 0; col < g.w; col++) {
          const uint8_t a = (rowBits[col >> 1] >> (4 - 4 * (col & 1))) & 0x0F;
          if (hardAlpha(a) == 0) continue;
          const int16_t sx = (int16_t)(gx + col);
          if (sx < 0 || sx >= W) continue;
          tft.fillRect(sx, sy, 1, 1, fg);
        }
      }
    }
    x += g.adv;
  }
}

// "Ctrl+Shift+Z" -> "Ctrl" / "Shift+Z"; prefers a natural break at '+' or a
// space where both lines fit, else hard-splits by width.
void splitLabel(const char *label, char *line1, size_t len1, char *line2, size_t len2) {
  line1[0] = '\0';
  line2[0] = '\0';

  const size_t len = strlen(label);
  if (labelWidth(label) <= LABEL_MAX_W) {
    snprintf(line1, len1, "%s", label);
    return;
  }

  for (size_t i = 1; i < len; i++) {
    if (label[i] != '+' && label[i] != ' ') continue;
    char a[32], b[32];
    size_t na = i;
    while (na > 0 && label[na - 1] == ' ') na--;
    size_t nb = i + 1;
    while (label[nb] == ' ') nb++;
    if (na == 0 || nb >= len) continue;
    snprintf(a, sizeof(a), "%.*s", (int)na, label);
    snprintf(b, sizeof(b), "%s", label + nb);
    if (labelWidth(a) <= LABEL_MAX_W && labelWidth(b) <= LABEL_MAX_W) {
      snprintf(line1, len1, "%.*s", (int)na, label);
      snprintf(line2, len2, "%s", label + nb);
      return;
    }
  }

  // No natural break fits both lines: hard-split by width.
  size_t cut = 1;
  for (size_t i = 1; i < len; i++) {
    char a[32];
    snprintf(a, sizeof(a), "%.*s", (int)i, label);
    if (labelWidth(a) <= LABEL_MAX_W) cut = i;
    else break;
  }
  snprintf(line1, len1, "%.*s", (int)cut, label);
  size_t rest = cut;
  while (rest < len && label[rest] == ' ') rest++;
  size_t take = 0;
  for (size_t i = rest + 1; i <= len; i++) {
    char b[32];
    snprintf(b, sizeof(b), "%.*s", (int)(i - rest), label + rest);
    if (labelWidth(b) <= LABEL_MAX_W) take = i - rest;
    else break;
  }
  snprintf(line2, len2, "%.*s", (int)take, label + rest);
}

void drawIcon(uint8_t icon, int16_t x, int16_t y, uint16_t color) {
  constexpr int16_t PX = 2;
  for (uint8_t row = 0; row < 14; row++) {
    const uint16_t bits = ICON_BITS[icon][row];
    for (uint8_t col = 0; col < 14; col++) {
      if (bits & (uint16_t)(1u << col)) {
        tft.fillRect(x + col * PX, y + row * PX, PX, PX, color);
      }
    }
  }
}

// Layer name in Akira Expanded (pre-rendered 21 px atlas in script_font.h,
// 4-bit alpha). The pen start shifts so the leftmost edge stays 8 px from the
// panel.
void drawScriptTitle(const char *text) {
  int16_t minX = 32767;
  int16_t pen = 0;
  for (const char *p = text; *p; p++) {
    if (*p < SCRIPT_FIRST || *p > SCRIPT_LAST) {
      pen += 6;
      continue;
    }
    const ScriptGlyph &g = SCRIPT_GLYPHS[*p - SCRIPT_FIRST];
    if (g.w > 0) {
      const int16_t left = pen + g.bx;
      if (left < minX) minX = left;
    }
    pen += g.adv;
  }
  if (minX == 32767) return;

  int16_t x = (int16_t)(8 - minX);
  for (const char *p = text; *p; p++) {
    if (*p < SCRIPT_FIRST || *p > SCRIPT_LAST) {
      x += 6;
      continue;
    }
    const ScriptGlyph &g = SCRIPT_GLYPHS[*p - SCRIPT_FIRST];
    if (g.w > 0 && g.h > 0) {
      const int16_t gx = x + g.bx;
      const int16_t gy = SCRIPT_BASELINE + g.by;
      const uint8_t rowBytes = (uint8_t)((g.w + 1) / 2);
      const uint8_t *bits = SCRIPT_BITS + g.off;
      for (uint8_t row = 0; row < g.h; row++) {
        const int16_t sy = gy + row;
        if (sy < 0 || sy >= 33) continue;  // keep the status band clear
        const uint8_t *rowBits = bits + row * rowBytes;
        for (uint8_t col = 0; col < g.w; col++) {
          const uint8_t a = (rowBits[col >> 1] >> (4 - 4 * (col & 1))) & 0x0F;
          if (hardAlpha(a) == 0) continue;
          const int16_t sx = gx + col;
          if (sx < 0 || sx >= W) continue;
          tft.fillRect(sx, sy, 1, 1, C_WHITE);
        }
      }
    }
    x += g.adv;
  }
}

// Dark red spider lily watermark, clipped to one cell's inner rect so the
// flower stays continuous behind the whole 4 x 3 grid.
void drawLilySlice(int16_t clipX, int16_t clipY, int16_t clipW, int16_t clipH) {
  constexpr int16_t LX = (W - LILY_W) / 2;
  constexpr int16_t LY = GRID_Y + ((FOOTER_Y - GRID_Y) - LILY_H) / 2;
  static const uint16_t RED[4] = {
      C_BLACK, rgb565(64, 2, 5), rgb565(106, 3, 8), rgb565(156, 4, 12)};

  const int16_t xStart = (clipX > LX) ? clipX : LX;
  const int16_t xEnd = ((clipX + clipW) < (LX + LILY_W)) ? (clipX + clipW) : (LX + LILY_W);
  const int16_t yStart = (clipY > LY) ? clipY : LY;
  const int16_t yEnd = ((clipY + clipH) < (LY + LILY_H)) ? (clipY + clipH) : (LY + LILY_H);
  if (xStart >= xEnd || yStart >= yEnd) return;

  constexpr uint8_t ROW_BYTES = (LILY_W + 3) / 4;
  for (int16_t sy = yStart; sy < yEnd; sy++) {
    const uint8_t *rowBits = LILY_BITS + (sy - LY) * ROW_BYTES;
    for (int16_t sx = xStart; sx < xEnd; sx++) {
      const uint8_t lx = (uint8_t)(sx - LX);
      const uint8_t a = (rowBits[lx >> 2] >> (6 - 2 * (lx & 3))) & 0x03;
      if (a != 0) tft.fillRect(sx, sy, 1, 1, RED[a]);
    }
  }
}

void drawStatus() {
  const int16_t y0 = 33;
  const int16_t h = HEADER_H - 2 - y0;  // 19 px above the red rule
  tft.fillRect(0, y0, W, h, C_BLACK);

  if (toastUntil != 0) {
    tft.fillRect(0, y0, W, h, C_RED);
    tft.setTextSize(1);
    tft.setTextColor(C_BLACK, C_RED);
    tft.setCursor(8, y0 + 5);
    tft.printf("%.26s", toastText);
    return;
  }

  tft.fillRect(8, y0 + 6, 6, 6, C_RED);
  tft.setTextSize(1);
  tft.setTextColor(btEnabled ? C_WHITE : C_GREY, C_BLACK);
  tft.setCursor(20, y0 + 5);

  if (!btEnabled) {
    tft.print("BT OFF");
    return;
  }
  tft.print(bleConnected ? "BT HID CONNECTED" : "BT ADVERTISING");
}

void drawHeader() {
  tft.fillRect(0, 0, W, HEADER_H, C_BLACK);
  tft.fillRect(0, HEADER_H - 2, W, 2, C_RED);

  drawScriptTitle(layerName);
  drawStatus();
}

void drawCell(uint8_t idx) {
  int16_t x, y;
  cellOrigin(idx, x, y);

  const bool down = pressed[idx];
  const uint16_t bg = down ? C_RED : C_BLACK;
  const uint16_t fg = down ? C_BLACK : C_WHITE;

  // 2 px white frame, hard corners.
  tft.fillRect(x, y, COL_W, ROW_H, C_WHITE);
  tft.fillRect(x + BORDER, y + BORDER, INNER_W, ROW_H - 2 * BORDER, bg);
  if (!down) drawLilySlice(x + BORDER, y + BORDER, INNER_W, ROW_H - 2 * BORDER);

  uint8_t icon = iconFor(keys[idx].mod, keys[idx].code);
  if (icon == ICON_NONE) icon = iconForLabel(keys[idx].label);
  if (icon != ICON_NONE) {
    drawIcon(icon, x + (COL_W - 28) / 2, y + (ROW_H - 28) / 2, fg);
    return;
  }

  char label[32];
  if (keys[idx].label[0] != '\0') {
    snprintf(label, sizeof(label), "%s", keys[idx].label);
  } else {
    hidKeyLabel(keys[idx].mod, keys[idx].code, label, sizeof(label));
  }

  char line1[16];
  char line2[16];
  splitLabel(label, line1, sizeof(line1), line2, sizeof(line2));

  const int16_t innerH = ROW_H - 2 * BORDER;
  int16_t w1, h1;
  measureLabel(line1, w1, h1);
  if (line2[0] == '\0') {
    drawLabelInk(line1, (int16_t)(x + BORDER + (INNER_W - w1) / 2),
                 (int16_t)(y + BORDER + (innerH - h1) / 2), fg);
  } else {
    int16_t w2, h2;
    measureLabel(line2, w2, h2);
    constexpr int16_t GAP = 4;
    const int16_t total = (int16_t)(h1 + GAP + h2);
    const int16_t top = (int16_t)(y + BORDER + (innerH - total) / 2);
    drawLabelInk(line1, (int16_t)(x + BORDER + (INNER_W - w1) / 2), top, fg);
    drawLabelInk(line2, (int16_t)(x + BORDER + (INNER_W - w2) / 2),
                 (int16_t)(top + h1 + GAP), fg);
  }
}

// The footer stays empty: the host volume is not shown on the panel.
void drawFooter() { tft.fillRect(0, FOOTER_Y, W, H - FOOTER_Y, C_BLACK); }

}  // namespace

void disp::begin(uint8_t brightness) {
  // Backlight is PWM on LCD_BL: lower duty is dimmer and runs cooler.
  ledcAttach(LCD_BL, 5000, 8);
  ledcWrite(LCD_BL, brightness);

  // This panel is not on the chip's default SPI pins, so bind them explicitly
  // before the driver touches the bus.
  SPI.begin(LCD_SCLK, -1, LCD_MOSI, -1);

  tft.init(LCD_WIDTH, LCD_HEIGHT);
  tft.setRotation(LCD_ROTATION);
  tft.fillScreen(C_BLACK);

  Serial.printf("[disp] panel %ux%u, rotation %u, grid %ux%u cells %dx%d\n",
                tft.width(), tft.height(), LCD_ROTATION, COL_COUNT, ROW_COUNT,
                COL_W, ROW_H);
}

void disp::setBrightness(uint8_t brightness) { ledcWrite(LCD_BL, brightness); }

void disp::drawLayer(uint8_t index, const char *name, const KeySlot *layerKeys) {
  (void)index;

  memset(layerName, 0, sizeof(layerName));
  strncpy(layerName, name, sizeof(layerName) - 1);

  for (uint8_t i = 0; i < KEY_COUNT; i++) {
    keys[i] = layerKeys[i];
    pressed[i] = false;
  }

  tft.fillScreen(C_BLACK);
  drawHeader();
  for (uint8_t i = 0; i < KEY_COUNT; i++) drawCell(i);
  drawFooter();
}

void disp::setKeyPressed(uint8_t index, bool isPressed) {
  if (index >= KEY_COUNT || pressed[index] == isPressed) return;
  pressed[index] = isPressed;
  drawCell(index);
}

void disp::setBtEnabled(bool enabled) {
  if (btEnabled == enabled) return;
  btEnabled = enabled;
  drawStatus();
}

void disp::setBleConnected(bool connected) {
  if (bleConnected == connected) return;
  bleConnected = connected;
  drawStatus();
}

void disp::setVolume(uint8_t percent) {
  if (percent > 100) percent = 100;
  volumePercent = percent;
}

void disp::toast(const char *text) {
  snprintf(toastText, sizeof(toastText), "%s", text);
  toastUntil = millis() + 1600;
  drawStatus();
}

void disp::tick() {
  if (toastUntil != 0 && (int32_t)(millis() - toastUntil) >= 0) {
    toastUntil = 0;
    drawStatus();
  }
}
