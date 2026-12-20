#include "city_world.h"
#include "city_world_data_gen.h"
#include <stddef.h>
#include <string.h>

#ifndef ASHFALL_HOST_BUILD
#define AF_CITY_EWRAM_BSS __attribute__((section(".sbss")))
#else
#define AF_CITY_EWRAM_BSS
#endif

/*
 * Compact 32-slot EWRAM chunk cache (32 * 256 B = 8 KB EWRAM, replacing old 28 KB 12x9 full cache)
 * backing the 48x36 (1,728 chunk) ROM-resident s_gen_chunks descriptor table (6,912 B ROM).
 */
#define AF_CITY_CACHE_SLOTS 32u

static AF_CITY_EWRAM_BSS uint8_t s_city_chunk_cache[AF_CITY_CACHE_SLOTS][AF_CITY_CHUNK_TILES * AF_CITY_CHUNK_TILES];
static AF_CITY_EWRAM_BSS int16_t s_city_cache_cx[AF_CITY_CACHE_SLOTS];
static AF_CITY_EWRAM_BSS int16_t s_city_cache_cy[AF_CITY_CACHE_SLOTS];
static AF_CITY_EWRAM_BSS uint8_t s_city_cache_valid[AF_CITY_CACHE_SLOTS];

static const char *const s_district_names[AF_DISTRICT_COUNT] = {
    "DOWNTOWN",
    "OLD ASHFALL",
    "RESIDENTIAL",
    "KRISH ESTATE",
    "INDUSTRIAL",
    "COMM PORT",
    "BEACH",
    "HOSPITAL",
    "AIRPORT"
};

static const char *const s_district_codes[AF_DISTRICT_COUNT] = {
    "DWN", "OLD", "RES", "KRS", "IND", "PRT", "BCH", "HSP", "AIR"
};

static inline uint32_t chunk_cache_slot(int32_t cx, int32_t cy) {
    /* Spread adjacent 4x4 affine ring chunks cleanly across 32 slots */
    return (uint32_t)(((cy & 3) << 3) | (cx & 7));
}

static inline const af_chunk_desc_t *chunk_desc(int32_t cx, int32_t cy) {
    if (cx < 0 || cx >= AF_CITY_CHUNKS_X || cy < 0 || cy >= AF_CITY_CHUNKS_Y) {
        return NULL;
    }
    return &s_gen_chunks[cy][cx];
}

af_district_t af_city_district_at_chunk(int32_t cx, int32_t cy) {
    const af_chunk_desc_t *cd = chunk_desc(cx, cy);
    if (!cd) {
        return AF_DISTRICT_COUNT;
    }
    return (af_district_t)(cd->d_edges & 0x0Fu);
}

af_district_t af_city_district_at_tile(int32_t tx, int32_t ty) {
    if (tx < 0 || tx >= AF_CITY_TILES_W || ty < 0 || ty >= AF_CITY_TILES_H) {
        return AF_DISTRICT_COUNT;
    }
    return af_city_district_at_chunk(tx >> 4, ty >> 4);
}

af_district_t af_city_district_at_px(int32_t world_x, int32_t world_y) {
    if (world_x < 0 || world_y < 0 || world_x >= AF_CITY_WORLD_W || world_y >= AF_CITY_WORLD_H) {
        return AF_DISTRICT_COUNT;
    }
    return af_city_district_at_chunk(world_x >> 7, world_y >> 7);
}

const char *af_district_name(af_district_t district) {
    int32_t d = (int32_t)district;
    if (d < 0 || d >= (int32_t)AF_DISTRICT_COUNT) {
        return "OUT OF BOUNDS";
    }
    return s_district_names[d];
}

const char *af_district_short_code(af_district_t district) {
    int32_t d = (int32_t)district;
    if (d < 0 || d >= (int32_t)AF_DISTRICT_COUNT) {
        return "OOB";
    }
    return s_district_codes[d];
}

uint8_t af_city_district_pal_bank(af_district_t district) {
    int32_t d = (int32_t)district;
    if (d < 0 || d >= (int32_t)AF_DISTRICT_COUNT) {
        return 0;
    }
    return (uint8_t)d;
}

bool af_city_tile_is_solid(uint8_t tile) {
    return (tile == AF_CITY_TILE_WATER) ||
           (tile == AF_CITY_TILE_FOREST) ||
           (tile == AF_CITY_TILE_BUILDING) ||
           (tile == AF_CITY_TILE_FENCE);
}

bool af_city_chunk_is_road(int32_t cx, int32_t cy) {
    const af_chunk_desc_t *cd = chunk_desc(cx, cy);
    return cd && ((cd->road_meta & 0x10u) != 0u);
}

bool af_city_chunk_is_major_road(int32_t cx, int32_t cy) {
    const af_chunk_desc_t *cd = chunk_desc(cx, cy);
    return cd && ((cd->road_meta & 0x20u) != 0u);
}

bool af_city_chunk_is_water(int32_t cx, int32_t cy) {
    const af_chunk_desc_t *cd = chunk_desc(cx, cy);
    if (!cd) {
        return true;
    }
    return ((cd->road_meta & 0x80u) != 0u) || ((cd->flags_road & 0x02u) != 0u);
}

uint8_t af_city_chunk_open_edges(int32_t cx, int32_t cy) {
    const af_chunk_desc_t *cd = chunk_desc(cx, cy);
    return cd ? (uint8_t)(cd->d_edges >> 4) : 0u;
}

uint8_t af_city_chunk_road_class(int32_t cx, int32_t cy, bool is_ew) {
    const af_chunk_desc_t *cd = chunk_desc(cx, cy);
    if (!cd) {
        return 2u;
    }
    return is_ew ? (uint8_t)((cd->road_meta >> 2) & 3u) : (uint8_t)(cd->road_meta & 3u);
}

uint8_t af_city_chunk_landmark_id(int32_t cx, int32_t cy) {
    const af_chunk_desc_t *cd = chunk_desc(cx, cy);
    return cd ? (uint8_t)(cd->lm_id & 0x1Fu) : 31u;
}

static void class_to_span(uint8_t cls, uint8_t *out_lo, uint8_t *out_hi) {
    uint8_t w = s_gen_class_width_tiles[cls & 3u];
    uint8_t lo = (uint8_t)((AF_CITY_CHUNK_TILES - w) / 2u);
    *out_lo = lo;
    *out_hi = (uint8_t)(lo + w - 1u);
}

uint8_t af_city_chunk_road_half_span(int32_t cx, int32_t cy, bool is_ew, uint8_t *out_lo, uint8_t *out_hi) {
    const af_chunk_desc_t *cd = chunk_desc(cx, cy);
    uint8_t lo = 6u, hi = 9u;
    if (cd) {
        uint8_t cls = is_ew ? (uint8_t)((cd->road_meta >> 2) & 3u) : (uint8_t)(cd->road_meta & 3u);
        class_to_span(cls, &lo, &hi);
    }
    if (out_lo) *out_lo = lo;
    if (out_hi) *out_hi = hi;
    return (uint8_t)(hi - lo + 1u);
}

static uint8_t barrier_tile_for_district(af_district_t d) {
    if (d == AF_DISTRICT_KRISH_ESTATE || d == AF_DISTRICT_BEACH || d == AF_DISTRICT_RESIDENTIAL) {
        return AF_CITY_TILE_FOREST;
    }
    return AF_CITY_TILE_FENCE;
}

static uint8_t door_tile_for_tag(af_interior_tag_t tag) {
    switch (tag) {
    case AF_INTERIOR_ACCESSIBLE:
        return AF_CITY_TILE_DOOR_ACCESSIBLE;
    case AF_INTERIOR_MISSION_ONLY:
        return AF_CITY_TILE_DOOR_MISSION;
    case AF_INTERIOR_LOCKED_UNTIL_CHAPTER:
        return AF_CITY_TILE_DOOR_LOCKED;
    case AF_INTERIOR_SCENERY:
    default:
        return AF_CITY_TILE_PAD_SCENERY;
    }
}

static void generate_chunk_tiles(int32_t cx, int32_t cy, const af_chunk_desc_t *cd, uint8_t *dst) {
    af_district_t d = (af_district_t)(cd->d_edges & 0x0Fu);
    uint8_t om = (uint8_t)(cd->d_edges >> 4);
    bool open_n = (om & 1u) != 0u;
    bool open_s = (om & 2u) != 0u;
    bool open_w = (om & 4u) != 0u;
    bool open_e = (om & 8u) != 0u;
    bool is_road_chunk = (cd->road_meta & 0x10u) != 0u;
    bool is_runway     = (cd->road_meta & 0x40u) != 0u;
    bool is_water_e    = (cd->road_meta & 0x80u) != 0u;
    bool is_shore      = (cd->flags_road & 0x01u) != 0u;
    bool is_south_w    = (cd->flags_road & 0x02u) != 0u;
    uint8_t lm_idx     = (uint8_t)(cd->lm_id & 0x1Fu);

    uint8_t ns_lo = 6u, ns_hi = 9u;
    uint8_t ew_lo = 6u, ew_hi = 9u;
    class_to_span((uint8_t)(cd->road_meta & 3u), &ns_lo, &ns_hi);
    class_to_span((uint8_t)((cd->road_meta >> 2) & 3u), &ew_lo, &ew_hi);

    uint8_t base_tile = (d == AF_DISTRICT_DOWNTOWN) ? AF_CITY_TILE_PAVEMENT : AF_CITY_TILE_GROUND;

    /* Full ocean chunk off eastern or southern coastline */
    if (is_water_e || is_south_w) {
        memset(dst, AF_CITY_TILE_WATER, AF_CITY_CHUNK_TILES * AF_CITY_CHUNK_TILES);
        return;
    }

    /* Step 1: Fill base ground + class-width road corridor + sidewalk apron */
    uint8_t sw_lo_x = (uint8_t)(ns_lo > 0u ? ns_lo - 1u : 0u);
    uint8_t sw_hi_x = (uint8_t)(ns_hi < 15u ? ns_hi + 1u : 15u);
    uint8_t sw_lo_y = (uint8_t)(ew_lo > 0u ? ew_lo - 1u : 0u);
    uint8_t sw_hi_y = (uint8_t)(ew_hi < 15u ? ew_hi + 1u : 15u);

    bool straight_ns = is_road_chunk && (open_n || open_s) && !open_w && !open_e;
    bool straight_ew = is_road_chunk && (open_w || open_e) && !open_n && !open_s;

    for (int32_t ly = 0; ly < AF_CITY_CHUNK_TILES; ++ly) {
        bool in_ew = (ly >= (int32_t)ew_lo && ly <= (int32_t)ew_hi);
        for (int32_t lx = 0; lx < AF_CITY_CHUNK_TILES; ++lx) {
            uint8_t t = base_tile;
            if (is_road_chunk) {
                bool in_ns = (lx >= (int32_t)ns_lo && lx <= (int32_t)ns_hi);
                if (straight_ns) {
                    /* Pure continuous N-S road with zero center hub notch */
                    if (in_ns) {
                        t = AF_CITY_TILE_ROAD_V;
                    } else if (lx >= (int32_t)sw_lo_x && lx <= (int32_t)sw_hi_x) {
                        t = AF_CITY_TILE_PAVEMENT;
                    }
                } else if (straight_ew) {
                    /* Pure continuous E-W road with zero center hub notch */
                    if (in_ew) {
                        t = AF_CITY_TILE_ROAD_H;
                    } else if (ly >= (int32_t)sw_lo_y && ly <= (int32_t)sw_hi_y) {
                        t = AF_CITY_TILE_PAVEMENT;
                    }
                } else if (in_ns && in_ew) {
                    t = AF_CITY_TILE_ROAD_INT;
                } else if (in_ns && ((open_n && ly < (int32_t)ew_lo) || (open_s && ly > (int32_t)ew_hi))) {
                    t = AF_CITY_TILE_ROAD_V;
                } else if (in_ew && ((open_w && lx < (int32_t)ns_lo) || (open_e && lx > (int32_t)ns_hi))) {
                    t = AF_CITY_TILE_ROAD_H;
                } else if ((in_ns || (lx >= (int32_t)sw_lo_x && lx <= (int32_t)sw_hi_x)) &&
                           ((open_n && ly < (int32_t)ew_lo) || (open_s && ly > (int32_t)ew_hi))) {
                    t = AF_CITY_TILE_PAVEMENT;
                } else if ((in_ew || (ly >= (int32_t)sw_lo_y && ly <= (int32_t)sw_hi_y)) &&
                           ((open_w && lx < (int32_t)ns_lo) || (open_e && lx > (int32_t)ns_hi))) {
                    t = AF_CITY_TILE_PAVEMENT;
                } else if (lx >= (int32_t)sw_lo_x && lx <= (int32_t)sw_hi_x &&
                           ly >= (int32_t)sw_lo_y && ly <= (int32_t)sw_hi_y) {
                    t = AF_CITY_TILE_PAVEMENT;
                }
            } else if (is_runway && ly >= 4 && ly <= 11) {
                t = AF_CITY_TILE_RUNWAY;
            }
            dst[(ly << 4) | lx] = t;
        }
    }

    /* Step 2: Eastern/southern shoreline margin (never overwrites roads) */
    if (is_shore) {
        for (int32_t ly = 0; ly < AF_CITY_CHUNK_TILES; ++ly) {
            for (int32_t lx = 12; lx < AF_CITY_CHUNK_TILES; ++lx) {
                uint8_t cur = dst[(ly << 4) | lx];
                if (cur != AF_CITY_TILE_ROAD_V && cur != AF_CITY_TILE_ROAD_H && cur != AF_CITY_TILE_ROAD_INT) {
                    dst[(ly << 4) | lx] = (lx >= 14) ? AF_CITY_TILE_WATER : AF_CITY_TILE_SHORE;
                }
            }
        }
    }

    /* Step 3: Landmark pad (2..4, 1..3) + doorway apron at (3,4) leading cleanly to road hub */
    if (lm_idx < AF_CITY_LANDMARK_COUNT) {
        const af_landmark_t *lm = &s_landmarks[lm_idx];
        uint8_t pad_fill = (lm->tag == AF_INTERIOR_SCENERY && lm->id == 1)
                               ? AF_CITY_TILE_PAD_SCENERY
                               : AF_CITY_TILE_BUILDING;
        for (int32_t ly = 1; ly <= 3; ++ly) {
            for (int32_t lx = 2; lx <= 4; ++lx) {
                dst[(ly << 4) | lx] = pad_fill;
            }
        }
        if (lm->tag == AF_INTERIOR_SCENERY && lm->id == 1) {
            dst[(2 << 4) | 3] = AF_CITY_TILE_BUILDING;
        }
        /* Clear sidewalk apron connecting doorway (3,4) to the intersection */
        for (int32_t ly = 4; ly <= (int32_t)ew_lo; ++ly) {
            for (int32_t lx = 2; lx <= (int32_t)ns_lo; ++lx) {
                uint8_t cur = dst[(ly << 4) | lx];
                if (cur != AF_CITY_TILE_ROAD_V && cur != AF_CITY_TILE_ROAD_H && cur != AF_CITY_TILE_ROAD_INT) {
                    dst[(ly << 4) | lx] = AF_CITY_TILE_PAVEMENT;
                }
            }
        }
        dst[((int32_t)lm->entry_ly << 4) | (int32_t)lm->entry_lx] = door_tile_for_tag(lm->tag);
    } else if (!is_shore && !is_runway && d != AF_DISTRICT_BEACH) {
        /* Consistent city-block corner footprints clear of roads up to w=6 (lx/ly 5..10) */
        uint8_t block = (d == AF_DISTRICT_KRISH_ESTATE) ? AF_CITY_TILE_FOREST : AF_CITY_TILE_BUILDING;
        if (!is_road_chunk && (((cx + cy) & 1) == 0)) {
            for (int32_t ly = 4; ly <= 11; ++ly) {
                for (int32_t lx = 4; lx <= 11; ++lx) {
                    dst[(ly << 4) | lx] = block;
                }
            }
        } else {
            for (int32_t ly = 12; ly <= 13; ++ly) {
                for (int32_t lx = 12; lx <= 13; ++lx) {
                    dst[(ly << 4) | lx] = block;
                }
            }
            for (int32_t ly = 1; ly <= 3; ++ly) {
                for (int32_t lx = 1; lx <= 3; ++lx) {
                    dst[(ly << 4) | lx] = block;
                }
            }
        }
    }

    /* Step 4: Enforce district border walls & outer world perimeter (single approach to Krish's Estate!) */
    uint8_t wall = barrier_tile_for_district(d);
    bool border_n = (cy == 0) || (af_city_district_at_chunk(cx, cy - 1) != d);
    bool border_s = (cy == AF_CITY_CHUNKS_Y - 1) || (af_city_district_at_chunk(cx, cy + 1) != d);
    bool border_w = (cx == 0) || (af_city_district_at_chunk(cx - 1, cy) != d);
    bool border_e = (cx == AF_CITY_CHUNKS_X - 1) || (af_city_district_at_chunk(cx + 1, cy) != d);

    if (border_n) {
        uint8_t b = (cy == 0) ? AF_CITY_TILE_FOREST : wall;
        for (int32_t lx = 0; lx < AF_CITY_CHUNK_TILES; ++lx) {
            if (!(open_n && lx >= (int32_t)ns_lo && lx <= (int32_t)ns_hi)) {
                dst[lx] = b;
            }
        }
    }
    if (border_s) {
        uint8_t b = (cy == AF_CITY_CHUNKS_Y - 1 && d == AF_DISTRICT_BEACH) ? AF_CITY_TILE_WATER : wall;
        for (int32_t lx = 0; lx < AF_CITY_CHUNK_TILES; ++lx) {
            if (!(open_s && lx >= (int32_t)ns_lo && lx <= (int32_t)ns_hi)) {
                dst[(15 << 4) | lx] = b;
            }
        }
    }
    if (border_w) {
        uint8_t b = (cx == 0) ? AF_CITY_TILE_FOREST : wall;
        for (int32_t ly = 0; ly < AF_CITY_CHUNK_TILES; ++ly) {
            if (!(open_w && ly >= (int32_t)ew_lo && ly <= (int32_t)ew_hi)) {
                dst[ly << 4] = b;
            }
        }
    }
    if (border_e) {
        uint8_t b = (cx == AF_CITY_CHUNKS_X - 1 &&
                     (d == AF_DISTRICT_BEACH || d == AF_DISTRICT_COMMERCIAL_PORT))
                        ? AF_CITY_TILE_WATER
                        : wall;
        for (int32_t ly = 0; ly < AF_CITY_CHUNK_TILES; ++ly) {
            if (!(open_e && ly >= (int32_t)ew_lo && ly <= (int32_t)ew_hi)) {
                dst[(ly << 4) | 15] = b;
            }
        }
    }
}

bool af_city_unpack_chunk(int32_t cx, int32_t cy, uint8_t out_tiles[AF_CITY_CHUNK_TILES * AF_CITY_CHUNK_TILES]) {
    if (!out_tiles) {
        return false;
    }
    const af_chunk_desc_t *cd = chunk_desc(cx, cy);
    if (!cd) {
        memset(out_tiles, AF_CITY_TILE_WATER, AF_CITY_CHUNK_TILES * AF_CITY_CHUNK_TILES);
        return false;
    }
    uint32_t slot = chunk_cache_slot(cx, cy);
    if (s_city_cache_valid[slot] && s_city_cache_cx[slot] == (int16_t)cx && s_city_cache_cy[slot] == (int16_t)cy) {
        memcpy(out_tiles, s_city_chunk_cache[slot], AF_CITY_CHUNK_TILES * AF_CITY_CHUNK_TILES);
        return true;
    }
    generate_chunk_tiles(cx, cy, cd, s_city_chunk_cache[slot]);
    s_city_cache_cx[slot]    = (int16_t)cx;
    s_city_cache_cy[slot]    = (int16_t)cy;
    s_city_cache_valid[slot] = 1u;
    memcpy(out_tiles, s_city_chunk_cache[slot], AF_CITY_CHUNK_TILES * AF_CITY_CHUNK_TILES);
    return true;
}

void af_city_prewarm_cache(void) {
    /* Reset 32-slot EWRAM cache and prewarm the 4x4 window around Downtown spawn */
    memset(s_city_cache_valid, 0, sizeof(s_city_cache_valid));
    uint8_t tmp[AF_CITY_CHUNK_TILES * AF_CITY_CHUNK_TILES];
    int32_t scx = AF_CITY_SPAWN_PX >> 7;
    int32_t scy = AF_CITY_SPAWN_PY >> 7;
    for (int32_t dy = -2; dy <= 1; ++dy) {
        for (int32_t dx = -2; dx <= 1; ++dx) {
            af_city_unpack_chunk(scx + dx, scy + dy, tmp);
        }
    }
}

const uint8_t *af_city_cached_chunk(int32_t cx, int32_t cy) {
    const af_chunk_desc_t *cd = chunk_desc(cx, cy);
    if (!cd) {
        return NULL;
    }
    uint32_t slot = chunk_cache_slot(cx, cy);
    if (!s_city_cache_valid[slot] || s_city_cache_cx[slot] != (int16_t)cx || s_city_cache_cy[slot] != (int16_t)cy) {
        generate_chunk_tiles(cx, cy, cd, s_city_chunk_cache[slot]);
        s_city_cache_cx[slot]    = (int16_t)cx;
        s_city_cache_cy[slot]    = (int16_t)cy;
        s_city_cache_valid[slot] = 1u;
    }
    return s_city_chunk_cache[slot];
}

uint8_t af_city_tile_at(int32_t tx, int32_t ty) {
    if (tx < 0 || ty < 0 || tx >= AF_CITY_TILES_W || ty >= AF_CITY_TILES_H) {
        return AF_CITY_TILE_WATER;
    }
    const uint8_t *cp = af_city_cached_chunk(tx >> 4, ty >> 4);
    if (!cp) {
        return AF_CITY_TILE_WATER;
    }
    return cp[((ty & 15) << 4) | (tx & 15)];
}

static void ring_ensure_chunk_window(af_chunk_ring_t *ring, int32_t tx0, int32_t ty0) {
    int32_t base_cx = tx0 >> 4;
    int32_t base_cy = ty0 >> 4;

    ring->cache_base_cx = base_cx;
    ring->cache_base_cy = base_cy;

    for (int32_t dy = 0; dy < AF_RING_CACHE_CHUNKS_Y; ++dy) {
        for (int32_t dx = 0; dx < AF_RING_CACHE_CHUNKS_X; ++dx) {
            int32_t cx = base_cx + dx;
            int32_t cy = base_cy + dy;
            int32_t sy = (cy >= 0 && cy < 64) ? (int32_t)s_gen_mod3[cy] : (((cy % 3) + 3) % 3);
            int32_t sx = (cx >= 0 && cx < 64) ? (int32_t)s_gen_mod3[cx] : (((cx % 3) + 3) % 3);

            if (!ring->slot_valid[sy][sx] ||
                ring->slot_cx[sy][sx] != (int16_t)cx ||
                ring->slot_cy[sy][sx] != (int16_t)cy) {
                af_city_unpack_chunk(cx, cy, ring->chunks[sy][sx]);
                ring->slot_cx[sy][sx]    = (int16_t)cx;
                ring->slot_cy[sy][sx]    = (int16_t)cy;
                ring->slot_valid[sy][sx] = true;
                ring->chunks_loaded_count++;
            }
        }
    }
}

uint8_t af_chunk_ring_tile_at(const af_chunk_ring_t *ring, int32_t tx, int32_t ty) {
    if (tx < 0 || ty < 0 || tx >= AF_CITY_TILES_W || ty >= AF_CITY_TILES_H) {
        return AF_CITY_TILE_WATER;
    }
    if (ring && ring->initialized) {
        int32_t cx = tx >> 4;
        int32_t cy = ty >> 4;
        int32_t sy = (int32_t)s_gen_mod3[cy];
        int32_t sx = (int32_t)s_gen_mod3[cx];
        if (ring->slot_valid[sy][sx] &&
            ring->slot_cx[sy][sx] == (int16_t)cx &&
            ring->slot_cy[sy][sx] == (int16_t)cy) {
            return ring->chunks[sy][sx][((ty & 15) << 4) | (tx & 15)];
        }
    }
    return af_city_tile_at(tx, ty);
}

bool af_chunk_ring_is_solid_cb(const void *ctx, int32_t tx, int32_t ty) {
    const af_chunk_ring_t *ring = (const af_chunk_ring_t *)ctx;
    if (tx < 0 || ty < 0 || tx >= AF_CITY_TILES_W || ty >= AF_CITY_TILES_H) {
        return true;
    }
    return af_city_tile_is_solid(af_chunk_ring_tile_at(ring, tx, ty));
}

bool af_chunk_ring_init(af_chunk_ring_t *ring) {
    if (!ring) {
        return false;
    }
    for (int32_t sy = 0; sy < AF_RING_CACHE_CHUNKS_Y; ++sy) {
        for (int32_t sx = 0; sx < AF_RING_CACHE_CHUNKS_X; ++sx) {
            ring->slot_cx[sy][sx]    = -1;
            ring->slot_cy[sy][sx]    = -1;
            ring->slot_valid[sy][sx] = false;
        }
    }
    ring->cache_base_cx       = 0;
    ring->cache_base_cy       = 0;
    ring->synced_tx0          = 0;
    ring->synced_ty0          = 0;
    ring->player_cx           = -1;
    ring->player_cy           = -1;
    ring->initialized         = false;
    ring->chunks_loaded_count = 0;
    ring->chunk_crossings     = 0;
    return true;
}

bool af_chunk_ring_ensure_around(af_chunk_ring_t *ring, int32_t world_x, int32_t world_y) {
    if (!ring) {
        return false;
    }
    int32_t tx0 = (world_x / AF_TILE_SIZE) - AF_CITY_CHUNK_TILES;
    int32_t ty0 = (world_y / AF_TILE_SIZE) - AF_CITY_CHUNK_TILES;
    if (tx0 < 0) tx0 = 0;
    if (ty0 < 0) ty0 = 0;
    ring_ensure_chunk_window(ring, tx0, ty0);
    ring->initialized = true;
    return true;
}

static uint16_t compose_map_entry(const af_chunk_ring_t *ring, int32_t tx, int32_t ty) {
    uint8_t tile_id = af_chunk_ring_tile_at(ring, tx, ty);
    af_district_t d = af_city_district_at_tile(tx, ty);
    uint8_t pal_bank = (d == AF_DISTRICT_COUNT) ? 6 : af_city_district_pal_bank(d);
    return (uint16_t)(((uint16_t)(pal_bank & 0x0F) << 12) | (tile_id & 0x03FF));
}

bool af_chunk_ring_sync(af_chunk_ring_t *ring,
                        int32_t cam_x,
                        int32_t cam_y,
                        int32_t player_x,
                        int32_t player_y,
                        af_ring_tile_write_t *out_writes,
                        uint16_t max_writes,
                        uint16_t *out_count) {
    if (!ring || !out_writes || !out_count || max_writes < AF_RING_WIN_W * AF_RING_WIN_H) {
        return false;
    }

    int32_t max_cam_x = AF_CITY_WORLD_W - AF_SCREEN_W;
    int32_t max_cam_y = AF_CITY_WORLD_H - AF_SCREEN_H;
    if (cam_x < 0) cam_x = 0;
    if (cam_x > max_cam_x) cam_x = max_cam_x;
    if (cam_y < 0) cam_y = 0;
    if (cam_y > max_cam_y) cam_y = max_cam_y;

    int32_t tx0 = cam_x / AF_TILE_SIZE;
    int32_t ty0 = cam_y / AF_TILE_SIZE;

    int32_t cur_pcx = player_x / AF_CITY_CHUNK_PX;
    int32_t cur_pcy = player_y / AF_CITY_CHUNK_PX;
    if (cur_pcx < 0) cur_pcx = 0;
    if (cur_pcx >= AF_CITY_CHUNKS_X) cur_pcx = AF_CITY_CHUNKS_X - 1;
    if (cur_pcy < 0) cur_pcy = 0;
    if (cur_pcy >= AF_CITY_CHUNKS_Y) cur_pcy = AF_CITY_CHUNKS_Y - 1;

    if (ring->initialized && (cur_pcx != ring->player_cx || cur_pcy != ring->player_cy)) {
        ring->chunk_crossings++;
    }
    ring->player_cx = cur_pcx;
    ring->player_cy = cur_pcy;

    ring_ensure_chunk_window(ring, tx0, ty0);

    bool full_sync = !ring->initialized;
    int32_t dx_tiles = tx0 - ring->synced_tx0;
    int32_t dy_tiles = ty0 - ring->synced_ty0;
    if (dx_tiles <= -AF_RING_WIN_W || dx_tiles >= AF_RING_WIN_W ||
        dy_tiles <= -AF_RING_WIN_H || dy_tiles >= AF_RING_WIN_H) {
        full_sync = true;
    }

    uint16_t count = 0;
    ring->initialized = true;

    for (int32_t wy = 0; wy < AF_RING_WIN_H; ++wy) {
        int32_t ty = ty0 + wy;
        bool row_new = full_sync ||
                       (ty < ring->synced_ty0) ||
                       (ty >= ring->synced_ty0 + AF_RING_WIN_H);
        for (int32_t wx = 0; wx < AF_RING_WIN_W; ++wx) {
            int32_t tx = tx0 + wx;
            bool col_new = (tx < ring->synced_tx0) ||
                           (tx >= ring->synced_tx0 + AF_RING_WIN_W);
            if (row_new || col_new) {
                if (count >= max_writes) {
                    return false;
                }
                out_writes[count].ring_tx   = (uint8_t)(tx & (AF_VRAM_RING_TILES - 1));
                out_writes[count].ring_ty   = (uint8_t)(ty & (AF_VRAM_RING_TILES - 1));
                out_writes[count].map_entry = compose_map_entry(ring, tx, ty);
                count++;
            }
        }
    }

    ring->synced_tx0 = tx0;
    ring->synced_ty0 = ty0;
    *out_count       = count;
    return true;
}

uint16_t af_city_road_count(void) {
    return AF_CITY_ROAD_COUNT;
}

const af_road_def_t *af_city_road_get(uint16_t idx) {
    if (idx >= AF_CITY_ROAD_COUNT) {
        return NULL;
    }
    return &s_roads[idx];
}

const af_road_def_t *af_city_road_at_chunk(int32_t cx, int32_t cy) {
    const af_chunk_desc_t *cd = chunk_desc(cx, cy);
    if (!cd) {
        return NULL;
    }
    uint8_t rid = (uint8_t)(cd->flags_road >> 4);
    if (rid < AF_CITY_ROAD_COUNT) {
        return &s_roads[rid];
    }
    return NULL;
}

uint16_t af_city_landmark_count(void) {
    return AF_CITY_LANDMARK_COUNT;
}

const af_landmark_t *af_city_landmark_get(uint16_t idx) {
    if (idx >= AF_CITY_LANDMARK_COUNT) {
        return NULL;
    }
    return &s_landmarks[idx];
}

const af_landmark_t *af_city_nearest_landmark(int32_t world_x, int32_t world_y, int32_t max_dist_px) {
    if (max_dist_px <= 0) {
        return NULL;
    }
    int32_t best_d2 = max_dist_px * max_dist_px;
    const af_landmark_t *best = NULL;

    for (uint16_t i = 0; i < AF_CITY_LANDMARK_COUNT; ++i) {
        int32_t dx = world_x - s_landmarks[i].world_x;
        int32_t dy = world_y - s_landmarks[i].world_y;
        int32_t d2 = dx * dx + dy * dy;
        if (d2 <= best_d2) {
            best_d2 = d2;
            best = &s_landmarks[i];
        }
    }
    return best;
}

const char *af_interior_tag_name(af_interior_tag_t tag) {
    switch (tag) {
    case AF_INTERIOR_ACCESSIBLE:
        return "ACCESSIBLE";
    case AF_INTERIOR_MISSION_ONLY:
        return "MISSION_ONLY";
    case AF_INTERIOR_LOCKED_UNTIL_CHAPTER:
        return "LOCKED_UNTIL_CHAPTER";
    case AF_INTERIOR_SCENERY:
    default:
        return "SCENERY";
    }
}

const char *af_interior_tag_short(af_interior_tag_t tag) {
    switch (tag) {
    case AF_INTERIOR_ACCESSIBLE:
        return "[ACCESS]";
    case AF_INTERIOR_MISSION_ONLY:
        return "[MISSN]";
    case AF_INTERIOR_LOCKED_UNTIL_CHAPTER:
        return "[LOCKED]";
    case AF_INTERIOR_SCENERY:
    default:
        return "[SCENERY]";
    }
}
