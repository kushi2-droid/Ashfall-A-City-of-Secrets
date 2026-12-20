#include "street_life.h"
#include <stddef.h>
#include <string.h>

/* 0=N, 1=S, 2=W, 3=E */
static const int8_t  k_dx[4]  = {  0,  0, -1,  1 };
static const int8_t  k_dy[4]  = { -1,  1,  0,  0 };
static const uint8_t k_opp[4] = {  1,  0,  3,  2 };

static uint32_t rng_next(af_street_life_t *sl) {
    uint32_t x = sl->rng ? sl->rng : 0x9E3779B9u;
    x ^= x << 13;
    x ^= x >> 17;
    x ^= x << 5;
    sl->rng = x;
    return x;
}

static int32_t abs_i32(int32_t v) {
    return (v >= 0) ? v : -v;
}

static int32_t lane_offset_px(int32_t cx, int32_t cy, uint8_t dir) {
    bool is_ew = (dir >= 2u);
    uint8_t lo = 6u, hi = 9u;
    uint8_t w = af_city_chunk_road_half_span(cx, cy, is_ew, &lo, &hi);
    if (w <= 2u) {
        return 0; /* narrow 2-tile forested road stays centered */
    }
    return 7; /* right-hand lane offset (~7 px off road center) */
}

static void target_lane_xy(int32_t cx, int32_t cy, uint8_t dir, int32_t *out_x, int32_t *out_y) {
    int32_t c_x = cx * AF_CITY_CHUNK_PX + 64;
    int32_t c_y = cy * AF_CITY_CHUNK_PX + 64;
    int32_t off = lane_offset_px(cx, cy, dir);
    /* Right-hand perpendicular vector for dir (0=N:+X, 1=S:-X, 2=W:-Y, 3=E:+Y) */
    if (dir == 0u)      { c_x += off; }
    else if (dir == 1u) { c_x -= off; }
    else if (dir == 2u) { c_y -= off; }
    else                { c_y += off; }
    *out_x = c_x;
    *out_y = c_y;
}

/* Returns true if candidate world (wx,wy) is strictly out of the player's visible forward sightline */
static bool is_hidden_spawn_spot(int32_t cam_x, int32_t cam_y, int32_t fx, int32_t fy,
                                 int32_t wx, int32_t wy, int32_t min_dist) {
    int32_t dx = wx - cam_x;
    int32_t dy = wy - cam_y;
    int32_t ad = (abs_i32(dx) > abs_i32(dy)) ? abs_i32(dx) : abs_i32(dy);
    if (ad < min_dist || ad > 360) {
        return false;
    }
    int32_t z = (dx * fx + dy * fy) >> 8;
    int32_t rx = -fy;
    int32_t ry = fx;
    int32_t u = (dx * rx + dy * ry) >> 8;
    int32_t abs_u = abs_i32(u);

    /* Safe spawn: behind camera (z < 18), far down the road (z >= 215), or outside horizontal frustum */
    if (z < 18 || z >= 215 || abs_u > (z + 40)) {
        return true;
    }
    return false;
}

void af_street_life_init(af_street_life_t *sl, uint32_t seed) {
    if (!sl) {
        return;
    }
    memset(sl, 0, sizeof(*sl));
    sl->rng = seed ? seed : 0xA54F4117u;
}

static bool try_spawn_car(af_street_life_t *sl, af_traffic_car_t *car,
                          int32_t pcx, int32_t pcy, int32_t cam_x, int32_t cam_y, int32_t fx, int32_t fy) {
    for (int attempt = 0; attempt < 16; ++attempt) {
        uint32_t r = rng_next(sl);
        int32_t cx = pcx + (int32_t)(r % 7u) - 3;
        int32_t cy = pcy + (int32_t)((r >> 4) % 7u) - 3;
        if (cx < 0 || cy < 0 || cx >= AF_CITY_CHUNKS_X || cy >= AF_CITY_CHUNKS_Y) continue;
        if (!af_city_chunk_is_road(cx, cy)) continue;
        uint8_t om = af_city_chunk_open_edges(cx, cy);
        if (om == 0u) continue;

        /* Pick an open direction on this chunk */
        uint8_t dir = 0u;
        uint8_t start = (uint8_t)((r >> 8) & 3u);
        for (uint8_t k = 0; k < 4u; ++k) {
            uint8_t d = (uint8_t)((start + k) & 3u);
            if (om & (1u << d)) {
                dir = d;
                break;
            }
        }
        int32_t wx = 0, wy = 0;
        target_lane_xy(cx, cy, dir, &wx, &wy);
        if (!is_hidden_spawn_spot(cam_x, cam_y, fx, fy, wx, wy, 150)) {
            continue;
        }
        car->x        = AF_INT_TO_FIXED(wx);
        car->y        = AF_INT_TO_FIXED(wy);
        car->cx       = (int16_t)cx;
        car->cy       = (int16_t)cy;
        car->dir      = dir;
        car->variant  = (uint8_t)((r >> 12) % AF_TRAFFIC_VARIANT_COUNT);
        car->speed_q8 = (int16_t)(420 + (int32_t)((r >> 16) % 160u)); /* ~49..68 px/s */
        car->active   = true;
        return true;
    }
    return false;
}

static bool try_spawn_ped(af_street_life_t *sl, af_pedestrian_t *ped,
                          int32_t pcx, int32_t pcy, int32_t cam_x, int32_t cam_y, int32_t fx, int32_t fy) {
    for (int attempt = 0; attempt < 16; ++attempt) {
        uint32_t r = rng_next(sl);
        int32_t cx = pcx + (int32_t)(r % 5u) - 2;
        int32_t cy = pcy + (int32_t)((r >> 4) % 5u) - 2;
        if (cx < 0 || cy < 0 || cx >= AF_CITY_CHUNKS_X || cy >= AF_CITY_CHUNKS_Y) continue;
        if (!af_city_chunk_is_road(cx, cy)) continue;
        uint8_t om = af_city_chunk_open_edges(cx, cy);
        if (om == 0u) continue;

        bool has_ns = (om & 3u) != 0u;
        bool has_ew = (om & 12u) != 0u;
        uint8_t axis_ew = has_ns ? (has_ew ? (uint8_t)((r >> 8) & 1u) : 0u) : 1u;

        uint8_t lo = 6u, hi = 9u;
        af_city_chunk_road_half_span(cx, cy, axis_ew != 0u, &lo, &hi);
        bool side_hi = ((r >> 9) & 1u) != 0u;
        int32_t pav_tile = side_hi ? (int32_t)hi + 1 : (int32_t)lo - 1;
        int32_t pav_px = pav_tile * AF_TILE_SIZE + 4;
        int32_t walk_px = 24 + (int32_t)((r >> 12) % 80u);
        if (walk_px >= 28 && walk_px <= 46) {
            walk_px += 22; /* keep pedestrians clear of curb lamp posts at x0+36 */
        }

        int32_t wx = axis_ew ? (cx * AF_CITY_CHUNK_PX + walk_px) : (cx * AF_CITY_CHUNK_PX + pav_px);
        int32_t wy = axis_ew ? (cy * AF_CITY_CHUNK_PX + pav_px)  : (cy * AF_CITY_CHUNK_PX + walk_px);

        if (!is_hidden_spawn_spot(cam_x, cam_y, fx, fy, wx, wy, 130)) {
            continue;
        }
        ped->x        = AF_INT_TO_FIXED(wx);
        ped->y        = AF_INT_TO_FIXED(wy);
        ped->cx       = (int16_t)cx;
        ped->cy       = (int16_t)cy;
        ped->axis_ew  = axis_ew;
        ped->sign     = ((r >> 10) & 1u) ? 1 : -1;
        ped->variant  = (uint8_t)((r >> 16) % AF_PED_VARIANT_COUNT);
        ped->speed_q8 = (int16_t)(140 + (int32_t)((r >> 20) % 90u)); /* ~16..27 px/s */
        ped->active   = true;
        return true;
    }
    return false;
}

static uint8_t choose_next_road_dir(af_street_life_t *sl, int32_t cx, int32_t cy, uint8_t cur_dir) {
    uint8_t om = af_city_chunk_open_edges(cx, cy);
    if (om & (1u << cur_dir)) {
        /* 75% chance to continue straight when possible */
        if ((rng_next(sl) & 3u) != 0u) {
            return cur_dir;
        }
    }
    uint8_t cands[4];
    uint8_t n = 0;
    for (uint8_t d = 0; d < 4u; ++d) {
        if ((om & (1u << d)) && d != k_opp[cur_dir]) {
            cands[n++] = d;
        }
    }
    if (n > 0u) {
        return cands[rng_next(sl) % n];
    }
    if (om & (1u << k_opp[cur_dir])) {
        return k_opp[cur_dir];
    }
    return cur_dir;
}

void af_street_life_update(af_street_life_t *sl, const af_persp_vehicle_t *player) {
    if (!sl || !player) {
        return;
    }
    sl->tick++;

    int32_t px = AF_FIXED_TO_INT(player->x);
    int32_t py = AF_FIXED_TO_INT(player->y);
    int32_t pcx = px >> 7;
    int32_t pcy = py >> 7;
    int32_t cam_x = 0, cam_y = 0;
    af_persp_camera_eye(player, &cam_x, &cam_y);
    uint8_t cyaw = (player->cam_yaw_q8 != 0u || player->yaw == 0u) ? (uint8_t)(player->cam_yaw_q8 >> 8) : player->yaw;
    int32_t fx = af_persp_cos_q8(cyaw);
    int32_t fy = af_persp_sin_q8(cyaw);

    /* Update & despawn ambient traffic cars */
    for (uint32_t i = 0; i < AF_STREET_TRAFFIC_COUNT; ++i) {
        af_traffic_car_t *car = &sl->cars[i];
        if (car->active) {
            car->x += (af_fixed_t)k_dx[car->dir] * (af_fixed_t)car->speed_q8;
            car->y += (af_fixed_t)k_dy[car->dir] * (af_fixed_t)car->speed_q8;

            int32_t wx = AF_FIXED_TO_INT(car->x);
            int32_t wy = AF_FIXED_TO_INT(car->y);
            if (abs_i32(wx - px) > 420 || abs_i32(wy - py) > 420 ||
                wx < 0 || wy < 0 || wx >= AF_CITY_WORLD_W || wy >= AF_CITY_WORLD_H) {
                car->active = false;
                continue;
            }
            int32_t ncx = wx >> 7;
            int32_t ncy = wy >> 7;
            if (!af_city_chunk_is_road(ncx, ncy)) {
                car->active = false;
                continue;
            }
            if (ncx != car->cx || ncy != car->cy) {
                car->cx = (int16_t)ncx;
                car->cy = (int16_t)ncy;
                uint8_t next_dir = choose_next_road_dir(sl, ncx, ncy, car->dir);
                if (next_dir != car->dir) {
                    int32_t lx = 0, ly = 0;
                    target_lane_xy(ncx, ncy, next_dir, &lx, &ly);
                    car->x = AF_INT_TO_FIXED(lx);
                    car->y = AF_INT_TO_FIXED(ly);
                    car->dir = next_dir;
                }
            }
        } else {
            try_spawn_car(sl, car, pcx, pcy, cam_x, cam_y, fx, fy);
        }
    }

    /* Update & despawn pavement pedestrians */
    for (uint32_t i = 0; i < AF_STREET_PED_COUNT; ++i) {
        af_pedestrian_t *ped = &sl->peds[i];
        if (ped->active) {
            if (ped->axis_ew) {
                ped->x += (af_fixed_t)ped->sign * (af_fixed_t)ped->speed_q8;
                int32_t lx = AF_FIXED_TO_INT(ped->x) - (int32_t)ped->cx * AF_CITY_CHUNK_PX;
                if (lx <= 16) ped->sign = 1;
                else if (lx >= 112) ped->sign = -1;
            } else {
                ped->y += (af_fixed_t)ped->sign * (af_fixed_t)ped->speed_q8;
                int32_t ly = AF_FIXED_TO_INT(ped->y) - (int32_t)ped->cy * AF_CITY_CHUNK_PX;
                if (ly <= 16) ped->sign = 1;
                else if (ly >= 112) ped->sign = -1;
            }
            int32_t wx = AF_FIXED_TO_INT(ped->x);
            int32_t wy = AF_FIXED_TO_INT(ped->y);
            if (abs_i32(wx - px) > 380 || abs_i32(wy - py) > 380) {
                ped->active = false;
            }
        } else {
            try_spawn_ped(sl, ped, pcx, pcy, cam_x, cam_y, fx, fy);
        }
    }
}

static bool project_life_entity(int32_t cam_x, int32_t cam_y, int32_t fx, int32_t fy,
                                af_life_sprite_t *sp) {
    af_persp_billboard_t bb;
    memset(&bb, 0, sizeof(bb));
    bb.world_x = sp->world_x;
    bb.world_y = sp->world_y;
    bb.kind    = sp->is_car ? (uint8_t)AF_BILLBOARD_BARRIER : (uint8_t)AF_BILLBOARD_LAMP;
    /* Reuse exact perspective math via projection helper at camera yaw */
    int32_t dx = sp->world_x - cam_x;
    int32_t dy = sp->world_y - cam_y;
    int32_t z = (dx * fx + dy * fy) >> 8;
    if (z < 40 || z > 280) {
        sp->visible = false;
        return false;
    }
    int32_t rx = -fy;
    int32_t ry = fx;
    int32_t u = (dx * rx + dy * ry) >> 8;
    if (abs_i32(u) > z + 64) {
        sp->visible = false;
        return false;
    }
    int32_t inv_z = (int32_t)(65536 / z);
    int32_t screen_x = (AF_SCREEN_W / 2) + ((u * AF_PERSP_FOCAL * inv_z) >> 16);
    if (screen_x < -48 || screen_x > AF_SCREEN_W + 48) {
        sp->visible = false;
        return false;
    }
    int32_t foot_y = AF_PERSP_OPTICAL_Y + ((AF_PERSP_CAM_HEIGHT * AF_PERSP_FOCAL * inv_z) >> 16);
    int32_t pa_q8 = (z * 555) >> 8;
    if (pa_q8 < 192) pa_q8 = 192;
    if (pa_q8 > 720) pa_q8 = 720;
    int32_t half_h_scaled = (z <= 59)
        ? (int32_t)sp->native_h
        : (((int32_t)sp->native_h * 59 * inv_z) >> 16);

    sp->screen_x    = screen_x;
    sp->foot_y      = foot_y;
    sp->depth_z     = z;
    sp->scale_pa_q8 = (uint16_t)pa_q8;
    sp->obj_x       = screen_x - (int32_t)sp->native_w;
    sp->obj_y       = foot_y - (int32_t)sp->native_h - half_h_scaled;
    sp->visible     = true;
    return true;
}

uint16_t af_street_life_collect_sprites(const af_street_life_t *sl,
                                        const af_persp_vehicle_t *player,
                                        af_life_sprite_t *out_sprites,
                                        uint16_t max_sprites) {
    if (!sl || !player || !out_sprites || max_sprites == 0u) {
        return 0u;
    }
    int32_t cam_x = 0, cam_y = 0;
    af_persp_camera_eye(player, &cam_x, &cam_y);
    uint8_t cyaw = (player->cam_yaw_q8 != 0u || player->yaw == 0u) ? (uint8_t)(player->cam_yaw_q8 >> 8) : player->yaw;
    int32_t fx = af_persp_cos_q8(cyaw);
    int32_t fy = af_persp_sin_q8(cyaw);

    static const uint8_t k_car_pals[3] = { 6u, 2u, 7u };
    static const uint8_t k_ped_pals[3] = { 5u, 2u, 6u };

    uint16_t count = 0u;
    for (uint32_t i = 0; i < AF_STREET_TRAFFIC_COUNT && count < max_sprites; ++i) {
        if (!sl->cars[i].active) continue;
        af_life_sprite_t sp;
        sp.world_x  = AF_FIXED_TO_INT(sl->cars[i].x);
        sp.world_y  = AF_FIXED_TO_INT(sl->cars[i].y);
        sp.is_car   = 1u;
        sp.variant  = sl->cars[i].variant;
        sp.pal_bank = k_car_pals[sp.variant % 3u];
        sp.native_w = 32u;
        sp.native_h = 16u;
        if (project_life_entity(cam_x, cam_y, fx, fy, &sp)) {
            out_sprites[count++] = sp;
        }
    }
    for (uint32_t i = 0; i < AF_STREET_PED_COUNT && count < max_sprites; ++i) {
        if (!sl->peds[i].active) continue;
        af_life_sprite_t sp;
        sp.world_x  = AF_FIXED_TO_INT(sl->peds[i].x);
        sp.world_y  = AF_FIXED_TO_INT(sl->peds[i].y);
        sp.is_car   = 0u;
        sp.variant  = sl->peds[i].variant;
        sp.pal_bank = k_ped_pals[sp.variant % 3u];
        sp.native_w = 16u;
        sp.native_h = 32u;
        if (project_life_entity(cam_x, cam_y, fx, fy, &sp)) {
            out_sprites[count++] = sp;
        }
    }
    return count;
}
