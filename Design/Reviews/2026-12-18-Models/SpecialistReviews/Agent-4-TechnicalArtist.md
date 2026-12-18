# Agent 4: senior hard-surface and technical artist

Paths are relative to `Design/Reviews/2026-12-18-Models/`. Every picture is labelled **Blender** or **Software preview**. There is no Native GPU picture in this review. `TT` means `Evidence/Agent4/TechnicalTable.md`.

## 1. Reviewer and method

**Seat.** Technical review of all 27 `.glb` files in `GameData/Models/`: geometry, shading, edges, topology, UVs, attachment points, cost. I score C4 and C7 only.

**How I worked.** Numbers first, from the files (read-only), then pictures to see what a number means on screen. Every table below was written by a script kept in `Evidence/Agent4/`:

| Script | Writes | What it measures |
|---|---|---|
| `Glb.py`, `Shells.py` | (helpers) | a numpy reader of the `.glb` (positions, normals, UVs, tangents, empties, lights, images); welded shells; ring finder |
| `PixelsPerMeter.py` | `PixelsPerMeter.csv`, `ClosestViews.csv` | pixels per metre of every placed part in every rendered Software-preview draw list (94 frames at my last run) |
| `Shading.py`, `Smoothing.py` | `Shading.csv`, `Bevels.csv`, `CurvedForms.csv`, `Smoothing.csv` | hard and smooth edges, chamfer widths, ring segment counts and sagitta, normals leaning off flat faces |
| `RoundByHand.py`, `SpineJoints.py`, `Bell.py` | `RoundByHand.csv`, `SpineJoints.csv`, `BellProfile.csv`, `Bells.csv` | coil tubes, spheres, the tilted dish; the polygons that meet at stacking joints; the seat ship's bell ring by ring, the exhaust disc's fit, bell spacing |
| `Hidden.py`, `Overlays.py`, `BuriedByShell.py` | `Hidden.csv`, `HiddenFaces.csv`, `Overlays.csv`, `BuriedByShell-SeatShip.csv` | triangles buried inside closed shells (signed ray crossings, four samples a triangle), faces in one plane, faces 1 to 50 mm over another and which materials they are |
| `Uv.py`, `Textures.py` | `Uv.csv`, `UvTiles.csv`, `ReliefByMip.csv`, `Texture-*.png` | texels per metre, stretch (ratio of the UV map's two singular values), tile sizes in metres, tangent checks, how much tilt the normal map keeps at each mip |
| `Pivots.py` | `Origins.csv`, `Points.csv`, `Lights.csv`, `Joints.csv` | origins and extents, each empty against the nearest surface, each light's clearance, each joint with one part moved into the other's space by the game's placement rule |
| `TechnicalTable.py` | `TechnicalTable.csv`, `TechnicalTable.md` | the per-model table, joined from the above and the lead's `Metrics/*.csv` |

**Pictures I opened.**
- Blender, the lead's: `Evidence/Blender/Sheets/<Part>-Diagnostics.png` at full size for SeatShip, SurveyShip, GuardShip, Freighter, Settler, Trader, Raider, Keel, CommandCore, CommandDeck; at half scale, two to a montage, for the other station parts, ShieldField and ShieldCoil. Native crops of `Blender/Parts/Settler/Settler-threerear-backfaces.png` and `Blender/Parts/Freighter/Freighter-three-backfaces.png` (`Evidence/Agent4/Crop-Settler-threerear-backfaces-80-470-240-600.png`, `Crop-Freighter-three-backfaces-580-440-720-560.png`, and `Crop-backfaces-Settler-Freighter-x4.png`, enlarged four times, nearest pixel).
- Blender, mine: 14 frames in `Evidence/Agent4/Blender/`, with each `SHOT` line in `Blender/Shots.log`: the bell from 30 m, 12 degrees off axis, 20 degree lens, in clay, wire, star, materials; SeatShip top and side albedo; Keel foot; the seat ship at the lock (two); Settler's bells (two); up the docked ship's bell; the Collar's two joints.
- Software preview: `Preview/Arrival/t-arrival-05-bell-072.png` and `t-arrival-08-upbell-109.png` whole at half scale; a quarter-scale contact sheet of `t-arrival-04-station-042`, `-062`, `t-arrival-06-behind-078`, `d-start`, `d-dock-close`, `t-siege`, `d-full-shield`, `t-building`; then native crops, all saved as `Evidence/Agent4/Crop-<frame>-<what>-<left>-<top>-<right>-<bottom>.png` (the name carries the source frame and the crop box).
- The three images themselves, extracted (`Evidence/Agent4/Texture-Cladding.png`, `Texture-Relief.png`).

**Checks.** I did not run `Check.py` or `TestCheck.py`; I read the lead's `Evidence/Checks/Check.txt` (exit 0: 27 parts, 94,972 of 100,000 vertices, 120,568 triangles, 6,386,672 of 6,500,000 bytes, 85 lights) and `TestCheck.txt` (exit 0). I rendered no extra Software-preview frame.

**What I could not check.** Anything on a GPU: aliasing at one sample a pixel, depth-buffer ties, lamp lights and their shadows, frame time. I did not open the Exhaust sheet, the wreck frames at native size, or any frame of the Raider closer than 1.26 px/m (none exists). My joint tests are vertex-in-solid tests: two faces can cross without a vertex inside. Desktop figures for the bell shots are computed from the lens, not measured (no desktop arrival frame was drawn when I measured). Section 7 lists the rest.

## 2. Headline

1. **Approve today, from this seat:** `ArrayTip` and `ShieldField` clear both my categories. Fourteen more hold on geometry at the sizes the game shows them (C4 = 4: DepotTier, DepotTank, ShipyardBay, HabitatRing, DockHub, DockArm, CommandDeck, LabCore, LabBoom, ArrayMast, SurveyShip, GuardShip, Freighter, Trader; Raider too, but it is never seen above 1.3 px/m). What earns it is discipline, and it is real: no inside-out shell and no normal against its face in 120,568 triangles (the lead's `Metrics/Topology.csv`), tangents sane on every textured corner (0 faults), all 85 lights clear of surfaces, bevels smooth-shaded into their faces and about 1 to 3 px wide at play scale on most parts, wide flats shaded flat.
2. **What prevents the rest:** the set is built for 2 to 12 px/m and then filmed at 100 to 190 px/m. The seat ship's bell has 16 segments: 6.0 px out of round on the tablet (measured), with a flat plate for a throat and a one-colour disc on it, in two shots built around it. The lock tunnel behind it is a bare 20-gon, the tanks 12-gons. There is no rule that ties segments, texels or joint profiles to the camera: the r 7.0 m spine ends as a 24-gon, an 8-gon, a 12-gon, a 6-gon and a 16-gon in different files.
3. **Where the triangles went:** 41,931 of 120,568 triangles (34.8%) are buried inside other closed shells and can never be seen; on the full station that is 96,386 of 264,220 drawn each frame. The byte setting is 98.3% full (113,328 bytes free). SeatShip's rebuild alone fits in that; the whole list below (about +5,200 triangles by my estimate, roughly +275 KB) does not, until buried faces go, and then it fits several times over.
4. **Largest visible gain inside the envelope:** rebuild SeatShip's engine section (48-segment bell, a real throat with depth, 24-segment tanks: about +1,900 triangles, half of it paid for by the 978 SeatShip buries), give CommandCore's lock tunnel 48 segments, give every spine part one mating ring, and re-scale decals on the two hero parts. No new shader feature, no larger texture, and, with the buried faces gone, fewer vertices overall, not more.
5. **Unverified and possibly serious:** two hulls have faces in one plane (Settler 8.66 m², Freighter 4.91 m²); CommandCore has faces 15 to 45 mm apart that the station-ahead shot's depth buffer cannot separate beyond 2.2 to 3.9 km by my arithmetic. Both need a device.

## 3. Scores

C1, C2, C3, C5, C6 are not this seat's.

| Asset | C1 | C2 | C3 | C4 | C5 | C6 | C7 | Confidence | Verdict you would give |
|---|---|---|---|---|---|---|---|---|---|
| Keel | - | - | - | 3 | - | - | 3 | medium | polish |
| DepotTier | - | - | - | 4 | - | - | 3 | medium | polish |
| DepotTank | - | - | - | 4 | - | - | 3 | medium | polish |
| ShipyardEnd | - | - | - | 3 | - | - | 3 | medium | polish |
| ShipyardBay | - | - | - | 4 | - | - | 3 | medium | polish |
| HabitatRing | - | - | - | 4 | - | - | 3 | medium | polish |
| DockHub | - | - | - | 4 | - | - | 3 | medium | polish |
| DockArm | - | - | - | 4 | - | - | 3 | medium | polish |
| CommandCore | - | - | - | 3 | - | - | 3 | medium | polish |
| CommandDeck | - | - | - | 4 | - | - | 3 | medium | polish |
| CommandCap | - | - | - | 3 | - | - | 3 | medium | polish |
| LabCore | - | - | - | 4 | - | - | 3 | medium | polish |
| LabBoom | - | - | - | 4 | - | - | 3 | medium | polish |
| ArrayMast | - | - | - | 4 | - | - | 3 | medium | polish |
| ArrayTip | - | - | - | 4 | - | - | 4 | medium | AAA pass on C4 and C7 |
| Collar | - | - | - | 3 | - | - | 4 | high | polish |
| BuildFrame | - | - | - | 3 | - | - | 3 | medium | polish |
| ShieldField | - | - | - | 4 (form only) | - | - | 4 | low | pass on what applies; unverified on a device |
| ShieldCoil | - | - | - | 3 | - | - | 3 | medium | polish |
| SeatShip | - | - | - | 2 | - | - | 3 | high | substantial rework (engine section); polish elsewhere |
| SurveyShip | - | - | - | 4 | - | - | 3 | medium | polish |
| GuardShip | - | - | - | 4 | - | - | 3 | medium | polish |
| Freighter | - | - | - | 4 | - | - | 3 | medium | polish |
| Settler | - | - | - | 3 | - | - | 3 | medium | polish |
| Trader | - | - | - | 4 | - | - | 3 | medium | polish |
| Raider | - | - | - | 4 | - | - | 3 | low | polish; unverified above 1.3 px/m |
| Exhaust | - | - | - | 2 (form only) | - | - | 4 | high | rebuild, with the bell's throat |

Evidence, one line a score. "px" figures are length in metres times the measured pixels per metre of the named frame (`TT`).

- **Keel C4 3.** Its smooth 12-sided `accent` ring (r 7.39 m, sagitta 0.252 m) is 2.6 px out of round on the first screen and the cone under it shows its flats: Software preview `Evidence/Agent4/Crop-d-start-keel-1400-1150-2000-1500.png`, lower centre; `CurvedForms.csv`. **C7 3.** 38.8% of 4,836 triangles buried, 84 open edges in three open shells, radiator tile laid 19.5 m across (26 texels/m): `Hidden.csv`, `Metrics/Topology.csv`, `UvTiles.csv`.
- **DepotTier C4 4.** Nothing exceeds a pixel at its closest view, 4.09 px/m (12-gon drum 0.98 px, bevel median 0.31 m = 1.3 px): `TT`; Blender `Evidence/Blender/Sheets/DepotTier-Diagnostics.png`. **C7 3.** 28.5% buried; access-panel tile stretched 7.4 times; `Tank1`/`Tank2` sit at the origin inside the solid: `Hidden.csv`, `UvTiles.csv`, `Points.csv`.
- **DepotTank C4 4.** 24 segments on r 7.78 m is 0.27 px at 4.1 px/m; its 0.17 m bevels are 0.7 px there (below a pixel: spent vertices): `TT`. **C7 3.** 43.8% buried, 96 open and 2 non-manifold edges, `truss` binds both images on 536 triangles whose UVs are one point, 107 vertices up to 0.875 m inside the tier: `Hidden.csv`, `Topology.csv`, `Uv.csv`, `Joints.csv`.
- **ShipyardEnd C4 3.** Smooth 12-sided end drum (r 7.25 m, sagitta 0.247 m): 1.5 px at `d-dock-close`, 1.9 px at `t-building` (7.79 px/m); more bare 90 degree edge (1,413 m) than bevelled (1,165 m): `CurvedForms.csv`, `Shading.csv`. **C7 3.** 8 non-manifold edges; `hull` ribbed tile stretched 6.3 times over 379 m²: `Topology.csv`, `UvTiles.csv`.
- **ShipyardBay C4 4.** No round form above 0.43 px, bevel median 0.33 m = 2.0 px; reads cleanly inside the frame: Software preview `Evidence/Agent4/Crop-t-building-frame-1000-340-2060-1000.png`. **C7 3.** 16 non-manifold edges, geometry 0.276 m below the origin and above `Top` (so its frame pokes into both end caps), an unread `Frame` empty, 29.4% buried: `Origins.csv`, `Joints.csv`, `Hidden.csv`.
- **HabitatRing C4 4.** 40 segments on r 26.2 m is 0.35 px, the spine 1.0 px, at 4.35 px/m: `TT`; Blender `Evidence/Blender/Sheets/HabitatRing-Diagnostics.png`. **C7 3.** 144 open edges in five open shells, 176.7 m² of `hull` lying 30 mm over `hull`, 32.5% buried: `Topology.csv`, `Overlays.csv`, `Hidden.csv`.
- **DockHub C4 4.** The 12-sided drum (r 10 m, sagitta 0.34 m = 2.0 px) is shaded hard and reads as a prism by intent: Blender `Evidence/Blender/Sheets/DockHub-Diagnostics.png`; `CurvedForms.csv` (smooth share 0). **C7 3.** 1,188 of 2,300 triangles (51.7%) are buried: `Hidden.csv`.
- **DockArm C4 4.** Rings of 20 and 24 segments are under 0.2 px, bevels 1.1 px at 6.1 px/m: `TT`; Blender `Evidence/Blender/Sheets/DockArm-Diagnostics.png`. **C7 3.** 52.6% buried, including 302 `lamp` triangles; `Berth` lies on the arm's end plane (x = 55.0), so hulls touch it with their bells: `Hidden.csv`, `Points.csv`, `Joints.csv`.
- **CommandCore C4 3.** It holds at 11.6 and 25 px/m (Software preview `Crop-d-start-command-1300-150-2100-750.png`, `Crop-t-arrival-06-behind-090-command-300-850-1500-1706.png`), but its lock tunnel is a bare 20-gon in the last shot (Software preview `Crop-t-arrival-08-upbell-109-lock-880-1150-1680-1690.png`: the ring edges are straight runs) and its foot is a hexagon on an octagon (`SpineJoints.csv`). **C7 3.** 47.4% buried, 844 slivers with a 5 mm shortest edge, 2,499 m² of faces 15 to 45 mm over others, hull decals stretched 4.5 times at the median over 3,622 m²: `Hidden.csv`, `Topology.csv`, `Overlays.csv`, `Uv.csv`.
- **CommandDeck C4 4.** Nothing above 0.6 px at 6.28 px/m, bevel median 1.4 px: `TT`; Blender `Evidence/Blender/Sheets/CommandDeck-Diagnostics.png`. **C7 3.** 58.7% of its triangles are buried, the highest in the set; 1,234 m² of near overlays; 512 slivers: `Hidden.csv`.
- **CommandCap C4 3.** The 16-sided disc (r 7.44 m, sagitta 0.143 m) is 1.6 px on the first screen and up to 3.6 px in the behind shot (25.4 px/m at `t-arrival-06-behind-078`), where it is centre frame: Software preview `Crop-t-arrival-06-behind-090-command-300-850-1500-1706.png`, the raised disc. **C7 3.** 41.3% buried: `Hidden.csv`. (Its whips rise 7.2 m above `Top`; I checked them against LabCore: they stand at r 14.4 m or more and the drum's foot reaches r 14.15 m, so they clear it.)
- **LabCore C4 4.** A hard 12-sided drum (r 13 m) that reads as a prism: Software preview `Evidence/Agent4/Crop-d-dock-close-stack-1350-350-1900-850.png`, the drum above Command. **C7 3.** 48.4% buried: `Hidden.csv`.
- **LabBoom C4 4.** 12 segments on r 4.62 m is 0.98 px at 6.22 px/m: same crop, the booms. **C7 3.** 31.9% buried; `hull` has no image here though it has on most parts (finding A4-11): `Hidden.csv`, `Uv.csv`.
- **ArrayMast C4 4.** Dish of 20 segments, r 8.0 m: 0.6 px; the lattice reads: same crop, top (`RoundByHand.csv`). **C7 3.** 24 open and 14 non-manifold edges; `truss` binds images over degenerate UVs (844 triangles); `Top` is 5.3 m above the last surface on the axis; stacked masts interleave (15 vertices inside): `Topology.csv`, `Uv.csv`, `Origins.csv`, `Joints.csv`.
- **ArrayTip C4 4.** Largest round error 0.58 px: `TT`. **C7 4.** No open or non-manifold edge, 16.8% buried, lowest point 0.087 m below the origin its only blemish: `Topology.csv`, `Hidden.csv`, `Origins.csv`.
- **Collar C4 3.** Its end flanges are smooth-shaded octagons of r 7.0 m (sagitta 0.533 m): 5.6 px on the first screen, three times over, against a 24-gon below and a hexagon above: Blender `Evidence/Agent4/Blender/Joint-Collar-CommandCore-clay.png`, `Joint-Keel-Collar-clay.png`; `SpineJoints.csv`. **C7 4.** No open edge, 18.2% buried, no overlays: `Hidden.csv`.
- **BuildFrame C4 3.** Drawn stretched 2.4 times up its height at Shipyard 1, so its clamps become tall slabs: Software preview `Crop-t-building-frame-1000-340-2060-1000.png`, the node blocks on the uprights. **C7 3.** 8 non-manifold edges; 0.4 m below the origin and above `Top`: `Topology.csv`, `Origins.csv`. (Normals survive the stretch: `NeuronClient/Shader/MeshVS.hlsl:54-60` carries them by the inverse transpose.)
- **ShieldField C4 4, form only.** 112 segments on r 140 m is 0.15 px at 2.78 px/m; shading and edge finish are n/a (glow pass, unlit): `CurvedForms.csv`. **C7 4.** One closed shell, 4,034 vertices, nothing buried, no UVs: `Hidden.csv`. Low confidence: the glow pass was never seen on a GPU.
- **ShieldCoil C4 3.** Its tubes are 0.54 to 0.62 m thick: 1.4 to 1.6 px at the full station, where they break into dashes: Software preview `Evidence/Agent4/Crop-d-full-shield-coil-1250-700-1850-1100.png`; they hold at 8.9 px/m (`Crop-t-siege-coil-560-440-1160-840.png`). **C7 3.** 5,184 triangles a coil, 25,920 for five (9.8% of the full station's frame), for lines a pixel and a half thick: `RoundByHand.csv`, `Metrics/FrameCost.csv`.
- **SeatShip C4 2.** Finding A4-01 to A4-03: a 16-segment bell 6.0 px out of round with 122 px straight rim edges, a plate for a throat, 12-sided tanks: Software preview `Evidence/Agent4/Crop-t-arrival-05-bell-072-940-600-1620-1280.png`. **C7 3.** No open edge, no face in another's plane, lights 0.55 m clear, but 37.2% buried, no engine empties (the numbers live in `GameApp/Arrival.h`), 0.64 texels a pixel in the bell shots: `TT`.
- **SurveyShip C4 4.** Dish of 32 segments 0.28 px, bell 0.29 px at 5.76 px/m: `CurvedForms.csv`; Blender `Evidence/Blender/Sheets/SurveyShip-Diagnostics.png`. **C7 3.** 31% buried, 942 more partly: `Hidden.csv`.
- **GuardShip C4 4.** Turret rings 0.44 px, bevel median 1.6 px: Software preview `Evidence/Agent4/Crop-d-dock-close-guard-1000-1050-1500-1300.png`. **C7 3.** 41.1% buried; `truss` binds images over degenerate UVs on 2,584 triangles; the VZ sign is stretched 4.1 times over 53 m²: `Hidden.csv`, `Uv.csv`, `UvTiles.csv`.
- **Freighter C4 4.** Nothing above a pixel at 4.78 px/m: `TT`; Blender `Evidence/Blender/Sheets/Freighter-Diagnostics.png`. **C7 3.** Two `glass` triangles (4.91 m²) lie in the plane of `hull` on the nose face, z = -55.0 (Blender `Evidence/Agent4/Crop-Freighter-three-backfaces-580-440-720-560.png` shows a speckled strip on the front of the hull); 924 slivers; the heaviest file (9,496 vertices) with 26% of its triangles under a pixel at its closest view: `Hidden.csv`, `TT`.
- **Settler C4 3.** Four bells 8.33 m across on 8.03 m centres cut 0.30 m into each other: Blender `Evidence/Agent4/Blender/Settler-bells-backfaces.png` and `Settler-bells-clay.png`, the four lens shapes; `Bells.csv`. **C7 3.** 18 exposed triangles in another face's plane (8.66 m², in the bells' exit plane), a tile stretched 44.7 times over 270 m², `truss` textured over degenerate UVs on 4,620 triangles: `Hidden.csv`, `UvTiles.csv`, `Uv.csv`.
- **Trader C4 4.** Spheres of 24 segments, r 10.4 m: 0.6 px at 6.7 px/m: `RoundByHand.csv`; Blender `Evidence/Blender/Sheets/Trader-Diagnostics.png`. **C7 3.** 43.9% buried; ribbed tile stretched 21.4 times over 200 m²; box centre 1.11 m above the origin: `Hidden.csv`, `UvTiles.csv`, `Origins.csv`.
- **Raider C4 4, low confidence.** Its only rendered view is 1.26 px/m (`t-siege`), about 63 px long, where no geometric fault can show: `ClosestViews.csv`. **C7 3.** A light 0.253 m from `truss` against a 0.25 m rule nothing enforces; 8 lights and 3,460 triangles of which 74% are under a pixel there: `Lights.csv`, `TT`.
- **Exhaust C4 2, form only.** A flat disc on a flat plate; inside it the Software preview draws exactly one colour over 218 by 215 px in both bell shots (`t-arrival-05-bell-072`: 255,255,182; `t-arrival-08-upbell-109`: 255,255,255). Shading and edges n/a. **C7 4.** 33 vertices; r 0.7415 m inside the plate's r 0.758 m; pinned by `Check.py`: `Bell.py`.

## 4. Findings

### A4-01 The seat ship's bell has 16 segments
- **Asset:** SeatShip (shell 35 of `Shells.py`, 316 triangles; stiffener ring shell 38).
- **Scene:** arrival shot 5 (64 s, from 30 m, 20 degree lens) and shot 8 (108 s, up the docked ship's bell).
- **Evidence:** Software preview `Evidence/Agent4/Crop-t-arrival-05-bell-072-940-600-1620-1280.png` (native crop): count the straight runs round the rim. Blender `Evidence/Agent4/Blender/SeatShip-bell-30m-12deg-wire.png` and `-clay.png`. `Bell.py`: rim r 1.9435 m, sagitta 0.0373 m, corners of 22.5 degrees; `PixelsPerMeter.csv`: 161.3 px/m at the exit on the tablet, 73.8 on the phone.
- **What the player sees:** a sixteen-sided nut, not a nozzle: rim edges 122 px long, 6.0 px out of round (tablet, measured), 7.1 px on the desktop (computed), 2.8 px on the phone. The inner lip and the stiffener ring repeat it.
- **Likely cause:** mesh (high confidence). The same 316-triangle shell is reused, scaled, on SurveyShip, Freighter, Settler, Raider and Trader, where it is seen at under 7 px/m and is fine.
- **Severity:** major.
- **Exact proposed change:** on SeatShip only, rebuild shells 35 and 38 with **48 segments** (rim error 0.67 px tablet, 0.79 px desktop; `Bell.py` prints the ladder: 24 gives 2.7 px, 32 gives 1.5 px). Cost: 316 to 948 and 128 to 384 triangles, +888. Leave the other hulls' bells at 16.
- **Disciplines:** Blender artist.
- **Effort:** S.
- **Risks:** the byte setting has 113,328 bytes free: this fits, but do A4-06 on this file first (SeatShip buries 978 triangles) so the rest of the list fits too. `Check.py` pins `Exhaust.glb` to the exit plane: keep z = 15.0.
- **Acceptance test:** `Bell.py` reports sagitta x 189 px/m at most 1.0 px for every ring of the bell; re-draw `t-arrival-05-bell-072` and no straight run longer than 50 px shows on the rim (today: 122 px).

### A4-02 The throat is a flat plate and the hot face a one-colour disc
- **Asset:** SeatShip, Exhaust.
- **Scene:** arrival shots 5 and 8; the disc is the brightest thing in both frames.
- **Evidence:** `BellProfile.csv`: the inside is a straight cone of two spans (r 0.758 m at z 12.095, r 1.545 m at z 14.495, r 1.681 m at z 15.0) ending in a **flat disc of r 0.758 m facing aft**; no hole, no converging section, no chamber. Material `truss`, untextured, with one `panel` band at the lip (Blender `Evidence/Agent4/Blender/SeatShip-bell-30m-12deg-materials.png`). Exhaust: 32-sided disc, r 0.7415 m, 4 cm aft of the plate. Software preview `Crop-t-arrival-05-bell-072-940-600-1620-1280.png`: disc 218 px across, one colour inside it (measured).
- **What the player sees:** a pale circle stuck on the back wall of a cone. No depth, no parallax at 12 degrees off axis, no hot-to-cool falloff, no structure on 2.9 m of interior wall, in a bell that spans a third of the frame's height.
- **Likely cause:** mesh (high); shader for the flat colour (medium: the glow pass writes one colour a part and the result saturates; GPU unverified).
- **Severity:** blocker for shots 5 and 8 as framed; nothing in play.
- **Exact proposed change:** (1) replace the plate with a converging throat of about r 0.45 m and a chamber at least 0.6 m deep behind it, so the wall hides part of the hot face off axis (0.6 m x tan 12 degrees = 0.13 m of lip parallax, 19 px); (2) give the inner wall a curved contour over at least six rings instead of one straight span; (3) map the inner wall to the existing ribbed tile at 190 texels/m or more, so the channel wall reads; (4) rebuild `Exhaust.glb` as two or three concentric discs at increasing depth, which the additive pass sums into a hot core and a dimmer annulus with no shader change. About +400 triangles.
- **Disciplines:** Blender artist; engine developer (`MakeExhaust.py`, the disc radius and depth `Check.py` pins, `THROAT_IN_BELL_METERS` at `GameApp/Arrival.cpp:71`, the glow share so the sum does not clip).
- **Effort:** M.
- **Risks:** D193/D302 say only the core's face through the throat glows: keep the discs inside the chamber. A stepped falloff may band; a radial falloff in `MeshGlowPS.hlsl` is the shader alternative and costs a pipeline change and its tests.
- **Acceptance test:** re-draw `t-arrival-05-bell-072` and `t-arrival-08-upbell-109`: the glow holds at least three distinct levels, the throat lip covers part of the hot face, and `Bell.py` finds no ring whose surface faces straight aft inside the bell.

### A4-03 Round forms in the hero shots, and on the first screen, are under-segmented
- **Asset:** SeatShip (tanks, shells 2 and 50), CommandCore (lock tunnel, shells 98 to 102), CommandCap, Keel, ShipyardEnd.
- **Scene:** shots 5 and 8; shot 6 (behind Command); the start screen.
- **Evidence:** Software preview `Evidence/Agent4/Crop-t-arrival-05-bell-072-tanks-660-380-1900-900.png` (the pods either side of the bell show twelve flats); `Crop-t-arrival-08-upbell-109-lock-880-1150-1680-1690.png` (ring edges of the tunnel run straight); `Crop-d-start-keel-1400-1150-2000-1500.png`. `CurvedForms.csv`.
- **What the player sees:** tanks N 12, r 1.336 m: about 5 to 5.6 px out of round in shot 5 (computed at the tanks' distance). Lock tunnel N 20, r 3.5 to 3.7 m, bare: about 4.4 px, chords of about 117 px, at roughly 100 px/m in shot 8. CommandCap disc N 16: 3.6 px in shot 6. Keel ring N 12: 2.6 px on the start screen.
- **Likely cause:** mesh (high). Segment counts were chosen per shape, not per view.
- **Severity:** major for the tanks and the tunnel; minor for the rest.
- **Exact proposed change:** one rule: sagitta times the closest pixels per metre is at most 1 px. That gives tanks 24 (1.3 px) or 32 (0.75 px), lock tunnel and its rings 48, CommandCap disc 32, Keel `accent` ring 24 to 32, ShipyardEnd drum 24. About +1,900 triangles in all (tanks 600, tunnel 800, the rest 500). Nothing else in the set needs more: every other round form is already under a pixel (`TT`), and ShieldCoil's 128 segments are four times what its view needs.
- **Disciplines:** Blender artist.
- **Effort:** M.
- **Risks:** bytes (see A4-06).
- **Acceptance test:** `TechnicalTable.py` extended with the px/m at each form: no smooth-shaded ring above 1.0 px at its closest shot.

### A4-04 The kit has no single mating profile
- **Asset:** Keel, Collar, DepotTier, ShipyardEnd, HabitatRing, DockHub, CommandCore, CommandCap, LabCore.
- **Scene:** every joint of the spine; closest on the start screen (10.5 px/m) and in shot 6 (19 to 25 px/m).
- **Evidence:** `SpineJoints.csv`: every joint ring has r 7.0 m, but Keel's top is a 24-gon, Collar's ends 8-gons, the five module families 12-gons, CommandCore's foot a **6-gon**, CommandCap's top a 16-gon. Blender `Evidence/Agent4/Blender/Joint-Collar-CommandCore-clay.png` (a hexagonal plate on an octagonal column) and `Joint-Keel-Collar-clay.png`.
- **What the player sees:** steps of 0.24 to 0.94 m where parts meet (octagon corner past hexagon flat: 0.94 m, 9.9 px on the start screen), which move as the station turns. The Collar's octagon is also smooth-shaded across 45 degree corners, so it looks like a badly lit cylinder.
- **Likely cause:** mesh and assembly (high).
- **Severity:** minor each; it is on the first screen three times.
- **Exact proposed change:** end every stacking part, foot and `Top`, in the same closed ring: a 24-gon of r 7.0 m, 0.3 m tall (24 divides by 6, 8 and 12, so each part can step to its own section behind it). Shade the Collar's octagon hard or make it 24.
- **Disciplines:** Blender artist.
- **Effort:** M (8 files, small each: every spine part but the Keel, whose top is already a 24-gon).
- **Risks:** `Check.py` holds `Top` on the axis to 1 mm: unchanged.
- **Acceptance test:** `SpineJoints.py`: the largest ring at every foot and `Top` has 24 points and r 7.000 m.

### A4-05 Texel density is inverted, and one tile means many sizes
- **Asset:** all 25 textured parts; SeatShip and CommandCore matter.
- **Scene:** shots 5 and 8 against ordinary play.
- **Evidence:** `Uv.csv`, `UvTiles.csv`, `ReliefByMip.csv`, `TT`. Blender `Evidence/Agent4/Blender/SeatShip-top-albedo.png`, `SeatShip-side-albedo.png`.
- **What the player sees:** in play, decals carry 3 to 85 texels a pixel (the 2,048 px image's top mips are never sampled; the normal map's 99th-percentile tilt falls from 36 degrees at mip 0 to 11 at mip 4 and 3 at mip 6, so the relief does little there). In the bell shots it is the other way: SeatShip 108 texels/m against 161 to 189 px/m (0.64 texels a pixel: magnified), CommandCore 47 texels/m against about 100 px/m. And 92.9% of SeatShip's `hull` and 87.1% of CommandCore's `panel` map to the blank tile: flat Lambert planes at 100 px/m. Across the set 18.3% of the surface carries any decal. The same tile is laid at very different sizes: the access panel from 1.27 m (DepotTank) to 5.79 m (Trader), the caution hatch with its lettering from 2.2 m to 7.7 m; and stretched: 8 times on SeatShip (`dark machine`), 11.5 times over 515 m² on CommandCore, 44.7 times over 270 m² on Settler, 4.1 times on GuardShip's VZ sign.
- **Likely cause:** material/texture, UV layout (high).
- **Severity:** major on SeatShip and the lock side of CommandCore; minor elsewhere.
- **Exact proposed change:** no new image. (1) Fix each tile's real size (say access panel 2.0 m, hatch 2.5 m, sign 3.0 m, plus or minus 15%) and hold decal stretch under 1.25. (2) On SeatShip's aft half and CommandCore's lock face, lay tiles no wider than 2.7 m (190 texels/m) and cover at least a third of the area seen in shots 5 and 8. (3) Elsewhere let density fall: nothing in play needs more than about 25 texels/m.
- **Disciplines:** material artist, Blender artist.
- **Effort:** M.
- **Risks:** smaller tiles repeat more visibly: vary which tile, not its scale. One atlas for every material means the palette still carries all material separation (another seat's subject).
- **Acceptance test:** `Uv.py`: decal stretch at most 1.25 on every part; tile spans within 15% of the standard; SeatShip and CommandCore at least 1.0 texel a pixel in `t-arrival-05-bell-072` and `t-arrival-08-upbell-109`.

### A4-06 A third of all triangles are buried, and the byte setting is full
- **Asset:** every part except ShieldField and Exhaust; worst CommandDeck 58.7%, DockArm 52.6%, DockHub 51.7%, LabCore 48.4%, CommandCore 47.4%.
- **Scene:** none: these faces are never on screen. They are drawn every frame.
- **Evidence:** `Hidden.csv`: 41,931 of 120,568 triangles lie inside another closed shell (a further 17,054 partly). On `d-full-shield`: 96,386 of 264,220 drawn. `TT`: 16.8% of that frame's triangles (some of them the same ones) are smaller than a pixel at their closest view. DockArm buries 302 `lamp` triangles; SeatShip's stiffener ring (shell 38) has 82 of 128 triangles inside the bell wall (`BuriedByShell-SeatShip.csv`).
- **What the player sees:** nothing, which is the point: the budget is spent where no camera goes, and the setting is 98.3% full (6,386,672 of 6,500,000 bytes), so the whole list above does not fit as the files stand (SeatShip's part of it does).
- **Likely cause:** mesh: parts are assembled from whole closed shells pushed into each other (53 shells on SeatShip, 328 on Freighter) (high).
- **Severity:** minor in itself; it gates doing A4-01 to A4-04 together.
- **Exact proposed change:** in each file, union the shells that intersect or delete faces wholly inside another shell, keeping the result closed. Expected: about 35% fewer triangles and a like share of vertices; the hero work then needs **no** change to the 100,000 vertex or 6,500,000 byte settings. If the owner prefers to leave the files as they are, the whole list needs about +5,200 triangles and, at the set's ratio, +4,100 vertices: 99,072 vertices, and the byte setting raised by about 165 KB (`NeuronClient/GltfModel.h:55-56`, its mirror in `Tools/StationModels/GltfModel.py`, a test, ADR-079's text).
- **Disciplines:** Blender artist (or whoever owns the seed scripts).
- **Effort:** M to L across 25 files; S for SeatShip alone.
- **Risks:** a careless delete opens a shell: the star's shadow can then leak, and back-face culling shows the hole. Unions change UV islands at the cut.
- **Acceptance test:** `Hidden.py`: buried share under 10% on every part, open edges unchanged or fewer.

### A4-07 Faces lying in one plane on two hulls
- **Asset:** Settler (18 triangles, 8.66 m²: `truss` on `panel` 6.69 m², `panel` on `truss` 1.97 m², all at z = 60.0, where the four bells' lips cross the aft face of the body between them); Freighter (2 `glass` triangles on `hull`, 4.91 m², on the nose face at z = -55.0).
- **Scene:** at the Dock, 4.8 to 6.3 px/m. Settler's are against the arm while it is berthed and show when it comes and goes; Freighter's face outward.
- **Evidence:** `Hidden.csv`, `HiddenFaces.csv` (kind `coincident`: same plane within 1 mm, same facing, not buried). Blender `Evidence/Agent4/Crop-Freighter-three-backfaces-580-440-720-560.png`: a speckled strip on the hull's front; `Evidence/Agent4/Blender/Settler-bells-backfaces.png`: the diamond between the bells.
- **What the player sees:** unverified on a GPU. Two faces at one depth cannot be ordered; expect a patch of about 110 px² (Freighter) or 340 px² (Settler) that flickers between two colours as the station turns.
- **Likely cause:** mesh (high that the faces coincide; medium that it shows).
- **Severity:** minor.
- **Exact proposed change:** delete the under face in each pair, or move the upper one out by 0.10 m.
- **Disciplines:** Blender artist.
- **Effort:** S.
- **Risks:** none.
- **Acceptance test:** `Hidden.py`: `coincidentNotBuriedSquareMeters` is 0 for all 27.

### A4-08 Thin overlays against the station-ahead shot's depth buffer
- **Asset:** CommandCore (2,499 m², of which 2,436 m² is `panel` 45 mm over `panel`, and about 63 m² is `panel` or `truss` 15 to 42 mm over `hull` or `accent`); CommandDeck (1,234 m²) and HabitatRing (176.7 m², 30 mm) carry the same construction.
- **Scene:** arrival shot 4, station ahead, 40 to 64 s: the station is 5,200 to 3,100 m away, CommandCore 268 to 442 px wide (`Metrics/ApparentSizes.csv`).
- **Evidence:** `Overlays.csv`. The shot's near plane is 20 m and its far plane 20,000 m (`GameApp/Arrival.cpp:73,736`); depth is 32-bit float, 0 near, 1 far (`NeuronClient/MeshView.cpp:101-133`). The smallest depth step at distance z is about 2^-24 x z² / near: **81 mm at 5,200 m, 29 mm at 3,100 m**. A 45 mm gap cannot be told apart beyond 3,886 m, a 15 mm gap beyond 2,243 m.
- **What the player sees:** **unverified**; the Software preview does not model depth precision. Predicted: for the whole approach, small plates on CommandCore flicker between `panel` and `hull` colour. The large pairs are the same material and should not show unless one carries a decal.
- **Likely cause:** mesh against camera (medium).
- **Severity:** minor until a device shows it; major if it does.
- **Exact proposed change:** inside the pipeline: delete the under faces (they are redundant) or lift every overlay to at least 0.10 m. The near plane cannot simply be raised: the ship's own hull is in this frame. The engine alternative is reversed depth (clear 0, test greater), which removes the problem at every distance; it costs a change to `MeshLookAt`, the depth state of the lit and glow passes, and their tests.
- **Disciplines:** Blender artist, or engine developer.
- **Effort:** S (model), M (reversed depth).
- **Risks:** none for the model fix.
- **Acceptance test:** `Overlays.py` lists no pair under 100 mm; on a device, record shot 4 at 60 Hz and step through it.

### A4-09 The Settler's four bells cut into each other
- **Asset:** Settler (bell shells 52, 61, 124, 133).
- **Scene:** docked, 6.3 px/m; from behind when a ship leaves.
- **Evidence:** `Bells.csv`: centres 8.034 m apart, outer diameter 8.332 m, overlap 0.298 m on each of four pairs. Blender `Evidence/Agent4/Blender/Settler-bells-backfaces.png` (magenta lenses and the dark diamond between the bells), `Settler-bells-clay.png`. Software preview `Evidence/Agent4/Crop-d-dock-close-arm-1700-650-2400-1100.png`: the bells read as one merged cluster.
- **What the player sees:** bells fused at four points; with back faces culled, a lens at each joint shows the inside of the neighbouring bell. About 2 px at the dock.
- **Likely cause:** mesh (high).
- **Severity:** minor.
- **Exact proposed change:** move each bell's centre from 4.017 m to at least 4.35 m off the axis on both X and Y (8.7 m centres), or scale the four bells to r 3.9 m.
- **Disciplines:** Blender artist.
- **Effort:** S.
- **Risks:** the thrust structure under the bells must follow.
- **Acceptance test:** `Bell.py`: `overlapMeters` negative for every ship.

### A4-10 The Shield's coils are thinner than the camera can hold
- **Asset:** ShieldCoil.
- **Scene:** the full station with the Shield (2.56 px/m on the desktop); the siege (8.9 px/m on the tablet).
- **Evidence:** `RoundByHand.csv`: two tubes of 1,536 triangles, 128 segments round r 125.3 m, 0.54 to 0.62 m thick; 48 clamps of 44 triangles. Software preview `Evidence/Agent4/Crop-d-full-shield-coil-1250-700-1850-1100.png` (dashed ellipses) against `Crop-t-siege-coil-560-440-1160-840.png` (clean double line).
- **What the player sees:** at the full station each coil is a line 1.4 to 1.6 px thick that breaks into dashes; with MSAA off it will crawl as the station turns (unverified on a GPU). Five coils cost 25,920 triangles a frame.
- **Likely cause:** mesh against camera (high).
- **Severity:** minor.
- **Exact proposed change:** make each tube at least 1.2 m thick (3 px at 2.56 px/m), keep 128 segments only if the siege view needs them (96 gives 0.6 px there), drop the tube's section to four sides, and drop its decal (85 texels a pixel).
- **Disciplines:** Blender artist.
- **Effort:** S.
- **Risks:** a thicker coil changes the Shield's delicacy: the art director's call. The alternative, a camera-facing band in the glow pass, is a new shader feature.
- **Acceptance test:** re-draw `d-full-shield`: no gap along either line of any coil.

### A4-11 One material, textured here and not there
- **Asset:** all; worst DepotTank, ArrayMast, GuardShip, Settler.
- **Scene:** everywhere, faintly.
- **Evidence:** `Uv.csv`, `TT` (columns `texturedMaterials`, `texturedButUvDegenerate`). `truss` binds the base colour and normal images on four parts while every UV of it is one point (536, 844, 2,584 and 4,620 triangles). `accent` has images on five parts (DockArm, CommandCore, SeatShip, SurveyShip, Freighter) and none on the others that use it; `hull` has none on LabBoom; `panel` has none on ArrayMast. The blank tile's texel is (249, 248, 247), a linear factor of about 0.947, 0.939, 0.930.
- **What the player sees:** the same named material about 6% darker on one part than on its neighbour. Probably below notice; it is exactly what the one-palette rule exists to prevent, and `Check.py` cannot see it.
- **Likely cause:** material/texture (high).
- **Severity:** minor.
- **Exact proposed change:** give a material images on every part or on none; remove images from any material whose UVs are degenerate; or make the blank texel white.
- **Disciplines:** material artist.
- **Effort:** S.
- **Risks:** none.
- **Acceptance test:** `Uv.py`: for each material name, `baseImage` is the same on every part, and `texturedButUvDegenerate` is empty.

### A4-12 Open, non-manifold and sliver geometry
- **Asset:** Keel (84 open edges), DepotTank (96 open, 2 non-manifold), HabitatRing (144 open), ArrayMast (24, 14), ShipyardEnd (8 non-manifold), ShipyardBay (16), BuildFrame (8); slivers: Freighter 924, CommandCore 844 (shortest edge 5 mm), CommandDeck 512.
- **Scene:** none found: the lead's `Metrics/BackFaces.csv` has at most 2 magenta pixels on these parts, and my crops found back faces only on Settler and Freighter.
- **Evidence:** `Metrics/Topology.csv`, `Shading.csv`.
- **What the player sees:** nothing in the frames I opened. Open shells are where a star shadow leaks and a culled back face becomes a hole from an angle the standard frames did not take; three HabitatRing lights and one Keel light sit in the region of an open shell (`Lights.csv`, `insideSolids` -1).
- **Likely cause:** mesh (high).
- **Severity:** minor.
- **Exact proposed change:** cap the open shells or declare them (Exhaust's disc and the dishes are open by design); split the non-manifold edges; merge points closer than 20 mm on CommandCore's roof fans.
- **Disciplines:** Blender artist.
- **Effort:** S.
- **Risks:** none.
- **Acceptance test:** `Inventory.py`: open and non-manifold edges 0 outside a declared list.

### A4-13 Origins, points and joints: mostly right, six loose ends
- **Asset:** ShipyardBay, BuildFrame, ArrayMast, ArrayTip, CommandCore, Trader; DockArm.
- **Scene:** the stack's joints; the berths.
- **Evidence:** `Origins.csv`, `Points.csv`, `Joints.csv`. Right: every mesh node is identity; every `Top` is on the axis; `Lock` (0, 15, 36) is on the lock's mouth plane; the seat ship at the lock clears it by 2 mm with no vertex inside (Blender `Evidence/Agent4/Blender/Lock-SeatShip-side-clay.png`); all 85 lights are at least 0.25 m clear. Loose: ShipyardBay runs 0.276 m past its origin and `Top`, into both end caps (4 of its vertices inside the cap above, 0.231 m into the one below); BuildFrame 0.4 m past both; ArrayMast's `Top` is 5.3 m above the last surface on the axis and stacked masts interleave; ArrayTip starts 0.087 m below its origin; CommandCore's top surface is 30 mm under its `Top`; Trader's box centre is 1.11 m above its origin. `Arm`, `Tank1/2` and `Boom1-3` are all at the parent's axis, inside the solid: the offset lives in the child file, so the socket does not say where the joint is.
- **What the player sees:** little: overlaps of a few pixels at the shipyard's ends and between masts. And every docked hull touching the arm with its engine bell (`Berth` is on the arm's end plane, hull placed tail first: gap 0.0 to 0.1 m for four of six hulls). Whether ships should berth by their bells is another seat's question; geometrically the contact is clean.
- **Likely cause:** assembly (high).
- **Severity:** minor.
- **Exact proposed change:** trim ShipyardBay and BuildFrame to 0 and `Top`; end ArrayMast's lattice at its `Top`; raise CommandCore's top surface to 36.000; centre the Trader on its origin.
- **Disciplines:** Blender artist.
- **Effort:** S.
- **Risks:** `Check.py` pins `Top` heights through `StationParts.h`: move geometry, not points.
- **Acceptance test:** `Pivots.py`: `geometryAboveTopMeters` and `geometryBelowOriginMeters` 0 for stacking parts (the CommandCap's whips declared); no vertex of one stacked part inside the next.

### A4-14 The build frame is stretched, not built
- **Asset:** BuildFrame.
- **Scene:** any module rising or upgrading; `t-building`.
- **Evidence:** `GameApp/BaseStation.cpp:680-693` scales the 20 m file to the section's height: 2.4 times at Shipyard 1 (48 m). Software preview `Evidence/Agent4/Crop-t-building-frame-1000-340-2060-1000.png`: the clamps on the uprights are tall slabs.
- **What the player sees:** scaffolding whose fittings change proportion with every module; horizontal members 2.4 times deeper than the uprights are wide.
- **Likely cause:** assembly (high).
- **Severity:** minor.
- **Exact proposed change:** draw a whole number of frames up the section and stretch each by at most 1.25 (a 48 m section takes two at 1.2). Cost: one or two more draws while something builds.
- **Disciplines:** engine developer.
- **Effort:** S.
- **Risks:** a code change in the placement path; the plan's draw count grows by the frames added.
- **Acceptance test:** in every `*-building` frame's draw list, no BuildFrame row has a height scale above 1.25.

## 5. The seat's required work

### 5.1 The per-model technical table

`Evidence/Agent4/TechnicalTable.md` (and `.csv`), written by `TechnicalTable.py`. Five blocks, 27 rows each: cost and topology; closest views and how many triangles are under a pixel there; bevels and round forms in metres and in pixels; UVs and textures; lights and origins. The few lines that carry the argument:

| | px/m, play (frame) | px/m, arrival | buried triangles | under 1 px at play | worst smooth round form, error in px |
|---|---|---|---|---|---|
| SeatShip | 6.2 (`d-dock-close`) | 161 at the bell exit (`t-arrival-05-bell-072`) | 37.2% | 24.2% | bell N 16: 0.23 play, **6.0** arrival |
| CommandCore | 11.6 (`d-start`) | about 100 at the lock (`t-arrival-08-upbell-109`) | 47.4% | 7.2% | lock tunnel N 20: about **4.4** arrival |
| Collar | 10.6 (`d-start`) | 18.9 | 18.2% | 0% | flange N 8: **5.6** play |
| Keel | 10.5 (`d-start`) | 15.2 | 38.8% | 1.0% | ring N 12: 2.6 play |
| CommandCap | 11.2 (`d-start`) | 25.4 (`t-arrival-06-behind-078`) | 41.3% | 8.3% | disc N 16: 1.6 play, 3.6 arrival |
| Freighter | 4.8 | - | 38.5% | 25.8% | 0.27 |
| Raider | 1.3 (`t-siege`) | - | 32.9% | 74.0% | 0.11 |
| ShieldCoil | 2.6 (`d-full-shield`) | - | 13.9% | 11.1% | N 128: 0.10 (over-segmented) |

**Where the vertices are, in one paragraph.** Over-built for how they are seen: Raider (3,312 vertices for 63 px), ShieldCoil (2,880 a coil for a 1.5 px line), Freighter and Settler (9,496 and 10,744, a fifth of the set between them, seen under 6.3 px/m), and the buried half of DockHub, DockArm, CommandDeck and LabCore. Starved: SeatShip's aft end (2,812 vertices for the only model filmed at 160 px/m), CommandCore's lock tunnel, the Collar's flanges. What I would spend: about 5,200 triangles (+4.3%) on A4-01 to A4-04 (SeatShip 1,900, the other round forms 1,300, mating rings about 2,000; my estimates from the shells' present counts). What I would take back first: about 42,000 (A4-06). Net, the set gets smaller.

**Bevels.** Chamfer medians run 0.11 m (SeatShip) to 0.54 m (BuildFrame): 0.7 to 3.9 px at play, so they are doing their job on Keel, CommandCap, BuildFrame, ShipyardBay, Settler and Trader, and are at or under a pixel on DepotTank (0.7 px), HabitatRing (0.9), SeatShip in play (0.7) and Raider (0.2): there they are spent. In the bell shots SeatShip's 0.037 to 0.60 m bevels are 6 to 97 px: enough, and correctly smooth-shaded. Bare 90 degree edges outnumber bevelled ones on ArrayMast (1,929 m against 108 m), Trader, BuildFrame and ShipyardBay; none fills a screen, so I do not ask for more.

### 5.2 Defects a player can see, ranked

1. SeatShip's 16-sided bell in shots 5 and 8 (A4-01).
2. The plate throat and one-colour hot face in the same shots (A4-02).
3. The bare 20-sided lock tunnel in shot 8 and the 12-sided tanks in shot 5 (A4-03).
4. Blank, magnified surfaces on SeatShip and CommandCore in the same shots (A4-05).
5. Octagonal Collar flanges and mismatched joint polygons on the start screen (A4-04).
6. ShieldCoil breaking into dashes at the full station (A4-10).
7. Keel's 12-sided ring and CommandCap's 16-sided disc (A4-03).
8. BuildFrame's stretched fittings (A4-14).
9. Settler's fused bells (A4-09).
10. Unverified until a device: coincident faces on Settler and Freighter (A4-07); CommandCore's overlays in shot 4 (A4-08).

### 5.3 What `Check.py` checks today, and what it would need

Today (read from `Tools/StationModels/Check.py` and its README): the files exist and load, one palette, the required points, `Top` and sockets on the axis to 1 mm, the vertex and byte settings, `StationParts.h` names, `Exhaust.glb` against `MakeExhaust.py` and the exit plane. Its README says it cannot see inside-out faces. It passes all 27 files, and every finding above passes with them. To keep them from coming back:

| New check | Fails today on |
|---|---|
| Each light at least 0.25 m from any non-lamp surface (the rule is written, not enforced) | none; Raider passes by 3 mm |
| No exposed face in another face's plane (same facing, within 1 mm) | Settler, Freighter |
| No face under 100 mm over another unless the lower one is deleted | CommandCore, CommandDeck, HabitatRing, and seven small cases |
| Buried triangle share reported, and capped (10%) | 25 parts |
| Open and non-manifold edges 0 outside a declared list | Keel, DepotTank, HabitatRing, ArrayMast, ShipyardEnd, ShipyardBay, BuildFrame |
| Signed volume of every closed shell positive (the inside-out check the README says is missing) | none |
| A closest-view table (px/m per part, per hero shell) and: sagitta x px/m at most 1 px for smooth-shaded rings | SeatShip, CommandCore, Collar, CommandCap, Keel, ShipyardEnd |
| Foot and `Top` of every spine part end in the one mating ring | Collar, DepotTier, ShipyardEnd, HabitatRing, DockHub, CommandCore, CommandCap, LabCore |
| No geometry below the origin plane or above `Top` outside a declared list | ShipyardBay, BuildFrame, ArrayMast, ArrayTip (CommandCap declared) |
| Decal stretch at most 1.25; each tile's span within 15% of its standard | most parts |
| A material is textured on every part or on none; no images on degenerate UVs | DepotTank, ArrayMast, GuardShip, Settler, and the `accent`/`hull`/`panel` exceptions |
| Bells on one hull spaced at least their own diameter | Settler |
| Exhaust: radius inside the chamber's, plane behind the throat lip, and `THROAT_IN_BELL_METERS` equal to the bell's own ring | none today; guards A4-02's rebuild |
| `Berth` and `Lock` on a mating plane and outside every solid; `Top` within 5 mm of the surface under it | CommandCore (30 mm), ArrayMast |

`Hidden.py`, `Overlays.py`, `Bell.py`, `SpineJoints.py`, `Uv.py` and `Pivots.py` already compute each of these; the slowest, `Hidden.py`, takes minutes on the large hulls and would need a spatial grid before it could run in CI.

## 6. What I would put in a trailer today, what would hold back release, what I would fix first

**In a trailer today.** The start screen and the Dock shot as they are: `d-start` and `d-dock-close` hold at native pixels (Software preview crops `Evidence/Agent4/Crop-d-start-command-1300-150-2100-750.png`, `Crop-d-dock-close-guard-1000-1050-1500-1300.png`, `Crop-d-dock-close-stack-1350-350-1900-850.png`). The behind-Command shot (`t-arrival-06-behind-090`): CommandCore's roof at 25 px/m stands up. Not the two bell shots.

**Would hold back release.** Shots 5 and 8 as framed: a 16-sided bell, a plate and a flat disc at 160 px/m are placeholder work in the game's only cinematic (A4-01, A4-02), with a bare tunnel behind (A4-03). And two device checks I cannot close from here: the coincident faces (A4-07) and shot 4's depth (A4-08).

**Fix first.** (1) SeatShip's aft end: clear its buried faces, then the 48-segment bell, the throat and chamber, the 24-segment tanks, and the decals (A4-06 on one file, A4-01, A4-02, A4-03, A4-05): one artist, one file, the largest visible gain in the set. (2) CommandCore's lock tunnel and lock-side decals. (3) The mating ring across the kit (A4-04). (4) The four small deletes: coincident faces, Settler's bell spacing, the shipyard gap, the degenerate-UV images. (5) The new checks, so none of it returns.

## 7. Unverified and open

**Needs a device.**
- Whether faces in one plane flicker (A4-07) and whether shot 4's depth buffer mixes CommandCore's overlays (A4-08). My figures there are arithmetic, not observation.
- Aliasing with MSAA off: the coil's thin lines (A4-10), the bell's rim, bevels under a pixel.
- Whether the hot face clips to one colour on the GPU as it does in the Software preview (A4-02).
- The star's shadow on coarse smooth forms. Blender shows striped terminators on the Keel's foot ring (`Evidence/Agent4/Blender/Keel-foot-clay.png`) and on ArrayMast's dish; I take these for Cycles artefacts, and the Software-preview frames I opened do not show them, but the game's 2,048 px shadow map could band the same forms. The Software preview's shadow edges are stepped (`Crop-t-arrival-07-side-103-command-ship-480-480-1480-1120.png`, the shadow on CommandCore's wall): the lighting seat's subject.
- Lamp lights and their shadows, frame time, memory, battery. The three images cost about 48 MiB with mips, uncompressed (the lead's `RuntimeTrace.md`); I did not measure it.

**Not measured by me.**
- Desktop pixels per metre in the bell shots (189 at the exit) are computed from the 20 degree lens; the tablet (161.3) and phone (73.8) figures are measured from draw lists.
- The tanks' and lock tunnel's errors in pixels are computed at the form's distance, not read from a draw list; the picture confirms the facets, not the decimal.
- Face-against-face intersection at joints (my test is vertices inside solids). The buried test samples four points a triangle; "partly buried" triangles (17,054) are not counted as buried.
- UV overlap as a fault: decals reuse atlas tiles by design, so overlap is everywhere and deliberate. No decal triangle spans two tiles (`Uv.csv`).
- Raider closer than 1.26 px/m; the wreck at native pixels; the Exhaust sheet.
- Trader's two bells: `Bell.py` did not match them; `RoundByHand.csv` gives N 16, r 2.25 m.

**For the owner or the art director.**
- Are DockHub's and LabCore's drums meant to be hard 12-sided prisms? I scored them as intended.
- Are ships meant to berth by their engine bells? `Berth` and the tail-first placement make it so.
- If the bell is not rebuilt, may shots 5 and 8 be re-framed or cut?
- Is reversed depth acceptable as an engine change (A4-08), or should the models carry the fix?
- May the seed or hand-edit workflow union shells (A4-06)? It changes how every part is built.
