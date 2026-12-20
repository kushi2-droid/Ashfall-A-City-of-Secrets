#!/usr/bin/env python3
"""Modern sleek 2020s rainy-noir grand-tourer coupe (64x32, 3 turn views) + shadow.

Original procedural 3D-shaded artwork, fully swappable for future Blender renders.
Does NOT copy or trace any reference image. Uses a sleek satin midnight-metallic
graphite/steel palette with a full-width smoked crimson LED lightbar, fastback glass,
sculpted ducktail lip, wide rear haunches, aero diffuser, quad exhausts, and genuine
3/4 side-panel rotation on left/right turn frames.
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

# Modern sleek metallic midnight-graphite / sapphire-gunmetal 16-color palette
# Index 0 is ALWAYS transparent.
MODERN_COUPE_PAL = [
    (0, 0, 0),       # 0: transparent
    (10, 12, 18),    # 1: deepest tire / wheel well / aero diffuser black
    (20, 26, 36),    # 2: smoked glass / dark trim
    (28, 36, 50),    # 3: metallic body shadow
    (46, 58, 76),    # 4: metallic body low-mid
    (68, 84, 108),   # 5: metallic body mid
    (102, 124, 152), # 6: metallic body upper sheen
    (156, 182, 212), # 7: crisp cool rain-slick specular highlight
    (226, 238, 248), # 8: bright specular / license plate highlight
    (96, 14, 24),    # 9: smoked LED housing dark crimson
    (228, 28, 44),   # 10: bright modern LED crimson core
    (255, 112, 64),  # 11: glowing LED blade inner core / amber turn tip
    (38, 60, 84),    # 12: tinted fastback glass dark cyan-slate
    (118, 168, 206), # 13: sleek glass diagonal sky reflection
    (138, 150, 166), # 14: brushed titanium trim / exhaust / plate shade
    (24, 28, 38),    # 15: carbon rear diffuser / dark panel recess
]


def flatten_pal(rgb_list):
    out = []
    for r, g, b in rgb_list:
        out.extend((r, g, b))
    while len(out) < 256 * 3:
        out.append(0)
    return out


def bayer_pick(x: int, y: int, t: float, c_lo: int, c_hi: int) -> int:
    thr = (BAYER4[y & 3][x & 3] + 0.5) / 16.0
    return c_hi if t > thr else c_lo


def clamp(v: float, lo: float = 0.0, hi: float = 1.0) -> float:
    return lo if v < lo else (hi if v > hi else v)


def shade_metallic(x: int, y: int, nx: float, base_luma: float, side_light: float = -0.18) -> int:
    # Smooth curved metallic reflection band (dark core -> bright shoulder -> soft fade)
    dome = max(0.0, 1.0 - nx * nx * 0.65)
    rim = 0.16 if (0.58 < abs(nx) < 0.86) else 0.0
    luma = clamp(base_luma * (0.42 + 0.58 * dome) + rim + nx * side_light)
    scaled = luma * 4.0
    i = int(scaled)
    if i >= 4:
        return 7
    if i < 0:
        return 3
    return bayer_pick(x, y, scaled - i, 3 + i, 4 + i)


def render_modern_coupe(filename: str, turn_bias: float) -> None:
    """turn_bias: -1.0 (steering left, reveals right rear 3/4 flank), 0.0 (straight), +1.0 (right)."""
    im = Image.new("P", (64, 32), 0)
    im.putpalette(flatten_pal(MODERN_COUPE_PAL))
    px = im.load()
    w, h = 64, 32

    # Genuine 3/4 geometric offsets when steering
    ab = abs(turn_bias)
    flank_dir = 1.0 if turn_bias < 0 else (-1.0 if turn_bias > 0 else 0.0) # visible side flank when steering
    roof_cx_base = 31.5 + turn_bias * 2.6
    rear_cx_base = 31.5 + turn_bias * 0.6

    # 1. Wide low-profile modern performance rear tires (y=23..30)
    for y in range(22, 31):
        tw = 5.4 if y < 29 else 4.2
        for sgn in (-1.0, 1.0):
            tx = rear_cx_base + sgn * 19.2
            # Far-side tire tucks slightly inward during 3/4 turn
            if ab > 0.1 and sgn == -flank_dir:
                tx -= flank_dir * 1.4
            for x in range(w):
                if abs(x - tx) <= tw:
                    if y == 30 and abs(x - tx) > tw - 1.2:
                        continue
                    px[x, y] = 1 if (y >= 25 or abs(x - tx) > tw - 1.4) else 15

    # If turning, draw visible receding front/side flank tire hint & sleek side skirt
    if ab > 0.1:
        fx = rear_cx_base + flank_dir * 25.0
        for y in range(21, 29):
            for x in range(w):
                dx = (x - fx) * flank_dir
                if -2.5 <= dx <= 2.2:
                    if y >= 25:
                        px[x, y] = 1
                    elif y >= 23:
                        px[x, y] = 2

    # 2. Visible sculpted 3/4 side flank body & rear quarter window when turning (tapered smoothly into rear!)
    if ab > 0.1:
        for y in range(11, 26):
            if y < 16:
                t = (y - 11.0) / 5.0
                x_rear = rear_cx_base + flank_dir * (11.2 + t * 5.2)
                x_far = x_rear + flank_dir * (1.2 + t * 2.2)
            elif y < 21:
                t = (y - 16.0) / 5.0
                x_rear = rear_cx_base + flank_dir * (21.8 + t * 1.4)
                x_far = x_rear + flank_dir * (3.2 + t * 1.0)
            else:
                t = (y - 21.0) / 5.0
                x_rear = rear_cx_base + flank_dir * (23.2 - t * 0.6)
                x_far = x_rear + flank_dir * (4.0 - t * 1.4)
            x0, x1 = sorted((int(round(x_rear)), int(round(x_far))))
            for x in range(max(0, x0), min(w, x1 + 1)):
                if 11 <= y <= 14:
                    px[x, y] = 12 if y == 12 else 2
                elif y == 17:
                    px[x, y] = 6  # crisp side beltline reflection
                elif y >= 23:
                    px[x, y] = 2  # carbon side skirt
                elif y == 20:
                    px[x, y] = 5  # sculpted door crease
                else:
                    px[x, y] = 3 if (x + y) & 1 else 4

    # 3. Low sweeping fastback roofline & sloped tinted glass (y=8..16)
    for y in range(8, 17):
        t = (y - 8.0) / 8.0
        half_w = 10.2 + t * 6.8
        cx = roof_cx_base * (1.0 - t * 0.5) + rear_cx_base * (t * 0.5)
        for x in range(w):
            dx = abs(x - cx)
            if dx <= half_w:
                nx = (x - cx) / max(1.0, half_w)
                if y == 8:
                    # Sleek curved metallic roof edge
                    if dx <= half_w - 2.0:
                        px[x, y] = 7 if dx < half_w - 4.0 else 6
                elif y == 9:
                    px[x, y] = 6 if dx < half_w - 2.2 else 4
                elif dx >= half_w - 1.6:
                    # Razor-thin glossy black/graphite fastback pillars
                    px[x, y] = 5 if x < cx else 3
                else:
                    g_hw = half_w - 1.9
                    if 10 <= y <= 15 and dx <= g_hw:
                        # Deep smoked fastback glass with twin sleek rain-sky diagonals
                        diag = (x - cx) * 0.92 + (y - 12.2) * 1.6
                        if -5.8 < diag < -3.2 and dx < g_hw - 0.8:
                            px[x, y] = 13 if y <= 12 else 12
                        elif -8.2 < diag < -7.0:
                            px[x, y] = 12
                        elif 2.5 < diag < 3.6 and y <= 12:
                            px[x, y] = 12
                        elif y == 15:
                            px[x, y] = 1
                        else:
                            px[x, y] = 2
                    else:
                        px[x, y] = shade_metallic(x, y, nx, 0.72)

    # Flush aerodynamic side mirrors anchored tightly to cabin pillars (y=12..14)
    for sgn in (-1.0, 1.0):
        mx = int(round(roof_cx_base + sgn * 14.5))
        if 0 <= mx < w:
            px[mx, 13] = 4
            if 0 <= mx + int(sgn) < w:
                px[mx + int(sgn), 12] = 7
                px[mx + int(sgn), 13] = 3
            if 0 <= mx + int(sgn * 2) < w:
                px[mx + int(sgn * 2), 13] = 2

    # Subtle glowing shark-fin antenna centered on roof
    ant_x = int(round(roof_cx_base))
    px[ant_x, 7] = 6
    px[ant_x, 8] = 7

    # 4. Aggressive widebody rear haunches, ducktail spoiler & rear fascia (y=16..26)
    for y in range(16, 27):
        if y < 18:
            t = (y - 16.0) / 2.0
            half_w = 17.0 + t * 5.8
            luma = 0.80 - t * 0.08
        elif y < 23:
            t = (y - 18.0) / 5.0
            half_w = 22.8 + t * 1.4
            luma = 0.56 - t * 0.14
        else:
            t = (y - 23.0) / 4.0
            half_w = 24.2 - t * 1.6
            luma = 0.28 - t * 0.10

        cx = rear_cx_base
        for x in range(w):
            dx = abs(x - cx)
            if dx <= half_w:
                nx = (x - cx) / max(1.0, half_w)
                if y == 16 and dx < half_w - 2.0:
                    # Sleek dark carbon ducktail spoiler lip with bright upper specular edge
                    px[x, y] = 7 if dx < 12.0 else 6
                elif y == 17 and dx < 14.0:
                    px[x, y] = 15 if dx > 11.5 else 4
                elif y == 18:
                    # Crisp wide haunch horizon highlight crease
                    px[x, y] = 7 if dx < 11.0 else (6 if dx < half_w - 2.5 else 4)
                elif y >= 24 and dx < 15.5:
                    # Deep aggressive aero diffuser panel with vertical strakes
                    if y == 26:
                        px[x, y] = 1
                    elif y == 25 and int(round(dx)) in (5, 6):
                        px[x, y] = 15
                    elif y == 26 and int(round(dx)) in (4, 8):
                        px[x, y] = 3
                    else:
                        px[x, y] = 15 if (x & 1) else 1
                else:
                    px[x, y] = shade_metallic(x, y, nx, luma)

    # 5. SIGNATURE MODERN FULL-WIDTH SMOKED LED LIGHTBAR (y=19..21)
    bar_cx = int(round(rear_cx_base))
    bar_hw = 21
    for x in range(max(0, bar_cx - bar_hw), min(w, bar_cx + bar_hw + 1)):
        dx = abs(x - bar_cx)
        # Smoked black housing bezel
        px[x, 19] = 9 if dx > 14 else 1
        px[x, 21] = 9 if dx > 14 else 1
        if dx >= 19:
            # Outer blade amber/crimson wrap edge
            px[x, 20] = 11
            px[x, 19] = 10
        elif dx >= 13:
            # Segmented bright crimson DRL/brake blades
            px[x, 20] = 10 if (dx % 3 != 0) else 11
            px[x, 19] = 10 if dx >= 15 else 9
        elif dx >= 6:
            # Slim glowing red connecting lightbar strip
            px[x, 20] = 10
        else:
            # Center clean glowing bar + subtle dark gap accent
            px[x, 20] = 10 if (dx != 0) else 9

    # Slim modern glowing rear corner side-vents (y=22..24)
    for sgn in (-1, 1):
        vx = int(round(bar_cx + sgn * 19.5))
        for y in range(22, 25):
            if 0 <= vx < w:
                px[vx, y] = 1
                if 0 <= vx - sgn < w:
                    px[vx - sgn, y] = 15

    # 6. Sleek recessed modern rear plate (dark frame, crisp subtle silver bar)
    for y in range(22, 24):
        for x in range(bar_cx - 4, bar_cx + 5):
            if x in (bar_cx - 4, bar_cx + 4):
                px[x, y] = 1
            elif y == 22:
                px[x, y] = 8 if (x - bar_cx) % 2 == 0 else 14
            else:
                px[x, y] = 14

    # 7. Clean quad dark-chrome exhaust tips tucked into outer diffuser corners (y=25..26)
    for ex in (-13, -11, 11, 13):
        xx = bar_cx + ex
        if 0 <= xx < w:
            px[xx, 25] = 14
            px[xx, 26] = 1

    # Subtle bottom underbody contact lip (y=27)
    for x in range(max(0, bar_cx - 19), min(w, bar_cx + 20)):
        if px[x, 27] == 0:
            px[x, 27] = 1

    im.save(ASSET_DIR / filename)


def render_shadow_half() -> None:
    """Tight, soft feathered oval contact shadow (32x16 left half, flipped for right half)."""
    ref = Image.open(ASSET_DIR / "prop_car_shadow_32x16.png")
    pal = ref.getpalette()
    im = Image.new("P", (32, 16), 0)
    im.putpalette(pal)
    px = im.load()

    for y in range(16):
        for x in range(32):
            nx = (31.5 - x) / 28.0
            ny = (y - 6.8) / 5.2
            d = nx * nx + ny * ny
            if d < 0.58:
                px[x, y] = 1 if ((x + y) & 1) == 0 else (2 if d < 0.25 else 0)
            elif d < 0.96:
                if ((x + y) & 1) == 0 and (BAYER4[y & 3][x & 3] < 10):
                    px[x, y] = 1
    im.save(ASSET_DIR / "prop_car_shadow_32x16.png")


def main() -> None:
    render_modern_coupe("veh_noir_sedan_center_64x32.png", 0.0)
    render_modern_coupe("veh_noir_sedan_left_64x32.png", -1.0)
    render_modern_coupe("veh_noir_sedan_right_64x32.png", 1.0)
    render_shadow_half()
    print("Generated modern sleek 2020s coupe (3 turn views w/ 3/4 flank + LED lightbar) + shadow.")


if __name__ == "__main__":
    main()
