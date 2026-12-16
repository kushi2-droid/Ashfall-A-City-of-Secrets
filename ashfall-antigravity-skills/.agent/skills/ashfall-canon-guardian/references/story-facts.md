# Story Facts Quick Reference

## Cast
| Character | Age | Role / canon notes |
|-----------|-----|--------------------|
| Arjun | 28 | Playable detective, suspended after losing control outside court. Dark casual jacket, short customizable hair. Lines: "Still solving?" reply ("not for 'so-called justice'"), "Gotcha." |
| Rani | 26 | Surgeon at Ashfall Hospital (DEC-07); Krish's daughter; Arjun's partner. Ponytail. Unaware of Krish's crimes until Act III. |
| Kiran | 28 | Police officer, Arjun's close friend. Routes buried cases quietly. Shot in the hand in Ch. 15. |
| Varun | 29 | Out-of-city police hacker. Never a "magic hacker": needs drives, logs or ciphers. |
| Krish | 60 | Civic leader and central antagonist. Calm, polite, never a shouting cartoon villain. Lines: "Why not?", "Yeah, light sugar." On screen only in Ch. 5 and Ch. 20; unseen hand elsewhere. |
| Leona | 33 | Pilot, Krish's stepdaughter, Rani's stepsister. Ch. 3 silent cameo, Ch. 14 manifest, Ch. 18 confession. |
| John | ~40 at death | Former warlord, secretly poisoned in winter by Krish 30 years ago. |
| Aarav | 8 | Abducted boy in Ch. 7. Rescued in every ending. |
| Rohan | — | Ch. 4 dock union foreman, falsely arrested, cleared by offshore manifest. |
| Bill | — | Ch. 6 elderly retired court clerk, killed in a staged burglary. |
| Meera | — | Ch. 9 pregnant former hospital nurse; husband is a vanished customs inspector. |
| Former Rebel Lieutenant | — | Ch. 13 survivor of John's faction; says John was poisoned. |

Ch. 1 cast: Girl (25, culprit), Boy 1 (25), Boy 2 (26), Café Worker/Coffee Maker (24), Café Victim (27).
Ch. 2 household: Sio (victim), Mother-in-Law (culprit), College Girl/acquaintance, Husband, Grandfather.

## Chapter titles (exact; never rename)
**Act I**: 1 The Last Cup · 2 The Recorder · 3 The Crash · 4 Justice? Part 1 · 5 Hero (Krish)
**Act II**: 6 Case of Bill · 7 Missing Children · 8 The Orphanage Killings · 9 The Pregnant Lady · 10 Justice Part 2 (Arjun's Past) · 11 Date · 12 The Parents and Return of a Detective · 13 The Beginning
**Act III**: 14 Files · 15 Attack Part 1 · 16 Attack Part 2 · 17 Hospital · 18 Messenger · 19 Who · 20 The Destined Meeting

## Ending variables and rules
- Variables: `VAR_ACCOUNTABILITY_CH4` (0..1), `VAR_ALLY_TRUST_DATA` (0..2: Ch. 9 Meera protected via Kiran +1, Ch. 16 full backup shared with Varun +1), `VAR_RANI_RESTRAINT_CH19` (0..1), `VAR_CH20_ARMED` (0..1).
- Rules: ARMED = 0 → Branch A (Two Cups). ARMED = 1 and sum of the three other variables ≥ 3 → B1 (Arrest Alive, Krish never dies). ARMED = 1 and sum < 3 → B2 (Arjun's Sacrifice).
- 24 combinations: A = 12, B1 = 4, B2 = 8. Port rescue is dispatched in Ch. 19 before the Estate, so children are rescued in all 24.
- No bilocation: in B1, Kiran leads the Estate arrest squad while Varun runs the Port raid by the Ch. 19 dispatch.
- Each of the variables is set once and then locked.

## Conspiracy pillars
1. Historical origin: John's poisoning → Ch. 3 crash → Leona/John's ex-wife manifest → Leona's confession.
2. Trafficking pipeline: Port smuggling → missing-children archive → shell-charity orphanage transfers → clinic birth-record laundering → Port holding coordinates.
3. Institutional capture: Bill's rigged dockets → Arjun's rigged suspension trial → foundation security override → Krish unmasked.

## Districts (positions locked)
Downtown (central) · Old Ashfall (west-central) · Residential (west) · Krish's Estate (northwest, inland forest) · Industrial (north) · Commercial Port (northeast coast) · Beach (east/southeast) · Hospital (south) · Airport (southwest).
