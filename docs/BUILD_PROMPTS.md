# ASHFALL: build prompts for Antigravity

How to use: paste ONE prompt at a time into the Antigravity agent. Wait until it finishes, test the result in mGBA yourself, then tell the agent what you saw. Only then go to the next prompt. After every stage, make a backup copy of the project folder.

Every prompt below begins with the same shared header. Paste the header and then the stage text.

## Shared header (paste first, every time)

```
You are building ASHFALL, a canon-locked Game Boy Advance detective game in C99 with devkitARM and libgba.
Before you start: read .agent/rules/ashfall-canon.md, docs/PROJECT_STATUS.md, and load the skills that apply
(ashfall-canon-guardian always; plus gba-systems-engineer, pseudo3d-graphics-engineer, blender-asset-artist,
open-world-designer, qa-testing-engineer, ashfall-audio-composer as the stage needs).
Rules: work ONLY on the stage below. Never change story canon, chapter titles, characters or the map. If something
conflicts with canon or is missing, stop and ask me; log it in docs/CANON_DECISION_LOG.md. Run the build and test
commands yourself in the terminal and show me the real output. Report status with these words only: Designed,
Implemented, Built, Tested in emulator, Tested on hardware. You cannot see mGBA, so end with a short checklist of
what I should look at in mGBA. Update docs/PROJECT_STATUS.md when done. Keep every change small and explain what
files you changed.
```

---

## Stage 1: Split the bible into project docs (do this first)

```
STAGE 1. The file docs/ASHFALL_Final_Master_Production_Bible.pdf is the source of truth. Split it into these
markdown files in docs/, keeping every [CONFIRMED CANON], DEC-xx and clue ID exactly as written, and do not
summarize away details: STORY_BIBLE.md, EVIDENCE_REGISTER.md, MISSION_DESIGN.md, ENDING_LOGIC.md,
TECHNICAL_ARCHITECTURE.md, ASSET_PIPELINE.md, CITY_GEOGRAPHY.md, QA_TEST_PLAN.md. Then read
.agent/skills/ashfall-canon-guardian/references/known-bible-conflicts.md and add every item there to
docs/CANON_DECISION_LOG.md as an [UNRESOLVED CANON DECISION] with the options. Do not resolve them yourself.
Run: python3 .agent/skills/ashfall-canon-guardian/scripts/canon_lint.py . and report the result.
```
Done when: the 8 files exist and the log has the open items. Then answer the open items yourself (or leave them until the chapter that needs them).

## Stage 2: Check the tools

```
STAGE 2. Verify my development environment. Run and show output for: arm-none-eabi-gcc --version, make --version,
grit (any command that shows it exists), gbafix, and check that DEVKITPRO and DEVKITARM are set. Run make test.
Run make rom. If make rom fails, fix the Makefile or main.c (smallest change) and rebuild. Tell me which tools are
missing, if any, and the exact install step for Windows.
```
Done when: `make test` passes and `build/ashfall.gba` exists.

## Stage 3: Minimal ROM that boots

```
STAGE 3. Make build/ashfall.gba boot in mGBA and respond to the A button, with a stable 30 FPS loop
(2 VBlanks per logic frame). Keep it minimal: title text, a frame counter, A-button feedback. Do not add game
features. Build it. Give me the exact checklist of what I should see in mGBA.
```
Done when: you open it in mGBA, see the text, and pressing A (the X key) changes the screen.

## Stage 4: Core engine

```
STAGE 4. Implement the core engine in C99 with Q24.8 fixed-point: a controllable player (Arjun) moving on a
tile map inside a test room, a camera that follows him, AABB tile collision, and a simple scene manager
(title scene, test-room scene). Use the d-pad, 30 FPS, no floating point. Add host unit tests for movement and
collision logic in tests/. Run make test and make rom. Report the memory impact on IWRAM/EWRAM/VRAM and run
python3 .agent/skills/gba-systems-engineer/scripts/budget_check.py.
```
Done when: in mGBA you can walk around a room, you stop at walls, and it stays smooth.

## Stage 5: Pseudo-3D look and asset pipeline

```
STAGE 5. Build the pseudo-3D test street: a ground layer (BG0), angled building facades (BG1), rooftops scrolling
about 1.12x faster (BG2), and sprites that sort by depth so Arjun can walk behind a building and be hidden by its
roof. Use placeholder art that you generate yourself as small PNGs (15 colors plus transparent, sizes multiples
of 8) and convert them with grit using .agent/skills/blender-asset-artist/scripts/convert_assets.sh. Do not
invent final character designs. Tell me which art I must later replace with real Blender renders.
```
Done when: in mGBA the street looks layered and the roof parallax is visible.

## Stage 6: The nine-district city with no loading screens

```
STAGE 6. Implement seamless chunk streaming: 16x16-tile chunks streamed into a 32x32 VRAM screenblock ring as
the player crosses chunk edges, with the nine districts laid out exactly as in docs/CITY_GEOGRAPHY.md and the road
matrix RD-01 to RD-09. Use simple placeholder tiles per district. No loading screens. Tag every interior
ACCESSIBLE, MISSION_ONLY, SCENERY or LOCKED_UNTIL_CHAPTER. Add a debug overlay showing the current district.
Do not move or rotate any district.
```
Done when: you can walk across all nine districts, the overlay changes names, and there are no visible glitches at the seams.

## Stage 7: Gameplay systems (the detective loop)

```
STAGE 7. Implement: dialogue boxes with a text engine; an inspection system (hotspots with a prompt); witness
questions chosen from a menu; the evidence notebook with clue IDs from docs/EVIDENCE_REGISTER.md; the deduction
system (2 wrong deductions allowed, the 3rd resets to the chapter's deduction checkpoint); SRAM saves with 3 slots
and a checksum, using af_story_state_t. Add host tests for deduction rules and save/load corruption detection.
Show me a checklist for the Chapter 1 loop.
```
Done when: tests pass, and in mGBA you can inspect, question, record a clue, make a wrong deduction, and save and reload.

## Stage 7b: Playable Chapter 1 (first real content; do before Stage 8)

```
STAGE 7B. Implement Chapter 1 "The Last Cup" exactly per docs/STORY_BIBLE.md and docs/MISSION_DESIGN.md: the
single-floor café, the 7 inspection areas, the 11 clue entries mapped to CL-01-01..CL-01-06, witnesses, the
culprit, the "Gotcha." ending and the 3-strike deduction. Keep poison details abstract and non-operational. Use
placeholder art. Do not add story that is not in the bible; if dialogue is missing, write minimal placeholder lines
and mark them [NEW PRODUCTION DETAIL]. Run canon_lint.py, make test, make rom.
```
Done when: you can solve Chapter 1 start to finish in mGBA.

## Stage 8: The 20 chapters (repeat for each chapter, one at a time)

```
STAGE 8, CHAPTER <N>. Implement Chapter <N> "<exact title>" from docs/MISSION_DESIGN.md and
docs/EVIDENCE_REGISTER.md: objectives, triggers, checkpoints, failure rules, clues and variables. Follow the
canon rules (Ch.3 Leona unidentified until Ch.14, Ch.7 Port chase into Hospital with a hand injury, Ch.12 no police
reinstatement, Ch.19 sets VAR_RANI_RESTRAINT_CH19 and VAR_CH20_ARMED and dispatches the port rescue). Placeholder
art and dialogue are fine, marked [NEW PRODUCTION DETAIL]. Add a regression test for any variable this chapter
sets. Run canon_lint.py, make test, make rom. Update PROJECT_STATUS.md.
```
Do chapters in order 1 to 20. Ask the agent to stop and ask about the two open canon questions before Chapter 2 (family tree) and Chapter 20 Branch A.

## Stage 9: Audio and presentation

```
STAGE 9. Integrate music and sound with Maxmod (mixing rate set to 13379 Hz if possible; tell me if the library
forces 16 kHz). Use the four core PCM loops and tracker cues from .agent/skills/ashfall-audio-composer/scripts/cues.json.
Hook cues to chapters per the cue sheet and its canon notes. Run audio_budget.py and keep the soundtrack under
1.5 MB. Add a title screen, menu and chapter cards. If music files are not yet generated, use silent placeholders.
```
Done when: music plays and loops with no glitches or slowdown.

## Stage 10: QA and release candidate

```
STAGE 10. Act as the QA testing engineer: run make test, the ending matrix script, canon_lint.py and the budget
checks; do a clean-save playthrough checklist for all 20 chapters; verify all 24 Chapter 20 ending combinations;
verify SRAM corruption recovery. Produce docs/QA_REPORT.md using .agent/skills/qa-testing-engineer/references/report-template.md.
List every failure first and say exactly what has NOT been verified (emulator, real hardware).
```

---

## When something goes wrong

```
The last step failed or looks wrong in mGBA: <describe what you see or paste the error>.
Find the cause, make the smallest fix, rebuild, and tell me what you changed and what you verified.
```
