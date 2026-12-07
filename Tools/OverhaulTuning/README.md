# Overhaul tuning model

A deterministic model of the overhaul's first 14 days. A greedy player follows three visit patterns and is played against the provisional tables of `Design/Overhaul.md` 3.1, and the model checks those tables against what D50, D95, D96 and D10 ask for.

**Every value it plays is provisional, for the owner's review; tuned on G0.** The model only shows whether the tables hang together. It does not say whether the game is fun, and it never stands in for G0.

This is a development tool under `Tools/`. It never ships and never links into the game (AGENTS.md R14), and it reads nothing from the game's code. The values in `CommonLogic/Tuning.h` that it shares are copied by hand and named where they are used.

## What it needs

- Python 3.10 or later. It uses only the standard library.

## Running it

```sh
python3 Tools/OverhaulTuning/Model.py                     # the checks, over every pattern and both orders
python3 Tools/OverhaulTuning/Model.py --visits --pattern normal --order balanced
python3 Tools/OverhaulTuning/Model.py --tables            # the tables, as the Markdown Overhaul.md 3.1 carries
python3 Tools/OverhaulTuning/Model.py --no-upkeep         # the same, without upkeep on strength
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
- **No governors.** The charter is the end of the model, not a start.
- **No real player.** A real player plans ahead, forgets, and stops when bored. The greedy player does none of these.
- **The fight is GameLogic's, at one place.** It follows `World::Arrive` and `CommonLogic::Fight` for the guard at Cradle against one raid (D134): dug-in points come from Defences' levels (3.1, `DefensesDugInPoints`) and add to a guard at its own settlement; with no guard the walls defend alone, dug in and there first (D135), and with neither the home is besieged. The raider decides first whether to fight, at 3:2, then the guard; a guard that will not fight goes inside the walls. The walls cannot refuse. What the defence loses falls on the guard ships first, then on the walls, and each dug-in point the walls lose takes Defences down a level (D136); the player rebuilds the levels at their normal cost and time. A Defences build under way at the fight carries on and raises the walls one level from where they now stand. The die is not thrown: a fight that is not decisive costs each side half the other's points, and at least one. The checks report each raid's harm: the levels lost, when they stood again, the stores at arrival and the materials spent on Defences after it.
