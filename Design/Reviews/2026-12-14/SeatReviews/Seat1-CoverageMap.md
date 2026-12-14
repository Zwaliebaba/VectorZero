# Seat 1: the coverage map

Review of 14 December 2026. It decides nothing and mints no number; "stage C" is a working name.

Labels: **Measured** (with its command or file), **Documented** (path and line, D or ADR number), **Judged** (with what would change it). Nothing rests on recall.

## 1. What was read and run, and what was not

**Read in full.** This review's `SeatReviews/Brief.md`. In `Evidence/`: both decision ledgers, `OpenInventory-1.md`, `OpenInventory-2.md`, `PriorReviewClosure.md`, `Pacing/README.md`, `Pacing/StageB-Checks.txt`, `Shots/Index.md`. `GameDesign.md` (GD) sections 1 to 11, lines 1 to 943. `Overhaul.md` 1 to 2.12, 2.14, 2.16, 3, 3.1 and 4. `MvpPlan.md` "Paused", 1, 2, 3.11, 14 and 15.

**Read in part.** ADR-031, 032, 033, 034, 059, 068. The text files of eight screens: `t-base-lab`, `t-base-scout-answer`, `t-base-request-sheet`, `t-base-request-refuse`, `t-base-assault-sheet`, `t-base-walls`, `p-base-send`, `p-system-marrow`. Code, read only: `CommonLogic/ResearchTree.h`, `Order.h`, `ShipKind.h`, `Tuning.h`; `GameLogic/Universe.cpp`, `OpportunityStream.cpp`.

**Run.** The pacing model, from two scratch copies under `/tmp/claude-0/s/316927279272/scratchpad/seat1/`. `OT28/` is identical to `Tools/OverhaulTuning` (`diff -r`) and reproduces `StageB-Checks.txt`. `OverhaulTuning/` carries **one change, stated here: `Tables.py:279`, `B_LAST_DAY = 28` became `84`.** Its outputs are `b84.txt`, `b84-decision-mix.txt` and `b84-visits-normal-balanced.txt`, beside it. The model is a greedy player, not a person: past day 28 it shows what the rules offer, not what anyone feels.

**Not read.** `Overhaul.md` 2.13, 2.15, 2.17 past its head, 2.18, 2.19; `Interface.md`, `Tutorial.md`, `UIDesignSystem.md`; the decision log's own rows (the ledgers stand in); the 4 December review beyond its closure table and scale. No picture was opened; no build was played.

## 2. The premises

1. **It risks being dull: holds, from a date.** Measured (`b84-decision-mix.txt`, normal pattern, both research orders): the visits in a week that hold any decision other than an opportunity card are 12 to 14 of 26 in week 1, 7 of 28 in week 2, 12 to 17 in week 3, 9 to 13 in week 4, 3 to 5 in week 5, 1 to 3 in weeks 6 to 8, and none from week 9. So for the player who visits four times a day, 21 of 28 visits on days 8 to 14, and 25 or more of 28 from day 36, hold a card or nothing. Judged: the week-2 dip is listed (`Overhaul.md` 4, item 6); the slope after day 28 is not. A person who founds more than the model does would soften it.
2. **More interaction is what it lacks: not supported as worded.** Documented: the wire already carries 23 kinds of order (`Order.h:32-61`). Measured: no raid in any run takes more than one Defences level, and no base is sacked to day 84. Judged: what is missing is something to lose, a reason to extend, and an aim after the founding. A playtest in which players name "nothing to do" and not "nothing at stake" would change this.
3. **Not interesting to look at:** not tested.
4. **Incomplete in ways that matter now: holds in part.** Before G0 the gaps are few and small (finding 2, and two open-list entries). The large ones bite the week B ends. Measured (`OT28`, unmodified): all thirteen research items are done between 01:00 on day 21 and 12:31 on day 26 in the six runs, so a B player reaches the end of the decided game before B's last day.
5. **The documents will not carry the rollout: holds for the long game,** as far as this seat looked. Measured: GD's body cites eight of the 185 decisions D78 to D262 (`sed -n '1,943p' Design/GameDesign.md | grep -o "D[0-9]\+" | sort -u`) and never names Valen, Cradle, Marrow or the charter. Six entries of its open list are partly answered and still listed (section 3).

## 3. Findings

### The grid

**B** decided and built. **D** decided, not built in Valen. **P** provisional. **O** listed open. **–** absent. **X** outdated.

| | Build | Explore | Expand | Supply, trade | Fight, defend | Standing word | Other empires | Aim |
|---|---|---|---|---|---|---|---|---|
| First sitting | B, P | B | B | B | B | B | B | B |
| First week | B, P | B | B | B | B | B, P | B | B |
| Weeks 2 to 4 | B, P | – | B, P | B | B | B, P | X | B |
| Months 2 and 3 | – | O | D, – | –, O | D | D, P | D | – |
| First year | – | O | O | O | P, O | O | O | D, O |
| Never resets | – | O | O | O | O | O | O | O |

Notes, Documented unless marked:

- **Build.** Figures are provisional until G0. Measured: home stops at 76 module levels, the last ordered between day 51 and day 59. Research ends (D109). Tear-down is not built (ADR-031).
- **Explore.** Built and hollow: a survey writes a record that nothing reads (`Universe.cpp:1948-1953`; ADR-032:88). The Sight branch after Deep array is names only. Later: questions 9, 14, 15.
- **Expand.** Veil in the first week; the charter on day 8 to 11 and Marrow on day 19 to 23 (Measured); Splint by leave, built and not run. Afterwards "Tessaly for later". How many colonies or governors an empire may hold is absent: an `Overhaul.md` search finds lines 437, 439 and 2228 only.
- **Supply, trade.** The trader from minute 7 (D262). Convoys are built; one lands in one run of six (`Overhaul.md:2462`). Upkeep is out of A and B with no stage named (D161).
- **Fight, defend.** Defence only: walls and three scripted raids, the last landing at 22:38 on day 26 (`Tuning.h:567-578`). Nothing attacks afterwards. Valen has no strike (`ShipKind.h:52-60`). The long game (D13, D42, D43, D47; D14 and D54 provisional) is built for Arden.
- **Standing word.** One standing answer of three at home (`t-base-scout-answer`). The act-by rule awaits the owner (`MvpPlan.md:375`). Weeks 2 to 4 add the plan, a temperament (D247, provisional) and requests. Operations (D40) and accepted odds (D55) have no screen.
- **Other empires.** A trader and scripted raiders. GD 7.5's "labelled neighbours" on day 1 does not describe Valen. D47's stages are decided and not built here. Questions 7, 20, 21.
- **Aim.** Hints towards three things in flight (D50), the charter, the founding by day 28 (D261). After the founding, nothing. D25's milestones exist as two log rows (ADR-038), on no screen.

### Where the four weeks meet GD sections 5 to 7

1. **Doctrine against requests: they disagree.** GD 5.1 (D9, D41) has the governor apply the player's doctrine, so that being present buys nothing. In Valen a colony's standing answers are a temperament preset the seat cannot edit (D111, D247; ADR-068), and both reinforcements and the change of project to Defences are requests the seat must answer (D114). `Overhaul.md:2464` says the governor "digs in by itself"; Measured, in the model the project changes only when a visit answers the request (`StageB.py:413-416`, `564-570`). Measured: the busy player's guard lands at 01:10 on day 27 or 28, after the raid at 22:38 on day 26; keen and normal land it before. The trade against statement 4 is named nowhere. Measured also: the temperament changes no outcome (`StageB-Checks.txt`, eighteen rows identical across cautious, steady and bold; ADR-059, "Measured").
2. **Regions: the structure agrees, one rule is outdated.** A region is a bound group with one pool (D245). GD 5.3 makes what the player hears depend on distance; D145 makes it depend on governance. D51 gives an absent player's empire one autopilot; D152 gives the home none.
3. **Sieges: two rule sets.** Arden's settlements (GD 7.2) and Valen's bases (D135, D136, D163, D167, D172). GD 7.2 cites none of the second. Both are silent on a colony after its sack and on how a colony's clock grows.
4. **The seat: dormant, not contradicted.** It sits at Cradle, no errand moves it, and succession is absent from the overhaul. It wakes when Tessaly is settled.

### Day 29 and after

**No stage after B is defined.** Documented: the route table ends at B (`MvpPlan.md:141`); what is out of scope is "a later stage", unnamed (`MvpPlan.md:124`); D183 dropped G2's checks without moving them; `OpenInventory-2.md`, "After stage B", searched sixteen phrases and found none. For day 29 the design holds three things: GD sections 5 to 7, written for Arden before the overhaul; D109's "regions, propellant and campaigns", with no design in Valen; and Tessaly Reach "for later".

### The open list: what blocks, with an answer

| Entry | Bites | Proposed answer |
|---|---|---|
| Q18, layout or thrust | next | **Layout.** Its wait, G1's play half, is on hold on retired screens and cannot resolve. Valen already holds the answer: Tessaly Reach, 4 h 49 of light. 1 g stays. |
| Q1, the system's layout | next | Adopt Valen as built (D107, D193, D195) as the first neighbourhood, in one table of bodies. |
| Q14, what draws an empire outward | now, next | D45's third thing, already decided: a named consignment found far out, brought home by convoy, counted in the chronicle. |
| Q12, ages and honours | next | The milestone ladder first (S5); the age's length later. |
| Q11, economy | next | Upkeep on from the stage after B, at the 0.2 propellant a point a day the model carries (`Overhaul.md:2364`). |
| Q16, launch windows | now | They are back as a fact: D195's flights run 3 h 29 to 12 h 04, against D37's listed time "whatever the date", and neither cites the other. No planner; the send sheet says which way the figure is moving. |
| The act-by rule (`MvpPlan.md:375`) | now | It awaits G0's debrief, whose questions (`MvpPlan.md:810`) do not ask it. Add the question. |
| `Overhaul.md` 4 item 6, week 2 | now | Only play answers it. Report "visits holding a decision other than a card" beside D158's empty visits. |

Partly answered and still listed: Q4 (policy, summaries and requests: D110, D112, D114, D145), Q6 (plunder of a home: D163, D167), Q8 (the map exists: D105, D200, D232), Q9 ("revisited at the playtest", which is not owed), Q13 (D94 to D262), Q18's wait. Not blocking: Q2, Q3, Q5, Q7, Q10, Q15, Q17, Q19 to Q21.

### Ranked findings

1. **Nothing is defined after B, and the decided game runs out inside it.** Unlisted. Next, felt from week 4. Owner's questions 1, 2, 4. Measured: research done by day 21 to 26; last decision that is not a card on day 51 to 59; cards are 80% of the normal player's decisions in week 5 and all of them from week 9; home loses 493 to 616 materials and 214 to 275 propellant above its limit between day 8 and day 84 (`b84.txt`).
2. **Choices that cost and do nothing, met before G0.** Unlisted. Now. Questions 1, 2. Measured (`grep -rn` for the seven names over `*.cpp` and `*.h`, `Tests/` excluded): seven of thirteen research items have no effect in code: Picket buoy, Survey drone, Low-thrust drive, Hard-burn drive, Running dark, Convoy escort, Relief standing order. Documented: ADR-031:50 leaves each effect to "whoever builds its thing"; the Lab sells "Low-thrust drive | 3 materials, 2 propellant · 12 h" with no line on what it gives (`t-base-lab`). A claim, 2 in 10 of the cards at 1 material, does nothing (`OpportunityStream.cpp:278-279`; `Tuning.h:610-616`). Survey finds, 3 in 10, take hours off research and give nothing once it ends.
3. **The seams with GD 5 to 7 are disagreements never written as trades** (above). Outdated. One bites now (requests against statement 4), the rest next. Questions 1, 5.
4. **The open list no longer says what blocks.** Outdated. Now and next. Questions 1, 5. Six entries partly answered; Q18 waits on a test that cannot run; D40, D54, D55 and D56 are provisional with no test since D183.
5. **Nothing can be lost in 28 days, and nothing attacks after day 26.** Listed open for the colony (`Overhaul.md:2472`), unlisted for the home and for day 27 onward. Now and next. Questions 2, 4. Evidence as premise 2.
6. **Extending pays nothing the home can use.** Listed open (Q14). Now and next. Questions 2, 4. Measured: by day 84 the colony's stores are full at 520 to 530 and 250, and the freighter carries 30 units each way every four days between two full stores.
7. **No aim after the founding.** Listed open (Q12). Next. Question 4. Documented: "milestone" appears twice in `Overhaul.md`, both times about a log row (lines 903, 905).
8. **G2's dropped checks have no successor.** Unlisted. Next. Questions 2, 5. The inbox share (GD section 9, risk 8), five days away and three readers went with D183. Measured: D158's ceiling on empty visits passes for the normal pattern in every week to day 84, at most 5 of 28, because a card counts as a decision.
9. **Verbs retired with the Desk.** Unlisted. Next. Question 2. The operation, the choice of thrust (D22), accepted odds and pointing the array are on the wire (`Order.h`, kinds 0 to 9) and composed by no screen. Measured: `grep -rn "OrderKind::Operation" GameApp NeuronClient` gives two hits, both name tables.
10. **Absence is undefined for Valen.** Listed open in part (Q5's yardstick). Later. Question 4. Documented: no autopilot at home (D152 against D51).

## 4. Solutions

### S1. Write the stage after B (findings 1, 5, 9)

- **Nothing.** G1B is read with no next question written, and its fourth week measures a game that is ending.
- **Smallest.** Add the route's next row and its gate's question to `MvpPlan.md`. Documents only.
- **Recommended.** The smallest, with its content named from rules already decided and built for Arden: **stage C, "the raiders' base", days 29 to 56.** D47's seeded raiders replace the three scripted raids; the base is found, then struck by the first operation (D40) composed on the send sheet; "first conquest" is a milestone. Tessaly follows as the stage where delay first decides.

**How it plays.** Day 30, 08:00: a raid is inbound for Marrow, and the Deep array has fixed where it left from, a base 0.5 AU off, four minutes of light. The player queues three guard ships, 30 materials and 12 hours each, and leaves. Day 31, 22:30: the yard finished at 20:00. The send sheet offers "Strike the base. Arrives day 33, about 23:00. About 6 propellant. If outnumbered: turn back." Sent. Day 34, 08:00: the mark reads "arrived, day 33 23:04"; the report gives the outcome, when it happened and what the force knew.

**The five statements.** 1, distance is time: served; two days out, news four minutes old. 2, intent before events: served; the operation is the design's own form of it. 3, age and source: served; D40's dated marks. 4, the game waits: **traded in part.** Recurring raids are pressure; D120 set them aside for A, and D150 set the strikable base aside for B. The new evidence is the day-84 run, and the stage is C, not B. Walls that fight alone and one sack (D135, D167) keep the night safe. 5, few rules: served; no new rule.

**Cost.** Now: one documents PR and three owner's decisions (the stage, its gate's question, whether the two set-asides lapse after B). Built (Judged): six to eight PRs reaching the scenario's rules, the save and screens. The Operation order is already on the wire.

**Cheapest test.** Extend the model to day 56 with the stage's rules, as SB.1 did for B. It worked if the normal player's visits holding a decision other than a card stay at or above 1 in 3 through week 8 (today 1 to 3 of 28) and home's lost materials fall from 493 to 616 towards zero.

### S2. Offer nothing that does nothing (finding 2)

- **Nothing.** G0's players pay 12 hours for a name.
- **Smallest, a subtraction.** The Lab lists only the six items that unlock something, each with one line on what it gives. Claims leave the stream until a rule reads them.
- **Recommended.** The smallest, and a survey licenses a founding: one refusal, "not surveyed".

**How it plays.** Day 4: the player surveys Marrow, as the first week already prompts. Day 13, 22:30: the settler's send sheet lists Marrow, surveyed, founding on day 19 at 23:33; Splint beside it reads "Not surveyed. Send a survey ship first." The Lab reads "Freighter: carries 30 units between your bases." GD 2.2 already tells it so: "the survey reports ice, and the player orders a settlement ship".

**The five statements.** 1: untouched. 2: served; a survey becomes intent ahead of a founding. 3: served; the survey's record gains a reader. 4: untouched; no timer is added. 5: served; a rule with no job gets one, and seven names leave the screen.

**Cost.** One PR before G0's build is fixed (`MvpPlan.md:15`), one owner's decision. It reaches one screen, the stream's table and one refusal in the rules; not the save's layout. Taking claims out changes the stream's draw, so D158's figures are run again. Judged from the visit listing: no founding moves, since the model surveys first.

**Cheapest test.** A count: things offered with no effect go from seven items, 2 in 10 cards and every survey to none.

### S3. One table of which rule holds where (finding 3)

- **Nothing.** GD 5 to 7 and the overhaul go on describing two games.
- **Smallest.** One page, Valen against Arden: a row each for doctrine, regions, sieges and the seat, saying which rule holds where and by which decision. Documents only.
- **Recommended.** The smallest, and the unnamed trade put to the owner: a governor that foresees a siege changes its own project to Defences and reports it, "keep or change" (D41's form). Reinforcements stay a request.

**How it plays.** Day 24, 10:00: the raid launches for Marrow. The busy player next visits at 20:00. Today the request has waited ten hours, and the guard sent for it lands at 01:10 on day 27, two and a half hours after the raid. Under the recommendation the 20:00 visit reads: "Marrow's governor made Defences its project at 10:05. Keep or change." The request for a guard is still there to answer.

**The five statements.** 1: untouched. 2: served; the governor acts on a stated plan. 3: served; the act is reported with its time. 4: served, and this is the point; the trade D114 made silently is undone for defence. Named cost: one fewer decision in a quiet visit, which D114 wanted. 5: served; D41's "keep or change" is reused.

**Cost.** One documents PR; one owner's decision; then one rules PR reaching the governor, with no new screen.

**Cheapest test.** Rerun `StageB-Checks`: the busy rushed colony, today the only one to lose a level, should meet the raid as the keen colonies do.

### S4. Answer the questions that block, prune the rest (finding 4)

- **Nothing.** Q18 keeps waiting on a test that cannot run, and Q1 behind it.
- **Smallest.** Prune the six partly answered entries. Documents only.
- **Recommended.** The smallest, and the answer table of section 3 put to the owner, Q18 first.

**How it plays (Q18 as "layout").** Day 14, 17:00: the settler's send sheet offers Marrow, founding on day 20, and Tessaly Reach, "lands day 45 12:01, 4 h 49 of light". A player who takes Tessaly founds on day 47 at 12:01 and hears of it at 16:50. A request drafted there at 09:00 is heard at 13:49 and answered no sooner than 18:38. Nobody can run that colony by hand, and no thrust setting was needed to make it so.

**The five statements.** 1: served, by the map and not by a dial. 2: served; standing answers become necessary at Tessaly. 3: served. 4: served; a nine-hour round trip rewards nobody for hovering. 5: served; no rule is added.

**Cost.** One documents PR and about six owner's decisions, most of them "yes, as built". No rules, save or screens.

**Cheapest test.** The count of open entries marked now or next with no test and no stage reaches zero.

### S5. The milestone ladder (finding 7)

- **Nothing.** After the founding the player sets every aim alone.
- **Smallest.** The Log shows the two milestones already written (ADR-038) and names the next one.
- **Recommended.** About eight rungs from D25's own examples, each an event the logs already write: first session, second base, the charter, first colony in another group, first convoy landed, first raid turned at a colony, first far survey, first conquest. Each is dated in the chronicle (D48) and grants nothing.

**How it plays.** Day 19, 23:38: news of Marrow's founding reaches Cradle. The Log reads "First colony in another group, day 19. Next: land a convoy." Day 30, 10:12: the freighter lands at Marrow, and the next rung, "survey a far body", points at Tessaly Reach.

**The five statements.** 1: untouched. 2: served; a rung is an intent stated ahead. 3: served; each rung is dated. 4: served; a rung never expires and counts no streak, so it is pull, not pressure. 5: served; D25 and D48, reused. No decoration: one line in the Log.

**Cost.** One documents PR, one owner's decision, one screens PR; the Log's rows only.

**Cheapest test.** G1B's debrief: asked on day 21 what they are working towards, a player names something the game showed them.

## 5. What should not change

1. **The clock and 1 g (D1, D2).** No finding here is cured by speed; the home runs out of things to build, not of time.
2. **Research that unlocks and then ends (D88, D109).** An ending forces "then what"; an endless tree would hide finding 1.
3. **Walls that fight alone, and one sack (D135, D167).** They let S1 add a recurring enemy without taking the night back.
4. **Attendance does not pay (D121).** The slope after day 28 must not be filled with cards that reward showing up.
5. **Gates whose criteria are written before play.** Hence S1 is documents first.

## 6. Scores

On the 4 December scale, for the dimensions this seat studied.

| Dimension | Score | Why |
|---|---|---|
| Completeness of the first four weeks | 3 | Built end to end; unplayed; four things do nothing. |
| Completeness after day 28 | 2 | Much is decided for Arden; no stage carries it to Valen. |
| The core loop | 3 | Holds in the model to week 4; week 2 is thin. |
| The player's agency | 2 | The temperament, seven items and every survey change nothing. |
| Long-term progression | 2 | Ends on day 21 to 26; no rung after the founding. |
| Respect for the player's time | 4 | Night and absence are safe; one unnamed trade. |
| The pull to return | 2 | Cards are the only reason from week 6. |
| The documents' sustainability | 2 | GD's body and open list have not followed the overhaul. |

Onboarding and visual interest: not studied.

## 7. Questions that only the owner can answer

1. Is the stage after B the raiders' base, or Tessaly first?
2. Do D120's set-aside of recurring raids and D150's of a base that can be struck lapse after B?
3. Is question 18 closed as "layout", on Valen as built?
4. May a governor make Defences its project unasked and report it?
5. Do the seven research items without effect, and claims, leave the screens before G0's build is fixed?
6. How many colonies and governors may one empire hold?
7. What ends the provisional state of D40, D54, D55 and D56, now that G2 is not owed?
8. What is the yardstick for absence (question 5), and does it apply to a home with no autopilot?
