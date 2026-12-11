# ADR-061 — The seat hears of a request

Status: accepted for review, 11 December 2026. The logic half of SB.6's rail cards: how a governor's request reaches the seat's view, and how the seat drafts the order the request asks for. The cards themselves follow.

## Context

ADR-059 made a request a record of the universe. `EventKind::RequestHeard` turns it open at the moment its light reaches the seat, but nothing reached the seat's view, so the client had no request to show. ADR-059 and ADR-060 also put the drafting in `Universe::DraftedOrderFor` and `Universe::AnswerOrderFor`. Two rules make those useless to the rail:

- **GameApp may not reference GameLogic** (ADR-001).
- **The drafter read the truth:** the universe's ships and its true stores.

The opportunity stream had the same need, and solved it with a report the region tells the seat (ADR-033). The view keeps the report that says the most.

## Decision

- **A request is told to the seat as a message, `CommonLogic::RequestReport`, `MessageKind` 15,** appended after the research report. `Universe::DraftRequest` sends it through `World::Tell` from the colony's position when the governor drafts the request.
  - `World::Send` and `DraftRequest` solve the light the same way: `ArrivalAtReceiver` from the colony's position at the drafting to the seat's place. So the report lands exactly when the request is heard. `IsConsistent` holds every reading's arrival to the request's `heard`.
  - It carries the request's index, which the answer names, and the request as drafted. It also carries the colony's body and the colony's plan when the governor drafted it, which a project request changes. The seat cannot read either for itself: the colony's plan is shown nowhere on the client yet (SB.9).
- **The seat's view keeps each request it has heard of,** `PlaceView::Requests` and `FindRequest`, in the order of the universe's requests, once each.
  - Stage A's saves are read by the same view code, so the readings are not saved with the rest of the view. They go in format 14's trailing section, after the requests, one list per place (`World::SerializeRequestReadings`), as the research readings went at the end of the save (ADR-031).
  - The section is written only when there is a colony, a charter, a rule, a haul or a request, and a reading exists only for a request. So a save without them keeps every byte.
- **One drafter, in CommonLogic,** `CommonLogic::DraftedOrderFor(report, view, system, now)`. It drafts from the report and the seat's own view:
  - **The ships** come from its outpost reports' fleets. At home those reports are live.
  - **The stores and reserves** come from the outpost reports' stores.
  - **The cargo's flight charge** comes from `PlanFlight` and `PropellantChargeTenths`, as the server charges it.

  `CommonLogic::AnswerOrderFor(report, answer)` builds the answer. `CommonLogic::AnswerFits` is the one rule of which answers a kind takes, and the server's `Submit` uses it too. `Universe::DraftedOrderFor` and `Universe::AnswerOrderFor` are removed.
- **A freighter is at its base, on the client, when it is docked at the body of an outpost of its base's region.** The server asks the same through the settlement at the freighter's body.

## Measured

On the Linux g++ shim on 11 December 2026, in SB.10's game with a colony on Marrow:

- **The report lands with the request.** The seat's view has no reading a millisecond before `heard`, and has it at `heard`, as drafted. An answer the seat sends at that moment is taken.
- **The drafts.** In each `RequestTests` scenario that sends a drafted order, the draft from the seat's view is the order the server drafter made: the home guard to Marrow, the colony's plan with Defences, half a hold of materials with the spare propellant. Those tests passed unchanged on it.
- **Existing saves.** `CarriedSaveTests` and `ColonyRaidTests` pass unchanged.

## Tests

- **`RequestTests`:**
  - The seat hears of a request exactly when it is heard, as drafted, and can answer it then.
  - An answer cannot be built before the seat has heard of the request, and the server refuses one built by hand.
  - The reinforcement, project and cargo tests draft and answer from the seat's view.
  - The seat's reading is saved with the request.

## What it forecloses

- **The seat drafts from what it has heard.** An aged outpost report, of a base the seat is far from, drafts from what it said. A draft the server refuses lapses when it lands, as any order does.
- **A request is told once.** Its later states are the seat's own answer, which its order records hold, and the governor's closing. The seat does not hear of the closing.

## Not done here

- **The rail's cards (SB.6c, second part),** with send, alter and refuse. That part needs a run on x64 and on the ARM64 tablet. Alter opens the send sheet for reinforcements and a new load split for a cargo. A project has no plan editor on the client until SB.9's planet screen.
