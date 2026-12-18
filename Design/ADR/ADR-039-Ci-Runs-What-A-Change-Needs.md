# ADR-039 — CI runs what a change needs

Status: accepted, 7 December 2026, and in `.github/workflows/build.yml` since (its "what changed" job). It read "proposed" until 17 December 2026. Task: speed up CI, with four changes the owner chose.

## Context

On run 47912305502, a pull request from `claude/stage-a-opportunities`, the jobs of `.github/workflows/build.yml` took:

| Job and step | Time |
|---|---|
| Debug\|x64 job | 523 s |
| — Build | 158 s |
| — Run the tests | 149 s |
| — Capture the native dashboard | 180 s |
| — Publish native review evidence | 4 s |
| Debug\|ARM64 job | 221 s |
| — Build | 191 s |
| build shape and clang-tidy job | 569 s |
| — Run clang-tidy, 205 files | 486 s |
| clang-format job | 30 s |

These are wall-clock step times from `gh api repos/{owner}/{repo}/actions/runs/47912305502/jobs`. The jobs run side by side, so the run's wall clock, 582 s, is the slowest of them, which was clang-tidy.

Three things cost time:

- **clang-tidy linted every `.cpp` on every pull request**, including the ones it did not touch.
- **The native step took six screen captures of the old Ruler's Desk** for review, and pushed them to an `evidence/dashboard-pr-<n>` branch. SA.9 retires that desk, and nobody reviews those captures any more.
- **A pull request that changes only documents ran the whole Windows pipeline.**

## Decision

**A first job decides.** The `what changed` job runs on Linux, in seconds, and outputs two values that the Windows jobs read:

- `code` is false only when every path in the change is under `Design/` or ends in `.md`.
  - A pull request diffs against its base, `base...HEAD`.
  - A push diffs `before..HEAD`.
  - A manual run counts as code.
  - When the diff cannot be worked out, `code` is true. That covers a branch's first push, whose `before` is all zeros, and a force-push whose `before` has gone.
- `platforms` is:
  - `["x64"]` for a pull request;
  - both platforms on a push;
  - on a manual run, what its new `platform` input chooses: `both`, `x64` or `ARM64`.

Path filters (`paths-ignore`) were not used. A pull request that changed only documents would then have had no workflow run at all, and so no check.

**1. On a pull request, clang-tidy lints the `.cpp` files the pull request changes.**

- `Build/RunClangTidy.py --changed-since <base>` diffs `<base>...HEAD`. The workflow passes the pull request's base commit.
- The whole tree is linted instead when the change touches any of these, because each can change the findings in a `.cpp` file the change does not touch:
  - a header;
  - a project file or its filters;
  - the solution;
  - a `.props` or `.targets` file;
  - `packages.config`;
  - `.clang-tidy`;
  - anything under `Build/`.
- The diff failing also lints the whole tree. It fails closed.
- Pushes to main and manual runs lint the whole tree, as before.
- #67's guard is unchanged: the configuration is checked on the first command before any filtering.

**2. The native step is the two application smoke runs and nothing else.**

- The real `VectorZero.exe` runs under `ApplicationSmoke.exe` twice:
  - on the first week, from an empty run folder;
  - under `--desk`, from the transit fixture.
- `BuildNative.ps1` still builds the native driver, because `--desk` needs the fixture that the driver writes.
- The six desk captures are gone: standing, local, system, activity, the two selected-* captures, tablet and phone. So is the evidence branch push.
- The build job is back to `contents: read`.
- The two smoke results upload as the `application-smoke` artifact.

**3. A change that touches only documents skips both Windows jobs.** `clang-format` still runs, and so does the deciding job, so every pull request has checks. GitHub reports a skipped job as passing, so a required check is not left waiting.

**4. A pull request builds x64 only.**

- ARM64 builds on every push to main.
- A manual run can choose ARM64.
- The owner chose this against the conductor's recommendation, because ARM64 is the build that ships.
- The safeguard is the push to main: a break that is only on ARM64 shows there, right after the merge.

**Measured.** This pull request's own run, 47918240489, against 47912305502, by the same method. The native step is broken down by the timestamps in the job's log. PowerShell prints a command's output when it ends, so each part is read from one command's end to the next's.

| | baseline 47912305502 | this pull request, 47918240489 |
|---|---|---|
| what changed | — | 11 s |
| Build (x64), for runner speed | 158 s | 264 s |
| Run the tests | 149 s | 312 s |
| native step | 180 s, and 4 s to publish | 273 s |
| — `BuildNative.ps1`'s build of the solution | about 148 s | about 247 s |
| — the native driver and `ApplicationSmoke.exe` compiled | about 22 s | about 14 s |
| — the six captures and the two smoke runs | about 9 s | about 7 s, smoke runs alone |
| Debug\|x64 job | 523 s | 890 s |
| Debug\|ARM64 job | 221 s | not run |
| Run clang-tidy, 205 files both times | 486 s | 236 s |
| clang-tidy job | 569 s | 297 s |
| whole run, wall clock | 582 s | 908 s |

**What the run shows.**

- **Runner speed decides the wall clock, not this change.**
  - The x64 runner of this run was about 1.7 times slower than the baseline's: its build took 264 s against 158 s, and its tests 312 s against 149 s.
  - The clang-tidy runner was about twice as fast: the same 205 files took 236 s against 486 s.
  - So the x64 job became the critical path, and the run took longer than the baseline. Neither figure is a saving or a cost of this change. ADR-020 saw variance of 1.5 times between runs on the same commit.
- **Item 2 bought a few seconds, not minutes.**
  - The six captures took about 5 s of the baseline's 180 s, and the evidence push 4 s.
  - Most of the native step is `BuildNative.ps1` building the whole solution again: about 148 s of 180, and 247 s of 273 here. It is a full rebuild, every `pch.cpp` and test included, immediately after the Build step built the same configuration. The likely cause is the environment it imports from `VsDevCmd.bat` differing from the one the Build step ran in, but that is not confirmed.
  - Removing that rebuild is the saving still on the table. It is a change to Tools/ScreenPreview/BuildNative.ps1, since removed (below), which this task was not to restructure, and it is left for the owner to decide.
- **Item 4 saves runner time, not wall clock.** ARM64 ran in parallel with x64, so dropping it from a pull request saves its 221 s of runner time and nothing off the run's length.
- **Item 1 is not shown by this run.** This pull request changes `Build/RunClangTidy.py`, so its run linted the whole tree by rule 1, and the log says so: "every file, because Build/RunClangTidy.py changed". That is the fail-closed path working. What a `.cpp`-only pull request saves scales with the files it changes, against 486 s for 205 files in the baseline, and shows on the next such pull request.
- **Item 3 is not shown by this run.** This change touches code, so its run does not show the documents-only skip. The deciding job took 11 s, and the Windows jobs started 2–3 s after it finished.

## What this forecloses

- **A pull request no longer proves that ARM64 builds.**
  - A change that breaks only ARM64 can be merged green, and main goes red on the push that follows.
  - Before such a merge, a manual run with `platform: ARM64` or `both` is how to check.
  - Main's ARM64 leg is the shipping gate, and a red one there is fixed before anything else merges.
- **On a pull request, a finding that lives only in a `.cpp` file the pull request did not change goes unreported until main's push lints the whole tree.**
  - A header change lints everything, so a finding can only appear in an untouched `.cpp` through something outside the list in rule 1, such as a new clang-tidy release. The version is pinned.
  - If such a case turns up, its path or suffix goes on that list.
- **The desk's screen captures are no longer produced or published.**
  - Review of how a screen looks is a run of the executable, as `AGENTS.md` §3 already requires.
  - The `evidence/dashboard-pr-<n>` branches already pushed stay as they are. No new ones are made.
- **A document-only change is not built.** Markdown under a project folder is not compiled, so nothing it changes can break the build. A future build step that reads a `.md` file would have to come off that list.

## Amended: no second build of the solution

The owner read the measurements above and decided, on 7 December 2026, to remove Tools/ScreenPreview/BuildNative.ps1.

- The workflow's step "Smoke-test the application" compiles the two tools itself:
  - `NativeDriver.exe` from `Driver.cpp` and `NativePreview.cpp`, with the six libraries the Build step made;
  - `ApplicationSmoke.exe` from `ApplicationSmoke.cpp`, with `user32.lib`.
- It uses the flags `BuildNative.ps1` used. It never runs MSBuild.
- It imports the `VsDevCmd.bat` environment only when the compiler or its `INCLUDE` is not already set. `setup-msbuild` puts MSBuild on the path, not the compiler.
- The two smoke runs, and the fixture the driver saves for `--desk`, are as they were.
- `Tools/ScreenPreview/README.md` gives a developer the same two compiles after a solution build. There is no script in place of the one removed.

**Measured.** On this amendment's pull request run, 47923619944, against 47918240489, by the same method:

| | 47918240489 | 47923619944 |
|---|---|---|
| Build (x64), for runner speed | 264 s | 216 s |
| native step | 273 s | 26 s |
| native step, scaled to this run's runner by the Build step (273 × 216 / 264) | 223 s | 26 s |
| Debug\|x64 job | 890 s | 526 s |
| whole run, wall clock | 908 s | 539 s |

- **The native step now takes about 200 s less on the same runner.** That is the amendment's saving, measured once. Scaled the same way against the first baseline, 47912305502 (180 × 216 / 158), the step went from 246 s to 26 s.
- **What is left of the step**, read from the timestamps in its log:
  - about 5 s to import the environment;
  - about 16 s to compile the two tools;
  - about 10 s for the two smoke runs.
- **The same run is the first to show item 1.** It changed only the workflow, two Markdown files and the deleted script, so no `.cpp` file. Its clang-tidy linted none: "4 path(s) changed since 1e4630f…; linting the 0 .cpp file(s) among them". The step took 0 s, and the clang-tidy job 64 s, against 569 s and 297 s before.
- **None of these figures is a sample of more than one run.**

## Amended by ADR-053: legs in place of platforms

`what changed` outputs the Windows legs instead of the platforms: Debug\|x64, Debug\|x64 logic 1/2 and 2/2 on x64, and Debug\|ARM64. Which platforms run is decided as above. It also outputs `skip`, which leaves `SweepTests` out of a pull request's tests. clang-tidy runs in two halves, and the configuration guard of rule 1 still checks the whole tree's first file before any filtering.

## Amended by SA.9: one smoke run

SA.9 retired the Ruler's Desk, its screens and `--desk` (D117), on 8 December 2026. The native step is now one smoke run:

- The real `VectorZero.exe` runs under `ApplicationSmoke.exe` once, on the first week, from an empty run folder. `application-smoke.json` records it; `application-smoke-desk.json` is no longer written.
- The step compiles `ApplicationSmoke.exe` alone, with `/INeuronCore` for `WindowsHeaders.h` and `user32.lib`. It no longer compiles `NativeDriver.exe`, which was needed only for the `--desk` fixture, and no longer links the six libraries. `ApplicationSmoke.exe` no longer takes `--desk`.
- The native driver stays a developer's tool (`Tools/ScreenPreview/README.md`), without its seat-screen scenes or its `fixture:` action.

**Not measured.** The step's new time is not yet read from a run; the compile it drops was part of the "about 16 s to compile the two tools" above.
