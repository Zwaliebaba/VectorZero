# ADR-031 — Research and the Lab

Status: accepted, 7 December 2026. Written with SA.2 of stage A (`MvpPlan.md` 2.1, D124).

## Context

Stage A needs research: the Lab and the tree of D108, a queue beside the build queue, and the first items, which unlock the settler, the guard ship, Deep array and Dug-in defences. The decisions are the owner's:

- every item is an unlock, never a percentage (D88);
- research happens at home, in a Lab module, with its queue set by hand there (D89);
- there is no research until a Lab stands (D106);
- four short branches, the player choosing the order, and a higher Lab opening a branch's later items (D108);
- research ends when the tree is done (D109);
- the charter can be researched by the end of week 1 (D96).

The figures are `Overhaul.md` 3.1's, which are provisional and tuned on G0; the model that produced them is `Tools/OverhaulTuning/Model.py`. The rules of ADR-005 and ADR-006 hold, as they do for the outpost (ADR-029): state changes only inside events and is integers, and everything held is saved.

## Decision

### Where the state lives

- **`CommonLogic/ResearchTree.h`** holds what the tree is: `ResearchItem`, the thirteen items of 3.1, numbered branch by branch in the order of 3.1's table (Reach, Sight, Drive, Guard); the branches; and the functions that read 3.1's tables. These are an item's branch and tier, the item before it in its branch, the Lab level that opens its tier, its cost and time, what cancelling it gives back, and which module levels wait on which item. It also holds `ResearchRefusal` and `ResearchCancelRefusal`. Nothing in it holds state, so the client half can read the same rules when SA.5 shows them.
- **`CommonLogic/Tuning.h`** holds the figures in a section of their own: the four tiers, the charter, the queue's two slots, the day by which a rushed charter must be ready (`CHARTER_RUSHED_BY_DAY`, 7), and the levels of the Array and the Shipyard that wait on research. Every one is commented provisional.
- **`GameLogic/Research.h`** is the state of one empire: a flag for each item, and the Lab's queue. It keeps the rules that need nothing else.
- **`GameLogic::Universe`** keeps one `Research` for each empire that has ordered an item, in the order first ordered. It finds the empire's Lab, pays for items, fires their completions and answers what is unlocked.

### The Lab, at home

- **An empire's home outpost** is the first outpost at one of its settlements of the Home kind. Its Lab is the empire's Lab, and its region's stores pay for research. `Universe::HomeOutpostOf` and `LabLevelOf` give them.
- **A Lab stands only at home** (D89; 3.1's "Cradle only"). A Lab ordered elsewhere is refused with the new reason `BuildRefusal::NotAtHome`. SA.1 did not check this; nothing before SA.2 needed it.
- **No Lab, no research** (D106). With the Lab at level 0, every item is refused with `ResearchRefusal::NoLab`, and an empire with no home outpost has no Lab.
- **The Lab's level opens the tiers:** Lab 1 tier 1, Lab 2 tier 2, Lab 3 tiers 3 and 4 (3.1). The level counted is the level that stands, not the one queued, as `Model.py`'s `NextResearch` counts it.

### The queue

- **One item at a time, and two in the queue:** the one under way and one that waits (`RESEARCH_QUEUE_SLOTS`; `Model.py` holds `len(self.lab) < 2`).
- **An item comes after the item before it in its branch**, which must be researched or already queued. The player chooses the order across branches (D108).
- **There is no urgent item.** `Model.py` has one, which goes ahead of what waits; with two slots, nothing that waits could be passed, so it would change nothing.
- **Timing is the build queue's.** When an item starts, its done time is fixed, `now + ResearchDuration(item)`, and event kind 24, `ResearchDone`, is scheduled for it, with the empire as subject and the item as value. When it fires, the item is researched and the next that waits starts at the same moment. A closed game catches up as any other: the queue runs forward event by event.
- **A refusal is a reason, and the first that applies is given.** `OrderResearch` returns `std::expected<void, ResearchRefusal>`. The reasons are tried in this order: no Lab, the tree is done, the item is researched, it is queued, the item before it is neither researched nor queued, the Lab is too low, the queue is full, and the goods are short. `ResearchRefusalFor` gives the same answer without acting.

### Costs and cancelling

- **An item is paid when it is ordered,** in full, from the home region's stores, and only from what they hold above their reserves (D45), as a build is.
- **Cancelling follows D126:** an item that waits gives back its whole cost, and the item under way half of it (`UNDER_WAY_REFUND_PERCENT`, the build queue's), rounded down to the tenth. What is given back goes into the home stores up to their limits; what does not fit is lost, as output past a limit is. The item under way, cancelled, has its completion taken out of the event queue, and the item that waits starts at once.
- **An item that a queued item waits on is not cancelled** (`ResearchCancelRefusal::NeededByQueued`). The player cancels the later item first. Cancelling both at once would take back something the player did not tap.

### What an item unlocks

- **An item unlocks what it names, and nothing else** (D88). `Universe::IsUnlocked(empire, item)` is the one question everything asks: the settler and the guard ship (SA.3), and the freighter, the drives, running dark, the picket buoy, the survey drone, the convoy escort, the relief standing order and the charter (stage B). Those effects are not built here; each is built by whoever builds its thing, and asks.
- **Three items gate module levels,** and the build refusals enforce them with the new reason `BuildRefusal::NotResearched`: Dug-in defences gates Defences 2 and up, Deep array gates Array 3 and 4, and Freighter gates Shipyard 3 (3.1). Defences 1 needs no research and any base may build it (D133); the levels are `Tuning.h`'s `DEFENSES_LEVEL_NEEDING_DUG_IN_DEFENSES`, `ARRAY_LEVEL_NEEDING_DEEP_ARRAY` and `SHIPYARD_LEVEL_NEEDING_FREIGHTER`. D131, Defences taking no build site, is SA.1's and is not built here. These were notes in SA.1 (ADR-029). The research gate is checked after Command's own gate and before the queue, the sites and the staff, so a player is told first what stands in the way of the module itself. `IsModuleLevelUnlocked` gives the gate alone.
- **The gates live in the shared rules** (ADR-034). `CommonLogic::RefusalFor` checks `NotResearched` and `NotAtHome` from what `CommonLogic::OutpostState` carries: `atHome`, whether the outpost stands at a settlement of the Home kind, and `researched`, a flag for each item its empire has researched. `GameLogic::Outpost::State` gives the outpost's own part; `Universe::StateOf` adds the two from the settlement and the empire's `Research`, and both `Universe::BuildRefusalAt` and the outpost report use it. The client therefore judges both gates from its report exactly as the server does, and no research report is needed for it. When an item is researched, the `Universe` sends the report of every outpost of the empire again, so a newly opened level reaches the seats.
- **A gate is checked on an order, not on a load.** An outpost added with a gated level, by a scenario or a test, is not refused; only ordering the level is.

### Research ends

Once every item is researched, every order is refused with `ResearchRefusal::TreeDone`, and `IsResearchDone` says so (D109). Tearing down the Lab to free its site is not built: SA.1 has no tear-down.

### Universe format 12, extended

Format 12 has not left the repository, so stage A extends it in place rather than counting on, as ADR-034 does (ADR-006, "Universe format 12, extended by SA.2: research", which follows ADR-034's section). The research is written after the outposts, at the end of the save: a count, then for each empire its index, a byte for each of the thirteen items, and its queue. The outpost report's state, after ADR-034's fields, adds a byte for whether the outpost is at home and a byte for each item researched.

**Measured,** with a probe built from this tree under GCC 13 at -O1, saving D94's start on Arden's Halla:

| The universe holds | Save |
|---|---|
| D94's start and no research: SA.1's save, with the 8 bytes of the empty count | 625 bytes |
| A Lab 1 built, and no research ordered | 625 bytes |
| The settler ship under way | 686 bytes |
| And the guard ship waiting | 688 bytes |
| Both researched, the queue empty | 647 bytes |

These figures were measured before ADR-034 merged, whose outpost readings add to a seat's view; they are SA.2's own additions. An empire's research with an empty queue writes 22 bytes; an item that waits adds 2, and the item under way 10 and its event. The S3.8 MVP scenario, which has no outpost and no research, saves 30,351 bytes where SA.1's saved 30,343, the 8 bytes of the empty count, and fires the same 608,080 events and sends the same 817 messages (`ScaleTests`' log line).

### The charter by the end of week 1

`ResearchTests` plays `Model.py`'s rushed order on its busy pattern: a first session at 19:00 on day 1, acting each minute for 45 minutes, then visits at 08:00 and 20:00. At each visit the player orders the Lab level that the next item of its order needs, and queues items as `Model.py`'s `NextResearch` picks them. Only the Lab is built, so this is research's own pace, with no survey finds. **Measured:** the charter is queued at 20:00 on day 3 behind Deep array, starts at 07:08 on day 4, and is ready at **07:08 on day 7**, inside week 1 (D96). The model, which builds the whole base and takes survey finds off the research, has it between 19:16 on day 6 and 07:01 on day 7 (3.1).

The test asserts only that the charter is ready by the end of `CHARTER_RUSHED_BY_DAY`, read from `Tuning.h`, and logs the time rather than pinning it. Its timing is under review: with D128's start of 100/40 the model's rushed charter lands on day 9 or 10, and D132 decides it once the model is rerun with D130 and D131. If the research costs are retuned, or the target moves, the test follows `Tuning.h`. The research costs here are 3.1's, not tuned to force day 7.

### Tests

`CommonLogicTests` grows from 107 tests to 112, with `ResearchTreeTests`' 5: the four branches of thirteen items, the Lab's tiers, the costs and times, the refund, and the three gated modules and nothing else.

`GameLogicTests` grows from 190 tests to 201, with `ResearchTests`' 11:

- no research until a Lab stands, and no Lab away from home;
- the Lab's levels opening the later tiers, and an item after the one before it;
- an item unlocking what it names and nothing else, over the whole tree, and research ending when it is done;
- one at a time and two in the queue, paid at order;
- refused when goods are short, with nothing paid;
- cancel and refund, whole and half, and the item a queued one waits on refused;
- a gated module refused until researched;
- Defences 1 never refused for research, with no Lab and nothing researched (D133);
- the queue caught up across saves, against a straight run, by state hash;
- the save round trip, refused for an item that is not one, a moved done time, an item both researched and queued, or a save cut short;
- the charter by the end of `CHARTER_RUSHED_BY_DAY`, rushed.

Two of SA.1's tests change with the layout: `OutpostTests`' and `DoctrineTests`' format checks find the count of research at the end of the save. `OutpostTests`' Defences 1 still builds, at Command 1 since D133 opened it there, as Defences 1 needs no research. Merged with D131's Defences taking no site, `OutpostTests`' upgrade of Defences given a site is refused for research rather than built, as Defences 2 needs Dug-in defences; `OutpostStateTests` shows the site ignored once it is researched.

The refund is SA.1's `UNDER_WAY_REFUND_PERCENT` (D126), shared with the build queue, and a refund goes back through SA.1's `Universe::Refund`.

## What it forecloses

- **An item that adds a percentage** (D88), or one repeated without end (D109).
- **Research away from home,** and Labs adding up across colonies (D89).
- **An urgent item** while the queue has two slots.
- **Cancelling an item and the items that wait on it together.**
- **A gate checked on load.** A save, or a scenario, can hold a gated level that was never researched.
