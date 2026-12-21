# G0's day 0: the owner's runs (C-12)

**Status.** The leader's run sheet for plan item C-12, written on 14 December 2026 for C-01 to C-11, rewritten on 18 December 2026, carried past C-44 to C-54 on 20 December 2026, and written for station work, C-56 to C-67, on 21 December 2026 (C-64). By the owner's choice (D339), the runs are no longer a step of band C: they are made at G0, on band C's finished build, as part of G-01. This sheet is the owner's own sitting on G0's day 0, on x64 and on the tablet, on the build with station work (D382), and what it finds may still go into the build (D339). The build is cut after it, once its fixes are in; the gates are then the owner's alone (D372). The figures C-14, C-30, C-31 and C-33 wait on stand in the build at their present values until then. Each step says what to do, what to judge, and where the result goes; section 12 collects them.

## 0. The builds

**From CI**, which needs no Windows build machine (`AGENTS.md`, `build.yml`):
1. Open Actions, choose "Build", then "Run workflow" on the cut build, with configuration **Release** and platform **both**.
2. Download `VectorZero-Release-x64` and `VectorZero-Release-ARM64`. Each holds `VectorZero.exe` and `msquic.dll`; keep the two files together.

**Locally**, with Visual Studio 2026, build `VectorZero.slnx` for `Release|x64` and `Release|ARM64`, after `msbuild VectorZero.slnx /t:Restore /p:RestorePackagesConfig=true`. The output is `<Platform>\Release\VectorZero.exe`; the ARM64 build runs only on the tablet.

**Every measure below is on a Release build.** Plug the tablet in, set Windows' power mode to Best performance on both machines, close other programs, and leave the display at its own resolution and refresh rate (`Tools/StationModels/README.md` section 7). Note the device, build, resolution and refresh rate with each figure.

**An old save.** A `Run.sav` this build cannot read is renamed `Run.sav.unreadable-<format>`, with a line in `Launch.log`, and a new first week starts (`MvpPlan.md`, "Paused, 7 December 2026": "The owner's to-dos"; ADR-006). A save it can read is resumed, without the arrival.

## 1. The order of the sitting

Take them in order, section 5 after the first launch's checks, since it takes the machine over; section 10 is on the `--dev` run, and section 11 comes last. A fault is fixed in the build before it is cut (D339); one that changes the first week's save means SB.2's fixture is written again (`MvpPlan.md`, "Paused, 7 December 2026": SB.2).

## 2. The first launch

Asked for by `MvpPlan.md`, "Paused, 7 December 2026".

1. Start from an empty run folder, so that the game opens on the arrival (D298): rename `%LOCALAPPDATA%\VectorZero\FirstWeek` if it exists, then launch with no options. A folder that holds a saved run resumes it, and the arrival never plays.
2. Read the launch's timeline in Visual Studio's output window and write down the milliseconds to the first Present on each device. CI's WARP figure is 458 ms in Release; neither of your machines is measured (ADR-081). Check that the window is dark from the moment it opens, with no white screen.

Record the figures with the leader, who writes them to ADR-081.

## 3. The arrival film

About two minutes (D330, `Game/Station.md` section 5; ADR-073, "Amended, 17 December 2026: the arrival as a film"). Watch it whole once on each machine.

1. **The cuts.** Nine shots in hard cuts, at film times 0, 9.0, 26.0, 40.0, 51.0, 64.0, 76.0, 95.5 and 109.2 s, then a last cut at 121.7 s to the whole station, still, as the base screen rests. The control begins to come up at 123.2 s and is whole at 123.8 s (ADR-073, "The shots" and "The clock", as amended for D397). Judge each cut. A drag turns the camera within a shot and a cut brings it home (D338).
2. **The premise.** Under "Skip", read the first line at 1.2 to 8.5 s, the second at 26.5 to 32 s and the third at 34 to 40 s (D397). Listen for the end of "home". Check again muted. Leave the mouse over the picture for 1.5 s, move onto Skip, change focus and return. Check the arrow returns immediately and the first click works.
3. **The wreck.** It crosses Hollin's face in shot 3, between 26.0 and 40.0 s, larger and alone since C-44, with the premise's second line gone before it reaches the disc, and it is in no other frame (D333, D351). Judge that it reads as dead: sunlit, not a silhouette, with no light of its own (D338).
4. **The warm-up (D334).** In shot 6 the core's face reads grey at about 66 s, salmon at 69 s, pale yellow at 72 s and white at 75 s. It must not read dark, red, then white.
5. **The ember.** Docked, in shade: white for about 14 s after the cut-off, orange about 17 s, red at 18 and 19 s, gone by about 21 s (ADR-073, D333).
6. **The course.** Burn from 87.2 s, cut-off at 97.2 s, docked at 107.2 s. Check the empty collar at 51 to 64 s against its position at contact. Judge that the turn-over reads as one true course and the ship does not run into Command.
7. **Skip, and reduced motion.** Skip at a few points; the run begins only by the control. With Windows' animation reduction on, a new run must land at the lock with the whole premise and the control, no shot played (ADR-073, D331).
8. **Its cost.** With `--frame-log` on the tablet, take the mean and most of the arrival's frames as section 4 does.
9. **The film's end and its words (Plan C-44; D351, D352, D353).** The cut to the whole station in place of the draw-back, and the station waking in order over 6.5 s. The premise's second line names StarWatch and breaks at its comma. "Your charter: restore the outpost." stands over the one control, on a plate of the control's width. Judge the look and the sound, and how the charter's line is drawn (D353).
10. **The camera's moves (Plan C-45; D354).** One authored move a shot, eased from rest to rest, and a late follow where the camera follows the ship. Each move is the leader's reading and none has been seen on a GPU: judge each shot's move, whether it reads as operated, and its pace.
11. **The engine seen (Plan C-46; D355).** The core's face with a hotter middle, a cooler rim and its fuel assemblies, seen from 65.2 to 79.6 s and from 104.8 to 119.2 s and white between; its light on the inside of the bell; and a faint plume while the engine burns, seen from the side for 1.7 s. The bell's inner wall is dark and ribbed (C-48) and a chamber stands behind its throat (C-52). The coolers, the light's reach and the plume's amount are the leader's readings: say what is wrong. The light's and the plume's cost on a GPU is unmeasured: read the frame times of step 8 through the burn, 87.2 to 97.2 s.
12. **Sky continuity (ADR-052).** On the hardware adapter, inspect the upper-left violet cloud at film 26.4 s. Check that no straight diagonal divides it. Follow a small group of stars beside Hollin at 33 s and through the pullback at 81 s. The group should expand or contract smoothly around the camera axis, without stars exchanging places. Repeat with a drag and compare against the fixed lens at 88 s.

Record: a line each for 1 to 7 and 9 to 12, per device, with the leader; the frame times go to ADR-073, "Not done here".

## 4. The station's frame times

ADR-072, "The cost of a frame". Plan C-14 names what is open: the Shield's figures on x64 measured (RTX 4070), the rest of x64 and the tablet open.

Launch `VectorZero.exe --frame-log` under a debugger or DebugView with its output saved, on the device's own screen, and open the home base's Outpost tab. Each line is `Vector:Zero frame: CPU … ms, GPU … ms, N glyphs, station … ms`; the GPU's times come two frames late.

1. **Turning:** drag across the station for ten seconds or more. **At rest:** let go and take the last four frames before the screen stops asking. Take the mean and the most of each column.
2. Do both on x64 with four samples off, and on the tablet with them off and on. Four samples need a build with `STATION_MULTISAMPLE` true in `GameApp/Client.cpp`.
3. **The Shield's glow:** with a Shield built, the mean of 120 frames at rest with it on screen, and again during a strike, on both devices, four samples off and on (ADR-072, "The glow, not yet measured"). 
4. **The battery (D306):** on the tablet, on battery, an hour with a built Shield on screen and nothing else moving, then an hour with it off screen. Write down the share of the battery each took.
5. **Judge on the tablet** whether the fine parts, the truss most of all, alias without four samples and whether four are enough, and the video memory the depth and four-sample targets take. **Decide** whether four samples ship (ADR-072; Plan C-23).

Record: the figures go to ADR-072's tables; the decision to the leader, who logs it.

## 5. The lamps, the textures and the star's shadows

ADR-078, ADR-079 and ADR-080 (D319, D320, D321; Plan C-30, C-31, C-33). The game measures itself: three runs on each machine, about 830 frames, some 14 seconds; touch nothing. The steps are in `Tools/StationModels/README.md`, sections 7 and 8.

1. **Lamps and star's shadows:** `VectorZero.exe --measure-lights` (or **Measure the lamps' lights** on the developer page), three times on each machine. It writes `LightMeasure-<date>-<time>.json` to the run folder. A red line naming lights with no shadow map should not appear.
2. **Textures:** `python Tools\StationModels\MakeTextureMeasure.py C:\VZ\TextureMeasure` (never into `GameData`), then `VectorZero.exe --measure-textures C:\VZ\TextureMeasure`, three times on each machine, and `--measure-lights` once on the same build for the figures without images.
3. **The light limit of 8 a part (ADR-078).** 52 of the full station's 60 parts meet more than eight lights. Judge from the pictures and figures whether eight is enough or the count or reach must come down.
4. **The seeds' brightness (ADR-078, Plan C-30).** Judge each part's lamps on the device and say which are too bright or too dim; you tune them in Blender.
5. **The textures' byte budget (ADR-079, Plan C-31).** From their GPU memory (about 400 MiB for the measure's 75 images by arithmetic), the mipmaps' time and the folder's reading time, set how many images, how large, and whether a normal map should be RG8 or the images compressed.
6. **The star's shadows (ADR-080, Plan C-33).** Read `starShadow`: the pass at rest (should be none), the drag's remake as median and 95th percentile, and the map's memory. **Choose** between the 2,048² map kept, a 4,096² map (32 MiB, halves the texel), and two fixed maps (one over the core's 150 m, one over the whole). Judge the Dock's close view of a full station.

Record: send the files; the leader writes the figures to the three ADRs and logs your choices.

## 6. The look on the device

Asked for by `Archive/UIImprovementReview.md:85` and `:87`, ADR-047, ADR-045 and `Game/Station.md` section 9.

1. **The lit look** (`Game/Station.md` section 9, "Open, for the owner"). On each device, lit and dark: the lamps' light on hulls and ships, the star's shadows, the textures, the Shield's glow. Say what is wrong, by part.
2. **The night fill, the lights, the halo and the translucent panel** over the real shader, on each GPU.
3. **The tablet's stats column**, against [Mockups/UIReview/outpost-tablet-stats-clear.png](https://github.com/Zwaliebaba/VectorZero/blob/c7a5750be499171e754f780fe4317bb2b46d8039/Design/Mockups/UIReview/outpost-tablet-stats-clear.png).
4. **The red's contrast on a panel (D207):** `#D36767` is 4.18:1, under AA for body text; `#DB7272` is 4.71:1. Compare on each device and **decide**: lighten it, or keep today's.
5. **The 3D view** (ADR-045). Its GPU cost was estimated, not measured: does it stutter on the tablet?
6. **The models' corrections (Plan C-47 to C-54; `Reviews/2026-12-18-Models`).** None has run on a GPU, and every picture they were judged by is the software preview's. On each device judge: an unlit lamp as a dark lens; the free site and the build frame with their patterned tiles; the seat's ship's rebuilt hull; the raiders at 750 m in a siege; the accent's stronger blue and where it sits on the Guard; the radiators, pale and in slats.
7. **The lit rooms and the depth drawn first (Plan C-47; ADR-072, "The switch").** Each is off as built and asked for on the `--dev` run by `--lit-rooms` and `--depth-first`. Judge the lit rooms' look, and take `--frame-log` with and without `--lit-rooms`, and `--measure-lights` with and without `--depth-first`, on the tablet. **Decide** whether each ships.
8. **Plating by the shader (Plan C-50; D365).** It was not compiled where it was made. Judge the plates on `hull` and `panel` at the Dock's close view and in the arrival, and note the tablet's frame time with them.

Record: the red and the two switches with the leader, who amends `UIDesignSystem.md`, ADR-072 and the log; the rest as a line each.

## 7. Sound

ADR-082 and `Game/Sound.md`; Plan C-37 and C-38. Every file is a placeholder under the name yours will take (D328). 

1. **The background.** Judge its level and its loop's seam.
2. **The engine** in the arrival, from where it burns, panned and pitched by speed (D328; Plan C-37). Judge the placing.
3. **The six cues** (ADR-082's table): `UiPress`, `OrderConfirmed`, `PanelOpen`, `PanelClose`, `Report`, `Threat` (D337). Provoke each on the `--dev` run and judge its level against the others and whether any is too frequent.
4. **The Settings page,** opened by the gear. Move both sliders by touch, mouse and Left and Right (5% a step); mute; press Escape, which closes the page and leaves a sheet beneath it open. Relaunch: the settings are kept in `%LOCALAPPDATA%\VectorZero\Settings.txt`, never in a run. Approve the page's layout on each size (`Game/Sound.md` section 3).
5. **Quiet on losing attention:** click another window; the sound fades over 500 ms and stops, and fades in on return. Minimise and restore.
6. **Sleep, on the tablet.** Sleep and wake with the game running. The order of the sleep notice against the loop's next pass was never tried (ADR-082).
7. **The cost:** the game's CPU in Task Manager with the background playing, on each device (ADR-082, "Not done here").
8. **The phone gear's width under Segoe UI (Plan C-38).** On the phone's layout the gear should be at least 6.2 mm, with a tap at the map tab's drawn edge opening the map and nothing leaving the bar. Measure it; if no device is phone-sized, narrow the window and say so.
9. **The arrival's other sounds and the world events (C-40; D329; ADR-082, "Amended, 18 December 2026 (C-40)").** In the arrival: the thrusters from the cut-off at 97.2 s to docking at 107.2 s, louder through the turn; the side vents' hiss from 97.2 s, fading with the core's heat until it is cold at about 129.7 s; one contact at 107.2 s with two latch sounds at the lock. On the Outpost tab: a ship backing off its berth and its drive taking it, the same backwards for one arriving with its clamp at the berth, and the Shield struck. Judge each one's place and level: the distances at which each plays at full volume were set so that each is heard in its shot, and are yours to tune. Skip the arrival once and check that none of its three plays. The world events placed are the leader's reading (`Game/Sound.md` section 2); say if one is missing or wrong.

Record: a line each for 1 to 9; they go to ADR-082, "Not done here", and Plan C-38.

## 8. The motion and press timings

D331 and ADR-083: touch latency and frame pacing need hardware. `Archive/UIdesign.md` section 9 is the review's script.

1. **Travel from rest** (`Game/System-Map.md`): **Level** takes 360 ms, an in-view **Recenter** 240 to 480 ms by distance. Judge that each starts at once and does not overshoot.
2. **The confirmation stroke** (`UIDesignSystem.md`): one outward 360 ms stroke, once, per queued order. Reopening Operations must not replay it; a refusal always shows.
3. **The Windows animation preference:** switch it off mid-flight; motion settles at the next frame and never reverses.
4. **Frames:** note dropped frames and idle redraws on each device; a settled screen writes no `--frame-log` lines.

Record: a line each, with device, refresh rate and input method, to ADR-083, "Consequences".

## 9. The system map on hardware, H1 to H9

These are in `Playtests/SystemMapHardware.md`. Its table says what to do and what must hold. Fill in the Result cell of each row, with the device and the build.

Run them on a run of their own, so the first week's folder stays clean:

```
VectorZero.exe --dev --run "%LOCALAPPDATA%\VectorZero\Hardware"
```

Start the run from the developer page's new run. It opens on the arrival (D315): watch it or skip it, bring the station up, then open the developer page again and go to day 2 08:26. H6 judges the art. H9 is H1 to H3 again on the Release builds of both platforms. The lines under the table (a pinch across the Operations panel, Tab order, the scale readout and the footer's words) are checked on the same run. 

## 10. Stage B's parts built but not run

`MvpPlan.md`, "Paused, 7 December 2026", under "Begun", marks these built and tested but never run on a device. Reach them on the `--dev` run of section 9, at the developer speed. Check that each does what its ADR says:

| Part | What to see | ADR |
|---|---|---|
| SB.6, 4th | a request card; Send, Alter | ADR-062 |
| SB.6, 5th | leave to found, and Splint in Marrow's group | ADR-063 |
| SB.8, 1st | the seat's ships drawn on their flights | ADR-065 |
| SB.8, 2nd | a far colony fading as its report goes late | ADR-066 |
| SB.8, 3rd | the opening on the system map once a far colony is held | ADR-067 |
| SB.9, 1st to 3rd | the far colony's plan, Alter and Send on a project request | ADR-068, ADR-069, ADR-071 |
| SB.11 | the chamberlain's hints for B's firsts | ADR-070 |

## 11. The first week, on x64 and on the tablet

Asked for by `MvpPlan.md`, "Paused, 7 December 2026".

1. Start from an empty run folder, as in section 2, and play it in real time, visiting when the game says the next news comes. One run per device is the plan. The week holds the station's work: each works' run is set before it ends, the ground is read with the Array's looks, and a works or the foot moves when a field reads richer. Its hints come after the first session's (ADR-086, "Extended by C-63").
2. Run `python Tools/G0Report/Report.py "%LOCALAPPDATA%\VectorZero\FirstWeek"` (Python 3.11 or later) and send the leader its output, with anything that looked wrong, the device and the day. It prints the mean actions a visit by day, against D376's about 20, and the orders by kind, the station's work named. Once the run reaches day 28, send `--weeks` too.
3. Say what the models' load took on the tablet, from the launch's timeline: ADR-076 and ADR-077 have only CI's x64 figures ("Not measured").
4. **The ground's view on the device (C-61).** Open it from Power in the outpost's stats, on the tablet in landscape and in portrait, and on x64 in a window as narrow as a phone. Judge whether a field is hit by a finger the first time, whether the five run chips fit in a row, and whether a reading's patches read over the ground and its age shows. Take `--frame-log` with the ground open, as section 4 does.
5. **The sky look (C-63).** From a far body's card on the system map, point the Array there, and see the answer come back with its age.

## 12. What the leader needs back

| What | Where it goes |
|---|---|
| G0Report's output, for each device | `MvpPlan.md` section 15 |
| The ground's view and the sky look on the device; the station's work in the report | `Game/Station-Work.md`, "The ground", "The sky" and "A visit, on paper"; D408, D409 |
| The H table filled in | `Playtests/SystemMapHardware.md`, the Result column |
| The red: `#DB7272` or keep | D207's row, `UIDesignSystem.md` |
| The lit look; lines for the 3D view, the night fill and the stats column | `Game/Station.md` section 9; ADR-045, ADR-047 |
| The station's, the glow's and the battery's figures; whether four samples ship | ADR-072; Plan C-14, C-21, C-23 |
| The lamps' files, the limit of 8, the seeds' brightness | ADR-078; Plan C-30 |
| The textures' files and the byte budget | ADR-079; Plan C-31 |
| The star's shadow figures, and the 2,048², 4,096² or two-map choice | ADR-080; Plan C-33 |
| The arrival's lines and its frame times; the launch timeline | ADR-073, "Not done here"; ADR-081 |
| The sound, the phone gear's width and the cost | ADR-082, "Not done here"; Plan C-37, C-38 |
| The motion and press timings | ADR-083, "Consequences" |
| A line for each part of stage B | `MvpPlan.md`, "Paused, 7 December 2026": "Begun" |
| The film's end, the charter's line, the camera's moves and the engine seen | ADR-073; Plan C-44, C-45, C-46 |
| The models' corrections, the two switches and the plating | ADR-072; Plan C-47 to C-54 |
| C-40's sounds: place, level, and the world events' list | ADR-082, "Amended, 18 December 2026 (C-40)"; `Game/Sound.md` section 2 |

Anything wrong goes to the leader, who fixes it before the build is cut (D339).
