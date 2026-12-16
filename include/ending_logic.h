#ifndef ASHFALL_ENDING_LOGIC_H
#define ASHFALL_ENDING_LOGIC_H
#include "story_state.h"

typedef struct {
    af_ending_t ending;
    bool krish_survives;
    bool arjun_survives;
    bool children_rescued;
    const char *kiran_location;
    const char *varun_location;
} af_ending_outcome_t;

af_ending_outcome_t af_resolve_ch20_ending(const af_story_state_t *s);

#endif /* ASHFALL_ENDING_LOGIC_H */
