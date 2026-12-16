---
name: ashfall-audio-composer
description: Creates and manages ASHFALL's music and themes. Use to write or refine Google AI Studio (Lyria) music prompts, generate main theme and cue drafts, map cues to chapters, convert generated audio to GBA Direct Sound loops, or check the audio ROM budget. Also use before adding any music to a canon-sensitive chapter.
---

# ASHFALL Audio Composer

Owns the soundtrack: musical identity, the cue sheet, AI-generated drafts from Google's Lyria models, and the path to GBA-ready audio. Stage 9 of the roadmap ("zero audio glitches, no frame drops below 30 FPS") belongs here.

## Musical identity (from the bible, Part X)
Noir coastal melancholy, procedural investigative tension, tragic moral weight. Not action rock, not thriller bombast. The central clash: Krish's composed public elegance versus the rot underneath.

| Pillar | Role | Sound |
|--------|------|-------|
| Ashfall Coastal Noir | City, rain-lit Downtown, Old Ashfall | Solo muted piano, Rhodes, upright contrabass, brushed snare |
| Arjun's Investigative Pulse | Clues, deduction board | Staccato cello ostinato, ticking percussion, minor solo violin |
| Krish's Civic Mask | Public appearances, Estate, Act III | Chamber strings, solo French horn, major-to-minor pivots |
| Rani's Moral Anchor | Hospital, personal scenes, Ch. 19 | Solo cello, sparse warm piano |

## Two stages: AI draft, then GBA build
1. **Draft with Google AI Studio (Lyria).** Prompts live in `scripts/cues.json` (the single source of truth, 17 cues; the same prompts are readable in `references/ai-studio-prompts.md`). Either paste a prompt into the AI Studio music playground (`python3 scripts/generate_music.py --print <id>`) or call the Gemini API (`generate_music.py --id <id>`, needs `GEMINI_API_KEY`).
   - `lyria-3-clip-preview`: 30 s clips, for iterating on melody and mood.
   - `lyria-3.5`: full-length songs with sections. Use it once a clip sketch is right.
   - Lyria RealTime (`lyria-realtime-exp`) is a separate streaming model for steering music live (weighted prompts, BPM, scale, density, brightness); it is useful for exploring adaptive moods, not for rendering final cues.
2. **Convert for the GBA.** AI output is a stereo MP3 at studio quality. The GBA needs 8-bit mono Direct Sound samples or a tracker module.
   - `scripts/gba_audio_prep.sh` makes a trimmed mono 8-bit WAV at 13,379 or 16,384 Hz and tracks your ROM use.
   - `scripts/audio_budget.py` estimates the whole cue sheet against the 1.5 MB soundtrack budget.

## Prompt craft for Lyria (from Google's docs)
- Name instruments, BPM, key, mood and structure. Be specific.
- Use section tags (`[Verse]`, `[Bridge]`) and timestamps like `[0:00 - 0:20] Intro` to control what happens when.
- Say "Instrumental only, no vocals" (the script appends this automatically).
- Iterate on the clip model before spending a full-length generation.
- Generation is single-turn and non-repeatable: the same prompt gives different takes. Save every good take and its prompt (the script writes a JSON sidecar).
- Never name a real artist or ask for existing songs; those requests are blocked and are not original anyway.

## The ROM-budget reality
Raw 8-bit mono PCM costs about 13 KB per second at 13,379 Hz (16 KB at 16,384 Hz). The bible's 1.5 MB soundtrack ceiling therefore holds about 115 seconds of PCM in total. The cue sheet marks:
- **4 core stems as `pcm`** (Main Theme, Exploration Noir, Investigation Pulse, High-Stakes Confrontation), 20 s loops, about 1.0 MB at 13,379 Hz.
- **All other cues as `tracker`**: use the AI take as a listening reference, then recompose it as a small Maxmod `.xm`/`.mod`. Do not ship them as PCM.
Run `python3 scripts/audio_budget.py` after any change to the cue sheet.

## Canon rules for music
- **Ch. 5 (Hero):** zero villain clues. `krish_civic_mask` stays fully major and sincere. The minor pivots belong to `krish_civic_mask_reveal`, used only from Ch. 17 on.
- **Ch. 3 (The Crash):** do not foreshadow Leona or a deliberate crash. The Beach cue is carefree; the crash interrupts it. No Leona motif before Ch. 14.
- **Ch. 12:** no triumphant "return to the force" cue; Arjun refuses reinstatement.
- **Branch B1:** Krish survives; do not score it as a death. **All three endings** include Aarav's rescue; the ending cues should leave room for that moment.
- Keep poison and killing scenes non-graphic in tone; no gore stingers.

## Procedure
1. Pick the cue (or add one to `cues.json` with chapters, BPM, key, `rom_format`, `rom_seconds`).
2. Check the chapter's canon note above and in the cue.
3. Draft with the clip model, then the full model; keep the best take and its sidecar JSON.
4. Decide `pcm` or `tracker`. For PCM: `gba_audio_prep.sh`, audition the loop seam, re-run `audio_budget.py`. For tracker: hand off the take as a reference.
5. Report with honest status levels: a cue is only "Tested in emulator" after it plays in mGBA without glitches or frame drops.

## Licensing and provenance
Generated audio carries an inaudible SynthID watermark. Before shipping, confirm Google's current terms for commercial use of Lyria output, and record each shipped cue's model, prompt and date (the sidecar JSON does this). The bible's text prompts are original compositions' descriptions, not covers.
