#ifndef ASHFALL_PSEUDO3D_H
#define ASHFALL_PSEUDO3D_H

#include "ashfall_types.h"
#include "core_engine.h"

#define AF_STREET_COLS       64
#define AF_STREET_ROWS       32

/* 1.12x rooftop parallax factor in Q8 fixed-point (287 / 256 = 1.12109375) */
#define AF_ROOF_PARALLAX_Q8  287

#define AF_MAX_DEPTH_SPRITES 128
#define AF_DEPTH_BUCKETS     256
#define AF_DEPTH_Y_BIAS      32

typedef struct {
    int32_t  screen_x;
    int32_t  screen_y;
    int32_t  ground_y;  /* Foot/base Y in screen pixels (sorting key) */
    uint16_t tile_base;
    uint8_t  pal_bank;
    uint8_t  shape;     /* 0=square, 1=wide, 2=tall */
    uint8_t  size;      /* 0=8, 1=16, 2=32, 3=64 */
    uint8_t  priority;  /* 0..3 (BG priority ordering) */
    bool     hflip;
    bool     active;
} af_depth_sprite_t;

const uint8_t *af_street_tiles(void);

int32_t af_parallax_scroll(af_fixed_t cam_pos, af_fixed_t factor_q8);
int32_t af_parallax_scroll_centered(af_fixed_t cam_pos, af_fixed_t center_pos, af_fixed_t factor_q8);

bool af_depth_sort_indices(const af_depth_sprite_t *sprites,
                           uint16_t count,
                           uint16_t *out_indices,
                           uint16_t *out_active_count);

#endif /* ASHFALL_PSEUDO3D_H */
