# Seat 2: the visit, its pacing and the return

Design review of 14 December 2026. One seat, working alone. Every pacing figure here is the model's greedy player, not a person; D141 says the same of its own count (`Overhaul.md:409`). Nothing was played.

## 1. What was read and run, and what was not

**Read.** `Brief.md`. `GameDesign.md` 1, 2, 7.6 to 11. `Overhaul.md` 2.1 to 2.14, 2.16, 3.1, 4. `MvpPlan.md` to line 205, and 15. `UIDesignSystem.md` 6.2. `Evidence/Pacing/` (README, stage B's checks, two listings), both decision ledgers, `PriorReviewClosure.md`. `Tools/OverhaulTuning/` whole. In code: `GameApp/EventRail.cpp` 290 to 410, `GameLogic/OpportunityStream.cpp` 240 to 292, `CommonLogic/ResearchTree.h`, `GameApp/VisitTracker.h`, `Tools/G0Report/Report.py` and ADR-038 by search. The texts of nine shots, and the picture `p-played-base-d7-1900`.

**Run.** From `/tmp/claude-0/s/316927279272/scratchpad/seat2/`, on an unchanged copy of `Tools/OverhaulTuning/` imported as a module, as `Evidence/Pacing/README.md` does:

- `python3 ClassVisits.py --offers`: the classes. With `--list --pattern P --order O --firsts` it writes every visit, and what is awaited at its end with the hour it lands (`out-<pattern>-<order>.txt`, six files beside the script).
- The same with `--as-built`, `--no-saving`, `--decline-offers`, `--no-idle-offers`, `--absent A,B`, `--governor-acts H`.
- `python3 SailDate.py` and `python3 Daily.py`.

The probe's count of empty visits equals the model's in all six runs (normal balanced 2, 5, 1, 2 by week).

**Not read or run.** `OpenInventory-1.md`, `OpenInventory-2.md`, `DocumentMeasures.md`, the 4 December review beyond its scorecard, `Design/Playtests/`, `Overhaul.md` 2.15, 2.17 past its opening and 2.19, `Interface.md`, `Tutorial.md`, the other seats' files. The game was not built. No figure of the model was changed: the three changes tried are overrides in the probe.

**The rule** (one class a visit, the highest that applies):

- **T, a threat answered:** an answer to a raid, a reinforcements request answered or its guard sent, a change of project to Defences on a sighted raid.
- **N, an outcome read:** since the last visit something landed that the player set in motion or was warned of: a survey, a founding, a raid resolved, research done, a settler, guard or convoy landing. A module level or a ship finishing is routine, not news.
- **C, a live choice:** a standing answer, plan, supply rule or request answered; a research pick with two or more items open; a build or ship ordered while another affordable option was left unbought.
- **U, upkeep:** builds, research, ships or sends with none of the above.
- **F, offers only.** **E, empty:** no decision, which is D158's measure.

Worth making is T, N or C. **Judged:** N is generous, since any research item counts; a level finishing would count too if play shows people return for one.

## 2. The premises

1. **Dull during and between visits: supported for weeks 2 and 4, on the normal and keen patterns.** Not for week 1, nor for the busy pattern outside week 2. **Measured:** table 1.
2. **More interaction is what it lacks: not supported as worded.** The dull stretch already holds interaction: 30 of the normal pattern's 56 visits in week 2 are offers only. What it lacks is something to expect and a choice with a consequence. **Measured:** in the normal rushed run nothing news-grade is pending from d12 08:00 to d17 08:00, and week 2 holds one visit of class C.
3. **Not interesting to look at:** not tested.
4. **Incomplete in ways that matter now: supported in part** (findings 3, 4, 6).
5. **The documents will not carry the rollout:** not tested. Three observations, for the seat that does: `Overhaul.md:137` says requests fill week 2, and they first arrive on day 20 to 23; `MvpPlan.md:800` still lists a column D238 removed (`MvpPlan.md:76`); the documented command for stage B's listing stops (`Evidence/Pacing/README.md:14`).

**The 4 December review, audited.** F-25, "waiting has an end and no middle", stands and is now measured (finding 2). F-01's test of one action in five was dropped with G2 (D183); the per-visit count of live choices here is its nearest heir. F-18's absence yardstick is still unset (`GameDesign.md:843`); finding 3 gives it a figure.

## 3. Findings

**Table 1. Visits by class, both orders together. Measured:** `ClassVisits.py --offers`.

| Pattern, week | Visits | T/N/C | U/F/E | Not worth making | D158's empty |
|---|---|---|---|---|---|
| keen 1 | 86 | 2/16/14 | 2/25/27 | 63% | 33% |
| keen 2 | 98 | 2/12/6 | 5/40/33 | 80% | 36% |
| keen 3 | 98 | 0/8/19 | 10/29/32 | 72% | 34% |
| keen 4 | 98 | 2/7/10 | 9/39/31 | 81% | 37% |
| normal 1 | 50 | 2/15/9 | 2/18/4 | 48% | 10% |
| normal 2 | 56 | 2/10/4 | 4/30/6 | 71% | 14% |
| normal 3 | 56 | 0/7/18 | 6/22/3 | 55% | 5% |
| normal 4 | 56 | 2/6/10 | 7/27/4 | 68% | 7% |
| busy 1 | 24 | 2/13/3 | 1/5/0 | 25% | 0% |
| busy 2 | 28 | 2/10/1 | 3/12/0 | 54% | 0% |
| busy 3 | 28 | 0/5/14 | 1/8/0 | 32% | 0% |
| busy 4 | 28 | 3/8/10 | 2/5/0 | 25% | 0% |

**Table 2. By run. Measured:** the same command.

| Run | Longest run of visits not worth making | Longest stretch with no news pending | "Next news" would name news / a routine level / nothing |
|---|---|---|---|
| keen rushed | 17, d12 09:30 to d14 14:30 | 2.4 days | 74 / 110 / 6 |
| normal rushed | 19, d12 12:30 to d16 22:30 (4.4 days) | d12 08:00 to d17 08:00 | 45 / 55 / 9 |
| busy rushed | 4, d13 08:00 to d14 20:00 | 2.5 days | 27 / 21 / 6 |
| keen balanced | 14, d11 17:00 to d13 14:30 | d21 07:00 to d24 12:00 | 84 / 104 / 2 |
| normal balanced | 6, d9 18:00 to d10 22:30 | d21 08:00 to d24 12:30 | 48 / 58 / 3 |
| busy balanced | 4, d14 08:00 to d15 20:00 | 2.5 days | 18 / 32 / 4 |

**What is awaited at a visit's end**, normal rushed, from `out-normal-rushed.txt`: d12 12:30 to 22:30, Shield 4 at d12 23:50. d13 08:00 to d14 22:30, Shield 5 at d15 01:00. d15 08:00 to d16 22:30, eight visits: nothing in flight at all; the settler is docked and its send has no date. d17 08:00, the send: the settler lands d21 09:07, Marrow is founded d23 09:07.

**First days** (normal balanced, `--firsts`). Verbs: d1 six (build, order a ship, pick research, standing answer, send, Shield); d2 an offer, a Settler; d3 answer a threat; d5 build at a second base; then none until d10 22:30, the charter's settler; d13 22:30 found a far colony with a plan and temperament; d17 Freighter; d19 Guard ship; d20 supply rule and a project request; d22 a founding request; d24 reinforcements and a change of project; d25 Depot. News: ten kinds by d11 10:31 (level, survey, research, scout sighted, founding, scout resolved, Marrow surveyed, raid sighted, charter, raid resolved); then no new kind until the settler lands, d17 23:37 (rushed: d21 09:07); the first request d20 02:31; the guard and the colony's raid on d26.

### The findings, ranked

**1. D158 counts the wrong thing, and it moves the wrong way.** Kind: unlisted. Bites: now, since G1B reads it (`MvpPlan.md:201`). Questions 2 and 4.
- **Measured:** on the normal pattern 5% to 14% of visits are empty in every week, inside D158's one in five, while 48% to 71% are not worth making (table 1). What turns an empty visit into a counted one is an offer: class F is 36% to 54% of the normal pattern's visits.
- **Documented:** that is the stream's stated job: it "fills the quiet visits" (D120, `Overhaul.md:272`) and "brings the model's empty normal visits in week 2 down to about 1 in 10" (`Overhaul.md:2481`).
- **Measured:** `--no-idle-offers` withdraws the 29 to 33 of 108 offers that can do nothing (finding 5). The normal pattern's empties rise from 10/14/5/7% to 12/21/16/27%, past one in five in weeks 2 and 4, while its visits worth making go from 52/29/45/32% to 54/34/54/32%. A subtraction that costs the player nothing reads as a failure.
- **Measured:** the build already asks "Did you want this visit?" at the end of each (`GameApp/VisitQuestionsScreen.cpp:92`) and logs the answer (`CommonLogic/RunLog.h:31`). `Tools/G0Report/Report.py` does not read it (search for "want": none).

**2. The wait for the colony has no date and nothing in flight.** Kind: listed open (`Overhaul.md` 4, item 6), under-measured. Bites: now. Questions 2 and 4. Dull for a normal-pattern player, days 12 to 17.
- **Measured:** tables 1 and 2; and eight visits in a row at which the rail would read "Nothing is due" (`GameApp/EventRail.cpp:403`; `d-idle-base-d7-1900` shows the text).
- **Measured:** `SailDate.py`: from the charter to the send is 2.4 to 9.3 days. `--no-saving`, the other bound, founds on d25 to d28 or not at all (busy rushed), with a run of 3.4 days on both normal orders.
- **Documented:** SB.1 calls the strict saving "an upper bound on the cost" (`Overhaul.md:2465`); a newcomer following the hints founds on day 22 (`MvpPlan.md:62`).

**3. Two days away at the wrong moment sacks the colony.** Kind: unlisted. Bites: now; it is built. Question 4. Trade: statement 4.
- **Measured:** `--absent 24,26`: the colony is sacked on d27 22:39 in five runs of six; `--absent 24,25`, one day: in one of six; `--absent 24,27`: in all six. A guard's flight is 2 d 5 h, so it must leave by d24 17:30, about 7 h 30 after the sighting; the busy pattern's lands after the raid (`StageB-Checks.txt`).
- **Documented:** the loss is meant (D150, `Overhaul.md:499`), and an outpost's siege runs 24 hours (`Overhaul.md:388`). The home has a standing answer; on "grow" a governor builds no Defences unless its request is granted (D147, `Overhaul.md:472`).
- **Measured, by contrast:** `--absent 8,13`, five days away in week 2, leaves four runs of six a home siege with seven days to answer, and moves the founding by at most 3.4 days. The home waits; the colony does not.

**4. "Next news" names the soonest thing, not the next news.** Kind: outdated against D50. Bites: now. Question 4.
- **Documented:** "At the end of every visit the game states" it (`GameDesign.md:76`).
- **Measured:** the rail takes "the soonest of what is due after now", builds included (`EventRail.cpp:382`), so it would name a routine level at 55 of 109 visit ends on normal rushed, and at 54% to 77% across the runs with finding 6 counted; the next news-grade landing is over 24 hours off or absent at 43% to 50% of visit ends (table 2's command). It is the panel's sixth group (`UIDesignSystem.md` 6.2) and is not on the phone's first screen (`p-played-base-d7-1900`). The overhaul has no end-of-visit moment: "Done for now" survives only in the retired desk (search of `Overhaul.md` and `UIDesignSystem.md`: none).

**5. The offers are pressure by form, half hold no trade, and they are not optional.** Kind: outdated against D120 and D121. Bites: now. Questions 2 and 4.
- **Measured:** an offer counts in "N NEED YOU" under an "Expires" stamp (`d-played-base-d7-1900`: "3 NEED YOU", three offers; D170).
- **Measured:** `--offers`: 53 of the 108 decided in a run are a free survey find or a claim. A claim costs 1 material and nothing reads it (`OpportunityStream.cpp:278`; search of the code for `BodyWorthClaiming`: the stream, the rail's text and tests). A find with no research under way loses its hours (`:289`); up to nine arrive after research has ended.
- **Measured:** `--decline-offers`: the normal balanced home ends at 37 levels, not 63, and founds on d26, not d19. `Daily.py`: one visit a day misses 16 of 108 and ends with 43 to 52 home levels against the busy pattern's 59 to 60.

**6. Seven of thirteen research items change nothing in the build G0 and G1B will play.** Kind: listed open in code only (`ResearchTree.h:38`: "stage B for the rest"), against D88. Bites: now. Questions 1 and 2. **Measured:** search for `ResearchItem::` outside `ResearchTree.*` and the tests finds six items read. `--as-built`: the normal pattern's visits not worth making become 52/77/61/70%, and the longest run 22 visits, d11 18:00 to d16 22:30.

**7. Week 4 is the ceiling again.** Kind: listed open (`Overhaul.md:274`). Bites: next. Questions 1 and 4. **Measured:** research ends on d21 on keen and normal balanced (D109); 32 of normal balanced's 109 visits end with nothing left to build at home, with 176/83 unspent in a store of 310/140; nothing news-grade is pending for 3.2 days before the raid is sighted.

**8. Nothing outside the game says that news has landed.** Kind: listed, as out (`MvpPlan.md:124`). Bites: later. Question 4. **Measured:** search for "notif", "toast", "badge", "tile" in the design documents, the ADRs and the code: that one line. For "streak", "daily reward", "login", "bonus" in the design documents: none. **Documented:** G1B counts returns "without being asked" (`MvpPlan.md:201`), so until that gate is played this absence is correct.

**9. The measures that would have seen findings 1 and 4 were dropped.** Kind: outdated. Bites: now. Question 5. **Documented:** G2's "one expected report landing per visit" and "one action in five started by the player" (`Overhaul.md:816` to `:817`), and `expected_reports_landed` (ADR-038, D238).

### Return mechanisms, classed

| Mechanism | Class | Note |
|---|---|---|
| Builds, research, flights and foundings landing at a stated hour (D50, D95) | Pull | An outcome set in motion |
| "Next news" (D50) | Pull, weak as built | Finding 4 |
| A trader's ship docking after an offer is taken (D125) | Pull | |
| A governor's project and founding requests, "No deadline" (D244; `t-base-request-sheet`) | Pull | |
| A colony's daily summary (D145); a colony fading by its report's lateness (D250, D257) | Pull | The report is late, not the player; nothing is lost |
| The chamberlain's hints (D182, D261) | Pull | No clock |
| Offers that expire in 14 to 24 hours (D120, D170) | Pressure | Free at two visits a day; finding 5 |
| A store at its limit loses output (D127; the rail: "What passes 150 is lost") | Pressure, latent | 0/0 lost in all six runs; up to 22/0 after five days away |
| A raid on the home: two days' warning, a standing answer, a 7-day siege (D163, D172) | Pressure, softened | It waits |
| The raid on the colony and its reinforcements request (D150, D213) | Pressure, hard | Finding 3 |
| Dormancy and lapse (D26, D46) | Pressure, far | Past day 28 |
| Notifications, streaks, login rewards | Absent | Searched: none |

## 4. Solutions

### For finding 1: measure the visit worth making

- **Do nothing.** G1B passes D158 on runs like these and learns of the dullness from the debrief alone.
- **Smallest.** `Report.py` prints, by week, the share of visits answered "no" to "Did you want this visit?", the share that are offers only, and the longest run of either.
- **Larger.** The build logs news-grade landings per visit, and D158's criterion is rewritten on the three classes.

**Recommended: the smallest, read beside D158 at G1B.**
*How it plays.* Day 14, 12:30. Nothing to decide; the player closes the game and taps "No" to "Did you want this visit?". Week 2's line reads: 28 visits, 3 empty, 16 offers only, the count answered "No", longest run 19. D158 alone says one in nine, pass.
*Statements.* 1, 2, 3, 5: untouched. 4: served, since a visit is no longer scored for its taps.
*Cost.* One PR, the report and its test; documents. One owner's decision, the share that sends B back. No rules, save, wire or screens.
*Test.* Run it on the first real week of logs. It works if it separates what D158 cannot, as the model's 5% to 14% against 48% to 71%. A figure to aim at, **Judged:** on the normal pattern no run longer than two days (now 4.4).

### For finding 2: give the wait a line

- **Do nothing.** The player saves blind for 2 to 9 days, or spreads spending and founds in week 4.
- **Smallest.** One card in the rail's Upcoming group once the charter is done: the expedition, what it still lacks, and what moves it.
- **Larger.** Change a figure, a cheaper cargo or a richer Ice works. It moves the founding and brings week 4's ceiling earlier; untried here.

**Recommended: the smallest.**
*How it plays.* Day 8, 08:00, the charter done at midnight. Upcoming reads: "Marrow expedition. Short 19 propellant. At today's 3.0 a day, about Day 14 19:00; a trader's load of 4 brings it 1 day 8 hours nearer." Day 13, 18:00: a trader offers propellant, and taking it moves the line. Day 17, 08:00: "Ready to sail."
*Statements.* 1: untouched. 2: served; the plan is stated before the event. 3: served only if the line gives its basis. **Measured**, `SailDate.py`: a plain projection is wrong by up to four days either way, and on this run said d14 19:13 for a send on d17 08:00, so it must read as an estimate. 4: served; a plan coming due is pull. 5: untouched.
*Cost.* One PR in `GameApp`; screens only. No owner's decision beyond the wording.
*Test.* G0's debrief, questions 11 and 14 (`MvpPlan.md:829`). The figure: visit ends with nothing dated to wait for, now 9 of 109 on normal rushed, fall to none.

### For finding 3: let the governor take its own advice

- **Do nothing.** D150's loss falls on whoever is away on days 24 and 25.
- **Smallest.** A governor whose own change of project has had no answer for some hours makes the change and reports that it did; the hours come from the temperament (cautious at once, steady 12, bold never).
- **Larger.** A standing answer for each colony, as the home has.

**Recommended: the smallest.**
*How it plays.* Day 24, 10:00: Marrow's governor sights a raid of 1, landing d26 22:38, and asks for Defences 1 and for guard ships; home hears at 10:04. The ruler last looked at d23 22:30 and is away. At 22:00 the steady governor makes Defences its project. The raid lands and the colony holds; Defences 1 is lost. On day 27 the ruler reads the whole story, each line with its age.
*Statements.* 1: untouched. 2: served; the temperament chosen at the charter is the intent. 3: the report says who decided. 4: served. 5: served; the temperament gains a second job. **Trade named:** D150 wanted "a real loss" (`Overhaul.md:501`). For the absent it falls from a sack to one level; a bold governor keeps the whole risk, as a choice.
*Cost.* One PR in the rules, with tests; it touches the deterministic core, so it is the leader's. Whether the save changes was not checked. One owner's decision, the hours.
*Test.* **Measured**, `--governor-acts 12`: with `--absent 24,26`, `24,27` and `22,28` the colony holds in all six runs, where five or six were sacked; with nobody absent no outcome changes.

### For finding 4: "Next news" names the next news

- **Do nothing.**
- **Smallest.** The sixth group gives two lines, what is next due and the next news, and the phone shows the second under the panel's header.
- **Larger.** An end-of-visit line, D50's own words, on the screen that asks the two questions.

**Recommended: the smallest; the larger once G0 has answered question 11.**
*How it plays.* Day 17, 12:30. Today: "Research: Survey drone, Day 20 00:30". Proposed: "Next due: Survey drone, Day 20 00:30. Next news: the settler reaches Marrow, Day 21 09:07; heard 5 minutes later."
*Statements.* 1: served; the light-delay is in the line. 2, 5: untouched. 3: served. 4: served.
*Cost.* One PR in `GameApp`; screens only. One owner's decision: whether a level is news (question 2 below).
*Test.* The visit ends at which the line names a routine item, 55 of 109 on normal rushed, fall to none; G0's question 11.

### For finding 5: do not offer what can do nothing

- **Do nothing.**
- **Smallest.** A claim is not offered until something reads it; a survey find is not offered while no research is under way.
- **Larger.** Offers leave "N NEED YOU" for a quiet group of their own. D170 set that aside; the new evidence is finding 5's counts.

**Recommended: the smallest, after finding 1's change, or it will read as a regression.**
*How it plays.* Day 16, 08:00, normal rushed. Today: "2 NEED YOU", two survey finds with no research to hasten, both declined. Proposed: "ALL CLEAR", and the expedition's line below.
*Statements.* 1, 2, 3: untouched. 4: served; fewer stamps that expire. 5: served; a rule that did no job goes.
*Cost.* One PR in the rules; ADR-033's counts and the stream's pinned tests would move (**Judged**; not run). One owner's decision. No screens.
*Test.* **Measured**, `--no-idle-offers`: 108 offers become 75 to 79, and the normal pattern's visits worth making hold at 54/34/54/32%.

**Findings 6 to 8, in a line each.** 6: give each of the seven items its effect before G1B, or hold them out of the tree until they have one. 7: put to the seat on completeness. 8: nothing before G1B; after it, one notice a player opts into, at the hour of news the player set in motion and never for an offer, a store or an expiry. That is pull, in the client only.

## 5. What should not change

1. **Two visits a day are enough.** **Measured:** the busy pattern misses no offer, loses nothing above a limit and has the fewest visits not worth making.
2. **The home waits.** A standing answer and a 7-day siege carry five days away.
3. **No streak, no login reward, and no notice before G1B.**
4. **The dense first sitting (D262).** **Measured:** eleven decisions at d1 19:00, six dated things in flight; week 1 is 52% to 75% worth making on normal and busy.
5. **Requests with "No deadline", and the two questions at a visit's end.** The second is the instrument finding 1 needs.

## 6. Scores

| Dimension | Score | Why |
|---|---|---|
| Completeness of the first four weeks | 3 | Week 1 full; weeks 2 and 4 thin |
| Core loop | 3 | Set in motion, wait, read works in week 1; the wait loses its middle after day 11 |
| Player's agency | 2 | A live choice in 4 of 28 visits in weeks 2 and 4, normal balanced |
| Respect for the player's time | 3 | The home waits; the colony does not; most visits are not worth making |
| Pull to return | 2 | The pull named is often a routine level; the busiest caller is an offer that expires |

Not scored: the other five.

## 7. Questions only the owner can answer

1. At G1B, may the answer to "Did you want this visit?" stand beside D158's count, and at what share does B go back?
2. Is a level finishing news? D50's words say yes; this seat's rule says no.
3. Is D150's loss meant for the player who was away for two days, or only for the one who saw the request and refused it?
4. Is the wait of 2 to 9 days for the colony the intended pace of week 2, or an accident of the propellant figures?
5. May offers leave "N NEED YOU", reopening what D170 set aside?
6. After G1B, is one notice the player opts into, for news set in motion, in or out?
