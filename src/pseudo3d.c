#include "pseudo3d.h"
#include <stddef.h>
#include <string.h>

#define F AF_TILE_FLOOR
#define W AF_TILE_WALL

/*
 * Stage 5 Pseudo-3D Test Street (64 x 32 tiles = 512 x 256 px):
 * - Col 0, Row 0, Row 31: outer border walls
 * - Cols 53..63 (x >= 424): eastern boardwalk railing + beach/coastline
 * - Building A footprint: cols 8..21 (x=64..175), rows 9..13 (y=72..111)
 * - Building B footprint: cols 30..45 (x=240..367), rows 9..13 (y=72..111)
 * - Back alley (rows 1..8) is walkable behind both buildings so Arjun disappears
 *   under BG2 rooftops (priority 0 < OBJ priority 1).
 */
static const uint8_t s_street_collision_map[AF_STREET_ROWS * AF_STREET_COLS] = {
/*00*/ W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,
/*01*/ W,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,W,W,W,W,W,W,W,W,W,W,W,
/*02*/ W,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,W,W,W,W,W,W,W,W,W,W,W,
/*03*/ W,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,W,W,W,W,W,W,W,W,W,W,W,
/*04*/ W,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,W,W,W,W,W,W,W,W,W,W,W,
/*05*/ W,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,W,W,W,W,W,W,W,W,W,W,W,
/*06*/ W,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,W,W,W,W,W,W,W,W,W,W,W,
/*07*/ W,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,W,W,W,W,W,W,W,W,W,W,W,
/*08*/ W,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,W,W,W,W,W,W,W,W,W,W,W,
/*09*/ W,F,F,F,F,F,F,F,W,W,W,W,W,W,W,W,W,W,W,W,W,W,F,F,F,F,F,F,F,F,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,F,F,F,F,F,F,F,W,W,W,W,W,W,W,W,W,W,W,
/*10*/ W,F,F,F,F,F,F,F,W,W,W,W,W,W,W,W,W,W,W,W,W,W,F,F,F,F,F,F,F,F,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,F,F,F,F,F,F,F,W,W,W,W,W,W,W,W,W,W,W,
/*11*/ W,F,F,F,F,F,F,F,W,W,W,W,W,W,W,W,W,W,W,W,W,W,F,F,F,F,F,F,F,F,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,F,F,F,F,F,F,F,W,W,W,W,W,W,W,W,W,W,W,
/*12*/ W,F,F,F,F,F,F,F,W,W,W,W,W,W,W,W,W,W,W,W,W,W,F,F,F,F,F,F,F,F,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,F,F,F,F,F,F,F,W,W,W,W,W,W,W,W,W,W,W,
/*13*/ W,F,F,F,F,F,F,F,W,W,W,W,W,W,W,W,W,W,W,W,W,W,F,F,F,F,F,F,F,F,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,F,F,F,F,F,F,F,W,W,W,W,W,W,W,W,W,W,W,
/*14*/ W,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,W,W,W,W,W,W,W,W,W,W,W,
/*15*/ W,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,W,W,W,W,W,W,W,W,W,W,W,
/*16*/ W,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,W,W,W,W,W,W,W,W,W,W,W,
/*17*/ W,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,W,W,W,W,W,W,W,W,W,W,W,
/*18*/ W,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,W,W,W,W,W,W,W,W,W,W,W,
/*19*/ W,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,W,W,W,W,W,W,W,W,W,W,W,
/*20*/ W,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,W,W,W,W,W,W,W,W,W,W,W,
/*21*/ W,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,W,W,W,W,W,W,W,W,W,W,W,
/*22*/ W,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,W,W,W,W,W,W,W,W,W,W,W,
/*23*/ W,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,W,W,W,W,W,W,W,W,W,W,W,
/*24*/ W,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,W,W,W,W,W,W,W,W,W,W,W,
/*25*/ W,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,W,W,W,W,W,W,W,W,W,W,W,
/*26*/ W,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,W,W,W,W,W,W,W,W,W,W,W,
/*27*/ W,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,W,W,W,W,W,W,W,W,W,W,W,
/*28*/ W,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,W,W,W,W,W,W,W,W,W,W,W,
/*29*/ W,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,W,W,W,W,W,W,W,W,W,W,W,
/*30*/ W,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,W,W,W,W,W,W,W,W,W,W,W,
/*31*/ W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W
};

#undef F
#undef W

const uint8_t *af_street_tiles(void) {
    return s_street_collision_map;
}

int32_t af_parallax_scroll(af_fixed_t cam_pos, af_fixed_t factor_q8) {
    if (cam_pos <= 0 || factor_q8 <= 0) {
        return 0;
    }
    int64_t scaled = (int64_t)cam_pos * (int64_t)factor_q8;
    return (int32_t)(scaled >> 16);
}

int32_t af_parallax_scroll_centered(af_fixed_t cam_pos, af_fixed_t center_pos, af_fixed_t factor_q8) {
    if (factor_q8 <= 0) {
        return AF_FIXED_TO_INT(cam_pos);
    }
    int64_t delta_q16 = ((int64_t)cam_pos - (int64_t)center_pos) * (int64_t)(factor_q8 - AF_INT_TO_FIXED(1));
    int32_t delta_px = (delta_q16 >= 0)
        ? (int32_t)(delta_q16 >> 16)
        : -(int32_t)((-delta_q16) >> 16);
    return AF_FIXED_TO_INT(cam_pos) + delta_px;
}

bool af_depth_sort_indices(const af_depth_sprite_t *sprites,
                           uint16_t count,
                           uint16_t *out_indices,
                           uint16_t *out_active_count) {
    if (!sprites || !out_indices || !out_active_count || count > AF_MAX_DEPTH_SPRITES) {
        return false;
    }

    uint16_t counts[AF_DEPTH_BUCKETS];
    uint16_t offsets[AF_DEPTH_BUCKETS];
    memset(counts, 0, sizeof(counts));

    uint16_t active = 0;
    for (uint16_t i = 0; i < count; ++i) {
        if (!sprites[i].active) {
            continue;
        }
        int32_t biased = sprites[i].ground_y + AF_DEPTH_Y_BIAS;
        if (biased < 0) biased = 0;
        if (biased >= AF_DEPTH_BUCKETS) biased = AF_DEPTH_BUCKETS - 1;
        uint16_t bucket = (uint16_t)((AF_DEPTH_BUCKETS - 1) - biased);
        counts[bucket]++;
        active++;
    }

    uint16_t running = 0;
    for (uint16_t b = 0; b < AF_DEPTH_BUCKETS; ++b) {
        offsets[b] = running;
        running = (uint16_t)(running + counts[b]);
    }

    for (uint16_t i = 0; i < count; ++i) {
        if (!sprites[i].active) {
            continue;
        }
        int32_t biased = sprites[i].ground_y + AF_DEPTH_Y_BIAS;
        if (biased < 0) biased = 0;
        if (biased >= AF_DEPTH_BUCKETS) biased = AF_DEPTH_BUCKETS - 1;
        uint16_t bucket = (uint16_t)((AF_DEPTH_BUCKETS - 1) - biased);
        out_indices[offsets[bucket]++] = i;
    }

    *out_active_count = active;
    return true;
}
