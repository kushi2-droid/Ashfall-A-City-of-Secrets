#include "poly3d.h"
#include <stddef.h>
#include <string.h>

#ifndef ASHFALL_HOST_BUILD
#pragma GCC optimize("O3")
#define AF_P3D_IWRAM __attribute__((section(".iwram"), target("arm"), long_call))
#define AF_P3D_EWRAM __attribute__((section(".sbss")))
#define AF_P3D_VCOUNT (*(volatile uint16_t *)0x04000006u)
#else
#define AF_P3D_IWRAM
#define AF_P3D_EWRAM
#define AF_P3D_VCOUNT 0u
#endif

#define AF_P3D_HALF_W    (AF_P3D_W / 2)
#define AF_P3D_GROUND_H  (AF_P3D_H - AF_P3D_HORIZON_Y)

/* Bit packing for s_chunk_flags[cy][cx] (zero function calls in ground scanline loop!) */
#define AF_CF_DIST_MASK  0x0Fu
#define AF_CF_WATER      0x10u
#define AF_CF_ROAD       0x20u
#define AF_CF_OPEN_NS    0x40u
#define AF_CF_OPEN_EW    0x80u

static inline uint16_t rgb555(uint8_t r, uint8_t g, uint8_t b) {
    return (uint16_t)((r >> 3) | ((g >> 3) << 5) | ((b >> 3) << 10));
}

static inline uint16_t lerp555(uint16_t a, uint16_t b, uint32_t t_q4) {
    uint32_t ar = a & 31u, ag = (a >> 5) & 31u, ab = (a >> 10) & 31u;
    uint32_t br = b & 31u, bg = (b >> 5) & 31u, bb = (b >> 10) & 31u;
    uint32_t rr = (ar * (16u - t_q4) + br * t_q4) >> 4;
    uint32_t rg = (ag * (16u - t_q4) + bg * t_q4) >> 4;
    uint32_t rb = (ab * (16u - t_q4) + bb * t_q4) >> 4;
    return (uint16_t)(rr | (rg << 5) | (rb << 10));
}

static inline uint8_t fast_noise_u8(int32_t x, int32_t y) {
    uint32_t h = ((uint32_t)x * 13u) ^ ((uint32_t)y * 29u);
    h ^= (h >> 3);
    return (uint8_t)(h & 0xFFu);
}

/* Hot lookup tables: small ones in fast 32-bit IWRAM (1.5 KB total, ~5 KB stack left!) */
static AF_P3D_EWRAM int32_t  s_row_z_q8[AF_P3D_GROUND_H];
static AF_P3D_EWRAM int32_t  s_row_lam_q8[AF_P3D_GROUND_H];
static AF_P3D_EWRAM uint8_t  s_cloud_wave[64];
static AF_P3D_EWRAM uint8_t  s_chunk_flags[AF_CITY_CHUNKS_Y][AF_CITY_CHUNKS_X];
static AF_P3D_EWRAM uint8_t  s_chunk_ns_span[AF_CITY_CHUNKS_Y][AF_CITY_CHUNKS_X];
static AF_P3D_EWRAM uint8_t  s_chunk_ew_span[AF_CITY_CHUNKS_Y][AF_CITY_CHUNKS_X];
static AF_P3D_EWRAM uint8_t  s_radar_cache[40][40];
static AF_P3D_EWRAM uint8_t  s_speedo_base[40][40];
static AF_P3D_EWRAM uint16_t s_sky_row_fill[AF_P3D_HORIZON_Y];
static AF_P3D_EWRAM uint8_t  s_sky_cloud_col[AF_P3D_HORIZON_Y];
static AF_P3D_EWRAM uint16_t s_invz_q16[512];
static int16_t               s_col_top[AF_P3D_HALF_W];
static int16_t               s_col_z[AF_P3D_HALF_W];
static uint32_t              s_radar_key = 0xFFFFFFFFu;
static bool                  s_luts_init = false;

static void ensure_luts(void) {
    if (s_luts_init) return;
    s_invz_q16[0] = 65535u;
    for (uint32_t z = 1u; z < 512u; ++z) {
        uint32_t v = 65536u / z;
        s_invz_q16[z] = (v > 65535u) ? 65535u : (uint16_t)v;
    }
    for (int32_t i = 0; i < AF_P3D_GROUND_H; ++i) {
        int32_t y  = AF_P3D_HORIZON_Y + i;
        int32_t dy = y - (AF_P3D_HORIZON_Y - 12);
        if (dy < 1) dy = 1;
        s_row_z_q8[i]   = (AF_P3D_CAM_H * AF_P3D_FOCAL * 256) / dy;
        s_row_lam_q8[i] = (s_row_z_q8[i] * 2) / AF_P3D_FOCAL;
    }
    for (int32_t y = 0; y < AF_P3D_HORIZON_Y; ++y) {
        uint32_t band = (uint32_t)((y * 15) / AF_P3D_HORIZON_Y);
        uint8_t base_col = (uint8_t)(AF_P3D_PAL_SKY_BASE + band);
        uint8_t alt_col  = (band < 15u) ? (uint8_t)(base_col + 1u) : base_col;
        uint16_t c_even  = (uint16_t)((uint16_t)base_col | ((uint16_t)alt_col << 8));
        uint16_t c_odd   = (uint16_t)((uint16_t)alt_col | ((uint16_t)base_col << 8));
        uint16_t c_base  = (uint16_t)((uint16_t)base_col | ((uint16_t)base_col << 8));
        s_sky_row_fill[y] = ((((y * 15) % AF_P3D_HORIZON_Y) > (AF_P3D_HORIZON_Y >> 1)))
                                ? ((y & 1) ? c_even : c_odd) : c_base;
        uint8_t cc = (y > 40) ? (uint8_t)(19u + ((y - 40) >> 3)) : (uint8_t)(17u + ((y - 14) >> 4));
        if (cc > 22u) cc = 22u;
        s_sky_cloud_col[y] = cc;
    }

    static const uint8_t k_wave[64] = {
        4,4,5,5,6,6,7,8,8,9,9,9,10,10,10,9,
        9,8,8,7,6,5,5,4,4,3,3,2,2,2,2,3,
        3,4,5,6,6,7,7,7,7,6,6,5,4,4,3,3,
        3,4,4,5,6,7,8,8,9,8,8,7,6,5,5,4
    };
    memcpy(s_cloud_wave, k_wave, sizeof(k_wave));

    /* Precompute compact 48x36 city chunk flags & road spans once (3.4 KB EWRAM) */
    for (int32_t gcy = 0; gcy < AF_CITY_CHUNKS_Y; ++gcy) {
        for (int32_t gcx = 0; gcx < AF_CITY_CHUNKS_X; ++gcx) {
            uint8_t fl = (uint8_t)af_city_district_at_chunk(gcx, gcy) & AF_CF_DIST_MASK;
            uint8_t ns = 0x96u, ew = 0x96u;
            if (af_city_chunk_is_water(gcx, gcy)) {
                fl |= AF_CF_WATER;
            } else if (af_city_chunk_is_road(gcx, gcy)) {
                uint8_t om = af_city_chunk_open_edges(gcx, gcy);
                uint8_t nlo = 6u, nhi = 9u, elo = 6u, ehi = 9u;
                fl |= AF_CF_ROAD;
                if (om & 3u)  fl |= AF_CF_OPEN_NS;
                if (om & 12u) fl |= AF_CF_OPEN_EW;
                af_city_chunk_road_half_span(gcx, gcy, false, &nlo, &nhi);
                af_city_chunk_road_half_span(gcx, gcy, true,  &elo, &ehi);
                ns = (uint8_t)((nlo & 0x0Fu) | ((nhi & 0x0Fu) << 4));
                ew = (uint8_t)((elo & 0x0Fu) | ((ehi & 0x0Fu) << 4));
            }
            s_chunk_flags[gcy][gcx]   = fl;
            s_chunk_ns_span[gcy][gcx] = ns;
            s_chunk_ew_span[gcy][gcx] = ew;
        }
    }

    /* Pre-bake circular beveled speedometer base once */
    memset(s_speedo_base, 0, sizeof(s_speedo_base));
    const int32_t cx = 20, cy = 20, r_out = 18, r_in = 15;
    for (int32_t dy = -r_out; dy <= r_out; ++dy) {
        for (int32_t dx = -r_out; dx <= r_out; ++dx) {
            int32_t d2 = dx * dx + dy * dy;
            if (d2 > r_out * r_out) continue;
            uint8_t col = (d2 >= r_in * r_in)
                              ? ((d2 >= (r_out - 1) * (r_out - 1)) ? AF_P3D_PAL_HUD_DARK :
                                 ((dx + dy < 0) ? AF_P3D_PAL_HUD_BEVEL : AF_P3D_PAL_HUD_SHADOW))
                              : AF_P3D_PAL_HUD_DIAL;
            s_speedo_base[cy + dy][cx + dx] = col;
        }
    }
    for (int32_t s = 0; s <= 10; ++s) {
        uint8_t a = (uint8_t)(104 + s * 14);
        int32_t tx = cx + ((af_persp_cos_q8(a) * 13) >> 8);
        int32_t ty = cy + ((af_persp_sin_q8(a) * 13) >> 8);
        s_speedo_base[ty][tx] = (s >= 8) ? AF_P3D_PAL_HUD_RED : AF_P3D_PAL_HUD_WHITE;
    }

    s_luts_init = true;
}

static inline void pset_pair_fast(uint16_t *fb_u16, int32_t hx, int32_t y, uint16_t c2) {
    fb_u16[y * AF_P3D_HALF_W + hx] = c2;
}

static inline void pset_px(uint16_t *fb_u16, int32_t x, int32_t y, uint8_t col) {
    if ((uint32_t)x < AF_P3D_W && (uint32_t)y < AF_P3D_H) {
        uint16_t *cell = &fb_u16[y * AF_P3D_HALF_W + (x >> 1)];
        uint16_t v = *cell;
        if (x & 1) *cell = (uint16_t)((v & 0x00FFu) | ((uint16_t)col << 8));
        else       *cell = (uint16_t)((v & 0xFF00u) | (uint16_t)col);
    }
}

static inline void hspan_u16(uint16_t *fb_u16, int32_t y, int32_t x0, int32_t x1, uint8_t col) {
    if ((uint32_t)y >= AF_P3D_H) return;
    if (x0 < 0) x0 = 0;
    if (x1 >= AF_P3D_W) x1 = AF_P3D_W - 1;
    if (x0 > x1) return;

    uint16_t *row = &fb_u16[y * AF_P3D_HALF_W];
    uint16_t c2 = (uint16_t)((uint16_t)col | ((uint16_t)col << 8));
    if (x0 & 1) {
        row[x0 >> 1] = (uint16_t)((row[x0 >> 1] & 0x00FFu) | ((uint16_t)col << 8));
        x0++;
    }
    if (x0 > x1) return;
    if (!(x1 & 1)) {
        row[x1 >> 1] = (uint16_t)((row[x1 >> 1] & 0xFF00u) | (uint16_t)col);
        x1--;
    }
    if (x0 > x1) return;
    for (int32_t h = (x0 >> 1); h <= (x1 >> 1); ++h) {
        row[h] = c2;
    }
}

void af_poly3d_fill_palette_rgb555(uint16_t out_pal[256], af_district_t active_dist) {
    if (!out_pal) return;
    memset(out_pal, 0, 256u * sizeof(uint16_t));

    static const uint16_t k_sky_tint[AF_DISTRICT_COUNT] = {
        (4u)  | (8u << 5)  | (13u << 10), /* DWN */
        (9u)  | (7u << 5)  | (9u << 10),  /* OLD */
        (5u)  | (9u << 5)  | (11u << 10), /* RES */
        (3u)  | (7u << 5)  | (9u << 10),  /* KRS */
        (11u) | (7u << 5)  | (7u << 10),  /* IND */
        (4u)  | (8u << 5)  | (12u << 10), /* PRT */
        (6u)  | (11u << 5) | (15u << 10), /* BCH */
        (7u)  | (11u << 5) | (14u << 10), /* HSP */
        (6u)  | (8u << 5)  | (11u << 10)  /* AIR */
    };
    uint8_t d_idx = (active_dist < AF_DISTRICT_COUNT) ? (uint8_t)active_dist : 0u;
    uint16_t top_c = rgb555(16, 26, 46);
    uint16_t mid_c = lerp555(rgb555(44, 68, 98), k_sky_tint[d_idx], 5u);
    uint16_t hor_c = lerp555(rgb555(126, 152, 178), k_sky_tint[d_idx], 3u);
    if (active_dist == AF_DISTRICT_BEACH) {
        hor_c = rgb555(154, 176, 196);
    }

    out_pal[0] = rgb555(10, 14, 22);
    for (uint32_t i = 0; i < 16u; ++i) {
        uint16_t c = (i < 8u) ? lerp555(top_c, mid_c, i * 2u) : lerp555(mid_c, hor_c, (i - 8u) * 2u);
        out_pal[AF_P3D_PAL_SKY_BASE + i] = c;
    }
    for (uint32_t i = 0; i < 7u; ++i) {
        out_pal[17u + i] = lerp555(mid_c, rgb555(164, 184, 204), i * 2u + 2u);
    }
    for (uint32_t i = 0; i < 8u; ++i) {
        out_pal[AF_P3D_PAL_FOG_BASE + i] = lerp555(rgb555(42, 54, 70), hor_c, i * 2u);
    }

    /* Wet slate-charcoal asphalt grain ramp */
    for (uint32_t i = 0; i < 16u; ++i) {
        uint8_t v = (uint8_t)(46u + i);
        out_pal[AF_P3D_PAL_ROAD_BASE + i] = rgb555(v, (uint8_t)(v + 4u), (uint8_t)(v + 10u));
    }

    out_pal[AF_P3D_PAL_DASH_WHITE]  = rgb555(216, 224, 236);
    out_pal[AF_P3D_PAL_DASH_AMBER]  = rgb555(216, 184, 108);
    out_pal[AF_P3D_PAL_DASH_DIM]    = rgb555(146, 156, 170);
    out_pal[AF_P3D_PAL_CROSSING]    = rgb555(186, 196, 208);
    out_pal[AF_P3D_PAL_KERB_DARK]   = rgb555(82, 90, 102);
    out_pal[AF_P3D_PAL_KERB_MID]    = rgb555(120, 128, 140);
    out_pal[AF_P3D_PAL_KERB_HI]     = rgb555(154, 162, 174);
    out_pal[AF_P3D_PAL_GUTTER]      = rgb555(30, 36, 46);
    out_pal[AF_P3D_PAL_PAVE_DARK]   = rgb555(78, 86, 98);
    out_pal[AF_P3D_PAL_PAVE_MID]    = rgb555(94, 102, 114);
    out_pal[AF_P3D_PAL_PAVE_HI]     = rgb555(110, 118, 130);
    out_pal[AF_P3D_PAL_PAVE_SEAM]   = rgb555(62, 68, 78);
    out_pal[AF_P3D_PAL_WATER_DEEP]  = rgb555(18, 44, 76);
    out_pal[AF_P3D_PAL_WATER_MID]   = rgb555(30, 68, 108);
    out_pal[AF_P3D_PAL_WATER_GLINT] = rgb555(64, 118, 156);
    out_pal[AF_P3D_PAL_WATER_FOAM]  = rgb555(158, 184, 200);
    out_pal[AF_P3D_PAL_SAND_DARK]   = rgb555(116, 104, 80);
    out_pal[AF_P3D_PAL_SAND_MID]    = rgb555(134, 122, 94);
    out_pal[AF_P3D_PAL_SAND_HI]     = rgb555(152, 138, 108);
    out_pal[AF_P3D_PAL_SAND_WET]    = rgb555(92, 84, 66);
    out_pal[AF_P3D_PAL_GRASS_DARK]  = rgb555(36, 62, 40);
    out_pal[AF_P3D_PAL_GRASS_MID]   = rgb555(48, 82, 52);
    out_pal[AF_P3D_PAL_GRASS_HI]    = rgb555(66, 102, 64);
    out_pal[AF_P3D_PAL_LEAF_DARK]   = rgb555(24, 46, 30);

    static const uint8_t k_dist[AF_DISTRICT_COUNT][8][3] = {
        { {32,42,58},  {48,62,84},  {82,98,122},  {112,130,156},{62,76,96},  {24,36,54}, {98,142,176}, {244,196,92} },  /* DWN */
        { {46,30,26},  {68,46,38},  {112,76,60},  {142,102,82}, {68,62,64},  {26,28,36}, {82,114,136}, {242,178,76} },  /* OLD */
        { {48,56,64},  {68,78,88},  {122,130,136},{154,162,168},{108,68,54}, {26,38,52}, {92,132,160}, {246,204,104} }, /* RES */
        { {30,38,34},  {46,56,50},  {82,92,84},   {112,122,112},{52,62,56},  {22,30,28}, {72,104,96},  {246,198,92} },  /* KRS */
        { {40,36,36},  {60,54,50},  {98,86,78},   {124,110,98}, {68,60,56},  {24,24,28}, {76,88,100},  {238,118,62} },  /* IND */
        { {30,44,54},  {48,68,82},  {84,108,126}, {114,140,158},{58,76,90},  {22,34,46}, {88,136,166}, {244,176,82} },  /* PRT */
        { {52,62,70},  {78,90,98},  {142,146,142},{176,178,170},{96,108,118},{34,58,82}, {112,164,196},{248,208,116} }, /* BCH */
        { {56,70,82},  {80,98,112}, {148,164,176},{186,202,212},{118,134,148},{36,68,92},{126,184,214},{164,234,248} }, /* HSP */
        { {38,44,48},  {56,64,70},  {96,106,112}, {126,136,144},{74,82,88},  {24,36,48}, {96,146,176}, {142,214,244} }  /* AIR */
    };
    for (uint32_t d = 0; d < AF_DISTRICT_COUNT; ++d) {
        uint32_t b = AF_P3D_PAL_DIST_BASE + d * 8u;
        for (uint32_t i = 0; i < 8u; ++i) {
            out_pal[b + i] = rgb555(k_dist[d][i][0], k_dist[d][i][1], k_dist[d][i][2]);
        }
    }

    out_pal[AF_P3D_PAL_CAFE_AWN]   = rgb555(184, 72, 48);
    out_pal[AF_P3D_PAL_CAFE_GLOW]  = rgb555(248, 202, 108);
    out_pal[AF_P3D_PAL_BEACON_RED] = rgb555(238, 48, 52);
    out_pal[AF_P3D_PAL_CRANE_RUST] = rgb555(198, 98, 46);
    out_pal[AF_P3D_PAL_CRANE_DARK] = rgb555(118, 56, 28);
    out_pal[AF_P3D_PAL_LAMP_POLE]  = rgb555(46, 52, 62);
    out_pal[AF_P3D_PAL_LAMP_GLOW]  = rgb555(250, 210, 122);
    out_pal[AF_P3D_PAL_HOSP_CYAN]  = rgb555(98, 214, 232);

    out_pal[AF_P3D_PAL_HUD_DARK]    = rgb555(12, 16, 24);
    out_pal[AF_P3D_PAL_HUD_WHITE]   = rgb555(228, 236, 246);
    out_pal[AF_P3D_PAL_HUD_GREEN]   = rgb555(52, 198, 112);
    out_pal[AF_P3D_PAL_HUD_RED]     = rgb555(228, 56, 60);
    out_pal[AF_P3D_PAL_HUD_BLOCK]   = rgb555(146, 140, 128);
    out_pal[AF_P3D_PAL_HUD_BEVEL]   = rgb555(184, 190, 200);
    out_pal[AF_P3D_PAL_HUD_SHADOW]  = rgb555(38, 46, 62);
    out_pal[AF_P3D_PAL_HUD_OCEAN]   = rgb555(28, 76, 134);
    out_pal[AF_P3D_PAL_HUD_GOLD]    = rgb555(246, 204, 78);
    out_pal[AF_P3D_PAL_HUD_FOREST]  = rgb555(44, 78, 52);
    out_pal[AF_P3D_PAL_HUD_GREENHI] = rgb555(116, 236, 156);
    out_pal[AF_P3D_PAL_HUD_DIAL]    = rgb555(24, 32, 46);
    out_pal[AF_P3D_PAL_HUD_ROAD]    = rgb555(20, 24, 32);
    out_pal[AF_P3D_PAL_HUD_TEXTSH]  = rgb555(16, 22, 34);
    out_pal[AF_P3D_PAL_HUD_CYAN]    = rgb555(98, 198, 232);
    out_pal[AF_P3D_PAL_HUD_SAND]    = rgb555(178, 168, 142);

    out_pal[AF_P3D_PAL_CAR_TAXI]  = rgb555(236, 188, 52);
    out_pal[AF_P3D_PAL_CAR_SEDAN] = rgb555(142, 154, 170);
    out_pal[AF_P3D_PAL_CAR_VAN]   = rgb555(206, 214, 224);
    out_pal[AF_P3D_PAL_CAR_GLASS] = rgb555(36, 56, 82);
    out_pal[AF_P3D_PAL_CAR_TIRE]  = rgb555(18, 20, 26);
    out_pal[AF_P3D_PAL_CAR_TAIL]  = rgb555(234, 42, 48);
    out_pal[AF_P3D_PAL_CAR_SHADE] = rgb555(84, 92, 106);
    out_pal[AF_P3D_PAL_TRUNK]     = rgb555(78, 54, 38);
}

bool af_poly3d_clip_edge_near(af_p3d_pt_t *a, af_p3d_pt_t *b, int32_t near_z, bool *out_clipped) {
    if (!a || !b) return false;
    if (out_clipped) *out_clipped = false;
    bool a_in = (a->cz >= near_z);
    bool b_in = (b->cz >= near_z);
    if (!a_in && !b_in) return false;
    if (a_in && b_in) return true;

    int32_t dz = b->cz - a->cz;
    if (dz == 0) return false;
    if (out_clipped) *out_clipped = true;
    int32_t num = near_z - a->cz;
    /* Pure 32-bit clip (avoids slow __aeabi_ldivmod veneer in ARM7TDMI!) */
    int32_t ix = a->cx + ((b->cx - a->cx) * num) / dz;
    if (!a_in) {
        a->cx = ix;
        a->cz = near_z;
    } else {
        b->cx = ix;
        b->cz = near_z;
    }
    return true;
}

static AF_P3D_IWRAM void draw_sky_and_horizon(uint16_t *fb_u16, uint8_t yaw, af_district_t dist) {
    int32_t scroll = (int32_t)yaw;
    for (int32_t y = 0; y < AF_P3D_HORIZON_Y; ++y) {
        uint16_t *row = &fb_u16[y * AF_P3D_HALF_W];
        uint16_t fill = s_sky_row_fill[y];
        if (y < 18 || y > 48) {
            uint32_t fill32 = (uint32_t)fill | ((uint32_t)fill << 16);
            uint32_t *r32 = (uint32_t *)row;
            for (int32_t q = 0; q < (AF_P3D_HALF_W / 2); ++q) r32[q] = fill32;
            continue;
        }
        uint8_t cc = s_sky_cloud_col[y];
        uint16_t c_cld = (uint16_t)((uint16_t)cc | ((uint16_t)cc << 8));
        for (int32_t hx = 0; hx < AF_P3D_HALF_W; ++hx) {
            int32_t u = (hx + scroll) & 63;
            int32_t top = 18 + (int32_t)s_cloud_wave[u];
            int32_t bot = 36 + (int32_t)s_cloud_wave[(u + 23) & 63];
            row[hx] = (y >= top && y <= bot && (((hx + y) & 3) != 0 || y > top + 2)) ? c_cld : fill;
        }
    }

    uint16_t fog_dk = (uint16_t)((AF_P3D_PAL_FOG_BASE + 1u) | ((AF_P3D_PAL_FOG_BASE + 1u) << 8));
    uint16_t fog_md = (uint16_t)((AF_P3D_PAL_FOG_BASE + 3u) | ((AF_P3D_PAL_FOG_BASE + 3u) << 8));
    uint16_t fog_lt = (uint16_t)((AF_P3D_PAL_FOG_BASE + 5u) | ((AF_P3D_PAL_FOG_BASE + 5u) << 8));
    uint16_t lit_w  = (uint16_t)((AF_P3D_PAL_DIST_BASE + (uint8_t)dist * 8u + 7u) |
                                 ((AF_P3D_PAL_DIST_BASE + (uint8_t)dist * 8u + 7u) << 8));
    for (int32_t hx = 0; hx < AF_P3D_HALF_W; ++hx) {
        int32_t u = (hx + scroll) & 255;
        int32_t blk = u >> 3;
        uint8_t h = (uint8_t)(fast_noise_u8(blk, (int32_t)dist + 7) & 15u);
        if (dist == AF_DISTRICT_BEACH || dist == AF_DISTRICT_KRISH_ESTATE) {
            h = (uint8_t)(3u + (h >> 1));
        } else if (dist == AF_DISTRICT_DOWNTOWN) {
            h = (uint8_t)(8u + h);
        }
        int32_t top_y = AF_P3D_HORIZON_Y - 4 - (int32_t)h;
        uint16_t side = ((u & 7) == 7) ? fog_dk : fog_md;
        for (int32_t y = top_y; y < AF_P3D_HORIZON_Y; ++y) {
            uint16_t c2 = (y > AF_P3D_HORIZON_Y - 4) ? fog_lt : side;
            if ((u & 3) == 2 && (y & 3) == 1 && y > top_y + 2 && fast_noise_u8(u, y) > 215u) {
                c2 = lit_w;
            }
            pset_pair_fast(fb_u16, hx, y, c2);
        }
    }
}

/* 2x2 chunky ground scanline renderer using ZERO ROM calls (precomputed chunk table!) */
static AF_P3D_IWRAM void draw_ground_plane(uint16_t *fb_u16,
                                           int32_t cam_x,
                                           int32_t cam_y,
                                           int32_t fx,
                                           int32_t fy,
                                           uint32_t tick) {
    int32_t rx = -fy;
    int32_t ry = fx;
    int32_t cam_x_q8 = cam_x << 8;
    int32_t cam_y_q8 = cam_y << 8;
    int32_t wave_t = (int32_t)(tick >> 2);

    /* Mist strip rows 0..3 */
    for (int32_t i = 0; i < 4; ++i) {
        uint8_t fc = (uint8_t)(AF_P3D_PAL_FOG_BASE + 5u - (uint8_t)(i >> 1));
        uint32_t fc32 = (uint32_t)fc | ((uint32_t)fc << 8) | ((uint32_t)fc << 16) | ((uint32_t)fc << 24);
        uint32_t *r32 = (uint32_t *)&fb_u16[(AF_P3D_HORIZON_Y + i) * AF_P3D_HALF_W];
        for (int32_t q = 0; q < (AF_P3D_HALF_W / 2); ++q) r32[q] = fc32;
    }

    uint16_t fog_c2 = (uint16_t)((AF_P3D_PAL_FOG_BASE + 3u) | ((AF_P3D_PAL_FOG_BASE + 3u) << 8));

    /* Compute every 2nd scanline and duplicate into row+1 (2x faster!) */
    for (int32_t i = 4; i < AF_P3D_GROUND_H; i += 2) {
        int32_t y = AF_P3D_HORIZON_Y + i;
        int32_t z_q8 = s_row_z_q8[i];
        int32_t lam_q8 = s_row_lam_q8[i];
        int32_t step_x = (lam_q8 * rx) >> 8;
        int32_t step_y = (lam_q8 * ry) >> 8;

        int32_t wx_q8 = cam_x_q8 + ((z_q8 * fx) >> 8) - 60 * step_x;
        int32_t wy_q8 = cam_y_q8 + ((z_q8 * fy) >> 8) - 60 * step_y;
        uint16_t *row0 = &fb_u16[y * AF_P3D_HALF_W];
        uint16_t *row1 = row0 + AF_P3D_HALF_W;
        bool is_fog = (i < 10);
        bool dim_dash = (i < 22);

        int32_t prev_gcx = -1, prev_gcy = -1;
        uint8_t c_fl = AF_CF_WATER;
        int32_t c_nlo = 6, c_nhi = 9, c_elo = 6, c_ehi = 9;

        for (int32_t hx = 0; hx < AF_P3D_HALF_W; ++hx, wx_q8 += step_x, wy_q8 += step_y) {
            uint16_t c2;
            if (is_fog && ((hx + i) & 1) == 0) {
                c2 = fog_c2;
            } else {
                int32_t wx = wx_q8 >> 8;
                int32_t wy = wy_q8 >> 8;
                uint8_t col = AF_P3D_PAL_WATER_DEEP;
                if ((uint32_t)wx < (uint32_t)AF_CITY_WORLD_W && (uint32_t)wy < (uint32_t)AF_CITY_WORLD_H) {
                    int32_t gcx = wx >> 7;
                    int32_t gcy = wy >> 7;
                    if (gcx != prev_gcx || gcy != prev_gcy) {
                        prev_gcx = gcx;
                        prev_gcy = gcy;
                        c_fl = s_chunk_flags[gcy][gcx];
                        uint8_t ns = s_chunk_ns_span[gcy][gcx];
                        uint8_t ew = s_chunk_ew_span[gcy][gcx];
                        c_nlo = ns & 0x0Fu; c_nhi = ns >> 4;
                        c_elo = ew & 0x0Fu; c_ehi = ew >> 4;
                    }
                    if (c_fl & AF_CF_WATER) {
                        uint8_t wave = (uint8_t)(((wx >> 2) + (wy >> 2) + wave_t) & 7);
                        col = (wave == 0u) ? AF_P3D_PAL_WATER_GLINT : ((wave < 4u) ? AF_P3D_PAL_WATER_MID : AF_P3D_PAL_WATER_DEEP);
                    } else {
                        uint8_t g = (uint8_t)((wx ^ (wy << 2) ^ (wx >> 2)) & 15);
                        uint8_t dist = c_fl & AF_CF_DIST_MASK;
                        if (c_fl & AF_CF_ROAD) {
                            int32_t lx = (wx & 127) >> 3;
                            int32_t ly = (wy & 127) >> 3;
                            bool in_ns = ((c_fl & AF_CF_OPEN_NS) && lx >= c_nlo && lx <= c_nhi);
                            bool in_ew = ((c_fl & AF_CF_OPEN_EW) && ly >= c_elo && ly <= c_ehi);
                            if (in_ns || in_ew) {
                                if ((in_ns && !in_ew && (lx == c_nlo || lx == c_nhi)) ||
                                    (in_ew && !in_ns && (ly == c_elo || ly == c_ehi))) {
                                    col = ((wx + wy) & 8) ? AF_P3D_PAL_KERB_HI : AF_P3D_PAL_KERB_MID;
                                } else {
                                    int32_t dx_mid = (wx & 127) - 64;
                                    int32_t dy_mid = (wy & 127) - 64;
                                    bool dash_ns = in_ns && !in_ew && (dx_mid >= -1 && dx_mid <= 1) && ((wy & 31) < 16);
                                    bool dash_ew = in_ew && !in_ns && (dy_mid >= -1 && dy_mid <= 1) && ((wx & 31) < 16);
                                    if (dash_ns || dash_ew) {
                                        col = dim_dash ? AF_P3D_PAL_DASH_DIM : AF_P3D_PAL_DASH_WHITE;
                                    } else {
                                        col = (uint8_t)(AF_P3D_PAL_ROAD_BASE + g);
                                    }
                                }
                            } else if (dist == AF_DISTRICT_BEACH) {
                                col = (g < 5u) ? AF_P3D_PAL_SAND_DARK : ((g < 12u) ? AF_P3D_PAL_SAND_MID : AF_P3D_PAL_SAND_HI);
                            } else if (dist == AF_DISTRICT_KRISH_ESTATE || dist == AF_DISTRICT_RESIDENTIAL) {
                                col = (g < 6u) ? AF_P3D_PAL_GRASS_DARK : ((g < 12u) ? AF_P3D_PAL_GRASS_MID : AF_P3D_PAL_GRASS_HI);
                            } else {
                                col = (((wx & 15) == 0) || ((wy & 15) == 0)) ? AF_P3D_PAL_PAVE_SEAM :
                                      ((g < 8u) ? AF_P3D_PAL_PAVE_DARK : AF_P3D_PAL_PAVE_MID);
                            }
                        } else if (dist == AF_DISTRICT_BEACH) {
                            col = (g < 5u) ? AF_P3D_PAL_SAND_DARK : ((g < 12u) ? AF_P3D_PAL_SAND_MID : AF_P3D_PAL_SAND_HI);
                        } else if (dist == AF_DISTRICT_KRISH_ESTATE) {
                            col = (g < 7u) ? AF_P3D_PAL_GRASS_DARK : AF_P3D_PAL_GRASS_MID;
                        } else {
                            col = (((wx & 15) == 0) || ((wy & 15) == 0)) ? AF_P3D_PAL_PAVE_SEAM : AF_P3D_PAL_PAVE_MID;
                        }
                    }
                }
                c2 = (uint16_t)((uint16_t)col | ((uint16_t)col << 8));
            }
            row0[hx] = c2;
            row1[hx] = c2;
        }
    }
}

/* Ultra-fast tight column span filler (compiles to 2-instruction ARM loop in IWRAM!) */
static inline void vspan_pair(uint16_t *fb_u16, int32_t hx, int32_t ya, int32_t yb, uint16_t c2) {
    if (ya > yb) return;
    uint16_t *p = &fb_u16[ya * AF_P3D_HALF_W + hx];
    int32_t n = yb - ya + 1;
    while (n >= 4) {
        p[0] = c2;
        p[AF_P3D_HALF_W] = c2;
        p[AF_P3D_HALF_W * 2] = c2;
        p[AF_P3D_HALF_W * 3] = c2;
        p += AF_P3D_HALF_W * 4;
        n -= 4;
    }
    while (n > 0) {
        *p = c2;
        p += AF_P3D_HALF_W;
        n--;
    }
}

/* Band-based zero-multiply building column rasterizer!
 * Computes 8 floor colors ONCE per column and blasts tight unrolled vspan_pair runs! */
static AF_P3D_IWRAM void draw_bldg_column(uint16_t *fb_u16,
                                          int32_t hx,
                                          int32_t yt,
                                          int32_t yb,
                                          int32_t y0,
                                          int32_t y1,
                                          int32_t wh,
                                          uint16_t base2,
                                          uint16_t trim2,
                                          uint16_t gutter2,
                                          uint16_t gdk2,
                                          uint16_t glt2,
                                          uint16_t lit2,
                                          int32_t u_seed,
                                          bool in_win_x) {
    if (y0 > y1) return;
    /* Cornice cap (top 2 px) */
    int32_t c_end = yt + 1;
    if (c_end >= y0) {
        int32_t hi = (c_end < y1) ? c_end : y1;
        vspan_pair(fb_u16, hx, y0, hi, trim2);
        y0 = hi + 1;
        if (y0 > y1) return;
    }
    /* Solid wall column (no windows on this vertical pier) */
    if (!in_win_x || wh < 18) {
        int32_t b_start = yb - 1;
        int32_t wall_end = (b_start - 1 < y1) ? (b_start - 1) : y1;
        if (y0 <= wall_end) vspan_pair(fb_u16, hx, y0, wall_end, base2);
        if (b_start <= y1) {
            int32_t lo = (b_start > y0) ? b_start : y0;
            vspan_pair(fb_u16, hx, lo, y1, gutter2);
        }
        return;
    }

    /* Window column: 6 crisp floors (band 0..5) + dark ground storefront! */
    int32_t store_y = yt + ((wh * 218) >> 8);
    int32_t body_end = (store_y < y1) ? store_y : y1;
    if (y0 <= body_end) {
        /* Solid base fill first? No — write disjoint alternating wall/window bands once (ZERO overdraw!) */
        int32_t cur_y = y0;
        for (int32_t fl = 1; fl <= 6 && cur_y <= body_end; ++fl) {
            int32_t w_top = yt + ((wh * (fl * 32 + 8)) >> 8);
            int32_t w_bot = yt + ((wh * (fl * 32 + 23)) >> 8);
            if (w_top > body_end) break;
            if (w_bot < cur_y) continue;
            if (cur_y < w_top) {
                vspan_pair(fb_u16, hx, cur_y, w_top - 1, base2);
                cur_y = w_top;
            }
            int32_t hi = (w_bot < body_end) ? w_bot : body_end;
            uint8_t h = fast_noise_u8(u_seed, fl);
            uint16_t wc = (h > 196u) ? lit2 : ((((hx + fl) & 1) == 0) ? glt2 : gdk2);
            vspan_pair(fb_u16, hx, cur_y, hi, wc);
            cur_y = hi + 1;
        }
        if (cur_y <= body_end) {
            vspan_pair(fb_u16, hx, cur_y, body_end, base2);
        }
    }
    if (store_y + 1 <= y1) {
        int32_t lo = (store_y + 1 > y0) ? (store_y + 1) : y0;
        vspan_pair(fb_u16, hx, lo, y1, gutter2);
    }
}

/* Detailed 3D vehicle column renderer (windshield, B-pillar, bumper, dual taillights, tires!) */
static void draw_car_column(uint16_t *fb_u16,
                                         int32_t hx,
                                         int32_t yt,
                                         int32_t y0,
                                         int32_t y1,
                                         int32_t wh,
                                         int32_t t_q8,
                                         bool is_rear_or_front,
                                         uint16_t base2,
                                         uint16_t trim2,
                                         uint16_t gdk2,
                                         uint16_t lit2,
                                         uint16_t tire2) {
    int32_t g_end  = yt + ((wh * 88) >> 8);
    int32_t l_beg  = yt + ((wh * 124) >> 8);
    int32_t l_end  = yt + ((wh * 166) >> 8);
    int32_t t_beg  = yt + ((wh * 204) >> 8);
    uint16_t bump2 = (uint16_t)(AF_P3D_PAL_GUTTER | ((uint16_t)AF_P3D_PAL_GUTTER << 8));
    uint16_t plate2 = (uint16_t)(AF_P3D_PAL_HUD_WHITE | ((uint16_t)AF_P3D_PAL_HUD_WHITE << 8));

    bool is_glass = is_rear_or_front ? (t_q8 > 22 && t_q8 < 234)
                                     : ((t_q8 > 24 && t_q8 < 118) || (t_q8 > 138 && t_q8 < 228));
    bool is_lamp  = is_rear_or_front && (t_q8 < 62 || t_q8 > 194);
    bool is_plate = is_rear_or_front && (t_q8 > 106 && t_q8 < 150);

    if (y0 <= g_end) {
        int32_t hi = (g_end < y1) ? g_end : y1;
        vspan_pair(fb_u16, hx, y0, hi, is_glass ? gdk2 : trim2);
        y0 = hi + 1;
    }
    if (y0 <= t_beg - 1 && y0 <= y1) {
        int32_t hi = (t_beg - 1 < y1) ? (t_beg - 1) : y1;
        if (is_lamp || is_plate) {
            if (y0 < l_beg) {
                int32_t m = (l_beg - 1 < hi) ? (l_beg - 1) : hi;
                vspan_pair(fb_u16, hx, y0, m, base2);
                y0 = m + 1;
            }
            if (y0 <= l_end && y0 <= hi) {
                int32_t m = (l_end < hi) ? l_end : hi;
                vspan_pair(fb_u16, hx, y0, m, is_lamp ? lit2 : plate2);
                y0 = m + 1;
            }
        }
        if (y0 <= hi) {
            vspan_pair(fb_u16, hx, y0, hi, base2);
        }
        y0 = hi + 1;
    }
    if (y0 <= y1) {
        vspan_pair(fb_u16, hx, y0, y1, is_rear_or_front ? bump2 : tire2);
    }
}

/* Fast ZERO-READ, ZERO-DIVIDE, FRONT-TO-BACK occluded Mode 4 wall rasterizer! */
static AF_P3D_IWRAM void draw_wall_quad(af_poly3d_fb_t *fb,
                                        af_p3d_pt_t p0,
                                        af_p3d_pt_t p1,
                                        int32_t wall_h,
                                        uint8_t base_col,
                                        uint8_t glass_dk,
                                        uint8_t glass_lt,
                                        uint8_t lit_col,
                                        uint8_t trim_col,
                                        bool is_fogged,
                                        bool has_windows,
                                        bool is_car,
                                        bool is_car_end,
                                        int32_t seed) {
    bool clipped = false;
    if (!af_poly3d_clip_edge_near(&p0, &p1, AF_P3D_NEAR_Z, &clipped)) {
        return;
    }
    if (clipped) fb->walls_clipped++;

    int32_t iz0 = (int32_t)s_invz_q16[(p0.cz < 512) ? p0.cz : 511];
    int32_t iz1 = (int32_t)s_invz_q16[(p1.cz < 512) ? p1.cz : 511];
    int32_t sx0 = AF_P3D_HALF_W + ((p0.cx * AF_P3D_FOCAL * iz0) >> 16);
    int32_t sx1 = AF_P3D_HALF_W + ((p1.cx * AF_P3D_FOCAL * iz1) >> 16);
    if (sx0 == sx1) return;
    if (sx0 > sx1) {
        fb->faces_culled++;
        return;
    }
    if (sx1 < 0 || sx0 >= AF_P3D_W) return;

    int32_t top0 = AF_P3D_HORIZON_Y - (((wall_h - AF_P3D_CAM_H) * AF_P3D_FOCAL * iz0) >> 16);
    int32_t bot0 = AF_P3D_HORIZON_Y + ((AF_P3D_CAM_H * AF_P3D_FOCAL * iz0) >> 16);
    int32_t top1 = AF_P3D_HORIZON_Y - (((wall_h - AF_P3D_CAM_H) * AF_P3D_FOCAL * iz1) >> 16);
    int32_t bot1 = AF_P3D_HORIZON_Y + ((AF_P3D_CAM_H * AF_P3D_FOCAL * iz1) >> 16);

    int32_t span = sx1 - sx0;
    int32_t hx0 = (sx0 < 0) ? 0 : (sx0 >> 1);
    int32_t hx1 = (sx1 >= AF_P3D_W) ? (AF_P3D_HALF_W - 1) : (sx1 >> 1);
    int32_t inv_span_q16 = (span < 512) ? (int32_t)s_invz_q16[span] : (int32_t)(65536 / span);
    int32_t z_avg = (p0.cz + p1.cz) >> 1;

    uint16_t base2   = (uint16_t)((uint16_t)base_col | ((uint16_t)base_col << 8));
    uint16_t trim2   = (uint16_t)((uint16_t)trim_col | ((uint16_t)trim_col << 8));
    uint16_t gdk2    = (uint16_t)((uint16_t)glass_dk | ((uint16_t)glass_dk << 8));
    uint16_t glt2    = (uint16_t)((uint16_t)glass_lt | ((uint16_t)glass_lt << 8));
    uint16_t lit2    = (uint16_t)((uint16_t)lit_col  | ((uint16_t)lit_col  << 8));
    uint16_t gutter2 = (uint16_t)(AF_P3D_PAL_GUTTER  | ((uint16_t)AF_P3D_PAL_GUTTER << 8));
    uint16_t fog_t2  = (uint16_t)((AF_P3D_PAL_FOG_BASE + 5u) | ((AF_P3D_PAL_FOG_BASE + 5u) << 8));
    uint16_t fog_b2  = (uint16_t)((AF_P3D_PAL_FOG_BASE + 3u) | ((AF_P3D_PAL_FOG_BASE + 3u) << 8));
    uint16_t tire2   = (uint16_t)(AF_P3D_PAL_CAR_TIRE | ((uint16_t)AF_P3D_PAL_CAR_TIRE << 8));

    fb->faces_drawn++;
    for (int32_t hx = hx0; hx <= hx1; ++hx) {
        if (is_car && z_avg >= s_col_z[hx]) continue;
        int32_t x = hx << 1;
        int32_t t_q8 = ((x - sx0) * inv_span_q16) >> 8;
        if (t_q8 < 0) t_q8 = 0;
        if (t_q8 > 255) t_q8 = 255;

        int32_t yt = top0 + (((top1 - top0) * t_q8) >> 8);
        int32_t yb = bot0 + (((bot1 - bot0) * t_q8) >> 8);
        int32_t wh = yb - yt;
        if (wh <= 0) continue;

        int32_t y0 = (yt < 0) ? 0 : yt;
        int32_t y1 = (yb >= AF_P3D_H) ? (AF_P3D_H - 1) : yb;

        if (!is_car) {
            int32_t occ = s_col_top[hx];
            if (y0 >= occ) continue;
            if (y1 >= occ) y1 = occ - 1;
            if (y0 < occ) s_col_top[hx] = (int16_t)y0;
            if (z_avg < s_col_z[hx]) s_col_z[hx] = (int16_t)z_avg;
        }

        if (is_fogged) {
            if (y0 <= yt + 1) {
                int32_t hi = (yt + 1 < y1) ? (yt + 1) : y1;
                vspan_pair(fb->fb_u16, hx, y0, hi, fog_t2);
                y0 = hi + 1;
            }
            if (y0 <= y1) vspan_pair(fb->fb_u16, hx, y0, y1, fog_b2);
            continue;
        }

        if (is_car) {
            draw_car_column(fb->fb_u16, hx, yt, y0, y1, wh, t_q8, is_car_end, base2, trim2, gdk2, lit2, tire2);
            continue;
        }

        bool in_win_x = has_windows && ((t_q8 & 31) >= 7 && (t_q8 & 31) <= 24);
        draw_bldg_column(fb->fb_u16, hx, yt, yb, y0, y1, wh, base2, trim2, gutter2, gdk2, glt2, lit2,
                         (t_q8 >> 5) + seed, in_win_x);
    }
}

/* Solid top roof cap for convex 4-corner 3D traffic vehicles (occluded by s_col_z!) */
static void draw_roof_cap_quad(uint16_t *fb_u16,
                                            const af_p3d_pt_t p[4],
                                            int32_t roof_h,
                                            uint8_t col_roof) {
    int32_t sx[4], sy[4];
    int32_t ymin = AF_P3D_H, ymax = -1;
    int32_t z_avg = 0;
    for (int i = 0; i < 4; ++i) {
        if (p[i].cz < AF_P3D_NEAR_Z) return;
        z_avg += p[i].cz;
        int32_t iz = (int32_t)s_invz_q16[(p[i].cz < 512) ? p[i].cz : 511];
        sx[i] = AF_P3D_HALF_W + ((p[i].cx * AF_P3D_FOCAL * iz) >> 16);
        sy[i] = AF_P3D_HORIZON_Y - (((roof_h - AF_P3D_CAM_H) * AF_P3D_FOCAL * iz) >> 16);
        if (sy[i] < ymin) ymin = sy[i];
        if (sy[i] > ymax) ymax = sy[i];
    }
    z_avg >>= 2;
    if (ymin >= AF_P3D_H || ymax < 0 || ymax <= ymin) return;
    if (ymin < 0) ymin = 0;
    if (ymax >= AF_P3D_H) ymax = AF_P3D_H - 1;

    uint16_t c2 = (uint16_t)((uint16_t)col_roof | ((uint16_t)col_roof << 8));
    for (int32_t y = ymin; y <= ymax; ++y) {
        int32_t lx = AF_P3D_W, rx = -1;
        for (int e = 0; e < 4; ++e) {
            int n = (e + 1) & 3;
            int32_t y0 = sy[e], y1 = sy[n];
            if ((y0 <= y && y1 > y) || (y1 <= y && y0 > y)) {
                int32_t dy = y1 - y0;
                int32_t ix = sx[e] + (((sx[n] - sx[e]) * (y - y0)) / dy);
                if (ix < lx) lx = ix;
                if (ix > rx) rx = ix;
            }
        }
        if (lx > rx) continue;
        int32_t hx0 = (lx < 0) ? 0 : (lx >> 1);
        int32_t hx1 = (rx >= AF_P3D_W) ? (AF_P3D_HALF_W - 1) : (rx >> 1);
        uint16_t *row = &fb_u16[y * AF_P3D_HALF_W];
        for (int32_t hx = hx0; hx <= hx1; ++hx) {
            if (z_avg < s_col_z[hx]) row[hx] = c2;
        }
    }
}

typedef struct {
    int32_t wx0, wy0, wx1, wy1;
    int32_t h;
    int32_t dist_sq;
    uint8_t dist_id;
    uint8_t kind; /* 0=building, 1=car */
    uint8_t col_override;
    int32_t seed;
} p3d_prim_t;

static void draw_3d_box(af_poly3d_fb_t *fb,
                        const p3d_prim_t *pr,
                        int32_t cam_x,
                        int32_t cam_y,
                        int32_t fx,
                        int32_t fy) {
    int32_t rx = -fy;
    int32_t ry = fx;

    int32_t wx[4] = { pr->wx0, pr->wx1, pr->wx1, pr->wx0 };
    int32_t wy[4] = { pr->wy0, pr->wy0, pr->wy1, pr->wy1 };
    af_p3d_pt_t p[4];
    for (int i = 0; i < 4; ++i) {
        int32_t dx = wx[i] - cam_x;
        int32_t dy = wy[i] - cam_y;
        p[i].cx = (dx * rx + dy * ry) >> 8;
        p[i].cz = (dx * fx + dy * fy) >> 8;
    }

    bool fogged = (pr->dist_sq > (220 * 220));
    bool is_car = (pr->kind == 1u);
    uint8_t pb = (uint8_t)(AF_P3D_PAL_DIST_BASE + (pr->dist_id % AF_DISTRICT_COUNT) * 8u);
    uint8_t col_front = is_car ? pr->col_override : (uint8_t)(pb + 2u);
    uint8_t col_side  = is_car ? AF_P3D_PAL_CAR_SHADE : (uint8_t)(pb + 0u);
    uint8_t glass_dk  = is_car ? AF_P3D_PAL_CAR_GLASS : (uint8_t)(pb + 5u);
    uint8_t glass_lt  = (uint8_t)(pb + 6u);
    uint8_t lit_col   = is_car ? AF_P3D_PAL_CAR_TAIL : (uint8_t)(pb + 7u);
    uint8_t trim_col  = is_car ? pr->col_override : (uint8_t)(pb + 4u);
    bool win = !is_car;

    draw_wall_quad(fb, p[1], p[0], pr->h, col_front, glass_dk, glass_lt, lit_col, trim_col, fogged, win, is_car, true,  pr->seed + 0);
    draw_wall_quad(fb, p[2], p[1], pr->h, col_side,  glass_dk, glass_lt, lit_col, trim_col, fogged, win, is_car, false, pr->seed + 3);
    draw_wall_quad(fb, p[3], p[2], pr->h, col_front, glass_dk, glass_lt, lit_col, trim_col, fogged, win, is_car, true,  pr->seed + 7);
    draw_wall_quad(fb, p[0], p[3], pr->h, col_side,  glass_dk, glass_lt, lit_col, trim_col, fogged, win, is_car, false, pr->seed + 11);

    /* Solid painted roof cap whenever camera sits above the box (+ yellow taxi roof sign!) */
    if (pr->h < AF_P3D_CAM_H) {
        draw_roof_cap_quad(fb->fb_u16, p, pr->h, trim_col);
        if (is_car && pr->col_override == AF_P3D_PAL_CAR_TAXI) {
            af_p3d_pt_t sign[4];
            for (int i = 0; i < 4; ++i) {
                sign[i].cx = (p[i].cx * 3 + (p[(i + 2) & 3].cx)) >> 2;
                sign[i].cz = (p[i].cz * 3 + (p[(i + 2) & 3].cz)) >> 2;
            }
            draw_roof_cap_quad(fb->fb_u16, sign, pr->h + 2, AF_P3D_PAL_HUD_WHITE);
        }
    }
}

static void draw_radar_minimap(uint16_t *fb_u16, const af_persp_vehicle_t *pl) {
    int32_t px = AF_FIXED_TO_INT(pl->x);
    int32_t py = AF_FIXED_TO_INT(pl->y);
    uint32_t key = (((uint32_t)(px >> 4) & 0x3FFu) << 15) |
                   (((uint32_t)(py >> 4) & 0x3FFu) << 5)  |
                   ((uint32_t)(pl->yaw >> 3) & 0x1Fu);

    const int32_t cx = 216, cy = 22, r_out = 19, r_in = 17;
    if (key != s_radar_key) {
        const int32_t scale_px = 24;
        int32_t fx = af_persp_cos_q8(pl->yaw);
        int32_t fy = af_persp_sin_q8(pl->yaw);
        int32_t rx = -fy, ry = fx;

        for (int32_t dy = -r_out; dy <= r_out; ++dy) {
            for (int32_t dx = -r_out; dx <= r_out; ++dx) {
                int32_t d2 = dx * dx + dy * dy;
                if (d2 > r_out * r_out) {
                    s_radar_cache[20 + dy][20 + dx] = 0u;
                    continue;
                }
                uint8_t col;
                if (d2 >= r_in * r_in) {
                    col = (d2 >= (r_out - 1) * (r_out - 1)) ? AF_P3D_PAL_HUD_DARK :
                          ((dx + dy < 0) ? AF_P3D_PAL_HUD_BEVEL : AF_P3D_PAL_HUD_SHADOW);
                } else {
                    int32_t wx = px + (((dx * rx - dy * fx) * scale_px) >> 8);
                    int32_t wy = py + (((dx * ry - dy * fy) * scale_px) >> 8);
                    col = AF_P3D_PAL_HUD_OCEAN;
                    if ((uint32_t)wx < (uint32_t)AF_CITY_WORLD_W && (uint32_t)wy < (uint32_t)AF_CITY_WORLD_H) {
                        int32_t gcx = wx >> 7, gcy = wy >> 7;
                        uint8_t fl = s_chunk_flags[gcy][gcx];
                        if (!(fl & AF_CF_WATER)) {
                            uint8_t d = fl & AF_CF_DIST_MASK;
                            col = (d == AF_DISTRICT_KRISH_ESTATE) ? AF_P3D_PAL_HUD_FOREST :
                                  (d == AF_DISTRICT_BEACH ? AF_P3D_PAL_HUD_SAND : AF_P3D_PAL_HUD_BLOCK);
                            if (fl & AF_CF_ROAD) {
                                int32_t lx = (wx & 127) >> 3, ly = (wy & 127) >> 3;
                                uint8_t ns = s_chunk_ns_span[gcy][gcx];
                                uint8_t ew = s_chunk_ew_span[gcy][gcx];
                                if (((fl & AF_CF_OPEN_NS) && lx >= (int32_t)(ns & 15) - 1 && lx <= (int32_t)(ns >> 4) + 1) ||
                                    ((fl & AF_CF_OPEN_EW) && ly >= (int32_t)(ew & 15) - 1 && ly <= (int32_t)(ew >> 4) + 1)) {
                                    col = AF_P3D_PAL_HUD_ROAD;
                                }
                            }
                        }
                    }
                }
                s_radar_cache[20 + dy][20 + dx] = col;
            }
        }
        s_radar_key = key;
    }

    for (int32_t dy = -r_out; dy <= r_out; ++dy) {
        int32_t sy = cy + dy;
        for (int32_t dx = -r_out; dx <= r_out; dx += 2) {
            uint8_t c0 = s_radar_cache[20 + dy][20 + dx];
            uint8_t c1 = (dx + 1 <= r_out) ? s_radar_cache[20 + dy][20 + dx + 1] : 0u;
            int32_t sx = cx + dx;
            if (c0 && c1) {
                fb_u16[sy * AF_P3D_HALF_W + (sx >> 1)] = (uint16_t)((uint16_t)c0 | ((uint16_t)c1 << 8));
            } else if (c0) {
                pset_px(fb_u16, sx, sy, c0);
            } else if (c1) {
                pset_px(fb_u16, sx + 1, sy, c1);
            }
        }
    }

    int32_t fx = af_persp_cos_q8(pl->yaw);
    int32_t fy = af_persp_sin_q8(pl->yaw);
    int32_t ry = fx;
    int32_t nx = cx + ((-ry * 18) >> 8);
    int32_t ny = cy - ((-fy * 18) >> 8);
    hspan_u16(fb_u16, ny, nx - 1, nx + 1, AF_P3D_PAL_HUD_RED);
    pset_px(fb_u16, nx, ny - 1, AF_P3D_PAL_HUD_RED);
    pset_px(fb_u16, nx, ny + 1, AF_P3D_PAL_HUD_RED);

    pset_px(fb_u16, cx, cy - 3, AF_P3D_PAL_HUD_GOLD);
    hspan_u16(fb_u16, cy - 2, cx - 1, cx + 1, AF_P3D_PAL_HUD_WHITE);
    hspan_u16(fb_u16, cy - 1, cx - 2, cx + 2, AF_P3D_PAL_HUD_GOLD);
}

static void draw_speedo_and_bar(uint16_t *fb_u16, const af_persp_vehicle_t *pl, uint16_t visited_mask) {
    uint8_t visited = 0;
    for (int i = 0; i < AF_DISTRICT_COUNT; ++i) {
        if (visited_mask & (1u << i)) visited++;
    }
    int32_t fill = (visited * 60) / AF_DISTRICT_COUNT;
    hspan_u16(fb_u16, 4, 4, 65, AF_P3D_PAL_HUD_BEVEL);
    hspan_u16(fb_u16, 10, 4, 65, AF_P3D_PAL_HUD_SHADOW);
    for (int32_t y = 5; y <= 9; ++y) {
        hspan_u16(fb_u16, y, 4, 65, AF_P3D_PAL_HUD_DARK);
        if (fill > 0) {
            hspan_u16(fb_u16, y, 5, 4 + fill, (y == 5) ? AF_P3D_PAL_HUD_GREENHI : AF_P3D_PAL_HUD_GREEN);
        }
        pset_px(fb_u16, 4, y, AF_P3D_PAL_HUD_BEVEL);
        pset_px(fb_u16, 65, y, AF_P3D_PAL_HUD_SHADOW);
    }

    const int32_t cx = 216, cy = 138, r_out = 18;
    for (int32_t dy = -r_out; dy <= r_out; ++dy) {
        int32_t sy = cy + dy;
        for (int32_t dx = -r_out; dx <= r_out; dx += 2) {
            uint8_t c0 = s_speedo_base[20 + dy][20 + dx];
            uint8_t c1 = (dx + 1 <= r_out) ? s_speedo_base[20 + dy][20 + dx + 1] : 0u;
            int32_t sx = cx + dx;
            if (c0 && c1) {
                fb_u16[sy * AF_P3D_HALF_W + (sx >> 1)] = (uint16_t)((uint16_t)c0 | ((uint16_t)c1 << 8));
            } else if (c0) {
                pset_px(fb_u16, sx, sy, c0);
            } else if (c1) {
                pset_px(fb_u16, sx + 1, sy, c1);
            }
        }
    }
    int32_t mag = (pl->speed_q8 >= 0) ? pl->speed_q8 : -pl->speed_q8;
    if (mag > AF_PERSP_MAX_SPEED_Q8) mag = AF_PERSP_MAX_SPEED_Q8;
    uint8_t na = (uint8_t)(104 + (mag * 144) / AF_PERSP_MAX_SPEED_Q8);
    int32_t vx = af_persp_cos_q8(na), vy = af_persp_sin_q8(na);
    for (int32_t k = 0; k <= 12; ++k) {
        pset_px(fb_u16, cx + ((vx * k) >> 8), cy + ((vy * k) >> 8), AF_P3D_PAL_HUD_RED);
    }
    pset_px(fb_u16, cx, cy, AF_P3D_PAL_HUD_WHITE);
}

static void draw_debug_map_full(uint16_t *fb_u16, const af_persp_vehicle_t *pl) {
    uint16_t bg = (uint16_t)(AF_P3D_PAL_HUD_DARK | ((uint16_t)AF_P3D_PAL_HUD_DARK << 8));
    for (int32_t i = 0; i < AF_P3D_HALF_W * AF_P3D_H; ++i) fb_u16[i] = bg;

    const int32_t ox = 48, oy = 26;
    for (int32_t cy = 0; cy < AF_CITY_CHUNKS_Y; ++cy) {
        for (int32_t cx = 0; cx < AF_CITY_CHUNKS_X; ++cx) {
            uint8_t col = af_city_chunk_is_water(cx, cy)
                              ? AF_P3D_PAL_HUD_OCEAN
                              : (uint8_t)(AF_P3D_PAL_DIST_BASE + (uint8_t)af_city_district_at_chunk(cx, cy) * 8u + 2u);
            if (af_city_chunk_is_road(cx, cy)) {
                col = af_city_chunk_is_major_road(cx, cy) ? AF_P3D_PAL_HUD_WHITE : AF_P3D_PAL_HUD_BEVEL;
            }
            int32_t px0 = ox + cx * 3, py0 = oy + cy * 3;
            for (int32_t dy = 0; dy < 3; ++dy) {
                hspan_u16(fb_u16, py0 + dy, px0, px0 + 2, col);
            }
        }
    }
    for (uint16_t i = 0; i < af_city_landmark_count(); ++i) {
        const af_landmark_t *lm = af_city_landmark_get(i);
        if (!lm) continue;
        uint8_t mc = (lm->tag == AF_INTERIOR_ACCESSIBLE) ? AF_P3D_PAL_HUD_GREEN :
                     ((lm->tag == AF_INTERIOR_MISSION_ONLY) ? AF_P3D_PAL_HUD_GOLD : AF_P3D_PAL_HUD_RED);
        int32_t lx = ox + lm->cx * 3, ly = oy + lm->cy * 3;
        hspan_u16(fb_u16, ly, lx, lx + 2, mc);
        hspan_u16(fb_u16, ly + 1, lx, lx + 2, mc);
    }
    int32_t dx = ox + ((AF_FIXED_TO_INT(pl->x) * 3) >> 7);
    int32_t dy = oy + ((AF_FIXED_TO_INT(pl->y) * 3) >> 7);
    hspan_u16(fb_u16, dy - 1, dx - 1, dx + 1, AF_P3D_PAL_HUD_CYAN);
    hspan_u16(fb_u16, dy,     dx - 1, dx + 1, AF_P3D_PAL_HUD_WHITE);
    hspan_u16(fb_u16, dy + 1, dx - 1, dx + 1, AF_P3D_PAL_HUD_CYAN);
}

static AF_P3D_EWRAM p3d_prim_t s_p3d_prims[AF_P3D_MAX_PRIMS];

bool af_poly3d_render_frame(af_poly3d_fb_t *fb,
                            const af_persp_vehicle_t *player,
                            const af_street_life_t *life,
                            uint16_t visited_mask,
                            bool show_debug_map) {
    if (!fb || !fb->fb_u16 || !player) {
        return false;
    }
    ensure_luts();
    fb->faces_drawn   = 0;
    fb->faces_culled  = 0;
    fb->walls_clipped = 0;
    fb->frame_tick++;

    if (show_debug_map) {
        draw_debug_map_full(fb->fb_u16, player);
        return true;
    }

    int32_t cam_x = 0, cam_y = 0;
    af_persp_camera_eye(player, &cam_x, &cam_y);
    uint8_t cyaw = (player->cam_yaw_q8 != 0u || player->yaw == 0u)
                       ? (uint8_t)(player->cam_yaw_q8 >> 8)
                       : player->yaw;
    int32_t fx = af_persp_cos_q8(cyaw);
    int32_t fy = af_persp_sin_q8(cyaw);
    int32_t pl_x = AF_FIXED_TO_INT(player->x);
    int32_t pl_y = AF_FIXED_TO_INT(player->y);
    af_district_t cur_dist = af_city_district_at_px(pl_x, pl_y);

    uint16_t v0 = AF_P3D_VCOUNT;
    draw_sky_and_horizon(fb->fb_u16, cyaw, cur_dist);
    uint16_t v1 = AF_P3D_VCOUNT;
    draw_ground_plane(fb->fb_u16, cam_x, cam_y, fx, fy, player->tick);
    uint16_t v2 = AF_P3D_VCOUNT;

    p3d_prim_t *prims = s_p3d_prims;
    uint16_t np = 0u;
    int32_t bcx = pl_x >> 7;
    int32_t bcy = pl_y >> 7;

    for (int32_t dy = -2; dy <= 2 && np < AF_P3D_MAX_PRIMS; ++dy) {
        int32_t gcy = bcy + dy;
        if (gcy < 0 || gcy >= AF_CITY_CHUNKS_Y) continue;
        for (int32_t dx = -2; dx <= 2 && np < AF_P3D_MAX_PRIMS; ++dx) {
            int32_t gcx = bcx + dx;
            if (gcx < 0 || gcx >= AF_CITY_CHUNKS_X) continue;
            uint8_t fl = s_chunk_flags[gcy][gcx];
            if (fl & AF_CF_WATER) continue;

            int32_t cxw = gcx * 128 + 64;
            int32_t cyw = gcy * 128 + 64;
            int32_t fwd = (((cxw - cam_x) * fx + (cyw - cam_y) * fy) >> 8);
            if (fwd < -60 || fwd > AF_P3D_FAR_Z + 40) continue;

            af_district_t d = (af_district_t)(fl & AF_CF_DIST_MASK);
            int32_t base_h = (d == AF_DISTRICT_DOWNTOWN) ? 62 :
                             (d == AF_DISTRICT_HOSPITAL ? 54 :
                             (d == AF_DISTRICT_OLD_ASHFALL ? 46 :
                             (d == AF_DISTRICT_BEACH ? 30 : 38)));

            if (fl & AF_CF_ROAD) {
                static const int8_t k_cx[4] = { 4, 96,  4, 96 };
                static const int8_t k_cy[4] = { 4,  4, 96, 96 };
                int start_s = (dx + dy) & 1;
                for (int s = 0; s < 2 && np < AF_P3D_MAX_PRIMS; ++s) {
                    int corner = (start_s + s * 2) & 3;
                    int32_t bx0 = gcx * 128 + k_cx[corner];
                    int32_t by0 = gcy * 128 + k_cy[corner];
                    int32_t bw  = 28, bh = 28;
                    int32_t dxp = (bx0 + 14) - cam_x;
                    int32_t dyp = (by0 + 14) - cam_y;
                    prims[np].wx0 = bx0;
                    prims[np].wy0 = by0;
                    prims[np].wx1 = bx0 + bw;
                    prims[np].wy1 = by0 + bh;
                    prims[np].h   = base_h + ((fast_noise_u8(gcx + corner, gcy) & 15) - 6);
                    prims[np].dist_sq = dxp * dxp + dyp * dyp;
                    prims[np].dist_id = (uint8_t)d;
                    prims[np].kind    = 0u;
                    prims[np].col_override = 0u;
                    prims[np].seed    = gcx * 17 + gcy * 31 + corner * 5;
                    np++;
                }
            } else {
                int32_t bx0 = gcx * 128 + 16;
                int32_t by0 = gcy * 128 + 16;
                int32_t dxp = (bx0 + 48) - cam_x;
                int32_t dyp = (by0 + 48) - cam_y;
                prims[np].wx0 = bx0;
                prims[np].wy0 = by0;
                prims[np].wx1 = bx0 + 96;
                prims[np].wy1 = by0 + 96;
                prims[np].h   = base_h + 10 + (fast_noise_u8(gcx, gcy) & 15);
                prims[np].dist_sq = dxp * dxp + dyp * dyp;
                prims[np].dist_id = (uint8_t)d;
                prims[np].kind    = 0u;
                prims[np].col_override = 0u;
                prims[np].seed    = gcx * 13 + gcy * 29;
                np++;
            }
        }
    }

    if (life) {
        for (uint32_t i = 0; i < AF_STREET_TRAFFIC_COUNT && np < AF_P3D_MAX_PRIMS; ++i) {
            if (!life->cars[i].active) continue;
            int32_t tx = AF_FIXED_TO_INT(life->cars[i].x);
            int32_t ty = AF_FIXED_TO_INT(life->cars[i].y);
            int32_t dxp = tx - cam_x, dyp = ty - cam_y;
            int32_t fwd = (dxp * fx + dyp * fy) >> 8;
            if (fwd < 52 || fwd > AF_P3D_FAR_Z) continue; /* never clip player OAM coupe! */
            int32_t d2 = dxp * dxp + dyp * dyp;
            prims[np].wx0 = tx - 7;
            prims[np].wy0 = ty - 11;
            prims[np].wx1 = tx + 7;
            prims[np].wy1 = ty + 11;
            prims[np].h   = (life->cars[i].variant == 2u) ? 14 : 9;
            prims[np].dist_sq = d2;
            prims[np].dist_id = (uint8_t)cur_dist;
            prims[np].kind    = 1u;
            prims[np].col_override = (life->cars[i].variant == 0u) ? AF_P3D_PAL_CAR_TAXI :
                                     ((life->cars[i].variant == 1u) ? AF_P3D_PAL_CAR_SEDAN : AF_P3D_PAL_CAR_VAN);
            prims[np].seed = (int32_t)i;
            np++;
        }
    }

    /* Reset 1D column occlusion buffer (zero overdraw on front-to-back buildings!) */
    for (int32_t hx = 0; hx < AF_P3D_HALF_W; ++hx) {
        s_col_top[hx] = AF_P3D_H;
        s_col_z[hx]   = 32767;
    }

    /* Sort NEAREST-FIRST (ascending dist_sq) so closer buildings occlude farther ones! */
    for (uint16_t i = 1; i < np; ++i) {
        p3d_prim_t key = prims[i];
        int32_t j = (int32_t)i - 1;
        while (j >= 0 && prims[j].dist_sq > key.dist_sq) {
            prims[j + 1] = prims[j];
            j--;
        }
        prims[j + 1] = key;
    }

    /* Pass A: Buildings nearest-first (populates s_col_top & s_col_z, ZERO overdraw!) */
    for (uint16_t i = 0; i < np; ++i) {
        if (prims[i].kind == 0u) {
            draw_3d_box(fb, &prims[i], cam_x, cam_y, fx, fy);
        }
    }
    /* Pass B: Traffic cars farthest-first (occluded accurately by s_col_z!) */
    for (int32_t i = (int32_t)np - 1; i >= 0; --i) {
        if (prims[i].kind == 1u) {
            draw_3d_box(fb, &prims[i], cam_x, cam_y, fx, fy);
        }
    }
    uint16_t v3 = AF_P3D_VCOUNT;

    draw_radar_minimap(fb->fb_u16, player);
    draw_speedo_and_bar(fb->fb_u16, player, visited_mask);
    uint16_t v4 = AF_P3D_VCOUNT;

    fb->prof_sky_vb  = (uint16_t)((v1 >= v0) ? (uint32_t)(v1 - v0) : (228u - v0 + v1));
    fb->prof_gnd_vb  = (uint16_t)((v2 >= v1) ? (uint32_t)(v2 - v1) : (228u - v1 + v2));
    fb->prof_wall_vb = (uint16_t)((v3 >= v2) ? (uint32_t)(v3 - v2) : (228u - v2 + v3));
    fb->prof_hud_vb  = (uint16_t)((v4 >= v3) ? (uint32_t)(v4 - v3) : (228u - v3 + v4));
    return true;
}
