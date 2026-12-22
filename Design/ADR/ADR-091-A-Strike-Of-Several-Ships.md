# ADR-091 — A strike of several ships

Status: accepted for review, 22 December 2026. Built by D419. Amends ADR-006 ("Extended by D419"), ADR-010 (cornered forces) and ADR-012 (Strike).

## Context

ADR-012's operation carries one force and is sent to that force's commander. A guard ship is a force of one point, and the raiders' base holds three or more, so a strike worth sending needs several forces on one order (D40). Two things in the engine stood against it. Each force's arrival is an event of its own, and each one calls `World::Engage`: ships landing at one moment would fight as many rounds as there are ships. And a force with nowhere to withdraw to stayed where it was, so raiders at their base who refused battle, or lost it, stayed beside the ships that had come for them.

## Decision

**The plan names the ships.** `OperationPlan::ships` holds the indices of guard ships of one base, ascending, at most `STRIKE_MOST_SHIPS` (12); the order's `outpost` is the base. Such an order goes to the governor of the base's region, as a founding does. A plan without ships is what it was, byte for byte.

**All or none.** As the order lands, every ship must be a living guard ship of the base, docked there, and the region must hold the price above its reserve: both legs for a strike that returns. Otherwise the order lapses with a `SendRefusal`, which the seat hears.

**They land once.** The first ship's arrival engages for all: every ship is docked by then, and `Engage` counts them as one side. The arrivals that follow at the same moment are skipped (`Operation::HasLanded`).

**A cornered side fights.** A side is cornered when it is not at its own settlement and none of its forces has a home elsewhere or a settlement to go to. It accepts battle at any odds, and is destroyed if it loses the field. If any of its forces can leave, ADR-010's rules hold as before.

**The seat hears of each ship.** An operation report carries one force, so with each one the commander sends a `DetailReport` of every ship of the strike, and one more as the survivors turn for home. Without it the map drew all ships but the first at home. If none is left, no word comes, as before.

**A base reports a guard ship that lands at it,** by whatever flight. The report's flight stands until the next report, so the client reads a guard ship whose flight has ended as docked where it was bound (`GameApp::ShipAsOf`), except at a raid source, where only word of a strike that stays says so.

**One calculation for the sheet and the server.** `CommonLogic::PreviewStrike` gives the moments and the price. `Operation::Preview` agrees with it to the millisecond, at all three thrusts and end conditions.

**The plan now holds a vector,** so `Order`, `OrderRequest` and `OperationPlan` are no longer trivially copyable.

## Measured

On a Linux build of the logic with g++ 13, not the shipped MSVC build. Three guard ships, Cradle to the raiders' base, leaving on day 14 at 19:00:

| Thrust | Flight | Propellant, both legs | One leg |
|---|---|---|---|
| 1 g | 2 d 1 h 11 min | 11.4 | 5.7 |
| 0.3 g | 3 d 18 h 41 min | 6.4 | 3.2 |
| 0.1 g | 6 d 15 h 35 min | 3.8 | 1.9 |

At 1 g, word of the fight is due 4 min 15 s after they land, and they are home 4 d 0 h 37 min after they left.

One fight over the six throws of the die, the raiders there first and cornered:

| Ships | Against 3 | Against 2 |
|---|---|---|
| 2 | the raiders hold | the raiders hold |
| 3 | the raiders hold, 2 left on each side | the base falls on 2 to 6, 2 ships left; on a 1 the raiders hold |
| 4 | the base falls, 3 ships left, 2 on a 1 | the base falls, 3 left |
| 5 | the base falls, 4 ships left, 3 on a 1 | the base falls, 4 left |

In a run left alone the base holds 6 on day 1, 5 on days 4 to 8, 3 on days 10 to 13, 6 on days 14 to 23, and 5 from day 25: the guard of 2, the raids that wait there, and those that have come home.

## Tests

- `GameLogicTests/StrikeTests.cpp`: a strike leaves, fights once as one side, and its survivors return and can be sent again; the seat hears of each ship; the same from a save made in flight; every refusal; the cornered guard; a strike too weak, and one that refuses; an empty base; a return by a date; a base in another region.
- `CommonLogicTests/StrikePlanTests.cpp`: the plan's bytes with ships and without, and lists refused.
- `GameLogicTests/OperationTests.cpp`: the raider in `AStrikeReturnsAfterItsEngagement`, which refuses battle, now has a home to fall back to. Without one it would be cornered.
- `GameAppTests/SystemScreenTests.cpp`: the sheet from the base's card to the order, on phone and tablet; the most raiders each odds fight; a guard ship whose flight has ended.
- `Tools/ScreenPreview/Shoot.py`: `{d,t,p}-strike-plan`, `t-strike-turns-back` and `t-strike-flying`.

## What it forecloses

- A strike from two bases on one order.
- Ships of other kinds in a strike.

## Not done here

- The report of the battle, and what the base's fall changes: the next parts of D418. Until then the guard's fall changes nothing more: raiders away on a raid come home to the base, and only forces destroyed there fly no more raids.
- Ships thrown back are shown flying to the raiders' base in the base's list until they land at home; the map shows them as the last word had them.
