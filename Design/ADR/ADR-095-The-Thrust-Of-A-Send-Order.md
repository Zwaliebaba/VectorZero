# ADR-095 — The thrust of a send order

Status: accepted for review, 22 December 2026. Built by D425. Amends ADR-006 ("Extended by D425"), and closes what ADR-031 deferred for the Low-thrust and Hard-burn drives.

## Context

A ship was sent at its kind's one thrust: 1 g, or 0.3 g for a settler and a freighter. The strike sheet (ADR-091) offered 1 g, 0.3 g and 0.1 g to every empire from the start, which gave away the Drive branch (D108). The review of 14 December expected a build of this to change the report and the save, because the map plans a reported ship's flight again at its kind's thrust.

## Decision

**The order names a thrust from a list.** `Order::thrustMilliG` is one of `OPERATION_THRUSTS_MILLI_G`, or `OWN_THRUST` (0) for the ship's own. The list is the strike's, so a ship sent alone and a strike choose among the same three.

**One rule says which drive it needs.** `DriveNeededFor(kind, thrust)`: the Low-thrust drive below the kind's own thrust, the Hard-burn drive above it, none at it. The server asks it for a send and for a strike of ships, and refuses with `SendRefusal::DriveNeeded`. The client asks it for the same answer before the order is sent. An operation of a force, as in the drill, is not asked: it names no ship of a base.

**No byte moves in an order.** On disk the thrust takes the place of `pool`, which a send order does not use and always wrote as 0. An order saved before this reads as a flight at the ship's own thrust.

**The report does not carry the thrust.** The report of a ship says when it left and when it lands. `GameApp::PlaceFleetShip` plans the flight at the kind's own thrust, and where that lands at another moment, at each thrust of the list until one lands when the report says. Two thrusts never land in the same millisecond, so the moment names the thrust. A ship in flight already saved its thrust (`Ship::Serialize`).

## What was measured

In the preview's first week on day 12, from Cradle:

| | 1 g | 0.3 g | 0.1 g |
|---|---|---|---|
| A guard ship to Marrow, 0.59 AU | 2 days 5 h, 2 propellant | 4 days, 1.1 | 6 days 23 h, 0.6 |
| Three guard ships to the raiders' base, 0.49 AU, and home | 4 days 1 h, 11.4 | 7 days 7 h, 6.2 | 12 days 16 h, 3.6 |

## Tests

- `CommonLogicTests/DiscoveryTests.cpp`: the order's bytes with a thrust and without, what is refused, and the drive each thrust needs.
- `GameLogicTests/ShipTests.cpp`: each drive's refusal and what it opens, the time and the price against the ship's own, a landing from a save made in flight, and the thrust carried by a seat's order through a save.
- `GameLogicTests/StrikeTests.cpp`: a slow strike refused without the drive.
- `GameAppTests`: the options and refusals at a thrust, the send sheet's row, the Lab's four branches, and a slow ship on the map.
- `Tools/ScreenPreview/Shoot.py`: `t-drives-send`, `p-drives-send` and `t-drives-strike`.

## Not done here

- Running dark, the branch's third item, stays hidden from the Lab: it needs a flight that coasts, kept in the save, and an enemy that acts on seeing a drive.
- Freight sent by a supply rule or a cargo order keeps the freighter's own 0.3 g.
- The Outpost draws a ship's departure at its kind's thrust, whatever it was sent at.
