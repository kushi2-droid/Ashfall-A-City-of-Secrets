# Layer and VRAM plan

| Resource | Size | Use |
|----------|------|-----|
| BG0 charblock | 12 KB | Ground tiles |
| BG1 charblock | 12 KB | Angled building facades |
| BG2 charblock | 12 KB | Rooftops (parallax about 1.12x–1.15x of BG0) |
| BG3 charblock | 12 KB | UI font and dialogue frames |
| Screenblocks | 16 KB | Tile maps (8 x 2 KB) |
| OBJ tiles | 32 KB | Sprites: Arjun 2–4 objects, NPCs 24, vehicles 16, props/clues 24, UI 16, reserve 44 |

Note: charblocks and screenblocks share the same 64 KB BG area of VRAM. With 48 KB of charblocks plus 16 KB of screenblocks, place screenblocks in the unused end of the BG region and verify no overlap in the mGBA map viewer. OBJ tiles live in the separate 32 KB block at 0x06010000.

## Streaming interaction
The city streams in 16x16-tile (128x128 px) ROM chunks into 32x32-tile VRAM screenblocks, copied during VBlank as Arjun crosses chunk boundaries. Limit the copy to what fits in the VBlank window (spread large chunks over several frames) and double-check seams between districts.

## Palette banks
16 banks of 15 colors plus transparent. Suggested split: ground, facades, roofs/UI shared per district; characters share banks across a scene; fade and weather effects (rain, sodium-lit night) by swapping or modulating banks, not by new tiles.

## Atmosphere targets (from the world spec)
- Overcast mist and rain: Ch. 1, Ch. 15.
- Warm golden hour: Ch. 3 (Beach), Ch. 11 (Promenade).
- Stark sodium-lit night: Ch. 16 (Hospital), Ch. 18 (Airport), Ch. 20 (Estate).
