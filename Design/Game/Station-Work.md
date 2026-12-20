# Vector:Zero: Station Work

**Status.** Four decisions stand on this page, D372, D373, D374 and D375, taken by the owner on 20 December 2026. Everything under **Proposed** is the leader's and is no rule until the owner takes it, and a reading stays a reading until the owner confirms it. Nothing here is built. Its build is items C-55, C-56 and C-57 of [the plan](../Plan.md), and no figure on this page is measured. Sections 2 to 4 were written again on 20 December 2026, on the owner's word that the work must have depth (section 2).

## 1. What is decided

**Decided (D372). The home station is worked by hand.** When the player is connected there is work to do at the station. A visit mixes real choices with tending: the lighter acts that put the station in order again.

**Why.** The owner's words of 20 December 2026, after playing: "there is not a lot you can do when you are connected. You build two things, look at the station and wait for 15 minutes or more", and "slow means 2 or 3 clicks and wait". The owner set it beside Whiteout Survival, where a player is not connected all the time and, when connected, is "really working for 15 minutes doing 20 or more actions to get everything in order again". The owner's examples, given as examples: maintain the station, check the mining, scan the area for enemies, produce items, and think about what to research next.

**The build agrees with the feeling.** A thin visit is what was tuned for. The model's normal player meets 2.0 to 2.4 decisions a visit in weeks 1 and 2 (`Game/Outpost-Modules.md` 3.1), and Command 1 has one crew and two queue slots.

**What it trades, and what the trade buys (D33).** The fifth statement keeps a rule only if it creates a decision, and tending is not always a decision. The trade is made for the home station alone. It buys a visit with a body: something for the hands between the choices.

**Set aside:** more decisions and no tending; and tending alone.

**Decided (D373). An untended station runs worse.** A module the player has not tended loses output until the player returns.

**Why.** The owner's choice between three. The other two were work that waits without loss, which the leader recommended, and work that waits and is then cleared by a standing rule.

**What it trades, and what the trade buys (D33).** The fourth statement says that being at the screen buys nothing a standing order could not have bought, and D80 held that one as hard. Here being at the screen buys output. D121's "attendance does not pay" goes with it. It buys a reason for the work: tending that changes nothing is decoration.

**A reading, in D373.** Four bounds the owner's answer did not settle:

- **It never asks for the night.** A tended module stays whole for half a day. Two visits a day keep the station at its best and more visits buy nothing, so D121's "two visits a day is enough" still stands.
- **It has a floor, and nothing breaks.** A module never stops, nothing stored is lost, and tending restores it at once.
- **The station is never easier to sack.** The Shield and the Array's reach do not run down. Stage B's one loss already falls on absence (`Game/After-Stage-B.md`, section 4), and this must not add a second.
- **It is the home station's alone.** A colony is its governor's, so the visit does not grow with the empire, as D10 asks.

**Decided (D374). A normal visit is about 15 minutes and about 20 actions, twice a day.** It was 5 to 10 minutes, a few times a day (D10), and D80 held that as hard.

**What it leaves open.** G0 reads a median visit of over 10 minutes on day 4 as a fault (D116). That line no longer fits, and what replaces it is in section 6.

**Decided (D375). Station work goes into the build before the cut.** The cut, C-13, waits for it.

**Why.** The owner's choice between three. The others were the design now and the build after G1B, and one part alone, the looks, before the cut.

**What it costs.** Station work changes the rules and the save, so SB.2's fixture is written after it and the pacing tables are tuned again. **A reading:** what the owner played before this decision was on a build without station work, so by D237 it is not the gates' run.

## 2. The rule that holds it together

**Proposed, on the owner's word of 20 December 2026:** "Just tapping is one thing, but it should also give some depth." The owner's example is planetary industry in EVE Online: the surface is scanned, the right spot is found for a mine, the mine is set to run long for less an hour or short for more, and the player sees what their level lets them build.

**One rule carries it. Every working module runs what the player set, and idles when that ends.** The Lab and the Shipyard already work so: each has a queue of two, and an empty one makes nothing. The Array's pointing lasts a day in the core (`CommonLogic/Tuning.h`, `POINTED_ARRAY_HOURS`). The Mine and the Ice works gain a run of their own (section 3). So "untended" (D373) means "its run has ended", and the station needs no run-down of its own.

**Why this and not a run-down.** A run is set in advance, and its length is the player's choice: a player who will be away two days sets a long run, and takes less an hour for it. That is intent before events (the second statement) and a shown risk (D11), where a module that decays by a clock is neither.

Four tests for any act of station work:

1. **It is done by hand, at the station or on the ground below it.** No list of chores stands beside them.
2. **It follows the world's clock, not the count of visits.** Twelve hours bring the same work whether the player came once or four times in them.
3. **It hands over no goods.** Nothing piles up to be collected.
4. **It never makes the player wait in the sitting.** An act is a tap or a choice, and is done.

**What is taken from EVE, and what is not.** Taken: the scan, the spot, the run's length, a ground that thins where it is worked, and a level that says what can be built. Not taken: a run shorter than half a day, which pays whoever resets most often; the chains of goods, which are a third good (section 3); and links and routes, which this game's convoys already are.

## 3. The work

**Proposed.** Three places of work.

### The ground

The Mine and the Ice works stand on the surface below the station (D296). The surface is a number of **fields**, and each holds ore and ice at a richness of its own.

| Act | What the player does | What it decides |
|---|---|---|
| Prospect | Spends a look on a field, and gets a reading of its ore and its ice | Where the works should stand. A reading carries its age, as every fact does (the third statement): a worked field thins after the reading was taken |
| Place the works | Moves a Mine's or an Ice works' works to a field. They stand idle while they move | Richness against the hours lost in moving |
| Set the run | Gives the works a run, from half a day to a week | A short run makes more an hour and thins its field faster. A long run makes less an hour and needs no visit |

- **Output** is the module's level, as today, times the field's richness, times the run's rate.
- **A worked field thins, and a rested one recovers,** so the best field moves over the days. Without this the ground is solved once and every run after it is one tap. It is what makes the work come back.
- **The run's rate, chosen, each a guess until the model runs (C-56):** half a day 100%, a day 90%, two days 80%, four days 65%, a week 50%. An ended run leaves the works at 30%.
- **How exact a reading is** follows the Array's level: rich, fair or poor at Array 1, a figure from Array 2.

### The sky

The Array earns looks with the world's clock. A look is pointed at a group or a body, and the answer comes back with its age. The core has the order already (`CommonLogic/Order.h`, `PointArray`), and no screen offers it. A look is also where a lead of the story can be found (`Game/Story.md`, section 4), in place of a new order for it.

**One budget for both.** A look is spent on the sky or on the ground: watching for raiders or prospecting. That is the visit's first choice.

### The board

One view of every module and level: what stands, what can be built now, and what is locked and by what. The gates are built already: Command's level for the sites, the queue, the crews and how high a module may go; the Lab's for a tier; the Shipyard's for a hull; and the staff a module needs (`Game/Outpost-Modules.md` 3.1). Staff is the budget, as EVE's power and CPU are, and the board shows it as a count used and a count held. It lists only what has a rule, as the Lab does (D287).

### A visit, on paper

A station of day 5: two runs set, a works moved every few days, four looks, two builds, one ship, one research, two or three offers and one answer. That is 14 to 16 actions, and more of them are choices than in a count of taps. It is the leader's count and not a measure; C-56 has the model print it.

**The first sitting.** The station starts with Mine 1 and Ice works 1 standing where the first expedition left them. Its first looks prospect the ground, and its first acts move the works and set their runs. That is the work that fills the first sitting's waits of 8 to 21 minutes.

**Producing items is not in the first build.** It is the owner's example, and EVE's depth past extraction. But an item is a third good, where D45 has two and D98 set a third aside, and it is the most to write and balance. It is proposed for after station work has been played.

**Set aside:** a bare service tap for each module, which the owner's word on depth answers; a run-down by a clock (section 2); one control that sets every run, which is the two clicks again; upkeep paid in goods, which D161 keeps out of B; and work at a colony, whose works run at today's plain rate under its governor.

## 4. What the figures give

**By arithmetic, on the chosen figures of section 3, at a field of plain richness.**

- A player who comes twice a day and sets half-day runs: 100%.
- A player away two days who set a two-day run: 80%.
- A player away two days who left a half-day run: 100% for 12 hours and 30% for 36, which is about 48%.

**What does not run down:** the Shield, the Array's reach, the stores, the berths, staffing and the build queue.

## 5. What it costs, and where it can fail

- **It is the largest piece of work since stage B.** The ground is a new view and new saved state: the fields, how thin each is, where the works stand and their runs. The core, the save, the wire, the model and the screens all change, before the cut (D375).
- **The tables move.** Output now depends on the field and the run, so every figure tuned on a fixed rate is tuned again. Founding by day 28 is G1B's pass (D141), and the settler already waits 2 d 8 h to 9 d 8 h on propellant (`Game/Outpost-Modules.md` 3.1).
- **G0's returns read differently.** A player who returns because a run has ended returns unasked by anyone, and still not freely. The answer to "Did you want this visit?" (D264) is what tells the two apart.
- **It can become the chore it copies.** In EVE the upkeep of a colony is widely called a chore, and long runs are how players avoid it. If the ground does not change, setting a run is a tap. Whether the work is wanted is G0's to say.
- **A second cost on absence.** Stage B's one loss already falls on absence (`Game/After-Stage-B.md`, section 4). A run that ended costs output and never safety, and that line must hold.
- **Hand work is the opposite of the standing word** (the second statement). The run is what keeps it intent set in advance, and it is kept to the home station.

## 6. Open, for the owner

| Question | When | Recommended |
|---|---|---|
| The readings in D373: whole for half a day, a floor, the Shield and the Array's reach untouched, the home station alone | before C-57 | confirmed; with runs, "whole for half a day" is the shortest run |
| The reading in D375: what was played before is not the gates' run | before the cut | confirmed |
| A run in place of a run-down by a clock (section 2) | before C-57 | the run |
| What an ended run leaves: a floor, or nothing, as in EVE | before C-57 | a floor |
| The shortest run | before C-57 | half a day, so that more than two visits a day buy nothing |
| One budget of looks for the sky and the ground | before C-57 | one |
| How the ground is drawn: the body's disc with its fields marked, or a list of fields | before C-57 | the disc, as the system map draws a body |
| The figures to start from: the run's rates, the fields' richness, how fast a field thins | C-56 | as chosen, then set from the model |
| Producing items | after station work is played | not in the first build |
| G0's line for a visit's length on day 4 (D116) | before the cut | over 20 minutes sends the queue and the rail back; under 8 is reported |
| Whether a survey of another body reports its ground | after station work is played | yes, so a survey says where a colony's works would be rich |
