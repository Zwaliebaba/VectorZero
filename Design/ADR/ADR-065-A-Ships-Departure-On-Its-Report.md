# ADR-065 — A ship's departure on its report, and the seat's ships on the map

Status: accepted, 11 December 2026. The first part of SB.8 (D251): survey ships, settlers and freighters on their convoys are drawn on the system map from their bases' reports.

## Context

SB.8 draws freighters, convoys and the player's ships as SA.8 draws the trader's ship (D140). Guard ships fly as forces (ADR-032) and the map already draws them from `PlaceView::OwnForces()`. The other kinds are not forces. The seat hears of them only in `OutpostReport::fleet` (ADR-034): kind, status, where the flight left from, where it lands and when. Without the time it left, the seat cannot place a ship on its way. A convoy never reaches the seat at all: it is the server's (`GameLogic::Convoy`), and no sensor sees it (section 12).

The owner chose on 11 December 2026 to add the departure to the report, and to show a convoy through its freighter, with no convoy reading of its own (D251).

The report is saved. The seats' views, holding each base's last report, are part of the universe's save, as are messages in flight. Format 14 is unshipped, but it must still lift stage A's format-13 save. `CarriedSaveTests::AStageASaveIsLiftedIntoFormat14` holds the lifted save, saved again, to be stage A's bytes but for the format byte. So a field written on every `ShipReport` would break the lift.

## Decision

**`ShipReport::departs`, carried by a flag in the status byte.** `ShipStatus` takes three values. `SHIP_DEPARTS_FLAG` (0x80) set in the saved status byte says that the departure follows, as a `SimTime` after the errand. Without a departure, the report is written byte for byte as stage A wrote it. A report from stage A has none, so a lifted save keeps its bytes. The server fills it for a ship in flight (`Flight::departure`) and for a freighter on its convoy (`Convoy::departure`).

**The seat plans the flight again.** `GameApp::PlaceFleetShip` plans the flight from the reported `body`, `to` and `departs`, at the kind's thrust, with `PlanFlight`: the same rules and the same map the server planned it on (ADR-004). The ship is carried along that flight, as `PlaceOwnForce` carries a force:
- before it leaves, it waits where it leaves from;
- once the flight should be over, it is at its end.

A docked or founding ship, a guard ship (drawn as its force) and a report without a departure give no mark. Tests hold the plan to the reported landing for a survey ship (`OutpostReportTests`) and for a freighter on its convoy (`SupplyTests`).

**On the map it is a mark of its own kind, `MapMarkKind::Fleet`, by its ship id.**
- It is drawn as an own force is: a square in the ship colour, named for its kind ("SURVEY SHIP"), "your ship", and bound for where it lands while in flight.
- It takes a tap and opens an own ship's card.
- `MapSubject::Kind::Ship` is what the map reports was chosen.

## What it forecloses

- `ShipStatus` keeps below 0x80 for as long as the flag rides on its byte. Another field added to `ShipReport` would need a flag of its own, or a format that no longer lifts stage A's save.
- A freighter whose convoy stands off or turns back is placed on the flight its departure plans: at its destination after that flight's end, and not on its way home. A convoy's turning back is not drawn until a convoy reading exists, which D251 sets aside.
