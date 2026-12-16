# AI Studio prompts (generated from scripts/cues.json — edit the JSON, not this file)

Paste a prompt into the Google AI Studio music playground, or run `python3 scripts/generate_music.py --id <id>`. Use `lyria-3-clip-preview` (30 s) to sketch, `lyria-3.5` (full-length) for the keeper. The suffix below is appended automatically by the script; add it yourself when pasting by hand.

**Suffix:** Instrumental only, no vocals. Original composition, clean noir-orchestral production, no spoken word.

## Main Theme (title screen, credits) — `main_theme`

- Chapters: Title, Ch. 20 credits
- 82 BPM, D minor · ROM format: **pcm** · target loop 20 s

```
Cinematic noir detective game main theme, 82 BPM, D minor, moody coastal city at dusk. [0:00 - 0:20] Intro: a lone reverberant upright piano motif over faint rain-soaked vinyl texture. [0:20 - 0:50] Verse: a mournful solo cello carries a memorable 8-bar melody of quiet determination and betrayal. [0:50 - 1:30] Build: pulsing staccato string ostinato, deep contrabass, brushed jazz-noir snare, distant melancholic brass swells. Sophisticated, restrained, emotionally tragic yet resolute, calm elegance hiding menace. [1:30 - 1:50] Outro: strip back to piano and cello, seamless loopable ending.
```

## Main Theme sketch (30 s, for fast iteration) — `main_theme_clip`

- Chapters: Reference only
- 82 BPM, D minor · ROM format: **tracker**

```
Noir detective main theme sketch, 82 BPM, D minor. Lone reverberant upright piano motif with rain-soaked vinyl texture, then a mournful solo cello plays an 8-bar melody of quiet determination, staccato strings build underneath with brushed snare. Restrained, tragic, loopable ending.
```

## Main Theme, GBA-era 32-bit arrangement (tracker reference) — `main_theme_gba_ref`

- Chapters: Reference for the Maxmod recomposition
- 82 BPM, D minor · ROM format: **tracker**

```
32-bit Game Boy Advance era noir detective main theme, 82 BPM, D minor. Warm sampled piano and melancholic strings layered over crisp pulse-wave arpeggios and soft noise-channel rain percussion. Memorable moody detective melody with emotional weight and understated suspense, early-2000s handheld mystery soundfont character, loop-ready.
```

## Exploration Noir (free roam) — `exploration_noir`

- Chapters: Ch. 1 streets, 6, 8, 12, 13; Downtown and Old Ashfall
- 76 BPM, A minor · ROM format: **pcm** · target loop 20 s

```
Coastal noir city exploration loop, 76 BPM, A minor, overcast mist and rain-lit streets. Solo muted piano, rain-washed Rhodes electric piano, upright contrabass walking softly, brushed snare. Unhurried and observant, a little lonely, no big climaxes. [0:00 - 0:20] sparse piano and bass. [0:20 - 0:50] Rhodes joins, brushes enter. [0:50 - 1:10] thin back to piano. Seamless loopable ending.
```

## Investigation Pulse (inspection, deduction board) — `investigation_pulse`

- Chapters: Ch. 1, 2, 4, 6, 8, 10, 14
- 96 BPM, E minor · ROM format: **pcm** · target loop 20 s

```
Detective investigation underscore, 96 BPM, E minor. Tight staccato cello ostinato, subtle ticking percussion like a watch, a minor-key solo violin line that appears and drops away. Focused, analytical, quietly tense, never aggressive. [0:00 - 0:20] cello ostinato and ticking only. [0:20 - 0:50] solo violin enters. [0:50 - 1:10] violin fades, ostinato continues. Seamless loop.
```

## High-Stakes Confrontation (chase, siege) — `confrontation_high_stakes`

- Chapters: Ch. 7 port chase and hospital standoff, Ch. 15 road ambush, Ch. 16 hospital defence
- 128 BPM, C minor · ROM format: **pcm** · target loop 20 s

```
High-tension chase and siege cue for a noir detective game, 128 BPM, C minor. Driving low strings, relentless snare ostinato, brass stabs, urgent violin runs. Cold sodium-lit night energy, tense but controlled, not rock, not bombastic, no electric guitars. [0:00 - 0:15] pulse and low strings. [0:15 - 0:45] brass stabs and violin runs. [0:45 - 1:00] drop to pulse only. Seamless loop.
```

## Rain-lit Café (first mystery) — `cafe_rain_mystery`

- Chapters: Ch. 1
- 80 BPM, F minor · ROM format: **tracker** · target loop 16 s

```
Intimate noir café mystery, 80 BPM, F minor, rain against a window. Rhodes electric piano, soft upright bass, brushed snare, a single muted trumpet phrase that appears once. Warm but uneasy, like a date interrupted by something wrong. Seamless loop.
```

## Rani's Moral Anchor — `rani_anchor`

- Chapters: Ch. 2, 9, 11, 17, 19, Epilogue
- 66 BPM, F major shifting to D minor · ROM format: **tracker** · target loop 16 s

```
Tender, restrained character theme, 66 BPM. Expressive solo cello and warm acoustic piano in sparse intimate voicings. Opens in F major with quiet hope, a gentle turn to D minor in the middle, then resolves softly. Human, compassionate, steady under pressure. Seamless loop.
```

## Krish's Civic Mask (public face, Ch. 5) — `krish_civic_mask`

- Chapters: Ch. 5 only
- 72 BPM, G major · ROM format: **tracker** · target loop 16 s
- **Canon note:** Ch. 5 must contain ZERO villain clues. Keep this cue fully in the major key, with no minor pivots and no dissonant undertones.

```
Warm, dignified civic anthem for a beloved statesman, 72 BPM, G major. Chamber strings and a solo French horn carrying a noble, gracious melody. Stays entirely in the major key, sincere and uplifting, no dissonance and no ominous undertones. Seamless loop.
```

## Krish's Civic Mask (unmasked) — `krish_civic_mask_reveal`

- Chapters: Ch. 17-20 (Estate approach and parlor)
- 60 BPM, G major pivoting to G minor · ROM format: **tracker** · target loop 16 s

```
The same warm civic theme as a statesman's melody, now at 60 BPM, G major pivoting to G minor. Chamber strings and solo French horn in elegant major phrases, with deceptive harmonic turns into minor that leave the horn exposed and cold. Polite on the surface, chilling beneath. Never loud, never a cartoon villain. Seamless loop.
```

## Beach Golden Hour (breather) — `beach_golden_hour`

- Chapters: Ch. 3, Ch. 11
- 88 BPM, C major · ROM format: **tracker** · target loop 16 s
- **Canon note:** Ch. 3 must not hint at Leona or the crash being deliberate. Keep it warm and carefree; the Ch. 3 plane crash should interrupt it, not be foreshadowed by it.

```
Warm golden-hour coastal breather, 88 BPM, C major. Soft Rhodes, gentle upright piano, light brushed percussion, a relaxed solo cello counter-melody. Relaxed, friendly, a little romantic, calm sea evening. Seamless loop.
```

## Courtroom Flashback (Arjun's past) — `flashback_courtroom`

- Chapters: Ch. 10
- 90 BPM, B minor · ROM format: **tracker** · target loop 16 s

```
Archival, memory-like flashback underscore, 90 BPM, B minor. Muffled felt piano, slow tape-warped strings, a distant clock-like pulse, building a controlled anger that never boils over. Sepia, regretful, tense. Seamless loop.
```

## Hospital Vigil (recovery wing) — `hospital_vigil`

- Chapters: Ch. 17
- 58 BPM, E-flat minor · ROM format: **tracker** · target loop 14 s

```
Quiet night-shift hospital vigil, 58 BPM, E-flat minor. Sparse warm piano, long soft string pads, a faint heartbeat-like low pulse. Anxious stillness, fragile hope, no sudden hits. Seamless loop.
```

## Airport Messenger (Leona's confession) — `airport_messenger`

- Chapters: Ch. 18
- 70 BPM, A minor · ROM format: **tracker** · target loop 14 s

```
Nocturnal confession scene under sodium lights, 70 BPM, A minor. Sparse piano notes, breathy low flute, distant ticking, a single long cello line expressing guilt. Hushed, haunted, deliberate. Seamless loop.
```

## Estate, Branch A: Two Cups — `estate_two_cups`

- Chapters: Ch. 20 Branch A
- 58 BPM, D minor · ROM format: **tracker** · target loop 16 s

```
A quiet, tense ritual conversation, 58 BPM, D minor. The main detective theme restated by solo piano and solo cello, very sparse, with long silences and soft room tone. Two people sharing coffee while everything is at stake. Polite, controlled, devastating. Seamless loop.
```

## Ending B1: Arrest Alive — `ending_b1_arrest`

- Chapters: Ch. 20 Branch B1
- 74 BPM, D major · ROM format: **tracker** · target loop 12 s

```
Restrained resolution, 74 BPM, D major. The main detective theme turned from D minor to D major: piano and strings, warm and relieved, justice served lawfully, a hint of sadness underneath. Gentle swell, then a soft finish.
```

## Ending B2: Arjun's Sacrifice — `ending_b2_sacrifice`

- Chapters: Ch. 20 Branch B2
- 54 BPM, D minor · ROM format: **tracker** · target loop 12 s

```
Mournful elegy, 54 BPM, D minor. The main detective theme played by solo cello over sparse piano, quiet strings rising and falling away. Grief, dignity and acceptance, no melodrama. Slow fade.
```
