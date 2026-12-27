# Display emulator

Shows what the 1.47" ST7789 panel draws, without the ESP.

It compiles the real `firmware/src/display.cpp` and `firmware/src/hid_keys.cpp`
against small host stubs (`stubs/Arduino.h`, `stubs/Adafruit_GFX.h`,
`stubs/Adafruit_ST7789.h`, `stubs/SPI.h`) that draw into a 172 × 320 RGB565
framebuffer. The 5×7 GLCD font is still used for the status band;
key labels come from the Switzer atlas and the layer heading from the Akira
Expanded atlas; both are thresholded to a hard 1-bit edge.

## Run

```sh
python3 emulator/serve.py
```

Open <http://127.0.0.1:8765/>. The page shows the panel at 2× and lets you
press the 12 keys (hold to see the highlight), turn or click the knob, switch
layers, set volume, toggle Bluetooth status and show a toast.

The real config GUI is served at <http://127.0.0.1:8765/config.html> with a
mock REST API (`/api/config`, `/api/keycodes`, `/api/state`, `/api/layer`,
`/api/reset`) and the same self-hosted Akira Expanded + Switzer fonts. Saving
there updates the emulated display live, so the whole UI can be edited without
the ESP.

The server rebuilds the binary when `display.cpp` (or a stub) changes, so edit
`firmware/src/display.cpp` and refresh the page.

## Snapshot without a browser

```sh
python3 emulator/serve.py --snapshot out.png --layer 0 --pressed 0,4 \
  --volume 50 --bt adv --toast "self-test ok" --scale 2
```

- `--layer N` — 0 Desktop, 1 Media, 2 KiCad.
- `--pressed 0,4` — key indices to draw pressed (row-major 0..11).
- `--bt off|adv|conn` — Bluetooth status in the header.
- `--toast "text"` — show the header toast.

## Files

| File | What |
|---|---|
| `emulator.cpp` | CLI flags → calls `disp::*` → writes 172×320 RGB888 to stdout |
| `serve.py` | build, state (layer/keys/volume/BLE/toast), PNG encoder, HTTP + snapshot |
| `index.html` | browser controls |
| `stubs/` | Arduino / SPI / Adafruit_GFX / ST7789 stand-ins + 5×7 font |

The default three layers in `serve.py` mirror `firmware/src/config.cpp`. When
the firmware defaults change, update both.
