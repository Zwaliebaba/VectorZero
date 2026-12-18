# ADR-029 — The outpost and its build queue

Status: accepted, 7 December 2026. Written with SA.1 of stage A (`MvpPlan.md` 2.1, D124). Amended the same day for the owner's decisions D126 (a build is paid when ordered, and can be canceled) and D127 (output above a store's limit is lost in stage A), which settled three of the points this ADR first recorded as the engineering's own reading; and for the site each module stands on, which the views need (D85; ADR-030 on the views branch).

## Context

Stage A puts a base on Cradle: build sites, modules that grow a level at a time, a build queue that runs whether the game is open or not, and staff housed by a Habitat (`Game/Outpost-Modules.md` section 3, D85, D94 to D98). The figures are `Game/Outpost-Modules.md` 3.1's, which are provisional and tuned on G0; the model that produced them is `Tools/OverhaulTuning/Model.py`. Two rules from earlier engineering hold:

- state changes only inside events, and is integers (ADR-005);
- everything held is saved, and a save loads only in the format that wrote it (ADR-006).

SA.1 builds the model only. The screens are SA.5's, research is SA.2's, ships are SA.3's, and D94's layout of the home group is SA.4's.

## Decision

### Where the state lives

- **`CommonLogic/Module.h`** holds what a module is: `ModuleKind`, ten kinds in the order of 3.1's table (Command, Mine, Ice works, Depot, Habitat, Lab, Shipyard, Array, Defences, Dock), and the functions that read 3.1's tables. These are a level's step, time and cost, what each Command level gives, the staff a level needs, Habitat's staff, Mine and Ice works output, and the store limits and reserves of Command and of a Depot. It also holds `BuildRefusal`, the reasons a build is refused. Nothing in it holds state, so the client half can read the same rules when SA.5 shows them.
- **`CommonLogic/Tuning.h`** holds the figures, as `UPPER_CASE` tables with their units in their names. Every one is commented provisional (3.1, tuned on G0).
- **`GameLogic/Outpost.h`** is the state. An `Outpost` belongs to one settlement, and holds a level for each kind and the queue; it keeps the rules that need nothing else. It is called `Outpost`, not `Base` as the design says, because R2 forbids a type named `…Base`. The name is not to be confused with `SettlementKind::Outpost`, the smallest kind of settlement, which is a different thing.
- **`GameLogic::Universe`** keeps the outposts in a list, in the order they were added, and is what pays for builds, fires their completions and turns levels into effects on the region's stores. The stores are the region's materials and propellant pools (D21, D45), found with `StoreOf`.
- **`GameLogic/StartingOutpost.h`** is D94's start, for SA.4: a region on the body given, its two stores at `START_MATERIALS` and `START_PROPELLANT` (100 and 40, about two-thirds of Command's store, D128), a home settlement, and its outpost with Command, Mine and Ice works at level 1, on sites 0, 1 and 2. It does not build the Valen layout. The tests put it on Arden's Halla, because the build's star system is still Arden.

### Which site a module stands on

D85 has the player tap a site to build, and the views place each site by its index. So a module stands on the site that was tapped, and stays there.

- **The outpost holds a site for each kind,** `ModuleSites`, an index from 0 among its sites, or `NO_SITE` for a module neither built nor queued. `SiteOf(kind)` and `ModuleAt(site)` read it.
- **A new module's order carries its site.** `OrderBuild(outpost, kind, site, urgent)` and `BuildRefusalAt(outpost, kind, site)` take it as `std::optional<std::int32_t>`. The site is held from the moment the order is queued, as the site count already was.
- **An upgrade carries none and stays where it is.** Giving its own site is allowed; giving another is refused.
- **Four refusals are new,** tried after "no free site" and before "staff short": no site given for a new module (`SiteNeeded`), a site that is not one of the outpost's at its present Command level (`SiteOutOfRange`), a site a module stands on or is queued for (`SiteOccupied`), and another site given for an upgrade (`NotItsSite`).
- **Canceling a new module's build frees its site** (D126); canceling an upgrade leaves the module where it stands.
- **D94's start** puts Command on site 0, the Mine on 1 and the Ice works on 2. An outpost added with no sites given (`Desc::sites` empty) puts the modules that stand on sites 0, 1, 2 and on, in the order of `ModuleKind`, which gives the same.
- **The loader refuses** a module built or queued without a site, a site out of range, two modules on one site, and a site for a module neither built nor queued.
- **On disk**, each site is one signed byte, after the levels: format 12, changed in place before it was merged, and still the only format that loads.
- **Defences take no site (D131).** They are the base's walls, levelled like a module but never on a site. `CommonLogic::TakesSite` is false for them alone. They never count in `SitesUsed`, so "no free site" never refuses them, and a site given with their order is ignored rather than refused: whether it is free, taken or not the outpost's, and as an upgrade's site, so a tap that carries one still builds the walls. Their site stays `NO_SITE`, in the save as in memory, so format 12 is unchanged. An outpost added with no sites given puts none under Defences, and the loader refuses Defences on a site.

### How builds are timed, and caught up

- **The queue** holds at most one level of each kind (3.1). An order appends the level to the queue; an urgent one goes ahead of everything waiting, but not ahead of what is under way.
- **A crew starts** the first waiting build whenever one is free, at once, in the order of the queue. It fixes the build's done time at that moment, `now + BuildDuration(kind, level)`, and schedules event kind 23, `ModuleBuilt`, for it. Command's crews are 1, 1, 2, 2, 2 by level.
- **When the event fires,** the level is raised, its effect applied, and the next waiting build started at the same moment. A completion whose build is no longer under way changes nothing.
- **Catching up is nothing special.** A closed game is an event queue run forward to the time it is opened, as every other event is (ADR-005): each completion fires at its own time, and each starts the next. `OutpostTests` holds it: five days of the start's first orders are played straight through, and again with the universe saved and loaded at 30 minutes, 17 hours, 1 day 1 hour and 2 days, and the two hash the same.

### Costs, staffing and refusals

- **A build is paid when it is ordered (D126),** in full, from the region's stores, and only from what they hold above their reserves (D45). This is when `Model.py`'s `StartBuild` pays, and the owner decided it so that the queue never stalls overnight for want of goods: a build is never refused later for want of them. First the engineering's reading, it is now D126.
- **Sites, staff and queue slots are counted with the queue (D126).** A level ordered holds its site, its staff and its slot from the moment it is ordered, so two orders cannot both take the last site, until it is built or canceled.
- **A build can be canceled (D126).** `Universe::CancelBuild(outpost, kind)` returns `std::expected<ModuleCost, CancelRefusal>`: what was given back, or why nothing was canceled (no such outpost; no level of the kind in the queue). A build that waits gives back its whole cost; a build under way gives back `UNDER_WAY_REFUND_PERCENT`, 50, of it, rounded down to whole tenths of each good (`CommonLogic::CancelRefund`). Today's costs are whole units, so the halves are exact. The refund goes into the region's stores as far as their limits, and what does not fit is lost (D127). Canceling frees the site, the staff and the slot at once. A build under way also has its `ModuleBuilt` event taken out of the queue, found by what the event carries (the outpost, the kind and the done time, which `IsConsistent` already holds to be one event), so nothing is added to the save; its crew then starts the next build that waits, at the same moment. Rules read from Command's and Habitat's built levels, not their queued ones, so canceling a build never leaves another in the queue breaking a rule.
- **Staff** is housed by Command's staff and Habitat's (D98). A staffed module needs `(level + 1) / 2`; Command and Habitat need none.
- **A refusal is a reason, and the first that applies is given.** `OrderBuild` returns `std::expected<std::int32_t, BuildRefusal>`: the level queued, or the reason, with nothing paid or queued. The reasons are tried in this order: no such outpost, the kind is at its highest level, Command is too low to allow the kind (the Dock needs Command 2; Defences 1 needs only Command 1, D133), the level would stand more than 3 above Command, the kind is already in the queue, the queue is full, there is no free site, the staff is short, and the goods are short. `BuildRefusalAt` gives the same answer without acting, for SA.5's screens.
- **Smaller bodies.** A body's fewer sites and its Command's highest level are in the outpost's `Desc`, for Veil (2 fewer, Command 4 at most).

### What a level does

- **Mine and Ice works** make their output into the region's stores as the settlement's shares of the pools' rates, in tenths a day. They replace the settlement's shares whenever their level changes. A settlement with an outpost also uses 1 propellant a day (`OUTPOST_PROPELLANT_USE_PER_DAY`), so a store fills at the rate the model has.
- **Command's store and each Depot's** set each store's limit and reserve: Command's once in the region, and every Depot's in the region on top. The pool limit is new (below). Output past the limit is lost, and production does not pause (D127). D45's policy of spending or shipping what lies above the limit comes with convoys, in stage B. The rail's warning that a store is full is SA.6's; the model gives it `Universe::StoreIsFull(region, resource)`.
- **Command and Habitat** give what is read from their levels: sites, staff, queue slots and crews.
- **The Lab, the Shipyard, the Array, Defences and the Dock have levels and nothing else yet.** They can be built, are paid for, take sites (all but Defences, D131) and staff, and count against Command's rules, but a finished level changes nothing. Their effects come with SA.2 (research), SA.3 (ships) and the later tasks. The `ModuleBuilt` handler lists them, with a comment, so that adding one is a change in one place. Research gates (Defences 2 and up behind Dug-in defences, Defences 1 needing none by D133; Array 3 behind Deep array; Shipyard 3 behind Freighter) are not enforced, and come with SA.2.
- **Orders act directly at the outpost,** at the universe's present. The seat's path to its outpost, over light delay or not, comes with SA.5.

### The pool limit, and universe format 12

A pool now has a limit, in tenths, beyond which it does not grow. Its amount at any moment is `clamp(amount + floor(rate × elapsed / day), 0, limit)`, so the closed form ADR-005 relies on still holds, and nothing needs an event to stop a store at its limit. Setting the limit rebases the pool, as every rate change does. A pool with no outpost behind it has no limit (`NO_LIMIT_TENTHS`), so nothing that was built before behaves differently: every test of the earlier stages passes, with only `DoctrineTests`' format check taught the new layout, and the S3.8 MVP scenario fires the same 608,080 events and sends the same 817 messages.

The universe format moves from 11 to **12**, and only 12 loads (ADR-006, "Universe format 12"). Format 12:

- writes each pool's limit, as an i64, after the time it was last rebased;
- appends the outposts at the end of the layout, after the buy-off tallies.

**Measured,** with a probe built from this tree under GCC 13 at -O1, saving a universe with Arden and one region:

| The universe holds | Save |
|---|---|
| A region, its two stores and a home settlement, and no outpost | 513 bytes |
| The same, made by `AddStartingOutpost`, so with its outpost | 617 bytes |
| And the Depot ordered, so one build under way and its event | 660 bytes |
| And the Habitat ordered too, so a build waiting | 666 bytes |

An outpost with an empty queue writes 68 bytes, ten of them its sites; a waiting build adds 6, and a build under way 14 and its event. The S3.8 MVP scenario's save grows from 30,287 bytes to 30,343, 8 bytes for each of its 7 pools, and its 14 days run in 1.87 s where they ran in 1.96 s (`ScaleTests`' log line, one run each, before and after; the difference is noise).

### Tests

`CommonLogicTests` grows from 96 tests to 108:

- `ModuleTests`, 9 tests: build times, costs, what a canceled build gives back, highest levels, staffing, Command's rules, the kind that needs Command 2, the kind that takes no site, and the tables of the Mine, Ice works, Habitat and Depot.
- `PoolTests`, 3 more: the limit, a full pool rebased, and a save with a limit, refused when its amount is over it.

`GameLogicTests` grows from 169 tests to 194, with `OutpostTests`' 25. They cover:

- D94's start, its modules on sites 0, 1 and 2;
- a build landing on the site tapped, kept across a save and by an upgrade;
- a site refused when none is given, when it is taken or queued for, or when it is out of range, on Cradle and at an outpost a settler founded;
- canceling a new module's build freeing its site, and an upgrade's keeping it;
- a module built in its time;
- an urgent build going ahead of what waits, and a new module needing a free site;
- small steps of the clock giving the same outpost as one leap;
- the queue caught up across saves, against a straight run, with new modules on sites tapped, and again with a build under way and a waiting one canceled and ordered again, the game closed between each cancel and the next order;
- a waiting build canceled for its whole cost, freeing its site, staff and slot; one under way canceled for half, its completion gone from the queue and from the save, and the next build taking its crew at once;
- a full store readable from the model, and a refund stopping at the store's limit;
- staffing refused past the cap;
- Defences on no site (D131): built with every site taken, a site given with them ignored, none freed when they are canceled, none in the save, and an outpost with Defences on a site refused;
- Defences 1 built at Command 1 (D133), and the Dock waiting for Command 2;
- queue slots and crews;
- the levels-above-Command rule;
- refusal when goods are short;
- output reaching the stores;
- the Depot's limit and reserve;
- the save round trip, refused when the format is 11, when a build's done time is moved, when a module's site is moved onto another's, or when the save is cut short.

## What it forecloses

- **Paying for a build when a crew starts it** (set aside by D126). A cost is taken when the build is ordered, and a build that waits never stalls for want of goods.
- **Pausing production when a store is full** (set aside by D127).
- **More than one level of a kind in the queue,** and more than one outpost per settlement.
- **Loading a format-11 save.** As ADR-006 already says, a save from another format is refused, not converted.
- **A type named `Base`** for the design's base. The code says `Outpost`; the design may go on saying base.
