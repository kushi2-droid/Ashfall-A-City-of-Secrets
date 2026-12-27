#!/usr/bin/env python3
"""Stage 7+ Visual Upgrade: True 3D Z-buffer normal-shaded vehicles, seamless
volumetric fBm skies/skylines, corner-AO 2.5D buildings & organic foliage.

100% original procedural art — never copies or traces any reference image.
Every output PNG keeps the exact GBA filename, dimensions, 16-color bank palette,
and transparent index 0 expected by Makefile + grit.
"""
from __future__ import annotations

import math
from pathlib import Path
from PIL import Image

ASSET_DIR = Path("assets/placeholders")

BAYER4 = (
    (0, 8, 2, 10),
    (12, 4, 14, 6),
    (3, 11, 1, 9),
    (15, 7, 13, 5),
)


def bayer4(x: int, y: int) -> float:
    return (BAYER4[y & 3][x & 3] + 0.5) / 16.0


def clamp(v: float, lo: float = 0.0, hi: float = 1.0) -> float:
    return lo if v < lo else (hi if v > hi else v)


def smoothstep(t: float) -> float:
    t = clamp(t)
    return t * t * (3.0 - 2.0 * t)


def hash2(ix: int, iy: int, seed: int) -> float:
    h = ((ix * 374761393) ^ (iy * 668265263) ^ (seed * 1442695041)) & 0xFFFFFFFF
    h = ((h ^ (h >> 13)) * 1274126177) & 0xFFFFFFFF
    h ^= h >> 16
    return (h & 0xFFFF) / 65535.0


def noise_tile_x(x: float, y: float, period_x: int, seed: int) -> float:
    ix0 = int(math.floor(x)) % period_x
    ix1 = (ix0 + 1) % period_x
    iy0 = int(math.floor(y))
    iy1 = iy0 + 1
    fx = smoothstep(x - math.floor(x))
    fy = smoothstep(y - math.floor(y))
    a = hash2(ix0, iy0, seed)
    b = hash2(ix1, iy0, seed)
    c = hash2(ix0, iy1, seed)
    d = hash2(ix1, iy1, seed)
    return (a * (1 - fx) + b * fx) * (1 - fy) + (c * (1 - fx) + d * fx) * fy


def fbm_tile_x(u: float, v: float, base_px: int, seed: int) -> float:
    amp = 0.52
    freq = 1
    total = 0.0
    norm = 0.0
    for o in range(4):
        p = base_px * freq
        total += amp * noise_tile_x(u * p, v * (base_px * 0.5) * freq, p, seed + o * 31)
        norm += amp
        amp *= 0.5
        freq *= 2
    return total / norm


def flatten_pal(rgb_list):
    out = []
    for r, g, b in rgb_list:
        out.extend((int(r), int(g), int(b)))
    while len(out) < 256 * 3:
        out.append(0)
    return out


# ==============================================================================
# 1. TRUE 3D Z-BUFFER + NORMAL-SHADED MODERN GRAND TOURER COUPE (0, -20, +20 deg)
# ==============================================================================
COUPE_PAL = [
    (0, 0, 0),       # 0: transparent
    (10, 12, 18),    # 1: tire / diffuser / deep shadow
    (18, 26, 40),    # 2: smoked glass / dark trim
    (26, 44, 78),    # 3: metallic sapphire-slate shadow
    (40, 68, 120),   # 4: metallic body low-mid
    (58, 96, 162),   # 5: metallic body mid (strong pop vs wet grey asphalt!)
    (92, 134, 202),  # 6: metallic body upper sheen
    (152, 188, 232), # 7: crisp cool rain-slick Fresnel specular
    (228, 238, 248), # 8: bright specular glint / plate
    (108, 14, 26),   # 9: smoked crimson LED housing
    (232, 30, 48),   # 10: bright modern LED lightbar red
    (255, 118, 56),  # 11: glowing LED inner blade / amber tip
    (38, 66, 98),    # 12: tinted fastback glass dark sky
    (128, 178, 218), # 13: glossy glass sky reflection streak
    (138, 152, 170), # 14: brushed titanium exhaust / plate shade
    (22, 30, 44),    # 15: carbon rear diffuser / dark panel recess
]


def render_3d_coupe(filename: str, yaw_deg: float) -> None:
    """Real 3D parametric grand-tourer shell projected at yaw_deg via 2x SS Z-buffer."""
    ss_w, ss_h = 128, 64
    zbuf = [[-1e9] * ss_w for _ in range(ss_h)]
    cbuf = [[0] * ss_w for _ in range(ss_h)]

    yaw = math.radians(yaw_deg)
    cy, sy = math.cos(yaw), math.sin(yaw)
    pitch = math.radians(15.0)  # chase camera slightly above looking down
    cp, sp = math.cos(pitch), math.sin(pitch)

    # Camera sits behind car (negative Z in car frame -> looking +Z), framed cleanly for full +-16 deg 3D turns
    cam_dist = 5.45
    fov_x = 126.0
    fov_y = 126.0
    cx0, cy0 = ss_w * 0.5, ss_h * 0.5 + 18.0

    def plot_pt(x: float, y: float, z: float, col: int) -> None:
        # Rotate around Y (yaw)
        xr = x * cy + z * sy
        zr = -x * sy + z * cy
        yr = y
        # Move relative to chase camera at (0, 0.96, -cam_dist)
        vx = xr
        vy = yr - 0.96
        vz = zr + cam_dist
        # Pitch camera downward (+sin moves distant/lower car smoothly toward screen center)
        yv = vy * cp + vz * sp
        zv = -vy * sp + vz * cp
        if zv <= 0.4:
            return
        sx = int(round(cx0 + (vx / zv) * fov_x))
        sy_px = int(round(cy0 - (yv / zv) * fov_y))
        if 0 <= sx < ss_w and 0 <= sy_px < ss_h:
            if -zv > zbuf[sy_px][sx]:
                zbuf[sy_px][sx] = -zv
                cbuf[sy_px][sx] = col

    def shade_paint(sx: int, sy_px: int, nx: float, ny: float, nz: float, bounce_red: float = 0.0) -> int:
        # Normalize
        ln = math.sqrt(nx * nx + ny * ny + nz * nz) + 1e-6
        nx, ny, nz = nx / ln, ny / ln, nz / ln
        # View vector points back to camera (-Z)
        vx, vy, vz = 0.0, 0.25, -0.97
        # Reflect ray for wet overcast sky dome
        dnv = nx * vx + ny * vy + nz * vz
        rx = vx - 2.0 * dnv * nx
        ry = vy - 2.0 * dnv * ny
        rz = vz - 2.0 * dnv * nz
        # Key light from upper-left sky + Fresnel rim
        l_dot = clamp(nx * -0.45 + ny * 0.78 + nz * -0.42)
        sky_refl = clamp(ry * 0.72 + 0.35)
        fresnel = max(0.0, 1.0 - abs(dnv)) ** 2.1
        # Sharp overhead lamp GGX-style highlight
        hx, hy, hz = -0.25, 0.82, -0.52
        hn = math.sqrt(hx * hx + hy * hy + hz * hz)
        spec = clamp((nx * hx + ny * hy + nz * hz) / hn) ** 14.0
        luma = clamp(0.14 + 0.38 * l_dot + 0.30 * sky_refl + 0.24 * fresnel + 0.55 * spec)
        if bounce_red > 0.35 and luma < 0.36:
            return 9 if bayer4(sx >> 1, sy_px >> 1) < bounce_red else 3
        scaled = luma * 4.0
        i = int(scaled)
        if i >= 4:
            return 7
        t = scaled - i
        return (4 + i) if t > bayer4(sx >> 1, sy_px >> 1) else (3 + i)

    def body_half_w(z: float) -> float:
        # Car length z in [-1.85 .. +1.85], rear at -1.85
        t = (z + 1.85) / 3.70
        # Wide sculpted rear haunches around t=0.14..0.32, waist, front arches
        haunch = 0.085 * math.exp(-((t - 0.16) / 0.14) ** 2)
        front_a = 0.055 * math.exp(-((t - 0.82) / 0.13) ** 2)
        taper = 0.90 if t < 0.05 else (1.0 - 0.10 * max(0.0, (t - 0.88) / 0.12))
        return (0.94 + haunch + front_a) * taper

    def deck_height(z: float) -> float:
        # Smooth grand tourer side profile: rear ducktail -> sweeping fastback roof -> hood
        if z < -1.78:
            return 0.72 + (z + 1.85) * 1.4
        if z < -1.48:
            # Ducktail spoiler rise
            t = (z + 1.78) / 0.30
            return 0.84 - 0.04 * math.sin(t * math.pi)
        if z < -0.58:
            # Fastback rear glass slope
            t = (z + 1.48) / 0.90
            return 0.82 + smoothstep(t) * 0.44
        if z < 0.38:
            # Curved roof dome
            t = (z + 0.58) / 0.96
            return 1.26 + 0.045 * math.sin(t * math.pi)
        if z < 0.96:
            t = (z - 0.38) / 0.58
            return 1.26 - smoothstep(t) * 0.44
        return 0.82 - max(0.0, (z - 1.45) * 0.32)

    def cabin_half_w(y: float, z: float) -> float:
        base_hw = body_half_w(z)
        if y <= 0.80:
            return base_hw
        t = clamp((y - 0.80) / 0.50)
        return base_hw * (1.0 - 0.34 * (t ** 1.15))

    # Sample body shell densely (top deck/roof/glass + side flanks + rear fascia)
    nz_steps = 110
    nx_steps = 76
    ny_steps = 46

    # A. Top surface: hood, roof, fastback glass, ducktail
    for iz in range(nz_steps):
        z = -1.84 + (iz / (nz_steps - 1)) * 3.68
        hw = body_half_w(z)
        h_top = deck_height(z)
        for ix in range(nx_steps):
            u = -1.0 + 2.0 * (ix / (nx_steps - 1))
            x = u * hw
            # Rounded cross-section
            in_cab = (-1.45 <= z <= 0.92) and (abs(u) < 0.72)
            if in_cab:
                cu = u / 0.72
                y = 0.82 + (h_top - 0.82) * math.sqrt(max(0.0, 1.0 - cu * cu * 0.14))
                # Determine fastback rear glass vs painted C-pillars / roof
                is_rear_glass = (-1.38 <= z <= -0.62) and (abs(cu) < 0.82)
                is_roof = (-0.62 < z <= 0.38) and (abs(cu) < 0.88)
                is_front_glass = (0.38 < z <= 0.90) and (abs(cu) < 0.82)
                if is_rear_glass or is_front_glass:
                    # Glossy diagonal sky reflection across smoked glass
                    band = (u * 1.1 + (z + 1.0) * 1.55)
                    col = 13 if (-0.42 < band < -0.10) else (12 if (-0.68 < band < -0.52 or 0.35 < band < 0.50) else 2)
                elif is_roof:
                    nx_s = u * 0.45
                    ny_s = 0.95
                    nz_s = (z + 0.10) * 0.25
                    col = shade_paint(0, 0, nx_s, ny_s, nz_s)
                    # Subtle roof specular center line highlight
                    if abs(z + 0.10) < 0.09 and abs(u) < 0.55:
                        col = 7
                else:
                    col = shade_paint(ix, iz, u * 0.8, 0.7, -0.35)
                plot_pt(x, y, z, col)
            else:
                # Wide sculpted rear/front shoulder haunches
                su = (abs(u) - 0.70) / 0.30 if abs(u) > 0.70 else 0.0
                shoulder_y = 0.81 - 0.10 * (su * su)
                if z < -1.48:
                    # Rear deck & ducktail lip
                    shoulder_y = deck_height(z) - 0.06 * (u * u)
                    if -1.78 <= z <= -1.68 and abs(u) < 0.84:
                        col = 7 if abs(u) < 0.55 else 6 # razor ducktail edge
                    else:
                        col = shade_paint(ix, iz, u * 0.45, 0.88, -0.38)
                else:
                    col = shade_paint(ix, iz, u * 0.82, 0.72, -0.18)
                plot_pt(x, shoulder_y, z, col)

    # B. Side flanks (visible dramatically on -20/+20 deg turns!)
    for sgn in (-1.0, 1.0):
        for iz in range(nz_steps):
            z = -1.80 + (iz / (nz_steps - 1)) * 3.56
            hw = body_half_w(z)
            h_top = min(0.84, deck_height(z))
            for iy in range(ny_steps):
                t = iy / (ny_steps - 1)
                y = 0.22 + t * (h_top - 0.22)
                # Wheel arch cutout around rear (z=-1.18) & front (z=+1.16) axles
                in_rw = (z + 1.18) ** 2 + (y - 0.28) ** 2 < 0.33 ** 2
                in_fw = (z - 1.16) ** 2 + (y - 0.28) ** 2 < 0.33 ** 2
                if in_rw or in_fw:
                    continue
                tumble = 0.07 * math.sin(t * math.pi)
                x = sgn * (hw + tumble - 0.04 * (1.0 - t))
                nx_s = sgn * 0.96
                ny_s = 0.32 * (t - 0.45)
                nz_s = -0.12
                if y < 0.30:
                    col = 1  # carbon side skirt
                elif 0.58 < y < 0.65:
                    col = 6 if sgn < 0 else 5  # crisp beltline reflection crease
                else:
                    col = shade_paint(iz, iy, nx_s, ny_s, nz_s)
                plot_pt(x, y, z, col)

        # Side greenhouse windows (rear quarter & door glass)
        for iz in range(52):
            z = -1.32 + (iz / 51.0) * 2.12
            h_top = deck_height(z)
            for iy in range(18):
                t = iy / 17.0
                y = 0.82 + t * (h_top - 0.84)
                x = sgn * cabin_half_w(y, z)
                is_pillar = (-0.58 < z < -0.46) or (z < -1.16) or (z > 0.68)
                if is_pillar:
                    col = 2
                else:
                    col = 13 if (0.55 < t < 0.78 and iz % 12 < 5) else 12
                plot_pt(x, y, z, col)

    # C. Rear sculpted fascia (z = -1.84): LED lightbar, plate cove, diffuser, quad exhausts
    for iy in range(38):
        t = iy / 37.0
        y = 0.22 + t * 0.62
        hw = body_half_w(-1.84) * (0.98 - 0.08 * (1.0 - t) if y < 0.36 else 1.0)
        for ix in range(88):
            u = -1.0 + 2.0 * (ix / 87.0)
            x = u * hw
            z = -1.84 - 0.03 * (1.0 - u * u)  # gentle convex rear curve
            ax = abs(u)
            if 0.60 <= y <= 0.70 and ax <= 0.94:
                # SIGNATURE FULL-WIDTH SMOKED CRIMSON LED LIGHTBAR
                if y < 0.62 or y > 0.68:
                    col = 9 if ax > 0.62 else 1
                elif ax >= 0.82:
                    col = 11  # glowing bright outer blade / turn tip
                elif ax >= 0.56 and (int(ax * 22) % 3 == 0):
                    col = 11
                elif ax < 0.03:
                    col = 9
                else:
                    col = 10
            elif 0.42 <= y <= 0.54 and ax <= 0.23:
                # Sleek recessed modern plate cove
                if ax > 0.20 or y < 0.44 or y > 0.52:
                    col = 1
                else:
                    col = 8 if (y > 0.47 and (ix % 4 < 2)) else 14
            elif y <= 0.36 and ax <= 0.66:
                # Carbon aero rear diffuser + quad dark chrome exhausts
                in_ex = (0.39 <= ax <= 0.45 or 0.50 <= ax <= 0.56) and (0.25 <= y <= 0.33)
                if in_ex:
                    col = 1 if (0.27 <= y <= 0.31 and (0.405 <= ax <= 0.435 or 0.515 <= ax <= 0.545)) else 14
                elif abs(ax - 0.20) < 0.02 or abs(ax - 0.02) < 0.02:
                    col = 3  # diffuser strake edge
                else:
                    col = 15 if (ix & 1) else 1
            elif 0.36 < y < 0.52 and ax > 0.82 and ax < 0.90:
                col = 1  # rear corner aero vent
            else:
                bounce_r = 0.65 if (0.54 <= y <= 0.60 and ax > 0.55) else 0.0
                col = shade_paint(ix, iy, u * 0.42, (t - 0.48) * 0.6, -0.92, bounce_red=bounce_r)
            plot_pt(x, y, z, col)

    # D. Wide low-profile modern performance tires
    for sgn in (-1.0, 1.0):
        for z_ax in (-1.18, 1.16):
            tx0 = sgn * (body_half_w(z_ax) - 0.14)
            for ia in range(28):
                ang = (ia / 28.0) * math.tau
                dy = math.sin(ang) * 0.30
                dz = math.cos(ang) * 0.30
                for iw in range(10):
                    tw = -0.14 + (iw / 9.0) * 0.28
                    col = 14 if (abs(dy * dy + dz * dz) < 0.16 ** 2 and iw in (0, 9)) else 1
                    plot_pt(tx0 + tw * sgn, 0.30 + dy, z_ax + dz, col)

    # E. Flush side mirrors anchored cleanly to front A-pillars
    for sgn in (-1.0, 1.0):
        mx = sgn * (body_half_w(0.55) + 0.08)
        for dx in (-0.06, 0.0, 0.06):
            for dy in (-0.03, 0.03):
                plot_pt(mx + dx, 0.89 + dy, 0.52, 7 if dy > 0 else 2)

    # Clean 1-pass interior pinhole gap fill on 2x SS buffer before downsampling
    filled = [row[:] for row in cbuf]
    for y in range(1, ss_h - 1):
        for x in range(1, ss_w - 1):
            if cbuf[y][x] == 0:
                nbs = [cbuf[y][x - 1], cbuf[y][x + 1], cbuf[y - 1][x], cbuf[y + 1][x]]
                nz = [c for c in nbs if c != 0]
                if len(nz) >= 3:
                    filled[y][x] = nz[0]
    cbuf = filled

    # Downsample 2x supersampled Z-buffer -> crisp 64x32 GBA sprite
    im = Image.new("P", (64, 32), 0)
    im.putpalette(flatten_pal(COUPE_PAL))
    px = im.load()
    for y in range(32):
        for x in range(64):
            # Majority / center-priority pick so thin LED bar & exhausts stay razor sharp
            samples = [
                cbuf[y * 2][x * 2],
                cbuf[y * 2][x * 2 + 1],
                cbuf[y * 2 + 1][x * 2],
                cbuf[y * 2 + 1][x * 2 + 1],
            ]
            nz = [s for s in samples if s != 0]
            if not nz:
                continue
            # Prefer glowing LEDs (10, 11) so they never get swallowed by dark housing
            if 11 in nz and nz.count(11) >= 1:
                px[x, y] = 11
            elif 10 in nz and nz.count(10) >= 1:
                px[x, y] = 10
            elif 7 in nz and nz.count(7) >= 2:
                px[x, y] = 7
            else:
                px[x, y] = max(set(nz), key=nz.count)
    im.save(ASSET_DIR / filename)


# ==============================================================================
# 2. SEAMLESS MULTI-OCTAVE VOLUMETRIC fBm SKIES & LAYERED SKYLINES (10 PNGs)
# ==============================================================================
def render_sky_noir() -> None:
    """256x32 seamless overcast storm cloud band (rows 0..3 of BG1 sky)."""
    ref = Image.open(ASSET_DIR / "tileset_sky_noir_tiles.png")
    pal = ref.getpalette()
    im = Image.new("P", (256, 32), 0)
    im.putpalette(pal)
    px = im.load()
    for y in range(32):
        v = y / 31.0
        for x in range(256):
            u = x / 256.0
            n1 = fbm_tile_x(u, v, 8, seed=11)
            n2 = fbm_tile_x(u, v + 0.14, 12, seed=47)
            # Soft glowing cloud tops & deeper indigo storm base
            cloud = clamp((n1 * 0.65 + n2 * 0.35 - 0.15) * 1.15)
            # Vertical horizon lift (bottom rows blend gently into skyline tops!)
            sky_luma = clamp(0.10 + v * 0.38 + cloud * 0.36)
            scaled = sky_luma * 6.0  # maps smoothly across ramp 1..7
            idx = int(scaled)
            t = scaled - idx
            c = idx + 1 + (1 if t > bayer4(x, y) else 0)
            px[x, y] = max(1, min(7, c))
    im.save(ASSET_DIR / "tileset_sky_noir_tiles.png")


def draw_skyline_tower(px, x0: int, w: int, top_y: int, seed: int, lit_warm: bool = True) -> None:
    """Atmospheric distant skyscraper with vertical mist gradient + curtain-wall glass."""
    h_bot = 39
    side_w = max(2, w // 5)
    for y in range(max(0, top_y), h_bot):
        h_frac = (y - top_y) / max(1.0, (h_bot - top_y))
        for x in range(x0, x0 + w):
            xx = x % 256
            if x >= x0 + w - side_w:
                # Shaded side edge fades gently toward mist near bottom
                px[xx, y] = 10 if (h_frac > 0.55 and bayer4(xx, y) < h_frac) else 9
            elif y == top_y:
                px[xx, y] = 12  # crisp roof rim light
            else:
                # Subtle horizontal floor banding + vertical mist fade
                base_c = 11 if (y % 4 == 0) else 10
                if h_frac > 0.65 and bayer4(xx, y) < (h_frac - 0.35):
                    base_c = 12
                px[xx, y] = base_c
                # Tiny warm or cool lit office windows
                lx = x - x0
                if 1 <= lx < w - side_w - 1 and (lx % 3 == 1) and (y % 3 == 1):
                    r = hash2(lx, y, seed)
                    if r > 0.80:
                        px[xx, y] = 14 if lit_warm else 13
                    elif r > 0.68:
                        px[xx, y] = 13


def render_district_sky(name: str, mode: str, seed: int) -> None:
    """256x40 seamless lower volumetric sky + rich atmospheric district skyline."""
    ref = Image.open(ASSET_DIR / name)
    pal = ref.getpalette()
    im = Image.new("P", (256, 40), 0)
    im.putpalette(pal)
    px = im.load()

    # 1. Smooth volumetric lower clouds + luminous horizon mist glow
    for y in range(40):
        v = y / 39.0
        for x in range(256):
            u = x / 256.0
            n = fbm_tile_x(u, v, 8, seed=seed)
            # Soft glowing cloud band peaks near v=0.60..0.90 matching ref horizon glow
            glow = math.exp(-((v - 0.78) / 0.38) ** 2) * 0.42
            luma = clamp(0.30 + v * 0.34 + (n - 0.42) * 0.50 + glow)
            # Optional soft break-in-clouds beacon sun/moon glow on Beach
            if mode == "beach":
                dx = (u - 0.42)
                if dx > 0.5: dx -= 1.0
                if dx < -0.5: dx += 1.0
                dy = (v - 0.52)
                luma = clamp(luma + 0.34 * math.exp(-(dx * dx * 18.0 + dy * dy * 10.0)))
            scaled = luma * 7.0
            idx = int(scaled)
            t = scaled - idx
            c = idx + 1 + (1 if t > bayer4(x, y) else 0)
            px[x, y] = max(2, min(8, c))

    # 2. Atmospheric district silhouette layer (palette 9..15)
    if mode == "downtown":
        towers = [(4, 24, 10), (30, 18, 16), (52, 28, 6), (84, 20, 18), (108, 22, 12),
                  (134, 30, 5), (168, 18, 15), (190, 26, 9), (220, 22, 14), (244, 14, 20)]
        for i, (tx, tw, ty) in enumerate(towers):
            draw_skyline_tower(px, tx, tw, ty, seed + i * 7, lit_warm=True)
            # Rooftop spire on tall towers
            if ty <= 10:
                sx = (tx + tw // 2) % 256
                for sy in range(max(0, ty - 5), ty):
                    px[sx, sy] = 12
                if ty - 5 >= 0:
                    px[sx, ty - 5] = 15  # red aviation beacon
    elif mode == "beach":
        # Distant misty coastal headland + low resort blocks + pier cranes
        for x in range(256):
            u = x / 256.0
            ridge = int(28 - 5.5 * math.sin(u * math.tau * 2.0 + 0.5) - 3.0 * math.sin(u * math.tau * 5.0))
            for y in range(max(18, ridge), 39):
                px[x, y] = 12 if y > 34 else (11 if y > ridge + 2 else 10)
        draw_skyline_tower(px, 28, 22, 16, seed + 1, lit_warm=True)
        draw_skyline_tower(px, 166, 18, 14, seed + 2, lit_warm=True)
        px[175, 13] = 14
        # Ocean horizon shimmer strip at y=36..39
        for x in range(256):
            px[x, 37] = 10
            px[x, 38] = 11 if (x & 3) else 13
            px[x, 39] = 9
    elif mode == "port":
        for i in range(6):
            cx = (i * 44 + 8) % 256
            draw_skyline_tower(px, cx, 18, 26, seed + i, lit_warm=False)
            # Harbor gantry crane boom silhouettes
            for y in range(10, 32):
                px[(cx + 8) % 256, y] = 9
            for dx in range(-8, 18):
                px[(cx + 8 + dx) % 256, 12] = 10
            px[(cx + 22) % 256, 11] = 14
    elif mode == "industrial":
        for i in range(5):
            cx = (i * 52 + 6) % 256
            draw_skyline_tower(px, cx, 30, 24, seed + i, lit_warm=True)
            sx = (cx + 22) % 256
            for y in range(8, 24):
                px[sx, y] = 9
                px[(sx + 1) % 256, y] = 10
                px[(sx + 2) % 256, y] = 11
            px[sx, 8] = 15
    elif mode == "estate":
        # Misty forested ridge + distant hilltop estate lights
        for x in range(256):
            u = x / 256.0
            ridge = int(23 - 7.0 * math.sin(u * math.tau + 0.4) - 2.5 * math.cos(u * math.tau * 3.0))
            for y in range(max(12, ridge), 40):
                px[x, y] = 9 if y < ridge + 3 else (10 if y < 34 else 11)
        draw_skyline_tower(px, 118, 24, 15, seed + 3, lit_warm=True)
    elif mode == "airport":
        for x in range(256):
            for y in range(32, 40):
                px[x, y] = 10 if y > 35 else 11
        draw_skyline_tower(px, 42, 48, 26, seed + 1, lit_warm=False)
        draw_skyline_tower(px, 158, 44, 26, seed + 2, lit_warm=False)
        # Control tower silhouette
        for y in range(10, 32):
            for dx in range(6):
                px[(120 + dx) % 256, y] = 10 if dx < 4 else 9
        for dx in range(-3, 9):
            px[(120 + dx) % 256, 10] = 13
            px[(120 + dx) % 256, 11] = 12
        px[123, 8] = 15
    else:
        # Old Ashfall / Residential / Hospital balanced urban skyline
        for i in range(9):
            tx = (i * 29 + 4) % 256
            tw = 16 + (i % 3) * 6
            ty = 15 + ((i * 7 + seed) % 13)
            draw_skyline_tower(px, tx, tw, ty, seed + i * 5, lit_warm=(mode != "hospital"))

    # Bottom haze ground blend line (seamless into Mode-7 horizon!)
    for x in range(256):
        px[x, 39] = 11 if (x % 2 == 0) else 10
    im.save(ASSET_DIR / name)


# ==============================================================================
# 3. AO-SHADED 2.5D BUILDINGS & VOLUMETRIC FOLIAGE (exact bank palettes!)
# ==============================================================================
def upgrade_building(filename: str, wall_lo: int, wall_mid: int, wall_hi: int,
                     side_dk: int, side_mid: int, glass_dk: int, glass_lt: int,
                     lit_a: int, lit_b: int, trim_hi: int, floors: int, cols: int,
                     seed: int, gable: bool = False) -> None:
    """Upgrade a 64x64 2.5D building with corner AO, glass reflections & sloped side wall."""
    ref = Image.open(ASSET_DIR / filename)
    pal = ref.getpalette()
    im = Image.new("P", (64, 64), 0)
    im.putpalette(pal)
    px = im.load()

    w_front = 48
    x0 = 2
    y_roof = 18 if gable else 8
    y_bot = 62

    # Pitched gable roof if Residential house
    if gable:
        for i in range(15):
            y = y_roof - i
            lx0 = x0 - 1 + i
            lx1 = x0 + w_front + 1 - i
            for x in range(lx0, lx1 + 1):
                px[x, y] = side_mid if (i % 3 == 0) else side_dk
            # Shaded receding side roof slope
            for x in range(lx1, min(63, lx1 + 10 - i // 3)):
                px[x, y] = side_dk

    # Main front facade w/ subtle height gradient + corner AO
    for y in range(y_roof, y_bot + 1):
        vf = (y - y_roof) / max(1.0, y_bot - y_roof)
        for x in range(x0, x0 + w_front):
            # Subtle top cornice AO & bottom ground grime AO
            ao = 0.0
            if y < y_roof + 3: ao += 0.35
            if y > y_bot - 6: ao += 0.32 * ((y - (y_bot - 6)) / 6.0)
            if x == x0 or x == x0 + w_front - 1: ao += 0.25
            n = (hash2(x, y, seed) - 0.5) * 0.14
            luma = clamp(0.66 - vf * 0.26 - ao + n)
            if y == y_roof or y == y_roof + 1:
                px[x, y] = trim_hi if y == y_roof else side_mid
            elif luma < 0.34:
                px[x, y] = wall_lo
            elif luma < 0.62:
                px[x, y] = wall_mid if bayer4(x, y) < (luma - 0.30) * 3.0 else wall_lo
            else:
                px[x, y] = wall_hi if bayer4(x, y) < (luma - 0.58) * 3.0 else wall_mid

    # Perspective-sloped shaded 3D side depth wall (x=50..62) — mirrors automatically on right side of road!
    for x in range(x0 + w_front, 62):
        st = (x - (x0 + w_front)) / 12.0
        sy_top = int(round(y_roof + st * 5.0))
        sy_bot = int(round(y_bot - st * 4.0))
        for y in range(sy_top, sy_bot + 1):
            if y == sy_top:
                px[x, y] = side_mid
            else:
                c = side_dk if (st > 0.45 or bayer4(x, y) > 0.55) else side_mid
                px[x, y] = c
                # Sloped side windows
                if ((x - 51) % 5 in (1, 2)) and ((y - sy_top) % 10 in (3, 4, 5, 6)) and y < sy_bot - 6:
                    px[x, y] = lit_a if hash2(x // 5, y // 10, seed + 9) > 0.78 else glass_dk

    # Recessed glass windows with diagonal rain-sky reflection + blinds + warm gradient glow
    pad_x = 4
    win_slot_w = (w_front - pad_x * 2) // cols
    win_w = max(4, win_slot_w - 2)
    win_area_h = (y_bot - 14) - (y_roof + 5)
    win_slot_h = win_area_h // floors
    win_h = max(5, win_slot_h - 3)

    for fl in range(floors):
        wy = y_roof + 5 + fl * win_slot_h
        for co in range(cols):
            wx = x0 + pad_x + co * win_slot_w
            lit = hash2(co, fl, seed + 3) > 0.72
            for y in range(wy, wy + win_h):
                for x in range(wx, wx + win_w):
                    if y == wy:
                        px[x, y] = 1  # deep overhang shadow
                    elif y == wy + win_h - 1:
                        px[x, y] = trim_hi  # crisp sill highlight
                    elif lit:
                        px[x, y] = lit_b if (y <= wy + 2 or x == wx + 1) else lit_a
                    else:
                        diag = (x - wx) + (y - wy)
                        px[x, y] = glass_lt if (diag in (2, 3) or y == wy + win_h - 2) else glass_dk

    # Ground-floor dark storefront colonnade arcade (y=50..62)
    for y in range(51, y_bot + 1):
        for x in range(x0 + 2, x0 + w_front - 2):
            if y == 51:
                px[x, y] = trim_hi
            elif y == 52:
                px[x, y] = side_dk
            elif ((x - x0) % 9) in (0, 1, 2):
                px[x, y] = wall_mid if y < 60 else wall_lo
            else:
                px[x, y] = 1 if y > 54 else glass_dk

    # Rooftop HVAC / parapet detail
    if not gable:
        for y in range(3, y_roof):
            for x in range(14, 28):
                px[x, y] = trim_hi if y == 3 else (wall_hi if x < 24 else side_dk)

    im.save(ASSET_DIR / filename)


def upgrade_tree(filename: str, seed: int) -> None:
    """Organic volumetric backlit rainy-noir tree canopy (32x64, Bank 3)."""
    ref = Image.open(ASSET_DIR / filename)
    pal = ref.getpalette()
    cols = [(pal[i * 3], pal[i * 3 + 1], pal[i * 3 + 2]) for i in range(16)]

    def closest(r, g, b):
        return min(range(1, 16), key=lambda i: (cols[i][0] - r) ** 2 + (cols[i][1] - g) ** 2 + (cols[i][2] - b) ** 2)

    bark_dk = closest(40, 28, 22)
    bark_lt = closest(82, 60, 44)
    leaf_dk = closest(20, 42, 26)
    leaf_md = closest(44, 80, 48)
    leaf_hi = closest(80, 128, 76)

    im = Image.new("P", (32, 64), 0)
    im.putpalette(pal)
    px = im.load()

    # Tapered slightly curved shaded trunk
    for y in range(34, 63):
        cx = 15.5 + math.sin((y - 34) * 0.08) * 1.1
        tw = 1.8 + ((y - 34) / 28.0) * 1.6
        for x in range(32):
            if abs(x - cx) <= tw:
                px[x, y] = bark_lt if x < cx else bark_dk

    # Volumetric multi-lobe leaf clusters with top-sky rim & interior AO
    lobes = [(16, 16, 11.5), (10, 24, 9.0), (22, 25, 9.0), (16, 29, 10.5), (13, 10, 7.0)]
    for y in range(2, 42):
        for x in range(32):
            best = 0.0
            top_hit = 0.0
            for lx, ly, lr in lobes:
                d = math.sqrt((x - lx) ** 2 + (y - ly) ** 2) / lr
                if d < 1.0 + (hash2(x, y, seed) - 0.5) * 0.24:
                    strength = 1.0 - d
                    if strength > best:
                        best = strength
                        top_hit = clamp((ly - y) / lr * 0.7 + 0.45)
            if best > 0.0:
                luma = clamp(top_hit * 0.68 + best * 0.28 + (hash2(x, y, seed + 5) - 0.5) * 0.22)
                if luma > 0.68 and bayer4(x, y) < 0.75:
                    px[x, y] = leaf_hi
                elif luma > 0.36:
                    px[x, y] = leaf_md
                else:
                    px[x, y] = leaf_dk

    im.save(ASSET_DIR / filename)


def main() -> None:
    ASSET_DIR.mkdir(parents=True, exist_ok=True)
    # 1. True 3D Z-buffer normal-shaded modern grand tourer (0, -20, +20 deg)
    render_3d_coupe("veh_noir_sedan_center_64x32.png", 0.0)
    render_3d_coupe("veh_noir_sedan_left_64x32.png", -16.0)
    render_3d_coupe("veh_noir_sedan_right_64x32.png", 16.0)

    # 2. Volumetric fBm overcast skies & rich atmospheric district skylines
    render_sky_noir()
    render_district_sky("tileset_sky_downtown_tiles.png",     "downtown",   101)
    render_district_sky("tileset_sky_old_ashfall_tiles.png",  "urban",      202)
    render_district_sky("tileset_sky_residential_tiles.png",  "urban",      303)
    render_district_sky("tileset_sky_krish_estate_tiles.png", "estate",     404)
    render_district_sky("tileset_sky_industrial_tiles.png",   "industrial", 505)
    render_district_sky("tileset_sky_comm_port_tiles.png",    "port",       606)
    render_district_sky("tileset_sky_beach_tiles.png",        "beach",      707)
    render_district_sky("tileset_sky_hospital_tiles.png",     "hospital",   808)
    render_district_sky("tileset_sky_airport_tiles.png",      "airport",    909)

    # 3. Corner-AO 2.5D perspective-sloped district buildings + volumetric trees
    upgrade_building("prop_billboard_bldg_64x64.png",  4, 5, 6,  2, 3,  9, 11, 13, 14, 8,  floors=4, cols=5, seed=17)
    upgrade_building("prop_billboard_brick_64x64.png", 3, 4, 5,  1, 2,  12, 13, 14, 15, 11, floors=4, cols=5, seed=29)
    upgrade_building("prop_billboard_house_64x64.png", 8, 9, 10, 2, 4,  12, 13, 14, 15, 11, floors=2, cols=4, seed=41, gable=True)
    upgrade_tree("prop_billboard_tree_32x64.png", seed=73)

    print("Generated 3D normal-shaded coupes (0/-20/+20 deg), 10 volumetric fBm skies, AO buildings & trees.")


if __name__ == "__main__":
    main()
