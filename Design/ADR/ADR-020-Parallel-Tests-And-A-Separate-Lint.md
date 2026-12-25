# ADR-020 — Tests in parallel shards, and clang-tidy in a job of its own

Status: accepted, 5 December 2026, and in `.github/workflows/build.yml` since; amended by ADR-053 (the legs). It read "proposed" until 17 December 2026. Task: make the Windows CI job finish sooner without weakening anything it checks.

## Context

The x64 leg of `.github/workflows/build.yml` was the critical path of every run. On run 47501250743, the baseline taken on this branch before any change, it took 458 s: build 64 s, tests 260 s and clang-tidy 91 s, one after the other.

The tests were one `vstest.console.exe` over every suite, so they ran one at a time. Nearly all of that time is one suite, and most of the suite is one class. The `.trx` of run 47501906949 gives GameLogicTests 256 s of the 256.2 s total, and the other five suites under 0.1 s together. The five `SweepTests` scenarios take 172 s, and the longest single test, `UnknownContactInbound`, takes 55 s. vstest's `/Parallel` runs whole DLLs side by side, so it cannot split GameLogicTests and would have bought nothing. Class-level splitting cannot get under 172 s either.

clang-tidy ran after the tests on the same four cores. It needs from the build only the shader headers under `NeuronClient\CompiledShader`, which `Renderer.cpp` includes.

## Decision

**Tests run in shards of tests, not suites** (`Build/RunTests.py`).

- Every `*Tests.vcxproj` in the tree must have produced its DLL, as before. Each suite's tests are listed with `/ListFullyQualifiedTests`, and a suite that lists none is a failure.
- The listed tests are packed into one shard per logical processor. Each shard runs in its own vstest process with a `/TestCaseFilter` that names its tests exactly. It writes its `.trx` under `TestResults/Shard<n>`.
- Afterwards the results are checked against the list. Every listed test must have exactly one result, and every result must be a pass. A filter that matched nothing, or a shard that dropped a test, fails the step. That check is what keeps sharding from becoming filtering.
- The tests are packed longest first onto the lightest shard. The durations come from `TestResults/Durations.json`, which the last run wrote and the Actions cache keeps. A pull request reads main's. A test the file does not know counts as the median. With no file, the tests are dealt round-robin. The file decides only where a test runs, never whether it runs.

**clang-tidy runs in its own job** beside the Windows build. It restores the packages, runs the `FxCompile` target through the solution for the shader headers, and runs `Build/RunClangTidy.py`, which already ran one clang-tidy per processor. The MSVC environment import and the pinned clang-tidy install move with it, because the build legs used them for nothing else. So do the build-shape check and its boundary test: they read project files, not build output, and they took 5–9 s on the x64 leg before the build could start. They stay on Windows, because path handling is the operating system's.

**Measured.** These are wall-clock step times from `gh api .../actions/runs/<id>/jobs`, on GitHub's `windows-latest` four-vCPU runners. Runner speed varied by about 1.5× between runs on the same commit.

| | baseline 47501250743 | final 47506631671 | final 47507059314 |
|---|---|---|---|
| Build (x64), for runner speed | 64 s | 99 s | 93 s |
| Run the tests | 260 s | 181 s | 155 s |
| of which listing and setup | under 5 s | 4 s | 5 s |
| shards, slowest and fastest | — | 176 s and 174 s | 148 s and 147 s |
| Run clang-tidy, now in its own job | 91 s on the x64 leg | 107 s | 128 s |
| x64 leg | 458 s | 308 s | 281 s |
| whole run, wall clock | 462 s | 313 s | 288 s |

Both final runs landed on runners about 1.5× slower than the baseline's, going by the build. On the fastest runner seen, run 47505141886, the test step took 104 s.

Four concurrent shards do not get four times the throughput. Summed over the shards, GameLogicTests took 308 s, 380 s, 408 s and 702 s on four sharded runs (47504666234, 47505141886, 47503962529, 47502938466), against 256 s serial. Those runs also differed in runner speed, so the two effects cannot be separated, but the floor is clearly the longest test under contention, not the total divided by four. Run 47502938466 dealt the tests round-robin with no durations, and the slowest shard took 234 s against about 150 s for the others. That is why the shards are packed by duration.

**The slow tests stay as they are.** On 5 December 2026 the owner decided to leave the slowest Debug tests unchanged: none is shortened, split, moved to Release or to a schedule, and the sharding above is what absorbs them. (Amended by ADR-053: since 25 December 2026 CI runs the logic suites in Release, by the owner's choice.) They were measured serially, one vstest over every suite, from the `.trx` of run 47501906949 on the commit before sharding:

| GameLogicTests test | Class | Debug, serial |
|---|---|---|
| `UnknownContactInbound` | `SweepTests` | 55.2 s |
| `ConvoyThreatened` | `SweepTests` | 32.4 s |
| `SettlementUnderAssault` | `SweepTests` | 31.2 s |
| `SettlementThreatened` | `SweepTests` | 31.1 s |
| `SupplyRunningLow` | `SweepTests` | 22.4 s |
| `AFortnightOfTheMvpScenarioIsCaughtUp` | `ScaleTests` | 14.0 s |
| `TheSweepsShortcutsChangeNothingItSees` | `ScaleTests` | 13.8 s |
| `ARunSavedUnderSiegeCatchesUpToTheSameState` | `SiegeTests` | 5.5 s |
| `ConvoysSurviveASave` | `ConvoyTests` | 4.3 s |
| `AnAssaultAtThePaleIsReportedAtOnce` | `SummaryTests` | 4.2 s |

The seven at the top are 199 s of the 256 s the suites took that run. Every other test took under 4 s, and the five suites besides GameLogicTests took under 0.1 s together. The longest test is the floor under the test step: no shard can finish before it does, and under four-way contention it took 62–139 s on the runs measured here.

*Amended, 18 December 2026:* the arrival's tests, which came after that decision, are restructured by the owner's choice of that day: "Amended: the arrival's tests step the film as each needs it", below. The decision stands for every other test.

## Amended: a hung test names itself (8 December 2026)

CI run 48020055179 hung in the test step until the job's 30-minute limit cancelled it. `RunTests.py` printed nothing per test and wrote no `.trx`, so nothing said which test had hung. The same code passed on the next run, so it was most likely the runner, but nothing in the log could show it.

- **Each shard's output streams as it comes.** Every line is led by `[shard <n>]`. Each vstest run adds `/Logger:console;verbosity=normal`, which prints each test by name as it finishes. Before, a shard's output was printed only once every shard had ended.
- **Each shard has a deadline,** `--shard-timeout-minutes`, for all its batches together. The default is 10; CI passes 6, which is over twice the longest shard and fires before the job's limit. Past it, the shard's vstest process tree is killed (`taskkill /T` on Windows, the process group elsewhere).
- **The run then fails with a name.** One `::error::` line names the shard and the test most likely running, then lists every test of the shard that never reported finishing. The console logger reports a test only when it ends, so "most likely running" is inferred. It is the first of the shard's tests, in the order vstest runs them, that never reported: each suite in the order it is named, its tests as they were listed.
- **The rest is unchanged.** The packing by duration, the batches under the command-line limit, the `.trx` per shard, and the check that every listed test ran once and passed all stand. A killed shard's tests show in that check as listed and not run, beside the error.

Checked on Linux with a stand-in for `vstest.console.exe`, a script that lists six tests a suite, prints the console logger's lines and writes a `.trx`:
- With every test passing, 36 of 36 ran and passed, and the shards' lines interleave in the log as they come.
- With one test made to hang, and a test host of its own left sleeping, its shard was killed at the deadline. The error named that test and the seven after it in the shard. The run exited 1, and neither process was left behind.

The Windows run, with the real vstest and its console logger's own wording, is CI's.

## Amended by ADR-053 (10 December 2026)

The tests now run in three x64 legs, each a job of its own: the client's suites on one, and the logic suites split between two by a hash of each test's name. Each leg packs its own part into shards as above, from a durations file of its own. A pull request leaves out `SweepTests`, and main runs them. That is the one exception to "the slow tests stay as they are", and it is the owner's decision of 10 December 2026. clang-tidy is two jobs, each linting half of the files.

## Amended: a durations file that knows too few tests packs nothing (18 December 2026)

CI run 50252257662, on pull request 255, failed in the client leg's test step with no test failing: the leg's second shard was killed at the 6-minute deadline with 48 of its tests not yet run. The leg had restored `test-durations-Debug-x64-logic-2-50252257662-1`, the file the second logic leg of the same run had just saved. Its restore key, `test-durations-Debug-x64-`, is also how the logic legs' keys begin, and the newest cache that matches wins. That file knew 372 of the leg's 720 tests. With the 348 it did not know counted at the median of those, the 720 were expected to take 44 s in all, so the shards were packed 30, 623, 34 and 33 tests. The second held all 61 tests of the arrival, which took 295 s as that run measured them, and it ran 361 s. Run 50246676238 of the same pull request restored the leg's own file, which knew 702 of 719, and its shards ran 194, 117, 136 and 74 s.

- **A file that knows fewer than nine in ten of the listed tests is taken for none** (`TRUSTED_KNOWN_SHARE`), and the tests are dealt round-robin, as with no file. Such a file is another leg's or an old one, and what it does know is as old.
- **The rest is unchanged.** A file that knows nine in ten or more packs as before, with a test it does not know at the median.

Checked on Linux by calling `Plan` on 720 names beside the `Plan` it replaces. With every test known, and with 702 known, the two give the same shards. With 648 known it still packs, and with 647 it deals round-robin. With 372 known, three of them long and the rest slight, it deals 180 to a shard where the old one gave 1, 1, 1 and 717. By the failed run's own durations, the arrival's 61 tests dealt in turn in their file's order hold 52, 64, 71 and 107 s.

**Not done here.** The client leg's restore key still matches the logic legs' caches, so it will read one of theirs whenever theirs is the newer, and then run round-robin where its own file would have packed it. A key that no other leg's begins with would end that; it changes the workflow and is left for a change of its own. The Windows run is CI's.

**Done since.** The client leg's key is now its own, and no leg reads another's file: ADR-053, amended on the same day.

## Amended: the arrival's tests step the film as each needs it (18 December 2026)

On 18 December 2026 the owner chose to cut the arrival's tests' time in CI, restructuring the heaviest without dropping what they hold. That sets "The slow tests stay as they are" aside for `ArrivalTests.cpp` alone.

**Before.** CI run 50264233284, on main's code as it then stood, ran the client leg's 721 tests in four packed shards of 125, 121, 123 and 123 s. The 62 arrival tests are 374 s of those 492 s as their own durations sum, and seven of them are 242 s: `TheFilmIsTheSameAtAnyFramePace` 67 s, `ThePremiseNeverCoversTheStationTheShipOrTheWreckWhileItStands` 40 s, `TheEngineIsHeardFromTheBellsExitWhileItBurnsAndFromAheadOfTheEar` 39 s, `FromTheSideTheShipDocksSmallWithCommandsLockInTheFrameOnEverySize` 35 s, `NoFrameOfTheFilmBeginsTheRunButTheOneControl` 26 s, `TheRunsFirstSaveAfterTheArrivalIsTheSaveWithoutItByteForByte` 19 s and `ThePremiseIsToldInThreeLinesOneToAShotOnEveryDevice` 16 s.

**Where the time went.** Each of those tests showed the film frame by frame at 60 Hz to reach the moment it is about, some 7,800 frames a showing, and several showed it on three sizes. And a frame's cost, unoptimised, was mostly one function's: `GameApp::LitShare`, which samples 4,096 pixels of the view for the sky's dimming (D193), asked `NearBodyFacing` for each, and `NearBodyFacing` worked out again for every pixel what only the body and the camera change, the light's direction in the view among it. gprof, on the tests built with g++ at `-O0`, counted 31.7 million calls of it in one showing of the film.

**What changed.**

- **`LitShare` works out the body's part once a call** (`GameApp/BaseArt.cpp`, `NearBodyFrame`), and a sample already at 1 is not put to the body. This is the game's code, the base screen's as well as the arrival's. Each pixel's arithmetic is the old one's, in the same order. A harness that holds the old functions beside the new ones gave the same bits for 240,000 pixels, 56,248 of which meet the body, and for 12,000 views, 9,774 with something lit, built with g++ at `-O0` and at `-O2` on x86-64.
- **A test whose subject is a moment reaches it at four frames a second** (`ArrivalBench::StallTo`), and one whose subject is the frames themselves still draws every one: that no frame begins the run but the one control, that the arrival draws at the display's pace and stops when it rests, that every frame carries text, and the eases of the free look after a drag.
- **`TheFilmIsTheSameAtAnyFramePace` is what lets them.** It held the camera and every mesh's pose and lamp at seven moments, the same on a display at 60 Hz, one at 240 Hz and one stalled to four frames a second, each shown the whole film. It now holds those and every word drawn with its style, place and colour, every field of `ArrivalLayout` and every field of `ArrivalHearing`, at ten moments: each of the three lines as it stands, a shot with no line, the wreck's crossing, a second after the cut behind Command, the burn, the turn on the thrusters, the lock, and the control. The 60 Hz showing is still the whole film. Against it stand a showing stalled throughout and one that is stalled and then runs at 240 Hz for the three seconds into each moment.

**What is held less.** The 240 Hz showing was the whole film, 31,075 frames, and is now 7,500, the three seconds before each of the ten moments. Something that gathered from frame to frame over more than three seconds at 240 Hz, and came out the same at 60 Hz as at four frames a second, would now pass where it failed before. Between frames the arrival's screen keeps only what the player did, a skip, the press or a look round, and the shot it last drew; this test does none of the three.

**Measured.** On Linux, the preview's sources and the test file built with g++ 13 at `-O0` with the library's assertions on, one process, the 62 tests one after another, twice over:

| | First pass | Second pass |
|---|---|---|
| As it was | 137.4 s | 125.0 s |
| `LitShare` changed, the tests as they were | 91.0 s | 85.5 s |
| `LitShare` changed and the tests restepped | 22.5 s | 21.6 s |

That build stands in for MSVC's Debug and is not it. CI's own figures are from run 50269625433, this change's first: the 62 arrival tests are 35.3 s as their durations sum, where they were 374.2 s, `TheFilmIsTheSameAtAnyFramePace` 10 s where it was 67 s, and none of the other six named above over 6 s. The leg's test step took 37.1 s where it took 131.8 s, all 721 tests passing. Its shards ran 34, 19, 20 and 30 s: they were packed by the durations of the run before, which expected 107 s of each, and the next run packs by these.

**Tried and left out.** The pixel loop written out for a build that does not optimise: the spans indexed by hand, comparisons in place of `std::max` and `std::clamp`, and a `bool` with an out parameter in place of the `std::optional`. Together they took the last row from 27.1 and 26.7 s to 23.2 and 23.9 s, on the same machine in the same minutes. The game's code is not written for that build.

**Not done here.** `SystemScreenTests`, the leg's other slow suite, is untouched: its 100 tests took 20.4 s in the same Linux build before and after, since its time is not `LitShare`'s.

## What this forecloses

- **Tests run concurrently, in separate processes.** A test that touches the file system uses a folder named for that test, under the temp directory, and no other test uses that folder. On every branch open when this was written, all four tests that write files already do: `VectorZeroSaveArchiveTests`, `VectorZeroRunFileTests`, `VectorZeroVisitsTest` and `VectorZeroTruthTest`. No checker enforces this, so it is a review rule. The same goes for anything else process-wide and outside the process, such as a named mutex, a registry key or a fixed port.
- **No test may depend on another test having run first**, in the same suite or not. vstest never promised an order, and a shard now holds an arbitrary subset.
- **A compile error** shows up in the clang-tidy job as findings about a file that does not parse. The Windows job beside it reports the same error as a compile error. Before, clang-tidy ran only after the whole build had succeeded.
- **A shard's command line is bounded.** `RunTests.py` refuses a filter longer than 30,000 characters rather than letting `CreateProcess` truncate it. At about 75 characters a test and four shards, that is roughly 1,500 tests. Past that, the shard filter needs another shape, such as a filter by class for the classes with no long tests. *Amended (MvpPlan S4.18, 5 December 2026):* the limit was reached at 474 tests, not 1,500. Packing by duration puts the many short tests together, and in CI run 47527539124 one of four shards needed a 30,776-character command line. A shard whose filter would pass the limit now runs as consecutive vstest runs, each under it and each writing its own `.trx` in the shard's folder; the check that every listed test ran exactly once and passed reads all of them, as before.
