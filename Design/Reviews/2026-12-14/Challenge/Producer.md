# The producer's costing

Design review of 14 December 2026, Phase 2. Every proposal costed against the tree at `c1e5e02`. Nothing here is a decision.

**Read and opened:** the seats' brief, the list, `AGENTS.md`, `CLAUDE.md`, `MvpPlan.md` to line 93 with sections 2 and 15, ADR-054, every seat's cost lines, and the code, tests, rows and lines cited below. **Run:** `Model.py --stage b --visits` (it stops), `TestReport.py` (17 pass), `Report.py` on its fixture. **Not done:** no build, C++ test, preview or picture; the seats' other sections, and `Challenge/Figures.md` past its head.

**Labels.** M measured (opened or run), D documented, J judged. In the tables a reach is M and a count of pull requests is J: it assumes one change with its tests and its ADR's amendment, as SA.10's #66 carried the client's log and the tool together (`MvpPlan.md:36`).

**The places.** D237 has G0's newcomer play A and B as one run on one build (`MvpPlan.md:19`), and once that build is cut nothing that changes the save or the first week's rules goes in (`MvpPlan.md:15`). So the places are *now* (documents), *before G0* (before that build is cut), *after G1B*, and *stage C*, the stage after B. Nothing is placed between G0 and G1B: that is now an update during the run, which would change the screen under the measure (J).

## Three facts that set most costs

1. **A report's layout is the save's (M).** The seats' views and the messages in flight are saved. `CarriedSaveTests.cpp:66` holds a lifted stage-A save to its bytes, and ADR-065 added one field to a ship's report by a flag in a status byte for that reason (`ADR-065:11`, `:30`). An order's fields are packed the same way (`Order.h:144-148`). "Reaches the report" means the save, and the leader.
2. **The log is not kept (M).** A finished build or research is a line made in the client's memory by comparing one report with the next (`BaseFeed.cpp:132-153`, `BaseFeed.h:128`), and the screen feeds it only the latest (`SystemScreen.cpp:181`). The last visit's start (`VisitTracker.h:100-105`) and NEW (`ADR-047:163`) are in memory too. After a restart none remains; raid and offer lines are rebuilt from the view. Read, not run.
3. **The logs hold a count of orders, not their kinds (M).** `Visits.csv` has `actions_taken` (`RunLog.cpp:128`, `SeatReading.cpp:100-111`), `Choices.csv` takes four kinds of order (`HostedRun.cpp:318-415`), and `Events.log` writes "order N sent to place M" (`RunRecorder.cpp:421`).

## Table 1: reach, cost and place

| Proposal and form | Reach, verified | PRs | Owner's decisions | Place | Seat's cost |
|---|---|---|---|---|---|
| P-01 the report reads the two answers | Tools: `Report.py:104-123`; the column is written already | 1 | 0 | before G0 | right |
| P-01 who started; decisions that are not stream cards | Client's log (`Client.cpp:452`, `VisitsFile.cpp`, `RunLog.cpp:128`) and the tool | in that one | 0 | before G0 | wrong |
| P-01 the model prints the classes | Tools: `Model.py`, with `Evidence/Pacing/ClassVisits.py` folded in | 1 | 1 if a criterion | before G0 | right |
| P-02 hide the seven, or mark them "not yet" | Screens: `BaseFeed.cpp:308-354`. Tools: the model's research orders, and 3.1. The same either way | 2 | 1 | before G0 | wrong |
| P-02 claims and spent finds leave | Core: `OpportunityStream.cpp:92-109`, `Tuning.h:610`. Model: `Model.py:866-882` | 2 | 1, amends D120 | before G0, else after G1B | low by one |
| P-02 a survey licenses a founding | Core: `Universe.cpp:1028`, `ShipKind.h:63-80`; the send sheet | 2 | 1 | stage C | wrong |
| P-03 smallest | Screens: `EventRail.cpp:315-405`, `RaidRail.cpp:189-238`, `SystemScreen.cpp:230` | 1 | 0 | before G0 | right |
| P-03 two lines and overdue; the phone's strip | Screens: that function, and `EventRail.cpp:610` | in that one | 1 for the lines | before G0 | right |
| P-03 ship tags; the expedition line | Screens: `MapMarks.cpp`, `SystemView.cpp`; the line reads what the charter's hint reads (`ChamberlainHint.cpp:379`) | 1 each | 0 | before G0, the tags ahead of H1 to H9 | right |
| P-03 the seven-day line | Screens | 2 | 1 | after G1B | right |
| P-04 offers leave the count | Screens: `OpportunityRail.cpp:186`, `EventRail.cpp:104-200`, `:578` | 1 | 1, amends D170 | before G0 | right |
| P-04 an offer is a place | Core, save, the order's layout, screens, model, hints | 4 to 5, ADR | 3 to 4 | stage C | wrong |
| P-05 own hours and a heading | The hours are drawn (`EventRail.cpp:123`); the heading needs a kept record | 2, ADR | 1 | after G1B | wrong |
| P-05 NEW outlives a restart; the time-lapse | That record; the time-lapse adds screens | in those; 2 to 3 | that one; 1 | after G1B | right; the ADR missed for NEW |
| P-06 | Screens: `BaseFeed.cpp:132-153`. What the raid cost is in no report | 1 to 2 | 0 | before G0: survey and landing | right |
| P-07 | Screens: `SystemScreen.cpp:146-151`; the handoff (ADR-050) | 1 | 1 | after G1B | right |
| P-08 words; the cards and BESIEGED | Screens: `MapCaption.cpp:117-145`, `RaidRail.cpp:189-238`, the header; shared: `Briefing.cpp:177-290`. "lost Fri 09:42" is in no report | 1 each | 0 | before G0 | right but for that tag |
| P-08 the raider's mark | Screens, one mark of art | 1 | 1 | after G1B | right |
| P-09 | Screens: `BaseScreen.cpp:1196` | 1 | 1 | after G1B | right |
| P-10 Seat 2's | Core: `Governor.cpp:391-470`, `Universe.cpp:3282-3294`; one saved value; the card; the model | 2 | 1 | after G1B | low by one |
| P-10 Seat 1's | The same, and a new card | 3 | 1 | after G1B | wrong |
| P-11 | Core, order, report, save, send sheet, hints | 3, ADR | 2 | stage C | wrong |
| P-12 the sheet tells the truth; standing orders at rest | Screens: `RaidRail.cpp:248`, `AnswerSheet.cpp`; a door to a sheet that exists (`BaseModel.h:419-421`) | 1 each | 0; 1 for the door | before G0 | right |
| P-13 the idle hint | Shared logic: `ChamberlainHint.h:26-46` and `.cpp`; `ChamberlainRail.cpp` | 1 | 1 | before G0 | wrong |
| P-13 B's hints when A's are spent | Shared logic; pacing | 1 | 1 | after G1B | right |
| P-13 three hints, the Lab sheet | Screens: `SiteSheet.cpp:79`, `:450-515`, the sheets' opening | 1 to 2 | 0 | before G0 | right |
| P-14 the page | Documents | 1 | 3 | now | right |
| P-14 the build | Core, save, wire, screens, model, hints, logs | 10 to 15, ADRs | several | stage C | wrong |
| P-15 the page | Screens; a dated chronicle needs the kept record | 2, ADR | 1 to 2 | after G1B | low by one |
| P-15 the sites | Core, save, writing | 3 or more | 2 | stage C | low |
| P-16 Seat 5's; Seat 1's | Tools: `StageB.py:649-653` plays no far colony. Seat 1's: documents | 1; in P-17 | 1 | now | right |
| P-17 | Documents | 1 | about 6 | now | right |
| P-18 step 1 | Documents, with `AGENTS.md:13-19` and `CLAUDE.md` | 1 | 1 | now | right |
| P-18 step 2 | `Build/`, `build.yml:640`, `AGENTS.md` 3 and 6 | 1 | 0 | after step 3 | right |
| P-18 step 3 | Documents: 431 lines in 37 files cite `GameDesign.md`; `AGENTS.md:276` and `CLAUDE.md:9` name the log | 1 | 1, and 262 States confirmed, as D258's were | now, in a quiet hour | right on the count |
| P-19 | Documents | 1 | 1, which the seat missed | now | right on the count |
| P-20 | Documents | 2, then about 6 | 0 | after P-18 step 3 | right |
| P-21 | Tools: `Driver.cpp:620`, `:883-930`, `Shoot.py`, the README | 1 | 0 | before G0 | right |
| P-22 | Client and Windows Runtime (ADR-028) | 2, ADR | 1 | after G1B | right |

## Table 2: tests, plan, smallest form, test, risk

D142's bytes move only where a row says so. Risks are J.

| | D142 and pinned tests | The plan | Smallest useful form | Cheapest test | Risk |
|---|---|---|---|---|---|
| P-01 | `VisitLogTests.cpp:100`, `SeatReadingTests.cpp:518`, `RunLogTests.cpp:211`, `TestReport.py` | Extends SA.10 and SB.12 (`MvpPlan.md:36`, `:44`); a new header sets the old file aside (D238, `:76`) | The report prints the two answers | `ClassVisits.py --offers`, today | An order's kind miscounts a build begun from a hint |
| P-02 | Hide: `ResearchViewTests.cpp:268`, `:296`. Stream: `ValenTests.cpp:219-235`, `FirstWeekTests.cpp:644`, `:700`, `ChamberlainHintTests.cpp:969`, `:987` | "A test of an opportunity that lapses" is open (`MvpPlan.md:85`) | Hide, on the screen | The model with six items | Reshared tenths change every later kind, the first sitting's among them |
| P-03 | `BaseViewTests.cpp:1897-1934` | The tags are 2.19's unbuilt part (`Overhaul.md:1403`, `:1430`) | The soonest of everything dated | The driver's text dump | Another base's lines are made in two places (`SystemScreen.cpp:230`) |
| P-04 | Count: `BaseViewTests.cpp`. Place: every stream test; format 14 in place, or 15 and a lift | None | The count | A dump before and after | The panel no longer unfolds for an offer (`EventRail.cpp:589`) |
| P-05 | None if the record is its own file; `Run.sav`'s frame if not (`RunFile.h:27-31`) | The UI review's item 6, held for after G0 (`MvpPlan.md:21`, `UIImprovementReview.md:90`) | A file with the last visit's start and what was last shown | A unit test across a restart | The record and a restored save disagree |
| P-06 | None | Beside "refusals on the send sheet" (`MvpPlan.md:84`) | The survey's line and the landing's | Dumps at Seat 6's three moments | The raid's line joins two reports that arrive apart |
| P-07 | `SystemScreenTests.cpp`, `OutpostCuesTests.cpp` | Changes what the owner's review and H1 to H9 pass (`MvpPlan.md:13`, `:17`) | Itself | Stills at four days, pixels compared | The light jumps at the handoff |
| P-08 | `BriefingTests.cpp` | Collides with "the edge of D163's joiner" (`MvpPlan.md:87`); D172 reads G0's sieges | The siege's card with the sack's hour | A dump of the idle run, days 5 to 13 | A second raid folds the card back into the Log |
| P-09 | None | None | Itself | A phone still at three levels | Level drawn twice: the lights already follow it (`OutpostCues.h:131`) |
| P-10 | Format 14 gains a value. `RequestTests.cpp`, `ColonyRaidTests.cpp`, `ChamberlainHintTests.cpp:987` | Amends SB.6 and SB.10 as built; SB.12's rows (D258) | Seat 2's | Done: the scratch model | A request its governor closed still stands as a card |
| P-11 | All three; `CarriedSaveTests.cpp:66` if a byte moves | None in B | One slow row on the send sheet | The model, which sends at 0.1 g already | The map redraws a flight at its kind's thrust (`MapMarks.cpp:148`) |
| P-12 | `BaseViewTests.cpp` | None | "Needs a guard ship" on two answers | A dump of `base-run-scout` | The alert's price misstated (`Tuning.h:127`) |
| P-13 | `ChamberlainHintTests.cpp:901`, `:987`, `:1175`; `SystemScreenTests.cpp:892` | Amends SA.7 and SB.11 as built (`MvpPlan.md:33`, `:62`) | The three hints open on their action | The scripted newcomer in those tests | The script has nothing to follow in a hint that preselects nothing |
| P-14 | Page: none | No stage after B is named (`MvpPlan.md:130-141`) | Aim, gate and order only | The model run on to day 56 | Written before G1B's logs |
| P-15 | None if a file | None | A ladder read from present state | A dump | An empty chronicle after a restart |
| P-16 | None | Question 18's wait | Seat 5's run, in the model | Itself | A greedy player shows timing, not choice |
| P-17 | None | `MvpPlan.md:375` waits on a question that `:810-834` does not hold | The act-by question in the debrief | Read section 15 | Six decisions asked at once |
| P-18 | None | Collides with every session that logs a decision | Step 1 | `Evidence/AmendmentMarks.py` on main | The checker is written twice if it precedes the thin log |
| P-19 | None | `MvpPlan.md:91` promises it; section 15 holds G1 and G2 (`:805-808`) | G0 and G1B whole in section 15 | One place to read | 2.1 and 2.2 not cut to pointers |
| P-20 | None | None | The two pages | Seat 8's five questions | A page and the old text disagree |
| P-21 | None | The hardware pass is planned, and the owner's (`MvpPlan.md:17`); SB.8 and SB.9 are "not yet run" (`:56-61`) | One scenario with a colony | Itself | The scenario must play to day 22 |
| P-22 | None | None | The question recorded | None | An ADR for app identity |

## Where reach or cost differs, or the save, core or wire is touched

**P-01.** Seat 3 costs the split of `actions_taken` as "the tool", but no file the tool reads keeps the kinds (fact 3, M). The split is a file written by the client, as `MapUse.csv` is, "so that Visits.csv keeps its pinned header" (`MapUse.h:17`): no save, no rule. It cannot wait: a week logged without it cannot be split afterwards (J).

**P-02.** Hiding is the screen's: the client builds the Lab's list (`BaseFeed.cpp:308-354`), the seven end their branches or fill Drive (`ResearchTree.h:41-55`), and a queued item still shows in the queue, so no rule is needed, for the Lab or for a save (M). Taking claims out is the core's. The kind is drawn from a pinned generator (`OpportunityStream.cpp:100`), and `ChamberlainHintTests.cpp:969` requires that the first offer is not a find. Drawing as now and not offering a claim keeps every other draw (J). The model's stream is Python's generator, not the game's (`Model.py:869`), so both move. A survey's record is read once, to refuse a second survey (`Universe.cpp:1049-1053`). Making it license a founding reaches 23 foundings sent or asked in eight test files (M), and ADR-063's governor founds on Splint unsurveyed (D).

**P-04, the place.** `SendShip` already keeps a governor's temperament in the order's place for an opportunity (`Order.h:147-148`), so a send that names an offer is a new packing of the order: the wire (M). The first sitting takes an offer seven minutes in, before any ship exists (`ChamberlainHintTests.cpp:913-946`), so D262 is amended too; no seat counted it (M).

**P-05 and P-15.** By fact 2 nothing is left to head "Since Wed 19:20" after a restart, or to fill a chronicle. Both need one record the client keeps beside the save: ADR-047 refused to put view state in the save (`ADR-047:163`), and a file format is an ADR (`AGENTS.md:276`). Build it once, for both (J).

**P-06 and P-08.** The seat is told a ship's landing (`OutpostReport.h:91`) and a siege's start (`Report.h:124`), and works out a contact's earliest arrival (`Track.h:87`); the sack's hour and the hour output returns follow from shared constants (`ResponseBudget.h:24`, `Tuning.h:70`). Those lines are the screen's (M). What fought and which level was lost are not told: a settlement's report says `fought` and the raiders' points (`Report.h:120-128`), and an outpost's state holds levels as built (`OutpostState.h:30-42`). A running client can tell a lost level by comparing reports; "lost Fri 09:42" after a restart needs fact 1 or P-05's record (M).

**P-10.** Seat 2 did not check the save. Done at the governor's hourly look it adds no event and no byte; a request its governor closes needs one new saved value, so that the seat hears (`GovernorRequest.h:44-50`) (J). It changes week 4 only, which G1B measures and does not judge (`MvpPlan.md:201`). After G1B, the gate's logs show how many colonies fell to absence (J).

**P-11.** The seats name the rules and the order. The map, the send sheet and the hints plan each flight again at its kind's thrust (`MapMarks.cpp:148`, `BaseFeed.cpp:762`, `ChamberlainRail.cpp:73`, `ChamberlainHint.cpp:407`, `:691`), so the ship's report must carry the thrust: fact 1 (M).

**P-13.** A hint is chosen in shared logic and pinned by a scripted newcomer through day 28 (`ChamberlainHintTests.cpp:987`); that a hint which has left does not come back is tested (`:1175`). One that returns whenever the crew is idle is not D118's first-encounter hint: one decision, and ADR-042 amended (J).

**P-14, the build.** B was twelve tasks built as 22 parts (`MvpPlan.md:41-62`), with a model, a save, logs and hints that the seats' five to eight leave out (J).

**P-19.** G1B's statements disagree on whose logs check the empty visits, SA.10's (`GameDesign.md:1088`) or SB.12's (`MvpPlan.md:201`): the gate written whole needs that ruled (M).

## One order of work

**Documents only.**
1. P-19 as section 15, with P-17's act-by question and P-01's lines named as measured beside D158: the gate is written before it is played.
2. P-18 step 1: P-17's table of Valen against Arden needs the order of authority.
3. P-17, with P-16 as Seat 1 has it if the owner closes question 18.
4. P-14's page.
5. P-18 step 3, then P-20. P-22 goes on the owner's list.

**Before G0, with no change to the save or the first week's rules.**
1. P-01.
2. P-21 with the two shots and the README's line: it gives the dumps the rest are tested by.
3. P-03 smallest, with the strip.
4. P-04's count: the same function as 3, so after it and never beside it (`EventRail.cpp:261-411`).
5. P-13's three hints and the Lab sheet.
6. P-02's hide and the model's rerun.
7. P-08's cards and words; P-12; P-06's survey and landing lines; P-03's tags and expedition line.
8. P-13's idle hint, if the owner decides it; P-18 step 2; P-16's run.

**What waits.** The core, before G0 or not in this run: P-02's stream. After G1B: P-10, P-05 with P-15's page, P-07, P-09, P-08's mark, P-13's pacing, P-03's seven days, P-22. Stage C: P-04's place, P-11, P-14's build, P-15's sites, P-02's survey rule.

## Five pull requests before G0

1. P-19's section 15 with the act-by question.
2. P-01: the client's log and the report together.
3. P-03 smallest with the phone's strip.
4. P-13's three hints and the phone's Lab sheet.
5. P-04's count, which needs D170 amended. If the owner will not, P-08's cards, which need nothing.

Cut: the model's classes (the probe is run by hand), P-21, P-02's hide, P-12, P-06, and whatever needs the record, the core or hardware (J).

## The seats' costs found wrong

- **P-01, Seat 3:** "documents and the report tool". The kinds are in no file (M).
- **P-02, the list and Seat 5:** a pull request to the rules and a rule for a save, to hide. Neither is needed (M). **Seat 1:** the survey's record "read by nothing" is read at `Universe.cpp:1049`; "no founding moves" misses the tests and Splint (M).
- **P-04, Seat 7:** three pull requests, two decisions. The order's packing and D262 are missed (M).
- **P-05, Seat 4:** "one PR, no decision". The log is not kept (M).
- **P-10, Seat 1:** "no new screen". "Keep or change" is a card (J).
- **P-11, Seat 7:** the rules and the order. The report and the save too (M).
- **P-13, Seat 6:** "one pull request (`ChamberlainRail.cpp`)", no decision. Shared logic, pinned tests, D118 (M).
- **P-14, Seats 1 and 5:** five to eight. B took 22 (J).
- **P-15, Seat 7:** one pull request if the log is kept. It is not (M).
- **P-19:** no decision counted; one is needed (M).

## The four defects

- **The model's crash.** Reproduced (M). `StageB.py:31` adds B's taps to a second copy of the module, so `Model.py:888` fails. About three lines, tools only, inside P-01's model pull request. Fix before the gates: SB.1's retune reads G0's logs through this tool (`MvpPlan.md:41`).
- **The preview's README, line 60.** One line, with P-21. Not needed before the gates.
- **The two shots.** `Shoot.py:63-64` tap "A derelict near Marrow"; that scenario's screen now holds two survey finds (M, the dump of `t-base-offers`). Two lines, with P-21, and before P-04's count so that the offer's sheet has a picture from before.
- **ADR-027.** Not missing: the number is reserved for the tutorial, which is on hold (`MvpPlan.md:884`, `ADR-028:5`). No fix; one allowed name in P-18 step 2's checker.

None blocks a gate; only the first should be fixed before them.
