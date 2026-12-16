/* ASHFALL V2.2 - Rainy Noir Mode 1 Perspective City + Legacy Layers (30 FPS, libgba, C99) */
#include "gba_platform.h"
#include "story_state.h"
#include "ending_logic.h"
#include "core_engine.h"
#include "pseudo3d.h"
#include "city_world.h"
#include "perspective_city.h"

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
#include "prop_billboard_bldg_32x64.h"
#include "prop_billboard_tree_32x64.h"
#include "prop_billboard_tower_32x64.h"
#include "prop_billboard_pine_32x64.h"
#include "prop_billboard_palm_32x64.h"
#include "prop_billboard_brick_32x64.h"
#include "prop_billboard_house_32x64.h"
#include "prop_billboard_crane_32x64.h"
#include "prop_billboard_smokestack_32x64.h"
#include "prop_billboard_hangar_32x64.h"
#include "prop_billboard_container_32x32.h"
#include "prop_billboard_hospital_32x64.h"
#include "veh_noir_sedan_center_64x32.h"
#include "veh_noir_sedan_left_64x32.h"
#include "veh_noir_sedan_right_64x32.h"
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
#define AF_HUD_TEXT_COLS      20
#define AF_RAIN_SPRITE_COUNT  8

#define AF_OBJ_TILE_ARJUN      0u
#define AF_OBJ_TILE_CAR_C      8u
#define AF_OBJ_TILE_CAR_L      40u
#define AF_OBJ_TILE_CAR_R      72u
#define AF_OBJ_TILE_SHADOW     104u
#define AF_OBJ_TILE_BLDG       112u
#define AF_OBJ_TILE_TREE       144u
#define AF_OBJ_TILE_TOWER      176u
#define AF_OBJ_TILE_PINE       208u
#define AF_OBJ_TILE_PALM       240u
#define AF_OBJ_TILE_BRICK      272u
#define AF_OBJ_TILE_HOUSE      304u
#define AF_OBJ_TILE_CRANE      336u
#define AF_OBJ_TILE_SMOKESTACK 368u
#define AF_OBJ_TILE_HANGAR     400u
#define AF_OBJ_TILE_HOSPITAL   432u
#define AF_OBJ_TILE_CONTAINER  464u
#define AF_OBJ_TILE_LAMP       480u
#define AF_OBJ_TILE_BEACON     488u
#define AF_OBJ_TILE_RAIN       496u

static OBJATTR                 s_shadow_oam[AF_OAM_COUNT];
static af_chunk_ring_t         s_city_ring;
static af_affine_ring_t        s_affine_ring;
static af_persp_vehicle_t      s_city_veh;
static uint16_t                s_visited_districts_mask = 0;
static EWRAM_BSS af_affine_chunk_write_t s_affine_writes[AF_AFFINE_DIRTY_MAX];
static uint16_t                s_affine_write_count = 0;
static af_persp_scanline_t     s_persp_scanlines[AF_PERSP_SCANLINE_COUNT];
static af_persp_scanline_t     s_persp_next_lines[AF_PERSP_SCANLINE_COUNT];
static uint16_t                s_sky_scroll_x = 0;
static af_sky_trans_t          s_sky_trans;
static uint32_t                s_hud_minimap_tiles[AF_HUD_GAUGE_TILES][8];
static uint32_t                s_hud_speedo_tiles[AF_HUD_GAUGE_TILES][8];
static uint32_t                s_hud_bar_tiles[AF_HUD_BAR_TILES][8];
static uint32_t                s_last_minimap_key = 0xFFFFFFFFu;
static int32_t                 s_last_speedo_key  = -1;
static uint8_t                 s_last_visited_cnt = 255u;
static bool                    s_hud_minimap_dirty = true;
static bool                    s_hud_speedo_dirty  = true;
static bool                    s_hud_bar_dirty     = true;
static char                    s_hud_text[2][AF_HUD_TEXT_COLS + 1];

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
}

void af_platform_init(void) {
    irqInit();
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
    irqDisable(IRQ_HBLANK);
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
    irqDisable(IRQ_HBLANK);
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
    /* Tiles 1..64: transparent sky backdrop (0) + 1px drop shadow (1) + crisp bright glyph (2) */
    for (int g = 0; g < 64; ++g) {
        u32 *dst = &chr[(AF_HUD_FONT_BASE + (u32)g) * 8];
        for (int y = 0; y < 8; ++y) {
            uint8_t bits = s_font64[g][y];
            uint8_t prev = (y > 0) ? s_font64[g][y - 1] : 0u;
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

static void expand_4bpp_city_tiles_to_8bpp(void) {
    u32 *chr8 = (u32 *)CHAR_BASE_BLOCK(1);
    for (int d = 0; d < AF_DISTRICT_COUNT; ++d) {
        u32 base = 32u + (u32)d * 16u;
        uint8_t base_road_v[8][8];
        uint8_t base_road_h[8][8];

        for (int tid = 0; tid < AF_CITY_TILE_COUNT; ++tid) {
            u32 *dst = &chr8[((u32)d * AF_PERSP_SUBTILE_COUNT + (u32)tid) * 16u];
            for (int row = 0; row < 8; ++row) {
                u32 w4 = tileset_city_districts_tilesTiles[tid * 8 + row];
                u32 lo = 0;
                u32 hi = 0;
                for (int x = 0; x < 4; ++x) {
                    u32 p_lo = (w4 >> (x * 4)) & 0xFu;
                    u32 p_hi = (w4 >> ((x + 4) * 4)) & 0xFu;
                    uint8_t idx_lo = (uint8_t)((p_lo == 0u) ? 5u : p_lo);
                    uint8_t idx_hi = (uint8_t)((p_hi == 0u) ? 5u : p_hi);
                    if (tid == AF_CITY_TILE_ROAD_V) {
                        base_road_v[row][x]     = idx_lo;
                        base_road_v[row][x + 4] = idx_hi;
                    } else if (tid == AF_CITY_TILE_ROAD_H) {
                        base_road_h[row][x]     = idx_lo;
                        base_road_h[row][x + 4] = idx_hi;
                    }
                    lo |= ((base + idx_lo) << (x * 8));
                    hi |= ((base + idx_hi) << (x * 8));
                }
                dst[row * 2 + 0] = lo;
                dst[row * 2 + 1] = hi;
            }
        }

        /* Synthesize 8 perspective road curb, lane divider, and tire-rut tiles (16..23) per district */
        for (uint32_t sub = AF_PERSP_SUB_ROAD_V_CURB_L; sub < AF_PERSP_SUBTILE_COUNT; ++sub) {
            uint8_t px[8][8];
            int is_h = (sub >= AF_PERSP_SUB_ROAD_H_CURB_T);
            memcpy(px, is_h ? base_road_h : base_road_v, sizeof(px));
            for (int r = 0; r < 8; ++r) {
                for (int c = 0; c < 8; ++c) {
                    if (sub == AF_PERSP_SUB_ROAD_V_CURB_L) {
                        if (c <= 1) px[r][c] = 2u;
                        else if (c == 2) px[r][c] = 1u;
                        else if (c == 3) px[r][c] = 5u;
                    } else if (sub == AF_PERSP_SUB_ROAD_V_CENTER) {
                        if (c == 7 && r >= 1 && r <= 4) px[r][c] = 6u;
                        else if (c == 3 || c == 4) px[r][c] = 5u;
                    } else if (sub == AF_PERSP_SUB_ROAD_V_LANE_R) {
                        if ((c == 3 || c == 4) && ((r + c) & 1) == 0) px[r][c] = 5u;
                    } else if (sub == AF_PERSP_SUB_ROAD_V_CURB_R) {
                        if (c == 4) px[r][c] = 5u;
                        else if (c == 5) px[r][c] = 1u;
                        else if (c >= 6) px[r][c] = 2u;
                    } else if (sub == AF_PERSP_SUB_ROAD_H_CURB_T) {
                        if (r <= 1) px[r][c] = 2u;
                        else if (r == 2) px[r][c] = 1u;
                        else if (r == 3) px[r][c] = 5u;
                    } else if (sub == AF_PERSP_SUB_ROAD_H_CENTER) {
                        if (r == 7 && c >= 1 && c <= 4) px[r][c] = 6u;
                        else if (r == 3 || r == 4) px[r][c] = 5u;
                    } else if (sub == AF_PERSP_SUB_ROAD_H_LANE_B) {
                        if ((r == 3 || r == 4) && ((r + c) & 1) == 0) px[r][c] = 5u;
                    } else if (sub == AF_PERSP_SUB_ROAD_H_CURB_B) {
                        if (r == 4) px[r][c] = 5u;
                        else if (r == 5) px[r][c] = 1u;
                        else if (r >= 6) px[r][c] = 2u;
                    }
                }
            }
            write_8bpp_tile_from_pix(&chr8[((u32)d * AF_PERSP_SUBTILE_COUNT + sub) * 16u], px, base);
        }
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
    const u16 mist_col = RGB8(64, 88, 112); /* horizon mist bridge */
    uint8_t sky_fog_q4 = (uint8_t)(st->mist_q4 >> 1);

    BG_PALETTE[0] = RGB8(14, 18, 28);
    for (int i = 1; i <= 8; ++i) {
        u16 base = af_persp_lerp_rgb555(tileset_sky_noir_tilesPal[i], sky->sky_tint, 3u);
        BG_PALETTE[i] = af_persp_lerp_rgb555(base, mist_col, sky_fog_q4);
    }
    for (int i = 9; i <= 15; ++i) {
        u16 base = tileset_sky_noir_tilesPal[i];
        if (i == 14 || i == 15) {
            base = af_persp_lerp_rgb555(base, sky->light_tint, 6u);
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
    BG_PALETTE[16 + 1]  = RGB8(12, 16, 28);
    BG_PALETTE[16 + 2]  = RGB8(242, 246, 255);
    BG_PALETTE[16 + 3]  = RGB8(58, 206, 118);
    BG_PALETTE[16 + 4]  = RGB8(224, 54, 58);
    BG_PALETTE[16 + 5]  = RGB8(118, 134, 154);
    BG_PALETTE[16 + 6]  = RGB8(168, 178, 192);
    BG_PALETTE[16 + 7]  = RGB8(26, 34, 50);
    BG_PALETTE[16 + 8]  = RGB8(28, 78, 136);
    BG_PALETTE[16 + 9]  = RGB8(242, 196, 76);
    BG_PALETTE[16 + 10] = RGB8(40, 50, 70);

    /* Banks 2..10: Distinct rainy-noir ground, medium slate asphalt & masonry tints for all 9 districts */
    static const u16 s_tint[AF_DISTRICT_COUNT][7] = {
        { RGB8(108,118,132), RGB8( 86, 96,110), RGB8(62, 70, 84), RGB8(58,68,82), RGB8(42,50,62), RGB8(104,116,134), RGB8(72, 82, 98) }, /* DOWNTOWN: cool slate */
        { RGB8(132,108, 84), RGB8(106, 84, 64), RGB8(78, 60, 46), RGB8(64,54,48), RGB8(48,40,36), RGB8(124, 76, 60), RGB8(88, 52, 42)  }, /* OLD ASHFALL: damp brick */
        { RGB8( 74,110, 74), RGB8( 58, 90, 60), RGB8(44, 70, 48), RGB8(54,66,74), RGB8(38,48,56), RGB8(122, 84, 62), RGB8(88, 58, 42)  }, /* RESIDENTIAL: mossy suburb */
        { RGB8( 48, 80, 54), RGB8( 34, 64, 42), RGB8(26, 48, 32), RGB8(48,60,54), RGB8(34,44,40), RGB8(108,102, 92), RGB8(74, 68, 60)  }, /* KRISH ESTATE: deep pine */
        { RGB8(104, 96, 86), RGB8( 82, 76, 68), RGB8(60, 54, 50), RGB8(56,52,48), RGB8(40,36,34), RGB8(120, 74, 48), RGB8(82, 50, 34)  }, /* INDUSTRIAL: oil & rust */
        { RGB8( 88,104,118), RGB8( 68, 84, 98), RGB8(48, 60, 72), RGB8(50,62,74), RGB8(34,44,54), RGB8(126, 80, 56), RGB8(82, 52, 40)  }, /* COMM PORT: steel dock */
        { RGB8(144,132,102), RGB8(122,110, 84), RGB8(90, 84, 62), RGB8(56,66,74), RGB8(40,48,56), RGB8(132,108, 78), RGB8(94, 76, 54)  }, /* BEACH: twilight sand */
        { RGB8(140,154,164), RGB8(114,130,140), RGB8(80, 98,108), RGB8(56,68,78), RGB8(40,50,58), RGB8(110,138,148), RGB8(72,102,114) }, /* HOSPITAL: icy medical */
        { RGB8( 84, 92, 82), RGB8( 66, 74, 64), RGB8(48, 54, 48), RGB8(48,54,60), RGB8(34,38,44), RGB8(128,108, 64), RGB8(86, 72, 44)  }  /* AIRPORT: dark tarmac */
    };

    for (int bank = 0; bank < AF_DISTRICT_COUNT; ++bank) {
        u16 *pal = &BG_PALETTE[(2 + bank) * 16];
        dmaCopy(tileset_city_districts_tilesPal, pal, 32);
        pal[0]  = RGB8(14, 18, 28);
        pal[1]  = s_tint[bank][0];
        pal[2]  = s_tint[bank][1];
        pal[3]  = s_tint[bank][2];
        pal[4]  = s_tint[bank][3];
        pal[5]  = s_tint[bank][4];
        pal[14] = s_tint[bank][5];
        pal[15] = s_tint[bank][6];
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

    /* Row 0..1 cols 0..21: crisp small district/landmark/progress HUD */
    for (int col = 0; col < 12; ++col) {
        unsigned char ch = (unsigned char)s_hud_text[0][col];
        if (ch >= 'a' && ch <= 'z') ch = (unsigned char)(ch - ('a' - 'A'));
        if (ch < 32 || ch > 95) ch = ' ';
        sbb[col] = (u16)((AF_HUD_FONT_BASE + (u16)(ch - 32)) | pal);
    }
    for (int i = 0; i < AF_HUD_BAR_TILES; ++i) {
        sbb[12 + i] = (u16)((AF_HUD_BAR_BASE + (u16)i) | pal);
    }
    for (int col = 20; col < AF_HUD_TEXT_COLS; ++col) {
        unsigned char ch = (unsigned char)s_hud_text[0][col];
        if (ch >= 'a' && ch <= 'z') ch = (unsigned char)(ch - ('a' - 'A'));
        if (ch < 32 || ch > 95) ch = ' ';
        sbb[col] = (u16)((AF_HUD_FONT_BASE + (u16)(ch - 32)) | pal);
    }

    for (int col = 0; col < AF_HUD_TEXT_COLS; ++col) {
        unsigned char ch = (unsigned char)s_hud_text[1][col];
        if (ch >= 'a' && ch <= 'z') ch = (unsigned char)(ch - ('a' - 'A'));
        if (ch < 32 || ch > 95) ch = ' ';
        sbb[32 + col] = (u16)((AF_HUD_FONT_BASE + (u16)(ch - 32)) | pal);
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

    char line0[64];
    char line1[64];
    snprintf(line0, sizeof(line0), "%-12s", af_district_name(dist));

    const af_landmark_t *lm = af_city_nearest_landmark(px, py, 64);
    if (lm) {
        if (lm->tag == AF_INTERIOR_LOCKED_UNTIL_CHAPTER) {
            snprintf(line1, sizeof(line1), "%-9s [LOCK%u]",
                     lm->short_name, (unsigned)lm->unlock_chapter);
        } else {
            snprintf(line1, sizeof(line1), "%-10s %-9s",
                     lm->short_name, af_interior_tag_short(lm->tag));
        }
    } else {
        const af_road_def_t *road = af_city_road_at_chunk(cx, cy);
        if (road) {
            snprintf(line1, sizeof(line1), "%s:%s->%s %02d,%02d",
                     road->code, af_district_short_code(road->from),
                     af_district_short_code(road->to), (int)cx, (int)cy);
        } else {
            snprintf(line1, sizeof(line1), "C(%02d,%02d) ZONE:%u/9",
                     (int)cx, (int)cy, (unsigned)visited_count);
        }
    }

    format_hud_line_padded(s_hud_text[0], line0);
    format_hud_line_padded(s_hud_text[1], line1);

    uint32_t mmap_key = (((uint32_t)(px >> 3) & 0xFFu) << 16) |
                        (((uint32_t)(py >> 3) & 0xFFu) << 8)  |
                        ((uint32_t)(veh->yaw >> 3) & 0x1Fu);
    if (mmap_key != s_last_minimap_key) {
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
    int32_t bounce = (veh->speed_q8 != 0) ? (int32_t)((veh->tick >> 2) & 1u) : 0;

    /* 64x32 pre-rendered 3D noir coupe centered at x=88..152, y=114..146 */
    s_shadow_oam[*slot].attr0 = (u16)(ATTR0_COLOR_16 | ATTR0_WIDE | OBJ_Y((114 + bounce) & 0xFF));
    s_shadow_oam[*slot].attr1 = (u16)(ATTR1_SIZE_64 | OBJ_X(88 & 0x1FF));
    s_shadow_oam[*slot].attr2 = (u16)(OBJ_CHAR(car_tile) | OBJ_PALETTE(0) | OBJ_PRIORITY(1));
    (*slot)++;

    /* Wide 64x16 continuous checkerboard oval shadow tightly below rear tires (y=135..151) */
    s_shadow_oam[*slot].attr0 = (u16)(ATTR0_COLOR_16 | ATTR0_WIDE | OBJ_Y(135 & 0xFF));
    s_shadow_oam[*slot].attr1 = (u16)(ATTR1_SIZE_32 | OBJ_X(88 & 0x1FF));
    s_shadow_oam[*slot].attr2 = (u16)(OBJ_CHAR(AF_OBJ_TILE_SHADOW) | OBJ_PALETTE(1) | OBJ_PRIORITY(1));
    (*slot)++;

    s_shadow_oam[*slot].attr0 = (u16)(ATTR0_COLOR_16 | ATTR0_WIDE | OBJ_Y(135 & 0xFF));
    s_shadow_oam[*slot].attr1 = (u16)(ATTR1_SIZE_32 | ATTR1_FLIP_X | OBJ_X(120 & 0x1FF));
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
        { AF_OBJ_TILE_BLDG,       ATTR0_TALL,   ATTR1_SIZE_64 }, /* BLDG */
        { AF_OBJ_TILE_TREE,       ATTR0_TALL,   ATTR1_SIZE_64 }, /* TREE */
        { AF_OBJ_TILE_LAMP,       ATTR0_TALL,   ATTR1_SIZE_32 }, /* LAMP */
        { AF_OBJ_TILE_TOWER,      ATTR0_TALL,   ATTR1_SIZE_64 }, /* TOWER */
        { AF_OBJ_TILE_PINE,       ATTR0_TALL,   ATTR1_SIZE_64 }, /* PINE */
        { AF_OBJ_TILE_PALM,       ATTR0_TALL,   ATTR1_SIZE_64 }, /* PALM */
        { AF_OBJ_TILE_BRICK,      ATTR0_TALL,   ATTR1_SIZE_64 }, /* BRICK */
        { AF_OBJ_TILE_HOUSE,      ATTR0_TALL,   ATTR1_SIZE_64 }, /* HOUSE */
        { AF_OBJ_TILE_CRANE,      ATTR0_TALL,   ATTR1_SIZE_64 }, /* CRANE */
        { AF_OBJ_TILE_SMOKESTACK, ATTR0_TALL,   ATTR1_SIZE_64 }, /* SMOKESTACK */
        { AF_OBJ_TILE_HANGAR,     ATTR0_TALL,   ATTR1_SIZE_64 }, /* HANGAR */
        { AF_OBJ_TILE_CONTAINER,  ATTR0_SQUARE, ATTR1_SIZE_32 }, /* CONTAINER */
        { AF_OBJ_TILE_HOSPITAL,   ATTR0_TALL,   ATTR1_SIZE_64 }, /* HOSPITAL */
        { AF_OBJ_TILE_BEACON,     ATTR0_TALL,   ATTR1_SIZE_32 }  /* BEACON */
    };

    af_persp_billboard_t bbs[AF_PERSP_MAX_BILLBOARDS];
    uint16_t nb = af_persp_collect_billboards(veh, bbs, AF_PERSP_MAX_BILLBOARDS);

    /* Collect visible billboards front-to-back relative to OAM slot order + car at z=54 */
    bool car_emitted = false;
    uint16_t aff_idx = 0;
    OBJAFFINE *aff = (OBJAFFINE *)s_shadow_oam;

    /* nb is sorted back-to-front (largest z at 0, closest z at nb-1); iterate nearest-first for OAM slots! */
    for (int32_t k = (int32_t)nb - 1; k >= 0 && slot < AF_OAM_COUNT - 3; --k) {
        const af_persp_billboard_t *bb = &bbs[k];

        if (!car_emitted && bb->depth_z >= AF_PERSP_EYE_BACK_PX) {
            emit_player_car_and_shadow(veh, &slot);
            car_emitted = true;
        }

        int32_t box_w = (int32_t)bb->native_w * 2;
        int32_t box_h = (int32_t)bb->native_h * 2;
        if (bb->obj_x + box_w <= 0 || bb->obj_x >= AF_SCREEN_W ||
            bb->obj_y + box_h <= 0 || bb->obj_y >= AF_SCREEN_H || aff_idx >= 32) {
            continue;
        }

        aff[aff_idx].pa = (s16)bb->scale_pa_q8;
        aff[aff_idx].pb = 0;
        aff[aff_idx].pc = 0;
        aff[aff_idx].pd = (s16)bb->scale_pa_q8;

        u16 shape = k_obj_bb_meta[bb->kind].shape;
        u16 size  = k_obj_bb_meta[bb->kind].size;
        u16 tbase = k_obj_bb_meta[bb->kind].tile_base;

        s_shadow_oam[slot].attr0 = (u16)(ATTR0_COLOR_16 | shape | ATTR0_ROTSCALE_DOUBLE | OBJ_Y(bb->obj_y & 0xFF));
        s_shadow_oam[slot].attr1 = (u16)(size | ATTR1_ROTDATA(aff_idx) | OBJ_X(bb->obj_x & 0x1FF));
        s_shadow_oam[slot].attr2 = (u16)(OBJ_CHAR(tbase) | OBJ_PALETTE(bb->pal_bank) | OBJ_PRIORITY(1));
        slot++;
        aff_idx++;
    }

    if (!car_emitted) {
        emit_player_car_and_shadow(veh, &slot);
    }
}

static void load_city_world_graphics(void) {
    irqDisable(IRQ_HBLANK);
    VBlankIntrWait();

    for (int i = 0; i < 256; ++i) {
        BG_PALETTE[i]     = 0;
        SPRITE_PALETTE[i] = 0;
    }

    init_city_palettes();
    dmaCopy(veh_noir_sedan_center_64x32Pal, &SPRITE_PALETTE[0 * 16], 32);
    dmaCopy(prop_car_shadow_32x16Pal,       &SPRITE_PALETTE[1 * 16], 32);
    dmaCopy(prop_billboard_bldg_32x64Pal,   &SPRITE_PALETTE[2 * 16], 32);
    dmaCopy(prop_billboard_tree_32x64Pal,   &SPRITE_PALETTE[3 * 16], 32);
    dmaCopy(prop_noir_lamp_16x32Pal,        &SPRITE_PALETTE[4 * 16], 32);
    dmaCopy(prop_billboard_brick_32x64Pal,  &SPRITE_PALETTE[5 * 16], 32);
    dmaCopy(prop_billboard_crane_32x64Pal,  &SPRITE_PALETTE[6 * 16], 32);
    dmaCopy(prop_billboard_hospital_32x64Pal,&SPRITE_PALETTE[7 * 16], 32);
    SPRITE_PALETTE[8 * 16 + 1] = RGB8(136, 162, 192);
    SPRITE_PALETTE[8 * 16 + 2] = RGB8(192, 214, 236);

    /* BG charblocks: CBB 0 = sky/skyline (4bpp double-buffered), CBB 1 = 9-district ground (8bpp), CBB 2 = HUD */
    const af_sky_asset_t *init_sky = &s_district_skies[s_sky_trans.active_dist];
    u32 *cbb0 = (u32 *)CHAR_BASE_BLOCK(0);
    dmaCopy(tileset_sky_noir_tilesTiles, &cbb0[0], tileset_sky_noir_tilesTilesLen);
    dmaCopy(init_sky->tiles, &cbb0[AF_SKY_SLOT0_TILE_BASE * 8u], init_sky->tile_count * 32u);
    expand_4bpp_city_tiles_to_8bpp();
    init_hud_font_cbb2();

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

    /* OBJ sprite tiles (all 14 district prop sets + 64x32 car/shadow/rain = ~16 KB / 32 KB VRAM) */
    dmaCopy(veh_noir_sedan_center_64x32Tiles,  &SPRITE_GFX[AF_OBJ_TILE_CAR_C * 16u],      veh_noir_sedan_center_64x32TilesLen);
    dmaCopy(veh_noir_sedan_left_64x32Tiles,    &SPRITE_GFX[AF_OBJ_TILE_CAR_L * 16u],      veh_noir_sedan_left_64x32TilesLen);
    dmaCopy(veh_noir_sedan_right_64x32Tiles,   &SPRITE_GFX[AF_OBJ_TILE_CAR_R * 16u],      veh_noir_sedan_right_64x32TilesLen);
    dmaCopy(prop_car_shadow_32x16Tiles,        &SPRITE_GFX[AF_OBJ_TILE_SHADOW * 16u],     prop_car_shadow_32x16TilesLen);
    dmaCopy(prop_billboard_bldg_32x64Tiles,    &SPRITE_GFX[AF_OBJ_TILE_BLDG * 16u],       prop_billboard_bldg_32x64TilesLen);
    dmaCopy(prop_billboard_tree_32x64Tiles,    &SPRITE_GFX[AF_OBJ_TILE_TREE * 16u],       prop_billboard_tree_32x64TilesLen);
    dmaCopy(prop_billboard_tower_32x64Tiles,   &SPRITE_GFX[AF_OBJ_TILE_TOWER * 16u],      prop_billboard_tower_32x64TilesLen);
    dmaCopy(prop_billboard_pine_32x64Tiles,    &SPRITE_GFX[AF_OBJ_TILE_PINE * 16u],       prop_billboard_pine_32x64TilesLen);
    dmaCopy(prop_billboard_palm_32x64Tiles,    &SPRITE_GFX[AF_OBJ_TILE_PALM * 16u],       prop_billboard_palm_32x64TilesLen);
    dmaCopy(prop_billboard_brick_32x64Tiles,   &SPRITE_GFX[AF_OBJ_TILE_BRICK * 16u],      prop_billboard_brick_32x64TilesLen);
    dmaCopy(prop_billboard_house_32x64Tiles,   &SPRITE_GFX[AF_OBJ_TILE_HOUSE * 16u],      prop_billboard_house_32x64TilesLen);
    dmaCopy(prop_billboard_crane_32x64Tiles,   &SPRITE_GFX[AF_OBJ_TILE_CRANE * 16u],      prop_billboard_crane_32x64TilesLen);
    dmaCopy(prop_billboard_smokestack_32x64Tiles,&SPRITE_GFX[AF_OBJ_TILE_SMOKESTACK * 16u],prop_billboard_smokestack_32x64TilesLen);
    dmaCopy(prop_billboard_hangar_32x64Tiles,  &SPRITE_GFX[AF_OBJ_TILE_HANGAR * 16u],     prop_billboard_hangar_32x64TilesLen);
    dmaCopy(prop_billboard_hospital_32x64Tiles,&SPRITE_GFX[AF_OBJ_TILE_HOSPITAL * 16u],   prop_billboard_hospital_32x64TilesLen);
    dmaCopy(prop_billboard_container_32x32Tiles,&SPRITE_GFX[AF_OBJ_TILE_CONTAINER * 16u], prop_billboard_container_32x32TilesLen);
    dmaCopy(prop_noir_lamp_16x32Tiles,         &SPRITE_GFX[AF_OBJ_TILE_LAMP * 16u],       prop_noir_lamp_16x32TilesLen);
    dmaCopy(prop_beacon_pole_16x32Tiles,       &SPRITE_GFX[AF_OBJ_TILE_BEACON * 16u],     prop_beacon_pole_16x32TilesLen);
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

    irqSet(IRQ_HBLANK, persp_hblank_isr);
    irqEnable(IRQ_HBLANK);
}

static void enter_title_scene(const af_story_state_t *story) {
    irqDisable(IRQ_HBLANK);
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
    iprintf("\x1b[4;1H30 FPS | Mode 1 | Q24.8");
    iprintf("\x1b[6;1HChapter: %d / %d", story->current_chapter, AF_MAX_CHAPTERS);
    iprintf("\x1b[9;1HA/START: Perspective City");
    iprintf("\x1b[11;1HR: Pseudo-3D Layered Street");
    iprintf("\x1b[13;1HB: Stage 4 Test Room");
    iprintf("\x1b[15;1HUp/L/R: Drive | L: Rain");
    iprintf("\x1b[17;1HSELECT: Return to Title");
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
        af_platform_wait_frame();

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
        } else if (scenes.current == AF_SCENE_CITY_WORLD) {
            REG_BG0HOFS = 0;
            REG_BG0VOFS = 0;
            REG_BG1HOFS = s_sky_scroll_x;
            REG_BG1VOFS = 0;
            dmaCopy(s_persp_next_lines, s_persp_scanlines, sizeof(s_persp_scanlines));
            flush_sky_transition_to_vram();
            flush_affine_writes_to_vram();
            flush_city_hud_to_vram();
            dmaCopy(s_shadow_oam, OAM, sizeof(s_shadow_oam));
        }

        uint16_t down_raw = af_platform_poll_keys();
        uint16_t held_raw = keysHeld();
        uint16_t down = map_gba_keys(down_raw);
        uint16_t held = map_gba_keys(held_raw);

        af_scene_id_t active = af_scene_update(&scenes, down);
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
                af_affine_ring_init(&s_affine_ring);
                af_persp_vehicle_init(&s_city_veh, AF_CITY_SPAWN_PX, AF_CITY_SPAWN_PY, 192); /* facing North down RD-02 avenue */
                af_sky_trans_init(&s_sky_trans, af_city_district_at_px(AF_CITY_SPAWN_PX, AF_CITY_SPAWN_PY));
                af_chunk_ring_ensure_around(&s_city_ring, AF_CITY_SPAWN_PX, AF_CITY_SPAWN_PY);
                s_visited_districts_mask = 0;
                s_last_minimap_key  = 0xFFFFFFFFu;
                s_last_speedo_key   = -1;
                s_last_visited_cnt  = 255u;

                int32_t fx = af_persp_cos_q8(s_city_veh.yaw);
                int32_t fy = af_persp_sin_q8(s_city_veh.yaw);
                int32_t focus_x = AF_FIXED_TO_INT(s_city_veh.x) + ((AF_PERSP_FOCUS_AHEAD_PX * fx) >> 8);
                int32_t focus_y = AF_FIXED_TO_INT(s_city_veh.y) + ((AF_PERSP_FOCUS_AHEAD_PX * fy) >> 8);
                s_affine_write_count = 0;
                af_affine_ring_sync(&s_affine_ring, focus_x, focus_y,
                                    s_affine_writes, AF_AFFINE_DIRTY_MAX, &s_affine_write_count);
                af_persp_build_scanlines(&s_city_veh, s_persp_next_lines);
                s_sky_scroll_x = (uint16_t)af_persp_sky_scroll_x(s_city_veh.yaw);
                update_city_hud(&s_city_veh);
                write_persp_scene_oam(&s_city_veh);
                load_city_world_graphics();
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
        } else if (active == AF_SCENE_CITY_WORLD) {
            if (down & AF_INPUT_L) {
                s_city_veh.rain_enabled = !s_city_veh.rain_enabled;
            }
            af_chunk_ring_ensure_around(&s_city_ring,
                                        AF_FIXED_TO_INT(s_city_veh.x),
                                        AF_FIXED_TO_INT(s_city_veh.y));
            af_persp_vehicle_update(&s_city_veh, &s_city_ring, held);
            af_chunk_ring_ensure_around(&s_city_ring,
                                        AF_FIXED_TO_INT(s_city_veh.x),
                                        AF_FIXED_TO_INT(s_city_veh.y));

            int32_t fx = af_persp_cos_q8(s_city_veh.yaw);
            int32_t fy = af_persp_sin_q8(s_city_veh.yaw);
            int32_t focus_x = AF_FIXED_TO_INT(s_city_veh.x) + ((AF_PERSP_FOCUS_AHEAD_PX * fx) >> 8);
            int32_t focus_y = AF_FIXED_TO_INT(s_city_veh.y) + ((AF_PERSP_FOCUS_AHEAD_PX * fy) >> 8);

            s_affine_write_count = 0;
            af_affine_ring_sync(&s_affine_ring, focus_x, focus_y,
                                s_affine_writes, AF_AFFINE_DIRTY_MAX, &s_affine_write_count);
            af_persp_build_scanlines(&s_city_veh, s_persp_next_lines);
            s_sky_scroll_x = (uint16_t)af_persp_sky_scroll_x(s_city_veh.yaw);

            af_district_t cur_dist = af_city_district_at_px(
                AF_FIXED_TO_INT(s_city_veh.x), AF_FIXED_TO_INT(s_city_veh.y));
            af_sky_trans_request(&s_sky_trans, cur_dist);
            af_sky_trans_step(&s_sky_trans);

            update_city_hud(&s_city_veh);
            write_persp_scene_oam(&s_city_veh);
        }
    }
    return 0;
}
#endif
