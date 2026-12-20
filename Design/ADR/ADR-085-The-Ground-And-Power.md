# ADR-085 — The ground below the home station, and power

Status: accepted, 20 December 2026, with C-58 (D379, D384, D385, D391). It is the second item to extend universe format 15 (`Game/Station-Work.md` 7.3), after ADR-084.

## Context

D379 puts the home station on a ground of fields, each with its own richness in ore and in ice, and a Mine or an Ice works stands on one field. D384 adds the foot of the station's lifter, in the middle of the disc by D391. It also adds power, which Command gives and a works draws by its distance from the foot. A works can move to another field, and the foot can be moved as a build; while either moves, the works it touches make nothing. D385 makes the ground move: a worked field thins by a quarter at most (D391), a rested one recovers, and every field drifts.

C-65 played these figures on the model, on the build's 6-hour step. Section 6 of `Game/Station-Work.md` holds them, and `Tables.py` holds them as its `W_` names.

Richness enters output only with C-59's runs. C-58 builds the ground, the power gate, the moves and their orders. It changes output only where a works makes nothing during a move.

## Decision

**The ground is the home outpost's.** `GameLogic::Ground` (`Ground.h`) is an optional member of the outpost. `Universe::AddOutpost` gives one to an outpost at a settlement of the Home kind, and no other outpost has one, so a colony stands on none (D392). `Universe::IsConsistent` holds both rules.

**It is drawn on a stream of its own, in integers.** `GiveGround` forks the run's generator (`NeuronCore::Random::Forked`) on the stream `GROUND_STREAM` plus the outpost's index. A fork draws nothing from the run's sequence, so no draw a run makes moves (ADR-005), and two empires' homes stand on different grounds.

- **The fields.** `GROUND_FIELDS` places are drawn evenly over the disc, in thousandths of its radius. Each is drawn in the square and kept if it falls inside the disc and no nearer than `GROUND_FIELD_SPACING` to another, so no sine or cosine enters the core.
- **The foot.** It stands on the field nearest the centre, and the fields are numbered by their distance from it, so field 0 is the foot's.
- **Mean richness.** In each good it is drawn between the two `GROUND_RICHNESS_MEAN` figures and scaled by the rim's gain: `1 + gain × (distance from the centre − GROUND_PLAIN_DISTANCE)`. Field 0's ore and field 1's ice are plain, 1.0, at their mean or halfway down from it, as the model has them.
- **The drift.** Each good of each field drifts in a triangle of `GROUND_DRIFT_REACH` either way about its mean. Its period is drawn between the two `GROUND_DRIFT_PERIOD_DAYS` figures, and its phase in thousandths.
- **Richness** is that triangle, a function of the clock, less the field's thinning: `(mean + reach × triangle) × (1 − thin)`. It is not stored.
- **Thinning** is stored for each field and good. A `GroundStep` event every `GROUND_STEP_MINUTES` thins each field a works makes from, in its good, by the day's figure for a step: 10 thousandths, capped at `GROUND_THIN_MOST`. Every other field recovers by as much. Until C-59 every works runs at the full rate.

**Each works holds a field.** `Ground` keeps a placement for each works, keyed by its site: its kind, its field, and while it moves, when it is there.
- A placement is made when a works' first level is queued. It is removed when that build is canceled or the works is lowered to 0.
- When an extra takes the first's place (ADR-084), its placement keeps its site, so nothing on the ground moves.
- The works an outpost starts with, and those of a lifted save, are placed as the first expedition left them: the first of each kind, then the extras in the order of their sites, each on the free field nearest the foot. The Mine stands on the foot's field and the Ice works on the next.
- An order for a new works names its field, or takes the free field nearest the foot (`GroundState::DefaultField`).

**Power is worked out, and not held.** `OutpostState::PowerHeldTenths` is `POWER_BY_COMMAND_TENTHS` at Command's built level, or 0 without a ground. `PowerUsedTenths` sums each works' draw: `POWER_AT_THE_FOOT_TENTHS`, plus `POWER_PER_RADIUS_TENTHS` for each radius between its field and the foot.

Power gates three things:
- **A new works.** `RefusalFor` asks, after `StaffShort`, for `NoSuchField`, `FieldTaken` and `PowerShort`, in that order, and the pools' `GoodsShort` comes last. A field given with any other build is ignored, as a site is with Defences.
- **A works' move.** `MoveRefusalFor` refuses `NoWorksThere` where no works stands built, then `NoSuchField`, `Moving`, `FieldTaken`, and `PowerShort` when the move would draw more and pass the cap.
- **The foot's move.** `FootRefusalFor` refuses `NoSuchField`, then `Moving`, `FieldTaken` where it stands, and `PowerShort` when the works would draw more from the new foot and pass the cap.

A station already over its cap does not stop. Command can be lowered by a raid, so power is not one of `IsConsistent`'s rules, and a move that draws less is always allowed. The five refusals are appended to `BuildRefusal` after `Governed`, and the report's decoder takes them.

**The moves.** `Universe::MoveWorks` moves a works at once, at no cost, and it makes nothing for `WORKS_MOVE_MINUTES`. `Universe::MoveFoot` moves the foot as a build: it pays `FOOT_MOVE_MATERIALS` and `FOOT_MOVE_PROPELLANT` above the reserves at once, and every works makes nothing for `FOOT_MOVE_MINUTES`.
- Neither move enters the build queue or takes a crew, and neither can be canceled.
- In the rules the foot stands at once where it goes, so power is reckoned from there.
- Each move schedules a `GroundMoveEnds` event. When it fires, the move ends, `UpdateOutput` rates the works again and the seat is told.
- A move is held as state until its event clears it, so `Outpost::State()` reads it without a clock.

**Output.** `SharesOf` sums `WorkingLevelsOf`, which leaves out a works on the move and every works under a moving foot. Nothing else in output changes until C-59.

**The orders.** `Build` carries its field in `pool`, as the field plus one, and 0 for none. So no byte of an order moves, as ADR-056 had it. `MoveWorks` (23) names the outpost, the works' site and the field. `MoveFoot` (24) names the outpost and the field. A refusal comes back as a build's does. The run's log names them `move-works` and `move-foot`.

**The events.** `GroundStep` (36) and `GroundMoveEnds` (37), each with the outpost as its subject. `Universe::IsConsistent` wants each ground's one step pending, and a move's end to be for an outpost on its ground.

**Format 15, extended in place.** After its extras, an outpost writes:
- a presence byte, and at home the ground itself;
- the count of its fields (eight bytes), and for each field its place (4 + 4), then for each good its mean, period, phase and thinning (4 each);
- the foot (one signed byte) and its move: a presence byte, then eight bytes for a move's end;
- the count of its works (eight bytes), and for each its kind, site and field (one byte each) and its move (a presence byte, then eight bytes).

**The lift.** A save of format 13 or 14 gives its home the first expedition's ground, drawn from the loaded generator, because the generator's state at the start is not saved. The ground's first step is a step from the load. The home then reports its outposts, so the seat holds the ground and its power at once.

**The report carries the ground behind a flag, as ADR-084 carried its extras.** `GROUND_FLAG` (0x04) in the at-home byte says the ground follows the extras:
- the count of fields (one byte) and each field's place (4 + 4);
- the foot (one signed byte), whether it moves (one), and the count of works (one);
- for each works its site, field and whether it moves (one byte each).

What a field holds is not sent. The seat learns it only by a look (C-60). A colony's report sets no flag, and is written as before.

**The client.** The base snapshot carries power used and held. The board's head shows it, "Power 8.6 of 10", where there is a ground. A site's sheet says why a works is refused, with the power drawn and held. The base fixture has no ground (ADR-030), so its pictures show none.

**A fix carried with it.** C-57 left the colonies' section of the save refusing every format below `UNIVERSE_FORMAT`, so a format-14 save that held a colony no longer loaded. The check was meant for stage A's saves, which hold none, and now refuses only those. No format-14 save exists outside the tree, because B's build was never cut.

## Measured

- **The ground's figures.** The 16 figures C-58 holds in `Tuning.h` agree with `Tables.py`'s `W_` names: `CheckTables.py` holds 107 pairs.
- **The report test seed.** With seed 20261207 and stream 1 (`OutpostReportTests`), the ground has 12 fields. The foot stands at (−0.102, −0.279) of the radius, and its means run from 0.494 to 1.693.
  - The Mine stands on field 0 and draws 3.0. The Ice works stands on field 1, 0.41 away, and draws 5.4.
  - Power is 8.4 of 10 at Command 1. A third works on field 2 would draw 6.2, so it is refused `PowerShort` at Command 1 and allowed at Command 2, 14.6 of 15.
- **The preview's run** shows "Power 8.6 of 10".
- **The save.** The ground takes 506 bytes on disk, and 507 with its presence byte.
  - Stage A's save lifts from 5,362 bytes in format 13 to 6,357 in format 15. That is 5,370 with ADR-084's count of extras, plus the ground, its first step, and the home's report of its ground.
  - It loads again to the same state hash and bytes (`CarriedSaveTests::AStageASaveIsLiftedIntoFormat15`).
- **The report.** The home outpost's report grows from 270 bytes to 376 with the ground, 106 bytes for 12 fields and two works. It reads back equal (`OutpostReportTests::TheReportCarriesTheGroundAndPowerShortComesBeforeTheBuild`).
- **Linux, with g++** (the preview's build):
  - The logic suites run 537 tests with none failing.
  - The app suite runs 526 with one failing, `LaunchOptionsTests.WithNoArgumentsTheRunLivesInLocalAppData`, which fails on Linux only, as before.
  - CI's Windows jobs are the record.

## Tests that moved

- `OutpostTests::ASecondMineIsBuiltUpgradedCanceledAndFinishedByItsSite` starts at Command 2. Command 1's power holds only the first two works.
- `OutpostTests::TheOutpostSurvivesASave` finds the outpost's end before its ground (`GroundBytes`).
- `CarriedSaveTests::AStageASaveIsLiftedIntoFormat15` counts the home's ground. Its size is a bound, since the lift adds the ground's bytes, its step and the report's message.

## What it forecloses

- A ground holds at most `GROUND_FIELD_CAPACITY` (16) fields in `GroundState`, and a station `WORKS_CAPACITY` (10) works. A field and a site are each one signed byte on disk.
- The ground is drawn once. A survey of another body's ground waits (D380).
- C-59 rates output by richness and by the run, and scales thinning by the run's rate. C-60 sends a field's reading to the seat. Both extend format 15 in place, and no build is cut between them.
