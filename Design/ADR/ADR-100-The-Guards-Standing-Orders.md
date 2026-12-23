# ADR-100 — The guards' standing orders

Status: accepted for review, 22 December 2026. Built by D433. Amends ADR-006 ("Extended by D433"), ADR-012 (the Escort aim asks its research), ADR-031 (two more items are listed), ADR-057 (a haul may have escorts), and ADR-061 and ADR-062 (a request may be answered from home).

## Context

The Lab hid Convoy escort and the Relief standing order, because no rule used them (D266). The Escort aim was open to everyone, against D149. A colony's request for reinforcements waited for the player, however many guards stood idle at home.

## Decision

**One order for both.** `CommonLogic::GuardOrders` holds how many guards relief keeps at home, or that relief is off, and how many fly with a freighter. `OrderKind::SetGuardOrders` sends it to a region that is not a colony's, as `SetSupplyRule` does, and a region that may not take it yet lets it lapse. The seat knows what is in force from its own orders (`PlaceView::GuardOrdersOf`), as it knows its supply rule.

**Relief is a decision made at home.** `EventKind::ReliefHears` fires when the colony's light reaches the region that gave the order, and never before the seat has heard the request. `Universe::Relieve` then sends one guard for each raider counted, at 1 g, if all of these hold:

- the request is unanswered;
- the guards docked there cover the raid and the number to be kept;
- the stores pay for all of them above their reserves;
- they land before the raid's earliest arrival and the settlement's siege clock are over.

The request closes as `RequestAnswer::Relieved`, which no order may carry, and home tells the seat of it a second time with the number sent. An order given while a request is open hears that request too.

**An escort is a guard bound to a freighter.** `Universe::StartHaul` sends the escorts first, on the freighter's own profile. They land at the same millisecond and are settled before the cargo is, so they meet the raiders that would take it. When the last of the cargo has landed the escorts are free. They fly with a cargo the freighter loads there, or home at 1 g.

**The Escort aim** is refused to an empire that keeps a research record without Convoy escort (D149, D340). This closes A-17.

**On the screens.** The row and its sheet stand under the supply rule. On a phone's narrow column both rows take shorter words, "Supply: none" and "Guards: none", where the supply rule's ran over its button before.

## What was measured

- In the first week's game with a colony at Marrow and two guards at Cradle, the request of day 24 is answered at 10:11, the minute the seat hears it. The raid could arrive on day 26 at 04:44.
- A save with no guard orders keeps its bytes. One with them grows by 10 bytes for a region's orders, 8 for an escort and 8 for each of the two counts, and by the chronicles' where it kept none.

## Tests

- `GameLogicTests/RequestTests.cpp`: home relieves a colony, which then holds, across a save; no guard goes that is to stay, before the research, or for a refused request; an order given late hears the open request.
- `GameLogicTests/SupplyTests.cpp`: a guard leaves and lands with its freighter and flies home, across a save; a raider that waits takes the cargo of a freighter alone and not of one escorted; the research and the most guards.
- `CommonLogicTests/PlaceViewTests.cpp`: the order and the report on disk.
- `GameAppTests/BaseViewTests.cpp`: the row, the sheet, the order sent and refused, and the news with its card.
- `GameAppTests/ResearchViewTests.cpp`: the Lab lists the twelve items whose rule exists.
- `Tools/ScreenPreview/Shoot.py`: `t-guards`, `t-guards-sheet`, `p-guards`, `p-guards-sheet`, `t-guards-relief` and `t-guards-relief-card`.

## Not done here

- Raiders that come for a convoy. Raids end with the first four weeks while `RAIDS_RECUR` is off, so relief has the raid of day 24 to answer, and escorts meet only raiders already at the far end. *Since D435 raids go on, at the home alone, so both still wait for raiders that come for a colony or a convoy.*
- Running dark, which stays hidden.
