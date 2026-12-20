#ifndef ASHFALL_CITY_WORLD_H
#define ASHFALL_CITY_WORLD_H

#include "ashfall_types.h"
#include "core_engine.h"
#include "city_layout_gen.h"

/* Canon Stage 1 generated world geometry: 48 x 36 chunks of 16x16 tiles (768x576 tiles = 6144x4608 px) */
#define AF_CITY_CHUNK_TILES    AF_GEN_CHUNK_TILES
#define AF_CITY_CHUNK_PX       (AF_CITY_CHUNK_TILES * AF_TILE_SIZE) /* 128 px */
#define AF_CITY_CHUNKS_X       AF_GEN_CHUNKS_X
#define AF_CITY_CHUNKS_Y       AF_GEN_CHUNKS_Y
#define AF_CITY_TILES_W        (AF_CITY_CHUNKS_X * AF_CITY_CHUNK_TILES) /* 768 */
#define AF_CITY_TILES_H        (AF_CITY_CHUNKS_Y * AF_CITY_CHUNK_TILES) /* 576 */
#define AF_CITY_WORLD_W        (AF_CITY_TILES_W * AF_TILE_SIZE)         /* 6144 px */
#define AF_CITY_WORLD_H        (AF_CITY_TILES_H * AF_TILE_SIZE)         /* 4608 px */

/* VRAM 32x32 screenblock ring & 3x3 unpacked ROM-chunk active window */
#define AF_VRAM_RING_TILES     32
#define AF_RING_WIN_W          32
#define AF_RING_WIN_H          22
#define AF_RING_CACHE_CHUNKS_X 3
#define AF_RING_CACHE_CHUNKS_Y 3
#define AF_RING_MAX_WRITES     (AF_RING_WIN_W * AF_RING_WIN_H)

/* Downtown Central Plaza spawn (centered on clear RD-02/RD-03/RD-07/RD-09 hub) */
#define AF_CITY_SPAWN_PX       AF_GEN_SPAWN_PX
#define AF_CITY_SPAWN_PY       AF_GEN_SPAWN_PY
#define AF_CITY_SPAWN_YAW      AF_GEN_SPAWN_YAW

#define AF_CITY_ROAD_COUNT     AF_GEN_ROAD_COUNT
#define AF_CITY_LANDMARK_COUNT AF_GEN_LANDMARK_COUNT

/* Matches indices 0..15 of assets/placeholders/tileset_city_districts_tiles.png */
typedef enum {
    AF_CITY_TILE_EMPTY = 0,
    AF_CITY_TILE_GROUND,
    AF_CITY_TILE_PAVEMENT,
    AF_CITY_TILE_ROAD_H,
    AF_CITY_TILE_ROAD_V,
    AF_CITY_TILE_ROAD_INT,
    AF_CITY_TILE_SHORE,
    AF_CITY_TILE_WATER,          /* solid */
    AF_CITY_TILE_FOREST,         /* solid */
    AF_CITY_TILE_BUILDING,       /* solid */
    AF_CITY_TILE_FENCE,          /* solid */
    AF_CITY_TILE_DOOR_ACCESSIBLE,
    AF_CITY_TILE_DOOR_MISSION,
    AF_CITY_TILE_DOOR_LOCKED,
    AF_CITY_TILE_PAD_SCENERY,
    AF_CITY_TILE_RUNWAY,
    AF_CITY_TILE_COUNT
} af_city_tile_t;

typedef enum {
    AF_INTERIOR_ACCESSIBLE = 0,
    AF_INTERIOR_MISSION_ONLY,
    AF_INTERIOR_LOCKED_UNTIL_CHAPTER,
    AF_INTERIOR_SCENERY
} af_interior_tag_t;

typedef struct {
    const char    *code;       /* "RD-01" .. "RD-09" */
    af_district_t  from;
    af_district_t  to;
    const char    *road_class;
    uint8_t        width_tiles;
    uint8_t        from_cx;
    uint8_t        from_cy;
    uint8_t        to_cx;
    uint8_t        to_cy;
    uint16_t       chunk_len;
} af_road_def_t;

typedef struct {
    uint8_t           id;
    const char       *name;
    const char       *short_name;
    af_district_t     district;
    af_interior_tag_t tag;
    uint8_t           unlock_chapter;  /* >0 when LOCKED_UNTIL_CHAPTER, else primary chapter */
    uint8_t           cx;
    uint8_t           cy;
    uint8_t           entry_lx;
    uint8_t           entry_ly;
    int32_t           world_x;
    int32_t           world_y;
} af_landmark_t;

typedef struct {
    uint8_t  ring_tx;
    uint8_t  ring_ty;
    uint16_t map_entry;
} af_ring_tile_write_t;

typedef struct {
    uint8_t  chunks[AF_RING_CACHE_CHUNKS_Y][AF_RING_CACHE_CHUNKS_X][AF_CITY_CHUNK_TILES * AF_CITY_CHUNK_TILES];
    int16_t  slot_cx[AF_RING_CACHE_CHUNKS_Y][AF_RING_CACHE_CHUNKS_X];
    int16_t  slot_cy[AF_RING_CACHE_CHUNKS_Y][AF_RING_CACHE_CHUNKS_X];
    bool     slot_valid[AF_RING_CACHE_CHUNKS_Y][AF_RING_CACHE_CHUNKS_X];
    int32_t  cache_base_cx;
    int32_t  cache_base_cy;
    int32_t  synced_tx0;
    int32_t  synced_ty0;
    int32_t  player_cx;
    int32_t  player_cy;
    bool     initialized;
    uint32_t chunks_loaded_count;
    uint32_t chunk_crossings;
} af_chunk_ring_t;

/* District and palette queries */
af_district_t af_city_district_at_chunk(int32_t cx, int32_t cy);
af_district_t af_city_district_at_tile(int32_t tx, int32_t ty);
af_district_t af_city_district_at_px(int32_t world_x, int32_t world_y);
const char   *af_district_name(af_district_t district);
const char   *af_district_short_code(af_district_t district);
uint8_t       af_city_district_pal_bank(af_district_t district);

/* Tiles, ROM chunks, and collision */
bool           af_city_tile_is_solid(uint8_t tile);
bool           af_city_unpack_chunk(int32_t cx, int32_t cy, uint8_t out_tiles[AF_CITY_CHUNK_TILES * AF_CITY_CHUNK_TILES]);
const uint8_t *af_city_cached_chunk(int32_t cx, int32_t cy);
void           af_city_prewarm_cache(void);
uint8_t        af_city_tile_at(int32_t tx, int32_t ty);

/* 16x16 ROM chunk -> 32x32 VRAM screenblock ring streaming */
bool    af_chunk_ring_init(af_chunk_ring_t *ring);
bool    af_chunk_ring_ensure_around(af_chunk_ring_t *ring, int32_t world_x, int32_t world_y);
bool    af_chunk_ring_sync(af_chunk_ring_t *ring,
                           int32_t cam_x,
                           int32_t cam_y,
                           int32_t player_x,
                           int32_t player_y,
                           af_ring_tile_write_t *out_writes,
                           uint16_t max_writes,
                           uint16_t *out_count);
uint8_t af_chunk_ring_tile_at(const af_chunk_ring_t *ring, int32_t tx, int32_t ty);
bool    af_chunk_ring_is_solid_cb(const void *ctx, int32_t tx, int32_t ty);

/* Canonical roads RD-01..RD-09 and interior-tagged landmarks */
uint16_t             af_city_road_count(void);
const af_road_def_t *af_city_road_get(uint16_t idx);
const af_road_def_t *af_city_road_at_chunk(int32_t cx, int32_t cy);
bool                 af_city_chunk_is_road(int32_t cx, int32_t cy);
bool                 af_city_chunk_is_major_road(int32_t cx, int32_t cy);
bool                 af_city_chunk_is_water(int32_t cx, int32_t cy);
uint8_t              af_city_chunk_open_edges(int32_t cx, int32_t cy);
uint8_t              af_city_chunk_road_class(int32_t cx, int32_t cy, bool is_ew);
uint8_t              af_city_chunk_road_half_span(int32_t cx, int32_t cy, bool is_ew, uint8_t *out_lo, uint8_t *out_hi);
uint8_t              af_city_chunk_landmark_id(int32_t cx, int32_t cy);

uint16_t             af_city_landmark_count(void);
const af_landmark_t *af_city_landmark_get(uint16_t idx);
const af_landmark_t *af_city_nearest_landmark(int32_t world_x, int32_t world_y, int32_t max_dist_px);
const char          *af_interior_tag_name(af_interior_tag_t tag);
const char          *af_interior_tag_short(af_interior_tag_t tag);

#endif /* ASHFALL_CITY_WORLD_H */
