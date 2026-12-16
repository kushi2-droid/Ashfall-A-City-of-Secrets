#ifndef ASHFALL_STORY_STATE_H
#define ASHFALL_STORY_STATE_H
#include "ashfall_types.h"

#define AF_MAX_CHAPTERS 20
#define AF_SAVE_MAGIC 0x41463232u /* "AF22" */

typedef struct {
    uint32_t magic;
    uint8_t current_chapter;          /* 1..20 */
    uint8_t mission_step;
    uint8_t var_accountability_ch4;   /* 0 or 1 (locked after Ch. 4) */
    uint8_t var_ally_trust_data;      /* 0, 1, or 2 (Ch. 9 + Ch. 16) */
    uint8_t var_rani_restraint_ch19;  /* 0 or 1 (locked in Ch. 19) */
    uint8_t var_ch20_armed;           /* 0 (Unarmed) or 1 (Armed) */
    uint8_t locked_flags;             /* Bitmask preventing illegal remutation */
    uint8_t wrong_deductions_ch;      /* 0..3 per chapter */
    uint32_t clues_discovered_mask;   /* Up to 32 tracked core clue flags */
    af_rescue_state_t port_rescue;    /* Decoupled from mansion combat outcome */
    uint16_t checksum;
} af_story_state_t;

#define AF_LOCK_CH4_ACC   (1u << 0)
#define AF_LOCK_CH9_MEERA (1u << 1)
#define AF_LOCK_CH16_DATA (1u << 2)
#define AF_LOCK_CH19_RANI (1u << 3)
#define AF_LOCK_CH19_GUN  (1u << 4)

void af_story_init(af_story_state_t *s);
bool af_story_set_ch4_accountability(af_story_state_t *s, uint8_t val);
bool af_story_record_ch9_meera_protected(af_story_state_t *s, bool protected_by_kiran);
bool af_story_record_ch16_backup_shared(af_story_state_t *s, bool shared_with_varun);
bool af_story_set_ch19_rani_restraint(af_story_state_t *s, uint8_t val);
bool af_story_set_ch20_armed(af_story_state_t *s, uint8_t armed);
bool af_story_dispatch_port_rescue(af_story_state_t *s);
uint16_t af_story_compute_checksum(const af_story_state_t *s);
bool af_story_validate_save(const af_story_state_t *s);

#endif /* ASHFALL_STORY_STATE_H */
