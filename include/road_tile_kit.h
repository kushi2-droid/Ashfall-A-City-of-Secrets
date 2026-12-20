#ifndef ASHFALL_ROAD_TILE_KIT_H
#define ASHFALL_ROAD_TILE_KIT_H

#include "ashfall_types.h"
#include "city_world.h"

/*
 * Stage 2 shared reusable affine road tile kit (Mode 1 8bpp BG2, hard limit 256 tiles):
 *   0..63   : Shared road kit across all 9 districts (64 tiles)
 *             - 0      : fallback dark asphalt/water
 *             - 1..10  : major avenue (6t)     [asphalt V/H, dash V/H, kerb L/R/T/B, crossing V/H]
 *             - 11..20 : coastal road (4t)
 *             - 21..30 : secondary street (4t)
 *             - 31..40 : forested road (2t)
 *             - 41..42 : junction center (major, minor)
 *             - 43..46 : inner concave kerb corners (NW, NE, SW, SE)
 *             - 47..50 : outer convex turn corners (NW, NE, SW, SE)
 *             - 51..63 : pavement, crossing ramp, shore, water, runway, doors, plaza, kerb caps
 *   64..99  : District-tinted non-road ground tiles (9 districts * 4 = 36 tiles)
 *             - +0 ground, +1 pavement, +2 forest, +3 building/fence footprint
 *   100..255: FREE (156 tiles remaining = 17 extra tiles per district + 3 global)
 */
#define AF_ROAD_CLASS_COUNT       4u
#define AF_ROAD_CLASS_SUBTILES    10u

#define AF_KIT_FALLBACK           0u
#define AF_KIT_CLASS_BASE         1u   /* class c occupies 1 + c*10 .. 10 + c*10 */
#define AF_KIT_SUB_ASPHALT_V      0u
#define AF_KIT_SUB_ASPHALT_H      1u
#define AF_KIT_SUB_DASH_V         2u
#define AF_KIT_SUB_DASH_H         3u
#define AF_KIT_SUB_KERB_L         4u
#define AF_KIT_SUB_KERB_R         5u
#define AF_KIT_SUB_KERB_T         6u
#define AF_KIT_SUB_KERB_B         7u
#define AF_KIT_SUB_CROSSING_V     8u
#define AF_KIT_SUB_CROSSING_H     9u

#define AF_KIT_JUNC_MAJOR         41u
#define AF_KIT_JUNC_MINOR         42u
#define AF_KIT_CORNER_IN_NW       43u
#define AF_KIT_CORNER_IN_NE       44u
#define AF_KIT_CORNER_IN_SW       45u
#define AF_KIT_CORNER_IN_SE       46u
#define AF_KIT_CORNER_OUT_NW      47u
#define AF_KIT_CORNER_OUT_NE      48u
#define AF_KIT_CORNER_OUT_SW      49u
#define AF_KIT_CORNER_OUT_SE      50u
#define AF_KIT_PAVEMENT_STD       51u
#define AF_KIT_PAVEMENT_CROSS     52u
#define AF_KIT_SHORE_SAND         53u
#define AF_KIT_WATER_DEEP         54u
#define AF_KIT_RUNWAY_TARMAC      55u
#define AF_KIT_RUNWAY_STRIPE      56u
#define AF_KIT_DOOR_ACCESSIBLE    57u
#define AF_KIT_DOOR_MISSION       58u
#define AF_KIT_DOOR_LOCKED        59u
#define AF_KIT_PAD_SCENERY        60u
#define AF_KIT_KERB_CAP_V         61u
#define AF_KIT_KERB_CAP_H         62u
#define AF_KIT_RESERVED_63        63u

#define AF_ROAD_KIT_SHARED_TILES  64u
#define AF_DIST_TILES_PER         4u
#define AF_DIST_TILE_BASE         AF_ROAD_KIT_SHARED_TILES /* 64 */
#define AF_AFFINE_KIT_USED_TILES  (AF_ROAD_KIT_SHARED_TILES + AF_DISTRICT_COUNT * AF_DIST_TILES_PER) /* 100 */
#define AF_AFFINE_KIT_MAX_TILES   256u
#define AF_AFFINE_KIT_FREE_TILES  (AF_AFFINE_KIT_MAX_TILES - AF_AFFINE_KIT_USED_TILES) /* 156 */
#define AF_AFFINE_KIT_FREE_PER_DIST (AF_AFFINE_KIT_FREE_TILES / AF_DISTRICT_COUNT) /* 17 */

/* Non-overlapping 8bpp BG palette allocation (indices 240..255 reserved for Stage 1 debug map) */
#define AF_PAL_ROAD_BASE          32u   /* 32..95  : 4 road classes * 16 colors */
#define AF_PAL_SHARED_FEAT_BASE   96u   /* 96..111 : shore/water/runway/doors/plaza (16 colors) */
#define AF_PAL_DIST_GROUND_BASE   112u  /* 112..183: 9 districts * 8 colors */
#define AF_PAL_DEBUG_MAP_BASE     240u  /* 240..255: Bank 15 hold-SELECT debug map */

/* Build 8x8 8bpp pixel indices for any tile id 0..(AF_AFFINE_KIT_USED_TILES - 1) */
bool af_road_kit_build_tile_8bpp(uint8_t tile_idx, uint8_t out_pix[8][8]);

/* RGB555 color lookup for palette indices 32..183 (0..31 owned by sky & HUD, 240..255 by debug map) */
void af_road_kit_fill_palette_rgb555(uint16_t out_pal[256]);

/* Pick the shared 8bpp affine tile index for a chunk tile aligned to road class & chunk topology */
#ifndef ASHFALL_HOST_BUILD
__attribute__((section(".iwram"), target("arm"), long_call))
#endif
uint8_t af_road_kit_pick_tile(uint8_t base_tile,
                              af_district_t dist,
                              bool is_road_chunk,
                              uint8_t open_mask,
                              uint8_t ns_cls,
                              uint8_t ew_cls,
                              uint8_t ns_lo,
                              uint8_t ns_hi,
                              uint8_t ew_lo,
                              uint8_t ew_hi,
                              int32_t lx,
                              int32_t ly);

#endif /* ASHFALL_ROAD_TILE_KIT_H */
