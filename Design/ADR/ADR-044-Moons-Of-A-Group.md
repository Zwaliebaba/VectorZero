# ADR-044 — Moons of a group

Status: accepted for review, 8 December 2026. D193 (`Game/Playtest-8-December.md` 2.17): Hollin is a super-Jupiter, and Marrow and the raiders' base are its distant moons.

## Context

ADR-004 made every orbit a circle round the star. Until D193 Valen followed it:
- D185 gave Marrow an orbit of its own, 9.2 AU round Valen;
- the raiders' base had a circle of 8.6145 AU round Valen, 0.5 AU from Hollin at 90°.

The owner's principle for D193 is that everything shown must follow the right physics. Under that principle both placements fail. Nothing in the game holds Marrow or the base near Hollin: they are kept there only by starting on nearly the same circle. Hollin would pass the base in about 92 years. A Saturn-mass Hollin has a Hill radius of 0.39 AU at 8.6 AU, so a body at 0.5 or 0.6 AU from it is not bound to it, and also does not stay on an independent circle beside it.

## Decision

### Hollin's mass (D193)

Hollin is a super-Jupiter of **8 Jupiter masses**. Its gravitational parameter is 8 × 1.26686534 × 10¹⁷ m³/s² (`HOLLIN_GRAVITATIONAL_PARAMETER_CUBIC_METERS_PER_SECOND_SQUARED`, `Valen.h`).

- **The criterion.** Hamilton and Burns (1991, *Icarus* 92, 118–131) find that distant moons stay bound out to about 0.5 Hill radii on prograde orbits and about 0.7 Hill radii on retrograde ones. That holds for a planet on a circular orbit, which Hollin is.
- **The Hill radius** is r_H = a (m / 3M)^(1/3). Measured with Valen at one solar mass and a Jupiter at 9.5479 × 10⁻⁴ of it:

| Hollin | r_H | Marrow, 0.6 AU | The base, 0.5 AU |
|---|---|---|---|
| 5 M_J | 1.004 AU | 0.598 r_H | 0.498 r_H |
| 6 M_J | 1.067 AU | 0.562 r_H | 0.469 r_H |
| **8 M_J** | **1.174 AU** | **0.511 r_H** | **0.426 r_H** |
| 10 M_J | 1.265 AU | 0.474 r_H | 0.395 r_H |
| 13 M_J, deuterium burning | 1.381 AU | 0.435 r_H | 0.362 r_H |

At 8 M_J both moons are retrograde:
- Marrow sits at 73% of the retrograde limit;
- the base sits at 61% of it, and is inside even the prograde limit.

The mass stays well under the deuterium-burning limit of about 13 M_J, so Hollin is a planet, not a brown dwarf. At 5 M_J Marrow would sit at 85% of the limit, which leaves less margin.

### How a moon is modelled

**Nested orbits.** A `BoundGroup` has an optional `parent`, a group added before it. Its orbit is then a circle round the parent's centre, not round the star. `GroupCenterAt` is the parent's centre plus the orbit's position, and the chain ends because a parent always comes first. Everything that reads a group's centre, which means flights, light, sensors, the map and the camera, follows the moon with no change.

- **Retrograde orbits.** `Orbit::Circular` takes `_retrograde`, and a retrograde orbit has a negative period. `PositionAt` is unchanged. `SpeedMetersPerSecond` takes the period's magnitude.
- **Two new questions of a group** for code that assumed every orbit is a circle round the star:
  - `FarthestFromStarMeters` is the orbit's radius plus the parent's farthest;
  - `FastestSpeedMetersPerSecond` is the orbit's speed plus the parent's fastest.
  The flight planner's uniqueness check, the Desk's whole-system framing, the system map's inner-system framing and the redraw interval use them.
- **The map** draws every orbit round what it orbits: the star, or the parent's centre where that is now. Marrow's ring circles Hollin. The client's system is `MakeSystem`'s, so it never holds the raiders' base, and the base's ring is never drawn.
- **Valen.**
  - Marrow is a moon of Hollin: 0.6 AU, retrograde, phase 0, straight out from Valen at the start.
  - The first week's base is a lone group with Hollin as parent: 0.5 AU, retrograde, phase 90°, ahead of Hollin along its orbit (`FIRST_WEEK_RAIDER_BASE_BEARING_DEGREES`). `ApplyRaidPlan` and `AddLoneBody` take the parent.
  - Arden's raid plans keep their bases round the star.

**Set aside:** a group whose centre is its host's plus a rotating offset. It would draw and fly the same, but it is a second kind of group beside the first, where a parent is one field on the existing kind.

### What it measures

Measured with `MakeFirstWeek`'s system, `GroupCenterAt` and `PlanFlight`:

| | Day 0 | Day 7 | Day 21 |
|---|---|---|---|
| Hollin–Marrow | 0.600000 AU | 0.600000 AU | 0.600000 AU |
| Cradle–Marrow | 0.601337 AU | 0.601337 AU | 0.601334 AU |
| Cradle–base | 0.500002 AU | 0.500042 AU | 0.500121 AU |
| Base–Marrow | 0.781025 AU | 0.778285 AU | 0.772776 AU |
| Marrow round Hollin | 0.00° | −1.30° | −3.89° |
| The base round Hollin | 90.00° | 88.29° | 84.88° |
| Survey ship, Cradle→Marrow, 1 g | 2 d 5 h 08 | 2 d 5 h 07 | 2 d 5 h 05 |
| Settler, Cradle→Marrow, 0.3 g | 4 d 1 h 01 | 4 d 0 h 58 | 4 d 0 h 52 |
| Cradle→Marrow, 0.1 g | 7 d 0 h 06 | 6 d 23 h 56 | 6 d 23 h 37 |
| Raid, base→Cradle, 1 g | 1 d 23 h 56 | 1 d 23 h 56 | 1 d 23 h 56 |
| Trader, Veil→Cradle, 1 g | 3 h 32 | 3 h 32 | 3 h 32 |

- Marrow's period round Hollin is 5.32 years at 3.36 km/s; the base's is 4.05 years at 3.68 km/s.
- The raids leave at 10:00 on days 3 and 9 and land at 09:56 on days 5 and 11.
- Over three weeks the base–Marrow distance falls by 1.1%. Every other distance moves by less than 0.03%, and every flight by less than half an hour.

### The save

The save holds the system's kind and rebuilds Valen with `MakeValen`, so Marrow's orbit is never saved. A lone group's orbit is saved, and now its parent too. That is universe format 13 (ADR-006), whose only change is the parent's two bytes after a lone group's orbit.

- **The loader still reads format 12.** Its lone groups orbit the star, and their periods must be positive, as format 12 knew no retrograde orbit.
- **A save is always written as format 13.**
- **What an old save does.** A first week saved by an earlier build loads with Marrow as Hollin's moon, because Valen is rebuilt. The raiders' base stays where it was saved: round Valen, 0.5 AU straight out from Hollin, as the builds on main placed it. Its raids fly as they were planned. This matters only once B begins, and B's lift of A's saves (SB.2) can re-place the base.

## Amended by D195: moons inside a group

Status: accepted for review, 8 December 2026. D195 (`Game/Playtest-8-December.md` 2.17): Cradle and Veil are real moons of Hollin.

**A body may be on an orbit round its group's centre.** `Body` gains an optional `Orbit`, which `StarSystem::AddOrbitingBody` sets. `BodyOffsetAt` is that orbit's position, or the fixed offset as before, and `BodyPositionAt` adds the group's centre. Cradle and Veil stay in Hollin's group, so that everything that reads "the home group" reads it unchanged: the live map, the settler's home-group rule, the labels and the framing menu.

The alternative was a group of its own for each moon, a moon of Hollin's group as Marrow is. It was set aside: it would split the home group in two, and every rule that reads it.

**`SeparationMeters` is empty for a moving body,** as for bodies of different groups: their distance is a function of time.

**Flights inside a group to or from such a body are planned against its motion.**
- The ship keeps the velocity of the body it leaves (`Flight::frameVelocityMetersPerSecond`). It burns from rest to rest relative to that body, along `BurnLineMeters`, to where the other body will be on arrival.
- The arrival is the first moment at which the burn's time does not exceed it. It is found by stepping forward 10 minutes at a time and narrowed to the millisecond by bisection, because lateness need not rise steadily against a moon that moves faster than a slow ship's peak.
- `FlightPositionAt`, the world's velocity of a force in flight, and the burn's direction follow the frame.
- Between fixed bodies a flight inside a group is planned as before.

**Flights between groups** start and end at a moving body itself rather than at its group's centre, since it may be millions of km from it. The check that the planner's answer is unique adds the moon's own speed. Fixed bodies keep the group's centre, as before.

**A course leads into a settlement's group** (`CourseLeadsInto`, the inbound test of section 13) when it passes within the tolerance of where that settlement will be, if it is a moving body, rather than of the group's centre. Without it a raid aimed at Cradle, 2 million km from Hollin's centre, was never judged inbound.

**The map** draws a moving body's ring round its group's centre. `FrameGroupFor` frames a group of moving bodies on their rings, with a quarter to spare, so the home-group view shows Cradle and Veil where they are on them.

**The save does not change.** Valen's bodies are rebuilt from the system's kind, which the save holds.
- A run saved before D195 holds kind 1, which now names `SystemKind::ValenFixedMoons`, and loads with `MakeValenWithFixedMoons`: Cradle and Veil fixed as they were.
- A new run is `SystemKind::Valen`, value 2, with the moons. Both are `IsValen`.
- An old run's flights are re-planned on load against the layout they were planned in, so its pending events still match. A run is never moved from one layout to the other.
- Measured on a save written by main's build at a251b0c, on day 4 with the scout in flight and a trader just sent: it restores as kind 1 with Cradle fixed, and the client's brief says kind 1. Run on to day 6, the trader docks and trades, and the scout's siege opens at 09:56 on day 5, as it did before. It saves, and restores again.

**What it measures** is `Game/Playtest-8-December.md` 2.17's table for D195. Hollin's pull is 0.025 g at Cradle and 0.018 g at Veil. The fluid Roche limit for an icy moon is about 303,000 km, taking Hollin's radius as 1.1 Jupiter radii. Both moons are inside 0.014 of Hollin's Hill radius.

## What it forecloses

- A moon whose parent comes after it, and a moon of the star's own groups being the star.
- Moons on anything but circles. The solar tide distorts a distant moon's real path, by about 28,000 km over three weeks at Marrow's radius, which is 0.0002 AU; over years the real orbit loops and precesses. ADR-004's circle stands as the idealisation.

## Not done here

- Cradle and Veil stayed a rigid group of fixed offsets about Hollin's centre (ADR-004). Real moons of an 8 M_J giant at 200,000 km would circle it in about 4.9 hours at about 71 km/s. D195, above, makes them real moons. *Done: D195, above.*
