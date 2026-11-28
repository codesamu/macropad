// board_pins.h - hardware map for the 3x4 macropad rev A.
//
// Keys + encoder come from the board README (macropad.kicad_sch).
// The display belongs to the Waveshare ESP32-C6-LCD-1.47 module that plugs
// into the two 1x9 headers, so its pins are fixed by the module, not the PCB.
#pragma once

#include <stdint.h>

// ---------------------------------------------------------------- display ---
// Onboard ST7789 on the ESP32-C6-LCD-1.47 module (Waveshare schematic).
#define LCD_SCLK 7
#define LCD_MOSI 6
#define LCD_CS   14
#define LCD_DC   15
#define LCD_RST  21
#define LCD_BL   22

#define LCD_WIDTH   172  // native panel, portrait
#define LCD_HEIGHT  320
// The module is mounted with its USB-C connector up, so the panel is used in
// portrait: rotation 0 = 172 x 320. If it ever comes up upside down on the
// PCB, use 2 instead (and flip ROTATE_CW in display.cpp to match).
#define LCD_ROTATION 0

// ----------------------------------------------------------------- matrix ---
// Diodes point column -> switch -> row, so a row is driven LOW and the
// columns are read with pull-ups: LOW means pressed.
#define ROW_COUNT 3
#define COL_COUNT 4
#define KEY_COUNT (ROW_COUNT * COL_COUNT)

static const int8_t ROW_PINS[ROW_COUNT] = {18, 19, 20};  // row1..row3
static const int8_t COL_PINS[COL_COUNT] = {0, 1, 2, 3};  // col1..col4

// Key index used everywhere in the config/layers: idx = row * COL_COUNT + col
#define KEY_INDEX(row, col) ((row) * COL_COUNT + (col))

// ---------------------------------------------------------------- encoder ---
// IO16/IO17 are UART0 TX/RX on the module. The build must keep the console on
// USB Serial/JTAG (see platformio.ini) or printing to Serial toggles the knob.
#define ENC_A  23
#define ENC_B  17
#define ENC_SW 16

// ---------------------------------------------------------------- spares ----
// Broke out on the header but unused by this firmware:
//   IO4, IO5  : TF card (also shared with the LCD SPI bus)
//   IO9       : BOOT button
//   IO8       : onboard WS2812 RGB LED
//   IO12/IO13 : native USB D-/D+
