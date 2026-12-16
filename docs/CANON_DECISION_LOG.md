# Canon Decision Log

All items below are imported from `.agent/skills/ashfall-canon-guardian/references/known-bible-conflicts.md` during Stage 1 without being resolved by the agent. Each awaits explicit creator confirmation (or confirmation of Part I lock precedence).

---

## Section A — Stale Text Inside the Production Bible (`known-bible-conflicts.md` §A)

*(Note: `.agent/skills/ashfall-canon-guardian/references/known-bible-conflicts.md` classifies §A items as leftover text from earlier drafts where Part I of the Master Production Bible outranks later text. Logged here as `[UNRESOLVED CANON DECISION]` with options so no silent edits are made without creator confirmation.)*

### [UNRESOLVED CANON DECISION] Rani's title (`DEC-07` vs. Part IX audit/QA text)
- Where it appears: `docs/STORY_BIBLE.md` (Part I `DEC-07`, Part III) vs. `docs/QA_TEST_PLAN.md` (Part IX QA Regression Checklist & Final V2.2 Production Audit Report)
- Option A (canon as written in Part I `DEC-07`): Lock Rani's exact title as **Surgeon** at Ashfall Hospital (`[CONFIRMED CANON — LOCKED]`) and update Part IX's audit table and QA checklist (removing `"Rani not hard-coded as 'surgeon'"` and `"demoted to [UNRESOLVED CANON DECISION]"`).
- Option B (conflicting Part IX text): Keep Rani's exact title `"surgeon"` demoted to unresolved and enforce QA check `"Rani not hard-coded as 'surgeon'"`.
- Why it matters: Part I locks `DEC-07` with zero open items, while Part IX still instructs QA to verify Rani is *not* hard-coded as surgeon.
- Needed from creator: pick A or B

### [UNRESOLVED CANON DECISION] Chapter 1 `"wristed coin"` (`DEC-03` vs. Part IV / Part V / Part IX text)
- Where it appears: `docs/STORY_BIBLE.md` (Part I `DEC-03` vs. Part IV Ch. 1), `docs/EVIDENCE_REGISTER.md` (Part V intro), `docs/QA_TEST_PLAN.md` (Part IX Audit Report)
- Option A (canon as written in Part I `DEC-03`): Lock `"wristed coin"` as a **café counter token caught on a watch clasp** (`[CONFIRMED CANON — LOCKED]`), treating the `[UNRESOLVED CANON DECISION]` / `[RECOMMENDED REVISION]` labels in Part IV Ch. 1, Part V, and Part IX as superseded draft text.
- Option B (conflicting Part IV / V / IX text): Keep `"wristed coin"` as an open `[UNRESOLVED CANON DECISION]` until redefined.
- Why it matters: `CL-01-06` and Chapter 1 scene art/props depend on whether the counter token is final canon.
- Needed from creator: pick A or B

### [UNRESOLVED CANON DECISION] Chapter 7 location (`DEC-05` vs. outline header & warehouse references)
- Where it appears: `docs/STORY_BIBLE.md` (Part I `DEC-05`, Part IV Ch. 7), `docs/MISSION_DESIGN.md` (Ch. 7 & Ch. 15 `"distinct from Ch. 7 warehouse"`), `docs/EVIDENCE_REGISTER.md` (`CL-07-01`: `"Leads Arjun to Commercial Port warehouse."`), `docs/CITY_GEOGRAPHY.md` (Commercial Port row: `"Port Warehouse (Ch. 7)"`)
- Option A (canon as written in Part I `DEC-05`): Lock Chapter 7 as **Commercial Port chase leading directly into Ashfall Hospital standoff** with a **hand injury**, treating the `"Commercial Port warehouse"` / shoulder-injury mentions in `CL-07-01`, `CL-15-01`, `CITY_GEOGRAPHY.md`, and the `"Downtown & Hospital"` outline header as superseded V2.1 rejected-proposal text.
- Option B (conflicting V2.1 warehouse text): Keep or relocate the Chapter 7 encounter to the Commercial Port warehouse with a shoulder injury.
- Why it matters: Determines Chapter 7 level geometry, cutscenes, Arjun's injury continuity, and `canon_lint.py` compliance.
- Needed from creator: pick A or B

### [UNRESOLVED CANON DECISION] Missing-children statistics (`DEC-02` vs. `CL-07-02`)
- Where it appears: `docs/STORY_BIBLE.md` (Part I `DEC-02`, Part IV Ch. 7), `docs/MISSION_DESIGN.md` (Ch. 7), vs. `docs/EVIDENCE_REGISTER.md` (`CL-07-02`)
- Option A (canon as written in Part I `DEC-02`): Lock **420 regional missing-children cases over 15 years / 18 charged** (`[CONFIRMED CANON — LOCKED]`) and drop the stale `(proposed)` tag in `CL-07-02`.
- Option B (conflicting `CL-07-02` tag): Keep `420 regional cases / 18 charged (proposed)` provisional.
- Why it matters: Chapter 7 archive dialogue and `CL-07-02` evidence UI text display this exact statistic.
- Needed from creator: pick A or B

### [UNRESOLVED CANON DECISION] Krish's historical arrival age (`DEC-01` vs. Part VIII escalation example)
- Where it appears: `docs/STORY_BIBLE.md` (Part I `DEC-01`, Part III), vs. `docs/TECHNICAL_ARCHITECTURE.md` (Part VIII §3 escalation example: `"Krish's age 20 vs. 25"`)
- Option A (canon as written in Part I `DEC-01`): Lock Krish arriving in Ashfall at **age 25** (+ 5 years infiltration = 30; + 30-year gap = **60 at game start**), treating Part VIII's `"age 20 vs. 25"` parenthetical solely as a historical escalation example.
- Option B (alternative arrival age): Reopen Krish's arrival age (`20` vs. `25`).
- Why it matters: Timeline consistency across Krish's 30-year takeover of John's network and `canon_lint.py` checks.
- Needed from creator: pick A or B

### [UNRESOLVED CANON DECISION] Chapter 2 relationship matrix `[UNRESOLVED]` cells (`DEC-04` vs. Part III table)
- Where it appears: `docs/STORY_BIBLE.md` (Part I `DEC-04`, Part III §4 prose vs. Part III §4 relationship matrix table)
- Option A (canon as written in Part I `DEC-04`): Treat `DEC-04` (Grandfather = Sio's father; Husband = Sio's spouse; Mother-in-law = Husband's mother) as superseding the `[UNRESOLVED]` cell markers on Husband and Grandfather in the Ch. 2 matrix table (subject to resolving the family-wording ambiguity below).
- Option B (conflicting Part III table): Keep Husband and Grandfather links `[UNRESOLVED]` as printed in the matrix.
- Why it matters: Part III §4 prints both the `DEC-04` lock paragraph and the older `[UNRESOLVED]` table cells immediately below it.
- Needed from creator: pick A or B

### [UNRESOLVED CANON DECISION] Audit summary open-item count (Part I `0 Open Items` vs. Part IX `8 explicit items`)
- Where it appears: `docs/STORY_BIBLE.md` (Part I §2 header `DEC-01 – DEC-08 — 0 Open Items`, Part XII), vs. `docs/QA_TEST_PLAN.md` (Part IX Final V2.2 Production Audit Report)
- Option A (canon as written in Part I): Part I (`0 Open Items` across `DEC-01..DEC-08`) supersedes Part IX's older V2.2 audit summary entry (`"8 explicit items logged (DEC-01 through DEC-08 in Part I)"` / `"8 unresolved items"`).
- Option B (conflicting Part IX audit summary): Keep Part IX's audit summary treating `DEC-01..DEC-08` as unresolved.
- Why it matters: Accurate Stage 1 sign-off tracking in QA audit documentation.
- Needed from creator: pick A or B

---

## Section B — Real Ambiguities (`known-bible-conflicts.md` §B)

### [CONFIRMED CANON — RESOLVED BY CREATOR (2026-12-15)] Chapter 2 family tree wording (`DEC-04` vs. Chapter 2 matrix)
- Where it appears: `docs/STORY_BIBLE.md` (Part I `DEC-04`, Part III §4 Ch. 2 Family Relationships Matrix), `docs/PROJECT_STATUS.md`
- Options considered:
  - Option A (`DEC-04` literal text): `Husband` is `Sio`'s spouse.
  - Option B (Ch. 2 matrix): `Husband` is `College Girl`'s spouse and `Mother-in-Law`'s son, with `Sio` as a male patriarch with an ex-wife.
- **Creator Resolution (`[CONFIRMED CANON]`, 2026-12-15):**
  1. **Sio** is the **father (dad)** of the **College Girl's husband** (`Husband` = Sio's son & College Girl's spouse, superseding `"Husband is Sio's spouse"` in `DEC-04`).
  2. **College Girl** is the biological daughter of **Sio's Ex-Wife**.
  3. **Mother-in-Law** is **Husband's mother** and **Sio's wife/spouse** (superseding `"Sio -> Father-in-law"` and `"Mother-in-Law -> Daughter-in-law (or household matron)"` in the Ch. 2 matrix).
  4. **Grandfather** remains **Sio's father (dad)** (`DEC-04`).

### [CONFIRMED CANON — RESOLVED BY CREATOR (2026-12-15)] Branch A's fate for Krish (`Two Cups` ending)
- Where it appears: `docs/STORY_BIBLE.md` (Part IV Ch. 20), `docs/MISSION_DESIGN.md` (Ch. 20), `docs/ENDING_LOGIC.md` (Part VI & Part XI `src/ending_logic.c`, `tests/test_ending_logic.c`), `docs/TECHNICAL_ARCHITECTURE.md` (Part XI), `docs/PROJECT_STATUS.md`
- Options considered:
  - Option A (reference C99 code behavior): `krish_survives = false` in Branch A (`AF_ENDING_BRANCH_A_TWO_CUPS`, `VAR_CH20_ARMED == 0`).
  - Option B (Bible prose only): Narrative text did not explicitly state whether Krish dies in Branch A.
- **Creator Resolution (`[CONFIRMED CANON]`, 2026-12-15):** **Krish dies in Branch A (*Two Cups*)**, matching `src/ending_logic.c` (`krish_survives = false`, `arjun_survives = true`, `children_rescued = true`).

### [UNRESOLVED CANON DECISION] Chapter 1 culprit poison mechanics (abstract non-operational boundary)
- Where it appears: `docs/STORY_BIBLE.md` (Part I `DEC-03`, Part IV Ch. 1), `docs/EVIDENCE_REGISTER.md` (`CL-01-03`)
- Option A (strictly abstract non-operational presentation): Keep `CL-01-03` (`"fatal sedative/solvent reaction"`) and Chapter 2 (`"sedative and fast-acting toxin"`) strictly abstract and non-operational — never name real chemical compounds, mixing procedures, or quantities/doses in any script, dialogue, or clue entry.
- Option B (concrete forensic phrasing): Expand `"fatal sedative/solvent reaction"` with concrete substance names or specifics.
- Why it matters: `DEC-03` and `.agent/skills/ashfall-canon-guardian/SKILL.md` require all poisoning/sedative mechanics to stay abstract and non-operational (no doses, compounds, or procedures), yet `CL-01-03` uses the phrase `"fatal sedative/solvent reaction"`.
- Needed from creator: pick A (confirm strictly abstract/non-operational handling with no named compounds or quantities) or B.

---

## Section C — Non-Canon Technical Note (`known-bible-conflicts.md` §C)

### [UNRESOLVED CANON DECISION] Planned EWRAM 256 KB allocation has zero headroom
- Where it appears: `docs/TECHNICAL_ARCHITECTURE.md` (Part VII §2 Memory Budgets), `.agent/skills/gba-systems-engineer/scripts/budget_check.py`
- Option A (keep Bible Part VII EWRAM table as written): Allocate `96 KB` (active district chunk cache) + `32 KB` (NPC/traffic entity pools) + `48 KB` (dialogue/notebook text buffer) + `32 KB` (mission/evidence tables) + `48 KB` (audio mixer buffer) = `256 KB` (`0 KB` free for stack, heap, or `libgba`/Maxmod internals).
- Option B (renegotiate EWRAM pools): Shrink one or more EWRAM buffers before Stages 4–9 so real GBA runtime stack, heap, and `libgba`/Maxmod library internals have safe headroom.
- Why it matters: `budget_check.py` flags EWRAM at `256 / 256 KB (WARN: zero headroom)` — real GBA builds cannot fit runtime/library overhead in 0 KB free EWRAM.
- Needed from creator: pick A (defer until profiling) or B (approve shrinking EWRAM pool allocations in `TECHNICAL_ARCHITECTURE.md` and `budget_check.py` during Stage 4–6).

---

## Additional Stage 1 Observation (Minor Source Discrepancies)

- **Bible PDF filename:** The prompt and `docs/README.md` refer to `docs/ASHFALL_Final_Master_Production_Bible.pdf`, whereas the PDF present in the workspace is `docs/ASHFALLFinalMasterProductionBible (1).pdf` (verified as the 69-page *ASHFALL — Final Master Production Bible*, December 2026 — Final Canon-Locked Edition).
- **`CL-11-01` cross-reference (`CL-19-02`):** In Part V (`docs/EVIDENCE_REGISTER.md`), `CL-11-01` lists `CL-05-01, CL-19-02` under `Related Clues`, though Chapter 19 in the Evidence Register only defines `CL-19-01` (no `CL-19-02` entry exists in the PDF). Preserved verbatim pending creator clarification if needed.
