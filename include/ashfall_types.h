#ifndef ASHFALL_TYPES_H
#define ASHFALL_TYPES_H
#include <stdint.h>
#include <stdbool.h>

/* Fixed-point Q24.8 coordinate type (no floating-point math in GBA loops) */
typedef int32_t af_fixed_t;
#define AF_FIXED_SHIFT 8
#define AF_INT_TO_FIXED(x) ((af_fixed_t)((x) << AF_FIXED_SHIFT))
#define AF_FIXED_TO_INT(x) ((int32_t)((x) >> AF_FIXED_SHIFT))

typedef enum {
    AF_DISTRICT_DOWNTOWN = 0,
    AF_DISTRICT_OLD_ASHFALL,
    AF_DISTRICT_RESIDENTIAL,
    AF_DISTRICT_KRISH_ESTATE,
    AF_DISTRICT_INDUSTRIAL,
    AF_DISTRICT_COMMERCIAL_PORT,
    AF_DISTRICT_BEACH,
    AF_DISTRICT_HOSPITAL,
    AF_DISTRICT_AIRPORT,
    AF_DISTRICT_COUNT
} af_district_t;

typedef enum {
    AF_ENDING_NONE = 0,
    AF_ENDING_BRANCH_A_TWO_CUPS,
    AF_ENDING_BRANCH_B1_ARREST_ALIVE,
    AF_ENDING_BRANCH_B2_ARJUN_SACRIFICE
} af_ending_t;

typedef enum {
    AF_RESCUE_PENDING = 0,
    AF_RESCUE_DISPATCHED_BY_KIRAN_VARUN,
    AF_RESCUE_COMPLETED
} af_rescue_state_t;

#endif /* ASHFALL_TYPES_H */
