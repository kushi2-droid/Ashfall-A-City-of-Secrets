#include <assert.h>
#include <stdio.h>
#include "pseudo3d.h"

static void test_parallax_scroll(void) {
    assert(af_parallax_scroll(0, AF_ROOF_PARALLAX_Q8) == 0);
    assert(af_parallax_scroll(-AF_INT_TO_FIXED(5), AF_ROOF_PARALLAX_Q8) == 0);
    assert(af_parallax_scroll(AF_INT_TO_FIXED(100), AF_ROOF_PARALLAX_Q8) == 112);
    assert(af_parallax_scroll(AF_INT_TO_FIXED(200), AF_ROOF_PARALLAX_Q8) == 224);
    assert(af_parallax_scroll(AF_INT_TO_FIXED(272), AF_ROOF_PARALLAX_Q8) == 304);

    /* Centered 1.12x parallax keeps roofs aligned at street center (136, 48) */
    assert(af_parallax_scroll_centered(AF_INT_TO_FIXED(136), AF_INT_TO_FIXED(136), AF_ROOF_PARALLAX_Q8) == 136);
    assert(af_parallax_scroll_centered(AF_INT_TO_FIXED(272), AF_INT_TO_FIXED(136), AF_ROOF_PARALLAX_Q8) == 288);
    assert(af_parallax_scroll_centered(0, AF_INT_TO_FIXED(136), AF_ROOF_PARALLAX_Q8) == -16);
}

static void test_depth_sort_by_ground_y(void) {
    af_depth_sprite_t sprites[4];
    uint16_t indices[4];
    uint16_t active = 0;

    /* Validation */
    assert(!af_depth_sort_indices(NULL, 4, indices, &active));
    assert(!af_depth_sort_indices(sprites, 4, NULL, &active));
    assert(!af_depth_sort_indices(sprites, 4, indices, NULL));
    assert(!af_depth_sort_indices(sprites, AF_MAX_DEPTH_SPRITES + 1, indices, &active));

    /* Sprite 0: tall object (screen_y=50, ground_y=120) */
    sprites[0].screen_x = 100; sprites[0].screen_y = 50; sprites[0].ground_y = 120; sprites[0].active = true;
    /* Sprite 1: inactive */
    sprites[1].screen_x = 10;  sprites[1].screen_y = 10; sprites[1].ground_y = 200; sprites[1].active = false;
    /* Sprite 2: lower top_y than sprite 0, but LARGER ground_y (closest to camera!) */
    sprites[2].screen_x = 110; sprites[2].screen_y = 80; sprites[2].ground_y = 148; sprites[2].active = true;
    /* Sprite 3: furthest north (smallest ground_y) */
    sprites[3].screen_x = 120; sprites[3].screen_y = 40; sprites[3].ground_y = 90;  sprites[3].active = true;

    assert(af_depth_sort_indices(sprites, 4, indices, &active));
    assert(active == 3);
    /* Frontmost (largest ground_y = 148) gets OAM slot 0, then 120, then 90 */
    assert(indices[0] == 2);
    assert(indices[1] == 0);
    assert(indices[2] == 3);
}

static void test_street_collision_alignment(void) {
    af_tilemap_t street;
    af_player_t arjun;

    assert(af_tilemap_init(&street, AF_STREET_COLS, AF_STREET_ROWS, af_street_tiles()));

    /* Building A solid footprint is cols 8..21 (x=64..175), rows 9..13 (y=72..111) */
    assert(af_tilemap_is_solid_tile(&street, 8, 9));
    assert(af_tilemap_is_solid_tile(&street, 21, 13));
    /* Back alley behind Building A (row 8, y=64..71) is walkable */
    assert(!af_tilemap_is_solid_tile(&street, 12, 8));
    /* Center passage between Building A and B (cols 22..29) is walkable */
    assert(!af_tilemap_is_solid_tile(&street, 25, 11));
    /* Eastern coastline wall begins at col 53 (x=424) */
    assert(!af_tilemap_is_solid_tile(&street, 52, 16));
    assert(af_tilemap_is_solid_tile(&street, 53, 16));

    /* Arjun spawns on sidewalk in front of Building A: (112, 120), 16x12 foot AABB */
    assert(af_player_init(&arjun, 112, 120, 16, 12, AF_INT_TO_FIXED(2)));
    assert(!af_aabb_collides_tilemap(&street, 112, 120, 16, 12));

    /* Walking up into Building A front facade stops flush at y=112 (row 14, outside row 13) */
    for (int i = 0; i < 10; ++i) {
        assert(af_player_move(&arjun, &street, AF_INPUT_UP));
    }
    assert(AF_FIXED_TO_INT(arjun.y) == 112);

    /* Walking behind Building A in the north alley (x=112, y=58, foot 58..69) is valid */
    assert(af_player_init(&arjun, 112, 58, 16, 12, AF_INT_TO_FIXED(2)));
    assert(!af_aabb_collides_tilemap(&street, 112, 58, 16, 12));
    for (int i = 0; i < 10; ++i) {
        assert(af_player_move(&arjun, &street, AF_INPUT_DOWN));
    }
    /* Stops flush against north wall of Building A (y + 12 = 72 -> y = 60) */
    assert(AF_FIXED_TO_INT(arjun.y) == 60);
}

int main(void) {
    test_parallax_scroll();
    test_depth_sort_by_ground_y();
    test_street_collision_alignment();
    printf("[PASS] test_pseudo3d: 1.12x parallax, O(N+B) depth sorting, and street collision alignment verified.\n");
    return 0;
}
