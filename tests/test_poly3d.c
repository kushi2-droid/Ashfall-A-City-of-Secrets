#include "poly3d.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

static uint16_t s_test_fb[(AF_P3D_W / 2) * AF_P3D_H];

static uint8_t fb_get_px(int x, int y) {
    uint16_t cell = s_test_fb[y * (AF_P3D_W / 2) + (x >> 1)];
    return (uint8_t)((x & 1) ? (cell >> 8) : (cell & 0xFFu));
}

static void test_near_plane_clip(void) {
    af_p3d_pt_t a, b;
    bool clipped = false;

    /* Both behind near plane -> rejected */
    a.cx = -10; a.cz = 4;
    b.cx =  10; b.cz = 10;
    assert(!af_poly3d_clip_edge_near(&a, &b, AF_P3D_NEAR_Z, &clipped));

    /* Both in front -> kept untouched */
    a.cx = -20; a.cz = 40;
    b.cx =  20; b.cz = 80;
    assert(af_poly3d_clip_edge_near(&a, &b, AF_P3D_NEAR_Z, &clipped));
    assert(!clipped && a.cx == -20 && a.cz == 40 && b.cx == 20 && b.cz == 80);

    /* Straddling: a behind, b in front -> a clipped to near_z with linear cx */
    a.cx = 0;  a.cz = 4;
    b.cx = 40; b.cz = 24;
    assert(af_poly3d_clip_edge_near(&a, &b, AF_P3D_NEAR_Z, &clipped));
    assert(clipped && a.cz == AF_P3D_NEAR_Z && a.cx == 20);

    /* Straddling reversed: a in front, b behind -> b clipped */
    a.cx = 40; a.cz = 24;
    b.cx = 0;  b.cz = 4;
    assert(af_poly3d_clip_edge_near(&a, &b, AF_P3D_NEAR_Z, &clipped));
    assert(clipped && b.cz == AF_P3D_NEAR_Z && b.cx == 20);
}

static void test_palette_fill(void) {
    uint16_t pal[256];
    for (int d = 0; d < AF_DISTRICT_COUNT; ++d) {
        af_poly3d_fill_palette_rgb555(pal, (af_district_t)d);
        assert(pal[AF_P3D_PAL_SKY_BASE] != 0);
        assert(pal[AF_P3D_PAL_ROAD_BASE] != 0);
        assert(pal[AF_P3D_PAL_HUD_GREEN] != 0);
        assert(pal[AF_P3D_PAL_CAR_TAXI] != 0);
        assert(pal[AF_P3D_PAL_DIST_BASE + d * 8u] != 0);
    }
}

static void test_render_districts_and_yaw(void) {
    static const struct { int32_t x, y; uint8_t yaw; } k_spots[] = {
        { AF_CITY_SPAWN_PX, AF_CITY_SPAWN_PY, AF_CITY_SPAWN_YAW }, /* Downtown */
        { 40 * 128 + 64,    16 * 128 + 64,    192 },               /* Beach coastal road */
        { 32 * 128 + 64,    30 * 128 + 64,    64  },               /* Industrial */
        {  8 * 128 + 64,    10 * 128 + 64,    128 }                /* Krish's Estate */
    };

    af_street_life_t life;
    af_street_life_init(&life, 0x12345678u);

    af_poly3d_fb_t fb;
    memset(&fb, 0, sizeof(fb));
    fb.fb_u16 = s_test_fb;

    for (size_t s = 0; s < sizeof(k_spots) / sizeof(k_spots[0]); ++s) {
        af_persp_vehicle_t veh;
        af_persp_vehicle_init(&veh, k_spots[s].x, k_spots[s].y, k_spots[s].yaw);
        af_street_life_update(&life, &veh);

        for (int step = 0; step < 8; ++step) {
            uint8_t y = (uint8_t)(k_spots[s].yaw + step * 32);
            veh.yaw = y;
            veh.cam_yaw_q8 = (uint16_t)((uint16_t)y << 8);
            memset(s_test_fb, 0, sizeof(s_test_fb));

            assert(af_poly3d_render_frame(&fb, &veh, &life, 0x001Fu, false));
            assert(fb.faces_drawn > 0u);
            assert(fb.faces_culled > 0u);

            /* Verify sky, ground, and HUD regions all populated with non-zero indices */
            assert(fb_get_px(120, 10) != 0u);
            assert(fb_get_px(120, 120) != 0u);
            assert(fb_get_px(216, 22) != 0u);
            assert(fb_get_px(216, 138) != 0u);
            assert(fb_get_px(12, 7) != 0u);
        }
    }

    /* Full-city SELECT debug map path */
    af_persp_vehicle_t veh;
    af_persp_vehicle_init(&veh, AF_CITY_SPAWN_PX, AF_CITY_SPAWN_PY, AF_CITY_SPAWN_YAW);
    memset(s_test_fb, 0, sizeof(s_test_fb));
    assert(af_poly3d_render_frame(&fb, &veh, &life, 0x0003u, true));
    assert(fb_get_px(10, 10) == AF_P3D_PAL_HUD_DARK);
    assert(fb_get_px(120, 80) != AF_P3D_PAL_HUD_DARK);

    /* Null safety */
    assert(!af_poly3d_render_frame(NULL, &veh, &life, 0, false));
    assert(!af_poly3d_render_frame(&fb, NULL, &life, 0, false));
}

int main(void) {
    test_near_plane_clip();
    test_palette_fill();
    test_render_districts_and_yaw();
    printf("[PASS] test_poly3d\n");
    return 0;
}
