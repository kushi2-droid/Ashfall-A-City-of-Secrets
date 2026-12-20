#!/usr/bin/env python3
"""Validate tools/city_layout.json against ASHFALL Stage 1 canon & topology rules.

Checks:
  1. Grid, district rectangles (exact tile/chunk coverage, non-overlapping, canon positions).
  2. Roads RD-01..RD-09 present with exact canonical endpoints, valid road classes,
     contiguous orthogonal chunk paths, in-bounds waypoints, and matching start/end districts.
  3. Full connectivity: all 9 districts reachable from Downtown via canonical roads AND
     via the full walkable chunk road graph (roads + local_loops).
  4. Single approach to Krish's Estate: exactly one road edge crosses the Estate border (RD-08).
  5. No stray dead ends in the full chunk road graph (degree == 1 only allowed if marked;
     since every district has a loop/through-road, enforce zero degree-1 road chunks).
  6. Landmarks: all 20 landmarks reside inside their named district rectangle and have a
     valid interior tag (ACCESSIBLE / MISSION_ONLY / LOCKED_UNTIL_CHAPTER / SCENERY).
  7. Prints each road's length (chunks, tiles, pixels) and top-speed drive time, plus
     district-to-district shortest-path drive times vs the 30-60s target band.

Exit code 0 on pass, 1 on any validation error.
"""
from __future__ import annotations

import heapq
import json
import sys
from collections import defaultdict, deque
from pathlib import Path

CANON_ROADS = {
    "RD-01": ("commercial_port", "downtown", "major avenue"),
    "RD-02": ("industrial", "downtown", "major avenue"),
    "RD-03": ("downtown", "beach", "major avenue"),
    "RD-04": ("beach", "commercial_port", "coastal road"),
    "RD-05": ("airport", "hospital", "major avenue"),
    "RD-06": ("residential", "old_ashfall", "secondary street"),
    "RD-07": ("old_ashfall", "downtown", "major avenue"),
    "RD-08": ("downtown", "krish_estate", "forested road"),
    "RD-09": ("downtown", "hospital", "major avenue"),
}

VALID_TAGS = {"ACCESSIBLE", "MISSION_ONLY", "LOCKED_UNTIL_CHAPTER", "SCENERY"}


def expand_waypoints(waypoints: list[list[int]]) -> list[tuple[int, int]]:
    pts: list[tuple[int, int]] = []
    for i in range(len(waypoints) - 1):
        x0, y0 = int(waypoints[i][0]), int(waypoints[i][1])
        x1, y1 = int(waypoints[i + 1][0]), int(waypoints[i + 1][1])
        if x0 != x1 and y0 != y1:
            raise ValueError(f"Non-orthogonal segment ({x0},{y0})->({x1},{y1})")
        dx = 0 if x1 == x0 else (1 if x1 > x0 else -1)
        dy = 0 if y1 == y0 else (1 if y1 > y0 else -1)
        x, y = x0, y0
        if not pts:
            pts.append((x, y))
        while (x, y) != (x1, y1):
            x += dx
            y += dy
            pts.append((x, y))
    return pts


def validate(layout_path: Path) -> int:
    data = json.loads(layout_path.read_text(encoding="utf-8"))
    errors: list[str] = []

    meta = data["meta"]
    gw = int(meta["grid_chunks_x"])
    gh = int(meta["grid_chunks_y"])
    chunk_tiles = int(meta["chunk_tiles"])
    chunk_px = int(meta["chunk_px"])
    top_speed = float(meta["top_speed_px_per_sec"])
    road_classes = data["road_classes"]

    # 1. Districts cover entire grid with zero overlaps and locked canon positions
    grid: list[list[str | None]] = [[None for _ in range(gw)] for _ in range(gh)]
    districts: dict[str, dict] = {}
    for d in data["districts"]:
        key = d["key"]
        if key in districts:
            errors.append(f"Duplicate district key: {key}")
            continue
        districts[key] = d
        r = d["rect"]
        cx0, cy0, cw, ch = int(r["cx"]), int(r["cy"]), int(r["cw"]), int(r["ch"])
        if cx0 < 0 or cy0 < 0 or cx0 + cw > gw or cy0 + ch > gh or cw <= 0 or ch <= 0:
            errors.append(f"District {key} rect out of bounds: {r}")
            continue
        for cy in range(cy0, cy0 + ch):
            for cx in range(cx0, cx0 + cw):
                if grid[cy][cx] is not None:
                    errors.append(f"Chunk ({cx},{cy}) claimed by both {grid[cy][cx]} and {key}")
                grid[cy][cx] = key
        hx, hy = int(d["hub"][0]), int(d["hub"][1])
        if not (0 <= hx < gw and 0 <= hy < gh and grid[hy][hx] == key):
            errors.append(f"District {key} hub ({hx},{hy}) is outside its rect")

    if len(districts) != 9:
        errors.append(f"Expected 9 districts, found {len(districts)}")

    uncovered = [(cx, cy) for cy in range(gh) for cx in range(gw) if grid[cy][cx] is None]
    if uncovered:
        errors.append(f"{len(uncovered)} uncovered chunks, first: {uncovered[:5]}")

    # Check locked relative positions (cx, cy centroids match official map)
    def centroid(k: str) -> tuple[float, float]:
        r = districts[k]["rect"]
        return (r["cx"] + r["cw"] / 2.0, r["cy"] + r["ch"] / 2.0)

    if len(districts) == 9:
        cx_krs, cy_krs = centroid("krish_estate")
        cx_ind, cy_ind = centroid("industrial")
        cx_prt, cy_prt = centroid("commercial_port")
        cx_res, cy_res = centroid("residential")
        cx_old, cy_old = centroid("old_ashfall")
        cx_dwn, cy_dwn = centroid("downtown")
        cx_bch, cy_bch = centroid("beach")
        cx_air, cy_air = centroid("airport")
        cx_hsp, cy_hsp = centroid("hospital")
        checks = [
            (cx_krs < cx_ind < cx_prt, "North row order must be Estate < Industrial < Port"),
            (cx_res < cx_old < cx_dwn < cx_bch, "Mid row order must be Residential < Old Ashfall < Downtown < Beach"),
            (cx_air < cx_hsp < cx_bch, "South row order must be Airport < Hospital < Beach"),
            (cy_krs < cy_res < cy_air, "West col order must be Estate < Residential < Airport"),
            (cy_ind < cy_dwn < cy_hsp, "Center col order must be Industrial < Downtown < Hospital"),
            (cy_prt < cy_bch, "East coast order must be Port < Beach"),
        ]
        for ok, msg in checks:
            if not ok:
                errors.append(f"Canon position check failed: {msg}")

    # 2. Roads RD-01..RD-09 + chunk graph
    seen_roads: set[str] = set()
    dist_adj: dict[str, list[tuple[str, float, str]]] = defaultdict(list)
    chunk_edges: set[tuple[tuple[int, int], tuple[int, int]]] = set()
    estate_crossings: list[tuple[str, tuple[int, int], tuple[int, int]]] = []
    road_stats: list[dict] = []

    def add_path(label: str, path: list[tuple[int, int]]) -> None:
        for i in range(len(path) - 1):
            a, b = path[i], path[i + 1]
            if not (0 <= a[0] < gw and 0 <= a[1] < gh and 0 <= b[0] < gw and 0 <= b[1] < gh):
                errors.append(f"{label} step out of bounds: {a}->{b}")
                continue
            edge = (a, b) if a < b else (b, a)
            chunk_edges.add(edge)
            da, db = grid[a[1]][a[0]], grid[b[1]][b[0]]
            if (da == "krish_estate") != (db == "krish_estate"):
                estate_crossings.append((label, a, b))

    for road in data["roads"]:
        code = road["code"]
        seen_roads.add(code)
        if code not in CANON_ROADS:
            errors.append(f"Unknown road code: {code}")
            continue
        exp_from, exp_to, exp_cls = CANON_ROADS[code]
        if road["from"] != exp_from or road["to"] != exp_to:
            errors.append(
                f"{code} endpoints mismatch: got {road['from']}->{road['to']}, expected {exp_from}->{exp_to}"
            )
        if road["class"] != exp_cls or road["class"] not in road_classes:
            errors.append(f"{code} class mismatch: got {road['class']!r}, expected {exp_cls!r}")
        if int(road["width_tiles"]) != int(road_classes[exp_cls]["width_tiles"]):
            errors.append(
                f"{code} width {road['width_tiles']} != class default {road_classes[exp_cls]['width_tiles']}"
            )
        try:
            pts = expand_waypoints(road["waypoints"])
        except ValueError as exc:
            errors.append(f"{code}: {exc}")
            continue
        if len(pts) < 2:
            errors.append(f"{code} path too short")
            continue
        start_d = grid[pts[0][1]][pts[0][0]]
        end_d = grid[pts[-1][1]][pts[-1][0]]
        if start_d != exp_from:
            errors.append(f"{code} start chunk {pts[0]} is in {start_d}, expected {exp_from}")
        if end_d != exp_to:
            errors.append(f"{code} end chunk {pts[-1]} is in {end_d}, expected {exp_to}")

        add_path(code, pts)
        seg_chunks = len(pts) - 1
        seg_tiles = seg_chunks * chunk_tiles
        seg_px = seg_chunks * chunk_px
        drive_s = seg_px / top_speed
        road_stats.append({
            "code": code,
            "from": road["from"],
            "to": road["to"],
            "class": road["class"],
            "width_tiles": road["width_tiles"],
            "chunks": seg_chunks,
            "tiles": seg_tiles,
            "px": seg_px,
            "drive_s": drive_s,
        })
        dist_adj[road["from"]].append((road["to"], drive_s, code))
        dist_adj[road["to"]].append((road["from"], drive_s, code))

    missing_roads = set(CANON_ROADS) - seen_roads
    if missing_roads:
        errors.append(f"Missing canonical roads: {sorted(missing_roads)}")

    for loop in data.get("local_loops", []):
        try:
            pts = expand_waypoints(loop["waypoints"])
        except ValueError as exc:
            errors.append(f"Loop {loop['name']}: {exc}")
            continue
        if loop["class"] not in road_classes:
            errors.append(f"Loop {loop['name']} has invalid class {loop['class']!r}")
        for x, y in pts:
            if not (0 <= x < gw and 0 <= y < gh):
                errors.append(f"Loop {loop['name']} chunk ({x},{y}) out of bounds")
            elif grid[y][x] != loop["district"]:
                errors.append(
                    f"Loop {loop['name']} chunk ({x},{y}) crosses into {grid[y][x]} (expected {loop['district']})"
                )
        add_path(loop["name"], pts)

    # 3. Single approach to Krish's Estate
    unique_estate_crossings = set((a, b) if a < b else (b, a) for _, a, b in estate_crossings)
    if len(unique_estate_crossings) != 1:
        errors.append(f"Krish's Estate must have exactly 1 border road edge, found {len(unique_estate_crossings)}: {estate_crossings}")
    elif estate_crossings[0][0] != "RD-08":
        errors.append(f"Krish's Estate border crossing must be RD-08, got {estate_crossings[0][0]}")

    # 4. Chunk-graph connectivity & dead-end check
    chunk_adj: dict[tuple[int, int], set[tuple[int, int]]] = defaultdict(set)
    for a, b in chunk_edges:
        chunk_adj[a].add(b)
        chunk_adj[b].add(a)

    # BFS on district graph
    d_seen = {"downtown"}
    dq = deque(["downtown"])
    while dq:
        u = dq.popleft()
        for v, _, _ in dist_adj[u]:
            if v not in d_seen:
                d_seen.add(v)
                dq.append(v)
    if d_seen != set(districts):
        errors.append(f"Unreachable districts on road graph: {sorted(set(districts) - d_seen)}")

    # BFS on full chunk road graph
    sp = (int(meta["spawn"]["cx"]), int(meta["spawn"]["cy"]))
    c_seen = {sp}
    cq = deque([sp])
    while cq:
        u = cq.popleft()
        for v in chunk_adj[u]:
            if v not in c_seen:
                c_seen.add(v)
                cq.append(v)
    if c_seen != set(chunk_adj):
        errors.append(f"{len(set(chunk_adj) - c_seen)} road chunks unreachable from spawn {sp}")

    dead_ends = sorted(node for node, nbrs in chunk_adj.items() if len(nbrs) == 1)
    if dead_ends:
        errors.append(f"Found {len(dead_ends)} stray dead-end road chunks: {dead_ends}")

    # 5. Landmarks inside districts, valid tags, and connected to a road chunk
    lm_ids: set[int] = set()
    tag_counts: dict[str, int] = defaultdict(int)
    for lm in data["landmarks"]:
        lid = int(lm["id"])
        if lid in lm_ids:
            errors.append(f"Duplicate landmark id {lid}")
        lm_ids.add(lid)
        if lm["tag"] not in VALID_TAGS:
            errors.append(f"Landmark {lm['name']} invalid tag {lm['tag']!r}")
        tag_counts[lm["tag"]] += 1
        cx, cy = int(lm["cx"]), int(lm["cy"])
        if not (0 <= cx < gw and 0 <= cy < gh):
            errors.append(f"Landmark {lm['name']} ({cx},{cy}) out of bounds")
        elif grid[cy][cx] != lm["district"]:
            errors.append(f"Landmark {lm['name']} ({cx},{cy}) in {grid[cy][cx]}, expected {lm['district']}")
        if (cx, cy) not in chunk_adj:
            errors.append(f"Landmark {lm['name']} ({cx},{cy}) is not on any road chunk")

    # 6. Check spawn inside Downtown and on road graph
    if grid[sp[1]][sp[0]] != "downtown":
        errors.append(f"Spawn {sp} is in {grid[sp[1]][sp[0]]}, expected downtown")
    if sp not in chunk_adj:
        errors.append(f"Spawn {sp} is not on the road graph")

    # Print report
    print(f"ASHFALL Stage 1 Layout Validation: {layout_path.name}")
    print(f"  Grid: {gw}x{gh} chunks ({gw*chunk_tiles}x{gh*chunk_tiles} tiles = {gw*chunk_px}x{gh*chunk_px} px)")
    print(f"  Top speed: {top_speed:.1f} px/s (Q24.8={meta['top_speed_q8']} @ {meta['fps']} FPS)")
    print(f"  Total road chunks: {len(chunk_adj)} | Edges: {len(chunk_edges)} | Dead ends: {len(dead_ends)}")
    print(f"  Krish's Estate border crossings: {len(unique_estate_crossings)} ({estate_crossings[0][0] if estate_crossings else 'NONE'})")
    print(f"  Landmarks: {len(data['landmarks'])} {dict(sorted(tag_counts.items()))}")
    print("\nCanonical Roads (RD-01..RD-09):")
    for rs in road_stats:
        print(
            f"  {rs['code']}: {rs['from']:15s} <-> {rs['to']:15s} | {rs['class']:16s} (w={rs['width_tiles']}t) | "
            f"{rs['chunks']:2d} ch / {rs['tiles']:3d} t / {rs['px']:4d} px | {rs['drive_s']:4.1f} s"
        )

    # All 36 district-pair shortest paths
    keys = sorted(districts)
    pair_times: list[tuple[float, str, str]] = []
    for i, src in enumerate(keys):
        dist = {k: 1e9 for k in keys}
        dist[src] = 0.0
        pq = [(0.0, src)]
        while pq:
            d0, u = heapq.heappop(pq)
            if d0 > dist[u]:
                continue
            for v, w, _ in dist_adj[u]:
                if d0 + w < dist[v]:
                    dist[v] = d0 + w
                    heapq.heappush(pq, (dist[v], v))
        for dst in keys[i + 1 :]:
            pair_times.append((dist[dst], src, dst))
    pair_times.sort()
    in_band = sum(1 for t, _, _ in pair_times if 30.0 <= t <= 60.0)
    print(
        f"\nAll-pairs district travel times ({len(pair_times)} pairs): "
        f"min={pair_times[0][0]:.1f}s ({pair_times[0][1]}<->{pair_times[0][2]}), "
        f"median={pair_times[len(pair_times)//2][0]:.1f}s, "
        f"max={pair_times[-1][0]:.1f}s ({pair_times[-1][1]}<->{pair_times[-1][2]}), "
        f"in 30-60s band={in_band}/{len(pair_times)}"
    )

    if errors:
        print(f"\n[FAIL] {len(errors)} validation error(s):")
        for e in errors:
            print(f"  - {e}")
        return 1

    print("\n[PASS] Layout valid: all 9 districts reachable, RD-01..RD-09 exact, Estate single approach, 0 dead ends.")
    return 0


def main() -> int:
    path = Path(sys.argv[1]) if len(sys.argv) > 1 else Path("tools/city_layout.json")
    return validate(path)


if __name__ == "__main__":
    sys.exit(main())
