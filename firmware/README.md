# MacroPad firmware

Firmware for the 3×4 macropad with the **Waveshare ESP32-C6-LCD-1.47** module:
BLE HID keyboard, layer switching on the keypad, volume on the encoder, and a
browser GUI for the whole keymap.

Independent of the PCB — it talks to the module's pins, so it runs on a bare
module on a breadboard too.

## What it does

- Scans the 3 row × 4 column matrix with per-key debounce (6 ms) and full NKRO.
- Each layer maps the 12 keys to a shortcut, and has its own name.
  Two keys are normally `Layer +` / `Layer -`; the mode name shows in the
  display header.
- Encoder turns send Consumer volume up/down (the volume is not drawn on the
  screen, because the local estimate can drift from the host);
  the encoder click is a configurable action (mute by default).
- The 1.47" panel shows the current mode, the key labels (or icons) of that
  mode and key-press highlights. The volume is not drawn on the screen.
- The GUI at `http://192.168.4.1` edits every key, the knob actions, layer
  names, the Bluetooth name and the brightness. Config lives in
  `/config.json` on LittleFS.

Three layers ship as defaults: **Desktop** (the default at boot), **Media**
and **KiCad**. The KiCad layer combines the PCB and schematic tools and uses
KiCad's real default hotkeys: Wire (W), Label (L), Global Label (Ctrl+L),
Hier Label (H), Net Join (J), No Conn (Q), Via (V), Route (X), Flip (F) and
Fill Zones (B). A key can carry its own label, so the display shows what the
key does ("Wire") instead of the key name ("W"); a key with a known icon draws
the icon instead. Desktop has the Zones window shortcuts on its top row
(Ctrl+Option+F full screen, Ctrl+Option+5 triple split, Ctrl+Option+4 quad
split, Ctrl+Option+Z undo) and a few shortcuts below: Cmd+Tab, Option+Space,
Cmd+W, a **Lang** key (Ctrl+Space, switch the macOS keyboard language), Cmd+C
and Cmd+V; the Cmd + arrow keys are left out
because a Magic Mouse handles desktop switching, Mission Control and App
Exposé by swipe. Only clear pictograms are drawn as icons on the KiCad layer
(Label, No Conn, Via); the other KiCad keys show their text label. The display starts at brightness 150 (of
255) and the backlight is PWM so the panel runs cooler.

## Build and flash

Requires Python and about 1 GB of toolchain on first build (PlatformIO +
pioarduino platform).

```sh
pip install platformio          # or: python3 -m venv .venv && .venv/bin/pip install platformio
cd firmware

pio run                         # compile
pio run -t upload               # flash over the module's USB-C
pio run -t uploadfs             # flash the web GUI (data/index.html)
pio device monitor              # console (USB Serial/JTAG, 115200)
```

Flash `upload` **after** `uploadfs` the first time, or the order doesn't matter
as long as both are done. The app and the filesystem are separate partitions,
so reflashing the firmware never erases the keymap.

### Console

`platformio.ini` sets `ARDUINO_USB_CDC_ON_BOOT=1` so `Serial` goes to the native
USB-JTAG. Do not switch it to UART0: IO16/IO17 are the encoder switch and B
channel on this board, and the console would toggle them.

## Layout

```
firmware/
├── platformio.ini        build config + library pins
├── partitions.csv        3 MB app + 960 KB LittleFS
├── include/board_pins.h  every pin, one place
├── src/
│   ├── main.cpp          loop: scan, encoder, layers, HID, display, web
│   ├── matrix.*          row drive + debounce
│   ├── encoder.*         EC11 quadrature and push
│   ├── hid.*             NimBLE HID (keyboard report + consumer report)
│   ├── hid_keys.*        the action-code model and name table
│   ├── config.*          defaults, JSON persistence, validation
│   ├── display.*         ST7789 UI
│   ├── script_font.h     Akira Expanded heading atlas (21 px, 4-bit alpha, ASCII 0x20-0x7E)
│   ├── label_font.h      Switzer key-label atlas (10 px, weight 600, 4-bit alpha)
│   ├── lily.h            red spider lily watermark bitmap (120 x 156, 2-bit alpha)
│   └── webui.*           AP, HTTP server, REST API
└── data/
    ├── index.html        the config GUI
    ├── akira-expanded.woff2  heading font (Akira Expanded, self-hosted)
    └── switzer-latin.woff2   key-label font (Switzer, self-hosted)
```

## How a key press becomes a keystroke

Every key slot is `{mod, code}`, and `code` is 16 bits:

| Range | Meaning |
|---|---|
| `0x0000` | nothing |
| `0x0004`–`0x00E7` | USB HID keyboard usage (page 0x07) |
| `0x1000 \| usage` | USB HID consumer usage (page 0x0C): volume, media |
| `0x2000 \| n` | jump to layer *n* |
| `0x2100` / `0x2200` | next / previous layer |

`mod` is the HID modifier byte, so Ctrl+Shift+Z is `{0x03, 0x1D}`. Modifier
keys are also available as codes (`0xE0`…`0xE7`), for use as plain keys.

HID is sent as two reports: report 1 is the classic boot keyboard (modifier
byte + 6 key slots), report 2 is a single 16-bit consumer usage. That is what
lets the encoder hold a volume change and the keys stay NKRO within 6 keys.

## Captive portal

Joining the pad's access point opens the config page by itself, the way a
public WiFi throws up its login page. Two things do it:

1. A DNS server (`DNSServer`) answers **every** name with the pad's own
   address, so `captive.apple.com`, `connectivitycheck.gstatic.com`, whatever —
   they all point at `192.168.4.1`.
2. Any URL that isn't one of our routes is answered with `302` to
   `http://192.168.4.1/` (`handleCaptive()` in `src/webui.cpp`).

That is precisely the probe macOS, iOS, Android and Windows run on join, so
each treats the pad as a network that wants a login page and shows its **"Sign
in to network"** sheet with the GUI already loaded. Unknown `/api/` paths still
return a real 404 so the API stays predictable.

Worth knowing:

- The sheet appears when the device **joins** the network. Once the AP is saved,
  the OS may connect silently and not prompt again — forget the network to get
  the sheet back, or just open `http://192.168.4.1/` (or `http://macropad.local/`).
- The sheet is the system's embedded web view, which is fine for editing keys
  but quirks out on things like file pickers. For real work, use a normal
  browser tab.
- A catch-all DNS means every domain resolves to the pad while you are on its
  AP. That is normal for a portal network.

## REST API

| Method | Path | Purpose |
|---|---|---|
| GET | `/` | the GUI |
| GET | `/api/config` | current config as JSON |
| POST | `/api/config` | apply + save a config |
| GET | `/api/keycodes` | every action code with its name |
| GET | `/api/state` | active layer, BLE state, IP |
| POST | `/api/layer` | `{"index": n}` — switch the pad's layer |
| POST | `/api/reset` | restore the factory keymap |

The API validates on the device: unknown codes become "nothing", layer count is
clamped to 1…6, an empty layer list is rejected. A bad save can't leave the pad
without layers.

## Display layout

The module is mounted with its USB-C connector up, so the panel is used in
portrait, **172 x 320**, and the key grid keeps the pad's real shape: **4
columns across, 3 rows down**.

The look is **brutalist**: black ground, white type and 2 px frames, grey for
secondary labels, and one red accent (`#FA0511`) on pressed keys, the header
rule, the status marker, toasts and the volume fill. No per-layer colours.
The layer name in the header is drawn in **Akira Expanded** (Super Bold demo),
a wide bold display face: the MCU has no TTF engine, so `src/script_font.h`
holds the font pre-rendered at 21 px as 4-bit alpha bitmaps for ASCII
0x20-0x7E, anchored to baseline y 23. Alpha is thresholded to a hard edge
(`hardAlpha()`) so the text is crisp 1-bit with no grey blur. Long names clip
at the right edge; status text starts at y 33.

Text key labels are drawn in **Switzer** (SIL OFL, weight 600) at 10 px from
`src/label_font.h` (4-bit alpha, also thresholded to a hard edge), replacing
the blocky built-in font. Labels wrap by measured pixel width, preferring a
break at `+` or a space (`Ctrl+Shift+Z` → `Ctrl` / `Shift+Z`). The status band
still use the built-in font.

A **red spider lily** (`src/lily.h`, 120 x 156, 2-bit alpha) is drawn as a
dark red watermark behind the 4 x 3 key grid, clipped into each cell's inner
area so it stays continuous across cells. Pressed (red) cells skip it.

```
y   0  +-----------------------------+
      | KICAD PCB  (Akira Expanded) |   header, 54 px, black; red rule at y 52
      | [red] BT HID CONNECTED      |   status band y 33-51
 y  60 +---+---+---+---+-------------+
      | V | X | F | L |                 grid, 4 x 3, cells 43 x 69 px, 2 px white frame
      +---+---+---+---+
      | E | M | R | B |
      +---+---+---+---+
      |Ctrl+|Ctrl+|layer|layer|
      |  +Z |  +S |icon |icon |
 y 268 +-----------------------------+
      |                             |   footer, empty (volume is not shown)
 y 320 +-----------------------------+
```

A cell is 43 px wide, so with the 2 px frames the inner width is 39 px (37 px
of label width kept clear of the frame). Any longer label wraps onto a second
line, breaking at `+` or a space where both lines fit; if none fits, it is
hard-split by width.

Some shortcuts draw a 14×14 icon (at 2×) instead of a label, in `iconFor()` in
`src/display.cpp`: media and volume keys, brightness, `Layer +` / `Layer -`,
plain arrows, Enter, and Cmd/Ctrl + arrows for desktop switching, Mission
Control and App Exposé. The config page mirrors the same icons on its key grid.
A pressed key fills red with black text or icon.

Orientation lives in one place: `LCD_ROTATION` in `include/board_pins.h`
(0 = as mounted, 2 = upside down). Cell order is plain row-major in
`cellOrigin()` (`src/display.cpp`): key row and column map straight to screen
row and column.

## Bluetooth (optional)

BLE HID is **on by default**. Turn it off in the web GUI (Device → Bluetooth HID
keyboard), save, and reboot the pad. With it off, the header reads `BT off` and
the radio is never initialised.

When enabled the device advertises as BLE HID keyboard `MacroPad` (name
configurable). Pair it from the host's Bluetooth settings — no PIN. The header
shows `BT advertising` until a host connects, then `BT HID connected`. On Linux,
BlueZ sometimes needs a moment before the HID service enumerates.

If a key is held while the connection drops, the firmware clears all held keys
on disconnect, so nothing comes back stuck after reconnecting.

The flag lives in `/config.json`, so it survives a reboot — but `pio run -t
uploadfs` erases LittleFS, and the box has to be ticked again afterwards.

### Wired use: the USB-C cable is power, not HID

Plugging the pad into the computer gives it **5 V and the serial console, and
nothing else**. Keystrokes still go over BLE. That is a hardware limit, not a
missing feature: the ESP32-C6 has no USB-OTG peripheral, only a *USB
Serial/JTAG* controller, which is a fixed-function device built in silicon — it
enumerates as a CDC serial port and a JTAG adapter and cannot be reconfigured
into any other USB class ([Espressif's USB Serial/JTAG console
docs](https://docs.espressif.com/projects/esp-idf/en/stable/esp32c6/api-guides/usb-serial-jtag-console.html)
state it explicitly). TinyUSB, which is what backs `USBHIDKeyboard` on
Arduino-ESP32, is only built for the chips that have an OTG peripheral
(S2/S3/P4) for the same reason.

So the intended setup is: pad permanently on the cable for power, paired once
over BLE — the host reconnects by itself on every boot, no re-pairing. Two
consequences worth knowing:

- A charge-only USB-C cable is fine, because only 5 V is needed. You lose the
  console (and the ability to flash), nothing else.
- Switching Bluetooth off on the host leaves the pad with no way to type. There
  is no fallback to switch to.

If a true wired keyboard ever becomes a requirement, the fix is one more chip in
between: an RP2040 board (Pico, XIAO RP2040, ~US$4) wired to two pins this board
leaves free — IO4 and IO5 — presenting itself as a USB HID keyboard, with the C6
telling it what to type over that link. No restructuring is needed to allow
that later: every keystroke and every knob action already funnels through
`hid::press()`, `hid::release()` and `hid::pulse()` in `src/hid.cpp`, so a second
backend is a new file plus a call site, not a rewrite.

## Troubleshooting

| Symptom | Likely cause |
|---|---|
| Panel stays black | Backlight is PWM on IO22 — check `LCD_BL`; if the image is there but dark, raise brightness in the GUI |
| Image upside down | `LCD_ROTATION` in `include/board_pins.h` (0 = the PCB orientation). Rotating 180° means 0 → 2 |
| Image shifted by ~34 px | Offsets are handled by `Adafruit_ST7789` for 172×320; call `tft.init(172, 320)` with the native size and only then `setRotation` |
| A key never registers | Diodes are column → row; rows must be driven LOW (see `matrix.cpp`) |
| Knob turns the wrong way | Swap the layer's `cw`/`ccw` slots in the GUI |
| Knob spams random keys | Console is on UART0. Keep `ARDUINO_USB_CDC_ON_BOOT=1` |
| GUI page 500s | LittleFS has no `index.html`: run `pio run -t uploadfs` |
| GUI unreachable | The pad runs a WiFi AP (`MacroPad-Setup` / `macropad`), not a client. Join it, then open `http://192.168.4.1` |

## Bring-up on real hardware

Verified on a bare ESP32-C6-LCD-1.47 module over USB (no PCB attached yet), from
the boot banner on the USB-JTAG console:

```
[disp] panel 172x320, rotation 0, layout 172x320, rotated CW
[boot] BT off, AP "MacroPad-Setup" at 192.168.4.1, config "MacroPad"
[beat] layer=0 ble=0 heap=234412          <- every 5 s
```

The panel initialises in portrait at 172×320, the AP comes up and the loop runs
with ~234 KB free heap stable over time. (Bench-checked earlier in landscape,
rotation 3; the PCB orientation is the portrait one.)

**Display self-test.** To walk every draw path once (per-key highlight sweep,
volume state, toast, repaint of each layer) build with:

```sh
PLATFORMIO_BUILD_FLAGS="-DARDUINO_USB_CDC_ON_BOOT=1 -DARDUINO_USB_MODE=1 -DCORE_DEBUG_LEVEL=0 -DMACROPAD_DISPLAY_SELFTEST=1" \
  pio run -t upload
```

It prints `display self-test start` / `done` and continues into the normal UI.
Off by default.

**Confirmed since, on the bare module** (no PCB yet):

- **BLE pairing and typing** — tick Bluetooth in the GUI, reboot, pair, and the
  keys type real characters into the host.
- **Layer switching and repaint** — jumpering row 3 (`IO20`) to col 3 / col 4
  (`IO2` / `IO3`) lights the matching cells and cycles the layer name and accent
  colour, then returns on release.
- **The grid order, as far as two keys reach it** — row 3 (`IO20`) jumpered to col 3
  (`IO2`) and col 4 (`IO3`) lights the two cells the keymap predicts, so that row and
  those two columns are wired as `include/board_pins.h` says.

**Still unverified** (needs the PCB): the remaining twelve matrix positions —
only row 3 was exercised, through the two layer keys, so rows 1–2 and columns 1–2
have not been scanned yet — plus the encoder's direction and clicks, and how the
real switches bounce. Expected on-screen result at boot: a green `Desktop`
header with `BT off` under it (`BT advertising` once BLE is enabled), twelve
labelled keys in a 4-wide by 3-tall grid, and an empty footer along the bottom
edge.
