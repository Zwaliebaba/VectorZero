# Agent 2: senior spacecraft artist. The seven hulls

Paths are relative to `Design/Reviews/2026-12-18-Models/`; a bare file name is in `Evidence/Agent2/`. Every picture is labeled **Blender** or **Software preview**. No Native GPU picture exists. My long tables are in [`Evidence/Agent2/Measurements.md`](../Evidence/Agent2/Measurements.md); my blind-test answers, saved before the key was opened, are in [`Evidence/Agent2/Blind-Answers.md`](../Evidence/Agent2/Blind-Answers.md).

## 1. Reviewer and method

**Seat.** Primary reviewer of `SeatShip`, `SurveyShip`, `GuardShip`, `Freighter`, `Settler`, `Trader`, `Raider`, and of the wreck. Scores C1 to C4.

**Order.** Both briefs; the cold blind sheets, answers saved; the three labeled sheets; the four learned sheets, answers saved; only then the key, the inventory and everything else.

**Pictures opened.**
- Blender, lineup: `Evidence/Lineup/Blind/Cold-1`, `Cold-2`, `Learned-1` to `Learned-4`; `Evidence/Lineup/Ships-side-Normalized-black`, `Ships-side-Normalized-star`, `Ships-three-Normalized-star`, `Ships-side-CommonScale-star`, `Ships-front-Normalized-black`, `Ships-top-Normalized-black`.
- Blender, sheets: `Evidence/Blender/Sheets/<Hull>-Turnaround.png` and `-Diagnostics.png` for all seven. Native crops of `Evidence/Blender/Parts/Settler/Settler-threerear-backfaces.png` and `Evidence/Blender/Parts/Freighter/Freighter-three-backfaces.png`.
- Blender, my own five frames (in `Evidence/Agent2/`): `SeatShip-rear-clay-w12`, `SeatShip-canopy-nose-clay`, `Freighter-cab-star`, `Raider-as-sieged-star`, `Raider-as-sieged-black`.
- Software preview, gameplay: `Evidence/Preview/Gameplay/p-full.png` and `p-dock-close.png` whole; native crops of `t-dock-close`, `d-dock-close`, `t-full-dock-close`, `p-siege`, `t-siege`, `t-full`, `t-dock-rest`, `d-full-dock-close`, `d-full`.
- Software preview, arrival and motion: `t-arrival-02-hollin-020` (halved, and a native crop), `t-arrival-05-bell-072` (halved), `t-arrival-03-wreck-031/033/035` (crops), `t-arrival-06-behind-078` (crop), `p-arrival-07-side-103` (crop), `p-motion-turnover-00/02/04/05` (crops).

**Commands run.** `Evidence/Tools/Shoot3D.py` five times (the frames above; their cameras and scales are in `Measurements.md` section 7). My scripts in `Evidence/Agent2/Scripts/` (`shells.py`, `kit.py`, `bell.py`, `feat.py`, `flat.py`, `ingame_sheet.py`), which read each hull through `Tools/StationModels/GltfModel.py` and measure it. PIL crops; every crop's source and box is in `Measurements.md` section 7. No Software-preview frame of my own (0 of 4 used): the machine stood at a load of 12 to 14 on four cores.

**Not checked.** Anything on a GPU. Tablet frames of arrival shots 7 and 9 and all but one of shot 6 had not been drawn when I wrote. `t-arrival-02-hollin-012`, `t-dock-freighter` and the other ten lineup sheets (rear, three-quarter rear, clay, the remaining common-scale sheets) were not opened. I changed nothing outside this review's folder.

## 2. Headline

1. **Approve today: none of the seven.** No hull has all four of my categories at 4. The nearest are the `SurveyShip`, the `Settler` and the `GuardShip`. What already earns approval is the choice of primitives: dish, drum, three spheres, bead string, wedge, trident. Taught the seven, I named all of them on every learned sheet (28 of 28), down to 23 px, and never got a nose wrong.
2. **The player's own ship is the weakest hull in use.** At home it is an 11 x 27 px cream spike on Command's cream wall, half hidden by berthed ships. In the game's closest shot its bell is a sixteen-sided polygon on a blank bulkhead. Its 9 m glasshouse canopy makes 30 m read as 10 m.
3. **The hostile is designed for a view the game never shows.** Its trident plan is the best top silhouette in the set; the siege shows it nose-on at about 22 x 6 px, dark on black.
4. **Scale is told by vehicle parts.** Fighter canopies on three hulls, a visor windscreen on the armoured one, a van's cab on the 110 m hauler, lamps 1.5 to 4 m long.
5. **Cold, the two cargo ships cannot be told apart by role** (wrong on both sheets), and the two largest hulls, the Settler and the Freighter, have ends that mirror each other in silhouette.
6. **The radiators read as solar arrays**, the one thing the science rules say is not out here.
7. **Largest visible gains inside the envelope, in order:** the seat's ship's bell and stern (about +1,500 vertices, one part); a mark that finds the seat's ship at home (no vertices); the raider's front faces made pale (no vertices); pale, thin, plumbed radiators (about +200); nose and tail marks on Settler and Freighter by moving and resizing masses that already exist. No new shader feature, texture or draw call is needed for any of it.

Craft principles I compare against: *Homeworld* for **one owned primitive per class, shown in the attitude that reveals it**; *Alien: Isolation* for **forms sized by the people who use them**; *Star Citizen* for **edge treatment that varies with how a part was made**.

## 3. Scores

| Asset | C1 | C2 | C3 | C4 | C5 | C6 | C7 | Confidence | Verdict you would give |
|---|---:|---:|---:|---:|---|---|---|---|---|
| SeatShip | 2 | 2 | 2 | 2 | - | - | - | high | substantial rework |
| SurveyShip | 4 | 3 | 3 | 3 | - | - | - | medium | polish |
| GuardShip | 4 | 3 | 3 | 3 | - | - | - | medium | polish |
| Freighter | 3 | 3 | 3 | 3 | - | - | - | medium | polish (the two ends) |
| Settler | 3 | 4 | 4 | 3 | - | - | - | medium | polish |
| Trader | 3 | 3 | 3 | 3 | - | - | - | medium | polish |
| Raider | 2 | 3 | 3 | 3 | - | - | - | medium | substantial rework (front and presentation) |

No rebuild: every hull's layout is worth keeping. The `SeatShip` serves both uses, so the stricter bar applies to it.

**SeatShip**
- C1 2: at home it is a cream spike 11.5 x 27 px against a cream wall with its lower half behind other ships (Software preview, `Evidence/Agent2/SeatShip-at-home-gameplay-crops-x3.png`, the pale blade at the centre of each of the four crops).
- C2 2: a fighter's dart with a glasshouse, in a fleet whose best members are modular and industrial (Blender, `Evidence/Blender/Sheets/SeatShip-Turnaround.png`, side and three-quarter frames).
- C3 2: the canopy is 9.25 m of a 30 m ship and the stern is plain chamfered blocks with no thrust structure (Blender, `Evidence/Agent2/SeatShip-canopy-nose-clay.png` and `SeatShip-rear-clay-w12.png`).
- C4 2: a sixteen-sided bell rim and twelve-sided tank caps at about 580 px, and a flank of bare flat facets, in the two hero shots (Software preview, `Evidence/Agent2/t-arrival-05-bell-072-half.png` centre; `t-arrival-02-hollin-020-seatship-native.png` belly).

**SurveyShip**
- C1 4: the dish and the cross of booms were named cold at once and hold at 44 x 27 px (Blender, `Evidence/Lineup/Blind/Cold-1`; Software preview, `Evidence/Agent2/InGame-Unlabeled-Phone-FullStation.png` letter G).
- C2 3: an instrument-first probe suits the game and gives the wreck its meaning, yet it carries the same 8 m glasshouse as the courier and the raider (Blender, `Evidence/Blender/Sheets/SurveyShip-Turnaround.png`, three-quarter frame, roof).
- C3 3: dish, feed, booms, 112 m2 of radiator and one long bell sit where they should; the body is a 60-triangle box and each lamp is 3 m long (Blender, `SurveyShip-Diagnostics.png`, clay frame; measurement).
- C4 3: the 0.16 m feed struts draw as dashes in the hull's only close-up (Software preview, `Evidence/Agent2/t-arrival-03-wreck-031-033-035-x3.png`, between dish rim and feed).

**GuardShip**
- C1 4: wedge, dark keel and roof mounts give nose and roof at 52 x 28 px (Software preview, `InGame-Unlabeled-Phone-FullStation.png` letter E; `Evidence/Agent2/d-dock-close-guard-native.png`).
- C2 3: a clear armoured character undercut by a visor windscreen and pillow pods (Software preview, `d-dock-close-guard-native.png`: the warm trapezoid on the nose, the three cream pods on the flank).
- C3 3: three bells, three mounts and four radiators are believable; a 142.8 m2 window on the armoured ship is not (measurement; Blender, `Evidence/Blender/Sheets/GuardShip-Turnaround.png`, three-quarter frame).
- C4 3: the pods' 0.66 m bevels show as soft bands 4 to 5 px wide in the desktop Dock shot (Software preview, `d-dock-close-guard-native.png`, flank pods).

**Freighter**
- C1 3: the bead string reads at 92 x 26 px, but the end blocks are near twins, there is no roof or keel, and cold I called it the trader on both sheets (Blender, `Evidence/Lineup/Blind/Cold-1` G and `Cold-2` P; Software preview, phone sheet letter A).
- C2 3: a container train is a good idea shared too closely with the Trader: same cab, bells, aft radiator pair and whiskers (Blender, `Evidence/Lineup/Ships-top-Normalized-black.png`, the two tails in the lower row).
- C3 3: spine, posted containers with louvred doors and a radiator pair are built believably, but the crew cab is a van's, so 110 m reads as a road train, and the bells are 3.7 m stubs (Software preview, `Evidence/Agent2/d-full-dock-close-freighter-native.png`, cab at lower left; Blender, `Evidence/Agent2/Freighter-cab-star.png`).
- C4 3: at its largest (490 x 205 px) the containers hold up, with corners rounded by a 0.67 m bevel and a cab of soft facets; a back-facing strip lies under the windscreen (Software preview, `d-full-dock-close-freighter-native.png`; Blender, `Evidence/Agent2/Freighter-three-backfaces-cab-x4.png`, magenta line).

**Settler**
- C1 3: named cold at once by drum and landers, but in outline each end is a plate with four cups and I got its nose right only by reasoning (Blender, `Evidence/Lineup/Ships-side-Normalized-black.png`, Settler cell; `Evidence/Lineup/Blind/Cold-1` and `Cold-2`).
- C2 4: the clearest role in the fleet, in the station's own vocabulary (Blender, `Evidence/Blender/Sheets/Settler-Turnaround.png`).
- C3 4: the most convincingly built hull: tanks, four 22 x 12.8 m radiators between them, a drum with rows of lit panes, landers and a four-bell stern each read as what they are and at their size; the 20.7 m shield plate is narrower than the 30.3 m drum behind it (Software preview, `Evidence/Agent2/d-dock-close-settler-native.png`; measurement).
- C4 3: neighbouring bells interpenetrate by 0.29 m (Blender, `Evidence/Agent2/Settler-threerear-backfaces-hub-x4.png`, magenta slivers at the hub; Software preview, `d-dock-close-settler-native.png`, the four bells at far left) and the landers are twelve-sided.

**Trader**
- C1 3: three spheres read from 65 x 28 px and I never mistook the shape, but berthed along Command it becomes station tankage, and cold I gave it the freighter's role twice (Software preview, `Evidence/Agent2/d-dock-close-trader-native.png`).
- C2 3: memorable load, borrowed ends, and 1,465 m2 of the seat's accent on a ship that is never the player's (Blender, `Evidence/Blender/Sheets/Trader-Turnaround.png`; measurement).
- C3 3: pressure spheres on a keel beam are credible; the two bells push 6.2 m below the spheres' centre line (measurement; Blender, `Trader-Turnaround.png`, side frame).
- C4 3: the spheres hold round at 130 px (24 sides, corner error about 0.6 px); everything else is the two shared boxes, 144 of 166 shells (measurement; Software preview, `d-dock-close-trader-native.png`).

**Raider**
- C1 2: in its only scene it is three dim flecks about 22 x 6 px, nose-on, dark on black (Software preview, `Evidence/Agent2/p-siege-station-area-native.png` at 227,128, 534,219 and 260,337; `p-siege-raiders-x8-and-native.png`).
- C2 3: the trident and the scavenged asymmetry are the fleet's boldest idea, spent on a ship that wears 308 m2 of the seat's accent and its friends' canopy and lamp colour (Blender, `Evidence/Blender/Sheets/Raider-Turnaround.png`; measurement).
- C3 3: engines on booms, radiators and a crew pod are placed believably; the two 38 m prongs have no visible job (Blender, `Evidence/Lineup/Ships-top-Normalized-black.png`, Raider cell).
- C4 3: 76-triangle prongs and a 60-triangle pod are enough at the 45 px it reaches (Blender, `Evidence/Blender/Sheets/Raider-Diagnostics.png`; Software preview, `Evidence/Agent2/t-siege-raiders-x5-and-native.png`).

## 4. Findings

### A2-01 The engine close-up shows a sixteen-sided bell on a blank stern
- **Asset:** SeatShip.
- **Scene:** arrival shot 5, the bell from 30 m: the closest look at any ship in the game (the ship's box is 1,692 x 2,341 px on the tablet).
- **Evidence:** Software preview, `Evidence/Agent2/t-arrival-05-bell-072-half.png` (the frame halved): rim at centre, tank caps left and right. Blender, `Evidence/Agent2/SeatShip-rear-clay-w12.png` (0.012 m/px).
- **What the player sees:** a rim of straight chords about 114 px long with corners about 5.6 px proud; twelve-sided tank caps; between them plain chamfered blocks. Two round caps, a round muzzle and a glowing throat compose as an animal's face.
- **Likely cause:** mesh, high confidence. The bell is the fleet's one 316-triangle, 16-sided shell; the tanks are 12-sided.
- **Severity:** blocker for the arrival as a cinematic.
- **Exact proposed change:** on this part only, rebuild the bell at 48 sides on the same profile (throat r 0.756 m at z 12.095, exit inner r 1.686 m at z 15.0): the corner error falls from 5.6 px to 0.6 px. Thin the lip from 0.26 m to 0.08 m and add three hoops 0.08 m proud. Tanks to 24 sides. Replace the blocks with a four-leg thrust frame (0.2 m legs, hull ring to throat) and two 0.15 m feed lines from each tank, one side carrying an offset pump block to break the face. About +1,500 vertices on a 2,812-vertex part; no new draw or texture.
- **Disciplines:** Blender artist; the lead reruns the exhaust derivation.
- **Effort:** M.
- **Risks:** `Exhaust.glb` is derived from this bell's measured throat and exit, so the radii must not move and `MakeExhaust.py` and `Check.py` must be rerun (whether a change of side count alone alters the measured radii is unverified). The bell's 0.451 m clearance to Command is a tested figure: the outer radius must not grow past 1.94 m.
- **Acceptance test:** scenario `arrival`, tablet, `wait:72000`: no straight run on the rim longer than 40 px and no corner above 1 px. `Shoot3D.py --part SeatShip --view rear --mode clay --width 12` shows a frame and lines, not blocks. `Check.py` passes.

### A2-02 The hero hull is a bare 76-triangle loft and nothing on it says 30 m
- **Asset:** SeatShip.
- **Scene:** arrival shot 2 (box 790 x 897 px on the tablet) and shot 5.
- **Evidence:** Software preview, `Evidence/Agent2/t-arrival-02-hollin-020-seatship-native.png` (box 600,500 to 1460,1450 of the frame): flank and belly. Blender, `Evidence/Agent2/SeatShip-canopy-nose-clay.png`.
- **What the player sees:** a cream dart whose flank and belly are a few large flat facets with nothing on them; 12 m of plain nose ending in a blunt square tip; a glasshouse 9.25 m long on a plinth, the proportion of a jet trainer's, so the ship reads about 10 m long; a 1.5 m lamp block on the cheek. Only the docking collar is at human scale.
- **Likely cause:** mesh, high. One loft of 76 triangles carries 299 m2; the canopy is 31% of the length. Surface breakup by texture is Agent 3's question.
- **Severity:** major.
- **Exact proposed change:** cut the glass from 9.25 x 3.06 m to a flight-deck band 2.4 m long with three panes 0.9 x 0.6 m (65.8 m2 to about 4 m2); plate the rest in `hull` and delete the plinth. Split the loft at two ring frames (z -4 and z +6) with 0.12 m steps so it reads as sensor nose, crew module and service module. Draw the last 3 m of nose into a 0.3 m sensor boom. Add one 1.0 x 1.9 m hatch on the roof aft of the deck and four 0.5 m thruster blocks at each ring. Lamp blocks from 1.52 m to 0.4 m. About +800 vertices.
- **Disciplines:** Blender artist; material artist for the plating.
- **Effort:** M.
- **Risks:** the bounds must stay 10.0 x 14.8 x 30.0 m (`HullSizeOf` hard-codes them) and the collar must not move (it meets the lock within 1 cm). Lit glass is how the ship shows it is lit: see A2-06 for the test that guards it.
- **Acceptance test:** measured on the file: no pane longer than 1 m, glass under 6 m2, no undivided `hull` facet over 25 m2. Five unbriefed viewers shown the rerendered shot-2 frame guess a length between 20 and 45 m.

### A2-03 The player's own ship cannot be found at home
- **Asset:** SeatShip (and Command's berths).
- **Scene:** the base view at every size; docked nose-up at Command's `Lock`, where it spends most of the game.
- **Evidence:** Software preview, `Evidence/Agent2/SeatShip-at-home-gameplay-crops-x3.png` (four crops enlarged three times; native in `SeatShip-at-home-gameplay-crops.png`): the pale blade at the centre of each. `Evidence/Agent2/InGame-Unlabeled-Phone-FullStation.png`, letter B.
- **What the player sees:** a pale blade standing against Command's pale wall, 11.5 x 27 px on the phone, reading as a finial of the station. Its lower half is behind whatever is berthed in front (the Trader's sphere in the first crop). The lit canopy is a tan patch on cream; the blue side fairings show as one small fleck.
- **Likely cause:** assembly (pose, 2.4 m stand-off and the berths in front of it), high; material value (pale `hull` on pale `hull`), high; camera (true scale through a 20 degree lens, a design rule).
- **Severity:** major.
- **Exact proposed change:** inside the pipeline, by material assignment only: what stays in view is the forward 12 m, so give the nose's first 5 m (z -15 to -10) to `accent` and put a 1 m `panel` band behind it; give the two tanks (53 m2 each) to `accent`. The ship then shows a blue tip and blue shoulders against cream: 4 to 5 px of blue on the phone, 35 px in the desktop Dock shot. The stronger fix needs a design decision: a stand-off of 10 m or more on a docking tube, so sky shows round the ship; it costs the bell-clearance closed form, its test and the station page.
- **Disciplines:** Blender artist; engine developer only for the stand-off.
- **Effort:** S.
- **Risks:** it changes the courier's look in the hero shots; it only means something if `accent` is reserved (A2-10).
- **Acceptance test:** scenario `review-full`, phone: inside the ship's box at least 12 pixels nearer the lit accent than the lit hull colour. Five unbriefed viewers point to the seat's ship in that frame within five seconds.

### A2-04 The radiators read as solar arrays
- **Asset:** all seven; worst on the SeatShip's hero shot.
- **Scene:** arrival shot 2; the Dock shot.
- **Evidence:** Software preview, `Evidence/Agent2/t-arrival-02-hollin-020-seatship-native.png`: the two dark gridded rectangles on a pale spar, aft. `Evidence/Agent2/d-dock-close-settler-native.png`: the large dark gridded panels between the tanks. `Evidence/Agent2/d-dock-close-guard-native.png`: the two above the tail. `Evidence/Agent2/p-motion-turnover-00-02-04-05-seatship-native.png`: the same panels gone against the sky.
- **What the player sees:** dark, cell-gridded rectangles on a mast: the picture of a solar array. Edge-on they are black bars 0.29 to 0.54 m thick. Against the black sky they vanish, so in the game they add nothing to a silhouette.
- **Likely cause:** material (the dark `panel` colour and a gridded texel), medium-high; mesh (slab thickness, no plumbing), high.
- **Severity:** major: a forbidden read (D193, D302) in the hero shot.
- **Exact proposed change:** on all 18 radiators move the faces from `panel` to `hull`, mapped to an ungridded part of the shared image, and thin the slabs to 0.15 m (no vertices). On the SeatShip only, add a 0.35 m header pipe along the root edge, a 0.2 m return along the tip and three lengthwise tubes 0.12 m proud on each face (about +200 vertices).
- **Disciplines:** material artist; Blender artist.
- **Effort:** M.
- **Risks:** whether the shared image has an ungridded region is unverified (Agent 3). A 0.15 m slab edge-on is under a pixel below about 7 px/m and may crawl with MSAA off (unverified without a GPU).
- **Acceptance test:** five unbriefed viewers asked "what are the flat panels?" of the rerendered shot-2 crop: none says solar. In `p-motion-turnover-02` the radiator's pixels differ from the sky by at least a quarter of the lit hull's value.

### A2-05 The raider is seen only nose-on, at about 22 x 6 px, dark on black
- **Asset:** Raider.
- **Scene:** siege; three instances 3,000 m beyond the axis, nose toward the axis. Its only appearance.
- **Evidence:** Software preview, `Evidence/Agent2/p-siege-station-area-native.png` (box 0,60 to 780,700 of `p-siege`) at 227,128, 534,219 and 260,337; `p-siege-raiders-x8-and-native.png`; `t-siege-raiders-x5-and-native.png`. Blender, `Evidence/Agent2/Raider-as-sieged-black-at-22px-and-45px.png`: the presented view reduced to both sizes.
- **What the player sees:** three dim grey dashes that could be interface marks or noise; on the tablet a 45 px bat with three lumps. The trident, its best view, is never presented: the ship's own length projects to 4 to 7 px. One nacelle is the seat's blue and a window glows the friendly amber. Round a full station the camera stands further back and they would be about 14 px across (derived, not seen: `Measurements.md` section 8).
- **Likely cause:** assembly (attitude and distance), high; material value, high: 1.9% of its surface is pale `hull` against 32 to 45% on the other six.
- **Severity:** major.
- **Exact proposed change:** inside the pipeline: make the front caps of both nacelles (about 5 m across, at x = +/-14.8 m) and the pod's front face `hull`, so nose-on it is three pale discs in a row, a mark no friendly has: about 3 px each and 9 px apart on the phone, 6 px and 19 px on the tablet. Take `accent` off the nacelle, pod and prongs (308 m2). The stronger fix needs a design decision: yaw each instance 35 degrees off the line to the axis, alternating, and halve the stand-off to 1,500 m; at the small station of `p-siege` the ship then spans about 30 px on the phone with prongs 23 px long (derived). It costs the siege placement constants, their test and one sentence of the design.
- **Disciplines:** Blender artist; engine developer for the placement.
- **Effort:** S (faces); S to M (placement).
- **Risks:** three pale dots may read as stars at phone size; the test below decides.
- **Acceptance test:** scenario `base-siege`, phone: each raider shows three separate blobs above 40% of the lit hull value. Five unbriefed viewers count three raiders within five seconds.

### A2-06 Scale is told by vehicle parts
- **Asset:** SurveyShip, GuardShip, Raider, Freighter (the SeatShip is A2-02).
- **Scene:** the desktop and tablet Dock shots; the wreck shot.
- **Evidence:** Blender, `Evidence/Agent2/Freighter-cab-star.png` (grille, headlamp, a round hatch where a wheel would be, wraparound windscreen). Software preview, `Evidence/Agent2/d-full-dock-close-freighter-native.png` (the same cab, lower left); `Evidence/Agent2/d-dock-close-guard-native.png` (the warm trapezoid on the nose). Blender, `Evidence/Blender/Sheets/Raider-Turnaround.png` and `SurveyShip-Turnaround.png`, roof.
- **What the player sees:** a bubble canopy 8.1 to 8.2 m long on the Survey ship and the Raider; a 142.8 m2 visor on the armoured ship; a van on the front of a 110 m hauler; lamps 3 to 4 m long. Each says a vehicle of 10 to 20 m. The Settler shows the right way: its drum carries rows of lit panes between dark straps, and it reads as large (Software preview, `Evidence/Agent2/d-dock-close-settler-native.png`).
- **Likely cause:** mesh, high.
- **Severity:** major.
- **Exact proposed change:** one fleet rule: no pane longer than 1.2 m, windows in rows 2.8 m apart, no lamp face longer than 0.6 m. Survey: canopy out, two rows of 0.4 m ports. Guard: three armoured slits 0.5 m tall across the 6.9 m bridge (about 10 m2). Raider: one slit. Freighter: see A2-08. Vertex cost about nil.
- **Disciplines:** Blender artist; material artist for the lit rows.
- **Effort:** M.
- **Risks:** lit `glass` (55% of the lamp colour) is how a small ship shows it is lit, so less glass can weaken the state signal.
- **Acceptance test:** per hull, phone `review-full` with the ship's lamp at 1 and at 0: the mean brightness of the ship's box still differs by at least the margin it has today (measure before the change).

### A2-07 In outline the Settler's two ends mirror each other, and its bells collide
- **Asset:** Settler.
- **Scene:** berthed; 95 x 43 px on the phone to 634 x 389 px in the desktop Dock shot.
- **Evidence:** Blender, `Evidence/Lineup/Ships-side-Normalized-black.png`, Settler cell, both ends; `Evidence/Agent2/Settler-threerear-backfaces-hub-x4.png` (enlarged four times; native beside it), magenta at the hub. Software preview, `Evidence/Agent2/d-dock-close-settler-native.png` (box 1750,700 to 2430,1140 of `d-dock-close`): the four bells at far left touch.
- **What the player sees:** in outline, a plate and four cups at each end. Nose: plates of 14.1 and 20.7 m with four 8.5 m landers. Tail: a 23.4 m plate with four 8.3 m bells. Lit and large, pale capsules and grey bells do tell the ends apart; small or in the station's shadow they do not, and cold I got the nose right only by reasoning. The bells run 0.29 m into each other.
- **Likely cause:** mesh, high.
- **Severity:** minor for orientation at phone size; the bell overlap is a finish defect on the fleet's best hull.
- **Exact proposed change:** grow the nose plate from 20.7 to 31 m, so it covers the 30.3 m drum it shields and is the widest disc on the ship. Cut the thrust plate from a 23.4 m disc to a four-arm frame 17 m across. Widen the bell pitch from 8.04 to 8.7 m (0.37 m clear, not 0.29 m overlapping). In profile the nose becomes one wide disc (24 px tall on the phone) and the tail a narrow open cluster (13 px). About +200 vertices.
- **Disciplines:** Blender artist.
- **Effort:** S.
- **Risks:** a big forward disc is the Survey ship's mark; at 26% of the length against 44% it should not be confused, but the blind sheet must be rerun. The bounds stay 35.4 x 35.4 x 120 m.
- **Acceptance test:** an unbriefed panel names the Settler's nose on a rerun of `Evidence/Lineup/Blind/Cold-1` with stated confidence "sure". The bell hub of the `threerear` back-face frame has no magenta pixel at a threshold that finds today's 120.

### A2-08 The Freighter's two ends are twins, and its face is a van's
- **Asset:** Freighter.
- **Scene:** berthed; 92 x 26 px on the phone to 490 x 205 px in the desktop Dock shot of a full station.
- **Evidence:** Software preview, `Evidence/Agent2/d-full-dock-close-freighter-native.png` (box 975,1025 to 1505,1270 of `d-full-dock-close`): the cab at lower left. Blender, `Evidence/Agent2/Freighter-cab-star.png`; `Evidence/Lineup/Ships-side-Normalized-black.png`, Freighter cell, both end blocks.
- **What the player sees:** a good train of containers, with corner posts and louvred doors, pulled by a van: a rounded cab with a wraparound windscreen, a grille with a headlamp and a round hatch where the wheel would be. In outline the cab (10.0 x 7.2 x 11.7 m) and the engine block (12.8 x 10.6 x 10.1 m) are near twins and the bells are 3.7 m stubs. Twelve containers fill twelve slots; `Tools/StationModels/README.md` says ten in twelve.
- **Likely cause:** mesh, high.
- **Severity:** major (the cab, as a scale cue); minor (the ends).
- **Exact proposed change:** replace the cab with a twelve-sided drum 7.2 m across and 11.7 m long carrying three window rows 2.8 m apart; delete the grille, headlamp and round hatch. Remove the aft pair of containers (z = 34), leaving 13.6 m of bare spine ahead of the engine: an 11 px gap on the phone that marks the tail and matches the README. Lengthen the two bells from 3.67 to 7.5 m and shorten the engine block from 10.1 to 6.3 m, so the length stays 110 m. Cut the containers' bevel from 0.67 to 0.15 m. About +300 vertices.
- **Disciplines:** Blender artist.
- **Effort:** M.
- **Risks:** if the container count is a game value, the owner decides (section 7). The bounds stay 38.0 x 10.78 x 110 m.
- **Acceptance test:** an unbriefed panel names nose and role on the rerun cold sheets. `Shoot3D.py --part Freighter --az 135 --el 14 --width 26 --target 0,0,-48` shows nothing a road vehicle has.

### A2-09 The Trader and the Freighter are one scheme, and the Trader dissolves into Command
- **Asset:** Trader, Freighter.
- **Scene:** berthed; the Trader along Command's lock face for its one-hour visits.
- **Evidence:** Blender, `Evidence/Lineup/Ships-top-Normalized-black.png`, lower row: both tails carry the same pair of square radiators and two small bells. Software preview, `Evidence/Agent2/d-dock-close-trader-native.png` (box 1290,890 to 1850,1230) against `Evidence/Agent2/t-full-dock-close-ships-native.png`, where the same ship stands clear on the line and reads perfectly.
- **What the player sees:** two cargo ships built as cab, repeated load, two small bells, flat radiators aft and whisker antennas; nothing says which is the visiting merchant. Along Command the three spheres read as the station's own tanks.
- **Likely cause:** mesh (shared ends), high; assembly (berth choice), medium: I did not review the station's tanks.
- **Severity:** major for role, minor for shape.
- **Exact proposed change:** keep the Trader's spheres. Give its stern its own forms: bells from 3.29 to 5.8 m long, taken out of the engine block so the length stays 80 m; the two radiators stood on edge where they are (x = +/-10.4 m), so that from above the tail no longer copies the Freighter's; whiskers removed. Take `accent` off the middle sphere. Assembly, for the owner: send the visiting Trader to the first free place on the line, not to Command's face.
- **Disciplines:** Blender artist; engine developer for the berth.
- **Effort:** M.
- **Risks:** the bounds (30 x 21.98 x 80 m) must hold: an edge-on radiator at y -4.8 reaches y -9.25 against a floor of -9.88.
- **Acceptance test:** on a rerun of the cold sheets an unbriefed panel does better than chance at "which is the visiting merchant". In `base-dock`, desktop, the Trader's outline does not touch a station part.

### A2-10 The seat's colour says nothing about whose a ship is
- **Asset:** all seven.
- **Scene:** every scene.
- **Evidence:** measurement, `Evidence/Agent2/Measurements.md` section 6. Software preview, `Evidence/Agent2/t-siege-raiders-x5-and-native.png`: a pale-blue nacelle on the hostile.
- **What the player sees:** the same blue on the hostile (308 m2), the visiting merchant (1,465 m2) and the player's courier (194 m2); the same amber in every window.
- **Likely cause:** material assignment, high.
- **Severity:** minor alone; it is what makes A2-03 and A2-05 hard.
- **Exact proposed change:** reserve `accent` for hulls that belong to the seat. On the Raider and the Trader move those faces to `truss` or `panel`. No vertices.
- **Disciplines:** material artist.
- **Effort:** S.
- **Risks:** the meaning of `accent` is a design matter (section 7); state must still be told by light, so this is identity only.
- **Acceptance test:** measured `accent` area is 0 on Raider and Trader.

### A2-11 One bell, two boxes, one bevel
- **Asset:** all seven.
- **Scene:** the desktop Dock shot; the hero shots.
- **Evidence:** measurement, `Measurements.md` sections 1 and 2. Software preview, `Evidence/Agent2/d-dock-close-guard-native.png`: the three flank pods look like pillows.
- **What the player sees:** every engine in the fleet is the same nozzle stretched; fittings are the same two boxes (884 of 1,014 shells); every box's bevel is about a fifth of its smallest side, so armour, housings and containers all look moulded from one soap.
- **Likely cause:** mesh, high.
- **Severity:** minor at gameplay size; it is why no hull earns a 4 for finish.
- **Exact proposed change:** three bell profiles at 24 sides: a long vacuum bell (length 1.5 diameters) for Survey and Raider, a short clustered bell for Guard and Settler, a hauler's bell for Freighter and Trader. A bevel rule by manufacture: armour and cast blocks 0.15 m, sheet housings 0.05 m, only primary hull forms 0.5 m or more. About +2,100 vertices for the 14 bells; none for the bevels.
- **Disciplines:** Blender artist.
- **Effort:** M.
- **Risks:** with A2-01 to A2-08 this list totals about +5,100 vertices, which lands on the 100,000 setting (94,972 today). Either find the room in the Freighter's 270 small boxes (about 7,500 vertices), or raise the setting (`NeuronClient/GltfModel.h:55-56`, its mirror in `Tools/StationModels/GltfModel.py`, a test, ADR-079). Draws, textures and shadow passes do not change.
- **Acceptance test:** `Scripts/kit.py` reports at least three distinct bell shells and at least three bevel classes on each hull.

### A2-12 The Survey ship's finest parts are thinner than a pixel, and two of them merge
- **Asset:** SurveyShip (and the wreck).
- **Scene:** arrival shot 3; Command's two berths.
- **Evidence:** Software preview, `Evidence/Agent2/t-arrival-03-wreck-031-033-035-x3.png` (enlarged three times; native beside it): the dish feed. `Evidence/Agent2/d-dock-close-seat-survey-native.png` (box 1560,790 to 2120,1130): two dishes.
- **What the player sees:** at 2.8 px/m the 0.16 m feed struts are dashed lines. Two Survey ships at Command are two pale discs with the bodies lost. Turned from the star, the dish goes black against the sky in the Blender three-quarter frame (`Evidence/Blender/Sheets/SurveyShip-Turnaround.png`); its back is a dark `panel` disc. That is not confirmed in a game frame, where ambient light is added.
- **Likely cause:** mesh (strut width), high; material (the dish's back is `panel`), high.
- **Severity:** minor.
- **Exact proposed change:** struts from 0.16 to 0.45 m (1.3 px in the wreck shot). The dish's back from `panel` to `hull`, with eight ribs, once a game frame from behind confirms the loss.
- **Disciplines:** Blender artist.
- **Effort:** S.
- **Risks:** a pale back removes the dark-then-bright blink that may help the tumble read; check in motion.
- **Acceptance test:** scenario `arrival`, tablet, `wait:33000`: every strut is an unbroken line.

## 5. The seat's required work

### 5.1 The blind test (one reader: me)

| Sheet | Identity | Nose |
|---|---:|---:|
| Cold-1, side, normalized | 5 / 7 | 7 / 7 |
| Cold-2, three-quarter, normalized | 5 / 7 | 7 / 7 |
| Learned-1, side, phone full station | 7 / 7 | 7 / 7 |
| Learned-2, three-quarter, phone full station | 7 / 7 | 7 / 7 |
| Learned-3, three-quarter, phone Dock shot | 7 / 7 | 7 / 7 |
| Learned-4, top, phone full station | 7 / 7 | 7 / 7 |

Cold confusion, both sheets added (rows: what it is; columns: what I called it):

| Is \ Called | Seat | Survey | Guard | Trader | Freighter | Settler | Raider |
|---|---:|---:|---:|---:|---:|---:|---:|
| SeatShip | 2 | | | | | | |
| SurveyShip | | 2 | | | | | |
| GuardShip | | | 2 | | | | |
| Trader | | | | 0 | **2** | | |
| Freighter | | | | **2** | 0 | | |
| Settler | | | | | | 2 | |
| Raider | | | | | | | 2 |

The score flatters the fleet. Confidence I wrote down before marking: Trader against Freighter "coin flip"; seat's ship against Raider "could equally be the courier"; the Settler's nose and the Freighter's nose low; the seat's ship at 0.77 px/m "by size alone". Learned, there are no confusions to tabulate. The answers, cues and full marking are in `Evidence/Agent2/Blind-Answers.md`.

### 5.2 The unlabeled comparison at real gameplay sizes

Two sheets of in-game crops (Software preview), each hull's own box from the draw list plus 4 px, native pixels below and an enlargement above:
- [`Evidence/Agent2/InGame-Unlabeled-Phone-FullStation.png`](../Evidence/Agent2/InGame-Unlabeled-Phone-FullStation.png), from `p-full` and `p-siege`, enlarged six times.
- [`Evidence/Agent2/InGame-Unlabeled-Tablet-FullStation.png`](../Evidence/Agent2/InGame-Unlabeled-Tablet-FullStation.png), from `t-full` and `t-siege`, enlarged three times.

Key, for the lead's panel only. Phone: A Freighter, B SeatShip, C Trader, D Raider, E GuardShip, F Settler, G SurveyShip. Tablet: H GuardShip, J Trader, K SeatShip, L Settler, M Raider, N SurveyShip, P Freighter. I built these sheets, so I could not test myself on them. My reading as their maker: A, C, E, F and G read at native phone pixels; B is a pale sliver with station behind it; D is a fleck. The Blender blind sheets show each hull alone on a plain ground. The game does not: it shows them overlapped, against the station, partly in its shadow, and with their dark radiators lost in the sky.

### 5.3 Confusing pairs

| Pair | Where | Why | Finding |
|---|---|---|---|
| Trader and Freighter (role) | cold, any size | one scheme; the words carry the role, the shapes do not | A2-09 |
| SeatShip and Command | base view, all sizes | pale spike on a pale wall, half hidden | A2-03 |
| Raider and noise or interface marks | siege, phone | 22 x 6 px, nose-on, dark | A2-05 |
| Trader and the station's tanks | berthed at Command | spheres beside spheres | A2-09 |
| SurveyShip and SurveyShip | Command's two berths | two discs, bodies lost | A2-12 |
| Settler nose and tail | in outline, small or in shadow | a plate and four cups at each end | A2-07 |
| Freighter nose and tail | all sizes | twin end blocks, stub bells | A2-08 |
| SeatShip and Raider | cold side view | needle, bell and square panels on both | A2-02, A2-05 |
| Trader and Freighter ends, from above | phone | the same wide bar and round lump | A2-09 |

### 5.4 Keep, change, remove

| Hull | Strongest read | Keep | Change | Remove |
|---|---|---|---|---|
| SeatShip | a dart with two shoulder tanks | the plan; the single bell; the ventral docking collar, the fleet's one human-scale fitting | bell to 48 sides with a thin lip; tanks to 24 sides and `accent`; hull into three stepped modules; nose into a 3 m boom with an `accent` tip | 6.8 m of the 9.25 m canopy and its plinth; the stern's plain blocks; 1.1 m of each 1.5 m lamp |
| SurveyShip | a dish on a cross | the 19.9 m dish, the probe mast, the 15 m booms and their heads | struts 0.16 to 0.45 m; dish back pale and ribbed; body split into two modules by a 0.15 m step | the 8.1 m canopy; 2.4 m of each 3 m lamp |
| GuardShip | a wedge with a dark keel | the wedge, the keel's dark, two roof mounts and one keel mount, three bells | visor to three 0.5 m slits; pod bevels 0.66 to 0.15 m | 133 of the 143 m2 of glass; 3.3 m of each 4 m lamp |
| Freighter | a string of beads | the spine, the 13.6 m container rhythm, the posts and louvred doors, the two accent containers | cab to a windowed drum; bells 3.7 to 7.5 m; engine block 10.1 to 6.3 m; container bevel 0.67 to 0.15 m | the aft pair of containers; grille, headlamp and round hatch |
| Settler | a drum with a lit waist | the 30.3 m drum and its rows of lit panes, four landers, four tanks, the four 22 x 12.8 m radiators between them, four bells | nose plate 20.7 to 31 m; thrust plate from a 23.4 m disc to a 17 m frame; bell pitch 8.04 to 8.7 m; landers 12 to 24 sides | nothing |
| Trader | three spheres | the three 21 m spheres on a keel beam, cab below the beam | bells 3.3 to 5.8 m and canted 10 degrees through the load; radiators stood on edge | whiskers; `accent` on the middle sphere |
| Raider | a trident (from above only) | two 38 m prongs ahead of the pod; engines out on booms; the off-centre, mismatched build | nacelle caps and pod face pale; canopy to a slit | all `accent`; the 8.2 m canopy |

Radiators on every hull: A2-04.

### 5.5 The wreck

Judged in Software preview, `Evidence/Agent2/t-arrival-03-wreck-033-half.png` and `t-arrival-03-wreck-031-033-035-native.png` (the wreck's 240 px square from each frame; enlarged copy `-x3`).
- **Not opened or stripped: pass.** It is a whole probe: dish, both booms, a closed hull, no gap, no missing plate. All its shells are closed (`Evidence/Metrics/Topology.csv`).
- **Sunlit: pass.** The dish face and the body's sunward side are lit; the rest is ambient.
- **Tumbling: unverified.** Three stills spanning four seconds cover about 10 degrees (one turn in 150 s); the change is barely visible. Whether it reads as tumbling needs the shot in motion.
- **Risk:** the dashed 0.16 m struts (A2-12) are the one thing that could read as frayed or broken as it turns. The unlit lamp faces draw as amber times the light: one or two amber pixels at the feed on the tablet, negligible; unverified at desktop size.
- **Unlit:** the canopy is dark and no window glows: it reads dead. If the canopy goes (A2-06), dark ports must still tell "nobody home".

## 6. Trailer, release, first fixes

**In a trailer today:** the Settler three-quarter at the Dock shot (`d-dock-close`); the Trader standing clear on the line (`t-full-dock-close`); the Survey ship alone, and as the wreck in shot 3 held wide; the turn-over as a silhouette (`p-motion-turnover-*`). Not the bell shot and not the seat's ship at home.

**Would hold back release:** A2-01 (the game's closest shot shows a polygon), A2-03 (the player cannot find their own ship), A2-05 (the enemy is three flecks), A2-04 (a forbidden read in the hero shot), A2-06 with A2-02 (the fleet reads a quarter of its size).

**Fix first:** (1) the SeatShip's bell and stern, A2-01; (2) the SeatShip's mark at home, A2-03, with A2-10; (3) the Raider's pale front, A2-05; (4) radiators, A2-04; (5) the Settler's and Freighter's ends, A2-07 and A2-08. The first three touch two parts and fit inside today's vertex setting.

## 7. Unverified and open

**Needs a device.** Everything about final appearance: lamp point lights and their shadows, MSAA, crawling of sub-pixel struts and thin slabs, frame time. Whether the Freighter's back-facing strip shows as a gap.

**Not seen.** Tablet frames of arrival shots 7 and 9, and shot 6 beyond `078` (there the ship is 21 x 28 px, a pale knot with a lit core: `Evidence/Agent2/t-arrival-06-behind-078-seatship-x4.png`). Any arrival frame at desktop size. The wreck and the turn-over in motion. The Raider larger than 45 px, and a siege of a full station: no frame shows either.

**Small slips, noted without a finding.** The Trader's two bells push along a line 6.2 m below the centres of the three spheres that are its load; raising them does not fit (the aft sphere reaches z = 39 of a hull that ends at 40), so cant them up by about 10 degrees through the load. The Freighter's back-facing strip under the windscreen (Blender, `Evidence/Agent2/Freighter-three-backfaces-cab-x4.png`), about 3 x 0.4 m, would be a culled gap of about 13 x 2 px in the desktop Dock shot. `Evidence/Metrics/BackFaces.csv` reports 0 magenta pixels for every hull, while a looser threshold on the same frames finds 120 on the Settler and 10 on the Freighter.

**For another specialist.** Agent 3: whether the shared base image has an ungridded region for radiators and window rows in the emission image. The station reviewer: why the Trader merges at Command; I did not study the station's tanks. The technical reviewer: the threshold of `Evidence/Metrics/BackFaces.csv`; whether a 48-sided bell changes what `MakeExhaust.py` measures.

**For the owner, through the lead.**
1. Is `accent` meant as the seat's colour only? If so, it comes off the Raider and the Trader (A2-10).
2. May the raiders be yawed off the line and brought to 1,500 m (A2-05), or must they be fixed by their faces alone?
3. May the seat's ship stand 10 m off the lock (A2-03), or must it be found by colour alone?
4. Ten containers or twelve on the Freighter, and does the count mean anything in play (A2-08)?
5. Should a visiting Trader take a place on the line, not Command's face (A2-09)?

**Limits of this review.** My blind test is one reader's. The viewer tests in the acceptance lines were not run. The radiator-to-bell ratio is a consistency figure across the fleet, not a thermal calculation.
