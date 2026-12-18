# ADR-016 — The seat screens and the one-process run host

Status: accepted, 5 December 2026; its readings were confirmed by the owner the same day (below). Tasks: MvpPlan S4.8, and the client's half of S4.9 that the owner's answers of 5 December 2026 settled (ADR-015).

## Context

S4.8 asks for four screens of lists: `DeskScreen`, `OrderComposer`, `RegionsScreen` and `ExpectedScreen` (MvpPlan 3.10). Each draws a model that the simulation works out. The client may read only the seat's view, through `CommonLogic::ReadDesk`, `ReadLedger` and `OperationsInMotion` (3.5, ADR-001, ADR-013).

Until now `VectorZero.exe` ran the client alone. The client had two seams that nothing filled: `Client::SetRunHost`, for a new run, and `Client::SetVisitLog`, for `Visits.csv` (ADR-015). The owner's answers of 5 December 2026 add three things:
- an "End visit" button on the desk;
- a reveal of the truth that the server writes;
- a place for the developer page on the desk.

The plan leaves several things open that the code has to settle:
- what the seat knows of its own empire before any message has reached it;
- how the client reaches a server in the same process;
- what the first run of the executable is.

## Decision

### What the seat knows: the view and the brief

**`CommonLogic::SeatBrief`** is what a seat knows of its own empire from the start of the run:
- its regions, with their names, their governors' bodies, their settlements and their kinds, and their stores;
- the doctrine and the accepted odds each region began with;
- its forces, each with its name and the place an operation for it is sent to.

None of it changes as the run goes on, so it is no reading of the truth: it is what the ruler set up. Everything that does change comes from the seat's view.

**Doctrine as the seat knows it** (`GameApp::KnownDoctrineOf`) is the brief's doctrine and odds, with every change the region has acknowledged, applied in the order they were sent. A change that has not been acknowledged is "in flight". It shows when it is in force there (the order's drafted *lands*) and when it will be confirmed here (the drafted *acknowledged*): "in force there 12:05, confirmed here 17:05".

**Response budgets** on the regions screen and in the composer are worked out by `CommonLogic::AssessResponse` from the seat's view: its cover, its forces where they were last heard docked, and where the seat is.

### The run host

**`GameApp::RunHost`** holds everything the client asks of the server, each as a `std::function`:
- start a new run;
- write the truth to the run folder;
- catch up to the client's clock;
- hand over the seat (`SeatFeed`: the view, the brief, where the seat is, and the delay scale);
- draft, preview and send orders (`SeatOrders`).

`Client::SetRunHost` now takes this struct, in place of ADR-015's single function.

A client without a host shows stage 2's workbench, as before. A client with a host shows the seat screens. The client draws with its own `MakeArden()`, never with the world's system, which holds the raiders' base (ADR-014).

**`GameLogic::HostedRun`** is the server behind the host. It holds the Ruler's Desk of section 12, with its convoys and its raids. `Main.cpp` builds one, wires each function of the host to it, and wires `SetVisitLog` to `GameApp::AppendVisit`, which writes `Visits.csv` in the format of ADR-014. The client calls `catchUp` with its own clock each time the loop wakes, so the server's time follows the client's speed and jumps.

**The first run.** The executable starts with a fortnight generated from `HOSTED_RUN_SEED` (20261205), at the playtest's delay scale. **A developer's new run** with a seed is a fortnight drawn from that seed. Without a seed, it is S4.8's "test scenario of one raid": the same desk, with only the first raid of the fortnight drawn from `HOSTED_RUN_SEED`.

**`Run.sav`** (ADR-006 run-file frame 1, `GameApp::RunFile` and `SavePolicy`) is wired through the host:
- `RunHost::save` writes the universe's bytes (`HostedRun::SaveBytes`) with the client's anchor and marks. The client saves whenever `SavePolicy::Due` says so: when a visit's questions open, every `SAVE_INTERVAL_MINUTES`, and on exit. A visit that ended by focus loss is saved as it ends, not when its questions are answered on return.
- `RunHost::load` reads the file once the run folder is known, hands the universe's bytes to `HostedRun::Restore`, and gives the anchor and marks back to the client.
- **The delay scale is stored twice**, in the universe and in the marks. `GameLogic::LoadUniverse` refuses a file where they differ, and the run the server began with goes on.
- **Restoring a hosted run.** Every hosted run has a raiders' base. Until universe format 7 (S4.9b, ADR-019) the save did not hold it and every restore was refused; now it does, and a run is restored.
- `Restore` names the loaded universe with a freshly built desk's ids, which section 12 gives out in the same order every time.

### The reveal of the truth

`HostedRun::RevealTruth` appends the true state at that moment to `Truth.log` in the run folder, beside `Events.log`:
- a `#` line with the time and the delay scale;
- a line for each force, each settlement and each store;
- lines ended by CR LF.

It is written by `GameLogic`, through `FormatTruth`. The developer page has a button that asks for it. The client draws nothing of it, and `DevControls::RevealTruth` marks the run as not counting.

### The screens

`SeatScreens` puts the screens behind tabs: the desk, the regions and what is expected. Keys 1 to 3 choose a tab. Above the tabs is a row of buttons a finger can reach:
- "New operation";
- "End visit";
- "Developer", under `--dev`;
- "Full screen" or "Window".

The composer stands in front of the tabs while an operation is drafted. Esc closes an opened entry and the composer.

- **`DeskScreen`** lists the four groups. Each line is led by its group's name ("Decide ·"), so colour carries nothing alone.
  - The desk ends with "Nothing known needs you before …".
  - An opened decision shows its ledger and the three responses, with "Make standing for this region".
  - An opened region line shows its reports. Each report shows its ledger and the three responses, which keep or change the standing answer.
  - An operation shows its marks, and "overdue" once one is past its time.
  - From two panes up the entry stands beside the desk; on one column it follows the desk, with a way back.
- **`OrderComposer`** sets the aim, the force (for a founding, the region that pays), the target, the convoy for an escort, the end condition and the date to be back by. Each is a stepper, because there is no text entry.
  - Each of the three thrust buttons shows its arrival, its propellant and how far it is seen from. Pale Harbor's class of sensor is assumed, which is the raiders' (section 14).
  - Below them: the marks it will report, and the settlements whose response line its absence makes worse.
- **`RegionsScreen`** orders the regions by the light-time to their governors. Each row shows:
  - the stores, with the age of their figures;
  - each settlement's response budget, and its siege;
  - the forces;
  - the odds and the five standing answers;
  - the changes in flight.

  An opened region sends doctrine and odds changes, and sends a force on an operation.
- **`ExpectedScreen`** lists what the seat has not yet heard:
  - every unheard mark of an operation;
  - the acknowledgement of each other order;
  - its result, where that comes later.

  Each row is led by "Today", "Tomorrow", "This week" or "Later", and is marked overdue once past its time.

**Times** are to the minute and rounded down, as `FormatClock` writes them. The day is left out when the moment falls on the same day as now: "in force there 12:05", "from 02:33", "Wed 02:33". MvpPlan 3.5's own table writes "Tue 02:00" in its first row and "from 02:33" in its third, and is not consistent on this point. The screens follow one rule.

### End visit, and the visit's record

**`VisitTracker::EndNow`** ends a visit in progress at once, as `VisitEnd::Chosen`, and asks its questions at once. While questions are open, input does not count as activity. A tap that answers them therefore begins no new visit: the next input after they close does, as after an idle end.

**The client fills each visit's row** (`MakeVisitRecord`):
- entries opened on the desk and the regions screen;
- orders sent;
- whether the expected screen was opened while the desk had nothing to decide;
- the expected reports heard between the end of the last visit and the start of this one (`ReportsLanded`);
- its two answers;
- the run's marks.

The timeline is stage 5's, so its column is always `no`. `AppendVisit` numbers the row after those already in the file, so a restart continues the count.

## The owner's answers of 5 December 2026

The owner confirmed the eleven readings of this ADR. They are decided:

1. Times are to the minute, rounded down, and leave out the day when the moment falls today: "in force there 12:05", "from 02:33", "Wed 02:33". MvpPlan 3.5's table now uses this form.
2. The doctrine the seat knows is the brief's, with the changes the region has acknowledged; an unacknowledged change is in flight.
3. A developer's new run without a seed is S4.8's test scenario of one raid, the first raid of the fortnight drawn from `HOSTED_RUN_SEED`; with a seed it is that seed's fortnight; the executable starts with the fortnight of `HOSTED_RUN_SEED`.
4. "Seen from" assumes the raiders' sensors are of Pale Harbor's class: its hard-burn reach above 0.3 g, its low-burn reach at or below.
5. "What its absence leaves without relief" lists the settlements whose response line is worse without the force where it was last heard docked.
6. On a decision, "Make standing for this region" sends a standing-answer order beside the answer.
7. On a report of the desk's third group, the responses keep or change the standing answer.
8. `Visits.csv`'s timeline column is `no` until stage 5, and "expected reports landed" counts the marks heard between the end of the last visit and the start of this one.
9. A visit's save is due when its questions open, not when they are answered.
10. `HostedRun::Restore` names the loaded universe with the ids of a freshly built desk. `MakeRulersDesk` hands out its ids in a fixed order, and `HostedRunTests::TheDeskHandsOutItsIdsInAFixedOrder` pins that order.
11. Founding an outpost leaves S6.2's row, work and test alike: S4.6 built and tested it.

The two gaps under "Not done here" that S4.9 needs, restoring a run with a base and filling the other three logs from a real run, are S4.9b (MvpPlan section 8).

## What it forecloses

- A client that holds the world, or a run host that hands it more than the seat's view, brief and location.
- Reading doctrine from anywhere but the brief and the seat's own acknowledged orders.
- A second clock in the server: the server follows the client's.

## Not done here

- `Choices.csv`, `Events.log` and `Beliefs.log` are not filled from a run. Their records and formats are ADR-014's. Filling them needs the universe to report its events with the messages that tell of them, and the seat's deliveries with their message ids; neither exists yet. So "a test run produces all four files" is still held only on records built by hand. *Done since: ADR-019's second part, `RunRecorder`.*
- `--raid-plan <path>` and its parser are S6.2's. *In `Plan.md` as A-18.*
- Opportunities: nothing yet drafts one, so the desk's fourth group is empty in play. *Done since: ADR-033's opportunity stream; the desk itself was retired with SA.9 (D117).*
- What the other answers would have done, on a report of applied doctrine (MvpPlan 3.5), is not shown. The ledger is. *Retired with the Ruler's Desk screens (SA.9, D117).*

## Amended by SA.9

SA.9 retired the seat screens (D117), on 8 December 2026: `SeatScreens`, with the desk, the regions and what is expected, and their tabs. The client shows the first week's system screen alone (ADR-037). What this ADR set up for them stays where the new screens use it:
- `RunHost`, `SeatFeed` and `SeatOrders`: the system screen and the base view read and order through them. `RunHost::beginDrill` is gone with the drill (ADR-023).
- `SeatReading` and `SeatText`: the rail reads the seat's Briefing through them (ADR-036). Their tests moved to `SeatReadingTests.cpp`.
