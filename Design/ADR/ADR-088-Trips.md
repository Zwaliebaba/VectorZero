# ADR-088 — Trips

Status: accepted for review, 21 December 2026. Built by D415. Amends ADR-006 ("Extended by D415") and ADR-012's scout.

## Context

A shadow (`World::SendShadow`) and a scout on a Scout operation were away only on a timer. The shadow was back four times its outbound flight after it left (`SHADOW_AWAY_FACTOR`), and the scout four times its time to pass (`SCOUT_AWAY_FACTOR`, `ScoutBackAt`). Neither had a course. The player's map drew a guard that had split a point off as if nothing had left, and a scout as docked at home. D411 and D412 drew the other ships on their courses, so these two were the only ships away that the map could not show.

The owner chose that a trip stays unseen and untouchable while away, as before. It is not a `Force::flight`, sensors do not see it, and no one meets it. The owner also chose that the ship is back when its trip lands, in place of the two factors. The leader read the frame and the shape of the trip and passed the build to this session. This ADR records how it was built and what it measured.

## Decision

**A `CommonLogic::Trip`, planned once as the ship leaves, and stored.** `PlanTrip` takes the kind (shadow or scout), its subject (the contact's force index, or the target's body index), the home body, the departure, the moment of the pass, the pass point round the star, and the thrust. It returns nothing for a home that is no body, a pass not after the departure, or a thrust that is not positive. Nothing about the trip is worked out again later, so a save and a replay fly the same course.

- **The frame.** Position is `BodyPositionAt(home, t) + direction · s(t)`. `direction` is the unit vector from home to the pass point, both as they are at the pass. A zero gap points along +x.
- **Out.** The ship burns at 2·gap/T², where T is the time from departure to the pass, never above its thrust: 1 g for a shadow, the operation's thrust for a scout. One that could not reach the point passes as far towards it as its thrust takes it, `passMeters = min(gap, ½·a·T²)`. It passes at full speed at T, turns about and brakes, and is at rest at 2·passMeters at 2T (`TurnsForHome`).
- **Home.** Rest to rest at full thrust over 2·passMeters, lasting 2·√(2·passMeters/a), rounded up to the millisecond. The ship lands at `lands`.
- **Its phases** are Docked, Accelerating, Braking, HomeAccelerating, HomeBraking and Landed (`Trip::PhaseAt`). The map's glyph burns in all but the first and last. Its nose points out while accelerating out and braking home, and back otherwise.

**The events.** `ShadowMeets` and the scout's `Passes` stay at the pass. `ShadowReturns`, `ScoutReturns` and the operation's `m_legArrival` move to `lands`. A shadow that does not meet its contact inside `SHADOW_SEARCH_HOURS` passes where the contact truly is at the give-up time, as far as 1 g takes it. A scout's preview (`Operation::Draft`) plans the same trip, so its Acts and Returns marks are the pass and the landing.

**The truth stays at home.** `Force::trip` is held beside `shadowing` or `scoutingUntil`. It does not change `ForcePositionAt`, `DockedAt` or `ForcesAt`, so a sensor still places the force at its home body, docked, and nothing can fight it there. `World::IsConsistent` asks that a trip's home is the force's body, that its landing is the moment `shadowing->back` or `scoutingUntil` holds, that it has left, and that its subject exists.

**The carrier: `ForceReport.trip`.** The seat must hear the trip, since it cannot work out a shadow's meeting itself, and it must hear it with the light delay of the body the trip leaves from.
- **A shadow** is heard through `ReportFromSettlement`, which a region forwards to its seats at once, as it does a settlement's report of a fight. The settlement reports the guard and its shadow as they leave, and again when the shadow lands. Its `ForceReport` for the shadow carries the trip as it leaves. The landed report carries none, and the shadow at the strength it has after rejoining.
- **A scout** is heard through the commander's `OperationReport.force` as it leaves, which already went from the body with that body's light delay. It now carries the trip.
- **Why these.** Both paths existed and went from the right place. The view already kept the newest `ForceReading` of each force, and the map already drew own forces from it. A new message kind would have added a payload to the variant, its save bytes and its receipt, to carry the same report. A shadow leaving a body with no settlement is not reported. In the game today a guard is always at a settlement.
- **The view keeps the trip until it lands.** `PlaceOwnForce` carries a reading with a trip along it while `now < lands`, and afterwards puts the force at its home. A later reading replaces it, as any newer reading does.

**The map.** In D412's look, with no new colour:
- the whole course, home to the rest point, is a faint glow;
- the part flown is dashed, and the part ahead, to the end of the leg it is on, is bright, at a flight's width and alpha, brighter once chosen;
- a tick crosses the line at the pass point, a small ring marks the rest point, and the landing ring and dot sit at home;
- the tag reads "shadowing ERRAND · back 16:30" or "scouting Veil · back 15:31". The contact's name is the one the map gives it (UNKNOWN SHIPS, RAIDERS once named, or a call sign by D414), and the clock is `ClockText` of the landing;
- a shadow split off a guard is its own mark: it is a force of its own in the view.

**The save.** Format 15 is extended in place, by ADR-006's second means. A trip is 57 bytes, set out in ADR-006's "Extended by D415". It goes after the shadowing or scouting it belongs to, under that field's presence byte widened from 0/1 to 0/1/2. A `ForceReport`'s byte after its body widens from 0/1 to bits 1 and 2, with the trip after the flight. An older save has neither 2 and reads unchanged, and its shadow or scout comes home on its stored timer, with no course. Saved again, the force has no trip, so the save keeps its own bytes. A build from before this change refuses a save holding a 2, as a widened range always is. No format number changes.

## Measured

Every figure here comes from a Linux build of the logic with g++ 13, not from the shipped MSVC build. Probes outside the repository ran the cases below.

- **A scout from Cradle, by the old factor and by its trip.** The probe flew scouts to all 5 other bodies at each of the three thrusts, leaving on each of the first week's 7 days at 09:00: 105 trips. Each lands 0 to 2 ms before four times its time to pass, and never later. The rounding to the millisecond is all that separates the two rules: at full thrust both ways, out-and-rest and home take 2T each. At 1 g, Veil passes at 2.600 h and lands at 10.400 h, Marrow passes at 37.759 h, and Tessaly Reach at 286.186 h.
- **A shadow in the first week.** The first week has no player force, so no shadow can leave in a real run. A probe gave Cradle a guard of 2 and answered the day-3 scout with Shadow, at 39.083 h. The shadow did not meet the scout inside 24 hours. Its gap at the give-up time was 36,615,629 km, so it passed as far as 1 g takes it. It burned at the full 1 g, and landed at exactly 96 h, four times its 24 hours out: a shift of 0. The seat heard the trip within the probe's one-minute step.
- **A shadow at the Ruler's Desk** (a raider of 3 from Ashfall to Pale Harbor, arriving at 12, 20, 30, 45, 60 and 90 h). The shadow meets it 1.5833 h (5,700,000 ms) after it leaves, at 9.677 to 9.679 m/s², under 1 g. It lands about 6.312 h after it leaves, against 6.3333 h by the old factor: 76.2 to 77.4 s earlier. At 30 h it leaves at 28.0105 h, meets at 29.5938 h and lands at 34.3227 h. The raider arrives at 30.000 h, so the guard has fought before the shadow is back, by either rule. The seat at Vesper Works hears the trip about 5.0 h after it leaves (18,006.6 s), Pale Harbor's light delay at the desk's scale, and hears the landing the same time after it lands.

A trip under its thrust lands up to about a minute and a quarter earlier than the factor said, and one at full thrust lands within 2 ms of it. Nothing in the first week or the desk's sweep changes outcome by it, by `GameLogicTests` and `SweepTests` unchanged.

## Tests

- `GameLogicTests/TripTests.cpp`:
  - a point beyond the thrust is passed as far as it gets, and lands at four times its time out;
  - a scout passes its target and lands within the rounding of four times its time out;
  - a trip saves in 57 bytes and reads back equal.
- `GameLogicTests/DoctrineTests.cpp` (`ResponseTests`):
  - the shadow flies its trip past where the raider truly is at the meeting, to rest at twice the gap, and home: back at `lands` and not a millisecond before;
  - on its trip it is unseen and untouchable, neither docked at Pale Harbor nor among its forces or anyone's hostiles;
  - the seat hears it leave, late by Pale Harbor's light but of the moment it left, with its course, and hears it land with none;
  - a shadow away saves with its trip, loads to the same bytes, and lands at the same moment as the run it was saved from;
  - a save cut back to the old bytes (each trip removed, each 2 set back) loads with the shadow on its timer, saves to its own bytes, and brings it home at the same moment;
  - two runs of one seed fly the same trip and save the same bytes.
- `GameLogicTests/OperationTests.cpp`: the scout's preview is its trip; the scout flies it, passes Ashfall within a metre, is unseen and not docked on the way, is heard by the seat with its trip, and is docked again at `lands`, not a millisecond before.
- `GameAppTests/MapMarksTests.cpp`: an own force on a trip is carried along it until it lands, then put at home.
- `GameAppTests/SystemScreenTests.cpp`: a shadow and a scout are drawn on their courses, each one segment more than none, and tagged "shadowing ERRAND · back …" and "scouting Veil · back …".
- `Tools/ScreenPreview/Shoot.py`: `{d,t,p}-system-shadow-out` and `{d,t,p}-system-scout-home`. The Driver tells the first week a force on a trip on top of the run's view, as `base-run-requests` tells it requests, since the week has no guard.

## What it forecloses

- A trip that changes course once it has left. A shadow keeps the course it planned, whatever its contact does after.
- Seeing or meeting a ship on its trip. Making it visible or touchable is a new decision, and would make the trip a `Force::flight`.

## Not done here

- A rejoined shadow is reported at strength 0, and the map still draws a zero-strength own force as a ship docked at home. Filtering such readings out of the map is left to the leader.
- On the phone, at the map's first zoom, the shadow near Cradle gets its name and not its line.
