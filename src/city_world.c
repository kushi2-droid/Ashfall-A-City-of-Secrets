#include "city_world.h"
#include <stddef.h>

/*
 * Canonical 9-district map grid matching assets/maps/official_ashfall_city_map.jpg:
 *   - Krish's Estate (NW inland forest): cx 0..3 cy 0..2 + (4,2)
 *   - Industrial District (N):           cx 4..7 cy 0..1 + (6..7,2)
 *   - Commercial Port (NE coast):        cx 8..11 cy 0..2 + (9,3)
 *   - Residential District (W):          cx 0..2 cy 3..4 + (0..3,5)
 *   - Old Ashfall (W-central):           cx 3..4 cy 3..4 + (4,5)
 *   - Downtown (Central):                (5,2) + cx 5..8 cy 3..5 + (5..6,6)
 *   - Beach (E/SE coast):                (10..11,3) + (9..11,4..5) + (8..11,6) + (9..11,7) + (8..11,8)
 *   - Airport (SW):                      cx 0..4 cy 6..8
 *   - Hospital (S):                      (7,6) + (5..8,7) + (5..7,8)
 */
#define KRS AF_DISTRICT_KRISH_ESTATE
#define IND AF_DISTRICT_INDUSTRIAL
#define PRT AF_DISTRICT_COMMERCIAL_PORT
#define RES AF_DISTRICT_RESIDENTIAL
#define OLD AF_DISTRICT_OLD_ASHFALL
#define DWN AF_DISTRICT_DOWNTOWN
#define BCH AF_DISTRICT_BEACH
#define AIR AF_DISTRICT_AIRPORT
#define HSP AF_DISTRICT_HOSPITAL

static const uint8_t s_district_grid[AF_CITY_CHUNKS_Y][AF_CITY_CHUNKS_X] = {
    { KRS, KRS, KRS, KRS, IND, IND, IND, IND, PRT, PRT, PRT, PRT },
    { KRS, KRS, KRS, KRS, IND, IND, IND, IND, PRT, PRT, PRT, PRT },
    { KRS, KRS, KRS, KRS, KRS, DWN, IND, IND, PRT, PRT, PRT, PRT },
    { RES, RES, RES, OLD, OLD, DWN, DWN, DWN, DWN, PRT, BCH, BCH },
    { RES, RES, RES, OLD, OLD, DWN, DWN, DWN, DWN, BCH, BCH, BCH },
    { RES, RES, RES, RES, OLD, DWN, DWN, DWN, DWN, BCH, BCH, BCH },
    { AIR, AIR, AIR, AIR, AIR, DWN, DWN, HSP, BCH, BCH, BCH, BCH },
    { AIR, AIR, AIR, AIR, AIR, HSP, HSP, HSP, HSP, BCH, BCH, BCH },
    { AIR, AIR, AIR, AIR, AIR, HSP, HSP, HSP, BCH, BCH, BCH, BCH }
};

#undef KRS
#undef IND
#undef PRT
#undef RES
#undef OLD
#undef DWN
#undef BCH
#undef AIR
#undef HSP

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

/* Canonical road matrix RD-01 to RD-09 */
static const af_road_def_t s_roads[AF_CITY_ROAD_COUNT] = {
    { "RD-01", AF_DISTRICT_COMMERCIAL_PORT, AF_DISTRICT_DOWNTOWN,     "Major Avenue",       8, 2, 8, 3 },
    { "RD-02", AF_DISTRICT_INDUSTRIAL,      AF_DISTRICT_DOWNTOWN,     "Major Avenue",       6, 2, 6, 3 },
    { "RD-03", AF_DISTRICT_DOWNTOWN,        AF_DISTRICT_BEACH,        "Major Avenue",       8, 4, 9, 4 },
    { "RD-04", AF_DISTRICT_BEACH,           AF_DISTRICT_COMMERCIAL_PORT, "Coastal Road",      9, 4, 9, 3 },
    { "RD-05", AF_DISTRICT_AIRPORT,         AF_DISTRICT_HOSPITAL,     "Major Avenue",       4, 7, 5, 7 },
    { "RD-06", AF_DISTRICT_RESIDENTIAL,     AF_DISTRICT_OLD_ASHFALL,  "Secondary Street",   2, 4, 3, 4 },
    { "RD-07", AF_DISTRICT_OLD_ASHFALL,     AF_DISTRICT_DOWNTOWN,     "Major Avenue",       4, 4, 5, 4 },
    { "RD-08", AF_DISTRICT_DOWNTOWN,        AF_DISTRICT_KRISH_ESTATE, "Forested Main Road", 5, 2, 4, 2 },
    { "RD-09", AF_DISTRICT_DOWNTOWN,        AF_DISTRICT_HOSPITAL,     "Major Avenue",       6, 6, 6, 7 }
};

#define MK_LM(id_v, nm, sh, dist, tg, ch, cx_v, cy_v) \
    { (id_v), (nm), (sh), (dist), (tg), (ch), (cx_v), (cy_v), 3, 4, \
      ((int32_t)(cx_v) * AF_CITY_CHUNK_PX + 3 * AF_TILE_SIZE + 4), \
      ((int32_t)(cy_v) * AF_CITY_CHUNK_PX + 4 * AF_TILE_SIZE + 4) }

static const af_landmark_t s_landmarks[AF_CITY_LANDMARK_COUNT] = {
    MK_LM(0,  "Modern Cafe",           "CAFE",       AF_DISTRICT_DOWNTOWN,        AF_INTERIOR_ACCESSIBLE,           1,  7, 3),
    MK_LM(1,  "Central Plaza",         "PLAZA",      AF_DISTRICT_DOWNTOWN,        AF_INTERIOR_SCENERY,              1,  6, 4),
    MK_LM(2,  "Civic Hall",            "CIVIC HALL", AF_DISTRICT_DOWNTOWN,        AF_INTERIOR_MISSION_ONLY,         5,  6, 3),
    MK_LM(3,  "Police Precinct",       "PRECINCT",   AF_DISTRICT_DOWNTOWN,        AF_INTERIOR_MISSION_ONLY,         10, 5, 4),
    MK_LM(4,  "Courthouse Archive",    "ARCHIVE",    AF_DISTRICT_DOWNTOWN,        AF_INTERIOR_LOCKED_UNTIL_CHAPTER, 10, 7, 5),
    MK_LM(5,  "Sio's Manor",           "SIO MANOR",  AF_DISTRICT_RESIDENTIAL,     AF_INTERIOR_MISSION_ONLY,         2,  1, 3),
    MK_LM(6,  "Arjun's Home",          "ARJUN HOME", AF_DISTRICT_RESIDENTIAL,     AF_INTERIOR_ACCESSIBLE,           14, 1, 4),
    MK_LM(7,  "Meera's Flat",          "MEERA FLAT", AF_DISTRICT_RESIDENTIAL,     AF_INTERIOR_MISSION_ONLY,         9,  2, 5),
    MK_LM(8,  "Suburban Homes",        "SUBURBS",    AF_DISTRICT_RESIDENTIAL,     AF_INTERIOR_SCENERY,              1,  0, 4),
    MK_LM(9,  "Industrial Union Yard", "UNION YARD", AF_DISTRICT_INDUSTRIAL,      AF_INTERIOR_MISSION_ONLY,         4,  5, 1),
    MK_LM(10, "Bill's Apartment",      "BILL FLAT",  AF_DISTRICT_OLD_ASHFALL,     AF_INTERIOR_MISSION_ONLY,         6,  3, 3),
    MK_LM(11, "Coastal Orphanage",     "ORPHANAGE",  AF_DISTRICT_OLD_ASHFALL,     AF_INTERIOR_MISSION_ONLY,         8,  4, 5),
    MK_LM(12, "Port Chase Corridor",   "PORT CHASE", AF_DISTRICT_COMMERCIAL_PORT, AF_INTERIOR_MISSION_ONLY,         7,  9, 1),
    MK_LM(13, "Port Holding Facility", "PORT HOLD",  AF_DISTRICT_COMMERCIAL_PORT, AF_INTERIOR_LOCKED_UNTIL_CHAPTER, 18, 10, 2),
    MK_LM(14, "Coastal Promenade",     "PROMENADE",  AF_DISTRICT_BEACH,           AF_INTERIOR_SCENERY,              11, 9, 4),
    MK_LM(15, "Beach Crash Site",      "CRASH SITE", AF_DISTRICT_BEACH,           AF_INTERIOR_SCENERY,              3,  10, 5),
    MK_LM(16, "Hospital Lobby",        "HOSP LOBBY", AF_DISTRICT_HOSPITAL,        AF_INTERIOR_ACCESSIBLE,           9,  6, 7),
    MK_LM(17, "Hospital ER & Wing",    "HOSP WING",  AF_DISTRICT_HOSPITAL,        AF_INTERIOR_MISSION_ONLY,         15, 7, 7),
    MK_LM(18, "Airport Hangars",       "AIR HANGAR", AF_DISTRICT_AIRPORT,         AF_INTERIOR_MISSION_ONLY,         18, 3, 6),
    MK_LM(19, "Krish's Mansion",       "KRISH MANS", AF_DISTRICT_KRISH_ESTATE,    AF_INTERIOR_MISSION_ONLY,         20, 2, 1)
};

#undef MK_LM

af_district_t af_city_district_at_chunk(int32_t cx, int32_t cy) {
    if (cx < 0 || cx >= AF_CITY_CHUNKS_X || cy < 0 || cy >= AF_CITY_CHUNKS_Y) {
        return AF_DISTRICT_COUNT;
    }
    return (af_district_t)s_district_grid[cy][cx];
}

af_district_t af_city_district_at_tile(int32_t tx, int32_t ty) {
    if (tx < 0 || tx >= AF_CITY_TILES_W || ty < 0 || ty >= AF_CITY_TILES_H) {
        return AF_DISTRICT_COUNT;
    }
    return af_city_district_at_chunk(tx / AF_CITY_CHUNK_TILES, ty / AF_CITY_CHUNK_TILES);
}

af_district_t af_city_district_at_px(int32_t world_x, int32_t world_y) {
    if (world_x < 0 || world_y < 0 || world_x >= AF_CITY_WORLD_W || world_y >= AF_CITY_WORLD_H) {
        return AF_DISTRICT_COUNT;
    }
    return af_city_district_at_chunk(world_x / AF_CITY_CHUNK_PX, world_y / AF_CITY_CHUNK_PX);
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

static bool road_connects_chunks(int32_t cx1, int32_t cy1, int32_t cx2, int32_t cy2) {
    for (uint16_t i = 0; i < AF_CITY_ROAD_COUNT; ++i) {
        const af_road_def_t *r = &s_roads[i];
        if (((int32_t)r->from_cx == cx1 && (int32_t)r->from_cy == cy1 &&
             (int32_t)r->to_cx   == cx2 && (int32_t)r->to_cy   == cy2) ||
            ((int32_t)r->from_cx == cx2 && (int32_t)r->from_cy == cy2 &&
             (int32_t)r->to_cx   == cx1 && (int32_t)r->to_cy   == cy1)) {
            return true;
        }
    }
    return false;
}

static bool chunk_edge_is_open(int32_t cx, int32_t cy, int32_t dx, int32_t dy) {
    int32_t nx = cx + dx;
    int32_t ny = cy + dy;
    af_district_t d1 = af_city_district_at_chunk(cx, cy);
    af_district_t d2 = af_city_district_at_chunk(nx, ny);
    if (d1 == AF_DISTRICT_COUNT || d2 == AF_DISTRICT_COUNT) {
        return false;
    }
    if (d1 == d2) {
        /* Same-district eastern ocean chunk cx=11 stays blocked at cx=11 -> OOB only */
        return true;
    }
    return road_connects_chunks(cx, cy, nx, ny);
}

static uint8_t barrier_tile_for_district(af_district_t d) {
    if (d == AF_DISTRICT_KRISH_ESTATE || d == AF_DISTRICT_BEACH || d == AF_DISTRICT_RESIDENTIAL) {
        return AF_CITY_TILE_FOREST;
    }
    return AF_CITY_TILE_FENCE;
}

static const af_landmark_t *landmark_in_chunk(int32_t cx, int32_t cy) {
    for (uint16_t i = 0; i < AF_CITY_LANDMARK_COUNT; ++i) {
        if ((int32_t)s_landmarks[i].cx == cx && (int32_t)s_landmarks[i].cy == cy) {
            return &s_landmarks[i];
        }
    }
    return NULL;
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

bool af_city_unpack_chunk(int32_t cx, int32_t cy, uint8_t out_tiles[AF_CITY_CHUNK_TILES * AF_CITY_CHUNK_TILES]) {
    if (!out_tiles) {
        return false;
    }

    af_district_t d = af_city_district_at_chunk(cx, cy);
    if (d == AF_DISTRICT_COUNT) {
        for (int32_t i = 0; i < AF_CITY_CHUNK_TILES * AF_CITY_CHUNK_TILES; ++i) {
            out_tiles[i] = AF_CITY_TILE_WATER;
        }
        return false;
    }

    bool open_n = chunk_edge_is_open(cx, cy, 0, -1);
    bool open_s = chunk_edge_is_open(cx, cy, 0, +1);
    bool open_w = chunk_edge_is_open(cx, cy, -1, 0);
    bool open_e = chunk_edge_is_open(cx, cy, +1, 0);

    bool cross_n = open_n && (af_city_district_at_chunk(cx, cy - 1) != d);
    bool cross_s = open_s && (af_city_district_at_chunk(cx, cy + 1) != d);
    bool cross_w = open_w && (af_city_district_at_chunk(cx - 1, cy) != d);
    bool cross_e = open_e && (af_city_district_at_chunk(cx + 1, cy) != d);

    uint8_t base_tile = AF_CITY_TILE_GROUND;
    if (d == AF_DISTRICT_DOWNTOWN) {
        base_tile = AF_CITY_TILE_PAVEMENT;
    }

    /* Step 1: Fill district base ground and central 4x4 road intersection hub */
    for (int32_t ly = 0; ly < AF_CITY_CHUNK_TILES; ++ly) {
        for (int32_t lx = 0; lx < AF_CITY_CHUNK_TILES; ++lx) {
            uint8_t t = base_tile;

            bool in_ns = (lx >= 6 && lx <= 9);
            bool in_ew = (ly >= 6 && ly <= 9);

            if (in_ns && in_ew) {
                t = AF_CITY_TILE_ROAD_INT;
            } else if (in_ns && ((open_n && ly < 6) || (open_s && ly > 9))) {
                t = AF_CITY_TILE_ROAD_V;
            } else if (in_ew && ((open_w && lx < 6) || (open_e && lx > 9))) {
                t = AF_CITY_TILE_ROAD_H;
            }

            /* Sidewalk collar surrounding the central road plaza */
            if (t == base_tile && (lx >= 4 && lx <= 11 && ly >= 4 && ly <= 11)) {
                t = AF_CITY_TILE_PAVEMENT;
            }

            out_tiles[ly * AF_CITY_CHUNK_TILES + lx] = t;
        }
    }

    /* Step 2: Eastern coastline & port ocean shoreline (no cross-city waterway) */
    if (cx == AF_CITY_CHUNKS_X - 1 && (d == AF_DISTRICT_BEACH || d == AF_DISTRICT_COMMERCIAL_PORT)) {
        for (int32_t ly = 0; ly < AF_CITY_CHUNK_TILES; ++ly) {
            for (int32_t lx = 10; lx < AF_CITY_CHUNK_TILES; ++lx) {
                out_tiles[ly * AF_CITY_CHUNK_TILES + lx] = AF_CITY_TILE_WATER;
            }
            for (int32_t lx = 8; lx < 10; ++lx) {
                uint8_t cur = out_tiles[ly * AF_CITY_CHUNK_TILES + lx];
                if (cur != AF_CITY_TILE_ROAD_V && cur != AF_CITY_TILE_ROAD_INT) {
                    out_tiles[ly * AF_CITY_CHUNK_TILES + lx] = AF_CITY_TILE_SHORE;
                }
            }
        }
    }
    if ((d == AF_DISTRICT_BEACH) && (cy == AF_CITY_CHUNKS_Y - 1) && (cx >= 9)) {
        for (int32_t ly = 12; ly < AF_CITY_CHUNK_TILES; ++ly) {
            for (int32_t lx = 0; lx < AF_CITY_CHUNK_TILES; ++lx) {
                out_tiles[ly * AF_CITY_CHUNK_TILES + lx] =
                    (ly >= 14) ? AF_CITY_TILE_WATER : AF_CITY_TILE_SHORE;
            }
        }
    }

    /* Step 3: District scenery flavor blocks cleanly outside lx=6..9 / ly=6..9 / NW landmark zone */
    if (d == AF_DISTRICT_AIRPORT && cy == 7 && cx >= 1 && cx <= 3) {
        for (int32_t ly = 11; ly <= 13; ++ly) {
            for (int32_t lx = 0; lx < AF_CITY_CHUNK_TILES; ++lx) {
                if (lx < 6 || lx > 9) {
                    out_tiles[ly * AF_CITY_CHUNK_TILES + lx] = AF_CITY_TILE_RUNWAY;
                }
            }
        }
    } else if (((cx + cy) & 1) == 0 && !(cx == AF_CITY_CHUNKS_X - 1)) {
        uint8_t block = (d == AF_DISTRICT_KRISH_ESTATE) ? AF_CITY_TILE_FOREST : AF_CITY_TILE_BUILDING;
        if (d != AF_DISTRICT_BEACH && d != AF_DISTRICT_AIRPORT) {
            for (int32_t ly = 12; ly <= 13; ++ly) {
                for (int32_t lx = 12; lx <= 13; ++lx) {
                    out_tiles[ly * AF_CITY_CHUNK_TILES + lx] = block;
                }
            }
        }
    }

    /* Step 4: Canonical landmark footprint (2..4, 1..3) and doorway pad at (3, 4) */
    const af_landmark_t *lm = landmark_in_chunk(cx, cy);
    if (lm) {
        if (lm->tag == AF_INTERIOR_SCENERY && lm->id == 1) {
            /* Downtown Central Plaza open monument fountain */
            for (int32_t ly = 1; ly <= 3; ++ly) {
                for (int32_t lx = 2; lx <= 4; ++lx) {
                    out_tiles[ly * AF_CITY_CHUNK_TILES + lx] = AF_CITY_TILE_PAD_SCENERY;
                }
            }
            out_tiles[2 * AF_CITY_CHUNK_TILES + 3] = AF_CITY_TILE_BUILDING;
        } else {
            for (int32_t ly = 1; ly <= 3; ++ly) {
                for (int32_t lx = 2; lx <= 4; ++lx) {
                    out_tiles[ly * AF_CITY_CHUNK_TILES + lx] = AF_CITY_TILE_BUILDING;
                }
            }
        }
        /* Clear sidewalk apron leading from doorway (3,4) to central road hub */
        for (int32_t lx = 2; lx <= 5; ++lx) {
            out_tiles[4 * AF_CITY_CHUNK_TILES + lx] = AF_CITY_TILE_PAVEMENT;
            out_tiles[5 * AF_CITY_CHUNK_TILES + lx] = AF_CITY_TILE_PAVEMENT;
        }
        out_tiles[lm->entry_ly * AF_CITY_CHUNK_TILES + lm->entry_lx] = door_tile_for_tag(lm->tag);
    }

    /* Step 5: Enforce crisp district perimeter walls & canonical RD-01..RD-09 crossings */
    uint8_t wall_n = barrier_tile_for_district(d);
    uint8_t wall_s = wall_n;
    uint8_t wall_w = wall_n;
    uint8_t wall_e = wall_n;

    /* Outer map perimeter fences/woods */
    if (!open_n) {
        uint8_t b = (cy == 0) ? AF_CITY_TILE_FOREST : wall_n;
        for (int32_t lx = 0; lx < AF_CITY_CHUNK_TILES; ++lx) {
            out_tiles[0 * AF_CITY_CHUNK_TILES + lx] = b;
        }
    } else if (cross_n) {
        for (int32_t lx = 0; lx < AF_CITY_CHUNK_TILES; ++lx) {
            if (lx < 6 || lx > 9) {
                out_tiles[0 * AF_CITY_CHUNK_TILES + lx] = wall_n;
            }
        }
    }

    if (!open_s) {
        uint8_t b = (cy == AF_CITY_CHUNKS_Y - 1 && d == AF_DISTRICT_BEACH) ? AF_CITY_TILE_WATER : wall_s;
        for (int32_t lx = 0; lx < AF_CITY_CHUNK_TILES; ++lx) {
            out_tiles[(AF_CITY_CHUNK_TILES - 1) * AF_CITY_CHUNK_TILES + lx] = b;
        }
    } else if (cross_s) {
        for (int32_t lx = 0; lx < AF_CITY_CHUNK_TILES; ++lx) {
            if (lx < 6 || lx > 9) {
                out_tiles[(AF_CITY_CHUNK_TILES - 1) * AF_CITY_CHUNK_TILES + lx] = wall_s;
            }
        }
    }

    if (!open_w) {
        uint8_t b = (cx == 0 && d == AF_DISTRICT_KRISH_ESTATE) ? AF_CITY_TILE_FOREST : wall_w;
        for (int32_t ly = 0; ly < AF_CITY_CHUNK_TILES; ++ly) {
            out_tiles[ly * AF_CITY_CHUNK_TILES + 0] = b;
        }
    } else if (cross_w) {
        for (int32_t ly = 0; ly < AF_CITY_CHUNK_TILES; ++ly) {
            if (ly < 6 || ly > 9) {
                out_tiles[ly * AF_CITY_CHUNK_TILES + 0] = wall_w;
            }
        }
    }

    if (!open_e) {
        uint8_t b = (cx == AF_CITY_CHUNKS_X - 1 &&
                     (d == AF_DISTRICT_BEACH || d == AF_DISTRICT_COMMERCIAL_PORT))
                        ? AF_CITY_TILE_WATER
                        : wall_e;
        for (int32_t ly = 0; ly < AF_CITY_CHUNK_TILES; ++ly) {
            out_tiles[ly * AF_CITY_CHUNK_TILES + (AF_CITY_CHUNK_TILES - 1)] = b;
        }
    } else if (cross_e) {
        for (int32_t ly = 0; ly < AF_CITY_CHUNK_TILES; ++ly) {
            if (ly < 6 || ly > 9) {
                out_tiles[ly * AF_CITY_CHUNK_TILES + (AF_CITY_CHUNK_TILES - 1)] = wall_e;
            }
        }
    }

    return true;
}

uint8_t af_city_tile_at(int32_t tx, int32_t ty) {
    if (tx < 0 || ty < 0 || tx >= AF_CITY_TILES_W || ty >= AF_CITY_TILES_H) {
        return AF_CITY_TILE_WATER;
    }
    int32_t cx = tx / AF_CITY_CHUNK_TILES;
    int32_t cy = ty / AF_CITY_CHUNK_TILES;
    int32_t lx = tx % AF_CITY_CHUNK_TILES;
    int32_t ly = ty % AF_CITY_CHUNK_TILES;
    uint8_t buf[AF_CITY_CHUNK_TILES * AF_CITY_CHUNK_TILES];
    if (!af_city_unpack_chunk(cx, cy, buf)) {
        return AF_CITY_TILE_WATER;
    }
    return buf[ly * AF_CITY_CHUNK_TILES + lx];
}

static void ring_ensure_chunk_window(af_chunk_ring_t *ring, int32_t tx0, int32_t ty0) {
    int32_t base_cx = tx0 / AF_CITY_CHUNK_TILES;
    int32_t base_cy = ty0 / AF_CITY_CHUNK_TILES;

    ring->cache_base_cx = base_cx;
    ring->cache_base_cy = base_cy;

    for (int32_t dy = 0; dy < AF_RING_CACHE_CHUNKS_Y; ++dy) {
        for (int32_t dx = 0; dx < AF_RING_CACHE_CHUNKS_X; ++dx) {
            int32_t cx = base_cx + dx;
            int32_t cy = base_cy + dy;
            int32_t sy = ((cy % AF_RING_CACHE_CHUNKS_Y) + AF_RING_CACHE_CHUNKS_Y) % AF_RING_CACHE_CHUNKS_Y;
            int32_t sx = ((cx % AF_RING_CACHE_CHUNKS_X) + AF_RING_CACHE_CHUNKS_X) % AF_RING_CACHE_CHUNKS_X;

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
        int32_t cx = tx / AF_CITY_CHUNK_TILES;
        int32_t cy = ty / AF_CITY_CHUNK_TILES;
        int32_t sy = cy % AF_RING_CACHE_CHUNKS_Y;
        int32_t sx = cx % AF_RING_CACHE_CHUNKS_X;
        if (ring->slot_valid[sy][sx] &&
            ring->slot_cx[sy][sx] == (int16_t)cx &&
            ring->slot_cy[sy][sx] == (int16_t)cy) {
            int32_t lx = tx % AF_CITY_CHUNK_TILES;
            int32_t ly = ty % AF_CITY_CHUNK_TILES;
            return ring->chunks[sy][sx][ly * AF_CITY_CHUNK_TILES + lx];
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
    for (uint16_t i = 0; i < AF_CITY_ROAD_COUNT; ++i) {
        const af_road_def_t *r = &s_roads[i];
        if (((int32_t)r->from_cx == cx && (int32_t)r->from_cy == cy) ||
            ((int32_t)r->to_cx   == cx && (int32_t)r->to_cy   == cy)) {
            return r;
        }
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
