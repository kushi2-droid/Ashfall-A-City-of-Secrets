#include "core_engine.h"
#include <stddef.h>

static int32_t clamp_i32(int32_t val, int32_t lo, int32_t hi) {
    if (val < lo) return lo;
    if (val > hi) return hi;
    return val;
}

static af_fixed_t clamp_fixed(af_fixed_t val, af_fixed_t lo, af_fixed_t hi) {
    if (val < lo) return lo;
    if (val > hi) return hi;
    return val;
}

bool af_tile_is_solid(uint8_t tile) {
    return (tile == AF_TILE_WALL) || (tile == AF_TILE_PILLAR);
}

bool af_tilemap_init(af_tilemap_t *map, uint16_t width, uint16_t height, const uint8_t *tiles) {
    if (!map || !tiles || width == 0 || height == 0) {
        return false;
    }
    map->width  = width;
    map->height = height;
    map->tiles  = tiles;
    return true;
}

bool af_tilemap_is_solid_tile(const af_tilemap_t *map, int32_t tx, int32_t ty) {
    if (!map || !map->tiles) {
        return true;
    }
    if (tx < 0 || ty < 0 || tx >= (int32_t)map->width || ty >= (int32_t)map->height) {
        return true;
    }
    uint32_t idx = (uint32_t)ty * (uint32_t)map->width + (uint32_t)tx;
    return af_tile_is_solid(map->tiles[idx]);
}

static bool tilemap_solid_query(const void *ctx, int32_t tx, int32_t ty) {
    return af_tilemap_is_solid_tile((const af_tilemap_t *)ctx, tx, ty);
}

bool af_aabb_collides_queried(af_tile_solid_fn is_solid, const void *ctx, int32_t px, int32_t py, int32_t w, int32_t h) {
    if (!is_solid || w <= 0 || h <= 0) {
        return true;
    }

    int32_t left_px   = px;
    int32_t right_px  = px + w - 1;
    int32_t top_px    = py;
    int32_t bottom_px = py + h - 1;

    if (left_px < 0 || top_px < 0) {
        return true;
    }

    int32_t tx0 = left_px / AF_TILE_SIZE;
    int32_t tx1 = right_px / AF_TILE_SIZE;
    int32_t ty0 = top_px / AF_TILE_SIZE;
    int32_t ty1 = bottom_px / AF_TILE_SIZE;

    for (int32_t ty = ty0; ty <= ty1; ++ty) {
        for (int32_t tx = tx0; tx <= tx1; ++tx) {
            if (is_solid(ctx, tx, ty)) {
                return true;
            }
        }
    }
    return false;
}

bool af_aabb_collides_tilemap(const af_tilemap_t *map, int32_t px, int32_t py, int32_t w, int32_t h) {
    if (!map || !map->tiles) {
        return true;
    }
    return af_aabb_collides_queried(tilemap_solid_query, map, px, py, w, h);
}

bool af_player_init(af_player_t *p, int32_t start_px, int32_t start_py, int32_t hit_w, int32_t hit_h, af_fixed_t speed) {
    if (!p || hit_w <= 0 || hit_h <= 0 || speed <= 0) {
        return false;
    }
    p->x      = AF_INT_TO_FIXED(start_px);
    p->y      = AF_INT_TO_FIXED(start_py);
    p->w      = hit_w;
    p->h      = hit_h;
    p->speed  = speed;
    p->facing = AF_DIR_DOWN;
    return true;
}

static af_fixed_t step_axis_with_collision(af_tile_solid_fn is_solid,
                                            const void *ctx,
                                            af_fixed_t cur_axis,
                                            af_fixed_t other_axis,
                                            af_fixed_t delta,
                                            int32_t w,
                                            int32_t h,
                                            bool is_x_axis) {
    if (delta == 0) {
        return cur_axis;
    }

    af_fixed_t candidate = cur_axis + delta;
    int32_t cx = is_x_axis ? AF_FIXED_TO_INT(candidate) : AF_FIXED_TO_INT(other_axis);
    int32_t cy = is_x_axis ? AF_FIXED_TO_INT(other_axis) : AF_FIXED_TO_INT(candidate);

    if (!af_aabb_collides_queried(is_solid, ctx, cx, cy, w, h)) {
        return candidate;
    }

    /* Step pixel-by-pixel toward the wall so Arjun stops flush against solid tiles */
    int32_t step = (delta > 0) ? 1 : -1;
    int32_t pos  = AF_FIXED_TO_INT(cur_axis);
    int32_t goal = AF_FIXED_TO_INT(candidate);
    int32_t fixed_other = AF_FIXED_TO_INT(other_axis);

    while (pos != goal) {
        int32_t next = pos + step;
        int32_t nx = is_x_axis ? next : fixed_other;
        int32_t ny = is_x_axis ? fixed_other : next;
        if (af_aabb_collides_queried(is_solid, ctx, nx, ny, w, h)) {
            break;
        }
        pos = next;
    }
    return AF_INT_TO_FIXED(pos);
}

bool af_player_move_queried(af_player_t *p, af_tile_solid_fn is_solid, const void *ctx, uint16_t input_mask) {
    if (!p || !is_solid || p->w <= 0 || p->h <= 0) {
        return false;
    }

    int32_t dir_x = 0;
    int32_t dir_y = 0;

    if (input_mask & AF_INPUT_LEFT)  dir_x -= 1;
    if (input_mask & AF_INPUT_RIGHT) dir_x += 1;
    if (input_mask & AF_INPUT_UP)    dir_y -= 1;
    if (input_mask & AF_INPUT_DOWN)  dir_y += 1;

    if (dir_x < 0)      p->facing = AF_DIR_LEFT;
    else if (dir_x > 0) p->facing = AF_DIR_RIGHT;
    else if (dir_y < 0) p->facing = AF_DIR_UP;
    else if (dir_y > 0) p->facing = AF_DIR_DOWN;

    af_fixed_t dx = (af_fixed_t)dir_x * p->speed;
    af_fixed_t dy = (af_fixed_t)dir_y * p->speed;

    /* Scale diagonal movement by ~0.707 (181 / 256 in Q24.8) without floating point */
    if (dir_x != 0 && dir_y != 0) {
        dx = (dx * 181) >> 8;
        dy = (dy * 181) >> 8;
    }

    /* Axis-separated collision allows smooth sliding along walls */
    p->x = step_axis_with_collision(is_solid, ctx, p->x, p->y, dx, p->w, p->h, true);
    p->y = step_axis_with_collision(is_solid, ctx, p->y, p->x, dy, p->w, p->h, false);
    return true;
}

bool af_player_move(af_player_t *p, const af_tilemap_t *map, uint16_t input_mask) {
    if (!map || !map->tiles) {
        return false;
    }
    return af_player_move_queried(p, tilemap_solid_query, map, input_mask);
}

bool af_camera_init(af_camera_t *cam, int32_t view_w, int32_t view_h, int32_t world_w, int32_t world_h) {
    if (!cam || view_w <= 0 || view_h <= 0 || world_w < view_w || world_h < view_h) {
        return false;
    }
    cam->x       = 0;
    cam->y       = 0;
    cam->view_w  = view_w;
    cam->view_h  = view_h;
    cam->world_w = world_w;
    cam->world_h = world_h;
    return true;
}

bool af_camera_follow(af_camera_t *cam, const af_player_t *p) {
    if (!cam || !p || cam->view_w <= 0 || cam->view_h <= 0 ||
        cam->world_w < cam->view_w || cam->world_h < cam->view_h) {
        return false;
    }

    af_fixed_t center_x = p->x + AF_INT_TO_FIXED(p->w / 2);
    af_fixed_t center_y = p->y + AF_INT_TO_FIXED(p->h / 2);

    af_fixed_t target_x = center_x - AF_INT_TO_FIXED(cam->view_w / 2);
    af_fixed_t target_y = center_y - AF_INT_TO_FIXED(cam->view_h / 2);

    af_fixed_t max_x = AF_INT_TO_FIXED(cam->world_w - cam->view_w);
    af_fixed_t max_y = AF_INT_TO_FIXED(cam->world_h - cam->view_h);

    cam->x = clamp_fixed(target_x, 0, max_x);
    cam->y = clamp_fixed(target_y, 0, max_y);
    return true;
}

int32_t af_camera_screen_x(const af_camera_t *cam, af_fixed_t world_x) {
    if (!cam) return 0;
    return clamp_i32(AF_FIXED_TO_INT(world_x) - AF_FIXED_TO_INT(cam->x), -64, cam->view_w + 64);
}

int32_t af_camera_screen_y(const af_camera_t *cam, af_fixed_t world_y) {
    if (!cam) return 0;
    return clamp_i32(AF_FIXED_TO_INT(world_y) - AF_FIXED_TO_INT(cam->y), -64, cam->view_h + 64);
}

static bool is_valid_scene(af_scene_id_t id) {
    return (id == AF_SCENE_TITLE) ||
           (id == AF_SCENE_TEST_ROOM) ||
           (id == AF_SCENE_PSEUDO3D_STREET) ||
           (id == AF_SCENE_CITY_WORLD) ||
           (id == AF_SCENE_CH1_CAFE);
}

bool af_scene_init(af_scene_mgr_t *mgr, af_scene_id_t initial) {
    if (!mgr || !is_valid_scene(initial)) {
        return false;
    }
    mgr->current           = initial;
    mgr->previous          = initial;
    mgr->ticks_in_scene    = 0;
    mgr->entered_this_tick = true;
    return true;
}

bool af_scene_set(af_scene_mgr_t *mgr, af_scene_id_t next) {
    if (!mgr || !is_valid_scene(next)) {
        return false;
    }
    if (mgr->current != next) {
        mgr->previous          = mgr->current;
        mgr->current           = next;
        mgr->ticks_in_scene    = 0;
        mgr->entered_this_tick = true;
    }
    return true;
}

af_scene_id_t af_scene_update(af_scene_mgr_t *mgr, uint16_t keys_down_mask) {
    if (!mgr) {
        return AF_SCENE_TITLE;
    }

    mgr->entered_this_tick = false;
    mgr->ticks_in_scene++;

    if (mgr->current == AF_SCENE_TITLE) {
        if (keys_down_mask & (AF_INPUT_A | AF_INPUT_START)) {
            af_scene_set(mgr, AF_SCENE_CITY_WORLD);
        } else if (keys_down_mask & AF_INPUT_R) {
            af_scene_set(mgr, AF_SCENE_PSEUDO3D_STREET);
        } else if (keys_down_mask & AF_INPUT_B) {
            af_scene_set(mgr, AF_SCENE_TEST_ROOM);
        } else if (keys_down_mask & AF_INPUT_L) {
            af_scene_set(mgr, AF_SCENE_CH1_CAFE);
        }
    } else if (mgr->current == AF_SCENE_TEST_ROOM ||
               mgr->current == AF_SCENE_PSEUDO3D_STREET ||
               mgr->current == AF_SCENE_CITY_WORLD ||
               mgr->current == AF_SCENE_CH1_CAFE) {
        if (keys_down_mask & AF_INPUT_SELECT) {
            af_scene_set(mgr, AF_SCENE_TITLE);
        }
    }

    return mgr->current;
}

/*
 * Stage 4 Test Room (48 x 32 tiles = 384 x 256 px):
 * 0 = floor, 1 = solid wall, 2 = solid pillar/table, 3 = carpet/walkway
 * Generated deterministically into static ROM/const buffer on first build?
 * Better: explicit compile-time ROM table with clear rooms, corridors, and pillars.
 */
#define F AF_TILE_FLOOR
#define W AF_TILE_WALL
#define P AF_TILE_PILLAR
#define C AF_TILE_CARPET

static const uint8_t s_test_room_map[AF_TEST_ROOM_ROWS * AF_TEST_ROOM_COLS] = {
/*00*/ W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,
/*01*/ W,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,W,W,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,W,
/*02*/ W,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,W,W,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,W,
/*03*/ W,F,F,C,C,C,C,C,C,C,C,C,C,C,C,C,C,C,F,F,F,W,W,F,F,F,C,C,C,C,C,C,C,C,C,C,C,C,C,C,C,C,C,F,F,F,F,W,
/*04*/ W,F,F,C,F,F,F,F,F,F,F,F,F,F,F,F,F,C,F,F,F,W,W,F,F,F,C,F,F,F,P,P,F,F,F,F,F,P,P,F,F,F,C,F,F,F,F,W,
/*05*/ W,F,F,C,F,F,F,P,P,F,F,F,P,P,F,F,F,C,F,F,F,W,W,F,F,F,C,F,F,F,P,P,F,F,F,F,F,P,P,F,F,F,C,F,F,F,F,W,
/*06*/ W,F,F,C,F,F,F,P,P,F,F,F,P,P,F,F,F,C,F,F,F,F,F,F,F,F,C,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,C,F,F,F,F,W,
/*07*/ W,F,F,C,F,F,F,F,F,F,F,F,F,F,F,F,F,C,C,C,C,C,C,C,C,C,C,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,C,F,F,F,F,W,
/*08*/ W,F,F,C,F,F,F,F,F,F,F,F,F,F,F,F,F,C,C,C,C,C,C,C,C,C,C,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,C,F,F,F,F,W,
/*09*/ W,F,F,C,F,F,F,F,F,F,F,F,F,F,F,F,F,C,F,F,F,F,F,F,F,F,C,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,C,F,F,F,F,W,
/*10*/ W,F,F,C,F,F,F,F,F,F,F,F,F,F,F,F,F,C,F,F,F,W,W,F,F,F,C,F,F,F,P,P,P,P,P,P,P,P,P,F,F,F,C,F,F,F,F,W,
/*11*/ W,F,F,C,F,F,F,F,F,F,F,F,F,F,F,F,F,C,F,F,F,W,W,F,F,F,C,F,F,F,P,P,P,P,P,P,P,P,P,F,F,F,C,F,F,F,F,W,
/*12*/ W,F,F,C,C,C,C,C,C,C,C,C,C,C,C,C,C,C,F,F,F,W,W,F,F,F,C,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,C,F,F,F,F,W,
/*13*/ W,F,F,F,F,F,F,F,F,C,C,C,F,F,F,F,F,F,F,F,F,W,W,F,F,F,C,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,C,F,F,F,F,W,
/*14*/ W,F,F,F,F,F,F,F,F,C,C,C,F,F,F,F,F,F,F,F,F,W,W,F,F,F,C,C,C,C,C,C,C,C,C,C,C,C,C,C,C,C,C,F,F,F,F,W,
/*15*/ W,W,W,W,W,W,W,F,F,C,C,C,F,F,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,C,C,C,C,W,W,W,W,W,W,W,W,W,W,W,
/*16*/ W,W,W,W,W,W,W,F,F,C,C,C,F,F,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,C,C,C,C,W,W,W,W,W,W,W,W,W,W,W,
/*17*/ W,F,F,F,F,F,F,F,F,C,C,C,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,C,C,C,C,F,F,F,F,F,F,F,F,F,F,W,
/*18*/ W,F,F,F,F,F,F,F,F,C,C,C,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,C,C,C,C,F,F,F,F,F,F,F,F,F,F,W,
/*19*/ W,F,F,P,P,F,F,F,F,C,C,C,F,F,F,F,F,P,P,P,F,F,F,F,F,F,P,P,P,F,F,F,F,C,C,C,C,F,F,F,F,P,P,P,F,F,F,W,
/*20*/ W,F,F,P,P,F,F,F,F,C,C,C,F,F,F,F,F,P,P,P,F,F,F,F,F,F,P,P,P,F,F,F,F,C,C,C,C,F,F,F,F,P,P,P,F,F,F,W,
/*21*/ W,F,F,F,F,F,F,F,F,C,C,C,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,C,C,C,C,F,F,F,F,F,F,F,F,F,F,W,
/*22*/ W,F,F,F,F,F,F,F,F,C,C,C,C,C,C,C,C,C,C,C,C,C,C,C,C,C,C,C,C,C,C,C,C,C,C,C,C,F,F,F,F,F,F,F,F,F,F,W,
/*23*/ W,F,F,F,F,F,F,F,F,C,C,C,C,C,C,C,C,C,C,C,C,C,C,C,C,C,C,C,C,C,C,C,C,C,C,C,C,F,F,F,F,F,F,F,F,F,F,W,
/*24*/ W,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,W,
/*25*/ W,F,F,P,P,P,P,F,F,F,F,F,F,P,P,F,F,F,F,F,F,F,F,F,F,F,P,P,F,F,F,F,F,F,F,F,P,P,P,P,F,F,F,F,F,F,F,W,
/*26*/ W,F,F,P,P,P,P,F,F,F,F,F,F,P,P,F,F,F,F,F,F,F,F,F,F,F,P,P,F,F,F,F,F,F,F,F,P,P,P,P,F,F,F,F,F,F,F,W,
/*27*/ W,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,W,
/*28*/ W,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,W,
/*29*/ W,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,W,
/*30*/ W,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,W,
/*31*/ W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W
};

const uint8_t *af_test_room_tiles(void) {
    return s_test_room_map;
}
