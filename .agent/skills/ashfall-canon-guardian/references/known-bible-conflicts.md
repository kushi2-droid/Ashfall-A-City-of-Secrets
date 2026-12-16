# Known Conflicts Inside the Production Bible

The bible is labeled "Final Canon-Locked", but a read-through finds leftover text from earlier drafts and a few real ambiguities. Rule of thumb: Part I (the Lock Register) outranks the later text. Where it is genuinely ambiguous, escalate; do not guess.

## A. Stale text (Part I wins, safe to treat as superseded)
1. **Rani's title.** Part I (DEC-07) locks "Surgeon". Part IX's audit table and QA checklist still say it was demoted to unresolved and tell QA to verify "Rani not hard-coded as surgeon". Treat Surgeon as locked; update the QA checklist to match.
2. **Ch. 1 "wristed coin".** Part IV Ch. 1 and Part V still call it unresolved; DEC-03 locks it as a counter token on a watch clasp.
3. **Ch. 7 location.** The outline header says "Downtown & Hospital" and CL-07-01 / CL-15-01 mention a "Commercial Port warehouse". DEC-05 locks Port chase into Hospital standoff. The warehouse/shoulder version is the rejected V2.1 proposal.
4. **Missing-children stats.** CL-07-02 says "(proposed)"; DEC-02 locks 420 / 18.
5. **Krish's age.** The escalation text mentions "age 20 vs 25"; DEC-01 locks 25.
6. **Ch. 2 relationship matrix.** Still marks Husband and Grandfather links as [UNRESOLVED]; DEC-04 locks them.
7. **Audit summary** claims "8 unresolved items"; the lock register says 0 open.

## B. Real ambiguities (escalate before building on them)
1. **Ch. 2 family wording.** DEC-04 says "Husband is Sio's spouse", but the Ch. 2 matrix lists the Husband as the *College Girl's* spouse and son of the mother-in-law, while Sio is written as a male patriarch with an ex-wife. Those cannot all be true as written. Dialogue and portraits for Ch. 2 should wait for the creator to confirm the exact tree.
2. **Branch A's fate for Krish.** The reference code returns `krish_survives = false` for Branch A, but the narrative text only says "Two Cups" (poisoned-coffee echo). Confirm that Krish dies in Branch A before writing the scene.
3. **Ch. 1 culprit mechanics.** The register says a "fatal sedative/solvent reaction" yet the bible also demands non-operational detail. Keep all of it abstract; never name compounds or quantities.

## C. Not canon, but worth knowing (see the gba-systems-engineer skill)
- The planned EWRAM allocation sums to exactly 256 KB with no headroom for stack or heap.
