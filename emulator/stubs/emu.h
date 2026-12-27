// emu.h - framebuffer shared by the host stubs and the emulator binary.
#pragma once

#include <stdint.h>

namespace emu {

constexpr int PANEL_W = 172;
constexpr int PANEL_H = 320;

// Row-major physical panel pixels, RGB565, as the ST7789 GRAM holds them.
extern uint16_t fb[PANEL_H][PANEL_W];
extern uint32_t clock_ms;

}  // namespace emu
