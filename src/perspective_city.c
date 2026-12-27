#include "perspective_city.h"
#include "road_tile_kit.h"
#include <stddef.h>
#include <string.h>

#ifndef ASHFALL_HOST_BUILD
#define AF_IWRAM_FN __attribute__((section(".iwram"), target("arm"), long_call))
#define AF_EWRAM_BSS __attribute__((section(".sbss")))
#else
#define AF_IWRAM_FN
#define AF_EWRAM_BSS
#endif

/* Q8 sine LUT for 256-unit circle (0=East/+X, 64=South/+Y, 128=West/-X, 192=North/-Y) */
static const int16_t s_sin256[256] = {
       0,    6,   13,   19,   25,   31,   38,   44,   50,   56,   62,   68,   74,   80,   86,   92,
      98,  104,  109,  115,  121,  126,  132,  137,  142,  147,  152,  157,  162,  167,  172,  177,
     181,  185,  190,  194,  198,  202,  206,  209,  213,  216,  220,  223,  226,  229,  231,  234,
     237,  239,  241,  243,  245,  247,  248,  250,  251,  252,  253,  254,  255,  255,  256,  256,
     256,  256,  256,  255,  255,  254,  253,  252,  251,  250,  248,  247,  245,  243,  241,  239,
     237,  234,  231,  229,  226,  223,  220,  216,  213,  209,  206,  202,  198,  194,  190,  185,
     181,  177,  172,  167,  162,  157,  152,  147,  142,  137,  132,  126,  121,  115,  109,  104,
      98,   92,   86,   80,   74,   68,   62,   56,   50,   44,   38,   31,   25,   19,   13,    6,
       0,   -6,  -13,  -19,  -25,  -31,  -38,  -44,  -50,  -56,  -62,  -68,  -74,  -80,  -86,  -92,
     -98, -104, -109, -115, -121, -126, -132, -137, -142, -147, -152, -157, -162, -167, -172, -177,
    -181, -185, -190, -194, -198, -202, -206, -209, -213, -216, -220, -223, -226, -229, -231, -234,
    -237, -239, -241, -243, -245, -247, -248, -250, -251, -252, -253, -254, -255, -255, -256, -256,
    -256, -256, -256, -255, -255, -254, -253, -252, -251, -250, -248, -247, -245, -243, -241, -239,
    -237, -234, -231, -229, -226, -223, -220, -216, -213, -209, -206, -202, -198, -194, -190, -185,
    -181, -177, -172, -167, -162, -157, -152, -147, -142, -137, -132, -126, -121, -115, -109, -104,
     -98,  -92,  -86,  -80,  -74,  -68,  -62,  -56,  -50,  -44,  -38,  -31,  -25,  -19,  -13,   -6
};

static inline int32_t clamp_i32(int32_t v, int32_t lo, int32_t hi) {
    if (v < lo) return lo;
    if (v > hi) return hi;
    return v;
}

static inline int32_t sin_q8_fine(uint16_t yaw_q8) {
    uint8_t i0   = (uint8_t)(yaw_q8 >> 8);
    uint8_t i1   = (uint8_t)(i0 + 1u);
    int32_t frac = (int32_t)(yaw_q8 & 0xFFu);
    int32_t v0   = (int32_t)s_sin256[i0];
    int32_t v1   = (int32_t)s_sin256[i1];
    return v0 + (((v1 - v0) * frac) >> 8);
}

static inline int32_t cos_q8_fine(uint16_t yaw_q8) {
    return sin_q8_fine((uint16_t)(yaw_q8 + (64u << 8)));
}

int32_t af_persp_cos_q8(uint8_t yaw) {
    return (int32_t)s_sin256[(uint8_t)(yaw + 64u)];
}

int32_t af_persp_sin_q8(uint8_t yaw) {
    return (int32_t)s_sin256[yaw];
}

bool af_persp_vehicle_init(af_persp_vehicle_t *v, int32_t world_x, int32_t world_y, uint8_t yaw) {
    if (!v || world_x < 0 || world_y < 0 || world_x >= AF_CITY_WORLD_W || world_y >= AF_CITY_WORLD_H) {
        return false;
    }
    v->x            = AF_INT_TO_FIXED(world_x);
    v->y            = AF_INT_TO_FIXED(world_y);
    v->yaw          = yaw;
    v->steer        = 0;
    v->speed_q8     = 0;
    v->rain_enabled = true;
    v->tick         = 0;
    v->yaw_q8       = (uint16_t)((uint16_t)yaw << 8);
    v->cam_yaw_q8   = v->yaw_q8;
    v->steer_ticks  = 0;
    v->lean_px      = 0;
    v->vel_yaw_q8   = v->yaw_q8;
    v->offroad      = 0;
    return true;
}

static const uint16_t s_inv_z_q16[281] = {
    0, 65535, 32768, 21845, 16384, 13107, 10923, 9362, 8192, 7282, 6554, 5958, 5461, 5041, 4681, 4369,
    4096, 3855, 3641, 3449, 3277, 3121, 2979, 2849, 2731, 2621, 2521, 2427, 2341, 2260, 2185, 2114,
    2048, 1986, 1928, 1872, 1820, 1771, 1725, 1680, 1638, 1598, 1560, 1524, 1489, 1456, 1425, 1394,
    1365, 1337, 1311, 1285, 1260, 1237, 1214, 1192, 1170, 1150, 1130, 1111, 1092, 1074, 1057, 1040,
    1024, 1008, 993, 978, 964, 950, 936, 923, 910, 898, 886, 874, 862, 851, 840, 830,
    819, 809, 799, 790, 780, 771, 762, 753, 745, 736, 728, 720, 712, 705, 697, 690,
    683, 676, 669, 662, 655, 649, 643, 636, 630, 624, 618, 612, 607, 601, 596, 590,
    585, 580, 575, 570, 565, 560, 555, 551, 546, 542, 537, 533, 529, 524, 520, 516,
    512, 508, 504, 500, 496, 493, 489, 485, 482, 478, 475, 471, 468, 465, 462, 458,
    455, 452, 449, 446, 443, 440, 437, 434, 431, 428, 426, 423, 420, 417, 415, 412,
    410, 407, 405, 402, 400, 397, 395, 392, 390, 388, 386, 383, 381, 379, 377, 374,
    372, 370, 368, 366, 364, 362, 360, 358, 356, 354, 352, 350, 349, 347, 345, 343,
    341, 340, 338, 336, 334, 333, 331, 329, 328, 326, 324, 323, 321, 320, 318, 317,
    315, 314, 312, 311, 309, 308, 306, 305, 303, 302, 301, 299, 298, 297, 295, 294,
    293, 291, 290, 289, 287, 286, 285, 284, 282, 281, 280, 279, 278, 277, 275, 274,
    273, 272, 271, 270, 269, 268, 266, 265, 264, 263, 262, 261, 260, 259, 258, 257,
    256, 255, 254, 253, 252, 251, 250, 249, 248, 247, 246, 245, 245, 244, 243, 242,
    241, 240, 239, 238, 237, 237, 236, 235, 234
};

typedef struct {
    int32_t             wx;
    int32_t             wy;
    af_billboard_kind_t kind;
    int8_t              half_w;
    int8_t              half_h;
} af_prop_slot_t;

static AF_IWRAM_FN void district_prop_trio(af_district_t d, int32_t cx, int32_t cy,
                               af_billboard_kind_t *out_primary,
                               af_billboard_kind_t *out_secondary,
                               af_billboard_kind_t *out_curb) {
    switch (d) {
    case AF_DISTRICT_OLD_ASHFALL:
        *out_primary   = AF_BILLBOARD_BRICK;
        *out_secondary = ((cx + cy) & 1) ? AF_BILLBOARD_HOUSE : AF_BILLBOARD_BRICK;
        *out_curb      = AF_BILLBOARD_LAMP;
        break;
    case AF_DISTRICT_RESIDENTIAL:
        *out_primary   = AF_BILLBOARD_HOUSE;
        *out_secondary = AF_BILLBOARD_TREE;
        *out_curb      = AF_BILLBOARD_LAMP;
        break;
    case AF_DISTRICT_KRISH_ESTATE:
        *out_primary   = ((cx + cy) & 1) ? AF_BILLBOARD_HOUSE : AF_BILLBOARD_PINE;
        *out_secondary = AF_BILLBOARD_PINE;
        *out_curb      = AF_BILLBOARD_LAMP;
        break;
    case AF_DISTRICT_INDUSTRIAL:
        *out_primary   = AF_BILLBOARD_SMOKESTACK;
        *out_secondary = AF_BILLBOARD_CRANE;
        *out_curb      = AF_BILLBOARD_BEACON;
        break;
    case AF_DISTRICT_COMMERCIAL_PORT:
        *out_primary   = AF_BILLBOARD_CRANE;
        *out_secondary = AF_BILLBOARD_CONTAINER;
        *out_curb      = AF_BILLBOARD_BEACON;
        break;
    case AF_DISTRICT_BEACH:
        *out_primary   = AF_BILLBOARD_PALM;
        *out_secondary = ((cx + cy) & 1) ? AF_BILLBOARD_PALM : AF_BILLBOARD_BEACON;
        *out_curb      = AF_BILLBOARD_LAMP;
        break;
    case AF_DISTRICT_HOSPITAL:
        *out_primary   = AF_BILLBOARD_HOSPITAL;
        *out_secondary = AF_BILLBOARD_TREE;
        *out_curb      = AF_BILLBOARD_BEACON;
        break;
    case AF_DISTRICT_AIRPORT:
        *out_primary   = ((cx & 1) == 0) ? AF_BILLBOARD_TOWER : AF_BILLBOARD_HANGAR;
        *out_secondary = AF_BILLBOARD_HANGAR;
        *out_curb      = AF_BILLBOARD_BEACON;
        break;
    case AF_DISTRICT_DOWNTOWN:
    default:
        *out_primary   = AF_BILLBOARD_BLDG;
        *out_secondary = ((cx + cy) & 1) ? AF_BILLBOARD_TREE : AF_BILLBOARD_BLDG;
        *out_curb      = AF_BILLBOARD_LAMP;
        break;
    }
}

static AF_IWRAM_FN void prop_collision_extents(af_billboard_kind_t kind, int8_t *hw, int8_t *hh) {
    switch (kind) {
    case AF_BILLBOARD_BLDG:
    case AF_BILLBOARD_BRICK:
    case AF_BILLBOARD_HOUSE:
    case AF_BILLBOARD_HOSPITAL:
    case AF_BILLBOARD_HANGAR:
    case AF_BILLBOARD_HERO_CAFE:
    case AF_BILLBOARD_HERO_ORPHANAGE:
    case AF_BILLBOARD_HERO_ESTATE_GATE:
        *hw = 17;
        *hh = 11;
        break;
    case AF_BILLBOARD_BARRIER:
        *hw = 10;
        *hh = 4;
        break;
    case AF_BILLBOARD_KIOSK:
    case AF_BILLBOARD_HERO_FOUNTAIN:
        *hw = 9;
        *hh = 7;
        break;
    case AF_BILLBOARD_LAMP:
    case AF_BILLBOARD_BEACON:
        *hw = 3;
        *hh = 3;
        break;
    default:
        *hw = 9;
        *hh = 7;
        break;
    }
}

static AF_IWRAM_FN uint8_t chunk_prop_slots(int32_t cx, int32_t cy, af_prop_slot_t out_slots[5]) {
    if (cx < 0 || cy < 0 || cx >= AF_CITY_CHUNKS_X || cy >= AF_CITY_CHUNKS_Y) {
        return 0;
    }
    if (af_city_chunk_is_water(cx, cy)) {
        return 0;
    }
    af_district_t d = af_city_district_at_chunk(cx, cy);
    int32_t x0 = cx * AF_CITY_CHUNK_PX;
    int32_t y0 = cy * AF_CITY_CHUNK_PX;

    af_billboard_kind_t primary   = AF_BILLBOARD_BLDG;
    af_billboard_kind_t secondary = AF_BILLBOARD_TREE;
    af_billboard_kind_t curb      = AF_BILLBOARD_LAMP;
    district_prop_trio(d, cx, cy, &primary, &secondary, &curb);

    /* Stage 3 hero landmark exterior overrides matched to docs/CITY_GEOGRAPHY.md */
    uint8_t lm_id = af_city_chunk_landmark_id(cx, cy);
    af_billboard_kind_t clutter = curb;
    bool has_clutter_right = false;
    af_billboard_kind_t clutter_right = AF_BILLBOARD_BARRIER;

    if (lm_id == 0u) {
        primary = AF_BILLBOARD_HERO_CAFE;            /* Downtown Modern Cafe (ACCESSIBLE) */
        clutter_right = AF_BILLBOARD_KIOSK;
        has_clutter_right = true;
    } else if (lm_id == 1u) {
        secondary = AF_BILLBOARD_HERO_FOUNTAIN;      /* Downtown Central Plaza monument */
    } else if (lm_id == 11u) {
        primary = AF_BILLBOARD_HERO_ORPHANAGE;       /* Old Ashfall Coastal Orphanage */
    } else if (lm_id == 12u || lm_id == 13u) {
        primary = AF_BILLBOARD_CRANE;                /* Commercial Port hero cranes */
        secondary = AF_BILLBOARD_CONTAINER;
        has_clutter_right = true;
        clutter_right = AF_BILLBOARD_BARRIER;
    } else if (lm_id == 16u || lm_id == 17u) {
        primary = AF_BILLBOARD_HOSPITAL;             /* Ashfall General Hospital */
        has_clutter_right = true;
        clutter_right = AF_BILLBOARD_BARRIER;
    } else if (lm_id == 18u) {
        primary = AF_BILLBOARD_TOWER;                /* Airport Control Tower */
        secondary = AF_BILLBOARD_HANGAR;
        has_clutter_right = true;
        clutter_right = AF_BILLBOARD_BARRIER;
    } else if (lm_id == 19u || (cx == 17 && cy == 12)) {
        primary = AF_BILLBOARD_HERO_ESTATE_GATE;     /* Krish's Estate Gate & RD-08 entrance */
        secondary = AF_BILLBOARD_PINE;
    } else if (d == AF_DISTRICT_INDUSTRIAL || d == AF_DISTRICT_COMMERCIAL_PORT ||
               d == AF_DISTRICT_AIRPORT) {
        if (((cx + cy) & 1) == 0) {
            has_clutter_right = true;
            clutter_right = AF_BILLBOARD_BARRIER;
        }
    } else if ((d == AF_DISTRICT_DOWNTOWN || d == AF_DISTRICT_BEACH ||
                d == AF_DISTRICT_RESIDENTIAL || d == AF_DISTRICT_OLD_ASHFALL) &&
               ((cx + cy) & 1) == 0) {
        has_clutter_right = true;
        clutter_right = AF_BILLBOARD_KIOSK;
    }

    uint8_t n = 0;
    if (cx < AF_CITY_CHUNKS_X - 1) {
        out_slots[n].wx   = x0 + 18;
        out_slots[n].wy   = y0 + 16;
        out_slots[n].kind = primary;
        prop_collision_extents(primary, &out_slots[n].half_w, &out_slots[n].half_h);
        n++;

        out_slots[n].wx   = x0 + 108;
        out_slots[n].wy   = y0 + 108;
        out_slots[n].kind = secondary;
        prop_collision_extents(secondary, &out_slots[n].half_w, &out_slots[n].half_h);
        n++;

        if (d == AF_DISTRICT_DOWNTOWN || d == AF_DISTRICT_OLD_ASHFALL ||
            d == AF_DISTRICT_RESIDENTIAL || d == AF_DISTRICT_HOSPITAL) {
            af_billboard_kind_t ne_kind = (d == AF_DISTRICT_DOWNTOWN) ? AF_BILLBOARD_BLDG : secondary;
            out_slots[n].wx   = x0 + 108;
            out_slots[n].wy   = y0 + 18;
            out_slots[n].kind = ne_kind;
            prop_collision_extents(ne_kind, &out_slots[n].half_w, &out_slots[n].half_h);
            n++;
        }
    } else if (d == AF_DISTRICT_BEACH) {
        out_slots[n].wx   = x0 + 20;
        out_slots[n].wy   = y0 + 18;
        out_slots[n].kind = AF_BILLBOARD_PALM;
        prop_collision_extents(AF_BILLBOARD_PALM, &out_slots[n].half_w, &out_slots[n].half_h);
        n++;
    }

    if (af_city_chunk_is_road(cx, cy)) {
        out_slots[n].wx   = x0 + 36;
        out_slots[n].wy   = y0 + 36;
        out_slots[n].kind = clutter;
        prop_collision_extents(clutter, &out_slots[n].half_w, &out_slots[n].half_h);
        n++;
        if (has_clutter_right && n < 5) {
            /* Right-side roadside barrier/kiosk strictly outside w=6 avenue (40..87 px) */
            out_slots[n].wx   = x0 + 96;
            out_slots[n].wy   = y0 + 36;
            out_slots[n].kind = clutter_right;
            prop_collision_extents(clutter_right, &out_slots[n].half_w, &out_slots[n].half_h);
            n++;
        }
    }
    return n;
}

static AF_IWRAM_FN bool prop_footprint_collides(int32_t box_x, int32_t box_y, int32_t box_w, int32_t box_h) {
    int32_t x2 = box_x + box_w;
    int32_t y2 = box_y + box_h;
    int32_t cx0 = (box_x - 20) >> 7;
    int32_t cx1 = (x2 + 20) >> 7;
    int32_t cy0 = (box_y - 20) >> 7;
    int32_t cy1 = (y2 + 20) >> 7;
    if (cx0 < 0) cx0 = 0;
    if (cy0 < 0) cy0 = 0;
    if (cx1 >= AF_CITY_CHUNKS_X) cx1 = AF_CITY_CHUNKS_X - 1;
    if (cy1 >= AF_CITY_CHUNKS_Y) cy1 = AF_CITY_CHUNKS_Y - 1;
    af_prop_slot_t slots[5];

    for (int32_t cy = cy0; cy <= cy1; ++cy) {
        for (int32_t cx = cx0; cx <= cx1; ++cx) {
            uint8_t n = chunk_prop_slots(cx, cy, slots);
            for (uint8_t i = 0; i < n; ++i) {
                int32_t px0 = slots[i].wx - (int32_t)slots[i].half_w;
                int32_t px1 = slots[i].wx + (int32_t)slots[i].half_w;
                int32_t py0 = slots[i].wy - (int32_t)slots[i].half_h;
                int32_t py1 = slots[i].wy + (int32_t)slots[i].half_h;
                if (box_x < px1 && x2 > px0 && box_y < py1 && y2 > py0) {
                    return true;
                }
            }
        }
    }
    return false;
}

static bool city_or_prop_collides_aabb(const af_chunk_ring_t *ring,
                                       int32_t box_x,
                                       int32_t box_y,
                                       int32_t box_w,
                                       int32_t box_h) {
    if (af_aabb_collides_queried(af_chunk_ring_is_solid_cb, ring, box_x, box_y, box_w, box_h)) {
        return true;
    }
    return prop_footprint_collides(box_x, box_y, box_w, box_h);
}

static af_fixed_t step_center_axis(const af_chunk_ring_t *ring,
                                   af_fixed_t cur_axis,
                                   af_fixed_t other_axis,
                                   af_fixed_t delta,
                                   bool is_x) {
    if (delta == 0) {
        return cur_axis;
    }
    /* Crisp 12x10 car hull gives effortless corner clearance inside 32px streets */
    af_fixed_t cand = cur_axis + delta;
    int32_t cx = is_x ? (AF_FIXED_TO_INT(cand) - 6) : (AF_FIXED_TO_INT(other_axis) - 6);
    int32_t cy = is_x ? (AF_FIXED_TO_INT(other_axis) - 5) : (AF_FIXED_TO_INT(cand) - 5);
    if (!city_or_prop_collides_aabb(ring, cx, cy, 12, 10)) {
        return cand;
    }

    int32_t step = (delta > 0) ? 1 : -1;
    int32_t pos  = AF_FIXED_TO_INT(cur_axis);
    int32_t goal = AF_FIXED_TO_INT(cand);
    int32_t fixed_other = AF_FIXED_TO_INT(other_axis);

    while (pos != goal) {
        int32_t next = pos + step;
        int32_t nx = is_x ? (next - 6) : (fixed_other - 6);
        int32_t ny = is_x ? (fixed_other - 5) : (next - 5);
        if (city_or_prop_collides_aabb(ring, nx, ny, 12, 10)) {
            break;
        }
        pos = next;
    }
    return AF_INT_TO_FIXED(pos);
}

bool af_persp_vehicle_update(af_persp_vehicle_t *v, const af_chunk_ring_t *ring, uint16_t input_mask) {
    if (!v || !ring) {
        return false;
    }
    v->tick++;

    /* Sync sub-degree accumulators if external state (save/teleport) modified v->yaw */
    if ((uint8_t)(v->yaw_q8 >> 8) != v->yaw) {
        v->yaw_q8     = (uint16_t)((uint16_t)v->yaw << 8);
        v->cam_yaw_q8 = v->yaw_q8;
        v->vel_yaw_q8 = v->yaw_q8;
    }

    /* Check road vs off-road shoulder surface for tactile feedback */
    {
        int32_t wpx = AF_FIXED_TO_INT(v->x);
        int32_t wpy = AF_FIXED_TO_INT(v->y);
        int32_t wcx = wpx >> 7;
        int32_t wcy = wpy >> 7;
        bool on_asphalt = false;
        if (wcx >= 0 && wcy >= 0 && wcx < AF_CITY_CHUNKS_X && wcy < AF_CITY_CHUNKS_Y &&
            af_city_chunk_is_road(wcx, wcy)) {
            int32_t lx = (wpx & 127) >> 3;
            int32_t ly = (wpy & 127) >> 3;
            uint8_t om = af_city_chunk_open_edges(wcx, wcy);
            uint8_t nlo = 6u, nhi = 9u, elo = 6u, ehi = 9u;
            af_city_chunk_road_half_span(wcx, wcy, false, &nlo, &nhi);
            af_city_chunk_road_half_span(wcx, wcy, true,  &elo, &ehi);
            if (((om & 3u) && lx >= (int32_t)nlo && lx <= (int32_t)nhi) ||
                ((om & 12u) && ly >= (int32_t)elo && ly <= (int32_t)ehi) ||
                (lx >= (int32_t)nlo && lx <= (int32_t)nhi && ly >= (int32_t)elo && ly <= (int32_t)ehi)) {
                on_asphalt = true;
            }
        }
        v->offroad = on_asphalt ? 0u : 1u;
    }

    /* Arcade speed-aware steering with brake-to-drift boost */
    int32_t mag_spd = (v->speed_q8 >= 0) ? v->speed_q8 : -v->speed_q8;
    int8_t  prev_steer = v->steer;
    bool    handbrake  = ((input_mask & AF_INPUT_B) != 0u) && (mag_spd > 200);
    v->steer = 0;
    if (input_mask & (AF_INPUT_LEFT | AF_INPUT_RIGHT)) {
        if (input_mask & AF_INPUT_LEFT) v->steer = -1;
        else                            v->steer = 1;

        if (v->steer == prev_steer) {
            if (v->steer_ticks < 18u) v->steer_ticks++;
        } else {
            v->steer_ticks = 0u;
        }

        int32_t turn_q8;
        if (mag_spd < 48) {
            turn_q8 = 260; /* nimble park pivot */
        } else if (mag_spd < 280) {
            turn_q8 = 240 + ((int32_t)v->steer_ticks * 14); /* crisp tight street cornering */
        } else {
            turn_q8 = 220 + ((int32_t)v->steer_ticks * 13); /* smooth high-speed carving */
        }
        if (handbrake) {
            turn_q8 = (turn_q8 * 5) >> 2; /* +25% bite for controlled tail-out drift */
        }
        if (v->speed_q8 < -32) {
            turn_q8 = -turn_q8; /* intuitive reverse steering */
        }
        if (v->steer < 0) {
            v->yaw_q8 = (uint16_t)(v->yaw_q8 - (uint16_t)turn_q8);
        } else {
            v->yaw_q8 = (uint16_t)(v->yaw_q8 + (uint16_t)turn_q8);
        }
        v->yaw = (uint8_t)(v->yaw_q8 >> 8);
    } else {
        v->steer_ticks = 0u;
    }

    /* Controlled arcade drift: velocity heading lags smoothly behind car heading */
    {
        int16_t slip_diff = (int16_t)(v->yaw_q8 - v->vel_yaw_q8);
        int32_t grip_num  = handbrake ? 2 : ((mag_spd > 680 && v->steer != 0) ? 3 : 5);
        v->vel_yaw_q8 = (uint16_t)(v->vel_yaw_q8 + ((slip_diff * grip_num) >> 3));
        if (v->steer == 0 && (slip_diff > -48 && slip_diff < 48)) {
            v->vel_yaw_q8 = v->yaw_q8;
        }
    }

    /* Elastic camera chase + stronger visual car banking (-6..+6 px) */
    int16_t yaw_diff = (int16_t)(v->yaw_q8 - v->cam_yaw_q8);
    v->cam_yaw_q8 = (uint16_t)(v->cam_yaw_q8 + ((yaw_diff * 5) >> 3));
    if (v->steer == 0 && (yaw_diff > -32 && yaw_diff < 32)) {
        v->cam_yaw_q8 = v->yaw_q8;
    }

    int8_t target_lean = (mag_spd >= 96) ? (int8_t)(v->steer * (handbrake ? 6 : 5)) : (int8_t)(v->steer * 2);
    if (v->lean_px < target_lean) v->lean_px++;
    else if (v->lean_px > target_lean) v->lean_px--;

    /* Throttle (snappy launch curve) / brake / mild off-road drag */
    int32_t max_spd = v->offroad ? ((AF_PERSP_MAX_SPEED_Q8 * 3) >> 2) : AF_PERSP_MAX_SPEED_Q8;
    if (input_mask & (AF_INPUT_UP | AF_INPUT_A)) {
        if (v->speed_q8 < max_spd) {
            int32_t accel = (v->speed_q8 < 360) ? 72 : 54;
            v->speed_q8 += accel;
            if (v->speed_q8 > max_spd) {
                v->speed_q8 = max_spd;
            }
        } else if (v->speed_q8 > max_spd) {
            v->speed_q8 -= 28; /* smooth deceleration onto off-road cap */
            if (v->speed_q8 < max_spd) {
                v->speed_q8 = max_spd;
            }
        }
    } else if (input_mask & (AF_INPUT_DOWN | AF_INPUT_B)) {
        int32_t decel = (v->speed_q8 > 0) ? (handbrake && v->steer != 0 ? 34 : 88) : 56;
        v->speed_q8 -= decel;
        if ((input_mask & AF_INPUT_B) && !(input_mask & AF_INPUT_DOWN) && v->speed_q8 < 0) {
            v->speed_q8 = 0; /* B brakes cleanly to stop without unwanted reversing */
        } else if (v->speed_q8 < AF_PERSP_REV_SPEED_Q8) {
            v->speed_q8 = AF_PERSP_REV_SPEED_Q8;
        }
    } else {
        int32_t drag = v->offroad ? 34 : 20;
        if (v->speed_q8 > drag) {
            v->speed_q8 -= drag;
        } else if (v->speed_q8 < -drag) {
            v->speed_q8 += drag;
        } else {
            v->speed_q8 = 0;
        }
    }

    int32_t fx = cos_q8_fine(v->vel_yaw_q8);
    int32_t fy = sin_q8_fine(v->vel_yaw_q8);
    af_fixed_t dx = (af_fixed_t)(((int64_t)v->speed_q8 * (int64_t)fx) >> 8);
    af_fixed_t dy = (af_fixed_t)(((int64_t)v->speed_q8 * (int64_t)fy) >> 8);

    af_fixed_t prev_x = v->x;
    af_fixed_t prev_y = v->y;
    v->x = step_center_axis(ring, v->x, v->y, dx, true);
    v->y = step_center_axis(ring, v->y, v->x, dy, false);

    /* Glancing slide preserves 7/8 momentum smoothly; head-on stop bleeds to 0 */
    if (v->x == prev_x && v->y == prev_y && (dx != 0 || dy != 0)) {
        v->speed_q8 = 0;
    } else if ((v->x == prev_x && dx != 0) || (v->y == prev_y && dy != 0)) {
        v->speed_q8 = (v->speed_q8 * 7) >> 3;
    }
    return true;
}

void af_persp_camera_eye(const af_persp_vehicle_t *v, int32_t *out_cam_x, int32_t *out_cam_y) {
    if (!v || !out_cam_x || !out_cam_y) {
        return;
    }
    uint16_t cyaw = (v->cam_yaw_q8 != 0u || v->yaw == 0u) ? v->cam_yaw_q8 : (uint16_t)((uint16_t)v->yaw << 8);
    int32_t fx = cos_q8_fine(cyaw);
    int32_t fy = sin_q8_fine(cyaw);
    int32_t vx = AF_FIXED_TO_INT(v->x);
    int32_t vy = AF_FIXED_TO_INT(v->y);
    *out_cam_x = vx - ((AF_PERSP_EYE_BACK_PX * fx) >> 8);
    *out_cam_y = vy - ((AF_PERSP_EYE_BACK_PX * fy) >> 8);
}

int32_t af_persp_sky_scroll_x(uint8_t yaw) {
    /* Smooth subtle sky/skyline pan (~1x wrap per 128 yaw units on 256px sky) */
    return ((int32_t)yaw * 2) & 511;
}

int32_t af_persp_sky_scroll_x_q8(uint16_t yaw_q8) {
    return ((int32_t)yaw_q8 >> 7) & 511;
}

static const uint32_t s_z_lut_q8[AF_PERSP_SCANLINE_COUNT] = {
    68267, 63015, 58514, 54613, 51200, 48188, 45511, 43116, 40960, 39010, 37236, 35617,
    34133, 32768, 31508, 30341, 29257, 28248, 27307, 26426, 25600, 24824, 24094, 23406,
    22756, 22141, 21558, 21005, 20480, 19980, 19505, 19051, 18618, 18204, 17809, 17430,
    17067, 16718, 16384, 16063, 15754, 15457, 15170, 14895, 14629, 14372, 14124, 13885,
    13653, 13430, 13213, 13003, 12800, 12603, 12412, 12227, 12047, 11872, 11703, 11538,
    11378, 11222, 11070, 10923, 10779, 10639, 10503, 10370, 10240, 10114,  9990,  9870,
     9752,  9638,  9526,  9416,  9309,  9204,  9102,  9002,  8904,  8809,  8715,  8623,
     8533,  8445,  8359,  8275,  8192,  8111,  8031,  7953
};

static const uint16_t s_lam_lut_q8[AF_PERSP_SCANLINE_COUNT] = {
      427,   394,   366,   341,   320,   301,   284,   269,   256,   244,   233,   223,
      213,   205,   197,   190,   183,   177,   171,   165,   160,   155,   151,   146,
      142,   138,   135,   131,   128,   125,   122,   119,   116,   114,   111,   109,
      107,   104,   102,   100,    98,    97,    95,    93,    91,    90,    88,    87,
       85,    84,    83,    81,    80,    79,    78,    76,    75,    74,    73,    72,
       71,    70,    69,    68,    67,    66,    66,    65,    64,    63,    62,    62,
       61,    60,    60,    59,    58,    58,    57,    56,    56,    55,    54,    54,
       53,    53,    52,    52,    51,    51,    50,    50
};

AF_IWRAM_FN bool af_persp_build_scanlines(const af_persp_vehicle_t *v,
                              af_persp_scanline_t out_lines[AF_PERSP_SCANLINE_COUNT]) {
    if (!v || !out_lines) {
        return false;
    }
    uint16_t cyaw = (v->cam_yaw_q8 != 0u || v->yaw == 0u) ? v->cam_yaw_q8 : (uint16_t)((uint16_t)v->yaw << 8);
    int32_t fx = cos_q8_fine(cyaw);
    int32_t fy = sin_q8_fine(cyaw);
    int32_t rx = -fy;
    int32_t ry = fx;

    int32_t cam_x = 0;
    int32_t cam_y = 0;
    af_persp_camera_eye(v, &cam_x, &cam_y);
    int32_t cam_x_q8 = cam_x << 8;
    int32_t cam_y_q8 = cam_y << 8;

    const int32_t mask512_q8 = (512 << 8) - 1;

    for (int32_t i = 0; i < AF_PERSP_SCANLINE_COUNT; ++i) {
        int32_t z_q8   = (int32_t)s_z_lut_q8[i];
        int32_t lam_q8 = (int32_t)s_lam_lut_q8[i];

        int32_t pa = (lam_q8 * rx) >> 8;
        int32_t pc = (lam_q8 * ry) >> 8;

        int32_t row_cx_q8 = cam_x_q8 + ((z_q8 * fx) >> 8);
        int32_t row_cy_q8 = cam_y_q8 + ((z_q8 * fy) >> 8);

        uint16_t eva = (i < 16) ? (uint16_t)i : 16u;
        uint16_t evb = (uint16_t)(16u - eva);
        out_lines[i].pa       = (int16_t)pa;
        out_lines[i].pc       = (int16_t)pc;
        out_lines[i].bg2x     = (row_cx_q8 - (AF_SCREEN_W / 2) * pa) & mask512_q8;
        out_lines[i].bg2y     = (row_cy_q8 - (AF_SCREEN_W / 2) * pc) & mask512_q8;
        out_lines[i].bldalpha = (uint16_t)(eva | (evb << 8));
    }
    return true;
}

bool af_affine_ring_init(af_affine_ring_t *ring) {
    if (!ring) {
        return false;
    }
    for (int32_t sy = 0; sy < AF_AFFINE_RING_CHUNKS; ++sy) {
        for (int32_t sx = 0; sx < AF_AFFINE_RING_CHUNKS; ++sx) {
            ring->slot_cx[sy][sx]    = -1;
            ring->slot_cy[sy][sx]    = -1;
            ring->slot_valid[sy][sx] = false;
        }
    }
    ring->initialized = false;
    return true;
}

static int32_t floor_div_chunk_px(int32_t px) {
    return (px >= 0) ? (px >> 7) : -(((-px) + 127) >> 7);
}

AF_IWRAM_FN bool af_affine_ring_sync(af_affine_ring_t *ring,
                         int32_t focus_x,
                         int32_t focus_y,
                         af_affine_chunk_write_t *out_writes,
                         uint16_t max_writes,
                         uint16_t *out_count) {
    if (!ring || !out_writes || !out_count || max_writes == 0) {
        return false;
    }

    int32_t base_cx = floor_div_chunk_px(focus_x - 256);
    int32_t base_cy = floor_div_chunk_px(focus_y - 256);

    uint16_t count = 0;
    uint8_t tmp[AF_CITY_CHUNK_TILES * AF_CITY_CHUNK_TILES];

    for (int32_t dy = 0; dy < AF_AFFINE_RING_CHUNKS; ++dy) {
        for (int32_t dx = 0; dx < AF_AFFINE_RING_CHUNKS; ++dx) {
            int32_t cx = base_cx + dx;
            int32_t cy = base_cy + dy;
            uint8_t sx = (uint8_t)(cx & 3);
            uint8_t sy = (uint8_t)(cy & 3);

            if (!ring->initialized ||
                !ring->slot_valid[sy][sx] ||
                ring->slot_cx[sy][sx] != (int16_t)cx ||
                ring->slot_cy[sy][sx] != (int16_t)cy) {
                if (count >= max_writes) {
                    return false;
                }
                af_district_t d = af_city_district_at_chunk(cx, cy);
                bool is_road_ch = af_city_chunk_is_road(cx, cy);
                uint8_t om      = af_city_chunk_open_edges(cx, cy);
                uint8_t ns_cls  = af_city_chunk_road_class(cx, cy, false);
                uint8_t ew_cls  = af_city_chunk_road_class(cx, cy, true);
                const uint8_t *cached = af_city_cached_chunk(cx, cy);
                if (!cached) {
                    memset(tmp, AF_CITY_TILE_WATER, sizeof(tmp));
                    cached = tmp;
                }

                out_writes[count].sbb_cx = sx;
                out_writes[count].sbb_cy = sy;
                uint8_t ns_lo = 6u, ns_hi = 9u;
                uint8_t ew_lo = 6u, ew_hi = 9u;
                af_city_chunk_road_half_span(cx, cy, false, &ns_lo, &ns_hi);
                af_city_chunk_road_half_span(cx, cy, true,  &ew_lo, &ew_hi);
                uint8_t d_base  = (uint8_t)(AF_DIST_TILE_BASE + ((d < AF_DISTRICT_COUNT) ? (uint8_t)d : 0u) * AF_DIST_TILES_PER);
                uint8_t ns_base = (uint8_t)(AF_KIT_CLASS_BASE + (ns_cls & 3u) * AF_ROAD_CLASS_SUBTILES);
                uint8_t ew_base = (uint8_t)(AF_KIT_CLASS_BASE + (ew_cls & 3u) * AF_ROAD_CLASS_SUBTILES);
                uint8_t deg     = (uint8_t)(((om & 1u) != 0u) + ((om & 2u) != 0u) + ((om & 4u) != 0u) + ((om & 8u) != 0u));
                uint8_t *dst_e  = out_writes[count].entries;
                for (int32_t ly = 0; ly < AF_CITY_CHUNK_TILES; ++ly) {
                    const uint8_t *src_row = &cached[ly << 4];
                    uint8_t       *dst_row = &dst_e[ly << 4];
                    uint8_t h_fast = (uint8_t)(ew_base + AF_KIT_SUB_ASPHALT_H);
                    if (ly == (int32_t)ew_lo && ew_cls < 3u)      h_fast = (uint8_t)(ew_base + AF_KIT_SUB_KERB_T);
                    else if (ly == (int32_t)ew_hi && ew_cls < 3u) h_fast = (uint8_t)(ew_base + AF_KIT_SUB_KERB_B);
                    else if (ly == 7)                             h_fast = (uint8_t)(ew_base + AF_KIT_SUB_DASH_H);
                    for (int32_t lx = 0; lx < AF_CITY_CHUNK_TILES; lx += 2) {
                        uint8_t b0 = src_row[lx];
                        uint8_t b1 = src_row[lx + 1];
                        uint8_t t0, t1;
                        if (b0 == AF_CITY_TILE_GROUND) t0 = d_base;
                        else if (b0 == AF_CITY_TILE_ROAD_H && deg < 3u) t0 = h_fast;
                        else if (b0 == AF_CITY_TILE_ROAD_V && deg < 3u) {
                            if (lx == (int32_t)ns_lo && ns_cls < 3u)      t0 = (uint8_t)(ns_base + AF_KIT_SUB_KERB_L);
                            else if (lx == (int32_t)ns_hi && ns_cls < 3u) t0 = (uint8_t)(ns_base + AF_KIT_SUB_KERB_R);
                            else if (lx == 7)                             t0 = (uint8_t)(ns_base + AF_KIT_SUB_DASH_V);
                            else                                          t0 = (uint8_t)(ns_base + AF_KIT_SUB_ASPHALT_V);
                        } else if (b0 == AF_CITY_TILE_PAVEMENT) t0 = is_road_ch ? AF_KIT_PAVEMENT_STD : (uint8_t)(d_base + 1u);
                        else t0 = af_road_kit_pick_tile(b0, d, is_road_ch, om, ns_cls, ew_cls, ns_lo, ns_hi, ew_lo, ew_hi, lx, ly);

                        if (b1 == AF_CITY_TILE_GROUND) t1 = d_base;
                        else if (b1 == AF_CITY_TILE_ROAD_H && deg < 3u) t1 = h_fast;
                        else if (b1 == AF_CITY_TILE_ROAD_V && deg < 3u) {
                            int32_t lx1 = lx + 1;
                            if (lx1 == (int32_t)ns_lo && ns_cls < 3u)      t1 = (uint8_t)(ns_base + AF_KIT_SUB_KERB_L);
                            else if (lx1 == (int32_t)ns_hi && ns_cls < 3u) t1 = (uint8_t)(ns_base + AF_KIT_SUB_KERB_R);
                            else if (lx1 == 7)                             t1 = (uint8_t)(ns_base + AF_KIT_SUB_DASH_V);
                            else                                           t1 = (uint8_t)(ns_base + AF_KIT_SUB_ASPHALT_V);
                        } else if (b1 == AF_CITY_TILE_PAVEMENT) t1 = is_road_ch ? AF_KIT_PAVEMENT_STD : (uint8_t)(d_base + 1u);
                        else t1 = af_road_kit_pick_tile(b1, d, is_road_ch, om, ns_cls, ew_cls, ns_lo, ns_hi, ew_lo, ew_hi, lx + 1, ly);

                        ((uint16_t *)dst_row)[lx >> 1] = (uint16_t)((uint16_t)t0 | ((uint16_t)t1 << 8));
                    }
                }
                count++;
                ring->slot_cx[sy][sx]    = (int16_t)cx;
                ring->slot_cy[sy][sx]    = (int16_t)cy;
                ring->slot_valid[sy][sx] = true;
                if (ring->initialized && count >= 1u) {
                    *out_count = count;
                    return true;
                }
            }
        }
    }

    ring->initialized = true;
    *out_count = count;
    return true;
}

static AF_IWRAM_FN void billboard_dimensions(uint8_t kind, uint8_t *out_w, uint8_t *out_h, uint8_t *out_pal) {
    switch (kind) {
    case AF_BILLBOARD_BLDG:
        *out_w   = 64;
        *out_h   = 64;
        *out_pal = 2;
        break;
    case AF_BILLBOARD_TOWER:
        *out_w   = 32;
        *out_h   = 64;
        *out_pal = 2;
        break;
    case AF_BILLBOARD_TREE:
    case AF_BILLBOARD_PINE:
    case AF_BILLBOARD_PALM:
        *out_w   = 32;
        *out_h   = 64;
        *out_pal = 3;
        break;
    case AF_BILLBOARD_BRICK:
    case AF_BILLBOARD_HOUSE:
        *out_w   = 64;
        *out_h   = 64;
        *out_pal = 5;
        break;
    case AF_BILLBOARD_HANGAR:
        *out_w   = 64;
        *out_h   = 64;
        *out_pal = 6;
        break;
    case AF_BILLBOARD_CRANE:
    case AF_BILLBOARD_SMOKESTACK:
        *out_w   = 32;
        *out_h   = 64;
        *out_pal = 6;
        break;
    case AF_BILLBOARD_CONTAINER:
        *out_w   = 32;
        *out_h   = 32;
        *out_pal = 6;
        break;
    case AF_BILLBOARD_HOSPITAL:
        *out_w   = 64;
        *out_h   = 64;
        *out_pal = 7;
        break;
    case AF_BILLBOARD_HERO_CAFE:
    case AF_BILLBOARD_HERO_ORPHANAGE:
    case AF_BILLBOARD_HERO_ESTATE_GATE:
        *out_w   = 64;
        *out_h   = 64;
        *out_pal = 5;
        break;
    case AF_BILLBOARD_HERO_FOUNTAIN:
    case AF_BILLBOARD_KIOSK:
        *out_w   = 32;
        *out_h   = 32;
        *out_pal = 2;
        break;
    case AF_BILLBOARD_BARRIER:
        *out_w   = 32;
        *out_h   = 16;
        *out_pal = 6;
        break;
    case AF_BILLBOARD_BEACON:
        *out_w   = 16;
        *out_h   = 32;
        *out_pal = 7;
        break;
    case AF_BILLBOARD_LAMP:
    default:
        *out_w   = 16;
        *out_h   = 32;
        *out_pal = 4;
        break;
    }
}

static AF_IWRAM_FN bool project_billboard_basis(int32_t cam_x,
                                        int32_t cam_y,
                                        int32_t fx,
                                        int32_t fy,
                                        af_persp_billboard_t *bb) {
    int32_t dx = bb->world_x - cam_x;
    int32_t dy = bb->world_y - cam_y;

    int32_t z = (dx * fx + dy * fy) >> 8;
    if (z < 26 || z > 280) {
        bb->visible = false;
        return true;
    }

    int32_t rx = -fy;
    int32_t ry = fx;
    int32_t u = (dx * rx + dy * ry) >> 8;
    int32_t abs_u = (u >= 0) ? u : -u;
    if (abs_u > z + 64) {
        bb->visible = false;
        return true;
    }

    billboard_dimensions(bb->kind, &bb->native_w, &bb->native_h, &bb->pal_bank);

    int32_t inv_z    = (int32_t)s_inv_z_q16[z];
    int32_t screen_x = (AF_SCREEN_W / 2) + ((u * AF_PERSP_FOCAL * inv_z) >> 16);
    if (screen_x < -64 || screen_x > AF_SCREEN_W + 64) {
        bb->visible = false;
        return true;
    }

    int32_t foot_y = AF_PERSP_OPTICAL_Y + ((AF_PERSP_CAM_HEIGHT * AF_PERSP_FOCAL * inv_z) >> 16);

    /* Match Mode-7 world shrink (118 focal scaling down to 2.0x max near hardware box; zero ground-slip) */
    int32_t pa_q8 = clamp_i32((z * 555) >> 8, 128, 720);
    int32_t half_h_scaled = (z <= 59)
        ? (int32_t)bb->native_h
        : (((int32_t)bb->native_h * 59 * inv_z) >> 16);

    bb->screen_x    = screen_x;
    bb->foot_y      = foot_y;
    bb->depth_z     = z;
    bb->scale_pa_q8 = (uint16_t)pa_q8;
    /* ATTR0_ROTSCALE_DOUBLE box is 2W x 2H centered at (screen_x, obj_y + H) */
    bb->obj_x       = screen_x - (int32_t)bb->native_w;
    bb->obj_y       = foot_y - (int32_t)bb->native_h - half_h_scaled;
    bb->visible     = true;
    return true;
}

bool af_persp_project_billboard(int32_t cam_x,
                                int32_t cam_y,
                                uint8_t yaw,
                                af_persp_billboard_t *bb) {
    if (!bb || bb->kind >= AF_BILLBOARD_KIND_COUNT) {
        return false;
    }
    return project_billboard_basis(cam_x, cam_y, af_persp_cos_q8(yaw), af_persp_sin_q8(yaw), bb);
}

static AF_IWRAM_FN uint16_t append_if_visible_fast(int32_t cam_x,
                                       int32_t cam_y,
                                       int32_t fx,
                                       int32_t fy,
                                       int32_t wx,
                                       int32_t wy,
                                       af_billboard_kind_t kind,
                                       af_persp_billboard_t *out_bbs,
                                       uint16_t max_bbs,
                                       uint16_t count) {
    if (count >= max_bbs) {
        return count;
    }
    af_persp_billboard_t cand;
    cand.world_x = wx;
    cand.world_y = wy;
    cand.kind    = (uint8_t)kind;
    if (project_billboard_basis(cam_x, cam_y, fx, fy, &cand) && cand.visible) {
        out_bbs[count++] = cand;
    }
    return count;
}

AF_IWRAM_FN uint16_t af_persp_collect_billboards(const af_persp_vehicle_t *v,
                                     af_persp_billboard_t *out_bbs,
                                     uint16_t max_bbs) {
    if (!v || !out_bbs || max_bbs == 0) {
        return 0;
    }

    uint16_t cyaw = (v->cam_yaw_q8 != 0u || v->yaw == 0u) ? v->cam_yaw_q8 : (uint16_t)((uint16_t)v->yaw << 8);
    int32_t fx = cos_q8_fine(cyaw);
    int32_t fy = sin_q8_fine(cyaw);
    int32_t vx = AF_FIXED_TO_INT(v->x);
    int32_t vy = AF_FIXED_TO_INT(v->y);
    int32_t cam_x = vx - ((AF_PERSP_EYE_BACK_PX * fx) >> 8);
    int32_t cam_y = vy - ((AF_PERSP_EYE_BACK_PX * fy) >> 8);

    int32_t base_cx = vx >> 7;
    int32_t base_cy = vy >> 7;
    uint16_t count = 0;
    af_prop_slot_t slots[5];

    /* Collect near-to-far chunk rings so nearby buildings never drop when max_bbs fills */
    for (int32_t ring_d = 0; ring_d <= 2 && count < max_bbs; ++ring_d) {
        for (int32_t dy = -ring_d; dy <= ring_d && count < max_bbs; ++dy) {
            int32_t cy = base_cy + dy;
            if (cy < 0 || cy >= AF_CITY_CHUNKS_Y) continue;
            for (int32_t dx = -ring_d; dx <= ring_d && count < max_bbs; ++dx) {
                int32_t adx = (dx >= 0) ? dx : -dx;
                int32_t ady = (dy >= 0) ? dy : -dy;
                if (adx != ring_d && ady != ring_d) continue;
                int32_t cx = base_cx + dx;
                if (cx < 0 || cx >= AF_CITY_CHUNKS_X) continue;

                int32_t cz = (((cx * 128 + 64) - cam_x) * fx + ((cy * 128 + 64) - cam_y) * fy) >> 8;
                if (cz < -96 || cz > 392) continue;

                uint8_t n = chunk_prop_slots(cx, cy, slots);
                for (uint8_t i = 0; i < n && count < max_bbs; ++i) {
                    count = append_if_visible_fast(cam_x, cam_y, fx, fy,
                                                   slots[i].wx, slots[i].wy, slots[i].kind,
                                                   out_bbs, max_bbs, count);
                }
            }
        }
    }

    /* Simple insertion sort back-to-front by depth_z descending (n <= AF_PERSP_MAX_BILLBOARDS) */
    for (uint16_t i = 1; i < count; ++i) {
        af_persp_billboard_t key = out_bbs[i];
        int32_t j = (int32_t)i - 1;
        while (j >= 0 && out_bbs[j].depth_z < key.depth_z) {
            out_bbs[j + 1] = out_bbs[j];
            j--;
        }
        out_bbs[j + 1] = key;
    }

    return count;
}

static void plot_4bpp(uint32_t out_tiles[AF_HUD_GAUGE_TILES][8], int32_t px, int32_t py, uint8_t col) {
    if (px < 0 || py < 0 || px >= AF_HUD_GAUGE_PX || py >= AF_HUD_GAUGE_PX) {
        return;
    }
    int32_t tx = px >> 3;
    int32_t ty = py >> 3;
    int32_t lx = px & 7;
    int32_t ly = py & 7;
    int32_t ti = ty * AF_HUD_GAUGE_TILE_W + tx;
    uint32_t shift = (uint32_t)lx * 4u;
    out_tiles[ti][ly] = (out_tiles[ti][ly] & ~(0xFu << shift)) | ((uint32_t)(col & 0xFu) << shift);
}

static void draw_line_4bpp(uint32_t out_tiles[AF_HUD_GAUGE_TILES][8],
                           int32_t x0,
                           int32_t y0,
                           int32_t x1,
                           int32_t y1,
                           uint8_t col) {
    int32_t dx = (x1 >= x0) ? (x1 - x0) : (x0 - x1);
    int32_t dy = (y1 >= y0) ? (y1 - y0) : (y0 - y1);
    int32_t sx = (x0 < x1) ? 1 : -1;
    int32_t sy = (y0 < y1) ? 1 : -1;
    int32_t err = dx - dy;

    while (1) {
        plot_4bpp(out_tiles, x0, y0, col);
        if (x0 == x1 && y0 == y1) break;
        int32_t e2 = 2 * err;
        if (e2 > -dy) {
            err -= dy;
            x0 += sx;
        }
        if (e2 < dx) {
            err += dx;
            y0 += sy;
        }
    }
}

static uint8_t s_minimap_base_pix[AF_HUD_GAUGE_PX][AF_HUD_GAUGE_PX];
static uint8_t s_minimap_work_pix[AF_HUD_GAUGE_PX][AF_HUD_GAUGE_PX];
static bool    s_minimap_base_init = false;

AF_IWRAM_FN bool af_hud_render_minimap_4bpp(int32_t player_x,
                                int32_t player_y,
                                uint8_t yaw,
                                const af_chunk_ring_t *ring,
                                uint32_t out_tiles[AF_HUD_GAUGE_TILES][8]) {
    (void)ring;
    if (!out_tiles) {
        return false;
    }

    const int32_t cx = 20;
    const int32_t cy = 20;
    const int32_t r_outer = 19;
    const int32_t r_inner = 17;

    if (!s_minimap_base_init) {
        memset(s_minimap_base_pix, 0, sizeof(s_minimap_base_pix));
        for (int32_t py = 0; py < AF_HUD_GAUGE_PX; ++py) {
            for (int32_t px = 0; px < AF_HUD_GAUGE_PX; ++px) {
                int32_t dx = px - cx;
                int32_t dy = py - cy;
                int32_t d2 = dx * dx + dy * dy;
                if (d2 <= r_outer * r_outer && d2 >= r_inner * r_inner) {
                    if (d2 >= (r_outer - 1) * (r_outer - 1)) {
                        s_minimap_base_pix[py][px] = 1u; /* crisp dark outer bezel rim */
                    } else if (d2 <= (r_inner + 1) * (r_inner + 1)) {
                        s_minimap_base_pix[py][px] = 10u; /* subtle slate inner shadow ring */
                    } else {
                        s_minimap_base_pix[py][px] = (dx + dy < 0) ? 6u : 5u; /* lit metallic bevel */
                    }
                }
            }
        }
        s_minimap_base_init = true;
    }

    memcpy(s_minimap_work_pix, s_minimap_base_pix, sizeof(s_minimap_base_pix));

    /* Heading-up zoomed-out rotating radar: 1 minimap px = 24 world px (~6 chunks diameter!) */
    const int32_t scale_px = 24;
    int32_t fx = af_persp_cos_q8(yaw);
    int32_t fy = af_persp_sin_q8(yaw);
    int32_t rx = -fy;
    int32_t ry = fx;

    static const uint8_t s_row_dx_lim[17] = {
        16, 16, 16, 16, 16, 16, 15, 15, 14, 14, 13, 13, 11, 10, 9, 7, 5
    };

    /* Row-stepped heading-up 2x2 sampled radar (~4x faster on ARM7TDMI, identical bold street readability!) */
    int32_t step_rx_q8 = rx * scale_px;
    int32_t step_ry_q8 = ry * scale_px;
    int32_t step_ux_q8 = fx * scale_px;
    int32_t step_uy_q8 = fy * scale_px;

    for (int32_t dy = -16; dy <= 16; dy += 2) {
        int32_t py     = cy + dy;
        int32_t ady    = (dy >= 0) ? dy : -dy;
        int32_t dx_lim = (int32_t)s_row_dx_lim[ady];
        int32_t dy1    = dy + 1;
        int32_t dx1_lim = (dy1 <= 16) ? (int32_t)s_row_dx_lim[(dy1 >= 0) ? dy1 : -dy1] : -1;
        uint8_t *dst0  = &s_minimap_work_pix[py][0];
        uint8_t *dst1  = (dy1 <= 16) ? &s_minimap_work_pix[py + 1][0] : NULL;

        int32_t wx_q8 = (player_x << 8) - (dy * step_ux_q8) - (dx_lim * step_rx_q8);
        int32_t wy_q8 = (player_y << 8) - (dy * step_uy_q8) - (dx_lim * step_ry_q8);
        int32_t step2_rx = step_rx_q8 << 1;
        int32_t step2_ry = step_ry_q8 << 1;

        int32_t prev_gcx = -1, prev_gcy = -1;
        bool c_water = false, c_road = false;
        uint8_t c_base = 5u, c_om = 0u;
        uint8_t c_nlo = 6u, c_nhi = 9u, c_elo = 6u, c_ehi = 9u;

        for (int32_t dx = -dx_lim; dx <= dx_lim; dx += 2, wx_q8 += step2_rx, wy_q8 += step2_ry) {
            int32_t wx = wx_q8 >> 8;
            int32_t wy = wy_q8 >> 8;
            uint8_t col = 8u;
            if ((uint32_t)wx < (uint32_t)AF_CITY_WORLD_W && (uint32_t)wy < (uint32_t)AF_CITY_WORLD_H) {
                int32_t gcx = wx >> 7;
                int32_t gcy = wy >> 7;
                if (gcx != prev_gcx || gcy != prev_gcy) {
                    prev_gcx = gcx;
                    prev_gcy = gcy;
                    c_water = af_city_chunk_is_water(gcx, gcy);
                    if (!c_water) {
                        af_district_t d = af_city_district_at_chunk(gcx, gcy);
                        c_base = (d == AF_DISTRICT_KRISH_ESTATE) ? 7u : (d == AF_DISTRICT_BEACH ? 6u : 5u);
                        c_road = af_city_chunk_is_road(gcx, gcy);
                        if (c_road) {
                            c_om = af_city_chunk_open_edges(gcx, gcy);
                            af_city_chunk_road_half_span(gcx, gcy, false, &c_nlo, &c_nhi);
                            af_city_chunk_road_half_span(gcx, gcy, true,  &c_elo, &c_ehi);
                        }
                    }
                }
                if (!c_water) {
                    col = c_base;
                    if (c_road) {
                        int32_t lx = (wx & 127) >> 3;
                        int32_t ly = (wy & 127) >> 3;
                        bool on_ns = ((c_om & 1u) && ly <= (int32_t)c_ehi && lx >= (int32_t)c_nlo - 1 && lx <= (int32_t)c_nhi + 1) ||
                                     ((c_om & 2u) && ly >= (int32_t)c_elo && lx >= (int32_t)c_nlo - 1 && lx <= (int32_t)c_nhi + 1);
                        bool on_ew = ((c_om & 4u) && lx <= (int32_t)c_nhi && ly >= (int32_t)c_elo - 1 && ly <= (int32_t)c_ehi + 1) ||
                                     ((c_om & 8u) && lx >= (int32_t)c_nlo && ly >= (int32_t)c_elo - 1 && ly <= (int32_t)c_ehi + 1);
                        if (on_ns || on_ew ||
                            (lx >= (int32_t)c_nlo - 1 && lx <= (int32_t)c_nhi + 1 &&
                             ly >= (int32_t)c_elo - 1 && ly <= (int32_t)c_ehi + 1)) {
                            col = 1u;
                        }
                    }
                }
            }
            int32_t px0 = cx + dx;
            dst0[px0] = col;
            if (dx + 1 <= dx_lim) dst0[px0 + 1] = col;
            if (dst1) {
                if (dx >= -dx1_lim && dx <= dx1_lim) dst1[px0] = col;
                if (dx + 1 >= -dx1_lim && dx + 1 <= dx1_lim) dst1[px0 + 1] = col;
            }
        }
    }

    /* Rotate nearby landmarks onto the radar (green=ACCESSIBLE, amber=MISSION, red=LOCKED) */
    for (uint16_t k = 0; k < af_city_landmark_count(); ++k) {
        const af_landmark_t *lm = af_city_landmark_get(k);
        if (!lm) continue;
        int32_t lx = lm->world_x - player_x;
        int32_t ly = lm->world_y - player_y;
        if (lx < -440 || lx > 440 || ly < -440 || ly > 440) continue;
        int32_t u = (lx * rx + ly * ry) >> 8;
        int32_t f = (lx * fx + ly * fy) >> 8;
        int32_t mx = cx + (u / scale_px);
        int32_t my = cy - (f / scale_px);
        int32_t ddx = mx - cx, ddy = my - cy;
        if (ddx * ddx + ddy * ddy <= 15 * 15) {
            uint8_t mc = (lm->tag == AF_INTERIOR_ACCESSIBLE) ? 3u :
                         ((lm->tag == AF_INTERIOR_MISSION_ONLY) ? 9u :
                          ((lm->tag == AF_INTERIOR_LOCKED_UNTIL_CHAPTER) ? 4u : 2u));
            s_minimap_work_pix[my][mx] = mc;
            if (mx + 1 < AF_HUD_GAUGE_PX) s_minimap_work_pix[my][mx + 1] = mc;
            if (my + 1 < AF_HUD_GAUGE_PX) s_minimap_work_pix[my + 1][mx] = mc;
        }
    }

    /* Rotating North compass pip on outer metallic rim (North = -Y = (0, -1)) */
    {
        int32_t nu = (-ry * 18) >> 8;
        int32_t nf = (-fy * 18) >> 8;
        int32_t nx = cx + nu;
        int32_t ny = cy - nf;
        if (nx >= 1 && nx < AF_HUD_GAUGE_PX - 1 && ny >= 1 && ny < AF_HUD_GAUGE_PX - 1) {
            s_minimap_work_pix[ny][nx]     = 4u;
            s_minimap_work_pix[ny][nx - 1] = 4u;
            s_minimap_work_pix[ny][nx + 1] = 4u;
            s_minimap_work_pix[ny - 1][nx] = 4u;
            s_minimap_work_pix[ny + 1][nx] = 4u;
        }
    }

    /* Crisp fixed forward directional chevron arrow at center (points UP = heading) */
    s_minimap_work_pix[cy - 3][cx]     = 9u;
    s_minimap_work_pix[cy - 2][cx - 1] = 9u;
    s_minimap_work_pix[cy - 2][cx]     = 2u;
    s_minimap_work_pix[cy - 2][cx + 1] = 9u;
    s_minimap_work_pix[cy - 1][cx - 2] = 9u;
    s_minimap_work_pix[cy - 1][cx - 1] = 2u;
    s_minimap_work_pix[cy - 1][cx]     = 2u;
    s_minimap_work_pix[cy - 1][cx + 1] = 2u;
    s_minimap_work_pix[cy - 1][cx + 2] = 9u;
    s_minimap_work_pix[cy][cx - 2]     = 9u;
    s_minimap_work_pix[cy][cx]         = 1u;
    s_minimap_work_pix[cy][cx + 2]     = 9u;

    /* Pack 40x40 byte nibbles into 25 4bpp GBA tiles sequentially */
    for (int32_t ty = 0; ty < AF_HUD_GAUGE_TILE_W; ++ty) {
        for (int32_t tx = 0; tx < AF_HUD_GAUGE_TILE_W; ++tx) {
            int32_t ti = ty * AF_HUD_GAUGE_TILE_W + tx;
            int32_t py0 = ty << 3;
            int32_t px0 = tx << 3;
            for (int32_t ly = 0; ly < 8; ++ly) {
                const uint8_t *row = &s_minimap_work_pix[py0 + ly][px0];
                out_tiles[ti][ly] =
                    ((uint32_t)row[0])       | ((uint32_t)row[1] << 4)  |
                    ((uint32_t)row[2] << 8)  | ((uint32_t)row[3] << 12) |
                    ((uint32_t)row[4] << 16) | ((uint32_t)row[5] << 20) |
                    ((uint32_t)row[6] << 24) | ((uint32_t)row[7] << 28);
            }
        }
    }
    return true;
}

static AF_EWRAM_BSS uint32_t s_speedo_base[AF_HUD_GAUGE_TILES][8];
static bool                  s_speedo_base_init = false;

bool af_hud_render_speedo_4bpp(int32_t speed_q8,
                               uint32_t out_tiles[AF_HUD_GAUGE_TILES][8]) {
    if (!out_tiles) {
        return false;
    }

    const int32_t cx = 20;
    const int32_t cy = 22;

    if (!s_speedo_base_init) {
        memset(s_speedo_base, 0, sizeof(s_speedo_base));
        const int32_t r_outer = 19;
        const int32_t r_inner = 16;

        for (int32_t py = 0; py < AF_HUD_GAUGE_PX; ++py) {
            for (int32_t px = 0; px < AF_HUD_GAUGE_PX; ++px) {
                int32_t dx = px - cx;
                int32_t dy = py - cy;
                int32_t d2 = dx * dx + dy * dy;
                if (d2 > r_outer * r_outer) {
                    continue;
                }
                if (d2 >= r_inner * r_inner) {
                    uint8_t ring_c = 5u;
                    if (d2 >= (r_outer - 1) * (r_outer - 1)) {
                        ring_c = 1u; /* crisp dark bezel edge */
                    } else if (d2 <= (r_inner + 1) * (r_inner + 1)) {
                        ring_c = 10u; /* dark inner bezel lip */
                    } else if (dx + dy < 0) {
                        ring_c = 6u; /* top-left brushed highlight */
                    }
                    plot_4bpp(s_speedo_base, px, py, ring_c);
                } else {
                    /* Dark gunmetal dial with subtle outer vignette matching reference gauge */
                    plot_4bpp(s_speedo_base, px, py, (d2 >= 11 * 11) ? 10u : 7u);
                }
            }
        }
        for (int32_t step = 0; step <= 10; ++step) {
            uint8_t a = (uint8_t)(104 + step * 14);
            int32_t vx = af_persp_cos_q8(a);
            int32_t vy = af_persp_sin_q8(a);
            uint8_t tcol = (step >= 8) ? 4u : 2u;
            plot_4bpp(s_speedo_base, cx + ((vx * 12) >> 8), cy + ((vy * 12) >> 8), tcol);
            plot_4bpp(s_speedo_base, cx + ((vx * 13) >> 8), cy + ((vy * 13) >> 8), tcol);
            plot_4bpp(s_speedo_base, cx + ((vx * 15) >> 8), cy + ((vy * 15) >> 8), tcol);
        }
        s_speedo_base_init = true;
    }

    memcpy(out_tiles, s_speedo_base, sizeof(s_speedo_base));

    /* Needle sweeps clockwise from yaw=104 (idle) to yaw=248 (max speed) */
    int32_t mag = (speed_q8 >= 0) ? speed_q8 : -speed_q8;
    if (mag > AF_PERSP_MAX_SPEED_Q8) mag = AF_PERSP_MAX_SPEED_Q8;
    uint8_t needle_yaw = (uint8_t)(104 + (mag * 144) / AF_PERSP_MAX_SPEED_Q8);
    int32_t nx = cx + ((af_persp_cos_q8(needle_yaw) * 13) >> 8);
    int32_t ny = cy + ((af_persp_sin_q8(needle_yaw) * 13) >> 8);
    draw_line_4bpp(out_tiles, cx, cy, nx, ny, 4u);
    /* Crisp hub cap center matching reference gauge */
    plot_4bpp(out_tiles, cx - 1, cy, 5u);
    plot_4bpp(out_tiles, cx + 1, cy, 5u);
    plot_4bpp(out_tiles, cx, cy - 1, 5u);
    plot_4bpp(out_tiles, cx, cy + 1, 5u);
    plot_4bpp(out_tiles, cx, cy, 2u);
    return true;
}

bool af_hud_render_progress_bar_4bpp(uint8_t fill_px,
                                     uint8_t total_px,
                                     uint32_t out_tiles[AF_HUD_BAR_TILES][8]) {
    if (!out_tiles || total_px == 0 || total_px > AF_HUD_BAR_TILES * 8) {
        return false;
    }
    memset(out_tiles, 0, AF_HUD_BAR_TILES * 8 * sizeof(uint32_t));
    if (fill_px > total_px) fill_px = total_px;

    for (uint8_t y = 1; y <= 6; ++y) {
        for (uint8_t x = 0; x < total_px; ++x) {
            uint8_t ti = x >> 3;
            uint8_t lx = x & 7;
            uint8_t col = 1u;
            if (y == 1 || y == 6 || x == 0 || x == total_px - 1) {
                col = (y == 1) ? 6u : ((y == 6) ? 10u : 5u); /* beveled metallic frame */
            } else if (x < fill_px) {
                col = (y == 2) ? 11u : 3u; /* glossy top highlight + emerald bar fill */
            } else if (((x + y) & 1) == 0) {
                col = 7u; /* dithered empty track matching reference bar! */
            }
            out_tiles[ti][y] |= ((uint32_t)col << (lx * 4u));
        }
    }
    return true;
}

static void plot_dbg_4bpp(uint32_t out_tiles[AF_DEBUG_MAP_TILES][8], int32_t px, int32_t py, uint8_t col) {
    if (px < 0 || py < 0 || px >= (int32_t)(AF_DEBUG_MAP_TILE_W * 8u) ||
        py >= (int32_t)(AF_DEBUG_MAP_TILE_H * 8u)) {
        return;
    }
    int32_t ti = (py >> 3) * (int32_t)AF_DEBUG_MAP_TILE_W + (px >> 3);
    uint32_t shift = (uint32_t)(px & 7) * 4u;
    out_tiles[ti][py & 7] = (out_tiles[ti][py & 7] & ~(0xFu << shift)) | ((uint32_t)(col & 0xFu) << shift);
}

bool af_debug_map_render_4bpp(uint32_t out_tiles[AF_DEBUG_MAP_TILES][8]) {
    if (!out_tiles) {
        return false;
    }
    memset(out_tiles, 0, AF_DEBUG_MAP_TILES * 8u * sizeof(uint32_t));

    /* Palette bank 11 indices:
     *   0 = transparent/black, 1..9 = district tints (dist + 1),
     *   10 = major avenue, 11 = ocean water, 12 = ACCESSIBLE, 13 = MISSION_ONLY,
     *   14 = LOCKED_UNTIL_CHAPTER, 15 = SCENERY / secondary road highlight / border.
     * Note: render districts in 3x3 cells (48*3=144 x 36*3=108 px inside 144x112 buffer, y offset 2).
     */
    const int32_t y_off = 2;
    for (int32_t cy = 0; cy < AF_CITY_CHUNKS_Y; ++cy) {
        for (int32_t cx = 0; cx < AF_CITY_CHUNKS_X; ++cx) {
            uint8_t base_col = af_city_chunk_is_water(cx, cy)
                                   ? 11u
                                   : (uint8_t)((uint8_t)af_city_district_at_chunk(cx, cy) + 1u);
            int32_t px0 = cx * AF_DEBUG_MAP_CELL_PX;
            int32_t py0 = y_off + cy * AF_DEBUG_MAP_CELL_PX;

            for (int32_t dy = 0; dy < AF_DEBUG_MAP_CELL_PX; ++dy) {
                for (int32_t dx = 0; dx < AF_DEBUG_MAP_CELL_PX; ++dx) {
                    plot_dbg_4bpp(out_tiles, px0 + dx, py0 + dy, base_col);
                }
            }

            /* Crisp dark 1px district divider lines on top/left boundaries */
            if (cy > 0 && af_city_district_at_chunk(cx, cy - 1) != af_city_district_at_chunk(cx, cy)) {
                for (int32_t dx = 0; dx < AF_DEBUG_MAP_CELL_PX; ++dx) {
                    plot_dbg_4bpp(out_tiles, px0 + dx, py0, 0u);
                }
            }
            if (cx > 0 && af_city_district_at_chunk(cx - 1, cy) != af_city_district_at_chunk(cx, cy)) {
                for (int32_t dy = 0; dy < AF_DEBUG_MAP_CELL_PX; ++dy) {
                    plot_dbg_4bpp(out_tiles, px0, py0 + dy, 0u);
                }
            }

            /* Connected road edges: bold center + directional arms matching open_edges */
            if (af_city_chunk_is_road(cx, cy)) {
                uint8_t rcol = af_city_chunk_is_major_road(cx, cy) ? 10u : 15u;
                uint8_t om = af_city_chunk_open_edges(cx, cy);
                plot_dbg_4bpp(out_tiles, px0 + 1, py0 + 1, rcol);
                if (om & 1u) plot_dbg_4bpp(out_tiles, px0 + 1, py0 + 0, rcol);
                if (om & 2u) plot_dbg_4bpp(out_tiles, px0 + 1, py0 + 2, rcol);
                if (om & 4u) plot_dbg_4bpp(out_tiles, px0 + 0, py0 + 1, rcol);
                if (om & 8u) plot_dbg_4bpp(out_tiles, px0 + 2, py0 + 1, rcol);
            }
        }
    }

    /* Landmark markers colored by interior tag (2x2 dot centered at chunk) */
    for (uint16_t i = 0; i < af_city_landmark_count(); ++i) {
        const af_landmark_t *lm = af_city_landmark_get(i);
        if (!lm) continue;
        uint8_t mcol = 15u;
        if (lm->tag == AF_INTERIOR_ACCESSIBLE)                mcol = 12u;
        else if (lm->tag == AF_INTERIOR_MISSION_ONLY)         mcol = 13u;
        else if (lm->tag == AF_INTERIOR_LOCKED_UNTIL_CHAPTER) mcol = 14u;
        int32_t px0 = (int32_t)lm->cx * AF_DEBUG_MAP_CELL_PX;
        int32_t py0 = y_off + (int32_t)lm->cy * AF_DEBUG_MAP_CELL_PX;
        plot_dbg_4bpp(out_tiles, px0 + 1, py0 + 1, mcol);
        plot_dbg_4bpp(out_tiles, px0 + 2, py0 + 1, mcol);
        plot_dbg_4bpp(out_tiles, px0 + 1, py0 + 2, mcol);
    }

    /* Top and bottom crisp silver frame border */
    for (int32_t x = 0; x < (int32_t)(AF_DEBUG_MAP_TILE_W * 8u); ++x) {
        plot_dbg_4bpp(out_tiles, x, 1, 15u);
        plot_dbg_4bpp(out_tiles, x, y_off + AF_CITY_CHUNKS_Y * AF_DEBUG_MAP_CELL_PX, 15u);
    }
    return true;
}

bool af_sky_trans_init(af_sky_trans_t *st, af_district_t initial_dist) {
    if (!st || initial_dist >= AF_DISTRICT_COUNT) {
        return false;
    }
    memset(st, 0, sizeof(*st));
    st->active_dist = initial_dist;
    st->target_dist = initial_dist;
    st->active_slot = 0u;
    st->initialized = true;
    return true;
}

bool af_sky_trans_request(af_sky_trans_t *st, af_district_t new_dist) {
    if (!st || !st->initialized || new_dist >= AF_DISTRICT_COUNT) {
        return false;
    }
    if (st->swapping || new_dist == st->active_dist) {
        return true;
    }
    st->target_dist      = new_dist;
    st->step             = 0u;
    st->mist_q4          = 0u;
    st->stream_slice_idx = 0u;
    st->swapping         = true;
    st->streaming_tiles  = false;
    st->swap_map_now     = false;
    return true;
}

bool af_sky_trans_step(af_sky_trans_t *st) {
    if (!st || !st->initialized) {
        return false;
    }
    st->streaming_tiles = false;
    st->swap_map_now    = false;

    if (!st->swapping) {
        return true;
    }

    st->step++;
    if (st->step < AF_SKY_FADE_HALF_STEPS) {
        st->streaming_tiles  = true;
        st->stream_slice_idx = (uint8_t)(st->step - 1u);
        st->mist_q4          = (uint8_t)(st->step * 2u);
    } else if (st->step == AF_SKY_FADE_HALF_STEPS) {
        st->mist_q4      = 16u;
        st->swap_map_now = true;
        st->active_slot  = (uint8_t)(st->active_slot ^ 1u);
        st->active_dist  = st->target_dist;
    } else if (st->step < AF_SKY_FADE_TOTAL_STEPS) {
        st->mist_q4 = (uint8_t)(16u - (st->step - AF_SKY_FADE_HALF_STEPS) * 2u);
    } else {
        st->mist_q4  = 0u;
        st->step     = 0u;
        st->swapping = false;
    }
    return true;
}

void af_sky_trans_tile_slice(uint8_t slice_idx, uint16_t total_tiles,
                             uint16_t *out_start_tile, uint16_t *out_count) {
    if (!out_start_tile || !out_count) {
        return;
    }
    uint16_t start = (uint16_t)slice_idx * (uint16_t)AF_SKY_STREAM_TILES;
    if (start >= total_tiles) {
        *out_start_tile = 0u;
        *out_count      = 0u;
        return;
    }
    uint16_t rem = (uint16_t)(total_tiles - start);
    *out_start_tile = start;
    *out_count      = (rem > AF_SKY_STREAM_TILES) ? (uint16_t)AF_SKY_STREAM_TILES : rem;
}

uint16_t af_persp_lerp_rgb555(uint16_t c0, uint16_t c1, uint8_t t_q4) {
    if (t_q4 > 16u) {
        t_q4 = 16u;
    }
    uint32_t inv = (uint32_t)(16u - t_q4);
    uint32_t fwd = (uint32_t)t_q4;
    uint32_t r0 = c0 & 31u;
    uint32_t g0 = (c0 >> 5) & 31u;
    uint32_t b0 = (c0 >> 10) & 31u;
    uint32_t r1 = c1 & 31u;
    uint32_t g1 = (c1 >> 5) & 31u;
    uint32_t b1 = (c1 >> 10) & 31u;
    uint32_t r = (r0 * inv + r1 * fwd + 8u) >> 4;
    uint32_t g = (g0 * inv + g1 * fwd + 8u) >> 4;
    uint32_t b = (b0 * inv + b1 * fwd + 8u) >> 4;
    if (r > 31u) r = 31u;
    if (g > 31u) g = 31u;
    if (b > 31u) b = 31u;
    return (uint16_t)(r | (g << 5) | (b << 10));
}
