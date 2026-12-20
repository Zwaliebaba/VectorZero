# ADR-084 — Several works at the home, and universe format 15

Status: accepted, 20 December 2026, with C-57 (D383, D388, D392). Station work's first core item, and the first of the items that extend format 15 (`Game/Station-Work.md` 7.3).

## Context

Until C-57 the core held one level and one site for each kind of module: `CommonLogic::OutpostState` had `levels`, `queuedLevels` and `sites` indexed by kind, and so had `GameLogic::Outpost`. The save, the outpost's report, the build's refusals, staffing, the hints, the governor's plan, the run's log and the model all read those arrays. D383 lets the home station hold several Mines and Ice works, each on a site of its own and each costing what the first did; D392 keeps a colony to one of each.

Format 14 is unshipped, and it must still lift stage A's format-13 save (SB.2, D142). The outpost's report is held in the seats' views, which are saved, and it is sent on the wire. A report from before must keep its bytes.

## Decision

**The first works of each kind stays where it was.** The per-kind arrays keep the first Mine and the first Ice works, as they keep every other module. A second and later works of a kind is an *extra works*, a list beside them (`Outpost::m_extraWorks`, `OutpostState::extraWorks`), each with its kind, level and site, kept in the order of its site. So a station with one of each holds nothing new, and every query that asks by kind reads as it did.

- `Level(kind)` and `QueuedLevel(kind)` are the highest of the kind's works. The hints and the research gates read them, as D383 asks.
- `LevelAt(site)` and `QueuedLevelAt(site)` answer for one works. `TargetOf(kind, site)` gives the level and the queued level a build on that site would raise, whether it is an extra, and whether a site was named.
- `SitesUsed` and `StaffNeeded` count the extras. `SharesOf` sums the levels of every Mine and every Ice works (`LevelsOf`).
- When the first works goes, by a cancel at level 1 or by being lowered to 0, the extra on the lowest site takes its place, so the arrays always hold the first.

**A build names its works by its site.** Every order to build or cancel a Mine or an Ice works carries the site, an upgrade included (`OrderSiteFor`); other kinds keep today's rule, a site only for a new module (D85). A queued build holds its site. The refusals read the target:
- a works order with no site, where the kind already stands, is `SiteNeeded`;
- a new works of a kind that already stands, at a station that is not the home, is `NotAtHome` (D392). Today that refusal keeps the Lab at home, and the enum does not change.

**The completion event names the works.** `ModuleBuilt`'s value is the kind for the first works, as before, and `kind + 256 × (site + 1)` for an extra (`ModuleBuiltValue`). An old save's events keep their meaning. A decoded site above 128, or a site on a kind that is not a works, is refused.

**Format 15.** `UNIVERSE_FORMAT` is 15 (`WORKS_UNIVERSE_FORMAT`). The outpost's record adds:
- a site, one signed byte, after each queued build;
- after the queue, the count of extra works (eight bytes), and for each its kind (one byte), level (four) and site (one).

A save of format 13 or 14 is lifted: each queued build stands on its kind's site, and there are no extras. `Universe::IsConsistent` refuses extras anywhere but at a home settlement.

**The report carries extras behind flags, as ADR-065 carried a departure.** `EXTRA_WORKS_FLAG` (0x02) in the at-home byte says the extras follow the state: a count (one byte), then for each its kind (one), level (four), queued level (four) and site (one). `BUILD_SITE_FLAG` (0x80) in a queued build's kind byte says that a site follows it (one byte); it is set only for an extra's build. A report with no extras is written byte for byte as before.

**The client.** The base view's snapshot, its news and its queue read each works by its site. At the home a free site offers a second Mine and a second Ice works at the first's level-1 cost. The sheet cancels by its site. On the station's ground, a further works on its callout's side stands half a step farther out than the one before it (`SURFACE_WORK_STEP`), so its light stays between its callout and the station. The base fixture holds one of each (ADR-030): it shows a second works as standing on the first's site and does not build one.

## Measured

- Stage A's save, 5,362 bytes in format 13 with one outpost and no queued builds, saves as 5,370 bytes in format 15: eight bytes, the outpost's count of extras. Loaded again, it gives the same state hash and the same bytes (`CarriedSaveTests::AStageASaveIsLiftedIntoFormat15`).
- The same save marked as format 14 loads to the same state hash, the same bytes, the same outposts and the same shares as format 13 (`AFormat14SaveLoadsToTheSameStateAndRates`).
- That outpost's report is 270 bytes, with no flag set.
- A report with two extras and an extra's build adds 1 + 2 × 10 + 1 bytes to the same report without them (`OutpostStateTests::AReportCarriesASecondWorksAndItsBuild`).
- On Linux with g++ (the preview's build), the logic suites run 511 tests with none failing, and the app suite 524 with one failing: `LaunchOptionsTests.WithNoArgumentsTheRunLivesInLocalAppData`, which compares a Windows path and fails on Linux only, as it did before this change. CI's Windows jobs are the record.

## Tests that moved

- `OutpostStateTests`: a Mine on free site 4, where the Mine stands on 1, was refused as `NotItsSite`. It is now allowed at the home and refused as `NotAtHome` away (D392).
- `OutpostTests`, `FirstWeekTests`, `ResearchTests`: the format byte is 15; the outpost's byte offsets add the count of extras and each build's site.
- `CarriedSaveTests`: the lift is to format 15; the formats refused either side are 12 and 16.
- `BaseViewTests::TheViewsOrdersGoToTheOutpostsRegion`: an upgrade of the Mine now names its site, 1, where it named none (D392). `OffersFollowTheCurveOf3Point1` says why the fixture offers no second Mine.

## What it forecloses

- A station holds at most `EXTRA_WORKS_CAPACITY` (8) extra works in `OutpostState`. D383 sets no cap, and none is needed: Command 5's ten sites leave seven for extras once Command and the first of each works stand, and a `static_assert` holds the capacity to the site table.
- An extra's site is one signed byte, so sites stop at 127. The most a station has is far below.
- C-58, C-59, C-60 and C-66 extend format 15 in place. No build is cut between them (`Game/Station-Work.md` 7.3).
