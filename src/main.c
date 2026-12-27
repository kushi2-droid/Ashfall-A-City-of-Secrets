/* ASHFALL V2.2 - Rainy Noir Mode 1 Perspective City + Legacy Layers (30 FPS, libgba, C99) */
#include "gba_platform.h"
#include "story_state.h"
#include "ending_logic.h"
#include "core_engine.h"
#include "pseudo3d.h"
#include "city_world.h"
#include "perspective_city.h"
#include "road_tile_kit.h"
#include "street_life.h"
#include "gameplay_ch1.h"
#include "poly3d.h"

#ifndef ASHFALL_HOST_BUILD
#include <stdio.h>
#include <string.h>
#include <gba_console.h>

#include "char_arjun_16x32.h"
#include "char_npc_16x32.h"
#include "prop_streetlamp_16x32.h"
#include "prop_noir_lamp_16x32.h"
#include "prop_beacon_pole_16x32.h"
#include "prop_car_shadow_32x16.h"
#include "prop_billboard_bldg_64x64.h"
#include "prop_billboard_tree_32x64.h"
#include "prop_billboard_tower_32x64.h"
#include "prop_billboard_pine_32x64.h"
#include "prop_billboard_palm_32x64.h"
#include "prop_billboard_brick_64x64.h"
#include "prop_billboard_house_64x64.h"
#include "prop_billboard_crane_32x64.h"
#include "prop_billboard_smokestack_32x64.h"
#include "prop_billboard_hangar_64x64.h"
#include "prop_billboard_container_32x32.h"
#include "prop_billboard_hospital_64x64.h"
#include "prop_hero_cafe_64x64.h"
#include "prop_hero_orphanage_64x64.h"
#include "prop_hero_estate_gate_64x64.h"
#include "prop_hero_fountain_32x32.h"
#include "prop_billboard_kiosk_32x32.h"
#include "prop_clutter_barrier_32x16.h"
#include "veh_noir_sedan_center_64x32.h"
#include "veh_noir_sedan_left_64x32.h"
#include "veh_noir_sedan_right_64x32.h"
#include "veh_traffic_taxi_32x16.h"
#include "veh_traffic_sedan_32x16.h"
#include "veh_traffic_van_32x16.h"
#include "char_ped_coat_16x32.h"
#include "char_ped_umbrella_16x32.h"
#include "char_ped_jacket_16x32.h"
#include "tileset_street_ground_tiles.h"
#include "tileset_street_facade_tiles.h"
#include "tileset_street_roof_tiles.h"
#include "tileset_city_districts_tiles.h"
#include "tileset_sky_noir_tiles.h"
#include "tileset_sky_downtown_tiles.h"
#include "tileset_sky_old_ashfall_tiles.h"
#include "tileset_sky_residential_tiles.h"
#include "tileset_sky_krish_estate_tiles.h"
#include "tileset_sky_industrial_tiles.h"
#include "tileset_sky_comm_port_tiles.h"
#include "tileset_sky_beach_tiles.h"
#include "tileset_sky_hospital_tiles.h"
#include "tileset_sky_airport_tiles.h"

#define AF_OAM_COUNT          128
#define AF_STREET_OBJ_COUNT   4
#define AF_HUD_FONT_BASE      1u
#define AF_HUD_MINIMAP_BASE   65u
#define AF_HUD_SPEEDO_BASE    90u
#define AF_HUD_BAR_BASE       115u
#define AF_HUD_SOLID_BG_TILE  124u
#define AF_DEBUG_MAP_TILE_BASE 128u /* 128..379 (252 tiles = 7.875 KB in CBB 2) */
#define AF_HUD_TEXT_COLS      20
#define AF_RAIN_SPRITE_COUNT  8

#define AF_OBJ_TILE_ARJUN      0u
#define AF_OBJ_TILE_CAR_C      8u
#define AF_OBJ_TILE_CAR_L      40u
#define AF_OBJ_TILE_CAR_R      72u
#define AF_OBJ_TILE_SHADOW     104u
#define AF_OBJ_TILE_BLDG       112u
#define AF_OBJ_TILE_BRICK      176u
#define AF_OBJ_TILE_HOUSE      240u
#define AF_OBJ_TILE_HOSPITAL   304u
#define AF_OBJ_TILE_HANGAR     368u
#define AF_OBJ_TILE_TREE       432u
#define AF_OBJ_TILE_TOWER      464u
#define AF_OBJ_TILE_PINE       496u
#define AF_OBJ_TILE_PALM       528u
#define AF_OBJ_TILE_CRANE      560u
#define AF_OBJ_TILE_SMOKESTACK 592u
#define AF_OBJ_TILE_CONTAINER  624u
#define AF_OBJ_TILE_LAMP       640u
#define AF_OBJ_TILE_BEACON     648u
#define AF_OBJ_TILE_RAIN             656u
#define AF_OBJ_TILE_CURSOR           660u
#define AF_OBJ_TILE_HERO_CAFE        664u /* 64 tiles -> 664..727 */
#define AF_OBJ_TILE_HERO_ORPHANAGE   728u /* 64 tiles -> 728..791 */
#define AF_OBJ_TILE_HERO_ESTATE_GATE 792u /* 64 tiles -> 792..855 */
#define AF_OBJ_TILE_HERO_FOUNTAIN    856u /* 16 tiles -> 856..871 */
#define AF_OBJ_TILE_KIOSK            872u /* 16 tiles -> 872..887 */
#define AF_OBJ_TILE_BARRIER          888u /*  8 tiles -> 888..895 */
#define AF_OBJ_TILE_TRAFFIC_TAXI     896u /*  8 tiles -> 896..903 */
#define AF_OBJ_TILE_TRAFFIC_SEDAN    904u /*  8 tiles -> 904..911 */
#define AF_OBJ_TILE_TRAFFIC_VAN      912u /*  8 tiles -> 912..919 */
#define AF_OBJ_TILE_PED_COAT         920u /*  8 tiles -> 920..927 */
#define AF_OBJ_TILE_PED_UMBRELLA     928u /*  8 tiles -> 928..935 */
#define AF_OBJ_TILE_PED_JACKET       936u /*  8 tiles -> 936..943 (80 free!) */

/* Mode 4 Hybrid Poly3D OBJ VRAM base starts at 0x06014000 (tile index >= 512, 16 KB max) */
#define AF_M4_OBJ_CAR_C   512u /* 32 tiles -> 512..543 */
#define AF_M4_OBJ_CAR_L   544u /* 32 tiles -> 544..575 */
#define AF_M4_OBJ_CAR_R   576u /* 32 tiles -> 576..607 */
#define AF_M4_OBJ_SHADOW  608u /*  8 tiles -> 608..615 */
#define AF_M4_OBJ_RAIN    616u /*  2 tiles -> 616..617 */
#define AF_M4_OBJ_SPRAY   618u /*  1 tile  -> 618 (107 / 512 tiles = 3.3 KB / 16 KB) */

#define AF_M4_PAGE0_ADDR  0x06000000u
#define AF_M4_PAGE1_ADDR  0x0600A000u

static OBJATTR                 s_shadow_oam[AF_OAM_COUNT];
static af_chunk_ring_t         s_city_ring;
#ifdef AF_USE_LEGACY_MODE1_CITY
static af_affine_ring_t        s_affine_ring;
#endif
static af_persp_vehicle_t      s_city_veh;
static EWRAM_BSS af_street_life_t s_street_life;
static EWRAM_BSS af_ch1_state_t   s_ch1;
static af_poly3d_fb_t             s_p3d_fb;
static uint8_t                    s_p3d_page = 0u;
static af_district_t              s_p3d_last_dist = AF_DISTRICT_COUNT;
static EWRAM_BSS uint16_t         s_p3d_pal[256];
static bool                       s_p3d_pal_dirty = false;
static uint16_t                s_visited_districts_mask = 0;
static bool                    s_debug_map_active = false;
static bool                    s_prev_debug_map_active = false;
#ifdef AF_USE_LEGACY_MODE1_CITY
static EWRAM_BSS af_affine_chunk_write_t s_affine_writes[AF_AFFINE_DIRTY_MAX];
static uint16_t                s_affine_write_count = 0;
static af_persp_scanline_t     s_persp_scanlines[AF_PERSP_SCANLINE_COUNT];
static af_persp_scanline_t     s_persp_next_lines[AF_PERSP_SCANLINE_COUNT];
static uint16_t                s_sky_scroll_x = 0;
static af_sky_trans_t          s_sky_trans;
static EWRAM_BSS uint32_t      s_hud_minimap_tiles[AF_HUD_GAUGE_TILES][8];
static EWRAM_BSS uint32_t      s_hud_speedo_tiles[AF_HUD_GAUGE_TILES][8];
static EWRAM_BSS uint32_t      s_hud_bar_tiles[AF_HUD_BAR_TILES][8];
static EWRAM_BSS uint32_t      s_debug_map_tiles[AF_DEBUG_MAP_TILES][8];
static uint32_t                s_last_minimap_key = 0xFFFFFFFFu;
static uint32_t                s_last_hud_text_key = 0xFFFFFFFFu;
static int32_t                 s_last_speedo_key  = -1;
static uint8_t                 s_last_visited_cnt = 255u;
static bool                    s_hud_minimap_dirty = true;
static bool                    s_hud_speedo_dirty  = true;
static bool                    s_hud_bar_dirty     = true;
static char                    s_hud_text[2][AF_HUD_TEXT_COLS + 1];
#endif
static volatile uint16_t       s_last_cpu_vcount = 0;
static volatile uint16_t       s_peak_cpu_lines  = 0;
static volatile uint16_t       s_peak_breakdown[6];
static volatile uint16_t       s_peak_oam_count  = 0;
static volatile uint32_t       s_vblank_total    = 0;

static void on_vblank_isr(void) {
    s_vblank_total++;
}

#ifdef AF_USE_LEGACY_MODE1_CITY
static IWRAM_CODE ARM_CODE void persp_vcount_isr(void) {
    REG_IF = IRQ_HBLANK;
    REG_IE |= IRQ_HBLANK;
}

static IWRAM_CODE ARM_CODE void persp_hblank_isr(void) {
    u16 vc = REG_VCOUNT;
    if (vc >= (AF_PERSP_HORIZON_Y - 1u) && vc < (AF_SCREEN_H - 1u)) {
        const af_persp_scanline_t *s = &s_persp_scanlines[vc - (AF_PERSP_HORIZON_Y - 1u)];
        REG_BG2PA    = (u16)s->pa;
        REG_BG2PB    = 0;
        REG_BG2PC    = (u16)s->pc;
        REG_BG2PD    = 0;
        REG_BG2X     = (u32)s->bg2x;
        REG_BG2Y     = (u32)s->bg2y;
        REG_BLDALPHA = s->bldalpha;
    }
    if (vc >= (AF_SCREEN_H - 2u)) {
        REG_IE &= (u16)~IRQ_HBLANK;
    }
}
#endif /* AF_USE_LEGACY_MODE1_CITY */

void af_platform_init(void) {
    /* Enable standard GBA GamePak Waitstate 0 (N=3, S=1) + Prefetch Buffer (REG_WAITCNT = 0x4317) */
    *(volatile u16 *)(REG_BASE + 0x0204u) = 0x4317u;
    irqInit();
    irqSet(IRQ_VBLANK, on_vblank_isr);
    irqEnable(IRQ_VBLANK);
}

void af_platform_wait_frame(void) {
    for (int i = 0; i < AF_VBLANKS_PER_FRAME; ++i) {
        VBlankIntrWait();
    }
}

uint16_t af_platform_poll_keys(void) {
    scanKeys();
    return keysDown();
}

static uint16_t map_gba_keys(uint16_t gba_keys) {
    uint16_t mask = 0;
    if (gba_keys & KEY_A)      mask |= AF_INPUT_A;
    if (gba_keys & KEY_B)      mask |= AF_INPUT_B;
    if (gba_keys & KEY_START)  mask |= AF_INPUT_START;
    if (gba_keys & KEY_SELECT) mask |= AF_INPUT_SELECT;
    if (gba_keys & KEY_RIGHT)  mask |= AF_INPUT_RIGHT;
    if (gba_keys & KEY_LEFT)   mask |= AF_INPUT_LEFT;
    if (gba_keys & KEY_UP)     mask |= AF_INPUT_UP;
    if (gba_keys & KEY_DOWN)   mask |= AF_INPUT_DOWN;
    if (gba_keys & KEY_L)      mask |= AF_INPUT_L;
    if (gba_keys & KEY_R)      mask |= AF_INPUT_R;
    return mask;
}

static void clear_shadow_oam(void) {
    for (int i = 0; i < AF_OAM_COUNT; ++i) {
        s_shadow_oam[i].attr0 = ATTR0_DISABLED;
        s_shadow_oam[i].attr1 = 0;
        s_shadow_oam[i].attr2 = 0;
        s_shadow_oam[i].dummy = 0;
    }
}

static void pack_4bpp_tile(u32 *dst, const char *rows[8]) {
    for (int y = 0; y < 8; ++y) {
        u32 word = 0;
        for (int x = 0; x < 8; ++x) {
            char ch = rows[y][x];
            u32 nibble = 0;
            if (ch >= '0' && ch <= '9') {
                nibble = (u32)(ch - '0');
            } else if (ch >= 'A' && ch <= 'F') {
                nibble = (u32)(ch - 'A' + 10);
            }
            word |= (nibble << (x * 4));
        }
        dst[y] = word;
    }
}

static void load_test_room_graphics(const af_tilemap_t *map) {
    irqDisable(IRQ_VCOUNT | IRQ_HBLANK);
    REG_WININ   = 0;
    REG_WINOUT  = 0;
    REG_BG2PA   = 256; REG_BG2PB = 0; REG_BG2PC = 0; REG_BG2PD = 256;
    REG_BG2X    = 0;   REG_BG2Y  = 0;

    static const char *tile_floor[8] = {
        "21111111", "11111111", "11111111", "11111111",
        "11112111", "11111111", "11111111", "11111111"
    };
    static const char *tile_wall[8] = {
        "54444445", "43333335", "43333335", "55555555",
        "43354333", "43354333", "43354333", "55555555"
    };
    static const char *tile_pillar[8] = {
        "57777775", "76666667", "76777767", "76766767",
        "76766767", "76777767", "76666665", "55555555"
    };
    static const char *tile_carpet[8] = {
        "99999999", "98888889", "98888889", "98899889",
        "98899889", "98888889", "98888889", "99999999"
    };

    VBlankIntrWait();

    for (int i = 0; i < 256; ++i) {
        BG_PALETTE[i]     = 0;
        SPRITE_PALETTE[i] = 0;
    }

    BG_PALETTE[0] = RGB8(20, 25, 35);
    BG_PALETTE[1] = RGB8(34, 42, 56);
    BG_PALETTE[2] = RGB8(45, 55, 72);
    BG_PALETTE[3] = RGB8(74, 85, 104);
    BG_PALETTE[4] = RGB8(113, 128, 150);
    BG_PALETTE[5] = RGB8(26, 32, 44);
    BG_PALETTE[6] = RGB8(116, 66, 16);
    BG_PALETTE[7] = RGB8(151, 90, 22);
    BG_PALETTE[8] = RGB8(44, 82, 130);
    BG_PALETTE[9] = RGB8(49, 130, 206);

    dmaCopy(char_arjun_16x32Pal, &SPRITE_PALETTE[0], 32);

    u32 *bg_chr = (u32 *)CHAR_BASE_BLOCK(0);
    pack_4bpp_tile(&bg_chr[0 * 8], tile_floor);
    pack_4bpp_tile(&bg_chr[1 * 8], tile_wall);
    pack_4bpp_tile(&bg_chr[2 * 8], tile_pillar);
    pack_4bpp_tile(&bg_chr[3 * 8], tile_carpet);

    u16 *sb_left  = (u16 *)SCREEN_BASE_BLOCK(24);
    u16 *sb_right = (u16 *)SCREEN_BASE_BLOCK(25);
    for (int ty = 0; ty < 32; ++ty) {
        for (int tx = 0; tx < 64; ++tx) {
            u16 tile = AF_TILE_WALL;
            if (tx < (int)map->width && ty < (int)map->height) {
                tile = map->tiles[ty * map->width + tx];
            }
            if (tx < 32) {
                sb_left[ty * 32 + tx] = tile;
            } else {
                sb_right[ty * 32 + (tx - 32)] = tile;
            }
        }
    }

    dmaCopy(char_arjun_16x32Tiles, &SPRITE_GFX[0], char_arjun_16x32TilesLen);

    REG_BG0CNT  = BG_TILE_BASE(0) | BG_MAP_BASE(24) | BG_16_COLOR | BG_SIZE_1 | BG_PRIORITY(1);
    REG_BG0HOFS = 0;
    REG_BG0VOFS = 0;
    REG_BG1HOFS = 0;
    REG_BG1VOFS = 0;
    REG_BG2HOFS = 0;
    REG_BG2VOFS = 0;
    REG_DISPCNT = MODE_0 | BG0_ENABLE | OBJ_ENABLE | OBJ_1D_MAP;
}

static void copy_map_with_palbank(int sbb_start, const unsigned short *src_map, u16 pal_bank) {
    u16 *dst = (u16 *)SCREEN_BASE_BLOCK(sbb_start);
    u16 bank_bits = (u16)CHAR_PALETTE(pal_bank);
    for (int i = 0; i < 2048; ++i) {
        dst[i] = (u16)(src_map[i] | bank_bits);
    }
}

static void load_pseudo3d_street_graphics(void) {
    irqDisable(IRQ_VCOUNT | IRQ_HBLANK);
    REG_WININ   = 0;
    REG_WINOUT  = 0;
    VBlankIntrWait();

    for (int i = 0; i < 256; ++i) {
        BG_PALETTE[i]     = 0;
        SPRITE_PALETTE[i] = 0;
    }

    /* BG palettes: bank 0 = ground, bank 1 = facades, bank 2 = rooftops */
    dmaCopy(tileset_street_ground_tilesPal, &BG_PALETTE[0], 32);
    BG_PALETTE[0] = RGB8(20, 24, 34);
    dmaCopy(tileset_street_facade_tilesPal, &BG_PALETTE[16], 32);
    dmaCopy(tileset_street_roof_tilesPal,   &BG_PALETTE[32], 32);

    /* OBJ palettes: bank 0 = Arjun, bank 1 = NPC, bank 2 = Streetlamp */
    dmaCopy(char_arjun_16x32Pal,      &SPRITE_PALETTE[0],  32);
    dmaCopy(char_npc_16x32Pal,        &SPRITE_PALETTE[16], 32);
    dmaCopy(prop_streetlamp_16x32Pal, &SPRITE_PALETTE[32], 32);

    /* BG charblocks: CBB 0 = ground, CBB 1 = facades, CBB 2 = rooftops */
    dmaCopy(tileset_street_ground_tilesTiles, CHAR_BASE_BLOCK(0), tileset_street_ground_tilesTilesLen);
    dmaCopy(tileset_street_facade_tilesTiles, CHAR_BASE_BLOCK(1), tileset_street_facade_tilesTilesLen);
    dmaCopy(tileset_street_roof_tilesTiles,   CHAR_BASE_BLOCK(2), tileset_street_roof_tilesTilesLen);

    /* BG screenblocks: SBB 24..25 = BG0, 26..27 = BG1, 28..29 = BG2 */
    copy_map_with_palbank(24, tileset_street_ground_tilesMap, 0);
    copy_map_with_palbank(26, tileset_street_facade_tilesMap, 1);
    copy_map_with_palbank(28, tileset_street_roof_tilesMap,   2);

    /* OBJ tiles in 0x06010000 (1D mapping: 8 tiles per 16x32 sprite, 16 u16s per tile) */
    dmaCopy(char_arjun_16x32Tiles,      &SPRITE_GFX[0 * 16],  char_arjun_16x32TilesLen);
    dmaCopy(char_npc_16x32Tiles,        &SPRITE_GFX[8 * 16],  char_npc_16x32TilesLen);
    dmaCopy(prop_streetlamp_16x32Tiles, &SPRITE_GFX[16 * 16], prop_streetlamp_16x32TilesLen);

    /* Priority: BG2 roofs (0) > OBJ sprites (1) > BG1 facades (2) > BG0 ground (3) */
    REG_BG0CNT = BG_TILE_BASE(0) | BG_MAP_BASE(24) | BG_16_COLOR | BG_SIZE_1 | BG_PRIORITY(3);
    REG_BG1CNT = BG_TILE_BASE(1) | BG_MAP_BASE(26) | BG_16_COLOR | BG_SIZE_1 | BG_PRIORITY(2);
    REG_BG2CNT = BG_TILE_BASE(2) | BG_MAP_BASE(28) | BG_16_COLOR | BG_SIZE_1 | BG_PRIORITY(0);

    REG_BG0HOFS = 0; REG_BG0VOFS = 0;
    REG_BG1HOFS = 0; REG_BG1VOFS = 0;
    REG_BG2HOFS = 0; REG_BG2VOFS = 0;

    REG_DISPCNT = MODE_0 | BG0_ENABLE | BG1_ENABLE | BG2_ENABLE | OBJ_ENABLE | OBJ_1D_MAP;
}

static void write_depth_sorted_oam(const af_depth_sprite_t *sprites, uint16_t count) {
    uint16_t sorted[AF_STREET_OBJ_COUNT];
    uint16_t active = 0;

    clear_shadow_oam();
    if (!af_depth_sort_indices(sprites, count, sorted, &active)) {
        return;
    }

    for (uint16_t slot = 0; slot < active; ++slot) {
        const af_depth_sprite_t *sp = &sprites[sorted[slot]];
        u16 hflip = sp->hflip ? ATTR1_FLIP_X : 0;
        u16 shape_bits = (u16)(sp->shape << 14);
        u16 size_bits  = (u16)(sp->size << 14);

        s_shadow_oam[slot].attr0 = (u16)(ATTR0_COLOR_16 | shape_bits | OBJ_Y(sp->screen_y & 0xFF));
        s_shadow_oam[slot].attr1 = (u16)(size_bits | hflip | OBJ_X(sp->screen_x & 0x1FF));
        s_shadow_oam[slot].attr2 = (u16)(OBJ_CHAR(sp->tile_base) | OBJ_PALETTE(sp->pal_bank) | OBJ_PRIORITY(sp->priority));
    }
}

static void init_hud_font_cbb2(void) {
    /* 1bpp 8x8 glyph rows (MSB = leftmost pixel) for ASCII 32..95 (tiles 1..64); tile 0 = transparent */
    static const uint8_t s_font64[64][8] = {
        {0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00}, /* 32 ' ' */
        {0x20,0x20,0x20,0x20,0x20,0x00,0x20,0x00}, /* 33 '!' */
        {0x50,0x50,0x50,0x00,0x00,0x00,0x00,0x00}, /* 34 '"' */
        {0x50,0xF8,0x50,0x50,0xF8,0x50,0x00,0x00}, /* 35 '#' */
        {0x20,0x78,0xA0,0x70,0x28,0xF0,0x20,0x00}, /* 36 '$' */
        {0xC8,0xD0,0x20,0x20,0x40,0x98,0x18,0x00}, /* 37 '%' */
        {0x40,0xA0,0x40,0xA8,0x90,0x68,0x00,0x00}, /* 38 '&' */
        {0x20,0x20,0x40,0x00,0x00,0x00,0x00,0x00}, /* 39 ''' */
        {0x10,0x20,0x40,0x40,0x40,0x20,0x10,0x00}, /* 40 '(' */
        {0x40,0x20,0x10,0x10,0x10,0x20,0x40,0x00}, /* 41 ')' */
        {0x00,0x50,0x20,0xF8,0x20,0x50,0x00,0x00}, /* 42 '*' */
        {0x00,0x20,0x20,0xF8,0x20,0x20,0x00,0x00}, /* 43 '+' */
        {0x00,0x00,0x00,0x00,0x00,0x20,0x20,0x40}, /* 44 ',' */
        {0x00,0x00,0x00,0xF8,0x00,0x00,0x00,0x00}, /* 45 '-' */
        {0x00,0x00,0x00,0x00,0x00,0x60,0x60,0x00}, /* 46 '.' */
        {0x08,0x10,0x20,0x20,0x40,0x80,0x00,0x00}, /* 47 '/' */
        {0x70,0x88,0x98,0xA8,0xC8,0x88,0x70,0x00}, /* 48 '0' */
        {0x20,0x60,0x20,0x20,0x20,0x20,0x70,0x00}, /* 49 '1' */
        {0x70,0x88,0x08,0x30,0x40,0x80,0xF8,0x00}, /* 50 '2' */
        {0xF8,0x10,0x20,0x30,0x08,0x88,0x70,0x00}, /* 51 '3' */
        {0x10,0x30,0x50,0x90,0xF8,0x10,0x10,0x00}, /* 52 '4' */
        {0xF8,0x80,0xF0,0x08,0x08,0x88,0x70,0x00}, /* 53 '5' */
        {0x30,0x40,0x80,0xF0,0x88,0x88,0x70,0x00}, /* 54 '6' */
        {0xF8,0x08,0x10,0x20,0x40,0x40,0x40,0x00}, /* 55 '7' */
        {0x70,0x88,0x88,0x70,0x88,0x88,0x70,0x00}, /* 56 '8' */
        {0x70,0x88,0x88,0x78,0x08,0x10,0x60,0x00}, /* 57 '9' */
        {0x00,0x60,0x60,0x00,0x60,0x60,0x00,0x00}, /* 58 ':' */
        {0x00,0x60,0x60,0x00,0x60,0x20,0x40,0x00}, /* 59 ';' */
        {0x10,0x20,0x40,0x80,0x40,0x20,0x10,0x00}, /* 60 '<' */
        {0x00,0x00,0xF8,0x00,0xF8,0x00,0x00,0x00}, /* 61 '=' */
        {0x40,0x20,0x10,0x08,0x10,0x20,0x40,0x00}, /* 62 '>' */
        {0x70,0x88,0x08,0x30,0x20,0x00,0x20,0x00}, /* 63 '?' */
        {0x70,0x88,0xA8,0xB8,0xB0,0x80,0x70,0x00}, /* 64 '@' */
        {0x20,0x50,0x88,0xF8,0x88,0x88,0x88,0x00}, /* 65 'A' */
        {0xF0,0x88,0x88,0xF0,0x88,0x88,0xF0,0x00}, /* 66 'B' */
        {0x70,0x88,0x80,0x80,0x80,0x88,0x70,0x00}, /* 67 'C' */
        {0xE0,0x90,0x88,0x88,0x88,0x90,0xE0,0x00}, /* 68 'D' */
        {0xF8,0x80,0x80,0xF0,0x80,0x80,0xF8,0x00}, /* 69 'E' */
        {0xF8,0x80,0x80,0xF0,0x80,0x80,0x80,0x00}, /* 70 'F' */
        {0x70,0x88,0x80,0xB8,0x88,0x88,0x78,0x00}, /* 71 'G' */
        {0x88,0x88,0x88,0xF8,0x88,0x88,0x88,0x00}, /* 72 'H' */
        {0x70,0x20,0x20,0x20,0x20,0x20,0x70,0x00}, /* 73 'I' */
        {0x38,0x10,0x10,0x10,0x90,0x90,0x60,0x00}, /* 74 'J' */
        {0x88,0x90,0xA0,0xC0,0xA0,0x90,0x88,0x00}, /* 75 'K' */
        {0x80,0x80,0x80,0x80,0x80,0x80,0xF8,0x00}, /* 76 'L' */
        {0x88,0xD8,0xA8,0xA8,0x88,0x88,0x88,0x00}, /* 77 'M' */
        {0x88,0xC8,0xA8,0x98,0x88,0x88,0x88,0x00}, /* 78 'N' */
        {0x70,0x88,0x88,0x88,0x88,0x88,0x70,0x00}, /* 79 'O' */
        {0xF0,0x88,0x88,0xF0,0x80,0x80,0x80,0x00}, /* 80 'P' */
        {0x70,0x88,0x88,0x88,0xA8,0x90,0x68,0x00}, /* 81 'Q' */
        {0xF0,0x88,0x88,0xF0,0xA0,0x90,0x88,0x00}, /* 82 'R' */
        {0x78,0x80,0x80,0x70,0x08,0x08,0xF0,0x00}, /* 83 'S' */
        {0xF8,0x20,0x20,0x20,0x20,0x20,0x20,0x00}, /* 84 'T' */
        {0x88,0x88,0x88,0x88,0x88,0x88,0x70,0x00}, /* 85 'U' */
        {0x88,0x88,0x88,0x88,0x50,0x50,0x20,0x00}, /* 86 'V' */
        {0x88,0x88,0x88,0xA8,0xA8,0xD8,0x88,0x00}, /* 87 'W' */
        {0x88,0x88,0x50,0x20,0x50,0x88,0x88,0x00}, /* 88 'X' */
        {0x88,0x88,0x50,0x20,0x20,0x20,0x20,0x00}, /* 89 'Y' */
        {0xF8,0x08,0x10,0x20,0x40,0x80,0xF8,0x00}, /* 90 'Z' */
        {0x70,0x40,0x40,0x40,0x40,0x40,0x70,0x00}, /* 91 '[' */
        {0x80,0x40,0x20,0x20,0x10,0x08,0x00,0x00}, /* 92 '\' */
        {0x70,0x10,0x10,0x10,0x10,0x10,0x70,0x00}, /* 93 ']' */
        {0x20,0x50,0x88,0x00,0x00,0x00,0x00,0x00}, /* 94 '^' */
        {0x00,0x00,0x00,0x00,0x00,0x00,0xF8,0x00}  /* 95 '_' */
    };

    u32 *chr = (u32 *)CHAR_BASE_BLOCK(2);
    /* Tile 0: completely transparent for rows 2..31 */
    for (int y = 0; y < 8; ++y) {
        chr[y] = 0;
    }
    /* Tiles 1..64: transparent sky backdrop (0) + 1px drop shadow (1) + 1px top-padded crisp glyph (2) */
    for (int g = 0; g < 64; ++g) {
        u32 *dst = &chr[(AF_HUD_FONT_BASE + (u32)g) * 8];
        for (int y = 0; y < 8; ++y) {
            uint8_t bits = (y > 0) ? s_font64[g][y - 1] : 0u;
            uint8_t prev = (y > 1) ? s_font64[g][y - 2] : 0u;
            u32 word = 0;
            for (int x = 0; x < 8; ++x) {
                uint8_t fg   = (bits >> (7 - x)) & 1u;
                uint8_t left = (x > 0) ? ((bits >> (8 - x)) & 1u) : 0u;
                uint8_t up   = (prev >> (7 - x)) & 1u;
                uint8_t diag = (x > 0) ? ((prev >> (8 - x)) & 1u) : 0u;
                u32 pix = fg ? 2u : ((left || up || diag) ? 1u : 0u);
                word |= (pix << (x * 4));
            }
            dst[y] = word;
        }
    }
}

#ifdef AF_USE_LEGACY_MODE1_CITY
static void write_8bpp_tile_from_pix(u32 *dst, const uint8_t pix[8][8], u32 base) {
    for (int row = 0; row < 8; ++row) {
        u32 lo = 0;
        u32 hi = 0;
        for (int x = 0; x < 4; ++x) {
            lo |= ((base + pix[row][x]) << (x * 8));
            hi |= ((base + pix[row][x + 4]) << (x * 8));
        }
        dst[row * 2 + 0] = lo;
        dst[row * 2 + 1] = hi;
    }
}

static void upload_road_kit_8bpp(void) {
    u32 *chr8 = (u32 *)CHAR_BASE_BLOCK(1);
    uint8_t px[8][8];
    for (uint32_t tid = 0; tid < AF_AFFINE_KIT_USED_TILES; ++tid) {
        af_road_kit_build_tile_8bpp((uint8_t)tid, px);
        write_8bpp_tile_from_pix(&chr8[tid * 16u], px, 0u);
    }
}

static void init_noir_rain_obj_tiles(void) {
    static const char *rain_top[8] = {
        "00000020", "00000210", "00002100", "00021000",
        "00010000", "00000000", "00000000", "00000010"
    };
    static const char *rain_bot[8] = {
        "00000210", "00002100", "00010000", "00000000",
        "00000000", "00000200", "00001000", "00000000"
    };
    u32 *obj = (u32 *)&SPRITE_GFX[AF_OBJ_TILE_RAIN * 16u];
    pack_4bpp_tile(&obj[0], rain_top);
    pack_4bpp_tile(&obj[8], rain_bot);

    static const char *cursor_8x8[8] = {
        "00020000", "00020000", "00212000", "22101220",
        "00212000", "00020000", "00020000", "00000000"
    };
    u32 *cur = (u32 *)&SPRITE_GFX[AF_OBJ_TILE_CURSOR * 16u];
    pack_4bpp_tile(&cur[0], cursor_8x8);
}

static void init_debug_map_vram(void) {
    u32 *cbb2 = (u32 *)CHAR_BASE_BLOCK(2);
    /* Solid dark navy tile 124 (color 1 of bank 1) for opaque map backdrop */
    for (int r = 0; r < 8; ++r) {
        cbb2[AF_HUD_SOLID_BG_TILE * 8u + (u32)r] = 0x11111111u;
    }

    af_debug_map_render_4bpp(s_debug_map_tiles);
    dmaCopy(s_debug_map_tiles, &cbb2[AF_DEBUG_MAP_TILE_BASE * 8u], sizeof(s_debug_map_tiles));

    /* Bank 15 (240..255): Debug map palette (zero overlap with 8bpp road kit 32..183) */
    u16 *mp = &BG_PALETTE[15 * 16];
    mp[0]  = RGB8(10, 14, 22);
    mp[1]  = RGB8(82, 96, 118);   /* DWN: civic slate */
    mp[2]  = RGB8(130, 88, 70);   /* OLD: damp brick */
    mp[3]  = RGB8(72, 116, 78);   /* RES: sage suburb */
    mp[4]  = RGB8(38, 78, 52);    /* KRS: deep pine forest */
    mp[5]  = RGB8(126, 98, 62);   /* IND: oil & rust */
    mp[6]  = RGB8(64, 108, 128);  /* PRT: steel dock */
    mp[7]  = RGB8(168, 148, 104); /* BCH: sandy shore */
    mp[8]  = RGB8(118, 152, 166); /* HSP: medical cyan */
    mp[9]  = RGB8(94, 102, 82);   /* AIR: olive tarmac */
    mp[10] = RGB8(232, 238, 246); /* Major avenue */
    mp[11] = RGB8(24, 58, 106);   /* Ocean water */
    mp[12] = RGB8(46, 224, 116);  /* ACCESSIBLE marker */
    mp[13] = RGB8(248, 206, 62);  /* MISSION_ONLY marker */
    mp[14] = RGB8(238, 64, 68);   /* LOCKED_UNTIL_CHAPTER marker */
    mp[15] = RGB8(186, 198, 214); /* SCENERY / secondary road / frame */

    /* Compose SBB 27 (32x32 BG0 tilemap) */
    u16 *sbb27 = (u16 *)SCREEN_BASE_BLOCK(27);
    u16 bg_pal = (u16)CHAR_PALETTE(1);
    u16 mp_pal = (u16)CHAR_PALETTE(15);
    for (int i = 0; i < 1024; ++i) {
        sbb27[i] = (u16)(AF_HUD_SOLID_BG_TILE | bg_pal);
    }

    static const char *k_title = "ASHFALL 48X36 DEBUG MAP";
    for (int c = 0; k_title[c] != '\0' && (3 + c) < 30; ++c) {
        sbb27[1 * 32 + 3 + c] = (u16)((AF_HUD_FONT_BASE + (u16)(k_title[c] - 32)) | bg_pal);
    }
    static const char *k_leg1 = "MAJ:WHT  SEC:GRY  RD-08:KRS";
    for (int c = 0; k_leg1[c] != '\0' && (1 + c) < 30; ++c) {
        sbb27[17 * 32 + 1 + c] = (u16)((AF_HUD_FONT_BASE + (u16)(k_leg1[c] - 32)) | bg_pal);
    }
    static const char *k_leg2 = "G:ACC Y:MSN R:LCK SEL+ST:EXIT";
    for (int c = 0; k_leg2[c] != '\0' && (1 + c) < 30; ++c) {
        sbb27[18 * 32 + 1 + c] = (u16)((AF_HUD_FONT_BASE + (u16)(k_leg2[c] - 32)) | bg_pal);
    }

    /* Map tiles occupy rows 3..16 (y=24..135), cols 6..23 (x=48..191) */
    for (u32 ty = 0; ty < AF_DEBUG_MAP_TILE_H; ++ty) {
        for (u32 tx = 0; tx < AF_DEBUG_MAP_TILE_W; ++tx) {
            u16 tid = (u16)(AF_DEBUG_MAP_TILE_BASE + ty * AF_DEBUG_MAP_TILE_W + tx);
            sbb27[(3u + ty) * 32u + (6u + tx)] = (u16)(tid | mp_pal);
        }
    }
}

typedef struct {
    const unsigned int   *tiles;
    uint16_t              tile_count;
    const unsigned short *map;
    u16                   sky_tint;
    u16                   light_tint;
} af_sky_asset_t;

static const af_sky_asset_t s_district_skies[AF_DISTRICT_COUNT] = {
    { tileset_sky_downtown_tilesTiles,     (uint16_t)(tileset_sky_downtown_tilesTilesLen / 32u),
      tileset_sky_downtown_tilesMap,       RGB8(28, 42, 62), RGB8(216, 178, 86) },
    { tileset_sky_old_ashfall_tilesTiles,  (uint16_t)(tileset_sky_old_ashfall_tilesTilesLen / 32u),
      tileset_sky_old_ashfall_tilesMap,    RGB8(46, 36, 38), RGB8(224, 152, 74) },
    { tileset_sky_residential_tilesTiles,  (uint16_t)(tileset_sky_residential_tilesTilesLen / 32u),
      tileset_sky_residential_tilesMap,    RGB8(26, 46, 44), RGB8(220, 186, 94) },
    { tileset_sky_krish_estate_tilesTiles, (uint16_t)(tileset_sky_krish_estate_tilesTilesLen / 32u),
      tileset_sky_krish_estate_tilesMap,   RGB8(18, 30, 44), RGB8(232, 192, 92) },
    { tileset_sky_industrial_tilesTiles,   (uint16_t)(tileset_sky_industrial_tilesTilesLen / 32u),
      tileset_sky_industrial_tilesMap,     RGB8(52, 36, 32), RGB8(228, 82, 54)  },
    { tileset_sky_comm_port_tilesTiles,    (uint16_t)(tileset_sky_comm_port_tilesTilesLen / 32u),
      tileset_sky_comm_port_tilesMap,      RGB8(22, 44, 56), RGB8(224, 148, 66) },
    { tileset_sky_beach_tilesTiles,        (uint16_t)(tileset_sky_beach_tilesTilesLen / 32u),
      tileset_sky_beach_tilesMap,          RGB8(32, 54, 72), RGB8(238, 188, 92) },
    { tileset_sky_hospital_tilesTiles,     (uint16_t)(tileset_sky_hospital_tilesTilesLen / 32u),
      tileset_sky_hospital_tilesMap,       RGB8(36, 52, 64), RGB8(142, 224, 240) },
    { tileset_sky_airport_tilesTiles,      (uint16_t)(tileset_sky_airport_tilesTilesLen / 32u),
      tileset_sky_airport_tilesMap,        RGB8(32, 38, 48), RGB8(120, 204, 242) }
};

static void write_skyline_sbb24_strip(u16 tile_offset, const unsigned short *src_map) {
    u16 *sbb24 = (u16 *)SCREEN_BASE_BLOCK(24);
    for (int i = 0; i < 160; ++i) {
        u16 entry = src_map[i];
        u16 tid   = (u16)((entry & 0x03FFu) + tile_offset);
        u16 flg   = (u16)(entry & 0x0C00u);
        sbb24[4 * 32 + i] = (u16)(tid | flg);
    }
}

static void apply_sky_palette_for_step(const af_sky_trans_t *st) {
    const af_sky_asset_t *sky = &s_district_skies[st->active_dist];
    const u16 mist_col = af_persp_lerp_rgb555(RGB8(78, 102, 126), sky->sky_tint, 3u); /* horizon mist bridge */
    uint8_t sky_fog_q4 = (uint8_t)(st->mist_q4 >> 1);

    /* Backdrop RGB drives REG_BLDALPHA road-to-horizon haze fade on scanlines y=68..83 */
    BG_PALETTE[0] = af_persp_lerp_rgb555(RGB8(48, 66, 86), sky->sky_tint, 5u);
    for (int i = 1; i <= 8; ++i) {
        u16 base = af_persp_lerp_rgb555(tileset_sky_noir_tilesPal[i], sky->sky_tint, 4u);
        /* Lift darkest upper-cloud ramp slightly to avoid harsh blocky banding */
        if (i <= 3) {
            base = af_persp_lerp_rgb555(base, mist_col, (uint8_t)(4u - i));
        }
        BG_PALETTE[i] = af_persp_lerp_rgb555(base, mist_col, sky_fog_q4);
    }
    for (int i = 9; i <= 15; ++i) {
        u16 base = tileset_sky_noir_tilesPal[i];
        if (i == 14 || i == 15) {
            base = af_persp_lerp_rgb555(base, sky->light_tint, 6u);
        } else {
            /* Gentle atmospheric depth softening on distant skyline towers */
            base = af_persp_lerp_rgb555(base, mist_col, (uint8_t)(i <= 10 ? 3u : 2u));
        }
        BG_PALETTE[i] = af_persp_lerp_rgb555(base, mist_col, st->mist_q4);
    }
}

static void flush_sky_transition_to_vram(void) {
    if (!s_sky_trans.initialized) {
        return;
    }
    if (s_sky_trans.streaming_tiles) {
        const af_sky_asset_t *target = &s_district_skies[s_sky_trans.target_dist];
        u16 slot_base = (s_sky_trans.active_slot == 0u) ? AF_SKY_SLOT1_TILE_BASE : AF_SKY_SLOT0_TILE_BASE;
        uint16_t start_tile = 0;
        uint16_t tile_count = 0;
        af_sky_trans_tile_slice(s_sky_trans.stream_slice_idx, target->tile_count, &start_tile, &tile_count);
        if (tile_count > 0u) {
            u32 *cbb0 = (u32 *)CHAR_BASE_BLOCK(0);
            dmaCopy(&target->tiles[start_tile * 8u], &cbb0[(slot_base + start_tile) * 8u], tile_count * 32u);
        }
    }
    if (s_sky_trans.swap_map_now) {
        u16 new_base = (s_sky_trans.active_slot == 0u) ? AF_SKY_SLOT0_TILE_BASE : AF_SKY_SLOT1_TILE_BASE;
        write_skyline_sbb24_strip(new_base, s_district_skies[s_sky_trans.active_dist].map);
    }
    if (s_sky_trans.swapping || s_sky_trans.swap_map_now || s_sky_trans.mist_q4 == 0u) {
        apply_sky_palette_for_step(&s_sky_trans);
    }
}

static void init_city_palettes(void) {
    /* Bank 0: Painted rainy-noir sky + active district skyline */
    apply_sky_palette_for_step(&s_sky_trans);

    /* Bank 1: Small rainy-noir HUD overlay */
    BG_PALETTE[16 + 0]  = 0;
    BG_PALETTE[16 + 1]  = RGB8(12, 16, 26);
    BG_PALETTE[16 + 2]  = RGB8(224, 232, 244);
    BG_PALETTE[16 + 3]  = RGB8(52, 198, 112);
    BG_PALETTE[16 + 4]  = RGB8(228, 58, 60);
    BG_PALETTE[16 + 5]  = RGB8(144, 140, 130); /* warm slate-tan radar city blocks */
    BG_PALETTE[16 + 6]  = RGB8(184, 178, 162); /* beach radar sand & metallic bevel */
    BG_PALETTE[16 + 7]  = RGB8(24, 32, 46);
    BG_PALETTE[16 + 8]  = RGB8(28, 78, 136);
    BG_PALETTE[16 + 9]  = RGB8(244, 202, 82);
    BG_PALETTE[16 + 10] = RGB8(34, 44, 60);
    BG_PALETTE[16 + 11] = RGB8(116, 236, 156); /* glossy progress bar top sheen */

    /* Shared road kit (32..95) + shared features (96..111) + 9 district grounds (112..183) */
    uint16_t kit_pal[256];
    memset(kit_pal, 0, sizeof(kit_pal));
    af_road_kit_fill_palette_rgb555(kit_pal);
    for (int i = (int)AF_PAL_ROAD_BASE; i < (int)(AF_PAL_DIST_GROUND_BASE + AF_DISTRICT_COUNT * 8u); ++i) {
        BG_PALETTE[i] = kit_pal[i];
    }
}

static void flush_affine_writes_to_vram(void) {
    if (s_affine_write_count == 0) {
        return;
    }
    u16 *sbb28 = (u16 *)SCREEN_BASE_BLOCK(28);
    for (uint16_t k = 0; k < s_affine_write_count; ++k) {
        const af_affine_chunk_write_t *w = &s_affine_writes[k];
        u32 row_base = (u32)w->sbb_cy * 16u;
        u32 col_half = ((u32)w->sbb_cx * 16u) >> 1;
        for (u32 ly = 0; ly < 16u; ++ly) {
            u16 *dst = &sbb28[(row_base + ly) * 32u + col_half];
            const uint8_t *src = &w->entries[ly * 16u];
            for (u32 hx = 0; hx < 8u; ++hx) {
                dst[hx] = (u16)((u16)src[hx * 2u] | ((u16)src[hx * 2u + 1u] << 8));
            }
        }
    }
    s_affine_write_count = 0;
}

static void flush_city_hud_to_vram(void) {
    u16 *sbb = (u16 *)SCREEN_BASE_BLOCK(26);
    u16 pal  = (u16)CHAR_PALETTE(1);

    if (s_hud_minimap_dirty || s_hud_speedo_dirty || s_hud_bar_dirty) {
        u32 *chr = (u32 *)CHAR_BASE_BLOCK(2);
        if (s_hud_minimap_dirty) {
            dmaCopy(s_hud_minimap_tiles, &chr[AF_HUD_MINIMAP_BASE * 8u], sizeof(s_hud_minimap_tiles));
            s_hud_minimap_dirty = false;
        }
        if (s_hud_speedo_dirty) {
            dmaCopy(s_hud_speedo_tiles, &chr[AF_HUD_SPEEDO_BASE * 8u], sizeof(s_hud_speedo_tiles));
            s_hud_speedo_dirty = false;
        }
        if (s_hud_bar_dirty) {
            dmaCopy(s_hud_bar_tiles, &chr[AF_HUD_BAR_BASE * 8u], sizeof(s_hud_bar_tiles));
            s_hud_bar_dirty = false;
        }
    }

    /* Compact reference HUD: Row 0 = district over open sky; Row 1 = 8-tile bar + short info */
    for (int col = 0; col < AF_HUD_TEXT_COLS; ++col) {
        unsigned char ch = (unsigned char)s_hud_text[0][col];
        if (ch >= 'a' && ch <= 'z') ch = (unsigned char)(ch - ('a' - 'A'));
        if (ch < 32 || ch > 95) ch = ' ';
        sbb[col] = (u16)((AF_HUD_FONT_BASE + (u16)(ch - 32)) | pal);
    }
    for (int i = 0; i < AF_HUD_BAR_TILES; ++i) {
        sbb[32 + i] = (u16)((AF_HUD_BAR_BASE + (u16)i) | pal);
    }
    sbb[32 + 8] = pal;
    for (int col = 0; col < 15; ++col) {
        unsigned char ch = (unsigned char)s_hud_text[1][col];
        if (ch >= 'a' && ch <= 'z') ch = (unsigned char)(ch - ('a' - 'A'));
        if (ch < 32 || ch > 95) ch = ' ';
        sbb[32 + 9 + col] = (u16)((AF_HUD_FONT_BASE + (u16)(ch - 32)) | pal);
    }
}

static void format_hud_line_padded(char dst[AF_HUD_TEXT_COLS + 1], const char *src) {
    int i = 0;
    while (i < AF_HUD_TEXT_COLS && src[i] != '\0') {
        char c = src[i];
        if (c >= 'a' && c <= 'z') {
            c = (char)(c - ('a' - 'A'));
        }
        dst[i++] = c;
    }
    while (i < AF_HUD_TEXT_COLS) {
        dst[i++] = ' ';
    }
    dst[AF_HUD_TEXT_COLS] = '\0';
}

static int hud_append_str(char *dst, int pos, int max_len, const char *s) {
    while (*s && pos < max_len) {
        dst[pos++] = *s++;
    }
    return pos;
}

static int hud_append_2d(char *dst, int pos, int max_len, int v) {
    if (v < 0) v = 0;
    if (v > 99) v = 99;
    if (pos < max_len) dst[pos++] = (char)('0' + (v / 10));
    if (pos < max_len) dst[pos++] = (char)('0' + (v % 10));
    return pos;
}

static void update_city_hud(const af_persp_vehicle_t *veh) {
    int32_t px = AF_FIXED_TO_INT(veh->x);
    int32_t py = AF_FIXED_TO_INT(veh->y);
    int32_t cx = px / AF_CITY_CHUNK_PX;
    int32_t cy = py / AF_CITY_CHUNK_PX;
    af_district_t dist = af_city_district_at_px(px, py);

    if (dist < AF_DISTRICT_COUNT) {
        s_visited_districts_mask |= (uint16_t)(1u << (uint16_t)dist);
    }
    uint8_t visited_count = 0;
    for (int i = 0; i < AF_DISTRICT_COUNT; ++i) {
        if (s_visited_districts_mask & (1u << i)) {
            visited_count++;
        }
    }

    const af_landmark_t *lm = af_city_nearest_landmark(px, py, 64);
    uint8_t lm_id = lm ? (uint8_t)(lm->id + 1u) : 0u;
    uint32_t text_key = (((uint32_t)dist & 0x0Fu) << 28) |
                        (((uint32_t)cx & 0x3Fu) << 22)   |
                        (((uint32_t)cy & 0x3Fu) << 16)   |
                        (((uint32_t)lm_id & 0x3Fu) << 10)|
                        ((uint32_t)visited_count & 0x0Fu);
    if (text_key != s_last_hud_text_key) {
        char line1[32];
        int p = 0;
        if (lm) {
            p = hud_append_str(line1, p, 31, lm->short_name);
            if (lm->tag == AF_INTERIOR_LOCKED_UNTIL_CHAPTER) {
                p = hud_append_str(line1, p, 31, " [LOCK");
                if (lm->unlock_chapter >= 10u && p < 31) {
                    line1[p++] = (char)('0' + (lm->unlock_chapter / 10u));
                }
                if (p < 31) line1[p++] = (char)('0' + (lm->unlock_chapter % 10u));
                if (p < 31) line1[p++] = ']';
            } else if (lm->tag != AF_INTERIOR_SCENERY) {
                p = hud_append_str(line1, p, 31, " ");
                p = hud_append_str(line1, p, 31, af_interior_tag_short(lm->tag));
            }
        } else {
            const af_road_def_t *road = af_city_road_at_chunk(cx, cy);
            if (road) {
                p = hud_append_str(line1, p, 31, road->code);
                p = hud_append_str(line1, p, 31, ":");
                p = hud_append_str(line1, p, 31, af_district_short_code(road->from));
                p = hud_append_str(line1, p, 31, "->");
                p = hud_append_str(line1, p, 31, af_district_short_code(road->to));
            } else {
                p = hud_append_str(line1, p, 31, "C(");
                p = hud_append_2d(line1, p, 31, (int)cx);
                p = hud_append_str(line1, p, 31, ",");
                p = hud_append_2d(line1, p, 31, (int)cy);
                p = hud_append_str(line1, p, 31, ") ");
                if (p < 31) line1[p++] = (char)('0' + visited_count);
                p = hud_append_str(line1, p, 31, "/9");
            }
        }
        line1[p] = '\0';
        format_hud_line_padded(s_hud_text[0], af_district_name(dist));
        format_hud_line_padded(s_hud_text[1], line1);
        s_last_hud_text_key = text_key;
    }

    uint32_t mmap_key = (((uint32_t)(px >> 4) & 0x3FFu) << 15) |
                        (((uint32_t)(py >> 4) & 0x3FFu) << 5)  |
                        ((uint32_t)(veh->yaw >> 3) & 0x1Fu);
    if (mmap_key != s_last_minimap_key && (s_affine_write_count == 0u || s_last_minimap_key == 0xFFFFFFFFu)) {
        af_hud_render_minimap_4bpp(px, py, veh->yaw, &s_city_ring, s_hud_minimap_tiles);
        s_last_minimap_key  = mmap_key;
        s_hud_minimap_dirty = true;
    }

    int32_t spd_key = (veh->speed_q8 >= 0 ? veh->speed_q8 : -veh->speed_q8) >> 5;
    if (spd_key != s_last_speedo_key) {
        af_hud_render_speedo_4bpp(veh->speed_q8, s_hud_speedo_tiles);
        s_last_speedo_key  = spd_key;
        s_hud_speedo_dirty = true;
    }

    if (visited_count != s_last_visited_cnt) {
        af_hud_render_progress_bar_4bpp((uint8_t)((visited_count * (AF_HUD_BAR_TILES * 8u)) / AF_DISTRICT_COUNT),
                                        AF_HUD_BAR_TILES * 8u, s_hud_bar_tiles);
        s_last_visited_cnt = visited_count;
        s_hud_bar_dirty    = true;
    }
}

static void init_hud_gauge_map_slots(void) {
    u16 *sbb = (u16 *)SCREEN_BASE_BLOCK(26);
    u16 pal  = (u16)CHAR_PALETTE(1);

    for (int i = 0; i < 1024; ++i) {
        sbb[i] = 0;
    }
    /* Top-right 40x40 circular minimap: rows 0..4, cols 25..29 */
    for (int ty = 0; ty < AF_HUD_GAUGE_TILE_W; ++ty) {
        for (int tx = 0; tx < AF_HUD_GAUGE_TILE_W; ++tx) {
            u16 tid = (u16)(AF_HUD_MINIMAP_BASE + (u32)(ty * AF_HUD_GAUGE_TILE_W + tx));
            sbb[ty * 32 + (25 + tx)] = (u16)(tid | pal);
        }
    }
    /* Bottom-right 40x40 round speedometer: rows 15..19, cols 25..29 */
    for (int ty = 0; ty < AF_HUD_GAUGE_TILE_W; ++ty) {
        for (int tx = 0; tx < AF_HUD_GAUGE_TILE_W; ++tx) {
            u16 tid = (u16)(AF_HUD_SPEEDO_BASE + (u32)(ty * AF_HUD_GAUGE_TILE_W + tx));
            sbb[(15 + ty) * 32 + (25 + tx)] = (u16)(tid | pal);
        }
    }
}

static void emit_player_car_and_shadow(const af_persp_vehicle_t *veh, uint16_t *slot) {
    if (*slot >= AF_OAM_COUNT - 3) {
        return;
    }
    uint16_t car_tile = AF_OBJ_TILE_CAR_C;
    if (veh->steer < 0) car_tile = AF_OBJ_TILE_CAR_L;
    else if (veh->steer > 0) car_tile = AF_OBJ_TILE_CAR_R;
    int32_t bounce = 0;
    if (veh->speed_q8 != 0) {
        bounce = (int32_t)((veh->tick >> (veh->offroad ? 1 : 2)) & 1u);
        if (veh->offroad && ((veh->tick & 3u) == 0u)) bounce = 2; /* tactile shoulder rumble */
    }
    int32_t car_x  = 88 + (int32_t)veh->lean_px;

    /* 64x32 3D normal-shaded modern grand tourer centered at x=88..152, y=110..142 + drift bank */
    s_shadow_oam[*slot].attr0 = (u16)(ATTR0_COLOR_16 | ATTR0_WIDE | OBJ_Y((110 + bounce) & 0xFF));
    s_shadow_oam[*slot].attr1 = (u16)(ATTR1_SIZE_64 | OBJ_X(car_x & 0x1FF));
    s_shadow_oam[*slot].attr2 = (u16)(OBJ_CHAR(car_tile) | OBJ_PALETTE(0) | OBJ_PRIORITY(1));
    (*slot)++;

    /* Wide 64x16 continuous checkerboard oval shadow tightly grounding rear tires (y=127..143) */
    s_shadow_oam[*slot].attr0 = (u16)(ATTR0_COLOR_16 | ATTR0_WIDE | OBJ_Y(127 & 0xFF));
    s_shadow_oam[*slot].attr1 = (u16)(ATTR1_SIZE_32 | OBJ_X(car_x & 0x1FF));
    s_shadow_oam[*slot].attr2 = (u16)(OBJ_CHAR(AF_OBJ_TILE_SHADOW) | OBJ_PALETTE(1) | OBJ_PRIORITY(1));
    (*slot)++;

    s_shadow_oam[*slot].attr0 = (u16)(ATTR0_COLOR_16 | ATTR0_WIDE | OBJ_Y(127 & 0xFF));
    s_shadow_oam[*slot].attr1 = (u16)(ATTR1_SIZE_32 | ATTR1_FLIP_X | OBJ_X((car_x + 32) & 0x1FF));
    s_shadow_oam[*slot].attr2 = (u16)(OBJ_CHAR(AF_OBJ_TILE_SHADOW) | OBJ_PALETTE(1) | OBJ_PRIORITY(1));
    (*slot)++;
}

static void write_persp_scene_oam(const af_persp_vehicle_t *veh) {
    clear_shadow_oam();
    uint16_t slot = 0;

    /* Slots 0..7: subtle falling rainy-noir mist streaks */
    if (veh->rain_enabled) {
        for (int i = 0; i < AF_RAIN_SPRITE_COUNT; ++i) {
            int32_t rx = (239 - (int32_t)((i * 37 + (int32_t)veh->tick * 3) % 248));
            int32_t ry = ((i * 29 + (int32_t)veh->tick * 9) % 168) - 12;
            s_shadow_oam[slot].attr0 = (u16)(ATTR0_COLOR_16 | ATTR0_TALL | OBJ_Y(ry & 0xFF));
            s_shadow_oam[slot].attr1 = (u16)(ATTR1_SIZE_8 | OBJ_X(rx & 0x1FF));
            s_shadow_oam[slot].attr2 = (u16)(OBJ_CHAR(AF_OBJ_TILE_RAIN) | OBJ_PALETTE(8) | OBJ_PRIORITY(1));
            slot++;
        }
    }

    static const struct {
        u16 tile_base;
        u16 shape;
        u16 size;
    } k_obj_bb_meta[AF_BILLBOARD_KIND_COUNT] = {
        { AF_OBJ_TILE_BLDG,       ATTR0_SQUARE, ATTR1_SIZE_64 }, /* BLDG 64x64 */
        { AF_OBJ_TILE_TREE,       ATTR0_TALL,   ATTR1_SIZE_64 }, /* TREE 32x64 */
        { AF_OBJ_TILE_LAMP,       ATTR0_TALL,   ATTR1_SIZE_32 }, /* LAMP 16x32 */
        { AF_OBJ_TILE_TOWER,      ATTR0_TALL,   ATTR1_SIZE_64 }, /* TOWER 32x64 */
        { AF_OBJ_TILE_PINE,       ATTR0_TALL,   ATTR1_SIZE_64 }, /* PINE 32x64 */
        { AF_OBJ_TILE_PALM,       ATTR0_TALL,   ATTR1_SIZE_64 }, /* PALM 32x64 */
        { AF_OBJ_TILE_BRICK,      ATTR0_SQUARE, ATTR1_SIZE_64 }, /* BRICK 64x64 */
        { AF_OBJ_TILE_HOUSE,      ATTR0_SQUARE, ATTR1_SIZE_64 }, /* HOUSE 64x64 */
        { AF_OBJ_TILE_CRANE,      ATTR0_TALL,   ATTR1_SIZE_64 }, /* CRANE 32x64 */
        { AF_OBJ_TILE_SMOKESTACK, ATTR0_TALL,   ATTR1_SIZE_64 }, /* SMOKESTACK 32x64 */
        { AF_OBJ_TILE_HANGAR,     ATTR0_SQUARE, ATTR1_SIZE_64 }, /* HANGAR 64x64 */
        { AF_OBJ_TILE_CONTAINER,  ATTR0_SQUARE, ATTR1_SIZE_32 }, /* CONTAINER 32x32 */
        { AF_OBJ_TILE_HOSPITAL,         ATTR0_SQUARE, ATTR1_SIZE_64 }, /* HOSPITAL 64x64 */
        { AF_OBJ_TILE_BEACON,           ATTR0_TALL,   ATTR1_SIZE_32 }, /* BEACON 16x32 */
        { AF_OBJ_TILE_HERO_CAFE,        ATTR0_SQUARE, ATTR1_SIZE_64 }, /* HERO CAFE 64x64 */
        { AF_OBJ_TILE_HERO_ORPHANAGE,   ATTR0_SQUARE, ATTR1_SIZE_64 }, /* HERO ORPHANAGE 64x64 */
        { AF_OBJ_TILE_HERO_ESTATE_GATE, ATTR0_SQUARE, ATTR1_SIZE_64 }, /* HERO ESTATE GATE 64x64 */
        { AF_OBJ_TILE_HERO_FOUNTAIN,    ATTR0_SQUARE, ATTR1_SIZE_32 }, /* HERO FOUNTAIN 32x32 */
        { AF_OBJ_TILE_KIOSK,            ATTR0_SQUARE, ATTR1_SIZE_32 }, /* KIOSK 32x32 */
        { AF_OBJ_TILE_BARRIER,          ATTR0_WIDE,   ATTR1_SIZE_32 }  /* BARRIER 32x16 */
    };

    af_persp_billboard_t bbs[AF_PERSP_MAX_BILLBOARDS];
    uint16_t nb = af_persp_collect_billboards(veh, bbs, AF_PERSP_MAX_BILLBOARDS);

    af_life_sprite_t life[AF_STREET_LIFE_TOTAL];
    uint16_t nl = af_street_life_collect_sprites(&s_street_life, veh, life, AF_STREET_LIFE_TOTAL);

    static const u16 k_car_tiles[3] = {
        AF_OBJ_TILE_TRAFFIC_TAXI, AF_OBJ_TILE_TRAFFIC_SEDAN, AF_OBJ_TILE_TRAFFIC_VAN
    };
    static const u16 k_ped_tiles[3] = {
        AF_OBJ_TILE_PED_COAT, AF_OBJ_TILE_PED_UMBRELLA, AF_OBJ_TILE_PED_JACKET
    };

    /* Merge static billboards + dynamic traffic/peds into one unified nearest-first depth list */
    typedef struct {
        int32_t  depth_z;
        int32_t  obj_x;
        int32_t  obj_y;
        uint16_t scale_pa_q8;
        u16      tile_base;
        u16      shape;
        u16      size;
        uint8_t  pal_bank;
        uint8_t  native_w;
        uint8_t  native_h;
        uint8_t  flip_x;
    } draw_item_t;

    draw_item_t draw_list[AF_PERSP_MAX_BILLBOARDS + AF_STREET_LIFE_TOTAL];
    uint16_t nd = 0u;
    for (uint16_t i = 0; i < nb; ++i) {
        const af_persp_billboard_t *bb = &bbs[i];
        bool has_right_depth_wall = (bb->kind == AF_BILLBOARD_BLDG ||
                                     bb->kind == AF_BILLBOARD_BRICK ||
                                     bb->kind == AF_BILLBOARD_HOUSE ||
                                     bb->kind == AF_BILLBOARD_HERO_ORPHANAGE ||
                                     bb->kind == AF_BILLBOARD_HERO_CAFE);
        draw_list[nd].depth_z     = bb->depth_z;
        draw_list[nd].obj_x       = bb->obj_x;
        draw_list[nd].obj_y       = bb->obj_y;
        draw_list[nd].scale_pa_q8 = bb->scale_pa_q8;
        draw_list[nd].tile_base   = k_obj_bb_meta[bb->kind].tile_base;
        draw_list[nd].shape       = k_obj_bb_meta[bb->kind].shape;
        draw_list[nd].size        = k_obj_bb_meta[bb->kind].size;
        draw_list[nd].pal_bank    = bb->pal_bank;
        draw_list[nd].native_w    = bb->native_w;
        draw_list[nd].native_h    = bb->native_h;
        /* True 1-point perspective: mirror depth wall inward for right-side buildings at 0 extra VRAM */
        draw_list[nd].flip_x      = (has_right_depth_wall && bb->screen_x >= (AF_SCREEN_W / 2)) ? 1u : 0u;
        nd++;
    }
    for (uint16_t i = 0; i < nl; ++i) {
        const af_life_sprite_t *lf = &life[i];
        draw_list[nd].depth_z     = lf->depth_z;
        draw_list[nd].obj_x       = lf->obj_x;
        draw_list[nd].obj_y       = lf->obj_y;
        draw_list[nd].scale_pa_q8 = lf->scale_pa_q8;
        draw_list[nd].tile_base   = lf->is_car ? k_car_tiles[lf->variant % 3u] : k_ped_tiles[lf->variant % 3u];
        draw_list[nd].shape       = lf->is_car ? ATTR0_WIDE : ATTR0_TALL;
        draw_list[nd].size        = ATTR1_SIZE_32; /* 32x16 wide car, 16x32 tall pedestrian */
        draw_list[nd].pal_bank    = lf->pal_bank;
        draw_list[nd].native_w    = lf->native_w;
        draw_list[nd].native_h    = lf->native_h;
        draw_list[nd].flip_x      = 0u;
        nd++;
    }
    /* Sort nearest-first (ascending depth_z) for GBA OAM priority */
    for (uint16_t i = 1; i < nd; ++i) {
        draw_item_t key = draw_list[i];
        int32_t j = (int32_t)i - 1;
        while (j >= 0 && draw_list[j].depth_z > key.depth_z) {
            draw_list[j + 1] = draw_list[j];
            j--;
        }
        draw_list[j + 1] = key;
    }

    bool car_emitted = false;
    uint16_t aff_idx = 0;
    OBJAFFINE *aff = (OBJAFFINE *)s_shadow_oam;

    for (uint16_t k = 0; k < nd && slot < AF_OAM_COUNT - 3; ++k) {
        const draw_item_t *it = &draw_list[k];

        if (!car_emitted && it->depth_z >= AF_PERSP_CAR_Z) {
            emit_player_car_and_shadow(veh, &slot);
            car_emitted = true;
        }

        int32_t box_w = (int32_t)it->native_w * 2;
        int32_t box_h = (int32_t)it->native_h * 2;
        if (it->obj_x + box_w <= 0 || it->obj_x >= AF_SCREEN_W ||
            it->obj_y + box_h <= 0 || it->obj_y >= AF_SCREEN_H || aff_idx >= 32) {
            continue;
        }

        aff[aff_idx].pa = it->flip_x ? (s16)(-(int32_t)it->scale_pa_q8) : (s16)it->scale_pa_q8;
        aff[aff_idx].pb = 0;
        aff[aff_idx].pc = 0;
        aff[aff_idx].pd = (s16)it->scale_pa_q8;

        s_shadow_oam[slot].attr0 = (u16)(ATTR0_COLOR_16 | it->shape | ATTR0_ROTSCALE_DOUBLE | OBJ_Y(it->obj_y & 0xFF));
        s_shadow_oam[slot].attr1 = (u16)(it->size | ATTR1_ROTDATA(aff_idx) | OBJ_X(it->obj_x & 0x1FF));
        s_shadow_oam[slot].attr2 = (u16)(OBJ_CHAR(it->tile_base) | OBJ_PALETTE(it->pal_bank) | OBJ_PRIORITY(1));
        slot++;
        aff_idx++;
    }

    if (!car_emitted) {
        emit_player_car_and_shadow(veh, &slot);
    }
    if (slot > s_peak_oam_count) {
        s_peak_oam_count = slot;
    }
}

static void load_city_world_graphics(void) {
    irqDisable(IRQ_VCOUNT | IRQ_HBLANK);
    af_city_prewarm_cache();
    VBlankIntrWait();

    for (int i = 0; i < 256; ++i) {
        BG_PALETTE[i]     = 0;
        SPRITE_PALETTE[i] = 0;
    }

    init_city_palettes();
    dmaCopy(veh_noir_sedan_center_64x32Pal, &SPRITE_PALETTE[0 * 16], 32);
    dmaCopy(prop_car_shadow_32x16Pal,       &SPRITE_PALETTE[1 * 16], 32);
    dmaCopy(prop_billboard_bldg_64x64Pal,   &SPRITE_PALETTE[2 * 16], 32);
    dmaCopy(prop_billboard_tree_32x64Pal,   &SPRITE_PALETTE[3 * 16], 32);
    dmaCopy(prop_noir_lamp_16x32Pal,        &SPRITE_PALETTE[4 * 16], 32);
    dmaCopy(prop_billboard_brick_64x64Pal,  &SPRITE_PALETTE[5 * 16], 32);
    dmaCopy(prop_billboard_crane_32x64Pal,  &SPRITE_PALETTE[6 * 16], 32);
    dmaCopy(prop_billboard_hospital_64x64Pal,&SPRITE_PALETTE[7 * 16], 32);
    SPRITE_PALETTE[8 * 16 + 1] = RGB8(136, 162, 192);
    SPRITE_PALETTE[8 * 16 + 2] = RGB8(192, 214, 236);

    /* BG charblocks: CBB 0 = sky/skyline (4bpp double-buffered), CBB 1 = 9-district ground (8bpp), CBB 2 = HUD */
    const af_sky_asset_t *init_sky = &s_district_skies[s_sky_trans.active_dist];
    u32 *cbb0 = (u32 *)CHAR_BASE_BLOCK(0);
    dmaCopy(tileset_sky_noir_tilesTiles, &cbb0[0], tileset_sky_noir_tilesTilesLen);
    dmaCopy(init_sky->tiles, &cbb0[AF_SKY_SLOT0_TILE_BASE * 8u], init_sky->tile_count * 32u);
    upload_road_kit_8bpp();
    init_hud_font_cbb2();
    init_debug_map_vram();

    /* BG1 sky map into SBB 24: rows 0..3 overcast storm, rows 4..8 district skyline strip */
    u16 *sbb24 = (u16 *)SCREEN_BASE_BLOCK(24);
    for (int i = 0; i < 1024; ++i) {
        sbb24[i] = 0;
    }
    for (int i = 0; i < 128; ++i) {
        sbb24[i] = tileset_sky_noir_tilesMap[i];
    }
    write_skyline_sbb24_strip(AF_SKY_SLOT0_TILE_BASE, init_sky->map);

    /* Clear BG2 SBB 28..29 & setup BG0 HUD SBB 26 */
    u16 *sbb28 = (u16 *)SCREEN_BASE_BLOCK(28);
    for (int i = 0; i < 2048; ++i) {
        sbb28[i] = 0;
    }
    init_hud_gauge_map_slots();

    /* OBJ sprite tiles (64x64 hero blocks + 32x64 props + 64x32 coupe = ~20.6 KB / 32 KB VRAM) */
    dmaCopy(veh_noir_sedan_center_64x32Tiles,  &SPRITE_GFX[AF_OBJ_TILE_CAR_C * 16u],      veh_noir_sedan_center_64x32TilesLen);
    dmaCopy(veh_noir_sedan_left_64x32Tiles,    &SPRITE_GFX[AF_OBJ_TILE_CAR_L * 16u],      veh_noir_sedan_left_64x32TilesLen);
    dmaCopy(veh_noir_sedan_right_64x32Tiles,   &SPRITE_GFX[AF_OBJ_TILE_CAR_R * 16u],      veh_noir_sedan_right_64x32TilesLen);
    dmaCopy(prop_car_shadow_32x16Tiles,        &SPRITE_GFX[AF_OBJ_TILE_SHADOW * 16u],     prop_car_shadow_32x16TilesLen);
    dmaCopy(prop_billboard_bldg_64x64Tiles,    &SPRITE_GFX[AF_OBJ_TILE_BLDG * 16u],       prop_billboard_bldg_64x64TilesLen);
    dmaCopy(prop_billboard_brick_64x64Tiles,   &SPRITE_GFX[AF_OBJ_TILE_BRICK * 16u],      prop_billboard_brick_64x64TilesLen);
    dmaCopy(prop_billboard_house_64x64Tiles,   &SPRITE_GFX[AF_OBJ_TILE_HOUSE * 16u],      prop_billboard_house_64x64TilesLen);
    dmaCopy(prop_billboard_hospital_64x64Tiles,&SPRITE_GFX[AF_OBJ_TILE_HOSPITAL * 16u],   prop_billboard_hospital_64x64TilesLen);
    dmaCopy(prop_billboard_hangar_64x64Tiles,  &SPRITE_GFX[AF_OBJ_TILE_HANGAR * 16u],     prop_billboard_hangar_64x64TilesLen);
    dmaCopy(prop_billboard_tree_32x64Tiles,    &SPRITE_GFX[AF_OBJ_TILE_TREE * 16u],       prop_billboard_tree_32x64TilesLen);
    dmaCopy(prop_billboard_tower_32x64Tiles,   &SPRITE_GFX[AF_OBJ_TILE_TOWER * 16u],      prop_billboard_tower_32x64TilesLen);
    dmaCopy(prop_billboard_pine_32x64Tiles,    &SPRITE_GFX[AF_OBJ_TILE_PINE * 16u],       prop_billboard_pine_32x64TilesLen);
    dmaCopy(prop_billboard_palm_32x64Tiles,    &SPRITE_GFX[AF_OBJ_TILE_PALM * 16u],       prop_billboard_palm_32x64TilesLen);
    dmaCopy(prop_billboard_crane_32x64Tiles,   &SPRITE_GFX[AF_OBJ_TILE_CRANE * 16u],      prop_billboard_crane_32x64TilesLen);
    dmaCopy(prop_billboard_smokestack_32x64Tiles,&SPRITE_GFX[AF_OBJ_TILE_SMOKESTACK * 16u],prop_billboard_smokestack_32x64TilesLen);
    dmaCopy(prop_billboard_container_32x32Tiles,&SPRITE_GFX[AF_OBJ_TILE_CONTAINER * 16u], prop_billboard_container_32x32TilesLen);
    dmaCopy(prop_noir_lamp_16x32Tiles,         &SPRITE_GFX[AF_OBJ_TILE_LAMP * 16u],       prop_noir_lamp_16x32TilesLen);
    dmaCopy(prop_beacon_pole_16x32Tiles,       &SPRITE_GFX[AF_OBJ_TILE_BEACON * 16u],     prop_beacon_pole_16x32TilesLen);
    dmaCopy(prop_hero_cafe_64x64Tiles,         &SPRITE_GFX[AF_OBJ_TILE_HERO_CAFE * 16u],        prop_hero_cafe_64x64TilesLen);
    dmaCopy(prop_hero_orphanage_64x64Tiles,    &SPRITE_GFX[AF_OBJ_TILE_HERO_ORPHANAGE * 16u],   prop_hero_orphanage_64x64TilesLen);
    dmaCopy(prop_hero_estate_gate_64x64Tiles,  &SPRITE_GFX[AF_OBJ_TILE_HERO_ESTATE_GATE * 16u], prop_hero_estate_gate_64x64TilesLen);
    dmaCopy(prop_hero_fountain_32x32Tiles,     &SPRITE_GFX[AF_OBJ_TILE_HERO_FOUNTAIN * 16u],    prop_hero_fountain_32x32TilesLen);
    dmaCopy(prop_billboard_kiosk_32x32Tiles,   &SPRITE_GFX[AF_OBJ_TILE_KIOSK * 16u],            prop_billboard_kiosk_32x32TilesLen);
    dmaCopy(prop_clutter_barrier_32x16Tiles,   &SPRITE_GFX[AF_OBJ_TILE_BARRIER * 16u],          prop_clutter_barrier_32x16TilesLen);
    dmaCopy(veh_traffic_taxi_32x16Tiles,       &SPRITE_GFX[AF_OBJ_TILE_TRAFFIC_TAXI * 16u],     veh_traffic_taxi_32x16TilesLen);
    dmaCopy(veh_traffic_sedan_32x16Tiles,      &SPRITE_GFX[AF_OBJ_TILE_TRAFFIC_SEDAN * 16u],    veh_traffic_sedan_32x16TilesLen);
    dmaCopy(veh_traffic_van_32x16Tiles,        &SPRITE_GFX[AF_OBJ_TILE_TRAFFIC_VAN * 16u],      veh_traffic_van_32x16TilesLen);
    dmaCopy(char_ped_coat_16x32Tiles,          &SPRITE_GFX[AF_OBJ_TILE_PED_COAT * 16u],         char_ped_coat_16x32TilesLen);
    dmaCopy(char_ped_umbrella_16x32Tiles,      &SPRITE_GFX[AF_OBJ_TILE_PED_UMBRELLA * 16u],     char_ped_umbrella_16x32TilesLen);
    dmaCopy(char_ped_jacket_16x32Tiles,        &SPRITE_GFX[AF_OBJ_TILE_PED_JACKET * 16u],       char_ped_jacket_16x32TilesLen);
    init_noir_rain_obj_tiles();

    flush_affine_writes_to_vram();
    flush_city_hud_to_vram();
    dmaCopy(s_persp_next_lines, s_persp_scanlines, sizeof(s_persp_scanlines));
    dmaCopy(s_shadow_oam, OAM, sizeof(s_shadow_oam));

    REG_BG0CNT = BG_TILE_BASE(2) | BG_MAP_BASE(26) | BG_16_COLOR | BG_SIZE_0 | BG_PRIORITY(0);
    REG_BG1CNT = BG_TILE_BASE(0) | BG_MAP_BASE(24) | BG_16_COLOR | BG_SIZE_0 | BG_PRIORITY(3);
    REG_BG2CNT = BG_TILE_BASE(1) | BG_MAP_BASE(28) | BG_256_COLOR | ROTBG_SIZE_64 | BG_WRAP | BG_PRIORITY(2);

    REG_BG0HOFS = 0; REG_BG0VOFS = 0;
    REG_BG1HOFS = s_sky_scroll_x; REG_BG1VOFS = 0;

    REG_BG2PA = (u16)s_persp_scanlines[0].pa;
    REG_BG2PB = 0;
    REG_BG2PC = (u16)s_persp_scanlines[0].pc;
    REG_BG2PD = 0;
    REG_BG2X  = (u32)s_persp_scanlines[0].bg2x;
    REG_BG2Y  = (u32)s_persp_scanlines[0].bg2y;

    REG_WIN0H    = (0u << 8) | AF_SCREEN_W;
    REG_WIN0V    = (AF_PERSP_HORIZON_Y << 8) | AF_SCREEN_H;
    REG_WININ    = 0x0037; /* BG0 | BG1 | BG2 | OBJ | COLOR_EFFECT inside ground y=68..159 */
    REG_WINOUT   = 0x0013; /* BG0 | BG1 | OBJ in painted sky y=0..67 */
    REG_BLDCNT   = 0x0244u; /* Target1 BG2 | Alpha Blend | Target2 BG1 (horizon mist fade) */
    REG_BLDALPHA = s_persp_scanlines[0].bldalpha;

    REG_DISPCNT = MODE_1 | BG0_ENABLE | BG1_ENABLE | BG2_ENABLE | OBJ_ENABLE | OBJ_1D_MAP | WIN0_ENABLE;

    irqSet(IRQ_VCOUNT, persp_vcount_isr);
    irqSet(IRQ_HBLANK, persp_hblank_isr);
    REG_DISPSTAT = (u16)((REG_DISPSTAT & 0x00FFu) | (u16)VCOUNT(AF_PERSP_HORIZON_Y - 2u));
    irqEnable(IRQ_VCOUNT | IRQ_HBLANK);
    if (REG_VCOUNT < (AF_PERSP_HORIZON_Y - 2u) || REG_VCOUNT >= (AF_SCREEN_H - 1u)) {
        REG_IE &= (u16)~IRQ_HBLANK;
    }
}
#endif /* AF_USE_LEGACY_MODE1_CITY */

static void write_mode4_hybrid_oam(const af_persp_vehicle_t *veh) {
    clear_shadow_oam();
    if (s_debug_map_active) {
        return;
    }
    uint16_t slot = 0;

    /* Slots 0..7: subtle falling rainy-noir streaks (OBJ VRAM @ 0x06014000, char >= 512) */
    if (veh->rain_enabled) {
        for (int i = 0; i < AF_RAIN_SPRITE_COUNT; ++i) {
            int32_t rx = (239 - (int32_t)((i * 37 + (int32_t)veh->tick * 3) % 248));
            int32_t ry = ((i * 29 + (int32_t)veh->tick * 9) % 168) - 12;
            s_shadow_oam[slot].attr0 = (u16)(ATTR0_COLOR_16 | ATTR0_TALL | OBJ_Y(ry & 0xFF));
            s_shadow_oam[slot].attr1 = (u16)(ATTR1_SIZE_8 | OBJ_X(rx & 0x1FF));
            s_shadow_oam[slot].attr2 = (u16)(OBJ_CHAR(AF_M4_OBJ_RAIN) | OBJ_PALETTE(8) | OBJ_PRIORITY(0));
            slot++;
        }
    }

    uint16_t car_tile = AF_M4_OBJ_CAR_C;
    if (veh->steer < 0) car_tile = AF_M4_OBJ_CAR_L;
    else if (veh->steer > 0) car_tile = AF_M4_OBJ_CAR_R;

    int32_t bounce = 0;
    if (veh->speed_q8 != 0) {
        bounce = (int32_t)((veh->tick >> (veh->offroad ? 1 : 2)) & 1u);
        if (veh->offroad && ((veh->tick & 3u) == 0u)) bounce = 2;
    }
    int32_t car_x = 88 + (int32_t)veh->lean_px;

    /* 64x32 3D normal-shaded modern grand tourer centered in Mode 4 viewport */
    s_shadow_oam[slot].attr0 = (u16)(ATTR0_COLOR_16 | ATTR0_WIDE | OBJ_Y((110 + bounce) & 0xFF));
    s_shadow_oam[slot].attr1 = (u16)(ATTR1_SIZE_64 | OBJ_X(car_x & 0x1FF));
    s_shadow_oam[slot].attr2 = (u16)(OBJ_CHAR(car_tile) | OBJ_PALETTE(0) | OBJ_PRIORITY(0));
    slot++;

    /* Dynamic wet-asphalt tire spray puffs at high speed / hard steering! */
    int32_t spd_mag = (veh->speed_q8 >= 0) ? veh->speed_q8 : -veh->speed_q8;
    if (spd_mag > 360) {
        int32_t jitter = (int32_t)((veh->tick * 3u) & 3u);
        s_shadow_oam[slot].attr0 = (u16)(ATTR0_COLOR_16 | ATTR0_SQUARE | OBJ_Y((133 - (jitter & 1)) & 0xFF));
        s_shadow_oam[slot].attr1 = (u16)(ATTR1_SIZE_8 | OBJ_X((car_x + 4 + jitter) & 0x1FF));
        s_shadow_oam[slot].attr2 = (u16)(OBJ_CHAR(AF_M4_OBJ_SPRAY) | OBJ_PALETTE(8) | OBJ_PRIORITY(0));
        slot++;

        s_shadow_oam[slot].attr0 = (u16)(ATTR0_COLOR_16 | ATTR0_SQUARE | OBJ_Y((133 - ((jitter + 1) & 1)) & 0xFF));
        s_shadow_oam[slot].attr1 = (u16)(ATTR1_SIZE_8 | ATTR1_FLIP_X | OBJ_X((car_x + 52 - jitter) & 0x1FF));
        s_shadow_oam[slot].attr2 = (u16)(OBJ_CHAR(AF_M4_OBJ_SPRAY) | OBJ_PALETTE(8) | OBJ_PRIORITY(0));
        slot++;
    }

    /* Wide 64x16 checkerboard contact shadow grounding rear tires */
    s_shadow_oam[slot].attr0 = (u16)(ATTR0_COLOR_16 | ATTR0_WIDE | OBJ_Y(128 & 0xFF));
    s_shadow_oam[slot].attr1 = (u16)(ATTR1_SIZE_32 | OBJ_X(car_x & 0x1FF));
    s_shadow_oam[slot].attr2 = (u16)(OBJ_CHAR(AF_M4_OBJ_SHADOW) | OBJ_PALETTE(1) | OBJ_PRIORITY(1));
    slot++;

    s_shadow_oam[slot].attr0 = (u16)(ATTR0_COLOR_16 | ATTR0_WIDE | OBJ_Y(128 & 0xFF));
    s_shadow_oam[slot].attr1 = (u16)(ATTR1_SIZE_32 | ATTR1_FLIP_X | OBJ_X((car_x + 32) & 0x1FF));
    s_shadow_oam[slot].attr2 = (u16)(OBJ_CHAR(AF_M4_OBJ_SHADOW) | OBJ_PALETTE(1) | OBJ_PRIORITY(1));
    slot++;

    if (slot > s_peak_oam_count) {
        s_peak_oam_count = slot;
    }
}

static void load_city_world_mode4(void) {
    irqDisable(IRQ_VCOUNT | IRQ_HBLANK);
    REG_BLDCNT   = 0;
    REG_BLDALPHA = 0;
    REG_WININ    = 0;
    REG_WINOUT   = 0;
    REG_BG2PA    = 256;
    REG_BG2PB    = 0;
    REG_BG2PC    = 0;
    REG_BG2PD    = 256;
    REG_BG2X     = 0;
    REG_BG2Y     = 0;

    af_city_prewarm_cache();
    VBlankIntrWait();

    af_district_t start_dist = af_city_district_at_px(
        AF_FIXED_TO_INT(s_city_veh.x), AF_FIXED_TO_INT(s_city_veh.y));
    af_poly3d_fill_palette_rgb555(s_p3d_pal, start_dist);
    dmaCopy(s_p3d_pal, BG_PALETTE, sizeof(s_p3d_pal));
    s_p3d_last_dist = start_dist;
    s_p3d_pal_dirty = false;

    for (int i = 0; i < 256; ++i) {
        SPRITE_PALETTE[i] = 0;
    }
    dmaCopy(veh_noir_sedan_center_64x32Pal, &SPRITE_PALETTE[0 * 16], 32);
    dmaCopy(prop_car_shadow_32x16Pal,       &SPRITE_PALETTE[1 * 16], 32);
    SPRITE_PALETTE[8 * 16 + 1] = RGB8(136, 162, 192);
    SPRITE_PALETTE[8 * 16 + 2] = RGB8(192, 214, 236);

    /* Mode 4 OBJ tiles MUST live at 0x06014000 (&SPRITE_GFX[512 * 16]) */
    dmaCopy(veh_noir_sedan_center_64x32Tiles, &SPRITE_GFX[AF_M4_OBJ_CAR_C * 16u],  veh_noir_sedan_center_64x32TilesLen);
    dmaCopy(veh_noir_sedan_left_64x32Tiles,   &SPRITE_GFX[AF_M4_OBJ_CAR_L * 16u],  veh_noir_sedan_left_64x32TilesLen);
    dmaCopy(veh_noir_sedan_right_64x32Tiles,  &SPRITE_GFX[AF_M4_OBJ_CAR_R * 16u],  veh_noir_sedan_right_64x32TilesLen);
    dmaCopy(prop_car_shadow_32x16Tiles,       &SPRITE_GFX[AF_M4_OBJ_SHADOW * 16u], prop_car_shadow_32x16TilesLen);

    static const char *m4_rain_top[8] = {
        "00000020", "00000210", "00002100", "00021000",
        "00010000", "00000000", "00000000", "00000010"
    };
    static const char *m4_rain_bot[8] = {
        "00000210", "00002100", "00010000", "00000000",
        "00000000", "00000200", "00001000", "00000000"
    };
    u32 *rain_dst = (u32 *)&SPRITE_GFX[AF_M4_OBJ_RAIN * 16u];
    pack_4bpp_tile(&rain_dst[0], m4_rain_top);
    pack_4bpp_tile(&rain_dst[8], m4_rain_bot);

    static const char *m4_spray[8] = {
        "00000000", "00010000", "00210100", "01221200",
        "10122101", "00011000", "00000000", "00000000"
    };
    pack_4bpp_tile((u32 *)&SPRITE_GFX[AF_M4_OBJ_SPRAY * 16u], m4_spray);

    /* Render initial Mode 4 frame into Page 1 (0x0600A000), display it, draw next into Page 0 */
    s_p3d_fb.fb_u16 = (u16 *)AF_M4_PAGE1_ADDR;
    af_poly3d_render_frame(&s_p3d_fb, &s_city_veh, &s_street_life, s_visited_districts_mask, false);
    write_mode4_hybrid_oam(&s_city_veh);
    dmaCopy(s_shadow_oam, OAM, sizeof(s_shadow_oam));

    REG_DISPCNT = MODE_4 | BG2_ENABLE | OBJ_ENABLE | OBJ_1D_MAP | BACKBUFFER;
    s_p3d_page  = 0u;
}

static void enter_title_scene(const af_story_state_t *story) {
    irqDisable(IRQ_VCOUNT | IRQ_HBLANK);
    REG_BLDCNT   = 0;
    REG_BLDALPHA = 0;
    VBlankIntrWait();
    clear_shadow_oam();
    dmaCopy(s_shadow_oam, OAM, sizeof(s_shadow_oam));
    REG_WININ   = 0;
    REG_WINOUT  = 0;
    REG_BG0HOFS = 0; REG_BG0VOFS = 0;
    REG_BG1HOFS = 0; REG_BG1VOFS = 0;
    REG_BG2HOFS = 0; REG_BG2VOFS = 0;
    REG_BG3HOFS = 0; REG_BG3VOFS = 0;

    consoleDemoInit();
    iprintf("\x1b[2;1HASHFALL V2.2 NOIR CITY");
    iprintf("\x1b[4;1HMode 4 Hybrid 3D | Q24.8");
    iprintf("\x1b[6;1HChapter: %d / %d", story->current_chapter, AF_MAX_CHAPTERS);
    iprintf("\x1b[9;1HA/START: Hybrid 3D City");
    iprintf("\x1b[11;1HL: Ch.1 The Last Cup (Cafe)");
    iprintf("\x1b[13;1HR: Pseudo-3D Layered Street");
    iprintf("\x1b[15;1HB: Stage 4 Test Room");
    iprintf("\x1b[17;1HSEL:Map | SEL+ST:Title");
}

static void ch1_write_str(u16 *sbb, int row, int col, const char *s, u16 pal) {
    if (!s) return;
    for (int i = 0; s[i] != '\0' && (col + i) < 30; ++i) {
        unsigned char c = (unsigned char)s[i];
        if (c >= 'a' && c <= 'z') c = (unsigned char)(c - ('a' - 'A'));
        if (c < 32 || c > 95) c = ' ';
        sbb[row * 32 + col + i] = (u16)((AF_HUD_FONT_BASE + (u16)(c - 32)) | pal);
    }
}

static void ch1_flush_ui_sbb26(const af_ch1_state_t *ch, const af_story_state_t *story, const af_player_t *arjun) {
    u16 *sbb = (u16 *)SCREEN_BASE_BLOCK(26);
    u16 pal = (u16)CHAR_PALETTE(1);
    u16 box_tile = (u16)(AF_HUD_SOLID_BG_TILE | pal);
    for (int i = 0; i < 1024; ++i) {
        sbb[i] = 0;
    }

    /* Compact top status strip */
    char hdr[32];
    hdr[0] = 'C'; hdr[1] = 'L'; hdr[2] = 'U'; hdr[3] = 'E'; hdr[4] = 'S'; hdr[5] = ':';
    hdr[6] = (char)('0' + af_ch1_clues_found_count(story));
    hdr[7] = '/'; hdr[8] = '6'; hdr[9] = ' '; hdr[10] = ' ';
    hdr[11] = 'R'; hdr[12] = ':'; hdr[13] = 'N'; hdr[14] = 'B'; hdr[15] = ' ';
    hdr[16] = 'B'; hdr[17] = ':'; hdr[18] = 'A'; hdr[19] = 'C'; hdr[20] = 'C';
    hdr[21] = '\0';
    ch1_write_str(sbb, 0, 1, hdr, pal);

    if (ch->mode == AF_CH1_MODE_EXPLORE) {
        int32_t cx = AF_FIXED_TO_INT(arjun->x) + arjun->w / 2;
        int32_t cy = AF_FIXED_TO_INT(arjun->y) + arjun->h / 2;
        int32_t hs = af_ch1_nearest_hotspot(cx, cy, 0);
        if (hs >= 0) {
            const af_ch1_hotspot_t *h = &af_ch1_hotspots()[hs];
            for (int c = 1; c < 29; ++c) sbb[18 * 32 + c] = box_tile;
            ch1_write_str(sbb, 18, 2, "A:", pal);
            ch1_write_str(sbb, 18, 4, h->label, pal);
        }
        return;
    }

    if (ch->mode == AF_CH1_MODE_NOTEBOOK) {
        for (int r = 2; r < 17; ++r) {
            for (int c = 1; c < 29; ++c) {
                sbb[r * 32 + c] = box_tile;
            }
        }
        ch1_write_str(sbb, 3, 3, "EVIDENCE NOTEBOOK (CH.1)", pal);
        const af_ch1_clue_entry_t *clues = af_ch1_clues();
        for (int i = 0; i < AF_CH1_CLUE_COUNT; ++i) {
            bool found = (story->clues_discovered_mask & (1u << i)) != 0u;
            int row = 5 + i * 2;
            ch1_write_str(sbb, row, 2, (i == (int)ch->notebook_cursor) ? ">" : " ", pal);
            ch1_write_str(sbb, row, 3, clues[i].id_str, pal);
            ch1_write_str(sbb, row, 12, found ? clues[i].short_txt : "NOT FOUND YET", pal);
        }
        return;
    }

    if (ch->mode == AF_CH1_MODE_ACCUSE) {
        for (int r = 10; r < 19; ++r) {
            for (int c = 1; c < 29; ++c) {
                sbb[r * 32 + c] = box_tile;
            }
        }
        ch1_write_str(sbb, 11, 2, "ACCUSE CULPRIT (WRONG:", pal);
        char wn[2] = { (char)('0' + story->wrong_deductions_ch), '\0' };
        ch1_write_str(sbb, 11, 24, wn, pal);
        ch1_write_str(sbb, 11, 25, "/2)", pal);
        for (int i = 0; i < AF_CH1_SUSPECT_COUNT; ++i) {
            ch1_write_str(sbb, 13 + i, 3, (i == (int)ch->suspect_cursor) ? ">" : " ", pal);
            ch1_write_str(sbb, 13 + i, 5, af_ch1_suspect_name((uint8_t)i), pal);
        }
        ch1_write_str(sbb, 18, 2, "U/D:PICK A:ACCUSE B:BACK", pal);
        return;
    }

    /* INTRO / DIALOGUE / SOLVED bottom box */
    for (int r = 14; r < 19; ++r) {
        for (int c = 1; c < 29; ++c) {
            sbb[r * 32 + c] = box_tile;
        }
    }
    ch1_write_str(sbb, 15, 2, ch->banner_speaker, pal);
    ch1_write_str(sbb, 16, 2, ch->banner_line1, pal);
    ch1_write_str(sbb, 17, 2, ch->banner_line2, pal);
}

static void write_ch1_cafe_oam(const af_ch1_state_t *ch, const af_player_t *arjun, uint32_t tick) {
    clear_shadow_oam();
    uint16_t slot = 0;
    int32_t ax = AF_FIXED_TO_INT(arjun->x) - 2;
    int32_t ay = AF_FIXED_TO_INT(arjun->y) - 18;
    u16 hflip = (arjun->facing == AF_DIR_LEFT) ? ATTR1_FLIP_X : 0;

    /* Arjun */
    s_shadow_oam[slot].attr0 = (u16)(ATTR0_COLOR_16 | ATTR0_TALL | OBJ_Y(ay & 0xFF));
    s_shadow_oam[slot].attr1 = (u16)(ATTR1_SIZE_32 | hflip | OBJ_X(ax & 0x1FF));
    s_shadow_oam[slot].attr2 = (u16)(OBJ_CHAR(0) | OBJ_PALETTE(0) | OBJ_PRIORITY(1));
    slot++;

    /* Witnesses & allies (reuse existing loaded sprites cleanly) */
    static const struct { int16_t x, y; u16 tile; u16 pal; } k_cast[] = {
        {  76,  62, 16, 1 }, /* Rani */
        {  38,  98, 24, 2 }, /* Kiran */
        { 188,  94, 32, 3 }, /* Girl (25) */
        { 112,  22, 40, 4 }, /* Boy 1 / Counter */
        { 186,  34, 40, 4 }, /* Boy 2 / Staff */
    };
    for (int i = 0; i < 5; ++i) {
        s_shadow_oam[slot].attr0 = (u16)(ATTR0_COLOR_16 | ATTR0_TALL | OBJ_Y(k_cast[i].y & 0xFF));
        s_shadow_oam[slot].attr1 = (u16)(ATTR1_SIZE_32 | OBJ_X(k_cast[i].x & 0x1FF));
        s_shadow_oam[slot].attr2 = (u16)(OBJ_CHAR(k_cast[i].tile) | OBJ_PALETTE(k_cast[i].pal) | OBJ_PRIORITY(1));
        slot++;
    }

    /* Pulsing uninspected hotspot markers (8x8 cursor tile @ 48) — explore mode only */
    if (ch->mode == AF_CH1_MODE_EXPLORE && ((tick >> 4) & 1u) == 0u) {
        const af_ch1_hotspot_t *hs = af_ch1_hotspots();
        for (int i = 0; i < AF_CH1_HOTSPOT_COUNT; ++i) {
            if (ch->hotspots_mask & (1u << i)) continue;
            s_shadow_oam[slot].attr0 = (u16)(ATTR0_COLOR_16 | ATTR0_SQUARE | OBJ_Y((hs[i].py - 4) & 0xFF));
            s_shadow_oam[slot].attr1 = (u16)(ATTR1_SIZE_8 | OBJ_X((hs[i].px - 4) & 0x1FF));
            s_shadow_oam[slot].attr2 = (u16)(OBJ_CHAR(48) | OBJ_PALETTE(5) | OBJ_PRIORITY(0));
            slot++;
        }
    }
}

static void load_ch1_cafe_graphics(void) {
    irqDisable(IRQ_VCOUNT | IRQ_HBLANK);
    REG_BLDCNT = 0;
    REG_BLDALPHA = 0;
    REG_WININ = 0;
    REG_WINOUT = 0;
    VBlankIntrWait();

    for (int i = 0; i < 256; ++i) {
        BG_PALETTE[i] = 0;
        SPRITE_PALETTE[i] = 0;
    }

    /* Warm rainy-noir Downtown Cafe palette (Bank 0) */
    BG_PALETTE[0] = RGB8(24, 22, 26);
    BG_PALETTE[1] = RGB8(58, 46, 38);   /* dark cafe wood plank */
    BG_PALETTE[2] = RGB8(74, 58, 48);   /* mid cafe wood plank */
    BG_PALETTE[3] = RGB8(34, 42, 54);   /* rain-blue wall/window */
    BG_PALETTE[4] = RGB8(56, 72, 92);   /* wall trim / window glow */
    BG_PALETTE[5] = RGB8(116, 78, 44);  /* oak counter / table top */
    BG_PALETTE[6] = RGB8(152, 108, 62); /* counter highlight */
    BG_PALETTE[7] = RGB8(82, 42, 44);   /* muted noir rug dark */
    BG_PALETTE[8] = RGB8(112, 56, 54);  /* muted noir rug light */

    /* UI Dialogue / Notebook palette (Bank 1) */
    BG_PALETTE[16 + 0] = 0;
    BG_PALETTE[16 + 1] = RGB8(14, 18, 28);
    BG_PALETTE[16 + 2] = RGB8(236, 240, 248);

    /* OBJ palettes */
    dmaCopy(char_arjun_16x32Pal,      &SPRITE_PALETTE[0 * 16], 32);
    dmaCopy(char_npc_16x32Pal,        &SPRITE_PALETTE[1 * 16], 32);
    dmaCopy(char_ped_coat_16x32Pal,   &SPRITE_PALETTE[2 * 16], 32);
    dmaCopy(char_ped_umbrella_16x32Pal,&SPRITE_PALETTE[3 * 16], 32);
    dmaCopy(char_ped_jacket_16x32Pal, &SPRITE_PALETTE[4 * 16], 32);
    SPRITE_PALETTE[5 * 16 + 1] = RGB8(248, 206, 62);
    SPRITE_PALETTE[5 * 16 + 2] = RGB8(255, 242, 180);

    static const char *cafe_floor[8] = {
        "11111111","22221222","22221222","22221222",
        "11111111","22212222","22212222","22212222"
    };
    static const char *cafe_wall[8] = {
        "33333333","34444443","34333343","34333343",
        "34444443","33333333","33333333","44444444"
    };
    static const char *cafe_counter[8] = {
        "66666666","55555555","56555655","55555555",
        "11111111","15151515","11111111","11111111"
    };
    static const char *cafe_rug[8] = {
        "78787878","87878787","78787878","87878787",
        "78787878","87878787","78787878","87878787"
    };
    static const char *dot_8x8[8] = {
        "00022000","00211200","02122120","21222212",
        "21222212","02122120","00211200","00022000"
    };

    u32 *cbb0 = (u32 *)CHAR_BASE_BLOCK(0);
    pack_4bpp_tile(&cbb0[0 * 8], cafe_floor);
    pack_4bpp_tile(&cbb0[1 * 8], cafe_wall);
    pack_4bpp_tile(&cbb0[2 * 8], cafe_counter);
    pack_4bpp_tile(&cbb0[3 * 8], cafe_rug);

    init_hud_font_cbb2();
    u32 *cbb2 = (u32 *)CHAR_BASE_BLOCK(2);
    /* Make font glyph background opaque dark navy (index 1) so dialogue/notebook boxes never bleed through */
    for (u32 t = 0; t < 64u; ++t) {
        u32 *dst = &cbb2[(AF_HUD_FONT_BASE + t) * 8u];
        for (int r = 0; r < 8; ++r) {
            u32 w = dst[r];
            u32 out = 0;
            for (int x = 0; x < 8; ++x) {
                u32 nib = (w >> (x * 4)) & 0xFu;
                out |= ((nib == 0u ? 1u : nib) << (x * 4));
            }
            dst[r] = out;
        }
    }
    for (int r = 0; r < 8; ++r) {
        cbb2[AF_HUD_SOLID_BG_TILE * 8u + (u32)r] = 0x11111111u;
    }

    const uint8_t *cmap = af_ch1_cafe_tiles();
    u16 *sbb24 = (u16 *)SCREEN_BASE_BLOCK(24);
    for (int i = 0; i < 1024; ++i) sbb24[i] = 1;
    for (int ty = 0; ty < AF_CH1_MAP_H; ++ty) {
        for (int tx = 0; tx < AF_CH1_MAP_W; ++tx) {
            sbb24[ty * 32 + tx] = cmap[ty * AF_CH1_MAP_W + tx];
        }
    }

    dmaCopy(char_arjun_16x32Tiles,       &SPRITE_GFX[0 * 16],  char_arjun_16x32TilesLen);
    dmaCopy(char_npc_16x32Tiles,         &SPRITE_GFX[16 * 16], char_npc_16x32TilesLen);
    dmaCopy(char_ped_coat_16x32Tiles,    &SPRITE_GFX[24 * 16], char_ped_coat_16x32TilesLen);
    dmaCopy(char_ped_umbrella_16x32Tiles,&SPRITE_GFX[32 * 16], char_ped_umbrella_16x32TilesLen);
    dmaCopy(char_ped_jacket_16x32Tiles,  &SPRITE_GFX[40 * 16], char_ped_jacket_16x32TilesLen);
    pack_4bpp_tile((u32 *)&SPRITE_GFX[48 * 16], dot_8x8);

    REG_BG0CNT = BG_TILE_BASE(0) | BG_MAP_BASE(24) | BG_16_COLOR | BG_SIZE_0 | BG_PRIORITY(2);
    REG_BG1CNT = BG_TILE_BASE(2) | BG_MAP_BASE(26) | BG_16_COLOR | BG_SIZE_0 | BG_PRIORITY(0);
    REG_BG0HOFS = 0; REG_BG0VOFS = 0;
    REG_BG1HOFS = 0; REG_BG1VOFS = 0;
    REG_DISPCNT = MODE_0 | BG0_ENABLE | BG1_ENABLE | OBJ_ENABLE | OBJ_1D_MAP;
}

static bool is_sprite_on_screen(int32_t sx, int32_t sy) {
    return (sx > -32) && (sx < AF_SCREEN_W) && (sy > -32) && (sy < AF_SCREEN_H);
}

int main(void) {
    af_story_state_t story;
    af_scene_mgr_t   scenes;
    af_tilemap_t     active_map;
    af_player_t      arjun;
    af_camera_t      cam;

    af_platform_init();
    af_story_init(&story);
    af_scene_init(&scenes, AF_SCENE_TITLE);
    af_tilemap_init(&active_map, AF_STREET_COLS, AF_STREET_ROWS, af_street_tiles());
    af_player_init(&arjun, 112, 120, 16, 12, AF_INT_TO_FIXED(2));
    af_camera_init(&cam, AF_SCREEN_W, AF_SCREEN_H,
                   AF_STREET_COLS * AF_TILE_SIZE,
                   AF_STREET_ROWS * AF_TILE_SIZE);

    enter_title_scene(&story);

    int32_t bg_scroll_x   = 0;
    int32_t bg_scroll_y   = 0;
    int32_t roof_scroll_x = 0;
    int32_t roof_scroll_y = 0;

    while (1) {
        if (scenes.current == AF_SCENE_CITY_WORLD) {
            /* Mode 4 double-buffers cleanly: wait 1 VBlank max instead of forcing idle 2-VBlank floor! */
            VBlankIntrWait();
        } else {
            af_platform_wait_frame();
        }
        uint32_t vb_frame_start = s_vblank_total;

        if (scenes.current == AF_SCENE_TEST_ROOM) {
            REG_BG0HOFS = (u16)bg_scroll_x;
            REG_BG0VOFS = (u16)bg_scroll_y;
            dmaCopy(s_shadow_oam, OAM, sizeof(s_shadow_oam));
        } else if (scenes.current == AF_SCENE_PSEUDO3D_STREET) {
            REG_BG0HOFS = (u16)bg_scroll_x;
            REG_BG0VOFS = (u16)bg_scroll_y;
            REG_BG1HOFS = (u16)bg_scroll_x;
            REG_BG1VOFS = (u16)bg_scroll_y;
            REG_BG2HOFS = (u16)roof_scroll_x;
            REG_BG2VOFS = (u16)roof_scroll_y;
            dmaCopy(s_shadow_oam, OAM, sizeof(s_shadow_oam));
        } else if (scenes.current == AF_SCENE_CH1_CAFE) {
            ch1_flush_ui_sbb26(&s_ch1, &story, &arjun);
            dmaCopy(s_shadow_oam, OAM, sizeof(s_shadow_oam));
        } else if (scenes.current == AF_SCENE_CITY_WORLD) {
            /* VBlank page flip for Mode 4 double-buffered bitmap (zero tearing!) */
            if (s_p3d_pal_dirty) {
                dmaCopy(s_p3d_pal, BG_PALETTE, sizeof(s_p3d_pal));
                s_p3d_pal_dirty = false;
            }
            REG_DISPCNT = (u16)((REG_DISPCNT & ~BACKBUFFER) | (s_p3d_page ? BACKBUFFER : 0u));
            dmaCopy(s_shadow_oam, OAM, sizeof(s_shadow_oam));
            s_p3d_page ^= 1u;
        }

        uint16_t down_raw = af_platform_poll_keys();
        uint16_t held_raw = keysHeld();
        uint16_t down = map_gba_keys(down_raw);
        uint16_t held = map_gba_keys(held_raw);

        /* In City World, holding SELECT opens the debug top-down map; SELECT+START exits to Title */
        uint16_t scene_down = down;
        if (scenes.current == AF_SCENE_CITY_WORLD) {
            scene_down &= (uint16_t)~AF_INPUT_SELECT;
            if (((held & AF_INPUT_SELECT) && (down & AF_INPUT_START)) ||
                ((down & AF_INPUT_SELECT) && (held & AF_INPUT_START))) {
                scene_down |= AF_INPUT_SELECT;
            }
        }

        af_scene_id_t active = af_scene_update(&scenes, scene_down);
        if (scenes.entered_this_tick) {
            if (active == AF_SCENE_TITLE) {
                enter_title_scene(&story);
            } else if (active == AF_SCENE_TEST_ROOM) {
                af_tilemap_init(&active_map, AF_TEST_ROOM_COLS, AF_TEST_ROOM_ROWS, af_test_room_tiles());
                af_player_init(&arjun, 32, 32, 16, 16, AF_INT_TO_FIXED(2));
                af_camera_init(&cam, AF_SCREEN_W, AF_SCREEN_H,
                               AF_TEST_ROOM_COLS * AF_TILE_SIZE,
                               AF_TEST_ROOM_ROWS * AF_TILE_SIZE);
                af_camera_follow(&cam, &arjun);
                clear_shadow_oam();
                load_test_room_graphics(&active_map);
            } else if (active == AF_SCENE_PSEUDO3D_STREET) {
                af_tilemap_init(&active_map, AF_STREET_COLS, AF_STREET_ROWS, af_street_tiles());
                af_player_init(&arjun, 112, 120, 16, 12, AF_INT_TO_FIXED(2));
                af_camera_init(&cam, AF_SCREEN_W, AF_SCREEN_H,
                               AF_STREET_COLS * AF_TILE_SIZE,
                               AF_STREET_ROWS * AF_TILE_SIZE);
                af_camera_follow(&cam, &arjun);
                clear_shadow_oam();
                load_pseudo3d_street_graphics();
            } else if (active == AF_SCENE_CITY_WORLD) {
                af_chunk_ring_init(&s_city_ring);
                af_persp_vehicle_init(&s_city_veh, AF_CITY_SPAWN_PX, AF_CITY_SPAWN_PY, AF_CITY_SPAWN_YAW);
                af_street_life_init(&s_street_life, 0xA54F4117u);
                af_chunk_ring_ensure_around(&s_city_ring, AF_CITY_SPAWN_PX, AF_CITY_SPAWN_PY);
                s_visited_districts_mask = 0;
                af_district_t sp_dist = af_city_district_at_px(AF_CITY_SPAWN_PX, AF_CITY_SPAWN_PY);
                if (sp_dist < AF_DISTRICT_COUNT) {
                    s_visited_districts_mask |= (uint16_t)(1u << (uint16_t)sp_dist);
                }
                s_debug_map_active       = false;
                s_prev_debug_map_active  = false;
                s_peak_cpu_lines         = 0;
                s_peak_oam_count         = 0;
                memset(&s_p3d_fb, 0, sizeof(s_p3d_fb));
                load_city_world_mode4();
            } else if (active == AF_SCENE_CH1_CAFE) {
                af_ch1_init(&s_ch1, &story);
                af_player_init(&arjun, 114, 110, 12, 12, AF_INT_TO_FIXED(2));
                load_ch1_cafe_graphics();
                write_ch1_cafe_oam(&s_ch1, &arjun, scenes.ticks_in_scene);
            }
        }

        if (active == AF_SCENE_TEST_ROOM) {
            af_player_move(&arjun, &active_map, held);
            af_camera_follow(&cam, &arjun);
            bg_scroll_x = AF_FIXED_TO_INT(cam.x);
            bg_scroll_y = AF_FIXED_TO_INT(cam.y);

            int32_t sx = af_camera_screen_x(&cam, arjun.x);
            int32_t sy = af_camera_screen_y(&cam, arjun.y) - 16;
            u16 hflip = (arjun.facing == AF_DIR_LEFT) ? ATTR1_FLIP_X : 0;

            s_shadow_oam[0].attr0 = (u16)(ATTR0_COLOR_16 | ATTR0_TALL | OBJ_Y(sy & 0xFF));
            s_shadow_oam[0].attr1 = (u16)(ATTR1_SIZE_32 | hflip | OBJ_X(sx & 0x1FF));
            s_shadow_oam[0].attr2 = (u16)(OBJ_CHAR(0) | OBJ_PALETTE(0) | OBJ_PRIORITY(0));
        } else if (active == AF_SCENE_PSEUDO3D_STREET) {
            af_player_move(&arjun, &active_map, held);
            af_camera_follow(&cam, &arjun);

            bg_scroll_x   = AF_FIXED_TO_INT(cam.x);
            bg_scroll_y   = AF_FIXED_TO_INT(cam.y);
            roof_scroll_x = af_parallax_scroll_centered(cam.x, AF_INT_TO_FIXED(136), AF_ROOF_PARALLAX_Q8);
            roof_scroll_y = af_parallax_scroll_centered(cam.y, AF_INT_TO_FIXED(48),  AF_ROOF_PARALLAX_Q8);

            int32_t arjun_sx = af_camera_screen_x(&cam, arjun.x);
            int32_t arjun_foot_y = af_camera_screen_y(&cam, arjun.y) + arjun.h;
            int32_t arjun_sy = arjun_foot_y - 32;

            int32_t npc_sx = 208 - bg_scroll_x;
            int32_t npc_foot_y = 148 - bg_scroll_y;
            int32_t npc_sy = npc_foot_y - 32;

            int32_t lamp1_sx = 184 - bg_scroll_x;
            int32_t lamp1_foot_y = 128 - bg_scroll_y;
            int32_t lamp1_sy = lamp1_foot_y - 32;

            int32_t lamp2_sx = 376 - bg_scroll_x;
            int32_t lamp2_foot_y = 128 - bg_scroll_y;
            int32_t lamp2_sy = lamp2_foot_y - 32;

            af_depth_sprite_t sprites[AF_STREET_OBJ_COUNT] = {
                { arjun_sx, arjun_sy, arjun_foot_y, 0,  0, TALL, 2, 1, (arjun.facing == AF_DIR_LEFT), is_sprite_on_screen(arjun_sx, arjun_sy) },
                { npc_sx,   npc_sy,   npc_foot_y,   8,  1, TALL, 2, 1, false,                         is_sprite_on_screen(npc_sx, npc_sy) },
                { lamp1_sx, lamp1_sy, lamp1_foot_y, 16, 2, TALL, 2, 1, false,                         is_sprite_on_screen(lamp1_sx, lamp1_sy) },
                { lamp2_sx, lamp2_sy, lamp2_foot_y, 16, 2, TALL, 2, 1, false,                         is_sprite_on_screen(lamp2_sx, lamp2_sy) }
            };

            write_depth_sorted_oam(sprites, AF_STREET_OBJ_COUNT);
        } else if (active == AF_SCENE_CH1_CAFE) {
            af_ch1_update(&s_ch1, &story, &arjun, down, held);
            write_ch1_cafe_oam(&s_ch1, &arjun, scenes.ticks_in_scene);
        } else if (active == AF_SCENE_CITY_WORLD) {
            s_debug_map_active = (held & AF_INPUT_SELECT) != 0u;
            if (!s_debug_map_active) {
                if (down & AF_INPUT_L) {
                    s_city_veh.rain_enabled = !s_city_veh.rain_enabled;
                }
                af_chunk_ring_ensure_around(&s_city_ring,
                                            AF_FIXED_TO_INT(s_city_veh.x),
                                            AF_FIXED_TO_INT(s_city_veh.y));
                /* Compensate step rate cleanly so Mode 4 driving feels crisp & responsive! */
                af_persp_vehicle_update(&s_city_veh, &s_city_ring, held);
                af_persp_vehicle_update(&s_city_veh, &s_city_ring, held);
                af_chunk_ring_ensure_around(&s_city_ring,
                                            AF_FIXED_TO_INT(s_city_veh.x),
                                            AF_FIXED_TO_INT(s_city_veh.y));
                af_street_life_update(&s_street_life, &s_city_veh);
                af_street_life_update(&s_street_life, &s_city_veh);

                af_district_t cur_dist = af_city_district_at_px(
                    AF_FIXED_TO_INT(s_city_veh.x), AF_FIXED_TO_INT(s_city_veh.y));
                if (cur_dist < AF_DISTRICT_COUNT) {
                    s_visited_districts_mask |= (uint16_t)(1u << (uint16_t)cur_dist);
                }
                if (cur_dist != s_p3d_last_dist) {
                    af_poly3d_fill_palette_rgb555(s_p3d_pal, cur_dist);
                    s_p3d_last_dist = cur_dist;
                    s_p3d_pal_dirty = true;
                }
            }

            /* Render Mode 4 Hybrid Poly3D frame strictly into the HIDDEN backbuffer! */
            s_p3d_fb.fb_u16 = (u16 *)(s_p3d_page ? AF_M4_PAGE1_ADDR : AF_M4_PAGE0_ADDR);
            af_poly3d_render_frame(&s_p3d_fb, &s_city_veh, &s_street_life,
                                   s_visited_districts_mask, s_debug_map_active);

            write_mode4_hybrid_oam(&s_city_veh);
            uint16_t vc_end = REG_VCOUNT;
            uint32_t extra_vb = s_vblank_total - vb_frame_start;
            uint16_t lines = (uint16_t)(extra_vb * 228u +
                ((vc_end >= 160u) ? (uint32_t)(vc_end - 160u) : (uint32_t)(68u + vc_end)));
            s_last_cpu_vcount = vc_end;
            if (lines > s_peak_cpu_lines) {
                s_peak_cpu_lines = lines;
                s_peak_breakdown[0] = s_p3d_fb.prof_sky_vb;
                s_peak_breakdown[1] = s_p3d_fb.prof_gnd_vb;
                s_peak_breakdown[2] = s_p3d_fb.prof_wall_vb;
                s_peak_breakdown[3] = s_p3d_fb.prof_hud_vb;
                s_peak_breakdown[4] = (uint16_t)s_p3d_fb.faces_drawn;
                s_peak_breakdown[5] = (uint16_t)s_p3d_fb.faces_culled;
            }
        }
    }
    return 0;
}
#endif
