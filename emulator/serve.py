#!/usr/bin/env python3
"""MacroPad display + config UI emulator.

Builds the real firmware/src/display.cpp against the host stubs in
emulator/stubs, then serves on http://127.0.0.1:8765:
  /             display emulator (panel + key/knob controls)
  /config.html  the real firmware/data/index.html with a mock REST API and
                the self-hosted Akira Expanded + Switzer fonts (same as the pad)
No ESP needed.

Also supports a headless display snapshot:
  python3 emulator/serve.py --snapshot ui.png --layer 0 --pressed 0,4
"""
import argparse
import glob
import json
import os
import struct
import subprocess
import threading
import time
import zlib
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer
from urllib.parse import parse_qs, urlparse

ROOT = os.path.dirname(os.path.abspath(__file__))
PROJ = os.path.dirname(ROOT)
BIN = os.path.join(ROOT, "build", "emulator")
DATA = os.path.join(PROJ, "firmware", "data")
W, H = 172, 320

# --- action codes, same as firmware/include/hid_keys.h ----------------------
MOD_LCTRL = 0x01
MOD_LALT = 0x04
ACT_LAYER_UP = 0x2100
ACT_LAYER_DN = 0x2200
MEDIA_VOL_UP = 0x1000 | 0x00E9
MEDIA_VOL_DN = 0x1000 | 0x00EA
MEDIA_MUTE = 0x1000 | 0x00E2


def CONSUMER(u):
    return 0x1000 | u


def ACT_LAYER(n):
    return 0x2000 | n


def _slot(mod, code, label=""):
    return [mod, code, label]


# --- default layers, copied from firmware/src/config.cpp loadDefaults() -----
def default_layers():
    def knob():
        return {
            "cw": _slot(0, MEDIA_VOL_UP),
            "ccw": _slot(0, MEDIA_VOL_DN),
            "press": _slot(0, MEDIA_MUTE),
        }

    return [
        {
            "name": "Desktop",
            "keys": [
                _slot(MOD_LCTRL | MOD_LALT, 0x09, "Full Screen"),
                _slot(MOD_LCTRL | MOD_LALT, 0x22, "Triple Split"),
                _slot(MOD_LCTRL | MOD_LALT, 0x21, "Quad Split"),
                _slot(MOD_LCTRL | MOD_LALT, 0x1D, "Zones"),
                _slot(0x08, 0x2B), _slot(0x04, 0x2C),
                _slot(0x08, 0x1A), _slot(0x08, 0x14),
                _slot(0x08, 0x06), _slot(0x08, 0x19),
                _slot(0, ACT_LAYER_DN), _slot(0, ACT_LAYER_UP),
            ],
            "knob": knob(),
        },
        {
            "name": "Media",
            "keys": [
                _slot(0, MEDIA_VOL_DN), _slot(0, MEDIA_VOL_UP), _slot(0, MEDIA_MUTE),
                _slot(0, 0x10CD), _slot(0, 0x10B6), _slot(0, 0x10B5),
                _slot(0, 0x10B7), _slot(0, CONSUMER(0x006F)),
                _slot(0, CONSUMER(0x0070)), _slot(0, 0x29),
                _slot(0, ACT_LAYER_DN), _slot(0, ACT_LAYER_UP),
            ],
            "knob": knob(),
        },
        {
            "name": "KiCad",
            "keys": [
                _slot(0, 0x1A, "Wire"), _slot(0, 0x0F, "Label"),
                _slot(MOD_LCTRL, 0x0F, "Global Label"), _slot(0, 0x0B, "Hier Label"),
                _slot(0, 0x0D, "Net Join"), _slot(0, 0x14, "No Conn"),
                _slot(0, 0x19, "Via"), _slot(0, 0x1B, "Route"),
                _slot(0, 0x09, "Flip"), _slot(0, 0x05, "Fill Zones"),
                _slot(0, ACT_LAYER_DN), _slot(0, ACT_LAYER_UP),
            ],
            "knob": knob(),
        },
    ]


def default_config():
    return {
        "name": "MacroPad",
        "brightness": 150,
        "bt": False,
        "apSsid": "MacroPad-Setup",
        "layers": default_layers(),
    }


# --- keycodes, same table as firmware/src/hid_keys.cpp -----------------------
def build_keycodes():
    table = []
    table.append({"k": 0, "n": "-"})
    for i, ch in enumerate("ABCDEFGHIJKLMNOPQRSTUVWXYZ"):
        table.append({"k": 0x04 + i, "n": ch})
    for i, ch in enumerate("1234567890"):
        table.append({"k": 0x1E + i, "n": ch})
    fixed = [
        (0x28, "Enter"), (0x29, "Esc"), (0x2A, "Backspace"), (0x2B, "Tab"),
        (0x2C, "Space"), (0x2D, "-"), (0x2E, "="), (0x2F, "["), (0x30, "]"),
        (0x31, "\\"), (0x33, ";"), (0x34, "'"), (0x35, "`"), (0x36, ","),
        (0x37, "."), (0x38, "/"), (0x39, "Caps Lock"),
    ]
    for code, name in fixed:
        table.append({"k": code, "n": name})
    for i in range(12):
        table.append({"k": 0x3A + i, "n": "F%d" % (i + 1)})
    nav = [
        (0x46, "Print Screen"), (0x47, "Scroll Lock"), (0x48, "Pause"),
        (0x49, "Insert"), (0x4A, "Home"), (0x4B, "Page Up"), (0x4C, "Delete"),
        (0x4D, "End"), (0x4E, "Page Down"), (0x4F, "Right"), (0x50, "Left"),
        (0x51, "Down"), (0x52, "Up"), (0x53, "Num Lock"),
    ]
    for code, name in nav:
        table.append({"k": code, "n": name})
    keypad = [
        (0x54, "KP /"), (0x55, "KP *"), (0x56, "KP -"), (0x57, "KP +"),
        (0x58, "KP Enter"), (0x59, "KP 1"), (0x5A, "KP 2"), (0x5B, "KP 3"),
        (0x5C, "KP 4"), (0x5D, "KP 5"), (0x5E, "KP 6"), (0x5F, "KP 7"),
        (0x60, "KP 8"), (0x61, "KP 9"), (0x62, "KP 0"), (0x63, "KP ."),
        (0x65, "Menu"), (0x67, "KP ="),
    ]
    for code, name in keypad:
        table.append({"k": code, "n": name})
    mods = [
        (0xE0, "L-Ctrl"), (0xE1, "L-Shift"), (0xE2, "L-Alt"), (0xE3, "L-GUI"),
        (0xE4, "R-Ctrl"), (0xE5, "R-Shift"), (0xE6, "R-Alt"), (0xE7, "R-GUI"),
    ]
    for code, name in mods:
        table.append({"k": code, "n": name})
    media = [
        (MEDIA_VOL_UP, "Vol +"), (MEDIA_VOL_DN, "Vol -"), (MEDIA_MUTE, "Mute"),
        (0x10CD, "Play/Pause"), (0x10B5, "Next Track"), (0x10B6, "Prev Track"),
        (0x10B7, "Stop"), (CONSUMER(0x006F), "Bright +"),
        (CONSUMER(0x0070), "Bright -"),
    ]
    for code, name in media:
        table.append({"k": code, "n": name})
    table.append({"k": ACT_LAYER_DN, "n": "Layer -"})
    table.append({"k": ACT_LAYER_UP, "n": "Layer +"})
    for i in range(6):
        table.append({"k": ACT_LAYER(i), "n": "Layer %d" % (i + 1)})
    return table


KEYCODES = build_keycodes()
KEYCODE_SET = {c["k"] for c in KEYCODES}


# --- build -------------------------------------------------------------------
def _sources():
    return [
        os.path.join(ROOT, "emulator.cpp"),
        os.path.join(PROJ, "firmware", "src", "display.cpp"),
        os.path.join(PROJ, "firmware", "src", "hid_keys.cpp"),
    ]


def _deps():
    return (
        _sources()
        + glob.glob(os.path.join(ROOT, "stubs", "*.h"))
        + [
            os.path.join(PROJ, "firmware", "src", "display.h"),
            os.path.join(PROJ, "firmware", "src", "config.h"),
            os.path.join(PROJ, "firmware", "include", "board_pins.h"),
            os.path.join(PROJ, "firmware", "include", "hid_keys.h"),
        ]
    )


def ensure_built(force=False):
    deps = _deps()
    if not force and os.path.exists(BIN):
        if os.path.getmtime(BIN) >= max(os.path.getmtime(p) for p in deps):
            return
    os.makedirs(os.path.dirname(BIN), exist_ok=True)
    cmd = [
        "clang++", "-std=c++17", "-O1", "-Wall",
        "-I", os.path.join(ROOT, "stubs"),
        "-I", os.path.join(PROJ, "firmware", "include"),
        "-I", os.path.join(PROJ, "firmware", "src"),
    ] + _sources() + ["-o", BIN]
    subprocess.run(cmd, check=True)


# --- rendering ---------------------------------------------------------------
def render_raw(layer, name, keys, pressed=(), volume=50, bt=False, ble=False,
               toast=""):
    key_arg = ",".join(
        "%d:%d:%s" % (s[0], s[1], (s[2] if len(s) > 2 else "").replace(",", " ").replace(":", " "))
        for s in keys
    )
    args = [
        BIN, "--raw", "--layer", str(layer), "--name", name, "--keys", key_arg,
        "--volume", str(volume),
        "--bt", "1" if bt else "0",
        "--ble", "1" if ble else "0",
    ]
    if pressed:
        args += ["--pressed", ",".join(str(i) for i in sorted(pressed))]
    if toast:
        args += ["--toast", toast]
    out = subprocess.run(args, check=True, stdout=subprocess.PIPE).stdout
    if len(out) != W * H * 3:
        raise RuntimeError("emulator returned %d bytes, expected %d" % (len(out), W * H * 3))
    return out


def encode_png(rgb, w=W, h=H, scale=1):
    stride = w * 3
    raw = bytearray()
    for y in range(h):
        row = rgb[y * stride:(y + 1) * stride]
        if scale > 1:
            row = b"".join(row[x * 3:x * 3 + 3] * scale for x in range(w))
        for _ in range(scale):
            raw.append(0)
            raw.extend(row)

    def chunk(tag, data):
        return (struct.pack(">I", len(data)) + tag + data
                + struct.pack(">I", zlib.crc32(tag + data) & 0xFFFFFFFF))

    return (b"\x89PNG\r\n\x1a\n"
            + chunk(b"IHDR", struct.pack(">IIBBBBB", w * scale, h * scale, 8, 2, 0, 0, 0))
            + chunk(b"IDAT", zlib.compress(bytes(raw), 6))
            + chunk(b"IEND", b""))


# --- emulator state ----------------------------------------------------------
class EmuState:
    def __init__(self, layer=0, volume=50, bt=False, ble=False):
        self.lock = threading.Lock()
        self.cfg = default_config()
        self.layer = layer
        self.volume = volume
        self.bt = bt
        self.ble = ble
        self.pressed = set()
        self.toast = ""
        self.toast_until = 0.0
        self.version = 0
        self.cache_version = -1
        self.cache_png = b""

    def _bump(self):
        self.version += 1

    def _expire_toast(self):
        if self.toast and time.time() >= self.toast_until:
            self.toast = ""
            self._bump()

    def _layers(self):
        return self.cfg["layers"]

    def _track_volume(self, code):
        if code == MEDIA_VOL_UP:
            self.volume = 100 if self.volume > 95 else self.volume + 5
        elif code == MEDIA_VOL_DN:
            self.volume = 0 if self.volume < 5 else self.volume - 5
        elif code == MEDIA_MUTE:
            self.volume = 50 if self.volume == 0 else 0
        else:
            return
        self._bump()

    def _apply_layer(self, index):
        layers = self._layers()
        if index < 0:
            index = 0
        if index >= len(layers):
            index = len(layers) - 1
        self.layer = index
        self.pressed.clear()
        self._bump()

    def _action(self, slot):
        code = slot[1]
        if (code & 0xF000) == 0x2000:
            if code == ACT_LAYER_UP:
                self._apply_layer((self.layer + 1) % len(self._layers()))
            elif code == ACT_LAYER_DN:
                self._apply_layer((self.layer - 1) % len(self._layers()))
            else:
                self._apply_layer(code & 0x0F)
            return
        if (code & 0xF000) == 0x1000:
            self._track_volume(code)

    def key(self, index, down):
        if not (0 <= index < 12):
            return
        if down:
            slot = self._layers()[self.layer]["keys"][index]
            code = slot[1]
            if (code & 0xF000) == 0x2000:
                self._action(slot)
                return
            if index in self.pressed:
                return
            self.pressed.add(index)
            self._bump()
            if (code & 0xF000) == 0x1000:
                self._track_volume(code)
        else:
            if index in self.pressed:
                self.pressed.discard(index)
                self._bump()

    def encoder(self, action):
        slot = self._layers()[self.layer].get("knob", {}).get(action)
        if slot:
            self._action(slot)

    def set(self, params):
        changed = False
        if "layer" in params:
            try:
                idx = int(params["layer"])
            except (TypeError, ValueError):
                idx = 0
            self._apply_layer(idx)
            changed = True
        if "volume" in params:
            try:
                self.volume = max(0, min(100, int(params["volume"])))
            except (TypeError, ValueError):
                pass
            changed = True
        if "bt" in params:
            self.bt = params["bt"] not in ("0", "", "false", "False")
            changed = True
        if "ble" in params:
            self.ble = params["ble"] not in ("0", "", "false", "False")
            changed = True
        if "toast" in params:
            self.toast = str(params["toast"])[:26]
            self.toast_until = time.time() + 1.6
            changed = True
        if changed:
            self._bump()

    def snapshot(self):
        with self.lock:
            self._expire_toast()
            layers = self._layers()
            return {
                "version": self.version,
                "layer": self.layer,
                "layerNames": [l["name"] for l in layers],
                "layers": len(layers),
                "pressed": sorted(self.pressed),
                "volume": self.volume,
                "bt": self.bt,
                "ble": self.ble,
                "toast": self.toast,
                "ip": "127.0.0.1:8765",
            }

    def png(self):
        with self.lock:
            self._expire_toast()
            if self.cache_version != self.version or not self.cache_png:
                layer = self._layers()[self.layer]
                rgb = render_raw(
                    self.layer, layer["name"], layer["keys"],
                    pressed=self.pressed, volume=self.volume,
                    bt=self.bt, ble=self.ble, toast=self.toast,
                )
                self.cache_png = encode_png(rgb)
                self.cache_version = self.version
            return self.cache_png

    # --- config page mock API (mirrors firmware/src/config.cpp) -------------
    def _sanitize_code(self, code):
        try:
            code = int(code)
        except (TypeError, ValueError):
            return 0
        return code if code in KEYCODE_SET else 0

    def _parse_slot(self, obj):
        if not isinstance(obj, dict):
            return [0, 0, ""]
        try:
            mod = int(obj.get("m", 0)) & 0xFF
        except (TypeError, ValueError):
            mod = 0
        label = obj.get("l", "")
        if not isinstance(label, str):
            label = ""
        return [mod, self._sanitize_code(obj.get("k", 0)), label[:15]]

    @staticmethod
    def _slot_json(s):
        out = {"m": int(s[0]), "k": int(s[1])}
        if len(s) > 2 and s[2]:
            out["l"] = s[2]
        return out

    def config_json(self):
        with self.lock:
            cfg = self.cfg
            layers = []
            for l in cfg["layers"]:
                layers.append({
                    "name": l["name"],
                    "keys": [self._slot_json(s) for s in l["keys"]],
                    "knob": {name: self._slot_json(s)
                             for name, s in l["knob"].items()},
                })
            return {
                "name": cfg["name"],
                "brightness": cfg["brightness"],
                "bt": cfg["bt"],
                "apSsid": cfg["apSsid"],
                "layers": layers,
            }

    def apply_config(self, incoming):
        if not isinstance(incoming, dict):
            return False
        layers_in = incoming.get("layers")
        if not isinstance(layers_in, list) or not layers_in:
            return False
        next_layers = []
        for i, layer_in in enumerate(layers_in):
            if i >= 6:
                break
            if not isinstance(layer_in, dict):
                layer_in = {}
            name = layer_in.get("name") or ("Layer %d" % (i + 1))
            keys = []
            keys_in = layer_in.get("keys")
            if not isinstance(keys_in, list):
                keys_in = []
            for idx in range(12):
                if idx < len(keys_in):
                    keys.append(self._parse_slot(keys_in[idx]))
                else:
                    keys.append([0, 0, ""])
            knob_in = layer_in.get("knob")
            if not isinstance(knob_in, dict):
                knob_in = {}
            knob = {}
            for key in ("cw", "ccw", "press"):
                knob[key] = self._parse_slot(knob_in.get(key))
            next_layers.append({"name": str(name)[:19], "keys": keys, "knob": knob})

        if not next_layers:
            return False

        try:
            bright = int(incoming.get("brightness", 255))
        except (TypeError, ValueError):
            bright = 255
        bright = max(10, min(255, bright))
        with self.lock:
            self.cfg = {
                "name": str(incoming.get("name") or "MacroPad")[:23],
                "brightness": bright,
                "bt": bool(incoming.get("bt", False)),
                "apSsid": self.cfg.get("apSsid", "MacroPad-Setup"),
                "layers": next_layers,
            }
            if self.layer >= len(next_layers):
                self.layer = 0
            self.pressed.clear()
            self._bump()
        return True

    def set_layer(self, index):
        with self.lock:
            if not (0 <= index < len(self._layers())):
                return False
            self._apply_layer(index)
            return True

    def reset(self):
        with self.lock:
            self.cfg = default_config()
            self.pressed.clear()
            self.layer = 0
            self._bump()


STATE = EmuState()


# --- HTTP --------------------------------------------------------------------
class Handler(BaseHTTPRequestHandler):
    def log_message(self, fmt, *args):
        pass

    def _send(self, code, body, ctype):
        self.send_response(code)
        self.send_header("Content-Type", ctype)
        self.send_header("Content-Length", str(len(body)))
        self.send_header("Cache-Control", "no-store")
        self.end_headers()
        self.wfile.write(body)

    def _json(self, obj):
        self._send(200, json.dumps(obj).encode("utf-8"), "application/json")

    def _body_json(self):
        try:
            n = int(self.headers.get("Content-Length", "0") or "0")
            if n <= 0:
                return None
            return json.loads(self.rfile.read(n).decode("utf-8"))
        except (ValueError, json.JSONDecodeError):
            return None

    def do_GET(self):
        url = urlparse(self.path)
        if url.path in ("/", "/index.html"):
            with open(os.path.join(ROOT, "index.html"), "rb") as f:
                self._send(200, f.read(), "text/html; charset=utf-8")
        elif url.path in ("/config", "/config.html"):
            with open(os.path.join(DATA, "index.html"), "rb") as f:
                self._send(200, f.read(), "text/html; charset=utf-8")
        elif url.path in ("/akira-expanded.woff2", "/switzer-latin.woff2"):
            with open(os.path.join(DATA, os.path.basename(url.path)), "rb") as f:
                self._send(200, f.read(), "font/woff2")
        elif url.path == "/frame.png":
            self._send(200, STATE.png(), "image/png")
        elif url.path == "/api/state":
            self._json(STATE.snapshot())
        elif url.path == "/api/config":
            self._json(STATE.config_json())
        elif url.path == "/api/keycodes":
            self._json(KEYCODES)
        else:
            self._send(404, b"not found", "text/plain")

    def do_POST(self):
        url = urlparse(self.path)
        q = parse_qs(url.query)
        p = {k: v[0] for k, v in q.items()}
        if url.path == "/api/key":
            try:
                idx = int(p.get("i", "-1"))
            except ValueError:
                idx = -1
            with STATE.lock:
                STATE.key(idx, p.get("down") == "1")
            self._json(STATE.snapshot())
        elif url.path == "/api/encoder":
            with STATE.lock:
                STATE.encoder(p.get("action", ""))
            self._json(STATE.snapshot())
        elif url.path == "/api/set":
            with STATE.lock:
                STATE.set(p)
            self._json(STATE.snapshot())
        elif url.path == "/api/layer":
            body = self._body_json()
            if not isinstance(body, dict):
                self._json({"ok": False})
                return
            try:
                index = int(body.get("index", -1))
            except (TypeError, ValueError):
                index = -1
            ok = STATE.set_layer(index)
            self._json({"ok": ok})
        elif url.path == "/api/config":
            body = self._body_json()
            ok = STATE.apply_config(body)
            self._json({"ok": ok})
        elif url.path == "/api/reset":
            STATE.reset()
            self._json({"ok": True})
        else:
            self._send(404, b"not found", "text/plain")
            return


# --- CLI ---------------------------------------------------------------------
def snapshot(path, layer=0, pressed=(), volume=50, bt=False, ble=False,
             toast="", scale=1):
    ensure_built()
    layers = default_layers()
    layer = max(0, min(len(layers) - 1, layer))
    l = layers[layer]
    rgb = render_raw(layer, l["name"], l["keys"], pressed=pressed, volume=volume,
                     bt=bt, ble=ble, toast=toast)
    with open(path, "wb") as f:
        f.write(encode_png(rgb, scale=scale))
    print("wrote", path)


def main():
    ap = argparse.ArgumentParser(description="MacroPad display + config emulator")
    ap.add_argument("--port", type=int, default=8765)
    ap.add_argument("--snapshot", metavar="PNG",
                    help="render one frame to a PNG and exit")
    ap.add_argument("--layer", type=int, default=0)
    ap.add_argument("--pressed", default="", help="comma-separated key indices 0..11")
    ap.add_argument("--volume", type=int, default=50)
    ap.add_argument("--bt", choices=["off", "adv", "conn"], default="off")
    ap.add_argument("--toast", default="")
    ap.add_argument("--scale", type=int, default=1)
    ap.add_argument("--rebuild", action="store_true")
    args = ap.parse_args()

    ensure_built(force=args.rebuild)

    if args.snapshot:
        pressed = [int(x) for x in args.pressed.split(",") if x.strip()]
        snapshot(args.snapshot, layer=args.layer, pressed=pressed,
                 volume=args.volume, bt=args.bt != "off",
                 ble=args.bt == "conn", toast=args.toast, scale=args.scale)
        return

    server = ThreadingHTTPServer(("127.0.0.1", args.port), Handler)
    print("MacroPad display emulator: http://127.0.0.1:%d/" % args.port)
    print("MacroPad config UI:        http://127.0.0.1:%d/config.html" % args.port)
    print("Press Ctrl+C to stop.")
    try:
        server.serve_forever()
    except KeyboardInterrupt:
        pass


if __name__ == "__main__":
    main()
