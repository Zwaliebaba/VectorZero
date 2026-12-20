# Overhaul tuning model

A deterministic model of the overhaul's first 14 days. A greedy player follows three visit patterns and is played against the provisional tables of `Design/Game/Outpost-Modules.md` 3.1, and the model checks those tables against what D50, D95, D96 and D10 ask for.

**Every value it plays is provisional, for the owner's review; tuned on G0.** The model only shows whether the tables hang together. It does not say whether the game is fun, and it never stands in for G0.

This is a development tool under `Tools/`. It never ships and never links into the game (AGENTS.md R14), and the model reads nothing from the game's code. The values in `CommonLogic/Tuning.h` that it shares are copied by hand, and `CheckTables.py` holds the copies to the header (below).

## What it needs

- Python 3.10 or later. It uses only the standard library.

## Running it

```sh
python3 Tools/OverhaulTuning/Model.py                     # the checks, over every pattern and both orders
python3 Tools/OverhaulTuning/Model.py --visits --pattern normal --order balanced
python3 Tools/OverhaulTuning/Model.py --tables            # the tables, as the Markdown Game/Outpost-Modules.md 3.1 carries
python3 Tools/OverhaulTuning/Model.py --no-upkeep         # the same, without upkeep on strength
python3 Tools/OverhaulTuning/Model.py --stage b           # stage B (SB.1): on to the end of day 28, then the owner's settings
python3 Tools/OverhaulTuning/Model.py --stage b --tables  # B's chosen figures
python3 Tools/OverhaulTuning/Model.py --station-work      # station work (C-56, C-65): B's player with the home worked by hand
python3 Tools/OverhaulTuning/CheckTables.py               # holds Tables.py to CommonLogic/Tuning.h
```

`--visits` adds two listings:

- **Every visit:** the decisions taken, an estimate of the taps and minutes, and the stores.
- **Each day, at the last visit:** what is in flight and the time of the next news.

There is no randomness, so a run prints the same thing every time.

## The files

| File | What it holds |
|---|---|
| `Tables.py` | The tables: the curve, the ten modules, research, ships, the start, the layout, the scripted raids and the opportunities |
| `Model.py` | The player, the clock and the checks |
| `StageB.py` | Stage B (SB.1): the colony, its governor, the freighter, the requests and B's raid, played on from A's player |
| `Classes.py` | The classes of a visit (P-01), printed by `--stage b` beside D158's count of empty visits |
| `StationWork.py` | Station work (C-56, C-65): the ground, the runs, power and the foot, the looks and parts, played on from B's player |
| `CheckTables.py` | Holds `Tables.py` to `CommonLogic/Tuning.h`, pair by pair; CI runs it, and `TestCheckTables.py` plants the faults it must report |

Change a value in `Tables.py`, then run `Model.py` again.

## The player

**The patterns** are the times of day the player looks:

| Pattern | Visits |
|---|---|
| `keen` | 07:00, 09:30, 12:00, 14:30, 17:00, 19:30, 22:00 |
| `normal` | 08:00, 12:30, 18:00, 22:30 |
| `busy` | 08:00, 20:00 |

The run starts at 19:00 on day 1 with a first session of 45 minutes. During that session the player acts on things as they finish.

**The orders** are the player's research plans:

- `rushed` goes straight for the governor's charter.
- `balanced` takes the guard and sight branches on the way. It moves the guard ship and dug-in defences to the front once the raider is seen.

**At each visit** the player is greedy:

1. Answers a threat in person, if one is showing (D122). It moves the guard ship to the front of research, builds or keeps a guard, and raises Defences at Cradle until the guard and the dug-in points are twice the raid. A balanced player also moves Dug-in defences to the front. At the first visit after a sighting, before spending anything else, it funds the guard ship and then a level of Defences by canceling module builds (D126, D129): waiting builds first, the last queued first, for their whole cost, then builds under way, the last to finish first, for half, the refunds filling the stores only to their limits (D127). It keeps the builds the answer itself needs, and cancels nothing when canceling everything it may would still not pay. When the guard cannot be paid for even so, it orders Defences 1 first, which needs no research, only Command 1 (D133) and no site (D131), and buys the guard when it becomes affordable. The guards it counts are the ones that stand or are ordered, never an assumed one, and the ranking of Defences counts the same way. Until the raid arrives it orders no new module but Defences at Cradle.
2. Takes or declines every opportunity that has arrived and not expired (D120). It takes one it can pay for above the reserve that does it some good.
3. Sends ships that are ready.
4. Takes the cheapest useful build, research or ship by priority until nothing more fits. A goal below priority 6 that cannot be paid yet is saved for.
5. Picks the last queue slot to cover the coming night where one fits.

A build is paid only from what lies above the reserve.

**Taps per decision** are a guess, not a measurement:

| Decision | Taps |
|---|---|
| Build, research, ship or standing answer | 3 |
| Sending a ship, answering a threat, taking or declining an opportunity, or canceling a build | 2 |
| Switching to Veil | 1 more |

A visit is estimated at 60 seconds to read the rail, 30 seconds a decision and 1.5 seconds a tap.

## What it does not model

- **No raids but the two scripted ones:** the scout on day 3 and the raid on day 9. There are no convoys, and trade is only the opportunities' traders.
- **One stream of opportunities.** A pinned generator draws it once, so every pattern sees the same stream.
- **No governors in stage A.** The charter is the end of the first 14 days; `--stage b` plays on from it (below).
- **No real player.** A real player plans ahead, forgets, and stops when bored. The greedy player does none of these.
- **The fight is GameLogic's, at one place.** It follows `World::Arrive` and `CommonLogic::Fight` for the guard at Cradle against one raid (D134): dug-in points come from Defences' levels (3.1, `DefensesDugInPoints`) and add to a guard at its own settlement; with no guard the walls defend alone, dug in and there first (D135), and with neither the home is besieged. The raider decides first whether to fight, at 3:2, then the guard; a guard that will not fight goes inside the walls. The walls cannot refuse. What the defence loses falls on the guard ships first, then on the walls, and each dug-in point the walls lose takes Defences down a level (D136); the player rebuilds the levels at their normal cost and time. A Defences build under way at the fight carries on and raises the walls one level from where they now stand. The die is not thrown: a fight that is not decisive costs each side half the other's points, and at least one. The checks report each raid's harm: the levels lost, when they stood again, the stores at arrival and the materials spent on Defences after it.

## Stage B (SB.1)

`--stage b` plays the same six runs on to the end of day 28 (D212) with stage B's rules and the owner's settings (D213 to D217), then plays the alternatives on the normal pattern: the colony raid's strength against each temperament (D150), the Mine curves from day 8 (D153), the colony's cargo (D146), the home's supply rule (D148), and B to day 21 as D154 had it. Stage A's output is unchanged: `Model.py` with no `--stage` prints what it printed before.

B's figures are at the end of `Tables.py`, each marked chosen or copied. What B adds to the player:

- **The charter's settler** is built once the charter is in the Lab (D144: "built ahead"), and sent to Marrow with its cargo when the charter is done and home can pay. From the charter until it leaves, the player saves for it: it buys nothing else but its walls, and answers a raid first. A player who also builds with materials does worse (measured): it spends what it would have traded for propellant.
- **The colony** is its own region with Command's store (D146). Its governor looks every hour (a guess) and builds by D147: the project when what lies above the keep can pay for its next level, otherwise the cheapest useful level of the dial's kinds.
- **The supply rule** keeps so many days of the region's own output, never less than the store's reserve (D216). A freighter leaves when the surplus fills it; an empty one returns to where it was sent from (D217).
- **The governor's requests** (D114) are drafted at the colony and heard after the light delay: reinforcements by the temperament's rule (`Tables.py`), a change of project to Defences when a sighted raid would break the colony, a new project when one is done, goods when a store falls below its reserve, and permission to found at Command 2. The player sends a guard if one is docked and home is not threatened, else orders one and sends it when built; takes every project; sends a convoy if a freighter is at home; and refuses a second founding (D143).
- **Flights between groups** pay propellant by the game's rule, strength times delta-v over 910,000 m/s, with a ship of no strength charged as one point (D215). The game charges it nothing until SB.4 builds it.
- **B's raid on the colony** is Run.Fight at the colony. A colony besieged for the outpost's 24 hours is sacked: half of each store above the reserve, and no output for a week. A guard landing during the siege lifts it without a fight (a guess).

**The classes of a visit** (P-01) are printed under each run's line of empty visits, week by week: a threat answered (T), an outcome read (N), a live choice (C), upkeep (U), offers only (F) and empty (E), with the share worth making (T, N or C) and the longest runs of visits empty or offers only, and not worth making. The rule is the review's of 14 December 2026, carried unchanged into `Classes.py`, where it is written out. It is measured beside D158 and is never a criterion (D264).

What it does not model, beyond A's list: the colony's daily summary (D145) and its fading, a second settlement in Marrow's group, the governor's replacement (D113, SB.7), convoy escort and any raid on a convoy (D149), and the home's siege past its start.

## Station work (C-56, C-65)

`--station-work` plays stage B's player to the end of day 28 with the home station worked by hand, as `Design/Game/Station-Work.md` decides it (D374 to D392). It takes under two minutes. Stage A's and stage B's output are unchanged by it.

The rules are decided. **Every figure is proposed and none is decided**; they are at the end of `Tables.py`, each name beginning `W_`. What it adds, at Cradle alone (D375):

- **The ground** is 12 fields on the body's disc, drawn once by a pinned generator, each with a richness in ore and in ice. A worked field thins, a rested one recovers, and every richness drifts about its mean (D379, D385).
- **Several Mines and Ice works**, each on one of today's sites and on a field of its own, at the first one's cost (D383, D388).
- **Power** from Command's level, drawn by each works by its distance from the foot, and the foot moved for materials and hours (D384).
- **The run** of each works, from the 14-hour half day to a week; an ended run makes nothing (D378, D386), and the home's own use of propellant stops when no works is on a run (D387).
- **Looks** earned by the Array on the clock, spent on the ground or the sky (D379).
- **Fields richer toward the rim**, thinned by a quarter at most, with the foot in the middle (D391); the works make what their field held at the last 6-hour ground event, as the build will (C-65).
- **Parts** (D389), made one batch at a time in the Shipyard's queue beside the ships and held as a count at Cradle; a module's level from the fourth up needs them there. The table has no ship need parts, where D389 has the settlers and the freighter need them: the model's question to the owner (C-65).

**The player** keeps its greedy habits and gains these, which are the model's and no figure of the game:

1. It looks at the sky once each half day, and spends its other looks on the fields a works could stand on, then on those beyond the power's reach, the longest unread first.
2. It moves a works to a free field read 15% richer than its own is now. It does not act on a reading more than three days old.
3. It builds a further works on a field read fair or better: an Ice works while the Mines make more than twice what the Ice works do, else a Mine. Its stance is `more`: it keeps the power for its next works while a site stands free. `fewer` spends the power on distance.
4. It sets a new run on every works whose run would end by its next visit: the shortest that lasts until then.
5. Once a day it weighs moving the foot, and moves it for a ground read a quarter richer.
6. It makes a batch of parts, ahead of any module, while the ship it wants and its next two builds that need parts need more than it holds and has queued.

It prints, for the keen, normal and busy patterns and for `uneven` (08:00 and 22:00), both orders:

- a visit's actions by week against D376's about 20, split into choices, offers, runs and moves, and looks, with the classes of P-01 beside them;
- the founding's day at Marrow, with station work and without;
- what the works made of their plain rate, and where the rest went;
- the home's output and its works at days 14 and 28;
- an absence of four days, foreseen and not, with the propellant store over it;
- parts' figures, the build's step and the rim's gain, played on every pattern or on the two stances;
- each figure swept on the two patterns that visit twice a day.

What it does not model: a look at the sky has no effect, because the scripted raids are sighted at launch whatever the player does; a works is never taken down; and Veil keeps today's plain rate, D375 being read as Cradle's alone.

## The check on the tables

`CheckTables.py` reads `CommonLogic/Tuning.h` (and `Units.h` and `Valen.h` where a value lives there) as text and compares it with `Tables.py`, pair by pair, with each unit conversion written out. It exits 1 on a mismatch, on a constant it cannot read, and on a value in `Tables.py` that is in no pair and in neither list of what is not checked. Two pairs are listed as known apart, each with its reason quoted from the files: stage A's Mine curve, which the game replaced with stage B's, and g, which the model holds at 9.80665 and the game at 9.81. The `W_` figures are not checked: the game does not hold them yet.
