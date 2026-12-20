# ASHFALL — 10-Stage Development Roadmap, QA Test Plan & V2.2 Audit (V2.2)

> **Source Document:** `docs/ASHFALLFinalMasterProductionBible (1).pdf` (Part IX — 10-Stage Development Roadmap, QA Plan & Final V2.2 Audit, pages 53–55; plus Part VIII Skill 5 — QA Testing Engineer, page 52).

---

## Part IX — 10-Stage Development Roadmap, QA Plan & Final V2.2 Audit

### ASHFALL V2.2 — 10-Stage Controlled Development Roadmap

| Stage | Name | Primary Deliverable | Exit Criteria & Verification |
|---|---|---|---|
| **1** | Source Audit & Canon Lock | V2.2 Bible + Canon Decision Log + Official Map | Creator signs off on `DEC-01`..`DEC-08`; zero Dev references. |
| **2** | Development Environment | `devkitARM`, `libgba`, `grit`, Make, mGBA verified | `arm-none-eabi-gcc --version` & `make rom` check passes. |
| **3** | Minimal GBA ROM | Bootable `build/ashfall.gba` with input test | Launches in mGBA; responds to `KEY_A`; 30 FPS VBlank stable. |
| **4** | Core Engine | Fixed-point movement, camera, AABB collision, scenes | Controllable Arjun in test block at stable 30 FPS. |
| **5** | Pseudo-3D & Asset Pipeline | Blender-to-grit workflow + test street scene | Angled facades + parallax roofs + OAM depth sorting verified in mGBA. |
| **6** | City Foundation | 9-district seamless chunk streaming | Walk/drive across all 9 districts with zero loading screens & map fidelity. |
| **7** | Gameplay Systems | Dialogue, inspection, notebook, deduction, SRAM saves | 7-area Ch. 1 loop, 3-strike deduction, and save/load checksums pass. |
| **8** | 20-Chapter Implementation | Chapters 1–20 in strict narrative order | Each chapter passes its own mission, evidence, and continuity test. |
| **9** | Audio & Presentation | GBA music/SFX, coastal ambience, menus, title screen | Zero audio glitches or frame drops below 30 FPS. |
| **10** | QA & Release | Release Candidate ROM + full test report | Clean-save campaign + all 24 ending combinations verified on mGBA & hardware. |

---

### QA Test Plan & Verification Standards

#### ASHFALL V2.2 — QA Test Plan & Verification Matrix

- **Automated Host Tests (`make test`):** Verifies all 24 Chapter 20 ending combinations (Branch A = 12, Branch B1 = 4, Branch B2 = 8), mandatory child rescue (100%), one-time variable locking, invalid input rejection, and save checksum integrity.
- **Canon Regression Checklist:** Zero Inspector Dev references; Chapter 7 hospital sequence preserved as `[CONFIRMED CANON]`; Rani not hard-coded as `"surgeon"`; Leona concealed in Ch. 3–13; Krish survives in Outcome B1. <!-- lint-ignore: exclusion note only -->
- **Hardware & Emulator Profiling (mGBA + GBA):** Verify 30 FPS frame budget (`<= 33.3 ms`), zero VRAM/OAM overflow (`<= 128` objects), zero district seam glitches during chunk streaming, and SRAM persistence across power cycles.

*(Note: The QA checklist wording `"Rani not hard-coded as 'surgeon'"` and the audit table lines below are preserved verbatim from Part IX of the Master Production Bible; see `docs/CANON_DECISION_LOG.md` and `.agent/skills/ashfall-canon-guardian/references/known-bible-conflicts.md` regarding `DEC-07` vs. Part IX stale text.)*

---

### Final V2.2 Production Audit Report

| Audit Category | Verified V2.2 Status |
|---|---|
| **Canon Restorations** | Chapter 7 Hospital sequence restored as `[CONFIRMED CANON]`; Rani's exact title of `"surgeon"` demoted to `[UNRESOLVED CANON DECISION]`; Chapter 1 `"wristed coin"` demoted to `[UNRESOLVED CANON DECISION]`; Chapter 12 independent detective return & removal of Inspector Dev enforced across all files. <!-- lint-ignore: exclusion note only --> |
| **Unresolved Creator Decisions** | 8 explicit items logged (`DEC-01` through `DEC-08` in Part I) without silent overwrites. |
| **Official Map Preservation** | Exact official 9-district map embedded in Part II and bundled in `assets/maps/official_ashfall_city_map.jpg` (no river, no ring highway). |
| **Ending Logic Test Results** | **Built & Passed** via `gcc -std=c99 -Wall -Wextra -Werror`: 24/24 combinations verified (A=12, B1=4, B2=8), 100% rescue continuity, zero bilocation. |
| **Toolchain & ROM Build Status** | Host C99 logic & tests: **Built & Passed** (`gcc`, `make`). GBA ROM (`devkitARM` + `libgba` + `grit` + mGBA): **Designed & Implemented** in C99 (`src/main.c`, `Makefile`); not yet compiled to `.gba` or tested in emulator/hardware because `devkitARM`/`libgba`/mGBA are not installed in this cloud sandbox. |
| **Hardware & Performance Risks** | Pseudo-3D roof parallax + seamless 9-district chunk streaming require Stage 5–6 profiling on mGBA and real GBA hardware to confirm the 30 FPS (33.3 ms) budget and 96 KB VRAM ceiling. |
| **Missing Assets** | Blender character/building/vehicle models, 4bpp `grit`-converted sprite/tile sheets, and GBA-format audio tracks (scheduled for Stages 5, 6, and 9). |
| **Recommended Next Stage** | **Stage 2 (Local Development Environment) -> Stage 3 (Minimal GBA ROM):** Install `devkitPro` (`devkitARM` + `libgba` + `grit`) and mGBA locally, run `make rom`, and verify `build/ashfall.gba` boots and responds to hardware input. |

---

### Skill 5 — QA Testing Engineer Profile (from Part VIII)

- **Test Scope:** Host C99 unit tests (`make test`), GBA ROM compilation (`make rom`), mGBA VRAM/OAM/palette inspection, clean-save 20-chapter progression, all 24 Chapter 20 ending-variable combinations, SRAM corruption recovery, and 30 FPS frame-time profiling.
- **Reporting Discipline:** Always distinguish **Designed**, **Implemented**, **Built successfully**, **Tested in emulator**, and **Tested on physical GBA hardware**. Log reproducible failures rather than rubber-stamping builds.
- **Canon QA Gate:** Verify zero references to Inspector Dev, restored Chapter 7 hospital canon status, delayed Leona reveal (Ch. 3–13), and mandatory child rescue in all 3 endings. <!-- lint-ignore: exclusion note only -->
