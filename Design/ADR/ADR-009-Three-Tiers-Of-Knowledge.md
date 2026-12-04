# ADR-009 — Three tiers of knowledge, their check, and the cost of sensing

Status: accepted, 4 December 2026. Written with stage 3 of the MVP plan (S3.1 to S3.4). S3.8 adds the measured cost of sensing to this record.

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
- **What a sensor tracks.** A sensor does not track its own empire's forces. Those report themselves, which comes with orders (S3.5).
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
  - For a dark contact first seen at 20,000 km, √(2d/g) is 33.7 minutes. That is the figure of the plan's Farpoint example.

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

## What it costs

- **Sweeps cost time whether anything changes or not.** Every sensor works out the retarded position of every foreign force every 10 seconds. The plan names the risk (MvpPlan 17, risk 6), and S3.8 measures it. If fourteen days of the MVP scenario take 2 seconds or more to catch up on x64 in Release, sweeps move to computed times of entry and exit before stage 4.
- **The relay doubles the messages for each seat.** Each track change crosses to the region and then on to each seat. With one seat that is twice the sensor's changes.
- **A view's reading per sensor grows with the sensors that have seen a contact.** In the MVP that is at most four.

## What it forecloses

- A client that reads `World`, or a view other than its seat's.
- A track that changes between messages: a view is extrapolated when it is read, never stepped.
- Sensors that see their own side, and contacts that can be confused with one another, until a later decision adds them.
