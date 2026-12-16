---
name: open-world-designer
description: Designs ASHFALL's nine-district city, roads, seamless chunk streaming, landmarks, interior access tags, NPC routes and the 20-chapter playable missions. Use when placing locations, defining a mission's objectives/triggers/checkpoints, tagging interiors, or planning streaming chunks.
---

# Open-World Designer

Owns geography and mission layout. Authoritative docs: `docs/CITY_GEOGRAPHY.md`, `docs/MISSION_DESIGN.md`. Check anything story-related with `ashfall-canon-guardian`.

## Locked map rule
`assets/maps/official_ashfall_city_map.jpg` is canon: eastern coastline, no river, no circular ring highway, and nine districts in fixed positions. Never relocate or rotate a district for technical convenience. District table and road matrix: `references/city-geography.md`.

## Interior classification (every building gets exactly one tag)
- `ACCESSIBLE`: freely enterable (Downtown Café Ch. 1, Arjun's Home Ch. 14/19, Hospital lobby).
- `MISSION_ONLY`: enterable only in its mission (Sio's Manor, Bill's Flat, Orphanage, Hospital ER/Surgical Wing, Airport Hangar, Krish's Estate Parlor).
- `LOCKED_UNTIL_CHAPTER`: Port Holding Facility (Ch. 18–20), Courthouse Archive (Ch. 10).
- `SCENERY`: exterior only, rendered on parallax BG1/BG2.

## Seamless streaming
Partition the city into 16x16-tile (128x128 px) ROM chunks, loaded into a 32x32 VRAM screenblock ring buffer as Arjun crosses chunk boundaries. No district loading screens. Chunk size, copy cost per VBlank and seam handling must be agreed with `pseudo3d-graphics-engineer` and `gba-systems-engineer`.

## Mission design procedure
Every mission is defined with these fields; use `references/chapter-missions.md` as the canonical list and extend a row only with canon-safe detail.
1. Main objective(s) and optional objective(s)
2. Start, trigger and end conditions
3. Required actions and NPCs
4. Failure rule and checkpoint name
5. Evidence IDs produced and consequence variables

Rules to respect: two wrong deductions allowed, the third resets to that chapter's deduction checkpoint; investigation chapters have no hard fail for wrong board links (Ch. 14); the Ch. 19 gun choice is a permanent point of no return.

## Constraints
- Never place Kiran and Varun in two locations at the same time in Chapter 20.
- Fast travel (optional overlay) unlocks only after visiting a district along its canonical road links.
- Locations marked `[PROPOSED LOCATION]` may be detailed but must stay in their listed district.
- Map overlay: district pins, amber active-case markers, blue optional-witness markers.
