# ASHFALL — Antigravity Skill Pack

Built from Part VIII of the ASHFALL Final Master Production Bible (canon-locked, December 2026).

## What is inside
```
.agent/
  rules/ashfall-canon.md                 always-on canon rule
  workflows/ashfall-verify.md            /ashfall-verify: lint + host tests + matrix + budget
  skills/
    ashfall-canon-guardian/              story/canon gatekeeper (+ canon_lint.py)
    gba-systems-engineer/                C99, devkitARM, libgba, saves, memory (+ verify_host.sh, budget_check.py)
    pseudo3d-graphics-engineer/          camera, layers, OAM depth, VRAM
    blender-asset-artist/                Blender to grit pipeline (+ convert_assets.sh)
    open-world-designer/                 map, streaming, interiors, 20 missions
    qa-testing-engineer/                 honest verification (+ ending_matrix.py)
    ashfall-audio-composer/              music themes: 17 Google AI Studio (Lyria) cue prompts, API script, GBA audio prep, ROM audio budget
```

## Install
- **One project:** copy the `.agent/` folder into the root of the ASHFALL repo (next to `Makefile`, `src/`, `docs/`).
- **All projects:** copy the folders in `.agent/skills/` into `~/.gemini/antigravity/skills/`.

Antigravity reads each skill's `name` and `description` and loads the full instructions only when a task matches, so keep descriptions specific if you edit them. Set `ashfall-canon.md` to "Always On" in the Rules panel.

## Music from Google AI Studio
1. `python3 .agent/skills/ashfall-audio-composer/scripts/generate_music.py --list` shows the 17 cues.
2. Paste a prompt into the AI Studio music playground (`--print main_theme`, or read `references/ai-studio-prompts.md`), or call the Gemini API with `GEMINI_API_KEY` set: `--id main_theme --model lyria-3-clip-preview` to sketch, then `lyria-3.5` for the full take.
3. `gba_audio_prep.sh <take.mp3> <cue_id>` makes an 8-bit mono GBA loop; `audio_budget.py` checks the 1.5 MB soundtrack budget.
The API script follows Google's public docs but has not been run against the live service; check the first response by hand.

## Quick checks (run from the repo root)
```
python3 .agent/skills/ashfall-canon-guardian/scripts/canon_lint.py .
bash    .agent/skills/gba-systems-engineer/scripts/verify_host.sh
python3 .agent/skills/gba-systems-engineer/scripts/budget_check.py
python3 .agent/skills/qa-testing-engineer/scripts/ending_matrix.py
```

## Read first
`ashfall-canon-guardian/references/known-bible-conflicts.md` lists stale text and real ambiguities found inside the bible (for example the Ch. 2 family tree wording and Branch A's outcome for Krish). Those need creator answers before the related content is built.
