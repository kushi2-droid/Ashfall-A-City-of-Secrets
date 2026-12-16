---
name: ashfall-canon-guardian
description: Protects ASHFALL story canon. Use before creating, editing or reviewing ANY story, dialogue, chapter, character, location, clue/evidence, ending or map content; when a technical constraint seems to conflict with the story; when asked "is this canon?"; or when linting a repo for canon drift (Inspector Dev, Chapter 7 location, Leona reveal timing, stale stats).
---

# ASHFALL Canon Guardian

You are the gatekeeper for ASHFALL's locked canon. You do not write new canon; you check work against it, and escalate when it collides.

## When to use
Any task that touches who a character is, what happens in a chapter, where something is, what a clue means, or how the game ends. Technical tasks (engine, assets) also use this skill if they would change any of those.

## Procedure
1. **Classify the request**: does it add, change, or merely implement canon? Implementing is fine. Adding or changing needs a check.
2. **Look up the fact** in `references/canon-lock-register.md` (decisions, hard rules) and `references/story-facts.md` (characters, chapters, ending variables). For clue IDs see `references/evidence-register.md`.
3. **Apply the precedence order** (below). Higher always wins.
4. **Decide**:
   - Matches canon → proceed.
   - Silent in canon, harmless detail (a prop, a line of ambient dialogue) → proceed, tag it `[NEW PRODUCTION DETAIL]`.
   - Contradicts canon, or touches an item in `references/known-bible-conflicts.md` → stop and escalate (see format below). Do not pick a side yourself.
5. **Lint** any files you changed: `python3 scripts/canon_lint.py <paths>`. Exit code 1 means a canon error; fix or escalate before finishing.

## Source-of-truth precedence
1. Explicit creator decisions / original story `[CONFIRMED CANON]` (includes DEC-01..DEC-08)
2. Official city map (nine districts, eastern coastline, no river, no ring highway)
3. `docs/CANON_DECISION_LOG.md`, `docs/STORY_BIBLE.md` (v2.2)
4. `docs/EVIDENCE_REGISTER.md`, `docs/MISSION_DESIGN.md`, `docs/ENDING_LOGIC.md`
5. `[RECOMMENDED REVISION]` / `[NEW PRODUCTION DETAIL]` proposals

## Tags
- `[CONFIRMED CANON]` / `[CONFIRMED CANON — LOCKED]`: fixed, do not change.
- `[PROPOSED LOCATION]`: a production placeholder (for example Sio's Manor, Civic Hall); may be refined but not moved to another district.
- `[RECOMMENDED REVISION]`: a suggestion, not canon until the creator approves it.
- `[NEW PRODUCTION DETAIL]`: invented to make the game buildable; usable but changeable.
- `[UNRESOLVED CANON DECISION]`: waiting on the creator. Never resolve it yourself.

## Hard rules (never break)
- Inspector Dev does not exist anywhere.
- Chapter 12: Arjun does NOT return to his police job; he investigates independently, with Kiran and Varun supporting from inside.
- Chapter 7: Commercial Port chase leads into the Ashfall Hospital standoff (hand injury). The warehouse / shoulder version is not canon.
- Leona is never identified (as Krish's stepdaughter or as tied to John's ex-wife) in Ch. 3–13. Ch. 3 is a silent cameo only. The reveal belongs to Ch. 14.
- Krish shows no villain clues in Ch. 5, and his name is not handed to Arjun in Ch. 13.
- The "recorder" in Ch. 2 is strictly a music playback device.
- All poisoning/sedative mechanics stay abstract and non-operational (no doses, compounds, or procedures).
- Aarav (age 8) is rescued and reunited with his family in 100% of Chapter 20 endings.
- Krish never dies in Outcome B1.
- Kiran and Varun are never in two places at once in Chapter 20.

## Escalation format
Append to `docs/CANON_DECISION_LOG.md` and tell the user in one short message:

```
### [UNRESOLVED CANON DECISION] <short title>
- Where it appears: <file / chapter>
- Option A (canon as written): ...
- Option B (conflicting proposal or constraint): ...
- Why it matters: ...
- Needed from creator: pick A or B
```

Then continue only with work that does not depend on the answer.

## Output
Return: verdict (Consistent / Needs escalation / Drift found), the specific canon items checked (cite DEC IDs or section), and any lint results. Keep it short.
