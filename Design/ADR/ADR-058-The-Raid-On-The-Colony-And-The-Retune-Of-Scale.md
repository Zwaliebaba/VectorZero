# ADR-058 — The raid on the colony and the retune of scale

Status: accepted for review, 11 December 2026. SB.10, B's threats and the retune of scale (D123, D137, D150, D153), with the figures the owner set on SB.1's run (D213, D214) and the scope the owner gave D214 on 11 December 2026 (D242).

## Context

D150 gives B one raid on the colony, sized so that a colony neither dug in nor reinforced is besieged and sacked, and one that does either holds. D213 sets it on SB.1's run: strength 1, leaving the raiders' base at 10:00 on day 24, landing at 22:38 on day 26. D153 lowers the Mine curve's upper levels, and D214 picks the flatter curve: 6, 8, 9, 10, 11, 12, 13 and 14 materials a day. `StageB.py` switches to it at B's start, on day 8. D214 says "from B's build", and this tree is B's build, so the curve's scope was the owner's call. The owner chose the whole game (D242).

Stage A has the parts both act through. ADR-033's first week applies D122's two scripted raids as a raid plan, through `ApplyRaidPlan`'s universe overload, from a base that is a moon of Hollin (D193). ADR-010 gives the siege and the sack, and ADR-032 gives the walls. SB.2's rule (ADR-054) says that a carried stage-A save gains B's additions and states what it starts with.

## Decision

**The raid is the first week's third scripted raid.** `FirstWeekRaidPlan` gains a third line, at index `FIRST_WEEK_COLONY_RAID` (2). It has `COLONY_RAID_STRENGTH_POINTS` (1), leaves at `COLONY_RAID_LAUNCH_DAY` and `_HOUR` (day 24, 10:00), flies to Marrow at 1 g, and fights by the default odds. Like the other two, it waits docked at the base from the start of the run until it leaves. Marrow is the model's colony. Its target is fixed, as the model's is:
- A colony founded on Tessaly Reach is not raided.
- If no colony is on Marrow, the raid lands on a body nobody holds and nothing comes of it.

**The scenario's raid plan is applied by one function.** `ApplyFirstWeekRaids(universe, plan)` applies any plan the way the first week applies its own, with the base on Hollin's retrograde orbit. `MakeFirstWeek` calls it, and so does the test fixture that founds a colony. `FlyRaid` adds one raid's force, and `ApplyRaidPlan` now uses it for each line.

**A lifted run gains the raid (SB.2's rule).** `HostedRun::Restore` calls `CarryIntoStageB` when the universe it loaded is stage A's format 13. That flies the plan's third raid from the base, as a new run's waits, and replaces the fresh week's `raids[2]` with the new force's id. A run restored from its own format-14 save already holds the raid and gains nothing more. The loader is unchanged, so a format-13 save still loads byte for byte. It is the run host, which knows the scenario, that adds the raid.

**A sacked colony waits.** `Governor::BuildByPlan` returns at once while the colony's settlement has its output stopped. A plan that lands in that time is taken but not built by. The first look after the output resumes builds by it. This is `StageB.py`'s "a sacked colony waits", which ADR-056 left to this task.

**The Mine curve is one table.** `MINE_MATERIALS_PER_DAY` is D214's flatter curve, for the whole game (D242). Levels 1 to 4 are unchanged, and from level 5 a Mine makes 11, 12, 13 and 14 materials a day, where it made 12, 14, 16 and 18. Output is derived from levels where it is read, so no saved byte changes (ADR-054).

## Measured

Every figure here was measured by a probe test since removed from the tree, unless it is pinned by a listed test.
- **The raid's landing.** It leaves at 10:00 on day 24 and lands on Marrow at about 22:00 on day 26. `TheColonyRaidLeavesOnDayTwentyFourForMarrow` pins it within an hour of 3.1's 22:38.
- **The fixture's colony.** A colony founded from Cradle at Shipyard 2 by a settler sent at once is founded on day 8 at about 23:00. By the time the raid lands it stands at Command 4 and Mine 7, the most its plan builds on a body of its size.
- **The sack.** Unprotected, the colony is besieged when the raid lands and sacked 24 hours later. When its output resumed a week after that, its store held 143.7 materials against a reserve of 90.

## Tests

- **`GameLogicTests`' `ColonyRaidTests` (new, 3).** They use a home on Cradle, a colony founded on Marrow, and of the first week's raids only the raid on the colony.
  - **Unprotected.** A colony with neither Defences nor a guard is besieged as the raid lands and sacked when the outpost's clock runs out. A plan turned to arm lands while its output is stopped, and no Defences are queued until the output resumes; within the next look they are. With the wait removed from `BuildByPlan`, this test fails.
  - **Dug in.** A colony turned to arm soon after its founding builds Defences 1 and holds: no siege and no sack.
  - **Reinforced.** A colony reinforced by one guard ship sent from home on day 20 holds.
- **`FirstWeekTests` (2 new).** The raid leaves at 10:00 on day 24 for Marrow, lands within an hour of 22:38 on day 26, and is seen from Cradle within an hour of leaving, more than a day before it lands. A run with no colony goes to midday on day 27, holds nothing on Marrow, and stays consistent through a save and a load.
- **`CarriedSaveTests` (1 new).** A's fixture holds no raid on the colony. The run host's lifted run holds exactly one, and restored again from its own save it still holds one.
- **Changed.**
  - `CommonLogicTests`' `ModuleTests` pins Mine 5 at 11 a day and Mine 8 at 14.
  - `SweepTests`, which hold D57 on Arden, pass unchanged.

## What it forecloses

- A raid that chooses its target at launch.
- A carried save gaining B's raid in the loader.
- A Mine curve that changes with the day.

## Not done here

- **The governor does not ask for reinforcements yet.** That is SB.6's request, which this raid gives a real threat to answer. *Done since: SB.6 (ADR-059).*
- **A colony on Tessaly Reach meets no raid**, as in the model. If B is to threaten every colony, that is a design question for the owner. *Decided since: no raids there for now (D450).*
- **D150's day-9 raid stays as A had it.** SB.10 adds no other raid.
