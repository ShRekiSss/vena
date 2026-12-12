#!/usr/bin/env python3
# SPDX-License-Identifier: MPL-2.0
"""VENA 1.0 screen previews: renders the app's screens at 3x from the same
coordinates, palette and strings as vena/app.c. These are mock-ups for the
README and the store page, not photographs of a device.

    python tools/mock_screen.py
"""
import math
from pathlib import Path

from PIL import Image, ImageDraw, ImageFont

ROOT = Path(__file__).resolve().parent.parent
OUT = ROOT / "docs" / "screens"
SCALE = 3
W = H = 240
BG = "#000000"
LINE = "#241e1c"
DIM = "#584e46"
GRAY = "#c8beac"
AMB = "#ff2a1a"
ACID = "#c8ff00"
HI = "#ece7dc"
WHITE = "#ffffff"

FONTS = {
    "xs": ("consola.ttf", 8),
    "s": ("consolab.ttf", 10),
    "b": ("consolab.ttf", 12),
    "l": ("consolab.ttf", 20),
}


def font(key):
    name, size = FONTS[key]
    for folder in (Path("C:/Windows/Fonts"), Path("/usr/share/fonts/truetype/dejavu")):
        p = folder / name
        if p.exists():
            return ImageFont.truetype(str(p), size * SCALE)
    return ImageFont.load_default()


class Screen:
    def __init__(self):
        self.img = Image.new("RGB", (W * SCALE, H * SCALE), BG)
        self.d = ImageDraw.Draw(self.img)
        self.f = {k: font(k) for k in FONTS}

    def rect(self, x, y, w, h, c):
        self.d.rectangle([x * SCALE, y * SCALE, (x + w) * SCALE - 1, (y + h) * SCALE - 1], fill=c)

    def text(self, x, y, key, s, c):
        self.d.text((x * SCALE, y * SCALE), s, font=self.f[key], fill=c)

    def ctext(self, y, key, s, c):
        w = self.d.textlength(s, font=self.f[key]) / SCALE
        self.text(int((W - w) / 2), y, key, s, c)

    def tw(self, key, s):
        return self.d.textlength(s, font=self.f[key]) / SCALE

    def rails(self, y0, h):
        self.rect(0, y0, 2, h, AMB)
        self.rect(238, y0, 2, h, AMB)
        if y0 == 0:
            self.rect(0, 0, W, 2, AMB)
            for x, y in ((5, 5), (232, 5), (120, 3)):
                self.rect(x, y, 3, 3, GRAY)
        if y0 + h >= 240:
            self.rect(0, 238, W, 2, AMB)

    def save(self, name):
        OUT.mkdir(parents=True, exist_ok=True)
        self.img.save(OUT / name)
        print("wrote", OUT / name)

    # ------------------------------------------------------------------ pieces
    def scope(self, x, y, w, h):
        self.rect(x, y, w, h, LINE)
        self.rect(x + 1, y + 1, w - 2, h - 2, BG)
        self.d.line([(x + 1) * SCALE, (y + h // 2) * SCALE, (x + w - 2) * SCALE, (y + h // 2) * SCALE],
                    fill=DIM, width=SCALE)
        pts = []
        for i in range(w - 4):
            t = i * 3.0 / w
            s = math.sin((t * 2 + math.sin(t) * 0.35) * math.tau)
            pts.append(((x + 2 + i) * SCALE, (y + h / 2 - s * (h / 2 - 7)) * SCALE))
        self.d.line(pts, fill=HI, width=SCALE, joint="curve")

    def bar(self, x, y, w, label, pct, value):
        self.text(x, y, "xs", label, GRAY)
        self.rect(x + 48, y + 3, w, 7, LINE)
        self.rect(x + 48, y + 3, int(w * pct / 100), 7, HI)
        self.text(x + 52 + w, y, "xs", value, AMB)

    def keys(self):
        self.rect(0, 168, W, 72, BG)
        self.rails(168, 72)
        wk = [0, 2, 4, 6, 7, 9, 11, 12, 14, 16, 18, 19, 21, 23, 24, 26]
        bk = [1, 3, 5, 8, 10, 13, 15, 17, 20, 22, 25]
        at = [0, 1, 2, 4, 5, 7, 8, 9, 11, 12, 14]
        for i in range(16):
            self.rect(8 + i * 14, 180, 13, 34, DIM)
        for i in range(11):
            self.rect(8 + at[i] * 14 + 8, 170, 11, 24, LINE)
        self.text(8, 219, "xs", "OCT", GRAY)
        self.text(30, 219, "xs", "+0", HI)
        self.text(52, 219, "xs", "VOL", GRAY)
        self.rect(76, 221, 44, 6, LINE)
        self.rect(76, 221, 33, 6, AMB)
        self.text(124, 219, "xs", "75%", GRAY)
        self.text(176, 219, "xs", "BLE --", GRAY)


def boot():
    s = Screen()
    s.rect(4, 4, W - 8, 20, AMB)
    s.text(int((W - s.tw("xs", "ANAL AUDIO x FM-1")) / 2), 9, "xs", "ANAL AUDIO x FM-1", BG)
    s.rails(0, 144)
    cx = 120
    s.rect(cx - 16, 34, 32, 24, HI)
    s.rect(cx - 11, 41, 8, 8, BG)
    s.rect(cx + 3, 41, 8, 8, BG)
    s.rect(cx - 3, 52, 6, 4, BG)
    s.rect(cx - 10, 58, 20, 8, HI)
    for dx in (-6, -1, 4):
        s.rect(cx + dx, 58, 1, 8, BG)
    wv = s.tw("l", "VENA")
    s.text(int((W - wv) / 2) - 1, 73, "l", "VENA", AMB)
    s.ctext(72, "l", "VENA", HI)
    s.ctext(100, "s", "1.0", AMB)
    wa = s.tw("xs", "FREE FW")
    wb = s.tw("xs", "poka chto")
    ws = s.tw("xs", "*")
    space = s.tw("xs", " ")
    start = int((W - (wa + space + ws + space + wb)) / 2)
    star = start + int(wa + space)
    s.text(start, 118, "xs", "FREE FW", HI)
    s.text(star, 118, "xs", "*", ACID)
    s.text(star + int(ws + space), 118, "xs", "poka chto", HI)
    s.rect(60, 132, 120, 2, AMB)
    s.rails(144, 96)
    for sy in range(6, 90, 3):
        s.rect(4, 144 + sy, 232, 1, LINE)
    s.ctext(148, "xs", "44.1kHz 24bit STEREO", GRAY)
    s.ctext(164, "xs", "2-OP FM / 32 PRESETS / 16 STEPS", DIM)
    s.rect(50, 184, 140, 10, LINE)
    s.rect(52, 186, 96, 6, AMB)
    s.ctext(206, "xs", "DO NOT INSERT INTRAVENOUSLY", AMB)
    s.save("boot.png")


def home():
    s = Screen()
    s.text(11, 9, "b", "VENA", AMB)
    s.text(10, 8, "b", "VENA", WHITE)
    s.text(150, 8, "xs", "SYNTH", AMB)
    s.text(210, 14, "xs", "STOP", HI)
    s.text(10, 30, "s", "KIK-BAZUKA", HI)
    s.text(148, 32, "xs", "KICK", AMB)
    s.text(190, 32, "xs", "1", GRAY)
    s.rails(0, 48)
    s.scope(10, 48, 220, 58)
    s.bar(10, 114, 70, "RATIO", 22, "100")
    s.bar(10, 131, 70, "INDEX", 75, "75")
    s.bar(10, 148, 70, "GRIT", 86, "86")
    s.text(158, 112, "xs", "NEW DLC", ACID)
    s.text(158, 124, "xs", "BAZUKI&CHIPSY", HI)
    s.rect(158, 138, 72, 6, LINE)
    s.rect(158, 138, 44, 6, ACID)
    s.text(158, 147, "xs", "32 PRESETS", GRAY)
    s.ctext(158, "xs", "44.1kHz 24bit STEREO", GRAY)
    s.rails(48, 120)
    s.keys()
    s.save("home.png")


def patch():
    s = Screen()
    s.text(11, 9, "b", "VENA", AMB)
    s.text(10, 8, "b", "VENA", WHITE)
    s.text(150, 8, "xs", "PATCH", AMB)
    s.text(210, 14, "xs", "STOP", HI)
    s.rails(0, 48)
    s.rect(0, 168, W, 72, BG)
    s.rails(48, 120)
    s.text(10, 50, "s", "KIK-BAZUKA", HI)
    s.text(10, 62, "xs", "KICK", AMB)
    s.text(150, 52, "xs", "1", GRAY)
    s.text(172, 52, "xs", "/", GRAY)
    s.text(180, 52, "xs", "32", GRAY)
    for i, name in enumerate(("KIK-CHIPSY", "KIK-VENA", "KIK-SOUSNITSA", "BAS-PLOTNENKAYA"), start=1):
        s.text(12, 30 + 48 + i * 14, "xs", name, DIM)
    s.text(10, 144, "xs", "PROJECT", GRAY)
    s.text(70, 144, "xs", "BAZUKI&CHIPSY", HI)
    s.text(10, 156, "xs", "K4: NEXT PROJECT", DIM)
    s.keys()
    s.save("patch.png")


def icon():
    size = 256
    img = Image.new("RGBA", (size, size), "#0a0a0a")
    d = ImageDraw.Draw(img)
    d.rectangle([8, 8, size - 9, size - 9], outline="#ff2a1a", width=10)
    sk = size // 2
    d.rectangle([sk - 66, sk - 74, sk + 66, sk + 6], fill="#ece7dc")
    d.rectangle([sk - 44, sk - 46, sk - 12, sk - 12], fill="#0a0a0a")
    d.rectangle([sk + 12, sk - 46, sk + 44, sk - 12], fill="#0a0a0a")
    d.rectangle([sk - 10, sk - 10, sk + 10, sk + 6], fill="#0a0a0a")
    d.rectangle([sk - 42, sk + 6, sk + 42, sk + 40], fill="#ece7dc")
    for dx in (-24, -8, 8, 24):
        d.rectangle([sk + dx - 4, sk + 6, sk + dx + 3, sk + 40], fill="#0a0a0a")
    OUT.mkdir(parents=True, exist_ok=True)
    img.save(OUT / "icon.png")
    img.save(ROOT / "docs" / "vena.ico", sizes=[(16, 16), (32, 32), (48, 48), (64, 64), (128, 128), (256, 256)])
    print("wrote docs/vena.ico")


if __name__ == "__main__":
    boot()
    home()
    patch()
    icon()
