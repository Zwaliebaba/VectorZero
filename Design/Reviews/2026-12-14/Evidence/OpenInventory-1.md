# Open inventory, part 1: GameDesign, Interface, Tutorial, UIDesignSystem

Made on 14 December 2026 by searching the four documents for the words they use to mark a statement as not settled, then reading the paragraph round each hit, and by reading in full `GameDesign.md` sections 2 and 11, the head of each document, `Interface.md` 17 and 18, `Tutorial.md` 12 to 17 and all of `UIDesignSystem.md`; `GameDesign.md` section 12 (the decision log) was skipped as a source of rows and consulted only to look up a decision number.

How to read the last column:

- `yes` and `answered` are what the text itself says. A bracket after `yes` points at a nearby line the reader may want; it is not a ruling.
- `stale?` is always an inference of this inventory, never something the row's own text says. The words after it name the line the inference rests on.
- "the wait" after `stale?` means the question itself still looks open and only what it waits for looks retired.
- Statements marked "Set aside" are left out. So are marker words used in an ordinary sense.

Lines looked up outside the four documents, for `stale?` only: `GameDesign.md:1034` (D87), `:1064` (D117), `:1130` (D183), `:1121` (D174); `MvpPlan.md:33` (SA.7 built), `:137` (S5.5 not owed), `:375` (a default confirmed at G0's debrief), `:790` (the three raid plans superseded).

## Design/GameDesign.md

| # | Where | Section | Marker | The question | Waits for | Still open? |
|---|---|---|---|---|---|---|
| 1 | Design/GameDesign.md:13 | Head, "The screens" | until it lands | Interface.md describes the screens as built until the overhaul lands. | the overhaul landing | stale? Interface.md:13 says those screens are retired (SA.9, D117) |
| 2 | Design/GameDesign.md:15 | Head, "Reviewed" | provisionally | The guard at night (D54) and the conditional standing answer (D55, D56) are decided provisionally, each with a test that can overturn it. | the tests named in 7.2 and 5.1 | yes (see rows 27 and 44) |
| 3 | Design/GameDesign.md:15 | Head, "Reviewed" | stays open until | How the delay is brought forward (3.2). Same as question 18. | its test being run | yes (line 938 says the rerun was made on 5 December and the choice now waits on G1's play half) |
| 4 | Design/GameDesign.md:55 | 2. The player's experience | Mostly open; Still to cover | What a visit contains, a day, and the arc from outpost to empire. | not said | yes |
| 5 | Design/GameDesign.md:67 | 2.2 The first day | have to be tuned | Enough to do at the outpost itself, and the first building times tuned short. | not said | yes (question 13) |
| 6 | Design/GameDesign.md:80 | 2.2 The first day | Provisional | D50's first-session contract: three things in flight, one standing answer, a build queue, a day's warning, "next news". | a first session built and played by someone who has not read the document | yes (line 82, D78: the overhaul designs this first session) |
| 7 | Design/GameDesign.md:102 | 2.2 The first day | come with the tutorial's design | The chamberlain's name and voice. | the tutorial's design | answered: D69 (line 106) |
| 8 | Design/GameDesign.md:112 | 2.2 The first day | Until they land | D72's first step needs plain orders in the order composer; until then a standing-order step stands in. | plain orders in the composer (Tutorial.md P-1, MvpPlan S4.20) | stale? tutorial on hold (D87, line 118); composer retired (Interface.md:13) |
| 9 | Design/GameDesign.md:118 | 2.2 The first day | on hold | The tutorial of D66 to D74 and G1's play half; the tutorial is to be redesigned for the new interaction. | the overhaul's interaction being decided | yes |
| 10 | Design/GameDesign.md:147 | 3.1 Scale and clock | is open; candidate | Whether and how the universe later grows beyond one system; a multiple-star system is one candidate. | not said | yes (question 15) |
| 11 | Design/GameDesign.md:167 | 3.2 Ship movement | Open; Proposed and not yet decided | Ship classes: thrust spread round the 1 g standard, freighters slower, couriers and drones faster. | not said | yes (question 10) |
| 12 | Design/GameDesign.md:183 | 3.2 Ship movement | Open; to be chosen on the comparison | Layout or thrust: which of two ways brings the delay forward. Line 179: the layout is not fixed until the comparison is read. | the comparison of D38 | yes (question 18 carries the later state) |
| 13 | Design/GameDesign.md:202 | 3.3 The system: an invented one | Open; Proposed and not decided | What the system looks like: suns, bodies, spacing, by hand or generated, one layout for all. A multiple-star system is proposed. | the comparison of D38, for the spacing of the tiers | yes (question 1) |
| 14 | Design/GameDesign.md:218 | 3.4 Which physics is kept and which is cut | To be amended after G1 | The third dimension: inclined orbits and flight in three dimensions (D59). | G1 | stale? MvpPlan.md:137 says S5.5 is not owed (D183) |
| 15 | Design/GameDesign.md:221 | 3.4 Which physics is kept and which is cut | may return later | Lost, jammed or intercepted messages as a feature. | not said | yes |
| 16 | Design/GameDesign.md:231 | 3.4 Which physics is kept and which is cut | Open | Launch windows: whether the changing distance between two moons returns as a decision the player takes. | not said | yes (question 16) |
| 17 | Design/GameDesign.md:237 | 4. Information | still thin | What can be observed, and from how far (4.1). | not said | yes |
| 18 | Design/GameDesign.md:256 | 4.1 Two kinds of fog | have to be tuned | The three levels of visibility and the reach of sensors. | not said | yes |
| 19 | Design/GameDesign.md:275 | 4.1 Two kinds of fog | Open | Distance per level; sighting to identification; a settlement's visibility; sensors as built things; the largest sensor's reach against neighbourhood spacing. | not said | yes (question 9) |
| 20 | Design/GameDesign.md:301 | 4.2 The screen | comes later | The map comes after the lists; whether a far region can be followed without it. | the first drawn build | stale? line 350 speaks of the map of S5.1 as built |
| 21 | Design/GameDesign.md:307 | 4.2 The screen | Still open as a picture | No picture exists of the hard case: an hours-old report, doctrine's answer already given, news still in flight. | the first drawn build | stale? Interface.md:24 quotes the drawn build's "still in reach" |
| 22 | Design/GameDesign.md:314 | 4.2 The screen | until the overhaul lands | D49, as amended by D58, stands for today's build until the overhaul lands. | the overhaul landing | stale? Interface.md:13 says today's screens are retired (SA.9, D117) |
| 23 | Design/GameDesign.md:320 | 4.2 The screen | Later; Once it lands | Hints over the real first day at its real pace; the tutorial replaces the drill once it lands. | D50's first session; the tutorial | stale? drill retired and hints replaced (Interface.md:11 to 13); tutorial on hold (D87) |
| 24 | Design/GameDesign.md:348 | 4.2 The screen | Decided; provisional | D58's redesign of the seat screens stands only until the first-time test has been run. | the first-time test of Interface.md 17 | stale? the screens it tests are retired (Interface.md:13) |
| 25 | Design/GameDesign.md:360 | 4.2 The screen | After G1, not now; waits for G1 | Real height: inclined orbits, three-dimensional flight, every calibrated figure re-read (MvpPlan S5.5). Also lines 362 to 366. | G1 | stale? MvpPlan.md:137 says S5.5 is not owed (D183) |
| 26 | Design/GameDesign.md:384 | 4.3 The seat of command | Open | No named successor; whether a seat can be captured as well as destroyed; how exposed a travelling seat is. | not said | yes (question 2) |
| 27 | Design/GameDesign.md:456 | 5.1 Doctrine | Provisional | D55: the condition inside the response, and one accepted-odds number per region. | the playtest's adversarial raid plan (MvpPlan section 14) | stale? MvpPlan.md:790 says the three raid plans are superseded with stage 7 (D183) |
| 28 | Design/GameDesign.md:463 | 5.1 Doctrine | open question 9 | An unidentified raider's track on rails can keep a settlement standing to for days. | question 9 | yes |
| 29 | Design/GameDesign.md:465 | 5.1 Doctrine | Later, not decided | A cell that splits, and postures: two ways to scope answers when regions multiply. | not said | yes |
| 30 | Design/GameDesign.md:473 | 5.1 Doctrine | Later, not decided | Commanders with character, layered on doctrine as flavour. | not said | yes |
| 31 | Design/GameDesign.md:475 | 5.1 Doctrine | Open | The catalogue beyond the first; a standing answer's scope beyond a region and an operation; what happens when no doctrine covers a situation. | not said | yes (question 3) |
| 32 | Design/GameDesign.md:498 | 5.2 Operations | Provisional | D40 (operations) is reopened if players start under one action in five, or cannot say their aim after a week. | the playtest | stale? D183 supersedes the playtest and drops "one action in five" (line 1130) |
| 33 | Design/GameDesign.md:504 | 5.2 Operations | Open; waits on | The list of aims; whether a force on an operation carries its own standing answers; campaigns that share a budget. | what a force can know (D39), for the second | yes |
| 34 | Design/GameDesign.md:539 | 5.3 Regions and governors | Open; proposed and not decided | What a development policy contains: one dial (grow, arm or ship) and one supply rule. | not said | answered: D110, D112 (line 541, for the overhaul) |
| 35 | Design/GameDesign.md:539 | 5.3 Regions and governors | Open; is open | How regions form, change and span; where summaries begin and what they hold; what a governor may ask; the governor's settlement as successor seat. | not said | yes (question 4) |
| 36 | Design/GameDesign.md:545 | 6. The four Xs under delay | still to cover | Exploring and expanding, and the reason to extend at all. | not said | yes (question 14) |
| 37 | Design/GameDesign.md:584 | 6.1 Resources | Proposed with D22, not separately decided | Burn briefly and then coast, as the cheapest and darkest way to travel. | not said | yes |
| 38 | Design/GameDesign.md:586 | 6.1 Resources | Open; to come out of a model | Upkeep rate and limits; a hostile fleet's effect on a region's flow; convoy set-up; the propellant cost curve; what draws an empire outward. | a model, for the upkeep and the limits | yes (question 11) |
| 39 | Design/GameDesign.md:606 | 6.2 Fighting | Open | What happens during a siege; whether any attack still pays once every protection and both drains are in. | a one-page test: the attacker's bill and prize for every target of the first scenario | yes (questions 6 and 19; line 596 says the bill is measured in Playtests/Rules1-Checks.md) |
| 40 | Design/GameDesign.md:610 | 7. The MMO | mostly open | The details of play between humans. | not said | yes |
| 41 | Design/GameDesign.md:630 | 7.1 What a player can lose | to be set | The figure of the second yardstick: what two weeks away may cost at most. | not said | yes |
| 42 | Design/GameDesign.md:644 | 7.1 What a player can lose | Open | What home is and whether it moves; a longer clock for repeated plunder; the absence yardstick's figure; how far an attacker stays unidentified. | not said | yes (question 5) |
| 43 | Design/GameDesign.md:658 | 7.2 The night | provisional | D14's siege lengths: 24 hours for the smallest outpost, several days for a developed settlement. | a prototype test | yes |
| 44 | Design/GameDesign.md:668 | 7.2 The night | Provisional | D54, the guard behind the shield, against the alternative; reopened if presence still pays over a tenth of a week's output. | the scripted nights of MvpPlan S4.11 under both rules | yes (line 458 says the first scripted nights were run; no outcome is written beside this line) |
| 45 | Design/GameDesign.md:672 | 7.2 The night | Held in reserve | Slow battles: every engagement lasts half a day or a day. | not said | yes |
| 46 | Design/GameDesign.md:674 | 7.2 The night | Proposed, not decided | Quiet hours: the game holds its alerts until the player's morning. | not said | yes |
| 47 | Design/GameDesign.md:680 | 7.2 The night | Open | What happens during a siege; how its length grows with size; after how long a home is plundered; quiet hours. | not said | yes (question 6) |
| 48 | Design/GameDesign.md:707 | 7.3 Talk outside the game, and second accounts | Proposed, not decided | A treaty as one shared record between two empires of one neighbourhood; the review's objection on a timed betrayal is unanswered. | an answer to the review's objection | yes (question 21) |
| 49 | Design/GameDesign.md:709 | 7.3 Talk outside the game, and second accounts | Open; is open | What the game offers allies and how fast; in-game chat; how treaties and trades travel; how far a home sees (also line 705). | not said | yes (question 7) |
| 50 | Design/GameDesign.md:723 | 7.4 Persistence and population | The details are open | Absence: how an empire runs while its owner is away. | not said | yes (7.7, D26, gives three stages; this line does not point there) |
| 51 | Design/GameDesign.md:757 | 7.4 Persistence and population | Open; not decided | Places per neighbourhood (20 is used); who hosts the universe and for how many; an empire whose owner never returns. | not said | yes (question 20; line 825, D26, covers the last part and is not referred to here) |
| 52 | Design/GameDesign.md:778 | 7.5 AI empires | Not before; For now | Stage three, rulers that plan war; until then game-run neighbours wage no planned war (line 784). | stages one and two played alone for a month | yes |
| 53 | Design/GameDesign.md:792 | 7.5 AI empires | Open | The temperaments; how an AI ruler plans expansion and war at the third stage; what fixed services a settler offers. | not said | yes (question 17) |
| 54 | Design/GameDesign.md:815 | 7.6 Winning | Later, not decided | Great works, such as a colony ship to a second sun that opens it for everyone. | not said | yes |
| 55 | Design/GameDesign.md:817 | 7.6 Winning | Open | The length of an age; the honour categories; the milestones; whether a ruler declares ambitions at an age's start. | not said | yes (question 12) |
| 56 | Design/GameDesign.md:827 | 7.7 Inactivity | starting values | Four weeks to dormant, and six months to an AI empire. | not said | yes |
| 57 | Design/GameDesign.md:839 | 8. Tuning values | not yet tested | Greatest warship thrust, 1 g: untested in a prototype, and compared with other settings before the layout is fixed. | a prototype; the comparison of D38 | yes |
| 58 | Design/GameDesign.md:843 | 8. Tuning values | to be set; Open (D42) | The most two weeks away may cost. | not said | yes |
| 59 | Design/GameDesign.md:847 | 8. Tuning values | to come out of a model; Open (D45) | Upkeep per point of strength per day. | a model | yes |
| 60 | Design/GameDesign.md:853 | 8. Tuning values | Used in examples; not decided | Places in a neighbourhood, about 20. | not said | yes |
| 61 | Design/GameDesign.md:844 | 8. Tuning values | starting value | Ten rows, lines 844 to 857: store limit and reserve, plunder, capture, accepted odds, two siege lengths, AI empires per neighbourhood, three absence periods. | not said | yes (decided, and marked as values to start from; counted once) |
| 62 | Design/GameDesign.md:865 | 9. Risks and the first playable | a default the playtest is to confirm | The act-by rule: when a situation comes to the player and when the local commander applies doctrine (MvpPlan 3.11). | the playtest | stale? the wait: MvpPlan.md:375 now puts the confirmation at G0's debrief (D183) |
| 63 | Design/GameDesign.md:887 | 9. Risks and the first playable | on hold | D68, the tutorial before G1's play half; line 885 moves real height and the layout-or-thrust choice back with it. | the overhaul being designed | yes |
| 64 | Design/GameDesign.md:889 | 9. Risks and the first playable | may; Nobody knows yet; Test | Twelve risks, lines 891 to 902, each with the cheapest test that would retire it; no result is written beside any. | the twelve named tests | yes (D183 drops the three readers of risk 4 and the one-in-five of risk 8: line 1130) |
| 65 | Design/GameDesign.md:906 | 10. Consequences for the code | Candidates only | Eight consequences for the code, none a rule until written into AGENTS.md; the world-position type is left as an engineering decision. | the owner | yes |
| 66 | Design/GameDesign.md:921 | 11. Open questions | Open questions (the heading), 1 | The system's layout: what the invented system looks like. | question 18 | yes |
| 67 | Design/GameDesign.md:922 | 11. Open questions | Open questions (the heading), 2 | The seat: no named successor, capture, and the exposure of a travelling seat. | not said | yes |
| 68 | Design/GameDesign.md:923 | 11. Open questions | Open questions (the heading), 3; settled, provisionally | Doctrine: the catalogue beyond the first, scope beyond a region and an operation, the default when no doctrine applies. | not said | yes |
| 69 | Design/GameDesign.md:924 | 11. Open questions | Open questions (the heading), 4 | Regions: spanning more than one bound group, development policies, where summaries begin, what a governor may ask. | not said | yes (development policies: line 541 records D110 and D112 for the overhaul) |
| 70 | Design/GameDesign.md:925 | 11. Open questions | Open questions (the heading), 5 | Loss: what home is and whether it moves, repeated plunder, the yardstick for absence, how far an attacker stays unidentified. | not said | yes |
| 71 | Design/GameDesign.md:926 | 11. Open questions | Open questions (the heading), 6; settled, provisionally | Sieges: what happens during one, how length grows with size, plunder of a home, quiet hours. | not said | yes |
| 72 | Design/GameDesign.md:927 | 11. Open questions | Open questions (the heading), 7 | Alliances and talk: what the game offers allies, in-game chat, how treaties and trades travel, how far a home sees. | not said | yes |
| 73 | Design/GameDesign.md:928 | 11. Open questions | Open questions (the heading), 8; when it comes | The map of beliefs: how the map draws the four states of a track, near home and on the far frontier. | the map | stale? the wait: line 350 speaks of the map as built; D200 makes it a 3D view |
| 74 | Design/GameDesign.md:929 | 11. Open questions | Open questions (the heading), 9 | Detection: distance per level of brightness, identification, visibility of settlements, sensors as things a player builds. | not said | yes |
| 75 | Design/GameDesign.md:929 | 11. Open questions | Open questions (the heading), 9; revisited at the playtest | How long a track on rails counts as inbound: about 6 materials over ten days, known behaviour. | the playtest | stale? the wait: the playtest (stage 7) is superseded by D183 |
| 76 | Design/GameDesign.md:930 | 11. Open questions | Open questions (the heading), 10 | Ship classes: how thrust varies round 1 g; a faster class needs a ceiling on speed. | not said | yes |
| 77 | Design/GameDesign.md:931 | 11. Open questions | Open questions (the heading), 11 | Economy: the rate of upkeep and the limits, a hostile fleet's effect on flow, convoy set-up, the propellant cost curve. | not said | yes |
| 78 | Design/GameDesign.md:932 | 11. Open questions | Open questions (the heading), 12 | Ages and honours: the length of an age, honour categories, milestones, declared ambitions. | not said | yes |
| 79 | Design/GameDesign.md:933 | 11. Open questions | Open questions (the heading), 13; settled, provisionally | First day: what there is to do at the outpost, the first building times, what counts as an opportunity. | not said | yes (line 82, D78: the overhaul designs the first session) |
| 80 | Design/GameDesign.md:934 | 11. Open questions | Open questions (the heading), 14 | Exploring and expanding: what an empire gains from extending itself. | not said | yes |
| 81 | Design/GameDesign.md:935 | 11. Open questions | Open questions (the heading), 15 | Beyond one system: whether and how the universe grows later. | not said | yes |
| 82 | Design/GameDesign.md:936 | 11. Open questions | Open questions (the heading), 16 | Launch windows: whether the changing distance between moons returns as a decision. | not said | yes |
| 83 | Design/GameDesign.md:937 | 11. Open questions | Open questions (the heading), 17 | AI empires: temperaments, how an AI ruler plans at the third stage, what a settler offers. | not said | yes |
| 84 | Design/GameDesign.md:938 | 11. Open questions | Open questions (the heading), 18; Deferred; waits on | Layout, thrust or the desk's six-hour floor: how the delay is brought forward. | G1's play half, which waits on the tutorial (D68) | stale? the wait: tutorial and G1's play half are on hold (D87, line 887) |
| 85 | Design/GameDesign.md:939 | 11. Open questions | Open questions (the heading), 19 | Whether any attack still pays once every protection and both drains are in. | not said | yes (line 596 says the bill is measured in Playtests/Rules1-Checks.md) |
| 86 | Design/GameDesign.md:940 | 11. Open questions | Open questions (the heading), 20 | Who hosts the universe, and for how many. | not said | yes |
| 87 | Design/GameDesign.md:941 | 11. Open questions | Open questions (the heading), 21; Proposed and not decided | Treaties: whether a treaty is one shared record between two empires of one neighbourhood. | not said | yes |
| 88 | Design/GameDesign.md:942 | 11. Open questions | Open questions (the heading), 22 | The overhaul: what is still open in the outpost-first, visual 4X design. | the Open list of Overhaul.md, section 4 (outside this part) | yes |

Section 13, the glossary (lines 1210 to 1235), carries no marker.

## Design/Interface.md

The head of the document (lines 3 to 13) says the screens it describes are retired by SA.9 (D117) and that the document is not rewritten. Every `stale?` below rests on that banner.

| # | Where | Section | Marker | The question | Waits for | Still open? |
|---|---|---|---|---|---|---|
| 1 | Design/Interface.md:3 | Head | replaces once it lands | The document describes today's screens, which the overhaul replaces once it lands. | the overhaul landing | answered: D117 (SA.9, line 13: the screens are retired) |
| 2 | Design/Interface.md:19 | Head, "Status" | can still change it | Whether the first-time test of section 17 changes the approved specification. | the first-time test (17) | stale? the screens it tests are retired (line 13) |
| 3 | Design/Interface.md:332 | 5.7 Handled for you | not built | A report that shows what the other answers would have done, when the model computes it (D41, ADR-016). | the model computing it | stale? the Briefing is retired (line 13) |
| 4 | Design/Interface.md:374 | 5.9 What each answer does and risks | until then | The price of paying raiders off is drawn only when the model computes it per region (13.4); the rule's sentence stands in. | the model (13.4) | stale? the Briefing is retired (line 13) |
| 5 | Design/Interface.md:612 | 11. The drill | To be replaced; until the tutorial lands | The drill stays in force until the tutorial of D66 replaces it. | the tutorial landing | stale? the drill is retired (line 13); the tutorial is on hold (D87) |
| 6 | Design/Interface.md:654 | 11.3 Later: hints over the real first day | Later (the heading); outline only, specified when (line 660) | Hints over the real first day at its real pace: the six of 10.2 and three of D50. | D50's first session being built and specified | stale? line 11: the chamberlain's hints on the rail (D118, SA.7) replace the first-encounter hints |
| 7 | Design/Interface.md:774 | 17. The first-time test | run before G1's play and again at S7.2 | Whether three newcomers can say what is happening, what to do and by when; no result is written. | G1's play; S7.2 | stale? the screens are retired (line 13); stage 7 is superseded by D183 |
| 8 | Design/Interface.md:810 | 18. The owner's decisions, and what is still open | Still open (line 808), struck through; Closed | The convoy situations in "decide" with no decide-by (15, finding 2). | nothing: closed in place | answered: closed in the text as an engine bug fixed in 5b0ca45; no D number is given |
| 9 | Design/Interface.md:839 | 20. Complete the native redesign | deferred | The ARM64 device check of the native dashboard (GPU, touch and pen, line 837); x64 on WARP is run first. | the owner, with the ARM64 device | stale? D117 retires the native dashboard capture (GameDesign.md:1064) |

Line 812 says "Nothing else is open."

## Design/Tutorial.md

Line 3 puts the whole document on hold (D87). Section 17 (line 788) says "Nothing in this design is open now": the ten questions it once asked are answered as D69 to D74 and in MvpPlan S4.20. The rows below are the waits and proposals that still stand in the text.

| # | Where | Section | Marker | The question | Waits for | Still open? |
|---|---|---|---|---|---|---|
| 1 | Design/Tutorial.md:3 | Head | On hold | The whole tutorial: nothing is built, and it will be redesigned for the overhaul's new interaction. | the overhaul being designed (D87); the decision log adds "parked until after G0" (D174) | yes |
| 2 | Design/Tutorial.md:127 | 3. Point 1 | Recommended, once P-1 is built; Until P-1 lands | Pointing the Home array at Vesper needs plain orders (P-1); a standing-order step stands in until then. Also line 130. | P-1, inside MvpPlan S4.20 | stale? D72 decided the step (line 130); the wait is on hold with the tutorial, and the composer is retired (Interface.md:13) |
| 3 | Design/Tutorial.md:264 | 4. The world and its figures, "The clock" | targets; tuned until | The times of chapters 2 to 4 are targets; the scenario is tuned until the engine gives them. Also lines 756 and 788. | the exercise world being built (T2) | stale? on hold (D87, line 3); the exercise world is not built (line 756) |
| 4 | Design/Tutorial.md:280 | 5. The adviser | proposed here | The chamberlain's name and voice. Also line 20. | the owner | answered: D69 (line 778) |
| 5 | Design/Tutorial.md:287 | 5. The adviser | when those are next touched | Calder becomes the voice of the real run's first-encounter hints when those are next touched. | the hints being next touched | stale? Interface.md:11 says the chamberlain's hints on the rail (D118, SA.7) replaced them |
| 6 | Design/Tutorial.md:398 | 6. The chapters, Chapter 3 | Until P-2 is fixed | Step 3.6 cannot be written within its word budget until reports tell their story (P-2). | P-2 | stale? on hold (D87); the Briefing P-2 would fix is retired (Interface.md:13) |
| 7 | Design/Tutorial.md:625 | 12. Screen problems found | Proposed fix | Fourteen screen problems, lines 627 to 640, each with a proposed fix; none is said to be built. | MvpPlan S4.20, step 2 | stale? which eight come first is answered at line 785; the screens are retired (Interface.md:13) |
| 8 | Design/Tutorial.md:652 | 13. How it would be built | wait until after G1 | Screen problems P-5, P-6, P-9, P-11 and P-14 wait until after G1. Also lines 740 and 785. | G1 | stale? on hold (D87); the screens are retired (Interface.md:13) |
| 9 | Design/Tutorial.md:689 | 14. How we will know it works | run before G1's play and again at S7.2 | The tutorial's first-time test: three newcomers, six questions; no result is written. Also lines 728 and 742. | the tutorial build; G1's play; S7.2 | stale? on hold (D87); stage 7 is superseded by D183 |
| 10 | Design/Tutorial.md:744 | 15. Where it belongs in the plan | stays after G1 | Real height (S5.5) stays after G1, and the tutorial's flat-world figures are re-read with it. | G1; S5.5 | stale? MvpPlan.md:137 says S5.5 is not owed (D183) |
| 11 | Design/Tutorial.md:786 | 17. Decided | when implemented | ADR-027, the record of the wording table and the exercise world, is written when the tutorial is implemented. | the tutorial being implemented | stale? on hold (D87); checked: Design/ADR holds no ADR-027 |

## Design/UIDesignSystem.md

| # | Where | Section | Marker | The question | Waits for | Still open? |
|---|---|---|---|---|---|---|
| 1 | Design/UIDesignSystem.md:51 | 2. Colour | the choice is open | Whether `warning` stays `#D36767` (4.2:1 on a panel, under AA for body text) or becomes `#DB7272` (4.7:1). | not said (D207) | yes |
| 2 | Design/UIDesignSystem.md:298 | 11. Open | Open (the heading) | The red's contrast on a panel. Same as line 51. | not said (D207) | yes |
| 3 | Design/UIDesignSystem.md:299 | 11. Open | Open (the heading); nothing passes one yet | A second theme, such as high contrast or colour-blind safe. | not said (ADR-047) | yes |
| 4 | Design/UIDesignSystem.md:300 | 11. Open | Open (the heading) | Whether the night fill should know the body's neighbour, such as Hollin's light on Cradle. | a per-body parameter (ADR-047) | yes |
| 5 | Design/UIDesignSystem.md:301 | 11. Open | Open (the heading); comes with | What a hint's own words are. | SA.7 (D182) | stale? MvpPlan.md:33 lists SA.7 as built (ADR-042); that it settles this line is inferred |

## Thin sections

A heading is listed when its body runs under about five rendered lines (about 500 characters of prose), or when the text says it is thin, mostly open or still to cover. A heading that only opens its subsections is left out unless it carries such a marker.

- `Design/GameDesign.md:11`: the document's own rule, "Several sections are still thin. A thin section is an open question, not an oversight."
- `Design/GameDesign.md:53`, 2. The player's experience: one line, "Mostly open. Still to cover". Its subsections 2.1 to 2.3 hold decisions.
- `Design/GameDesign.md:57`, 2.1 The visit: one paragraph (D10).
- `Design/GameDesign.md:120`, 2.3 The empty visit: one paragraph (D24).
- `Design/GameDesign.md:235`, 4. Information: one line, which says 4.1 "is still thin".
- `Design/GameDesign.md:239`, 4.1 Two kinds of fog: named thin by line 237. Its body is 37 lines and ends on an Open (line 275).
- `Design/GameDesign.md:386`, 4.4 The decision panel and doctrine: one paragraph, a pointer to D7 in 5.1.
- `Design/GameDesign.md:543`, 6. The four Xs under delay: one line, "Exploring and expanding are still to cover". No subsection covers them.
- `Design/GameDesign.md:608`, 7. The MMO: one line, "The details of play between humans are mostly open".
- `Design/Interface.md:451`, 6.3 Per size class: three bullets.
- `Design/Interface.md:515`, 8.3 Labels that do not collide: one paragraph.
- `Design/Interface.md:546`, 8.6 Per size class: one paragraph.
- `Design/Interface.md:594`, 10.3 The glossary page: one paragraph.
- `Design/Interface.md:652`, 11.3 Later: hints over the real first day: five lines, "This is outline only" (line 660).
- `Design/Interface.md:668`, 12.1 Button emphasis, and 12.2 to 12.6 after it (to line 697): two paragraphs each.
- `Design/Tutorial.md:157`, Point 3: five short lines that point to section 12.
- `Design/Tutorial.md:167`, Point 4: four short lines that point to section 2.
- `Design/UIDesignSystem.md:134`, 5.4 Stores: a table of three rows and no prose.
- `Design/UIDesignSystem.md:189`, 6.3 The site mark and its label: four lines.
- `Design/UIDesignSystem.md:196`, 6.4 The site sheet: six short lines; "The rest of the sheet is ADR-029's".
- `Design/UIDesignSystem.md:206`, 6.5 Meters and popovers: one paragraph.
- `Design/UIDesignSystem.md:274`, 10. The Outpost screen: one diagram and one sentence that points to `Design/Mockups/UIReview/`.
- `Design/UIDesignSystem.md:296`, 11. Open: four bullets, the document's open list.

## Superseded text kept in place

Marked in the text:

- `Design/GameDesign.md:88`: 2.2's drill and tutorial block, D58's amendment and D66 to D74, put on hold by D87 at line 118. About 30 lines.
- `Design/GameDesign.md:281`: 4.2's D49 and D58, the list screens and their redesign, about 68 lines to line 348. Line 314 says they stand "for today's build until the overhaul lands".
- `Design/GameDesign.md:883`: section 9's D68, the tutorial before G1's play half, put on hold by D87 at line 887. About 5 lines.
- `Design/Interface.md:3`: the whole document. Lines 3 to 13 say its screens are retired (SA.9, D117) and that it "is not rewritten"; about 800 lines stand as the record. Named as retired: section 5, the Briefing (line 187, about 220 lines); section 6, regions and standing orders (line 408, about 50); section 7, What's coming (line 459, about 28); section 9, the order composer (line 552, about 12); 10.2, first-encounter hints (line 579, about 15); section 11, the drill (line 610, about 52).
- `Design/Interface.md:536`: 8.7 The tilted view and Flat, "Superseded on the system map by the 3D view (D200, ADR-045)" and "kept for its history". About 9 lines, 536 to 544.
- `Design/Interface.md:612`: section 11, "To be replaced by the tutorial". About 50 lines.
- `Design/Interface.md:819`: section 19, "Pink, violet and green decorative accents are superseded". One line.
- `Design/Tutorial.md:3`: the whole document, on hold by D87 and to be redesigned. About 785 lines.
- `Design/Tutorial.md:600`: section 11, What happens to the drill's parts, a table that marks the drill's parts Retired, Changed or Kept as a plan. About 18 lines.

Not marked where it stands, and so an inference of this inventory:

- `Design/GameDesign.md:861`: section 9's first playable, D30 to D36 and D53, and its twelve risks with their tests, about 42 lines to line 902. Line 863 (D86) amends the month-3 start to a test scenario. The tests still speak of the playtest; the body of `GameDesign.md`, outside the decision log, never names D183, G0, G1B or G2 (checked by search).
- `Design/GameDesign.md:350`: 4.2's D59, the tilted map with Flat and real height after G1, about 17 lines. `Interface.md:536` marks the same design superseded by D200; the body of `GameDesign.md` carries no such note.
- `Design/Interface.md:772`: section 17, the first-time test, about 19 lines. It tests the retired screens and names S7.2.
- `Design/Interface.md:815`: sections 19 and 20, the command dashboard of D64 and D65, about 25 lines. Line 181 says D207 replaced the palette; section 19 still lists colour values.
- `Design/UIDesignSystem.md:5`: the head names `Interface.md` as the authority for the Briefing (5) and Regions (6), which `Interface.md:13` says are retired. Six lines.

## Counts

| Document | Rows | yes | answered | stale? |
|---|---|---|---|---|
| Design/GameDesign.md | 88 | 71 | 2 | 15 |
| Design/Interface.md | 9 | 0 | 2 | 7 |
| Design/Tutorial.md | 11 | 1 | 1 | 9 |
| Design/UIDesignSystem.md | 5 | 4 | 0 | 1 |
| All four | 113 | 76 | 5 | 32 |

Of the 88 rows of `GameDesign.md`, 23 are section 11's own list (question 9 is two rows). About twenty of the other 65 are one of those 22 questions met again in the body, and say so in brackets; the rest are marked not settled in the body with no pointer to section 11, though some overlap a question there (rows 17, 18, 41 and 57 to 60 do).
