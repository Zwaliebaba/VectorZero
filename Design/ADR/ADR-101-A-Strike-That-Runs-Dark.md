# ADR-101 — A strike that runs dark

Status: accepted for review, 22 December 2026. Built by D434. Amends ADR-006 ("Extended by D434"), ADR-010 (a side may be caught cold), ADR-031 (the last item is listed), and ADR-091 and ADR-095 (a strike's fourth way to fly).

## Context

Running dark was the last research item without a rule. ADR-095 left it out because it needs a flight that coasts, kept in the save, and an enemy that acts on seeing a drive. The flight was there already: `FlightProfile::burnEachEnd` flies the raids that coast (ADR-004), and a force saves its profile. Only the enemy was missing.

## Decision

**A plan says that it runs dark.** `OperationPlan::runsDark` is for a strike of a base's guard ships at their own 1 g, and refused on any other plan. `OperationPlan::Profile` is the one place that turns a plan into a flight. A dark one burns `DARK_BURN_EACH_END_HOURS`, 6 hours, at each end and coasts between, there and back. The server refuses it with `SendRefusal::DriveNeeded` until Running dark is researched.

**Raiders it reaches unseen are caught cold.** In `World::Engage` the strike counts `CAUGHT_COLD_POINTS`, 1, more as it lands, if it coasted on the way and the raiders were there first at a place with no settlement. The point counts as a dug-in point does: in every comparison, in the odds the strike accepts, and in none of the losses it deals. It is `FightSide::surprisePoints`, apart from the dug-in points because a wall can lose those.

**A strike that is seen fights as before.** The raiders who see its drive have manned their ships, and that is the fight ADR-091 measured. So nothing already in the game becomes harder.

**On the screens.** The strike sheet's thrust row gains **Dark**, once the item is researched and the way is long enough to coast. The line under it says what it does, and the most raiders the ships will fight counts the surprise. The report says "They never saw it coming." and "Went dark" where it said "Turned round".

## What was measured

In the preview's first week on day 12, three guard ships from Cradle to the raiders' base, 0.49 AU, and home. The first three rows are ADR-095's.

| | Home after | Propellant |
|---|---|---|
| 1 g | 4 days 1 h | 11.4 |
| 0.3 g | 7 days 7 h | 6.2 |
| 0.1 g | 12 days 16 h | 3.6 |
| Dark | 8 days 14 h, landing after 4 days 11 h | 2.8 |

One fight over the six throws of the die, the raiders there first and cornered: how many throws fell the base.

| Ships | Against 2, seen | Dark | Against 3, seen | Dark | Against 4, seen | Dark | Against 5, seen | Dark |
|---|---|---|---|---|---|---|---|---|
| 2 | 0 | 5 | 0 | 0 | 0 | 0 | 0 | 0 |
| 3 | 5 | 6 | 0 | 5 | 0 | 0 | 0 | 0 |
| 4 | 6 | 6 | 6 | 6 | 0 | 5 | 0 | 0 |
| 5 | 6 | 6 | 6 | 6 | 5 | 6 | 0 | 5 |
| 6 | 6 | 6 | 6 | 6 | 6 | 6 | 6 | 6 |

A plan that does not run dark keeps its bytes, and one that does is no longer.

## What it forecloses

- 0.1 g for a strike once Running dark is researched: dark is sooner and cheaper at this distance. That is what the branch's last item buys. 0.1 g still serves a ship sent alone.

## Tests

- `CommonLogicTests/FightTests.cpp`: the point in the comparisons and not in the losses.
- `CommonLogicTests/StrikePlanTests.cpp`: the plan's bit, and the plans that may not carry it.
- `GameLogicTests/StrikeTests.cpp`: the refusal without the research; both previews agree; an even strike that is seen loses and one that runs dark fights at the point more, the same from a save made while it coasts.
- `GameAppTests`: the most raiders a dark strike fights, and the Lab that lists all thirteen items.
- `Tools/ScreenPreview/Shoot.py`: `t-dark-strike` and `p-dark-strike`.

## Not done here

- A survey ship, a freighter or a single guard that runs dark. Nothing acts on seeing them yet.
- Raiders who see a strike and keep their raids at home, or call them back.
