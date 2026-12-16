#include <assert.h>
#include <stdio.h>
#include "core_engine.h"

static void test_input_validation(void) {
    af_tilemap_t map;
    af_player_t player;
    af_camera_t cam;
    af_scene_mgr_t mgr;
    const uint8_t *tiles = af_test_room_tiles();

    assert(!af_tilemap_init(NULL, 48, 32, tiles));
    assert(!af_tilemap_init(&map, 0, 32, tiles));
    assert(!af_tilemap_init(&map, 48, 0, tiles));
    assert(!af_tilemap_init(&map, 48, 32, NULL));
    assert(af_tilemap_init(&map, AF_TEST_ROOM_COLS, AF_TEST_ROOM_ROWS, tiles));

    assert(!af_player_init(NULL, 32, 32, 16, 16, AF_INT_TO_FIXED(2)));
    assert(!af_player_init(&player, 32, 32, 0, 16, AF_INT_TO_FIXED(2)));
    assert(!af_player_init(&player, 32, 32, 16, -1, AF_INT_TO_FIXED(2)));
    assert(!af_player_init(&player, 32, 32, 16, 16, 0));
    assert(!af_player_move(NULL, &map, AF_INPUT_RIGHT));
    assert(!af_player_move(&player, NULL, AF_INPUT_RIGHT));

    assert(!af_camera_init(NULL, AF_SCREEN_W, AF_SCREEN_H, 384, 256));
    assert(!af_camera_init(&cam, 0, AF_SCREEN_H, 384, 256));
    assert(!af_camera_init(&cam, AF_SCREEN_W, AF_SCREEN_H, 200, 256));
    assert(!af_camera_follow(NULL, &player));
    assert(!af_camera_follow(&cam, NULL));

    assert(!af_scene_init(NULL, AF_SCENE_TITLE));
    assert(!af_scene_init(&mgr, (af_scene_id_t)99));
    assert(!af_scene_set(&mgr, (af_scene_id_t)99));
}

static void test_movement_and_aabb_collision(void) {
    af_tilemap_t map;
    af_player_t p;
    assert(af_tilemap_init(&map, AF_TEST_ROOM_COLS, AF_TEST_ROOM_ROWS, af_test_room_tiles()));

    /* Spawn in clear open floor in top-left lobby: col 4, row 2 -> (32, 16) */
    assert(af_player_init(&p, 32, 16, 16, 16, AF_INT_TO_FIXED(2)));
    assert(!af_aabb_collides_tilemap(&map, 32, 16, 16, 16));

    /* Walk right 5 ticks = +10 px */
    for (int i = 0; i < 5; ++i) {
        assert(af_player_move(&p, &map, AF_INPUT_RIGHT));
    }
    assert(AF_FIXED_TO_INT(p.x) == 42);
    assert(AF_FIXED_TO_INT(p.y) == 16);
    assert(p.facing == AF_DIR_RIGHT);

    /* Walk left until hitting outer left wall (col 0 occupies x=0..7, floor starts at x=8) */
    for (int i = 0; i < 30; ++i) {
        assert(af_player_move(&p, &map, AF_INPUT_LEFT));
    }
    assert(AF_FIXED_TO_INT(p.x) == 8);
    assert(!af_aabb_collides_tilemap(&map, AF_FIXED_TO_INT(p.x), AF_FIXED_TO_INT(p.y), p.w, p.h));

    /* Walk up until hitting outer top wall (row 0 occupies y=0..7, floor starts at y=8) */
    for (int i = 0; i < 30; ++i) {
        assert(af_player_move(&p, &map, AF_INPUT_UP));
    }
    assert(AF_FIXED_TO_INT(p.y) == 8);

    /* Wall-slide test: pressed UP + RIGHT at top wall -> Y stays 8 while X advances right */
    int32_t x_before = AF_FIXED_TO_INT(p.x);
    for (int i = 0; i < 10; ++i) {
        assert(af_player_move(&p, &map, AF_INPUT_UP | AF_INPUT_RIGHT));
    }
    assert(AF_FIXED_TO_INT(p.y) == 8);
    assert(AF_FIXED_TO_INT(p.x) > x_before);

    /* Pillar collision test: pillar at cols 7..8, rows 5..6 => x=56..71, y=40..55.
       Place player at x=40, y=40 (immediately left of pillar) and try moving right. */
    assert(af_player_init(&p, 40, 40, 16, 16, AF_INT_TO_FIXED(3)));
    for (int i = 0; i < 10; ++i) {
        assert(af_player_move(&p, &map, AF_INPUT_RIGHT));
    }
    assert(AF_FIXED_TO_INT(p.x) == 40); /* stopped flush at x=40 (occupying 40..55, pillar at 56) */
}

static void test_camera_follow_and_clamping(void) {
    af_camera_t cam;
    af_player_t p;
    const int32_t world_w = AF_TEST_ROOM_COLS * AF_TILE_SIZE; /* 384 */
    const int32_t world_h = AF_TEST_ROOM_ROWS * AF_TILE_SIZE; /* 256 */

    assert(af_camera_init(&cam, AF_SCREEN_W, AF_SCREEN_H, world_w, world_h));

    /* Top-left clamp: player at (16, 16) -> camera clamps to (0, 0) */
    assert(af_player_init(&p, 16, 16, 16, 16, AF_INT_TO_FIXED(2)));
    assert(af_camera_follow(&cam, &p));
    assert(AF_FIXED_TO_INT(cam.x) == 0);
    assert(AF_FIXED_TO_INT(cam.y) == 0);
    assert(af_camera_screen_x(&cam, p.x) == 16);
    assert(af_camera_screen_y(&cam, p.y) == 16);

    /* Center tracking: player at (200, 120) -> center (208, 128) -> cam (88, 48) */
    assert(af_player_init(&p, 200, 120, 16, 16, AF_INT_TO_FIXED(2)));
    assert(af_camera_follow(&cam, &p));
    assert(AF_FIXED_TO_INT(cam.x) == 88);
    assert(AF_FIXED_TO_INT(cam.y) == 48);
    assert(af_camera_screen_x(&cam, p.x) == 112);
    assert(af_camera_screen_y(&cam, p.y) == 72);

    /* Bottom-right clamp: player at (352, 232) -> max cam (384-240=144, 256-160=96) */
    assert(af_player_init(&p, 352, 232, 16, 16, AF_INT_TO_FIXED(2)));
    assert(af_camera_follow(&cam, &p));
    assert(AF_FIXED_TO_INT(cam.x) == 144);
    assert(AF_FIXED_TO_INT(cam.y) == 96);
    assert(af_camera_screen_x(&cam, p.x) == 208);
    assert(af_camera_screen_y(&cam, p.y) == 136);
}

static void test_scene_manager(void) {
    af_scene_mgr_t mgr;
    assert(af_scene_init(&mgr, AF_SCENE_TITLE));
    assert(mgr.current == AF_SCENE_TITLE);
    assert(mgr.entered_this_tick == true);

    /* Unrelated D-pad input keeps Title scene */
    assert(af_scene_update(&mgr, AF_INPUT_RIGHT) == AF_SCENE_TITLE);
    assert(mgr.entered_this_tick == false);
    assert(mgr.ticks_in_scene == 1);

    /* Pressing A enters 9-District City */
    assert(af_scene_update(&mgr, AF_INPUT_A) == AF_SCENE_CITY_WORLD);
    assert(mgr.current == AF_SCENE_CITY_WORLD);
    assert(mgr.previous == AF_SCENE_TITLE);
    assert(mgr.entered_this_tick == true);
    assert(mgr.ticks_in_scene == 0);

    /* Next tick clears entered_this_tick and increments ticks_in_scene */
    assert(af_scene_update(&mgr, 0) == AF_SCENE_CITY_WORLD);
    assert(mgr.entered_this_tick == false);
    assert(mgr.ticks_in_scene == 1);

    /* Pressing SELECT returns to Title */
    assert(af_scene_update(&mgr, AF_INPUT_SELECT) == AF_SCENE_TITLE);
    assert(mgr.current == AF_SCENE_TITLE);
    assert(mgr.entered_this_tick == true);

    /* Pressing R enters Pseudo-3D Street, and SELECT returns */
    assert(af_scene_update(&mgr, AF_INPUT_R) == AF_SCENE_PSEUDO3D_STREET);
    assert(mgr.current == AF_SCENE_PSEUDO3D_STREET);
    assert(af_scene_update(&mgr, AF_INPUT_SELECT) == AF_SCENE_TITLE);

    /* Pressing B enters Test Room, and SELECT returns */
    assert(af_scene_update(&mgr, AF_INPUT_B) == AF_SCENE_TEST_ROOM);
    assert(mgr.current == AF_SCENE_TEST_ROOM);
    assert(af_scene_update(&mgr, AF_INPUT_SELECT) == AF_SCENE_TITLE);

    /* Pressing START also enters 9-District City */
    assert(af_scene_update(&mgr, AF_INPUT_START) == AF_SCENE_CITY_WORLD);
    assert(mgr.current == AF_SCENE_CITY_WORLD);
}

int main(void) {
    test_input_validation();
    test_movement_and_aabb_collision();
    test_camera_follow_and_clamping();
    test_scene_manager();
    printf("[PASS] test_core_engine: Q24.8 movement, AABB collision, camera clamping, and scene manager verified.\n");
    return 0;
}
