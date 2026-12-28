# ADR-032 — Ships, surveys and founding

> **Note (D198, 8 December 2026).** The module this record calls Defences, and the base's walls, is the Shield on screen now. Only the text changed: `ModuleKind::Defenses`, the `walls` fields and the save keep their names.

Status: accepted, 7 December 2026. Written with SA.3 of stage A (`MvpPlan.md` 2.1).

## Context

SA.1 (ADR-029) gave the base its modules and a build queue. Three of the modules then did nothing: the Shipyard, Defences and the Dock. SA.3 gives them their effects (`Game/Outpost-Modules.md` section 3, D90, D97, D125, D126, D127, D130, D131, D135, D136):

- the Shipyard builds the survey ship, the settler and the guard ship;
- the Dock gives berths;
- Defences dig in the base's guard;
- the survey ship's report comes home at light speed;
- a settler founds a settlement in the home bound group, which shares the home region's stores;
- a trader's ship calls with goods.

The figures are 3.1's. They are provisional and tuned on G0, and are copied from `Tools/OverhaulTuning/Tables.py`.

Four rules from earlier engineering hold:

- state is integers and changes only inside events (ADR-005);
- the flight rules are S1.3's (`PlanFlight`, at a thrust in thousandths of a g);
- the fight rules are section 13's (`EffectivePoints`, `Fight`);
- everything held is saved (ADR-006).

SA.2 (research) and SA.4 (the Valen layout, finds and offers) are built beside SA.3, so SA.3 leaves a marked hook for each and takes nothing of theirs.

## Decision

### Where the state lives

- **`CommonLogic/ShipKind.h`** holds the rules of a ship, and nothing in it holds state:
  - `ShipKind`: the survey ship, settler, guard ship and trader, in that order;
  - the refusals: `ShipRefusal`, `SendRefusal` and `ShipCancelRefusal`;
  - `ShipErrand`;
  - functions that read 3.1's tables: the Shipyard level, cost, build time, strength and thrust of each kind;
  - `ShipCancelRefund`;
  - `Berths`.
- **`CommonLogic/Tuning.h`** gains a section of SA.3's own, appended after SA.1's:
  - `SURVEY_SHIP`, `SETTLER_SHIP` and `GUARD_SHIP`;
  - `SHIPYARD_QUEUE_SLOTS`;
  - `COMMAND_BERTHS` and `DOCK_BERTHS`;
  - `DEFENSES_DUG_IN_POINTS`;
  - `TRADER_SHIP_THRUST_MILLI_G`.
- **`GameLogic/Ship.h`** is the state:
  - a `Ship`: its kind, empire, outpost, the body it is at or left, its flight, state and errand, its founding's end, its force when it is a guard ship, and a trader's origin and goods;
  - a `Shipyard`, which is a queue of `ShipOrder`s;
  - a `SurveyRecord`.
- **`GameLogic::Universe`** keeps one Shipyard for each outpost, in the outposts' order, plus the ships and the surveys in the order they were made. It pays for ships, fires their events and turns them into settlements and fights. The calls are added beside SA.1's; none of SA.1's was restructured.

### The Shipyard and its queue

- **A ship is paid at order,** as a module is (ADR-029). The cost is taken from the region's stores above their reserves (D45), or the order is refused with nothing taken.
- **Refusals.** An order is refused:
  - when the kind needs a higher Shipyard level than the outpost has;
  - when the queue is full (`SHIPYARD_QUEUE_SLOTS`, 2);
  - when no berth is free;
  - when the goods are short.
- **One at a time.** The Shipyard builds its ships in the order they were ordered, each in its time. `ShipBuilt` fires at the end of each build.
- **Canceling** follows D126, through SA.1's `UNDER_WAY_REFUND_PERCENT`:
  - an order that waits gives back its whole cost;
  - one under way gives back half, rounded down to the tenth;
  - the refund goes into the stores up to their limits, and what does not fit is lost (D127);
  - the next order starts at once.
- **Berths (D97).** A base has `COMMAND_BERTHS` (2) with Command, and its Dock's level adds `DOCK_BERTHS`. Every ship of the outpost that is not lost counts against them, wherever it is, and so does every order in its Shipyard's queue.
- **Research (SA.2).** The settler needs the Settler ship item and the guard ship the Guard ship item (D108); the survey ship needs none, and the trader's ship is not built. `ResearchNeededFor(ShipKind)` in the shared rules says which, and `Universe::IsShipUnlocked(empire, kind)` asks the empire's research. A Shipyard refuses a locked kind with `ShipRefusal::NotResearched`, checked before its level. `Universe::AddResearched(empire, item)` marks an item researched without the Lab, as `AddOutpost` gives levels, for a scenario's start or a test.

### The ships

- **Ships fly on S1.3's flight rules.** A ship is sent from its body with `SendShip`, at its kind's thrust (`PlanFlight`, `2√(d/a)`), and the flight's propellant is taken from its base's region. `ShipArrives` fires when it lands.
- **The guard ship is a World force of 1 point** (section 13). It is added with `AddForce` and given a command, and it flies by `World::Dispatch`, so it fights on the existing rules. It stays its own force; it does not merge into others.
- **Defences** set the dug-in points of their settlement's guard. A level gives `DEFENSES_DUG_IN_POINTS` (1 to 5), and `FightSide` carries them to `EffectivePoints`. They are read from the module level alone, never from a site (D131). Level 1 is section 13's `DUG_IN_POINTS`. An outpost without Defences has none, while Arden's settlements, which have no outpost, keep their one.
- **The walls (D135).** A base's Defences defend it with their dug-in points even when no ship stands there. When a hostile force arrives at a base whose Defences give dug-in points, and no force of the base's own stood outside its walls, the walls are a defender of their dug-in points, dug in and there first:
  - the raider decides first, at its accepted odds, by section 13's `Accepts`: at the default 3:2 a 1-point raider fights Defences 1 and refuses Defences 2, as `Game/Stage-A.md`'s model run of D135 has it;
  - if it accepts, section 13's `Fight` is fought with the walls as the first side, of their dug-in points, and the raider as the second;
  - if the walls hold, the raider takes its losses and withdraws; if they lose, nothing stands outside the walls, and the base is besieged as before;
  - with a guard there, nothing changes: the guard counts its points and the walls' dug-in points together, as above.
- **What the walls lose (D136).** A fight at the walls costs the base Defences levels. Each dug-in point the walls lose in a fight takes the Defences level down until its dug-in points equal what is left; the levels are rebuilt at their normal cost and time. A 1-point scout against Defences 1 is not decisive: each side loses half the other's points, at least 1, so the scout is destroyed, the walls hold, and Defences fall to level 0.
  - **Alone,** the walls lose what section 13's `Fight` takes from their side: their dug-in points less what it leaves them.
  - **With a guard,** the losses fall on the guard's ships first and then on the walls. `FightResult` carries `firstLoss` and `secondLoss`, what each side was dealt before its strength ran out, and what the guard's ships cannot take comes off the walls. A guard that loses decisively loses everything it counted, its walls' points with it. That the ships go first is a guess (below).
  - **When the last guard falls (D443, 28 December 2026).** `FightSide::walled` marks dug-in points that are a base's walls. `Fight` then deals that side's losses from its ships and walls together, and counts what its walls have left after the ships are gone, where before both stopped with the ships. Arden's dug-in point is not walled, so section 13's rule there is unchanged. Measured over guards 0 to 8, walls 0 to 5, raids 1 to 12 and every throw of the die, on a Linux g++ build: no guard more makes a raid likelier to besiege the base, and `Foresee` agrees with the fight in every case. `TemperamentPresetTests::AGuardNeverWeakensTheWallsAndTheOutlookIsTheFights` holds both. Letting the walls stand but deal nothing beside a guard was tried first and left 3 cases worse and 33 forecasts wrong for each of the odds evens, three to two and two to one.
  - **How it is applied.** `World::Engage` lowers the settlement's dug-in points at once, so a second enemy in the same engagement meets what is left, and records a `WallLoss`. The Universe takes them with `World::TakeWallLosses` inside the event that made them, as it takes `TakeEngaged`, and `Universe::LowerDefenses` lowers the outpost's level with `Outpost::Lower`, sets its dug-in points again from it, and reports the outpost to its seats, as ADR-034 has it for any change to an outpost. A wall loss is never saved: the level it changed is, and the dug-in points are derived from the level on load as before. It needs no event kind.
  - **A Defences build in the queue** when the level drops, waiting or under way, is canceled as D126 cancels one, with `CancelBuild`'s refund (its whole cost while it waits, `UNDER_WAY_REFUND_PERCENT` once under way). The queue's rule that a build is the next level of what stands holds without exception, and the player orders the next level again, at its cost and time.
  - **Level 0** is a module not built, as everywhere in an outpost: its staff are freed. Defences take no site (D131), so there is none to free, and level 1 is ordered again with no site, at level 1's cost and time; it needs only Command 1 (D133). A base at Defences 0 stays walled, with walls of no points, which do not fight.
  - **Breached while besieged.** Walls the raider has beaten stay breached while the siege lasts: they keep the level the fight left them, a second raider arriving at the besieged base does not fight them and takes nothing more from them, and the siege, its fall and a sack take no level. Once the siege ends, they defend again at the level they kept.

  Only a base has walls: `Settlement::walled` is set with its dug-in points, by the Universe, and like them it is not saved. Arden's settlements without an outpost keep section 13's rule, where a dug-in point adds only to a guard, and they never lose it (D136).
- **The survey ship** surveys the body it lands on, on the survey errand. The survey is recorded, and a `SurveyReport` (the body, when it was surveyed and who has settled it) leaves for each seat of the empire. It leaves by `World::Tell` from the body's position, so it arrives after its light delay. A seat's `PlaceView` keeps the latest report of each body.
- **The SA.4 hook.** When the first seat hears a report, `Universe::SurveyHeard` is called. That is the hook for SA.4, headed THE HOOK FOR SA.4: what a find yields starts there, and SA.3 only records when the report was heard.

### Founding (D90)

- **A settler founds a settlement** on a body of its base's bound group. Founding outside the home group is refused with `SendRefusal::OutsideHomeGroup`, because that needs the charter, which is stage B's. Founding where a settlement already stands is refused with `SendRefusal::Settled`.
- **The settler lands and founds** for `FOUND_BUILD_DAYS` (two days). `FoundingDone` fires at the end, and the settler is gone.
- **The new settlement** is a `SettlementKind::Outpost` in its base's region, so it shares the region's stores (D21). Its outpost has Command 1, `OUTPOST_FEWER_SITES` fewer sites and `OUTPOST_COMMAND_HIGHEST_LEVEL` as its highest Command level. On Veil that is 4 sites and Command 4.

### The trader's ship (D125)

- **`Universe::DispatchTrader(outpost, from, goods)`** is the call SA.4 makes when an offer is taken. A trader's ship leaves `from` at `TRADER_SHIP_THRUST_MILLI_G` for the outpost's body.
- **When it docks,** it delivers what it brings, up to the stores' limits, and takes what it buys, if the stores hold it above their reserves. If they do not, nothing changes hands. Then it flies back to `from` and is gone. It holds no berth.
- **Where it comes from** is SA.4's to say: from the home bound group, so that it docks within hours (D139, ADR-033).

### The trader's ship on the map: the plan for SA.8 (D140)

D125 says the trader's ship is visible on the map. D140 puts that with SA.8's map work, and not before: until then the ship is seen by no sensor and no seat, and a trade reaches the rail as news when the ship docks (the rail is SA.6's; the seat today hears the trade only as its stores' change, in the outpost report). Making the ship a contact is more than a small change to the sensors, so it was not done with the hooks. What it takes, as found then:

- **Sensors see forces, and only forces.** `World::Sweep` walks the World's forces and skips the sensor's own empire. A contact is a `ForceId` all the way through: `TrackReport::contact`, the sensor's sightings, `PlaceView`'s tracks and identifications, a far region's summary, and GameApp's map marks. The trader's ship is a `Ship` of the Universe, which the World does not know, and it is of the player's own empire, which a sensor skips.
- **Either it becomes a force of a neutral trader empire,** which the sensors then see at their light delay by the rules that exist. A force of 0 points is a destroyed one: `World::Dispatch` refuses it, its arrival is ignored, and the loader expects no arrival for it. So it would have a point, and with it a strength band like a raider's, unless the band is told apart; it must be hostile to no one, so it never fights; and the ship's docking must hang on the force's arrival rather than its own.
- **Or a contact gets a second kind,** a ship beside a force: `TrackReport` names which, the sweep walks the Universe's trader ships as well, and `PlaceView` and the map key tracks by both. That changes the message and the save, and needs its section in ADR-006.
- **Either way the Governor changes.** It treats every contact it cannot name as a threat: an unknown contact inbound raises `UnknownContactInbound`, and with it a settlement threatened and the standing answers. And it adds every inbound track's band to the enemy's strength when it weighs sending its reserve, named or not. A trader inbound to Cradle would raise the alarm and weigh against the guard. So the region and the seat must know the trader for what it is, as a shadow's identification names a contact, from the moment it is called, and the strength the Governor weighs must count only contacts that may be hostile.
- **The map** draws it as a trader, not a raider: the client needs the kind of contact, or its identification, to mark it.

The choice between a neutral force and a second kind of contact is SA.8's, with its ADR. *Done since: SA.8 chose the neutral force (ADR-037, "The trader's ship as a contact").*

### Events and the save

- **Event kinds** 26 `ShipBuilt`, 27 `ShipArrives` and 28 `FoundingDone`. 24 is SA.2's `ResearchDone`, 25 is unused, 29 to 31 are free, and `EVENT_KIND_COUNT` is 36, after SA.4's 32 to 35. The run recorder records and describes all three.
- **Message kind** 12 is `SurveyReport`. It was 11 on this branch; ADR-034's `OutpostReport` reached main first and holds 11, so `SurveyReport` follows it in `MessageKind` and in `MessagePayload`. A view's survey readings are saved after its outpost readings.
- **The save:** universe format 12 is extended, not counted on. The layout is ADR-006's "Universe format 12, as SA.3 extends it", which says how to renumber it if format 12 has left the repository. A ship's flight is saved as what planned it and planned again on load. A settlement's dug-in points are not saved: they are derived from Defences, and set again on load. SA.3's Shipyards, ships and surveys come after the outposts and before each empire's research, which ends the save.

**Measured** before SA.2's research was merged, so without its count at the end, with a probe built from this tree under GCC 13 at -O1, after the merge of SA.1's latest. It saves Arden with a region, its two stores, a home settlement with a seat, and an outpost at Command 2, Shipyard 2, Dock 1, Mine 1 and Ice works 1:

| The universe holds | Save |
|---|---|
| The outpost, and no ship | 758 bytes |
| A survey ship ordered, so a ship under way and its event | 805 bytes |
| And a settler ordered, so one waiting | 807 bytes |
| The survey ship built and docked, the settler under way | 853 bytes |
| The survey ship flying to Brask | 896 bytes |
| Brask surveyed, and the report heard | 898 bytes |
| And a trader's ship flying | 989 bytes |

The same universe without SA.3 measured 700 bytes against 748 with it, before the merge. The 48 bytes are each of the two places' survey count, and the counts of the Shipyards, the one Shipyard's queue, the ships and the surveys, at 8 bytes each.

### Tests

`CommonLogicTests` grows from 128 tests to 132, on main at 3f03ffe, with `ShipKindTests`' 4:

- the ship tables;
- canceling refunds;
- berths and dug-in points;
- a view keeping the latest survey of each body, saved and read back.

`GameLogicTests` grows from 227 tests to 246, on main at 3f03ffe, with `ShipTests`' 19:

- each ship built in its time;
- refusals without the Shipyard level, without the research the kind needs, without a free berth, and when goods are short;
- canceling;
- Cradle to Veil in 3 h 33 at 1 g and 6 h 29 at 0.3 g, within a minute;
- the survey report arriving after its light delay;
- founding on Veil taking two days and sharing the pool;
- founding outside the home group refused;
- Defences adding to a fight at the outpost;
- the walls alone (D135): Defences 1 turn back a 1-point raider, which fights and loses its point; Defences 2 make it refuse and go home whole; with no Defences and no guard the base is besieged; a raid stronger than the walls besieges it, and takes Defences to 0; a settlement with no base is besieged as before;
- what the walls lose (D136): a scout against Defences 1 leaves Defences 0, the sites used unchanged, and level 1 orderable again with no site; Defences 2 make it refuse, and lose no level; a 2-point raid against Defences 3 alone leaves the level that section 13's fight, at the test's first die, leaves the walls; with a guard and the walls, the guard's ship is lost first, and against 4 points the walls lose one level; a Defences build under way when the level drops is canceled; a save and reload before and after a loss gives the same state hash, and the dug-in points of the lowered level; Arden's settlements without an outpost keep their one dug-in point through a guard's fight;
- the trader docking, and the goods changing hands;
- catch-up across save and reload, at five moments, giving the same state hash as a straight run.

The tests' layout is Arden's, kept in the test file and out of production code, because the build's star system is still Arden:

- Halla stands for Cradle;
- Brask, 400,000 km away, for Veil;
- Tuve is the third body of the home group;
- Vesper Works is a far body, outside the group.

`OutpostTests`' save test reaches its fields from the end of the save, so it skips SA.3's 32 bytes after the outposts and SA.2's research count after them. `DoctrineTests`' cut of a save before its research count skips SA.3's three counts too. `ShipTests` gives its empire both ship items of research, and one test orders without them. `FirstWeekTests`' guard ship against the scout now stands behind Defences 1, which it orders at the start: under D135 the dug-in points are Defences', none at level 0, so a lone guard at a base with no Defences counts 1 and the scout would fight it.

### Guesses, to be settled by the owner or a later task

- **Trader thrust.** The trader's ship flies at 1 g. 3.1 gives no figure.
- **Ships without strength** are charged the flight's propellant as one point of strength.
- **Berths away from home.** Berths count ships away from home as well as docked ones. The model counts only docked ships.
- **The guard ship's cost** is D130's provisional 30 materials and no propellant, until the model is rerun.
- **What the seat is not told.** The seat gets no position readings of its ships, and no message when a founding ends. The trader's ship is not visible to sensors or seats, although D125 says it is visible on the map; that comes with SA.8 (D140), by the plan above.
- **What the walls lose (D136).** D136 sets the rule, a level of Defences for each dug-in point the walls lose; what is guessed is how it meets the rest:
  - when a guard and the walls fight together, the losses fall on the guard's ships first and then on the walls;
  - a Defences build in the queue when the level drops is canceled with D126's refund, not carried on to a lower level. `Game/Outpost-Modules.md`'s model guesses the other way: it lets a build under way carry on and raise the walls one level from where they now stand. The two differ only when a Defences build is under way at a fight. The game's rule stands, and the model is not rerun: its figures for that case are off by the rebuild time, as `Game/Outpost-Modules.md` 3.1 notes;
  - breached walls take no more losses while the siege lasts, and the siege, its fall and a sack take no level.

  From D135, unchanged: the walls fight only the force that arrived, and only when no guard of the base's own stood outside them; a guard that went inside the walls rather than fight leaves the walls to fight alone.
- **Survey report.** A `SurveyReport` carries only the body, when and by whom it is settled. What a survey finds is SA.4's.
- **Where a ship order's refusals live.** ADR-034 moved the rules of a module's build into `CommonLogic/OutpostState.h`, so that the client asks the same `RefusalFor` as the server. A ship order's refusals (`ShipRefusal`, from `Universe::ShipRefusalAt`) and a send's (`SendRefusal`) belong there by the same argument, once the seat orders ships. They stay in the Universe for now: SA.3 has no seat path for ships, and moving them is left to the task that adds one.

## What it forecloses

- **More than one Shipyard queue for each outpost,** or a Shipyard building two ships at once.
- **Founding outside the home bound group** before stage B's charter.
- **A trader's ship that waits for goods.** It trades at docking or not at all.
- **Loading a save of SA.1's format 12** into this build, or the reverse. The layout differs, and a save is refused, not converted.
- **ADR-029's statement** that the Shipyard, Defences and the Dock "have levels and nothing else yet" no longer holds for these three. This ADR supersedes it there; the Lab and the Array are unchanged.
