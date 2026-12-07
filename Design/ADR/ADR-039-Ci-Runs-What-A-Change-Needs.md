# ADR-039 — CI runs what a change needs

Status: proposed, 7 December 2026. Task: speed up CI, with four changes the owner chose.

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
| — Run clang-tidy, 221 files | 486 s |
| clang-format job | 30 s |

These are wall-clock step times from `gh api repos/{owner}/{repo}/actions/runs/47912305502/jobs`. The jobs run side by side, so the run's wall clock is the slowest of them, which was clang-tidy.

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

**Measured.** This pull request's own run, against 47912305502, by the same method:

| | baseline 47912305502 | this pull request, run <RUN> |
|---|---|---|
| what changed | — | <T> |
| Build (x64), for runner speed | 158 s | <T> |
| Run the tests | 149 s | <T> |
| native step | 180 s + 4 s publish | <T> |
| Debug\|x64 job | 523 s | <T> |
| Debug\|ARM64 job | 221 s | not run |
| Run clang-tidy | 486 s | <T>, whole tree |
| clang-tidy job | 569 s | <T> |
| whole run, wall clock | <T> | <T> |

This pull request changes `Build/RunClangTidy.py`, so its own run lints the whole tree by rule 1, and it does not show what item 1 saves.

- **Item 1.** It shows the fail-closed path working. What a `.cpp`-only pull request saves scales with the files it changes: the baseline is 486 s for 221 files.
- **Item 3.** This change touches code, so its run does not show the documents-only skip.
- **Item 4.** ARM64 ran in parallel with x64, so dropping it saves runner time, 221 s a pull request, and not wall clock.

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
