#ifndef ASHFALL_GAMEPLAY_CH1_H
#define ASHFALL_GAMEPLAY_CH1_H

#include "ashfall_types.h"
#include "core_engine.h"
#include "story_state.h"

/* Chapter 1 — The Last Cup (Downtown Cafe, 30x20 tiles = 240x160 px single screen) */
#define AF_CH1_MAP_W          30
#define AF_CH1_MAP_H          20
#define AF_CH1_HOTSPOT_COUNT  7
#define AF_CH1_CLUE_COUNT     6
#define AF_CH1_SUSPECT_COUNT  4
#define AF_CH1_MAX_WRONG      2   /* 2 wrong allowed; 3rd resets to Deduction Checkpoint */

/* Bitmask bits in af_story_state_t.clues_discovered_mask (Ch. 1 uses bits 0..5) */
#define AF_CLUE_01_01 (1u << 0) /* Victim table: 3 drinks (1 coffee, 2 sodas) for 4 people */
#define AF_CLUE_01_02 (1u << 1) /* Rani initial visual suspicion (cyanide-like, unconfirmed) */
#define AF_CLUE_01_03 (1u << 2) /* Kiran car vial: abstract sedative/solvent misdirection */
#define AF_CLUE_01_04 (1u << 3) /* Counter: Girl ordered & asked Boy 1 to carry tray */
#define AF_CLUE_01_05 (1u << 4) /* Entrance/window: Rain outside, Girl completely dry */
#define AF_CLUE_01_06 (1u << 5) /* Wristwatch (DEC-03): Cafe counter token on watch clasp */
#define AF_CH1_ALL_CLUES_MASK 0x3Fu

typedef enum {
    AF_CH1_MODE_INTRO = 0,
    AF_CH1_MODE_EXPLORE,
    AF_CH1_MODE_DIALOGUE,
    AF_CH1_MODE_NOTEBOOK,
    AF_CH1_MODE_ACCUSE,
    AF_CH1_MODE_SOLVED
} af_ch1_mode_t;

typedef struct {
    uint8_t     id;
    uint8_t     px;        /* Hotspot interaction center X (world px) */
    uint8_t     py;        /* Hotspot interaction center Y (world px) */
    uint8_t     radius;    /* Interaction radius px */
    uint8_t     clue_bit;  /* Bit 0..5 in clues_discovered_mask */
    const char *label;     /* Short label shown near prompt */
    const char *speaker;   /* Dialogue box header */
    const char *line1;     /* Concise line (<= 26 chars for 30-col GBA box) */
    const char *line2;
} af_ch1_hotspot_t;

typedef struct {
    const char *id_str;    /* "CL-01-01" .. "CL-01-06" */
    const char *short_txt; /* <= 26 chars */
} af_ch1_clue_entry_t;

typedef struct {
    af_ch1_mode_t mode;
    uint8_t       hotspots_mask;      /* Bits 0..6 visited inspection areas */
    uint8_t       active_hotspot;     /* 0..6 during dialogue */
    uint8_t       dialogue_page;      /* 0..1 */
    uint8_t       suspect_cursor;     /* 0..3 in accuse screen */
    uint8_t       notebook_cursor;    /* 0..5 in notebook screen */
    uint8_t       last_feedback;      /* 0=none, 1=wrong, 2=reset_checkpoint, 3=solved */
    bool          solved;
    const char   *banner_speaker;
    const char   *banner_line1;
    const char   *banner_line2;
} af_ch1_state_t;

bool af_ch1_init(af_ch1_state_t *ch, af_story_state_t *story);
bool af_ch1_update(af_ch1_state_t *ch,
                   af_story_state_t *story,
                   af_player_t *arjun,
                   uint16_t keys_down,
                   uint16_t keys_held);

int32_t af_ch1_nearest_hotspot(int32_t px, int32_t py, int32_t max_dist);
uint8_t af_ch1_clues_found_count(const af_story_state_t *story);
uint8_t af_ch1_areas_inspected_count(const af_ch1_state_t *ch);

const uint8_t            *af_ch1_cafe_tiles(void);
const af_ch1_hotspot_t   *af_ch1_hotspots(void);
const af_ch1_clue_entry_t *af_ch1_clues(void);
const char               *af_ch1_suspect_name(uint8_t idx);

#endif /* ASHFALL_GAMEPLAY_CH1_H */
