# ADR-013 — The desk and the ledger

Status: accepted, 5 December 2026. Written with stage 4 of the MVP plan (S4.7). Amended the same day for the owner's decisions that governors report act-by when a situation opens and whenever it moves, and that a siege is a contact's arrival only if the contact is the besieger (MvpPlan section 13); and again for the owner's decision that a threat whose bound has passed with no siege heard reads as its own state, "Watch: no siege heard" (D60).

## Context

MvpPlan 3.5 describes the seat's first page, the desk, in four groups, and the ledger by which a distant report is read: rows of "there" and "here", what an order sent now still reaches, and the Farpoint example that the tests and both gates use. 3.11 says when the desk offers a situation as a decision. S4.7 asks for both, with tests.

Three things constrain where and how they are built:
- **The client never sees the truth** (3.5, D39, ADR-009). The desk and the ledger are drawn by `GameApp`, which may reference `CommonLogic` and not `GameLogic`. They are worked out from the seat's `PlaceView` and from nothing in `World`.
- **Nothing new may be stored.** The save format and the event kinds belong to S4.6 while it lands. The desk and the ledger are derived, so they are recomputed whenever they are drawn.
- **Operations do not exist yet.** The desk's first group lists them, and S4.6 is building them at the same time.

## Decision

### Where they live and what they read

**`CommonLogic::ReadDesk` and `CommonLogic::ReadLedger`** are free functions in `CommonLogic/Desk.h` and `CommonLogic/Ledger.h`. Each takes the seat's `const PlaceView&`, the `StarSystem`, and a small inputs record. They return plain aggregates; nothing is held between calls.

What they read beyond the view is what the seat may know without a message:
- **`SeatLocation`**: where the seat itself is, a body or the flight of the ship it is aboard (D5).
- **Each region's governor body.** A governor sits at a body, and where a body is follows from the system.
- **The delay scale.**
- **For the ledger, the kind of the settlement** a report is about, which sets its siege clock.

**`SeatLink`** is the seat and one governor. It works out three things with the light functions every other delay in the game uses (`ArrivalAtReceiver`, `RetardedPosition`):
- when an order sent at a moment lands;
- the latest an order can leave and still land by a moment;
- when word of something that happened at a body reaches the seat, through the region's governor, which passes reports on at once (D51).

`SeatLink::Answer` works out the four moments of an answer as `World::Draft` does for an order to a region. A test holds the two to the millisecond, so that `World` is not touched while S4.6 changes it.

### The desk

`ReadDesk` returns `Desk`: a list of `DeskEntry`, a variant whose alternative is its group, in the order of 3.5, and `nothingNeedsYouBefore`.

**Group 1, in motion,** is fed by the caller, one `InMotion` per operation: `{operation, report, due}`. These are the operation's id as its owner gives it, which of its expected reports is next in the operation's own count, and when that report is due to reach the seat (empty when none is expected). The desk sorts them by `due`, the earliest first, then by operation, and marks one `overdue` when `due < now`. `OperationsInMotion` fills it from the seat's view: one line for each operation that has an unfilled mark, has not lapsed, and has not been superseded, which the seat knows once it hears that a later operation to the same commander has landed. Word that an operation could not go on fills its marks, so a failed one leaves the group; one never heard from again stays, and goes overdue.

**Group 2, decide,** lists each situation of the seat's view that meets all of these:
- it is open and unanswered;
- the seat has not sent an answer to it;
- its window, from `opened` to `actBy`, is at least `SHORT_WINDOW_HOURS`;
- an order sent now lands before `actBy`.

They are sorted by when that order must leave, then by region and id. The order is not the order of `actBy`: an act-by at the Pale twelve hours away comes before one at Home ten hours away.

**Where the seat holds no act-by, the desk works one out** with `EstimatedActBy`, and marks it as its own. Every report carries the governor's act-by from the moment the situation opens, and again whenever it moves (ADR-011), so this is left to a situation about a settlement whose governor has none yet. That is a threatened settlement answered "relieve when the clock starts", whose act-by waits on a siege that has not begun, or one answered "relieve at once" that would not fall first. The estimate is worked out from the arrival (see the ledger below). For an unknown contact inbound it is two hours before the arrival (3.11), never before the situation opened. For the others it is the arrival itself, which starts the clock they wait on. The Briefing's `ActByOf` (S4.13) reads the same estimate, as its comment says it must; it was written against the arrival before this amendment and was brought into line when the two met.

The first version of this ADR assumed that only the threat waiting on the clock lacked an act-by. In fact every situation reached the seat without one until doctrine applied, because the opening report went before act-by was worked out and a move was not reported. The desk then read an inbound contact's window to its arrival rather than to its act-by, two hours too long, so a window doctrine would answer could be offered as a decision, and the ledger had doctrine answer two hours late: in the owner's case, a raider whose governor would answer at 09:50 read as answered from 11:50. A convoy threatened, which is not about a settlement, was offered as a decision with no act-by and no leave-by while its ledger said that nothing could be reached. The owner's decision of 5 December 2026 that governors report act-by closes both.

The arrival had a fault of its own. A siege was read as the arrival of any contact bound for the settlement, so a second raider bound for a settlement the first was besieging read as already arrived, and its days-long window was filed as doctrine's. The owner's decision that a siege is a contact's arrival only if the contact is the besieger closes it.

**Group 3** is one `RegionLine` per region, in the order the caller lists the regions, holding every other situation of the region and each last transmission of a settlement in its group. Each report says why it is there:
- doctrine applied;
- answered by order;
- answer sent;
- short window;
- too late;
- ended unanswered;
- last transmission;
- no siege heard.

**No siege heard** (`NoSiegeHeard`, the owner's decision of 5 December 2026, D60) is a situation about a settlement, other than an unknown contact inbound, with no act-by, nothing applied, not ended, and whose arrival bound is an estimate that word of could have reached the seat: the contact could have arrived, a siege begun then would have been heard by now, none has been, and standing orders hold. Before the decision such a situation was filed by its window, which had closed, as a short window or too late, as though something had been missed. It is placed before the window is read, so it is never a decision. **It goes by when news could arrive here** (the owner's decision of 5 December 2026): `NoSiegeHeard` takes the seat's link and compares now with `SeatLink::Heard` of the bound at the settlement, the bound plus the light from the settlement to its governor and from the governor to the seat. Until then the threat is filed by its window, as before the decision, and its row reads *not yet heard*, as any moment past whose news is on its way. The first version compared the bound with now as a moment there, so at Farpoint the threat was watched at 07:05, though a siege begun at 02:33 there could not be heard at Halla before 07:33. The ledger reads it the same way: its answered row carries `LedgerMark::NoSiegeHeard`, and the screens print "Watch: no siege heard" for the report, the row and the verdict on an order sent now. When a siege is heard the arrival is known, the governor reports an act-by, and the situation leaves the state.

`OpensInFull()` is true for applied doctrine and a last transmission (3.5).

**Group 4** lists the caller's `Opportunity` ids as given. Nothing produces opportunities yet.

**"Nothing known needs you before"** is the earliest of group 1's due times and group 2's leave-by times, or nothing.

### The ledger

`ReadLedger` reads one situation report. Its rows are `LedgerRow`s, each with the following:
- an event;
- `there`, the moment where it happens, empty for the result of an order;
- `here`, the moment its word reaches the seat, or for the order row, when it is sent;
- `earliest`, the plan's "from";
- a mark: *known*, *not yet heard* (it can have happened there), or *ahead* (it cannot have happened yet, even there);
- for what an order changes (an answer, the assault's answer, a fall), `leaveBy`.

The events are, in order:
1. **The situation opened.** For an inbound contact, the range and drive state come from the observation the situation carries: the reading the governor raised it from.
2. **It was answered or it ended.** Not yet heard, doctrine answers it at act-by: the governor's, as a moment, or where the report carries none, the desk's estimate, as a "from".
3. **For a situation about a settlement:**
   - the contact arrives (`ArrivalBoundOf`):
     - the siege's start, when heard, if the situation names no contact or names one the settlement reported there: a siege is a contact's arrival only if the contact is the besieger (the owner's decision of 5 December 2026);
     - else, for a situation that names its contact, the earliest arrival from the seat's track of it;
     - else, for a threatened settlement, which names none, the soonest arrival of the open "unknown contact inbound" situations about the same settlement;
     - else the sighting plus the settlement's shortest warning of a dark approach;
   - doctrine answers the assault an hour later;
   - the settlement can fall, a clock after that, or did, by its last transmission.

An answer sent now is placed where it lands, with its result right after it. `reaches` is the first later row an order changes, and `Margin()` is how long before it the order lands.

## How it is held

These were run and passed under GCC 13 in this repository's cloud container, and under AddressSanitizer and UndefinedBehaviorSanitizer.

**`CommonLogicTests`:**
- **`DeskTests`, eleven tests.** The eleventh reads the operations in motion from the seat's view: heard in part, done, failed, silent and superseded.
- **The first seven.** The four groups in their order whatever order the inputs come in, and the operations by due time. A report past its time is overdue and one due now is not. A window of 5 h 59 min is doctrine's and one of 6 h is offered. An act-by at the Pale that an order misses by a minute is doctrine's, and one it makes by a minute is offered. Decisions are sorted by when their order must leave, and "nothing known needs you before" follows the earliest of both groups. Answered, ended and fallen reports sit under their region. A threat waiting on the clock is bounded by the arrival.
- **The two added with the owner's decisions on act-by.** An inbound act-by the seat has not heard is estimated two hours before the arrival: a contact seven hours out is doctrine's, one nine hours out is offered, and the ledger reads the same estimate as a "from". A threat that names no contact is bounded by the contacts inbound to its settlement, not by a shortest warning of nothing.
- **The one added with the owner's decision on a threat with no siege heard,** `AThreatWhoseArrivalHasPassedUnheardIsWatched`, below.
- **`LedgerTests`, five tests.** The Farpoint example row for row, with the seat holding the sighting and without it. Rows moving from *not yet heard* to *known* as the siege, the assault's answer and the last transmission arrive. An answer landing after the fall reaches nothing. A siege by another force leaves the raiders' arrival where their track puts it; a siege by the raiders is their arrival.

**`GameLogicTests`:**
- **`FarpointTests`.** The engine plays the example: raiders coast past Farpoint's 20,000 km at Tuesday 02:00:05 with their drives off, and a seat at Halla reads the Pale's report at 07:05. The ledger reproduces the plan's seven rows to the minute. Its known rows' "here" is the moment the report reached the seat, to the millisecond. Its order has the moments `Universe::Draft` gives. The desk shows the sighting as handled by doctrine, and the threat it raised as doctrine's for its short window, its ledger row *not yet heard*: the raiders could have arrived at 02:33 there, but word of it could not reach Halla before 07:33. At 07:34 the same threat is watched with no siege heard, on the desk and in its ledger.
- **`ActByTests`, four tests,** on section 12's world. A raider three hours out at 1 g: the report that opens its situation carries the governor's act-by, one report and not two; the desk files it as doctrine's for its short window; and the ledger's answer is that act-by as a moment, not a "from", with an order sent now reaching it by the margin it gives. A second raider bound for Vesper Works while a first besieges it: its window is the governor's act-by, days long, and the desk offers it with the leave-by that act-by gives. A convoy threatened whose act-by moves when Turn back becomes the standing answer: the move reaches the seat before anything has been applied. The fourth, on the hosted run, is below.

**Measured** with GCC 13 at -O1, by timing a binary of only the named tests three times in this container: `FarpointTests` runs in 24 to 36 ms, and the eleven desk and ledger tests together in 8 to 20 ms. At the factor of 13 that ADR-011 measured for CI's Debug build, they add well under a second to CI. Measured the same way after the owner's decisions on act-by, `ActByTests` runs in 22 to 47 ms, and the fifteen desk and ledger tests together in 5 to 11 ms.

**The engine's values behind the example's minutes**, printed from the engine test:

| Row | There | Here |
|---|---|---|
| Opened | Tue 02:00:11.001 | Tue 07:00:13.965 |
| Answered | Tue 02:00:11.001 | Tue 07:00:13.965 |
| Arrived, from | Tue 02:33:50.277 | Tue 07:33:54.326 |
| Assault answered, from | Tue 03:33:50.277 | Tue 08:33:53.473 |
| An order lands | Tue 12:05:02.891 | sent 07:05:00 |
| Result known | | Tue 17:05:07.350 |
| Falls, from | Wed 02:33:50.277 | Wed 07:33:57.883 |

The other figures behind the example:
- The margin is 14 h 28 min 47 s.
- Leave-by for the first answer is Monday 21:00:09.6, so an order for it would have had to leave at 21:00.
- Leave-by for the assault's answer is Monday 22:33:48.6.
- Leave-by for the fall is Tuesday 21:33:45.2.

**Mutations.** Each was tried alone against the first eleven `CommonLogicTests` above, and each failed at least one:
- a short window that includes its bound;
- a report overdue at its due time;
- reach not checked;
- decisions sorted by act-by;
- the arrival without the shortest warning;
- "here" without the delay;
- an answer sent that is ignored;
- the assault answered at the arrival.

With the owner's decisions on act-by, each of these was tried alone against both suites, and each failed the test named:
- the opening report without its act-by, which the next lines of `Assess` then report: `TheOpeningReportCarriesTheActBy`;
- a moved act-by not reported: `AMovedActByReachesTheSeat`;
- every siege taken as every contact's arrival: `ASiegeIsTheArrivalOnlyOfItsBesieger`;
- an inbound estimate at the arrival rather than two hours before it: `AnInboundActByIsEstimatedTwoHoursBeforeTheArrival`;
- a threat without a contact bounded by the shortest warning alone: `AThreatIsBoundedByTheContactsInboundToIt`.

The governor as it was before the decision, opening reports without act-by and moves unreported, fails all three `ActByTests`.

With the decision on a threat with no siege heard, `DeskTests`' `AThreatWhoseArrivalHasPassedUnheardIsWatched` reads a threat whose contact could have arrived two hours ago, and one that could arrive in a minute: the first is watched on the desk and in the ledger, the second is not. `ActByTests`' `TheOwnersMomentReadsTheGovernorsActBy` pins the owner's moment of the hosted run, Mon 07:02: Vesper Works' act-by Mon 09:50, heard 09:51, a margin of 2 h 45 min, filed as a short window. Each of these was tried alone against every suite, and each failed the tests named:
- the desk not placing the state: `AThreatWhoseArrivalHasPassedUnheardIsWatched`, `AThreatThatWaitsForTheClockIsBoundedByTheArrival` and `FarpointTests`;
- the ledger not marking its row: `AThreatWhoseArrivalHasPassedUnheardIsWatched`;
- the state taken before the bound has passed: `AThreatWhoseArrivalHasPassedUnheardIsWatched`, `AThreatThatWaitsForTheClockIsBoundedByTheArrival` and `AThreatIsBoundedByTheContactsInboundToIt`;
- the state taken once the bound has passed there, before word of it could reach the seat: `AThreatThatWaitsForTheClockIsBoundedByTheArrival` and `FarpointTests`;
- the verdict on an order sent now left at "too late": `SeatScreensTests`' `AThreatWithNoSiegeHeardReadsAsWatched`;
- the Briefing's `ActByOf` bounding at the arrival rather than by the estimate: `AnInboundActByIsEstimatedTwoHoursBeforeTheArrival`.

The desk not placing the state also fails `BriefingTests`' `AThreatWithNoSiegeHeardIsHandledForYou`, which reads the one-raid run at Wed 06:00: the help for Brask and for Tuve is handled for you, watched with no siege heard.

## What it costs

- **The desk and the ledger are worked out again on every draw.** A situation costs a handful of light-delay iterations. The MVP's seat holds tens of situations over a run.
- **`SeatLink::Answer` repeats four lines of `World::Draft`.** The engine test is what keeps them equal.
- **Group 3 grows over a run.** Situations are never removed from the view (ADR-011), and the desk lists the ended ones too. Folding what was read at an earlier visit waits for visits (S4.9).

## What it forecloses

- **A desk computed in `GameLogic`.** Anything the desk shows has to be in the seat's view, or follow from the system and where the seat is.
- **Storing the desk's or the ledger's state.** They hold none, so marking a report read, or "keep or change" answered, needs a decision of its own.

## Where the engine differed from the plan

Three differences were put to the owner and answered on 5 December 2026:
- **The far seat now reads what the governor saw.** A far region passes on its tracks only in its daily summary (S4.10), so Halla had no track of the raiders at 07:05 and could not read "at 20,000 km, drives off" until about 12:00. A situation now carries the observation it was raised from, the reading of its contact the governor held as it opened, and every report of the situation carries it (save version 6). Row 1 reads it, so the example reads as written: the engine's first sighting is at 19,942 km, which the plan rounds. It also lets a report of applied doctrine say what the other answers would have done from what it observed (3.5, D41), which the screens of S4.8 can now draw. It costs bytes: on `ScaleTests` under GCC 13 at -O1 in this container, the stage 3 fortnight's save grows from 21,051 to 25,447 bytes with the same 607,164 events, because each situation, in its governor and in every report of it in flight or held, carries 27 bytes more.
- **The plan's minutes are the game's.** MvpPlan 3.5 rounded to the nearest minute where `FormatClock` and `FormatDuration` round down. The plan now reads as the game draws: "from 02:33", "14 h 28 min", and an order that would have had to leave on Monday at 20:59. The tests compare with the game's own formatting, exactly.
- **The example is read at 07:05**, as its order row always said; the prose said 07:02.
