# C-12: the owner's runs before the cut

**Status.** The leader's run sheet for plan item C-12, written on 14 December 2026, when band C's build items C-01 to C-11 were all on main. These are the runs only the owner can do, on the owner's own hardware. They come before C-13, the cut that fixes G0's build. Each step names the line that asks for it. A result goes where the step says, or to the leader, who records it.

## 0. The builds

**From CI**, which needs no Windows build machine (`AGENTS.md`, `build.yml`):
1. Open Actions, choose "Build", then "Run workflow" on `main`, with configuration **Release** and platform **both**.
2. When it finishes, download the artifacts `VectorZero-Release-x64` and `VectorZero-Release-ARM64`. Each holds `VectorZero.exe` and `msquic.dll`; keep the two files together.

A run on `main` is cancelled by the next merge to `main`, because both share one concurrency group. Start it when nothing is merging, or ask the leader to start it.

**Locally**, with Visual Studio 2026, from the repository root:

```
msbuild VectorZero.slnx /t:Restore /p:RestorePackagesConfig=true
msbuild VectorZero.slnx /p:Configuration=Release /p:Platform=x64 /m /v:minimal /nologo
msbuild VectorZero.slnx /p:Configuration=Release /p:Platform=ARM64 /m /v:minimal /nologo
```

The output is `<Platform>\Release\VectorZero.exe`. The ARM64 build cross-compiles on x64 and runs only on the ARM64 device.

**An old save.** A `Run.sav` this build cannot read is renamed `Run.sav.unreadable-<format>`, with a line in `Launch.log` in the run folder, and a new first week starts (`MvpPlan.md:79`, ADR-006). A save it can read is resumed, without the arrival: section 1 says how to start the week afresh.

## 1. The first week, on x64 and on the ARM64 tablet

Asked for by `MvpPlan.md:12` and `:79`, and by SA.5's "done when" (`MvpPlan.md:31`).

- Start the week from an empty run folder, so that it opens on the arrival (D298). A folder that holds a saved run resumes it on the lit station, and the arrival never plays. Before the first launch, rename `%LOCALAPPDATA%\VectorZero\FirstWeek` if it exists (to `FirstWeek-old`, say), then launch with no options. The run lives in that folder. Or launch with `--run` and a folder that does not exist yet.
- The arrival plays once, at that first launch, and the run begins when the station is brought up. Every later launch from the same folder resumes the run.
- Play it as a player would, in real time, visiting when the game says the next news comes. One run per device is the plan. `--run <folder>` can put one run in a folder both devices reach.
- Afterwards, run `python Tools/G0Report/Report.py "%LOCALAPPDATA%\VectorZero\FirstWeek"` (Python 3.11 or later) and send the leader its output. Also send anything that looked wrong, with the device and the day.

## 2. The look on the device

Asked for by `Archive/UIImprovementReview.md:85` and `:87`, ADR-047, and ADR-045's owner's review.

- The night fill, the lights, the halo, and the translucent panel over the real shader, on the GPU of each device.
- The tablet's stats column, against [Mockups/UIReview/outpost-tablet-stats-clear.png](https://github.com/Zwaliebaba/VectorZero/blob/c7a5750be499171e754f780fe4317bb2b46d8039/Design/Mockups/UIReview/outpost-tablet-stats-clear.png).
- **The red's contrast on a panel (D207):** `#DB7272`, or keep today's red. This is a decision; tell the leader which.
- **The 3D view, reviewed** (ADR-045). Its GPU cost was estimated, not measured. Say whether it stutters on the tablet.

## 3. The system map on hardware, H1 to H9

These are in `Playtests/SystemMapHardware.md`. Its table says what to do and what must hold. Fill in the Result cell of each row, with the device and the build.

Run them on a run of their own, so the first week's folder stays clean:

```
VectorZero.exe --dev --run "%LOCALAPPDATA%\VectorZero\Hardware"
```

Start the run from the developer page's new run. It opens on the arrival (D315): watch it or skip it, bring the station up, then open the developer page again and go to day 2 08:26. H6 judges the art. H9 is H1 to H3 again on the Release builds of both platforms. The lines under the table (a pinch across the Operations panel, Tab order, the scale readout and the footer's words) are checked on the same run.

## 4. Stage B's parts that were built but not run

`MvpPlan.md:52` to `:62` mark these built and tested but never run on a device. They come after the first week, so reach them on the `--dev` run of step 3, at the developer speed. Check that each does what its ADR says:

| Part | What to see | ADR |
|---|---|---|
| SB.6, 4th | a request card; Send, Alter | ADR-062 |
| SB.6, 5th | leave to found, and Splint in Marrow's group | ADR-063 |
| SB.8, 1st | the seat's ships drawn on their flights | ADR-065 |
| SB.8, 2nd | a far colony fading as its report goes late | ADR-066 |
| SB.8, 3rd | the opening on the system map once a far colony is held | ADR-067 |
| SB.9, 1st to 3rd | the far colony's plan, Alter and Send on a project request | ADR-068, ADR-069, ADR-071 |
| SB.11 | the chamberlain's hints for B's firsts | ADR-070 |

## 5. What the leader needs back

- G0Report's output for each device.
- The H table filled in.
- The red: `#DB7272` or keep.
- A line for each item in sections 2 and 4: fine, or what was wrong.

A fault found here is fixed before the cut. A fault that changes the first week's save also means SB.2's fixture is written again (`MvpPlan.md:43`).
