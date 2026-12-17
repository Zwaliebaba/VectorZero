# ADR-056 — The governor's plan

Status: accepted for review, 11 December 2026; amended by SB.4 (ADR-057). SB.5, the governor's plan and its order (D110, D112, D147), with the readings the owner adopted from the stage-B model on 11 December 2026 (D240).

## Context

SB.3 (ADR-055) made the governed colony: a region with its own stores and outpost, whose builds the seat may not queue (D101). Its governor built nothing. D110 and D112 give the governor a plan of three parts: a dial, grow or arm; a supply rule, which keeps so many days and sends the rest to a region (D148); and one named project. D147 says how it builds by it, D216 what the keep counts, and D101 that the seat sets the plan by an order at light speed. The stage-B model (`Tools/OverhaulTuning/StageB.py`, `Tables.py`) plays a governor by those rules, with figures the owner adopted as readings: the default plan, the supply rule's days, and how often the governor looks.

Stage A has the parts the plan acts through: `Universe::OrderBuild` and `OrderShip` (ADR-029, ADR-032), the rules both halves ask (`CommonLogic::RefusalFor`, `ShipRefusalFor`, ADR-034), and the order pattern of ADR-034: an `OrderKind`, a record in the seat's view, a result reported back.

## Decision

**The plan is one value, carried whole.** `CommonLogic::GovernorPlan` (`GovernorPlan.h`) holds the dial (`Dial::Grow`, `Dial::Arm`), the project and the level it is taken to, the supply rule's days and the region the surplus goes to. The default, which every colony starts on, is the model's: grow, Mine 3, two days, home (`COLONY_PLAN_PROJECT_LEVEL`, `COLONY_PLAN_KEEP_DAYS` in `Tuning.h`; the home is the region of the outpost the settler left from). `IsValidPlan` accepts a dial, a level the project's kind has, and days from `SUPPLY_KEEP_DAYS_CHOICES` (2, 4, 7). The supply rule's half is carried now, though only its keep acts, so that the order and the save change once: SB.4's freighter ships the surplus to `sendTo`.

**The order.** `OrderKind::SetPlan` (19; `ORDER_KIND_COUNT` 20), to the colony's region, as every governor's order is. `World::Draft` refuses a plan `IsValidPlan` refuses, so a bad plan is never recorded. When it lands, `Governor::Carry` hands it to `Universe::SetPlan`, which takes it only at a colony and only when its surplus goes to another region of the colony's empire; otherwise the order lapses and the plan in force stands. A plan taken is built by at once.

**On disk, the order moves no byte.** A plan takes the places SetPlan does not use: the project in the module's, its level in the site's, the days in the ship's place in a queue, `sendTo` in the array's region, and the dial in the opportunity's `u32`, as the research item and the temperament already do (ADR-031, ADR-055). `Order::Serialize` maps them through locals, clears the borrowed fields on read so they read back as defaults, and fails a plan that is not valid. `World::Submit` keeps only the plan's own fields for a SetPlan. Every order written before reads as it did.

**The plan as the seat knows it.** `PlaceView::PlanOf` reads the seat's own records: the last plan sent to the colony whose result has come back and did not lapse is *confirmed*, and a later one whose result has not is *sent*. No confirmed plan means the default. This is MvpPlan's "as sent and as confirmed", and needs no report of its own: the order's result is the report.

**The governor builds by it.** `Governor::BuildByPlan` follows the model's `Govern` and `DialChoice`:
- **The keep.** For each good, `max(reserve, keepDays × own output per day)`, the output gross, from the colony outpost's built Mine and Ice works (D216). A cost is paid only from above it. `PoolRatePerDayTenths` is not used: it is net of use and of rationing.
- **The project first.** Its next level, if `RefusalFor` allows it, if it is within the project's level, and if it is paid above the keep.
- **Otherwise the dial.** On grow, the cheapest allowed level of Command, Depot, Habitat, Ice works and Mine, by cost and then build time, ties broken in that order, which is the model's alphabetical one; a Habitat above level 1 only once Mine can go no higher now, and a Depot only when a store is within a day and a half of its own output of its limit. If the cheapest is not paid, the governor waits for its next look rather than take a dearer one. On arm, Defences while `RefusalFor` allows another level; a level queued, or a full queue, is waited for. Once Command, research or the highest level stops Defences, guard ships, when `ShipRefusalFor` allows one and it is paid above the keep. The dial never builds the Shipyard: a colony arms with ships only with the Shipyard as its project.
- **Each build goes through `OrderBuild` or `OrderShip`,** so it passes `BuildRefusalAt` or `ShipRefusalAt`, the rules the seat's builds pass. A new module goes on the lowest free site, an upgrade on its own, Defences on none. It is never refused as `Governed`: that refusal is in `Carry`, for the seat's orders only.
- It queues until nothing is chosen. Every build takes a slot of the queue, and every ship a berth and its cost, so the loop ends.

**When it looks.** At the founding, when a plan lands, and every `GOVERNOR_LOOKS_EVERY_MINUTES` (60, the model's guess) by event kind 29, `GovernorLooks`, whose subject is the colony's region; it was free. `FoundColony` schedules the first, each look schedules the next, and `Universe::IsConsistent` requires exactly one pending for every colony and none for any other region.

**The save.** `Colony` gains the plan in force: `COLONY_BYTES` from 15 to 27 (dial 1, project 1, level 4, days 4, region 2). It is read with `IsValidPlan`, and `IsConsistent` adds that `sendTo` is another region of the colony's empire. A save with a colony written between SB.3 and this change no longer reads; no such save has left the repository, so ADR-006's rule for extending format 14 in place holds. A save without a colony is unchanged, byte for byte.

## Tests

- **`GameLogicTests`' `ColonyTests` (5 new, 12 in all).** A colony starts on the default plan sending home, and at its founding queues Mine 1, its project, then Ice works 1, the dial's cheapest, paid from the cargo; three days on its Mine stands at least at the project's level and its stores have not gone below the reserve, and a load of it is consistent. A plan lands after the light delay and not a millisecond before; the seat reads it as sent and then, once the result is back, as confirmed. A plan to a region that is not a colony's, or sending the surplus to the colony itself, lapses and leaves the plan in force; one with days not on the list, or a level past the kind's highest, is not sent. On arm, with the Shipyard as its project and its store full, the governor builds the Shipyard to the guard ship's level and Defences as far as the rules allow, orders no guard ship while another level of Defences is allowed, and stops at the two berths Command gives with the cost of a third still above the reserve. The plan order reads back from the places it borrows, is as long as any order, and a bad plan fails the write.
- **Changed:** `TheCharterLetsASettlerFoundAColony` now expects the cargo less Mine 1 and Ice works 1, which the governor queues at the founding; `TheSeatDoesNotBuildAtAColony` no longer expects the colony's Mine unqueued, since its governor queues it, and still checks the seat's build is refused as governed.

## What it forecloses

- A plan's parts sent as separate orders.
- A report of the plan in force apart from the order's result.
- The governor reading net rates for its keep.

## Not done here

- **The surplus is not shipped.** `sendTo` is recorded and checked; SB.4's freighter acts on it, and home's own rule (D148) is SB.4's. *Done since: SB.4 (ADR-057).*

## Amended by SB.4 (ADR-057)

A region with a supply rule set by `SetSupplyRule` is looked at every hour too, by the same event kind. `IsConsistent` now requires one pending look for every colony and every region with a rule. The keep is `Universe::KeepTenths`, shared with the freighter, and is summed over the region's outposts; at a colony, with one outpost, it is unchanged. The plan's `sendTo` is acted on only by freighters based at the colony, since a freighter loads only at its base.
- **No screen sets the plan.** SB.9's planet screen sends `SetPlan` and draws `PlanOf`; until then the order is reachable only from code. *Done since: SB.9 (ADR-068, ADR-069, ADR-071).*
- **The "new project?" request** when the project is done is SB.6's. *Done since: SB.6 (ADR-059).*
- **The model's sacked colony waits**; a colony is not sacked until SB.10's raid, and that rule comes with it. *Done by SB.10 (ADR-058): `BuildByPlan` returns while the colony's output is stopped.*
- **The tie-break and the Depot's day and a half** are the model's, and are kept so that the retune can compare logs with it; neither is the owner's decision beyond D240's adoption.
