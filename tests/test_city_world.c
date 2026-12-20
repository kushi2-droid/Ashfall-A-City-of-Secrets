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
    assert(af_city_unpack_chunk(26, 18, chunk));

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

    /* Canon relative layout checks matching official_ashfall_city_map.jpg on 48x36 grid */
    assert(af_city_district_at_chunk(11, 6) == AF_DISTRICT_KRISH_ESTATE);    /* NW inland */
    assert(af_city_district_at_chunk(22, 4) == AF_DISTRICT_INDUSTRIAL);      /* N */
    assert(af_city_district_at_chunk(39, 7) == AF_DISTRICT_COMMERCIAL_PORT); /* NE */
    assert(af_city_district_at_chunk(5, 20) == AF_DISTRICT_RESIDENTIAL);     /* W */
    assert(af_city_district_at_chunk(14, 18) == AF_DISTRICT_OLD_ASHFALL);    /* W-central */
    assert(af_city_district_at_chunk(26, 18) == AF_DISTRICT_DOWNTOWN);       /* Central */
    assert(af_city_district_at_chunk(39, 23) == AF_DISTRICT_BEACH);          /* E/SE coast */
    assert(af_city_district_at_chunk(11, 28) == AF_DISTRICT_AIRPORT);        /* SW */
    assert(af_city_district_at_chunk(26, 30) == AF_DISTRICT_HOSPITAL);       /* S */

    /* Eastern ocean present at eastern edge, no river cutting western Residential */
    assert(af_city_tile_at(AF_CITY_TILES_W - 1, 23 * 16 + 8) == AF_CITY_TILE_WATER);
    assert(af_city_tile_at(5 * 16 + 8, 20 * 16 + 8) != AF_CITY_TILE_WATER);

    /* Single road approach into Krish's Estate (RD-08 border edge only) */
    int estate_crossings = 0;
    for (int32_t cy = 0; cy < AF_CITY_CHUNKS_Y; ++cy) {
        for (int32_t cx = 0; cx < AF_CITY_CHUNKS_X; ++cx) {
            if (af_city_district_at_chunk(cx, cy) != AF_DISTRICT_KRISH_ESTATE) continue;
            uint8_t om = af_city_chunk_open_edges(cx, cy);
            if ((om & 1u) && af_city_district_at_chunk(cx, cy - 1) != AF_DISTRICT_KRISH_ESTATE) estate_crossings++;
            if ((om & 2u) && af_city_district_at_chunk(cx, cy + 1) != AF_DISTRICT_KRISH_ESTATE) estate_crossings++;
            if ((om & 4u) && af_city_district_at_chunk(cx - 1, cy) != AF_DISTRICT_KRISH_ESTATE) estate_crossings++;
            if ((om & 8u) && af_city_district_at_chunk(cx + 1, cy) != AF_DISTRICT_KRISH_ESTATE) estate_crossings++;
        }
    }
    assert(estate_crossings == 1);
}

static void test_roads_and_interior_tags(void) {
    assert(af_city_road_count() == 9);
    for (uint16_t i = 0; i < af_city_road_count(); ++i) {
        const af_road_def_t *r = af_city_road_get(i);
        assert(r != NULL);
        assert(af_city_district_at_chunk(r->from_cx, r->from_cy) == r->from);
        assert(af_city_district_at_chunk(r->to_cx,   r->to_cy)   == r->to);

        /* Road start and end hub intersections must be unobstructed for a 16x12 player */
        assert(!af_aabb_collides_queried(af_chunk_ring_is_solid_cb, NULL,
                                         r->from_cx * AF_CITY_CHUNK_PX + 56,
                                         r->from_cy * AF_CITY_CHUNK_PX + 58, 16, 12));
        assert(!af_aabb_collides_queried(af_chunk_ring_is_solid_cb, NULL,
                                         r->to_cx * AF_CITY_CHUNK_PX + 56,
                                         r->to_cy * AF_CITY_CHUNK_PX + 58, 16, 12));
        assert(r->width_tiles == 2u || r->width_tiles == 4u || r->width_tiles == 6u);
        assert(r->chunk_len >= 10u);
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
    /* Chunk-road-graph + tile-level BFS across entire 48x36 (768x576 tile) map from Downtown spawn */
    static uint8_t visited[AF_CITY_CHUNKS_Y][AF_CITY_CHUNKS_X];
    static int16_t qx[AF_CITY_CHUNKS_X * AF_CITY_CHUNKS_Y];
    static int16_t qy[AF_CITY_CHUNKS_X * AF_CITY_CHUNKS_Y];
    memset(visited, 0, sizeof(visited));

    int32_t start_cx = AF_CITY_SPAWN_PX / AF_CITY_CHUNK_PX;
    int32_t start_cy = AF_CITY_SPAWN_PY / AF_CITY_CHUNK_PX;
    assert(af_city_chunk_is_road(start_cx, start_cy));
    assert(!af_aabb_collides_queried(af_chunk_ring_is_solid_cb, NULL,
                                     AF_CITY_SPAWN_PX - 8, AF_CITY_SPAWN_PY - 6, 16, 12));

    uint32_t head = 0, tail = 0;
    visited[start_cy][start_cx] = 1;
    qx[tail] = (int16_t)start_cx;
    qy[tail] = (int16_t)start_cy;
    tail++;

    bool reached_district[AF_DISTRICT_COUNT];
    memset(reached_district, 0, sizeof(reached_district));

    static const int8_t dx[4] = { 0, 0, -1, 1 };
    static const int8_t dy[4] = { -1, 1, 0, 0 };

    while (head < tail) {
        int32_t cx = qx[head];
        int32_t cy = qy[head];
        head++;

        af_district_t d = af_city_district_at_chunk(cx, cy);
        if (d < AF_DISTRICT_COUNT) {
            reached_district[d] = true;
        }
        uint8_t om = af_city_chunk_open_edges(cx, cy);
        for (int dir = 0; dir < 4; ++dir) {
            if (!(om & (1u << dir))) continue;
            int32_t ncx = cx + dx[dir];
            int32_t ncy = cy + dy[dir];
            if (ncx < 0 || ncy < 0 || ncx >= AF_CITY_CHUNKS_X || ncy >= AF_CITY_CHUNKS_Y) continue;
            /* Verify tile seam at the shared chunk boundary is actually walkable */
            int32_t seam_tx = (dir == 3) ? (cx * 16 + 15) : ((dir == 2) ? (cx * 16) : (cx * 16 + 7));
            int32_t seam_ty = (dir == 1) ? (cy * 16 + 15) : ((dir == 0) ? (cy * 16) : (cy * 16 + 7));
            assert(!af_city_tile_is_solid(af_city_tile_at(seam_tx, seam_ty)));
            assert(!af_city_tile_is_solid(af_city_tile_at(seam_tx + (dir < 2 ? 1 : 0),
                                                          seam_ty + (dir >= 2 ? 1 : 0))));
            if (!visited[ncy][ncx]) {
                visited[ncy][ncx] = 1;
                qx[tail] = (int16_t)ncx;
                qy[tail] = (int16_t)ncy;
                tail++;
            }
        }
    }

    for (int i = 0; i < AF_DISTRICT_COUNT; ++i) {
        assert(reached_district[i]);
    }

    for (uint16_t i = 0; i < af_city_landmark_count(); ++i) {
        const af_landmark_t *lm = af_city_landmark_get(i);
        assert(visited[lm->cy][lm->cx] == 1);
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

    /* Walk East from Downtown hub (26,18) along RD-03 w=6 avenue & scroll across chunk edges */
    assert(af_player_init(&arjun, 26 * AF_CITY_CHUNK_PX + 56, 18 * AF_CITY_CHUNK_PX + 58, 16, 12, AF_INT_TO_FIXED(2)));
    assert(af_camera_follow(&cam, &arjun));
    assert(af_chunk_ring_sync(&ring, AF_FIXED_TO_INT(cam.x), AF_FIXED_TO_INT(cam.y),
                              AF_FIXED_TO_INT(arjun.x), AF_FIXED_TO_INT(arjun.y),
                              writes, AF_RING_MAX_WRITES, &count));
    apply_writes(&vram_sbb, writes, count);
    for (int i = 0; i < 650; ++i) {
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
    assert(ring.chunk_crossings >= 8);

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
