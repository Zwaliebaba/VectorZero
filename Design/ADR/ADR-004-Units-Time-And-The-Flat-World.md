# ADR-004 — Units, time, the flat world, and rigid groups

Status: accepted, 4 December 2026. Written with stage 1 of the MVP plan (S1.1, S1.2, S1.3).

## Context

The MVP plan (3.2, 3.3) fixes the shape of time and space for the simulation: sim time as integer milliseconds, positions as `double` metres in one plane (D28), bound groups that are rigid (D37) and whose centres move on circles round Arden, brachistochrone flights, and the layout of section 12. It does not fix the units of thrust, the value of g, Arden's mass, the frame a group's bodies are held in, or where in the sky the Pale is. Those had to be chosen to write the code, and the section 12 tables had to come out of whatever was chosen.

## Decision

**Time.** `CommonLogic::SimTime` is a strong type over a signed 64-bit count of milliseconds since the run began, and `SimDuration` is a span of the same. Neither holds wall time. Arithmetic between them is integer. A time the simulation works out in seconds, such as a flight or a light delay, enters through `SimDuration::SecondsRoundedUp`, so that nothing late is ever reported early. The moment light left a ship enters through `SimTimeRoundedDown`, so that nothing old is reported as new. Both treat anything within a nanosecond of a whole millisecond as on it. `FormatClock` shows a sim time as a weekday and clock time, given how long after Monday midnight the run began. `FormatDuration` shows a span the way the design writes them ("14 h 29 min", "1.28 s"). Both round down.

**Space.** `Vec2` is a pair of `double` metres in the plane of the system, in Arden's frame. The frame is centred on Arden and does not rotate. Physical constants live in `Units.h`. They are facts, not tuning:

- c is 299,792,458 m/s.
- An AU is 149,597,870,700 m.
- One g is **9.81 m/s²**, the design's glossary value and the one every figure in section 12 is worked with, not the standard 9.80665.

**Thrust** is a whole number of thousandths of a g (`thrustMilliG`), so that "more than 0.3 g" is an integer comparison.

**Orbits.** `Orbit` is a circle round Arden: a radius, a period, and a phase at sim time 0. A position on it is a formula of time; nothing is stepped. `Orbit::Circular` takes the period from Kepler's third law. Arden's gravitational parameter is that of one solar mass, 1.32712440018 × 10²⁰ m³/s². The design gives Arden no mass; this one, with the orbits below, gives the section 12 tables.

**Groups and bodies.** *Amended by D195 (ADR-044): a body may instead be on an orbit round its group's centre, and Valen's Cradle and Veil are.* A `BoundGroup` has a name and an orbit for its centre. A `Body` is a place a force can be at, with a fixed offset from its group's centre. The offset is held in Arden's frame and does not turn as the group goes round; the moons of the picture still circle Oro, but that is drawing, and nothing reads it. The separation of two bodies of one group is the distance between their offsets, the same on every date. `StarSystem` holds the groups and bodies. It holds geography and nothing about ownership, so it is in `CommonLogic` and both halves read it.

**Arden** (`MakeArden`, section 12):

| Group | Centre | Bodies, about the centre |
|---|---|---|
| Home | 5.2 AU, phase 0 | Halla, Brask, Tuve: a triangle with sides 400,000, 650,000 and 900,000 km, its centroid on the centre |
| Vesper | 2.8 AU, phase 0 | Vesper Works with Vesper Cut and Ashfall on two perpendicular arms of 300,000 km, centroid on the centre |
| The Pale | about 36.27 AU, phase about −83.7° | Pale Harbor and Farpoint, 300,000 km apart, either side of the centre |

Home and Vesper start in line, 2.4 AU and 19.96 light-minutes apart. The Pale is placed on their perpendicular bisector, five light-hours from each, and **behind** them in their direction of travel. That last choice is not cosmetic. With the Pale ahead of them, its own motion lengthens the journeys out to it, and Home to the Pale at 0.3 g takes 31.35 days, which rounds to the 31.4 that section 12 does not list. Behind them it takes 31.339, and every figure in both of section 12's tables holds at the start of the run.

**Flight** (`Flight`, `PlanFlight`):

- **Inside a group.** A flight covers the listed separation in the group's frame. A burn to the midpoint takes `2·√(d/a)`, on any date.
- **Between groups.** A flight runs straight in Arden's frame, from the centre of the group it leaves, as it is at departure, to the centre of the destination group as it is on arrival. The arrival is the first whole millisecond `T` with `T − t0 ≥ duration(|P(T) − start|)`, found by doubling a bracket and then bisecting on integer milliseconds. That function rises as long as the flight's peak speed is greater than the speed of the destination round Arden, so the root is unique. A flight that fails that condition is refused rather than solved.
- **Burn, coast, brake.** A `FlightProfile` may limit the burn at each end. Below the midpoint burn, the force coasts dark between the two.
- **The approaches.** Between groups, a force is in the approaches for the first and last 24 hours of a flight (`APPROACH_DURATION_HOURS`). Inside a group, it is in them for the whole flight.
- **Propellant** is charged on the whole force. Between groups it is strength × Δv / 910 km/s, rounded to a tenth of a unit and never less than a tenth. Inside a group it is the listed cost per point: 0.2 above 0.3 g, 0.1 at or below it. The values are in `Tuning.h`.

**Light** (`LightDelay.h`). Every delay goes through `ScaledLightSeconds`, which applies the run's delay scale in hundredths (3.2). Arrival at a moving receiver and the retarded position of a moving source are both solved by fixed-point iteration on the delay in seconds. The iteration stops when a step changes the delay by less than 10 µs, a hundredth of the millisecond the answer is rounded to, and gives up after 32 steps. It runs in continuous time, not milliseconds: iterating on whole milliseconds can cycle between two neighbouring values when the receiver is closing on the emitter.

## How the figures were checked

Every figure here was measured by the stage 1 tests, not estimated: `CommonLogicTests` `ArdenTests`, `FlightTests` and `LightDelayTests`. The layout was first prototyped in Python against the same tables. The C++ tests were then run under GCC 13 on Linux, including under the address and undefined-behaviour sanitizers, before CI ran them under MSVC on x64.

- **Journey times.** Both of section 12's tables hold at the start of the run, to a tenth of a day and to a tenth of a unit. The closest to a rounding edge is Home to the Pale at 0.3 g, 31.339 days, eleven thousandths of a day short of 31.35.
- **Drift.** Over the first week the journeys between groups drift by less than a tenth of a day. By day 14 the largest drift is 0.11 days, Vesper to the Pale at 0.1 g.
- **Delays.** Every delay section 12 lists holds on day 0 and on day 14, to the precision the table gives.
- **Light-delay iterations.** A receiver at 1 g settles in at most five steps from rest or after a day of burning. The fastest receiver in the game, half way through the longest 1 g flight (8.6 days of burn, 36 AU out), needs seven.

## What it costs

- **The section 12 tables are a statement about the start of the run**, not about every day. A journey planned on day 7 or day 14 can round to a neighbouring tenth. A test that holds a later date to the table would be wrong.
- **Bodies keep their offsets in Arden's frame**, so the geometry inside a group does not turn, while the picture of the moons does. Nothing reads the turning; if something ever must, it is a new decision.
- **The precondition on between-group flights** refuses a coast too slow to outrun the destination. In Arden that means a peak speed under about 18 km/s, which no ordered flight approaches. The raiders' slow coasts are within a group's neighbourhood and come with the raid plans (section 14).

## What it forecloses

- Floating-point time, and any clock that is not a count of milliseconds.
- Bound groups that deform, and a body whose separation from another of its group changes with the date (D37).
- Elliptical orbits and n-body motion. A circle, a period and a phase are all an orbit is. *Amended by D193 (8 December 2026, ADR-044): a circle need not be round the star. A group may be a moon of another group, on a circle round its centre, and the circle may run retrograde, with a negative period. Every orbit is still a circle.*
