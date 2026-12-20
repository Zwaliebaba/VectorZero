# ADR-087 — Parts: a count at the home, made in the Shipyard's queue

Status: accepted, 20 December 2026, with C-66 (D389, D393; the leader's readings D404). It extends universe format 15 in place, as C-58 to C-60 did (ADR-086), and adds to the outpost's report behind flags.

## Context

D389 brings parts forward, and D393 keeps them as C-65 played them. At the home, a module's level from the fourth up needs parts: one, and one more for each level after it. Defences need none, no ship needs any, and a colony needs none. The Shipyard makes them in batches, each an entry of its queue beside the ships, so the yard's time is the choice. Parts are a count held at the home, as staff is. They are not a good: no pool, no store, no reserve, no freighter. A raid takes none. A canceled batch, or a canceled build that needed parts, gives them back as D126 gives back goods.

Until C-66 the Shipyard's queue held ships alone (`ShipOrder`, ADR-034). Its length was asked for `QueueFull`, and every entry held a berth (D97). Format 15 is unshipped, and it must still lift stage A's format-13 save. The outpost's report is held in the seats' views, which are saved, and it is sent on the wire, so a report without parts must keep its bytes.

## Decision

**The rule is shared.** `CommonLogic::PartsFor(kind, level, atHome)` gives a level's parts:
- none below `PARTS_FROM_LEVEL` (4), for Defences, or away from home;
- otherwise `level − 3`.

`OutpostState` gains `parts`, the home's count. `RefusalFor` asks it last, after the ground's rules, and refuses with `PartsShort`, appended to `BuildRefusal`. The goods (`GoodsShort`) are asked after it, by the pools, as before. `PartsRefund(parts, underWay)` gives back all of them while a build waits, and `UNDER_WAY_REFUND_PERCENT` of them, rounded down, once it is under way.

**A batch is an entry of the Shipyard's queue.**
- `ShipOrder` gains `parts`. More than none makes the entry a batch, whose kind stays `Survey` and means nothing.
- A batch takes a slot of the queue, so `QueueFull` counts it, and no berth: `BerthsUsed` leaves it out.
- `PartsBatchSize(shipyardLevel)` is `PARTS_BATCH`, one at every level, and none without a Shipyard.
- A batch costs `PartsBatchCost(parts)`, 2 materials a part, paid when it is ordered, as a ship is. It takes `PARTS_BATCH_MINUTES`, 3 hours.
- Its `ShipBuilt` event carries `−parts` where a ship's carries its kind. `IsConsistent` checks that the value matches the first entry. When it fires, the parts join the outpost's count and no ship is built.
- `CancelShip` takes a batch out by its place, as it takes out a ship, and gives back `PartsBatchCancelRefund`: all of the cost while the batch waits, and half once it is under way.

**The order.** `OrderKind::BuildParts` (27) names the home's outpost and nothing else. `Universe::OrderParts` refuses, in this order:
- `NoSuchOutpost`;
- `NotAtHome`, appended to `ShipRefusal`;
- `ShipyardTooLow` with no Shipyard;
- `QueueFull`;
- `GoodsShort`.

The first three after `NoSuchOutpost` are `CommonLogic::PartsRefusalFor`, which the client asks of the report. A refusal travels as a ship's does, in `shipRefusal`.

**Spending and giving back.**
- `OrderBuild` takes a level's parts from the count when it queues the level, with its goods.
- `CancelBuild` gives back `PartsRefund` of the level's parts. A queued build holds no record of its parts: what it gives back is worked out from its kind, its level and the home, which cannot change while it waits.
- Nothing else touches the count. A raid lowers Defences, which need none.

**Format 15, extended in place.**
- Each outpost's record ends, after the ground, with its parts as a signed 32-bit count. The lift gives none, and `Outpost::IsConsistent` refuses a count below none.
- A batch in the Shipyard's queue sets the top bit of its kind byte (`PARTS_BATCH_FLAG`), and its count follows the byte. A ship's order is written byte for byte as before.
- A batch that is not `Survey`, or of no parts, is refused.

**The report.**
- A bit of the at-home byte (`PARTS_FLAG`) says the home's count follows the state, as four bytes. It is set only while the home holds parts, so a report without parts keeps its bytes.
- A queued entry carries a batch as the save does, behind its kind byte's top bit (`QueuedShipReport::parts`).
- `BuildRefusal`'s and `ShipRefusal`'s ranges on the wire, in the order's result and in the seat's record, reach the appended values.

**Scaffolds.** `Outpost::Desc` gains `parts`, so a test gives an outpost a count as it starts, as it gives its levels.

**The hints.** D261's charter raises the Ice Works to level 4 while it waits, and that level now needs a part. Where the next level a hint wants is refused only for want of parts, the hint points at a batch at the Shipyard instead (`HintPoint::Parts`, appended), on the Shipyard's site. It waits while the Shipyard cannot make one, and the charter's own wait is shown while a batch is in the queue. Once the part is held, the level is hinted again. The rail says "Make parts for the Ice works". Its tap opens the Shipyard's sheet, which orders a batch from C-67.

**The client's words,** until C-67 shows parts:
- `PartsShort` reads "Needs 1 part; 0 held. The Shipyard makes them.", and the log's line for a refused build reads it against the level the build was for;
- `NotAtHome` reads "Parts are made at the home settlement only.";
- the Shipyard's queue names a batch "Parts, a batch of 1";
- the order reads "Make parts" on the map's transit and "parts ordered" in the seat's lines;
- the first session's list says "1 parts made", and the run's log has "build-parts" and an event line "outpost N: 1 parts made".

## Measured

- **The figures.** `CheckTables.py` pairs `PARTS_FROM_LEVEL`, `PARTS_BATCH`, the part's cost and the batch's minutes with `Tables.py`'s `W_PARTS_*`: 117 pairs hold.
- **The save.** Each outpost grows by 4 bytes, and a batch in the queue by 4 more. Stage A's save lifts to 7,525 bytes, against 7,521 with C-60: 4 for its one outpost.
- **The report.** A report without parts or a batch keeps its bytes. The home's count adds 4 bytes, and each batch 4. `AReportCarriesThePartsAndABatch` measures the 8.
- **The newcomer** (`ChamberlainHintTests::ANewcomerOnTheHintsFoundsAColonyByDayTwentyEight`, the bench's seed and stream):
  - with C-60, before parts, it founds on day 22 at 08:54;
  - with parts and no hint for them it founds on day 24 at 20:13. The charter's hint points at Ice Works 4, the run refuses it for want of a part, and the hint points at it again at every visit;
  - with the parts hint it founds on day 22 at 08:54 again, to the second.
- **Linux, with g++:**
  - the logic suites run 558 tests with none failing;
  - the app suite runs 530 with one failing, `LaunchOptionsTests.WithNoArgumentsTheRunLivesInLocalAppData`, on Linux only, as before.

## Tests that moved

Three scaffolds of `OutpostTests` build a fourth level at home, and are now given the parts it needs as they start:
- `AModuleStandsAtMostThreeLevelsAboveCommand` gets 3, for Mine 4 and Mine 5;
- `StaffingRefusesPastTheHabitatCap` gets 1, for Mine 4;
- `SmallStepsGiveTheSameOutpostAsOneLeap` gets 1, for Command 4.

`TheOutpostSurvivesASave` finds the end of the outpost 4 bytes earlier. No other expectation moved. The newcomer's bench raises the Ice Works to level 4 (D261), so it makes a part first, and founds when it did before parts. No other scaffold that plays days reaches a fourth level at home.

New tests:
- `OutpostTests`: `AFourthLevelAtHomeNeedsPartsTheShipyardMakes`, `ABatchOfPartsIsRefusedWithItsReason`, `PartsComeBackAsGoodsDo` and `PartsAndABatchSurviveASave`;
- `OutpostReportTests`: `AnOrderForPartsQueuesABatchOrIsRefusedWithItsReason`. The rule check that every report test runs now asks `PartsRefusalFor` against `Universe::PartsRefusalAt`;
- `OutpostStateTests`: `PartsRulesComeInTheirOrder` and `AReportCarriesThePartsAndABatch`;
- `ChamberlainHintTests`: `TheCharterMakesThePartsTheIceWorksNeed`.

## What it forecloses

- **Parts as a good.** They have no pool, no rate and no store, and no freighter carries them, so a colony cannot be sent any. A third good is a new ADR.
- **A ship that needs parts.** `ShipRefusalFor` asks none. D393 set it aside; bringing it back adds a refusal and the parts a ship spends.
- **A batch's size or cost that differs by more than the Shipyard's level.** The size reads `PARTS_BATCH` by that level, and the cost is per part.
