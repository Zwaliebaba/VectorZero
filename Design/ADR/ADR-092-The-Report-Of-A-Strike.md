# ADR-092 — The report of a strike

Status: accepted for review, 22 December 2026. Built by D420, extended by D421. Amends ADR-006 ("Extended by D420") and ADR-012 (silence).

## Context

An operation report said that its force fought, and gave its own strength after. It did not say what it met, what was left of that, or who held the field, and nothing else told the seat: the raiders' base has no settlement of the seat's to report. A strike destroyed whole sent nothing, by ADR-012, and its marks stayed overdue for good. ADR-091 left ships thrown back shown as flying to the raiders' base.

## Decision

**The engine keeps each meeting.** `World::Engage` records a `Clash` for each pair of hostile forces' sides that meets: who, each side before and after, whether they fought, and who holds the field. Like `TakeEngaged`'s list it is drained inside the event that made it, and never saved. A fight with a base's walls alone is not one.

**The operation reports it.** `CommonLogic::BattleReport` is the clash seen from the operation's side. It goes on the report of the Acts moment and on the mark that report fills. After a fight the raiders' numbers are true. Where a side refused battle they are as its ships counted them, one more or fewer than the truth.

**Ships that stay report a later fight** as another Acts moment. ADR-012 reported only the landing.

**Silence has an end.** When the last ship of a strike of several is destroyed the operation ends, with one step still to come: `STRIKE_SILENCE_MINUTES` (10) after word was due at the ships' region, the region sends the seat an operation report marked lost, and a detail report of the ships with no strength. The step says which moment it was: landing, there, or home. An operation of one force keeps ADR-012's silence.

**The base's list follows the word.** As an operation report of a strike of several reaches a seat, the region reports its outposts.

**The client works out nothing.** `GameApp/StrikeReport` reads the marks of the order's record, and puts them into words for the rail, the card and the sheet. `RailItem::headline` puts a piece of news above the offers.

**What the raiders stole changes hands (D421).** Raiders already carry their plunder as `Force::cargoMaterialsTenths` and `cargoPropellantTenths`, and nothing read it once they were home. When a cornered side is destroyed, `World::TakeCargo` moves what its forces carried to the last force of the winning side still standing, since losses fall on the first. The clash and the battle report say how much. A guard ship that lands at its base, by whatever flight, delivers its cargo to the region's stores (`Universe::Deliver`).

## What was measured

Nothing here has a cost worth a figure: a clash is a few numbers, made only where hostile sides meet. The outcomes are ADR-091's table. In the preview's first week, a strike landing on day 12 meets a guard of 3: four ships win and lose one; three are thrown back with two left on each side; one is destroyed, and is counted lost.

## Tests

- `GameLogicTests/StrikeTests.cpp`: the battle in the word of a strike won, lost and turned back; the base's list after it; a strike with none left, before and after its region says so, and from a save made in the silence; ships that stay, through a later fight won and one lost.
- `GameLogicTests/StrikeTests.cpp`, for D421: a raider plunders Cradle and goes home, a strike destroys it there, and the stores gain what it took.
- `CommonLogicTests/StrikePlanTests.cpp`: a mark's and a report's bytes with a battle and without, and what is refused.
- `GameAppTests/SystemScreenTests.cpp`: the words of each outcome; the rail's headline, the card's guard, and the report sheet on phone and tablet.
- `Tools/ScreenPreview/Shoot.py`: `{d,t,p}-strike-won`, `t-strike-won-rail`, `t-strike-thrown` and `t-strike-lost`.

## Not done here

- What the base's fall changes: the last part of D418, done in ADR-093.
- For the few minutes between a fight and its word, a report of the base sent for another reason already leaves out a ship lost in it.
