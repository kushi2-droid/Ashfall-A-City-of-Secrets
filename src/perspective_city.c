#include "perspective_city.h"
#include <stddef.h>
#include <string.h>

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

static int32_t clamp_i32(int32_t v, int32_t lo, int32_t hi) {
    if (v < lo) return lo;
    if (v > hi) return hi;
    return v;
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
    return true;
}

static af_fixed_t step_center_axis(const af_chunk_ring_t *ring,
                                   af_fixed_t cur_axis,
                                   af_fixed_t other_axis,
                                   af_fixed_t delta,
                                   bool is_x) {
    if (delta == 0) {
        return cur_axis;
    }
    af_fixed_t cand = cur_axis + delta;
    int32_t cx = is_x ? (AF_FIXED_TO_INT(cand) - 8) : (AF_FIXED_TO_INT(other_axis) - 8);
    int32_t cy = is_x ? (AF_FIXED_TO_INT(other_axis) - 6) : (AF_FIXED_TO_INT(cand) - 6);
    if (!af_aabb_collides_queried(af_chunk_ring_is_solid_cb, ring, cx, cy, 16, 12)) {
        return cand;
    }

    int32_t step = (delta > 0) ? 1 : -1;
    int32_t pos  = AF_FIXED_TO_INT(cur_axis);
    int32_t goal = AF_FIXED_TO_INT(cand);
    int32_t fixed_other = AF_FIXED_TO_INT(other_axis);

    while (pos != goal) {
        int32_t next = pos + step;
        int32_t nx = is_x ? (next - 8) : (fixed_other - 8);
        int32_t ny = is_x ? (fixed_other - 6) : (next - 6);
        if (af_aabb_collides_queried(af_chunk_ring_is_solid_cb, ring, nx, ny, 16, 12)) {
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

    v->steer = 0;
    if (input_mask & AF_INPUT_LEFT) {
        v->yaw   = (uint8_t)(v->yaw - 2u);
        v->steer = -1;
    } else if (input_mask & AF_INPUT_RIGHT) {
        v->yaw   = (uint8_t)(v->yaw + 2u);
        v->steer = 1;
    }

    /* Accelerate / brake smoothly along forward yaw */
    if (input_mask & (AF_INPUT_UP | AF_INPUT_A)) {
        v->speed_q8 += 40;
        if (v->speed_q8 > AF_PERSP_MAX_SPEED_Q8) {
            v->speed_q8 = AF_PERSP_MAX_SPEED_Q8;
        }
    } else if (input_mask & AF_INPUT_DOWN) {
        v->speed_q8 -= 48;
        if (v->speed_q8 < AF_PERSP_REV_SPEED_Q8) {
            v->speed_q8 = AF_PERSP_REV_SPEED_Q8;
        }
    } else {
        if (v->speed_q8 > 24) {
            v->speed_q8 -= 24;
        } else if (v->speed_q8 < -24) {
            v->speed_q8 += 24;
        } else {
            v->speed_q8 = 0;
        }
    }

    int32_t fx = af_persp_cos_q8(v->yaw);
    int32_t fy = af_persp_sin_q8(v->yaw);
    af_fixed_t dx = (af_fixed_t)(((int64_t)v->speed_q8 * (int64_t)fx) >> 8);
    af_fixed_t dy = (af_fixed_t)(((int64_t)v->speed_q8 * (int64_t)fy) >> 8);

    af_fixed_t prev_x = v->x;
    af_fixed_t prev_y = v->y;
    v->x = step_center_axis(ring, v->x, v->y, dx, true);
    v->y = step_center_axis(ring, v->y, v->x, dy, false);

    /* Gently bleed off forward momentum if head-on blocked */
    if (v->x == prev_x && v->y == prev_y && (dx != 0 || dy != 0)) {
        v->speed_q8 = 0;
    }
    return true;
}

void af_persp_camera_eye(const af_persp_vehicle_t *v, int32_t *out_cam_x, int32_t *out_cam_y) {
    if (!v || !out_cam_x || !out_cam_y) {
        return;
    }
    int32_t fx = af_persp_cos_q8(v->yaw);
    int32_t fy = af_persp_sin_q8(v->yaw);
    int32_t vx = AF_FIXED_TO_INT(v->x);
    int32_t vy = AF_FIXED_TO_INT(v->y);
    *out_cam_x = vx - ((AF_PERSP_EYE_BACK_PX * fx) >> 8);
    *out_cam_y = vy - ((AF_PERSP_EYE_BACK_PX * fy) >> 8);
}

int32_t af_persp_sky_scroll_x(uint8_t yaw) {
    /* Smooth subtle sky/skyline pan (~1x wrap per 128 yaw units on 256px sky) */
    return ((int32_t)yaw * 2) & 511;
}

static const uint16_t s_z_lut_q8[AF_PERSP_SCANLINE_COUNT] = {
    49152, 47331, 45641, 44067, 42598, 41224, 39936, 38725, 37586, 36512, 35498, 34539,
    33630, 32768, 31948, 31169, 30427, 29719, 29044, 28398, 27781, 27190, 26624, 26080,
    25559, 25057, 24576, 24112, 23665, 23235, 22820, 22420, 22033, 21660, 21299, 20950,
    20612, 20284, 19968, 19660, 19362, 19073, 18793, 18521, 18256, 17999, 17749, 17506,
    17269, 17039, 16815, 16596, 16384, 16176, 15974, 15777, 15584, 15397, 15213, 15034,
    14859, 14689, 14522, 14359, 14199, 14043, 13890, 13741, 13595, 13452, 13312, 13174,
    13040, 12908, 12779, 12652, 12528, 12407, 12288, 12170, 12056, 11943, 11832, 11724,
    11617, 11513, 11410, 11309, 11210, 11112, 11016, 10922
};

static const uint16_t s_lam_lut_q8[AF_PERSP_SCANLINE_COUNT] = {
    472, 455, 438, 423, 409, 396, 384, 372, 361, 351, 341, 332,
    323, 315, 307, 299, 292, 285, 279, 273, 267, 261, 256, 250,
    245, 240, 236, 231, 227, 223, 219, 215, 211, 208, 204, 201,
    198, 195, 192, 189, 186, 183, 180, 178, 175, 173, 170, 168,
    166, 163, 161, 159, 157, 155, 153, 151, 149, 148, 146, 144,
    142, 141, 139, 138, 136, 135, 133, 132, 130, 129, 128, 126,
    125, 124, 122, 121, 120, 119, 118, 117, 115, 114, 113, 112,
    111, 110, 109, 108, 107, 106, 105, 105
};

bool af_persp_build_scanlines(const af_persp_vehicle_t *v,
                              af_persp_scanline_t out_lines[AF_PERSP_SCANLINE_COUNT]) {
    if (!v || !out_lines) {
        return false;
    }
    int32_t fx = af_persp_cos_q8(v->yaw);
    int32_t fy = af_persp_sin_q8(v->yaw);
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

        uint16_t eva = (i < 5) ? (uint16_t)(4 + i * 3) : 16u;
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

bool af_affine_ring_sync(af_affine_ring_t *ring,
                         int32_t focus_x,
                         int32_t focus_y,
                         af_affine_chunk_write_t *out_writes,
                         uint16_t max_writes,
                         uint16_t *out_count) {
    if (!ring || !out_writes || !out_count || max_writes == 0) {
        return false;
    }

    int32_t base_cx = (focus_x - 256) / AF_CITY_CHUNK_PX;
    if ((focus_x - 256) < 0) {
        base_cx--;
    }
    int32_t base_cy = (focus_y - 256) / AF_CITY_CHUNK_PX;
    if ((focus_y - 256) < 0) {
        base_cy--;
    }

    uint16_t count = 0;
    uint8_t tmp[AF_CITY_CHUNK_TILES * AF_CITY_CHUNK_TILES];

    for (int32_t dy = 0; dy < AF_AFFINE_RING_CHUNKS; ++dy) {
        for (int32_t dx = 0; dx < AF_AFFINE_RING_CHUNKS; ++dx) {
            int32_t cx = base_cx + dx;
            int32_t cy = base_cy + dy;
            uint8_t sx = (uint8_t)(((cx % AF_AFFINE_RING_CHUNKS) + AF_AFFINE_RING_CHUNKS) % AF_AFFINE_RING_CHUNKS);
            uint8_t sy = (uint8_t)(((cy % AF_AFFINE_RING_CHUNKS) + AF_AFFINE_RING_CHUNKS) % AF_AFFINE_RING_CHUNKS);

            if (!ring->initialized ||
                !ring->slot_valid[sy][sx] ||
                ring->slot_cx[sy][sx] != (int16_t)cx ||
                ring->slot_cy[sy][sx] != (int16_t)cy) {
                if (count >= max_writes) {
                    return false;
                }
                af_district_t d = af_city_district_at_chunk(cx, cy);
                uint8_t pal_bank = (d == AF_DISTRICT_COUNT) ? 6u : af_city_district_pal_bank(d);
                af_city_unpack_chunk(cx, cy, tmp);

                out_writes[count].sbb_cx = sx;
                out_writes[count].sbb_cy = sy;
                for (int32_t ly = 0; ly < AF_CITY_CHUNK_TILES; ++ly) {
                    for (int32_t lx = 0; lx < AF_CITY_CHUNK_TILES; ++lx) {
                        int32_t k = ly * AF_CITY_CHUNK_TILES + lx;
                        uint8_t tid = tmp[k];
                        if (tid >= AF_CITY_TILE_COUNT || tid == 0) {
                            tid = AF_CITY_TILE_WATER;
                        } else if (tid == AF_CITY_TILE_ROAD_V) {
                            if (lx == 6)      tid = (uint8_t)AF_PERSP_SUB_ROAD_V_CURB_L;
                            else if (lx == 7) tid = (uint8_t)AF_PERSP_SUB_ROAD_V_CENTER;
                            else if (lx == 8) tid = (uint8_t)AF_PERSP_SUB_ROAD_V_LANE_R;
                            else if (lx == 9) tid = (uint8_t)AF_PERSP_SUB_ROAD_V_CURB_R;
                        } else if (tid == AF_CITY_TILE_ROAD_H) {
                            if (ly == 6)      tid = (uint8_t)AF_PERSP_SUB_ROAD_H_CURB_T;
                            else if (ly == 7) tid = (uint8_t)AF_PERSP_SUB_ROAD_H_CENTER;
                            else if (ly == 8) tid = (uint8_t)AF_PERSP_SUB_ROAD_H_LANE_B;
                            else if (ly == 9) tid = (uint8_t)AF_PERSP_SUB_ROAD_H_CURB_B;
                        }
                        out_writes[count].entries[k] = (uint8_t)(pal_bank * AF_PERSP_SUBTILE_COUNT + tid);
                    }
                }
                count++;
                ring->slot_cx[sy][sx]    = (int16_t)cx;
                ring->slot_cy[sy][sx]    = (int16_t)cy;
                ring->slot_valid[sy][sx] = true;
            }
        }
    }

    ring->initialized = true;
    *out_count = count;
    return true;
}

static void billboard_dimensions(uint8_t kind, uint8_t *out_w, uint8_t *out_h, uint8_t *out_pal) {
    switch (kind) {
    case AF_BILLBOARD_BLDG:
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
        *out_w   = 32;
        *out_h   = 64;
        *out_pal = 5;
        break;
    case AF_BILLBOARD_CRANE:
    case AF_BILLBOARD_SMOKESTACK:
    case AF_BILLBOARD_HANGAR:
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
        *out_w   = 32;
        *out_h   = 64;
        *out_pal = 7;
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

bool af_persp_project_billboard(int32_t cam_x,
                                int32_t cam_y,
                                uint8_t yaw,
                                af_persp_billboard_t *bb) {
    if (!bb || bb->kind >= AF_BILLBOARD_KIND_COUNT) {
        return false;
    }
    int32_t fx = af_persp_cos_q8(yaw);
    int32_t fy = af_persp_sin_q8(yaw);
    int32_t rx = -fy;
    int32_t ry = fx;

    int32_t dx = bb->world_x - cam_x;
    int32_t dy = bb->world_y - cam_y;

    int32_t z = (dx * fx + dy * fy) >> 8;
    int32_t u = (dx * rx + dy * ry) >> 8;

    billboard_dimensions(bb->kind, &bb->native_w, &bb->native_h, &bb->pal_bank);

    if (z < 28 || z > 220) {
        bb->visible = false;
        return true;
    }
    /* Fast horizontal frustum pre-rejection avoids costly 32-bit divisions for off-screen props */
    int32_t abs_u = (u >= 0) ? u : -u;
    if (abs_u > ((z * 3) >> 1) + 40) {
        bb->visible = false;
        return true;
    }

    int32_t screen_x = (AF_SCREEN_W / 2) + (u * AF_PERSP_FOCAL) / z;
    int32_t foot_y   = AF_PERSP_OPTICAL_Y + (AF_PERSP_CAM_HEIGHT * AF_PERSP_FOCAL) / z;

    if (screen_x < -40 || screen_x > AF_SCREEN_W + 40) {
        bb->visible = false;
        return true;
    }

    /* Reference z=104 yields 1.0x (PA=256); larger PA shrinks farther billboards */
    int32_t pa_q8 = (z * 256) / 104;
    pa_q8 = clamp_i32(pa_q8, 152, 512);

    bb->screen_x    = screen_x;
    bb->foot_y      = foot_y;
    bb->depth_z     = z;
    bb->scale_pa_q8 = (uint16_t)pa_q8;
    /* ATTR0_ROTSCALE_DOUBLE box is 2W x 2H centered at (screen_x, obj_y + H) */
    bb->obj_x       = screen_x - (int32_t)bb->native_w;
    bb->obj_y       = foot_y - (int32_t)bb->native_h - (((int32_t)bb->native_h * 128) / pa_q8);
    bb->visible     = true;
    return true;
}

static uint16_t append_if_visible(int32_t cam_x,
                                  int32_t cam_y,
                                  uint8_t yaw,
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
    memset(&cand, 0, sizeof(cand));
    cand.world_x = wx;
    cand.world_y = wy;
    cand.kind    = (uint8_t)kind;
    if (af_persp_project_billboard(cam_x, cam_y, yaw, &cand) && cand.visible) {
        out_bbs[count++] = cand;
    }
    return count;
}

static void district_prop_trio(af_district_t d, int32_t cx, int32_t cy,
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

uint16_t af_persp_collect_billboards(const af_persp_vehicle_t *v,
                                     af_persp_billboard_t *out_bbs,
                                     uint16_t max_bbs) {
    if (!v || !out_bbs || max_bbs == 0) {
        return 0;
    }

    int32_t cam_x = 0;
    int32_t cam_y = 0;
    af_persp_camera_eye(v, &cam_x, &cam_y);
    int32_t vx = AF_FIXED_TO_INT(v->x);
    int32_t vy = AF_FIXED_TO_INT(v->y);

    int32_t base_cx = vx / AF_CITY_CHUNK_PX;
    int32_t base_cy = vy / AF_CITY_CHUNK_PX;
    uint16_t count = 0;

    for (int32_t cy = base_cy - 2; cy <= base_cy + 2; ++cy) {
        if (cy < 0 || cy >= AF_CITY_CHUNKS_Y) continue;
        for (int32_t cx = base_cx - 2; cx <= base_cx + 2; ++cx) {
            if (cx < 0 || cx >= AF_CITY_CHUNKS_X) continue;
            af_district_t d = af_city_district_at_chunk(cx, cy);
            int32_t x0 = cx * AF_CITY_CHUNK_PX;
            int32_t y0 = cy * AF_CITY_CHUNK_PX;

            af_billboard_kind_t primary = AF_BILLBOARD_BLDG;
            af_billboard_kind_t secondary = AF_BILLBOARD_TREE;
            af_billboard_kind_t curb = AF_BILLBOARD_LAMP;
            district_prop_trio(d, cx, cy, &primary, &secondary, &curb);

            if (cx < AF_CITY_CHUNKS_X - 1) {
                count = append_if_visible(cam_x, cam_y, v->yaw, x0 + 28, y0 + 28,
                                          primary, out_bbs, max_bbs, count);
                count = append_if_visible(cam_x, cam_y, v->yaw, x0 + 104, y0 + 104,
                                          secondary, out_bbs, max_bbs, count);
            } else if (d == AF_DISTRICT_BEACH) {
                count = append_if_visible(cam_x, cam_y, v->yaw, x0 + 28, y0 + 28,
                                          AF_BILLBOARD_PALM, out_bbs, max_bbs, count);
            }

            if (cx < AF_CITY_CHUNKS_X - 1 || d == AF_DISTRICT_BEACH || d == AF_DISTRICT_COMMERCIAL_PORT) {
                count = append_if_visible(cam_x, cam_y, v->yaw, x0 + 44, y0 + 44,
                                          curb, out_bbs, max_bbs, count);
            }
        }
    }

    /* Simple insertion sort back-to-front by depth_z descending (n <= 16) */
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

static uint32_t s_minimap_base[AF_HUD_GAUGE_TILES][8];
static bool     s_minimap_base_init = false;

static uint8_t minimap_color_for_tile(uint8_t t) {
    /* Reference minimap palette: dark charcoal streets, warm taupe/slate blocks, harbor ocean, gold/green doors */
    if (t == AF_CITY_TILE_WATER || t == AF_CITY_TILE_SHORE) return 8u;
    if (t == AF_CITY_TILE_ROAD_H || t == AF_CITY_TILE_ROAD_V ||
        t == AF_CITY_TILE_ROAD_INT || t == AF_CITY_TILE_RUNWAY) return 1u;
    if (t == AF_CITY_TILE_DOOR_ACCESSIBLE) return 3u;
    if (t == AF_CITY_TILE_DOOR_MISSION)    return 9u;
    if (t == AF_CITY_TILE_DOOR_LOCKED)     return 4u;
    if (t == AF_CITY_TILE_FOREST)          return 7u;
    if (t == AF_CITY_TILE_PAVEMENT)        return 6u;
    return 5u;
}

bool af_hud_render_minimap_4bpp(int32_t player_x,
                                int32_t player_y,
                                uint8_t yaw,
                                const af_chunk_ring_t *ring,
                                uint32_t out_tiles[AF_HUD_GAUGE_TILES][8]) {
    if (!out_tiles) {
        return false;
    }

    const int32_t cx = 20;
    const int32_t cy = 20;
    const int32_t r_outer = 19;
    const int32_t r_inner = 17;

    if (!s_minimap_base_init) {
        memset(s_minimap_base, 0, sizeof(s_minimap_base));
        for (int32_t py = 0; py < AF_HUD_GAUGE_PX; ++py) {
            for (int32_t px = 0; px < AF_HUD_GAUGE_PX; ++px) {
                int32_t dx = px - cx;
                int32_t dy = py - cy;
                int32_t d2 = dx * dx + dy * dy;
                if (d2 <= r_outer * r_outer && d2 >= r_inner * r_inner) {
                    plot_4bpp(s_minimap_base, px, py,
                              (d2 >= (r_outer - 1) * (r_outer - 1)) ? 10u : 5u);
                }
            }
        }
        s_minimap_base_init = true;
    }

    memcpy(out_tiles, s_minimap_base, sizeof(s_minimap_base));

    int32_t p_tx = player_x / AF_TILE_SIZE;
    int32_t p_ty = player_y / AF_TILE_SIZE;

    if (ring && ring->initialized) {
        for (int32_t dy = -16; dy <= 16; ++dy) {
            int32_t py = cy + dy;
            int32_t wy_tile = p_ty + dy;
            for (int32_t dx = -16; dx <= 16; ++dx) {
                if (dx * dx + dy * dy >= r_inner * r_inner) continue;
                int32_t wx_tile = p_tx + dx;
                uint8_t col = 8u;
                if (wx_tile >= 0 && wy_tile >= 0 && wx_tile < AF_CITY_TILES_W && wy_tile < AF_CITY_TILES_H) {
                    col = minimap_color_for_tile(af_chunk_ring_tile_at(ring, wx_tile, wy_tile));
                }
                plot_4bpp(out_tiles, cx + dx, py, col);
            }
        }
    } else {
        /* Fallback when called without active ring: unpack each intersecting chunk ONCE (<= 9 chunks) */
        int32_t tx_min = p_tx - 16;
        int32_t tx_max = p_tx + 16;
        int32_t ty_min = p_ty - 16;
        int32_t ty_max = p_ty + 16;
        int32_t cx0 = (tx_min < 0 ? 0 : tx_min) / AF_CITY_CHUNK_TILES;
        int32_t cx1 = (tx_max >= AF_CITY_TILES_W ? AF_CITY_TILES_W - 1 : tx_max) / AF_CITY_CHUNK_TILES;
        int32_t cy0 = (ty_min < 0 ? 0 : ty_min) / AF_CITY_CHUNK_TILES;
        int32_t cy1 = (ty_max >= AF_CITY_TILES_H ? AF_CITY_TILES_H - 1 : ty_max) / AF_CITY_CHUNK_TILES;
        uint8_t chunk[AF_CITY_CHUNK_TILES * AF_CITY_CHUNK_TILES];

        for (int32_t ccy = cy0; ccy <= cy1; ++ccy) {
            for (int32_t ccx = cx0; ccx <= cx1; ++ccx) {
                af_city_unpack_chunk(ccx, ccy, chunk);
                int32_t x_s = ccx * AF_CITY_CHUNK_TILES;
                int32_t y_s = ccy * AF_CITY_CHUNK_TILES;
                for (int32_t ly = 0; ly < AF_CITY_CHUNK_TILES; ++ly) {
                    int32_t wy = y_s + ly;
                    int32_t dy = wy - p_ty;
                    if (dy < -16 || dy > 16) continue;
                    for (int32_t lx = 0; lx < AF_CITY_CHUNK_TILES; ++lx) {
                        int32_t wx = x_s + lx;
                        int32_t dx = wx - p_tx;
                        if (dx < -16 || dx > 16 || dx * dx + dy * dy >= r_inner * r_inner) continue;
                        plot_4bpp(out_tiles, cx + dx, cy + dy, minimap_color_for_tile(chunk[ly * 16 + lx]));
                    }
                }
            }
        }
    }

    /* Gold arrow showing vehicle/player yaw direction in center */
    int32_t fx = af_persp_cos_q8(yaw);
    int32_t fy = af_persp_sin_q8(yaw);
    int32_t tip_x = cx + ((fx * 5) >> 8);
    int32_t tip_y = cy + ((fy * 5) >> 8);
    draw_line_4bpp(out_tiles, cx, cy, tip_x, tip_y, 9u);
    plot_4bpp(out_tiles, cx, cy, 2u);
    return true;
}

static uint32_t s_speedo_base[AF_HUD_GAUGE_TILES][8];
static bool     s_speedo_base_init = false;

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
                    uint8_t ring_c = (dx + dy < 0) ? 6u : ((d2 >= (r_outer - 1) * (r_outer - 1)) ? 1u : 5u);
                    plot_4bpp(s_speedo_base, px, py, ring_c);
                } else {
                    uint8_t bg = ((px + py) & 1) ? 10u : 7u;
                    plot_4bpp(s_speedo_base, px, py, bg);
                }
            }
        }
        for (int32_t step = 0; step <= 10; ++step) {
            uint8_t a = (uint8_t)(104 + step * 14);
            int32_t tx = cx + ((af_persp_cos_q8(a) * 14) >> 8);
            int32_t ty = cy + ((af_persp_sin_q8(a) * 14) >> 8);
            plot_4bpp(s_speedo_base, tx, ty, (step >= 9) ? 4u : 2u);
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
                col = 5u; /* clean silver-slate border */
            } else if (x < fill_px) {
                col = 3u; /* emerald bar fill */
            } else if (((x + y) & 1) == 0) {
                col = 7u; /* dithered empty track matching reference bar! */
            }
            out_tiles[ti][y] |= ((uint32_t)col << (lx * 4u));
        }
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
