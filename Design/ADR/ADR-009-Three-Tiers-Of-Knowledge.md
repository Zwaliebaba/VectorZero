# ADR-009 — Three tiers of knowledge, their check, and the cost of sensing

Status: accepted, 4 December 2026. Written with stage 3 of the MVP plan (S3.1 to S3.4); orders (S3.5) and the moving seat (S3.7) added with the second slice. S3.8 adds the measured cost of sensing to this record.

## Context

The MVP plan (3.4, 3.5) has one hard boundary: the client never sees the true state (D5, D39). Each place knows only what has reached it at the speed of light, and the player reads only what has reached the seat. Stage 3 builds the sensors, the messages between places, a view for each place, and the rule that turns what a view holds into a track on the map. This ADR records how they are shaped, how the boundary is checked, and where stage 3 had to choose something the plan does not settle.

## Decision

**Three tiers.**

1. **The truth** is `GameLogic::World`: forces, sensors, places and the messages on their way. It is held by `Universe` and is internal to `GameLogic`. The plan's `Simulation::` namespace is `GameLogic` here, per ADR-001.
2. **A region's view.** It is a `CommonLogic::PlaceView` at the region's governor, and is the view its commander and doctrine read (stage 4).
3. **A seat's view.** It is another `PlaceView`, at a body or aboard a force. `Universe::View(SeatId)` returns it, and it is the one thing of the universe the client half reads. Seats are data: a second seat is one more call to `AddSeat`.

**A view changes only when a message reaches its place.**

- A sensor sends each change to its region's view.
- The region passes each change, when it arrives, to every seat of its empire. The relay is emitted from the region's place at that moment.
- A message is in flight from where it was emitted to a receiver that may be moving. It lands as a `MessageDelivery` event at the time `ArrivalAtReceiver` gives.
- The types a view holds (`TrackReport`, `Message`, `Track`, `PlaceView`) are in `CommonLogic`, so the client half can read them without reaching `GameLogic`.

There is one exception, which is this stage's shortcut. A place learns the cover of its empire's sensors when the sensor is added, not by a message. In the MVP every sensor exists before the run begins. A sensor built during a run (section 12's plain orders) will have to announce itself by a message when building lands in stage 4.

**Sensing (MvpPlan 3.4).**

- **Sweeps.** Each sensor sweeps every `SENSOR_SWEEP_SECONDS` (10) as an event.
- **Retarded positions.** It sees every force of another empire at its retarded position (`RetardedPosition`), and sees how that force was moving and burning when the light left it.
- **Only changes are sent.** A sweep reports a contact that comes into view, changes its brightness, turns round to brake, or leaves view. A report of leaving carries how the contact was last seen. A day of steady burn is one message.
- **Reach.**
  - A contact is in view when it is within the sensor's reach for its brightness at that moment.
  - The reach for a level is the largest of that level's listed reach and every dimmer level's. A brighter contact is never harder to see than a dark one.
  - So Farpoint, whose burn reaches section 12 lists as "none", sees a burning contact within its 20,000 km. The plan does not say this. It is the reading under which "none" is not a blind spot for burns that a dark ship would not have.
- **The strength band (D52).**
  - A burning contact shows its strength within a point either way.
  - Where the band sits round the truth is drawn once per force, from the run's generator, the first time any sensor sees it burn. It is the same at every sighting after.
  - The lower end is never below 1.
  - A coasting contact shows no strength.
- **What a sensor tracks.** A sensor does not track its own empire's forces. Those are known by their own reports (see orders, below).
- **Contact identity.** A contact goes by its force's id. In the MVP a contact seen again after it was lost is known to be the same one. Correlation, and being fooled by it, is out of scope.

**The track rule (MvpPlan 3.5, D49).** One pure function, `AssessTrack`, gives a track's state at any moment from its current reading and the empire's sensor cover. The current reading is, of the sensors that still see the contact, the one whose light left last. If none still sees it, the current reading is whichever sensor saw it last.

- **Held.** Its position follows its course, with its acceleration while it burns.
  - A contact in view is held, whether it burns or not. The plan's table says "burning in view". A dark contact inside a sensor's coasting reach is in view as well, and nothing is gained by calling it anything else.
  - Once it has turned round, its braking gives where and when it comes to rest. Braking points straight against its velocity in the frame it is coming to rest in: Arden's for a flight between groups, the group's for one inside a group (ADR-004). The frame taken is the one, of Arden's and each group's, in which that holds most nearly.
- **On rails.** A dark contact is followed along its line from where it was last seen. While the line is inside the low-burn reach of one of the empire's sensors, the contact is on rails: a burn there would be seen. The corridor's half-width is the acceleration last seen × one sweep × the age. That is the most speed it could have gained while the drive cut unseen within a sweep.
- **Bounded.** While the line is inside only a hard-burn reach, the contact is bounded. The radius is ½ × the low-burn ceiling × the age², with the age counted from when it was last seen. For a contact whose line left low-burn cover later than that, this overstates the circle. That errs towards caution, and it keeps one rule.
- **Lost.** Outside all cover, the track gives only when and where it was last seen. "Lost since" is that moment.
- **Earliest arrival.** `EarliestArrival` gives, for each settlement, the earliest time a contact can arrive there and stop.
  - It is worked from where the contact was last seen, at a warship's ceiling of 1 g (`WARSHIP_THRUST_CEILING_MILLI_G`).
  - A contact of unknown speed takes √(2d/g): the least time over every speed it could have. It is a lower bound for any contact.
  - A contact seen at rest relative to the settlement takes 2·√(d/g).
  - It takes the settlement as standing still. What a player is told is `EarliestLanding`, reckoned to where the settlement will then be (D428, ADR-097).
  - For a dark contact first seen at 20,000 km, √(2d/g) is 33.7 minutes. That is the figure of the plan's Farpoint example.

**Orders (MvpPlan S3.5).** An order is a message like any other. It goes from a seat to a place of the seat's own empire, and its answers come back the same way.

- **Who takes orders.** A region's governor, at the region's body, and a force's commander, aboard the force. Each force of the MVP has a commander, added with `AddCommand`. A seat takes no orders, and nothing takes an order from another empire's seat.
- **One kind, for now.** Stage 3 has one order, `AskForDetail`, which is carried out the moment it lands (`CarryOutDuration` is 0). Stage 4 adds the plain orders and the time each takes; the four moments below do not change shape when it does.
- **What happens to it.** When an order lands, its place acknowledges it at once, and an `OrderDone` event is scheduled for when it has been carried out. When that fires, the place sends its answer:
  - a governor reports every force of its empire docked in, or arrived at, its bound group, and the stores assigned to its region (`AssignPool`), as they are at that moment;
  - a commander reports its own force.
- **The four moments.** `Draft` gives, before anything is sent:
  - **lands**, when the order reaches the recipient, from the seat's position now;
  - **acknowledged**, when the acknowledgement, sent from where the recipient is when the order lands, reaches the seat;
  - **done**, landing plus the time to carry it out;
  - **result known**, when the answer, sent from where the recipient is when it is done, reaches the seat.

  Each leg is `ArrivalAtReceiver`, the rule that delivers the message, so a drafted moment and a delivery agree to the millisecond.
- **Estimates.** The seat knows where it is itself, and where every body is. It knows where a force is only from the last report of it that it has heard: its body, or its flight plan. The moments for a commander are worked from that plan, and are marked `estimated`. They come true if the force keeps to its plan, which in stage 3 it always does. The tests check that they do.
- **`Draft` is pure; `Submit` sends.** `Submit` drafts, records the order and its drafted moments in the seat's view, and sends it. The view keeps, for each order, the moments drafted and the moments heard: acknowledged and result known, each set when the message lands.
- **A seat's own forces.** A view keeps one reading per own force, a `ForceReport` and the moment it describes. A newer description replaces an older one, whatever order they arrive in. Stores are kept the same way.
- **The briefing.** When a seat is added, it is given a report of every force of its empire as it is at that moment, not by a message. This is the second of stage 3's shortcuts, beside the sensor cover: without it a seat could not draft an order to a commander until it had asked a governor where that commander is. In the MVP every seat exists before the run begins.

**The moving seat (MvpPlan S3.7).** A seat aboard a force is where that force truly is: it knows its own course. Every delay from it is measured from there, both ways. A message to it is delivered by `ArrivalAtReceiver` to where it will be, so a message in flight towards a seat that is moving lands at the moment the moving seat meets it, as the drafted moments said.

**The check.** The boundary is held two ways.

- **In the build.** `GameApp` and `NeuronClient` can neither reference `GameLogic` nor put it on their include path. `Build/CheckProjectFiles.py` has failed such an edge since stage 0, and S3.6 adds a test that plants one.
- **In time.** `NothingIsKnownSoonerThanLightCouldCarryIt` checks every reading in every view, at real and at five times the delay. It requires received − light left ≥ the delay across the straight line from where the contact was to where the place is on receipt. The light went from the contact to the sensor, and the report from the sensor to the place, so the straight line can never be longer than that path. A version of the code that delivered every message at once fails this test, and also fails two others; this was tried.

**Saving.** The save becomes version 2 (ADR-006). The world is appended after the pools. The star system is not saved: it is the build's, and there is one. A flight is saved as what planned it, and is planned again on loading.

## How it is held

These were run and passed: the CommonLogic and GameLogic suites, built with GCC 13 against a stand-in for the test framework, and the same under AddressSanitizer and UndefinedBehaviorSanitizer. CI runs them under MSVC.

- `SensingTests`: brightness from thrust; reach by brightness, including Farpoint's.
- `TrackTests`:
  - a burning contact held on its course;
  - one that has turned round, with where and when it stops;
  - a dark one on rails at 10 hours, bounded at 2 days and lost at 20 days, with the corridor and the radius checked;
  - a coasting one that slips out of view on an exact line;
  - the earliest arrivals of 33.7 minutes and, from rest, twice the square root of d over g.
- `PlaceViewTests`:
  - tracks kept in the order of their contacts;
  - an older report never replacing a newer one;
  - one sensor still seeing a contact holding it against another that lost it;
  - a view surviving a save.
- `WorldTests`:
  - a hard burn first seen by the Home array between 9.999 and 10 AU, as light that left it as long before as the distance gives;
  - a coasting ship unseen at 300,000 km and seen at 150,000 km;
  - one message for a day of steady burn;
  - a sighting by Vesper Works in Vesper's view at once, in a seat at Halla's 20 ± 2 minutes later, and in a second seat at Pale Harbor's about 5 hours later;
  - no tracking of the sensor's own empire;
  - the world of section 12;
  - the light check above;
  - a world saved with messages in flight and loaded, catching up to the same state.
- `OrderTests`:
  - an order to the Pale whose result is known 10 hours after it is sent, plus the time to carry it out; whose acknowledgement and result land exactly when drafted; and whose answer gives the Pale Guard at strength 2, as of the moment it was done, and the Pale's two stores;
  - an order to R-1 in flight whose moments are estimates, and come true;
  - no order to a seat, to another empire's place, or to a place that does not exist;
  - the court ship's last day: hour by hour, the delay to Vesper falls from 2 minutes to under a second and the delay to Home rises from 18 minutes to 20; orders sent at its start and its end are acknowledged and answered at the drafted moments;
  - an order and its answer on their way, saved and loaded, landing as they would have.

## The cost of sensing, measured (S3.8)

**Two shortcuts in the sweep, both exact.** A force docked at a body for as long as its light is on the way is where the body is. So a sweep solves the light delay once per body and gives that answer to every force docked there. A docked force is also dark, so one out of coasting reach is passed over without working out how it moves.

A force that arrived while its light was on the way is still solved on its own: the solve for a body notes the earliest moment it looked at, and is used only if the force had arrived by then.

Neither shortcut changes a bit of the result:
- the state hash after fourteen days of the MVP load, and after a minute of the neighbourhood, is the same with and without them;
- `TheSweepsShortcutsChangeNothingItSees` recomputes every sensor's view at six moments of the fortnight, solving each force on its own, and compares the two exactly;
- `AShipJustArrivedIsSeenAsItWasWhileItsLightIsOnTheWay` covers the one case that comparison is unlikely to reach. It fails if the earliest-moment check is removed, and the comparison fails if docked forces are always passed over. Both mutations were tried.

**The loads.** Both are stand-ins, in `GameLogic/ScaleLoads`, built for measuring and not for play.

- **The MVP scenario.** Section 14's raids, base, Compact and Lantern Line need stage 4's raid plans and orders. In their place, a seeded fortnight of foreign traffic is added to the Ruler's desk:
  - a raider base at Ashfall with a guard of 3 and a sensor of Pale Harbor's class (section 14 puts the base off every body Arden has yet);
  - seven raids, one every two days, from 100 to 1000 milli-g, half of them coasting dark;
  - fourteen Compact shuttles between Brask and Tuve at low burn;
  - five Lantern Line freighters.

  That is 26 foreign forces for the whole fortnight, each one seen by the player's four sensors, and 5 sensors in all. Section 14 is likely to have fewer forces at any time, because one ship flies many legs; this stand-in gives each leg its own ship.
- **The neighbourhood.** Twenty empires on Arden's eight bodies, each with a region and a seat, ten sensors (one of the Home array's class, nine of Pale Harbor's) and thirty ships. Two ships in three fly between random bodies, with departures spread over the fortnight before and after the start. That is 200 sensors and 600 forces.

**The figures.** The x64 Release row is the target's own measure: MSVC, on CI's x64 Windows runner. The other rows were measured on this repository's cloud container: GCC 13 at `-O2`, one thread of an Intel Xeon at 2.30 GHz.

| Load | Simulated | Time | Events | Messages | Save at the end |
|---|---|---|---|---|---|
| MVP stand-in, without the shortcuts | 14 days | 4.5 s | 605,015 | 208 | 10,272 bytes |
| MVP stand-in, with them | 14 days | 1.45 to 1.68 s over five runs | 605,015 | 208 | 10,272 bytes |
| MVP stand-in, with them, **x64 Release (MSVC)** | 14 days | **1.071 s** | 605,015 | 208 | 10,272 bytes |
| Neighbourhood, with them | **1 day** | 69.2 s | 1,761,682 | 33,625 | 3,735,244 bytes |

- **Per day, the MVP stand-in** is 43,215 events, of which 43,200 are sweeps, and 15 messages.
- **The neighbourhood was run for one simulated day, not fourteen.** At about 2.9 s a simulated hour, a fortnight would take some 16 minutes. In its first hour it sends 24,718 messages, as every contact is seen for the first time and each sighting is relayed to the seats. In the fifth and sixth hours it sends about 5,000 more, as those sightings reach regions five light-hours away and are relayed on. After that it sends about 160 an hour. Its events are almost all sweeps: 200 sensors make 1,728,000 a day.
- **How each figure was measured.** The MVP rows are `ScaleTests`' `AFortnightOfTheMvpScenarioIsCaughtUp`, which logs its time, events, messages and save size; the Release row is that line from CI. The neighbourhood row is a harness outside the repository that calls `MakeNeighborhood` and advances it an hour at a time. `ScaleTests` also runs the neighbourhood for one simulated minute, to keep it built and running in CI.

**The target is met: sweeps stay.** The target is under 2 s on x64 Release; the fortnight takes 1.071 s. That was measured by a Release run of the workflow on this test's commit, with the time read from the test's line in the x64 job's log; it is one run, on a shared runner. MSVC's build counts the same events, messages and save bytes as GCC's. Sweeps therefore stay periodic, and computed times of entry and exit are not built.

The margin is about half, on a load that is a guess at section 14. When stage 4's raid generator lands, the fortnight is rebuilt from it and measured again, and the same rule applies: 2 s or more, and sweeps move to computed entry and exit times.

## What it costs

- **Sweeps cost time whether anything changes or not.** Every 10 seconds, every sensor works out where every foreign force was when its light left. The plan names the risk (MvpPlan 17, risk 6), and S3.8 measures it (above). The shortcuts make a docked force cheap. A force in flight still costs a full solve on every sweep, for every sensor of every other empire.
- **The neighbourhood is a server's load, not a phone's.** A day of it costs about 70 seconds of one core. Most of that is sweeps. Most of its messages are the same sighting reported by several sensors, each report relayed on. Merging the reports of an empire's sensors before they are relayed would cut both; nothing in the MVP needs it.
- **The relay doubles the messages for each seat.** Each track change crosses to the region and then on to each seat. With one seat that is twice the sensor's changes.
- **An answer is as large as what it reports.** A governor's detail lists every force in its group. In the MVP that is a handful; it has no cap.
- **A view's reading per sensor grows with the sensors that have seen a contact.** In the MVP that is at most four.

## What it forecloses

- A client that reads `World`, or a view other than its seat's.
- A track that changes between messages: a view is extrapolated when it is read, never stepped.
- Sensors that see their own side, and contacts that can be confused with one another, until a later decision adds them.
- An order to another empire, or relayed through a third place. An order goes straight from the seat to its recipient.
- A force that knows something its commander has not reported: the seat's picture of its own side is only what has reached it.
