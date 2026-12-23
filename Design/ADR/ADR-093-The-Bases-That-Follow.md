# ADR-093 — The bases that follow

Status: accepted for review, 22 December 2026. Built by D422. Amends ADR-006 ("Extended by D422") and ADR-090 (more than one raid source).

## Context

The raiders' base was a body, a region, a sensor and a guard, put there once by the raid plan. Destroying its guard changed nothing else, and the code that traces a raid knew one added body only.

## Decision

**`GameLogic/RaiderBases` holds which base stands.** It is state of the universe, changed only inside events. A scenario opts in with `Universe::KeepRaiderBases`: the first week does, the Ruler's Desk does not (D86).

**The fall is a clash.** `World::Engage`'s clash now says at which body. The base falls when raiders lose a fight at the standing base and none is left docked there. `RaiderBaseStands` is queued `RAIDER_BASE_FOLLOWS_DAYS` later.

**The next base is made as the first was,** by `ApplyRaidPlan` on an orbit of its own. Its bearing is one draw from a fork of the run's generator, so the run's dice are untouched. It is drawn from the whole degrees at least 60 from every other distant moon; where no such degree is left, 5 fewer, and so on.

**Raiders whose home fell get the new one as home.** Those docked at the old body leave at once; one that lands there later flies on.

**Its first flight shows it.** `RAIDER_BASE_SCAVENGER_POINTS` leave it for the fallen body as it stands, burning at 1 g, and come back. Without that flight nothing would light a drive there, and the seat could never find it.

**Every added body can be a raid source.** `World::LoneBodies` replaces the first lone body in tracing, in mending old saves and in the consistency check.

**The client reads the fall from the strike's word.** `BaseFellAt` looks for a strike's mark with a battle won and no raider left. `KnownSystem` names that body the fallen base.

**Raids that recur are built and off.** `Keep` takes the time of the first raid, or none, and the save holds which. `RAIDS_RECUR` decides for a new run.

## What was measured

On Linux with g++, the hosted seed, stream 1.

- Before day 38 a run that keeps bases, untouched by the player, fired the same 634,186 events as one that does not.
- Strikes of three guard ships from Cradle at 1 g, there and back:

| Target | Flight | Propellant | Word after landing |
|---|---|---|---|
| First base, 0.5 AU | 48.5 h | 11.2 | 250 s |
| Second, 0.65 AU | 55.7 h | 13.0 | 319 s |
| Third and later, 0.8 AU | 61.3 to 61.6 h | 14.2 to 14.4 | 393 to 397 s |

- With recurring raids on, from day 36 on four seeds: Defences 1 alone destroys one raid and is spent. One guard ship alone never holds. A guard ship behind Defences 1 holds between two raids and all four measured. An undefended home is besieged for seven days and plundered each time. These figures are for the owner's choice.

## Amended by D435, 23 December 2026: the raids are on

`RAIDS_RECUR` is true. `CarryIntoLaterBases` gives raids to a run whose bases were kept without them, through `RaiderBases::StartRaids`, from the next of the fourteen-day moments. A base that follows a fall schedules its own.

`RaiderBases::Launch` sends nothing while the home is besieged or its output is stopped. The next launch is scheduled all the same, so the rhythm stays, and the rule reads only what the save already holds. No byte of the save moves.

Measured on Linux with g++, the hosted seed and two others, a home left alone from day 36 for 168 days: 6 raids and 6 sacks, on days 47, 75, 103, 131, 159 and 187; 42 days besieged and 42 without output. The stores after each sack were 484, 392, 346, 323, 312 and 306 tenths of a unit of materials.

## What it forecloses

- Two raiders' bases at once.

## Tests

- `GameLogicTests/RaiderBaseTests.cpp`: the fall, the wait and the next base's place, guard and flight; raiders that were away; the second base traced, surveyed and struck; a third and a fourth; saves in every wait, from before this and from stage A; the recurring raids when they are on.
- `GameLogicTests/StrikeTests.cpp`: the same strike order fells the first base and then the second.
- `GameAppTests/SystemScreenTests.cpp`: the fallen base and the new raid source on one map, their cards and news.
- `Tools/ScreenPreview/Shoot.py`: `t-new-base`, `t-new-base-rail` and `p-new-base`.

## Not done here

- Each base adds a region and a sensor that stay for good. No cap is set on how many follow.
