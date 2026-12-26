# ADR-053 — CI in legs, and the sweeps off pull requests

Status: accepted, 10 December 2026, and in `.github/workflows/build.yml` since (its legs); the logic legs are Release since 25 December 2026, with a nightly Debug run since the 26th. It read "proposed" until 17 December 2026. Task: make CI faster. The owner chose to split the x64 build into three legs, and to keep the Ruler's Desk sweeps but run them only on main.

## Context

On the last run of each kind before this change, the x64 job was the critical path. These are wall-clock step times from `gh api repos/{owner}/{repo}/actions/runs/<id>/jobs`.

| | pull request run 48611665740 (7952051) | push to main run 48614542481 (a51198a) |
|---|---|---|
| Debug\|x64 job | 723 s | 549 s |
| — Build | 295 s | 227 s |
| — Run the tests | 357 s | 238 s |
| — Smoke-test the application | 26 s | 23 s |
| Debug\|ARM64 job | not run | 196 s |
| build shape and clang-tidy job | 664 s | 478 s |
| — Run clang-tidy, whole tree | 585 s | 402 s |
| whole run, wall clock | 737 s | 573 s |

The pull request changed headers, so its clang-tidy linted the whole tree (ADR-039).

Three things set the time.

- **The tests run after the build, on the same four cores.**
- **About half the test time is five tests.** By the durations of PR #109's runs, `GameLogicTests` is about 1,240 s of the roughly 1,310 s of processor time the tests take, and the five `SweepTests` are about 650 s of that. `UnknownContactInbound` alone is about 200 s under contention.
  - The sweeps hold one design guarantee: every response of the catalogue is the best answer somewhere, and none is best everywhere (D57).
  - They hold it on the Arden scenario, which D86 keeps as the test scenario "for G1's sweeps".
  - The response catalogue and the governor they exercise are live in the first week. So the code they test is not retired.
- **A whole-tree clang-tidy is one job's four cores**, 400–590 s.

## Decision

**The x64 build is three legs, each a job on its own runner.** The `what changed` job now outputs the legs as a matrix, in place of the platforms.

- **Debug\|x64** builds the executable and the client's test suites, through the solution: `/t:VectorZero;Tests\GameAppTests;Tests\NeuronClientTests`, named in the workflow's `APP_TARGETS`.
  - It runs every test suite that `LOGIC_SUITES` does not name, and the smoke test.
  - It no longer builds `CommonLogicTests`, `GameLogicTests`, `NeuronCoreTests` or `NeuronServerTests`.
- **Debug\|x64 logic 1/2** and **2/2** each build the suites `LOGIC_SUITES` names, `Tests\<suite>` through the solution, and nothing else. Each runs its half of those suites' tests.
- **Debug\|ARM64** builds the whole solution, as before: on a push to main, and on a manual run that chooses it.

**How the logic legs split the tests.** `Build/RunTests.py --part K/N` takes the tests whose CRC-32, of the suite's name and the test's fully qualified name, modulo N, is K − 1.

- Every leg lists the same tests from the same commit, so every leg computes the same split. No state is shared between them.
- The parts are disjoint, and together they are the whole list, by construction.
- The durations each leg reads decide only how its own part is packed into shards. Within a leg the packing is as ADR-020 describes.
- Two legs that read different durations files cannot drop or repeat a test.

**A durations file per leg.** The cache key carries the leg (`test-durations-<configuration>-<leg>-<run>-<attempt>`).

- Each leg restores its own leg's latest file first, and any leg's next.
- `RunTests.py` now merges rather than replaces:
  - what the leg measured replaces what the file held;
  - a test the leg did not run keeps its old duration;
  - a test that a listed suite no longer has is dropped.

**Choosing suites.**

- `--suite NAME` runs only the suites named, and `--not-suite NAME` leaves those named out.
- A name that is no suite in the tree is a failure.
- The Debug\|x64 leg passes `--not-suite` for each logic suite, so it runs every other suite, a new one included.
- A new test project is therefore added to `APP_TARGETS` or to `LOGIC_SUITES` in the commit that adds it. Until then the Debug\|x64 leg fails, because the project's DLL "was not built" (ADR-020's existing check). It is never silently left out.

**A pull request does not run `SweepTests`.**

- `what changed` outputs `skip`, which is `SweepTests` on a pull request and empty otherwise. The logic legs pass it to `RunTests.py --skip`.
- `--skip CLASS` or `--skip CLASS.METHOD` leaves those tests out of the list before the split.
  - The log names each test left out.
  - A `--skip` that names no listed test fails the step, so renaming the class cannot turn it into a silent no-op.
- A push to main and a manual run run the sweeps.
- `ScaleTests`' `TheSweepsShortcutsChangeNothingItSees` is not skipped. Its "sweep" is the sensor sweep of ADR-009, which is live sensing code, not the Ruler's Desk.

**clang-tidy is two jobs.**

- `Build/RunClangTidy.py --part K/N` lints every N-th file, sorted by path, of the files it would otherwise lint, after `--changed-since` has chosen them. As amended by ADR-074, the parts are packed by the files' committed weights instead.
- The first job also runs the build-shape check, its boundary test and the G0 report's test.
- Both jobs restore the packages and compile the shader headers.
- ADR-039's configuration guard (#67) still checks `.clang-tidy` on the first file of the whole tree, before any filtering. A half left with no file to lint still refuses a configuration that would not load.

**Measured on this change's own pull request,** run 48616706765 (236b586). The change touched `Build/RunClangTidy.py`, so clang-tidy linted the whole tree, as the baseline pull request run above did, and the two runs compare like for like. Wall-clock step times from the same API:

| | job | Build | Run the tests | other |
|---|---|---|---|---|
| Debug\|x64 | 242 s | 167 s | 24 s | smoke test 16 s |
| Debug\|x64 logic 1/2 | 293 s | 169 s | 93 s | 208 tests, 4 shards |
| Debug\|x64 logic 2/2 | 257 s | 145 s | 60 s | 230 tests, 4 shards |
| build shape and clang-tidy 1/2 | 322 s | | | clang-tidy 192 s on 106 files; restore 49 s, shader headers 37 s |
| clang-tidy 2/2 | 193 s | | | clang-tidy 140 s on 106 files; restore 11 s, shader headers 15 s |
| whole run, wall clock | **337 s**, against 737 s | | | |

- **The split held.** The four logic suites list 443 tests; five `SweepTests` were left out by name, and the halves ran 208 and 230: 438, none dropped or repeated.
- **The logic halves beat the simulation**, 93 s and 60 s against under 110 s each. The simulation was conservative where it spread the unmeasured time evenly.
- **The x64 build did not shrink as much as the job.** Each leg's build is 145–169 s against the old 295 s, so building fewer targets saved about 40 %, not two thirds. Each logic leg still compiles the logic libraries, as this ADR foresaw.
- **On this run the critical path was `build shape and clang-tidy 1/2`**, not a test leg. Its halves hold the same number of files but took 192 s and 140 s of clang-tidy, and the first half also paid a slower package restore and shader compile. Main's run below reverses the order of the halves (170 s and 186 s), so the gap here was mostly runner variance, not the every-N-th-file split. On a pull request that changes no header, clang-tidy lints only the changed files and the test legs are the critical path again.

**Measured on main,** the merge's push run 48621192794 (721c7fc), with the sweeps and the ARM64 leg:

| | job | Build | Run the tests | other |
|---|---|---|---|---|
| Debug\|x64 | 258 s | 185 s | 23 s | smoke test 16 s |
| Debug\|x64 logic 1/2 | 370 s | 170 s | 169 s | 211 tests, 4 shards |
| Debug\|x64 logic 2/2 | 276 s | 126 s | 115 s | 232 tests, 4 shards |
| Debug\|ARM64 | 241 s | 211 s | | |
| build shape and clang-tidy 1/2 | 234 s | | | clang-tidy 170 s on 106 files |
| clang-tidy 2/2 | 261 s | | | clang-tidy 186 s on 106 files |
| whole run, wall clock | **385 s**, against 573 s | | | |

- **The sweeps ran, and the split held with them:** 443 tests listed, nothing skipped, halves of 211 and 232.
- **The critical path on main is `Debug|x64 logic 1/2`,** and the cause is the split, not one test. The name hash put three of the five sweeps (`ConvoyThreatened` 128 s, `SettlementUnderAssault` 125 s, `SupplyRunningLow` 95 s) and `EachNightOfTheSetKeepsItsMeasuredShape` (117 s) in the first half: four tests of 95–128 s on four shards. The second half drew `UnknownContactInbound` (106 s under less contention than the simulation's 200 s) and `SettlementThreatened` (69 s). So the halves ran 169 s and 115 s of tests.
- **The durations cannot even this out.** They decide only the packing within a half, not which half a test is in. Balancing the halves by duration would need the legs to share one durations file and agree on it, which the hash split was chosen to avoid. At about 55 s of possible gain on main alone, that is not worth it now.

**The second push to main,** run 48625060625 (657a9bb), 485 s wall clock against 573 s, shows how much of that is the runner. The same halves swapped places:
- **Debug\|x64 logic 1/2:** 210 s; Build 108 s, tests 74 s. Its shards were within a second of each other, at 69 s.
- **Debug\|x64 logic 2/2:** 463 s; Build 197 s, tests 200 s. `UnknownContactInbound` took 186 s alone in its shard, against 108 s on the first run.
- **The second half's runner was slower** by its build, about 1.8 times the first half's. `UnknownContactInbound` set main's floor.

The other legs: Debug\|x64 308 s, Debug\|ARM64 330 s, and clang-tidy 227 s and 193 s in its two halves. One run of each kind is not a mean, and a leg's time on main swings by up to about 1.8 times with its runner.

**clang-tidy's halves are not rebalanced by cost.** `RunClangTidy.py` prints each file's seconds and bytes after the run, slowest first, so the split can be read off a log. Measured on this ADR's own pull request, run 48639269806 (c3328c4), from those lines and the steps' times:

| Half | Files | Bytes | clang-tidy, summed over files | Median a file | The step |
|---|---|---|---|---|---|
| 1/2 | 107 | 1,538 KB | 1,289 s | 8.2 s | 331 s |
| 2/2 | 106 | 1,627 KB | 563 s | 4.1 s | 149 s |

- **The first half's runner was slower, not its files.** Its files cost about 2.2 times the second's on every kind of file: the libraries, their tests, the client and the logic alike. Yet its files hold less code, and the same mix of libraries and tests, since taking every second file of the sorted list deals each folder out evenly.
- **Bytes are a weak proxy for a file's cost.** `SweepTests.cpp` is 17 KB and took 20 s, and `Renderer.cpp` is 18 KB and took 77 s on the slow runner. A split by measured cost would need a committed table of costs that both halves agree on and that ages with every change. The halves' code already differs by under 6%, and the runner here cost 2.2 times.
- **What the halves do differ in is fixed.** The first half also checks the build shape, about 20 s of the boundary check and a second of the G0 report. In the four whole-tree runs before this one the halves took 192 and 140 s, 207 and 177, 170 and 186, and 227 and 193: the first half last in three, by 30 to 52 s. That is less than one runner's swing, and it is left as it is.

## What this forecloses

- **A change that breaks D57 can merge green.** Main's push shows it right after the merge, as main's ARM64 leg shows an ARM64-only break (ADR-039). Before merging a change to the governor, doctrine or the conflict rules, run the sweeps first: either with a manual run, or locally with `python Build\RunTests.py --suite GameLogicTests`.
- **ADR-020's "the slow tests stay as they are" is amended for `SweepTests` alone.**
  - No test is shortened, split or moved to Release.
  - The sweeps are not on a schedule either. They run on every push to main.
- **The logic libraries are compiled three times on x64:**
  - once by each logic leg;
  - once by the Debug\|x64 leg, which needs them for the executable.

  That is runner time, which a public repository's standard runners do not charge for, not wall clock.
- **On x64, nothing builds the whole solution in one job.**
  - Each project is built by some leg: the libraries and `VectorZero` by Debug\|x64, and the logic test suites by the logic legs.
  - The client's test suites are built by Debug\|x64.
  - A project that no target reaches, and that is not a test suite, would be built on x64 by nothing. Today there is none, because every library is reached by `VectorZero`. The ARM64 leg on main still builds the whole solution.
- **Eight jobs instead of five on a push to main, and seven instead of four on a pull request.** The two logic legs and the second clang-tidy half each pay a runner's start-up and their own package restore: about 30–60 s each, alongside the others rather than on the critical path.

## Amended: a leg reads only its own durations (18 December 2026)

The owner's choice of 18 December 2026, after the failed run that ADR-020's amendment of that day records.

**What was wrong.** The client leg's id was `x64`, so its restore key, `test-durations-Debug-x64-`, was also the start of both logic legs' keys, `test-durations-Debug-x64-logic-1-` and `-2-`. The cache answers a restore key with the newest entry that begins with it, so the client leg read the file of whichever x64 leg had saved last. Of its four runs before this change, three read a logic leg's file:

| Run | On | The file the client leg restored | What came of it |
|---|---|---|---|
| 50252257662 | #255, 6954b52 | `test-durations-Debug-x64-logic-2-50252257662-1` | packed 30, 623, 34 and 33 tests; the second shard killed at the deadline |
| 50254865534 | #255, b849076 | `test-durations-Debug-x64-logic-1-50252257662-1` | round-robin, 372 of 720 known; 175, 184, 97 and 136 s |
| 50256172676 | main, 369c1b0 | `test-durations-Debug-x64-50223492823-1`, its own | packed, 702 of 720 known; 88, 102, 108 and 132 s |
| 50259693239 | #258, 7176754 | `test-durations-Debug-x64-logic-2-50256172676-1` | round-robin, 372 of 721 known; 122, 135, 141 and 74 s |

The logic legs' restore keys begin no other leg's, and on the last two of those runs each restored its own file and knew every test it ran.

**The change.**

- The client leg's id is `x64-app`, so its key is `test-durations-Debug-x64-app-<run>-<attempt>`. No leg's id is now the start of another's, and a comment where the workflow lists the legs says that none may be.
- The second restore key, which took any leg's file, is gone. A leg with no file of its own deals round-robin (ADR-020). Since the amendment of ADR-020 another leg's file was taken for none in any case, unless it knew nine in ten of the leg's tests, and then what it knew was as old as its last visit to that leg.
- The logic legs' ids and keys are as they were, so their files carry on. Only the client leg starts over, once.

**Why not a new key for every leg.** A mark after the id in every key, which no id could hold, would keep the rule without naming it, but every leg would then start with no file. On run 50256172676, on main, the second logic leg ran 282 tests in 1,104 s, and four of them took 187, 146, 145 and 105 s. Packed from its own file its shards ran 277 to 281 s, against a deadline of 360 s. Dealt round-robin, any two of the four on one shard make 250 s or more before that shard's part of the other 521 s, so 380 s if the rest fell evenly. Whether the four fall on four shards when dealt in turn was not measured, and this change does not put it to the test. The client leg dealt round-robin ran 74 to 141 s a shard on #258 and 97 to 184 s on #255.

**What follows the id.** The leg's two artifacts are named by it, so they are `build-log-x64-app` and `test-results-x64-app`; nothing in the tree reads either by name. The job is named from the leg's `name`, which is unchanged, so the check is still "Debug|x64".

**Measured on this change's own runs.** Run 50261196689, the first, on 3fd7fb5:

- The client leg found no file: "Cache not found for input keys: test-durations-Debug-x64-app-50261196689-1, test-durations-Debug-x64-app-". It dealt its 721 tests round-robin, its shards ran 114, 127, 132 and 69 s, all 721 passed, and it saved `test-durations-Debug-x64-app-50261196689-1`.
- The logic legs restored `test-durations-Debug-x64-logic-1-50256172676-1` and `-2-50256172676-1`, main's, knew 239 of 239 and 280 of 280, and ran 189 to 239 s and 198 to 200 s a shard.

Run 50262942047, the second, on 4c38def: the client leg restored `test-durations-Debug-x64-app-50261196689-1`, the file its first run saved, knew 721 of 721, packed for 108 s a shard and ran 108, 100, 100 and 110 s. The logic legs restored the files their own first runs saved.

**Not done here.** A leg with no file deals round-robin, and for the second logic leg on main that may pass the deadline, as above. That is how a leg starts once GitHub has dropped a cache unused for seven days. A run that fails saves no file, because the step that saves it is skipped once a step has failed, so the next run would deal the same way. Nothing has shown this happen, and nothing here guards against it.

## Amended: four logic legs, and the Tessaly test split by book (25 December 2026)

Task: main's build was red, and the owner asked on 25 December 2026 for the cause and a fix that neither raises the six-minute limit nor skips a test.

**What was wrong.** Nine of main's twelve push runs of 22 December 2026 failed, the last of them run 51211240441 on b9b53e1. In each, one or both logic legs had every shard killed at the six-minute deadline. No test failed and none hung: the tests killed were still running, and the same tests passed on the runs between.

- **The logic tests had grown to fill the limit.** The two logic legs ran 524 tests on 20 December (run 50641521667) and 679 on 23 December. By each test's shortest time over main's last 45 push runs, the 679 are about 1,340 s of processor time on the fastest runner seen, 580 s in the first half and 760 s in the second: 145 s and 190 s a shard on four shards.
- **A runner is up to 2.8 times slower than the fastest.** Taking each test of 5 s or more against its shortest time, the median over a leg's tests was 1.0 to 2.8 on the 76 legs that passed, and 2.3 to 2.6 on the ten that were killed, measured on the tests that had finished. The build step on the same runner follows it: 61 s where `TheDelayAtTessalyKeepsItsMeasuredCount` took 114 s (run 50699862235), 107 s where it took 274 s (run 50700679019, seven minutes later). So a half that packs to 190 s a shard on a fast runner needs about 490 s on a slow one.
- **One test alone neared the limit.** `TheDelayAtTessalyKeepsItsMeasuredCount` ran a fortnight twelve times: two arms, on three streams, under two books. Over those 45 runs it took from 105 s to 291 s where it finished, and on run 51211240441 it was still running when its shard was killed. No split into legs can bring a shard under its longest test.
- **Nearly all of the time is the sensor sweep, unoptimised.** Built with g++ 13 at `-O0` and run under gprof, the Tessaly test, `ConvoyThreatened`, `ARunSavedInEachWaitEndsAsOneNeverSaved`, `ReliefStaysHomeWhereTheOrderSaysSo` and `EachReliefNightKeepsItsMeasuredShapeOnSaturdayAt2215` each spend 94 to 96 % of their time in `Universe::AdvanceTo`, and almost every event it fires is a `SensorSweep`: 11.2 of the Tessaly test's 11.2 million events, a sweep by each sensor every ten simulated seconds (`SENSOR_SWEEP_SECONDS`). Nothing in a sweep stood out as worked out twice, as `LitShare` did in ADR-020. A Release build of main's code, manual run 51719967060, ran the first half's 315 tests in shards of 5 to 8 s, and the Tessaly test in 4.8 s.

**The change.**

- **Four logic legs in place of two.** `LOGIC_PARTS` in the workflow is 4, and the legs are `x64 logic 1/4` to `4/4`, each `RunTests.py --part K/4`. By the same shortest times the four parts are about 215, 385, 365 and 375 s of processor time: at most 96 s a shard on the fastest runner, and about 270 s on one 2.8 times slower, against the 360 s limit.
- **A new leg starts from the file of the leg its tests came from.** A test's part is its hash modulo the number of parts, so the third and fourth of four hold tests that were the first and second's of two. Each leg carries a `seed`, the id of that leg, and reads the seed's durations when it has none of its own. Without it the two new legs would deal round-robin on their first run on main, which the section above leaves unguarded. A leg with a file of its own never reads another's, as before.
- **The Tessaly test is two tests, one for each book:** `TheDelayAtTessalyKeepsItsMeasuredCountWhenTheBookSendsTheDraft` and `…WhenTheBookReadsTheView`, as `NightTests`' relief nights are a test for each arrival. Each runs both arms on every stream and holds the same measured figures, and each logs its book's line for every stream. This sets "The slow tests stay as they are" (ADR-020) aside for this one test.
- **The limit is unchanged, and no test is skipped or shortened.**

**What this forecloses.**

- **Ten jobs on a push to main and nine on a pull request,** where there were eight and seven. Each logic leg builds the logic libraries again.
- **The margin is room to grow, not a cure.** The tests the logic legs run grew from 524 to 679 in three days, nearly all of them scenario runs of days or weeks, and the heaviest part is at three quarters of the limit on a slow runner. What would end it is the owner's choice and is not made here: running the logic suites optimised, or making a sweep that sees nothing cost less.
- **`UnknownContactInbound` is now the floor.** Over the same 45 runs it took from 82 s to 196 s.

**Measured on this change's own runs,** both on e24266f. Manual run 51720647969 ran the sweeps and the ARM64 leg, as a push to main does; run 51720656135 is the pull request's, without them. Wall-clock times from the same API and the legs' logs:

| | Manual run: Build | its tests | its shards | Pull request: Build | its tests | its shards |
|---|---|---|---|---|---|---|
| Debug\|x64 logic 1/4 | 90 s | 102 s | 86 to 97 s, 152 tests | 120 s | 137 s | 93 to 132 s, 151 tests |
| Debug\|x64 logic 2/4 | 88 s | 137 s | 127 to 133 s, 174 tests | 119 s | 209 s | 198 to 203 s, 173 tests |
| Debug\|x64 logic 3/4 | 93 s | 167 s | 108 to 160 s, 164 tests | 121 s | 204 s | 114 to 197 s, 162 tests |
| Debug\|x64 logic 4/4 | 73 s | 107 s | 100 to 102 s, 190 tests | 84 s | 91 s | 85 to 86 s, 189 tests |

- **The split held:** 680 tests listed, and the four parts ran 152, 174, 164 and 190 of them on the manual run. The pull request's parts are five fewer, the sweeps.
- **The longest shard was 203 s,** on the pull request's second leg. By the two Tessaly tests together, 103 s on the manual run and 166 s on the pull request against the 105 s of the fastest runner seen before, the manual run's third leg was on a runner as fast as any and the pull request's on one about 1.6 times slower. Neither run met one of the 2.3 to 2.6 times that were killed on main, so the slow runner's 270 s above is still a figure worked out, not one seen.
- **The new legs read their seeds' files.** The third leg restored `test-durations-Debug-x64-logic-1-51170320907-1` and knew 162 of its 164 tests, all but the two Tessaly tests; the fourth restored `test-durations-Debug-x64-logic-2-51211240441-1` and knew all 190. The two Tessaly tests took 51.9 and 51.1 s on the manual run and 83.0 and 82.9 s on the pull request, where they landed on one shard beside a third long test: 197 s, against 114 s for the lightest. The next run packs by what these measured.
- **Debug|ARM64** built in 144 s on the manual run. The whole manual run took 608 s by the wall clock and the pull request's 621 s.

## Amended: the logic legs run in Release (25 December 2026)

The owner's choice of 25 December 2026, between the two the amendment above left open: the logic suites are run optimised. The card the owner chose on gave the cost: that Debug's assertions and iterator checks no longer run on those suites in CI.

**The change.**

- **Each leg names its configuration.** `what changed` gives each leg a `configuration`: Release for the logic legs, Debug for the client's leg and ARM64. The checks are now `Release|x64 logic 1/4` to `4/4`; `Debug|x64` and `Debug|ARM64` keep their names. No check is required by name on `main`.
- **A manual run builds as a push does unless told otherwise.** Its `configuration` is `as a push` by default, and `Debug` or `Release` builds every leg in that one. The default was `Debug`, which would now run the sweeps slowly and differently from main.
- **The four parts, the six-minute limit and the list of tests are as they were.** The durations' keys carry the configuration, so no leg packs by the other configuration's times.

**What this forecloses.**

- **The debug runtime's checks on the logic suites.** The logic projects have no assertion of their own and no code under `_DEBUG`. What is lost is MSVC's: checked iterators and subscripts, and the debug heap. An index out of range in the core can now pass where it used to stop the test.
  - The client's leg still builds the logic libraries in Debug, and its suites and the smoke test's first week run them so. They do not reach all that the logic suites do.
  - A manual run with `Debug` runs the logic suites as before. It is worth one before merging a change that handles iterators, spans or indices in the logic libraries. Nothing in the pipeline asks for it. (Amended below: a nightly run on main does the same after the merge.)
- **A test source of the logic suites that compiles only in Release** shows on main's ARM64 leg, which builds the whole solution in Debug, and not on the pull request.
- **ADR-020's "moved to Release"** no longer holds for the logic suites.
- **What it gains besides time:** the core is tested as optimised code, which is what ships, though on x64 and not on ARM64.

**Measured on this change's own runs,** both on 99bcdb9, beside main's push run 51805053387 (b5c181d), the last with the logic legs in Debug. Manual run 51805282855 ran the sweeps and ARM64, as a push does; run 51805283713 is the pull request's, without the sweeps. Times from the same API and the legs' logs:

| | Main, Debug: Build | its tests | longest shard | Manual run, Release: Build | its tests | longest shard | Pull request, Release: Build | its tests | longest shard |
|---|---|---|---|---|---|---|---|---|---|
| x64 logic 1/4 | 115 s | 162 s | 157 s | 132 s | 13 s | 5 s | 164 s | 11 s | 5 s |
| x64 logic 2/4 | 116 s | 237 s | 231 s | 97 s | 10 s | 5 s | 131 s | 13 s | 6 s |
| x64 logic 3/4 | 123 s | 260 s | 249 s | 130 s | 16 s | 10 s | 129 s | 14 s | 9 s |
| x64 logic 4/4 | 116 s | 222 s | 215 s | 140 s | 14 s | 7 s | 161 s | 13 s | 7 s |

- **The same 680 tests ran and passed** on main and on the manual run, 152, 174, 164 and 190 a part, and 675 on the pull request, without the five sweeps.
- **`GameLogicTests` took 62 s, summed over its tests, against 3,135 s in Debug.** `UnknownContactInbound`, the longest, took 3.6 s against 208 s.
- **The longest shard is 10 s against the 360 s limit.** A logic leg is now nearly all build: 133 to 206 s a job, against 309 to 414 s in Debug.
- **The longest x64 test leg is now `Debug|x64`,** at 400 and 404 s. The logic legs no longer set how long a run takes.

## Amended: the logic legs in Debug every night (26 December 2026)

The owner's choice of 26 December 2026, over a weekly run and over leaving Debug to manual runs. It closes the gap the amendment above opened, a day late rather than not at all.

**The change.**

- **A scheduled run on `main` at 01:23 UTC** builds and runs the four logic legs in Debug, with the sweeps, and nothing else: no client leg, no ARM64, no clang-tidy and no clang-format, which main's push runs have done.
- **It is skipped when main has no new code.** `what changed` diffs `HEAD` against the commit of the last scheduled run that passed, and runs nothing when that is the same commit or only documents changed. With no such run, or no answer from the API, everything runs.
- **A night that failed is run again the next night,** whether main moved or not, because only a run that passed counts. A skipped night counts as passed, which is right: it skips only what an earlier night passed.
- The `what changed` job may now read the repository's runs (`actions: read`).

**What this forecloses.**

- **It blocks nothing.** It runs after the merge, and a red night is a run in the Actions list that somebody must look at.
- **The six-minute limit still stands on Debug.** Main's last Debug run held its longest shard to 249 s, and a runner can be slower than that one. A shard timeout at night is not a failed test, and the log says which it was. As the logic tests grow, the night will need more parts, not a higher limit.
- **The Debug durations are now kept by the nights alone.** GitHub drops a cache unused for seven days, so after a week without new code the next night deals round-robin, which is slower and may pass the limit; the night after deals the same way until one passes.
