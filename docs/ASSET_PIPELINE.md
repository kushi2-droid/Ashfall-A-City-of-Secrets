# ASHFALL — Blender-to-GBA Asset Pipeline & Audio Direction (V2.2)

> **Source Document:** `docs/ASHFALLFinalMasterProductionBible (1).pdf` (Part VII — Blender-to-GBA Asset Conversion Pipeline, page 49; Part VIII Skill 3 — Blender Asset Artist, page 52; Part X — Audio Direction & Main Theme Music Prompts, pages 56–57; with visual/character notes from Parts II–III).

---

## Part VII — Blender-to-GBA Asset Conversion Pipeline

### ASHFALL V2.2 — Blender-to-GBA Asset Pipeline

1. **Modeling & Lighting (Blender):** Stylized low-poly buildings, characters, and coastal props matched to Ashfall's 9 districts. Never attempt to load `.blend`/`.glb` models into the GBA ROM.
2. **Orthographic Rendering:** Camera tilted 45°–60°; output exact GBA multiples (`16x16`, `32x32`, `64x64` px); 1-sample nearest-neighbor filtering with transparent background.
3. **Palette Quantization:** Shared 16-color (`4bpp`) district and character palettes (index 0 = transparency).
4. **Offline `grit` Conversion:**
   - **Sprites (32x32 `4bpp`):**
     ```sh
     grit sprite.png -gt -gB4 -Mw 4 -Mh 4 -p -ftc
     ```
   - **Background Tilesets + Maps:**
     ```sh
     grit tileset.png -gt -gB4 -m -mRtf -mLs -p -ftc
     ```
5. **Verification:** Inspect tile/palette alignment in mGBA (`Tools > View sprites / View palette / View map`).

### Skill 3 — Blender Asset Artist Standards (from Part VIII)

- **Asset Scope:** Character sprites (Arjun + customizable hair variants, Rani, Kiran, Varun, Krish, Leona, NPCs), coastal buildings across 9 districts, vehicles, café/hospital/mansion interiors, and UI portraits.
- **Render Rules:** Orthographic camera tilted 45°–60°; exact GBA tile multiples (`16x16`, `32x32`, `64x64` px); 1-sample nearest-neighbor filtering with transparent background to prevent anti-aliased fringe artifacts.
- **Conversion Standard:** Quantize to 15 colors + index-0 transparency (`4bpp`) and convert offline via `grit` (`-gt -gB4 -Mw <w> -Mh <h> -p -ftc` for sprites; `-gt -gB4 -m -mRtf -mLs -p -ftc` for tilemaps).
- **Constraints:** Never assume Blender `.blend`/`.glb` files load into GBA ROM. Preserve established character designs (Arjun dark jacket, Rani ponytail, etc.).

### Canon Character & Environment Visual Notes (from Parts II–III)

- **Main Cast:**
  - **Arjun (28):** Average build; dark casual jacket; short initial hair (customizable hairstyles in-game `[CONFIRMED CANON]`). Animations/Expressions `[NEW PRODUCTION DETAIL]`: Idle coat-pocket stance, crouch-inspect, notebook jotting, intense brow-furrow deduction pose, guarded combat stance (Ch. 16), stunned realization (Ch. 14/19).
  - **Rani (26):** Ponytail; modern casual clothing (medical coat/scrubs during Hospital chapters `[NEW PRODUCTION DETAIL]`). Animations/Expressions `[NEW PRODUCTION DETAIL]`: Clinical body examination kneel, file-terminal lookup, warm conversational gestures, surgical readiness, tearful resolve (Ch. 19).
  - **Kiran (28):** Police uniform on duty or neat casual wear off duty; short practical hair.
  - **Varun (29):** Messy dark hair; casual/police field attire; carries ruggedized tablet/drive `[NEW PRODUCTION DETAIL]`.
  - **Krish (60):** Distinguished 60-year-old statesman; tailored civic attire; silver-streaked hair `[NEW PRODUCTION DETAIL]`.
  - **Leona (33):** Long hair; commercial/charter pilot uniform or modern casual clothing.
- **Chapter 1 Cast & Assets:** Café interior, rain exterior, 7 hotspots, 8 character rigs (`Girl Who Brought Drinks (25)` long dark hair/casual top/jeans/sneakers; `Boy 1 (25)` short black hair/casual shirt/trousers/sneakers; `Boy 2 (26)` medium dark hair/casual jacket/T-shirt/jeans; `Café Worker / Coffee Maker (24)` hair tied back/café uniform & apron; `Café Victim (27)` short neat black hair/smart-casual shirt/dark jeans/wristwatch).
- **Weather & Lighting Palette `[NEW PRODUCTION DETAIL]`:** Overcast coastal mist and rain for key investigations (Ch. 1 rain clue, Ch. 15 ambush), warm golden-hour lighting for character breathers (Ch. 3 Beach, Ch. 11 Promenade), and stark sodium-lit night scenes for Act III tension (Ch. 16 Hospital, Ch. 18 Airport, Ch. 20 Estate).

---

## Part X — Audio Direction & Main Theme Music Prompts `[NEW PRODUCTION DETAIL]`

### 1. Musical Identity & Thematic Pillars

The score for **ASHFALL** balances noir coastal melancholy with procedural investigative tension and tragic moral weight. Rather than aggressive action rock or stereotypical thriller bombast, the musical palette reflects the central clash between Krish's composed public elegance and the rotting institutional network beneath Ashfall.

| Musical Pillar | Narrative Role | Instrumentation & Texture |
|---|---|---|
| **Ashfall Coastal Noir** | City atmosphere, rain-lit Downtown, Old Ashfall alleys | Solo muted piano, rain-washed Rhodes electric piano, upright contrabass, brushed snare |
| **Arjun's Investigative Pulse** | Clue inspection, deduction board, chasing leads | Tight staccato cello ostinato, subtle ticking percussion, minor-key solo violin |
| **Krish's Civic Mask** | Public appearances, Krish's Estate, Act III betrayal | Warm chamber strings, solo French horn, deceptive major-to-minor harmonic pivots |
| **Rani's Moral Anchor** | Hospital scenes, personal conversations, Chapter 19 restraint | Expressive solo cello and warm acoustic piano in sparse, intimate voicings |

### 2. GBA Audio Hardware Budget (`libgba` / Direct Sound + PSG)

- **Playback Architecture:** 2 DMA Direct Sound channels (FIFO A/B) for streamed or tracker-mixed atmospheric percussion, bass, and sampled piano/strings at 13,379 Hz or 16,384 Hz (11–14% CPU budget max), paired with 4 hardware PSG channels (2 Pulse, 1 Wave, 1 Noise) for UI clicks, deduction board chimes, dialogue blips, and coastal rain/wind texture.
- **Looping & Adaptive Transitions:** Four core loop stems (Main Theme, Exploration Noir, Investigation Pulse, High-Stakes Confrontation) stored as compact tracker patterns (Maxmod / `.mod` or `.xm` converted offline) so ROM footprint remains well under 1.5 MB for the full soundtrack.

### 3. Ready-to-Use AI Music Generation Prompts (Main Theme)

#### Primary Main Theme Prompt (Suno / Udio / Lyria — Instrumental)

> **Prompt:** Cinematic noir detective game main theme, 82 BPM, D minor, moody coastal city at dusk. Opens with a lone reverberant upright piano motif and faint rain-soaked vinyl texture, joined by a mournful solo cello carrying a memorable 8-bar melody of quiet determination and betrayal. Gradually builds with a pulsing staccato string ostinato, deep contrabass, brushed jazz-noir snare, and distant melancholic brass swells. Sophisticated, restrained, emotionally tragic yet resolute, balancing calm elegance with hidden menace. No vocals, clean orchestral-noir production, seamless loopable ending.

#### Short Tag / Style Prompt (For Tag-Based Generators)

> **Style Tags:** `noir detective soundtrack, cinematic orchestral, melancholic solo piano, mournful solo cello, dark coastal atmosphere, tense staccato strings, subtle brushed drums, minor key, 82 BPM, emotional betrayal, neo-noir mystery, instrumental only`

#### GBA Chiptune / 32-Bit Arrangement Prompt (Hardware-Authentic Reference)

> **Prompt:** 32-bit Game Boy Advance era noir detective main theme, 82 BPM, D minor, warm sampled piano and melancholic strings layered over crisp GBA pulse-wave arpeggios and soft noise-channel rain percussion. Memorable moody detective melody with emotional weight and understated suspense, authentic early-2000s handheld RPG/mystery soundfont character, loop-ready instrumental.
