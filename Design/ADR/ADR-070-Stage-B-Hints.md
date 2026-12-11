# ADR-070 — The chamberlain's hints for stage B's firsts

Status: accepted, 11 December 2026: the owner took the drafts and the model's figures as they stand (D252 to D254). SB.11 (D118): the charter, the first far report, the first request and the first convoy.

## Context

SA.7 (ADR-042) gave the chamberlain's hints: `CommonLogic::PendingHintsAt` reads them from the seat's view and its client's star system, holds no state of its own, and shows at most `MAX_SHOWN_HINTS` in `HintKind`'s order. Its rule is that every done condition reads only what never goes back, so a hint that has left the rail never returns, and a restored run shows the same hints.

Stage B's firsts break the obvious triggers of that rule:

- **A colony's outpost reading keeps only its latest report.** It has no first-heard time.
- **A fleet's ship reports describe the ships as they fly now.** Once the first freighter lands, the next one in flight would look like "the first".
- **Nothing in a run marks where stage B starts.** B continues A's run, whose sim time 0 is day 1 at 19:00.

## Decision

**Four kinds, after D184's**, in this order: FirstRequest, Charter, FirstFarReport, FirstConvoy. Two new points:
- `Request`: a request's sheet.
- `Outpost`: the planet screen of a base.

`ChamberlainHint` gains:
- the send's `errand`;
- `waiting`, where nothing is to be done but wait;
- the `request`;
- a landing time `at`;
- the goods a founding takes, or a cargo carries.

**"First" is anchored on the seat's own order records, which the view never erases.**
- **The far founding** is the seat's first SendShip with errand Found to a body in another group, not refused or lapsed.
- **The first cargo** is its first SendCargo.

**The charter and the first request wait `STAGE_B_FROM_DAYS` (7) into the run.** Stage A's week then keeps D184's hints alone. The newcomer test now asserts that no B kind is seen in A's first session.

**Charter (D90, D108).** Shown from the gate until the far founding is sent or a base in another group is heard of. Its steps use the client's own rules, so the hint never points at an order the run would refuse:
1. Reach's items in order (`REACH_RESEARCH`: settler, freighter, charter), skipping any researched, queued or sent. Each is checked with `ResearchRefusalFor`: below the Lab level its tier needs, the hint asks for the Lab; while that level is queued, or the item is refused for another reason, it waits.
2. While the charter is researched, a wait.
3. The Shipyard level a settler needs.
4. The settler:
   - built: Ship, then ShipQueue while it is in the queue;
   - docked: sent to found at the nearest body in another group with no base of the seat's, surveyed if any such is.
   
   While the home stores do not hold the founding's goods above their reserves (the flight's propellant and `COLONY_CARGO`), the Send waits. While they do not hold the settler's own cost (`ShipCost`), the Ship step waits too (amended 11 December 2026, below). No body is named in the engine or in fixed text.

**FirstFarReport (D93, D101).** Shown once the far founding's colony has reported. It goes when either happens first:
- the seat sends a SetPlan to the colony's region;
- `FIRST_FAR_REPORT_HINT_SUMMARIES` (2) daily summaries pass after the founding. The founding time is the settler's flight, planned from when the order landed, plus `FOUND_BUILD_DAYS`.

It points at the colony's planet screen, where SB.9's plan stands.

**FirstRequest (D114, D243).** The earliest request heard, until it is answered or a later one is heard. Its text does not depend on the request's kind. A tap lands where the request's rail item does (`RequestJump`, ADR-069): a project on its colony's screen.

**FirstConvoy (SB.6, D148).** Shown from the seat's first SendCargo until it lands. The landing is the freighter's flight, planned from its base to the cargo's body from when the order landed. It points at the planet screen of the base it lands at.

## What it forecloses

- **Convoys the governors run themselves under the supply rule leave the seat no record, and are not hinted.**
- **The gate is a time, not an event.** `STAGE_B_FROM_DAYS` is where stage B starts in a run; if the owner ever marks stage B's start in the run itself, the gate should read that instead.
- **The first far report's hint does not come back** if the colony is lost: the colony's reading stays in the view.

## The owner's answers

The owner's choices of 11 December 2026:
- **The gate** is a week after the start (D252). Splint comes only from stage B (D248), so its found request never falls in A's week.
- **The far report's hint** leaves two summaries after the founding if the plan is never set (D253).
- **Convoys the governors run themselves** are not hinted (D254).
- **The texts** in `GameApp/ChamberlainRail.cpp` stand as drafted.

## Amended, 11 December 2026: the settler's build waits for its goods, read to now

The day-28 run of a newcomer on the hints found two places where the charter pointed at an order the run refused, against its own rule:

- **The Ship step had no wait for goods.** It pointed at building a settler whenever none was queued or docked, so a home short of the settler's 10 propellant above its reserve had its build refused as `GoodsShort` at every visit, from day 13 to day 27 of that run. The step now waits while home's stores do not hold `ShipCost(Settler)` above their reserves.
- **The Send step read the stores as reported.** A base at home reports when something changes there, not every day, and in that run the home report stood unchanged for up to nine days while its stores rose. Both waits now read each store carried from its report to now at its rate, never past its limit, as the base view does (`BaseFeed::StoreAt`), in `HomeHolds`.

**Tests.** `StageBHintTests`' `TheCharterWaitsForGoodsCarriedToNow`: with 5 propellant above the reserve, rising 3 a day, the settler's build waits and is due two days on; docked, its send waits, and ten days on it is due. Two mutations fail it: the Ship step's wait removed, and the stores read as reported.

These change only what the hint shows. The run's outcome in that run did not change: the newcomer still founded nothing by day 28, for want of propellant and after a sack on day 11, which is the owner's to weigh.
