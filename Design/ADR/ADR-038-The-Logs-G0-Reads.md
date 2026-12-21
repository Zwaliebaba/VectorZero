# ADR-038 — The logs G0 reads

Status: accepted for review, 7 December 2026. SA.10: the visit and return logs gate G0 needs (D116, D119), and D50's first session.

## Context

G0 is played for 7 days in real time by the owner and at least one newcomer (D116, D119). It reads three things for each player:
- the length of each visit;
- the days returned out of 7, and whether the visits a day hold steady from the first three days to the last three;
- for the newcomer, whether the first session ended with D50's three things in flight and one standing answer, using only the hints.

The first week's run folder already held `Visits.csv`, written by the client for every visit in both scenarios (ADR-015, ADR-016), and the server's three logs (ADR-019). Two things were missing:

1. **The player's days.** A row of `Visits.csv` carried only the run's clock. A counting run's clock moves one second a second with the wall, but the first week's clock starts at "Mon 19:00" whatever the real hour. So a player's calendar days could not be read from it, and G0 counts returns by them.
2. **D50's moment.** No log said when, or whether, the run first had three things in flight and a standing answer set.

SB.12 extends these logs to weeks 2 and 3 for G1B, so they are shaped to be read by week.

## Decision

### Visits.csv dates each visit by the player's own clock

**Two columns are added at the end of the row**, `start_local` and `end_local`: the visit's wall times as the player's local time, in ISO 8601 with the UTC offset in force at each, for example `2026-12-08T07:31:05+01:00`. Every earlier column keeps its place and meaning.
- `CommonLogic::VisitRecord` carries the two wall times and two offsets. `FormatLocalTime` writes them, and writes an empty field for a wall time that is not known.
- `GameApp::MakeVisitRecord` takes the offsets. The client reads them from the machine's time zone, with its daylight saving, at each end of the visit (`WallClock::UtcOffsetMinutesAt`, through `std::chrono::current_zone`). A machine with no zone database dates its visits in UTC, and the `+00:00` says so.

**A visit belongs to the local date it began on**, by its own row's offset, so a visit past midnight counts for the day it started, and a change of time zone between visits moves no day.

A `Visits.csv` begun by an older build keeps its old header, and its new rows carry two more fields than the header names. The report reads only rows with a `start_local`, so it reads such a file's new rows only if the header is replaced by hand. No G0 run has been started yet, so no player's file is affected.

### Milestones.csv holds the moments a gate reads

**`Milestones.csv`** is a new file of the run folder, written by `HostedRun::WriteLogs` beside the server's other logs, so whenever the run is saved. Its columns are `milestone,at,detail`, and a run has at most one row of each milestone. SA.10 writes one: `first-session`. SB.12 adds its own, such as the day the colony was founded.

**D50's first session** is the first moment at which:
- the player's empire has at least three things in flight, and
- the seat has sent a change of standing answer.

"Sent" is deliberate: D50 measures what the newcomer did, not when the order landed. Things in flight are, by `GameLogic::ThingsInFlight`:
- each build in the empire's outposts' queues, under way or waiting;
- each item of its research, under way or waiting;
- each ship ordered at its Shipyards;
- each of its ships flying;
- each opportunity its seat took whose outcome is still pending (C-41): the answer on its way to the region that carries it out, "Derelict taken", due where it lands as the stream reckons it; or a trader called whose ship has yet to dock, "Trader's propellant on its way", due when it docks.

A trader's ship is the trader's (ADR-037), and is not counted as a ship: its call is the opportunity's.

The row's detail names each thing in flight and when it is due, counted from the moment, or "waiting". The spread D50 asks for (something within hours, something tomorrow, something next week) is read from it by hand.

**How it is found.** `RunRecorder::CheckMilestones` tests the moment after each event, from the universe's hook, and after each order the seat sends, from the run host, since sending a standing answer is an order and no event. Both halves of the test are read from the run's own state: the universe's queues and ships, and the seat's view, whose orders are saved. So it adds no state to the run and changes no save. The recorder watches only the first week (`WatchMilestones`).

**Once a run.** The recorder is not saved, so a restored run finds the moment again. `WriteLogs` writes a milestone only if `Milestones.csv` has no row of that name. If the executable stopped after reaching it and before the next save, the restored run writes it at the moment it finds it again, which is later. The row keeps the first time it was written.

### Tools/G0Report reads them

**`Tools/G0Report/Report.py`** reads a run folder's two files and prints, for a week (`--week N`, week 1 by default):
- each visit that counts;
- the days with a visit, out of 7;
- the visits on each day, and the mean of the week's first three days against its last three;
- the median visit length on each day, and over the week's first four days;
- the visit the first session fell in.

Day 1 is the local date of the first visit that counts. Rows of a run that stopped counting, after a developer control, are left out.

**Open reading, for the owner.** D116's change-course line says "the median visit is longer than 10 minutes by day 4". That reads two ways: the median of each day, up to and including day 4, or the median over days 1 to 4 together. The report prints both and chooses neither. The owner chose the first on 7 December 2026: the median of day 4's own visits (D168). The report's labels say so; its code is unchanged.

### Tests

These are SA.10's acceptance (`MvpPlan.md`):
- **`GameLogicTests`' `FirstSessionTests` (2):**
  - A first week run at speed through the run host has a scripted player who queues Command 2 and a Lab, and sends a standing answer. That is two things, and no row.
  - Once Command 2 stands, the player queues Mine 2 and a Habitat. One row is written, at the moment the Habitat went in, naming the Lab, Mine 2 and the Habitat.
  - Further writes, and a restore from the run's own save, add no second row.
  - With the same builds and no standing answer, no row is written.
- **`GameAppTests`' `VisitLogTests` (3):**
  - Nine visits over seven days, the fourth missed and one past midnight, go through the tracker, the record and the file at a counting run's speed and an offset of +01:00. Each row has its length and its local start; the late visit is dated by its start.
  - The header is pinned.
  - The machine's offset is read as whole minutes within a day.
- **`CommonLogicTests`' `RunLogTests`:** one new test, of local times with positive, negative and half-hour offsets.
- **`Tools/G0Report/TestReport.py` (9 cases)**, run in CI beside `TestCheckProjectFiles.py`. On a fixture run folder in the writer's format, which is `VisitLogTests`' week plus a visit five hours behind UTC and a row that does not count, it checks:
  - 6 days of 7 returned, with visits a day of 2, 2, 1, 0, 1, 1, 2;
  - means of 1.67 and 1.33;
  - medians a day of 14 min, 21 min, 10 min, none, 15 min, 30 min, 7 min 30 s, and 12 min over days 1 to 4;
  - the first session in visit 1;
  - an empty week 2.

Counts of `TEST_METHOD`s against main at 1bcf63f: `CommonLogicTests` 135 to 136, `GameAppTests` 213 to 216, `GameLogicTests` 259 to 261.

**Measured.** In `FirstSessionTests`' scripted week, before research orders, three things in flight were first possible with Command 2, which the run reports done 15 h 50 min after the start. Command 1's queue holds two builds, and the seat had no order for research. So a newcomer could not reach D50's first session within a first sitting.

**Measured again, with research orders** (ADR-031, "Extended: research orders"; 8 December 2026). In `FirstSessionTests`' `ResearchBringsThreeThingsInFlightWithinTheFirstSession`, a scripted player does three things a minute in: it queues a Lab and Mine 2, and sets the standing answer. Once the seat hears the Lab stand, it researches the settler ship and queues the guard ship behind it.
- The row is written **9 minutes after the start**, 19:09 on the player's clock, within the first session's 45 minutes (Model.py's `FIRST_SESSION_MINUTES`).
- At that moment, in flight: Mine 2, due in 21 minutes; the settler ship, due in 12 hours; and the guard ship, waiting.
- The Lab takes its 8 minutes from the first minute, and the two research orders, sent at Cradle, land as they are sent.

So D50's three things in flight and a standing answer now fit in one sitting. The spread D50 asks for is something within hours and something tomorrow, but not yet something next week. A survey ship sent to Marrow would add that (`Game/Stage-A.md` 2.9). The test asserts the moment falls within the first session and logs it; it does not pin it. Measured with the Linux preview build (`Tools/ScreenPreview`) under GCC 13, running the test suite against a stand-in for the MSTest framework.

### Amended, 8 December 2026: either order (SA.7)

**The moment is the first at which both hold, in either order.** D50's contract is three things in flight and one standing answer, and it says nothing of which comes first. D184's first session sets the standing answer last, so the milestone must not require it before the third thing. The test as written already allowed this: it runs after every order the seat sends, so a standing answer sent while three things are in flight is found at the moment it is sent. The amendment states it as the rule and tests it. `FirstSessionTests` has three cases:
- the standing answer first and the third thing after it, logged when the third goes in;
- three things in flight first and the standing answer after it, logged when the answer is sent;
- the third thing landed before the standing answer is sent, which writes no row.

**The row names what follows the first survey (D192, amended, 8 December 2026).** While the empire's survey ship flies to its first survey and the seat has heard none, the detail ends with "then: survey ship on to Marrow, after Veil is heard". The next body is the hints' rule, `CommonLogic::NextSurveyTarget`, on the seat's map (ADR-042). It is a note on the row, not a thing in flight: the count is unchanged.

## Extended: the weeks of B (SB.12, 10 December 2026)

G1B reads weeks 2 and 3 as G0 reads week 1, and D158 adds a measure G0 did not have: the share of empty visits, a visit in which the player decided nothing. SB.12 lands the half of its logs that needs nothing of B's, ahead of G0's newcomer (D237).

**An empty visit is one in which the seat sent no decision.** `Visits.csv`'s `actions_taken`, always zero since the seat screens went (SA.9), now holds the orders the seat sent from the visit's start to its end, both included (`GameApp::DecisionsSent`). Every order counts but a request for detail, which asks and decides nothing. That is the tuning model's measure: there a decision is a build, research, a ship, a send, a cancel, an answer or an opportunity taken or declined (`Model.py`, `StageB.py`). The count reads the seat's own record of its orders (`PlaceView::Orders`), which is saved, so it adds no state and changes no save. No column moves, and a file begun by an older build reads unchanged, its older rows all empty.

**The report reads by week through day 28.** `Tools/G0Report/Report.py` prints the week's empty visits beside its returns, and `--weeks` prints one line for each of weeks 1 to 4: the days returned, the visits and the empty ones.

**The rest of SB.12 lands with what it logs:**
- the day the colony was founded, a `colony-founded` row of `Milestones.csv`, with SB.3, since no founding outside the home group can be made before it. It landed with SB.3: one row a run, at the founding, with the detail "*body*, under a *temperament* governor" (ADR-055);
- each request sent, altered or refused, with SB.6, which makes requests. Landed after SB.6's cards: see "The request rows" below;
- the pause between builds (D155), with SB.2, which moves the clock anchor on loading A's save.

**Tests.** `GameAppTests`' `SeatReadingTests` gains `DecisionsSentInAVisitAreCountedAndAskingIsNotOne`: of a build, a request for detail and an opportunity taken in one visit, two are decisions, and a visit in which the seat only asked is empty. `Tools/G0Report/TestReport.py` gains two cases on its fixture, whose `actions_taken` is now set by hand: two of week 1's nine visits are empty, and `--weeks` prints weeks 1 to 4.

### The request rows (SB.12, 11 December 2026)

**Each request the seat answers is a row of `Choices.csv`.** `HostedRun::InPersonChoice` writes one for an `AnswerRequest` order whose request the seat has read: at the moment it is sent, from a report, in person, the region named by the colony's body, and the choice `request-<kind>-<answer>`. The kind is `reinforcements`, `project`, `goods` or `found`; the answer is `sent`, `altered`, `refused` or `granted`, the last the answer to an ask to found. An answer to a request the seat has not read, or an answer of none, writes no row. The columns are the file's own; none is added, and those of a situation or an operation are left empty, or "no".

**Sent or altered is read off the order the answer follows.** The client sends a request's order and then its answer (`RequestRail`'s send), so the order the seat sent last, but an answer, is the one the answer names. Just before that order goes, `HostedRun::Submit` keeps what each request the seat has read but not answered drafts then (`DraftedOrderFor`, ADR-071). The answer is `sent` when that order is the draft, compared on kind, recipient, ship, site, errand, plan and cargo, and `altered` when it is not, or when no order came before it. The draft is read before the order, not at the answer, since the order sent changes the seat's latest plan, and the draft of a project request with it (ADR-071). An Alter that sends the draft unchanged is `sent`: the row says what went, not which button was pressed. The two are the run's working state, not the save's: a run loaded between an order and its answer logs the answer `altered`, which the client, sending the two back to back, does not do. The client's card drafts in the frame the Send is pressed in, a few milliseconds after the server last caught up, and a goods draft reads the clock for its flight's propellant: where the propellant spared is what bounds the load, a tenth crossed in those milliseconds would log an untouched Send `altered`. It is not guarded against, since it needs the charge to cross a tenth's boundary inside that window.

**The report counts them by week.** `Report.py` dates each request row to the day of the run's weeks it fell on, and prints the week's sent, altered, refused and granted, and `--weeks` adds the four as columns. A row from the first visit that did not count on is left out, as that visit is. The report also prints the day the colony was founded, from `Milestones.csv`'s `colony-founded`, which G1B asks for by day 28. A founding comes when the world reaches it, often between visits, so an instant outside a visit is dated by reading local time on from the start of the last visit begun before it, in that visit's zone: the run's clock and the player's move together, and the pause between builds is left out as it is for a visit. This is the leader's reading, flagged in D258 for the owner: a player who changed zone between visits has an instant dated in the zone they were last seen in.

**Tests.** `RequestTests`' `AnAnswerIsLoggedAsSentAlteredOrRefused` restores one run, with a project request heard, three times, and answers it by sending the draft, by sending the draft with its dial turned, and by refusing: the rows are `request-project-sent`, `request-project-altered` and `request-project-refused`, at the moment sent, for Marrow, in person. Two mutations fail it: logging every Send as `sent`, and reading the draft at the answer instead of before the order. `AGoodsRequestAndAFoundingAreLoggedByTheirKinds` sends a goods request's draft unchanged, logged `request-goods-sent`, and grants leave to found, logged `request-found-granted`; a wrong kind word or a granted logged as sent fails it. `TestReport.py` gains four cases: answers counted into week 2 and not week 1, and as `--weeks`' columns; an answer after the run stopped counting left out; the colony's founding between visits dated past midnight to day 10, in no visit; and an instant read on in the zone of the last visit.

### The order rows (C-01, 14 December 2026)

D264 has the gates' report print, beside D158's count, the player's answers to "Did you want this visit?" and whether a card or the player began each order. Neither is a pass criterion. What counts as a card is D280's, confirmed by the owner (D281).

**Each order the seat sends is a row of `Orders.csv`,** a file of its own in the run folder: `at,kind,origin,order,delay_scale_hundredths`. `at` is when it was sent, `kind` its order's word (`CommonLogic::OrderKindWord`: `build`, `send-ship`, `take-opportunity`, `answer-request` ...), `origin` what began it, and `order` the order's id as the seat's view knows it. The rows are the orders `Visits.csv`'s `actions_taken` counts (`GameApp::DecisionsSent`): every order sent, but a request for detail, and none refused. `HostedRun::Submit` writes one through `RunRecorder::OrderSent` once the universe has taken the order, and `WriteLogs` appends them with the other files, so a restored run goes on adding to the same file. `Disagreements` checks that the rows are in order of time, inside a visit, and on the run's delay scale. It is a file and not more rows of `Choices.csv` because most of that file's columns describe a situation's answer and would be empty for a build. `Choices.csv`'s own `origin` has two words, not four. And a file whose rows are the same orders `actions_taken` counts lets the report check each against the other.

**The origin is the client's, and goes no further than the logs.** `GameApp::SeatOrders::submit` takes it beside the order, and each place that sends one names its own (`CommonLogic::OrderOrigin`):
- `offer` for an opportunity's card, taken or declined (`OpportunityRail`);
- `request` for a governor's request: both the order its card sends and the answer (`RequestRail`);
- `report` for a situation's card, the raid's among them: its answer and the standing answer set from it (`RaidRail`);
- `player` for the base's own sheets (`BaseFeed`) and the standing-answer sheet;
- `hint` for what would be the player's, sent from a sheet a chamberlain's hint opened.
The hint's case works as follows. A hint's rail item marks its jump (`RailJump::fromHint`), and the planet screen keeps the jump of the hint that opened its sheet (`BaseScreen::HintPrompts`). The mark holds while that sheet stays open on what the hint named: a site's sheet, a ship's send sheet, or the standing answer alone. Each frame, `SystemScreen::ReadPanes` sends the planet screen on show through `PromptedByHint` while its mark holds. That turns `player` into `hint` and leaves a card's origin as it is. So a hint that opens a decision's or a request's card leaves its orders the card's. Any other jump clears the mark, and so does the sheet closing or opening on something else. An event card's jump is the base's own status, not a prompt, and its orders stay the player's.
A hint's Place jump is held by the system screen, not a sheet. When it glides to a base's planet screen, `SystemScreen::HintPlanet` holds that base until the player leaves its planet screen, and a plan sent from it in that time is `hint`. When it selects a body on the map, `SystemScreen::HintBody` holds that body while it stays selected, and a ship sent to it is `hint`. Any other jump drops both. The same `PromptedByHint` does it, given which orders it names.

**Where each hint's jump lands** (`GameApp/ChamberlainRail.cpp`, as of C-01). Whoever writes the next hint should place it in this table:

| Jump | Hints | Opens | What it logs |
|---|---|---|---|
| Site | Shield (the walls), FirstBuild, Lab, Research, Array, Mine, DugIn, Charter's module, research and ship points, the survey ship's build, each where it names a site | a site's sheet | `hint`, for what is sent from it while it is open on that site |
| Ship | SurveyShip's send, SurveyOnward, Charter's send | a docked ship's send sheet | `hint`, for the send |
| Standing | StandingAnswer | the standing answer alone | `hint`, for the standing answer |
| Queue | any hint `SiteJump` sends with no site to name | the queue, marked | nothing: no sheet opens, and an order from the queue is the player's |
| Answer | Threat | the situation's answer sheet | `report`: the card's |
| Request | FirstRequest | the request's card | `request`: the card's |
| Place, a base | FirstFarReport | that base's planet screen | `hint`, for a plan sent before the player leaves it |
| Place, another body | FirstConvoy | that body, selected on the map | `hint`, for a ship sent to it while it stays selected; the convoy itself is already flying |
| Map | OldLight | the map on the newest contact | nothing: no order can be sent to a contact |

The run host hands the origin to the recorder and never to `Universe::Submit`. So `OrderRequest`, the seat's record of its orders, the save and the deterministic core are as they were. A log written before this has no `Orders.csv`.

**`Choices.csv` takes the same origin.** A standing answer and an operation were written there as the player's, whatever began them. Now each takes its order's origin (`CommonLogic::ChoiceOriginOf`). A card's origin, an offer's, a request's or a report's, is written `report`; a hint's is written `hint`, a third word in that column; the player's stays `player`. So a standing answer set from a raid's card reads `report` in both files, and a founding a request's card sends reads `report`. An answer and a request's answer were `report` already. **Logs written before this change carry the wrong origin on those rows:** a standing answer set from a situation's card, or from a hint's sheet, reads `player` there. Nothing read the column until now, and `Report.py` reads `Orders.csv`, not this column, for the split. `RunRecorderTests`' `AStandingAnswerSetFromACardIsLoggedAsTheCards` sends one standing answer as a report's, one as a hint's and one as the player's, and reads `report`, `hint` and `player`. `RunLogTests` checks the word `hint` and the mapping.

**The report reads it beside D158's count.** `Report.py` prints, for the week, the answers to "Did you want this visit?", read from `Visits.csv`'s `wanted_this_visit` (yes, no, not answered). It also prints the orders sent, the share the player began and the share a card began, with each card's count. `--weeks` adds them as columns. An order is dated by the counting visit it was sent in. An order in no counting visit is left out, as an order in a visit after a developer control was used is. The report never makes a split up. A run folder without `Orders.csv` prints "not logged". A week whose visits counted more orders than it has rows, as a week partly logged before the file was written, prints how many went unlogged, and its shares are of the rows logged. An origin the report does not know is counted as a card's under its own word, so only the player's own orders are ever the player's.

**Tests.** `RunLogTests` gains `EachOrderKindAndOriginHasItsOwnWord` and `AnOrderIsARowOfOrdersCsv`, and `EachWayTheLogsCanDisagreeIsFound` gains an order outside every visit, one out of order and one on another scale. `RunRecorderTests`' `EachOrderSentIsARowOfOrdersCsvWithItsOrigin` sends a standing answer as a report's, a request for detail, a refused order and a second standing answer with no origin named. Two rows result, the first with its origin, id, time and scale. A restored run's order is appended to the same file. `BaseViewTests` checks the origin each rail sends: a situation card's answer and standing answer `report`, an offer taken `offer`, a request's order and its answer `request`, a refusal `request`, the base's builds and cancel `player`. `ASheetAHintOpenedIsTheHintsUntilItCloses` covers the hint's mark: held on the walls' sheet the Shield hint opens, then lost when the sheet closes, when an event card's jump reopens it, when another site's sheet opens over it, and on a decision's sheet. `AnOrderAHintPromptedIsTheHintsAndACardsStaysTheCards` covers `PromptedByHint`. `SystemScreenTests`' `TheStandingHintOpensTheStandingOrderAloneAndLeavesOnceSet` sends the standing answer from the sheet the hint opened on the real rail, logged `hint`. `TestReport.py` gains six cases: the answers counted; week 2's orders split; a week logged in part; a run without the file; orders outside a counting visit left out; and a hint's order, and an origin it does not know, counted with the cards.

## Amended, 10 December 2026: four columns go, and an older file is set aside (D238)

`Visits.csv` loses the four columns nothing has filled since the seat screens went (SA.9): `entries_shown` and `expected_reports_landed`, always zero, and `expected_opened_with_nothing_to_decide` and `timeline_opened_with_nothing_to_decide`, always "no". `expected_reports_landed` was still computed (`GameApp::ReportsLanded`), but an expected report exists only for an operation the player sent, and no screen sends one since SA.9, so it could not be anything but zero. The header is now `visit,start,end,length_seconds,actions_taken,wanted_this_visit,wants_next_visit,counts,delay_scale_hundredths,start_local,end_local`. The columns G0 and G1B read keep their names and meanings; their places move.

**A file begun under another header is set aside, not appended to.** Before it adds a row, `GameApp::AppendVisit` reads the file's header, and when it is not the writer's it renames the file `Visits-old.csv`, or `Visits-old-2.csv` and on if that is taken, and begins a new one. The new file numbers its visits after those of every file set aside, so a visit's number stays unique in the run folder. `Tools/G0Report/Report.py` reads every `Visits-old*.csv` with `Visits.csv`, each by its own header, and orders the visits by their numbers. This replaces the earlier rule that an older file keeps its header and gains rows wider than it.

**Tests.** `SeatReadingTests`' `AVisitsCsvUnderAnotherHeaderIsSetAside`: a file in another header is set aside whole and the two visits after it are numbered 3 and 4. `VisitLogTests` and `RunLogTests` pin the new header and rows. `TestReport.py`'s `test_a_visits_file_set_aside_is_read_with_the_new_one` splits the fixture's week across an older-header `Visits-old.csv` and a new `Visits.csv`, and reads the same week from the two as from one.

## Extended by C-64: the actions a visit and the orders by kind (21 December 2026)

D376 sets a visit at about 15 minutes and about 20 actions, and D381 drops D116's line for a visit's length. Station work (`Game/Station-Work.md`) adds six orders a player sends by hand: `set-run`, `prospect`, `move-works`, `move-foot`, `build-parts` and `point-array`. The run's log already names each in `Orders.csv`'s `kind` (`CommonLogic::OrderKindWord`, which `RunLogTests`' `EachOrderKindAndOriginHasItsOwnWord` covers for all 28 kinds), so nothing the game writes changes. The report changes:
- **The actions a visit.** Each visit's row prints its `actions_taken`, and a line prints their mean on each day of the week, against D376's about 20, measured and not a criterion. `--weeks` adds the week's mean as a column. A mean and not a median: a visit's actions are few and lumpy, and a median of 2, 3 and 11 hides the visit that did the work.
- **The orders by kind.** A line prints the week's orders by `kind`, most first, then the six of station work by name, each with its count, nought included, so a week without a look reads as one.
- **A visit's length.** The median a day is still printed, labelled measured and not a criterion (D381). The median over the first four days, printed beside the old criterion since D168, is not.

`Report` loses `median_first_four` and gains `actions_by_day` and `kinds`; `ReadOrderOrigins` becomes `ReadOrders`, which keeps each row's kind beside its visit and origin.

**Measured,** on a run of the newcomer bench of ADR-042 through day 28, three visits a day, logged by its own build. The report reads it whole. Week 1 to week 4 hold 3.8, 4.0, 3.7 and 3.9 actions a visit, and station work is most of them: in week 1, 35 looks, 25 runs set and 1 move of 72 orders; in week 4, 37 looks and 28 runs of 81. The bench never moves its foot, builds parts once and never points the Array at the sky. It is a scripted newcomer doing what the hints teach and no more, so its count is a floor and not a forecast of a player's: the model's is 9 to 14 a visit (`Game/Station-Work.md`, "A visit, on paper").

**Tests.** `TestReport.py`'s median test becomes `test_the_median_length_and_the_mean_actions_are_read_by_day`, which reads the fixture's actions a day as 3.5, 0.5, 3, none, 0, 1 and 1.5, and the week lines gain their actions, 1.7, none and 2.5. `test_orders_are_counted_by_kind_with_station_works_named` reads the fixture's kinds, the six named with their noughts. `test_each_visit_is_printed_with_its_actions` reads a visit's row.

## What it forecloses

- Counting G0's returns by the run's clock.
- A milestone written twice in one run folder.

## Not done here

- **An opportunity taken whose outcome is still pending** is to count as a thing in flight, as the trader's call is in A. *Done since: C-41 (ADR-038).* `ThingsInFlight` counts it, as the list above says, and `FirstSessionTests.ATradersCallTakenIsAThingInFlightUntilItsShipDocks` has the first week's first offer, a trader's propellant at 13 minutes, taken while Command 2 is queued: a Lab queued while its ship flies is the third thing, and the row reads "Trader's propellant on its way, due in 3 h …". `Tools/G0Report` reads such a row's moment as any other's.
- **The run's clock in the logs** read from the Ruler's Desk's 07:00 (`FormatRunTime`), so in the first week the clock part of `start`, `end` and a milestone's `at` was twelve hours off the clock the player sees. **Fixed on 8 December 2026:** every time the logs write, in all five files and in the lines of `Events.log` and `Beliefs.log`, now reads from the run's own start, `CommonLogic::RunStartSinceMonday`, which the top bar reads from too: 19:00 on the first day for the first week, 07:00 for the Ruler's Desk. The `+Nd hh:mm:ss.mmm` part did not change. `VisitLogTests` checks that the clock in `Visits.csv` is the one the top bar shows, and `Tools/G0Report`'s fixture was brought to the corrected clock. Logs written before the fix keep the old clock in their rows; G0 reads `start_local`, which was always right.
- **Whether a player returned "without being asked"** is not in any log. It is the owner's to judge.
