#!/usr/bin/env python3
"""Generate include/city_layout_gen.h from tools/city_layout.json.

Produces compact ROM-resident chunk metadata (4 bytes per chunk = 6,912 B for 48x36),
canonical road definitions (RD-01..RD-09), road chunk-id tags, and 20 interior-tagged
landmark records. Keeps runtime EWRAM footprint tiny by letting city_world.c unpack
16x16-tile chunks on demand into its fixed 3x3/LRU cache.
"""
from __future__ import annotations

import json
import sys
from pathlib import Path

from validate_layout import expand_waypoints, validate

DIST_ENUM = {
    "downtown": "AF_DISTRICT_DOWNTOWN",
    "old_ashfall": "AF_DISTRICT_OLD_ASHFALL",
    "residential": "AF_DISTRICT_RESIDENTIAL",
    "krish_estate": "AF_DISTRICT_KRISH_ESTATE",
    "industrial": "AF_DISTRICT_INDUSTRIAL",
    "commercial_port": "AF_DISTRICT_COMMERCIAL_PORT",
    "beach": "AF_DISTRICT_BEACH",
    "hospital": "AF_DISTRICT_HOSPITAL",
    "airport": "AF_DISTRICT_AIRPORT",
}

TAG_ENUM = {
    "ACCESSIBLE": "AF_INTERIOR_ACCESSIBLE",
    "MISSION_ONLY": "AF_INTERIOR_MISSION_ONLY",
    "LOCKED_UNTIL_CHAPTER": "AF_INTERIOR_LOCKED_UNTIL_CHAPTER",
    "SCENERY": "AF_INTERIOR_SCENERY",
}

ROAD_CLASS_ENUM = {
    "major avenue": "AF_ROAD_CLASS_MAJOR_AVENUE",
    "coastal road": "AF_ROAD_CLASS_COASTAL_ROAD",
    "secondary street": "AF_ROAD_CLASS_SECONDARY_STREET",
    "forested road": "AF_ROAD_CLASS_FORESTED_ROAD",
}

# Bit masks in chunk descriptor:
#   byte 0: district (bits 0..3) | edge_open N(4), S(5), W(6), E(7)
#   byte 1: road_class_ns (bits 0..1) | road_class_ew (bits 2..3) | is_road (4) | is_major (5) | is_runway (6) | is_water_east (7)
#   byte 2: flags: shore(0) | south_water(1) | border_n(2) | border_s(3) | border_w(4) | border_e(5) | has_landmark(6) | is_local_loop(7)
#   byte 3: landmark_id (bits 0..4, 31 = none) | road_idx (bits 5..8? -> use separate 4th/5th -> keep 4 bytes with uint32 or put road_id in bits 0..3 + lm_idx separate!)
# Even cleaner: packed 4-byte struct { uint8_t d_edges; uint8_t road_meta; uint8_t flags; uint8_t lm_or_road; }
# Wait: both landmark AND road can share a chunk (e.g. Central Plaza on RD-02/03/07/09).
# Put struct { uint8_t d_edges; uint8_t road_meta; uint8_t flags; uint8_t lm_id; uint8_t road_id; } = 5 B? No, uint32_t + uint8_t = 8B, or 4 bytes + 1 byte parallel array, OR exact 4 bytes:
#   lm_id needs 5 bits (0..19, 31=none) -> bits 0..4 of byte 3, and road_id needs 4 bits (0..8, 15=none) -> wait 5+4=9 bits!
#   So just use a crisp 6-byte struct? Wait 48*36*4 = 6,912 B vs 48*36*6 = 10,368 B (10 KB ROM out of 32 MB cart!).
#   Or put road_id in a tiny 1-byte array or pack:
#   flags only needs 4 bits: shore(0), south_water(1), is_runway(2), is_water_east(3)!
#   That frees 4 bits for road_id (bits 4..7)! Total = **EXACTLY 4 BYTES** per chunk = **6,912 B ROM**!

CLASS_CODE = {
    "major avenue": 0,
    "coastal road": 1,
    "secondary street": 2,
    "forested road": 3,
}


def c_str(s: str) -> str:
    return json.dumps(s)


def generate(layout_path: Path, out_path: Path) -> int:
    rc = validate(layout_path)
    if rc != 0:
        print("Refusing to generate header from invalid layout.", file=sys.stderr)
        return rc

    data = json.loads(layout_path.read_text(encoding="utf-8"))
    meta = data["meta"]
    gw = int(meta["grid_chunks_x"])
    gh = int(meta["grid_chunks_y"])
    chunk_tiles = int(meta["chunk_tiles"])
    chunk_px = int(meta["chunk_px"])

    dist_id = [[0 for _ in range(gw)] for _ in range(gh)]
    dist_map = {d["key"]: int(d["id"]) for d in data["districts"]}
    for d in data["districts"]:
        r = d["rect"]
        did = int(d["id"])
        for cy in range(r["cy"], r["cy"] + r["ch"]):
            for cx in range(r["cx"], r["cx"] + r["cw"]):
                dist_id[cy][cx] = did

    open_mask = [[0 for _ in range(gw)] for _ in range(gh)]
    ns_class = [[2 for _ in range(gw)] for _ in range(gh)]
    ew_class = [[2 for _ in range(gw)] for _ in range(gh)]
    is_road = [[False for _ in range(gw)] for _ in range(gh)]
    is_major = [[False for _ in range(gw)] for _ in range(gh)]
    road_id = [[15 for _ in range(gw)] for _ in range(gh)]

    def mark_path(pts: list[tuple[int, int]], cls_name: str, rid: int | None) -> None:
        ccode = CLASS_CODE[cls_name]
        major = cls_name == "major avenue"
        for i in range(len(pts)):
            x, y = pts[i]
            is_road[y][x] = True
            if major:
                is_major[y][x] = True
            if rid is not None and road_id[y][x] == 15:
                road_id[y][x] = rid
        for i in range(len(pts) - 1):
            x0, y0 = pts[i]
            x1, y1 = pts[i + 1]
            if x1 == x0 and y1 == y0 - 1:  # N
                open_mask[y0][x0] |= 1
                open_mask[y1][x1] |= 2
                ns_class[y0][x0] = min(ns_class[y0][x0], ccode)
                ns_class[y1][x1] = min(ns_class[y1][x1], ccode)
            elif x1 == x0 and y1 == y0 + 1:  # S
                open_mask[y0][x0] |= 2
                open_mask[y1][x1] |= 1
                ns_class[y0][x0] = min(ns_class[y0][x0], ccode)
                ns_class[y1][x1] = min(ns_class[y1][x1], ccode)
            elif x1 == x0 - 1 and y1 == y0:  # W
                open_mask[y0][x0] |= 4
                open_mask[y1][x1] |= 8
                ew_class[y0][x0] = min(ew_class[y0][x0], ccode)
                ew_class[y1][x1] = min(ew_class[y1][x1], ccode)
            elif x1 == x0 + 1 and y1 == y0:  # E
                open_mask[y0][x0] |= 8
                open_mask[y1][x1] |= 4
                ew_class[y0][x0] = min(ew_class[y0][x0], ccode)
                ew_class[y1][x1] = min(ew_class[y1][x1], ccode)

    road_meta_rows = []
    for r_idx, road in enumerate(data["roads"]):
        pts = expand_waypoints(road["waypoints"])
        mark_path(pts, road["class"], r_idx)
        road_meta_rows.append((
            road["code"],
            DIST_ENUM[road["from"]],
            DIST_ENUM[road["to"]],
            road["class"].title(),
            ROAD_CLASS_ENUM[road["class"]],
            int(road["width_tiles"]),
            pts[0][0],
            pts[0][1],
            pts[-1][0],
            pts[-1][1],
            len(pts) - 1,
        ))

    for loop in data.get("local_loops", []):
        pts = expand_waypoints(loop["waypoints"])
        mark_path(pts, loop["class"], None)

    # Landmarks lookup
    lm_at = [[31 for _ in range(gw)] for _ in range(gh)]
    for lm in data["landmarks"]:
        lm_at[int(lm["cy"])][int(lm["cx"])] = int(lm["id"])

    # Features: east coastline & airport runway
    ocean = data["features"]["east_ocean_chunks"]
    port_w_min = int(ocean["commercial_port_water_cx_min"])
    beach_w_min = int(ocean["beach_water_cx_min"])
    beach_s_min = int(ocean["beach_south_water_cy_min"])
    runway = data["features"]["airport_runway"]

    lines: list[str] = []
    lines.append("/* AUTO-GENERATED by tools/generate_city_chunks.py from tools/city_layout.json — DO NOT EDIT */")
    lines.append("#ifndef ASHFALL_CITY_LAYOUT_GEN_H")
    lines.append("#define ASHFALL_CITY_LAYOUT_GEN_H")
    lines.append("")
    lines.append("#include <stdint.h>")
    lines.append('#include "ashfall_types.h"')
    lines.append("")
    lines.append(f"#define AF_GEN_CHUNKS_X       {gw}")
    lines.append(f"#define AF_GEN_CHUNKS_Y       {gh}")
    lines.append(f"#define AF_GEN_CHUNK_TILES    {chunk_tiles}")
    lines.append(f"#define AF_GEN_CHUNK_PX       {chunk_px}")
    lines.append(f"#define AF_GEN_ROAD_COUNT     {len(data['roads'])}")
    lines.append(f"#define AF_GEN_LANDMARK_COUNT {len(data['landmarks'])}")
    lines.append(f"#define AF_GEN_TOP_SPEED_Q8   {int(meta['top_speed_q8'])}")
    lines.append(
        f"#define AF_GEN_SPAWN_PX       ({int(meta['spawn']['cx'])} * {chunk_px} + {int(meta['spawn']['lx']) * int(meta['tile_px'])})"
    )
    lines.append(
        f"#define AF_GEN_SPAWN_PY       ({int(meta['spawn']['cy'])} * {chunk_px} + {int(meta['spawn']['ly']) * int(meta['tile_px'])})"
    )
    lines.append(f"#define AF_GEN_SPAWN_YAW      {int(meta['spawn']['yaw'])}")
    lines.append("")
    lines.append("/* Packed 4-byte chunk metadata (6,912 B ROM total for 48x36 city) */")
    lines.append("typedef struct {")
    lines.append("    uint8_t d_edges;    /* bits 0..3: district id, 4:N, 5:S, 6:W, 7:E open road edge */")
    lines.append("    uint8_t road_meta;  /* bits 0..1: NS class, 2..3: EW class, 4: is_road, 5: is_major, 6: runway, 7: water_east */")
    lines.append("    uint8_t flags_road; /* bits 0: shore, 1: south_water, 2: unused, 3: unused, 4..7: road_id (15=none) */")
    lines.append("    uint8_t lm_id;      /* bits 0..4: landmark id (31=none) */")
    lines.append("} af_chunk_desc_t;")
    lines.append("")
    lines.append("typedef struct {")
    lines.append("    uint8_t cx, cy, cw, ch;")
    lines.append("    uint8_t hub_cx, hub_cy;")
    lines.append("} af_district_rect_t;")
    lines.append("")
    lines.append("typedef enum {")
    lines.append("    AF_ROAD_CLASS_MAJOR_AVENUE = 0,")
    lines.append("    AF_ROAD_CLASS_COASTAL_ROAD,")
    lines.append("    AF_ROAD_CLASS_SECONDARY_STREET,")
    lines.append("    AF_ROAD_CLASS_FORESTED_ROAD")
    lines.append("} af_road_class_t;")
    lines.append("")
    lines.append("static const uint8_t s_gen_class_width_tiles[4] = { 6, 4, 4, 2 };")
    lines.append("")
    lines.append("static const af_district_rect_t s_gen_district_rects[AF_DISTRICT_COUNT] = {")
    for d in sorted(data["districts"], key=lambda x: int(x["id"])):
        r = d["rect"]
        lines.append(
            f"    {{ {r['cx']:2d}, {r['cy']:2d}, {r['cw']:2d}, {r['ch']:2d}, {d['hub'][0]:2d}, {d['hub'][1]:2d} }}, /* {d['name']} */"
        )
    lines.append("};")
    lines.append("")
    lines.append("static const af_chunk_desc_t s_gen_chunks[AF_GEN_CHUNKS_Y][AF_GEN_CHUNKS_X] = {")
    for cy in range(gh):
        row_items = []
        for cx in range(gw):
            did = dist_id[cy][cx]
            om = open_mask[cy][cx]
            d_edges = (did & 0x0F) | (om << 4)
            is_water_e = (did == dist_map["commercial_port"] and cx >= port_w_min) or (
                did == dist_map["beach"] and cx >= beach_w_min
            )
            is_south_w = did == dist_map["beach"] and cy >= beach_s_min
            is_shore = (
                (did == dist_map["commercial_port"] and cx == port_w_min - 1)
                or (did == dist_map["beach"] and cx == beach_w_min - 1 and cy < beach_s_min)
                or (did == dist_map["beach"] and cy == beach_s_min - 1 and cx >= beach_w_min - 1)
            )
            is_runway = (
                runway["cx0"] <= cx <= runway["cx1"] and runway["cy0"] <= cy <= runway["cy1"]
            )
            rm = (
                (ns_class[cy][cx] & 3)
                | ((ew_class[cy][cx] & 3) << 2)
                | ((1 if is_road[cy][cx] else 0) << 4)
                | ((1 if is_major[cy][cx] else 0) << 5)
                | ((1 if is_runway else 0) << 6)
                | ((1 if is_water_e else 0) << 7)
            )
            fr = (
                (1 if is_shore else 0)
                | ((1 if is_south_w else 0) << 1)
                | ((road_id[cy][cx] & 0x0F) << 4)
            )
            lm = lm_at[cy][cx] & 0x1F
            row_items.append(f"{{{d_edges:#04x},{rm:#04x},{fr:#04x},{lm:2d}}}")
        lines.append("    { " + ",".join(row_items) + " },")
    lines.append("};")
    lines.append("")
    lines.append("static const uint8_t s_gen_mod3[64] = {")
    mods = [str(i % 3) for i in range(64)]
    lines.append("    " + ",".join(mods[:32]) + ",")
    lines.append("    " + ",".join(mods[32:]))
    lines.append("};")
    lines.append("")
    lines.append("#endif /* ASHFALL_CITY_LAYOUT_GEN_H */")
    lines.append("")

    out_path.parent.mkdir(parents=True, exist_ok=True)
    out_path.write_text("\n".join(lines), encoding="utf-8")

    # Emit road & landmark C initializer snippets into a second header so city_world.c stays super clean
    data_out = out_path.with_name("city_world_data_gen.h")
    dlines = [
        "/* AUTO-GENERATED by tools/generate_city_chunks.py from tools/city_layout.json — DO NOT EDIT */",
        "#ifndef ASHFALL_CITY_WORLD_DATA_GEN_H",
        "#define ASHFALL_CITY_WORLD_DATA_GEN_H",
        "",
        "static const af_road_def_t s_roads[AF_CITY_ROAD_COUNT] = {",
    ]
    for (code, f_e, t_e, cls_title, _cls_e, wt, fx, fy, tx, ty, clen) in road_meta_rows:
        dlines.append(
            f'    {{ {c_str(code)}, {f_e}, {t_e}, {c_str(cls_title)}, {wt}, {fx}, {fy}, {tx}, {ty}, {clen} }},'
        )
    dlines.append("};")
    dlines.append("")
    dlines.append("static const af_landmark_t s_landmarks[AF_CITY_LANDMARK_COUNT] = {")
    for lm in data["landmarks"]:
        cx = int(lm["cx"])
        cy = int(lm["cy"])
        elx = int(lm["entry_lx"])
        ely = int(lm["entry_ly"])
        wx = cx * chunk_px + elx * int(meta["tile_px"]) + 4
        wy = cy * chunk_px + ely * int(meta["tile_px"]) + 4
        dlines.append(
            f'    {{ {int(lm["id"]):2d}, {c_str(lm["name"])}, {c_str(lm["short_name"])}, '
            f'{DIST_ENUM[lm["district"]]}, {TAG_ENUM[lm["tag"]]}, {int(lm["unlock_chapter"]):2d}, '
            f'{cx:2d}, {cy:2d}, {elx}, {ely}, {wx}, {wy} }},'
        )
    dlines.append("};")
    dlines.append("")
    dlines.append("#endif /* ASHFALL_CITY_WORLD_DATA_GEN_H */")
    dlines.append("")
    data_out.write_text("\n".join(dlines), encoding="utf-8")

    print(f"Generated {out_path} ({out_path.stat().st_size:,} B) and {data_out} ({data_out.stat().st_size:,} B)")
    print(f"Chunk ROM table size: {gw * gh * 4:,} bytes ({gw}x{gh} x 4 B)")
    return 0


def main() -> int:
    layout = Path(sys.argv[1]) if len(sys.argv) > 1 else Path("tools/city_layout.json")
    out = Path(sys.argv[2]) if len(sys.argv) > 2 else Path("include/city_layout_gen.h")
    return generate(layout, out)


if __name__ == "__main__":
    sys.exit(main())
