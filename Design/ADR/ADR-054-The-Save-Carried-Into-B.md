# ADR-054 — The save carried into B

Status: accepted for review, 10 December 2026; amended by SB.10 (ADR-058): a lifted run gains B's raid on the colony in `HostedRun::Restore`, not in the loader, which still lifts format 13 byte for byte. SB.2, the save carried forward (D142), begun ahead of G0's newcomer by D237. The owner chose on 10 December 2026 to fix stage A's format at main's format 13 now, rather than after the device runs.

## Context

B continues each player's own run (D142): weeks 2 to 4 are played on in the run week 1 began, in B's build. That asks three things of the save:

1. **B's build must read A's save.** Universe format 13 is what A's build writes (ADR-006, "Universe format 13: moons"), and D193 moved B's own format on to the next number.
2. **B must be free to extend its own format** without touching A's, as A extended format 12 in place.
3. **A save opened weeks later must not catch up those weeks** (D155). The run's clock is the wall clock (ADR-015), so a save written on day 7 and opened in B's build three weeks later would run 21 days of sim time unplayed.

SB.2 needs a fixture written by the build A's format is fixed at. G0's device runs were to fix that build. D237 moved G0's newcomer to a combined test through day 28, so no player outside the repository will hold an A save. Fixing A's format now costs, at worst, writing the fixture again if a fix found on the device changes A's save.

## Decision

**Universe format 14 is B's.** `GameLogic::UNIVERSE_FORMAT` is 14, and a save is always written in it. The loader reads format 14 and stage A's format 13 (`STAGE_A_UNIVERSE_FORMAT`), and refuses every other, format 12 included. A format-12 save on a device was already lifted to 13 by the first launch of A's later builds, so nothing playable is lost.

**Format 13 is lifted as it is.** B's new state, the colony, the freighter, convoys between groups and the governor's plan, starts empty, and nothing of it exists yet. So format 14 is format 13 with its number changed. Each of B's tasks that adds state adds it to format 14 in place, by ADR-006's "What comes next", and states what a lifted save starts with. That holds until a format-14 save leaves the repository. Figures B retunes (D153) are derived from the levels where they are read, as a store's limit already is, so SB.10 changes no saved byte.

**The universe says which format it was read from** (`Universe::LoadedFormat`, not saved), and the run host says whether the run was lifted (`HostedRun::RestoredFromStageA`).

**D155: a lifted run resumes where it was saved.** When `VectorZero.exe` loads a lifted run, the run file's clock anchor is replaced by `GameApp::ResumeWhereSaved`. The new anchor puts the run's saved moment at the wall time of the launch, at the saved anchor's speed. The run's next save writes format 14 with that anchor, so the move happens once.

**The pause is logged.** `GameApp::BuildPause` makes a `build-pause` row of `Milestones.csv`, at the saved moment, with the detail "paused from *local time* to *local time*". The first is when the saved anchor put the saved moment, and the second is the launch. Each is in the player's local time at its own offset, as `Visits.csv` dates visits (ADR-038). The run host logs it with the next `WriteLogs`, once a run (`HostedRun::NoteMilestone`). **`Tools/G0Report` leaves the pause's days out of returns:** a visit after it is dated as if the run had gone on from the day it was saved.

## Tests

- **`GameLogicTests`' `CarriedSaveTests` (4).** The fixture `StageASave.h` is a first week's universe saved at 19:00 on day 7, written by main at a51198a. Its player queued a Lab and Mine 2, set a standing answer, and researched the settler ship and the guard ship.
  - It loads in B's build, reads as format 13 at day 7 19:00, and saves as format 14 with no other byte changed. Loaded again, it has the same state hash.
  - Running from it to day 10, and running part way, saving, loading and catching up to day 10, give the same hash (ADR-005).
  - Formats 12 and 15 are refused.
  - The run host restores it as a lifted run, and writes the pause row it is given. A run restored from its own format-14 save is not lifted.
- **`GameAppTests`' `RunFileTests`.** One new test: `ClockAnchor::WallAt`, a lifted anchor that reads the saved moment at the launch and runs on at speed 1, and the pause row's name, time and detail.
- **`FirstWeekTests`.** A format-12 save, which loaded until now, is refused. Three tests that pinned format 13 in a save now pin 14.
- **`Tools/G0Report/TestReport.py`.** One new case: a visit three weeks after a pause that began on day 7 counts for day 7.

## What it forecloses

- Starting B as a fresh run, or at a scripted charter (set aside by D142).
- Reading format 12 in B's build.
- A lifted run catching up the time between builds.

## Not done here

- **The fixture is main's, not the device-run build's.** If a fix found on the device changes A's save, write `StageASave.h` again from that build. The header says how.
- **`World::Serialize` still reads format 12's lone groups**, which no save can now reach. It is left as it is until B next changes that section.
