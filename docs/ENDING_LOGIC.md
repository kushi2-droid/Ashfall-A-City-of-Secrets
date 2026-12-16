# ASHFALL — Chapter 20 Ending Logic & Rescue Continuity (V2.2)

> **Source Document:** `docs/ASHFALLFinalMasterProductionBible (1).pdf` (Part VI — Chapter 20 Ending Logic & Verified Automated Test Results, page 47; plus reference implementation details in Part XI, pages 58–67).

---

## Part VI — Chapter 20 Ending Logic & Verified Automated Test Results

### ASHFALL — Ending Logic & Rescue Continuity (V2.2)

- **Variables:**
  - `VAR_ACCOUNTABILITY_CH4` (`0..1`) — locked after Chapter 4 (`AF_LOCK_CH4_ACC`)
  - `VAR_ALLY_TRUST_DATA` (`0..2`) — Chapter 9 Meera protection via Kiran (`+1`, `AF_LOCK_CH9_MEERA`) + Chapter 16 full backup shared with Varun (`+1`, `AF_LOCK_CH16_DATA`)
  - `VAR_RANI_RESTRAINT_CH19` (`0..1`) — locked in Chapter 19 (`AF_LOCK_CH19_RANI`)
  - `VAR_CH20_ARMED` (`0..1`) — `0` (Unarmed) or `1` (Armed), chosen and locked in Chapter 19 (`AF_LOCK_CH19_GUN`)
- **Rules:**
  - `ARMED == 0` -> **Branch A (Two Cups)** (`AF_ENDING_BRANCH_A_TWO_CUPS`)
  - `ARMED == 1` & `sum >= 3` -> **Branch B1 (Arrest Alive; Krish NEVER dies)** (`AF_ENDING_BRANCH_B1_ARREST_ALIVE`)
  - `ARMED == 1` & `sum < 3` -> **Branch B2 (Arjun's Sacrifice)** (`AF_ENDING_BRANCH_B2_ARJUN_SACRIFICE`)
  - Where `sum = VAR_ACCOUNTABILITY_CH4 + VAR_ALLY_TRUST_DATA + VAR_RANI_RESTRAINT_CH19` (`0..4`).
- **No Bilocation Rule:** In **B1**, Kiran leads the Estate arrest squad while Varun coordinates the Commercial Port rescue raid via pre-arranged Chapter 19 dispatch before converging post-raid. **Children are rescued in 100% of all 24 combinations** (verified by `tests/test_ending_logic.c`).
- **Child Rescue Continuity (`DEC-06`):** `af_story_dispatch_port_rescue` runs in Chapter 19 *before* Arjun enters Krish's Estate (`AF_RESCUE_DISPATCHED_BY_KIRAN_VARUN`), decoupling port rescue from mansion combat outcomes. Aarav (age 8) is rescued and reunited with his family across 100% of ending states.

### Automated C99 Verification Results (Executed via `make test` in Bible Part VI)

Compiled with `gcc -std=c99 -Wall -Wextra -Werror -pedantic` against `src/story_state.c`, `src/ending_logic.c`, `tests/test_ending_logic.c`, and `tests/test_story_state.c`:

- **Ending Matrix Test (`test_ending_logic`):** `[PASS]` **24/24 combinations verified** (**Branch A = 12, Branch B1 = 4, Branch B2 = 8**); **mandatory child rescue = 100%**.
- **State Integrity Test (`test_story_state`):** `[PASS]` out-of-range input rejection, one-time permanent lock bitmasks, and CRC-16 save checksum validation verified.
- **No-Bilocation Rule Verified:** In Outcome **B1**, Kiran leads the Estate arrest squad while Varun coordinates the Commercial Port rescue raid via pre-arranged Chapter 19 dispatch, ensuring neither character occupies two locations simultaneously.

---

## Reference Outcome Mapping (from Part XI `src/ending_logic.c`)

| Outcome | `ending` Enum | `krish_survives` | `arjun_survives` | `children_rescued` | `kiran_location` | `varun_location` |
|---|---|---|---|---|---|---|
| **Branch A** (`var_ch20_armed == 0`) | `AF_ENDING_BRANCH_A_TWO_CUPS` | `false` *(Krish dies — `[CONFIRMED CANON]` creator ruling 2026-12-15)* | `true` | `true` (when `port_rescue != AF_RESCUE_PENDING`) | `"Commercial Port (Rescue Raid)"` | `"Commercial Port (Comms & Archive)"` |
| **Branch B1** (`var_ch20_armed == 1`, `score >= 3`) | `AF_ENDING_BRANCH_B1_ARREST_ALIVE` | `true` (Krish NEVER dies in B1) | `true` | `true` (when `port_rescue != AF_RESCUE_PENDING`) | `"Krish's Estate (Arrest Squad) -> Post-Raid Port Debrief"` | `"Commercial Port (Tactical Raid & Evidence Lock) -> Estate Arrest Support"` |
| **Branch B2** (`var_ch20_armed == 1`, `score < 3`) | `AF_ENDING_BRANCH_B2_ARJUN_SACRIFICE` | `true` | `false` | `true` (when `port_rescue != AF_RESCUE_PENDING`) | `"Commercial Port (Rescue Raid)"` | `"Commercial Port (Evidence Broadcast & Rescue)"` |

### Complete 24-Combination Truth Table

| `VAR_ACCOUNTABILITY_CH4` | `VAR_ALLY_TRUST_DATA` | `VAR_RANI_RESTRAINT_CH19` | `sum` | `VAR_CH20_ARMED` | Ending | Children Rescued |
|---:|---:|---:|---:|---:|---|---|
| 0 | 0 | 0 | 0 | 0 | Branch A (Two Cups) | Yes |
| 0 | 0 | 0 | 0 | 1 | Branch B2 (Arjun's Sacrifice) | Yes |
| 0 | 0 | 1 | 1 | 0 | Branch A (Two Cups) | Yes |
| 0 | 0 | 1 | 1 | 1 | Branch B2 (Arjun's Sacrifice) | Yes |
| 0 | 1 | 0 | 1 | 0 | Branch A (Two Cups) | Yes |
| 0 | 1 | 0 | 1 | 1 | Branch B2 (Arjun's Sacrifice) | Yes |
| 0 | 1 | 1 | 2 | 0 | Branch A (Two Cups) | Yes |
| 0 | 1 | 1 | 2 | 1 | Branch B2 (Arjun's Sacrifice) | Yes |
| 0 | 2 | 0 | 2 | 0 | Branch A (Two Cups) | Yes |
| 0 | 2 | 0 | 2 | 1 | Branch B2 (Arjun's Sacrifice) | Yes |
| 0 | 2 | 1 | 3 | 0 | Branch A (Two Cups) | Yes |
| 0 | 2 | 1 | 3 | 1 | **Branch B1 (Arrest Alive)** | Yes |
| 1 | 0 | 0 | 1 | 0 | Branch A (Two Cups) | Yes |
| 1 | 0 | 0 | 1 | 1 | Branch B2 (Arjun's Sacrifice) | Yes |
| 1 | 0 | 1 | 2 | 0 | Branch A (Two Cups) | Yes |
| 1 | 0 | 1 | 2 | 1 | Branch B2 (Arjun's Sacrifice) | Yes |
| 1 | 1 | 0 | 2 | 0 | Branch A (Two Cups) | Yes |
| 1 | 1 | 0 | 2 | 1 | Branch B2 (Arjun's Sacrifice) | Yes |
| 1 | 1 | 1 | 3 | 0 | Branch A (Two Cups) | Yes |
| 1 | 1 | 1 | 3 | 1 | **Branch B1 (Arrest Alive)** | Yes |
| 1 | 2 | 0 | 3 | 0 | Branch A (Two Cups) | Yes |
| 1 | 2 | 0 | 3 | 1 | **Branch B1 (Arrest Alive)** | Yes |
| 1 | 2 | 1 | 4 | 0 | Branch A (Two Cups) | Yes |
| 1 | 2 | 1 | 4 | 1 | **Branch B1 (Arrest Alive)** | Yes |
