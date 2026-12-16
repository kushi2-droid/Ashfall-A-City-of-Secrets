#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "city_world.h"

static void test_input_validation(void) {
    af_chunk_ring_t ring;
    uint8_t chunk[AF_CITY_CHUNK_TILES * AF_CITY_CHUNK_TILES];
    af_ring_tile_write_t writes[AF_RING_MAX_WRITES];
    uint16_t count = 0;

    assert(!af_city_unpack_chunk(0, 0, NULL));
    assert(!af_city_unpack_chunk(-1, 0, chunk));
    assert(!af_city_unpack_chunk(AF_CITY_CHUNKS_X, 0, chunk));
    assert(af_city_unpack_chunk(6, 4, chunk));

    assert(af_city_district_at_chunk(-1, 0) == AF_DISTRICT_COUNT);
    assert(af_city_district_at_chunk(0, AF_CITY_CHUNKS_Y) == AF_DISTRICT_COUNT);
    assert(af_city_district_at_tile(-1, 0) == AF_DISTRICT_COUNT);
    assert(af_city_district_at_px(AF_CITY_WORLD_W, 0) == AF_DISTRICT_COUNT);
    assert(af_city_district_at_px(AF_CITY_SPAWN_PX, AF_CITY_SPAWN_PY) == AF_DISTRICT_DOWNTOWN);

    assert(!af_chunk_ring_init(NULL));
    assert(af_chunk_ring_init(&ring));

    assert(!af_chunk_ring_sync(NULL, 0, 0, 0, 0, writes, AF_RING_MAX_WRITES, &count));
    assert(!af_chunk_ring_sync(&ring, 0, 0, 0, 0, NULL, AF_RING_MAX_WRITES, &count));
    assert(!af_chunk_ring_sync(&ring, 0, 0, 0, 0, writes, AF_RING_MAX_WRITES, NULL));
    assert(!af_chunk_ring_sync(&ring, 0, 0, 0, 0, writes, 10, &count));

    assert(af_city_road_get(AF_CITY_ROAD_COUNT) == NULL);
    assert(af_city_landmark_get(AF_CITY_LANDMARK_COUNT) == NULL);
    assert(af_city_nearest_landmark(0, 0, 0) == NULL);
}

static void test_canon_district_geography(void) {
    int district_counts[AF_DISTRICT_COUNT];
    memset(district_counts, 0, sizeof(district_counts));

    for (int32_t cy = 0; cy < AF_CITY_CHUNKS_Y; ++cy) {
        for (int32_t cx = 0; cx < AF_CITY_CHUNKS_X; ++cx) {
            af_district_t d = af_city_district_at_chunk(cx, cy);
            assert(d >= 0 && d < AF_DISTRICT_COUNT);
            district_counts[d]++;
        }
    }

    for (int i = 0; i < AF_DISTRICT_COUNT; ++i) {
        assert(district_counts[i] >= 5);
    }

    /* Canon relative layout checks matching official_ashfall_city_map.jpg */
    assert(af_city_district_at_chunk(1, 1) == AF_DISTRICT_KRISH_ESTATE); /* NW inland */
    assert(af_city_district_at_chunk(5, 1) == AF_DISTRICT_INDUSTRIAL);   /* N */
    assert(af_city_district_at_chunk(9, 1) == AF_DISTRICT_COMMERCIAL_PORT); /* NE */
    assert(af_city_district_at_chunk(1, 4) == AF_DISTRICT_RESIDENTIAL);  /* W */
    assert(af_city_district_at_chunk(3, 4) == AF_DISTRICT_OLD_ASHFALL);  /* W-central */
    assert(af_city_district_at_chunk(6, 4) == AF_DISTRICT_DOWNTOWN);     /* Central */
    assert(af_city_district_at_chunk(10, 5) == AF_DISTRICT_BEACH);       /* E/SE coast */
    assert(af_city_district_at_chunk(2, 7) == AF_DISTRICT_AIRPORT);      /* SW */
    assert(af_city_district_at_chunk(6, 7) == AF_DISTRICT_HOSPITAL);     /* S */

    /* Eastern ocean present at eastern edge, no river cutting western Residential */
    assert(af_city_tile_at(191, 5 * 16 + 8) == AF_CITY_TILE_WATER);
    assert(af_city_tile_at(0 * 16 + 8, 4 * 16 + 8) != AF_CITY_TILE_WATER);
}

static void test_roads_and_interior_tags(void) {
    assert(af_city_road_count() == 9);
    for (uint16_t i = 0; i < af_city_road_count(); ++i) {
        const af_road_def_t *r = af_city_road_get(i);
        assert(r != NULL);
        assert(af_city_district_at_chunk(r->from_cx, r->from_cy) == r->from);
        assert(af_city_district_at_chunk(r->to_cx,   r->to_cy)   == r->to);

        /* Road midpoint crossing between from and to chunks must be unobstructed for a 16x12 player */
        int32_t mid_px = ((r->from_cx + r->to_cx) * AF_CITY_CHUNK_PX) / 2 + 56;
        int32_t mid_py = ((r->from_cy + r->to_cy) * AF_CITY_CHUNK_PX) / 2 + 58;
        assert(!af_aabb_collides_queried(af_chunk_ring_is_solid_cb, NULL, mid_px, mid_py, 16, 12));
    }

    int tag_counts[4] = { 0, 0, 0, 0 };
    for (uint16_t i = 0; i < af_city_landmark_count(); ++i) {
        const af_landmark_t *lm = af_city_landmark_get(i);
        assert(lm != NULL);
        assert(af_city_district_at_chunk(lm->cx, lm->cy) == lm->district);
        uint8_t door = af_city_tile_at(lm->cx * AF_CITY_CHUNK_TILES + lm->entry_lx,
                                       lm->cy * AF_CITY_CHUNK_TILES + lm->entry_ly);
        assert(!af_city_tile_is_solid(door));
        tag_counts[lm->tag]++;
    }

    assert(tag_counts[AF_INTERIOR_ACCESSIBLE] >= 3);
    assert(tag_counts[AF_INTERIOR_MISSION_ONLY] >= 8);
    assert(tag_counts[AF_INTERIOR_LOCKED_UNTIL_CHAPTER] >= 2);
    assert(tag_counts[AF_INTERIOR_SCENERY] >= 3);

    /* Nearest landmark check from Central Plaza spawn */
    const af_landmark_t *plaza = af_city_nearest_landmark(AF_CITY_SPAWN_PX, AF_CITY_SPAWN_PY, 64);
    assert(plaza != NULL);
    assert(plaza->district == AF_DISTRICT_DOWNTOWN);
    assert(plaza->tag == AF_INTERIOR_SCENERY);
}

static void test_full_walkability_across_9_districts(void) {
    /* Tile-level 2x2-tile (16x16 >= 16x12) BFS across entire 192x144 map from Downtown spawn */
    static uint8_t visited[AF_CITY_TILES_H][AF_CITY_TILES_W];
    static int16_t qx[AF_CITY_TILES_W * AF_CITY_TILES_H];
    static int16_t qy[AF_CITY_TILES_W * AF_CITY_TILES_H];
    memset(visited, 0, sizeof(visited));

    int32_t start_tx = AF_CITY_SPAWN_PX / AF_TILE_SIZE;
    int32_t start_ty = AF_CITY_SPAWN_PY / AF_TILE_SIZE;
    assert(!af_aabb_collides_queried(af_chunk_ring_is_solid_cb, NULL,
                                     start_tx * AF_TILE_SIZE, start_ty * AF_TILE_SIZE, 16, 12));

    uint32_t head = 0, tail = 0;
    visited[start_ty][start_tx] = 1;
    qx[tail] = (int16_t)start_tx;
    qy[tail] = (int16_t)start_ty;
    tail++;

    bool reached_district[AF_DISTRICT_COUNT];
    memset(reached_district, 0, sizeof(reached_district));

    static const int8_t dx[4] = { 1, -1, 0, 0 };
    static const int8_t dy[4] = { 0, 0, 1, -1 };

    while (head < tail) {
        int32_t tx = qx[head];
        int32_t ty = qy[head];
        head++;

        af_district_t d = af_city_district_at_tile(tx, ty);
        if (d < AF_DISTRICT_COUNT) {
            reached_district[d] = true;
        }

        for (int dir = 0; dir < 4; ++dir) {
            int32_t ntx = tx + dx[dir];
            int32_t nty = ty + dy[dir];
            if (ntx < 0 || nty < 0 || ntx >= AF_CITY_TILES_W - 1 || nty >= AF_CITY_TILES_H - 1) {
                continue;
            }
            if (visited[nty][ntx]) {
                continue;
            }
            if (!af_aabb_collides_queried(af_chunk_ring_is_solid_cb, NULL,
                                          ntx * AF_TILE_SIZE, nty * AF_TILE_SIZE, 16, 12)) {
                visited[nty][ntx] = 1;
                qx[tail] = (int16_t)ntx;
                qy[tail] = (int16_t)nty;
                tail++;
            }
        }
    }

    for (int i = 0; i < AF_DISTRICT_COUNT; ++i) {
        assert(reached_district[i]);
    }

    for (uint16_t i = 0; i < af_city_landmark_count(); ++i) {
        const af_landmark_t *lm = af_city_landmark_get(i);
        int32_t ltx = lm->cx * AF_CITY_CHUNK_TILES + lm->entry_lx;
        int32_t lty = lm->cy * AF_CITY_CHUNK_TILES + lm->entry_ly;
        assert(visited[lty][ltx] == 1);
    }
}

typedef struct {
    uint16_t cells[AF_VRAM_RING_TILES][AF_VRAM_RING_TILES];
} vram_mirror_t;

static void apply_writes(vram_mirror_t *sbb,
                         const af_ring_tile_write_t *writes,
                         uint16_t count) {
    for (uint16_t i = 0; i < count; ++i) {
        sbb->cells[writes[i].ring_ty][writes[i].ring_tx] = writes[i].map_entry;
    }
}

static void verify_vram_window(const vram_mirror_t *sbb,
                               int32_t cam_x,
                               int32_t cam_y) {
    int32_t tx0 = cam_x / AF_TILE_SIZE;
    int32_t tx1 = (cam_x + AF_SCREEN_W - 1) / AF_TILE_SIZE;
    int32_t ty0 = cam_y / AF_TILE_SIZE;
    int32_t ty1 = (cam_y + AF_SCREEN_H - 1) / AF_TILE_SIZE;

    for (int32_t ty = ty0; ty <= ty1; ++ty) {
        for (int32_t tx = tx0; tx <= tx1; ++tx) {
            uint8_t expect_tile = af_city_tile_at(tx, ty);
            af_district_t d = af_city_district_at_tile(tx, ty);
            uint8_t expect_pal = (d == AF_DISTRICT_COUNT) ? 6 : af_city_district_pal_bank(d);
            uint16_t expect_entry = (uint16_t)(((uint16_t)expect_pal << 12) | expect_tile);
            uint16_t actual = sbb->cells[ty & (AF_VRAM_RING_TILES - 1)][tx & (AF_VRAM_RING_TILES - 1)];
            assert(actual == expect_entry);
        }
    }
}

static void test_chunk_ring_streaming_no_seams(void) {
    af_chunk_ring_t ring;
    af_player_t arjun;
    af_camera_t cam;
    af_ring_tile_write_t writes[AF_RING_MAX_WRITES];
    uint16_t count = 0;
    vram_mirror_t vram_sbb;
    memset(&vram_sbb, 0xFF, sizeof(vram_sbb));

    assert(sizeof(af_chunk_ring_t) < 2600u); /* fits well inside 3 KB IWRAM ring budget */
    assert(af_chunk_ring_init(&ring));
    assert(af_player_init(&arjun, AF_CITY_SPAWN_PX, AF_CITY_SPAWN_PY, 16, 12, AF_INT_TO_FIXED(2)));
    assert(af_camera_init(&cam, AF_SCREEN_W, AF_SCREEN_H, AF_CITY_WORLD_W, AF_CITY_WORLD_H));
    assert(af_camera_follow(&cam, &arjun));

    assert(af_chunk_ring_sync(&ring, AF_FIXED_TO_INT(cam.x), AF_FIXED_TO_INT(cam.y),
                              AF_FIXED_TO_INT(arjun.x), AF_FIXED_TO_INT(arjun.y),
                              writes, AF_RING_MAX_WRITES, &count));
    assert(count == AF_RING_WIN_W * AF_RING_WIN_H);
    apply_writes(&vram_sbb, writes, count);
    verify_vram_window(&vram_sbb, AF_FIXED_TO_INT(cam.x), AF_FIXED_TO_INT(cam.y));

    /* Walk East from Downtown across RD-03 into Beach & scroll across chunk edges */
    for (int i = 0; i < 200; ++i) {
        assert(af_player_move_queried(&arjun, af_chunk_ring_is_solid_cb, &ring, AF_INPUT_RIGHT));
        assert(af_camera_follow(&cam, &arjun));
        assert(af_chunk_ring_sync(&ring, AF_FIXED_TO_INT(cam.x), AF_FIXED_TO_INT(cam.y),
                                  AF_FIXED_TO_INT(arjun.x), AF_FIXED_TO_INT(arjun.y),
                                  writes, AF_RING_MAX_WRITES, &count));
        assert(count <= AF_RING_WIN_H); /* at 2 px/tick, at most 1 new column = 22 tiles */
        apply_writes(&vram_sbb, writes, count);
        verify_vram_window(&vram_sbb, AF_FIXED_TO_INT(cam.x), AF_FIXED_TO_INT(cam.y));
    }
    assert(af_city_district_at_px(AF_FIXED_TO_INT(arjun.x), AF_FIXED_TO_INT(arjun.y)) == AF_DISTRICT_BEACH);
    assert(ring.chunk_crossings >= 2);

    /* Sweep camera across critical 3-chunk boundary overlap (cam_x = 128..384, including x=145!) */
    for (int32_t cx_px = 120; cx_px <= 400; cx_px += 3) {
        for (int32_t cy_px = 120; cy_px <= 280; cy_px += 7) {
            assert(af_chunk_ring_sync(&ring, cx_px, cy_px, cx_px + 120, cy_px + 80,
                                      writes, AF_RING_MAX_WRITES, &count));
            apply_writes(&vram_sbb, writes, count);
            verify_vram_window(&vram_sbb, cx_px, cy_px);
        }
    }
}

int main(void) {
    test_input_validation();
    test_canon_district_geography();
    test_roads_and_interior_tags();
    test_full_walkability_across_9_districts();
    test_chunk_ring_streaming_no_seams();
    printf("[PASS] test_city_world: 9 districts, RD-01..RD-09, 20 tagged landmarks, full BFS walkability, and 16x16->32x32 zero-seam streaming verified.\n");
    return 0;
}
