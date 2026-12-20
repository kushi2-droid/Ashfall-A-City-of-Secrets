# ASHFALL — Path A Blender Asset Swap Guide

Blender is not installed on this workstation, so all current PNGs in `assets/placeholders/` are original procedural placeholders. Every asset is named, sized, quantized, and compiled through `Makefile` + `grit` so real Blender renders drop in with **zero C engine changes**.

## One-Command Export

Install **Blender 3.6+** and run:

```bash
# Modern player coupe (8 yaw angles around Z, low chase elevation)
blender --background models/noir_coupe.blend --python tools/blender_export_ashfall.py -- \
    --mode vehicle --name veh_noir_sedan --size 64x32 --angles 8 --tilt 18

# Hero building exterior (45-60 deg orthographic tilt, depth face on RIGHT)
blender --background models/downtown_cafe.blend --python tools/blender_export_ashfall.py -- \
    --mode building --name prop_hero_cafe --size 64x64 --tilt 28

# Pedestrian 4-frame walk cycle (timeline frames 1..4)
blender --background models/ped_coat.blend --python tools/blender_export_ashfall.py -- \
    --mode ped --name char_ped_coat --size 16x32 --tilt 18
```

Then rebuild with:

```bash
make assets && make rom
```

## Direct Swap Table (Current `OBJ` Budget: `944 / 1,024` tiles)

| Placeholder PNG (`assets/placeholders/`) | Size | Tiles | Palette Bank | Replacement Priority |
|---|---|---|---|---|
| `veh_noir_sedan_{center,left,right}_64x32.png` | `64x32` | `16×3 = 48` | Bank `0` | **P1** (can expand to `8` angles inside `OBJ` free slots or bank swap) |
| `prop_car_shadow_32x16.png` | `32x16` | `8` | Bank `1` | P3 |
| `prop_billboard_bldg_64x64.png` | `64x64` | `64` | Bank `2` | **P1** (keep depth wall on RIGHT for auto mirroring!) |
| `prop_hero_fountain_32x32.png`, `prop_billboard_kiosk_32x32.png` | `32x32` | `16×2 = 32` | Bank `2` | P2 |
| `prop_billboard_tower_32x64.png` | `32x64` | `32` | Bank `2` | **P1** |
| `prop_billboard_{tree,pine,palm}_32x64.png` | `32x64` | `32×3 = 96` | Bank `3` | P2 |
| `prop_noir_lamp_16x32.png` | `16x32` | `8` | Bank `4` | P3 |
| `prop_billboard_{brick,house}_64x64.png` | `64x64` | `64×2 = 128` | Bank `5` | **P1** (keep depth wall on RIGHT!) |
| `prop_hero_{cafe,orphanage,estate_gate}_64x64.png` | `64x64` | `64×3 = 192` | Bank `5` | **P1** |
| `prop_billboard_hangar_64x64.png` | `64x64` | `64` | Bank `6` | P2 |
| `prop_billboard_{crane,smokestack}_32x64.png` | `32x64` | `32×2 = 64` | Bank `6` | P2 |
| `prop_billboard_container_32x32.png`, `prop_clutter_barrier_32x16.png` | `32x32`, `32x16` | `16+8` | Bank `6` | P3 |
| `prop_billboard_hospital_64x64.png`, `prop_beacon_pole_16x32.png` | `64x64`, `16x32` | `64+8` | Bank `7` | **P1** |
| `veh_traffic_{taxi,sedan,van}_32x16.png` | `32x16` | `8×3 = 24` | Banks `6,2,7` | **P1** |
| `char_ped_{coat,umbrella,jacket}_16x32.png` | `16x32` | `8×3 = 24` | Banks `5,2,6` | P2 (add walk frames) |
| `tileset_sky_*_tiles.png` (`10` strips) | `256x32`..`256x40` | BG `CBB 0` | BG Bank `0` | P2 (painted volumetric clouds) |

## Non-Negotiable Rules
- Palette index `0` is strictly transparent (`#000000` unused for visible pixels).
- Max `15` visible colors per sprite bank (4bpp).
- Keep the shaded 3D side wall on the **RIGHT** side of `bldg`, `brick`, `house`, `hero_orphanage`, and `hero_cafe` so GBA OAM `pa = -scale_pa_q8` automatically mirrors them inward on the right half of the street.
- Never include `.blend` or `.glb` files in the ROM.
