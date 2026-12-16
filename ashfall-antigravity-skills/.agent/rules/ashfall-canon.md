# ASHFALL — Always-On Canon Rule

ASHFALL is a canon-locked Game Boy Advance detective game (C99, devkitARM + libgba). Every agent follows this rule on every task.

## Source-of-truth precedence (highest wins)
1. Explicit creator decisions and original story details `[CONFIRMED CANON]`
2. Official city map `assets/maps/official_ashfall_city_map.jpg` (nine districts, eastern coastline, no river, no ring highway)
3. `docs/CANON_DECISION_LOG.md` and `docs/STORY_BIBLE.md` (v2.2)
4. `docs/EVIDENCE_REGISTER.md`, `docs/MISSION_DESIGN.md`, `docs/ENDING_LOGIC.md`
5. Proposals tagged `[RECOMMENDED REVISION]` / `[NEW PRODUCTION DETAIL]`

## Non-negotiable
- Never alter story canon, rename chapters or characters, move or rotate a district, or reintroduce Inspector Dev (he does not exist).
- Never silently overwrite canon. If a technical or design constraint collides with canon, log both options in `docs/CANON_DECISION_LOG.md` as `[UNRESOLVED CANON DECISION]` and ask the creator.
- Never claim a feature is "built" or "tested" without running the command that proves it. Use the five status words: Designed / Implemented / Built / Tested in emulator / Tested on hardware.
- Load the `ashfall-canon-guardian` skill before touching story, dialogue, chapters, characters, locations, evidence, or endings.
