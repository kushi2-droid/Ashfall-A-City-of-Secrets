#include "ending_logic.h"
#include <stddef.h>

af_ending_outcome_t af_resolve_ch20_ending(const af_story_state_t *s) {
    af_ending_outcome_t out;
    out.ending = AF_ENDING_NONE;
    out.krish_survives = false;
    out.arjun_survives = false;
    /* Mandatory rescue continuity: once Ch. 19 dispatch is sent, port rescue succeeds in ALL branches */
    out.children_rescued = (s != NULL && s->port_rescue != AF_RESCUE_PENDING);
    out.kiran_location = "Commercial Port";
    out.varun_location = "Commercial Port";

    if (!s) {
        return out;
    }

    if (s->var_ch20_armed == 0) {
        /* Branch A - Unarmed: The Two Cups */
        out.ending = AF_ENDING_BRANCH_A_TWO_CUPS;
        out.krish_survives = false;
        out.arjun_survives = true;
        out.kiran_location = "Commercial Port (Rescue Raid)";
        out.varun_location = "Commercial Port (Comms & Archive)";
        return out;
    }

    /* Branch B - Armed: exact threshold (>= 3 -> B1, < 3 -> B2) */
    uint8_t score = (uint8_t)(s->var_accountability_ch4 +
                              s->var_ally_trust_data +
                              s->var_rani_restraint_ch19);
    if (score >= 3) {
        /* Branch B1 - Arrest Alive (Krish NEVER dies; Kiran & Varun never bilocate) */
        out.ending = AF_ENDING_BRANCH_B1_ARREST_ALIVE;
        out.krish_survives = true;
        out.arjun_survives = true;
        out.kiran_location = "Krish's Estate (Arrest Squad) -> Post-Raid Port Debrief";
        out.varun_location = "Commercial Port (Tactical Raid & Evidence Lock) -> Estate Arrest Support";
    } else {
        /* Branch B2 - Arjun's Sacrifice */
        out.ending = AF_ENDING_BRANCH_B2_ARJUN_SACRIFICE;
        out.krish_survives = true;
        out.arjun_survives = false;
        out.kiran_location = "Commercial Port (Rescue Raid)";
        out.varun_location = "Commercial Port (Evidence Broadcast & Rescue)";
    }
    return out;
}
