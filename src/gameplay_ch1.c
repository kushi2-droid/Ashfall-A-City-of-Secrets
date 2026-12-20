#include "gameplay_ch1.h"
#include <stddef.h>
#include <string.h>

/*
 * Chapter 1 — The Last Cup (DEC-03 canon-locked):
 *   7 inspection areas (locations/witnesses) vs. 6 core evidence entries (CL-01-01..06).
 *   Poisoning/sedative mechanics remain strictly abstract & non-operational.
 *   2 wrong deductions allowed; 3rd resets to Deduction Checkpoint (clues preserved).
 *   Correct culprit: Girl (25) — index 0. Ending beat: Arjun says "Gotcha."
 */
static const af_ch1_hotspot_t s_ch1_hotspots[AF_CH1_HOTSPOT_COUNT] = {
    { 0, 120,  90, 26, 0, "VICTIM TABLE", "ARJUN",
      "3 DRINKS FOR 4 PEOPLE:", "1 COFFEE, 2 SODAS." },
    { 1,  84,  86, 22, 1, "BODY / RANI", "RANI",
      "LOOKS LIKE CYANIDE...", "UNCONFIRMED HUNCH ONLY." },
    { 2,  46, 122, 24, 2, "KIRAN / CAR", "KIRAN",
      "STILL SOLVING? FOUND", "SLEEPING PILLS IN CAR." },
    { 3, 120,  46, 26, 3, "CAFE COUNTER", "BOY 1",
      "GIRL ORDERED, SENT ME", "WITH TRAY. WENT AWAY." },
    { 4, 204, 118, 24, 4, "DOOR / RAIN", "ARJUN",
      "POURING RAIN OUTSIDE,", "YET GIRL IS BONE DRY." },
    { 5, 160,  86, 22, 5, "WRISTWATCH", "ARJUN",
      "CAFE COUNTER TOKEN", "CAUGHT ON WATCH CLASP." },
    { 6, 194,  58, 24, 3, "BOY 2 / STAFF", "BOY 2",
      "BLAMES COFFEE MAKER.", "NO PROOF SHE DID IT." }
};

static const af_ch1_clue_entry_t s_ch1_clues[AF_CH1_CLUE_COUNT] = {
    { "CL-01-01", "3 DRINKS / 4 PEOPLE" },
    { "CL-01-02", "RANI: CYANIDE HUNCH" },
    { "CL-01-03", "CAR VIAL: MISDIRECT" },
    { "CL-01-04", "GIRL->BOY1 TRAY SWAP" },
    { "CL-01-05", "GIRL DRY IN HEAVY RAIN" },
    { "CL-01-06", "TOKEN ON WATCH CLASP" }
};

static const char *const s_suspects[AF_CH1_SUSPECT_COUNT] = {
    "GIRL (25)",
    "BOY 1 (25)",
    "BOY 2 (26)",
    "COFFEE MAKER (24)"
};

/* 30x20 Downtown Cafe interior tilemap (0=floor, 1=wall, 2=pillar/table/counter, 3=carpet/rug) */
#define F AF_TILE_FLOOR
#define W AF_TILE_WALL
#define P AF_TILE_PILLAR
#define C AF_TILE_CARPET

static const uint8_t s_cafe_map[AF_CH1_MAP_W * AF_CH1_MAP_H] = {
/*00*/ W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,
/*01*/ W,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,W,
/*02*/ W,F,F,F,F,F,F,P,P,P,P,P,P,P,P,P,P,P,P,P,F,F,F,F,F,F,F,F,F,W,
/*03*/ W,F,F,F,F,F,F,P,P,P,P,P,P,P,P,P,P,P,P,P,F,F,F,F,F,F,F,F,F,W,
/*04*/ W,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,W,
/*05*/ W,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,W,
/*06*/ W,F,F,F,F,F,F,F,F,F,F,F,C,C,C,C,C,C,F,F,F,F,F,F,F,F,F,F,F,W,
/*07*/ W,F,F,F,F,F,F,F,F,F,F,F,C,P,P,P,P,C,F,F,F,F,F,F,P,P,F,F,F,W,
/*08*/ W,F,F,P,P,F,F,F,F,F,F,F,C,P,P,P,P,C,F,F,F,F,F,F,P,P,F,F,F,W,
/*09*/ W,F,F,P,P,F,F,F,F,F,F,F,C,C,C,C,C,C,F,F,F,F,F,F,F,F,F,F,F,W,
/*10*/ W,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,W,
/*11*/ W,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,W,
/*12*/ W,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,W,
/*13*/ W,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,C,C,C,F,F,W,
/*14*/ W,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,C,C,C,F,F,W,
/*15*/ W,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,F,W,
/*16*/ W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,C,C,C,W,W,W,
/*17*/ W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,
/*18*/ W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,
/*19*/ W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W
};

static int32_t abs_i32(int32_t v) {
    return (v >= 0) ? v : -v;
}

bool af_ch1_init(af_ch1_state_t *ch, af_story_state_t *story) {
    if (!ch || !story) {
        return false;
    }
    memset(ch, 0, sizeof(*ch));
    ch->mode           = AF_CH1_MODE_INTRO;
    ch->banner_speaker = "CH.1 THE LAST CUP";
    ch->banner_line1   = "MAN COLLAPSES IN CAFE.";
    ch->banner_line2   = "A:EXAM R:CLUES B:ACCUSE";
    ch->solved         = (story->current_chapter > 1u);
    return true;
}

int32_t af_ch1_nearest_hotspot(int32_t px, int32_t py, int32_t max_dist) {
    int32_t best = -1;
    int32_t best_d = max_dist + 1;
    for (int32_t i = 0; i < AF_CH1_HOTSPOT_COUNT; ++i) {
        int32_t dx = abs_i32(px - (int32_t)s_ch1_hotspots[i].px);
        int32_t dy = abs_i32(py - (int32_t)s_ch1_hotspots[i].py);
        int32_t d = (dx > dy) ? dx : dy;
        int32_t lim = (max_dist > 0) ? max_dist : (int32_t)s_ch1_hotspots[i].radius;
        if (d <= lim && d < best_d) {
            best_d = d;
            best = i;
        }
    }
    return best;
}

uint8_t af_ch1_clues_found_count(const af_story_state_t *story) {
    if (!story) return 0u;
    uint8_t n = 0u;
    for (uint8_t i = 0u; i < AF_CH1_CLUE_COUNT; ++i) {
        if (story->clues_discovered_mask & (1u << i)) {
            n++;
        }
    }
    return n;
}

uint8_t af_ch1_areas_inspected_count(const af_ch1_state_t *ch) {
    if (!ch) return 0u;
    uint8_t n = 0u;
    for (uint8_t i = 0u; i < AF_CH1_HOTSPOT_COUNT; ++i) {
        if (ch->hotspots_mask & (1u << i)) {
            n++;
        }
    }
    return n;
}

static void record_clue(af_story_state_t *story, uint8_t bit) {
    if (!story || bit >= AF_CH1_CLUE_COUNT) {
        return;
    }
    story->clues_discovered_mask |= (1u << bit);
    story->checksum = af_story_compute_checksum(story);
}

bool af_ch1_update(af_ch1_state_t *ch,
                   af_story_state_t *story,
                   af_player_t *arjun,
                   uint16_t keys_down,
                   uint16_t keys_held) {
    if (!ch || !story || !arjun) {
        return false;
    }

    af_tilemap_t map;
    af_tilemap_init(&map, AF_CH1_MAP_W, AF_CH1_MAP_H, s_cafe_map);

    switch (ch->mode) {
    case AF_CH1_MODE_INTRO:
        if (keys_down & (AF_INPUT_A | AF_INPUT_START | AF_INPUT_B)) {
            ch->mode = AF_CH1_MODE_EXPLORE;
        }
        return true;

    case AF_CH1_MODE_EXPLORE:
        af_player_move(arjun, &map, keys_held);
        if (keys_down & AF_INPUT_R) {
            ch->mode = AF_CH1_MODE_NOTEBOOK;
            return true;
        }
        if (keys_down & AF_INPUT_B) {
            if (af_ch1_clues_found_count(story) >= 3u) {
                ch->mode           = AF_CH1_MODE_ACCUSE;
                ch->last_feedback  = 0u;
                ch->banner_speaker = "DEDUCTION CHECKPOINT";
                ch->banner_line1   = s_suspects[ch->suspect_cursor];
                ch->banner_line2   = "U/D:PICK A:ACCUSE B:BACK";
            } else {
                ch->mode           = AF_CH1_MODE_DIALOGUE;
                ch->banner_speaker = "ARJUN";
                ch->banner_line1   = "NEED 3+ CLUES FIRST.";
                ch->banner_line2   = "INSPECT CAFE HOTSPOTS.";
            }
            return true;
        }
        if (keys_down & AF_INPUT_A) {
            int32_t cx = AF_FIXED_TO_INT(arjun->x) + arjun->w / 2;
            int32_t cy = AF_FIXED_TO_INT(arjun->y) + arjun->h / 2;
            int32_t hs = af_ch1_nearest_hotspot(cx, cy, 0);
            if (hs >= 0) {
                const af_ch1_hotspot_t *h = &s_ch1_hotspots[hs];
                ch->active_hotspot = (uint8_t)hs;
                ch->hotspots_mask |= (uint8_t)(1u << (uint8_t)hs);
                record_clue(story, h->clue_bit);
                ch->mode           = AF_CH1_MODE_DIALOGUE;
                ch->banner_speaker = h->speaker;
                ch->banner_line1   = h->line1;
                ch->banner_line2   = h->line2;
            }
        }
        return true;

    case AF_CH1_MODE_DIALOGUE:
        if (keys_down & (AF_INPUT_A | AF_INPUT_B | AF_INPUT_START)) {
            ch->mode = ch->solved ? AF_CH1_MODE_SOLVED : AF_CH1_MODE_EXPLORE;
        }
        return true;

    case AF_CH1_MODE_NOTEBOOK:
        if (keys_down & AF_INPUT_UP) {
            ch->notebook_cursor = (uint8_t)((ch->notebook_cursor + AF_CH1_CLUE_COUNT - 1u) % AF_CH1_CLUE_COUNT);
        } else if (keys_down & AF_INPUT_DOWN) {
            ch->notebook_cursor = (uint8_t)((ch->notebook_cursor + 1u) % AF_CH1_CLUE_COUNT);
        } else if (keys_down & (AF_INPUT_R | AF_INPUT_B | AF_INPUT_A)) {
            ch->mode = AF_CH1_MODE_EXPLORE;
        }
        return true;

    case AF_CH1_MODE_ACCUSE:
        if (keys_down & AF_INPUT_UP) {
            ch->suspect_cursor = (uint8_t)((ch->suspect_cursor + AF_CH1_SUSPECT_COUNT - 1u) % AF_CH1_SUSPECT_COUNT);
            ch->banner_line1   = s_suspects[ch->suspect_cursor];
        } else if (keys_down & AF_INPUT_DOWN) {
            ch->suspect_cursor = (uint8_t)((ch->suspect_cursor + 1u) % AF_CH1_SUSPECT_COUNT);
            ch->banner_line1   = s_suspects[ch->suspect_cursor];
        } else if (keys_down & AF_INPUT_B) {
            ch->mode = AF_CH1_MODE_EXPLORE;
        } else if (keys_down & AF_INPUT_A) {
            if (ch->suspect_cursor == 0u) {
                /* DEC-03 locked culprit: Girl (25) */
                ch->solved         = true;
                ch->last_feedback  = 3u;
                story->wrong_deductions_ch = 0u;
                if (story->current_chapter < 2u) {
                    story->current_chapter = 2u;
                }
                story->checksum    = af_story_compute_checksum(story);
                ch->mode           = AF_CH1_MODE_DIALOGUE;
                ch->banner_speaker = "ARJUN";
                ch->banner_line1   = "GOTCHA. GIRL PLANTED VIAL";
                ch->banner_line2   = "WITH TOKEN ON HIS WATCH.";
            } else {
                story->wrong_deductions_ch++;
                if (story->wrong_deductions_ch > AF_CH1_MAX_WRONG) {
                    /* 3rd wrong deduction resets to Deduction Checkpoint (clues preserved!) */
                    story->wrong_deductions_ch = 0u;
                    ch->last_feedback  = 2u;
                    ch->banner_speaker = "CHECKPOINT RESET";
                    ch->banner_line1   = "3 WRONG GUESSES. RESET TO";
                    ch->banner_line2   = "DEDUCTION CHECKPOINT.";
                } else {
                    ch->last_feedback  = 1u;
                    ch->banner_speaker = "RANI";
                    ch->banner_line1   = "NO PROOF. CHECK DRY RAIN";
                    ch->banner_line2   = "CLUE & WATCH TOKEN AGAIN.";
                }
                story->checksum = af_story_compute_checksum(story);
                ch->mode = AF_CH1_MODE_DIALOGUE;
            }
        }
        return true;

    case AF_CH1_MODE_SOLVED:
        if (keys_down & (AF_INPUT_A | AF_INPUT_B | AF_INPUT_START)) {
            ch->mode = AF_CH1_MODE_EXPLORE;
        }
        return true;
    }

    return false;
}

const uint8_t *af_ch1_cafe_tiles(void) {
    return s_cafe_map;
}

const af_ch1_hotspot_t *af_ch1_hotspots(void) {
    return s_ch1_hotspots;
}

const af_ch1_clue_entry_t *af_ch1_clues(void) {
    return s_ch1_clues;
}

const char *af_ch1_suspect_name(uint8_t idx) {
    if (idx >= AF_CH1_SUSPECT_COUNT) {
        return "UNKNOWN";
    }
    return s_suspects[idx];
}
