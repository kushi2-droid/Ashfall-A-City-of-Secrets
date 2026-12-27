# Canon Decision Log

All items below are imported from `.agent/skills/ashfall-canon-guardian/references/known-bible-conflicts.md` during Stage 1 without being resolved by the agent. Each awaits explicit creator confirmation (or confirmation of Part I lock precedence).

---

## Section A — Stale Text Inside the Production Bible (`known-bible-conflicts.md` §A)

*(Note: `.agent/skills/ashfall-canon-guardian/references/known-bible-conflicts.md` classifies §A items as leftover text from earlier drafts where Part I of the Master Production Bible outranks later text. Logged here as `[UNRESOLVED CANON DECISION]` with options so no silent edits are made without creator confirmation.)*

### [UNRESOLVED CANON DECISION] Rani's title (`DEC-07` vs. Part IX audit/QA text)
- Where it appears: `docs/STORY_BIBLE.md` (Part I `DEC-07`, Part III) vs. `docs/QA_TEST_PLAN.md` (Part IX QA Regression Checklist & Final V2.2 Production Audit Report)
- Option A (canon as written in Part I `DEC-07`): Lock Rani's exact title as **Surgeon** at Ashfall Hospital (`[CONFIRMED CANON — LOCKED]`) and update Part IX's audit table and QA checklist (removing `"Rani not hard-coded as 'surgeon'"` and `"demoted to [UNRESOLVED CANON DECISION]"`).
- Option B (conflicting Part IX text): Keep Rani's exact title `"surgeon"` demoted to unresolved and enforce QA check `"Rani not hard-coded as 'surgeon'"`.
- Why it matters: Part I locks `DEC-07` with zero open items, while Part IX still instructs QA to verify Rani is *not* hard-coded as surgeon.
- Needed from creator: pick A or B

### [UNRESOLVED CANON DECISION] Chapter 1 `"wristed coin"` (`DEC-03` vs. Part IV / Part V / Part IX text)
- Where it appears: `docs/STORY_BIBLE.md` (Part I `DEC-03` vs. Part IV Ch. 1), `docs/EVIDENCE_REGISTER.md` (Part V intro), `docs/QA_TEST_PLAN.md` (Part IX Audit Report)
- Option A (canon as written in Part I `DEC-03`): Lock `"wristed coin"` as a **café counter token caught on a watch clasp** (`[CONFIRMED CANON — LOCKED]`), treating the `[UNRESOLVED CANON DECISION]` / `[RECOMMENDED REVISION]` labels in Part IV Ch. 1, Part V, and Part IX as superseded draft text.
- Option B (conflicting Part IV / V / IX text): Keep `"wristed coin"` as an open `[UNRESOLVED CANON DECISION]` until redefined.
- Why it matters: `CL-01-06` and Chapter 1 scene art/props depend on whether the counter token is final canon.
- Needed from creator: pick A or B

### [UNRESOLVED CANON DECISION] Chapter 7 location (`DEC-05` vs. outline header & warehouse references)
- Where it appears: `docs/STORY_BIBLE.md` (Part I `DEC-05`, Part IV Ch. 7), `docs/MISSION_DESIGN.md` (Ch. 7 & Ch. 15 `"distinct from Ch. 7 warehouse"`), `docs/EVIDENCE_REGISTER.md` (`CL-07-01`: `"Leads Arjun to Commercial Port warehouse."`), `docs/CITY_GEOGRAPHY.md` (Commercial Port row: `"Port Warehouse (Ch. 7)"`)
- Option A (canon as written in Part I `DEC-05`): Lock Chapter 7 as **Commercial Port chase leading directly into Ashfall Hospital standoff** with a **hand injury**, treating the `"Commercial Port warehouse"` / shoulder-injury mentions in `CL-07-01`, `CL-15-01`, `CITY_GEOGRAPHY.md`, and the `"Downtown & Hospital"` outline header as superseded V2.1 rejected-proposal text.
- Option B (conflicting V2.1 warehouse text): Keep or relocate the Chapter 7 encounter to the Commercial Port warehouse with a shoulder injury.
- Why it matters: Determines Chapter 7 level geometry, cutscenes, Arjun's injury continuity, and `canon_lint.py` compliance.
- Needed from creator: pick A or B

### [UNRESOLVED CANON DECISION] Missing-children statistics (`DEC-02` vs. `CL-07-02`)
- Where it appears: `docs/STORY_BIBLE.md` (Part I `DEC-02`, Part IV Ch. 7), `docs/MISSION_DESIGN.md` (Ch. 7), vs. `docs/EVIDENCE_REGISTER.md` (`CL-07-02`)
- Option A (canon as written in Part I `DEC-02`): Lock **420 regional missing-children cases over 15 years / 18 charged** (`[CONFIRMED CANON — LOCKED]`) and drop the stale `(proposed)` tag in `CL-07-02`.
- Option B (conflicting `CL-07-02` tag): Keep `420 regional cases / 18 charged (proposed)` provisional.
- Why it matters: Chapter 7 archive dialogue and `CL-07-02` evidence UI text display this exact statistic.
- Needed from creator: pick A or B

### [UNRESOLVED CANON DECISION] Krish's historical arrival age (`DEC-01` vs. Part VIII escalation example)
- Where it appears: `docs/STORY_BIBLE.md` (Part I `DEC-01`, Part III), vs. `docs/TECHNICAL_ARCHITECTURE.md` (Part VIII §3 escalation example: `"Krish's age 20 vs. 25"`)
- Option A (canon as written in Part I `DEC-01`): Lock Krish arriving in Ashfall at **age 25** (+ 5 years infiltration = 30; + 30-year gap = **60 at game start**), treating Part VIII's `"age 20 vs. 25"` parenthetical solely as a historical escalation example.
- Option B (alternative arrival age): Reopen Krish's arrival age (`20` vs. `25`).
- Why it matters: Timeline consistency across Krish's 30-year takeover of John's network and `canon_lint.py` checks.
- Needed from creator: pick A or B

### [UNRESOLVED CANON DECISION] Chapter 2 relationship matrix `[UNRESOLVED]` cells (`DEC-04` vs. Part III table)
- Where it appears: `docs/STORY_BIBLE.md` (Part I `DEC-04`, Part III §4 prose vs. Part III §4 relationship matrix table)
- Option A (canon as written in Part I `DEC-04`): Treat `DEC-04` (Grandfather = Sio's father; Husband = Sio's spouse; Mother-in-law = Husband's mother) as superseding the `[UNRESOLVED]` cell markers on Husband and Grandfather in the Ch. 2 matrix table (subject to resolving the family-wording ambiguity below).
- Option B (conflicting Part III table): Keep Husband and Grandfather links `[UNRESOLVED]` as printed in the matrix.
- Why it matters: Part III §4 prints both the `DEC-04` lock paragraph and the older `[UNRESOLVED]` table cells immediately below it.
- Needed from creator: pick A or B

### [UNRESOLVED CANON DECISION] Audit summary open-item count (Part I `0 Open Items` vs. Part IX `8 explicit items`)
- Where it appears: `docs/STORY_BIBLE.md` (Part I §2 header `DEC-01 – DEC-08 — 0 Open Items`, Part XII), vs. `docs/QA_TEST_PLAN.md` (Part IX Final V2.2 Production Audit Report)
- Option A (canon as written in Part I): Part I (`0 Open Items` across `DEC-01..DEC-08`) supersedes Part IX's older V2.2 audit summary entry (`"8 explicit items logged (DEC-01 through DEC-08 in Part I)"` / `"8 unresolved items"`).
- Option B (conflicting Part IX audit summary): Keep Part IX's audit summary treating `DEC-01..DEC-08` as unresolved.
- Why it matters: Accurate Stage 1 sign-off tracking in QA audit documentation.
- Needed from creator: pick A or B

---

## Section B — Real Ambiguities (`known-bible-conflicts.md` §B)

### [CONFIRMED CANON — RESOLVED BY CREATOR (2026-12-15)] Chapter 2 family tree wording (`DEC-04` vs. Chapter 2 matrix)
- Where it appears: `docs/STORY_BIBLE.md` (Part I `DEC-04`, Part III §4 Ch. 2 Family Relationships Matrix), `docs/PROJECT_STATUS.md`
- Options considered:
  - Option A (`DEC-04` literal text): `Husband` is `Sio`'s spouse.
  - Option B (Ch. 2 matrix): `Husband` is `College Girl`'s spouse and `Mother-in-Law`'s son, with `Sio` as a male patriarch with an ex-wife.
- **Creator Resolution (`[CONFIRMED CANON]`, 2026-12-15):**
  1. **Sio** is the **father (dad)** of the **College Girl's husband** (`Husband` = Sio's son & College Girl's spouse, superseding `"Husband is Sio's spouse"` in `DEC-04`).
  2. **College Girl** is the biological daughter of **Sio's Ex-Wife**.
  3. **Mother-in-Law** is **Husband's mother** and **Sio's wife/spouse** (superseding `"Sio -> Father-in-law"` and `"Mother-in-Law -> Daughter-in-law (or household matron)"` in the Ch. 2 matrix).
  4. **Grandfather** remains **Sio's father (dad)** (`DEC-04`).

### [CONFIRMED CANON — RESOLVED BY CREATOR (2026-12-15)] Branch A's fate for Krish (`Two Cups` ending)
- Where it appears: `docs/STORY_BIBLE.md` (Part IV Ch. 20), `docs/MISSION_DESIGN.md` (Ch. 20), `docs/ENDING_LOGIC.md` (Part VI & Part XI `src/ending_logic.c`, `tests/test_ending_logic.c`), `docs/TECHNICAL_ARCHITECTURE.md` (Part XI), `docs/PROJECT_STATUS.md`
- Options considered:
  - Option A (reference C99 code behavior): `krish_survives = false` in Branch A (`AF_ENDING_BRANCH_A_TWO_CUPS`, `VAR_CH20_ARMED == 0`).
  - Option B (Bible prose only): Narrative text did not explicitly state whether Krish dies in Branch A.
- **Creator Resolution (`[CONFIRMED CANON]`, 2026-12-15):** **Krish dies in Branch A (*Two Cups*)**, matching `src/ending_logic.c` (`krish_survives = false`, `arjun_survives = true`, `children_rescued = true`).

### [UNRESOLVED CANON DECISION] Chapter 1 culprit poison mechanics (abstract non-operational boundary)
- Where it appears: `docs/STORY_BIBLE.md` (Part I `DEC-03`, Part IV Ch. 1), `docs/EVIDENCE_REGISTER.md` (`CL-01-03`)
- Option A (strictly abstract non-operational presentation): Keep `CL-01-03` (`"fatal sedative/solvent reaction"`) and Chapter 2 (`"sedative and fast-acting toxin"`) strictly abstract and non-operational — never name real chemical compounds, mixing procedures, or quantities/doses in any script, dialogue, or clue entry.
- Option B (concrete forensic phrasing): Expand `"fatal sedative/solvent reaction"` with concrete substance names or specifics.
- Why it matters: `DEC-03` and `.agent/skills/ashfall-canon-guardian/SKILL.md` require all poisoning/sedative mechanics to stay abstract and non-operational (no doses, compounds, or procedures), yet `CL-01-03` uses the phrase `"fatal sedative/solvent reaction"`.
- Needed from creator: pick A (confirm strictly abstract/non-operational handling with no named compounds or quantities) or B.

---

## Section C — Non-Canon Technical Note (`known-bible-conflicts.md` §C)

### [UNRESOLVED CANON DECISION] Planned EWRAM 256 KB allocation has zero headroom
- Where it appears: `docs/TECHNICAL_ARCHITECTURE.md` (Part VII §2 Memory Budgets), `.agent/skills/gba-systems-engineer/scripts/budget_check.py`
- Option A (keep Bible Part VII EWRAM table as written): Allocate `96 KB` (active district chunk cache) + `32 KB` (NPC/traffic entity pools) + `48 KB` (dialogue/notebook text buffer) + `32 KB` (mission/evidence tables) + `48 KB` (audio mixer buffer) = `256 KB` (`0 KB` free for stack, heap, or `libgba`/Maxmod internals).
- Option B (renegotiate EWRAM pools): Shrink one or more EWRAM buffers before Stages 4–9 so real GBA runtime stack, heap, and `libgba`/Maxmod library internals have safe headroom.
- Why it matters: `budget_check.py` flags EWRAM at `256 / 256 KB (WARN: zero headroom)` — real GBA builds cannot fit runtime/library overhead in 0 KB free EWRAM.
- Needed from creator: pick A (defer until profiling) or B (approve shrinking EWRAM pool allocations in `TECHNICAL_ARCHITECTURE.md` and `budget_check.py` during Stage 4–6).

---

## Additional Stage 1 Observation (Minor Source Discrepancies)

- **Bible PDF filename:** The prompt and `docs/README.md` refer to `docs/ASHFALL_Final_Master_Production_Bible.pdf`, whereas the PDF present in the workspace is `docs/ASHFALLFinalMasterProductionBible (1).pdf` (verified as the 69-page *ASHFALL — Final Master Production Bible*, December 2026 — Final Canon-Locked Edition).
- **`CL-11-01` cross-reference (`CL-19-02`):** In Part V (`docs/EVIDENCE_REGISTER.md`), `CL-11-01` lists `CL-05-01, CL-19-02` under `Related Clues`, though Chapter 19 in the Evidence Register only defines `CL-19-01` (no `CL-19-02` entry exists in the PDF). Preserved verbatim pending creator clarification if needed.

---

## Stage 0 Housekeeping Log (2026-12-17)

- **Chapter 7 stale `"Port Warehouse (Ch. 7)"` wording resolved (`DEC-05`):** Updated `docs/CITY_GEOGRAPHY.md:39` (`Port Warehouse (Ch. 7)` -> `Commercial Port Chase Corridor (Ch. 7)`) and `docs/MISSION_DESIGN.md:47` (`distinct from Ch. 7 warehouse.` -> `distinct from Ch. 7 Hospital standoff (not the rejected warehouse proposal).`) per creator-approved Stage 0 directive. Note `docs/EVIDENCE_REGISTER.md` (`CL-07-01`) was left untouched until creator sign-off on Section A #3 above.
- **Exclusion notes (`docs/MISSION_DESIGN.md:9`, `docs/QA_TEST_PLAN.md:31,42,57`):** Appended `<!-- lint-ignore: exclusion note only -->` to the four exclusion sentences without modifying `.agent/skills/ashfall-canon-guardian/scripts/canon_lint.py`. Technical note: `canon_lint.py:52` does not parse `lint-ignore` comments, so those 4 lines continue to trigger heuristic `ERROR` reports under an unmodified `canon_lint.py` while warnings dropped to `0`.
- **Stage 0 city build baseline (technical choice):** Keeps the existing Stage 6 v3 Mode-1 baseline (`27 KB` EWRAM city chunk cache + ARM IWRAM hot path + VCount-gated HBlank) rather than the unoptimized `256 KB` zero-headroom EWRAM table in `budget_check.py`'s default `BUDGET` constant; the actual measured budget lives in the stage budget config verified via `budget_check.py`.

## Stage 1 Road Layout & Clean-Room Reference Analysis Log (2026-12-20)

- **City grid & travel-time scaling (technical choice):** Expanded the city layout from the `12x9` prototype (`1536x1152 px`) to a `48x36`-chunk grid (`768x576` tiles = `6144x4608 px`) in `tools/city_layout.json` while preserving locked district relative positions from `assets/maps/official_ashfall_city_map.jpg` (eastern coastline, no river, no ring highway, single `RD-08` approach into Krish's Estate). Raised top speed slightly to `AF_PERSP_MAX_SPEED_Q8 = 1024` (`4.0 px/tick * 30 FPS = 120 px/s`), yielding `min = 11.7s` (adjacent `Old Ashfall <-> Residential`), `median = 38.4s`, `max = 59.7s` (`Airport <-> Krish's Estate`), with `25/36` district pairs in the `30–60s` target band.
- **ROM-packed descriptors + 8 KB EWRAM cache (technical choice):** Storing `48x36` unpacked chunks in EWRAM would consume `442 KB` (over the `256 KB` GBA EWRAM limit). Replaced it with `tools/generate_city_chunks.py`-generated 4-byte chunk descriptors (`include/city_layout_gen.h`, `6,912 B` ROM) unpacked on demand into a `32`-slot EWRAM cache (`8 KB`) + existing `3x3` IWRAM collision ring (`2.3 KB`). This actually reduced total EWRAM usage from `31,892 B` to `20,552 B` while supporting a `16x` larger city and keeping `peak_lines = 180/228` (`2.00 vb/tick`, `0` dropped VBlanks).
- **Road classes & debug map controls (technical choice):** Encoded `major avenue` (`6` tiles), `coastal road` (`4` tiles), `secondary street` (`4` tiles), and `forested road` (`2` tiles). Added a hold-`SELECT` full-city debug top-down map (`144x108 px`, `48x36` chunks at `3x3 px/chunk`, `252` 4bpp tiles in spare `CBB 2` tiles `128..379`, `SBB 27`, Palette Bank `11`, `OAM[0]` live crosshair). Moved Mode 1 exit-to-Title from `SELECT` to `SELECT + START` without changing `af_scene_update` API or Stage 4/5 controls.
- **Clean-room architectural study of `Driv3r (B3RE)` and `Stuntman (AUXE)`:** Read-only header/boot disassembly + `mGBA` register probing confirmed both commercial VD-Dev GBA titles run **Mode 4** (`240x160` 8bpp double-buffered bitmap, `DISPCNT = 0x7444`/`0x7454`, `OBJ` tiles at `0x06014000`, `WIN0`/`WIN1` letterboxing via `WININ = 0x3434`, `WAITCNT = 0x4314` prefetch on, `1–1.5 KB` IWRAM user stack, `98.7–99.6%` ROM utilization). No code, assets, or data were extracted or copied into ASHFALL. ASHFALL remains on the approved **Mode 1** roadmap for Stages 1–6; Mode 4 stays logged as an optional post-Stage-6 architectural alternative if the creator ever requests one.

## Stage 2 Shared Road Tile Kit Log (2026-12-20)

- **Shared affine tile kit (`src/road_tile_kit.c`, `100 / 256` tiles):** Replaced the old `9 x 24 = 216`-tile per-district duplication with a **`64`-tile shared road & surface kit** (`0..63`: `10` tiles each for all `4` road classes `major avenue`, `coastal road`, `secondary street`, `forested road` — asphalt V/H, lane dashes V/H, kerbs L/R/T/B, zebra crossings V/H — plus `2` junction centers, `4` inner concave corners, `4` outer convex corners, pavement, tactile crossing, shore, water, runway, doors, plaza, kerb caps) and **`36` district ground tiles** (`64..99`: `4` per district × `9`). Leaves **`156 / 256` affine tiles remaining (`17` spare tiles per district + `3` global)** and shrinks `CBB 1` from `13.5 KB` to **`6.25 KB`**.
- **Non-overlapping 8bpp BG palette layout:** `0..15` sky/skyline (Bank 0), `16..31` HUD (Bank 1), `32..95` 4 road classes (`16` colors each, tight ~22-RGB wet-asphalt ramp for low-contrast noise dithering), `96..111` shared features (shore/water/runway/doors/plaza), `112..183` 9 district grounds (`8` colors each), `184..239` free (`56` colors), **`240..255` debug top-down map** (moved from Bank 11 to **Bank 15** to prevent overlap).
- **Zero-notch straight road geometry + staggered ARM `.iwram` sync:** Updated `city_world.c:generate_chunk_tiles` so straight N-S and E-W chunks stay pure `ROAD_V`/`ROAD_H` with zero center `ROAD_INT` hub notch (eliminating Stage 1's curb seam), and placed `af_road_kit_pick_tile` in ARM `.iwram` with a fast path in `af_affine_ring_sync` capped at `1` dirty chunk/tick after initialization. Reduced `peak_lines` from `410/228` (initial unoptimized build) down to **`170/228`** (`2.00 vb/tick`, `0` dropped VBlanks). All tiles stay procedurally generated and swappable for Blender-rendered road textures later.

## Stage 3 Districts, Hero Landmarks & Clutter Log (2026-12-20)

- **6 original placeholder sprites sharing existing palette banks (`tools/gen_stage3_props.py`):** Generated `prop_hero_cafe_64x64.png`, `prop_hero_orphanage_64x64.png`, `prop_hero_estate_gate_64x64.png` (Bank `5`), `prop_hero_fountain_32x32.png`, `prop_billboard_kiosk_32x32.png` (Bank `2`), and `prop_clutter_barrier_32x16.png` (Bank `6`), all quantized strictly to existing 16-color bank palettes (`index 0` transparent) and converted offline via `grit` so every asset remains swappable for Blender renders later.
- **OBJ VRAM & OAM headroom reserved for Stage 4:** New sprites add `232` 4bpp tiles (`7.25 KB`), bringing OBJ VRAM to **`896 / 1,024` tiles (`28.0 KB / 32 KB`)** and leaving **`128` tiles (`4.0 KB`) free** for Stage 4 ambient traffic and pedestrians. Raised `AF_PERSP_MAX_BILLBOARDS` from `20` to `24` (safely under GBA's `32` hardware `OBJAFFINE` matrices), yielding a measured worst-case **`35 / 128` OAM objects** (`8` rain + `3` car/shadow + `24` scaled billboards/clutter).
- **Canonical landmark placement (`perspective_city.c:chunk_prop_slots`):** Mapped hero exteriors strictly to `docs/CITY_GEOGRAPHY.md` districts/chunks (Modern Café `lm_id=0`, Central Plaza Fountain `lm_id=1`, Coastal Orphanage `lm_id=11`, Port Cranes & Containers `lm_id=12..13`, Hospital `lm_id=16..17`, Airport Tower & Hangar `lm_id=18`, Krish's Estate Gate `lm_id=19` + `RD-08` border `(17,12)`) with roadside lamps, beacons, kiosks, and jersey barriers placed outside `w=6` (`40..87 px`) road corridors.

## Stage 4 Ambient Street Life Log (2026-12-20)

- **6 original ambient life sprites sharing Banks `2/5/6/7` (`tools/gen_stage4_life.py`):** Added `3` ambient vehicle variations (`veh_traffic_taxi_32x16.png`, `veh_traffic_sedan_32x16.png`, `veh_traffic_van_32x16.png`) and `3` pedestrian variations (`char_ped_coat_16x32.png`, `char_ped_umbrella_16x32.png`, `char_ped_jacket_16x32.png`) = `48` tiles (`1.5 KB`), bringing OBJ VRAM to **`944 / 1,024` tiles (`29.5 KB / 32 KB`, `80` free)**. All remain swappable for Blender renders later.
- **Hidden spawning & zero collisions/combat (`src/street_life.c`):** Pool lives in EWRAM (`.sbss`, `+168 B`, zero IWRAM impact) with `4` traffic cars + `4` pavement pedestrians (`AF_STREET_LIFE_TOTAL = 8`), filling the exact remaining GBA `OBJAFFINE` matrix slots (`24` billboards + `8` life = `32 / 32`) and capping worst-case OAM at **`43 / 128` (`33.6%`)**. Spawns occur strictly out of the player's visible forward sightline (`depth_z < 18 || depth_z >= 215 || |u| > z + 40`); traffic follows connected `open_edges` road graphs in right-hand lanes (`0 px` offset on `w=2` forested roads) and pedestrians pace along pavements beside kerbs with zero collisions or combat.

## Stage 5 Look-Match Pass Log (2026-12-20)

- **Horizon mist fade (`src/perspective_city.c`, `src/main.c`):** Expanded `REG_BLDALPHA` horizon fade from `6` scanlines (`eva = 4 + i * 2`) to `16` scanlines (`eva = i`, `evb = 16 - i`) and lifted backdrop `BG_PALETTE[0]` from `RGB8(14,18,28)` to a cool sky-tinted haze (`af_persp_lerp_rgb555(RGB8(48,66,86), sky->sky_tint, 5u)`), melting road/sand into the skyline with zero extra ROM/VRAM/CPU cost. Softened upper sky cloud contrast (`i <= 3`) and atmospheric skyline tinting while preserving ASHFALL's dark rainy-noir mood.
- **Original vehicle & shadow upgrades (`tools/gen_stage5_lookmatch.py`, `tools/gen_stage4_life.py`):** Re-rendered the `3` player coupe turn frames (`64x32`, Bank `0`) with sloped C-pillars, roof specular rim, side mirrors, CHMSL brake bar, diagonal sky reflection on tinted rear glass, dual ruby/amber tail lamps, recessed shaded plate, twin exhaust tips, and rounded feathered oval shadow (`prop_car_shadow_32x16.png`). Replaced the solid black shadow slab on all `3` ambient traffic cars (`taxi`, `sedan`, `van`) with feathered checkerboard shadows. All assets remain original and swappable for Blender renders.
- **Traffic close-up & pedestrian lamp-post fixes (`src/street_life.c`):** Raised dynamic entity near cull from `z < 26` to `z < 40` (behind/beside player coupe at `z=38` instead of drawing across its roof), clamped `scale_pa_q8` min from `128` to `192` (max `1.33x` crisp scaling), and nudged pedestrian spawns away from `walk_px` `28..46` so commuters stay clear of curb lamp posts at `x0+36`.
- **Wet asphalt & HUD bezel polish (`src/road_tile_kit.c`, `src/perspective_city.c`, `src/main.c`):** Tightened major-avenue and coastal-road wet asphalt RGB spread and softened chalky kerb lip highlights; added dark outer rim + metallic bevel + inner shadow ring to the circular minimap and speedometer (with dial vignette, redline ticks `step >= 8`, and bright hub cap) plus a glossy top sheen row (`BG_PALETTE[16+11]`) on the emerald progress bar.
- **Full-city ROM estimate at 4bpp Mode 1 quality:** Current ROM = `243,316 B` (`sky_tiles` `68,128 B`, `billboards_and_heroes` `36,608 B`, `vehicles_and_chars` `10,752 B`, `legacy_street_tiles` `21,568 B`, other `.rodata` `31,160 B`, code/`.data` `66,396 B`). Adding full Blender 4bpp exterior/vehicle variants (~`130 KB`), optional 8bpp ground upgrades (~`144 KB`), ~`15–20` interiors (~`180–240 KB`), 20-chapter script (~`80–120 KB`), and Direct Sound music/SFX loops (`2.5–6.0 MB`) yields **`~3.3–7.0 MB`**, fitting cleanly inside an `8 MB` GBA cartridge budget.

## Stage 6 Final Report & Modern Vehicle / 1-Point Perspective Log (2026-12-20)

- **Modern vehicle redesign (`tools/gen_stage5_lookmatch.py`, `tools/gen_stage4_life.py`):** Replaced the boxy 1980s royal-blue coupe palette/silhouette with a sleek **satin midnight-graphite metallic grand tourer** (`64x32`, `3` turn frames) featuring a **full-width smoked crimson LED lightbar**, ducktail spoiler lip, sloped tinted fastback glass, anchored side mirrors, quad dark-chrome exhausts, vertical-strake diffuser, and **tapered 3/4 side flank panels** on left/right turns. Upgraded `taxi`, `sedan`, and `van` (`32x16`) to modern sleek LED-bar / rounded EV rear profiles with feathered shadows.
- **Zero-cost 1-point perspective building mirroring (`src/main.c`):** Added `flip_x` to `draw_item_t` so buildings with a right-hand shaded 3D depth face (`BLDG`, `BRICK`, `HOUSE`, `HERO_ORPHANAGE`, `HERO_CAFE`) write `aff[aff_idx].pa = -scale_pa_q8` when on the right half of the screen (`screen_x >= 120`), pulling both sides' depth walls inward toward the street vanishing point at **zero extra ROM/VRAM/CPU cost**.
- **True pseudo-3D architectural verdict:** Mode 1 flat Mode-7 ground + scaled `OAM` billboards (`32` `OBJAFFINE` matrix cap) **cannot** render true continuous 3D polygonal street walls, hills/elevation, or smooth real-time 3D building rotation. Achieving `Driv3r`/`Stuntman`-class geometry requires either **Mode 4 (`240x160` 8bpp software 3D rasterizer)** — confirmed via Stage 1 clean-room study — or **real multi-angle Blender pre-renders** on Mode 1. Recommended next stage recorded in Stage 6 report.

## Post-v0.1 Graphics, Radar Map & Driving Overhaul Log (2026-12-20)

- **3D Z-buffer normal-shaded renderer (`tools/gen_stage7_3d_look.py`):** Added a 2× supersampled Python Z-buffer normal-shading pipeline rendering the modern sapphire-slate grand tourer at real 3D yaw angles (`0°`, `-16°`, `+16°`) with overcast sky Fresnel reflections, GGX-style key highlight, glowing full-width smoked crimson LED lightbar, recessed plate, and interior pinhole gap fill; upgraded all `10` sky/skyline strips to seamless 4-octave volumetric fBm clouds with atmospheric district skylines; upgraded `bldg`/`brick`/`house` with corner AO, recessed glass sky reflections, and perspective-sloped side walls; upgraded `tree` with volumetric backlit leaf clusters.
- **Heading-up rotating radar minimap (`src/perspective_city.c`):** Replaced the zoomed-in 2-chunk north-up stripe with a heading-up rotating `6`-chunk radar (`1 px = 24 world px`) sampling the ROM city layout directly with `2x2` fast blocks + per-chunk caching, warm slate-tan city blocks, bold dark street ribbons, rotated landmark pips, rotating red `N` compass pip, and fixed forward gold/white chevron arrow.
- **Arcade drift physics & off-road feel (`src/perspective_city.c`, `src/main.c`):** Added `vel_yaw_q8` lagging drift heading, `B`+turn brake-drift bite (`+25%`), speed-aware steering curve, reverse steering flip, `offroad` shoulder detection (tire rumble hop + mild drag), `7/8` smooth glancing wall-slide, and `±6 px` visual corner bank. Fixed throttle-clamp overshoot bug caught by `test_perspective_city.c`.
- **IWRAM stack safety:** Caught and fixed a real `SP=0x030072e0` stack collision into `.data`/`.bss` on city entry by moving HUD tile buffers & `s_speedo_base` into EWRAM (`.sbss`), keeping `s_minimap_*` and `s_persp_next_lines` in fast IWRAM (`27,056 B / 32 KB` -> **`~5 KB` free stack headroom**).

## Mode 4 Hybrid Polygonal 3D Engine Log (2026-12-27)

- **Architecture (`include/poly3d.h`, `src/poly3d.c`, `tests/test_poly3d.c`):** Implemented a hardware-free C99 software-rendered polygonal 3D engine writing strictly aligned 16-bit halfwords / 32-bit words (zero illegal 8-bit `STRB` VRAM writes) into double-buffered GBA **Mode 4** (`240x160` 8bpp bitmap, Page 0 `0x06000000`, Page 1 `0x0600A000`, VBlank `BACKBUFFER` flip), paired with hybrid hardware `OAM` sprites at **`0x06014000` (`OBJ_CHAR >= 512`)** (`player coupe 3x32`, `shadow 8`, `rain 2` = `106/512` tiles = `3.3 KB / 16 KB`). Reuses `af_persp_vehicle_update` and `af_street_life_update` directly; legacy Mode 1 city functions in `src/main.c` are guarded under `#ifdef AF_USE_LEGACY_MODE1_CITY` (keeping `perspective_city.c` / `road_tile_kit.c` active for `test_perspective_city`).
- **Rendering & optimization passes:**
  1. Fixed inside-out CCW back-face culling to outward CW winding (`p[1]->p[0]`, `p[2]->p[1]`, `p[3]->p[2]`, `p[0]->p[3]`) so only exterior shaded faces render, plus solid perspective roof caps (`draw_roof_cap_quad`) for all traffic cars (`kind == 1u`, culled for `fwd < 52` to avoid player coupe clipping).
  2. Corner building placement on road chunks locked to `(4,4)/(96,4)/(4,96)/(96,96)` sized `28x28` so zero 3D buildings ever overlap road asphalt.
  3. Replaced read-modify-write `pset_px` walls with zero-read `2-px` halfword columns (`y += 2` vertical stepping), zero-divide `s_invz_q16` lookups, precomputed `s_chunk_flags[36][48]` / `s_chunk_ns_span` / `s_chunk_ew_span` (zero ROM calls in `2x2` ground scanlines), pre-baked EWRAM radar/speedometer caches, `#pragma GCC optimize("O3")` on GBA builds, and a **front-to-back 1D column occluder (`s_col_top[120]`) + Z-buffer (`s_col_z[120]`)** for accurate building occlusion of traffic cars and roof caps.
- **Measured `mGBA 0.10.5` progression (honest real-time measurements):**
  - Initial Mode 4 pass: `2.39 FPS` parked (`24.67 vb/t`, `peak=11,343/228`) / `2.79 FPS` driving (`21.29 vb/t`).
  - Zero-read 2-px walls + cached HUD: `3.19 FPS` parked (`18.62 vb/t`, `peak=3,715/228`) / `3.20 FPS` driving.
  - `-O3` + precomputed chunk flags + `2x2` ground + zero-divide walls + roof caps: `5.98 FPS` parked (`9.87 vb/t`, `peak=1,843/228`) / `5.58 FPS` driving.
  - Front-to-back 1D occluder + column Z-buffer + `y += 2` wall stepping: **`6.78 FPS` parked (`8.76 vb/t`, `peak=1,665/228`, `sky=98, gnd=166, wall=1313, hud=72` lines) / `6.37 FPS` driving (`9.25 vb/t`, `peak=1,847/228`, `peak_oam=11/128`)**.
- **Remaining optimization lever logged for next pass:** `draw_wall_quad` still accounts for ~`80%` of frame time (`~1,313/1,665` lines) due to direct active-VRAM write contention + per-row window multiplication + `int64_t` divide in `af_poly3d_clip_edge_near`; moving to a per-column DDA (`dv_q16` add) and `int32_t` near-plane clip (and single-VBlank Mode 4 wait instead of 2-VBlank wait) is the next step toward `12–15+ FPS`.
- **v0.2 preview pass (`2026-12-27`):** Replaced per-pixel building/car wall loops with unrolled band-based `vspan_pair` fillers (`draw_bldg_column`, `draw_car_column`), moved `s_col_top`/`s_col_z` into fast 32-bit IWRAM (keeping `3,848 B` free stack), switched `af_poly3d_clip_edge_near` to pure `int32_t` (zero `__aeabi_ldivmod`), upgraded 3D traffic vehicles (white roof taxi sign, B-pillar side glass, dual taillights, license plates, bumpers), added wet-asphalt tire spray OAM puffs behind the player coupe (`107/512` OBJ tiles, `peak_oam=13/128`), and enabled single-VBlank Mode 4 flipping + `2x` arcade physics step for responsive driving. Rebuilt **`158,932 B`** (`0` warnings, `8/8` tests), **`mGBA 0.10.5`: `7.59 FPS` parked (`7.84 vb/f`) / `7.20 FPS` driving (`8.22 vb/f`)**.
