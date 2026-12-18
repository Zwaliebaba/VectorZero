# Agent 6: cinematic, gameplay readability and performance

Paths below are relative to `Design/Reviews/2026-12-18-Models/`. Every picture named is a **Software preview** frame unless it says **Blender**. No native GPU capture exists, and nothing in this report is a device measurement.

Sections 2, 4 and 6 are the fifteen-minute read. Sections 3 and 5 are the reference the brief asks for: the scores with their evidence, and the three tables.

## 1. Reviewer and method

**Seat.** Where a player meets each model: the base view on the phone (780 x 1688), the tablet (2560 x 1706) and the desktop (3200 x 2000), the arrival's shots, motion, and the cost of the frame.

**Read.** `Briefs/Common.md`, `Briefs/Agent-6.md`, `Evidence/Inventory.md`, `Evidence/RuntimeTrace.md`, `Evidence/ProjectConstraints.md`, `Evidence/README.md`, `Design/Playtests/C12-RunSheet.md`, `Design/ADR/ADR-078-Lamp-Lights.md:36`. Code read myself: `GameApp/BaseStation.cpp:1093-1220`, `GameApp/ArrivalScreen.cpp:267-282`, `GameApp/ShieldGlow.cpp:192`, `NeuronClient/Shader/MeshPS.hlsl:298-400`, `NeuronClient/Shader/MeshGlowPS.hlsl:150-220`, `NeuronClient/MeshLights.h:26-32,125-141`, `NeuronClient/MeshLights.cpp:143-275`, `NeuronClient/MeshStarShadow.h`, `NeuronClient/MeshPipeline.cpp:1360-1492`.

**Pictures opened** (whole or as native crops; crops are in `Evidence/Agent6/`, named by source frame):
- Gameplay, Software preview, `Evidence/Preview/Gameplay/`: `p-start`, `t-start`, `d-start`, `p-full`, `t-full`, `d-full`, `p-full-dock-close`, `t-full-dock-close`, `d-full-dock-close`, `p-dock-close`, `t-dock-close`, `p-dock-rest`, `t-week1`, `t-founding-dark`, `p-building`, `t-building`, `p-siege`, `t-siege`, `t-full-shield`, `p-full-shield` (crops).
- Arrival, Software preview, `Evidence/Preview/Arrival/`: tablet `02-hollin-012`, `-020`; `03-wreck-031`, `-033`, `-035`; `04-station-042`, `-062`; `05-bell-066`, `-069`, `-072`, `-075`; `06-behind-078`, `-090`, `-095`; `07-side-096`, `-099`, `-101`, `-103`, `-107`; `08-upbell-109`; `09-control-124`; `10-up-7000`; phone `p-arrival-07-side-103` at native pixels, and `p-arrival-03-wreck-033`, `-04-station-052`, `-05-bell-072`, `-06-behind-090`, `-09-control-124` at 40% only (`Agent6/p-arrival-03-04-05-06-09-sheet.png`).
- Motion, Software preview, `Evidence/Preview/Motion/`: `depart-00..05`, `dockglide-00..04`, `turnover-00..05`, `lock-00..05`, `bell-00..03`, `turn-00..01`, `struck-00..02`; `shield-00..02` measured, not viewed.
- Blender: `Evidence/Lineup/Blind/Learned-2-ThreeQuarter-PhoneFull.png`, `Evidence/Lineup/Ships-three-CommonScale-star.png`.
- My four extra Software preview frames, all phone: `Agent6/p-full-shield-msaa4.png` (`review-full-shield` with `SCREEN_PREVIEW_MSAA=4`), and three drawn by `Tools/ScreenPreview/Render.py` from the lead's finished draw lists because the queue had not reached them: `Agent6/x2-p-arrival-10-up-7000.png` (the hand-over), `Agent6/x3-p-arrival-08-upbell-112.png` (shot 8), `Agent6/x4-p-arrival-02-hollin-020.png` (shot 2). No Blender frame of my own.

**Measured** (scripts in `/tmp/claude-0/s/830263597628/scratchpad/agent6/`; tables in `Evidence/Agent6/`): sizes from `Metrics/ApparentSizes.csv` ([`SizeByFrame.csv`](../Evidence/Agent6/SizeByFrame.csv), [`Readability.md`](../Evidence/Agent6/Readability.md)); draws, vertices, triangles, lights and shadow passes counted from the draw lists of all 116 frames ([`FrameCost.csv`](../Evidence/Agent6/FrameCost.csv), [`ShadowCost.csv`](../Evidence/Agent6/ShadowCost.csv)); an edge-through-triangle test of docked hulls in world space ([`Overlap-full.csv`](../Evidence/Agent6/Overlap-full.csv), [`Overlap-pairs.txt`](../Evidence/Agent6/Overlap-pairs.txt)); pixel counts on the frames (lamp colour, clipping, brightness, frame-to-frame change).

**Could not check.** Anything on a device: frame time, memory, battery, the lamps' point lights and their shadows, MSAA on a GPU, texture filtering. Frames that had not landed when I closed the report (07:30 UTC): all four desktop arrival frames; the tablet extras `t-mid`, `t-lost`, `t-recovering`, `t-command4`, `t-full-dark`, `t-shield-1`, `t-shield-struck`, `t-turned-600`, `t-full-turned-1800`, `t-dock-freighter`. For those I used the draw lists (sizes, counts) and say so. Landed late and not opened: tablet `07-side-105`, `08-upbell-114`, `10-up-1500`, `-2600`; the queue's own phone `02-hollin-020`, `07-side-107`, `08-upbell-112` and `10-up-7000` (I had drawn three of them from the same draw lists); motion `turn-02..03`. Not opened at all: `d-dock-close`, `t-dock-rest`, `d-full-shield`, `p-week1`, `p-founding-dark`. **The `fullturn` sequence does not turn:** the draw lists of `p-motion-fullturn-00..03` hold the same part matrices (the `pan` action left `review-full` where it was), so a full station in a turn was not judged.

## 2. Headline

1. **Approve today: none outright.** There is no native frame and no ARM64 figure, so no model has adequate evidence for a final pass. On what the preview can show, five hold at every size a player meets them and I would pass them subject to the device look: **Keel, CommandDeck, HabitatRing, LabBoom, Freighter**. **CommandCore** is the best model in the base view and in shots 4, 6 and 7 (see `Agent6/t-arr06-090-command.png`), and fails only at shot 8's distance and through the lamp shader.
2. **What holds the rest back in the game.** (a) The film asks `SeatShip` to be a hero at 600 to 900 px and it was built for 60: a 16-sided bell fills the frame for 24 s (shots 5 and 8). (b) The base view shows the small hulls at 2 to 5 mm: the seat ship and the raiders are lost on the phone, the survey and guard ships are marginal, and the Settler passes through its neighbours. (c) States that must be told by light are not: an unlit lamp face is drawn lit in sunlight, the Shield at rest adds under one level of brightness, the build scaffold cannot be told from the module inside it. (d) One-pixel members at one sample a pixel: 39% of the yard lattice's lit pixels flip in a 1.9 degree turn.
3. **Largest visible gain inside the envelope.** Five changes that add no draw, no light and no texture: one shader line for unlit lamps (A6-02), re-centring the phone's Dock shot (A6-04), a berth rule for the Settler (A6-03), the Shield's resting level and the coil's tube (A6-07), and the seat ship's bell from 16 to 48 segments, a few hundred vertices on one draw (A6-01). The sixth is a device decision: four samples a pixel (A6-09), whose cost is unmeasured.
4. **Performance.** A start station submits 6 draws and 25,176 triangles; a full one 55 draws, 230,236 triangles and 223 lamp lights (1,338 cube-map faces). None of it has been timed on ARM64. The checks owed are listed in section 5.3.

## 3. Scores

C7 here is the frame-cost half only: what the part submits, whether that spend can be seen at the sizes it is met, and whether it forces shadow maps to be remade. A number is given only where that settles without a device (no lamp lights, no glow, nothing moving). Where the answer depends on what a lamp's cube map or the glow costs on an ARM64 GPU it is `unverified`.

| Asset | C1 | C2 | C3 | C4 | C5 | C6 | C7 | Confidence | Verdict you would give |
|---|---|---|---|---|---|---|---|---|---|
| Keel | 4 | - | - | - | - | 4 | unverified | medium | unverified (passes in use; device owed) |
| DepotTier | 3 | - | - | - | - | 4 | 4 | low | polish |
| DepotTank | 3 | - | - | - | - | 4 | unverified | medium | polish |
| ShipyardEnd | 3 | - | - | - | - | 4 | 4 | medium | polish |
| ShipyardBay | 3 | - | - | - | - | 3 | unverified | medium | polish |
| HabitatRing | 4 | - | - | - | - | 4 | unverified | medium | unverified (passes in use; device owed) |
| DockHub | 3 | - | - | - | - | 4 | 4 | low | polish |
| DockArm | 3 | - | - | - | - | 3 | unverified | medium | polish |
| CommandCore | 4 | - | - | - | - | 3 | unverified | high | polish |
| CommandDeck | 4 | - | - | - | - | 4 | unverified | medium | unverified (passes in use; device owed) |
| CommandCap | 4 | - | - | - | - | 3 | 4 | high | polish |
| LabCore | 3 | - | - | - | - | 4 | 4 | medium | polish |
| LabBoom | 4 | - | - | - | - | 4 | unverified | medium | unverified (passes in use; device owed) |
| ArrayMast | 3 | - | - | - | - | 4 | unverified | medium | polish |
| ArrayTip | 3 | - | - | - | - | 3 | 4 | medium | polish |
| Collar | 3 | - | - | - | - | 3 | 4 | high | polish |
| BuildFrame | 2 | - | - | - | - | 2 | 4 | high | substantial rework |
| ShieldField | 2 | - | - | - | - | 3 | unverified | medium | substantial rework (of how it is shown; small in code) |
| ShieldCoil | 3 | - | - | - | - | 2 | 3 | high | polish |
| SeatShip | 3 | - | - | - | - | 2 | unverified | high | substantial rework (the hero) |
| SurveyShip | 3 | - | - | - | - | 3 | unverified | medium | polish |
| GuardShip | 3 | - | - | - | - | 3 | unverified | medium | polish |
| Freighter | 4 | - | - | - | - | 4 | unverified | medium | unverified (passes in use; device owed) |
| Settler | 4 | - | - | - | - | 2 | unverified | high | polish (the fault is the berth spacing, not the hull) |
| Trader | 4 | - | - | - | - | 3 | unverified | medium | polish |
| Raider | 2 | - | - | - | - | unverified | unverified | high | substantial rework (of how it is shown) |
| Exhaust | 4 | - | - | - | - | 3 | 5 | high | polish |

Evidence, one sentence a score. Sizes are the longer box side; frames are Software preview.

- **Keel.** C1 4: the radiator slabs and ring foot end the spire at 73 px on the phone (`Agent6/p-full-station.png`, bottom) and 625 px at the start (`Agent6/t-start-keel.png`). C6 4: it carries the stack with no gap or clipping in `t-full` and holds in shot 7 (`t-arrival-07-side-096`, lower left). C7 unverified: 4,836 triangles and 6 lamp lights (36 cube faces).
- **DepotTier.** C1 3: at 20 px (1.8 mm) on the phone it is hidden by its own tanks (`Agent6/t-full-lower.png`, below the yard). C6 4: tanks sit on it with no gap at 1.66 px/m in the same crop; nothing closer exists. C7 4: 1,324 triangles, no lights, three at most.
- **DepotTank.** C1 3: reads as a tank cluster, not as six tanks, at 20 px on the phone (`Agent6/p-full-station.png`). C6 4: seated cleanly in `Agent6/t-full-lower.png`. C7 unverified: 8 lamp lights each, 48 of the full station's 223 on objects 1.7 mm across (A6-12).
- **ShipyardEnd.** C1 3: 43 px on the phone, reads only as the cage's ends (`Agent6/p-full-station.png`). C6 4: closes the bays cleanly in `Agent6/t-full-lower.png`. C7 4: 1,488 triangles, no lights.
- **ShipyardBay.** C1 3: reads as a lattice cage, but its members are one pixel (`Agent6/t-full-lower.png`). C6 3: 39% of its lit pixels flip between `p-motion-turn-00` and `-01` (`Agent6/p-motion-turn-strip-x2.png`, native strip beside it), and it cannot be told from the scaffold while building (A6-08). C7 unverified: 8 lamp lights each.
- **HabitatRing.** C1 4: the amber stack is the clearest lit read after Command at 58 px on the phone (`Agent6/p-full-station.png`, middle). C6 4: six stack with no gap in `Agent6/t-full-lower.png`, top. C7 unverified: 8 lights and 6,544 triangles each; six are 17% of the full station's triangles and 48 of its lights.
- **DockHub.** C1 3: 22 px on the phone and hidden by arms and ships (`Agent6/t-full-dock.png`). C6 4: no gap to the arms in the same crop. C7 4: 2,300 triangles, no lights.
- **DockArm.** C1 3: read by the ships on it, not by itself, at 34 px on the phone. C6 3: two arms on one side stand 24 m apart, which is what lets berthed hulls cross (A6-03, `Agent6/Overlap-pairs.txt`). C7 unverified: 2 lamp lights each.
- **CommandCore.** C1 4: drum, window band and lock read at 82 px on the phone and 692 px on the tablet (`Agent6/t-start-command.png`). C6 3: it carries shot 6 well (`Agent6/t-arr06-090-command.png`) but shot 8 puts a bare lock tube and wall across the lower 40% of the frame (`Agent6/x3-p-arrival-08-upbell-112.png`), and its unlit lamp strips are drawn lit (A6-02). C7 unverified: 8,336 triangles, 4 lamp lights.
- **CommandDeck.** C1 4: growth reads as more decks at 76 px on the phone (`Agent6/t-full-upper.png`, bottom). C6 4: stacks cleanly in the same crop. C7 unverified: 4 lamp lights each.
- **CommandCap.** C1 4: the cap reads at 176 px on the phone start (`Agent6/t-start-command.png`, top). C6 3: its central drum is a bare disc about 260 px across in the foreground of shot 6 for 19.5 s (`Agent6/t-arr06-090-command.png`, top centre), and its whips are under a pixel in the base view. C7 4: 1,876 triangles, no lights.
- **LabCore.** C1 3: a 29 px drum on the phone that the booms explain (`Agent6/t-full-upper.png`, middle). C6 4: booms meet it cleanly there. C7 4: 3,676 triangles, no lights.
- **LabBoom.** C1 4: the cross-arm silhouette is distinct at 70 px on the phone (`Agent6/p-full-station.png`, upper). C6 4: no clipping in `Agent6/t-full-upper.png`. C7 unverified: 3 lamp lights each.
- **ArrayMast.** C1 3: on the phone its dishes are white dots on a line at 23 px; on the tablet it reads (`Agent6/t-full-upper.png`, top). C6 4: four stack and alternate cleanly; 1% of its pixels flip in the turn pair. C7 unverified: 4 lamp lights each.
- **ArrayTip.** C1 3: a whip 0.20 m thick is under a pixel at every full-station view (`Agent6/t-full-upper.png`, very top). C6 3: the whip breaks into dashes at one sample. C7 4: 1,336 triangles, no lights.
- **Collar.** C1 3: reads as a cage, but three identical cages are the busiest thing on a new player's first screen (`Agent6/t-start-collars.png`, `Agent6/p-handover-station.png`). C6 3: its thin rings alias in `Agent6/d-start-collars.png`. C7 4: 3,376 triangles, no lights; three are 40% of the first screen's triangles.
- **BuildFrame.** C1 2 and C6 2: in `Agent6/p-building-frame.png` and `Agent6/t-building-frame.png` (640 x 504 px) the frame and the bay inside it are one tangle of hull-coloured lattice. C7 4: 3,136 triangles, no lights, one a build.
- **ShieldField.** C1 2: at rest it adds a median 0.7 of 255 levels to the sky inside it (`p-full-shield` against `p-full`, same camera). C6 3: the strike is a clipped spot on the spine that is gone in under 0.4 s (`Agent6/p-siege-shield.png`, `Agent6/p-motion-struck-strip.png`). C7 unverified: a both-faces additive pass up to 878 x 1,764 px that also holds the screen at 15 frames a second.
- **ShieldCoil.** C1 3: five ellipses do count the level, but as hairlines dimmer than the callout lines (`Agent6/t-full-shield-coils.png`). C6 2: at one sample 12% of the pixels on its path fail to light (`Agent6/p-full-shield-1x-vs-4x.png`, with `-x2` enlargement beside it). C7 3: 5,184 triangles a coil, 25,920 for five, drawn as one-pixel lines at every view.
- **SeatShip.** C1 3: a clear silhouette in the film's side view (`Agent6/t-arr07-096-ship.png`, 325 x 154 px) and on the phone in shot 2 (`Agent6/x4-p-arrival-02-hollin-020.png`), lost at home at 27 px on the phone, and at the phone's hand-over a 33 x 73 px sliver with no edge clear of Command (`Agent6/p-handover-station.png`); on the tablet's hand-over it reads (`Agent6/t-handover-command.png`). C6 2: shots 5 and 8 show a 16-sided bell and bare faces (A6-01). C7 unverified: 4 moving lamp lights and a star map redrawn every frame of the film.
- **SurveyShip.** C1 3: two white dishes carry it at 44 px; the body is lost (`Agent6/p-full-ships.png`). C6 3: as the wreck it reads at 170 px (`Agent6/t-arr03-033-wreck.png`) but its lamps are drawn lit (A6-02), and at the Dock the Settler passes through it. C7 unverified: 4 moving lamp lights.
- **GuardShip.** C1 3: a small dark wedge at 51 px on the phone (`Agent6/p-full-ships.png`). C6 3: 705 edge crossings with the Settler on the arm above it (`Agent6/Overlap-full.csv`). C7 unverified: 4 moving lamp lights.
- **Freighter.** C1 4: a long segmented spine at 92 px on the phone (`Agent6/p-full-ships.png`, left). C6 4: no crossing with any neighbour in the pair test and a steady departure (`Agent6/p-motion-depart-strip.png`). C7 unverified: 13,528 triangles and 4 moving lights.
- **Settler.** C1 4: a fat drum that reads at 95 px (`Agent6/p-full-ships.png`, right). C6 2: it crosses every neighbour but the Freighter (A6-03). C7 unverified: 12,868 triangles and 8 moving lights.
- **Trader.** C1 4: three beads at 65 px, unlike any other hull. C6 3: at Command's berth its spheres stand in front of Command and read as part of it (`Agent6/t-dock-close-ships.png`), and it crosses a Settler on the next arm. C7 unverified: 6 moving lights.
- **Raider.** C1 2: 22 px (1.9 mm) on the phone and 45 px on the tablet, a string of grey pixels with one blue (`Agent6/p-siege-raider1.png` beside `-x6`, `Agent6/t-siege-raider1.png` beside `-x4`). C6 unverified: no frame shows one large enough to judge, and no siege motion landed. C7 unverified: 8 moving lights each, 24 for three specks.
- **Exhaust.** C1 4: the lit throat reads at 220 px in shot 5 and marks the ship as a point of light at 3 to 21 px in shot 6 (`Agent6/t-arr06-078-ship.png` beside `-x6`). C6 3: by 75 s it is a hard-edged pure white disc of 36,644 px (`Agent6/t-arr05-075-bell.png`). C7 5: 33 vertices, one glow draw, film only.

## 4. Findings

### A6-01 The film's hero has a 16-sided bell and bare faces
- **Asset:** SeatShip (and CommandCore's lock in shot 8).
- **Scene:** arrival shot 5 (64 to 76 s), shot 8 (108 to 120.2 s), shot 2 on the tablet (9 to 26 s).
- **Evidence:** Software preview: `Agent6/t-arr05-072-bell.png` and `Agent6/t-arr05-075-bell.png` (crop 900,540-1700,1340 of `t-arrival-05-bell-072/-075`): the bell's rim, about 600 px across. `Agent6/p-motion-bell-03-bell.png` (70.3 s, phone) beside its `-x2`. `Agent6/t-arr08-109-bell.png` (crop 880,380-1680,1180 of `t-arrival-08-upbell-109`): sixteen flats about 110 px long round a white disc that is rounder than its throat. `Agent6/x3-p-arrival-08-upbell-112.png`: rim, and the lock below it. `Agent6/t-arr02-020-ship.png` (20 s). Measured from the mesh: exit and throat rings have 16 segments.
- **What the player sees:** a polygon, not a nozzle. At a rim radius of 272 to 315 px each flat stands 5 to 6 px off the circle on the tablet (2.5 px on the phone, 6 to 7 on the desktop, by scale). The tank end caps are faceted and the fuselage faces are 150 to 250 px of one flat colour. In shot 8 the lower 40% of the frame is Command's lock: a plain cylinder with three rings, two box braces and a blank wall.
- **Likely cause:** mesh (bell segments, no surface breaks); camera (a 20 degree lens at 30 m). High confidence.
- **Severity:** blocker for the film as a premium opening; not for the base view.
- **Exact proposed change:** re-segment the bell's exit rings and throat from 16 to 48 (flat-to-circle error falls from about 6 px to about 0.6 px on the tablet) and the tank end caps to match. Break the dorsal and flank faces with insets 3 to 5 cm deep every 2 to 3 m (1 px or more at shot 2's 20 px/m; a texture cannot carry it at 1.8 texels/m). Estimated 300 to 600 more vertices on one draw; no new texture, light or draw; the set stays under the present 100,000 setting (94,972 today).
- **Disciplines:** Blender artist; the leader for `MakeExhaust.py`.
- **Effort:** M.
- **Risks:** `Exhaust.glb` is derived from the measured bell, and `Check.py` and the 0.451 m clearance test fail until they agree: keep the exit and throat radii and their z. Best alternative with no mesh change: pull shots 5 and 8 back from 30 m, which rewrites ADR-073's figures and is the owner's decision.
- **Acceptance test:** `arrival` at 72 s on the tablet: no flat of the rim departs from a fitted circle by more than 1 px; the same at 112 s.

### A6-02 A lamp that is off is drawn lit wherever the star reaches it
- **Asset:** every part with `lamp` material; seen on SurveyShip (the wreck), CommandCore, Keel.
- **Scene:** arrival shot 3 (the wreck), shots 4 to 8 (the dark station), the dark and Output-lost states of the base view.
- **Evidence:** Software preview. Pixels with R >= 200, G >= 150 and R - B >= 60, which only the lamp palette reaches in sunlight (hull peaks at 216,205,186): `t-arrival-03-wreck-033` crop 1160,480-1400,720 (`Agent6/t-arr03-033-wreck.png`, `-x3` beside it): 15, median (234,196,141). `t-founding-dark`, CommandCore's box: 718, median (240,201,144), against 1,138 at (241,211,162) lit in `t-start` (`Agent6/t-founding-dark-command.png`). `t-arrival-07-side-096`, CommandCore's box: 1,327 on a station that is dark. Code: `MeshPS.hlsl:357` takes the lamp's own colour as its surface colour, `:384-386` only adds to it.
- **What the player sees:** the wreck that "carries no light" shows amber lamp pixels as it crosses Hollin; a dark station still has amber strips under its windows. Dark and lit lamp faces differ by 10 levels of green and 18 of blue.
- **Likely cause:** shader. High confidence (the measured colours equal the lamp palette under the star at N.L 0.84 to 1).
- **Severity:** major (the story's first image and the rule that state is told by light).
- **Exact proposed change:** in `MeshPS.hlsl` at line 357, for `MATERIAL_LAMP` take `base = lerp(g_materials[MATERIAL_PANEL].rgb, g_materials[MATERIAL_LAMP].rgb, g_lamp)`: an unlit lamp becomes a dark lens (78,79,79 in full sun) and a lit one is unchanged. Mirror it in `Tools/ScreenPreview/Render.py`. No cost in the frame.
- **Disciplines:** engine developer.
- **Effort:** S.
- **Risks:** the recovering state (lamp share 0.25) darkens; look at `t-recovering` again. The shader parity test must follow.
- **Acceptance test:** the three counts above read 0, 0 and 0; `t-start` stays within 5% of 1,138.

### A6-03 The Settler passes through the hulls on the arms above and below it
- **Asset:** Settler; DockArm and DockHub (spacing); SurveyShip, GuardShip, Trader as neighbours.
- **Scene:** a full Dock in the base view and the Dock shot.
- **Evidence:** measurement on the draw list of `p-full`, world space, every edge of one hull against every triangle of the other: SurveyShip against Settler 326 crossings over 4.1 x 2.7 x 8.0 m; Settler against GuardShip 705 over 14.3 x 2.4 x 8.7 m ([`Overlap-full.csv`](../Evidence/Agent6/Overlap-full.csv)). All 25 pairs on same-side arms: [`Overlap-pairs.txt`](../Evidence/Agent6/Overlap-pairs.txt): the Settler crosses Survey 326, Guard 375 to 705, Trader 684 to 1,587, another Settler 2,080; only the Freighter is clear. Software preview: `Agent6/t-full-dock-close-ships.png`, right-hand cluster; `Agent6/p-full-ships.png` beside `-x4`.
- **What the player sees:** on the right of the Dock two survey ships, the Settler, a guard and the seat ship are one heap; the survey ships show only as dishes poking out of the Settler's drum.
- **Likely cause:** assembly. Arms on one side are two hubs (24 m) apart; the Settler is 35.4 m across. High confidence.
- **Severity:** major.
- **Exact proposed change:** a berth rule in the view: a Settler takes an arm only where the same-side arms next to it are empty or hold a Freighter (10.8 m tall, clear in the test); a Trader never sits next to a Settler. No model changes. The alternative, a DockHub 18 m tall, adds 30 m to a five-arm station and moves the camera fit.
- **Disciplines:** engine developer.
- **Effort:** S to M.
- **Risks:** if which arm a ship takes is simulation state and not view state, this touches the save and is the leader's.
- **Acceptance test:** `overlap.py` over `review-full` and over every pair in `pairs.py` reports 0 crossings.

### A6-04 On the phone the Dock shot does not enlarge a young station
- **Asset:** all seven hulls, DockArm, DockHub (the closest view the game has).
- **Scene:** the Ships panel's Dock shot, phone.
- **Evidence:** Software preview: `p-dock-rest` against `p-dock-close`: the Keel's axis goes from 34.8 to 35.7 px and the seat ship from 25.7 to 26.3 px (x1.03); about three quarters of the 3D region in `p-dock-close` is empty. Tablet x1.2; a full station x2.15 on the phone and x1.53 on the tablet. Code: `BaseStation.cpp:1093-1220`: the shot's middle is drawn where the station's middle was, and `roomX` is the smaller distance from that middle to the room's edge times 0.9.
- **What the player sees:** the panel that exists to show ships shows them at the size they already were: a 2.4 mm seat ship at the right edge with black beside it.
- **Likely cause:** camera. The phone's rest layout parks the station at about x = 620 of 780, so the width the shot may fill is about 160 px. High confidence.
- **Severity:** major.
- **Exact proposed change:** glide the shot's middle to the middle of the free room during the Dock shot, then take `roomX` from half the room's width. On the phone that bound rises from about 160 px to about 350 px.
- **Disciplines:** engine developer.
- **Effort:** S.
- **Risks:** marks and callout lines must glide with it; ADR-047's text on the shot changes.
- **Acceptance test:** `base-dock` on the phone: the seat ship is at least 50 px long in the Dock shot (26 px today) and no hull is cut by the region's edge.

### A6-05 The player's own ship cannot be found at home
- **Asset:** SeatShip; also SurveyShip, GuardShip.
- **Scene:** the first screen after the film, and every base view after.
- **Evidence:** Software preview: `Agent6/x2-p-arrival-10-up-7000.png`, crop `Agent6/p-handover-station.png` (370,460-570,760) beside `-x3`: the ship is the pale sliver right of centre on Command's drum, 33 x 73 px; its pale nose lies across Command's pale wall and its dark body across the dark window band, and a callout line's end dot (33 white pixels) sits on its tail at (503,591). On the tablet the same moment reads: `Agent6/t-handover-command.png` (crop 1040,300-1560,760 of `t-arrival-10-up-7000`), 127 x 283 px, the dot again on its tail. Sizes at a full station: 27 px / 2.4 mm on the phone, 59 px / 6.3 mm on the tablet ([`Readability.md`](../Evidence/Agent6/Readability.md)). **Blender:** `Evidence/Lineup/Blind/Learned-2-ThreeQuarter-PhoneFull.png`: at phone-full scale the seat ship is a sliver about 10 px long.
- **What the player sees:** on the phone the ship they rode in on for two minutes has gone: no edge of it stands clear of Command, a callout dot covers its tail, and the Ships panel beside it says NONE.
- **Likely cause:** material (the hull's colours are Command's) and interface (the dot); true scale is the design. High confidence.
- **Severity:** major.
- **Exact proposed change:** move the callout's anchor off the lock. Give the seat ship a `lamp`-material strip along its spine and one on each radiator boom (emissive faces, no new light), so that docked it is a line of light against Command's wall. Keep true scale.
- **Disciplines:** Blender artist, engine developer (the anchor).
- **Effort:** S.
- **Risks:** the strip must not pass for a window band; its brightness on a device is unverified.
- **Acceptance test:** the hand-over on the phone: at least 12 pixels inside the ship's box are brighter by 60 levels than Command's wall behind it, and no interface mark lies in the box.

### A6-06 The raiders are specks
- **Asset:** Raider.
- **Scene:** a siege in the base view.
- **Evidence:** Software preview: `Agent6/p-siege-raider1.png`, `p-siege-raider2.png`, `p-siege-raider3.png`, each beside its `-x6`; `Agent6/t-siege-raider1.png`, `t-siege-raider2.png`, `t-siege-raider3.png`, each beside its `-x4`. 22 px / 1.9 mm on the phone, 45 px / 4.8 mm on the tablet, at a Command 1 station; a full station's camera stands further back and makes them smaller.
- **What the player sees:** three strings of grey pixels, each with one blue. Nothing says hostile, armed or ship.
- **Likely cause:** camera (3,000 m beyond the axis at true scale, `BaseScreen.cpp:1733-1754`). High confidence.
- **Severity:** major.
- **Exact proposed change:** this needs a design decision. Stand them 600 to 800 m off instead of 3,000 m: by the frame's own scale about 60 to 70 px on the phone and 125 to 150 px on the tablet at Command 1. Inside today's rules the alternative is an interface mark for each raider. Either way cut the Raider's lamp lights from 8 to 2: 24 moving lights become 6.
- **Disciplines:** engine developer; the owner for the distance.
- **Effort:** S.
- **Risks:** the camera's fit includes what stands off; nearer raiders may shrink the station.
- **Acceptance test:** `base-siege` on the phone: each raider's box is at least 55 px, and four people in five name the three shapes as ships without the panel.

### A6-07 The Shield at rest cannot be seen, and its strike reads as a lamp inside the station
- **Asset:** ShieldField, ShieldCoil.
- **Scene:** a station with the Shield built; a siege.
- **Evidence:** Software preview. `p-full-shield` minus `p-full` (same camera): sky pixels inside the field's box gain a median 0.7 of 255 levels; 4.4% gain more than 5, and those are the coils. `Agent6/t-full-shield-coils.png`: a 1 m tube is under a pixel; the coil's median rise is 37 levels where the callout lines stand at 149. `Agent6/p-siege-shield.png`, `Agent6/t-siege-glow.png`: the strike is a spot 68 px (phone) and 148 px (tablet) wide with 221 and 1,188 clipped pixels, at (-6.1, 41.0, -69.7), the far side of the shell, seen through the collars. In motion (`Agent6/p-motion-struck-strip.png`, crop 312,471-532,691 of `p-motion-struck-00..02`): a 31 px spot with 291 clipped pixels at the strike, a faint veil 0.2 s later, nothing at 0.4 s. At rest (`p-motion-shield-00..02`, 1.5 s apart): 5% of the field's pixels change by more than 2 levels, none by more than 11. Code: `ShieldGlow.cpp:192` (resting level 0.005), `MeshGlowPS.hlsl` (`STRIKE_PEAK` 1.2, `STRIKE_SPOT_METERS` 8).
- **What the player sees:** a top-level Shield is five grey hairlines, and the screen is redrawn 15 times a second for a shimmer of two levels. Under fire, a cyan light flashes on the spine for a few frames.
- **Likely cause:** shader constants; mesh (tube radius). Medium confidence: the glow's look on a device panel is unverified.
- **Severity:** major.
- **Exact proposed change:** raise the resting level until the median sky pixel inside the shell gains 4 to 6 levels on the phone frame (still under 3% of full scale). Take the coil's tube from 1 m to 2.5 to 3 m, or give it a `lamp` strip that is lit while the Shield holds. Lower `STRIKE_PEAK` until nothing clips, widen the spot from 8 m to about 20 m, and hold the veil of the strike's second frame for a full second: it is the one moment the shell itself is seen. No added cost: the pass is already drawn.
- **Disciplines:** engine developer, Blender artist (the coil).
- **Effort:** S.
- **Risks:** "faint, never a solid" is a design rule; the owner sets how faint. The alternative that touches no rule is the coil's lamp strip alone.
- **Acceptance test:** the difference of `review-full-shield` and `review-full` on the phone has a median of at least 4 levels in the field's box; no pixel of a strike frame has a channel at 250 or more.

### A6-08 The build scaffold cannot be told from the module inside it
- **Asset:** BuildFrame (with ShipyardBay, Collar).
- **Scene:** any build or upgrade.
- **Evidence:** Software preview: `Agent6/p-building-frame.png` beside `-x2`; `Agent6/t-building-frame.png` (the frame is 640 x 504 px there).
- **What the player sees:** a thicker tangle where a clean cage was. Nothing says this one is being built.
- **Likely cause:** material (frame and bay share the hull colour) and mesh (the same density of member). High confidence.
- **Severity:** major (building is the game's most frequent event).
- **Exact proposed change:** move the frame's members to `accent` and add `lamp` strips at its eight corners, lit while the build runs: light tells the state, and emissive faces add no shadow map. Remove the frame's inner diagonals so the module shows through.
- **Disciplines:** Blender artist.
- **Effort:** S.
- **Risks:** the frame is stretched to the section's height; strips must survive the stretch.
- **Acceptance test:** `base-building` on the phone: the mean colour of the frame's pixels differs from the bay's by at least 40 levels, and its corners are the brightest pixels of the section.

### A6-09 One-pixel members crawl at one sample a pixel
- **Asset:** ShipyardBay, Collar, BuildFrame, ShieldCoil, ArrayTip, CommandCap, and every hull's booms.
- **Scene:** any drag of the station; the film's slow shots.
- **Evidence:** Software preview. `p-motion-turn-00` and `-01` (a 1.93 degree turn; `Agent6/p-motion-turn-strip.png`, `-x2` beside it): of the pixels lit in the yard lattice's box (349,568-449,693), 39% are lit in one frame only; in Command's box, which is wider and so moves further, 13%. `Agent6/p-full-shield-1x-vs-4x.png`: on the five coils' path 88% of pixels light at one sample and 96% at four; the dimmest tenth rises 1.2 levels at one sample and 8.9 at four. Thinnest members, from the meshes: SeatShip 0.10 m, Trader and Raider 0.13 m, ArrayTip 0.20 m, CommandCap 0.27 m.
- **What the player sees:** dotted coils and whips; lattices that sparkle as the station turns.
- **Likely cause:** mesh (members under a pixel) and the one-sample setting (`Client.cpp:63`). Medium confidence: the preview is not a GPU, and this needs a device.
- **Severity:** major.
- **Exact proposed change:** decide four samples on a device (section 5.3, check 2). Inside today's setting: delete or merge every station member thinner than 0.6 m (1 px at the tablet's full-station scale) into fewer, thicker ones. That lowers the vertex count.
- **Disciplines:** engine developer and the owner (samples); Blender artist (members).
- **Effort:** S for the build flag, M for the meshes.
- **Risks:** the cost of four samples on ARM64 is unmeasured.
- **Acceptance test:** the turn pair on a device capture: the lattice's flipped share is no more than twice Command's.

### A6-10 The hero is in shade at the burn's peak and at lock contact
- **Asset:** SeatShip.
- **Scene:** arrival shot 6 near 95 s; shot 7 from 99 s to contact at 107.2 s.
- **Evidence:** Software preview: `Agent6/t-arr06-095-ship.png` (crop 300,200-560,550 of `t-arrival-06-behind-095`) beside `-x2`: in the ship's 215 x 310 px box the median brightness is 3 of 255 and 321 of 66,650 pixels pass 60. `Agent6/t-arr07-099-101-103-lock.png` (crop 1040,640-1500,1100 of each): medians 13, 16 and 20; at contact (`Agent6/t-arr07-107-lock.png`, same crop of `t-arrival-07-side-107`) 20, with 3% of the box over 60. Phone: `Agent6/p-motion-lock-strip.png`. Code: the film's ambient is zero (`ArrivalScreen.cpp:267-282`).
- **What the player sees:** at the height of the braking burn, a black shape with one white dot; at the lock, a dark body with one lit nose facet.
- **Likely cause:** lighting (the star is behind the ship in both shots, and there is no ambient). **Unverified:** the ship's four lamp lights are on and the preview does not draw them.
- **Severity:** major if the lamps do not carry it; otherwise none.
- **Exact proposed change:** capture both seconds on a device first. If the body is still under 30 levels, move two of the ship's four lamp lights to wash its own flanks, or rely on the strip of A6-05. No new light.
- **Disciplines:** engine developer (capture), Blender artist.
- **Effort:** S.
- **Risks:** moving a light changes the pools on Command at the lock.
- **Acceptance test:** device captures at 95 s and 105 s: the median brightness of the ship's box is at least 30 of 255.

### A6-11 The engine's hot face ends as a white paper disc
- **Asset:** Exhaust.
- **Scene:** arrival shot 5 from 72 s; shot 8 to about 114 s.
- **Evidence:** Software preview: `Agent6/t-arr05-075-bell.png`: 36,644 pure white pixels, a disc 218 px across with a hard edge. Its centre runs (152,145,135), (223,161,136), (255,255,182), (255,255,255) at 66, 69, 72 and 75 s, and climbs evenly from 70.0 to 70.3 s in `p-motion-bell-00..03`.
- **What the player sees:** a flat circle of white on a matt bell that takes no light from it.
- **Likely cause:** shader (a glow part has one colour a frame) and lighting (the face's light on the bell is not built, ADR-073:80). High confidence.
- **Severity:** minor.
- **Exact proposed change:** none inside the pipeline gives a gradient. With A6-01 the disc at least sits in a round throat. A warm wash on the bell's wall needs the face to be a light: one unshadowed light for 60 s of film, a new cost whose size is a device question.
- **Disciplines:** engine developer.
- **Effort:** M.
- **Risks:** it reopens a decision ADR-073 closed.
- **Acceptance test:** at 75 s the bell's inner wall within 0.5 m of the throat is at least 40 levels brighter than its rim.

### A6-12 Lamp lights are spent where they cannot be seen, and one more can remake every map
- **Asset:** DepotTank, HabitatRing, Raider; every part with lights.
- **Scene:** a full station; a ship docking; a siege.
- **Evidence:** counts from the draw list of `p-full` ([`ShadowCost.csv`](../Evidence/Agent6/ShadowCost.csv)): 223 lamp lights, 1,338 cube faces; making every map once takes 7,584 draws and 33.2 million triangles; 47 of 55 parts are reached by more than the 8 lights a part may use (the most is 48). Six tanks and six rings hold 96 of the 223 lights on parts 20 px and 58 px across on the phone. Code: `MeshLights.h:31-32,140-141`: the shadow array grows 96 slices at a time, and when it grows every map in it is gone.
- **What the player sees:** unverified. The preview leaves lamp lights out, so what these lights add to the picture is not known, and neither is the hitch when the array grows.
- **Likely cause:** lighting (the count and placement of lights in the `.glb` files). High confidence in the counts.
- **Severity:** major until measured.
- **Exact proposed change:** measure first (section 5.3, checks 4 and 5). If the first show of a full station or a docking is felt: DepotTank from 8 lights to 2 and HabitatRing from 8 to 4 (60 fewer lights, 360 fewer faces, 27% of the total), the windows' emission carrying the ring; Raider as in A6-06.
- **Disciplines:** engine developer (measure), Blender artist (lights).
- **Effort:** S.
- **Risks:** fewer pools of light on the Depot; judge on a device capture, not on the preview.
- **Acceptance test:** `--measure-lights` and a `--frame-log` run through a docking at a full station, before and after, on the ARM64 tablet.

## 5. The seat's required work

### 5.1 The arrival, shot by shot

Software preview frames; "list" means the size comes from the draw list of a frame that had not landed, and "sheet" is `Agent6/p-arrival-03-04-05-06-09-sheet.png`, five phone frames at 40%, used for composition only. Sizes are the projected box. Shot 1 (0 to 9 s) has no model in frame.

| Shot, film seconds, lens | Frames | In frame, and how large | Verdict | What it exposes |
|---|---|---|---|---|
| 2 Hollin over the nose, 9-26 s, 10 degrees | `t-arrival-02-hollin-012`, `-020`; phone `Agent6/x4-p-arrival-02-hollin-020.png`; desktop list | SeatShip from behind and above, 791 x 897 px on the tablet (axis 612 px, 65.6 mm), cut by the frame's foot at 12 s; on the phone a box of 361 x 409 px, the hull about 260 px, under a centred Hollin; 927 x 1,050 on the desktop | Flatters on the phone, **exposes** on the tablet and desktop; 17 s is long | Flat fuselage faces with no break, faceted tank caps, slab radiators (A6-01) |
| 3 The wreck crosses Hollin, 26-40 s, 10 degrees | `t-arrival-03-wreck-031`, `-033`, `-035`; phone `p-arrival-03-wreck-033` (sheet) | The wreck, 180 to 159 px (19 to 17 mm) on the tablet; 77 px on the phone, a pale cross on Hollin under the premise's first line | **Holds**: dish, booms and pods read, sunlit, and nothing reads as opened or stripped | 15 amber lamp pixels on a ship that carries no light (A6-02) |
| 4 The station ahead, 40-64 s, 6 degrees | `t-arrival-04-station-042`, `-062`; phone `p-arrival-04-station-052` (sheet) | Dark station, the lock centred: CommandCore 268 x 110 px at 42 s, 442 x 180 at 62 s; 153 px on the phone at 52 s | **Flatters**: a shape that hides stars | Nothing |
| 5 Into the bell, 64-76 s, 20 degrees | `t-arrival-05-bell-066`, `-069`, `-072`, `-075`; `p-motion-bell-00..03` (70.0-70.3 s); `p-arrival-05-bell-072` (sheet) | The bell fills the frame: rim about 600 px, hot face 220 px (100 px on the phone, 258 desktop list) | **Exposes most** of anything in the game | 16-sided rim and throat, thick lip, faceted tank caps (A6-01); a white disc by 75 s (A6-11) |
| 6 Behind Command, 76-95.5 s, 36 degrees | `t-arrival-06-behind-078`, `-090`, `-095`; phone `p-arrival-06-behind-090` (sheet) | Command's cap and top across the lower left; SeatShip 21 x 28 px at 78 s, 86 x 124 at 90 s, 215 x 310 at 95 s (68 x 115 on the phone at 90 s); hot face 3, 10, 21 px | **Flatters Command** (panel breaks, grilles, hatches at about 14 px/m); the ship is a speck for 12 s | The cap's bare central drum; the ship black by 95 s (A6-10) |
| 7 From the side, 95.5-108 s, 40 degrees | `t-arrival-07-side-096`, `-099`, `-101`, `-103`, `-107`; `p-arrival-07-side-103`; `p-motion-turnover-00..05` (97.2-98.45 s), `p-motion-lock-00..05` (106.0-107.25 s) | Station left, ship right: SeatShip 325 x 154 px at 96 s, axis 306 px (32.7 mm); CommandCore 802 x 454; phone ship axis 140 px | **The film's best frame** at 96 to 99 s: bell, tank, nose and radiators all read | Body in shade from 99 s to contact (A6-10); 1,327 lamp pixels on the dark Command (A6-02) |
| 8 Up the bell, 108-120.2 s, 20 degrees | `t-arrival-08-upbell-109` (`Agent6/t-arr08-109-bell.png`); phone `Agent6/x3-p-arrival-08-upbell-112.png` (112 s) | Bell from 30 m below, in shade: rim about 580 px on the tablet round a pure white disc of 218 px (36,631 px) at 109 s, (255,255,172) at 112 s; Command's lock across the lower 40% (CommandCore's box is 14,012 px on the tablet) | **Exposes** the bell again and Command's lock; shade hides some of it | 16-sided rim; a plain lock tube, braces and wall (A6-01) |
| Control, 120.2 s on | `t-arrival-09-control-124`; phone `p-arrival-09-control-124` (sheet) | The dark station face on over the ice, the ship a pale blade at the lock in the middle, one control at the foot: CommandCore 809 x 428 px, SeatShip 93 x 299 | **Holds**: quiet, and the ship reads against a dark Command | Nothing new |
| Hand-over (the first base screen) | `t-arrival-10-up-7000` (`Agent6/t-handover-command.png`); phone `Agent6/x2-p-arrival-10-up-7000.png` | Tablet: CommandCore 845 x 437 px, SeatShip 127 x 283. Phone: CommandCore 216 px (340 in `p-start`), SeatShip 33 x 73 | Station reads on both; the ship reads on the tablet and is **lost on the phone** | No clear edge against Command, a callout dot on its tail (A6-05) |

The lens does two different things. At 6 and 10 degrees from hundreds of metres (shots 3, 4) it flattens and flatters: the models read as silhouettes. At 20 degrees from 30 m (shots 5, 8) one 3.4 m bell is a third of a tablet, and nothing built for 60 px survives that.

### 5.2 Readability

The whole table, all 27 by three devices with pixels and millimetres, is [`Evidence/Agent6/Readability.md`](../Evidence/Agent6/Readability.md). The verdicts at a full station at rest (the closest view is about twice this, see A6-04):

| | Phone (0.75 px/m) | Tablet (1.66 px/m) | Desktop (2.22 px/m) |
|---|---|---|---|
| **Reads** | Keel, ShipyardBay, HabitatRing, CommandCore, CommandDeck, LabBoom, Freighter 92 px / 8.2 mm, Settler 95 / 8.6, Trader 65 / 5.8 | those, and DepotTank, ShipyardEnd, DockArm, CommandCap, LabCore, ArrayMast, GuardShip 113 / 12.1 | as the tablet, and SurveyShip 131 / 17.3 |
| **Marginal** | DepotTank 20 / 1.7, ShipyardEnd, DockArm, CommandCap, LabCore, ArrayMast 23 / 2.0, ArrayTip, ShieldCoil, SurveyShip 44 / 4.0, GuardShip 51 / 4.6 | DepotTier, DockHub, ArrayTip, ShieldCoil, SeatShip 59 / 6.3, SurveyShip 98 / 10.5 | DepotTier, DockHub, ArrayTip, SeatShip 79 / 10.5 |
| **Lost** | DepotTier 20 / 1.8, DockHub 22 / 1.9, SeatShip 27 / 2.4, ShieldField, BuildFrame, Raider 22 / 1.9 | ShieldField, BuildFrame, Raider 45 / 4.8 | not captured: BuildFrame, Raider, Shield |

What works: the spire reads as a sequence on every device (`Agent6/p-full-station.png`): array, lab, command, dock, habitat, yard, depot, keel each have a silhouette class of their own. That is the silhouette discipline of *Homeworld* applied to modules, and it is the set's real strength.

### 5.3 Cost, and the device checks owed

Counted from the draw lists; one draw a placed part. **None of these is a time.** "Maps" is the work to make every lamp cube map once: each of a light's six faces draws every solid its reach meets.

| Frame | Draws | Vertices | Triangles | Lamp lights | Cube faces | Maps: draws / triangles | Parts over the 8-light cap |
|---|---:|---:|---:|---:|---:|---|---:|
| Start (`p-start`) | 6 | 20,259 | 25,176 | 10 | 60 | 180 / 0.74 M | 0 |
| Week 1 (`p-week1`) | 14 | 36,525 | 45,524 | 37 | 222 | 876 / 2.90 M | 10 |
| Dock in use (`p-dock-rest`) | 22 | 71,789 | 85,960 | 67 | 402 | 1,644 / 7.53 M | 16 |
| Half built (`t-mid`) | 27 | 86,855 | 110,320 | 99 | 594 | 3,228 / 13.76 M | 25 |
| Full (`p-full`) | 55 | 181,017 | 230,236 | 223 | 1,338 | 7,584 / 33.16 M | 47 of 55 |
| Full, Shield 5 | 60 + 1 glow | 195,417 + 4,034 | 256,156 + 8,064 | 223 | 1,338 | 8,226 / 36.49 M | 51 |
| Siege, Command 1 | 11 + 1 glow | 35,955 + 4,034 | 45,924 + 8,064 | 34 (24 moving) | 204 | 384 / 1.55 M | 0 |
| Arrival, any shot | 8 + 1 glow | 27,271 | 32,032 | 4 (all moving) | 24 | 24 / 0.06 M every frame | 0 |

- **The star's map** (2,048 px square) draws every solid again and is remade on every frame in which anything moves: every frame of a drag, of a ship's five-second departure (21 draws, 78,148 triangles in `p-motion-depart-00`), and of the whole film (8 draws, 32,032 triangles).
- **Moving lights** remake their six faces each moving frame: a departing Freighter 24 faces and 324,672 triangles; three raiders 144 faces and 498,240 triangles; the seat ship in the film 24 faces and 63,072 triangles.
- **The Shield's glow** is one additive draw over both faces of a shell up to 643 x 1,299 px on the tablet and 878 x 1,764 px on the desktop, with three `atan2` and four filament evaluations a pixel, and it keeps a built Shield's screen drawing at 15 frames a second.
- **Textures:** three images in all; nothing I recommend adds one.
- **Memory:** ADR-078:36 gives the shadow array's own arithmetic (1,344 slices of 256 x 256 x 2 bytes); what a device commits is "not yet measured".
- **Measured so far:** x64 history rows only (an RTX 4070, from the lattice era) and WARP in CI. Nothing on ARM64; no `LightMeasure-*.json` or `TextureMeasure-*.json` is in the tree.

**What each kind of recommendation adds.**

| Recommendation | Adds |
|---|---|
| N more vertices on a part | N x 52 bytes in the table; its triangles once in the lit pass, once in the star's map when that is remade, and once in each cube face whose light reaches it (a full station's part is reached by 7.7 lights on average) |
| A new placed part | one lit draw, one star-map draw, and a draw in every cube face that reaches it |
| A new lamp light | six 256 px faces, each drawing every solid in reach; every 16th light grows the array and remakes all maps |
| A `lamp` or emission strip (A6-05, A6-07, A6-08) | no draw, no light, no map: emissive faces only |
| A shader constant or one line (A6-02, A6-07) | nothing |
| Four samples a pixel (A6-09) | unmeasured: the lit, glow and resolve passes at four samples |
| This report's mesh changes together | about 300 to 600 vertices on SeatShip; fewer on the station where thin members go |

**Device checks owed** (ARM64 tablet first; `Design/Playtests/C12-RunSheet.md` sections 3 to 6):
1. `VectorZero.exe --frame-log` on the home base's Outpost tab: a drag of ten seconds or more (turning), then the last four frames before the screen stops asking (at rest); the mean and the most of each column.
2. The same with a build whose `STATION_MULTISAMPLE` is true (`Client.cpp:63`): the cost and the look of four samples; settle A6-09.
3. `VectorZero.exe --frame-log` through the whole arrival without Skip: the star map and 24 cube faces are remade every frame for 120 s.
4. `VectorZero.exe --measure-lights`, three runs a machine, giving `LightMeasure-<date>-<time>.json`: the lamp maps' cost and memory.
5. `--frame-log` on the fullest save there is, across a ship docking and a ship leaving: the frame in which the shadow array grows, and five seconds of moving lights.
6. `--frame-log` with the Shield on screen: 120 frames at rest and 120 through a strike; then the run sheet's battery hour with the Shield on and off screen.
7. `python Tools\StationModels\MakeTextureMeasure.py C:\VZ\TextureMeasure`, then `VectorZero.exe --measure-textures C:\VZ\TextureMeasure`, three runs.
8. The star's shadow at 2,048 px, 4,096 px and as two maps (run sheet section 5): look at Command's shadow edge in shot 7.
9. Captures for the look (run sheet section 6): the film at 33, 72, 95, 105 and 112 s; the first base screen; a dark and a lit station; a siege; a Shield at rest. These settle A6-02, A6-07, A6-10 and A6-12.

## 6. What I would put in a trailer today, what would hold back release, what I would fix first

**Trailer today** (Software preview; each needs a device capture before it is cut): shot 4 at 42 to 62 s, the dark station over the lock; shot 6 at 90 s, Command's top over the ice (`t-arrival-06-behind-090`); shot 7 at 96 to 99 s, the turn-over beside Command; shot 2 framed as the phone has it (`Agent6/x4-p-arrival-02-hollin-020.png`); the station against Hollin (`t-week1`); the full spire on a tablet (`t-full`).

**Would hold back release:** the bell in shots 5 and 8 (A6-01); lamps that read lit on the wreck and on dark stations (A6-02); the Settler through its neighbours (A6-03); a phone Dock shot that shows nothing (A6-04); raiders and a Shield that cannot be seen (A6-06, A6-07); and the absence of any ARM64 figure.

**Fix first, in this order:** A6-02 (one line, the story's first image), A6-01 (the bell), A6-03 and A6-04 (the Dock), then the device run of section 5.3, which decides A6-09, A6-10 and A6-12.

## 7. Unverified and open

**Needs a device:** every frame time, memory and battery figure; the lamps' point lights and shadows everywhere (so A6-10 and A6-12 in full, and how any lit station finally looks); four samples (A6-09); the Shield's glow on a real panel (A6-07); the star shadow's edge on Command in shot 7; texture filtering.

**Not seen** (not landed, or not opened: section 1): every desktop arrival frame; the Output-lost and recovering states; a full station dark; a full station in a turn (the `fullturn` capture did not turn); a siege or a build on the desktop; raiders in motion.

**For the owner:**
1. May the Shield's resting glow rise to about 5 of 255 levels, or must its state ride on the coils alone (A6-07)?
2. May raiders stand nearer than 3,000 m, or carry an interface mark (A6-06)?
3. If the bell is not rebuilt, may shots 5 and 8 stand further back than 30 m (A6-01)?
4. Four samples a pixel: decide after check 2.
5. Is the arm a ship takes view state or simulation state (A6-03)?

**For other specialists:** the seat ship's surface breaks and whether its nose blade sits within the no-swept-surfaces rule (art direction, hard surface); the lamp line's parity in `Render.py` (technical); whether the Collar should be lighter as an empty site (art direction).
