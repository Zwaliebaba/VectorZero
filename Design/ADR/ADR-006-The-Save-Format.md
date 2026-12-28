# ADR-006 — The save format

Status: accepted, 4 December 2026. Written with stage 1 of the MVP plan (S1.7).

**Two counters, two names.** This ADR numbers two formats apart. The **universe format** is the version in the header of `GameLogic::Universe::Save`, which begins `VZSV`: the sections "Version 2" to "Version 6", "Universe format 7" to "Universe format 9", "Universe format 11", "Universe format 12", "Universe format 12, extended by SA.2", "Universe format 12, as SA.3 extends it" and the in-place extensions after it below; format 10 is ADR-025's. The **run-file frame** is the version of `Run.sav`'s frame round the universe's save, which begins `VZRF`: the section "Run-file frame 1". Each counts on by itself, and neither is ever written "version" alone in code: the constants are `UNIVERSE_FORMAT` and `RUN_FILE_FRAME` (renamed 5 December 2026, before any save existed outside the repository).

## Context

The MVP plan (3.7) asks for a versioned binary save that holds the whole state, written through a temporary file and a rename, with a loader that refuses a version it does not know and no migration. Stage 1 has a skeleton `Universe`, so this ADR fixes the mechanism and the format of what exists now, and says how what comes later joins it.

## Decision

**One function for both directions.** `NeuronCore::SaveArchive` is written and read by the same code. A saved type has one `Serialize(SaveArchive&)` member, which calls `Value()` on each of its fields in order. On an archive made by `ForWriting()` that appends them. On one made by `ForReading()` it reads them back into the same fields. Saving and loading cannot drift apart, because there is only one list.

**Encoding:**

- Every integer is little-endian at its declared width, whatever the machine.
- A `bool` is one byte, 0 or 1.
- An enumeration is its underlying type.
- A `double` is its IEEE-754 bits.
- A string is a 32-bit length and then its bytes.
- A count of items is 64 bits. A reader fails when the bytes left cannot hold that many items of a stated minimum size, so a damaged count never becomes a huge allocation.

**Failure is sticky.** A read past the end, a value a reader rejects, or a mismatch of an expected value fails the archive. Every later read leaves its field alone, and the caller discards the result.

**The file is `Run.sav`, version 1:**

| Field | Encoding |
|---|---|
| Magic number | the four bytes `VZSV` |
| Version | u32, 1 |
| The clock | i64 milliseconds since the run began |
| The delay scale | i32 hundredths |
| The generator | u64 state, u64 increment (odd) |
| The event queue | u64 next sequence number, u64 count, then per event: i64 time, u64 sequence, u8 kind, u32 subject, i64 value, in firing order |
| The pools | u64 count, then per pool: i64 amount in tenths, i64 rate in tenths a day, i64 time of its last event, u8 alarm, u8 empty, then each of its two predicted events as u8 present and, if present, i64 time and u64 sequence |

**The loader refuses:**

- another magic number or version;
- any byte left over;
- an event kind this build does not know, or a sequence number not yet given out;
- an event that does not fire strictly after the one before it, which also refuses the same event twice;
- an event before the clock, or for a pool that does not exist;
- a predicted event that is not in the queue with its kind and pool;
- a negative delay scale.

There is no migration: a new version starts a new run.

**Writing** goes to `Run.sav.tmp` beside the target, which is then renamed over it (`SaveArchive::WriteToFile`). A save interrupted half way leaves the previous one whole.

**The state's identity** is the FNV-1a hash of its save (`Universe::StateHash`). The catch-up test of ADR-005 compares states by it.

## How it is held

These were run and passed:

- `NeuronCoreTests` round-trips every encoding and checks its byte order. It checks the failures: past the end, a bad `bool`, an implausible count, a long string, a wrong expected value. It checks the published FNV-1a vectors, and a file written twice and read back.
- `GameLogicTests` holds the rest. A saved and loaded `Universe` writes the same bytes again. A save with a wrong magic number, another version, a missing last byte, an extra byte, or nothing at all is refused.

## What it costs

- **Every version change ends the runs in progress.** That is the MVP's rule (3.7), and it is cheap only while runs last a week.
- **The rename is not a flush.** The write reaches the operating system, not necessarily the disk. A power cut just after a save can lose it, though not the one before it.
- **A field added to any saved type** changes the format and bumps the version, even when the new field has an obvious default.

## Version 2

Written with stage 3 (S3.1 to S3.4; ADR-009). The world joins the end of version 1's layout:

| Field | Encoding |
|---|---|
| Forces | u64 count, then per force: u8 empire, i32 strength, u16 body, then its flight as u8 present and, if present, u16 destination, i64 departure, i32 thrust in milli-g, and its burn at each end as u8 present and, if present, i64 milliseconds; then its strength offset as u8 present and, if present, i32 points |
| Sensors | u64 count, then per sensor: u8 empire, u16 body, u16 region, three f64 reaches in metres (hard burn, low burn, coasting), then u64 count of contacts in view, each a u16 force, its last report, u8 brightness and u8 braking as last reported |
| Places | u64 count, then per place: u8 kind, u8 empire, u16 body, u8 aboard and, if set, u16 force, then its view: u64 count of sensor covers (u16 body and three f64 reaches each), u64 count of tracks, each a u16 contact and u64 count of readings, each a report and an i64 time received |
| Seats | u64 count, then a u16 place each |
| Messages on their way | u64 count, then per message: u64 id, u8 kind, u8 sender present and, if present, u16 place, u16 recipient, i64 emitted, two f64 of where, i64 arrival, and its report |
| The next message id | u64 |

A report is u16 contact, u16 sensor, u8 in view, i64 light left, six f64 (position, velocity and acceleration), u8 brightness, u8 braking, and two i32 strengths.

The star system is not saved: it is the build's, and there is one. A flight is saved as what planned it, and is planned again on loading. Two new event kinds are known: 4, a sensor's sweep; 5, a message's delivery.

The loader refuses, beyond version 1's list:

- a force, sensor, place, seat or message that names something that does not exist;
- a flight that cannot be planned;
- a sensor without exactly one sweep pending;
- a message on its way without exactly its one delivery;
- a view whose tracks or readings are out of order;
- a message from the future.

## Version 3

Written with stage 3's orders (S3.5; ADR-009). Version 2's layout changes in three places:

| Where | What is added |
|---|---|
| Each place, after its aboard and before its view | u64 count of the region's stores, then a u32 pool each |
| Each view, after its tracks | u64 count of orders, then per order: the order, its drafted moments, then its acknowledgement and its result as heard, each as u8 present and, if present, i64; then u64 count of own forces, each a force report, an i64 as of and an i64 time received; then u64 count of stores, each a store report, an i64 as of and an i64 time received |
| After the next message id | u64 count of orders being carried out, then the order each; then the next order id as u64 |

An order is u64 id, u8 kind, u16 seat, u16 recipient and i64 sent. Its moments are four i64 (lands, acknowledged, done, result known) and u8 estimated. A force report is u16 force, i32 strength, u16 body, and its flight plan as u8 present and, if present, u16 destination, i64 departure, i32 thrust in milli-g, and its burn at each end as u8 present and, if present, i64 milliseconds. A store report is u32 pool, i64 amount in tenths and i64 rate per day in tenths.

A message's u8 kind now chooses its payload: 0, a track change (version 2's report); 1, an order; 2, an acknowledgement, a u64 order id; 3, an answer, a u64 order id, i64 as of, then u64 count of force reports and u64 count of store reports, each followed by its items. One event kind is new: 6, an order done.

The loader refuses, beyond version 2's list:

- an order or a message of a kind it does not know;
- an order on its way or being carried out that names a seat or a place that does not exist, has an id not yet given out, or was sent in the future;
- an order being carried out without exactly its one moment of being done, and orders being carried out out of order;
- a place that names a store that does not exist;
- a view whose orders, own forces or stores are out of order.

## Version 4

Written with stage 4's conflict engine (S4.1 to S4.3; ADR-010). Version 3's layout changes in six places:

| Where | What is added |
|---|---|
| Each pool, after its time of last event | u8 resource (0 materials, 1 propellant), i64 reserve in tenths, i64 base rate in tenths a day; the rate saved before it is now the rate in force, base and shares together |
| Each force, after its strength offset | its leg before as u8 present and, if present, u16 start, i64 departure, i32 thrust in milli-g and its burn at each end as u8 present and, if present, i64 milliseconds; its home as u8 present and, if present, u16 body; its own accepted odds as u8 present and, if present, u8; u8 inside; i64 materials and i64 propellant carried, in tenths |
| Each place, after its stores | u8 accepted odds |
| Each view, after its stores | u64 count of last transmissions, each a last transmission and an i64 time received |
| After the next order id | u64 count of settlements, then per settlement: u16 body, u8 empire, u16 region, u8 kind, u64 count of shares (u32 pool and i64 rate in tenths a day each), its output stopped until as u8 present and, if present, i64, and its siege clock's start as u8 present and, if present, i64 |
| At the end | u64 count of hostile pairs, then u8 and u8 each, the lower first; then u8 guard rule |

A last transmission is u16 settlement, i64 when it fell, i32 attacker strength as counted, i64 materials and i64 propellant taken in tenths, i32 garrison lost, and u8 plundered. It is message kind 4. The leg before ends where the force's flight leaves from, so its end is not saved; like a flight, it is planned again on loading. Three event kinds are new: 7, a force arrives (its value the arrival, so that a flight replaced is not arrived); 8, a siege runs out (its value the start of the clock it belongs to); 9, output resumes (its value the time it was stopped until).

The loader refuses, beyond version 3's list:

- a store of a resource it does not know, or with a negative reserve;
- a force with a home that does not exist, odds it does not know, negative cargo, or a leg before that is not followed by a flight leaving after it ended;
- a settlement at a body another holds, in a place that is not a region of its own empire, of a kind it does not know, or with a clock started in the future;
- a share of a store its region does not keep;
- hostile pairs out of order or of one empire, and a guard rule it does not know;
- a living force on its way without its arrival pending, a running siege without its end pending, and stopped output without its resumption pending. An arrival, an end or a resumption that no longer matches what it was scheduled for is allowed: it changes nothing when it fires.

## Version 5

Written with stage 4's doctrine, convoys and summaries (S4.4, S4.5, S4.10; ADR-011). Version 4's layout changes in eight places:

| Where | What is added |
|---|---|
| Each force, after its cargo | u8 covering; its shadow trip as u8 present and, if present, u16 the guard it split from, u16 the contact, u16 the region, i64 when it is back |
| Each place, after its accepted odds | its doctrine: per situation, in catalogue order, u8 present and, if present, u8 the standing response |
| Each settlement, after its siege clock | u8 standing to |
| After the hostile pairs, before the guard rule | u64 count of raider empires, then u8 each, in rising order |
| An order, after when it was sent | u8 response, u8 accepted odds, u8 the premise's situation and u32 its subject |
| Each order record in a view, at its end | u8 lapsed |
| Each view, after its last transmissions | u64 count of settlement readings, u64 count of identifications and u64 count of situation readings, each followed by its items, every list in rising order of what it is about |
| After the world | u64 count of governors, each a region, its situations, u32 buy-offs paid, u8 rationing, i64 its last summary, its next reassessment as u8 present and, if present, an event handle (i64 time and u64 sequence), and its purchases; then u64 count of convoys; then u64 count of routes, each a convoy as its pattern, i64 next and i64 interval in days; then u64 count of trader ports, u16 each |

A situation is u32 id, u8 situation and u32 subject, its contact as u8 present and u16, i64 opened, its act-by as u8 present and i64, the response applied as u8 present and u8, u8 by order, and its end as u8 present and i64. A convoy is u8 empire, u16 from, u16 to, u32 and u32 its two stores, i64 loaded and i64 cargo in tenths, i32 thrust in milli-g, i64 departure, i64 its flight's arrival, i64 its arrival, u8 state, u8 stood off, u8 turned back, u8 consignment, and the region whose spare freighter it is as u8 present and u16. A purchase is u32 pool and i64 tenths.

A last transmission gains u8 scuttled after plundered. Message kinds 5 to 9 are new: an order's result (u64 order and u8 lapsed); a settlement's report (u16 settlement, i64 as of, its siege clock as u8 present and i64, u64 count of contacts and u16 each, i32 contacts counted, u64 count of force reports and each, u8 fought); an identification (u16 contact, u8 empire, i32 strength, i64 seen); a situation report (u16 region and the situation); and a summary (i64 as of, u64 count of track reports and each, u64 count of store reports and each). Eleven event kinds are new, 10 to 20, as `EventQueue.h` lists them: act-by, a response that takes effect, a reassessment, a shadow's meeting and its return, a scuttle, a convoy's departure and arrival, a route's next convoy, a daily summary and the trader's call.

The loader refuses, beyond version 4's list:

- a standing answer that is not one of its own situation's responses, an order whose response, odds or premise it does not know, and a situation whose kind or response it does not know;
- a governor of a place that is not a region, two governors of one region, and a governor whose situations are not numbered in order, opened or ended in the future, or whose last summary is in the future;
- a shadow that names a force or a region that does not exist, and a shadow away without its return pending;
- a convoy whose stores do not exist, with a negative load or cargo, of a state it does not know, sent as the spare freighter of a place that does not exist, or in flight without its arrival pending; a route whose pattern is such a convoy, whose interval is not positive, or without exactly its next convoy pending; and trader ports out of order;
- a region without exactly one daily summary pending, and a trader's call pending exactly when there are no ports, or missing when there are.

An act-by, a response, a reassessment, a meeting or a call that no longer matches what it was scheduled for is allowed, as in version 4: it changes nothing when it fires.

## Version 6

Written with stage 4's operations and plain orders (S4.6; ADR-012) and the desk and the ledger (S4.7; ADR-013). Version 5's layout changes in nine places:

| Where | What is added |
|---|---|
| Each force, after its shadow trip | its scout's return as u8 present and, if present, i64 when it is back |
| Each sensor, after its sightings | where it is pointed as u8 present and, if present, u16 group and i64 until |
| Each settlement, after standing to | u8 yard |
| An order, after its premise | its operation plan; u16 site, u32 convoy, u8 hold, u32 pool and u16 the region it points toward |
| Each order record in a view, after lapsed | u64 count of expectations, each u8 moment, i64 when it should happen, i64 when its word is due, when it was heard as u8 present and i64, and u8 failed |
| Each governor, after its purchases | u64 count of builds, each u64 order, u16 seat, u8 order kind, u16 site and u8 finished |
| Each convoy, and each route's pattern, at its end | u8 held |
| A situation, after its contact | the observation it was raised from as u8 present and, if present, i64 light left, two f64 of position in metres, u8 brightness and u8 braking |
| After the trader ports | u64 count of operations, each u64 order, u32 its index, u16 seat, u16 commander, its plan, its force as u8 present and u16, u16 origin, u8 phase, i64 its leg's departure, i64 its leg's arrival, u8 engaged, and its pending step as u8 present and an event handle |

An operation plan is u8 aim, u16 target, i32 thrust in milli-g, u8 end condition, i64 return by, its own accepted odds as u8 present and u8, and u32 convoy. Message kind 10 is new: an operation report, u64 order, u8 moment, i64 at, u16 body, its force as u8 present and a force report, u8 fought, u8 failed, and u64 count of identifications and each. Order kinds 4 to 9 are new: an operation, hold a convoy, send the spare freighter, build strength, build a sensor and point the array. Two event kinds are new: 21, an operation's step (its subject the operation's index, its value the step as `Operation.h` numbers them); and 22, a build finished (its subject the region, its value the build's index among its governor's builds).

The loader refuses, beyond version 5's list:

- an order of a kind it does not know, a plan whose aim, end condition or odds it does not know, an expectation or an operation report of a moment it does not know, and a build of anything but strength or a sensor;
- a sensor pointed at a group that does not exist;
- a situation's observation of a brightness it does not know;
- an operation that is not at its own index, whose seat, commander, origin, target, force or escorted convoy does not exist, that has no force and is not a founding, whose leg left in the future, of a phase it does not know, or whose pending step is not an event of kind 21 for it with a step it knows;
- a scout away whose force is not away or whose step is not pending, and a force away scouting with no operation away on it;
- an operation step for an operation that does not exist or with a step it does not know; a build's completion for a governor that does not exist, for a build that does not exist or is finished, or twice for one build; and a build not finished without its completion pending.

An operation step that no longer matches the operation's pending handle is allowed: it changes nothing when it fires.

## Run-file frame 1

Written with the client's half of S4.9 (ADR-015). It was first numbered "version 7", after the universe's, and began `VZSV` as the universe's save does; it was renumbered and given its own magic number on 5 December 2026, when the universe format moved to 7 too, so that neither can be read as the other. Universe formats 1 to 6 describe the universe's save: `GameLogic::Universe::Save` writes them, and `Universe::Load` refuses any byte left over. The client's clock anchor and the run's marks are not the universe's. They live in `GameApp`, which may not reach `GameLogic` (ADR-001). So `Run.sav` becomes a frame around the universe's save, written and read by `GameApp::RunFile`. The client carries the universe's bytes without reading them.

| Field | Encoding |
|---|---|
| Magic number | the four bytes `VZRF` |
| Run-file frame | u32, 1 |
| The universe | u64 count, then that many bytes: the universe's own save, beginning with its own `VZSV` and its universe format, 8 today |
| The clock anchor | i64 wall time in milliseconds since the Unix epoch, i64 the sim time it stands for, i64 the speed in sim milliseconds per wall millisecond |
| The run's marks | u8 counting, i32 delay scale in hundredths |

**Two counters.** The run-file frame, 1, covers the frame and the client's fields. The universe format inside it keeps its own number. A change to either bumps only its own counter. A bare universe's save begins `VZSV` where a run file begins `VZRF`, so each is refused by the other's loader at its first four bytes. The delay scale is saved twice: once in the universe, which uses it, and once in the marks, which say what the run is for the logs. The joining code keeps them the same.

The frame's loader refuses, before the universe's loader sees anything:

- another magic number or run-file frame;
- a universe count that the bytes left cannot hold;
- a speed below 1, or a negative delay scale in the marks;
- any byte left over.

Then the universe's bytes go to `Universe::Load`, which refuses them as it always has.

**When it is written** is `GameApp::SavePolicy`'s (MvpPlan 3.7):

- at the end of every visit;
- every `SAVE_INTERVAL_MINUTES` (10) since the last save, while the game is open;
- on exit.

A save that fails stays due and is tried again. Writing uses `SaveArchive::WriteToFile`, through `Run.sav.tmp` and a rename.

`GameAppTests` holds it:

- a run file round-trips, and is written again as the same bytes;
- the layout is the one above;
- a wrong magic number, another frame, a bare universe's save, a missing byte, an extra byte, an impossible count, a speed of 0 and a negative scale are each refused;
- a file is written over an earlier one and read back, and a missing file reads as no run.

## Universe format 7: the lone groups

Written with S4.9b (ADR-019). A run with a raiders' base has a group that Arden does not: the base, a group of one body at its centre, on its own orbit (section 14, ADR-014). Universe format 6 saved forces at that body, and the loader, whose system is the build's Arden, refused them. Format 7 opens the world's section with the groups added to Arden:

| Field | Encoding |
|---|---|
| Lone groups | u64 count, then each: its name as a string (its body has the same name), f64 orbit radius in metres, f64 period in seconds, f64 phase at the start in radians |

They are written before anything that names a body. A loader adds each, with its body at its centre, to the build's Arden in order, so bodies and groups keep the indices they had in the run that saved them. The loader refuses, beyond format 6's list, a radius or period that is not finite and positive, and a phase that is not finite.

`GameLogicTests` holds it: a hosted run with a base, saved at 30 hours, restored and caught up to three days, saves the same bytes as one that ran straight to three days; and a save cut in half is refused, leaving the run in play as it was.

## Universe format 8: a convoy's passage

Written with the owner's decision of 5 December 2026 that a convoy is named by its route ("the Pale Harbor–Halla convoy", and "… of Tue 07:00" where two share it). The seat knows a convoy only from the situations raised about it, so a "convoy threatened" situation carries the convoy's passage as its governor knew it when it opened it. A situation, wherever it is saved (a governor's, a seat's reading, a report in flight), ends with:

| Field | Encoding |
|---|---|
| Convoy passage | presence byte, then u16 the body it loaded at, u16 the body it is bound for, i64 its departure in sim milliseconds |

A situation's least size on disk grows by the presence byte. `CommonLogicTests` saves a situation with a passage and reads it back to the same bytes.

## Universe format 9: what each raider base has been paid

Written with D61 (the owner's decision of 5 December 2026, ADR-011). A buy-off's price rises with every buy-off paid to the same raider base, whichever region paid it, so the universe keeps a count for each payee. Format 9 adds it at the end of the universe's layout, after the operations:

| Field | Encoding |
|---|---|
| Buy-off tallies | u64 count, then each: u8 the raiders' empire, u8 1 if they have a base and 0 if not, u16 the base's body (0 when there is none), i32 the buy-offs paid to them |

The tallies are kept in the order each payee was first paid. The loader refuses, beyond format 8's list, a tally of fewer than one payment. A region's own count of its buy-offs stays in its governor, as before; it no longer sets the price.

`GameLogicTests` holds it: two regions pay the same base and a third payee is paid once, and the save, loaded, keeps each count and hashes as the universe that wrote it; the same save cut back to format 8's layout, with its header set to format 8 or to 7, is refused.

## Universe format 11: the buy-off price of the moment

Written with D63 and D75 (the owner's decisions of 5 and 6 December 2026, ADR-011). A buy-off's price follows what the raiders could sack, so it changes with the stores, and the seat is told it with each report of an assault. Format 10 is ADR-025's, an order's transmission geometry; format 11 changes two places:

| Field | Encoding |
|---|---|
| A situation's buy-off price, after its convoy passage | presence byte, then i64 the price in tenths of a material, refused below 0 |
| A governor's buy-off spending, after the count of its buy-offs | i64 what they cost, in tenths of a material |

A situation's least size on disk grows by the presence byte, wherever one is written: in a governor's list, in a view's situation readings and in a situation report in flight. A governor's least size grows by 8.

`CommonLogicTests` saves a situation with a price and reads it back to the same bytes, and refuses one with a price under nothing. `GameLogicTests` saves a universe in which two regions have paid raiders, reads back what each region spent, and refuses the same save with its header set to format 10 or 9.

## Universe format 12: the outposts

Written with SA.1 of stage A (ADR-029). A settlement may have an outpost, whose modules make goods into its region's stores, and a store has a limit that its Command and Depots set. Format 12 changes two places:

| Field | Encoding |
|---|---|
| A pool's limit, after the time it was last rebased | i64 tenths, refused below 0 or below the amount the pool holds; a pool without one writes the largest i64 |
| The outposts, after the buy-off tallies | u64 count, then each: u16 its settlement, i32 its fewer sites, i32 its Command's highest level, i32 a level for each of the ten kinds of module, i8 a site for each of them (−1 for none), then its queue: u64 count, and each build u8 its kind, i32 its level, u8 1 if under way and 0 if waiting, and when under way i64 the milliseconds it is done |

A pool's least size grows by 8, and an outpost's least size is 68. The loader refuses, beyond format 11's list: two outposts of one settlement, or one of a settlement that does not exist; levels or a queue that break an outpost's rules; a build under way without its one completion pending, at its done time; a module without a site of its own among the outpost's, or a site for one neither built nor queued; and a settlement's shares, or a store's limit and reserve, that are not what its outposts give.

`CommonLogicTests` saves a pool with a limit and refuses one whose amount is over it. `GameLogicTests` saves a universe with an outpost and builds under way and waiting, reads it back to the same state hash, and refuses the same save with its header set to format 11, with a build's done time moved by a millisecond, or cut short.

## Universe format 12, as SA.4 extends it: the system and the opportunity stream

Written with SA.4 of stage A (ADR-033). Format 12 has not left the repository, so SA.4 extends it in place, as the rest of stage A does. A run names the star system it is played in, and the first week's runs carry a stream of opportunities. Two places change:

| Field | Encoding |
|---|---|
| The system, at the start of the world's section, before the lone groups | u8 its kind: 0 Arden, 1 Valen. The loader builds that system, then adds the lone groups to it. *Amended by D195 (ADR-044): 2 is Valen with Cradle and Veil real moons, which a new run uses; 1 stays Valen as it was, with the two fixed, so that a run saved before D195 loads as it was saved. No format change.* |
| The opportunity stream, after the buy-off tallies and before the outposts | u8 1 if it runs and 0 if not, and when it runs: u16 the seat, u16 the region, u16 the origin, i64 when the first session ends in sim milliseconds, the generator's state as u64 state and u64 increment, then u64 count, and each opportunity: u8 its kind, u8 its state, u16 its origin, i64 when it arose, i64 when it is offered, i64 when it expires, presence byte and i64 when it was answered |

An opportunity's least size is 29. A Ruler's Desk run saves 2 bytes more than before: the system and a stream that does not run. The loader refuses, beyond format 12's list as SA.1 left it:

- a system kind it does not know;
- a stream whose seat, region or origin does not exist;
- an opportunity whose kind or state it does not know, whose expiry is not its kind's hours after its offer, or whose answer does not match its state;
- a stream whose pending events do not match it: each opportunity on its way has its one offer at its offer's time, each open one its one expiry at its expiry's time, each taking its one landing, and a running stream its one next arising, at the time its event carries.

`GameLogicTests` saves the first week at its start and after fourteen days, reads each back to the same bytes, and refuses each cut short. It also runs a week across eight saves and loads to the same state hash as one run straight through. `DoctrineTests`' cut of a save back to format 8 takes off the stream's byte as well.

## Universe format 12, extended: the outpost report and the build orders

Written with the seat's path to the outposts (SA.5, ADR-034). Stage A keeps format 12 and extends it in place, because no format-12 save has left the repository; SA.2, SA.3 and SA.4 extend it the same way. It changes five places:

| Field | Encoding |
|---|---|
| An order, after the region its array is pointed at | u32 its outpost, u8 its module, i32 its site (−1 for none); an order whose module is not one of the ten is refused |
| An order's result, after whether it lapsed | u8 1 if a build was refused and 0 if not, then u8 the refusal (0 when none); one past GoodsShort is refused |
| A view's order record, after whether it lapsed | the same two bytes as the result's |
| A message's payload | a new kind, 11, the outpost report: u32 its outpost, u16 its body, u16 its region, i64 when, then its state (i32 a level for each of the ten kinds, i32 each queued level, i32 each site, i32 the queue's length, i32 the fewer sites, i32 Command's highest level), then its queue (u64 count, and each build u8 its kind, i32 its level, a presence byte and i64 when it is done, i64 when it finishes, i64 and i64 its refund's materials and propellant), then its stores (u64 count, and each u8 its good, i64 amount, limit, reserve and rate, all in tenths, and u8 1 if full) |
| A view's outpost readings, after its situations | u64 count, then each: an outpost report as above, then i64 when it reached the place; in the order of the outposts, each once |

An order's least size grows by 9, an order record's by 11; an outpost reading's least size is 176. The loader refuses a queued build of a module that is not one of the ten, a store of a good that is not one of the two, and a view whose outpost readings are not in rising order of their outposts.

`CommonLogicTests` saves an outpost report alone and inside a message, and reads both back to the same value. It also refuses a report whose build names an eleventh module, saves a refused build's result and reads it back, and checks that a view keeps each outpost's latest report. `GameLogicTests` sends a seat's build and cancel orders to an outpost and reads what the seat was told.

## Universe format 12, extended by SA.2: research

Written with SA.2 of stage A (ADR-031), after the outpost report above. Stage A keeps format 12 and extends it in place, as that section says, because no format-12 save has left the repository. It changes two places:

| Field | Encoding |
|---|---|
| An outpost report's state, after Command's highest level | u8 1 if the outpost stands at its empire's home and 0 if not, then a bool for each of the thirteen items in the order of `ResearchItem`, 1 if its empire has researched it |
| Each empire's research, after the outposts and SA.3's ships, at the end of the save | u64 count, then each: u8 its empire, a bool for each of the thirteen items in the order of `ResearchItem`, then its queue: u64 count, and each item u8 the item, u8 1 if under way and 0 if waiting, and when under way i64 the milliseconds it is done |

An outpost reading's least size grows by 14, to 190. An empire's research is at least 22 bytes, and a universe with none writes the 8 bytes of the count, which is then the last thing in the save: a test that counts a save's bytes back from its end counts these 8 first. The loader refuses, beyond the list above: an item that is not one; two entries for one empire; an item researched before the item before it in its branch; a queue longer than two, with an item twice, an item already researched, or an item queued ahead of the item before it; a queue whose first item is not under way, or whose later item is; an item under way due before the present, or without its one completion pending at its done time; and a completion pending for an item not under way.

`CommonLogicTests` saves an outpost report whose state carries research, and reads it back to the same value. `GameLogicTests` saves a universe with an item under way and one waiting, reads it back to the same bytes and state hash, and refuses the same save with an item number out of range, the done time moved by a millisecond, an item marked researched while still queued, or a byte cut off.

## Universe format 12, as SA.3 extends it

Written with SA.3 of stage A (ADR-032): ships, surveys and founding. SA.1's format 12 had not left the repository when SA.3 was written, so SA.3 extends it rather than counting on. **If a format-12 save has left the repository by the time this lands, this section becomes the next format: renumber its heading and `UNIVERSE_FORMAT`, and nothing else in it changes.** SA.3 changes three places:

| Field | Encoding |
|---|---|
| A place's view, after its outpost readings (ADR-034) | u64 count of survey readings, then each, in rising order of body: the survey report below, then i64 the milliseconds it was received; refused out of order, or with two of one body |
| A message in flight, by its kind | kind 12, after ADR-034's outpost report at 11, a survey report: u16 the body, i64 the milliseconds it was surveyed, u8 1 if settled and 0 if not, u8 the empire that settled it (0 when not) |
| After the outposts, before each empire's research (SA.2) | the Shipyards: u64 count, then each its queue: u64 count, and each order u8 its kind of ship, u8 1 if under way and 0 if waiting, and when under way its completion's event handle, i64 milliseconds and u64 sequence. Then the ships: u64 count, and each u8 its kind, u8 its empire, u32 its outpost, u16 the body it is at or left, its flight as a presence byte and, when flying, u16 the body it flies to, i64 the milliseconds it left and i32 its thrust in thousandths of a g, then u8 its state, u8 its errand, the presence byte and i64 milliseconds of its founding's end, the presence byte and u16 of its force, u16 its origin, i64 and i64 the materials and propellant it brings and the same it takes, in tenths, and u8 1 if it has traded. Then the surveys: u64 count, and each the survey report above, u32 the ship that made it, and the presence byte and i64 milliseconds of when a seat first heard it |

A flight is saved as what planned it, and planned again on load, as a force's is (ADR-005). A view's least size grows by 8, a Shipyard's least size is 8, an order's 2, a ship's 48 and a survey's 17. The loader refuses, beyond format 12's list: a count of Shipyards that is not the count of outposts; a queue longer than `SHIPYARD_QUEUE_SLOTS`, a queue whose first order has not its one completion pending, or an order after the first that is under way; a ship of an outpost or at a body that does not exist; a guard ship without its force, or another kind with one; a ship flying without its arrival pending, once, at its arrival, or founding without its founding's end pending; a flight that cannot be planned again; a survey of a body that does not exist, by a ship that does not, or surveyed or heard after the save's time; and a kind of ship, a state or an errand that is not one.

`CommonLogicTests` saves a view with two survey readings and reads it back. `GameLogicTests` saves a universe with ships building, flying, founding and trading, and with a survey heard, at five moments of a run, and each reload carries on to the same state hash as the run that was never saved.

## Universe format 12, extended: the ship orders

Written with the seat's path to the Shipyard and its ships (SA.3, ADR-034's ship orders), after D138 put format-12 saves on the device. Format 13 is stage B's (D142), so this extends format 12 in place once more. A format-12 save written before it is refused, and is set aside as `Run.sav.unreadable-12`, never written over ("A run that cannot be read is set aside", above); the first week restarts once. It changes four places:

| Field | Encoding |
|---|---|
| An order, after its site (ADR-034) | u8 its kind of ship, u32 its ship, u32 its place in the Shipyard's queue, u8 its errand; a kind of ship or an errand that is not one is refused. Order kinds 12, 13 and 14 are BuildShip, CancelShip and SendShip |
| An order's result, after a build's refusal (ADR-034) | u8 1 if a ship order was refused, then u8 its ShipRefusal; u8 1 if a sending was refused, then u8 its SendRefusal (0 when none); one past GoodsShort is refused in each |
| A view's order record, after a build's refusal | the same four bytes as the result's |
| An outpost report's state, after what is researched (SA.2) | i32 the Shipyard queue's length, i32 the berths in use; negative is refused. Then, after the stores, the Shipyard's queue: u64 count, and each u8 its kind of ship, a presence byte and i64 when it is done, i64 when it finishes, i64 and i64 its refund's materials and propellant. Then the ships whose berths it holds: u64 count, and each u32 the ship, u8 its kind, u8 its status (docked, flying, founding), u16 its body, u16 where it flies to, a presence byte and i64 when it lands or its founding ends, u8 its errand; a kind, a status or an errand that is not one is refused |

An order's least size grows by 10, a result's and an order record's by 4, an outpost report's by 8 + 8 + 8.

`CommonLogicTests` saves an outpost report with a ship under way, one waiting, one docked and one flying, alone and in a message, and reads both back; it refuses one with a ship of an unknown status, and reads back a result refused for a berth and a flight. `GameLogicTests` sends the seat's ship orders to a Shipyard and its ships, and reads what the seat was told.

## Universe format 12, extended: the seat's view of the opportunities

Written with the opportunities on the rail and the trade as news (D120, D140, ADR-033's "the seat's view of the stream"). Format 13 is stage B's (D142), so this extends format 12 in place once more. A format-12 save written before it is refused and set aside, as above. It changes four places:

| Field | Encoding |
|---|---|
| An opportunity, in the stream and in a report, after its answer | a presence byte, then u32 the trader's ship a taken trader's offer called |
| An order, after its errand | u32 the opportunity it answers. Order kinds 15 and 16 are TakeOpportunity and DeclineOpportunity |
| A message of kind 13, an opportunity report | u32 the opportunity, u16 the region that carries it out, the opportunity as above, a presence byte, then the trade: i64 when the ship docked, u8 whether the goods changed hands, i64 materials and i64 propellant brought, i64 materials and i64 propellant taken |
| A view, after its survey readings | u64 count, then each an opportunity report and i64 when it was received, in rising order of the opportunity; out of order is refused |

An opportunity's least size grows by 1, and an order's and an order record's by 4.

`CommonLogicTests` reads a view's opportunity reports in every order of arrival, keeps the one that says the most, and saves and reads the view back. `GameLogicTests` has the seat hear of offers, answer them by order and hear the trade; the first week's tests that save and reload mid-week pass with the readings in the views.

## Universe format 12, extended: research orders

Written with the seat's orders to start and cancel research (ADR-031, "Extended: research orders"), on 8 December 2026. Format 13 is stage B's (D142), so this extends format 12 in place once more. **Unlike the two extensions above, it moves no byte of the layout before it, and a format-12 save written before it still loads.** Format-12 saves of the first week live on the owner's device (D138), and G0 is to be played on it. It changes four places:

| Field | Encoding |
|---|---|
| An order, its u32 after its errand | for order kinds 17 and 18, StartResearch and CancelResearch, the research item in place of the opportunity, which those kinds do not answer; an item that is not one is refused |
| An order's result, and a view's order record: the build refusal's two bytes (ADR-034) | the presence byte, then the BuildRefusal as before, or 128 plus the ResearchRefusal of a StartResearch refused when it landed; one past GoodsShort in either range is refused, and so is a research refusal with no presence |
| A message of kind 14, a research report | u8 the empire, u32 its home outpost, i64 as of when, a byte for each of the thirteen items researched, then the Lab's queue: u64 count, at most `RESEARCH_QUEUE_SLOTS`, and each u8 its item, a presence byte and i64 when it is done, i64 when it finishes, i64 and i64 its refund's materials and propellant |
| After each empire's research, at the very end of the save | for each place, in the order of the places, a presence byte, then the place's research reading: the report as above and i64 when it was received |

A save from before ends after the empires' research. The loader reads the readings only when bytes are left there, so such a save loads with no reading in any view. A save cut short inside the readings is refused, as any save cut short is. A save cut exactly where the readings begin cannot be told from a save written before them, and loads as one.

`GameLogicTests`' `ResearchOrderTests` saves a run with a research order in flight and the seat's reading, and reads both back; it cuts the readings off and loads the rest as a save from before. `OutpostTests`' and `ResearchTests`' format checks find the research before the readings. A save of origin/main at 276eae0 was loaded by this change, outside the suites (ADR-031, "Measured").

## Universe format 12, as a whole, in byte order

The sections above change format 12 at places that interleave. Read in the order a save is written, after format 11's layout:

1. each pool carries its limit (SA.1);
2. the world's section begins with the system (SA.4), then the lone groups;
3. inside the world, wherever an order is written it carries its outpost, module and site; a view's order records carry the refused build, and each view ends with its outpost readings, then its survey readings (SA.3), then its opportunity readings (D120); a message may be an outpost report (kind 11), a survey report (kind 12, SA.3) or an opportunity report (kind 13, D120), and its order's result carries the refused build (SA.5). An outpost report's state ends with whether the outpost stands at home and what its empire has researched (SA.2);
4. after the buy-off tallies comes the opportunity stream (SA.4);
5. then the outposts (SA.1);
6. then the Shipyards, one for each outpost, the ships and the surveys (SA.3);
7. then each empire's research (SA.2);
8. then each place's research reading (research orders), which ends the save, and which a save from before research orders does not have. Inside the world, an order of kind 17 or 18 carries its research item in the opportunity's place, a refused StartResearch's reason shares the build refusal's byte, and a message may be a research report (kind 14).

## Universe format 13: moons

Written with D193 (ADR-044), on 8 December 2026. A format-12 save now lives on the owner's device, so this counts on rather than extending format 12 in place.

- **One change.** Each lone group, after its name and its orbit's radius, period and phase, carries its parent as a `uint16`: a group's index, or 0xFFFF for the star. The parent must be a group already present. A period may be negative, which means a retrograde orbit.
- **The loader reads format 13 and format 12.** In format 12 a lone group has no parent and orbits the star, and its period must be positive. It refuses every other format. A save is always written as format 13, so a format-12 run, loaded and saved, becomes format 13.
- **D142 named format 13 for stage B.** B now takes the next number after this one, by the same rule.

`GameLogicTests` holds it: the first week's base keeps Hollin as its parent across a save, and a save cut down to format 12 loads with its lone group round the star and saves again as format 13. A format-12 save with a negative period is refused, and so is a save of format 11.

## Universe format 14: B's, lifting A's

Written with SB.2 (ADR-054), on 10 December 2026. B's build writes format 14 and reads 14 and 13, stage A's, whose bytes it lifts unchanged: B's own state starts empty. It refuses format 12 and every other. B extends format 14 in place, by "What comes next" below, until a format-14 save leaves the repository. A lifted run's clock anchor follows D155: it resumes where it was saved, and the pause is logged.

**Extended by SB.3 (ADR-055).** The colonies and the settlers under the charter follow the research readings, as two counted lists, written only when either holds something and read only when bytes are left there; a save with neither, a lifted one among them, ends where it did. A `SendShip` order's governor's temperament takes the opportunity's `u32`, as a research order's item does.

**Extended by SB.5 (ADR-056).** Each colony gains its plan in force, so `COLONY_BYTES` grows from 15 to 27; a save with a colony written before it no longer reads, and none has left the repository. A `SetPlan` order, kind 19, borrows fields it does not use, so no order's bytes move. Event kind 29 is `GovernorLooks`.

**Extended by SB.4 (ADR-057).** The trailing section gains two counted lists after the colonies and the charters: the supply rules (8 bytes each) and the freighters' hauls under way (9 bytes each). It is written when any of the four lists holds something. A save with a colony written before this change no longer reads, and none has left the repository. `ShipKind::Freighter` is 4 (`SHIP_KIND_COUNT` 5), and `ShipState::Hauling` is 4: both are new enum bounds, so no stage-A body changes. A `SetSupplyRule` order, kind 20, borrows the places `SetPlan` borrows.

**Extended by D260 (ADR-057, 12 December 2026).** A supply rule's days, in the rule and in a `SetSupplyRule` order, also take 0 (`SUPPLY_RULE_LIFTED_DAYS`), a rule lifted. No byte moves and every earlier save still loads. A save holding a lifted rule is refused by a build from before it, as a widened range is ("What comes next").

**Extended by A-15 (ADR-085, 20 December 2026).** A situation's byte that said whether it had ended, 0 or 1, now holds 0 for an open situation and one more than its `SituationEnd` for an ended one, 1 to 6. Every earlier save still loads, its ended situations reading as `Unrecorded` and writing back byte 1. A save holding 2 or more is refused by a build from before it, as a widened range is ("What comes next").

**Extended by D415 (ADR-088, 21 December 2026).** A shadow's or a scout's trip, in format 15, by widening two bytes. No byte moves and every earlier save still loads. A trip is 57 bytes:

| Bytes | Field |
|---|---|
| 1 | kind: 0 shadow, 1 scout; any other is refused |
| 2 | subject, `u16`: the contact's force index, or the target's body index |
| 2 | home, `u16`: a body index |
| 8, 8, 8 | departure, the pass and the landing, `i64` milliseconds |
| 8, 8 | the direction's x and y, `f64` |
| 8 | the distance out to the pass, `f64` metres |
| 4 | thrust, `i32` milli-g |

It is refused when the pass is not after the departure, the landing is before twice the time out, the thrust is not positive, or the distance or the direction is not finite, or the distance is negative.

- **A force.** The presence bytes of `shadowing` and of `scoutingUntil` take 2 as well as 0 and 1: 2 is away on a trip, and the trip's 57 bytes follow that field's own. A force with both at 2 is refused. At 1, as in every earlier save, the force is away on its stored timer, with no course, and comes home on it.
- **A `ForceReport`.** The byte after its body, which was 0 or 1 for whether a flight followed, is now bits: 1, a flight follows; 2, a trip follows, after the flight. Any other bit is refused. This reaches every place a force report is saved: the views' readings, a settlement's report, an operation's report, and the messages in flight.

A save from before it holds neither 2, reads unchanged and saves to its own bytes. A save holding a 2 is refused by a build from before it, as a widened range is ("What comes next"). `GameLogicTests` holds it: a save with a shadow away loads to the same bytes, and the same save cut back, each trip taken out and each 2 set back, loads with the shadow on its timer and saves to its own bytes.

**Extended by D418 (ADR-090, 22 December 2026).** Where raiders fly from, and a survey's guard, in format 15. No byte moves and every earlier save still loads.

- **The raid sources** are the last section of all, after the new governors on their way, by the third means: for each place its count, `u64`, then 46 bytes a reading. It is written only when a place holds one, with the sections of format 14's trailing part before it, empty or not, and read only when bytes are left.

| Bytes | Field |
|---|---|
| 2 | the body, `u16` |
| 2 | the contact seen to leave it last, `u16`: a force index |
| 8 | when that light left, `i64` milliseconds |
| 2 | the group it orbits, `u16` |
| 8, 8, 8 | its orbit's radius, period and phase at the start, `f64`; a negative period is retrograde |
| 8 | when the place first heard of it, `i64` milliseconds |

- **A `SurveyReport`.** The byte after its time, which was 0 or 1 for whether a settlement stands there, is now bits: 1, a settlement; 2, a guard's strength follows the empire's byte, `i32`, at least 1. Any other bit is refused.
- **A message** of kind 16 carries the first 38 of the reading's bytes.

A save from before it is given the sources its seats' tracks show as it loads, so it gains the section when it is saved again.

**Extended by D419 (ADR-091, 22 December 2026).** The ships of a strike, in format 15. No byte moves and every earlier save still loads. Bit 7 of an operation plan's aim byte, never set before, says that ships follow the plan's convoy: a count, `u8`, 1 to 12, then each ship's index, `u32`, ascending. A plan without ships keeps its bytes. It stands wherever a plan does: in an order, and in an operation under way. An empty or longer list, one out of order, and the bit on any aim but Strike are refused.

**Extended by D420 (ADR-092, 22 December 2026).** The report of a strike, in format 15. No byte moves and every earlier save still loads. The byte that says a moment failed, in an operation report and in a mark of an order's record, was 0 or 1. It is now flags: 1 failed, 2 lost, 4 a battle follows at once: four `i32` (own before and left, enemy before and left) and two `bool` (fought, held). Lost without failed, any other bit, and a side with more left than it had are refused. An operation's step event may hold 7, 8 or 9.

**Extended by D421 (ADR-092, 22 December 2026).** What a strike took back, in format 15. Bit 8 of the same byte, only with bit 4, says that two `i64` follow the battle: materials and propellant, in tenths, neither below 0 and one above it. A battle without them keeps its bytes. The goods aboard are the force's cargo, saved since raiders first carried any.

**Extended by D422 (ADR-093, 22 December 2026).** The raiders' bases, in format 15. Two event kinds, `RaidLaunch` 39 (subject: the base's body) and `RaiderBaseStands` 40. A last section after the raid sources, written only by a universe that keeps bases and read only when bytes are left: one byte of flags, 1 a base stands and 2 its raids recur, then the standing base's body as a `u16` when bit 1 is set. The sections before it are then written too, empty or not. A save from before loads, and saves again, byte for byte; `HostedRun::Restore` then gives a first week its bases.

**Extended by D423 (ADR-094, 22 December 2026).** The missing radio, in format 15. Wider ranges: a ship's state to 5, its errand to 6, its reported status to 3, a send's refusal to 15, event kind `InspectionDone` 41, and message kind 17, eleven bytes: the record as a `u8`, the body as a `u16` and the moment observed as an `i64`. A last section after the raiders' bases, written only by a universe that keeps the sites, and read only when bytes are left: a byte of flags (1 the mount found, 2 the signal, 4 the crate), the empire as a `u8`, the wreck's body and the rack's as `u16`, a `u64` count of inspections, at most 2, each a ship as a `u32` and its end as an `i64`; then for each place a `u64` count and its readings of nineteen bytes. The sections before it are then written too. The raiders' bases' byte of flags gains 4, no bases kept, for a universe that keeps sites and no bases. A save from before loads, and saves again, byte for byte; `HostedRun::Restore` then gives a first week its sites.

**Extended by D424 (ADR-094, 22 December 2026).** The pad on Marrow, in format 15. The byte of flags of the missing radio gains 8 the pad seen, 16 the hull found and 128 the pad kept; with 128 the pad's body follows the rack's as a `u16`. A record is at most 5, and the inspections at most 3. The hull without the pad seen, and either without 128, are refused. A save of D423's build loads, and saves again, byte for byte; `HostedRun::Restore` then gives it the pad.

**Extended by D430 (ADR-094, 22 December 2026).** The door at Tessaly Reach, in format 15. The byte of flags of the missing radio gains 32, the door kept. With it the door's body follows the pad's as a `u16`, and then a byte of flags for the later records: 1 the tallies, 2 the door seen, 4 what it opens on. A record is at most 8, and the inspections at most 4. The last without the door seen, and any other bit, are refused. A save of D424's build loads, and saves again, byte for byte; `HostedRun::Restore` then gives it the door.

**Extended by D436 (ADR-094, 27 December 2026).** The old war's records, in format 15. The byte of flags of the missing radio gains 64, the old war's records kept. With it a byte of flags follows the door's: 1 the minute read, 2 the drill, 4 the trader's word, 8 the shelter seen, 16 its notebook read, and 128 the shelter kept, after which its body follows as a `u16`. A record is at most 13, in a report, a reading and a chronicle's entry, and the inspections at most 5. The notebook without the shelter seen, the shelter seen without 128, and any other bit are refused. A save of the build before loads, and saves again, byte for byte; `HostedRun::Restore` then gives it the records.

**Extended by D425 (ADR-095, 22 December 2026).** A send order's thrust, in format 15. It takes the place of the order's `pool`, which a send order always wrote as 0, and 0 is the ship's own thrust; any other value than 0, 100, 300 or 1,000 is refused. A send's refusal ranges to 16. No byte moves, and older saves load and save again byte for byte.

## A run that cannot be read is set aside

Written on 7 December 2026, once the first week became the default launch (D138) and format-12 saves began to live on the owner's device. A loader refuses any format but its own, and until then a refused `Run.sav` was simply written over by the new run's first save. Every format change, in place or counted on, would have thrown the device's run away without a word.

Now a launch whose run host cannot restore the folder's `Run.sav` moves it aside, in the same folder, before the new run begins:

- It is renamed `Run.sav.unreadable-<format>`, named by what its first bytes say: the universe format inside the frame, such as `12`; `frame-2` for a run-file frame this build does not read; or `unknown` for a file that is no run file or is too short to say. If that name is taken, `-2`, `-3` and on follow it.
- A line saying what was set aside, and that a new run began, is added to `Launch.log` in the run folder.
- The new run then begins and saves as any new run does.

It applies to whatever makes the load fail: another format, a damaged file, or a delay scale that disagrees with the marks. A save of the other scenario is not refused by the loader; it is kept by ADR-035's rule, and no new run is saved beside it. The logs of the old run, `Events.log`, `Choices.csv`, `Beliefs.log` and `Visits.csv`, are append-only and are left where they are. The new run's lines follow the old run's.

`GameAppTests` holds it: a run file of format 12 is set aside under that name, and reads back whole; a second takes the next name and leaves the first alone; a frame-2 file and a file that is no run file are named for what they are; and the launch log gets its line.

## What comes next

Later stages add to the end of the universe's layout, or to the frame, and bump the counter of whichever they change.

**An in-place extension need not refuse older saves** (research orders, above). Three means keep every earlier byte where it was:
- reuse a field that the new kinds leave unused, as the research item takes the opportunity's u32;
- widen a byte's range past the values it held, as a research refusal takes 128 and up of the build refusal's byte;
- put new state in a section at the very end of the save, read only when bytes are left there.

A section detected that way cannot be told from a save cut exactly where it begins, and only one such section can trail. The next change that needs it adds to that section's end in the same way, or counts on the format.

The anchor is the client's and lives in `GameApp`, so in the one-process MVP it is saved beside the universe, in the same file.

## What it forecloses

- Text formats and general-purpose serialization libraries (R14).
- Loading a save from another version, or from a build that does not know one of its event kinds.

**Extended by D426 (ADR-096, 22 December 2026).** The seat's chronicle, in format 15, as the last section of a universe that keeps the missing radio's sites: for each place a flag, 1 where it keeps one, and then a count and 21 bytes an entry, its kind (0 to 11), what it is of, an amount, a body and the two times, happened and heard. A value outside its kind's range, an entry heard before it happened and entries out of the order heard are refused. A save without the section loads and saves again byte for byte; the first week gains it as it is restored.

**Extended by D427 (ADR-097, 22 December 2026).** How a settlement's fight went, in format 15. No byte moves and every earlier save still loads. The byte that says a settlement's report followed a fight was 0 or 1. It is now flags: 1 it fought, 2 the fight follows at once, 34 bytes: when, six `i32` (the guard before and left, the walls before and left, the raiders before and left) and two `bool` (fought, held). Any other bit, a side with more left than it had, and one with less than nothing left are refused.

**Extended by D431 (ADR-098, 22 December 2026).** Requests their governors take, in format 15. No byte moves and every earlier save still loads. The event kinds gain 42, a request taken, whose subject is the request. A request's answer may be 4, taken, which an order may not carry. A request's report that is closed and taken is followed by when, an `i64`, and the seat's reading of it by when that was heard, another; any other report must be on its way, as before, and one taken before it was heard is refused. The byte that says a goods request's condition has cleared now also says, of a project, that the seat has changed it since. `HostedRun::Restore` schedules the taking of what was open.

**Extended by D432 (ADR-099, 22 December 2026).** The picket buoy and the survey drone, in format 15. No byte moves and every earlier save still loads. Ship kinds gain 5, a picket buoy, and 6, a survey drone; a ship's state gains 6, watching, whose end is kept where a founding's is; a ship's report gains the status 4, watching. The event kinds gain 43, a buoy looks, whose subject is the ship. The flags of a survey's report gain 4, made by a drone, and 8, made by a buoy; both together are refused. A survey ship's report keeps its bytes.

**Extended by D433 (ADR-100, 22 December 2026).** Guard orders, in format 15. No byte moves and every earlier save still loads. Order kinds gain 28, guard orders, which keeps the guards relief leaves at home, plus one, in the pool's place, and the escorts in the ship's place. The event kinds gain 44, relief hears, whose subject is the request and whose value is the region. A request's answer may be 5, relieved, which an order may not carry, and its report then ends, after when, with the guards sent, an `i32`. A universe where a region has guard orders ends, after its chronicles, with those orders and then the escorts, each a counted list; a universe without them ends as before.

**Extended by D434 (ADR-101, 22 December 2026).** A strike that runs dark, in format 15. No byte moves and every earlier save still loads. Bit 6 of an operation plan's aim byte, never set before, says that its ships run dark. It is refused without bit 7, the ships, and at any thrust but 1 g.

**Extended by D447 (ADR-055, 28 December 2026).** A sending's refusal, in format 15. No byte moves and every earlier save still loads. `SendRefusal` gains 17, enemies at the site, last in the list, so the bound of that byte in an order's result and in the seat's order record is one higher.
