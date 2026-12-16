# Chapter missions (playable design)

Format: Place · Main objective · End trigger · Failure/checkpoint · Evidence and variables.

## Act I
1. **The Last Cup** · Downtown Café · Inspect 7 areas, question witnesses, identify the killer · Arjun says "Gotcha." · 2 wrong deductions OK, 3rd resets to Deduction Checkpoint · CL-01-01..06
2. **The Recorder** · Sio's Manor · Inspect locked room, reconcile the 30-minute timing, accuse the mother-in-law · Mother-in-law exposed · 3rd wrong resets to Room Deduction Checkpoint · CL-02-01..03
3. **The Crash** · Beach · Explore with Kiran and Varun; plane crashes; Leona walks past · Group departs · None; checkpoint at crash trigger · CL-03-01 (passive, reveal withheld)
4. **Justice? Part 1** · Industrial District and Port · Investigate dockworker murder, recommend arrest, Rohan exonerated · Offshore manifest clears Rohan · No fail; accountability choice sets `VAR_ACCOUNTABILITY_CH4` · CL-04-01, 04-02
5. **Hero (Krish)** · Civic Hall · Attend memorial, meet Krish with Rani · Private talk · None; checkpoint at Hall entry · CL-05-01 (no villain clues)

## Act II
6. **Case of Bill** · Bill's flat · Inspect burgled flat, recover hidden drive for Varun · Varun decrypts the docket fragment · Wrong theory resets to Study Checkpoint · CL-06-01, 06-02
7. **Missing Children** · Commercial Port into Ashfall Hospital · Track CCTV lead, chase to the Hospital, survive the standoff (suspect threatens a doctor, Arjun shot in the hand), suspect escapes with Aarav (8), later killed on Krish's orders; unlock 420 / 18 archive with Rani · Fail: chase lost or standoff defeat → checkpoint restart · CL-07-01, 07-02
8. **The Orphanage Killings** · Old Ashfall Orphanage · Investigate raid, question surviving ward (lapel pin), match charity codes · Codes match Ch. 7 archive · Wrong match resets to Office Board Checkpoint · CL-08-01, 08-02
9. **The Pregnant Lady** · Hospital and Residential · Protect Meera, decode ledger · Meera secured; laundering proven · Threat failure resets to Flat Checkpoint · CL-09-01; `VAR_ALLY_TRUST_DATA` +1 if protected via Kiran
10. **Justice Part 2 (Arjun's Past)** · Courthouse and flashback · Play the 48-hour flashback case, find the redacted intervention order · Order found · Flashback deduction resets to Archive Checkpoint · CL-10-01
11. **Date** · Coastal Promenade · Walk with Rani; dialogue choices · Kiran's urgent call · None · CL-11-01
12. **The Parents and Return of a Detective** · Police Precinct steps · Witness the protest; decide to investigate independently (no reinstatement) · Commits with Kiran and Varun · None; checkpoint at steps · CL-12-01
13. **The Beginning** · Old Ashfall Dockside · Find the former rebel, verify the poisoning claim, log unverified claims separately · John's poisoning revealed, Krish not named · None; checkpoint at Dockside pier · CL-13-01

## Act III
14. **Files** · Arjun's Home · Link 8 evidence nodes on the board, send packet to Varun · Manifest triggers Beach flashback · Wrong links give feedback, no hard fail · CL-14-01
15. **Attack Part 1** · Downtown–Hospital Road · Survive the ambush, ride to the Hospital with wounded Kiran · Rani takes Kiran into surgery · Crash/defeat resets to Road Checkpoint · CL-15-01
16. **Attack Part 2** · Hospital Wing · Repel the breach team non-graphically, secure files, hand backup to Varun · Arjun leaves · File loss resets to Corridor Checkpoint · CL-16-01; trust +1 if full backup shared
17. **Hospital** · Recovery Wing · Surgery aftermath, trace the override, Rani overhears · Rani's faith cracks · None; Recovery Room checkpoint · CL-17-01
18. **Messenger** · Airport Hangars · Decode cipher, meet Leona, get port coordinates · Confession · Detection resets to Perimeter Checkpoint · CL-18-01
19. **Who** · Arjun's Home and Estate Road · Lock the Krish–Ch. 10 link, show Rani the proof, forward coordinates to Kiran and Varun, choose Armed/Unarmed · Arjun drives alone to the Estate · None; permanent point of no return · CL-19-01; sets `VAR_RANI_RESTRAINT_CH19`, `VAR_CH20_ARMED`, dispatches port rescue
20. **The Destined Meeting** · Krish's Estate Parlor · Confront Krish ("Why not?" / "Yeah, light sugar."); Branch A (Two Cups) or Branch B (gunfight → B1 Arrest Alive / B2 Sacrifice) · Ending, port rescue, Rani epilogue · Branch B combat failure replays Standoff Checkpoint; outcome is set by variables · CL-20-01; unlocks post-game replay
