# ADR-034 — The outpost report and the build orders

Status: accepted for review, 7 December 2026. The seat's path to SA.1's outposts (ADR-029), for SA.5's base view (ADR-030). ADR-031 to ADR-033 are SA.2's, SA.3's and SA.4's.

## Context

SA.1 built the outpost, its build queue and its stores in `GameLogic`, with orders given at the outpost itself. The client never reaches `GameLogic` (ADR-001, S3.6), and every deed is a message (D15). The base view needs three things from the server:

- what an outpost is;
- why a module may not go on a site, before the player taps;
- a way to build and to cancel.

## Decision

**The rules of an outpost's builds are CommonLogic's.** `CommonLogic/OutpostState.h` holds `OutpostState` and `RefusalFor`. `OutpostState` is what the rules read: the levels, the levels the queue will bring them to, the site of each module, the length of the queue and what the body allows. `RefusalFor` gives BuildRefusal's reasons, in their order, up to StaffShort.

- `GameLogic::Outpost` builds its state, which the `Universe` completes and asks `RefusalFor` of. Its counting readers (sites, staff, slots, crews) ask the state too, so there is one copy of the rules.
- What it decides did not change. SA.1's tests stand as they were, and a test asks both halves the same question for every kind of module on every site, from before the first to past the last.
- Whether the stores hold a build's cost (GoodsShort) stays with the pools, asked after the rules.
- The gates of research (SA.2, ADR-031), `NotResearched` and `NotAtHome`, are the shared rules' too. `OutpostState` also carries whether the outpost stands at home and what its empire has researched. Those are not the outpost's own, so `Universe::StateOf` adds them to `Outpost::State` before it asks `RefusalFor` or sends the report, and `Outpost` no longer asks the rules itself.

**An outpost reports itself to its empire's seats.** `CommonLogic::OutpostReport` is a message, kind 11, appended after OperationReport. It carries:

- the outpost and its body and region, and when it was true;
- its `OutpostState`;
- its queue, with each build's done time when under way, when it finishes if nothing more is added, and what canceling it now would give back (D126);
- its region's stores: amount, limit, reserve, rate per day and whether full (D127).

The server works out the finishes and refunds, so the client computes no schedule.

- **When it is sent.** The `Universe` broadcasts one from the region whenever the outpost or one of its region's stores changes: when the outpost is added, a build is queued, begun, finished or canceled, or a store of its region changes rate, amount or limit (`Predict`).
- **How the seat keeps it.** A seat's `PlaceView` keeps the latest report of each outpost, by `asOf`.
- **No event for a store filling.** No event is scheduled for the moment a store reaches its limit: the report carries each store's amount, rate and limit at its time, and the client projects them with `CommonLogic::Pool`, which holds the rule. At home the report crosses no light delay, so the seat holds it live (D81).

**Building and canceling are orders.** `OrderKind::Build` (10) and `OrderKind::CancelBuild` (11) go to the governor of the outpost's region, like any plain order. They carry the outpost, the module and, for a new module, the site the player tapped (D85; NO_SITE otherwise).

- When an order lands, the governor carries it out through `Universe::OrderBuild` or `Universe::CancelBuild`. An outpost of another region is refused as NoSuchOutpost.
- `OrderResult` carries the refusal of a build that the outpost refused when the order landed. The seat drew the outpost as last reported, so it is told why. A cancel with nothing to cancel lapses.

**The save format is extended in place.** Format 12 carries the new message, order fields, result and view readings; no format-12 save has left the repository. ADR-006 has the section.

**The base view reads the report.** Wiring the base view's model to the report is SA.5's, on the branch of ADR-030. The fixture stays behind `--base` until SA.4 places an outpost in a run.

## Consequences

- The client says why a site cannot take a module from what it was told. The server refuses the same thing for the same reason when the order lands, or for a newer reason that the order's result names.
- Reports are sent often: twice for an order that pays, once on the payment and once on the queue. Each replaces the last by `asOf`, and none carries more than one outpost.
- A change to a store that comes from outside the outpost, such as a trader's delivery, is reported through `Predict` like any other.
- Message kind 11 is also SA.3's SurveyReport on its branch. Whichever of the two merges second takes 12 (MessageKind is positional). No save is affected, as no format-12 save has left the repository.
- **What it forecloses:** a second copy of the build rules in the client; and orders given at an outpost from the seat without the light delay.

## Extended: the ship orders

Written with ship orders' first slice (SA.3, ADR-032), on 7 December 2026. SA.3 built the Shipyard and the ships in `GameLogic`, ordered and sent at the outpost itself. The seat reaches them the way it reaches the builds.

**The Shipyard's rules are CommonLogic's.** `OutpostState` carries the Shipyard queue's length and the berths in use, and `Berths()` gives what Command and the Dock allow (D97). `ShipRefusalFor` gives ShipRefusal's reasons in their order, from NotBuiltHere to NoFreeBerth. `Universe::ShipRefusalAt` asks it of the outpost's state and then asks the stores (GoodsShort), so both halves answer from one rule. A test asks both halves, for every kind of ship, at a Shipyard and without one, with the queue full, and before and after Guard ship is researched.

**The report carries the Shipyard and the ships.**
- `ships`: the Shipyard's queue, the ship under way first, each with when it is done if nothing more is ordered and what canceling it gives back (D126). The server works these out.
- `fleet`: the ships whose berths the outpost holds, each with the universe's index for it, its kind, and whether it is docked, flying (from where, to where, landing when) or founding (until when).
- The `Universe` re-sends the report when a ship is ordered, canceled, built, sent, lands, or begins or ends a founding. A trader's ship is no base's, and changes its stores only.

**Ordering, canceling and sending are orders.** `OrderKind::BuildShip` (12), `CancelShip` (13) and `SendShip` (14) go to the governor of the outpost's region.
- BuildShip carries the outpost and the kind of ship; CancelShip, the outpost and the ship's place in the queue; SendShip, the ship, the destination (the order's `site`, as SendFreighter's) and the errand.
- The governor carries them out through `OrderShip`, `CancelShip` and `SendShip`. A ship or an outpost of another region is refused as NoSuchShip or NoSuchOutpost.
- `OrderResult`, and the seat's order record, carry a BuildShip's ShipRefusal and a SendShip's SendRefusal. A cancel with nothing at that place lapses.

**The save format is extended in place again** (ADR-006, "the ship orders"). Format 13 is stage B's (D142). A format-12 save from before is refused and set aside, never written over.

**The base view orders ships.** A built Shipyard's site sheet has two tabs, its ships and its next level. The ships tab lists the queue, each with Cancel, and the survey ship, the settler and the guard ship, each with its cost, time and when it would be done, and Order, or why not in SA.2's words. A ship order refused when it landed is news. Sending ships is the next section's.

**The base view sends ships** (ship orders' second slice, D166). The base view shows the ships in a strip above the build queue: three rows in landscape, and one row in portrait with the rest counted in the heading. Each row says where the ship is docked, where it is flying and when it lands, or where it is founding. Tapping a docked ship opens the send sheet.

**The send sheet's entry point is a plain request.** The sheet opens on a `SendRequest`, which names a ship, a destination body, or both.
- `BaseScreen::OpenSend` opens it where the site sheet stands.
- On the system screen, a body sheet's "Send a ship here" (ADR-037) opens it over the body sheet, on that body. It offers every base's docked ships, and sends each through the orders of the base that holds it. Its Close returns to the body sheet.
- A caller outside the base view can use `SendSheet` alone, with `BaseOrders::SendOptions` and `BaseOrders::SendShip`.
- The sheet lists every send that fits the request. For each it shows the destination, the errand (Survey for a survey ship, Found for a settler, Go for any ship), when it lands and the propellant it burns, with Send; or why it may not be sent.

**The client plans each send from the shared rules, and adds none of its own.** `BaseFeed` plans the flight on the client's map of the system with `PlanFlight` and the kind's thrust, and charges `PropellantChargeTenths` for the kind's strength, as `Universe::SendShip` does. It refuses what the seat can tell from its report, in the server's order: AlreadyThere, a founding outside the home group, a founding on the base's own body, no flight, and too little propellant above the reserve.

**Some refusals are the server's alone.** These are a body already surveyed or settled elsewhere, and a ship lost since the report. The sheet never offers an errand the ship's kind does not do, so it never shows WrongKind. They come back as the order's SendRefusal, which the seat's record carries, as with every order. Adding them to the client would need new shared state in the report, and this slice adds none.

## Amended, 29 December 2026: what is sent, and what was refused, at its site (D464)

Before this, a sent build showed only as the footer's "Order queued" for 2.4 seconds and as a card in the rail. The site still read "Build site 05" and still offered the same build, and a second one could be sent. At home that lasts under a minute; with the seat a light-delay away it lasts as long as the order and its report travel.

**The feed reads it from the seat's own orders.** `BaseFeed::ReadSentOrders` goes over `PlaceView::Orders()` for the outpost's region. An order is on its way while the outpost's last report was made before the order's drafted landing, and the order neither lapsed nor was refused. The report, not the clock and not the acknowledgement, ends it, since the report is what the queue is drawn from. `BaseSnapshot` carries `sentBuilds`, `sentShips`, `sentResearch` and `refusedBuilds`; nothing is saved and nothing on the wire changes.

**The offers hold back one thing.** `SiteOffer::sent` makes an offer not allowed while a build of its kind is on its way, for a works only on the same site (D392). The offers do not count what a sent build will cost or the slot it will take: the outpost may have spent or freed either by the time it lands, and the server decides. So three builds sent in a minute into two slots are still taken as orders, and the third comes back refused, which its site now shows.

**Tests.** New in `BaseViewTests`: `ASentBuildHoldsItsSiteUntilAReportShowsWhatItDid` and `ARefusedBuildStandsOnItsSiteUntilAnotherOrderOrADayHasPassed`.
