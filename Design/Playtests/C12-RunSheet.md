# G0's day 0: the owner's runs (C-12)

**Status.** The leader's run sheet for plan item C-12, written on 14 December 2026 for C-01 to C-11, rewritten on 18 December 2026, carried past C-44 to C-54 on 20 December 2026, written for station work, C-56 to C-67, on 21 December 2026 (C-64), and carried past everything merged up to 28 December 2026 (section 11). By the owner's choice (D339), the runs are no longer a step of band C: they are made at G0, on band C's finished build, as part of G-01. This sheet is the owner's own sitting on G0's day 0, on x64 and on the tablet, on the build with station work (D382) and the features the owner placed after it, and what it finds may still go into the build (D339). The build is cut after it, once its fixes are in; the gates are then the owner's alone (D372). The figures C-14, C-30, C-31 and C-33 wait on stand in the build at their present values until then. Each step says what to do, what to judge, and where the result goes; section 13 collects them.

## 0. The builds

**From CI**, which needs no Windows build machine (`AGENTS.md`, `build.yml`):
1. Open Actions, choose "Build", then "Run workflow" on main, with configuration **Release** and platform **both**. A push builds the application in Debug, so its download is not the one to measure.
2. Download `VectorZero-Release-x64` and `VectorZero-Release-ARM64` from the foot of the run's page. Each holds `VectorZero.exe`, `msquic.dll` and the folder `GameData` with `Models` and `Audio`. Unpack the whole zip and keep them together: without `Audio` the game runs silent.
3. A machine without Visual Studio also needs Microsoft's Visual C++ v14 Redistributable, for x64 or ARM64 as the machine is ([Microsoft's downloads](https://learn.microsoft.com/en-us/cpp/windows/latest-supported-vc-redist)). Without it Windows names a missing DLL, such as `VCRUNTIME140.dll`, and the game does not start.

Section 5's textures need a checkout with Python: they are not in the download.

**Locally**, with Visual Studio 2026, build `VectorZero.slnx` for `Release|x64` and `Release|ARM64`, after `msbuild VectorZero.slnx /t:Restore /p:RestorePackagesConfig=true`. The output is `<Platform>\Release\VectorZero.exe`; the ARM64 build runs only on the tablet.

**Every measure below is on a Release build.** Plug the tablet in, set Windows' power mode to Best performance on both machines, close other programs, and leave the display at its own resolution and refresh rate (`Tools/StationModels/README.md` section 7). Note the device, build, resolution and refresh rate with each figure.

**An old save.** A `Run.sav` this build cannot read is renamed `Run.sav.unreadable-<format>`, with a line in `Launch.log`, and a new first week starts (`MvpPlan.md`, "Paused, 7 December 2026": "The owner's to-dos"; ADR-006). A save it can read is resumed, without the arrival.

## 1. The order of the sitting

Take them in order, section 5 after the first launch's checks, since it takes the machine over; sections 10 and 11 are on the `--dev` run, and section 12, the first week in real time, comes last. If time is short, take sections 2, 3, 7 and 11 first: they hold what no device has shown yet. A fault is fixed in the build before it is cut (D339); one that changes the first week's save means SB.2's fixture is written again (`MvpPlan.md`, "Paused, 7 December 2026": SB.2).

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
12. **The sky (D441; ADR-052).** The film's first ten seconds are sky alone: one band of pale starlight from corner to corner, warm in its middle and cool at its edges, broken by dust, with a few muted rose and blue pockets. Judge whether it looks natural, and that the dark shows no steps of colour. It is also the dearest view of the sky. On 28 December 2026 the tablet took 13.2 ms a frame over it on battery, before the clouds were kept in a texture (D446): take the first ten seconds' `--frame-log` figures again, `sky` among them, apart from the rest of the film's. The clouds should look exactly as before. Then its continuity: no straight diagonal divides the sky at 26.4 s. Follow a small group of stars beside Hollin at 33 s and through the pullback at 81 s. The group should expand or contract smoothly around the camera axis, without stars exchanging places. Repeat with a drag and compare against the fixed lens at 88 s.

Record: a line each for 1 to 7 and 9 to 12, per device, with the leader; the frame times go to ADR-073, "Not done here".

## 4. The station's frame times

ADR-072, "The cost of a frame". Plan C-14 names what is open: the Shield's figures on x64 measured (RTX 4070), the rest of x64 and the tablet open.

Launch `VectorZero.exe --frame-log` under a debugger or DebugView with its output saved, on the device's own screen, and open the home base's Outpost tab. Each line is `Vector:Zero frame: CPU … ms, GPU … ms, N glyphs, station … ms, sky … ms, ground … ms, its picture … ms`; the GPU's times come two frames late.

1. **Turning:** drag across the station for ten seconds or more. **At rest:** let go and take the last four frames before the screen stops asking. Take the mean and the most of each column.
2. Do both on each device as the game ships, and again with `--dev --no-msaa`, which draws at one sample a pixel.
3. **The Shield's glow:** with a Shield built, the mean of 120 frames at rest with it on screen, and again during a strike, on both devices, with `--dev --no-msaa` and without (ADR-072, "The glow, not yet measured"). 
4. **The battery (D306):** on the tablet, on battery, an hour with a built Shield on screen and nothing else moving, then an hour with it off screen. Write down the share of the battery each took.
5. **Judge on the tablet** whether the fine parts, the truss most of all, are smooth enough at the four samples that now ship (D453), and note the video memory in Task Manager.
6. **The full station's cost (D453, D454).** Run `--measure-lights` as the game ships, then with `--dev --lamps 8`, `--dev --no-msaa`, `--dev --no-lit-rooms`, `--dev --no-wear` and `--dev --no-depth-first` in turn. Expect `gpuFrameMilliseconds` under 16.7 at rest. Four samples, the lit rooms and every lamp have never been measured together, and the full station may miss it on the tablet: then the run that comes under says which one to give up. Send the six files.
7. **The leaning view's ground and plating (D457, D463).** Open the Outpost tab at rest and run with `--frame-log`, then with `--dev --no-relief`, then with `--dev --no-plating`, a minute each. The first against the second is what the ground's ranges cost a frame, and against the third what the plating costs. `--measure-lights` does not show the ranges' cost. Expect each frame under 16.7 ms on the tablet; if only the first misses it, the ground takes fewer steps or shadows (ADR-041). Send the three frame times.
8. **The planet surface's terrain (D462, ADR-102).** Tap the Mine, wait until nothing moves, and take a minute of `--frame-log`; then the same with `--dev --no-terrain`. **its picture** shows a figure in the first frame of the surface alone, and again only after the window changes its size: any other frame with one is a fault. Expect **ground** to be a small part of the frame, and the frame under 16.7 ms on the tablet. Write down the picture's own time too: it is one longer frame as the surface opens.

Record: the figures go to ADR-072's tables; the decision to the leader, who logs it.

## 5. The lamps, the textures and the star's shadows

ADR-078, ADR-079 and ADR-080 (D319, D320, D321; Plan C-30, C-31, C-33). The game measures itself: three runs on each machine, about 830 frames, some 14 seconds; touch nothing. The steps are in `Tools/StationModels/README.md`, sections 7 and 8.

1. **Lamps and star's shadows:** `VectorZero.exe --measure-lights` (or **Measure the lamps' lights** on the developer page), three times on each machine. It writes `LightMeasure-<date>-<time>.json` to the run folder. A red line naming lights with no shadow map should not appear.
2. **Textures:** `python Tools\StationModels\MakeTextureMeasure.py C:\VZ\TextureMeasure` (never into `GameData`), then `VectorZero.exe --measure-textures C:\VZ\TextureMeasure`, three times on each machine, and `--measure-lights` once on the same build for the figures without images.
3. **Every lamp lights the parts it reaches (D454, ADR-078).** Look at a full station's shaded side: no part should be too dark beside lit lamps, and none washed out. Section 4's step 6 has the cost.
4. **The seeds' brightness (ADR-078, Plan C-30).** Judge each part's lamps on the device and say which are too bright or too dim; you tune them in Blender.
5. **The textures' byte budget (ADR-079, Plan C-31).** It is 96 MiB (D457), and the game's images take 80. From step 2's files, say whether it should be smaller, and whether a normal map should be RG8 or the images compressed.
6. **The star's shadows (ADR-080, Plan C-33).** Read `starShadow`: the pass at rest (should be none), the drag's remake as median and 95th percentile, and the map's memory. **Choose** between the 2,048² map kept, a 4,096² map (32 MiB, halves the texel), and two fixed maps (one over the core's 150 m, one over the whole). Judge the Dock's close view of a full station: if the shadows' edges look coarse, say so, and the sharper map is built and timed. You chose on 28 December 2026 to judge this on the tablet first.

Record: send the files; the leader writes the figures to the three ADRs and logs your choices.

## 6. The look on the device

Asked for by `Archive/UIImprovementReview.md:85` and `:87`, ADR-047, ADR-045 and `Game/Station.md` section 9.

1. **The lit look** (`Game/Station.md` section 9, "Open, for the owner"). On each device, lit and dark: the lamps' light on hulls and ships, the star's shadows, the textures, the Shield's glow. Say what is wrong, by part.
2. **The night fill, the lights, the halo and the translucent panel** over the real shader, on each GPU.
3. **The tablet's stats column**, against [Mockups/UIReview/outpost-tablet-stats-clear.png](https://github.com/Zwaliebaba/VectorZero/blob/c7a5750be499171e754f780fe4317bb2b46d8039/Design/Mockups/UIReview/outpost-tablet-stats-clear.png).
4. **The red (D449).** It is now `#DB7272`, 4.71:1 on a panel. On each device check that a warning reads easily as body text and is still red beside the amber.
5. **The 3D view** (ADR-045). Its GPU cost was estimated, not measured: does it stutter on the tablet?
6. **The models' corrections (Plan C-47 to C-54; `Reviews/2026-12-18-Models`).** None has run on a GPU, and every picture they were judged by is the software preview's. On each device judge: an unlit lamp as a dark lens; the free site and the build frame with their patterned tiles; the seat's ship's rebuilt hull; the raiders at 750 m in a siege; the accent's stronger blue and where it sits on the Guard; the radiators, pale and in slats.
7. **The lit rooms (D453).** They are on at every launch. Windows and lamps should glow amber and never turn white. Compare with `--dev --no-lit-rooms`, and say if they are too bright.
8. **The ship's and the station's finishes (ADR-089).** They were seen on an Adreno X1-85 and never on the x64 machine's GPU. In the film, look at 20, 66, 74, 97, 110 and 118 s: a heat-stained collar, pale tank ends, sharp lettering, the bell's ribs behind the orange light, and a dark lining once it has cooled. At 57 and 103 s, before the station wakes, Command's panels and the docking sleeve show and its windows stay dark. Then compare the lit base. The frame time was not measured: section 4's figures now include it.
9. **The planet and the moons (ADR-041).** Seen on the Adreno too, not on x64. Hollin's bands turn round three storms, Cradle has a polar rift and broken ice, and Veil, Marrow and Tessaly Reach have crater walls lit from the star. Zoom in and out slowly: detail fades near the edge and on a small disc, with no shimmer.
10. **The sky on the map (D441).** Turn the system map right round. The bright band passes behind the tags, and only the starting angle was measured: every label must stay readable over it. Behind the station only the band's faint outskirts show.
11. **Plating by the shader (Plan C-50; D365).** It was not compiled where it was made. Judge the plates on `hull` and `panel` at the Dock's close view and in the arrival, and note the tablet's frame time with them.
12. **The worn hulls (D458).** They were judged on the software preview alone. At the base view the station should show large stains and lighter patches, with clean radiators; at the Dock and in the film, chipped plate edges and a gloss that changes from plate to plate as the camera moves. Compare with `--dev --no-wear`. Say if the wear shimmers while the camera turns, and whether the film stutters at 74, 110 and 118 s.

Record: a line each.

## 7. Sound

ADR-082 and `Game/Sound.md`; Plan C-37 and C-38. `AmbientIntro.wav`, `Background.wav` and `DockClamp.wav` are yours, added on 27 December 2026 and measured but not heard in the game; the other effects are placeholders under the names yours will take (D328), `ThrusterBrake.wav` among them.

1. **The background.** Judge its level and its loop's seam. The file is 4 minutes long and begins and ends in near silence, so listen across the 4-minute mark for a gap, and after the lights for how long the station stays silent. **The film's score** (D437), on a new run: silence but for the voice until about 12 s, then music; the loudest passage as the film cuts behind Command at 76 s; none from about 91 to 109 s, where the ship's sounds stand alone; and silence at the last cut, 121.7 s. Judge its level, whether the passage at 76 s is too much, and whether each line of the premise is heard clearly over it. Click another window for some ten seconds during the film and come back: the music joins where the film then is. Skip the film once: the music is gone within half a second, and nothing plays until the lights.
2. **The engine** in the arrival, from where it burns, panned and pitched by speed (D328; Plan C-37). Judge the placing.
3. **The four cues** (ADR-082's table): `UiPress`, `OrderConfirmed`, `Report`, `Threat` (D337). A window opened makes one click and no other sound (D438). Provoke each on the `--dev` run and judge its level against the others and whether any is too frequent.
4. **The Settings page,** opened by Settings in the gear's menu (D439). Move both sliders by touch, mouse and Left and Right (5% a step); mute; press Escape, which closes the page and leaves a sheet beneath it open. Relaunch: the settings are kept in `%LOCALAPPDATA%\VectorZero\Settings.txt`, never in a run. Approve the page's layout on each size (`Game/Sound.md` section 3). Then choose **Quit game** in the gear's menu, by touch and by mouse: the game closes at once, and a relaunch finds the run as you left it.
5. **Quiet on losing attention:** click another window; the sound fades over 500 ms and stops, and fades in on return. Minimise and restore.
6. **Sleep, on the tablet.** Sleep and wake with the game running. The order of the sleep notice against the loop's next pass was never tried (ADR-082).
7. **The cost:** the game's CPU in Task Manager with the background playing, and its memory, on each device (ADR-082, "Not done here"): the two pieces of music are 71 MB held in memory.
8. **The phone gear's width under Segoe UI (Plan C-38).** On the phone's layout the gear should be at least 6.2 mm, with a tap at the map tab's drawn edge opening the map and nothing leaving the bar. Measure it; if no device is phone-sized, narrow the window and say so.
9. **The arrival's other sounds and the world events (C-40; D329; ADR-082, "Amended, 18 December 2026 (C-40)").** In the arrival: the thrusters from the cut-off at 97.2 s to docking at 107.2 s, louder through the turn; the side vents' hiss from 97.2 s, fading with the core's heat until it is cold at about 129.7 s; one contact at 107.2 s with two latch sounds at the lock, which should land as the ship touches. **On the tablet's own speakers** judge whether the contact sounds thin and its latches are heard: about 90 per cent of `DockClamp.wav` is under 200 Hz, which small speakers barely give. Compare with headphones. Judge the thrusters' timing and place only, as their sound is still the placeholder. On the Outpost tab: a ship backing off its berth and its drive taking it, the same backwards for one arriving with its clamp at the berth, and the Shield struck. Judge each one's place and level: the distances at which each plays at full volume were set so that each is heard in its shot, and are yours to tune. Skip the arrival once and check that none of its three plays. The world events placed are the leader's reading (`Game/Sound.md` section 2); say if one is missing or wrong.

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

## 11. What was added from 21 to 28 December

None of this has run on a device but where a step says so. It was tested by the suites and judged from the software preview. Play it on the `--dev` run of section 9, after H1 to H9, at ×3600, where a day passes in 24 seconds, and drop to ×60 or ×1 to look. The developer page also jumps an hour or a day. The days below come from the rules (`CommonLogic/Tuning.h`); nobody has played this order through by hand, so say where it does not fit.

**What to build for it.** On day 1 order a Shipyard, a Lab and Shield 1. Research the Reach branch first, for the colony at Marrow, then Guard ship, then Drive and Sight. Add Command 2, a Dock and Shipyard 2 for the guard ships, and Lab 3 for the last items.

| When | What to do | What to expect | From |
|---|---|---|---|
| Day 1 | Tap the Mine on the station; press **Upgrade**, read what it takes, and tap bare ground; then press **‹ Station**, and open the ground from **Power** in the stats | The surface fills the screen, with the Mine's card beside it. **Upgrade** says its cost and time and waits for **Build it**. Bare ground puts the card away. From Power no card is open. A phone's stats have no Power, so there the works is the way in | D417, D440, D442 |
| Day 1 | Open the Shipyard's sheet, on a 13-inch screen with its keyboard on | The sheet covers the Operations rail and the station keeps the middle; closing it brings the rail back | D440 |
| Day 1 | Let Shield 1 finish | "Drill nine" is news, and its button shows Marrow on the map | D436 |
| Days 1 to 2 | Finish the first research; take a trader's offer and wait for the trader to land | "A minute's silence", then "Their half" | D436 |
| Day 2 | With a survey ship docked at Cradle, open Cradle's card and press **Look at the dark ship**, then **Inspect it** | 30 minutes later "Four clean bolts", which leads to Veil. **‹ Earlier** and **Later ›** turn through the records | D423 |
| Day 2 on | Send the survey ship to Veil; look at the map while it flies and after it lands | It is a small hull on its course, dashed behind and bright ahead, turned about once it brakes, then parked beside Veil as "docked at Veil". "A voice above Veil" is news, and the rack can be inspected | D411, D412, D423 |
| Day 3 10:00 | Watch the first raid leave | The raider is ERRAND on the map and the cards | D414 |
| Days 3 to 5 | Look at the Outpost's sky, and tap the ringed star | It closes in as the hour nears. The rail, the map and the sky all say 09:42 on day 5. The tap opens the map on it | D427, D428 |
| Day 5 09:42 | See the fight, with Shield 1 and no guard ship at home: with a guard ship the raider may turn back instead | "Raid on Cradle beaten off", with the raiders lost and the Shield down 1 level. A raid that is over reads "at", "holding … off" or "leaving Cradle" while its ships are in sight | D413, D427 |
| Day 8 19:00 | Open the map | RAID SOURCE is on it, "not surveyed", and the news says it was traced | D418 |
| Day 9 10:00, with a guard ship at home | Answer the second raid with "Send a ship to scout them" | The ship's trip is drawn on the map, out past the raiders and back, tagged "shadowing" with the hour it is back; at a phone's first zoom only its name fits | D415 |
| From day 8 | Survey Splint, then press **Look inside the shelter** on its card | "A shelter on Splint", then "Read before" | D436 |
| From day 8 | Survey Marrow, then inspect the dark hull there | "A crate on Marrow", then "Lark called first" | D424 |
| From day 10 | Send a survey ship to the raid source | About two days later its report names it RAIDERS' BASE with a guard, and the ship is lost | D418 |
| Day 11, with a guard ship at home and Shield 2 or more | Let the second raid arrive | Cradle is not besieged: the raid is beaten off or turns back. The guard ship may be lost, and the Shield fights on without it | D443 |
| After Low-thrust drive, then Hard-burn drive | Open the send sheet for a guard ship, then for a freighter or a settler | A THRUST row is there only once researched: 0.3 g and 0.1 g are slower and cheaper; 1 g for the freighter or the settler is faster and dearer | D425 |
| After Picket buoy, then Survey drone | Build one of each, and use the raiders' base's card to send them | The drone gives one new count and is spent. Under the buoy the card says "your buoy is watching", for 14 days | D432 |
| From day 8, once the Governor's charter is researched | Read the chamberlain's hint, then build a settler and send it from there | The hint names Marrow, never Splint, and its button opens the settler's sheet with Marrow on it | D448 |
| Day 24 10:00, with a colony at Marrow | Leave its governor's request for Defences unanswered for twelve hours | "'s governor decides", then "ordered by your governor", with a way to change the plan | D431 |
| After Convoy escort, with a colony | Open **Guards** under home's supply rule, give an escort, and send a loaded freighter with a guard docked | The guard leaves with it, lands just before it and comes home by itself | D433 |
| Day 38 10:00 | Leave the raiders' base standing | A raid of one ship leaves for Cradle. No such raid leaves while Cradle is besieged or recovering from a sack | D435 |
| From day 48, between two raids | Look at the rail | The raiders of days 5 and 11, six weeks unseen, are not raised as inbound again. A raid just beaten off or gone home can still hold the alert for about two and a half days: that is known, so note only a longer one | D444 |
| After day 38 | On the raiders' base's card press **Plan a strike**. Send more guard ships than the guard counted, at any odds | The sheet says when they land, when word comes and when they are home. They fly as one, and the report opens from the rail and from **Last strike** | D419, D420 |
| After Running dark | Choose **Dark** on the strike sheet | It takes about four and a half days for far less propellant. If the raiders did not see it, the report says "They never saw it coming." | D434 |
| When a strike destroys every raider there | Read the report and the map | FALLEN BASE, what they stole comes home aboard a ship, and "They were counting" leads to Tessaly Reach | D421, D422, D430 |
| 14 days after the fall | Wait | "Raiders lit their drives at a new place", and a new RAID SOURCE farther out | D422 |
| Any day after a few of these | Close the game and start it with `--dev --run "%LOCALAPPDATA%\VectorZero\Hardware" --away 3` | One card above the offers, "Since Day …", with up to three things. It opens the Chronicle; a tap on a line goes to its place, and **Older ›** turns the page. The card is gone once the page was opened | D426 |
| Last, if there is time | Send a survey ship to Tessaly Reach, about 17 days at 1 g, and inspect the door | "A door at Tessaly Reach", then "It stands open", each about five hours after it happened | D430 |

**On the tablet** judge besides whether each new sheet, the strike's, the guard orders' and the chronicle's, is read and hit by a finger in landscape and in portrait. In a window as narrow as a phone, check that the Shipyard's list pages to every ship.

**An older save.** Start this build on a copy of a run from before 27 December, with `--run`. It opens where it was, and if its first research was done, "A minute's silence" is in the news. Judge the table above on a new run, not on this copy: a colony founded before the build of 28 December keeps its governor's old odds (D445).

**What this run will hardly show.** Relief (D433) needs the last item of the Guard branch before the raid of day 24, and that is the only raid on a colony, so a run that also founds one is unlikely to have it. A colony at Tessaly Reach, whose screen tells its report's age in hours (D429), takes a settler a month at 0.3 g. The cautious and the bold governor's odds, which changed places (D445), differ only where a raid outnumbers the colony's guard, and the one raid on a colony is a single ship. A settler kept from founding by raiders (D447) needs a raid at the body as it lands, which no scripted raid brings to an empty Marrow at a likely hour. The suites hold all four, and the preview the first two and the last.

Record: a line for each row that went wrong or read badly, with the device and the day; the words of the records are the owner's to edit (D423, D430, D436).

## 12. The first week, on x64 and on the tablet

Asked for by `MvpPlan.md`, "Paused, 7 December 2026".

1. Start from an empty run folder, as in section 2, and play it in real time, visiting when the game says the next news comes. One run per device is the plan. The week holds the station's work: each works' run is set before it ends, the ground is read with the Array's looks, and a works or the foot moves when a field reads richer. Its hints come after the first session's (ADR-086, "Extended by C-63").
2. Run `python Tools/G0Report/Report.py "%LOCALAPPDATA%\VectorZero\FirstWeek"` (Python 3.11 or later) and send the leader its output, with anything that looked wrong, the device and the day. It prints the mean actions a visit by day, against D376's about 20, and the orders by kind, the station's work named. Once the run reaches day 28, send `--weeks` too.
3. Say what the models' load took on the tablet, from the launch's timeline: ADR-076 and ADR-077 have only CI's x64 figures ("Not measured").
4. **The ground's view on the device (C-61; D440, D442, D462).** Open it by tapping the Mine, on the tablet in landscape and in portrait, and on x64 full screen and in a window as narrow as a phone. The ground lies on a slant with mountains beyond it, and a panel at the right with the card of the field you tap and a row for each works; in portrait the camera looks from higher up and the card is along the bottom. Judge whether the ground is too dark or the patches too strong; whether a field is hit by a finger the first time, the far ones most of all; whether a tag hides a field you want; whether the five runs fit in the card; and whether a read field's disc and pips tell ore from ice and rich from poor. **‹ Station**, the **Outpost** tab and a pinch out each return to the station. Take `--frame-log` with the ground open, as section 4 does: the terrain now covers the whole screen, and the tablet should stay as smooth as with the station.
5. **The sky look (C-63).** From a far body's card on the system map, point the Array there, and see the answer come back with its age.

6. **One other player (D469; C-81 of `Plan.md`).** Once the faults that would stop a first week are mended, one person who does not know the story plays the same week on a run of their own, with only the game's hints. Do not tell them what the game is about beyond its name. Ask first "What did you want to find out?", then where they needed help, and whether they understood that a report was hours old when they saw it (`MvpPlan.md` section 15, questions 18, 12 and 13). Send their `G0Report` output and their answers in their own words.

## 13. What the leader needs back

| What | Where it goes |
|---|---|
| G0Report's output, for each device | `MvpPlan.md` section 15 |
| The ground's view and the sky look on the device; the station's work in the report | `Game/Station-Work.md`, "The ground", "The sky" and "A visit, on paper"; D408, D409, D442 |
| The sky's look and its frame time | `Game/System-Map-Look.md`; ADR-052, "A natural sky (D441)" |
| The H table filled in | `Playtests/SystemMapHardware.md`, the Result column |
| The lit look; lines for the 3D view, the night fill and the stats column | `Game/Station.md` section 9; ADR-045, ADR-047 |
| The station's, the glow's and the battery's figures; the five measures of the full station | ADR-072; Plan C-14, C-21, C-23 |
| The lamps' files, the look with every lamp, the seeds' brightness | ADR-078; Plan C-30 |
| The textures' files and the byte budget | ADR-079; Plan C-31 |
| The star's shadow figures, and the 2,048², 4,096² or two-map choice | ADR-080; Plan C-33 |
| The arrival's lines and its frame times; the launch timeline | ADR-073, "Not done here"; ADR-081 |
| The sound, the phone gear's width and the cost | ADR-082, "Not done here"; Plan C-37, C-38 |
| The motion and press timings | ADR-083, "Consequences" |
| A line for each part of stage B | `MvpPlan.md`, "Paused, 7 December 2026": "Begun" |
| What section 11 found | The decision named in its row, on its page under `Game/` |
| The finishes and the planet on x64 | ADR-089, ADR-041 |
| The film's end, the charter's line, the camera's moves and the engine seen | ADR-073; Plan C-44, C-45, C-46 |
| The models' corrections, the lit rooms and the plating | ADR-072; Plan C-47 to C-54 |
| C-40's sounds: place, level, and the world events' list | ADR-082, "Amended, 18 December 2026 (C-40)"; `Game/Sound.md` section 2 |

Anything wrong goes to the leader, who fixes it before the build is cut (D339).
