#ifndef ASHFALL_PERSPECTIVE_CITY_H
#define ASHFALL_PERSPECTIVE_CITY_H

#include "ashfall_types.h"
#include "core_engine.h"
#include "pseudo3d.h"
#include "city_world.h"

/* Mode 1 street-level behind-car horizon & optical perspective constants */
#define AF_PERSP_HORIZON_Y       68
#define AF_PERSP_OPTICAL_Y       56
#define AF_PERSP_CAM_HEIGHT      20
#define AF_PERSP_FOCAL           160
#define AF_PERSP_SCANLINE_COUNT  (AF_SCREEN_H - AF_PERSP_HORIZON_Y) /* 92 lines: y=68..159 */
#define AF_PERSP_EYE_BACK_PX     24
#define AF_PERSP_CAR_Z           38
#define AF_PERSP_FOCUS_AHEAD_PX  96
#define AF_PERSP_MAX_SPEED_Q8    AF_GEN_TOP_SPEED_Q8 /* 1024 = 4.0 px/frame @ 30 FPS (120 px/s) */
#define AF_PERSP_REV_SPEED_Q8    (-512)

/* BG2 Mode 1 8bpp 64x64 affine ring (512x512 px = 4x4 chunks of 16x16 tiles) */
#define AF_AFFINE_MAP_TILES      64
#define AF_AFFINE_RING_CHUNKS    4
#define AF_AFFINE_DIRTY_MAX      16
#define AF_PERSP_SUBTILE_COUNT   24u /* 9 * 24 = 216 <= 256 affine tiles */

typedef enum {
    AF_PERSP_SUB_ROAD_V_CURB_L = 16,
    AF_PERSP_SUB_ROAD_V_CENTER,
    AF_PERSP_SUB_ROAD_V_LANE_R,
    AF_PERSP_SUB_ROAD_V_CURB_R,
    AF_PERSP_SUB_ROAD_H_CURB_T,
    AF_PERSP_SUB_ROAD_H_CENTER,
    AF_PERSP_SUB_ROAD_H_LANE_B,
    AF_PERSP_SUB_ROAD_H_CURB_B
} af_persp_road_subtile_t;

/* Scaled 3D billboards & HUD widgets (8 rain + 3 car/shadow + 24 billboards = 35/128 worst-case OAM) */
#define AF_PERSP_MAX_BILLBOARDS  24
#define AF_HUD_GAUGE_PX          40
#define AF_HUD_GAUGE_TILE_W      5
#define AF_HUD_GAUGE_TILES       (AF_HUD_GAUGE_TILE_W * AF_HUD_GAUGE_TILE_W) /* 25 */
#define AF_HUD_BAR_TILES         8

typedef enum {
    AF_BILLBOARD_BLDG = 0,
    AF_BILLBOARD_TREE,
    AF_BILLBOARD_LAMP,
    AF_BILLBOARD_TOWER,
    AF_BILLBOARD_PINE,
    AF_BILLBOARD_PALM,
    AF_BILLBOARD_BRICK,
    AF_BILLBOARD_HOUSE,
    AF_BILLBOARD_CRANE,
    AF_BILLBOARD_SMOKESTACK,
    AF_BILLBOARD_HANGAR,
    AF_BILLBOARD_CONTAINER,
    AF_BILLBOARD_HOSPITAL,
    AF_BILLBOARD_BEACON,
    AF_BILLBOARD_HERO_CAFE,
    AF_BILLBOARD_HERO_ORPHANAGE,
    AF_BILLBOARD_HERO_ESTATE_GATE,
    AF_BILLBOARD_HERO_FOUNTAIN,
    AF_BILLBOARD_KIOSK,
    AF_BILLBOARD_BARRIER,
    AF_BILLBOARD_KIND_COUNT
} af_billboard_kind_t;

typedef struct {
    int16_t  pa;
    int16_t  pc;
    int32_t  bg2x;     /* Q20.8 world texture X modulo 512 px */
    int32_t  bg2y;     /* Q20.8 world texture Y modulo 512 px */
    uint16_t bldalpha; /* GBA REG_BLDALPHA for smooth horizon mist blend */
} af_persp_scanline_t;

typedef struct {
    int32_t  world_x;
    int32_t  world_y;
    uint8_t  kind;     /* af_billboard_kind_t */
    uint8_t  pal_bank; /* sprite palette bank */
    int32_t  screen_x;
    int32_t  foot_y;
    int32_t  depth_z;
    uint16_t scale_pa_q8; /* OAM affine PA = PD in Q8 (256 = 1.0x) */
    int32_t  obj_x;       /* OAM double-size top-left X */
    int32_t  obj_y;       /* OAM double-size top-left Y */
    uint8_t  native_w;
    uint8_t  native_h;
    bool     visible;
} af_persp_billboard_t;

typedef struct {
    af_fixed_t x;        /* car/player world X in Q24.8 */
    af_fixed_t y;        /* car/player world Y in Q24.8 */
    uint8_t    yaw;      /* 0..255 (0=E, 64=S, 128=W, 192=N) */
    int8_t     steer;    /* -1 left, 0 straight, +1 right */
    af_fixed_t speed_q8; /* signed speed along yaw */
    bool       rain_enabled;
    uint32_t   tick;
    uint16_t   yaw_q8;     /* sub-degree heading for silky 65536-step turning */
    uint16_t   cam_yaw_q8; /* elastic camera chase heading */
    uint8_t    steer_ticks;/* progressive steering hold timer */
    int8_t     lean_px;    /* horizontal visual banking offset (-6..+6) */
    uint16_t   vel_yaw_q8; /* lagging drift velocity heading for arcade slip */
    uint8_t    offroad;    /* 1 when tires leave asphalt (shoulder rumble) */
} af_persp_vehicle_t;

typedef struct {
    uint8_t sbb_cx; /* 0..3 chunk col in 64x64 affine map */
    uint8_t sbb_cy; /* 0..3 chunk row in 64x64 affine map */
    uint8_t entries[AF_CITY_CHUNK_TILES * AF_CITY_CHUNK_TILES]; /* 8bpp tile index = dist*16 + tid */
} af_affine_chunk_write_t;

typedef struct {
    int16_t slot_cx[AF_AFFINE_RING_CHUNKS][AF_AFFINE_RING_CHUNKS];
    int16_t slot_cy[AF_AFFINE_RING_CHUNKS][AF_AFFINE_RING_CHUNKS];
    bool    slot_valid[AF_AFFINE_RING_CHUNKS][AF_AFFINE_RING_CHUNKS];
    bool    initialized;
} af_affine_ring_t;

/* Fixed-point Q8 trig (0..255 angles) */
int32_t af_persp_cos_q8(uint8_t yaw);
int32_t af_persp_sin_q8(uint8_t yaw);

/* Vehicle / behind-the-car kinematics in city_world collision grid */
bool af_persp_vehicle_init(af_persp_vehicle_t *v, int32_t world_x, int32_t world_y, uint8_t yaw);
bool af_persp_vehicle_update(af_persp_vehicle_t *v, const af_chunk_ring_t *ring, uint16_t input_mask);
void af_persp_camera_eye(const af_persp_vehicle_t *v, int32_t *out_cam_x, int32_t *out_cam_y);
int32_t af_persp_sky_scroll_x(uint8_t yaw);
int32_t af_persp_sky_scroll_x_q8(uint16_t yaw_q8);

/* Mode-7 HBlank scanline solver */
bool af_persp_build_scanlines(const af_persp_vehicle_t *v,
                              af_persp_scanline_t out_lines[AF_PERSP_SCANLINE_COUNT]);

/* 16x16 ROM chunks -> 64x64 (512x512 px) 8bpp BG2 affine ring */
bool af_affine_ring_init(af_affine_ring_t *ring);
bool af_affine_ring_sync(af_affine_ring_t *ring,
                         int32_t focus_x,
                         int32_t focus_y,
                         af_affine_chunk_write_t *out_writes,
                         uint16_t max_writes,
                         uint16_t *out_count);

/* Scaled 3D billboard projection & depth sort */
bool af_persp_project_billboard(int32_t cam_x,
                                int32_t cam_y,
                                uint8_t yaw,
                                af_persp_billboard_t *bb);
uint16_t af_persp_collect_billboards(const af_persp_vehicle_t *v,
                                     af_persp_billboard_t *out_bbs,
                                     uint16_t max_bbs);

/* Small HUD procedural 4bpp generators (bank 1 palette indices 1..10, 0=transparent) */
bool af_hud_render_minimap_4bpp(int32_t player_x,
                                int32_t player_y,
                                uint8_t yaw,
                                const af_chunk_ring_t *ring,
                                uint32_t out_tiles[AF_HUD_GAUGE_TILES][8]);
bool af_hud_render_speedo_4bpp(int32_t speed_q8,
                               uint32_t out_tiles[AF_HUD_GAUGE_TILES][8]);
bool af_hud_render_progress_bar_4bpp(uint8_t fill_px,
                                     uint8_t total_px,
                                     uint32_t out_tiles[AF_HUD_BAR_TILES][8]);

/* Stage 1 hold-SELECT debug top-down map: 48x36 chunks @ 3x3 px/chunk = 144x108 px -> 18x14 4bpp tiles */
#define AF_DEBUG_MAP_TILE_W      18u
#define AF_DEBUG_MAP_TILE_H      14u
#define AF_DEBUG_MAP_TILES       (AF_DEBUG_MAP_TILE_W * AF_DEBUG_MAP_TILE_H) /* 252 tiles (7.875 KB) */
#define AF_DEBUG_MAP_OX          48
#define AF_DEBUG_MAP_OY          26
#define AF_DEBUG_MAP_CELL_PX     3

bool af_debug_map_render_4bpp(uint32_t out_tiles[AF_DEBUG_MAP_TILES][8]);

/* Smooth zero-pop CBB0 double-buffered district skyline switcher */
#define AF_SKY_FADE_HALF_STEPS   8u
#define AF_SKY_FADE_TOTAL_STEPS  16u
#define AF_SKY_SLOT0_TILE_BASE   136u
#define AF_SKY_SLOT1_TILE_BASE   296u
#define AF_SKY_SLICE_MAX_TILES   160u
#define AF_SKY_STREAM_TILES      24u

typedef struct {
    af_district_t active_dist;
    af_district_t target_dist;
    uint8_t       active_slot;      /* 0 => tile base 128, 1 => tile base 288 */
    uint8_t       step;             /* 0 = idle, 1..16 = fade frame */
    uint8_t       mist_q4;          /* 0..16 blend factor toward horizon mist */
    uint8_t       stream_slice_idx; /* 0..6 slice while step in 1..7 */
    bool          swapping;
    bool          streaming_tiles;
    bool          swap_map_now;
    bool          initialized;
} af_sky_trans_t;

bool     af_sky_trans_init(af_sky_trans_t *st, af_district_t initial_dist);
bool     af_sky_trans_request(af_sky_trans_t *st, af_district_t new_dist);
bool     af_sky_trans_step(af_sky_trans_t *st);
void     af_sky_trans_tile_slice(uint8_t slice_idx, uint16_t total_tiles,
                                 uint16_t *out_start_tile, uint16_t *out_count);
uint16_t af_persp_lerp_rgb555(uint16_t c0, uint16_t c1, uint8_t t_q4);

#endif /* ASHFALL_PERSPECTIVE_CITY_H */
