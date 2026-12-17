# ADR-062 — The request cards

Status: accepted for review, 11 December 2026. The presentation half of SB.6's rail cards (D114, D243): how a request the seat has heard of shows on the rail, and how it is sent, altered or refused there. ADR-061 is the logic it reads.

## Context

ADR-061 tells the seat of each request and drafts its order on the client, from the report and the seat's own outpost reports. Nothing on screen showed either. D243 says what the seat can do with a request: send the drafted order as it is, alter it in the seat's existing editor, or refuse. A founding takes grant or refuse.

The rail already carries the opportunities the seat has heard of (ADR-033), with a sheet that opens where a site's sheet stands. The request cards follow that shape.

## Decision

- **A request heard and not yet answered is a decision on the rail,** `RequestRailItems`, beside the opportunities and with the raids' items: the seat's, not a base's.
  - A request for reinforcements is decided by when its raid could arrive. The others have no deadline.
  - It is answered when the seat's own order records hold an `AnswerRequest` for it. That is the seat's knowledge, not the governor's: it leaves the rail when the answer is sent, not when it lands.
  - A tap opens its sheet, `RailJump::Kind::Request`, where the site sheet stands.
- **The card is the base model's,** `RequestCard`, built by `RequestCardFor` from the seat's reading. It holds who asks and why, the order `CommonLogic::DraftedOrderFor` drafts from the seat's view, how an answer travels, and when a refusal lands. Drafting it on every frame keeps it current with the seat's reports: a guard that leaves its dock stops being offered.
- **Send submits the drafted order, then the answer `Sent`,** as two orders, `BaseOrders::SendForRequest`. The order goes to whoever carries it out: the home region for a guard or a cargo, the colony for its plan. The answer goes to the colony. Both are drafted before either is submitted, so a taken order is not left with its answer refused and the card still open to send it twice.
- **Alter opens the seat's editor for that order (D243).**
  - **Reinforcements:** the send sheet, for the drafted ship to the colony's body. What the send sheet then sends answers the request `Sent`. Closing it answers nothing.
    - The send sheet reads the fleet of the base its view is over, and the request rail is the seat's, so its sheet can open over any base. Alter is offered only over the base whose report holds the drafted guard, in the guard's region (`RequestCard::alterable`, from the pane's report that `AddRequestOrders` is given). Over any other base the card offers Send and Refuse, and Send is the same from every base.
  - **A cargo:** a load split on the request sheet itself, a unit at a time of each good. The split is held to what the base can spare and to one hold: `CommonLogic::CargoLimitsFor` gives the most of each good beyond the base's reserves and the flight's charge, and the two goods share one hold, as the server's `BadLoad` rule does. An empty load cannot be sent.
  - **A project:** no editor until the colony's planet screen (SB.9). It is sent or refused.
- **Refuse submits the answer `Refused` alone,** `BaseOrders::AnswerRequest`. A request with nothing to send, a cargo with no freighter docked at a base with goods to spare, or reinforcements with no guard docked, offers Refuse only and says why.
- **`CargoLimitsFor` is the one rule of what a freighter can carry,** in CommonLogic beside the drafter. The draft now takes the first docked freighter whose base can pay the flight, rather than giving up at the first that cannot.

## Tests

- **`RequestRailTests`** in `GameAppTests`:
  - A request heard is a decision with its jump. Its card offers the drafted plan, and Send submits it and then the answer. Once the seat's records hold the answer, it leaves the rail and cannot be answered again.
  - A drafted guard is altered only over its own base.
  - Through the base screen: Alter on reinforcements opens the send sheet for the drafted ship, and its send answers the request. Alter on a cargo opens the split, and Send carries the split load, not the draft.
  - The cargo is drafted from the first docked freighter whose base can pay the flight.
  - A request with nothing to send offers Refuse only. A goods request takes no grant.
  - The load split is held to what the base spares and to one hold.

## Not run

The sheet and the rail were built on the Linux g++ shim and checked there, and not run. `Tools/ScreenPreview` draws them in its `base-run-requests` scene, which tells the first week's seat of a project request and a goods request on top of the run's view: the rail's items and the sheet on a tablet and a phone. Those pictures are not GPU captures. The universe holds no such request, so an answer sent there is refused, as it should be. The MvpPlan row asks for a run on x64 and on the ARM64 tablet, sending, altering and refusing a request from the rail. That run is the owner's.

## What it forecloses

- **An answer says what the seat sent, not what came of it.** An order that is refused when it lands still answered the request `Sent`. The governor marks it answered, and asks again only once the request's condition clears (D244).
- **Alter on reinforcements answers through the send sheet.** A ship sent there to somewhere other than the colony still answers the request.

## Not done here

- **Permission to found, and its grant (SB.6b).** Until then a found request is never drafted, so no card offers a grant. *Landed as ADR-063.*
- **The project's editor (SB.9).** *Landed as ADR-069.*
