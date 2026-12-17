# ADR-014 — Raid plans, the raid generator and the records of the run logs

Status: accepted, 5 December 2026. Written with stage 4 of the MVP plan (S4.9), headless half.

## Context

S4.9 asks for three things:
- the four logs of a run (MvpPlan 3.8, section 15);
- the developer controls (3.8);
- a seeded raid generator.

Section 14 gives the shape of a raid plan:
- a seed line, and a line that places the raiders' base;
- a line for each raid: its start, strength, target, behaviour (`burn`, `low`, `coast` or `convoy`), thrust and accepted odds.

The base lies 0.3 to 1 AU from Vesper Works, outside its low-burn reach. It is a group of one body on its own orbit (the owner's answer of 4 December 2026). It has a guard of 2 to 4 and a sensor of Pale Harbor's class. S6.2 owns the rest of section 14:
- the parser of the raid-plan file;
- the raider's own conduct;
- finding the base, and its fall;
- the trader's tips.

S4.11 runs a thousand generated fortnights, and the same fortnights at three delay scales.

Until now, `GameLogic/ScaleLoads`'s `AddFortnightOfTraffic` stood in for section 14 (ADR-009). It put a base at Ashfall, because Arden had no body where section 14 puts one. It then flew seven raids from there at random thrusts.

This ADR covers the half of S4.9 that can be built and tested without a window:
- the generator, and putting a plan into the Ruler's Desk;
- the records of the four logs, their text, and the check that they agree.

The developer controls, and the client code that fills and writes the logs, come with the screens.

## Decision

### The plan and the base

**`GameLogic::RaidPlan`** (`GameLogic/RaidPlan.h`) is what a raid-plan file holds: the run's seed, a `RaiderBasePlacement` and the `Raid` lines in the order they leave. It is in `GameLogic` because it is the truth: the player never sees a plan (section 14), and the client half never includes it (ADR-001).

**The base is placed as seen from Vesper Works at the start of the run:** a distance in thousandths of an AU, a bearing in whole degrees in Arden's frame, and the guard's strength. `BaseOrbit` makes the circular orbit round Arden that passes through that point at sim time 0. The body sits at its group's centre, so its distance from the Works at the start is the distance given, to rounding.

**The base is a body of the run's star system.** `World::AddLoneBody` adds a group and its one body to the world's `StarSystem`. `ApplyRaidPlan` then adds:
- a raiders' region at the base, with a sensor of Pale Harbor's class reporting to it;
- the guard, docked at the base;
- each raid, as a raider force flying from the base at its start, with its home at the base and its own accepted odds. `World::SetAcceptedOdds` gained an overload for a force; `Force::odds` was already saved.

**A raid exists from the start of the run.** A raid due to leave later waits docked at the base until it leaves. Until then it stands with the guard. A raid that left before the run is already on its way at sim time 0, as R-1 is.

### What each behaviour flies

| Behaviour | Profile |
|---|---|
| `burn` | burns all the way, above `LOW_BURN_CEILING_MILLI_G` |
| `low` | burns all the way, at or under the ceiling |
| `coast` | burns for `COAST_BURN_EACH_END_MINUTES` (60) at each end, and coasts dark between |
| `convoy` | burns all the way at its thrust, to an end of a convoy's flight |

On arrival the engine treats every raid alike: it fights, besieges, sacks and goes home by section 13. What a raider does beyond that is S6.2's.

### The raid-plan file

The parser is S6.2's. The text is fixed here so that a generated plan can be kept and opened at the debrief, as the written ones are:

```
seed 20261205
base 0.620 AU, 140 deg, guard 3
raid -17d 10:05, 5, Farpoint, burn, 0.750 g, evens
raid +0d 00:42, 1, Ashfall, coast, 1.000 g, any
raid +3d 05:00, 12, Halla, convoy, 0.100 g, 3:2
```

- **A start** is days and a clock time, counted from the start of the run, Monday 07:00, to the minute. A start before the run has a minus sign.
- **A thrust** is in g, to the thousandth: exactly the milli-g the engine holds.
- **Accepted odds** are `evens`, `3:2`, `2:1` or `any`.
- **A target** is a body's name, as Arden names it.
- **The fields** follow section 14's order and are separated by commas; no name contains one.

`FormatRaidPlan` writes this text.

### The generator

`GenerateRaidPlan(desk, seed)` draws a plan of `RAID_PLAN_DAYS` (14) for a Ruler's Desk from the seed alone. It uses its own PCG32 stream of the seed (`RAID_PLAN_STREAM`, 14), so it shares no draws with the run's dice, which use the run's own stream. The plan's seed line is that seed. Every range is a named value in `Tuning.h`, with its unit.

**The base.** A distance is drawn evenly from 300 to 1,000 thousandths of an AU, and a bearing from 0 to 359 degrees. The placement is kept only if the base stays inside that band of Vesper Works at every hour of the fortnight; otherwise it is drawn again. The orbits drift, so a base placed at the edge of the band at the start can leave it. The guard is drawn evenly from 2 to 4.

**The raids.** One raid arrives in each slot of `RAID_SLOT_DAYS` (2), so a fortnight has seven. For each raid, in this order:
- its strength is drawn evenly from 1 to 12, the strengths section 13's sweep runs;
- its accepted odds evenly from the four;
- its behaviour evenly from the four. `convoy` is drawn only when the desk has convoy ends in the fortnight; otherwise the behaviour is drawn from the other three.

Then a target, an arrival and a thrust are drawn:
- **`burn`, `low` and `coast`:** a target evenly from the player's settlements, and an arrival evenly, to the minute, through the raid's slot.
- **`convoy`:** an end of a convoy's flight, evenly from those in the fortnight. The raid arrives there 1 to 24 hours before the convoy, drawn to the minute. The ends are those of the convoys already sailed or scheduled in the desk (`Universe::Convoys`), and the sailings of its routes (`Universe::Routes`, a new accessor) inside the fortnight. Convoys are met only at the ends of their flights (the owner's answer of 5 December 2026). Only ends at least 24 hours into the run are drawn, so that the raid can be there first.
- **The thrust:**
  - `low`: evenly from 100 milli-g to the ceiling of 300;
  - `burn` and `coast`: from 301 to 1,000;
  - `convoy`: from 100 to 1,000.

**Each raid is planned back from its arrival, on its own date.** The departure that arrives at the drawn moment is found by the secant method, planning the flight at each trial departure. Between groups the ends move, and a flight of weeks does not shift one for one with its departure. The start is that departure rounded up to the minute, so the raid arrives up to a minute later than drawn and never earlier. A raid on the Pale, 36 AU from a base near Vesper, needs 17 days at 1 g and 54 at 0.1 g. Such a raid therefore leaves before the run and is on its way at its start.

**A coasting raid** is kept only if its flight takes at most `COAST_LONGEST_FLIGHT_DAYS` (42). An hour's burn at 1 g gives 35 km/s. That is a dark approach of two weeks or more even to Vesper. Below about 0.5 g an hour's burn cannot outrun Vesper's own motion round Arden, and the flight cannot be planned at all. A target, arrival and thrust are drawn up to 64 times. If none of them can be flown, the raid burns hard instead.

**Some fortnights have no convoy due** (the owner's decision of 5 December 2026, ADR-011). `ConvoysDue` draws from the seed, on `CONVOY_DRAW_STREAM` (15), apart from the plan's own stream, whether section 12's convoys sail: in `NO_CONVOY_FORTNIGHT_PERCENT` (25, confirmed by the owner on 5 December 2026) of seeds none does. It is drawn before the plan, so a seed whose convoys sail draws the plan it drew before. The hosted fortnight and S4.11's thousand fortnights draw it; a run of one raid and the drill do not. A raid-plan file needs no new line for it: the seed it holds decides it.

**Measured:** 200 seeds, desks with and without section 12's convoys, by a harness outside the repository that calls `GenerateRaidPlan` and `ApplyRaidPlan`; GCC 13 at -O2:
- **Without convoys**, the 1,400 raids are 661 burn, 445 low and 294 coast. A third of the raids were drawn to coast, about 467, and four in ten of those burn instead.
- **With convoys**, they are 511 burn, 344 low, 212 coast and 333 convoy.
- **Timing.** The longest flight is 53.7 days, and the earliest start is 53.2 days before the run.
- **Cost.** All 200 desks were built, planned and applied in 0.24 s.

### `AddFortnightOfTraffic` now flies a generated plan

The S3.8 stand-in's base at Ashfall and its seven raids are replaced by `ApplyRaidPlan(desk, GenerateRaidPlan(desk, seed))`. The Compact's shuttles and the Lantern Line are kept as they were. They are still drawn from the run's seed and stream, but the raids no longer use that stream first, so their draws change too.

**The fortnight's figures changed:** `ScaleTests`' `AFortnightOfTheMvpScenarioIsCaughtUp`, seed 20261204, stream 8.

| | Events | Messages | Save at the end |
|---|---|---|---|
| Before (ADR-011) | 607,164 | 482 | 20,966 bytes |
| With the generated plan | 607,863 | 595 | 24,064 bytes |

How the times were measured:
- **GCC 13 at -O2**, in this repository's cloud container, with the old and the new test binaries run in turn, three times each. The fortnight took 1.49 to 1.51 s before and 1.78 to 1.80 s after: about 19% more.
- **Why it costs more.** More raider forces are in flight at once, because raids on the Pale and coasting raids leave weeks before the run. Each costs a full solve on every sweep of every sensor that is not the raiders' (ADR-009).
- **x64 Release has not been measured.** Scaling ADR-009's 1.071 s by the same 19% gives about 1.3 s, under the 2 s target. That is an estimate. It is to be read from CI's log on a Release run of the workflow.

### The records of the four logs

**`CommonLogic::RunLog`** (`CommonLogic/RunLog.h`) holds a record type for each log:
- `VisitRecord` for `Visits.csv`;
- `ChoiceRecord` for `Choices.csv`;
- `TrueEventRecord` for `Events.log`;
- `BeliefRecord` for `Beliefs.log`.

It also holds the one text each is written as, `FormatRunLogs`, which gives the four files, and `Disagreements`, which says where the four disagree.

**It is in `CommonLogic`, not `GameApp`.** 3.8 puts the logs in the client, but `Events.log` is "the true course of events" (section 15). The client half may not read the truth (3.5, ADR-001), so `Events.log` is filled by the server half, and `GameLogic` cannot reference `GameApp`. The other three hold what the seat knew and did, and are filled by the client. Both halves format through `CommonLogic`, so the four files share one way of writing a time and one word for each response and situation.

**The formats:**
- **A time** is written exactly and as a clock: `+1d 19:00:00.000 Tue 02:00`, counted from the run's start on Monday at 07:00.
- **The CSV files** start with a row of column names, and quote a field by RFC 4180. A yes-or-no field is `yes` or `no`, and empty when there is no answer. Every row carries the run's delay scale, and each visit whether the run still counts (3.8).
- **The two `.log` files** start with a `#` line that names the file and the delay scale. Each record is one line of tab-separated fields:
  - an event: its time, `#id`, a one-word kind, where, a detail, and `told` with the ids of the messages that carry news of it;
  - a belief: its time received, the message id, and what the seat believed.
- **Line endings** are CR LF.

**The logs are joined by message ids.** A message id is not truth: it travels with the message, and the seat holds it when the message lands. That is how a belief is matched to the event it reports without the client reading `World`. `Disagreements` checks that:
- each file is in order of time;
- visits are numbered from 1, do not overlap, and a run that stopped counting does not count again;
- each message is told by at most one event;
- every belief came by a message that a true event sent, and landed no earlier than the event happened;
- every choice made in person falls inside a visit;
- every choice made by doctrine was told to the seat by a message it believed, received no earlier than the choice was applied;
- the visits and the choices carry the run's delay scale.

**Not built here:**
- filling the records from a run; *Done since: ADR-019.*
- writing the files to the run folder; *Done since: ADR-016 and ADR-019 (`HostedRun::WriteLogs`).*
- the developer controls. *Done since: ADR-015.*

`Events.log` needs the `Universe` to report what happens and which messages tell of it, inside its events. `Beliefs.log` and `Choices.csv` need the seat's deliveries with their message ids. Both touch the event loop that S4.6 is changing, and the client half comes with the screens. Until then "a test run produces all four files, and they agree" is held only on records built by hand.

## The save does not hold the base

**Superseded by universe format 7 (ADR-006, ADR-019, 5 December 2026):** the save now carries the lone groups, and a run with a base saves and loads. What follows is the state this ADR was written in.

The save holds no star system: Arden is the build's (ADR-006, version 2). A world with a base added by `AddLoneBody` saves its forces at a body the loader does not know, so `Universe::Load` refuses that save. Nothing is lost silently, but a run with a raid plan cannot yet be saved and loaded. *Fixed since by ADR-019's first part.*

Neither the save format nor its version is changed here, because another stream of stage 4 owns them. The fix is one field in the next version. It could be:
- the placement, as three i32 written before the world's forces;
- or the extra groups, each a name and an orbit, appended to Arden on loading.

Headless runs are not affected: S4.9's run, and S4.11's fortnights.

## How it is held

These were run and passed under GCC 13 in this repository's cloud container, at -O1 and under AddressSanitizer and UndefinedBehaviorSanitizer.

**`GameLogicTests`, `RaidPlanTests`** (0.06 s at -O1):
- a plan is drawn from its seed alone, and another seed draws another;
- the base is a body of a group of its own, 0.3 to 1 AU from Vesper Works on every day of the fortnight, with its guard and its sensor;
- one raid arrives in each two-day slot. Its strength, thrust and odds are in their ranges. Its force flies from the base at its start, with its home and odds, and waits at the base until it leaves;
- a coasting raid burns for an hour at each end, coasts between, and arrives within 42 days;
- a raid on a convoy arrives where a convoy leaves or arrives, 59 minutes to a day before it;
- the text of a raid-plan file, line for line.
- a quarter of seeds, about, have no convoy due: 496 of the 2,000 from 20,260,000; seed 20261205 has its convoys and seed 7 has none.

**`ScaleTests`** now runs its fortnight, and its check of the sweeps' shortcuts, on a generated plan.

**`CommonLogicTests`, `RunLogTests`:**
- a time read exactly and as a clock, before and after the start;
- each response and situation has its own word;
- a visit, a choice, an event and a belief are written as their lines, with quoting and with tabs kept out of a field;
- the four files have a header and a line per record;
- the Farpoint example of 3.5, as four logs, agrees with itself;
- each of ten ways the logs can disagree is found once and only once.

## What it costs

- **A generated fortnight costs about a fifth more to catch up** than the stand-in did (above).
- **A raid that waits at the base defends it** until it leaves. A strike on the base early in a fortnight meets more than the guard.
- **Coasting raids are rare and short-ranged.** An hour's burn makes a dark approach slow, so they reach only the Vesper group and only from a near base. About a fifth of generated raids coast, not a third.
- **A run with a base cannot be saved** until the save carries it (above).
- **`Universe::System()` now includes the base.** Whatever draws the map must use the client's own Arden, or a view of what is known, and never the world's system, or the base is drawn before it is found (section 14).

## What it forecloses

- Raids that come into being at their start. That would need an event kind, which this stream may not add, and it would take the waiting raids out of the base's defence.
- A raid-plan line with fields beyond section 14's six. The coast's burn and a convoy raid's lead are the generator's values, not the file's.
- Logs in `GameApp` alone: `Events.log` is the server's.
