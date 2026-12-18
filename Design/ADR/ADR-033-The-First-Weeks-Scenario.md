# ADR-033 — The first week's scenario: Valen, the scripted raids and the opportunity stream

Status: accepted, 7 December 2026, and built with SA.4. It read "proposed" until 17 December 2026. Written with SA.4 of stage A (`MvpPlan.md` 2.1, D124). Amended by SB.10 (ADR-058): the raid plan gains a third line, B's raid on the colony at Marrow on day 24, and is applied by `ApplyFirstWeekRaids`.

## Context

Stage A is played in real time for a week at an outpost on Cradle (D115). SA.4 builds the world that run starts in:

- Valen's layout, with D107's working names;
- D94's start, with D128's stores;
- the day-3 raider scout and the week-2 raid of D122;
- D120's stream of opportunities.

The figures are `Game/Outpost-Modules.md` 3.1's. They are provisional, and are played by `Tools/OverhaulTuning/Model.py`. Four rules from earlier engineering bind it:

- state is integers and changes only inside events (ADR-005);
- everything held is saved, and a save loads only in the format that wrote it (ADR-006);
- facts from elsewhere carry the light delay (ADR-009);
- raids are raid plans, flown by the raider machinery of S4.9 (ADR-014).

Until now the build had one star system, Arden: `World` always built it, and a save named none. Arden stays as it is, as the test scenario (D86).

SA.2 (research) and SA.3 (ships and the trader's ship) are built beside this task. Where an opportunity's effect is theirs, this task leaves a marked hook.

## Decision

### A run names its system

- **`CommonLogic::SystemKind`** names the systems the build knows: `Arden` (0) and `Valen` (1). `MakeSystem(kind)` builds either one. `CommonLogic/Valen.h` holds `MakeValen`, beside `MakeArden`.
- **`World`** keeps its kind and builds its system from it. `World()` is still Arden, so every earlier caller is unchanged. **`Universe`** has a second constructor that takes the kind.
- **The save names the system.** *Amended by D195 (ADR-044): Valen with Cradle and Veil as real moons is kind 2; kind 1 is Valen as runs saved before D195 hold it, with the two fixed.* The world's section starts with the kind as one byte, and the loader builds that system before the lone groups are added to it (ADR-006, below).
- **The client's launch default is unchanged.** `HostedRun` still builds the Ruler's Desk. Choosing which scenario a new run uses is the views session's work.

### Valen's layout (D107, 3.1)

| Group | Bodies | Where |
|---|---|---|
| Hollin, the home group | Cradle and Veil, 400,000 km apart, either side of the giant's centre | A circular orbit of 8.6 AU round Valen, phase 0 |
| Marrow | Marrow, at its centre | Hollin's orbit, trailing it by the angle whose chord is 0.6 AU |
| Tessaly | Tessaly Reach, at its centre | 34.8 AU outside Hollin, in line with it at the start |

- **The distances are 3.1's:** Cradle–Veil 400,000 km, Hollin–Marrow 0.6 AU, the raiders' base–Hollin 0.5 AU, and Tessaly 34.8 AU.
- **Chosen here,** because 3.1 does not fix them:
  - Valen's mass is one solar mass, as Arden's.
  - Hollin's radius is 8.6 AU, the figure `Tables.py` takes from the system-map mockup.
  - Marrow shares Hollin's orbit, so the two stay exactly 0.6 AU apart. *Amended by D185 (8 December 2026): Marrow has a circular orbit of its own, 9.2 AU, 0.6 AU outside Hollin's and in line with it at the start, as Tessaly is. Measured with `MakeValen`, Hollin–Marrow is 0.600000 AU at the start, 0.600014 AU on day 7 and 0.600125 AU on day 21, about 19,000 km more; the synodic period is 262 years. The save does not hold Valen's groups, only the kind, so a loaded run takes the new orbit with no change of format.* *Superseded by D193 (8 December 2026, ADR-044): Marrow is a retrograde moon of Hollin, 0.6 AU round its centre, straight out from Valen at the start, and Hollin is a super-Jupiter of 8 Jupiter masses.*
  - Hollin, the giant, is not a body: no settlement stands on it, just as none stands on Arden's Oro.
  - The body in Marrow is named Marrow.
- **Values in `Tuning.h`.** The layout's distances are in `Tuning.h`'s new section, as provisional values. The constructions are in `Valen.cpp`.

### The start (D94, D128)

`MakeFirstWeek(seed, stream)` in `GameLogic/FirstWeek.h` builds the world at sim time 0, beside `MakeRulersDesk`:

- **The outpost.** SA.1's `AddStartingOutpost` puts the outpost on Cradle at the run's start: a region with its two stores holding `START_MATERIALS` and `START_PROPELLANT`, a home settlement, and Command, Mine and Ice works at level 1 on three of six sites.
- **Command's own sensor** stands at Cradle. 3.1 gives it as Pale Harbor's class: 1 AU hard burn, 0.1 AU low burn, 50,000 km coasting. It is added by the scenario, not by the outpost. The Array's reach, which would change it, comes with a later task.
- **The seat is at Cradle**, through `AddSeat` with no ship to be aboard. Nothing the player holds is far away. It is added before the outpost, so that it hears the outpost's first report (ADR-034) and holds a report of Cradle from the start.
- **The run starts at 19:00 on day 1** (`FIRST_WEEK_START_HOUR`), the start of D50's first session as `Model.py` plays it. `FirstWeekTime(day, hour, minute)` turns the scenario's days into sim time, so day 3 at 10:00 is 39 hours in.

### The threats (D122), as a raid plan

The two raids are a `RaidPlan`, applied by S4.9's machinery, so the rules of detection, tracks, light delay and fights apply to them unchanged.

- **The base.** `RaiderBasePlacement` puts the base 0.500 AU from Hollin's centre, at a bearing of 0°, straight out from Valen. *Amended by D185 (8 December 2026): at 90°, ahead of Hollin along its orbit, so that it is not 0.1 AU from Marrow on Marrow's new orbit; it is 0.781 AU from Marrow at the start and 0.789 AU on day 21, and the raids land at 09:56 on days 5 and 11 (measured, see `Game/Playtest-8-December.md` 2.17). A save from before the change keeps the base where it was, since a lone group stores its orbit; B's lift of A's saves (SB.2) can re-place it, and the format does not change for it now.* Its guard is 2 points, the fewest section 14 allows, and it has a sensor of Pale Harbor's class. *Amended by D193: the base is a retrograde moon of Hollin, 0.5 AU from its centre, starting at 90°; a save from before D193 keeps it round Valen (ADR-044).*
- **Two refactors make this possible,** and both leave Arden's paths as they were:
  - `BaseOrbit` gains an overload that counts the placement from any point, round any star.
  - `ApplyRaidPlan` gains an overload that takes a `Universe` and the base's orbit.
- **The bearing is chosen,** and it matters. *Amended by D193 (ADR-044): the base is now a retrograde moon of Hollin, 0.5 AU from its centre, starting at 90°.*
  - Across Hollin's motion, a 0.5 AU flight at 1 g lands at 10:31 on day 5, as 3.1 works out for a still target.
  - Along Hollin's motion, at 90°, the flight lands 35 minutes earlier, because Hollin's 10 km/s carries Cradle towards the base (measured, with the probe below).
- **The raids.** Each burns hard at 1 g all the way, and fights by the default accepted odds of three to two (D19):

| Raid | Leaves the base | Strength | Arrives at Cradle (measured) | Sighted at the seat (measured) |
|---|---|---|---|---|
| The scout | Day 3, 10:00 | 1 point (see below) | Day 5, 10:31 | Day 3, 10:05 |
| The raid of week 2 | Day 9, 10:00 | 2 points | Day 11, 10:31 | Day 9, 10:05 |

**The scout is one point (D134).** `Fight`, a force's strength and the sensors' bands are all whole points (ADR-010, MvpPlan 3.6). 3.1's scout was half a point. The two ways to hold half a point were:

- tenths in the force, which changes the fight rules, the strength band and every save of a force;
- the scout as one point.

This ADR proposed the second, and the owner decided it as D134: **no fight rule changes**. The scout is `SCOUT_STRENGTH_POINTS = 1`, the least a force holds, and is as strong as one guard ship, not weaker as D122 says. A guard ship at Cradle is dug in, so the fight counts it at 2 (section 13's `DUG_IN_POINTS`). The scout counts 2 against its own 1, refuses battle at three to two and goes home. The guard loses nothing, no siege starts, and D122's "a player who answers it in person always holds" stands.

`Model.py` played half a point that fought and was destroyed; since D134 its fight follows GameLogic's, and the scout turns away there too. Set aside with D134: tenths of a point in a force, and a guard of 2 points against a scout of 1, which would double every strength in stage A.

### The opportunity stream (D120, 3.1)

- **Where it lives.** `GameLogic/OpportunityStream` holds the stream and is a friend of `Universe`, as `Governor` and `Operation` are. `CommonLogic/OpportunityOffer.h` holds what is offered: the kind, its state and its moments. The client half can read that header when SA.6 puts offers on the rail. The struct is not named `Opportunity`, because the desk (`Desk.h`) already has a type of that name for the screens D117 retires.
- **Timing.** Opportunity *i* arises at `firstSessionEnds + (i + 1) × 6 h + jitter`. The first session ends 45 minutes after the start, as in `Model.py`. The jitter is a whole number of minutes from −90 to +90, drawn evenly.
  - *Amended, 12 December 2026 (D262):* the first arises `OPPORTUNITY_FIRST_ARISES_MINUTES`, 7, after the stream starts, with no jitter drawn, and is offered at Cradle about 12 minutes in. Opportunity *i* after it arises at `firstSessionEnds + i × 6 h + jitter`, so the second keeps what was the first's slot. A stream whose first arose at or after `firstSessionEnds`, which is every stream started before D262, keeps `(i + 1)`: `ScheduleArising` reads which from the first opportunity's own time, so nothing new is saved and a carried save's stream goes on as it was. The first is the generator's first draw, a trader's offer of propellant. A fortnight now offers 56.
- **The generator.** It is a PCG32 of the stream's own, seeded with `OPPORTUNITY_SEED = 120` on stream 120, so every run sees the same stream whatever the run's own seed. It is saved with the stream.
  - Each arising draws its kind first, as a tenth, 0 to 9, against 3.1's shares in order: three survey finds, two trader's offers of propellant, one of materials, two derelicts and two bodies worth claiming.
  - It then draws the next arising's jitter.
  - `Model.py` uses Python's own generator, so the two streams are not the same draws. Only their rate and mix are comparable.
- **Light delay.** An opportunity arises at its origin, and is offered at the seat when its light arrives: `ArrivalAtReceiver` from the origin to the seat's place, about 5 minutes from Marrow. Every opportunity of stage A arises at Marrow, the unclaimed group (chosen).
- **Expiry.** It expires its kind's hours (3.1: 24, 14, 14, 16 and 24) after it is **offered at the seat**, not after it arose. The seat is never given less than 3.1's time.
- **Answering.** `Universe::AnswerOpportunity(seat, index, take)` answers at the seat. It refuses an opportunity that does not exist, a seat that is not the stream's, and one that is not open: not yet offered, answered already, or expired.
  - A decline is final at once.
  - A taking travels at light speed to the stream's region, which carries it out when it lands. The seat and the region are both at Cradle, so it lands in the same millisecond, but as an event.
- **What a taking does when it lands:**
  - **A derelict** costs 1 propellant and gives 5 materials, into the stores up to their limits (D127).
  - **A body worth claiming** costs 1 material. The taken opportunity is the record for stage B, and its origin is the body.
  - **A survey find** takes 2 hours off the research under way, through SA.2's research (see "The hooks", below).
  - **A trader's offer** calls SA.3's trader's ship to Cradle, and the goods change hands when it docks (D125; see "The hooks", below).
  - **Payment.** A cost is paid only from what the stores hold above their reserves (D45). A derelict or a claim that cannot pay when its taking lands **lapses**, as an order does. A trader's offer is paid when its ship docks, not when the taking lands (below).

### The hooks, wired

SA.4 left a marked hook for each of SA.2's and SA.3's effects. Both are wired since SA.2, SA.3 and SA.4 are on main.

**A trader's offer (D125).** `OpportunityStream::CallTrader` calls `Universe::DispatchTrader(outpost, from, goods)`:

- **The outpost** is the home outpost of the stream's region's empire, Cradle's (`HomeOutpostOf`).
- **The ship starts in the home bound group (D139),** so that it docks within hours, as D125 says: from the group's first body that is not the home base's own, which is Veil in Valen. The offer itself still arises at Marrow; only the ship starts near Hollin. At SA.3's 1 g the flight is 3.1's Cradle–Veil time, 3 h 33 (measured, below). A group with no other body sends no ship, and the offer lapses. This branch first sent the ship from the offer's origin, Marrow, a flight of 2 d 5 h 43 min; the owner set that aside with D139.
- **The goods** are the offer's kind in 3.1's table, in tenths: the ship brings the kind's gain and takes its cost. A trader's offer of propellant brings 4 propellant and takes 6 materials; one of materials brings 6 materials and takes 4 propellant.
- **Who pays, and when.** SA.4's stream paid when a taking landed, from above the reserves, and lapsed what could not pay. SA.3's trader pays when its ship docks, from above the reserves, and if the stores cannot pay then, nothing changes hands and the ship goes home. The two disagreed for a trader's offer. **The trader's rule is kept,** because D125's text is that "the goods change hands when it docks, hours later": nothing is paid when the taking lands, and a trader's offer never lapses for want of goods. It is taken when the ship is called, and whether the goods changed hands is the ship's `traded`. It lapses only if no ship can be sent: no home outpost, or no flight from the origin.
- **The ship is seen on the map with SA.8, not before (D140).** Until then it is seen by no sensor and no seat, and a trade reaches the rail as news when the ship docks. Making it a contact is not a small change to the sensors; ADR-032's "The trader's ship on the map" is the plan for SA.8.

**A survey find (D120).** `OpportunityStream::TakeHoursOffResearch` calls `Universe::HastenResearch(empire, 2 h)`, for the empire of the stream's region:

- **The item under way at the home Lab** is done 2 hours sooner. Its done time moves, and its `ResearchDone` event is taken out of the queue and scheduled again at the new time (`Research::Hasten`), so the save holds the moved time and the one event that matches it, as ADR-031's loader requires.
- **With less than 2 hours left,** the item is done at the moment the taking lands: its `ResearchDone` is scheduled at that moment and fires next, and the item that waits starts then. What is left of the 2 hours is lost; it is not carried to the next item.
- **With no Lab, or nothing under way,** the find is still taken, costs nothing, as 3.1 has it, and does nothing: the hours are not banked for a later item. This is the smallest rule that follows 3.1's "2 hours off the research under way": there is no research under way to take them off. It does not lapse, because nothing was short; lapsing is for a taking that cannot pay. `Model.py`'s greedy player takes a find only while research is under way, so the model never meets the case.
- **Nothing in the save changes.** A moved done time is a done time, and its event an event; ADR-006's layout is unchanged.

Measured with a probe built from this tree under GCC 13 at -O1, in `FirstWeekTests`' stream: the first trader's offer of propellant, taken at the first ten-minute step at which it is open, 26 h into the run, is docked at Cradle 12,771,018 ms, 3 h 32 min 51 s, later. `ATakenTradersOfferCallsTheTradersShip` logs it.
- **States.** On its way, open, taking, taken, declined, expired and lapsed.
- **Events.** Four new event kinds, numbered after the 24 to 31 that SA.2 and SA.3 hold:
  - 32, `OpportunityArises`;
  - 33, `OpportunityOffered`;
  - 34, `OpportunityExpires`;
  - 35, `OpportunityAnswerLands`.

  `EVENT_KIND_COUNT` is 36.
- **Catch-up needs nothing special.** As with SA.1's queue, a closed game is the event queue run forward.
- **The stream never ends.** It runs as long as the run does.

### Universe format 12, extended

ADR-006's section "Universe format 12, as SA.4 extends it" gives the layout. In short:

- the world's section starts with the system's kind;
- the opportunity stream is written after the buy-off tallies and before the outposts.

Writing it before the outposts keeps SA.1's test true: that test reads the last build of the queue from the save's end. The loader refuses:

- a system it does not know;
- a stream whose events do not match it. Every opportunity on its way has its one offer pending at its offer's time, and every open one its one expiry at its expiry's time. Every taking has its one landing, and a running stream has its one next arising, at the time its event carries.
- an opportunity whose answer does not match its state, or whose expiry is not its kind's.

## Measured

These were measured with a probe built from this tree under GCC 13 at -O1, `MakeFirstWeek(20261207, 1)`, one run each:

| What | Figure |
|---|---|
| Events fired in the first 14 days, no answers | 242,362 |
| Run time of those 14 days | 0.09 s |
| Save at the start | 1,393 bytes |
| Save at day 14, with 55 opportunities | 4,398 bytes |
| The Ruler's Desk's save at its start, for comparison | 3,818 bytes |
| Opportunities offered in the first 14 days | 55 (3.1 and `Model.py`: 56) |
| Their kinds: survey find, trader's offer of propellant, of materials, derelict, body worth claiming | 12, 10, 2, 14, 17 |
| The same, over the first 1,000 opportunities | 292, 196, 102, 186, 224 (3.1's shares: 300, 200, 100, 200, 200) |

The fortnight's mix is a small sample of the pinned stream. It is short of trader's offers of materials and long on bodies worth claiming. Over a thousand offers the mix is 3.1's to within 2.4 in a hundred.

## Tests

`CommonLogicTests` grows from 107 to 111 tests with `ValenTests`:

- the groups and bodies of D107;
- 3.1's distances, light times and the Cradle–Veil flight;
- `MakeSystem` for each kind;
- 3.1's mix and expiries, read from the tuning.

`GameLogicTests` grew from 190 to 203 tests with `FirstWeekTests`, and from 246 to 250, on main at 3bc6eeb, with the hooks':

- **The layout and the start.** The base is 0.5 AU from Hollin through the fortnight. The start is D94's on Cradle: the stores at D128's start, the seat at Cradle, holding Cradle's outpost report from the start, nothing far away, and Command's sensor.
- **The scout.** It is sighted at the seat 4 to 5 minutes after it leaves, at least a day ahead, and arrives at 10:31 on day 5 (to the hour).
- **The week-2 raid.** It has 2 points, arrives on day 11, and is sighted at least two days ahead, less ten minutes.
- **A guard ship holds against the scout.** It stays at Cradle with its point and no siege starts. Without it, the scout lays siege.
- **Defences 1 alone turn the scout back** (D135, D136): with no guard, the scout fights the walls, is destroyed, no siege starts, and Defences fall to 0.
- **The fortnight's stream.** It offers 53 to 59 opportunities in the first 14 days, each kind among them. Each arises within 90 minutes of its slot and is offered after its light from Marrow. Each expires its kind's hours after it is offered.
- **An offer opens with its light** and not before, and expires on the millisecond.
- **The mix** holds over a thousand offers, each kind within 30 of its share.
- **Every run sees the same stream,** whatever its seed.
- **Taking, declining and refusals.** A derelict and a claim pay and give; a survey find with no Lab is taken and does nothing, and a trader's offer pays nothing when it lands. A decline is final, and refusals are given for an answer to an offer not open, for one that does not exist and for a seat that is not the stream's.
- **Catch-up.** A week played to day 12 with a guard, answering at 08:00 and 20:00, gives the same state hash and the same stream straight through as with eight saves and loads. The loads fall while an offer is on its way, at the scout's sighting and arrival, and at the raid's sighting.
- **The save round trip** is to the same bytes in Valen, and a save cut short is refused.
- **A trader's offer, taken,** sends a trader's ship from Veil to Cradle with the offer's goods, docking 3 h 33 later, within a minute (D139). Nothing changes hands when the taking lands; at docking the stores lose its six materials and gain its four propellant against a run that declined it, and the ship flies home and is gone.
- **A survey find, taken,** moves the item under way 2 hours sooner, to the millisecond, and the next item starts then; with half an hour left, the item is done the moment the taking lands; with nothing under way, the find does nothing.
- **The hooks across saves.** A run that takes a find and a trader's offer gives the same state hash straight through as saved and loaded right after each taking, while the find's earlier completion is pending, while the trader flies in and back, and as it docks.
- **Arden runs no stream,** and saves and loads in Arden.

`DoctrineTests`' cut of a save back to format 8 takes off the stream's byte as well.

## Extended: the seat's view of the stream

Written with the opportunities on the rail (D120) and the trade as news (D140), on 7 December 2026. The stream above ran in the truth alone. The seat could not see an offer, and answered through `Universe::AnswerOpportunity`, which no client reaches. This section gives the seat a view of the stream, and an answer by order.

**The seat hears of each offer through a message, `OpportunityReport` (message kind 13).** The report carries:
- the stream's index of the offer, and the region that carries out a taking;
- the offer as the stream holds it: its kind, state, origin and moments;
- for a trader's offer whose ship has docked, the trade: when the ship docked, and the goods it brought and took. If the stores could not pay, it says nothing changed hands.

The stream sends a report at each change:
- **Known at the seat as it happens:** the offer opens there when its light arrives; it is answered there; it expires there. These reports come from the seat's own place.
- **Known when the light from the region gets there:** what the region made of a taking, Taken or Lapsed.
- **D140, the trade:** for a trader's offer, its trade when the ship docks, sent from where the ship docked. `OpportunityOffer::trader` keeps which trader's ship the offer called, so the dock can find the offer.

**The seat keeps the report that says the most.** `PlaceView` keeps one reading per offer. A report replaces the one held only if it says more, by `OpportunityReport::Progress`, in this order:
1. offered;
2. answered or expired;
3. carried out or lapsed;
4. traded.

So a report sent before another but arriving after it changes nothing. A test plays every order of arrival of an offer's four reports.

**The answer is an order, and only the transport (the owner's choice (a), 7 December 2026).** `OrderKind::TakeOpportunity` (15) and `DeclineOpportunity` (16) carry the offer's index to the stream's region. `Universe::Submit` hands them to the stream's own `Answer` at once, so D120's rules hold as they were:
- **Expiry is judged at the seat.** The seat decides when it sends, and an offer cannot expire while its answer is on its way.
- **Refused at the seat, nothing is sent.** That covers an offer not open, answered already or expired, an order to any region but the stream's, and an order that cannot be drafted.
- **A taking still lands as the stream's own event.** That event is scheduled before the order is sent. Both cross the same light, from the seat's place to the region, by the same `ArrivalAtReceiver`, so they land in the same millisecond, and the stream's event fires first.
- **The order's result reports the stream's outcome.** When the governor takes the order in hand, the stream has already carried the taking out or lapsed it. The governor reports the order lapsed exactly when the offer did.
- **A decline** has nothing to carry out, and its order is done when it lands.

**On the rail, an open offer is a decision whose decide-by is its expiry.** D92's rail has decisions, news and what is due; it has no place for "Worth a look" (Archive/Interface.md 5's sixth group). An offer must be seen while it is open, so it is shown as a decision:
- its card reads "Expires Tue 17:18" where a decision's reads "Decide by";
- its card opens an offer sheet with what it gives and costs, how it is paid, and Take or Decline.

This was chosen here, not decided by the owner: an open offer could sit in a section of its own instead. The owner confirmed it on 7 December 2026 (D170).

**What comes of an offer is news:**
- a taking carried out, or lapsed and why;
- for a trader's offer, the trade when the ship docks (D140), with what changed hands.

A declined or expired offer simply leaves the rail.

**Universe format 12 is extended in place once more** (ADR-006, "the seat's view of the opportunities"). Format 13 is stage B's (D142). A format-12 save from before is refused and set aside, never written over.

## What it forecloses

- **A run in a system the build does not know.** A save names its system, and the loader builds it from code, not from the save. A new system is a new `SystemKind`.
- **Half points of strength in stage A** (D134).
- **Opportunities from more than one origin,** for now. The stream keeps one origin, and each record keeps its own, so a later stage can vary it without a new format.
- **Loading a format-12 save from before this change.** Format 12 has not left the repository, so it is extended in place. A later PR moves the number when it lands (ADR-006).
- **An answer judged where it lands.** An offer is answered at the seat, by D120's rules; the order only carries the answer. A rule that judged expiry at the region would be a change to D120.
