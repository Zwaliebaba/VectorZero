# ADR-090 — Raid sources

Status: accepted for review, 22 December 2026. Built by D418. Amends ADR-006 ("Extended by D418").

## Context

The raiders' base is a lone body the raid plan adds to the truth's Valen (`World::AddLoneBody`). The client draws a system it makes itself from the kind the brief names (ADR-035), so it has never held the base. The owner chose that a traced raid shows where it came from, and that a survey ship then finds what is there. Flights, orders, reports and the map all name a place by its body, so the seat needs the body itself, and under the id the truth gives it.

## Decision

**A message, `RaidSourceReport` (kind 16).** It carries the body, the contact, the moment its light left, the parent group and the orbit: 46 bytes with the moment it was received. `World::Deliver` sends it to the empire's seats when a region first hears of a contact that is in view, burning, not braking, and within `RAID_SOURCE_SEEN_WITHIN_KILOMETERS` (100,000 km) of the base at the moment its light left.
- **The orbit is the truth's.** The first light gives a place and a velocity, which for a circular orbit give the orbit. The report skips that fit and its error.
- **It is sent before the track is passed on,** from the same place at the same moment, so a seat never holds a raid's track without its source.
- **Valen only.** The Ruler's Desk stays as it is (D86).

**`GameApp::KnownSystem` makes the client's map.** It is the brief's system, and from stage B each raid source appended as a group and a body of 250 km. Splint joins Valen at stage B and takes the id before the base's, so only from then does the appended body's id match the truth's. A source whose id would not match is left off. The name is "Raid source" until the seat has a survey of the body, and "Raiders' base" after.

**The survey is the one there was.** The ship is sent by `SendShip` with the Survey errand, to the body. `SurveyReport` gains `guardPoints`, the strength of the hostile forces docked at a body that is not its own empire's. The ship is destroyed, but keeps its berth and takes no order until a seat hears the report: only then is it `Gone` and its base's report sent again. Otherwise any report of the base within the light delay would have told the loss early. The rule holds at every body, so a survey of a place raiders are besieging costs the ship too.

**The save** stays at format 15, extended in place. ADR-006 sets out the bytes. A save from before this is mended as it loads: each seat is given the source of every raid it holds a track of that burned from its start, dated by the raid's departure.

## Measured

On a Linux build of the logic with g++ 13, not the shipped MSVC build:

- The scout of day 3 leaves at 10:00, and the seat holds the source by 10:10.
- A survey ship sent from Cradle on day 10 at 09:00 lands on day 12 at 10:38, for 1.9 propellant, and its report takes 4 minutes to reach Cradle.
- It finds a strength of 3: the guard of 2, and the force of 1 that waits for day 24.
- A save with one source is 46 bytes longer than one without, and 8 more for each place. A run with no colony, charter, rule, haul, request or passage also gains those lists' empty counts.

## Tests

- `GameLogicTests/FirstWeekTests.cpp`: the first light of a raid says where it flies from; a save without the section loads and is given the source; a survey tells the guard, costs the ship, and keeps the berth until its light has come, in the run and in one loaded in between.
- `CommonLogicTests/PlaceViewTests.cpp`: a survey without a guard keeps its 12 bytes, and an unknown flag is refused.
- `GameAppTests/SystemScreenTests.cpp`: the source joins the map at stage B, refuses a guard ship, sends a survey ship, and is renamed by the survey, on phone and tablet.
- `Tools/ScreenPreview/Shoot.py`: `{d,t,p}-raid-source`, `t-raid-source-send`, `t-raid-source-flying` and `{d,t,p}-base-found`.

## What it forecloses

- A second base in one run, until the check for the base's id covers more than the first body added. Lifted by D422 (ADR-093).
- A trace that goes cold, or one that is wrong.

## Not done here

- Striking the base, and what its fall changes: the next parts of D418.
- A save taken while a raid's first track is on its way to a far seat, by a build from before this, is not mended for that raid.
