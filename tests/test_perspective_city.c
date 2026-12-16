#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "perspective_city.h"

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

    /* Horizon line (y=68) has larger world step PA & soft mist blend than foreground line (y=159) */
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
            assert(writes[w_i].entries[k] < (AF_DISTRICT_COUNT * AF_PERSP_SUBTILE_COUNT));
        }
    }

    /* Second sync without moving produces 0 dirty chunks */
    assert(af_affine_ring_sync(&a_ring, AF_FIXED_TO_INT(veh.x), AF_FIXED_TO_INT(veh.y),
                               writes, AF_AFFINE_DIRTY_MAX, &count));
    assert(count == 0);

    /* Accelerate North along RD-02 toward Industrial District */
    for (int i = 0; i < 120; ++i) {
        assert(af_persp_vehicle_update(&veh, &c_ring, AF_INPUT_UP));
    }
    assert(veh.speed_q8 == AF_PERSP_MAX_SPEED_Q8);
    assert(AF_FIXED_TO_INT(veh.y) < AF_CITY_SPAWN_PY - 200);
    assert(af_city_district_at_px(AF_FIXED_TO_INT(veh.x), AF_FIXED_TO_INT(veh.y)) == AF_DISTRICT_INDUSTRIAL);

    /* Steering Left & Right updates yaw, steer frame, and sky parallax offset */
    int32_t sky0 = af_persp_sky_scroll_x(veh.yaw);
    assert(af_persp_vehicle_update(&veh, &c_ring, AF_INPUT_LEFT));
    assert(veh.steer == -1);
    assert(af_persp_sky_scroll_x(veh.yaw) != sky0);
    assert(af_persp_vehicle_update(&veh, &c_ring, AF_INPUT_RIGHT));
    assert(veh.steer == 1);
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
        assert(probe.native_w == 16u || probe.native_w == 32u);
        assert(probe.native_h == 32u || probe.native_h == 64u);
    }

    static const struct {
        af_district_t       dist;
        int32_t             cx;
        int32_t             cy;
        af_billboard_kind_t must_a;
        af_billboard_kind_t must_b;
    } k_dist_probes[AF_DISTRICT_COUNT] = {
        { AF_DISTRICT_DOWNTOWN,        6, 4, AF_BILLBOARD_BLDG,       AF_BILLBOARD_LAMP      },
        { AF_DISTRICT_OLD_ASHFALL,     3, 4, AF_BILLBOARD_BRICK,      AF_BILLBOARD_HOUSE     },
        { AF_DISTRICT_RESIDENTIAL,     1, 4, AF_BILLBOARD_HOUSE,      AF_BILLBOARD_TREE      },
        { AF_DISTRICT_KRISH_ESTATE,    2, 1, AF_BILLBOARD_PINE,       AF_BILLBOARD_LAMP      },
        { AF_DISTRICT_INDUSTRIAL,      6, 1, AF_BILLBOARD_SMOKESTACK, AF_BILLBOARD_CRANE     },
        { AF_DISTRICT_COMMERCIAL_PORT, 9, 1, AF_BILLBOARD_CRANE,      AF_BILLBOARD_CONTAINER },
        { AF_DISTRICT_BEACH,          10, 4, AF_BILLBOARD_PALM,       AF_BILLBOARD_LAMP      },
        { AF_DISTRICT_HOSPITAL,        6, 7, AF_BILLBOARD_HOSPITAL,   AF_BILLBOARD_TREE      },
        { AF_DISTRICT_AIRPORT,         2, 7, AF_BILLBOARD_TOWER,      AF_BILLBOARD_HANGAR    }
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
}

int main(void) {
    test_input_validation_and_trig();
    test_perspective_scanlines_and_billboards();
    test_affine_ring_streaming_and_drive();
    test_district_billboards_and_sky_trans();
    printf("[PASS] test_perspective_city: Mode-7 scanlines, 64x64 affine ring, 9-district props, skyline swap & noir HUD verified.\n");
    return 0;
}
