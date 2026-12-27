// SPI.h - host stand-in; the ST7789 stub draws straight into emu::fb.
#pragma once

struct SPIClass {
  void begin(int sck, int miso, int mosi, int ss) {
    (void)sck;
    (void)miso;
    (void)mosi;
    (void)ss;
  }
};

inline SPIClass SPI;
