# ADR-012 — Operations and the plain orders of section 12

Status: accepted, 5 December 2026. Written with stage 4 of the MVP plan (S4.6).

## Context

D40 makes an operation one order, sent once: an aim, a force and a thrust, and one end condition that answers to engagements, never to sightings. The seat is shown what it should expect to hear and when, and a report that does not come by its time is overdue. Section 12 of the MVP plan lists six aims and six plain orders, with their prices and times. MvpPlan 3.3 charges propellant as a force leaves, both legs if it is to come back; 3.10 has the order composer show the four moments of an order and the marks it will expect.

S4.6 builds these on what the engine already keeps:
- state changes only inside events (ADR-005);
- everything it holds is saved (ADR-006, now version 6);
- nothing reaches a place sooner than light could carry it, and the seat drafts from its own view (ADR-009);
- arrivals, fights and sieges are ADR-010's; governors, convoys and the catalogue are ADR-011's.

Section 12 is a list, not a specification. Where it is silent the engine reads it as below, each reading the one closest to the text. The owner confirmed five of them as decided on 5 December 2026, and answered how a founding and a build are paid; both are recorded under "The owner's answers" below and in section 12 of the MVP plan.

## Decision

### An operation is an order to a commander

**`OrderKind::Operation`** (4) carries a `CommonLogic::OperationPlan`: the aim, the target body, one of three thrusts (1 g, 0.3 g, 0.1 g, the columns of section 12's tables), the end condition, the date for Return by a date, the operation's own accepted odds if it has them, and the convoy an escort leaves with. It is sent to the commander aboard the force, and a founding to the governor who pays for it. Every field is a choice from a list.

**It is taken in hand as it lands.** Its "done" moment is the moment it lands; its own moments are its expectations, not its order moments. `GameLogic::Operation::Begin` checks it against the truth where it lands. One that cannot be carried out there lapses, as an answer does whose premise has gone (D41). A force still on its way when its operation lands leaves once it is where its flight ends.

**`GameLogic::Operation`** lives in the Universe beside the governors and works through the Universe's events, as a governor does. It has a phase (waiting, outbound, there, away, returning, ended) and at most one pending event of its own, kind 21, whose value is the step it takes: leaves, turns round, a founding ship arrives, the outpost is founded, a scout passes, a scout is back, leave to be home by the date. It keeps the handle of that event, so a step that has been replaced does nothing when it fires. A force carries one operation: a new one supersedes the old.

**The aims.**
- **Reinforce** flies to a settlement of its own empire. **Move the seat** is the same flight, for the force that carries a seat. **Strike** flies to a body that is not its own settlement; it acts as it arrives, and siege and sack are ADR-010's. *Amended by D419 (ADR-091):* a strike may name guard ships of one base, and is then sent to the governor of the base's region.
- **Scout** passes its target without braking. It passes when half its acceleration times the square of the time flown reaches the distance between the two bodies, and is back when its trip lands, as a shadow is (section 13): four times that time after it left, rounded up to the millisecond. *Amended by D415 (ADR-088):* the trip is a course, planned as it leaves and drawn on the map. While it is away it is docked nowhere and met nowhere. As it passes it reports what is docked at the target that is not its own, behind the shield or not, as identifications.
- **Found** pays 40 materials from the governor's region as it lands, from what its store holds above its reserve, and sends a founding ship from the governor's settlement at the thrust chosen. The ship is not a force: like a convoy it is met only where it arrives. A hostile force docked at the site as it arrives, or as the two days of building end, takes it, and the founding fails. Otherwise the site becomes an outpost of the region, with a share of 2 propellant a day in the region's store.
- **Escort** waits at the convoy's port and leaves when the convoy leaves, on the convoy's profile, so it arrives with it. If the convoy is raided as it leaves, or does not leave, the escort reports that it could not.

**The end conditions.** **Stay** keeps the force where it arrived. **Return by a date** leaves the target as late as still has it home by the date; one that cannot be home by then leaves as it arrives. **Return after an engagement** comes home after the first engagement at its target. A scout always comes back and a founding ship never does, so neither reads its end condition.

**An engagement is a meeting, not a sighting.** `World::Engage` records every force that met an enemy at a place, fought or not: a side that refuses battle has still been met. The Universe drains that list inside the event that made it, so it is never saved, and hands it to every operation. Only one whose force is among them and at its target answers. A sighting changes nothing an operation reads.

**Propellant is charged as it leaves**, from the store of the region whose group holds the body it leaves: its own region's at that body, or else the first of its empire's regions in that group. One that is to come back pays both legs, each at the outbound leg's price (MvpPlan 3.3). An operation whose store holds less than that does not leave; it reports that, and ends.

**When the engine moves its force, the operation ends, and its commander says so.** A force that falls back, withdraws or is sent by its governor is the engine's. Its commander, still alive, reports that it could not go on, at light speed from where it is and naming where it is bound, and that word fills the operation's marks. It reports at the moment it could not reach: leaving, if the force was taken before it left; coming back, if it was to come back; and otherwise acting, for one that could not stay (the owner's answer of 5 December 2026). A force destroyed sends nothing, and the seat reads the silence as an overdue mark, so silence means only that it was destroyed or cut off (D40). *Amended by D420 (ADR-092):* the silence of a strike of several ships ends when its region counts them lost.

### What the seat expects, and overdue

**`Universe::PreviewOperation`** works out, from the seat's own view, the marks the seat should expect: the moment, when it should happen there, and when word of it is due at the seat. Where the force is, and the plan it is on, are what the seat last heard. Each word is sent from where the commander will be: the origin as it leaves, its flight's position as it turns round, the target as it arrives and acts, home as it returns. A founding's word comes from the governor. When the seat is aboard the force, the preview follows the seat along the operation's own flight. The preview also gives the propellant it will cost and, for a founding, the materials. An operation that cannot be previewed cannot be drafted or sent.

**The marks are recorded with the order** in the seat's view (`OrderRecord::expected`). An `OperationReport`, message kind 10, fills the first open mark of its moment as it reaches the seat. A moment that was not expected, such as the return after an engagement, is added in its place. Word that something could not be done fills the marks after it as failed: nothing more is coming, and that is not silence.

**A mark is overdue once its due time has passed** with no word: strictly after, not at it. `OverdueAt` gives the first such mark and the last time anything of the order reached the seat, the desk's "no word since".

### The plain orders

Each goes to a region's governor and is carried out as it lands:
- **Hold a convoy** in port, or let it go, for a convoy that leaves from one of the region's settlements and has not left. A convoy let go after its time leaves at once, unless its settlement stands to.
- **Send the spare freighter**, when it is at home: a convoy load from one of the region's stores, at freighter thrust, to another settlement of the empire, into its region's store of the same resource. Nothing is burned on the way; that is an emergency run's.
- **Build a point of strength** at a yard of the region, Tuve or Vesper Works, for 20 materials paid as it lands from above the store's reserve, finished three days later; one at a time at each yard. The point joins the first force of the empire docked there, or is a force of its own with a commander. Event kind 22, whose value is the build's index among its governor's builds, finishes it.
- **Build a sensor** at a settlement of the region that has none, for 30 materials paid in the same way, finished two days later, with Pale Harbor's reach. It is added as any sensor is, so every place of the empire learns its cover at once, not at the speed of light. That is a shortcut the engine already took for the sensors of the start, and it is now taken in play.
- **Point the array**, the sensor at the governor's settlement, at another region for 24 hours. Within 30 degrees of the line to that region's group it sees twice as far, burning or coasting. The cover the views hold is not changed.

A plain order that cannot be carried out lapses, and the seat hears that as its result. A build is answered when it is finished, with the forces at the site and the region's stores. The others are answered as they land.

**Not built: answering an offer.** No offer exists in the engine yet; the raiders' offers come with their plans (section 14, S4.9). *Done since: ADR-033, `Universe::AnswerOpportunity` and the offer sheet.*

### The owner's answers of 5 December 2026

**Payments keep the reserve.** A founding and a build, of a point of strength or a sensor, are paid only from what the region's store holds above its reserve: `Universe::CanPayAboveReserve`. One the store cannot pay that way lapses as it lands, and the seat hears that it lapsed, as for any payment that cannot be made. Two payments are exempt and may still spend the reserve: buying raiders off (ADR-011) and the trader's Buy. They are emergency payments, which is what a reserve is for. Vesper makes no materials and holds 40 with a reserve of 20, so a founding at the start lapses; it can be paid once materials are shipped in, for example 30 by Home's spare freighter. The owner chose that.

**Five readings are decided.** The owner confirmed these readings of section 12 as decided:
- an operation is taken in hand when it lands, and lapses if it cannot be done there;
- a scout passes without braking, and is back when its trip lands, four times the time it took to pass (ADR-088);
- a founding ship is met only where it arrives, and is taken by a hostile force docked at the site as it arrives or as the building ends;
- an escort waits at its convoy's port and leaves with it;
- a returning operation pays both legs at departure, each at the outbound price.

### Values

Every price, time and factor above is in `Tuning.h` under "Operations" and "Plain orders", with its unit in its name.

### The save

Everything above is in version 6 of the save (ADR-006).

## How it is held

These were run and passed under GCC 13 at -O1 in this repository's cloud container, and again under AddressSanitizer and UndefinedBehaviorSanitizer. The times are each test's wall time at -O1, by a timing runner around the test shim in a copy of the source.

**`CommonLogicTests`:**
- `PlaceViewTests`: an operation's marks are filled as word arrives; a mark is overdue from the millisecond after it was due, with the last word heard; a failure leaves nothing open; an unexpected return is added; the records survive a save.

**`GameLogicTests`, `OperationTests`** (about 45 ms together):
- one test for each aim: Reinforce, Strike, Scout, Found, Escort, Move the seat;
- one for each end condition: Stay (the reinforcement), Return by a date, Return after an engagement (the strike, whose raider refuses battle);
- a raider sighted burning out of the place an operation holds, to return after an engagement, does not end it;
- a force lost as it arrives leaves its arrival overdue, from the millisecond after its due time, with no word since the turn;
- an operation the store cannot pay for fails at its first mark, and nothing is overdue;
- a founding at Vesper on the first day lapses and pays nothing, and is paid and built once Home's spare freighter has brought 30 materials;
- an operation under way survives a save and reaches the same state as a run never saved.

In every test where word comes, each mark is heard at exactly the millisecond the preview gave as due.

**`GameLogicTests`, `PlainOrderTests`** (about 30 ms together): a yard builds one point at a time and Brask is not a yard; a build lapses with one material short of the price above the reserve, and is paid down to the reserve with the price; a sensor is built at Brask and not where there is one; the Home array pointed at the Pale sees a low-burn raider about 1.5 AU out for a day, and a run that never pointed it does not; a convoy held in port leaves when let go; the spare freighter carries a load and cannot be sent while away.

## What it costs

- **Messages are larger.** An order now carries its plan and the plain orders' terms, and the record of an operation its marks. On `ScaleTests`, run three times each against the commit this work starts from, the stage 3 fortnight takes 1.22 to 1.25 s against 1.21 s, with the same 607,164 events and a save 85 bytes larger (21,051 against 20,966). The one-minute neighborhood, which is almost all messages, takes 0.30 to 0.37 s against 0.25 to 0.27 s. Both under GCC 13 at -O1 in this container.
- **Every operation hears every engagement.** That is a loop over the operations at each event that made one: a handful in the MVP.
- **A founding cannot be paid at the start of the run.** Vesper holds 40 materials, the price of an outpost, with a reserve of 20, and the price is paid only from above the reserve. Materials have to be shipped in first. `AFoundingBuildsAnOutpost` gives Vesper 20 more first, the least that pays, and `AFoundingAtVesperWaitsForMaterialsFromHome` ships 30 from Home. A founding or a build no longer empties a store, so neither can stop its region (ADR-011).
- **Operations are never removed.** An ended one stays in the list, as a situation does, so that an event's subject stays its index.

## What it forecloses

- An end condition that answers to a sighting (D40).
- A commander that changes its operation on what it hears; it hears nothing from the seat until another order lands.
- A founding ship or a scout met in flight. Covering a route would reopen this, as it would for convoys (ADR-011).
- Propellant charged on the way rather than as a force leaves (MvpPlan 3.3).
