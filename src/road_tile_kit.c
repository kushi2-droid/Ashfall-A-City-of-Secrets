#include "road_tile_kit.h"
#include <stddef.h>
#include <string.h>

static inline uint16_t rgb555(uint8_t r, uint8_t g, uint8_t b) {
    return (uint16_t)((r >> 3) | ((g >> 3) << 5) | ((b >> 3) << 10));
}

/* Deterministic low-correlation 2D hash for noisy, low-contrast wet asphalt & surface grain */
static uint8_t hash2d(int32_t x, int32_t y, uint32_t seed) {
    uint32_t h = ((uint32_t)x * 374761393u) ^ ((uint32_t)y * 668265263u) ^ (seed * 2246822519u);
    h = (h ^ (h >> 13)) * 1274126177u;
    h ^= (h >> 16);
    return (uint8_t)(h & 0xFFu);
}

/* Ordered 4x4 Bayer matrix (0..15) for smooth dithered shading without banding */
static const uint8_t s_bayer4[4][4] = {
    {  0,  8,  2, 10 },
    { 12,  4, 14,  6 },
    {  3, 11,  1,  9 },
    { 15,  7, 13,  5 }
};

/*
 * Per-road-class 16-color sub-palette layout (base = 32 + cls * 16):
 *   +0  asphalt deepest wet shadow
 *   +1  asphalt dark base
 *   +2  asphalt mid-dark base (primary grain)
 *   +3  asphalt mid base
 *   +4  asphalt subtle damp sheen
 *   +5  asphalt cool reflection glint
 *   +6  gutter shadow (beside kerb)
 *   +7  kerb face dark
 *   +8  kerb stone mid
 *   +9  kerb highlight lip
 *   +10 lane dash dim edge
 *   +11 lane dash main color
 *   +12 crossing stripe dark
 *   +13 crossing stripe bright
 *   +14 pavement edge adjacent to kerb
 *   +15 pavement stone mid
 */
void af_road_kit_fill_palette_rgb555(uint16_t out_pal[256]) {
    if (!out_pal) {
        return;
    }

    /* 0: Major Avenue — smooth low-contrast rain-slicked charcoal-blue asphalt */
    static const uint8_t s_cls_pal[AF_ROAD_CLASS_COUNT][16][3] = {
        { /* 0: Major Avenue (6t) — tight low-contrast wet charcoal-blue asphalt */
            { 50, 57, 68 }, { 53, 60, 71 }, { 57, 64, 75 }, { 61, 69, 80 },
            { 66, 74, 86 }, { 71, 80, 93 }, { 38, 44, 54 }, { 78, 86, 98 },
            {106,114,126 }, {130,138,150 }, {136,144,156 }, {194,202,216 },
            {132,140,152 }, {182,190,204 }, { 84, 92,104 }, { 94,102,115 }
        },
        { /* 1: Coastal Road (4t) — damp salt-sprayed slate, muted sandy-cream dashes */
            { 56, 64, 71 }, { 60, 68, 75 }, { 64, 72, 79 }, { 68, 76, 83 },
            { 73, 81, 88 }, { 78, 87, 94 }, { 44, 52, 58 }, { 92, 94, 88 },
            {120,118,108 }, {142,138,126 }, {144,136,114 }, {192,182,148 },
            {138,136,122 }, {180,176,158 }, {102,100, 90 }, {114,110, 98 }
        },
        { /* 2: Secondary Street (4t) — gritty patched warm-charcoal asphalt, soft amber dash */
            { 48, 50, 56 }, { 53, 55, 61 }, { 58, 60, 66 }, { 63, 65, 71 },
            { 68, 70, 76 }, { 74, 77, 83 }, { 38, 40, 44 }, { 82, 82, 84 },
            {108,108,112 }, {132,132,138 }, {140,128,100 }, {188,170,118 },
            {124,124,126 }, {168,170,174 }, { 86, 88, 92 }, { 96, 98,104 }
        },
        { /* 3: Forested Road (2t) — dark mossy tarmac, earthy gravel kerb, dim cream center dots */
            { 42, 50, 45 }, { 47, 55, 50 }, { 52, 60, 54 }, { 57, 66, 59 },
            { 62, 71, 64 }, { 68, 77, 69 }, { 32, 40, 34 }, { 64, 70, 56 },
            { 86, 88, 72 }, {108,110, 90 }, {126,126,106 }, {164,160,132 },
            {108,110, 96 }, {148,146,128 }, { 52, 66, 48 }, { 60, 76, 54 }
        }
    };

    for (uint32_t c = 0; c < AF_ROAD_CLASS_COUNT; ++c) {
        uint32_t base = AF_PAL_ROAD_BASE + c * 16u;
        for (uint32_t i = 0; i < 16u; ++i) {
            out_pal[base + i] = rgb555(s_cls_pal[c][i][0], s_cls_pal[c][i][1], s_cls_pal[c][i][2]);
        }
    }

    /* Shared feature palette (96..111) */
    static const uint8_t s_feat[16][3] = {
        { 18, 42, 68 }, /* +0  deep ocean dark */
        { 26, 56, 86 }, /* +1  deep ocean mid */
        { 38, 76,108 }, /* +2  ocean wave glint */
        { 86,120,140 }, /* +3  foam fleck */
        {118,108, 86 }, /* +4  wet sand dark */
        {138,128,100 }, /* +5  wet sand mid */
        {154,142,114 }, /* +6  dry sand speck */
        { 46, 50, 56 }, /* +7  runway tarmac dark */
        { 58, 62, 68 }, /* +8  runway tarmac mid */
        { 72, 76, 84 }, /* +9  runway tarmac grain */
        {204,186,104 }, /* +10 runway stripe */
        { 52,174,104 }, /* +11 door ACCESSIBLE */
        {214,174, 64 }, /* +12 door MISSION_ONLY */
        {196, 62, 64 }, /* +13 door LOCKED */
        { 92, 98,108 }, /* +14 plaza cobble dark */
        {116,124,136 }  /* +15 plaza cobble light */
    };
    for (uint32_t i = 0; i < 16u; ++i) {
        out_pal[AF_PAL_SHARED_FEAT_BASE + i] = rgb555(s_feat[i][0], s_feat[i][1], s_feat[i][2]);
    }

    /* 9 district ground palettes * 8 colors each (112..183):
     *   +0 ground dark, +1 ground mid, +2 ground light,
     *   +3 pavement dark, +4 pavement light,
     *   +5 forest dark, +6 forest light, +7 building/fence pad */
    static const uint8_t s_dist[AF_DISTRICT_COUNT][8][3] = {
        { {78,86,98},   {92,100,114},  {106,114,128}, {96,104,118},  {114,122,136}, {46,72,56},   {62,92,70},   {42,48,60} }, /* DOWNTOWN */
        { {92,74,60},   {108,86,70},   {122,98,80},   {98,88,78},    {114,104,92},  {48,66,46},   {64,84,58},   {56,42,36} }, /* OLD ASHFALL */
        { {52,78,54},   {66,94,66},    {80,108,78},   {90,98,104},   {106,114,120}, {38,62,40},   {54,84,52},   {48,54,50} }, /* RESIDENTIAL */
        { {34,58,40},   {44,72,50},    {56,86,60},    {74,84,78},    {90,98,92},    {26,46,32},   {40,66,44},   {32,42,36} }, /* KRISH ESTATE */
        { {74,68,62},   {88,80,74},    {102,94,86},   {82,78,74},    {98,92,88},    {46,56,44},   {58,68,54},   {46,40,38} }, /* INDUSTRIAL */
        { {64,76,88},   {78,92,104},   {92,106,118},  {84,96,108},   {100,112,124}, {42,60,64},   {56,74,78},   {40,48,58} }, /* COMM PORT */
        { {112,104,80}, {128,118,92},  {142,130,104}, {116,110,92},  {132,124,104}, {46,74,52},   {64,96,66},   {76,68,54} }, /* BEACH */
        { {102,114,124},{118,130,140}, {132,144,154}, {114,126,136}, {130,142,152}, {48,80,68},   {64,100,84},  {64,76,86} }, /* HOSPITAL */
        { {62,68,62},   {74,80,74},    {88,94,86},    {80,86,82},    {94,100,96},   {38,54,42},   {50,68,54},   {44,48,46} }  /* AIRPORT */
    };
    for (uint32_t d = 0; d < AF_DISTRICT_COUNT; ++d) {
        uint32_t base = AF_PAL_DIST_GROUND_BASE + d * 8u;
        for (uint32_t i = 0; i < 8u; ++i) {
            out_pal[base + i] = rgb555(s_dist[d][i][0], s_dist[d][i][1], s_dist[d][i][2]);
        }
    }
}

/* Fill an 8x8 tile with noisy, low-contrast, dithered wet asphalt matching the road class */
static void fill_wet_asphalt(uint8_t px[8][8], uint8_t cls, bool horizontal) {
    uint8_t base = (uint8_t)(AF_PAL_ROAD_BASE + cls * 16u);
    uint32_t seed = 0x101u + (uint32_t)cls * 97u + (horizontal ? 31u : 0u);
    for (int r = 0; r < 8; ++r) {
        for (int c = 0; c < 8; ++c) {
            /* Subtle longitudinal stretch resistance via 2D hash + Bayer dithering */
            int32_t u = horizontal ? r : c;
            int32_t v = horizontal ? c : r;
            uint8_t n = hash2d(u, v, seed);
            uint8_t b = s_bayer4[r & 3][c & 3];
            uint8_t shade = 2u; /* mid-dark wet asphalt core */
            if (n < 36u)       shade = 0u;
            else if (n < 94u)  shade = 1u;
            else if (n < 168u) shade = 2u;
            else if (n < 224u) shade = 3u;
            else if (n < 246u) shade = (b < 8u) ? 4u : 3u;
            else               shade = (b < 6u) ? 5u : 4u;
            /* Occasional faint aggregate grain seam */
            if (((u * 3 + v * 5) & 15) == 0 && n > 190u) {
                shade = 1u;
            }
            px[r][c] = (uint8_t)(base + shade);
        }
    }
}

static void build_class_tile(uint8_t cls, uint8_t sub, uint8_t px[8][8]) {
    uint8_t base = (uint8_t)(AF_PAL_ROAD_BASE + cls * 16u);
    bool is_h = (sub == AF_KIT_SUB_ASPHALT_H || sub == AF_KIT_SUB_DASH_H ||
                 sub == AF_KIT_SUB_KERB_T || sub == AF_KIT_SUB_KERB_B ||
                 sub == AF_KIT_SUB_CROSSING_H);
    fill_wet_asphalt(px, cls, is_h);

    switch (sub) {
    case AF_KIT_SUB_DASH_V:
        for (int r = 0; r < 8; ++r) {
            /* Crisp dashed center stripe along right edge (x=7) so (lx=7,8) centers nicely */
            if (r >= 1 && r <= 4) {
                px[r][7] = (uint8_t)(base + 11u);
                if (cls == 0u) px[r][6] = (uint8_t)(base + 10u);
            }
        }
        break;
    case AF_KIT_SUB_DASH_H:
        for (int c = 0; c < 8; ++c) {
            if (c >= 1 && c <= 4) {
                px[7][c] = (uint8_t)(base + 11u);
                if (cls == 0u) px[6][c] = (uint8_t)(base + 10u);
            }
        }
        break;
    case AF_KIT_SUB_KERB_L:
        for (int r = 0; r < 8; ++r) {
            px[r][0] = (uint8_t)(base + ((r & 1) ? 14u : 15u));
            px[r][1] = (uint8_t)(base + ((r & 2) ? 8u : 9u));
            px[r][2] = (uint8_t)(base + 7u);
            px[r][3] = (uint8_t)(base + 6u);
        }
        break;
    case AF_KIT_SUB_KERB_R:
        for (int r = 0; r < 8; ++r) {
            px[r][4] = (uint8_t)(base + 6u);
            px[r][5] = (uint8_t)(base + 7u);
            px[r][6] = (uint8_t)(base + ((r & 2) ? 8u : 9u));
            px[r][7] = (uint8_t)(base + ((r & 1) ? 14u : 15u));
        }
        break;
    case AF_KIT_SUB_KERB_T:
        for (int c = 0; c < 8; ++c) {
            px[0][c] = (uint8_t)(base + ((c & 1) ? 14u : 15u));
            px[1][c] = (uint8_t)(base + ((c & 2) ? 8u : 9u));
            px[2][c] = (uint8_t)(base + 7u);
            px[3][c] = (uint8_t)(base + 6u);
        }
        break;
    case AF_KIT_SUB_KERB_B:
        for (int c = 0; c < 8; ++c) {
            px[4][c] = (uint8_t)(base + 6u);
            px[5][c] = (uint8_t)(base + 7u);
            px[6][c] = (uint8_t)(base + ((c & 2) ? 8u : 9u));
            px[7][c] = (uint8_t)(base + ((c & 1) ? 14u : 15u));
        }
        break;
    case AF_KIT_SUB_CROSSING_V:
        for (int r = 2; r <= 5; ++r) {
            for (int c = 1; c <= 6; ++c) {
                uint8_t n = hash2d(c, r, 700u + cls);
                if (c == 1 || c == 6 || r == 2 || r == 5) {
                    px[r][c] = (uint8_t)(base + ((n < 120u) ? 12u : 13u));
                } else {
                    px[r][c] = (uint8_t)(base + 13u);
                }
            }
        }
        break;
    case AF_KIT_SUB_CROSSING_H:
        for (int r = 1; r <= 6; ++r) {
            for (int c = 2; c <= 5; ++c) {
                uint8_t n = hash2d(c, r, 800u + cls);
                if (r == 1 || r == 6 || c == 2 || c == 5) {
                    px[r][c] = (uint8_t)(base + ((n < 120u) ? 12u : 13u));
                } else {
                    px[r][c] = (uint8_t)(base + 13u);
                }
            }
        }
        break;
    default:
        break;
    }
}

static void build_inner_corner(uint8_t corner_idx, uint8_t px[8][8]) {
    uint8_t base = AF_PAL_ROAD_BASE; /* major avenue neutral stone kerb */
    fill_wet_asphalt(px, 0u, false);
    for (int r = 0; r < 8; ++r) {
        for (int c = 0; c < 8; ++c) {
            int dx = (corner_idx == 0u || corner_idx == 2u) ? c : (7 - c);
            int dy = (corner_idx == 0u || corner_idx == 1u) ? r : (7 - r);
            if (dx <= 1 && dy <= 1) {
                px[r][c] = (uint8_t)(base + ((r + c) & 1 ? 14u : 15u));
            } else if (dx <= 2 && dy <= 2) {
                px[r][c] = (uint8_t)(base + 9u);
            } else if (dx <= 3 && dy <= 3 && (dx + dy) <= 5) {
                px[r][c] = (uint8_t)(base + 7u);
            } else if (dx <= 3 && dy <= 3) {
                px[r][c] = (uint8_t)(base + 6u);
            }
        }
    }
}

static void build_outer_corner(uint8_t corner_idx, uint8_t px[8][8]) {
    uint8_t base = AF_PAL_ROAD_BASE;
    fill_wet_asphalt(px, 0u, true);
    for (int r = 0; r < 8; ++r) {
        for (int c = 0; c < 8; ++c) {
            int dx = (corner_idx == 0u || corner_idx == 2u) ? c : (7 - c);
            int dy = (corner_idx == 0u || corner_idx == 1u) ? r : (7 - r);
            int dist2 = (7 - dx) * (7 - dx) + (7 - dy) * (7 - dy);
            if (dist2 >= 42) {
                px[r][c] = (uint8_t)(base + ((r + c) & 1 ? 14u : 15u));
            } else if (dist2 >= 30) {
                px[r][c] = (uint8_t)(base + 8u);
            } else if (dist2 >= 23) {
                px[r][c] = (uint8_t)(base + 6u);
            }
        }
    }
}

bool af_road_kit_build_tile_8bpp(uint8_t tile_idx, uint8_t out_pix[8][8]) {
    if (!out_pix || tile_idx >= AF_AFFINE_KIT_USED_TILES) {
        return false;
    }

    if (tile_idx == AF_KIT_FALLBACK) {
        for (int r = 0; r < 8; ++r) {
            for (int c = 0; c < 8; ++c) {
                out_pix[r][c] = (uint8_t)(AF_PAL_SHARED_FEAT_BASE + ((r + c) & 1 ? 0u : 1u));
            }
        }
        return true;
    }

    if (tile_idx >= AF_KIT_CLASS_BASE &&
        tile_idx < AF_KIT_CLASS_BASE + AF_ROAD_CLASS_COUNT * AF_ROAD_CLASS_SUBTILES) {
        uint8_t off = (uint8_t)(tile_idx - AF_KIT_CLASS_BASE);
        build_class_tile((uint8_t)(off / AF_ROAD_CLASS_SUBTILES),
                         (uint8_t)(off % AF_ROAD_CLASS_SUBTILES),
                         out_pix);
        return true;
    }

    switch (tile_idx) {
    case AF_KIT_JUNC_MAJOR:
        fill_wet_asphalt(out_pix, 0u, false);
        /* Subtle cross-woven intersection sheen */
        for (int r = 0; r < 8; ++r) {
            for (int c = 0; c < 8; ++c) {
                if (((r ^ c) & 3) == 0 && hash2d(c, r, 911u) > 150u) {
                    out_pix[r][c] = (uint8_t)(AF_PAL_ROAD_BASE + 3u);
                }
            }
        }
        return true;
    case AF_KIT_JUNC_MINOR:
        fill_wet_asphalt(out_pix, 2u, false);
        return true;
    case AF_KIT_CORNER_IN_NW:
    case AF_KIT_CORNER_IN_NE:
    case AF_KIT_CORNER_IN_SW:
    case AF_KIT_CORNER_IN_SE:
        build_inner_corner((uint8_t)(tile_idx - AF_KIT_CORNER_IN_NW), out_pix);
        return true;
    case AF_KIT_CORNER_OUT_NW:
    case AF_KIT_CORNER_OUT_NE:
    case AF_KIT_CORNER_OUT_SW:
    case AF_KIT_CORNER_OUT_SE:
        build_outer_corner((uint8_t)(tile_idx - AF_KIT_CORNER_OUT_NW), out_pix);
        return true;
    case AF_KIT_PAVEMENT_STD:
        for (int r = 0; r < 8; ++r) {
            for (int c = 0; c < 8; ++c) {
                uint8_t n = hash2d(c, r, 333u);
                uint8_t col = (r == 0 || c == 0) ? 7u : ((n < 110u) ? 14u : 15u);
                out_pix[r][c] = (uint8_t)(AF_PAL_ROAD_BASE + col);
            }
        }
        return true;
    case AF_KIT_PAVEMENT_CROSS:
        for (int r = 0; r < 8; ++r) {
            for (int c = 0; c < 8; ++c) {
                uint8_t col = ((r & 1) == 0 && (c & 1) == 0) ? 9u : 14u;
                out_pix[r][c] = (uint8_t)(AF_PAL_ROAD_BASE + col);
            }
        }
        return true;
    case AF_KIT_SHORE_SAND:
        for (int r = 0; r < 8; ++r) {
            for (int c = 0; c < 8; ++c) {
                uint8_t n = hash2d(c, r, 412u);
                uint8_t off = (n < 85u) ? 4u : ((n < 190u) ? 5u : 6u);
                out_pix[r][c] = (uint8_t)(AF_PAL_SHARED_FEAT_BASE + off);
            }
        }
        return true;
    case AF_KIT_WATER_DEEP:
        for (int r = 0; r < 8; ++r) {
            for (int c = 0; c < 8; ++c) {
                uint8_t n = hash2d(c, r, 513u);
                uint8_t off = (n < 100u) ? 0u : ((n < 215u) ? 1u : ((n < 245u) ? 2u : 3u));
                out_pix[r][c] = (uint8_t)(AF_PAL_SHARED_FEAT_BASE + off);
            }
        }
        return true;
    case AF_KIT_RUNWAY_TARMAC:
        for (int r = 0; r < 8; ++r) {
            for (int c = 0; c < 8; ++c) {
                uint8_t n = hash2d(c, r, 601u);
                uint8_t off = (n < 90u) ? 7u : ((n < 200u) ? 8u : 9u);
                out_pix[r][c] = (uint8_t)(AF_PAL_SHARED_FEAT_BASE + off);
            }
        }
        return true;
    case AF_KIT_RUNWAY_STRIPE:
        for (int r = 0; r < 8; ++r) {
            for (int c = 0; c < 8; ++c) {
                uint8_t off = (r >= 3 && r <= 4 && c >= 1 && c <= 6) ? 10u : 7u;
                out_pix[r][c] = (uint8_t)(AF_PAL_SHARED_FEAT_BASE + off);
            }
        }
        return true;
    case AF_KIT_DOOR_ACCESSIBLE:
    case AF_KIT_DOOR_MISSION:
    case AF_KIT_DOOR_LOCKED: {
        uint8_t mat = (uint8_t)(11u + (tile_idx - AF_KIT_DOOR_ACCESSIBLE));
        for (int r = 0; r < 8; ++r) {
            for (int c = 0; c < 8; ++c) {
                uint8_t col = (r == 0 || r == 7 || c == 0 || c == 7)
                                  ? (uint8_t)(AF_PAL_SHARED_FEAT_BASE + 14u)
                                  : (uint8_t)(AF_PAL_SHARED_FEAT_BASE + mat);
                out_pix[r][c] = col;
            }
        }
        return true;
    }
    case AF_KIT_PAD_SCENERY:
        for (int r = 0; r < 8; ++r) {
            for (int c = 0; c < 8; ++c) {
                bool seam = (r == 0 || r == 4 || (c == 0 && r < 4) || (c == 4 && r >= 4));
                out_pix[r][c] = (uint8_t)(AF_PAL_SHARED_FEAT_BASE + (seam ? 14u : 15u));
            }
        }
        return true;
    case AF_KIT_KERB_CAP_V:
        build_class_tile(0u, AF_KIT_SUB_KERB_L, out_pix);
        return true;
    case AF_KIT_KERB_CAP_H:
        build_class_tile(0u, AF_KIT_SUB_KERB_T, out_pix);
        return true;
    case AF_KIT_RESERVED_63:
        fill_wet_asphalt(out_pix, 0u, false);
        return true;
    default:
        break;
    }

    /* District-tinted non-road ground tiles (64..99): 9 districts * 4 tiles */
    if (tile_idx >= AF_DIST_TILE_BASE && tile_idx < AF_AFFINE_KIT_USED_TILES) {
        uint8_t rel  = (uint8_t)(tile_idx - AF_DIST_TILE_BASE);
        uint8_t dist = (uint8_t)(rel / AF_DIST_TILES_PER);
        uint8_t kind = (uint8_t)(rel % AF_DIST_TILES_PER);
        uint8_t base = (uint8_t)(AF_PAL_DIST_GROUND_BASE + dist * 8u);
        for (int r = 0; r < 8; ++r) {
            for (int c = 0; c < 8; ++c) {
                uint8_t n = hash2d(c, r, 1200u + (uint32_t)tile_idx);
                uint8_t b = s_bayer4[r & 3][c & 3];
                uint8_t off = 1u;
                if (kind == 0u) {        /* GROUND: soft dithered soil/grass/concrete */
                    off = (n < 78u) ? 0u : ((n < 188u) ? 1u : ((b < 10u) ? 2u : 1u));
                } else if (kind == 1u) { /* PAVEMENT: tiled concrete slabs */
                    off = (r == 0 || c == 0) ? 0u : ((n < 120u) ? 3u : 4u);
                } else if (kind == 2u) { /* FOREST: dappled canopy shadow */
                    off = (n < 100u) ? 5u : ((n < 210u) ? 6u : ((b < 8u) ? 2u : 6u));
                } else {                 /* BUILDING/FENCE pad */
                    off = (r == 0 || c == 0 || r == 7 || c == 7) ? 0u : 7u;
                }
                out_pix[r][c] = (uint8_t)(base + off);
            }
        }
        return true;
    }

    return false;
}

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
                              int32_t ly) {
    uint8_t d = (dist < AF_DISTRICT_COUNT) ? (uint8_t)dist : 0u;
    uint8_t d_base = (uint8_t)(AF_DIST_TILE_BASE + d * AF_DIST_TILES_PER);
    uint8_t ns_base = (uint8_t)(AF_KIT_CLASS_BASE + (ns_cls & 3u) * AF_ROAD_CLASS_SUBTILES);
    uint8_t ew_base = (uint8_t)(AF_KIT_CLASS_BASE + (ew_cls & 3u) * AF_ROAD_CLASS_SUBTILES);

    bool open_n = (open_mask & 1u) != 0u;
    bool open_s = (open_mask & 2u) != 0u;
    bool open_w = (open_mask & 4u) != 0u;
    bool open_e = (open_mask & 8u) != 0u;
    uint8_t deg = (uint8_t)((open_n ? 1 : 0) + (open_s ? 1 : 0) + (open_w ? 1 : 0) + (open_e ? 1 : 0));

    switch (base_tile) {
    case AF_CITY_TILE_GROUND:          return (uint8_t)(d_base + 0u);
    case AF_CITY_TILE_PAVEMENT:        return is_road_chunk ? (uint8_t)(AF_KIT_PAVEMENT_STD) : (uint8_t)(d_base + 1u);
    case AF_CITY_TILE_FOREST:          return (uint8_t)(d_base + 2u);
    case AF_CITY_TILE_BUILDING:
    case AF_CITY_TILE_FENCE:           return (uint8_t)(d_base + 3u);
    case AF_CITY_TILE_SHORE:           return AF_KIT_SHORE_SAND;
    case AF_CITY_TILE_WATER:           return AF_KIT_WATER_DEEP;
    case AF_CITY_TILE_RUNWAY:          return (ly == 7 || ly == 8) ? AF_KIT_RUNWAY_STRIPE : AF_KIT_RUNWAY_TARMAC;
    case AF_CITY_TILE_DOOR_ACCESSIBLE: return AF_KIT_DOOR_ACCESSIBLE;
    case AF_CITY_TILE_DOOR_MISSION:    return AF_KIT_DOOR_MISSION;
    case AF_CITY_TILE_DOOR_LOCKED:     return AF_KIT_DOOR_LOCKED;
    case AF_CITY_TILE_PAD_SCENERY:     return AF_KIT_PAD_SCENERY;

    case AF_CITY_TILE_ROAD_V:
        if (deg >= 3u) {
            if (open_n && ly == (int32_t)ew_lo - 1) return (uint8_t)(ns_base + AF_KIT_SUB_CROSSING_V);
            if (open_s && ly == (int32_t)ew_hi + 1) return (uint8_t)(ns_base + AF_KIT_SUB_CROSSING_V);
        }
        if (lx == (int32_t)ns_lo && ns_cls < 3u) return (uint8_t)(ns_base + AF_KIT_SUB_KERB_L);
        if (lx == (int32_t)ns_hi && ns_cls < 3u) return (uint8_t)(ns_base + AF_KIT_SUB_KERB_R);
        if (lx == 7) return (uint8_t)(ns_base + AF_KIT_SUB_DASH_V);
        return (uint8_t)(ns_base + AF_KIT_SUB_ASPHALT_V);

    case AF_CITY_TILE_ROAD_H:
        if (deg >= 3u) {
            if (open_w && lx == (int32_t)ns_lo - 1) return (uint8_t)(ew_base + AF_KIT_SUB_CROSSING_H);
            if (open_e && lx == (int32_t)ns_hi + 1) return (uint8_t)(ew_base + AF_KIT_SUB_CROSSING_H);
        }
        if (ly == (int32_t)ew_lo && ew_cls < 3u) return (uint8_t)(ew_base + AF_KIT_SUB_KERB_T);
        if (ly == (int32_t)ew_hi && ew_cls < 3u) return (uint8_t)(ew_base + AF_KIT_SUB_KERB_B);
        if (ly == 7) return (uint8_t)(ew_base + AF_KIT_SUB_DASH_H);
        return (uint8_t)(ew_base + AF_KIT_SUB_ASPHALT_H);

    case AF_CITY_TILE_ROAD_INT: {
        bool in_major = (ns_cls == 0u || ew_cls == 0u);
        uint8_t junc_tile = in_major ? AF_KIT_JUNC_MAJOR : AF_KIT_JUNC_MINOR;

        /* 2-way perpendicular corner: round outer corner kerb cleanly */
        if (deg == 2u) {
            if (open_s && open_e && lx == (int32_t)ns_lo && ly == (int32_t)ew_lo) return AF_KIT_CORNER_OUT_NW;
            if (open_s && open_w && lx == (int32_t)ns_hi && ly == (int32_t)ew_lo) return AF_KIT_CORNER_OUT_NE;
            if (open_n && open_e && lx == (int32_t)ns_lo && ly == (int32_t)ew_hi) return AF_KIT_CORNER_OUT_SW;
            if (open_n && open_w && lx == (int32_t)ns_hi && ly == (int32_t)ew_hi) return AF_KIT_CORNER_OUT_SE;
        }
        /* Closed outer wall of a T-junction gets a crisp continuous kerb */
        if (!open_n && ly == (int32_t)ew_lo) return (uint8_t)(ew_base + AF_KIT_SUB_KERB_T);
        if (!open_s && ly == (int32_t)ew_hi) return (uint8_t)(ew_base + AF_KIT_SUB_KERB_B);
        if (!open_w && lx == (int32_t)ns_lo) return (uint8_t)(ns_base + AF_KIT_SUB_KERB_L);
        if (!open_e && lx == (int32_t)ns_hi) return (uint8_t)(ns_base + AF_KIT_SUB_KERB_R);

        /* Inner concave corner rounding where perpendicular arms meet */
        if (open_n && open_w && lx == (int32_t)ns_lo && ly == (int32_t)ew_lo) return AF_KIT_CORNER_IN_NW;
        if (open_n && open_e && lx == (int32_t)ns_hi && ly == (int32_t)ew_lo) return AF_KIT_CORNER_IN_NE;
        if (open_s && open_w && lx == (int32_t)ns_lo && ly == (int32_t)ew_hi) return AF_KIT_CORNER_IN_SW;
        if (open_s && open_e && lx == (int32_t)ns_hi && ly == (int32_t)ew_hi) return AF_KIT_CORNER_IN_SE;

        return junc_tile;
    }

    default:
        return AF_KIT_FALLBACK;
    }
}
