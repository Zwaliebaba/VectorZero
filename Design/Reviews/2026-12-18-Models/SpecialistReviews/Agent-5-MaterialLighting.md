# Agent 5: material, lighting and rendering

Paths are relative to `Design/Reviews/2026-12-18-Models/`. Every picture cited is labeled **Blender** or **Software preview**. There is no native GPU capture in this review.

## 1. Reviewer and method

**Seat.** How every surface answers light in this game's renderer; primary reviewer of `ShieldField` and `Exhaust`.

**Read.** `Briefs/Common.md`, `Briefs/Agent-5.md`, `Evidence/RuntimeTrace.md`, the Shield and engine parts of `Evidence/ProjectConstraints.md`, `NeuronClient/Shader/MeshPS.hlsl` and `MeshGlowPS.hlsl` in full, `NeuronClient/MeshStarShadow.h`, `GameApp/ShieldGlow.h`, and the mesh pass of `Tools/ScreenPreview/Render.py`.

**Pictures opened (Software preview unless marked).** Gameplay: `t-start`, `p-start`, `t-founding-dark`, `t-full`, `t-full-shield`, `p-full-shield`, `t-dock-close`, `t-full-dock-close`, `d-full-dock-close`, `t-week1`, `t-building`, `t-siege`, `p-siege`. Arrival: `t-arrival-02-hollin-020`, `-03-wreck-033`, `-04-station-042`, `-05-bell-066/069/072/075`, `-06-behind-090`, `-07-side-096/103`. Motion: `p-motion-turn-00` to `-03`, `p-motion-bell-00` to `-03`; `p-motion-shield-00/01` were measured, not viewed. I worked from native crops, all kept in `Evidence/Agent5/` under the source frame's name. Blender: four frames of my own at the game's rest angle (`Evidence/Agent5/RootCause/Blender-start-gameangle-*.png`). The three images, extracted read-only from the `.glb` files: `Evidence/Agent5/Images/`. Of the per-part Blender sheets I opened reduced copies of `Evidence/Blender/Sheets/CommandCore-Diagnostics.png` and `SeatShip-Diagnostics.png` only; no finding rests on them.

**Commands run.** `Evidence/Tools/Shoot3D.py --station start --az=-20 --el 16.5 --sun-rel=-45.4,20 --mode clay|albedo|materials|star` (4 frames). `Tools/ScreenPreview/Render.py` on the review's own draw lists for ten one-variable phone frames (my whole allowance), with `SCREEN_PREVIEW_MSAA=4`, with edited copies of the draw list, or through a scratch copy of the renderer whose whole difference is `Evidence/Agent5/RootCause/Render-switches.diff`. My own scripts for the palette, the UV use and the pixel statistics (`Evidence/Agent5/*.py`). Nothing outside the review folder was changed.

**Could not check.** Anything on a GPU. The lamps' point lights and their shadows, which the software preview leaves out: every statement below about lamps lighting a hull is arithmetic. Frames that had not landed when I closed: `t-recovering`, `t-lost`, `t-full-dark`, `t-shield-1`, `t-shield-struck`, `t-arrival-08-upbell-*`, `p-motion-struck-*`, `p-motion-shield-02` onward. The recovering state is therefore judged from my own lamp-share variant of `p-start`, and the engine's cooling and the strike's decay are unverified.

## 2. Headline

1. **Approve today:** from this seat, none of the 25 lit models. None reaches 4 in material quality and response to light. The best material moments are Command's lit window band, the Settler, Freighter and Trader at Dock distance, and the dark station lit from below by the ice. `ShieldField` is a sound idea that needs polish. `Exhaust` is a placeholder: one flat colour.
2. **What prevents it** is five shared causes, not 25 separate faults. (a) 77% of hull and panel area is one blank cream texel at 1.8 texels a metre. (b) One sample a pixel breaks every thin member into dashes that crawl. (c) The shadow side has almost no light: a shadowed hull face looking up is (6, 6, 6). (d) `truss` and `accent` have the same luminance, and `hull` against `truss` is 1.8 to 1. (e) Everything that emits is a flat patch: the engine's face is one colour, lit glass is one beige, a lamp face looks the same lit or unlit in sunlight.
3. **Largest visible gain inside the envelope:** asset work first, at no memory cost: paint the blank tile as plating and re-unwrap onto it; change two palette entries; map lamp faces onto a dark texel so that an unlit lamp is dark; give ship glazing real windows. Then three small renderer items: the four-sample path that already exists (cost unmeasured on a device), the ambient constant, and the engine's face. Do **not** buy a specular term: my sketch of one changed 0.5% of station pixels.
4. **Waiting on a device:** the cost and final look of four samples; whether the lamps' pools lift the shadow side and carry lit, recovering and dark; texture filtering on the GPU; all frame time, memory and battery figures.

## 3. Scores

C5 is the only category my brief assigns for the lit models, so each verdict below is the one C5 alone would earn. The two effects have their set.

| Asset | C1 | C2 | C3 | C4 | C5 | C6 | C7 | Confidence | Verdict you would give |
|---|---|---|---|---|---|---|---|---|---|
| Keel | - | - | - | - | 3 | - | - | high | polish |
| DepotTier | - | - | - | - | 3 | - | - | medium | polish |
| DepotTank | - | - | - | - | 3 | - | - | medium | polish |
| ShipyardEnd | - | - | - | - | 3 | - | - | medium | polish |
| ShipyardBay | - | - | - | - | 3 | - | - | medium | polish |
| HabitatRing | - | - | - | - | 3 | - | - | medium | polish |
| DockHub | - | - | - | - | 3 | - | - | medium | polish |
| DockArm | - | - | - | - | 3 | - | - | medium | polish |
| CommandCore | - | - | - | - | 3 | - | - | high | polish |
| CommandDeck | - | - | - | - | 3 | - | - | medium | polish |
| CommandCap | - | - | - | - | 3 | - | - | high | polish |
| LabCore | - | - | - | - | 3 | - | - | medium | polish |
| LabBoom | - | - | - | - | 3 | - | - | medium | polish |
| ArrayMast | - | - | - | - | 3 | - | - | medium | polish |
| ArrayTip | - | - | - | - | 3 | - | - | medium | polish |
| Collar | - | - | - | - | 3 | - | - | high | polish |
| BuildFrame | - | - | - | - | 3 | - | - | medium | polish |
| ShieldCoil | - | - | - | - | 2 | - | - | medium | substantial rework |
| SeatShip | - | - | - | - | 2 | - | - | high | substantial rework |
| SurveyShip | - | - | - | - | 3 | - | - | medium | polish |
| GuardShip | - | - | - | - | 3 | - | - | medium | polish |
| Freighter | - | - | - | - | 3 | - | - | medium | polish |
| Settler | - | - | - | - | 3 | - | - | medium | polish |
| Trader | - | - | - | - | 3 | - | - | medium | polish |
| Raider | - | - | - | - | 3 | - | - | low | polish |
| ShieldField | 3 | 4 | n/a | n/a | 3 | 3 | unverified | medium | polish (65 of 100 on the four scored) |
| Exhaust | 2 | 3 | n/a | n/a | 1 | 2 | 4 | high | substantial rework (46 of 100) |

The 3s are not equal. Nearest to 4, in order: CommandCore, Settler, Freighter, Trader, LabCore, DepotTank, HabitatRing. Weakest of the 3s: Keel, DockArm, ShipyardBay, ArrayTip, LabBoom. C3 and C4 are n/a for the two effects: a glow has no construction and no edge finish.

All pictures in this list are **Software preview**; `A5/` is `Evidence/Agent5/`; the shares are from `A5/PartPixelStats.txt`.

- **Keel** 3: the radiators are near-black slabs (58% of its pixels under 32 of 255) and the cone is plain cream; the lamp ring and grille tiles at the foot are the only material events. `A5/t-start-station-native.png`, bottom third.
- **Collar** 3: cream posts and dark clamps separate well, but ring members and posts differ by `hull` against `truss` only and the rings break into dashes. `A5/t-start-station-native.png`, middle; `A5/RootCause/Pair-RC01-msaa-collars-3x.png`.
- **CommandCore** 3: the lit window band is the best material passage in the game; above it the roof's facets are blank cream with hairlines, seen at 28 px a metre in the arrival. `A5/t-start-station-native.png`, top; `A5/t-arrival-06-behind-090-command-roof-native.png`.
- **CommandDeck** 3: the window bands read, but stacked decks shade each other to black (41% of pixels under 32). `A5/t-full-station-native.png`, the Command stack.
- **CommandCap** 3: almost wholly the blank tile; form is carried by the facets' Lambert steps alone. `A5/t-start-station-native.png`, the roof's centre.
- **HabitatRing** 3: the cream and dark banding reads at full-station size; its lit `glass` is the flat beige of A5-08. `A5/t-full-dock-close-dock-native.png`, lower centre.
- **DockHub** 3: reads as a banded drum; up to a quarter of its pixels are under 16. `A5/t-full-dock-close-dock-native.png`, centre.
- **DockArm** 3: 30% of its pixels are under 16 in both full-station frames; the arms are black strokes on a black sky. `A5/t-full-dock-close-dock-native.png`, the arms either side of the hub.
- **DepotTier** 3 and **DepotTank** 3: the tanks take a clean terminator, which Lambert does well on a sphere; the tier is dark trim. `A5/t-full-station-native.png`, the Depot section.
- **ShipyardEnd** 3 and **ShipyardBay** 3: an open frame whose diagonals change their dash pattern from frame to frame under a drag, studded with flat cream lamp squares. `A5/p-motion-turn-00-03-shipyard-truss-3x.png`; `A5/t-dock-close-dock-native.png`, bottom.
- **LabCore** 3: cream spheres with a blue-grey middle sphere: the one place `accent` reads as a second colour. `A5/t-dock-close-dock-native.png`, centre.
- **LabBoom** 3: its hull carries no texture; 28% of pixels under 16. `A5/t-full-station-native.png`, the Lab section.
- **ArrayMast** 3 and **ArrayTip** 3: thin members and a dark tip (41% under 16) that merge with the sky. `A5/t-full-station-native.png`, top.
- **BuildFrame** 3: the frame's beams (`truss`) and its node blocks (`hull`) are nearly one colour, so the scaffold reads as one cream lattice. `A5/t-building-buildframe-native.png`, the node blocks at mid height.
- **ShieldCoil** 2: `panel`-dark rings 1.4 to 1.6 px wide on the phone, dotted on a black sky; the Shield's level cannot be counted from them. `A5/RootCause/Pair-RC10-shield-coils-msaa-3x.png`, left half.
- **SeatShip** 2: the hero at 790 px is blank cream facets, a flat grey bell, black radiator slabs and a peach block for a lamp; 62% of its pixels sit in perfectly flat colour. `A5/t-arrival-02-hollin-020-seatship-native.png`.
- **SurveyShip** 3: as the wreck it reads whole and sunlit, which is what the story needs; its unlit lamp still shows as a warm dot. `A5/t-arrival-03-wreck-033-3x.png`.
- **GuardShip** 3: the blue-grey panels give it an identity; its lit canopies read as beige paint. `A5/t-dock-close-guard-3x-settler-2x.png`, left.
- **Freighter** 3: the best material rhythm of the hulls: cream, dark and blue containers in a row. `A5/t-full-dock-close-dock-native.png`, left.
- **Settler** 3: `panel` with emission gives it real windows; in the station's shadow it is a black mass with dots (30% under 16). `A5/t-dock-close-dock-native.png`, right; `A5/t-full-dock-close-dock-native.png`, centre right.
- **Trader** 3: spheres again, with the blue middle sphere; reads cleanly at Dock distance. `A5/t-full-dock-close-dock-native.png`, top right.
- **Raider** 3: seen only at 45 px; its lit `glass` makes a beige face. Low confidence. `A5/t-siege-raiders-6x.png`.
- **ShieldField** C1 3: at rest the rim is about 7 levels over the sky, by design almost invisible, so the Shield's presence rests on the coils. `A5/t-full-shield-station-60pct.png`, the limb.
- **ShieldField** C2 4: a thin [O III] shell, brighter at the limb, with filaments, is this game's own idea and never reads as a solid or a bubble. Same picture.
- **ShieldField** C5 3: correct and unclipped at rest; a strike clips to one flat teal over 1,188 px. `A5/p-siege-shield-native.png`.
- **ShieldField** C6 3 (low confidence): the drift moves 4,060 pixels by 4 levels or more in 1.5 s, at the edge of sight; the strike was seen at one instant only. `Evidence/Preview/Motion/p-motion-shield-00.png` and `-01.png`, measured.
- **ShieldField** C7 unverified: a screen-filling additive shell with per-pixel noise has never been timed on a tablet.
- **Exhaust** C1 2: at the burn's main shot it is 63 white pixels in a grey cup, with no glare and no light on the ship. `A5/t-arrival-06-behind-090-ship-4x.png`.
- **Exhaust** C2 3: a grey body by Planck's law behind a dark plume is honest and on identity; the execution is a constant.
- **Exhaust** C5 1: one colour across the whole disc at every temperature, clipped white for most of the burn; the bell wall beside it does not change by one level. `A5/t-arrival-05-bell-066-069-072-native.png`.
- **Exhaust** C6 2: the nine-second rise from red to white is smooth (6 to 8 levels a tenth of a second), then nothing moves; cooling unverified. `A5/p-motion-bell-00-03-throat-2x.png`.
- **Exhaust** C7 4: 33 vertices, one draw, one expression; its only technical fault is the 32-sided outline.

## 4. Findings

Observed defects come first in each finding; the change proposed is under its own field. Measurements are in `Evidence/Agent5/Measurements.md`.

### A5-01 The engine's hot face is one flat colour that lights nothing
- **Asset:** Exhaust (and the SeatShip's bell around it).
- **Scene:** arrival shots 5 and 8 (the bell from 30 m, the frame's subject) and shot 6 (the burn).
- **Evidence:** Software preview. `Evidence/Agent5/t-arrival-05-bell-066-069-072-native.png`, the disc in each of the three tiles; `Evidence/Agent5/p-motion-bell-00-03-throat-2x.png`; `Evidence/Agent5/t-arrival-06-behind-090-ship-4x.png`. Measured: one colour in the disc's centre 60 x 60 px in every frame; the bell wall unchanged to the level from 940 K to 1,687 K.
- **What the player sees:** a peach, then white, paper disc stuck in a grey funnel. Nothing glows around it and nothing is lit by it. At full burn it is a white dot.
- **Likely cause:** shader, certain: the HOT branch of `MeshGlowPS.hlsl` returns `starColour x GreyBody(CORE_KELVIN x lamp)` for the whole part. Mesh, in part: a 32-sided disc at 161 to 189 px a metre.
- **Severity:** blocker for the two shots whose subject it is.
- **Exact proposed change:** (1) Asset, inside D327: rebuild the disc in `MakeExhaust.py` as the core's exit face: about 61 hexagonal fuel-element ends with a dark gap of 12 to 15% between them, inside a rim of 64 segments, about 500 vertices in place of 33. The gaps keep form when the elements clip. (2) Renderer, inside D327: give the branch a radial coordinate and a cooler rim, `T x (1 - 0.15 r^2)`, so the nine seconds of heating and the cooling show a gradient. (3) Renderer, needs the owner because the design says "Nothing else is drawn": one shadowless spot light at the throat in the existing lamp-light loop so the bell's inner wall is lit by the core, and one additive glare quad in the glow pass.
- **Disciplines:** engine developer; Blender artist for the script.
- **Effort:** (1) S, (2) S, (3) M.
- **Risks:** (3) changes an approved statement and adds a branch to the glow shader; a glare that is too wide reads as the plume the science forbids.
- **Acceptance test:** in `t-arrival-05-bell-069` and `-072` the disc's centre 60 x 60 px holds more than 20 colours; no straight outline run longer than 13 px on the desktop frame; with (3), the bell wall's brightest pixel rises with the core's temperature.

### A5-02 Three quarters of every hull is one blank texel
- **Asset:** all 25 lit models; worst on SeatShip.
- **Scene:** everywhere; most exposed in arrival shot 2 (SeatShip at 26 px a metre) and shot 6 (Command's roof at 28).
- **Evidence:** Software preview. `Evidence/Agent5/t-arrival-02-hollin-020-seatship-native.png`, the spine from nose to bell; `Evidence/Agent5/t-arrival-06-behind-090-command-roof-native.png`. Measured: 76.7% of `hull` area and 75.6% of `panel` area map into the atlas's blank tile at a median 1.8 texels a metre; SeatShip 92.9%. In shot 2, 62.4% of the ship's pixels have four identical neighbours and ten colours cover half the ship.
- **What the player sees:** large, perfectly even cream facets: an untextured blockout. In shot 2 the star is 4 degrees from directly behind the camera (measured from the draw list), the flattest light there is, so only surface value could carry the ship, and there is none.
- **Likely cause:** material/texture, high confidence: the base-colour image is a sheet of decals and the plain surface was never given a sheet of its own. Camera/lighting adds to it in shot 2 and is fixed by the story (Hollin must be full).
- **Severity:** major.
- **Exact proposed change:** asset only, no new image, no loader change, no memory change. Paint tile 0 of the base-colour image (512 x 512 texels, now flat 0.94) as plating: seams 2 texels wide at 0.80, panels stepping 4 to 8% in value, fasteners at corners; paint the matching seam bevel into the same tile of the normal map. Re-unwrap every face that now sits on the blank point by box projection into that tile: 12 texels a metre on station modules, 16 on the hulls, 64 on the SeatShip's aft 8 m and bell. Islands may overlap in the tile. Keep a clean 16-texel corner for `truss`.
- **Disciplines:** material artist, Blender artist.
- **Effort:** L (every part is re-unwrapped), S for the two image tiles. Do SeatShip, Command and Keel first.
- **Risks:** seam lines that cross facets at odd angles look worse than none; fine lines shimmer at full-station size without anti-aliasing (they fall under a pixel, so mips should absorb them: check on a device).
- **Acceptance test:** `UvUse.py`: `hull` area under 4 texels a metre falls from 76.7% to under 10%. On the SeatShip crop of shot 2, pixels with four identical neighbours fall from 62% to under 25%.

### A5-03 The seat's ship casts and takes no star shadow in the arrival
- **Asset:** SeatShip; SurveyShip as the wreck.
- **Scene:** arrival shots 5 to 8.
- **Evidence:** code, `NeuronClient/MeshStarShadow.h`: a moving part is drawn into the star's map but does not stretch it, and whatever lies outside the map is lit. Software preview: `Evidence/Agent5/p-motion-bell-00-03-throat-2x.png`: the bell's inside shades by its normals only, with no cast edge from the lip, the star 33 degrees off the axis.
- **What the player sees:** pods, booms and the bell's lip float without contact; the ship looks pasted on. Shot 2 would not gain: its shadows fall straight behind their casters.
- **Likely cause:** camera/lighting set-up, high confidence from the code; how much of each frame changes is unverified.
- **Severity:** major (medium confidence).
- **Exact proposed change:** renderer set-up, no shader change: while the arrival's subject is the ship, fit the star's map to the ship's box, or to the union with the station once the ship is within the station's reach. A 30 m ship in a 2,048 map is 68 texels a metre.
- **Disciplines:** engine developer.
- **Effort:** S.
- **Risks:** a visible change of shadow sharpness at the cut where the fit changes; choose the fit by shot, not by frame.
- **Acceptance test:** draw `t-arrival-05-bell-066` and `-07-side-099` with the star shadow on and off (my `A5_NO_STARSHADOW` switch does this): the pair must differ on the ship.

### A5-04 One sample a pixel: thin members are dashes, and they crawl
- **Asset:** Collar, ShipyardBay, BuildFrame, ArrayMast, DockArm, ShieldCoil, every whip and lamp strip.
- **Scene:** the base view at rest and under every drag; worst on the phone and on the full station.
- **Evidence:** Software preview. `Evidence/Agent5/RootCause/Pair-RC01-msaa-collars-3x.png`: the collar's rings, left tile against right. `Evidence/Agent5/RootCause/Pair-RC10-shield-coils-msaa-3x.png`: coils and Habitat bands. `Evidence/Agent5/p-motion-turn-00-03-shipyard-truss-3x.png`: the diagonals' dash pattern differs in each of four frames. Measured: four samples change 26.0% of station pixels and 47.8% of `truss` pixels.
- **What the player sees:** rings and diagonals broken into dotted lines that shimmer as the station turns. It is the most noticeable fault in motion.
- **Likely cause:** renderer (`STATION_MULTISAMPLE = false`), certain for the cause; the look on a GPU is unverified.
- **Severity:** major.
- **Exact proposed change:** renderer: set `STATION_MULTISAMPLE` to true (`GameApp/Client.cpp:63`). The four-sample pipeline and its resolve exist. Cost: unmeasured on ARM64; the one recorded row (an RTX 4070, before lights, shadows and textures) is 0.003 to 0.128 ms for the station pass. Best alternative inside the pipeline, asset: no member under 1.5 px at its smallest gameplay size, which means thickening coils and the thinnest ring members by about a third.
- **Disciplines:** engine developer, with the owner's device.
- **Effort:** S to switch; the measurement is the work.
- **Risks:** memory and fill rate for four samples of colour and depth on a 2,560 x 1,706 tablet; the thickening alternative costs credible scale.
- **Acceptance test:** the `p-motion-turn` sequence on the device: no ring or diagonal shows a gap; the run sheet's frame time holds.

### A5-05 The shadow side falls to black
- **Asset:** all lit models; worst on docked ships and the Dock section.
- **Scene:** the base view; the Dock shot, where the player inspects ships.
- **Evidence:** Software preview. `Evidence/Agent5/t-full-dock-close-dock-native.png`: the Settler, centre right, lies in the station's shadow as a black mass with window dots; the Dock arms beside the hub. `Evidence/Agent5/RootCause/Pair-RC06-RC07-RC08-lighting-terms.png`, third tile: the same station without the ice fill. Computed: a shadowed `hull` face looking up is (6, 6, 6), tilted 45 degrees up (15, 14, 12), `panel` (1, 1, 1). Measured: 13.9% of the start station's pixels and 17% of the full station's are under 16; Settler 30%.
- **What the player sees:** roofs, upper flanks and any ship in the station's shadow merge with the sky. Silhouettes are lost exactly where two forms meet.
- **Likely cause:** lighting, high confidence: the only light off the star is a fill from below that gives nothing to a face looking up, plus an ambient of 0.27%. Lamp lights are missing from the preview and will lift patches 1 to 7 m around each lamp: unverified.
- **Severity:** major, pending the device.
- **Exact proposed change:** renderer, one constant: raise `STATION_AMBIENT` from 0.0027 to about 0.012, which puts a shadowed upward hull face at about (22, 21, 22) and leaves `panel` black; side-face contrast falls from 20 to 1 to about 17 to 1. No physical source justifies more: if Hollin is the 4.5 degrees across that the arrival gives, its shine is about 0.08% of the star by my arithmetic (albedo 0.5 assumed), two levels on hull. Asset alternative: none that lifts a shadow; a lamp near each berth would light a docked ship's flank, at one cube shadow map each.
- **Disciplines:** engine developer; the owner for the science rule.
- **Effort:** S.
- **Risks:** the term is not physical; too much flattens the terminator that gives the station its form.
- **Acceptance test:** `t-full-dock-close`: the Settler's pixels under 16 fall from 30% to under 12%; the start station's from 13.9% to under 6%; nothing in any frame reaches 250.

### A5-06 Truss and accent share one luminance; hull and truss are too close
- **Asset:** every part that carries `truss` or `accent`; most visible on Collar, BuildFrame, ShipyardBay, GuardShip.
- **Scene:** the base view at every size.
- **Evidence:** computed from the palette under the game's light: sunlit luminance ratio `truss` to `accent` 1.0 to 1, `hull` to `truss` 1.8 to 1 (CIEDE2000 13.3); on the shadow side `hull` to `truss` is 4.5. Software preview: `Evidence/Agent5/RootCause/Pair-RC09-palette.png`, left tile against right; `Evidence/Agent5/t-building-buildframe-native.png`.
- **What the player sees:** two materials, cream and dark. Structure, cladding and the blue-grey trim read as tints of one paint, and trim vanishes for anyone who sees colour poorly.
- **Likely cause:** material (palette), high confidence.
- **Severity:** major.
- **Exact proposed change:** asset: two palette entries, in every file that has them: `truss` (0.352, 0.353, 0.35) to (0.24, 0.245, 0.25); `accent` (0.25, 0.39, 0.51) to (0.10, 0.34, 0.64). Sunlit CIEDE2000 becomes hull/truss 21.4, truss/accent 22.9, hull/accent 31.9. Frame RC09 shows it on the start station.
- **Disciplines:** material artist.
- **Effort:** S (one value in each file; the repository's check keeps the palette single).
- **Risks:** a darker truss is weaker against the black sky on its shadow side; judge together with A5-05. The exact blue is an art call: mine is a demonstration.
- **Acceptance test:** `PaletteSeparation.py`: every sunlit pair at CIEDE2000 20 or more, and `hull` to `truss` luminance 2.5 to 1 or more.

### A5-07 Lit, recovering and dark differ by 2.5% of the picture, and an unlit lamp still looks lit in sunlight
- **Asset:** every part with `lamp` faces; SurveyShip as the wreck.
- **Scene:** the base view through an outage and its recovery; arrival shot 3.
- **Evidence:** Software preview. `Evidence/Agent5/RootCause/Pair-RC04-RC05-lamp-states.png`: lamp share 1, 0.25 and 0 side by side; 2.5% of station pixels differ, and the lamp faces go from (241, 211, 162) to a mean of (176, 146, 104), still warm and bright. `Evidence/Agent5/t-arrival-03-wreck-033-3x.png`: the warm dot on a ship that is meant to be dead. Computed: an unlit lamp face square to the star is (246, 207, 148).
- **What the player sees:** in sunlight the three states look alike at a glance, and a dead ship shows a light. The preview is a lower bound: lamp pools on the hull are missing from it.
- **Likely cause:** shader and material, certain (`MeshPS.hlsl:383-386`): an unlit `lamp` face is the lamp's palette colour under the star, and a lit one is the same palette colour unlit by anything.
- **Severity:** major, pending the device.
- **Exact proposed change:** asset, no shader change: give the `lamp` material the shared base-colour image and map every `lamp` face onto a dark square reserved in it (16 texels at 0.08, beside the clean corner of A5-02). The shader multiplies only the unlit colour by the texel, so a lamp becomes (75, 62, 42) unlit in sun, about (142, 123, 92) recovering and (241, 211, 162) lit. Renderer alternative: a separate unlit lens colour, one constant.
- **Disciplines:** material artist, Blender artist.
- **Effort:** S to M (a material record and a UV move in every part with lamps).
- **Risks:** a lamp face mapped carelessly onto plating; whether the recovering step reads still depends on the pools.
- **Acceptance test:** frame RC04 drawn again: the lamp faces' mean falls under 80 in every channel at share 0; the wreck in `t-arrival-03-wreck-033` shows no warm dot; on a device, a viewer names lit, recovering and dark from three stills.

### A5-08 Lit glass is a flat beige patch
- **Asset:** Freighter, GuardShip, Raider, SeatShip, SurveyShip, Trader, HabitatRing.
- **Scene:** the Dock shot; a siege.
- **Evidence:** Software preview. `Evidence/Agent5/t-dock-close-guard-3x-settler-2x.png`: the GuardShip's canopies, left, against the Settler's windows, right. Measured: every `glass` face of these seven maps into atlas tile 13, where the emission image is black, so lit glass is the shader's `lamp x 0.55` = (185, 161, 123) everywhere.
- **What the player sees:** canopies and window strips read as beige paint. The mullions and glazing drawn in the base image disappear when the lights come on.
- **Likely cause:** shader, certain: `lerp(colour, lamp x 0.55, lampShare)` replaces the textured surface at full share.
- **Severity:** major on the hulls, minor on HabitatRing.
- **Exact proposed change:** renderer: multiply the glow by the base texel, `lamp x 0.55 x texel`, one multiply on a texel already read (and the same line in the preview). Asset alternative, no shader change: assign ship glazing to `panel` on the window tiles with emission, as Settler and Command do; it loses the blue of unlit glass.
- **Disciplines:** engine developer, or material artist.
- **Effort:** S.
- **Risks:** the texel darkens the glow; the factor may need to rise from 0.55.
- **Acceptance test:** the GuardShip's canopy in `t-dock-close` holds more than one colour and its mullions are visible at 3 times enlargement.

### A5-09 The Shield's coils are dark, sub-pixel and dotted
- **Asset:** ShieldCoil.
- **Scene:** the base view once a Shield is built.
- **Evidence:** Software preview. `Evidence/Agent5/RootCause/Pair-RC10-shield-coils-msaa-3x.png`, left half; `Evidence/Agent5/t-full-shield-waist-native.png`. Measured: 3.3 px wide on the tablet, 1.4 to 1.6 px on the phone, `panel` colour (9, 9, 8) in shadow against the sky.
- **What the player sees:** broken dark threads. With the glow almost invisible at rest by design, nothing on screen says a Shield stands or at what level.
- **Likely cause:** material and mesh against the renderer's one sample; D310 chose thin `panel` coils.
- **Severity:** major.
- **Exact proposed change:** asset, touching D310: make the coils `truss` (sunlit (164, 157, 146)) with an `accent` band at each winding, and widen the tube by a third. Alternative inside D310: none in the asset; A5-04 alone makes them continuous but still dark.
- **Disciplines:** Blender artist; the owner for D310.
- **Effort:** S.
- **Risks:** brighter coils compete with the station's own trusswork.
- **Acceptance test:** on `p-full-shield` every coil is an unbroken ring and its sunlit luminance is at least three times the sky's.

### A5-10 A strike clips to a flat teal blob and reads through the station
- **Asset:** ShieldField.
- **Scene:** a siege.
- **Evidence:** Software preview. `Evidence/Agent5/p-siege-shield-native.png`, the patch behind the collar cage. Measured: 221 px on the phone and 1,188 on the tablet at one clipped colour, (0 to 3, 255, 213 to 229). The strike in this frame is on the far wall.
- **What the player sees:** a flat green light inside the station, more like a fire aboard than a hit on a field around it.
- **Likely cause:** shader (strike peak 1.2 with no shoulder, and no regard for which wall is struck), medium confidence: one instant seen.
- **Severity:** major (medium confidence).
- **Exact proposed change:** renderer: cap the strike's light at 0.8 with a wider falloff, and scale a strike by how far its wall faces the eye, 35% for the far wall. One dot product in the strike term.
- **Disciplines:** engine developer.
- **Effort:** S.
- **Risks:** D305's strike figures are approved; dimmer strikes on the phone.
- **Acceptance test:** `p-siege`: no pixel of the strike at 255 in green over more than 20 px, and a near-wall strike measurably brighter than a far-wall one.

### A5-11 The normal map costs a third of texture memory and is invisible at gameplay size
- **Asset:** all 25 lit models (the shared `Relief` image).
- **Scene:** the base view.
- **Evidence:** Software preview. `Evidence/Agent5/RootCause/Pair-RC02-RC03-texture-normal.png`, first tile against third. Measured: without the normal map 2.1% of station pixels change by 4 levels or more, none by 16, mean 0.53 levels; 70.4% of the image is flat.
- **What the player sees:** nothing; that is the finding.
- **Likely cause:** material/texture: relief exists only around decals, which cover a fifth of the surface.
- **Severity:** minor.
- **Exact proposed change:** asset: let it earn its 21 MiB through A5-02 (seam bevels across the plating tile); if A5-02 is not done, halve it to 1,024 and return 16 of 48 MiB.
- **Disciplines:** material artist.
- **Effort:** S.
- **Risks:** my test is the phone's start station under the star only; lamp light at a grazing angle and the arrival's close shots may show more relief than this. Check before halving.
- **Acceptance test:** after A5-02, the RC03 pair changes more than 10% of hull pixels by 4 levels or more.

## 5. The seat's required work

### 5.1 Root-cause comparisons

Ten phone frames, one variable each, all from the same draw list as `p-start` (RC10 from `p-full-shield`), so camera and assembly are identical to the pixel. Table, method and pair sheets: `Evidence/Agent5/RootCause/README.md`.

| Frame | The one variable | Station pixels changed | What it shows |
|---|---|---:|---|
| RC01 | 4 samples for 1 | 26.0% | The dashes are the renderer's, not the meshes' |
| RC02 | base-colour image off | 55.3% | Nearly all of it is the blank tile's 0.94 becoming 1.0: the image adds decals, not surface |
| RC03 | normal map off | 2.1% | The relief is not seen at this size |
| RC04, RC05 | lamp share 0, 0.25 | 2.5% each | States by light rest on the lamps' pools, which only a device can show |
| RC06 | star shadow off | 18.1% | The cast shadow is the picture's main source of depth: keep it, and extend it to the ship |
| RC07 | ice fill off | 43.3% | The fill is the whole shadow side |
| RC08 | a specular highlight added (not in the game) | 0.5% | Flat facets under one star either mirror it or do not: no gain |
| RC09 | two palette entries | 19.4% | Truss and trim separate from hull |
| RC10 | 4 samples, full station with Shield | not measured | Coils and Habitat bands become continuous |

Same angle, neutral light against the game's: `Evidence/Agent5/RootCause/Sheet-start-station-neutral-vs-game.png` (four **Blender** tiles, one **Software preview** tile). Clay shows the forms are sound at this angle; albedo shows how little the image adds; the game tile shows what Lambert, the shadow and the fill make of them. The **Blender** `star` tile shows dark grey steel where the game shows matte cream, because it uses a metal and roughness the game never reads.

### 5.2 Asset work against renderer work

| Recommendation | Side | Cost | Best alternative inside the pipeline |
|---|---|---|---|
| Plating in tile 0, re-unwrap (A5-02) | asset | none at run time | - |
| Two palette entries (A5-06) | asset | none | - |
| `lamp` faces onto a dark texel of the base image (A5-07) | asset | none | a separate unlit lens colour, one constant |
| Exit face as fuel-element ends, 64-segment rim (A5-01) | asset | about 500 vertices | - |
| Coils to `truss`, a third wider (A5-09) | asset | none | none inside D310 |
| Four samples (A5-04) | renderer | 4 samples of colour and depth, one resolve; unmeasured on ARM64 | thicken members to 1.5 px |
| Ambient 0.0027 to 0.012 (A5-05) | renderer | none | a lamp at each berth, one cube shadow map each |
| Star map fitted to the ship (A5-03) | renderer | none; the ship is already drawn into the map | none |
| Glass glow times the texel (A5-08) | renderer | one multiply a glass pixel | glazing as `panel` with emission |
| Hot face: radial temperature (A5-01) | renderer | one interpolated value | the asset's dark gaps |
| Hot face: throat light and glare quad (A5-01) | renderer, design | one light in the loop; one additive quad; a third glow branch | the two rows above |
| Strike shoulder and far-wall scale (A5-10) | renderer | one dot product | none |

### 5.3 The three largest losses from what the renderer cannot do

1. **No anti-aliasing.** Thin structure is most of this station's character, and it dashes and crawls (A5-04). Cheapest recovery: the four-sample path that is already built.
2. **No secondary light or occlusion.** With one star, one fill from below and 0.27% ambient, the shadow side is black and forms do not ground on each other except through the star's shadow (A5-05). Cheapest recovery: the ambient constant, then the lamps' pools, which already exist and which I could not see.
3. **No glare or exposure for things that emit.** The core's face, lamp faces, lit glass and a Shield strike all end as flat clipped patches (A5-01, A5-07, A5-08, A5-10). Cheapest recovery: per effect, in the asset or one line of shader; a full-screen bloom pass is not worth its cost on a tablet.

The absence of specular is not among the three. RC08 added a star-only highlight with the files' own roughness and changed 0.5% of pixels, and without an environment to reflect, metalness only darkens. That sketch is one angle, one light and no reflections; it is evidence against the cheap version, not against a full material model.

## 6. What I would put in a trailer today, what would hold back release, what I would fix first

**In a trailer today:** the week-one station against Hollin (`Evidence/Preview/Gameplay/t-week1.png`); the dark station lit from below in arrival shot 4 (`Evidence/Agent5/t-arrival-04-station-042-native.png`); Command, the labs and the Settler at Dock distance on the tablet (`Evidence/Agent5/t-dock-close-dock-native.png`). All Software preview; all stills, because of A5-04.

**Would hold back release:** arrival shots 5 and 8 (A5-01); the SeatShip in shot 2 (A5-02); the shimmer of the truss under a drag (A5-04) if the device shows what the preview shows.

**Fix first, in this order:** measure four samples on the device and decide (A5-04); paint tile 0 and re-unwrap SeatShip, Command and Keel (A5-02); the exit face (A5-01, parts 1 and 2); the two palette entries (A5-06); the ambient constant, judged on the device beside the lamps' pools (A5-05).

## 7. Unverified and open

**Needs a device:** the final look of everything here; the lamps' pools and their shadows (my radii of 1.2 to 7.0 m are arithmetic); whether those pools make lit, recovering and dark readable; the cost and look of four samples; GPU filtering of the 1.8 texel-a-metre surfaces and of any new plating; the Shield's pixel cost and its drift in motion; frame time, memory and battery for every change above.

**Not seen in this review:** the true recovering and lost frames, the full station dark, Shield level 1, the strike's decay, the engine's face cooling in shot 8. How much of arrival shots 5 to 8 a ship-fitted star shadow changes (A5-03).

**For the owner:**
1. Does "Nothing else is drawn" forbid the core's light on the bell's own inner wall, and a glare around the face?
2. Is a non-physical ambient of about 1% acceptable under D193, given that 0.27% already is not physical?
3. Which look is intended: the dark metal of the repository's Blender `star` pictures, from factors the game never reads, or the matte cream the game draws? The review pictures and the game disagree.
4. May the coils leave D310's thin `panel` metal so that a Shield's level can be counted?
5. Should recovering be told in space (some windows and lamps fully lit, the rest dark) instead of everything at a quarter strength?

**For other specialists:** the 32-sided bell lip and throat ring in shot 5 (geometry); whether plating seams should follow real panel breaks (construction); ships reach past the Shield's shell, 175 m against 140 m (assembly).
