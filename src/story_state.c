#include "story_state.h"
#include <stddef.h>
#include <string.h>

static uint16_t calc_crc16_simple(const uint8_t *data, size_t len) {
    uint16_t sum = 0xA55Au;
    for (size_t i = 0; i < len; ++i) {
        sum = (uint16_t)((sum << 5) ^ (sum >> 11) ^ data[i]);
    }
    return sum;
}

uint16_t af_story_compute_checksum(const af_story_state_t *s) {
    if (!s) return 0;
    size_t payload_len = offsetof(af_story_state_t, checksum);
    return calc_crc16_simple((const uint8_t *)s, payload_len);
}

void af_story_init(af_story_state_t *s) {
    if (!s) return;
    memset(s, 0, sizeof(*s));
    s->magic = AF_SAVE_MAGIC;
    s->current_chapter = 1;
    s->port_rescue = AF_RESCUE_PENDING;
    s->checksum = af_story_compute_checksum(s);
}

bool af_story_set_ch4_accountability(af_story_state_t *s, uint8_t val) {
    if (!s || val > 1 || (s->locked_flags & AF_LOCK_CH4_ACC)) return false;
    s->var_accountability_ch4 = val;
    s->locked_flags |= AF_LOCK_CH4_ACC;
    s->checksum = af_story_compute_checksum(s);
    return true;
}

bool af_story_record_ch9_meera_protected(af_story_state_t *s, bool protected_by_kiran) {
    if (!s || (s->locked_flags & AF_LOCK_CH9_MEERA)) return false;
    if (protected_by_kiran && s->var_ally_trust_data < 2) {
        s->var_ally_trust_data++;
    }
    s->locked_flags |= AF_LOCK_CH9_MEERA;
    s->checksum = af_story_compute_checksum(s);
    return true;
}

bool af_story_record_ch16_backup_shared(af_story_state_t *s, bool shared_with_varun) {
    if (!s || (s->locked_flags & AF_LOCK_CH16_DATA)) return false;
    if (shared_with_varun && s->var_ally_trust_data < 2) {
        s->var_ally_trust_data++;
    }
    s->locked_flags |= AF_LOCK_CH16_DATA;
    s->checksum = af_story_compute_checksum(s);
    return true;
}

bool af_story_set_ch19_rani_restraint(af_story_state_t *s, uint8_t val) {
    if (!s || val > 1 || (s->locked_flags & AF_LOCK_CH19_RANI)) return false;
    s->var_rani_restraint_ch19 = val;
    s->locked_flags |= AF_LOCK_CH19_RANI;
    s->checksum = af_story_compute_checksum(s);
    return true;
}

bool af_story_set_ch20_armed(af_story_state_t *s, uint8_t armed) {
    if (!s || armed > 1 || (s->locked_flags & AF_LOCK_CH19_GUN)) return false;
    s->var_ch20_armed = armed;
    s->locked_flags |= AF_LOCK_CH19_GUN;
    s->checksum = af_story_compute_checksum(s);
    return true;
}

bool af_story_dispatch_port_rescue(af_story_state_t *s) {
    if (!s) return false;
    /* Dispatched in Ch. 19 BEFORE Arjun enters Krish's Estate - decoupled from Ch. 20 combat */
    s->port_rescue = AF_RESCUE_DISPATCHED_BY_KIRAN_VARUN;
    s->checksum = af_story_compute_checksum(s);
    return true;
}

bool af_story_validate_save(const af_story_state_t *s) {
    if (!s) return false;
    if (s->magic != AF_SAVE_MAGIC) return false;
    if (s->current_chapter < 1 || s->current_chapter > AF_MAX_CHAPTERS) return false;
    if (s->var_accountability_ch4 > 1) return false;
    if (s->var_ally_trust_data > 2) return false;
    if (s->var_rani_restraint_ch19 > 1) return false;
    if (s->var_ch20_armed > 1) return false;
    return s->checksum == af_story_compute_checksum(s);
}
