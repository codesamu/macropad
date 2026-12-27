// Adafruit_ST7789.h - host stand-in; init just sets the logical size.
#pragma once

#include "Adafruit_GFX.h"
#include "SPI.h"

class Adafruit_ST7789 : public Adafruit_GFX {
 public:
  Adafruit_ST7789(SPIClass *spi, int8_t cs, int8_t dc, int8_t rst)
      : Adafruit_GFX(emu::PANEL_W, emu::PANEL_H) {
    (void)spi;
    (void)cs;
    (void)dc;
    (void)rst;
  }

  void init(uint16_t w, uint16_t h) {
    _w = (int16_t)w;
    _h = (int16_t)h;
  }

  void setRotation(uint8_t r) { Adafruit_GFX::setRotation(r); }
};
