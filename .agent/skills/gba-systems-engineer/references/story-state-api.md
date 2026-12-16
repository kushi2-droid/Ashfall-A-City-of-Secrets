# Story State API (reference)

```c
typedef struct {
    uint32_t magic;                 /* AF_SAVE_MAGIC 0x41463232 ("AF22") */
    uint8_t  current_chapter;       /* 1..20 */
    uint8_t  mission_step;
    uint8_t  var_accountability_ch4;   /* 0|1, locked after Ch. 4 */
    uint8_t  var_ally_trust_data;      /* 0..2 (Ch. 9 + Ch. 16) */
    uint8_t  var_rani_restraint_ch19;  /* 0|1, locked in Ch. 19 */
    uint8_t  var_ch20_armed;           /* 0|1 */
    uint8_t  locked_flags;             /* AF_LOCK_* bitmask */
    uint8_t  wrong_deductions_ch;      /* 0..3 per chapter */
    uint32_t clues_discovered_mask;    /* 32 core clue flags */
    af_rescue_state_t port_rescue;     /* decoupled from Ch. 20 combat */
    uint16_t checksum;                 /* must stay the last field */
} af_story_state_t;
```

Lock bits: `AF_LOCK_CH4_ACC` (bit 0), `AF_LOCK_CH9_MEERA` (1), `AF_LOCK_CH16_DATA` (2), `AF_LOCK_CH19_RANI` (3), `AF_LOCK_CH19_GUN` (4).

| Function | Rule |
|----------|------|
| `af_story_init` | `memset` to 0, set magic, chapter 1, checksum |
| `af_story_set_ch4_accountability(s, 0..1)` | one-time; rejects >1 or already locked |
| `af_story_record_ch9_meera_protected(s, bool)` | one-time; +1 trust only if protected via Kiran, cap 2 |
| `af_story_record_ch16_backup_shared(s, bool)` | one-time; +1 trust only if full backup shared, cap 2 |
| `af_story_set_ch19_rani_restraint(s, 0..1)` | one-time |
| `af_story_set_ch20_armed(s, 0..1)` | one-time, uses `AF_LOCK_CH19_GUN` (chosen in Ch. 19, consumed in Ch. 20) |
| `af_story_dispatch_port_rescue(s)` | Ch. 19, before the Estate; sets `AF_RESCUE_DISPATCHED_BY_KIRAN_VARUN` |
| `af_story_validate_save(s)` | magic, ranges, checksum |

Invariants: `checksum` is the last member (checksum covers everything before it via `offsetof`). Every mutator recomputes it. Every invalid or repeated call returns `false` and leaves state untouched.

Ending resolver: `af_resolve_ch20_ending(const af_story_state_t*)` returns ending, `krish_survives`, `arjun_survives`, `children_rescued`, and location strings for Kiran and Varun. `children_rescued` is true once the Ch. 19 dispatch has happened.

Note: `AF_LOCK_CH19_GUN` is the lock for `set_ch20_armed`; naming mismatches like this are intentional (the choice is made in Ch. 19). Do not "fix" the name without updating tests.
