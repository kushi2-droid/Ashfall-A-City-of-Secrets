#!/usr/bin/env python3
"""Generate 6 original Stage 3 hero landmark & clutter placeholder PNGs (swappable for Blender renders).

Reuses the exact 16-color palettes of the existing shared sprite banks:
  - Bank 2 (prop_billboard_bldg_64x64.png):  fountain (32x32), kiosk (32x32)
  - Bank 5 (prop_billboard_brick_64x64.png): cafe (64x64), orphanage (64x64), estate_gate (64x64)
  - Bank 6 (prop_billboard_crane_32x64.png): barrier (32x16)
Index 0 is always transparent.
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


def make_indexed(w: int, h: int, ref_png: str) -> tuple[Image.Image, list]:
    ref = Image.open(ASSET_DIR / ref_png)
    pal = ref.getpalette()
    im = Image.new("P", (w, h), 0)
    im.putpalette(pal)
    return im, im.load()


def rect(px, w, h, x0, y0, x1, y1, col):
    for y in range(max(0, y0), min(h, y1 + 1)):
        for x in range(max(0, x0), min(w, x1 + 1)):
            px[x, y] = col


def drect(px, w, h, x0, y0, x1, y1, c_a, c_b, thr=8):
    for y in range(max(0, y0), min(h, y1 + 1)):
        for x in range(max(0, x0), min(w, x1 + 1)):
            px[x, y] = c_a if BAYER4[y & 3][x & 3] < thr else c_b


def gen_cafe():
    # Bank 5: 1..7 warm brick/umber, 8..11 cool slate, 12..13 glass blue, 14..15 warm amber
    im, px = make_indexed(64, 64, "prop_billboard_brick_64x64.png")
    w, h = 64, 64
    # Subtle side depth face (x=52..60)
    drect(px, w, h, 52, 26, 59, 61, 8, 9, 8)
    for y in range(28, 60):
        px[59, y] = 8
    # Main single-floor modern cafe front (x=4..52, y=26..61)
    drect(px, w, h, 4, 30, 52, 61, 9, 10, 9)
    # Dark slate roof overhang & parapet
    rect(px, w, h, 2, 24, 54, 29, 8)
    rect(px, w, h, 2, 24, 54, 25, 11)
    rect(px, w, h, 54, 25, 60, 29, 8)
    # Rooftop HVAC unit
    rect(px, w, h, 10, 18, 22, 23, 9)
    rect(px, w, h, 10, 18, 22, 19, 11)
    rect(px, w, h, 21, 19, 23, 23, 8)
    # Lit cafe sign board above awning
    rect(px, w, h, 15, 31, 41, 37, 1)
    rect(px, w, h, 16, 32, 40, 36, 14)
    for x in range(19, 38, 4):
        rect(px, w, h, x, 33, x + 1, 35, 1)
    # Striped warm-brick/amber awning projecting forward (y=38..43)
    for x in range(4, 53):
        col = 15 if ((x // 4) & 1) == 0 else 5
        for y in range(38, 42):
            px[x, y] = col if y < 41 else (14 if col == 15 else 3)
        px[x, 42] = 2
    # Glowing modern glass bays + door
    for bx0, bx1 in ((7, 21), (24, 32), (35, 49)):
        if bx0 == 24:
            # Glass double entrance door
            rect(px, w, h, bx0, 44, bx1, 61, 1)
            drect(px, w, h, bx0 + 1, 45, bx1 - 1, 59, 14, 15, 8)
            rect(px, w, h, 28, 45, 28, 60, 1)
        else:
            rect(px, w, h, bx0, 45, bx1, 57, 1)
            drect(px, w, h, bx0 + 1, 46, bx1 - 1, 56, 14, 15, 6)
            rect(px, w, h, bx0 + 1, 46, bx1 - 1, 48, 15)
            # Subtle blue rain reflection streak
            px[bx0 + 3, 52] = 13
            px[bx0 + 4, 51] = 13
            px[bx0 + 3, 53] = 12
            # Lower stallriser panel
            rect(px, w, h, bx0, 58, bx1, 61, 3)
    # Wet pavement base trim
    rect(px, w, h, 3, 62, 60, 63, 8)
    rect(px, w, h, 4, 62, 52, 62, 10)
    im.save(ASSET_DIR / "prop_hero_cafe_64x64.png")


def gen_orphanage():
    im, px = make_indexed(64, 64, "prop_billboard_brick_64x64.png")
    w, h = 64, 64
    # Main weathered brick mass (x=6..54, y=22..62)
    drect(px, w, h, 6, 22, 52, 62, 4, 5, 9)
    # Side shaded depth wall (x=53..60)
    drect(px, w, h, 53, 24, 59, 62, 2, 3, 8)
    # Pitched slate gable roof
    for i in range(15):
        y = 22 - i
        rect(px, w, h, 5 + i, y, 53 - i, y, 9 if (i % 3 != 0) else 10)
        rect(px, w, h, 53 - i, y, 60 - min(i, 6), y, 8)
    # Central stone pediment/gable triangle
    for i in range(11):
        rect(px, w, h, 20 + i, 22 - i, 38 - i, 22 - i, 10 if i < 9 else 11)
    # Stone cornice line
    rect(px, w, h, 5, 22, 53, 23, 11)
    rect(px, w, h, 5, 42, 53, 43, 10)
    # Dorm windows (dim amber & cool glass)
    for row_y, cols in ((27, (10, 19, 34, 43)), (46, (10, 43))):
        for wx in cols:
            lit = (wx in (19, 43)) if row_y == 27 else (wx == 10)
            rect(px, w, h, wx, row_y, wx + 5, row_y + 9, 1)
            drect(px, w, h, wx + 1, row_y + 1, wx + 4, row_y + 8, 14 if lit else 12, 15 if lit else 13, 8)
            rect(px, w, h, wx, row_y + 10, wx + 5, row_y + 10, 11)
    # Arched central front door & stone steps
    rect(px, w, h, 23, 45, 35, 62, 10)
    rect(px, w, h, 25, 47, 33, 62, 1)
    drect(px, w, h, 26, 48, 32, 60, 2, 3, 8)
    rect(px, w, h, 26, 46, 32, 46, 11)
    rect(px, w, h, 21, 61, 37, 63, 11)
    # Vertical drainpipe & iron fence accents
    rect(px, w, h, 51, 24, 51, 61, 8)
    for fx in range(4, 21, 3):
        rect(px, w, h, fx, 56, fx, 63, 1)
    for fx in range(39, 55, 3):
        rect(px, w, h, fx, 56, fx, 63, 1)
    rect(px, w, h, 4, 57, 20, 57, 1)
    rect(px, w, h, 39, 57, 54, 57, 1)
    im.save(ASSET_DIR / "prop_hero_orphanage_64x64.png")


def gen_estate_gate():
    im, px = make_indexed(64, 64, "prop_billboard_brick_64x64.png")
    w, h = 64, 64
    # Flanking low stone perimeter walls
    drect(px, w, h, 0, 42, 11, 63, 8, 9, 8)
    drect(px, w, h, 52, 42, 63, 63, 8, 9, 8)
    rect(px, w, h, 0, 40, 11, 41, 11)
    rect(px, w, h, 52, 40, 63, 41, 11)
    # Twin tall rusticated stone gate pillars
    for px0 in (10, 44):
        drect(px, w, h, px0, 20, px0 + 9, 63, 9, 10, 8)
        rect(px, w, h, px0 + 8, 20, px0 + 9, 63, 8)
        rect(px, w, h, px0 - 1, 18, px0 + 10, 20, 11)
        rect(px, w, h, px0, 58, px0 + 9, 63, 8)
        # Pillar cap & glowing estate lantern orb
        rect(px, w, h, px0 + 2, 15, px0 + 7, 17, 1)
        rect(px, w, h, px0 + 3, 11, px0 + 6, 15, 14)
        rect(px, w, h, px0 + 4, 12, px0 + 5, 14, 15)
        rect(px, w, h, px0 + 2, 10, px0 + 7, 10, 1)
    # Overhead wrought-iron estate arch (y=12..24)
    for x in range(19, 45):
        t = abs(x - 31.5) / 13.0
        ay = int(12 + t * t * 12)
        rect(px, w, h, x, ay, x, ay + 2, 1)
        px[x, ay] = 10 if (x % 4 == 0) else 1
    # Twin wrought-iron vertical bars (open slightly in center for ominous approach!)
    for x in range(20, 30, 2):
        rect(px, w, h, x, 24, x, 62, 1)
        px[x, 23] = 14 if (x % 4 == 0) else 11
    for x in range(34, 44, 2):
        rect(px, w, h, x, 24, x, 62, 1)
        px[x, 23] = 14 if (x % 4 == 0) else 11
    # Horizontal iron crossbars & brass medallions
    for ry in (30, 44, 58):
        rect(px, w, h, 20, ry, 29, ry + 1, 1)
        rect(px, w, h, 34, ry, 43, ry + 1, 1)
    rect(px, w, h, 24, 36, 26, 38, 14)
    rect(px, w, h, 37, 36, 39, 38, 14)
    im.save(ASSET_DIR / "prop_hero_estate_gate_64x64.png")


def gen_fountain():
    # Bank 2: 1..8 slate/stone, 9..11 water blue, 12..14 amber uplight
    im, px = make_indexed(32, 32, "prop_billboard_bldg_64x64.png")
    w, h = 32, 32
    # Shadow skirt
    rect(px, w, h, 3, 27, 28, 30, 1)
    # Stone basin base (angled octagonal feel)
    drect(px, w, h, 3, 19, 28, 27, 5, 6, 8)
    rect(px, w, h, 2, 18, 29, 20, 8)
    rect(px, w, h, 4, 26, 27, 27, 4)
    # Rippling plaza water surface
    drect(px, w, h, 5, 19, 26, 21, 9, 10, 8)
    for x in (8, 13, 20, 23):
        px[x, 20] = 11
    # Central monument spire / obelisk
    drect(px, w, h, 12, 8, 19, 19, 6, 7, 8)
    rect(px, w, h, 14, 3, 17, 8, 8)
    rect(px, w, h, 15, 1, 16, 3, 14)
    # Soft water spray & amber rim light
    px[11, 14] = 11
    px[10, 16] = 10
    px[20, 14] = 11
    px[21, 16] = 10
    rect(px, w, h, 13, 13, 18, 14, 13)
    im.save(ASSET_DIR / "prop_hero_fountain_32x32.png")


def gen_kiosk():
    im, px = make_indexed(32, 32, "prop_billboard_bldg_64x64.png")
    w, h = 32, 32
    # Sloped canopy roof
    rect(px, w, h, 2, 7, 29, 10, 4)
    rect(px, w, h, 2, 7, 29, 8, 7)
    rect(px, w, h, 3, 10, 28, 11, 1)
    # Steel corner posts
    rect(px, w, h, 4, 11, 5, 30, 2)
    rect(px, w, h, 26, 11, 27, 30, 2)
    # Warm backlit poster panel (left) + glass shelter bay (right)
    rect(px, w, h, 7, 13, 14, 27, 1)
    drect(px, w, h, 8, 14, 13, 26, 12, 13, 8)
    rect(px, w, h, 9, 16, 12, 19, 14)
    drect(px, w, h, 16, 14, 25, 25, 9, 10, 9)
    px[18, 17] = 11
    px[19, 16] = 11
    # Bench bar
    rect(px, w, h, 15, 26, 25, 27, 6)
    rect(px, w, h, 2, 30, 29, 31, 3)
    im.save(ASSET_DIR / "prop_billboard_kiosk_32x32.png")


def gen_barrier():
    # Bank 6: 1..6 concrete/steel, 7..10 orange/rust, 14 yellow, 15 red
    im, px = make_indexed(32, 16, "prop_billboard_crane_32x64.png")
    w, h = 32, 16
    # Sloped jersey barrier silhouette
    rect(px, w, h, 1, 11, 30, 14, 3)
    rect(px, w, h, 2, 7, 29, 10, 4)
    rect(px, w, h, 4, 4, 27, 6, 5)
    rect(px, w, h, 4, 4, 27, 4, 6)
    # Diagonal hazard stripes (amber + orange-red)
    for y in range(5, 10):
        for x in range(4, 28):
            if ((x + y) // 4) & 1:
                px[x, y] = 14 if y < 8 else 10
            else:
                px[x, y] = 15 if y < 8 else 8
    # Ground contact shadow
    rect(px, w, h, 0, 14, 31, 15, 1)
    im.save(ASSET_DIR / "prop_clutter_barrier_32x16.png")


def main():
    ASSET_DIR.mkdir(parents=True, exist_ok=True)
    gen_cafe()
    gen_orphanage()
    gen_estate_gate()
    gen_fountain()
    gen_kiosk()
    gen_barrier()
    print("Generated 6 original Stage 3 hero landmark & clutter PNGs in", ASSET_DIR)


if __name__ == "__main__":
    main()
