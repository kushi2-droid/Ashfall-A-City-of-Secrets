#include <assert.h>
#include <stdio.h>
#include "story_state.h"

int main(void) {
    af_story_state_t s;
    af_story_init(&s);
    assert(af_story_validate_save(&s));

    /* Reject out-of-range inputs */
    assert(!af_story_set_ch4_accountability(&s, 2));
    assert(!af_story_set_ch19_rani_restraint(&s, 9));
    assert(!af_story_set_ch20_armed(&s, 3));

    /* Enforce one-time permanent locking */
    assert(af_story_set_ch4_accountability(&s, 1));
    assert(!af_story_set_ch4_accountability(&s, 0));

    /* Detect SRAM tampering via checksum */
    s.var_ally_trust_data = 2;
    assert(!af_story_validate_save(&s));

    printf("[PASS] test_story_state: input validation, one-time locks, and checksum integrity verified.\n");
    return 0;
}
