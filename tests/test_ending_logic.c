#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "ending_logic.h"

int main(void) {
    int total_cases = 0;
    int branch_a = 0, branch_b1 = 0, branch_b2 = 0;

    for (uint8_t acc = 0; acc <= 1; ++acc) {
        for (uint8_t trust = 0; trust <= 2; ++trust) {
            for (uint8_t rani = 0; rani <= 1; ++rani) {
                for (uint8_t armed = 0; armed <= 1; ++armed) {
                    af_story_state_t s;
                    af_story_init(&s);
                    assert(af_story_set_ch4_accountability(&s, acc));
                    assert(af_story_record_ch9_meera_protected(&s, trust >= 1));
                    assert(af_story_record_ch16_backup_shared(&s, trust == 2));
                    assert(af_story_set_ch19_rani_restraint(&s, rani));
                    assert(af_story_dispatch_port_rescue(&s));
                    assert(af_story_set_ch20_armed(&s, armed));
                    assert(af_story_validate_save(&s));

                    af_ending_outcome_t out = af_resolve_ch20_ending(&s);

                    /* Mandatory rescue continuity across ALL 24 combinations */
                    assert(out.children_rescued == true);

                    if (armed == 0) {
                        assert(out.ending == AF_ENDING_BRANCH_A_TWO_CUPS);
                        assert(out.krish_survives == false);
                        assert(out.arjun_survives == true);
                        branch_a++;
                    } else if ((acc + trust + rani) >= 3) {
                        assert(out.ending == AF_ENDING_BRANCH_B1_ARREST_ALIVE);
                        assert(out.krish_survives == true); /* Krish NEVER dies in B1 */
                        assert(out.arjun_survives == true);
                        /* Kiran and Varun have distinct operational roles */
                        assert(strcmp(out.kiran_location, out.varun_location) != 0);
                        branch_b1++;
                    } else {
                        assert(out.ending == AF_ENDING_BRANCH_B2_ARJUN_SACRIFICE);
                        assert(out.arjun_survives == false);
                        branch_b2++;
                    }
                    total_cases++;
                }
            }
        }
    }

    assert(total_cases == 24);
    assert(branch_a == 12);
    assert(branch_b1 == 4);
    assert(branch_b2 == 8);
    printf("[PASS] test_ending_logic: %d/24 combinations verified (A=%d, B1=%d, B2=%d); rescue=100%%.\n",
           total_cases, branch_a, branch_b1, branch_b2);
    return 0;
}
