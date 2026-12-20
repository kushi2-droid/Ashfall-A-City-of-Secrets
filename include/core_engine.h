#ifndef ASHFALL_CORE_ENGINE_H
#define ASHFALL_CORE_ENGINE_H

#include "ashfall_types.h"

#define AF_SCREEN_W 240
#define AF_SCREEN_H 160
#define AF_TILE_SIZE 8

#define AF_TEST_ROOM_COLS 48
#define AF_TEST_ROOM_ROWS 32

/* Hardware-independent input bits matching logical actions */
#define AF_INPUT_A      (1u << 0)
#define AF_INPUT_START  (1u << 1)
#define AF_INPUT_SELECT (1u << 2)
#define AF_INPUT_B      (1u << 3)
#define AF_INPUT_RIGHT  (1u << 4)
#define AF_INPUT_LEFT   (1u << 5)
#define AF_INPUT_UP     (1u << 6)
#define AF_INPUT_DOWN   (1u << 7)
#define AF_INPUT_L      (1u << 8)
#define AF_INPUT_R      (1u << 9)

typedef enum {
    AF_TILE_FLOOR = 0,
    AF_TILE_WALL  = 1,
    AF_TILE_PILLAR = 2,
    AF_TILE_CARPET = 3
} af_tile_kind_t;

typedef enum {
    AF_DIR_DOWN = 0,
    AF_DIR_UP,
    AF_DIR_LEFT,
    AF_DIR_RIGHT
} af_facing_t;

typedef enum {
    AF_SCENE_TITLE = 0,
    AF_SCENE_TEST_ROOM,
    AF_SCENE_PSEUDO3D_STREET,
    AF_SCENE_CITY_WORLD,
    AF_SCENE_CH1_CAFE
} af_scene_id_t;

typedef struct {
    uint16_t       width;   /* width in 8x8 tiles */
    uint16_t       height;  /* height in 8x8 tiles */
    const uint8_t *tiles;   /* row-major tile array of length width * height */
} af_tilemap_t;

typedef struct {
    af_fixed_t  x;      /* world top-left X in Q24.8 pixels */
    af_fixed_t  y;      /* world top-left Y in Q24.8 pixels */
    int32_t     w;      /* AABB width in pixels */
    int32_t     h;      /* AABB height in pixels */
    af_fixed_t  speed;  /* movement speed in Q24.8 px per tick */
    af_facing_t facing;
} af_player_t;

typedef struct {
    af_fixed_t x;       /* camera top-left X in Q24.8 pixels */
    af_fixed_t y;       /* camera top-left Y in Q24.8 pixels */
    int32_t    view_w;
    int32_t    view_h;
    int32_t    world_w;
    int32_t    world_h;
} af_camera_t;

typedef struct {
    af_scene_id_t current;
    af_scene_id_t previous;
    uint32_t      ticks_in_scene;
    bool          entered_this_tick;
} af_scene_mgr_t;

typedef bool (*af_tile_solid_fn)(const void *ctx, int32_t tx, int32_t ty);

/* Tilemap & AABB collision */
bool af_tile_is_solid(uint8_t tile);
bool af_tilemap_init(af_tilemap_t *map, uint16_t width, uint16_t height, const uint8_t *tiles);
bool af_tilemap_is_solid_tile(const af_tilemap_t *map, int32_t tx, int32_t ty);
bool af_aabb_collides_tilemap(const af_tilemap_t *map, int32_t px, int32_t py, int32_t w, int32_t h);
bool af_aabb_collides_queried(af_tile_solid_fn is_solid, const void *ctx, int32_t px, int32_t py, int32_t w, int32_t h);

/* Player movement */
bool af_player_init(af_player_t *p, int32_t start_px, int32_t start_py, int32_t hit_w, int32_t hit_h, af_fixed_t speed);
bool af_player_move(af_player_t *p, const af_tilemap_t *map, uint16_t input_mask);
bool af_player_move_queried(af_player_t *p, af_tile_solid_fn is_solid, const void *ctx, uint16_t input_mask);

/* Camera */
bool    af_camera_init(af_camera_t *cam, int32_t view_w, int32_t view_h, int32_t world_w, int32_t world_h);
bool    af_camera_follow(af_camera_t *cam, const af_player_t *p);
int32_t af_camera_screen_x(const af_camera_t *cam, af_fixed_t world_x);
int32_t af_camera_screen_y(const af_camera_t *cam, af_fixed_t world_y);

/* Scene manager */
bool          af_scene_init(af_scene_mgr_t *mgr, af_scene_id_t initial);
bool          af_scene_set(af_scene_mgr_t *mgr, af_scene_id_t next);
af_scene_id_t af_scene_update(af_scene_mgr_t *mgr, uint16_t keys_down_mask);

/* Canonical Stage 4 test room data (48x32 tiles = 384x256 px) */
const uint8_t *af_test_room_tiles(void);

#endif /* ASHFALL_CORE_ENGINE_H */
