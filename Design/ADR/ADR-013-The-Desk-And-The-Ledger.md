# ADR-013 — The desk and the ledger

Status: accepted, 5 December 2026. Written with stage 4 of the MVP plan (S4.7).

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

A situation about a settlement that has no act-by is bounded by the soonest its contact can arrive. That situation is the threat answered when the clock starts, which waits on the clock.

**Group 3** is one `RegionLine` per region, in the order the caller lists the regions, holding every other situation of the region and each last transmission of a settlement in its group. Each report says why it is there:
- doctrine applied;
- answered by order;
- answer sent;
- short window;
- too late;
- ended unanswered;
- last transmission.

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
2. **It was answered or it ended.** Not yet heard, doctrine answers it at act-by.
3. **For a situation about a settlement:**
   - the contact arrives: the siege's start when heard; else the earliest arrival from the seat's track; else the sighting plus the settlement's shortest warning of a dark approach;
   - doctrine answers the assault an hour later;
   - the settlement can fall, a clock after that, or did, by its last transmission.

An answer sent now is placed where it lands, with its result right after it. `reaches` is the first later row an order changes, and `Margin()` is how long before it the order lands.

## How it is held

These were run and passed under GCC 13 in this repository's cloud container, and under AddressSanitizer and UndefinedBehaviorSanitizer.

**`CommonLogicTests`:**
- **`DeskTests`, eight tests.** The eighth reads the operations in motion from the seat's view: heard in part, done, failed, silent and superseded.
- **The first seven.** The four groups in their order whatever order the inputs come in, and the operations by due time. A report past its time is overdue and one due now is not. A window of 5 h 59 min is doctrine's and one of 6 h is offered. An act-by at the Pale that an order misses by a minute is doctrine's, and one it makes by a minute is offered. Decisions are sorted by when their order must leave, and "nothing known needs you before" follows the earliest of both groups. Answered, ended and fallen reports sit under their region. A threat waiting on the clock is bounded by the arrival.
- **`LedgerTests`, four tests.** The Farpoint example row for row, with the seat holding the sighting and without it. Rows moving from *not yet heard* to *known* as the siege, the assault's answer and the last transmission arrive. An answer landing after the fall reaches nothing.

**`GameLogicTests`:**
- **`FarpointTests`.** The engine plays the example: raiders coast past Farpoint's 20,000 km at Tuesday 02:00:05 with their drives off, and a seat at Halla reads the Pale's report at 07:05. The ledger reproduces the plan's seven rows to the minute. Its known rows' "here" is the moment the report reached the seat, to the millisecond. Its order has the moments `Universe::Draft` gives. The desk shows the sighting as handled by doctrine and the threat it raised as doctrine's from the start.

**Measured** with GCC 13 at -O1, by timing a binary of only the named tests three times in this container: `FarpointTests` runs in 24 to 36 ms, and the eleven desk and ledger tests together in 8 to 20 ms. At the factor of 13 that ADR-011 measured for CI's Debug build, they add well under a second to CI.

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

**Mutations.** Each was tried alone against the eleven `CommonLogicTests` above, and each failed at least one:
- a short window that includes its bound;
- a report overdue at its due time;
- reach not checked;
- decisions sorted by act-by;
- the arrival without the shortest warning;
- "here" without the delay;
- an answer sent that is ignored;
- the assault answered at the arrival.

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
