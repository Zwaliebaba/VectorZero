# Seat 5 — The long game: growth, economy and aims

Day 29 to the end of the first year, read from the documents, the pacing model and the code. Nothing here is a decision.

## 1. What was read and run, and what was not

**Read.** `SeatReviews/Brief.md`. `Evidence/`: both ledgers, both inventories, `PriorReviewClosure.md` (rows F-03, F-15, F-16, F-19, F-23, F-28), `Pacing/README.md`, `StageB-Checks.txt` and the six stage-B listings. `GameDesign.md` 1 to 3, 4.1, 4.3 to 4.5, 5 to 11. `Overhaul.md` head, 1, 2.1 to 2.3, 2.8, 2.9, 2.12, 2.16, D192 and D193, 3, 3.1 and 4. `MvpPlan.md` to G1B. `Playtests/Rules1-Checks.md` (the rerun at the Pale). The 4 December scorecard and its F-15, F-16 and F-23. Code, read only: `CommonLogic/ResearchTree.h`, `ShipKind.cpp`, `Tuning.h`, `OperationPlan.h`; `GameLogic/OpportunityStream.cpp`, `RaidPlan.h`; `GameApp/OpportunityRail.cpp`; `Tools/OverhaulTuning/`.

**Run.** Each figure below cites one of these.

- **C1.** `python3 Tools/OverhaulTuning/Model.py --stage b`, which is `Evidence/Pacing/StageB-Checks.txt`.
- **C2.** Visits whose every decision is a stream card, by week, on `Evidence/Pacing/StageB-Visits-<pattern>-<order>.txt`:
  `RX=': ((Survey find|Trader.s offer, (propellant|materials)|Derelict|Body worth claiming): (taken|declined)(; )?)+( +\[|$)'`, then `grep -E '^d(22|23|24|25|26|27|28) ' <file> | grep -cE "$RX"` for stream-only visits and `| grep -c ' 0 decisions'` for empty ones.
- **C3.** The model run on to day 56 **on a scratch copy outside the tree, with one change**: `Tables.py:279`, `B_LAST_DAY = 28` to `56`. Listings were made by the README's import command and counted as in C2. The tree's tool is untouched. The copy and its six listings are in `/tmp/claude-0/s/316927279272/scratchpad/seat5/`.
- **C4.** Sums over `Tables.py`: `MODULES` (build minutes, costs), `RESEARCH_TIER`, `CHARTER`.
- **C5.** For each of the thirteen names, `grep -rn "ResearchItem::<Name>" CommonLogic GameLogic GameApp NeuronClient NeuronServer NeuronCore | grep -v ResearchTree`.
- **C6.** Flight arithmetic by `Tables.py:300`: time `2√(d/a)`, propellant `points × 2√(d·a) ÷ 910,000 m/s`.

**Not read or run.** `Interface.md`, `Tutorial.md`, `UIDesignSystem.md`, `Overhaul.md` 2.4 to 2.7, 2.10, 2.11, 2.13 to 2.15, 2.18 and 2.19, the stage-A listings, the mockups, and every screen picture: `Shots/Index.md` lists none later than day 7. No **Recalled** claim is used.

**A limit on C3.** The model's player is greedy and has no aims: it founds one colony, builds no fleet and never looks at Tessaly. C3 shows what the tables offer past day 28. It does not show what a person would do, and never that anything is fun.

## 2. The premises

| Premise | Verdict | Evidence |
|---|---|---|
| 1. It risks being dull, during a visit and between visits | **Supported, and from day 29 it is not a risk but the state of the documents.** For the player on four visits a day, 26 of 28 visits in week 6 hold nothing or only stream cards. | **Measured**, C3; finding 2 |
| 2. More interaction is what it lacks | **Against the evidence past day 28.** The stream supplies 28 decisions a week for ever. What is absent is anything they change: an aim, an opponent, a drain, a date to wait for. | **Measured**, C2 and C3; findings 2 and 3 |
| 3. It is not yet interesting enough to look at | **Not tested.** No picture is later than day 7. | — |
| 4. It is incomplete in ways that matter now | **Supported.** Now: G1B's measure, seven research items that unlock nothing, and what a tester meets on day 29. Next: the whole of month 2. | Findings 1, 2 and 4 |
| 5. The documents will not carry the rollout | **Supported, for the long game.** It is written for Arden and the Desk; `Overhaul.md` stops at day 28; nothing says which of D40, D42, D45, D46 and D47 hold in Valen. | Finding 8 |

**The seat's questions, in a line each.**

- *What does a player want in month 2?* **Judged:** a named aim further off than a build timer, an opponent who can lose, and a far place to send to. The documents hold all three, as Arden's (7.5, 7.6). Valen has none.
- *When does the last new verb arrive?* Day 24: reinforcements sent on a governor's request. **Measured**, the normal balanced listing.
- *What drains what has been gathered?* Nothing. Home's store goes from 174/82 on day 28 to 843/406 on day 56. **Measured**, C3.
- *What follows the end of research?* Nothing. D109's "regions, propellant and campaigns" have no rule in Valen.
- *When does light delay first decide anything?* Not in the first year as laid out. The earliest candidate is a colony at Tessaly, about day 62 (finding 5).
- *What does a lone human do among AI empires?* Valen has none. Its raids are three scripted launches, the last on day 24.

**Every return mechanism, as pull or pressure.**

| Mechanism | Kind | Past day 28 |
|---|---|---|
| Build and research timers, "next news" | pull | research over by days 19 to 26; one to four builds a week |
| The stream of opportunities | pressure in form (each expires), made toothless on purpose (D121) | all that is left |
| The colony's daily summary | pull | nothing new after week 5 |
| A governor's requests (D114) | pull | none after week 5 |
| Raids | bounded pressure (D12, D13, D42) | none after day 26 |
| The two-week lapse of an account with no milestone (D46) | pressure | not built in Valen |
| Honours at an age's end (D25) | pull | contents open (question 12) |

## 3. Findings

**1. Day 29 is a wall. Unlisted. Bites next; one decision bites now. Bears on: complete, worth opening again.**
**Documented:** neither `Overhaul.md` nor `MvpPlan.md` names a stage or gate after B (`Evidence/OpenInventory-2.md:194`, with its search terms); the route's table ends at B (`MvpPlan.md:141`); D183 dropped G2 and its checks and moved them nowhere (`Overhaul.md:810`). G1B is played on the players' own saves as one run (D142, D159), so each tester's universe is still running on day 29. **Measured:** the last new kind of decision arrives on day 24; the last research item is queued between days 16 and 23 (the six listings); the scripted raids launch on days 3, 9 and 24 and none after (`CommonLogic/Tuning.h:568–578`). **Judged:** the gate asks whether people return through week 3; the design does not say what they return to in week 5. A page naming a stage after B would change this.

**2. The gate's measure cannot see a hollow visit. Unlisted. Bites now. Bears on: enough to do, worth opening again.**
D158 sends B back if more than about 1 visit in 5 is *empty*. **Measured**, C3, normal pattern: empty visits in weeks 5 to 8 are 3, 3, 3 and 2 of 28 (balanced) and 3, 5, 3 and 2 (rushed), so the measure passes for ever. Stream-only visits in the same weeks are 20, 23, 24 and 24 of 28. Decisions that are not stream cards: 7, 4, 2 and 2 a week; from day 33 every one is a Depot level, built to hold goods that cannot be spent. G2's dropped check, "at least one action in five is started by the player" (`MvpPlan.md:808`), would fail at 4 of 32 in week 6. It starts inside the gate (C2): in week 2, 21 of 28 visits are empty or stream-only in both orders; in week 4, 19 of 28 (balanced). From 12:30 on day 21 the listing reads "nothing may be built" on both moons. **Documented:** once research ends, a Survey find gives nothing ("its hours are lost", `GameLogic/OpportunityStream.cpp`) and a Body worth claiming costs 1 material for a claim nothing reads (`OpportunityStream.cpp:278`, `GameApp/OpportunityRail.cpp:76`); they are 5 cards in 10 (`Tuning.h:583–616`). **Judged:** this is the brief's lens exactly, a visit that is not empty and not worth making. In weeks 2 to 4 a trade for propellant can still matter, because the settler waits on it (`Overhaul.md:2460`); with the tree done and stores in the hundreds, no card can. G0's logs showing that people enjoy the cards would soften it.

**3. After day 26 nothing drains, threatens or is wanted. Listed open in parts (questions 11, 12, 14, 19). Bites next. Bears on: enough to do, worth opening again.**
**Measured**, C3: stores at day 56 are 734 to 870 materials and 349 to 415 propellant in the six runs, against 90 to 189 and 45 to 89 on day 28. Twenty-eight days of raids cost at most two Defences levels (C1). Home's net propellant on day 28 is +7.8 to +9.8 a day, the upkeep of 39 to 49 points of strength at the model's 0.2; each run builds two guard ships. The whole home group is 97 levels and 308 materials (C4), twelve days of day-28 income. **Documented:** D25's ladder is "first region, first expedition, first conquest" (`GameDesign.md:798`); the first two are done by day 23, and the third has no verb: `Overhaul.md` gives the player no strike (searched "strike", "attack", "conquer"; only D150's set-aside, `:506`), and `ShipErrand` has Move, Survey, Found, Trade, Leave and Govern. D161 keeps upkeep out of A and B. **Judged:** the 4 December line "nothing drains accumulated wealth" (F-15) is closed as a decision (D45) and wide open in the game that will be played.

**4. Research ends within a week of the first colony, and seven of its thirteen items unlock nothing. Outdated (D109's premise) and unlisted (the seven). Bites now and next. Bears on: complete, enough to do.**
**Measured**, C5: Picket buoy, Survey drone, Low-thrust drive, Hard-burn drive, Running dark, Convoy escort and Relief standing order are named nowhere outside `ResearchTree.h` and `.cpp`. They are 300 of the Lab's 456 hours and 55/28 of the tree's 92/48 (C4). The escort flies without its item (`MvpPlan.md:47`, "Escort's research gate is still to come"). **Documented:** the design gives them names and a branch's purpose only (`Overhaul.md:94–98`, `:2299–2301`; searched each name in the three documents), though D88 says every item unlocks "something the player then decides with". Thrust is fixed by ship kind (`CommonLogic/ShipKind.cpp:113`), so D22's choice between fast and slow, the Drive branch's whole purpose, is not in the outpost game. D109 says that by the tree's end "the decisions have moved up a level, to regions, propellant and campaigns"; **Measured**, the tree ends 0 to 7 days after the one colony is founded. **Judged:** a G1B player spends days 9 to 26 buying seven names, and the level above is not there to move up to.

**5. Light delay decides nothing in the first year as laid out. Listed open (question 18), with a wait that has gone stale. Bites next. Bears on: complete.**
**Documented:** Marrow is 5 light-minutes out and "feels far through governance and summaries, not through light-hours" (D144); Tessaly, 4.8 light-hours, is "for later". At Arden's Pale, 5 light-hours, 2.0% of the desk ruler's decisions differ with the delay off (93 of 4,667, `Playtests/Rules1-Checks.md:687`), under G1's own line of one in five (`MvpPlan.md:807`: "the delay is decoration there"). Question 18 waits on G1's play half, which is on hold (D87) on screens since retired. **Measured**, C1 and C6: a settler sent to Tessaly on day 29 founds about day 62. **Judged:** the first statement is carried for a year by flight times alone, and the question that would settle it waits on a test that will not run.

**6. Convoys carry nothing anyone needs. Unlisted. Bites next. Bears on: enough to do.**
**Measured**, C3: from about day 28 the freighter carries 30 materials to Marrow and 30 back every 4 d 1 h, 1.1 propellant a flight, under home's rule and the colony's own. **Documented:** D45 says a home never depends on a far region, and its trophy cargo, "found only far out", does not exist in Valen. **Judged:** a colony that sends home what home already has too much of is a reason for neither convoy nor raid.

**7. The lone human has no neighbours in Valen. Outdated. Bites next. Bears on: complete.**
**Documented:** D46 gives a neighbourhood four to six game-run empires and D47 three stages of opponent; `GameDesign.md:786` plays a month among "a trader, settler empires, and raiders". `Overhaul.md` holds none of them (searched "AI empire", "settler empire", "autopilot"). F-16 and F-23 were closed by decisions that Valen does not carry. **Measured:** the parts exist: the governor's autopilot (SB.5, SB.6), `Aim::Strike` (`CommonLogic/OperationPlan.h:30`) and a seeded raid generator (`GameLogic/RaidPlan.h:83`).

**8. The long game is written for a world the game no longer starts in. Outdated. Bears on: will the documents hold.**
**Documented:** every worked example past week 4 is Arden's: 5.1 (week 6), 5.3 (month 3), 7.1 (week 8), 7.5 (month 2). `Overhaul.md` has no honours, ages, chronicle or ladder (searched each). D193 makes Marrow a moon of Hollin while D90 calls a governed colony "another bound group".

## 4. Solutions

### 4.1 For finding 1: name the stage after B

- **Do nothing.** G1B ends on day 28 and its players' universes run on into C3's weeks.
- **Smallest.** One page, "Stage C: the first age", with the order below and a gate; and a decision on what a tester is told on day 28.
- **Largest.** Build month 2 before G1B. It delays the gate that is next.

**Recommended: the smallest, before G1B opens.** The order the page would give, each step needing the one before: (1) the aim: the ladder and the age's length; (2) the measure of 4.2; (3) an opponent who can lose (4.3); (4) the drain, entering with the first fleet; (5) the rest of the tree, Drive first (4.4); (6) the far place (4.5); (7) neighbours on the governor's autopilot (D47's stage two).

*How it plays.* Day 28, 22:30, the last visit G1B measures. The colony's summary ends: "The first age runs to day 90. Ahead: the base that raided Marrow." Day 29, 08:00: the rail's first card is the ladder, not a trader's offer.

*Statements.* 1, 3, 5: untouched. 2: served, an aim is intent. 4: a ladder is pull; an age's end is a date and nothing is lost by missing it (D48). No trade.

*Cost.* One PR, documents only. Three owner's decisions: the age's length, the aim, the gate.

*Test.* At G1B's close ask each player what they mean to do next week. It worked if every answer names something the game holds.

### 4.2 For finding 2: count the visits worth making

- **Do nothing.** D158 passes while 9 visits in 10 are hollow.
- **Smallest.** The model's checks and SB.12's report print, beside empty visits, the visits with a decision that is not a stream card.
- **Larger.** Also stop offering Survey finds once the tree is done, and Bodies worth claiming until something reads a claim.

**Recommended: the smallest now, the larger in stage C.** The larger is a subtraction: the stream halves, empty visits rise honestly, and D158 fires as written.

*How it plays.* The report reads: "Week 6, normal, balanced: 28 visits; 3 empty; 23 stream-only; 2 other." In play, day 40, 12:30: the rail no longer offers a find whose hours are lost.

*Statements.* 3: served, the report stops calling a hollow visit full. 4: served; fewer cards is less to dismiss. 1, 2, 5: untouched. No trade.

*Cost.* One PR to the tool and report (documents and tools). One PR to the stream's mix (rules; it changes a pinned draw, so the model's baselines move). One owner's decision.

*Test.* Baseline, C3: non-stream decisions 4, 2 and 2 a week in weeks 6 to 8. **Judged** target for stage C: one visit in two with one, about 14 a week.

### 4.3 For findings 3 and 7: an opponent who can lose

- **Do nothing.** Stores pass 800 by day 56 with nothing to spend them on.
- **Smallest.** Show D25's ladder on the rail, its third rung marked "not yet". Honest, and it promises.
- **Recommended.** D47's first stage in Valen: the base can be found and struck, falls, and is seeded again farther out; its raids come from the seeded generator. Upkeep enters with the fleet.

**This reopens two set-asides,** D150's ("a raiders' base that can be found and struck") and D120's ("recurring raider pressure"). The new evidence: both were set aside for weeks 2 to 4; C3 shows what the stream alone gives after them; and the autopilot, the Strike aim and the generator now exist.

*How it plays.* Day 29, 08:00: the survey ship is sent down the day-24 raid's track at 1 g and arrives at 08:31 on day 31. At 12:30: "Base found. Guard: 2 points, seen 4 minutes ago." The player orders guard ships up to four points, 30 materials and 12 hours each. Day 33, 08:00: the strike leaves, 7.5 propellant, its end condition "return after its first engagement" (D40). It lands at 08:31 on day 35; after three days of siege (7.5's figure) the base falls on day 38. The Chronicle reads "First conquest, day 38". A base seeded at 2 AU is four days and 15 propellant away.

*Statements.* 1: served; each re-seeding is farther. 2: served; the strike is an operation (D40) decided once. 3: served. **4: a named trade.** Seeded raids are pressure. It is the bounded pressure D12, D13 and D42 already accept: nothing in under 24 hours, a reserve that cannot be plundered, a home that cannot fall. The strike itself is pull. 5: served; it reuses three built things.

*Cost.* About five PRs: the strike errand (rules, save, wire, so an ADR), the base's state and re-seeding (rules, save), the send sheet and rail cards (screens), the model's strike policy (tools), the documents. Three owner's decisions: reopen the set-asides, the upkeep rate (question 11), the ladder.

*Test.* The model with a strike policy, to day 56. It worked if home's store stays under two weeks of output (D45's limit, about 350 materials) against C3's 843, and non-stream decisions reach 4.2's target.

### 4.4 For finding 4: no item without a rule

- **Do nothing.** G1B's players research seven names.
- **Smallest.** Withhold the seven from G1B's build, or show them as "not yet". The tree is then six items and ends with the charter, on day 8 or 11 (C1).
- **Recommended.** The smallest now; in stage C give the branches their rules one at a time, Drive first.

*How it plays.* Day 62: a relief of four guard ships for Tessaly. With Low-thrust drive the send sheet has three rows: 1 g, 16 d 21 h, 63 propellant, a week of home's surplus; 0.3 g, 30 d 19 h, 34; 0.1 g, 53 d, 20 (C6). That is D22, decided once and lived with for weeks.

*Statements.* 1: served. 2: served. 3: untouched. 4: untouched; a longer flight is a longer wait, never a penalty. 5: served by the subtraction; the Drive rule is one rule doing D22's and D88's jobs.

*Cost.* The smallest: one PR (rules and one screen; a save that already holds a withheld item needs a stated rule). Drive: two PRs (rules, wire for the order's thrust, send sheet). Owner's decisions: withhold or mark; and what Hard-burn does, since D22 makes 1 g the most a warship can do.

*Test.* C5 run again returns a reference for every item on offer. In play, G2's dropped line: no single thrust in more than four moves of five.

### 4.5 For finding 5: ask question 18 of Valen, then send the second colony far

- **Do nothing.** D144 stands: far means governed. The first statement rests on flight times.
- **Smallest.** Re-point question 18: run D38's comparison headless on Valen, a governed colony at Tessaly with the delay on and off.
- **Recommended.** The smallest first. Only if it clears G1's line, make stage C's second colony the far one.

*How it plays.* Day 29, 08:00: a charter settler leaves for Tessaly at 0.3 g, 8.6 propellant for the flight. The sheet says "Lands day 60, 03:00. Founded day 62, 03:00. News from there is 4 h 49 old." The colony's card (D42) reads "Cannot be relieved: help 16 d 21 h." Day 70, 14:00: a raid is sighted there. The governor digs in on its temperament; the seat reads of it at 18:49; an order sent at once lands at 23:38. What decided the raid was the plan set on day 62.

*Statements.* 1, 2, 3: this is their first full showing in Valen. 4: served; a month's flight is something to expect, and pull. 5: no new rule. No trade, and the clock is not compressed.

*Cost.* The comparison: one PR, tools and documents, and one owner's decision to move question 18's wait. The colony: a second colony was set aside for B (D143), so one more decision and about two PRs (rules, screens).

*Test.* G1's own line: at least one decision in five differs with the delay off. **Judged** risk: it may fail as the Pale did, because a governor answers everything. If so the lever is what a governor must ask (D114), a request that takes 9 h 38 there and back.

## 5. What should not change

1. **Research ends, and no item is a percentage (D109, D88).** The trouble is seven unfinished items, not a finite tree.
2. **Attendance does not pay (D121).** Month 2 must not be filled by a faster or richer stream; C3 shows what cards alone give.
3. **Tessaly stays 4.8 light-hours and a month's flight away (D1, D144).** It is the one dated thing a player could look forward to.
4. **The protections (D11, D13, D42).** Whatever month 2's opponent is, it never costs the home.
5. **D161's test for upkeep:** it enters when it changes something a player sees. A fleet is when.

## 6. Scores

| Dimension | Score | Basis |
|---|---|---|
| Completeness of the first four weeks | 3 | Weeks 2 to 4 only, through the model: founded in all six runs, the raid held; seven items without rules |
| Completeness after day 28 | 1 | No stage, gate, aim, opponent or drain |
| The core loop, from day 29 | 2 | Decide, wait, read works; nothing is left to decide |
| The player's agency, from day 29 | 2 | One to four choices a week that are not cards |
| Long-term progression | 2 | The 4 December score stands: the frame is decided (D25, D45 to D48) and none of it is in Valen |
| Respect for the player's time | 4 | D121 holds on the model; nothing punishes absence |
| The pull to return, from day 29 | 1 | Every pull mechanism has run out by week 5 |
| The documents' sustainability | 2 | For the long game only: finding 8 |

Onboarding and visual interest were not studied.

## 7. Questions for the owner

1. What does a G1B player meet on day 29: does the run go on, and is it kept?
2. How long is the first age (question 12)? About 90 days is this seat's suggestion.
3. Is month 2's aim conquest (the base), reach (Tessaly), or both; and which first?
4. May the seven items without rules be withheld from G1B's build?
5. What does Hard-burn drive do, when D22 makes 1 g the most a warship can do?
6. Does upkeep enter with the first strike fleet (D161's test, question 11)?
7. May question 18 be asked of Valen, since its wait is on retired screens?
8. Is Marrow still "another bound group" (D90) now that D193 makes it Hollin's moon: where does far begin?
9. Do D46's four to six game-run empires exist in Valen, and where?
