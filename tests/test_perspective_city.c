#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "perspective_city.h"
#include "road_tile_kit.h"
#include "street_life.h"

static void test_input_validation_and_trig(void) {
    af_persp_vehicle_t veh;
    af_persp_scanline_t lines[AF_PERSP_SCANLINE_COUNT];
    af_affine_ring_t ring;
    af_affine_chunk_write_t writes[AF_AFFINE_DIRTY_MAX];
    uint16_t count = 0;
    af_persp_billboard_t bb;
    uint32_t gauge_tiles[AF_HUD_GAUGE_TILES][8];
    uint32_t bar_tiles[AF_HUD_BAR_TILES][8];

    assert(af_persp_cos_q8(0) == 256);
    assert(af_persp_sin_q8(0) == 0);
    assert(af_persp_cos_q8(64) == 0);
    assert(af_persp_sin_q8(64) == 256);
    assert(af_persp_cos_q8(192) == 0);
    assert(af_persp_sin_q8(192) == -256);

    assert(!af_persp_vehicle_init(NULL, 100, 100, 0));
    assert(!af_persp_vehicle_init(&veh, -1, 100, 0));
    assert(!af_persp_vehicle_init(&veh, AF_CITY_WORLD_W, 100, 0));
    assert(af_persp_vehicle_init(&veh, AF_CITY_SPAWN_PX, AF_CITY_SPAWN_PY, 192));

    assert(!af_persp_vehicle_update(NULL, NULL, 0));
    assert(!af_persp_build_scanlines(NULL, lines));
    assert(!af_persp_build_scanlines(&veh, NULL));

    assert(!af_affine_ring_init(NULL));
    assert(af_affine_ring_init(&ring));
    assert(!af_affine_ring_sync(NULL, 0, 0, writes, AF_AFFINE_DIRTY_MAX, &count));
    assert(!af_affine_ring_sync(&ring, 0, 0, NULL, AF_AFFINE_DIRTY_MAX, &count));
    assert(!af_affine_ring_sync(&ring, 0, 0, writes, AF_AFFINE_DIRTY_MAX, NULL));
    assert(!af_affine_ring_sync(&ring, 0, 0, writes, 0, &count));

    assert(!af_persp_project_billboard(0, 0, 192, NULL));
    memset(&bb, 0, sizeof(bb));
    bb.kind = AF_BILLBOARD_KIND_COUNT;
    assert(!af_persp_project_billboard(0, 0, 192, &bb));

    assert(!af_hud_render_minimap_4bpp(100, 100, 0, NULL, NULL));
    assert(!af_hud_render_speedo_4bpp(0, NULL));
    assert(!af_hud_render_progress_bar_4bpp(10, 0, bar_tiles));
    assert(!af_hud_render_progress_bar_4bpp(10, 48, NULL));
    assert(af_hud_render_minimap_4bpp(AF_CITY_SPAWN_PX, AF_CITY_SPAWN_PY, 192, NULL, gauge_tiles));
    assert(af_hud_render_speedo_4bpp(AF_PERSP_MAX_SPEED_Q8 / 2, gauge_tiles));
    assert(af_hud_render_progress_bar_4bpp(24, 48, bar_tiles));
}

static void test_perspective_scanlines_and_billboards(void) {
    af_persp_vehicle_t veh;
    af_persp_scanline_t lines[AF_PERSP_SCANLINE_COUNT];
    assert(af_persp_vehicle_init(&veh, AF_CITY_SPAWN_PX, AF_CITY_SPAWN_PY, 192)); /* facing North */
    assert(af_persp_build_scanlines(&veh, lines));

    /* Horizon line (y=66) has larger world step PA & soft mist blend than foreground line (y=159) */
    assert(lines[0].pa > lines[AF_PERSP_SCANLINE_COUNT - 1].pa);
    assert(lines[0].pc == 0 && lines[AF_PERSP_SCANLINE_COUNT - 1].pc == 0);
    assert(lines[0].bg2x >= 0 && lines[0].bg2x < (512 << 8));
    assert(lines[0].bg2y >= 0 && lines[0].bg2y < (512 << 8));
    assert((lines[0].bldalpha & 0x1Fu) < 16u);
    assert(lines[AF_PERSP_SCANLINE_COUNT - 1].bldalpha == 0x0010u);

    /* Near billboard must project lower on screen & larger scale (smaller PA) than far billboard */
    int32_t cam_x = 0, cam_y = 0;
    af_persp_camera_eye(&veh, &cam_x, &cam_y);
    assert(cam_x == AF_CITY_SPAWN_PX && cam_y == AF_CITY_SPAWN_PY + AF_PERSP_EYE_BACK_PX);

    af_persp_billboard_t near_bb = { 0 };
    near_bb.world_x = cam_x + 20;
    near_bb.world_y = cam_y - 72;
    near_bb.kind    = AF_BILLBOARD_LAMP;
    assert(af_persp_project_billboard(cam_x, cam_y, veh.yaw, &near_bb));
    assert(near_bb.visible);

    af_persp_billboard_t far_bb = { 0 };
    far_bb.world_x = cam_x + 20;
    far_bb.world_y = cam_y - 170;
    far_bb.kind    = AF_BILLBOARD_LAMP;
    assert(af_persp_project_billboard(cam_x, cam_y, veh.yaw, &far_bb));
    assert(far_bb.visible);

    assert(near_bb.foot_y > far_bb.foot_y);
    assert(near_bb.scale_pa_q8 < far_bb.scale_pa_q8);
    assert(near_bb.screen_x > far_bb.screen_x); /* right-hand perspective converges toward center */

    af_persp_billboard_t bbs[AF_PERSP_MAX_BILLBOARDS];
    uint16_t nb = af_persp_collect_billboards(&veh, bbs, AF_PERSP_MAX_BILLBOARDS);
    assert(nb > 0 && nb <= AF_PERSP_MAX_BILLBOARDS);
    for (uint16_t i = 1; i < nb; ++i) {
        assert(bbs[i - 1].depth_z >= bbs[i].depth_z); /* strictly sorted back-to-front */
    }
}

static void test_affine_ring_streaming_and_drive(void) {
    af_chunk_ring_t c_ring;
    af_affine_ring_t a_ring;
    af_persp_vehicle_t veh;
    af_affine_chunk_write_t writes[AF_AFFINE_DIRTY_MAX];
    uint16_t count = 0;

    assert(af_chunk_ring_init(&c_ring));
    assert(af_affine_ring_init(&a_ring));
    assert(af_persp_vehicle_init(&veh, AF_CITY_SPAWN_PX, AF_CITY_SPAWN_PY, 192));

    assert(af_affine_ring_sync(&a_ring, AF_FIXED_TO_INT(veh.x), AF_FIXED_TO_INT(veh.y),
                               writes, AF_AFFINE_DIRTY_MAX, &count));
    assert(count == 16); /* full 4x4 affine chunk ring on init */
    for (uint16_t w_i = 0; w_i < count; ++w_i) {
        for (int k = 0; k < AF_CITY_CHUNK_TILES * AF_CITY_CHUNK_TILES; ++k) {
            assert(writes[w_i].entries[k] < AF_AFFINE_KIT_USED_TILES);
        }
    }

    /* Second sync without moving produces 0 dirty chunks */
    assert(af_affine_ring_sync(&a_ring, AF_FIXED_TO_INT(veh.x), AF_FIXED_TO_INT(veh.y),
                               writes, AF_AFFINE_DIRTY_MAX, &count));
    assert(count == 0);

    /* Accelerate North along RD-02 (26,18 -> 26,4 -> Industrial) */
    for (int i = 0; i < 320; ++i) {
        assert(af_persp_vehicle_update(&veh, &c_ring, AF_INPUT_UP));
    }
    assert(veh.speed_q8 == AF_PERSP_MAX_SPEED_Q8);
    assert(AF_FIXED_TO_INT(veh.y) < AF_CITY_SPAWN_PY - 1000);
    assert(af_city_district_at_px(AF_FIXED_TO_INT(veh.x), AF_FIXED_TO_INT(veh.y)) == AF_DISTRICT_INDUSTRIAL);

    /* Steering Left & Right updates yaw_q8 smoothly, cam_yaw_q8 elastic chase, lean_px, and sky parallax */
    int32_t sky0 = af_persp_sky_scroll_x_q8(veh.cam_yaw_q8);
    uint16_t yq0 = veh.yaw_q8;
    for (int i = 0; i < 6; ++i) {
        assert(af_persp_vehicle_update(&veh, &c_ring, AF_INPUT_LEFT));
    }
    assert(veh.steer == -1);
    assert(veh.lean_px < 0);
    assert(veh.yaw_q8 != yq0);
    assert(veh.cam_yaw_q8 != veh.yaw_q8);
    assert(af_persp_sky_scroll_x_q8(veh.cam_yaw_q8) != sky0);
    assert(af_persp_vehicle_update(&veh, &c_ring, AF_INPUT_RIGHT));
    assert(veh.steer == 1);

    /* Solid collision against 3D building sprites (x0+18, y0+16), secondary blocks, and lamps + glancing slide */
    int32_t dwn_x0 = 26 * AF_CITY_CHUNK_PX;
    int32_t dwn_y0 = 18 * AF_CITY_CHUNK_PX;
    assert(af_persp_vehicle_init(&veh, dwn_x0 + 18, dwn_y0 + 36, 192)); /* facing North into Central Plaza NW prop */
    for (int i = 0; i < 30; ++i) {
        assert(af_persp_vehicle_update(&veh, &c_ring, AF_INPUT_UP));
    }
    assert(AF_FIXED_TO_INT(veh.y) >= dwn_y0 + 27); /* stops cleanly at building perimeter, never passes through */

    /* Glancing diagonal slide retains speed along unobstructed axis */
    assert(af_persp_vehicle_init(&veh, dwn_x0 + 18, dwn_y0 + 33, 176)); /* North-West into South wall */
    int32_t slide_x0 = AF_FIXED_TO_INT(veh.x);
    for (int i = 0; i < 12; ++i) {
        assert(af_persp_vehicle_update(&veh, &c_ring, AF_INPUT_UP));
    }
    assert(AF_FIXED_TO_INT(veh.x) < slide_x0);
    assert(veh.speed_q8 > 0);

    int32_t ind_x0 = 22 * AF_CITY_CHUNK_PX;
    int32_t ind_y0 = 4 * AF_CITY_CHUNK_PX;
    assert(af_persp_vehicle_init(&veh, ind_x0 + 36, ind_y0 + 52, 192)); /* facing North into curb beacon at (x0+36, y0+36) */
    for (int i = 0; i < 20; ++i) {
        assert(af_persp_vehicle_update(&veh, &c_ring, AF_INPUT_UP));
    }
    assert(AF_FIXED_TO_INT(veh.y) >= ind_y0 + 39);
}

static void test_district_billboards_and_sky_trans(void) {
    af_persp_billboard_t probe;
    for (uint8_t k = 0; k < AF_BILLBOARD_KIND_COUNT; ++k) {
        memset(&probe, 0, sizeof(probe));
        probe.world_x = 120;
        probe.world_y = 20;
        probe.kind    = k;
        assert(af_persp_project_billboard(100, 120, 192, &probe));
        assert(probe.visible);
        assert(probe.pal_bank >= 2u && probe.pal_bank <= 7u);
        assert(probe.native_w == 16u || probe.native_w == 32u || probe.native_w == 64u);
        assert(probe.native_h == 16u || probe.native_h == 32u || probe.native_h == 64u);
    }

    static const struct {
        af_district_t       dist;
        int32_t             cx;
        int32_t             cy;
        af_billboard_kind_t must_a;
        af_billboard_kind_t must_b;
    } k_dist_probes[AF_DISTRICT_COUNT] = {
        { AF_DISTRICT_DOWNTOWN,        26, 18, AF_BILLBOARD_BLDG,       AF_BILLBOARD_LAMP      },
        { AF_DISTRICT_OLD_ASHFALL,     14, 18, AF_BILLBOARD_BRICK,      AF_BILLBOARD_HOUSE     },
        { AF_DISTRICT_RESIDENTIAL,      5, 20, AF_BILLBOARD_HOUSE,      AF_BILLBOARD_TREE      },
        { AF_DISTRICT_KRISH_ESTATE,    11,  6, AF_BILLBOARD_PINE,       AF_BILLBOARD_LAMP      },
        { AF_DISTRICT_INDUSTRIAL,      22,  4, AF_BILLBOARD_SMOKESTACK, AF_BILLBOARD_CRANE     },
        { AF_DISTRICT_COMMERCIAL_PORT, 39,  7, AF_BILLBOARD_CRANE,      AF_BILLBOARD_CONTAINER },
        { AF_DISTRICT_BEACH,           39, 23, AF_BILLBOARD_PALM,       AF_BILLBOARD_LAMP      },
        { AF_DISTRICT_HOSPITAL,        26, 30, AF_BILLBOARD_HOSPITAL,   AF_BILLBOARD_TREE      },
        { AF_DISTRICT_AIRPORT,         11, 28, AF_BILLBOARD_TOWER,      AF_BILLBOARD_HANGAR    }
    };

    for (int d = 0; d < AF_DISTRICT_COUNT; ++d) {
        int32_t px = k_dist_probes[d].cx * AF_CITY_CHUNK_PX + 56;
        int32_t py = k_dist_probes[d].cy * AF_CITY_CHUNK_PX + 112;
        assert(af_city_district_at_px(px, py) == k_dist_probes[d].dist);

        af_persp_vehicle_t veh;
        assert(af_persp_vehicle_init(&veh, px, py, 192)); /* facing North across chunk */

        af_persp_billboard_t bbs[AF_PERSP_MAX_BILLBOARDS];
        uint32_t kind_mask = 0;
        for (int pass = 0; pass < 4; ++pass) {
            veh.yaw = (uint8_t)(192u + pass * 64u);
            veh.yaw_q8 = (uint16_t)((uint16_t)veh.yaw << 8);
            veh.cam_yaw_q8 = veh.yaw_q8;
            uint16_t nb = af_persp_collect_billboards(&veh, bbs, AF_PERSP_MAX_BILLBOARDS);
            for (uint16_t i = 0; i < nb; ++i) {
                kind_mask |= (1u << bbs[i].kind);
            }
        }
        assert((kind_mask & (1u << k_dist_probes[d].must_a)) != 0u);
        assert((kind_mask & (1u << k_dist_probes[d].must_b)) != 0u);
    }

    /* Smooth zero-pop skyline transition state machine & RGB555 mist blend */
    af_sky_trans_t st;
    assert(!af_sky_trans_init(NULL, AF_DISTRICT_DOWNTOWN));
    assert(!af_sky_trans_init(&st, AF_DISTRICT_COUNT));
    assert(af_sky_trans_init(&st, AF_DISTRICT_DOWNTOWN));
    assert(!st.swapping && st.active_slot == 0u && st.active_dist == AF_DISTRICT_DOWNTOWN);

    assert(!af_sky_trans_request(NULL, AF_DISTRICT_INDUSTRIAL));
    assert(!af_sky_trans_request(&st, AF_DISTRICT_COUNT));
    assert(af_sky_trans_request(&st, AF_DISTRICT_INDUSTRIAL));
    assert(st.swapping && st.target_dist == AF_DISTRICT_INDUSTRIAL);

    uint16_t covered_tiles = 0;
    for (int f = 1; f <= (int)AF_SKY_FADE_TOTAL_STEPS; ++f) {
        assert(af_sky_trans_step(&st));
        if (f < (int)AF_SKY_FADE_HALF_STEPS) {
            uint16_t start = 0, cnt = 0;
            assert(st.streaming_tiles && !st.swap_map_now);
            af_sky_trans_tile_slice(st.stream_slice_idx, 160u, &start, &cnt);
            assert(cnt > 0u && cnt <= AF_SKY_STREAM_TILES);
            covered_tiles = (uint16_t)(covered_tiles + cnt);
        } else if (f == (int)AF_SKY_FADE_HALF_STEPS) {
            assert(st.swap_map_now && !st.streaming_tiles);
            assert(st.mist_q4 == 16u);
            assert(st.active_slot == 1u);
            assert(st.active_dist == AF_DISTRICT_INDUSTRIAL);
        } else if (f < (int)AF_SKY_FADE_TOTAL_STEPS) {
            assert(!st.swap_map_now && !st.streaming_tiles);
            assert(st.mist_q4 < 16u);
        } else {
            assert(!st.swapping && st.mist_q4 == 0u && st.step == 0u);
        }
    }
    assert(covered_tiles == 160u);

    /* RGB555 lerp endpoints and 50% midpoint */
    assert(af_persp_lerp_rgb555(0x0000u, 0x7FFFu, 0u) == 0x0000u);
    assert(af_persp_lerp_rgb555(0x0000u, 0x7FFFu, 16u) == 0x7FFFu);
    assert(af_persp_lerp_rgb555(0x0000u, 0x7BDEu, 8u) == 0x3DEFu);

    /* Stage 1 debug top-down map generator (48x36 chunks -> 18x14 4bpp tiles) */
    uint32_t dbg_tiles[AF_DEBUG_MAP_TILES][8];
    assert(!af_debug_map_render_4bpp(NULL));
    assert(af_debug_map_render_4bpp(dbg_tiles));
    uint32_t nonzero_words = 0;
    for (uint32_t t = 0; t < AF_DEBUG_MAP_TILES; ++t) {
        for (int r = 0; r < 8; ++r) {
            if (dbg_tiles[t][r] != 0u) nonzero_words++;
        }
    }
    assert(nonzero_words > 1000u);
}

static void test_stage2_road_tile_kit(void) {
    assert(AF_ROAD_KIT_SHARED_TILES == 64u);
    assert(AF_AFFINE_KIT_USED_TILES == 100u);
    assert(AF_AFFINE_KIT_USED_TILES <= AF_AFFINE_KIT_MAX_TILES);
    assert(AF_AFFINE_KIT_FREE_TILES == 156u);
    assert(AF_AFFINE_KIT_FREE_PER_DIST == 17u);

    uint16_t pal[256];
    memset(pal, 0, sizeof(pal));
    af_road_kit_fill_palette_rgb555(pal);
    for (uint32_t i = AF_PAL_DEBUG_MAP_BASE; i < 256u; ++i) {
        assert(pal[i] == 0u); /* never clobbers Bank 15 debug map palette */
    }

    uint8_t px[8][8];
    assert(!af_road_kit_build_tile_8bpp(0u, NULL));
    assert(!af_road_kit_build_tile_8bpp(AF_AFFINE_KIT_USED_TILES, px));
    for (uint32_t tid = 0; tid < AF_AFFINE_KIT_USED_TILES; ++tid) {
        assert(af_road_kit_build_tile_8bpp((uint8_t)tid, px));
        for (int r = 0; r < 8; ++r) {
            for (int c = 0; c < 8; ++c) {
                assert(px[r][c] >= AF_PAL_ROAD_BASE);
                assert(px[r][c] < AF_PAL_DEBUG_MAP_BASE);
            }
        }
    }

    /* Every road class's wet asphalt V & H tiles must be noisy (at least 4 distinct shades) */
    for (uint8_t cls = 0; cls < AF_ROAD_CLASS_COUNT; ++cls) {
        for (uint8_t sub = AF_KIT_SUB_ASPHALT_V; sub <= AF_KIT_SUB_ASPHALT_H; ++sub) {
            uint8_t tid = (uint8_t)(AF_KIT_CLASS_BASE + cls * AF_ROAD_CLASS_SUBTILES + sub);
            assert(af_road_kit_build_tile_8bpp(tid, px));
            uint32_t seen_mask = 0u;
            uint8_t base = (uint8_t)(AF_PAL_ROAD_BASE + cls * 16u);
            for (int r = 0; r < 8; ++r) {
                for (int c = 0; c < 8; ++c) {
                    assert(px[r][c] >= base && px[r][c] < base + 6u); /* strictly low-contrast asphalt ramp */
                    seen_mask |= (1u << (px[r][c] - base));
                }
            }
            int distinct = 0;
            for (int b = 0; b < 6; ++b) if (seen_mask & (1u << b)) distinct++;
            assert(distinct >= 4);
        }
    }

    /* Straight N-S chunk (26,17) on RD-02 has zero ROAD_INT hub notch and continuous kerbs/dashes */
    uint8_t ch[AF_CITY_CHUNK_TILES * AF_CITY_CHUNK_TILES];
    assert(af_city_unpack_chunk(26, 17, ch));
    for (int ly = 0; ly < 16; ++ly) {
        assert(ch[ly * 16 + 5] == AF_CITY_TILE_ROAD_V);
        assert(ch[ly * 16 + 7] == AF_CITY_TILE_ROAD_V);
        assert(ch[ly * 16 + 10] == AF_CITY_TILE_ROAD_V);
        for (int lx = 0; lx < 16; ++lx) {
            assert(ch[ly * 16 + lx] != AF_CITY_TILE_ROAD_INT);
        }
    }

    /* 4-way Downtown hub (26,18) emits zebra crossing tiles on entering arms */
    assert(af_city_unpack_chunk(26, 18, ch));
    uint8_t ns_lo = 0, ns_hi = 0, ew_lo = 0, ew_hi = 0;
    af_city_chunk_road_half_span(26, 18, false, &ns_lo, &ns_hi);
    af_city_chunk_road_half_span(26, 18, true,  &ew_lo, &ew_hi);
    uint8_t x_tid = af_road_kit_pick_tile(AF_CITY_TILE_ROAD_V, AF_DISTRICT_DOWNTOWN, true,
                                          af_city_chunk_open_edges(26, 18),
                                          af_city_chunk_road_class(26, 18, false),
                                          af_city_chunk_road_class(26, 18, true),
                                          ns_lo, ns_hi, ew_lo, ew_hi,
                                          7, (int32_t)ew_lo - 1);
    assert(x_tid == (uint8_t)(AF_KIT_CLASS_BASE + AF_KIT_SUB_CROSSING_V));

    /* All 251 connected road edges align continuously across chunk boundaries */
    static const int8_t dx[4] = { 0, 0, -1, 1 };
    static const int8_t dy[4] = { -1, 1, 0, 0 };
    static const uint8_t opp[4] = { 2u, 1u, 8u, 4u };
    int checked_edges = 0;
    for (int32_t cy = 0; cy < AF_CITY_CHUNKS_Y; ++cy) {
        for (int32_t cx = 0; cx < AF_CITY_CHUNKS_X; ++cx) {
            uint8_t om = af_city_chunk_open_edges(cx, cy);
            for (int dir = 0; dir < 4; ++dir) {
                if (!(om & (1u << dir))) continue;
                int32_t ncx = cx + dx[dir];
                int32_t ncy = cy + dy[dir];
                assert(ncx >= 0 && ncx < AF_CITY_CHUNKS_X && ncy >= 0 && ncy < AF_CITY_CHUNKS_Y);
                assert((af_city_chunk_open_edges(ncx, ncy) & opp[dir]) != 0u);
                /* Center two tiles (7,8) on both sides of the boundary must be non-solid road */
                int32_t ax = (dir == 3) ? cx * 16 + 15 : ((dir == 2) ? cx * 16 : cx * 16 + 7);
                int32_t ay = (dir == 1) ? cy * 16 + 15 : ((dir == 0) ? cy * 16 : cy * 16 + 7);
                int32_t bx = ax + dx[dir];
                int32_t by = ay + dy[dir];
                assert(!af_city_tile_is_solid(af_city_tile_at(ax, ay)));
                assert(!af_city_tile_is_solid(af_city_tile_at(bx, by)));
                checked_edges++;
            }
        }
    }
    assert(checked_edges == 502); /* 251 undirected edges * 2 directions */

    /* Stage 3 hero landmark placement & worst-case OAM budget check */
    static const struct {
        int32_t cx, cy;
        af_billboard_kind_t must_have;
    } k_heroes[] = {
        { 24, 18, AF_BILLBOARD_HERO_CAFE        }, /* Modern Cafe */
        { 26, 18, AF_BILLBOARD_HERO_FOUNTAIN    }, /* Central Plaza monument */
        { 14, 22, AF_BILLBOARD_HERO_ORPHANAGE   }, /* Coastal Orphanage */
        { 17, 12, AF_BILLBOARD_HERO_ESTATE_GATE }, /* RD-08 Estate gate */
        {  8,  4, AF_BILLBOARD_HERO_ESTATE_GATE }, /* Krish's Mansion gate */
        { 26, 30, AF_BILLBOARD_HOSPITAL         }, /* Ashfall General Hospital */
        { 39,  7, AF_BILLBOARD_CRANE            }, /* Port Chase cranes */
        { 11, 28, AF_BILLBOARD_TOWER            }  /* Airport tower */
    };
    for (size_t h = 0; h < sizeof(k_heroes) / sizeof(k_heroes[0]); ++h) {
        af_persp_vehicle_t vh;
        assert(af_persp_vehicle_init(&vh, k_heroes[h].cx * AF_CITY_CHUNK_PX + 64,
                                     k_heroes[h].cy * AF_CITY_CHUNK_PX + 104, 192));
        af_persp_billboard_t bbs[AF_PERSP_MAX_BILLBOARDS];
        bool found = false;
        for (int p = 0; p < 4; ++p) {
            vh.yaw = (uint8_t)(192u + p * 64u);
            vh.yaw_q8 = (uint16_t)((uint16_t)vh.yaw << 8);
            vh.cam_yaw_q8 = vh.yaw_q8;
            uint16_t nb = af_persp_collect_billboards(&vh, bbs, AF_PERSP_MAX_BILLBOARDS);
            for (uint16_t i = 0; i < nb; ++i) {
                if (bbs[i].kind == (uint8_t)k_heroes[h].must_have) found = true;
            }
        }
        assert(found);
    }
    assert((8u + 3u + AF_PERSP_MAX_BILLBOARDS) <= 128u);
}

static void test_stage4_street_life(void) {
    af_persp_vehicle_t player;
    af_street_life_t sl;
    assert(af_persp_vehicle_init(&player, AF_CITY_SPAWN_PX, AF_CITY_SPAWN_PY, AF_CITY_SPAWN_YAW));
    af_street_life_init(&sl, 0xA54F4117u);

    int32_t cam_x = 0, cam_y = 0;
    af_persp_camera_eye(&player, &cam_x, &cam_y);
    int32_t fx = af_persp_cos_q8(player.yaw);
    int32_t fy = af_persp_sin_q8(player.yaw);
    int32_t rx = -fy, ry = fx;

    bool prev_car[AF_STREET_TRAFFIC_COUNT] = { false };
    bool prev_ped[AF_STREET_PED_COUNT] = { false };
    int32_t car_x0[AF_STREET_TRAFFIC_COUNT] = { 0 };
    int32_t car_y0[AF_STREET_TRAFFIC_COUNT] = { 0 };
    uint32_t spawned_cars = 0u, spawned_peds = 0u, moved_cars = 0u;
    uint32_t car_var_mask = 0u, ped_var_mask = 0u;

    for (int t = 0; t < 180; ++t) {
        af_street_life_update(&sl, &player);
        for (uint32_t i = 0; i < AF_STREET_TRAFFIC_COUNT; ++i) {
            const af_traffic_car_t *c = &sl.cars[i];
            if (c->active) {
                assert(af_city_chunk_is_road(c->cx, c->cy));
                if (!prev_car[i]) {
                    /* Must never pop in visibly right in front of the player */
                    int32_t dx = AF_FIXED_TO_INT(c->x) - cam_x;
                    int32_t dy = AF_FIXED_TO_INT(c->y) - cam_y;
                    int32_t z = (dx * fx + dy * fy) >> 8;
                    int32_t u = (dx * rx + dy * ry) >> 8;
                    if (u < 0) u = -u;
                    assert(z < 18 || z >= 215 || u > (z + 40));
                    car_x0[i] = AF_FIXED_TO_INT(c->x);
                    car_y0[i] = AF_FIXED_TO_INT(c->y);
                    car_var_mask |= (1u << c->variant);
                    spawned_cars++;
                } else if (AF_FIXED_TO_INT(c->x) != car_x0[i] || AF_FIXED_TO_INT(c->y) != car_y0[i]) {
                    moved_cars++;
                }
            }
            prev_car[i] = c->active;
        }
        for (uint32_t i = 0; i < AF_STREET_PED_COUNT; ++i) {
            const af_pedestrian_t *p = &sl.peds[i];
            if (p->active) {
                assert(af_city_chunk_is_road(p->cx, p->cy));
                if (!prev_ped[i]) {
                    int32_t dx = AF_FIXED_TO_INT(p->x) - cam_x;
                    int32_t dy = AF_FIXED_TO_INT(p->y) - cam_y;
                    int32_t z = (dx * fx + dy * fy) >> 8;
                    int32_t u = (dx * rx + dy * ry) >> 8;
                    if (u < 0) u = -u;
                    assert(z < 18 || z >= 215 || u > (z + 40));
                    ped_var_mask |= (1u << p->variant);
                    spawned_peds++;
                }
            }
            prev_ped[i] = p->active;
        }
    }
    assert(spawned_cars >= AF_STREET_TRAFFIC_COUNT);
    assert(spawned_peds >= AF_STREET_PED_COUNT);
    assert(moved_cars > 0u);
    assert(car_var_mask != 0u && ped_var_mask != 0u);

    af_life_sprite_t life[AF_STREET_LIFE_TOTAL];
    uint16_t nl = af_street_life_collect_sprites(&sl, &player, life, AF_STREET_LIFE_TOTAL);
    assert(nl <= AF_STREET_LIFE_TOTAL);
    assert((8u + 3u + AF_PERSP_MAX_BILLBOARDS + AF_STREET_LIFE_TOTAL) == 43u);
    assert(43u <= 128u);
}

int main(void) {
    test_input_validation_and_trig();
    test_perspective_scanlines_and_billboards();
    test_affine_ring_streaming_and_drive();
    test_district_billboards_and_sky_trans();
    test_stage2_road_tile_kit();
    test_stage4_street_life();
    printf("[PASS] test_perspective_city: Mode-7 scanlines, 64x64 affine ring, Stage 2 road kit (100/256), Stage 3 heroes, Stage 4 street life (43/128 OAM) verified.\n");
    return 0;
}
