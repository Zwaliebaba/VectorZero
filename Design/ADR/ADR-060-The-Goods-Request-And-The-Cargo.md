# ADR-060 — The goods request and the cargo

Status: accepted for review, 11 December 2026. The second part of SB.6: the goods request (D114) and the one-off cargo it drafts, on ADR-059's requests and ADR-057's hauls.

## Context

D114 lets a colony's governor ask the seat for goods. The stage-B model (`Tools/OverhaulTuning/StageB.py`, `CheckGoods`) asks when either store falls below its reserve, names the good that is low (materials first), and asks once until both stores are back at their reserves. Answered, the model sends the first freighter docked at home with up to half its hold of each good from what home can spend (`Answer`, the goods branch).

The ship world could not carry that answer. SB.4 moves a freighter only by its region's supply rule (ADR-057): `LoadFreighter` loads the surplus above the rule's keep when it fills the hold, and a seat has no way to send a chosen load once.

## Decision

- **The goods request is drafted at the governor's look,** `Governor::AskForGoods`, before it builds by its plan. The request carries the good that is low, materials when both are.
- **A latch on the request,** `GovernorRequest::cleared`, saved as one more byte of the request (`REQUEST_BYTES`). While a goods request of the region is not cleared, no other is drafted. At the first look at which both stores are at their reserves or above, every such request is marked cleared, whatever its state, and the next shortfall drafts a new one. This is the model's latch, held on the record rather than on the colony, so that it is saved with what it latches. A refused request stays uncleared until the stores recover, which is D244's "asks again only once the condition clears".
- **A cargo is an order, `OrderKind::SendCargo` (22),** to the governor of the freighter's base region, carrying the ship, the body it goes to, and a load of materials and propellant in tenths. When it lands, `Universe::SendCargo` checks and starts it:
  - the ship is a freighter docked at its own base;
  - the body has a settlement of the freighter's empire, in another region (`SendRefusal::NoDestination`, new);
  - the load is more than nothing and no more than one hold, `CONVOY_LOAD_UNITS` (`SendRefusal::BadLoad`, new);
  - the load and the flight's charge come from above the base's reserves, as the seat's own spending does (`SendRefusal::GoodsShort`).
  Started, it is a haul like a supply rule's: SB.4's convoys, one per good, the freighter hauling until they land and then coming home empty (D217). `LoadFreighter`'s tail is now `StartHaul`, which both call, so the two cannot drift.
- **On disk the load borrows two places,** the materials the pool's and the propellant the convoy's, which the kind does not use, so no byte of the order moves. This is ADR-059's pattern.
- **`Universe::DraftedOrderFor` drafts a cargo for a goods request** (in CommonLogic since ADR-061, from the seat's view): the first freighter docked at its own base, in a region of the colony's empire other than the colony's, with up to half its hold of each good from above that base's reserves, the flight's charge kept back from the propellant. Nothing is drafted when no freighter is docked at a base or when the base has nothing to spare. The model's load takes no charge; here the order would be refused without it.
- **The two new refusals are appended to `SendRefusal`,** so no saved value moves; the reports' bounds read the new last value.

## Measured

On the Linux g++ shim on 11 December 2026, by `RequestTests`, in SB.10's game with a colony on Marrow:

- **The colony never falls below its reserve on its default plan.** Its stores start with the settler's cargo and its reserves are those of Depot 0. To test the request, the colony's project is set to Depot 1. When that is built its reserves rise to 70 materials and 35 propellant while it holds about 34 and 16, and the governor asks for materials at that look.
- **Once.** Materials are back above the reserve at about day 12.75 and propellant at about day 15.4. Through that time only one goods request is drafted, and it is cleared at the first look after both recover.
- **The cargo lands.** With Shipyard 3 at home and a freighter docked there, the drafted cargo is half a hold of materials and what propellant home can spare beyond the flight. Sent, home's materials fall by the load at once, the colony's rise by it when the convoy lands, and the freighter flies home.

## Tests

- **`RequestTests`:**
  - A colony below its reserve asks for goods once until it recovers, and the request is then cleared.
  - Sending the drafted cargo carries it to the colony, and the freighter comes home.
  - A cargo is refused where the rules say: no load, more than a hold, to its own body, to a body with no settlement of its empire, short by the flight's charge, no such ship, and not docked once it has left.
  - A cargo order keeps its load through a save.

## What it forecloses

- **A cargo goes from a base to another region's settlement.** A freighter cannot be sent with a load from a colony it is not based at, nor between two settlements of one region.
- **One hold per cargo.** A larger cargo is several orders.

## Not done here

- **The rail's goods card and its load split (SB.6c).** Until then the cargo is sent as the drafted order, unaltered. *Landed with ADR-062.*
- **Permission to found and D160's second body (SB.6b).** *Landed as ADR-063.*
