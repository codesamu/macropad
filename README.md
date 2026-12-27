# MacroPad — board & schematic notes

[![License: MIT](https://img.shields.io/badge/license-MIT-3DA639?style=flat-square&logo=opensourceinitiative&logoColor=white)](LICENSE)
[![KiCad 10](https://img.shields.io/badge/board-KiCad%2010-0F7AC0?style=flat-square)](macropad.kicad_pro)
[![Layout](https://img.shields.io/badge/layout-3%C3%974%20%2B%20encoder-555555?style=flat-square)](macropad.kicad_pcb)
[![Board](https://img.shields.io/badge/board-100%20%C3%97%2060%20mm-555555?style=flat-square)](macropad.kicad_pcb)
[![MCU](https://img.shields.io/badge/MCU-ESP32--C6-E7352C?style=flat-square&logo=espressif&logoColor=white)](firmware/)
[![Build](https://img.shields.io/badge/build-PlatformIO-FF7F00?style=flat-square&logo=platformio&logoColor=white)](firmware/platformio.ini)

3×4 Kailh Choc macropad with an EC11 rotary encoder, driven by a **Waveshare ESP32-C6-LCD-1.47**
module that sits on two 1×9 headers (2.54 mm pitch, headers are not on the BOM — the board only
has the pad field). The module does the USB, the display, the regulator and the MCU; this board
is only the keys, the encoder and their diodes.

Everything is hand-soldered: **all SMD parts are on the back**, the switches and the encoder are
through-hole on the front, the module is not soldered down.

State at last edit: schematic ERC-clean, PCB fully routed (0 unconnected), 33 footprints,
102 tracks, no vias, 2 copper layers, 1.6 mm. Fab output in `gerber/`, BOM + CPL in this folder.

## Files

| Path | What it is |
|---|---|
| `macropad.kicad_pro` | project (net classes, DRC/ERC settings) |
| `macropad.kicad_sch` | single flat sheet, 34 symbols, no sub-sheets |
| `macropad.kicad_pcb` | 2-layer board, 100 × 60 mm |
| `macropad_JLCPCB_BOM.csv` | JLCPCB BOM: 3 lines / 16 placements (D, R, encoder) |
| `macropad_CPL.csv` | JLCPCB CPL: 16 rows, `Designator,Mid X,Mid Y,Layer,Rotation` |
| `gerber/` | 9 Gerbers + `.gbrjob` + PTH/NPTH Excellon |
| `firmware/` | ESP32-C6 firmware: BLE HID keyboard, layer display, web config GUI — see `firmware/README.md` |
| `macropad-3d-top.png`, `macropad-3d-bottom.png` | renders |
| `case.sc` | SolidCraft low-profile open tray for the PCB — notes in `case.md` |
| `case.stl`, `case.3mf`, `case.step` | its exported meshes (STL / 3MF for printing, STEP for CAD) |
| `holder.sc` | SolidCraft clamp-on holder: printed M16 screw clamp, slim flush arm, and a cradle that holds the case at 45° (keys up, facing you) — notes in `holder.md` |
| `holder.stl`, `holder.3mf` | its exported meshes (holder + screw); previews in `holder-iso.png`, `holder-side.png` |
| `keycap.sc` | SolidCraft blank Choc v1 keycaps: one 15.6 × 15.6 mm cap with the two-prong stem, patterned 4 × 3 at the 17.5 mm key pitch — notes in `keycap.md` |
| `keycap.stl`, `keycap.3mf`, `keycap.step` | its exports: print files laid top-down for printing (12 caps), STEP as modelled |
| `case-ref/` | early case previews (`case-iso.png`, `case-top.png`) |
| `../libs/` | the three custom libraries used (below) |

Libraries (installed globally, nicknames must stay as written in the symbols):

| Nickname | Files |
|---|---|
| `Waveshare_ESP32C6` | `libs/ESP32c6/ESP32C6_Waveshare.kicad_sym`, `libs/ESP32c6/Waveshare_ESP32C6.pretty`, 3D `libs/Waveshare_ESP32C6.3dshapes/` |
| `key-switches` | `libs/key-switches.kicad_sym`, `libs/key-switches.pretty`, 3D `libs/key-switches.3dshapes/`, `libs/EC11.3dshapes/` |
| stock | `Diode:1N4148W`, `Device:R`, `power:*`, `Rotary_Encoder:RotaryEncoder_Alps_EC11E-Switch_Vertical_H20mm`, `MountingHole:MountingHole_2.2mm_M2` |

## Mechanical

Board outline is one rectangle on `Edge.Cuts`: **100.000 × 60.000 mm**, corners at
`(137.76, 65.954)` and `(237.76, 125.954)`. All coordinates below are board-file mm, Y grows
downward.

Key grid, 17.5 mm pitch both axes:

| | x = 148.75 | x = 166.25 | x = 183.75 | x = 201.25 |
|---|---|---|---|---|
| **y = 76.75** | SW2 (r1c1) | SW3 (r1c2) | SW4 (r1c3) | SW5 (r1c4) |
| **y = 94.25** | SW6 (r2c1) | SW7 (r2c2) | SW8 (r2c3) | SW9 (r2c4) |
| **y = 111.75** | SW10 (r3c1) | SW11 (r3c2) | SW12 (r3c3) | SW13 (r3c4) |

Each diode sits 9.525 mm below its own switch, on the back, rotated 90°:
D1↔SW2, D2↔SW3, D3↔SW4, D4↔SW5, D5↔SW6, D6↔SW7, D7↔SW8, D8↔SW9, D9↔SW10, D10↔SW11,
D11↔SW12, D12↔SW13.

| Part | Position | Notes |
|---|---|---|
| SW1 encoder | (216, 112) = shaft axis | Alps EC11E, 20 mm shaft, vertical, push switch |
| MOD1 module | (224.61, 87.08) centre | 20.32 × 36.37 mm, 2×9 pads, 2.54 mm pitch, rows 17.78 mm apart |
| M2 holes H1–H4 | (139.35, 67.60) (236.17, 67.60) (139.35, 124.309) (236.17, 124.309) | 2.2 mm NPTH, pattern **96.820 × 56.709 mm**, no copper |
| R1–R3 | x = 211.5, y = 87.08 / 79.46 / 76.92 | 0805 pull-ups, back side |

Case/plate numbers: keys are 17.5 mm apart, starting 10.99 mm from the board's left edge and
10.80 mm from its top edge. The encoder shaft is 14.75 mm right of the last key column; the
module spans x 214.45–234.77, y 68.90–105.27, with 2.99 mm of board left to its right. Mounting
holes sit ~1.6 mm in from each corner.

## Electrical

The matrix is **3 rows × 4 columns with one diode per key**, and the diode points
**column → switch → anode → cathode → row**. So a pressed key only conducts when its column is
HIGH and its row is LOW: drive one row LOW at a time, read the four columns with pull-ups.

| Net | Module pad | GPIO | Direction / note |
|---|---|---|---|
| `row1` | 2 | **IO18** | output, cathode side of D1–D4 |
| `row2` | 3 | **IO19** | output, cathode side of D5–D8 |
| `row3` | 4 | **IO20** | output, cathode side of D9–D12 |
| `col1` | 13 | **IO0** | input + pull-up, SW2/SW6/SW10 anodes |
| `col2` | 14 | **IO1** | input + pull-up, SW3/SW7/SW11 |
| `col3` | 15 | **IO2** | input + pull-up, SW4/SW8/SW12 |
| `col4` | 16 | **IO3** | input + pull-up, SW5/SW9/SW13 |
| `rotA` | 5 | **IO23** | encoder A, 10k pull-up (R1), active LOW |
| `rotB` | 8 | **IO17** | encoder B, 10k pull-up (R2), active LOW — this pad is labelled RX |
| `rotSW1` | 9 | **IO16** | encoder push switch, 10k pull-up (R3), active LOW — this pad is labelled TX |
| `3V3` | 12 | — | module's regulator output, feeds only R1–R3 |
| `GND` | 11 | — | encoder common (C) and switch common (S2) |
| — | 10 | — | **5V unconnected**: the board is powered from the module's USB-C |
| — | 1, 6, 7, 17, 18 | IO9/BOOT, IO12, IO13, IO4, IO5 | unconnected |

Unused module pins are deliberate: IO12/IO13 are the native USB D−/D+, IO4/IO5 are the TF-card
pins, IO9 is the BOOT button — all strapping/USB pins better left alone.

## Firmware gotchas

1. **IO16/IO17 are UART0 TX/RX.** The encoder's B channel and its push switch are there, so the
   console must not use UART0: build with the USB Serial/JTAG console
   (`CONFIG_ESP_CONSOLE_USB_SERIAL_JTAG=y`, Arduino: `-DARDUINO_USB_CDC_ON_BOOT=1`), or no
   console. Otherwise every `printf` toggles the encoder pins. Flashing is over the module's
   USB-C, which is the native USB-JTAG peripheral, so nothing is lost.
2. **Diode direction**: rows read LOW for a press. If you drive rows HIGH instead, no key ever
   registers — the diodes are the wrong way round for that.
3. **No external pull-ups or RC filters on the matrix.** Internal pull-ups (~45 kΩ) are what the
   board expects; debounce 5–10 ms in software. All twelve keys can be read simultaneously, so
   NKRO is free.
4. **Encoder**: 18 pulses / 36 detents per revolution — one quadrature period per two detents, so
   full-step decoding (count on A falling edge, direction from B) gives exactly one count per
   detent. All three encoder lines are active LOW. The two MP tabs of the encoder footprint are
   electrically floating but plated; solder them, they take the knob's torque.
5. **3V3** comes from the module's own regulator and only powers the encoder pull-ups — there is
   nothing else to enable, and nothing on this board draws from 5 V.
6. **The USB-C cable carries power and the console, not keystrokes.** The C6 has no USB-OTG
   peripheral, only a fixed-function USB Serial/JTAG controller, so it physically cannot
   enumerate as a USB keyboard and the pad types over BLE. Cable it for power, pair once over
   BLE. Details in `firmware/README.md` → "Wired use: the USB-C cable is power, not HID".

Skeleton constants:

```c
#define ROW0 18   // row1: SW2  SW3  SW4  SW5
#define ROW1 19   // row2: SW6  SW7  SW8  SW9
#define ROW2 20   // row3: SW10 SW11 SW12 SW13
#define COL0 0    // col1
#define COL1 1    // col2
#define COL2 2    // col3
#define COL3 3    // col4
#define ENC_A  23
#define ENC_B  17   // module pad "RX" — keep UART0 off this pin
#define ENC_SW 16   // module pad "TX" — keep UART0 off this pin
// scan: drive one ROW low, read all four COLs; LOW = pressed
// matrix[i][j]: i = row index 0..2 (top to bottom), j = col index 0..3 (left to right)
```

## Assembly

1. SMD first, all on `B.Cu`: 12× SOD-123 diodes and 3× 0805 resistors. **Diode band (cathode,
   pad 1) faces the board's bottom edge**, i.e. away from its key. Resistors are symmetric.
2. Encoder next (THT): 5 signal pins toward the board centre, 2 switch pins outboard, solder the
   two MP tabs as well.
3. Choc switches last, pressed in from the front: one 3.429 mm centre hole and two 1.7018 mm
   side holes locate the body, pads 1 and 2 are the two contacts.
4. Test before the module goes in: with no power, every key should read as a diode drop from its
   column to its row (≈0.6 V, one direction only), encoder C to A/B/S2 should read open, and
   3V3 to GND should not be a short.

## Known issues / open items

- **DRC: 2 errors**, both mechanical: `MountingHole_2.2mm_M2` courtyard (4.9 mm, models the screw
  head) overlaps SW2's courtyard at H1 and MOD1's at H2. The holes themselves clear everything;
  only the modelled head does not. 30 warnings, all silkscreen (17 of them the 10 mm "MacroPad"
  text over pads).
- **`gerber/` predates the M2 holes** (exported before H1–H4 were added). Re-export before any
  further order: NPTH should go from 40 to 44 holes, the 2.2 mm tool from 4 to 6.
- Mounting holes are plain NPTH: the screws are inserted from the **back**, so the head and nut
  space must be on the back, or use a spacer under a top plate.
- BOM/CPL exist for convenience only — this build is hand-assembled, so JLCPCB needs neither.
- `libs/EC11.3dshapes/EC11_RotaryEncoder_with_switch.step` is a generic EC11 reconstruction, not
  an exact Alps drawing; dimension the knob/case from the Alps datasheet, not from the render.

Useful regeneration commands (KiCad 10 CLI):

```sh
kicad-cli pcb drc   --format json -o drc.json macropad.kicad_pcb
kicad-cli sch erc   -o erc.rpt macropad.kicad_sch
kicad-cli pcb export gerbers -o gerber/ macropad.kicad_pcb
kicad-cli pcb export drill   -o gerber/ --format excellon --excellon-separate-th macropad.kicad_pcb
kicad-cli pcb export pos     -o macropad-pos.csv --format csv --units mm macropad.kicad_pcb
```

## License

MIT - see [LICENSE](LICENSE). One license covers the lot: the KiCad board and
schematic files, the manufacturing outputs and the firmware.
