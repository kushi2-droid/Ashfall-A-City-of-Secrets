# ASHFALL — GBA Technical Architecture & Reference Codebase (V2.2)

> **Source Document:** `docs/ASHFALLFinalMasterProductionBible (1).pdf` (Part VII — Actual GBA Technical Architecture, pages 48–49; Part VIII Skills 1–2 & engineering review rules, pages 50–51; Part X §2 — GBA Audio Hardware Budget, page 56; Part XI — Verified GBA C99 Reference Codebase & Automated Tests, pages 58–67).

---

## Part VII — Actual GBA Technical Architecture (`devkitARM` + `libgba`)

### ASHFALL V2.2 — GBA Technical Architecture (`devkitARM` + `libgba`)

#### 1. Toolchain Evaluation & Final Standard

- **Primary Library:** `libgba` (`devkitARM` standard) per V2.2 technical direction.
- **Evaluation of `libtonc` & `grit`:** `libtonc` offers convenient inline register helpers, but mixing `libtonc` and `libgba` headers causes duplicate macro/IRQ conflicts; therefore ASHFALL standardizes strictly on `libgba` for runtime code (`irqInit`, `VBlankIntrWait`, `scanKeys`, DMA/BG/OAM helpers). `grit` (offline build-time asset converter from `devkitPro`) is library-agnostic and retained strictly as an offline PNG-to-C-array converter.
- **Performance Baseline:** Stable **30 FPS** (`AF_VBLANKS_PER_FRAME = 2`, 33.3 ms budget per logic frame). 60 FPS is an optional post-profiling target only.

#### 2. Hardware Memory Budgets (Real GBA Limits)

| Memory Region | Capacity | Planned Allocation | Profiling Status |
|---|---|---|---|
| **IWRAM (32 KB)** | 32 KB | Fast fixed-point physics/camera (8 KB), IRQ/stack (4 KB), shadow OAM (1 KB), streaming ring state (3 KB), headroom (16 KB) | Needs hardware/mGBA profiling |
| **EWRAM (256 KB)** | 256 KB | Active district chunk cache (96 KB), NPC/traffic entity pools (32 KB), dialogue/notebook text buffer (48 KB), mission/evidence tables (32 KB), audio mixer buffer (48 KB) | Needs profiling |
| **VRAM (96 KB)** | 96 KB | BG charblocks (48 KB: BG0 ground, BG1 facades, BG2 roofs, BG3 UI font), BG screenblocks (16 KB), OBJ sprite tiles (32 KB) | Hard limit — zero overflow allowed |
| **OAM (128 Objects)** | 128 | Arjun (2–4), NPCs (24), vehicles (16), props/clues (24), UI cursors/icons (16), reserve (44) | Enforced via shadow `OBJ_ATTR` pool |
| **SRAM (32 KB)** | 32 KB | 3 save slots (`af_story_state_t` + checksum + chapter progress) + backup copy | Host checksum tested |

*(Note: The planned EWRAM allocation sums to 256 KB with 0 KB headroom; see `docs/CANON_DECISION_LOG.md` and `.agent/skills/gba-systems-engineer/scripts/budget_check.py`.)*

#### 3. Pseudo-3D Camera, World Streaming & Core Subsystems

- **Camera:** Behind-and-above angled perspective using pre-rendered 45°–60° Blender facades (BG1), subtle parallax rooftops (BG2 scrolled at ~1.12x BG0 ground), and depth-sorted OAM sprites.
- **Seamless City Streaming:** The 9 districts are partitioned into 16x16-tile (128x128 px) ROM chunks streamed into 32x32 VRAM screenblocks during VBlank as Arjun crosses chunk boundaries—delivering one continuous city with zero district loading screens.
- **Save & Story Flags:** `af_story_state_t` stores chapter ID, mission step, permanent choice locks (`locked_flags`), clue bitmasks, and a CRC-16 checksum validated on every load.

---

## Part X (Section 2) — GBA Audio Hardware Budget (`libgba` / Direct Sound + PSG) `[NEW PRODUCTION DETAIL]`

- **Playback Architecture:** 2 DMA Direct Sound channels (FIFO A/B) for streamed or tracker-mixed atmospheric percussion, bass, and sampled piano/strings at 13,379 Hz or 16,384 Hz (11–14% CPU budget max), paired with 4 hardware PSG channels (2 Pulse, 1 Wave, 1 Noise) for UI clicks, deduction board chimes, dialogue blips, and coastal rain/wind texture.
- **Looping & Adaptive Transitions:** Four core loop stems (Main Theme, Exploration Noir, Investigation Pulse, High-Stakes Confrontation) stored as compact tracker patterns (Maxmod / `.mod` or `.xm` converted offline) so ROM footprint remains well under 1.5 MB for the full soundtrack.

---

## Part VIII (Engineering Excerpt) — GBA & Graphics Specialist Profiles and Review Gates

*(Full Part VIII Multi-Agent Collaboration & Canon Protection Rules are recorded in `docs/STORY_BIBLE.md`; Skills 3, 4, and 5 reside in `docs/ASSET_PIPELINE.md`, `docs/CITY_GEOGRAPHY.md`, and `docs/QA_TEST_PLAN.md` respectively.)*

#### Change Review & Verification Gates (Part VIII §3)

- **Canon Conflicts:** If a technical or gameplay constraint collides with `[CONFIRMED CANON]` (e.g., Chapter 7 hospital sequence vs. warehouse proposal, or Krish's age 20 vs. 25), log both options in `docs/CANON_DECISION_LOG.md` as `[UNRESOLVED CANON DECISION]` and escalate to the creator. Never silently overwrite canon.
- **Code Reviews:** Every C module change must declare files modified, explicit C99 types, input validation, memory impact (EWRAM/IWRAM/VRAM), and exact verification commands.
- **Verification Gate:** Never claim a feature is `"built"` or `"tested"` without executing `make test` (host C99) and, once on a `devkitARM` workstation, `make rom` + mGBA inspection.

#### Skill 1 — GBA Systems Engineer

- **Primary Stack:** Pure C (C99), `devkitARM`, `libgba` (primary hardware library), Make, mGBA.
- **Hard Hardware Limits:** 240x160, ARM7TDMI 16.78 MHz (zero floating-point math in loops—use `int32_t` Q24.8 fixed-point), 256 KB EWRAM, 32 KB IWRAM, 96 KB VRAM, 128 OAM sprites.
- **Performance Target:** Stable **30 FPS baseline** (2 VBlanks per logic tick); 60 FPS only after hardware/mGBA profiling.
- **Responsibilities:** Boot/IRQ setup (`irqInit`, `irqEnable(IRQ_VBLANK)`), VBlank OAM/VRAM DMA transfers, SRAM save/load with checksums, story-flag bitfield persistence, and ROM compilation (`make rom`).
- **Constraints:** Never propose desktop-class allocations or mix `libtonc` into `libgba` modules without documented rationale. Never alter story canon.

#### Skill 2 — Pseudo-3D Graphics Engineer

- **Visual Direction:** Stylized behind-and-above camera following Arjun, using pre-rendered angled building facades (BG1), parallax rooftops (BG2 scrolling ~1.12x–1.15x BG0 ground), and depth-sorted OAM sprites (128 max).
- **Rendering Budget:** Maintain 30 FPS stability within 96 KB VRAM (BG charblocks + screenblocks + 32 KB OBJ VRAM) and 16x16-color 4bpp palette banks.
- **Collision & Depth:** Align visual ground footprint cleanly with fixed-point AABB tile collision grids so roofs occlude sprites realistically without visual clipping.
- **Constraints:** No real-time 3D polygon rasterization that breaks 30 FPS or exhausts IWRAM; all 3D Blender assets must be pre-rendered and converted offline.

---

## Part XI — Verified GBA C99 Reference Codebase & Automated Tests `[NEW PRODUCTION DETAIL]`

The complete modular C99 foundation below is verified in the Bible with `gcc -std=c99 -Wall -Wextra -Werror -pedantic` via `make test` (24/24 ending-state combinations passed; story-state validation and checksum integrity passed). The `make rom` target compiles against `devkitARM` + `libgba` once installed locally. *(Note: `src/main.c` in the workspace already includes `#include <gba_console.h>` for `consoleDemoInit()`.)*

### `Makefile`

```makefile
# ASHFALL V2.2 — Dual-Target Makefile (Host C99 Unit Tests + GBA libgba ROM)
PROJECT   := ashfall
BUILD_DIR := build
SRC_DIR   := src
INC_DIR   := include
TEST_DIR  := tests

HOST_CC     := gcc
HOST_CFLAGS := -std=c99 -Wall -Wextra -Werror -pedantic -I$(INC_DIR) -DASHFALL_HOST_BUILD

# devkitARM + libgba configuration (Stage 2+ on local devkitPro workstation)
DEVKITPRO   ?= /opt/devkitpro
DEVKITARM   ?= $(DEVKITPRO)/devkitARM
GBA_CC      := $(DEVKITARM)/bin/arm-none-eabi-gcc
GBA_OBJCOPY := $(DEVKITARM)/bin/arm-none-eabi-objcopy
GBA_FIX     := $(DEVKITPRO)/tools/bin/gbafix
GBA_CFLAGS  := -std=c99 -mthumb -mthumb-interwork -O2 -Wall -Wextra -I$(INC_DIR) -I$(DEVKITPRO)/libgba/include
GBA_LDFLAGS := -specs=gba.specs -mthumb -mthumb-interwork -L$(DEVKITPRO)/libgba/lib -lgba

LOGIC_SRCS := $(SRC_DIR)/story_state.c $(SRC_DIR)/ending_logic.c
GBA_SRCS   := $(SRC_DIR)/main.c $(LOGIC_SRCS)

.PHONY: all test rom clean

all: test

$(BUILD_DIR):
	@mkdir -p $(BUILD_DIR)

test: $(BUILD_DIR)
	$(HOST_CC) $(HOST_CFLAGS) $(LOGIC_SRCS) $(TEST_DIR)/test_ending_logic.c -o $(BUILD_DIR)/test_ending_logic
	$(HOST_CC) $(HOST_CFLAGS) $(LOGIC_SRCS) $(TEST_DIR)/test_story_state.c -o $(BUILD_DIR)/test_story_state
	./$(BUILD_DIR)/test_ending_logic
	./$(BUILD_DIR)/test_story_state

rom: $(BUILD_DIR)
	@command -v $(GBA_CC) >/dev/null 2>&1 || { echo "ERROR: devkitARM not found at $(GBA_CC). Install devkitPro + libgba first."; exit 1; }
	$(GBA_CC) $(GBA_CFLAGS) $(GBA_SRCS) -o $(BUILD_DIR)/$(PROJECT).elf $(GBA_LDFLAGS)
	$(GBA_OBJCOPY) -O binary $(BUILD_DIR)/$(PROJECT).elf $(BUILD_DIR)/$(PROJECT).gba
	$(GBA_FIX) $(BUILD_DIR)/$(PROJECT).gba -tASHFALL -cAFLE -m00

clean:
	rm -rf $(BUILD_DIR)/*
```

### `include/ashfall_types.h`

```c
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
```

### `include/story_state.h`

```c
#ifndef ASHFALL_STORY_STATE_H
#define ASHFALL_STORY_STATE_H

#include "ashfall_types.h"

#define AF_MAX_CHAPTERS 20
#define AF_SAVE_MAGIC   0x41463232u /* "AF22" */

typedef struct {
    uint32_t magic;
    uint8_t  current_chapter;          /* 1..20 */
    uint8_t  mission_step;
    uint8_t  var_accountability_ch4;   /* 0 or 1 (locked after Ch. 4) */
    uint8_t  var_ally_trust_data;      /* 0, 1, or 2 (Ch. 9 + Ch. 16) */
    uint8_t  var_rani_restraint_ch19;  /* 0 or 1 (locked in Ch. 19) */
    uint8_t  var_ch20_armed;           /* 0 (Unarmed) or 1 (Armed) */
    uint8_t  locked_flags;             /* Bitmask preventing illegal re-mutation */
    uint8_t  wrong_deductions_ch;      /* 0..3 per chapter */
    uint32_t clues_discovered_mask;    /* Up to 32 tracked core clue flags */
    af_rescue_state_t port_rescue;     /* Decoupled from mansion combat outcome */
    uint16_t checksum;
} af_story_state_t;

#define AF_LOCK_CH4_ACC   (1u << 0)
#define AF_LOCK_CH9_MEERA (1u << 1)
#define AF_LOCK_CH16_DATA (1u << 2)
#define AF_LOCK_CH19_RANI (1u << 3)
#define AF_LOCK_CH19_GUN  (1u << 4)

void     af_story_init(af_story_state_t *s);
bool     af_story_set_ch4_accountability(af_story_state_t *s, uint8_t val);
bool     af_story_record_ch9_meera_protected(af_story_state_t *s, bool protected_by_kiran);
bool     af_story_record_ch16_backup_shared(af_story_state_t *s, bool shared_with_varun);
bool     af_story_set_ch19_rani_restraint(af_story_state_t *s, uint8_t val);
bool     af_story_set_ch20_armed(af_story_state_t *s, uint8_t armed);
bool     af_story_dispatch_port_rescue(af_story_state_t *s);
uint16_t af_story_compute_checksum(const af_story_state_t *s);
bool     af_story_validate_save(const af_story_state_t *s);

#endif /* ASHFALL_STORY_STATE_H */
```

### `include/ending_logic.h`

```c
#ifndef ASHFALL_ENDING_LOGIC_H
#define ASHFALL_ENDING_LOGIC_H

#include "story_state.h"

typedef struct {
    af_ending_t ending;
    bool        krish_survives;
    bool        arjun_survives;
    bool        children_rescued;
    const char *kiran_location;
    const char *varun_location;
} af_ending_outcome_t;

af_ending_outcome_t af_resolve_ch20_ending(const af_story_state_t *s);

#endif /* ASHFALL_ENDING_LOGIC_H */
```

### `include/gba_platform.h`

```c
#ifndef ASHFALL_GBA_PLATFORM_H
#define ASHFALL_GBA_PLATFORM_H

#include <stdint.h>

#ifndef ASHFALL_HOST_BUILD
#include <gba.h>
#endif

/* Target 30 FPS baseline: wait 2 VBlanks per game logic step */
#define AF_TARGET_FPS        30
#define AF_VBLANKS_PER_FRAME 2

void     af_platform_init(void);
void     af_platform_wait_frame(void);
uint16_t af_platform_poll_keys(void);

#endif /* ASHFALL_GBA_PLATFORM_H */
```

### `src/story_state.c`

```c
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
    /* Dispatched in Ch. 19 BEFORE Arjun enters Krish's Estate — decoupled from Ch. 20 combat */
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
```

### `src/ending_logic.c`

```c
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
        /* Branch A — Unarmed: The Two Cups */
        out.ending = AF_ENDING_BRANCH_A_TWO_CUPS;
        out.krish_survives = false;
        out.arjun_survives = true;
        out.kiran_location = "Commercial Port (Rescue Raid)";
        out.varun_location = "Commercial Port (Comms & Archive)";
        return out;
    }

    /* Branch B — Armed: validate exact V2.1/V2.2 threshold (>= 3 -> B1, < 3 -> B2) */
    uint8_t score = (uint8_t)(s->var_accountability_ch4 +
                              s->var_ally_trust_data +
                              s->var_rani_restraint_ch19);
    if (score >= 3) {
        /* Branch B1 — Arrest Alive (Krish NEVER dies; Kiran & Varun never bilocate simultaneously) */
        out.ending = AF_ENDING_BRANCH_B1_ARREST_ALIVE;
        out.krish_survives = true;
        out.arjun_survives = true;
        out.kiran_location = "Krish's Estate (Arrest Squad) -> Post-Raid Port Debrief";
        out.varun_location = "Commercial Port (Tactical Raid & Evidence Lock) -> Estate Arrest Support";
    } else {
        /* Branch B2 — Arjun's Sacrifice */
        out.ending = AF_ENDING_BRANCH_B2_ARJUN_SACRIFICE;
        out.krish_survives = true;
        out.arjun_survives = false;
        out.kiran_location = "Commercial Port (Rescue Raid)";
        out.varun_location = "Commercial Port (Evidence Broadcast & Rescue)";
    }
    return out;
}
```

### `src/main.c`

```c
/* ASHFALL V2.2 — Minimal GBA Starter ROM (Stage 3 Target: devkitARM + libgba) */
#include "gba_platform.h"
#include "story_state.h"
#include "ending_logic.h"

#ifndef ASHFALL_HOST_BUILD
#include <stdio.h>

void af_platform_init(void) {
    irqInit();
    irqEnable(IRQ_VBLANK);
    consoleDemoInit();
}

void af_platform_wait_frame(void) {
    for (int i = 0; i < AF_VBLANKS_PER_FRAME; ++i) {
        VBlankIntrWait();
    }
}

uint16_t af_platform_poll_keys(void) {
    scanKeys();
    return keysDown();
}

int main(void) {
    af_story_state_t state;
    af_platform_init();
    af_story_init(&state);

    iprintf("\x1b[2;2HASHFALL V2.2 GBA FOUNDATION");
    iprintf("\x1b[4;2HTarget: 30 FPS | libgba | C99");
    iprintf("\x1b[6;2HChapter: %d / %d", state.current_chapter, AF_MAX_CHAPTERS);
    iprintf("\x1b[8;2HPress A to toggle Test Flag");

    uint32_t frame_counter = 0;
    while (1) {
        af_platform_wait_frame();
        uint16_t down = af_platform_poll_keys();
        if (down & KEY_A) {
            iprintf("\x1b[10;2HInput OK (Frame %lu) ", (unsigned long)frame_counter);
        }
        frame_counter++;
    }
    return 0;
}
#endif
```

### `tests/test_ending_logic.c`

```c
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
                        /* Verify Kiran and Varun have distinct initial operational roles */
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
```

### `tests/test_story_state.c`

```c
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
```
