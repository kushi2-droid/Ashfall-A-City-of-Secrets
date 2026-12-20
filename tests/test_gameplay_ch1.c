#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "gameplay_ch1.h"

int main(void) {
    af_story_state_t story;
    af_ch1_state_t   ch;
    af_player_t      arjun;

    af_story_init(&story);
    assert(af_ch1_init(&ch, &story));
    assert(af_player_init(&arjun, 114, 102, 12, 12, AF_INT_TO_FIXED(2)));
    assert(ch.mode == AF_CH1_MODE_INTRO);

    /* Dismiss intro into explore */
    assert(af_ch1_update(&ch, &story, &arjun, AF_INPUT_A, 0));
    assert(ch.mode == AF_CH1_MODE_EXPLORE);

    /* Cannot accuse with < 3 clues */
    assert(af_ch1_update(&ch, &story, &arjun, AF_INPUT_B, 0));
    assert(ch.mode == AF_CH1_MODE_DIALOGUE);
    assert(af_ch1_update(&ch, &story, &arjun, AF_INPUT_A, 0));
    assert(ch.mode == AF_CH1_MODE_EXPLORE);

    /* Inspect all 7 cafe hotspots -> all 6 core clues (CL-01-01..06) logged + valid checksum */
    const af_ch1_hotspot_t *hs = af_ch1_hotspots();
    for (int i = 0; i < AF_CH1_HOTSPOT_COUNT; ++i) {
        arjun.x = AF_INT_TO_FIXED((int32_t)hs[i].px - arjun.w / 2);
        arjun.y = AF_INT_TO_FIXED((int32_t)hs[i].py - arjun.h / 2);
        assert(af_ch1_update(&ch, &story, &arjun, AF_INPUT_A, 0));
        assert(ch.mode == AF_CH1_MODE_DIALOGUE);
        assert(af_ch1_update(&ch, &story, &arjun, AF_INPUT_A, 0));
        assert(ch.mode == AF_CH1_MODE_EXPLORE);
    }
    assert(af_ch1_areas_inspected_count(&ch) == AF_CH1_HOTSPOT_COUNT);
    assert(af_ch1_clues_found_count(&story) == AF_CH1_CLUE_COUNT);
    assert((story.clues_discovered_mask & AF_CH1_ALL_CLUES_MASK) == AF_CH1_ALL_CLUES_MASK);
    assert(af_story_validate_save(&story));

    /* Notebook toggle & cursor wrap */
    assert(af_ch1_update(&ch, &story, &arjun, AF_INPUT_R, 0));
    assert(ch.mode == AF_CH1_MODE_NOTEBOOK);
    assert(af_ch1_update(&ch, &story, &arjun, AF_INPUT_DOWN, 0));
    assert(ch.notebook_cursor == 1u);
    assert(af_ch1_update(&ch, &story, &arjun, AF_INPUT_R, 0));
    assert(ch.mode == AF_CH1_MODE_EXPLORE);

    /* 2 wrong deductions allowed; 3rd resets to Deduction Checkpoint (clues preserved!) */
    assert(af_ch1_update(&ch, &story, &arjun, AF_INPUT_B, 0));
    assert(ch.mode == AF_CH1_MODE_ACCUSE);
    assert(af_ch1_update(&ch, &story, &arjun, AF_INPUT_DOWN, 0)); /* Boy 1 */
    assert(af_ch1_update(&ch, &story, &arjun, AF_INPUT_A, 0));
    assert(story.wrong_deductions_ch == 1u && ch.last_feedback == 1u);
    assert(af_ch1_update(&ch, &story, &arjun, AF_INPUT_A, 0));

    assert(af_ch1_update(&ch, &story, &arjun, AF_INPUT_B, 0));
    assert(af_ch1_update(&ch, &story, &arjun, AF_INPUT_A, 0)); /* wrong #2 */
    assert(story.wrong_deductions_ch == 2u && ch.last_feedback == 1u);
    assert(af_ch1_update(&ch, &story, &arjun, AF_INPUT_A, 0));

    assert(af_ch1_update(&ch, &story, &arjun, AF_INPUT_B, 0));
    assert(af_ch1_update(&ch, &story, &arjun, AF_INPUT_A, 0)); /* wrong #3 -> checkpoint reset */
    assert(story.wrong_deductions_ch == 0u && ch.last_feedback == 2u);
    assert(af_ch1_clues_found_count(&story) == AF_CH1_CLUE_COUNT);
    assert(af_ch1_update(&ch, &story, &arjun, AF_INPUT_A, 0));

    /* Accuse true culprit: Girl (25) [index 0, DEC-03 locked] -> "Gotcha." & advance to Ch. 2 */
    assert(af_ch1_update(&ch, &story, &arjun, AF_INPUT_B, 0));
    assert(af_ch1_update(&ch, &story, &arjun, AF_INPUT_UP, 0));
    assert(ch.suspect_cursor == 0u);
    assert(af_ch1_update(&ch, &story, &arjun, AF_INPUT_A, 0));
    assert(ch.solved && ch.last_feedback == 3u);
    assert(strstr(ch.banner_line1, "GOTCHA") != NULL);
    assert(story.current_chapter == 2u);
    assert(af_story_validate_save(&story));

    /* Scene manager routes Title + L -> AF_SCENE_CH1_CAFE -> SELECT -> Title */
    af_scene_mgr_t mgr;
    af_scene_init(&mgr, AF_SCENE_TITLE);
    assert(af_scene_update(&mgr, AF_INPUT_L) == AF_SCENE_CH1_CAFE);
    assert(af_scene_update(&mgr, AF_INPUT_SELECT) == AF_SCENE_TITLE);

    /* Verify suspect names exclude disallowed non-canon character entries */
    for (int i = 0; i < AF_CH1_SUSPECT_COUNT; ++i) {
        assert(strstr(af_ch1_suspect_name((uint8_t)i), "DEV") == NULL);
    }

    printf("[PASS] test_gameplay_ch1: 7 cafe hotspots, CL-01-01..06, notebook, 3-strike checkpoint, DEC-03 Girl/'Gotcha.' & save checksum verified.\n");
    return 0;
}
