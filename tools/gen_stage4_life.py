#!/usr/bin/env python3
"""Generate 6 original Stage 4 ambient life sprites (swappable for Blender renders).

Reuses existing shared sprite palette banks (index 0 always transparent):
  Traffic cars (32x16, 8 tiles each = 24 tiles):
    - veh_traffic_taxi_32x16.png   (Bank 6: amber-yellow noir cab)
    - veh_traffic_sedan_32x16.png  (Bank 2: dark slate-silver sedan)
    - veh_traffic_van_32x16.png    (Bank 7: white/cyan city delivery van)
  Pedestrians (16x32, 8 tiles each = 24 tiles):
    - char_ped_coat_16x32.png      (Bank 5: trenchcoat commuter)
    - char_ped_umbrella_16x32.png  (Bank 2: commuter w/ umbrella)
    - char_ped_jacket_16x32.png    (Bank 6: orange-jacket worker)
"""
from __future__ import annotations

from pathlib import Path
from PIL import Image

ASSET_DIR = Path("assets/placeholders")

BAYER4 = (
    (0, 8, 2, 10),
    (12, 4, 14, 6),
    (3, 11, 1, 9),
    (15, 7, 13, 5),
)


def make_indexed(w: int, h: int, ref_png: str):
    ref = Image.open(ASSET_DIR / ref_png)
    im = Image.new("P", (w, h), 0)
    im.putpalette(ref.getpalette())
    return im, im.load()


def rect(px, w, h, x0, y0, x1, y1, col):
    for y in range(max(0, y0), min(h, y1 + 1)):
        for x in range(max(0, x0), min(w, x1 + 1)):
            px[x, y] = col


def drect(px, w, h, x0, y0, x1, y1, c_a, c_b, thr=8):
    for y in range(max(0, y0), min(h, y1 + 1)):
        for x in range(max(0, x0), min(w, x1 + 1)):
            px[x, y] = c_a if BAYER4[y & 3][x & 3] < thr else c_b


def gen_taxi():
    # Modern sleek hybrid city taxi (Bank 6: 1..6 steel/black, 14 amber-yellow, 15 crimson LED)
    im, px = make_indexed(32, 16, "prop_billboard_crane_32x64.png")
    w, h = 32, 16
    # Feathered checkerboard shadow & wide low-profile tires
    for x in range(3, 29):
        if (x & 1) == 0:
            px[x, 14] = 1
    for x in range(6, 26):
        if ((x + 1) & 1) == 0:
            px[x, 15] = 1
    rect(px, w, h, 3, 12, 7, 13, 1)
    rect(px, w, h, 24, 12, 28, 13, 1)
    # Sleek tapered modern body (wider stance, lower roofline)
    drect(px, w, h, 2, 8, 29, 11, 14, 10, 12)
    rect(px, w, h, 3, 7, 28, 8, 14)
    # Sloped dark fastback cabin
    rect(px, w, h, 6, 4, 25, 7, 14)
    rect(px, w, h, 8, 3, 23, 4, 14)
    rect(px, w, h, 8, 4, 23, 6, 2)
    rect(px, w, h, 9, 4, 12, 5, 12)
    rect(px, w, h, 13, 4, 14, 4, 12)
    # Slim aero taxi roof pod
    rect(px, w, h, 13, 2, 18, 2, 14)
    rect(px, w, h, 14, 2, 17, 2, 6)
    # Full-width slim modern LED lightbar + dark rear aero bumper
    rect(px, w, h, 3, 9, 28, 9, 15)
    rect(px, w, h, 3, 8, 6, 9, 15)
    rect(px, w, h, 25, 8, 28, 9, 15)
    rect(px, w, h, 13, 9, 18, 9, 1)  # slim smoked center break
    rect(px, w, h, 2, 11, 29, 12, 2)
    rect(px, w, h, 5, 12, 26, 12, 1)
    rect(px, w, h, 13, 10, 18, 11, 6)
    rect(px, w, h, 14, 11, 17, 11, 1)
    im.save(ASSET_DIR / "veh_traffic_taxi_32x16.png")


def gen_sedan():
    # Modern sleek dark-silver executive fastback (Bank 2: 1..8 slate/silver, 9..11 cyan glass, 15 red LED)
    im, px = make_indexed(32, 16, "prop_billboard_bldg_64x64.png")
    w, h = 32, 16
    for x in range(3, 29):
        if (x & 1) == 0:
            px[x, 14] = 1
    for x in range(6, 26):
        if ((x + 1) & 1) == 0:
            px[x, 15] = 1
    rect(px, w, h, 3, 12, 7, 13, 1)
    rect(px, w, h, 24, 12, 28, 13, 1)
    drect(px, w, h, 2, 8, 29, 11, 6, 7, 10)
    rect(px, w, h, 3, 7, 28, 8, 8)
    rect(px, w, h, 6, 4, 25, 7, 5)
    rect(px, w, h, 8, 3, 23, 4, 8)
    rect(px, w, h, 8, 4, 23, 6, 9)
    rect(px, w, h, 10, 4, 14, 5, 11)
    # Full-width slim wrap-around crimson LED lightbar
    rect(px, w, h, 3, 9, 28, 9, 15)
    rect(px, w, h, 3, 8, 6, 9, 15)
    rect(px, w, h, 25, 8, 28, 9, 15)
    rect(px, w, h, 2, 11, 29, 12, 2)
    rect(px, w, h, 5, 12, 26, 12, 1)
    rect(px, w, h, 13, 10, 18, 11, 8)
    rect(px, w, h, 14, 11, 17, 11, 3)
    im.save(ASSET_DIR / "veh_traffic_sedan_32x16.png")


def gen_van():
    # Modern rounded electric delivery van w/ flush glass & vertical LED blades (Bank 7)
    ref = Image.open(ASSET_DIR / "prop_billboard_hospital_64x64.png")
    pal = ref.getpalette()
    cols = [(pal[i * 3], pal[i * 3 + 1], pal[i * 3 + 2]) for i in range(16)]
    def closest(r, g, b):
        return min(range(1, 16), key=lambda i: (cols[i][0]-r)**2 + (cols[i][1]-g)**2 + (cols[i][2]-b)**2)
    c_dk = closest(24, 30, 40)
    c_mid = closest(120, 136, 152)
    c_lt = closest(200, 214, 224)
    c_hi = closest(232, 242, 248)
    c_red = closest(210, 56, 56)
    c_gl = closest(46, 78, 106)

    im = Image.new("P", (32, 16), 0)
    im.putpalette(pal)
    px = im.load()
    w, h = 32, 16
    for x in range(4, 28):
        if (x & 1) == 0:
            px[x, 14] = c_dk
    for x in range(6, 26):
        if ((x + 1) & 1) == 0:
            px[x, 15] = c_dk
    rect(px, w, h, 4, 12, 8, 13, c_dk)
    rect(px, w, h, 23, 12, 27, 13, c_dk)
    # Smooth rounded-corner EV van body
    drect(px, w, h, 4, 3, 27, 11, c_lt, c_hi, 8)
    rect(px, w, h, 5, 2, 26, 3, c_hi)
    rect(px, w, h, 6, 1, 25, 2, c_hi)
    rect(px, w, h, 4, 11, 27, 12, c_mid)
    rect(px, w, h, 6, 12, 25, 12, c_dk)
    # Wide flush tinted rear glass + clean door seam
    rect(px, w, h, 6, 3, 25, 6, c_gl)
    rect(px, w, h, 15, 3, 16, 11, c_mid)
    # Slim vertical modern LED blades
    rect(px, w, h, 4, 5, 5, 10, c_red)
    rect(px, w, h, 26, 5, 27, 10, c_red)
    rect(px, w, h, 13, 9, 18, 10, c_dk)
    im.save(ASSET_DIR / "veh_traffic_van_32x16.png")


def gen_ped_coat():
    # Bank 5 (brick): 1..7 warm brown/tan, 8..11 cool slate, 14..15 warm skin/accent
    im, px = make_indexed(16, 32, "prop_billboard_brick_64x64.png")
    w, h = 16, 32
    rect(px, w, h, 4, 29, 11, 31, 1)  # shadow
    rect(px, w, h, 5, 22, 7, 29, 8)   # left leg
    rect(px, w, h, 8, 22, 10, 29, 9)  # right leg
    drect(px, w, h, 4, 11, 11, 22, 4, 5, 8)  # trenchcoat
    rect(px, w, h, 5, 11, 10, 12, 6)  # collar
    rect(px, w, h, 7, 13, 8, 21, 3)   # coat lapel seam
    rect(px, w, h, 5, 5, 10, 10, 7)   # head
    rect(px, w, h, 5, 4, 10, 6, 1)    # hair/cap
    im.save(ASSET_DIR / "char_ped_coat_16x32.png")


def gen_ped_umbrella():
    # Bank 2 (bldg): 1..8 slate/blue, 12..14 warm accent
    im, px = make_indexed(16, 32, "prop_billboard_bldg_64x64.png")
    w, h = 16, 32
    rect(px, w, h, 4, 29, 11, 31, 1)
    rect(px, w, h, 5, 22, 7, 29, 2)
    rect(px, w, h, 8, 22, 10, 29, 3)
    drect(px, w, h, 4, 13, 11, 22, 4, 5, 8)
    rect(px, w, h, 6, 9, 9, 12, 7)
    # Umbrella handle + curved dark slate canopy
    rect(px, w, h, 7, 7, 7, 12, 8)
    for x in range(1, 15):
        dy = abs(x - 7.5)
        top = 2 if dy < 2.5 else (3 if dy < 5 else (5 if dy < 6.5 else 6))
        rect(px, w, h, x, top, x, 8, 10 if (x % 3 == 0) else 9)
        px[x, top] = 11
        px[x, 8] = 2
    im.save(ASSET_DIR / "char_ped_umbrella_16x32.png")


def gen_ped_jacket():
    # Bank 6 (crane): 1..6 dark trousers/steel, 7..10 rust-orange jacket, 14 amber
    im, px = make_indexed(16, 32, "prop_billboard_crane_32x64.png")
    w, h = 16, 32
    rect(px, w, h, 4, 29, 11, 31, 1)
    rect(px, w, h, 5, 21, 7, 29, 2)
    rect(px, w, h, 8, 21, 10, 29, 3)
    drect(px, w, h, 4, 11, 11, 20, 9, 10, 8)
    rect(px, w, h, 4, 16, 11, 17, 14)  # reflective stripe
    rect(px, w, h, 5, 5, 10, 10, 6)
    rect(px, w, h, 5, 4, 10, 6, 1)
    im.save(ASSET_DIR / "char_ped_jacket_16x32.png")


def main():
    ASSET_DIR.mkdir(parents=True, exist_ok=True)
    gen_taxi()
    gen_sedan()
    gen_van()
    gen_ped_coat()
    gen_ped_umbrella()
    gen_ped_jacket()
    print("Generated 6 original Stage 4 ambient traffic & pedestrian PNGs in", ASSET_DIR)


if __name__ == "__main__":
    main()
