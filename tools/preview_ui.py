#!/usr/bin/env python3
"""Try the web UI without a bridge.

Serves web/index.html together with a simulated bridge and
simulated WLED lamps, all on this computer. Reload the browser after a change.

  python3 tools/preview_ui.py                    # http://localhost:8700
  python3 tools/preview_ui.py --lamp wled.local  # also show a real lamp

A lamp added with --lamp is the real one: what you tap on the page happens.
"""

import argparse
import copy
import json
import random
import re
import threading
import time
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer
from pathlib import Path

PAGE = Path(__file__).resolve().parent.parent / "web" / "index.html"

# A few of WLED's effects and palettes, with the numbers they have in WLED
EFFECTS = {
    0: ("Solid", ""), 1: ("Blink", "!,Duty cycle;!,!;!;01"), 2: ("Breathe", "!;!,!;!;01"),
    9: ("Rainbow", "!,Size;;!"), 38: ("Aurora", "!,!;1,2,3;!;;sx=24,pal=50"),
    65: ("Palette", "Shift,Size,Rotation;;!;12;ix=112,c1=0,o1=1,o2=0,o3=1"),
    66: ("Fire 2012", "Cooling,Spark rate;;!;1;pal=35,sx=64,ix=160"), 74: ("Colortwinkles", "Fade speed,Spawn speed;;!;;m12=0"),
    101: ("Pacifica", "!,Angle;;!;;pal=51"), 110: ("Flow", "!,Zones;;!;;m12=1"),
    128: ("Pixels", "Fade rate,# of pixels;!,!;!;1v;m12=0"), 132: ("Gravimeter", "Rate of fall,Sensitivity;!,!;!;1v;ix=128"),
    139: ("GEQ", "Fade speed,Ripple decay;!,,Peaks;!;2f;c1=255"), 149: ("Matrix rain", "!;!;!;2"),
}
HEAT = [[0, 0, 0, 0], [64, 200, 0, 0], [128, 255, 90, 0], [192, 255, 180, 0], [255, 255, 255, 120]]
PALETTES = {
    0: ("Default", [[0, 155, 0, 213], [128, 244, 85, 0], [255, 0, 50, 252]]), 1: ("* Random Cycle", ["r"] * 4),
    2: ("* Color 1", ["c1"]), 3: ("* Colors 1&2", ["c1", "c1", "c2", "c2"]), 4: ("* Color Gradient", ["c3", "c2", "c1"]),
    5: ("* Colors Only", ["c1", "c2", "c3"]), 6: ("Party", [[0, 155, 0, 213], [128, 244, 85, 0], [255, 0, 50, 252]]),
    9: ("Ocean", [[0, 0, 20, 90], [128, 0, 110, 190], [255, 120, 210, 230]]),
    11: ("Rainbow", [[0, 255, 0, 0], [85, 0, 255, 0], [170, 0, 0, 255], [255, 255, 0, 0]]), 35: ("Fire", HEAT),
    50: ("Aurora", [[0, 1, 5, 45], [128, 0, 200, 23], [255, 1, 5, 45]]),
}

# room, name, LEDs, type, segments as (effect, palette, colors)
P, M, R, O = [170, 0, 240, 0], [225, 0, 150, 0], [255, 0, 80, 0], [255, 150, 70, 0]
LAMPS = [
    ("Living room", "Ceiling bowl", 60, "RGB", [(0, 0, [P])]), ("Living room", "Play bar left", 40, "RGB", [(0, 0, [M])]),
    ("Living room", "TV strip", 120, "RGB", [(65, 4, [R, M, P])]),
    ("Kitchen", "Counter strip", 144, "RGBCCT", [(0, 0, [O])]), ("Kitchen", "Cabinet strip", 90, "RGBW", [(0, 0, [O]), (0, 0, [P])]),
    ("Kitchen", "Ceiling panel", 256, "RGB", [(0, 0, [P])]),
    ("Dining", "Candle 1", 1, "RGB", [(0, 0, [P])]), ("Dining", "Candle 2", 1, "RGB", [(0, 0, [M])]),
    ("Dining", "Candle 3", 1, "RGB", [(0, 0, [M])]), ("Dining", "Candle 4", 1, "RGB", [(0, 0, [R])]),
    ("Bedroom", "Bulb left", 1, "RGB", [(0, 0, [[170, 0, 255, 0]])]), ("Bedroom", "Bulb right", 1, "RGB", [(0, 0, [[190, 0, 230, 0]])]),
    ("Garden", "Path spot", 12, "RGB", [(0, 0, [O])]), ("Garden", "Fence strip", 300, "RGB", [(0, 0, [P]), (0, 0, [R])]),
    ("Hall", "Hall strip", 60, "RGB", [(66, 35, [O])]), ("Office", "Desk strip", 60, "RGB", [(0, 0, [[255, 214, 170, 0]])]),
]


class Handler(BaseHTTPRequestHandler):
    protocol_version = "HTTP/1.1"

    def log_message(self, *args):
        pass

    def reply(self, body, kind="application/json", status=200):
        data = body.encode() if isinstance(body, str) else json.dumps(body).encode()
        self.send_response(status)
        self.send_header("Content-Type", kind)
        self.send_header("Content-Length", str(len(data)))
        for name in ("Origin", "Methods", "Headers"):
            self.send_header("Access-Control-Allow-" + name, "*")
        self.end_headers()
        self.wfile.write(data)

    def body(self):
        return json.loads(self.rfile.read(int(self.headers.get("Content-Length") or 0)) or b"{}")

    def do_OPTIONS(self):
        self.reply("")


class Lamp:
    """The part of a WLED device that the page uses."""

    def __init__(self, name, leds, kind, parts):
        size = max(1, leds // len(parts))
        self.name, self.log = name, []
        self.state = {"on": True, "bri": 176, "transition": 7, "ps": -1, "nl": {"on": False, "dur": 60, "mode": 1, "tbri": 0, "rem": -1},
                      "AudioReactive": {"on": False}, "seg": [
            {"id": i, "start": i * size, "stop": (i + 1) * size, "on": True, "bri": 255, "cct": 127, "fx": fx, "sx": 128, "ix": 128,
             "pal": pal, "col": (cols + [[0, 0, 0, 0]] * 3)[:3], "sel": True} for i, (fx, pal, cols) in enumerate(parts)]}
        if leds == 1:
            del self.state["AudioReactive"]
        self.info = {"ver": "16.1.0", "vid": 2612240, "name": name, "mac": "", "fxcount": 150, "palcount": len(PALETTES), "cpalcount": 0,
                     "leds": {"count": leds, "lc": {"RGB": 1, "RGBW": 3, "RGBCCT": 7}[kind]}, "fs": {"pmt": 1}}
        self.presets = {"0": {}}
        if len(parts) > 1 or leds > 100:
            self.presets["4"] = {"n": "Campfire", "on": True, "bri": 128, "seg": [dict(s, fx=66, pal=35) for s in self.state["seg"]] + [{"stop": 0}]}

    def apply(self, change):
        self.log.append(change)
        if "psave" in change:
            self.presets[str(change["psave"])] = {"n": change.get("n"), **copy.deepcopy({k: self.state[k] for k in ("on", "bri", "seg")})}
            self.info["fs"]["pmt"] += 1
            return
        if "pdel" in change:
            self.presets.pop(str(change["pdel"]), None)
            self.info["fs"]["pmt"] += 1
            return
        if "ps" in change:
            preset = copy.deepcopy(self.presets.get(str(change["ps"]), {}))
            preset["seg"] = [s for s in preset.get("seg", []) if s.get("stop")]
            self.state.update({k: v for k, v in preset.items() if k != "n"}, ps=change["ps"])
            return
        self.state["ps"] = -1
        for key, value in change.items():
            if key == "seg":
                for part in value:
                    seg = next(s for s in self.state["seg"] if s["id"] == part["id"])
                    if part.pop("fxdef", False):
                        default = re.search(r"\bpal=(\d+)", EFFECTS[part["fx"]][1])
                        seg["pal"] = int(default.group(1)) if default else 0
                    seg.update(part)
            elif key == "nl":
                self.state["nl"].update(value, rem=value.get("dur", 0) * 60 if value.get("on") else -1)
            elif key == "AudioReactive":
                self.state["AudioReactive"]["on"] = value["enabled"]
            else:
                self.state[key] = value

    def serve(self, port):
        lamp = self

        class LampHandler(Handler):
            def do_GET(self):
                pages = {
                    "/json/si": lambda: {"state": lamp.state, "info": lamp.info}, "/presets.json": lambda: lamp.presets,
                    "/json/eff": lambda: [EFFECTS.get(i, ("RSVD",))[0] for i in range(150)],
                    "/json/fxdata": lambda: [EFFECTS.get(i, ("", ""))[1] for i in range(150)],
                    "/json/pal": lambda: [PALETTES.get(i, ("Palette %d" % i,))[0] for i in range(51)],
                    "/json/palx": lambda: {"m": 0, "p": {i: c for i, (_, c) in PALETTES.items()}},
                    "/json/cfg": lambda: {"timers": {"ins": [
                        {"en": 1, "hour": 254, "min": -15, "macro": 4, "dow": 127}, {"en": 0, "hour": 7, "min": 30, "macro": 4, "dow": 31}]}},
                    "/log": lambda: lamp.log,
                }
                page = pages.get(self.path.split("?")[0])
                self.reply(page() if page else "Not found", status=200 if page else 404)

            def do_POST(self):
                lamp.apply(self.body())
                self.reply({"success": True})

        server = ThreadingHTTPServer(("127.0.0.1", port), LampHandler)
        threading.Thread(target=server.serve_forever, daemon=True).start()


def main():
    args = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    args.add_argument("--port", type=int, default=8700)
    args.add_argument("--lamp", action="append", default=[], help="address of a real WLED lamp to show as well")
    args.add_argument("--only-real", action="store_true", help="leave out the simulated lamps")
    args = args.parse_args()

    lights = [{"name": h.split(".")[0], "type": "RGB", "wledHost": h, "wledPort": 80, "mac": "", "room": ""} for h in args.lamp]
    if not args.only_real:
        for i, (room, name, leds, kind, parts) in enumerate(LAMPS[: 16 - len(lights)]):
            Lamp(name, leds, kind, parts).serve(args.port + 1 + i)
            lights.append({"name": name, "type": kind, "wledHost": "127.0.0.1", "wledPort": args.port + 1 + i, "mac": "", "room": room})
    # "until" is when a second Matter app joins, once pairing for it was opened
    bridge = {"lights": lights, "restart": False, "fabrics": 2, "until": 0}

    def status():
        if bridge["until"] and time.time() > bridge["until"]:
            bridge["until"] = 0
            bridge["fabrics"] += 1
        return {"wifi": "Preview", "ip": "127.0.0.1", "apMode": False, "matter": "Running", "lightCount": len(bridge["lights"]),
                "restartNeeded": bridge["restart"], "pairingCode": "34970112332", "pairing": "paired", "qrPayload": "MT:PREVIEW",
                "addingApp": bridge["until"] > 0, "fabrics": bridge["fabrics"], "maxFabrics": 5}

    def states():
        return {"lights": [{"on": True, "bri": 176, "epId": i + 2, "r": 120, "g": 60, "b": 0, "w": 0} for i in range(len(bridge["lights"]))]}

    class BridgeHandler(Handler):
        def do_GET(self):
            if self.path == "/":
                self.reply(PAGE.read_text(encoding="utf-8"), "text/html")
            elif self.path == "/api/config":
                self.reply({"lights": bridge["lights"]})
            elif self.path == "/api/status":
                self.reply(status())
            elif self.path == "/api/lights/state":
                self.reply(states())
            elif self.path == "/api/usage-info":
                self.reply({"shouldPrompt": False, "alwaysReport": False})
            elif self.path == "/api/logs":
                self.reply("I (1234) Web: this is a preview\n", "text/plain")
            elif self.path == "/api/wled/discover":
                time.sleep(1)
                self.reply({"devices": [{"name": "Shelf strip", "host": "127.0.0.1", "hostname": "", "port": args.port + 1, "mac": "",
                                         "ledCount": 60, "isRGBW": False, "isCCT": False, "version": "16.1.0"}]})
            elif self.path == "/api/events":
                self.send_response(200)
                self.send_header("Content-Type", "text/event-stream")
                self.send_header("Connection", "close")
                self.end_headers()
                last = None
                try:
                    while True:
                        now = [("status", status()), ("lightstate", states())]
                        text = "".join(f"event: {name}\ndata: {json.dumps(data)}\n\n" for name, data in now)
                        self.wfile.write((text if text != last else ": keepalive\n\n").encode())
                        last = text
                        time.sleep(1)
                except OSError:
                    self.close_connection = True
            else:
                self.reply("Not found", "text/plain", 404)

        def do_POST(self):
            if self.path == "/api/ota":
                self.rfile.read(int(self.headers["Content-Length"]))
                return self.reply("Not possible in the preview", "text/plain", 500)
            body = self.body()
            if self.path == "/api/config":
                def matter(lights):
                    return [{k: v for k, v in light.items() if k != "room"} for light in lights]
                bridge["restart"] |= matter(body["lights"]) != matter(bridge["lights"])
                bridge["lights"] = body["lights"]
            elif self.path == "/api/restart":
                bridge["restart"] = False
            elif self.path == "/api/pairing/open":
                if bridge["fabrics"] >= 5:
                    return self.reply({"error": "No room for another app"}, status=409)
                bridge["until"] = time.time() + 20
                return self.reply({"code": f"{random.randrange(10 ** 11):011}", "seconds": 300})
            elif self.path == "/api/pairing/close":
                bridge["until"] = 0
            self.reply({"ok": True})

    print(f"Preview: http://localhost:{args.port}  (Ctrl+C to stop)", flush=True)
    try:
        ThreadingHTTPServer(("127.0.0.1", args.port), BridgeHandler).serve_forever()
    except KeyboardInterrupt:
        pass


if __name__ == "__main__":
    main()
