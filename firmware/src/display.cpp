// display.cpp - portrait panel (172 x 320) with the key grid kept in its real
// shape: 4 columns across, 3 rows down. Cells are narrow, so labels wrap onto
// a second line ("Ctrl+" / "Z") instead of being cut off.
#include "display.h"

#include <Adafruit_GFX.h>
#include <Adafruit_ST7789.h>
#include <Arduino.h>
#include <SPI.h>

#include <string.h>

#include "board_pins.h"
#include "hid_keys.h"

namespace {

Adafruit_ST7789 tft(&SPI, LCD_CS, LCD_DC, LCD_RST);

constexpr int16_t W = 172;
constexpr int16_t H = 320;
constexpr int16_t HEADER_H = 54;
constexpr int16_t GRID_Y = 60;
constexpr int16_t FOOTER_Y = 268;

constexpr int16_t COL_W = W / COL_COUNT;                    // 43
constexpr int16_t ROW_H = (FOOTER_Y - GRID_Y) / ROW_COUNT;   // 69
constexpr size_t LABEL_COLS = (COL_W - 1) / 6;               // 7 at the 6 px font

constexpr uint16_t C_BG = 0x0861;
constexpr uint16_t C_CELL = 0x18E3;
constexpr uint16_t C_BORDER = 0x3A08;
constexpr uint16_t C_TEXT = 0xEF7D;
constexpr uint16_t C_DIM = 0x8C71;
constexpr uint16_t C_TRACK = 0x2945;

// One accent colour per layer, so the current mode is obvious at a glance.
const uint16_t ACCENTS[MAX_LAYERS] = {0x07E0, 0x2D7F, 0xFD20, 0xB01F, 0x07FF, 0xF800};

KeySlot keys[KEY_COUNT];
bool pressed[KEY_COUNT] = {false};
char layerName[20] = "";
uint16_t accent = ACCENTS[0];
bool btEnabled = false;
bool bleConnected = false;
uint8_t volumePercent = 50;

char toastText[24] = "";
uint32_t toastUntil = 0;

void cellOrigin(uint8_t idx, int16_t &x, int16_t &y) {
  x = (int16_t)(idx % COL_COUNT) * COL_W;
  y = (int16_t)(GRID_Y + (idx / COL_COUNT) * ROW_H);
}

// "Ctrl+Shift+Z" -> "Ctrl" / "Shift+Z"; prefers a break at '+' or a space and
// trims a trailing separator.
void splitLabel(const char *label, char *line1, size_t len1, char *line2, size_t len2) {
  line1[0] = '\0';
  line2[0] = '\0';

  const size_t len = strlen(label);
  if (len <= LABEL_COLS) {
    snprintf(line1, len1, "%s", label);
    return;
  }

  size_t cut = LABEL_COLS;
  while (cut > 0 && label[cut] != '+' && label[cut] != ' ') cut--;

  size_t rest = 0;
  if (cut == 0) {
    cut = LABEL_COLS;  // nowhere natural to break: hard split
    rest = cut;
  } else {
    while (cut > 0 && label[cut - 1] == ' ') cut--;
    rest = (label[cut] == '+') ? cut + 1 : cut;
    while (label[rest] == ' ') rest++;
  }

  snprintf(line1, len1, "%.*s", (int)cut, label);
  snprintf(line2, len2, "%.*s", (int)LABEL_COLS, label + rest);
}

void drawStatus() {
  tft.fillRect(0, 30, W, HEADER_H - 30, accent);
  tft.setTextSize(1);
  tft.setTextColor(0x0000, accent);

  if (toastUntil != 0) {
    tft.setCursor(6, 34);
    tft.printf("%.26s", toastText);
    return;
  }

  if (!btEnabled) {
    tft.setCursor(6, 34);
    tft.print("BT off");
    return;
  }

  tft.fillCircle(10, 37, 3, bleConnected ? 0x0320 : 0x52AA);
  tft.setCursor(18, 34);
  tft.print(bleConnected ? "BT HID connected" : "BT advertising");
}

void drawHeader() {
  tft.fillRect(0, 0, W, HEADER_H, accent);
  tft.setTextSize(2);
  tft.setTextColor(0x0000, accent);
  tft.setCursor(6, 8);
  tft.printf("%.13s", layerName);
  drawStatus();
}

void drawCell(uint8_t idx) {
  int16_t x, y;
  cellOrigin(idx, x, y);

  const bool down = pressed[idx];
  const uint16_t bg = down ? accent : C_CELL;
  const uint16_t fg = down ? 0x0000 : C_TEXT;

  tft.fillRect(x + 1, y + 1, COL_W - 2, ROW_H - 2, bg);
  tft.drawRect(x, y, COL_W - 1, ROW_H - 1, down ? 0xFFFF : C_BORDER);

  char label[32];
  hidKeyLabel(keys[idx].mod, keys[idx].code, label, sizeof(label));

  char line1[16];
  char line2[16];
  splitLabel(label, line1, sizeof(line1), line2, sizeof(line2));

  tft.setTextSize(1);
  tft.setTextColor(fg, bg);

  if (line2[0] == '\0') {
    const int16_t textW = (int16_t)strlen(line1) * 6;
    tft.setCursor(x + (COL_W - textW) / 2, y + (ROW_H - 8) / 2);
    tft.print(line1);
  } else {
    const int16_t w1 = (int16_t)strlen(line1) * 6;
    const int16_t w2 = (int16_t)strlen(line2) * 6;
    tft.setCursor(x + (COL_W - w1) / 2, y + (ROW_H - 20) / 2);
    tft.print(line1);
    tft.setCursor(x + (COL_W - w2) / 2, y + (ROW_H - 20) / 2 + 12);
    tft.print(line2);
  }
}

void drawFooter() {
  tft.fillRect(0, FOOTER_Y, W, H - FOOTER_Y, C_BG);

  tft.setTextSize(2);
  tft.setTextColor(C_DIM, C_BG);
  tft.setCursor(6, FOOTER_Y + 6);
  tft.printf("VOL %u%%", volumePercent);

  const int16_t barY = (int16_t)(FOOTER_Y + 28);
  const int16_t barW = W - 12;
  tft.fillRect(6, barY, barW, 7, C_TRACK);
  const int16_t filled = (int16_t)((int32_t)barW * volumePercent / 100);
  if (filled > 0) tft.fillRect(6, barY, filled, 7, accent);
}

}  // namespace

void disp::begin(uint8_t brightness) {
  pinMode(LCD_BL, OUTPUT);
  digitalWrite(LCD_BL, HIGH);

  // This panel is not on the chip's default SPI pins, so bind them explicitly
  // before the driver touches the bus.
  SPI.begin(LCD_SCLK, -1, LCD_MOSI, -1);

  tft.init(LCD_WIDTH, LCD_HEIGHT);
  tft.setRotation(LCD_ROTATION);
  tft.fillScreen(C_BG);

  Serial.printf("[disp] panel %ux%u, rotation %u, grid %ux%u cells %dx%d\n",
                tft.width(), tft.height(), LCD_ROTATION, COL_COUNT, ROW_COUNT,
                COL_W, ROW_H);
}

void disp::setBrightness(uint8_t brightness) { ledcWrite(LCD_BL, brightness); }

void disp::drawLayer(uint8_t index, const char *name, const KeySlot *layerKeys) {
  accent = ACCENTS[index % MAX_LAYERS];

  memset(layerName, 0, sizeof(layerName));
  strncpy(layerName, name, sizeof(layerName) - 1);

  for (uint8_t i = 0; i < KEY_COUNT; i++) {
    keys[i] = layerKeys[i];
    pressed[i] = false;
  }

  tft.fillScreen(C_BG);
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
  if (percent == volumePercent) return;
  volumePercent = percent;
  drawFooter();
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
