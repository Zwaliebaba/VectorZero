# Agent 4 on Agents 5 and 3: challenge by measurement

Technical artist, 18 December 2026. Numbers are mine unless they name their owner: `Evidence/Agent4/Challenge.py <section>` writes `Evidence/Agent4/Challenge-<section>.txt` from the `.glb` files, read-only. No device, no new Blender or Software-preview frame. "Bytes" are the checker's: 52 a vertex, 12 a triangle (`Tools/StationModels/GltfModel.py:39-52`). I ran `Check.py`, which only reads (exit 0 on the files as shipped), and never `MakeExhaust.py`. Section 3 lists what this corrects in my filed report, which is unchanged.

## 1. Verdicts

| Finding | Verdict | My measurement (section) | Change I would sign: vertices / triangles / bytes / texture memory |
|---|---|---|---|
| A5-01 hot face | AGREE WITH CHANGE | `hot`: at 2,700 K the face is 5,226 times the clip in its dimmest channel; a rim at 0.85 of the core, 692 times | (b). `SeatShip` about +850 / +1,060 / +56,900; `Exhaust` +189 / +116 / +11,220; 0 MiB |
| A5-02 blank tile | AGREE WITH CHANGE | `blank`: 76.7% of `hull` and 76.3% of `panel` area in tile 0 at 1.76 texels a metre; `SeatShip` hull 92.9%. A5's figures hold | (a). +19,964 / about +600 / +1,038,128 / 0 MiB, after the buried faces go |
| A5-08 lit glass | AGREE WITH CHANGE | `glass`: not "every glass face in tile 13": on six of the seven parts 59% to 91% of glass area (1,232 triangles) is on the blank texel. Tile 13's mean linear luminance is 0.126 | A5's asset route: 0 / 0 / 0 / 0 MiB. The multiply alone leaves blank glass beige and drops tile-13 panes to 13% of today's light |
| A5-11 normal map | AGREE | `Uv.csv`: no tangent fault; in play decals are read at mip 1.5 to 4.1 | (c). Keep 2,048 with (a); else 1,024: -16.8 MiB |
| A3-01 build frame | AGREE WITH CHANGE | `frame`: radii confirmed (frame 26.52 to 36.00 m; Habitat 38.0, Command 44.1, DockArm 55.05, LabBoom 53.11). It crosses its module at 16 of 32 family levels | (d). 3,136 to at most 2,176 triangles a file; up to 11 draws |
| A3-04 scale | AGREE WITH CHANGE | `tiles`: 6.41 and 2.18 m are means of tiles laid 10.07 by 4.09 m and 1.34 by 3.57 m. Panes are 1.08 to 5.50 m wide, not 0.55 to 4.4 | Square window tiles: about +730 / +370 / +42,400 / 0 MiB |
| A3-05 "AIR LOCK" | AGREE | `lock`: on `CommandCore` (face +Z) and `DockArm` (face +X) the tile's right is the viewer's right and its top the viewer's bottom. Both `Freighter` doors too | Mirror V on 64 triangles: 0 / 0 / 0 / 0 MiB |
| A3-06 collars | AGREE WITH CHANGE | `collar`: 24 `panel` blocks a Collar, 72 at the start; but 12 uprights at 30 degrees, not eight posts | -936 / -1,584 / -67,680 a Collar; 0 MiB |

## 2. Settlements

### (a) Blank tile

A5's plan is sound for flat-faced forms, with three changes.

1. **It fits only if the buried faces go first** (`box`, `buried`). Box projection splits a vertex wherever the faces round it look along different axes; hard edges are split already, so every new split is on a smooth edge.

| | Vertices now | Buried out | Box projection adds | Tile-span cuts |
|---|---:|---:|---:|---:|
| Station modules (18) | 47,755 | 37,188 | +11,752 (+31.6%) | +172 |
| Ships (7) | 43,150 | 32,396 | +7,624 (+23.5%) | +416 |

Worst: `ShieldCoil` +58%, `ShipyardBay` +41%, `HabitatRing` +40%. Least: `ArrayMast` +14%, `SeatShip` +16%. Buried out first, the set ends at 93,615 vertices and 5,812,936 bytes: inside both settings, 687,064 bytes spare. Buried left in, it ends at 127,101 vertices and 8,057,380 bytes: over both. One planar chart a face would add 55,214; a hand unwrap less (not measured).

2. **The bell needs a polar unwrap and more than 64** (`bell`). 252 of its 316 triangles are `truss`, which binds no image on `SeatShip`: the bell must first take a textured material. At 64 texels a metre a tile spans 8.0 m against a wall 3.05 m long and at most 10.59 m round, so nothing repeats; but a texel is 2.5 to 3.0 px in shots 5 and 8, and a 2-texel seam is a soft band 5 to 6 px wide. Box projection also stretches the wall 1.27 times and cuts plate lines as planes through a cone, with four chart seams. Sign: four gores at 128 texels a metre or more (a texel 1.3 to 1.5 px; one a pixel needs 161 to 189), about +50 vertices.
3. **An atlas tile cannot repeat by wrap:** every repeat is an edge loop. At 12 and 16 texels a metre a tile spans 42.7 and 32 m and only 46 islands outgrow it. Take UVs from position with one origin a part, so seams meet round a corner; keep islands 8 texels inside the tile.

Each of the 25 lit files embeds its own copy of the images (7,262,534 of 11,797,948 bytes on disk, `bytes`): keep tile 0 flat vector art.

### (b) Exhaust: one design

**I withdraw A4-02's stepped glow discs, and A5's radial term cannot meet A5's own test.** The HOT branch returns one value a part (`NeuronClient/Shader/MeshGlowPS.hlsl`, `main`), and all channels clip from 1,545 K. Added faces show a second tone only below that: the first 7.8 s of the burn. A rim at `T x (1 - 0.15 r^2)` shows only while the core is under 1,818 K: 11.1 s, and the cool-down. At full power only a lit, dark solid in front of or between the glowing faces puts structure in the face; the glow pass is depth-tested.

| File | Holds | Vertices | Triangles |
|---|---|---:|---:|
| `SeatShip.glb` (lit) | Bell at 48 segments (shell 35: 304 to 912 vertices). A throat lip of r 0.45 m, a convergent wall and a core barrel 0.6 m deep, in `panel`. A `panel` back plate for today's `truss` plate, which A5 measures at a sunlit (152, 145, 135): through gaps it would be pale grey | about +850 | about +1,060 |
| `Exhaust.glb` (glow) | Fuel-element ends only: 37 hexagons, pitch 0.207 m, gaps 31 mm, 4 cm aft of the back plate. No rim: the lip hides the field's edge up to 26 degrees off the axis | 222 (33 today) | 148 (32) |

- **37, not 61** (`hot`): a 15% gap is 4.6 px on the tablet and 2.1 px on the phone at 37, but 1.6 px on the phone at 61. The throat is 133 px across on the tablet; its 48 sides are 10.4 px on the desktop, inside A5's 13 px test. At 12 degrees off the axis the lip slides 19 px across the face: the depth cue.
- **Shader change: none.** A5's term is optional and buys the warm-up. More than 20 colours at full power needs the HOT branch to return a value under the clip: an exposure decision against ADR-073's "white-hot", **a question for the owner**.
- **A rework of two files and one generator, not a rebuild.** `Exhaust.glb` is generated. `MakeExhaust.py` puts the disc at the wall's narrowest point and would plug the new throat: it must find the back plate and write hexagons. `THROAT_IN_BELL_METERS` follows (`GameApp/Arrival.cpp:65-71`). `Check.py`'s rule stands. With its 978 buried triangles out, `SeatShip` nets about +68 vertices.
- **Risk, unverified:** gaps are 28% of the field, so in shot 6 (throat 1 to 10 px) a quarter of its pixels fall in a gap and may crawl.

### (c) Normal map

My measurements support A5-11. Tangents are sound; the map fails because 70.4% of it is flat and because in play the decals carry 30 to 108 texels a metre at 11.6 px a metre or less: the sampler reads mip 1.5 (`Keel`) to 4.1 (`SeatShip`), where the 99th-percentile tilt has fallen from 35.9 degrees to 30 at mip 2 and 11 at mip 4 (`ReliefByMip.csv`). Mip 0 is read only in the arrival's close shots, already magnified. Halving softens those, nothing in play, and returns 16.8 MiB (22.4 to 5.6). With (a), plating at 12 texels a metre meets 11.6 px a metre on `CommandCore`: mip 0 is read in play and the 2,048 map earns its place. Do (a) and keep it, or halve it. A5's 2.1% pixel count I did not re-run.

### (d) Agent 3's claims, measured

**Build frame** (`frame`: triangle crossings in the assembled section, stretched as `GameApp/BaseStation.cpp:680-693` does).

| Family | Stretch, level 1 to most | Levels crossed as shipped (module triangles) | With A3's four open faces | And no mid-height ring |
|---|---|---|---|---|
| Depot | 1.0 to 3.0 | none | none | none |
| Shipyard | 2.4 to 6.6 | 1, 2, 3 (92 to 236) | 1, 2, 3 | 1, 2, 3 |
| Habitat | 0.65 to 3.9 | 1, 3, 5, 6 (28 to 80) | 1, 3, 5, 6 | none |
| Dock | 0.60 to 3.0 | 1, 3, 5 (24 to 88) | none | none |
| Command | 2.2 to 4.6 | 1, 2, 4, 5 (36 to 206) | 1, 2 | none |
| Lab | 1.2 | 2, 3 (17) | none | none |
| Array | 3.2 to 6.8 | none | none | none |

- Radiators cross the struts, as A3 says: Habitat's on Z, Command's on X; so do the Dock's arm and the Lab's second boom.
- A3 saw no crossing round the Shipyard. There is one at every level: its corner blocks reach 32.9 m where the frame's flats stand 31.8 m out.
- The range is 0.60 (Dock 1, 12 m) to 6.8 (Array 4, 136 m), not 0.65 to 6.6. The top figures need a module at its shown cap to be upgrading (`BaseStation.cpp:373-405`): unverified.
- A3's four open faces leave nine family levels crossed. The mid-height ring (896 triangles, arms reaching in to 26.5 m) must go too, and the remaining flats must stand 33.5 m out to clear the Shipyard.
- Tiled at 12 m the stretch stays within 0.83 to 1.11 at every height the code asks for; 132 and 136 m take 11 draws.

**CAUTION tile and panes** (`tiles`). The means are confirmed and hide the larger fault: the tile is stretched 2.46 and 2.66 times. A pane with its frame is 0.213 of the window tile wide (texture image `Evidence/Agent4/Challenge-Tiles-3-15-10-5.png`): 1.08 m on `DockHub` (A3's 0.55 m took the mean of a tile laid 5.08 by 1.83 m), 1.64 m on `HabitatRing`, 5.50 m on `CommandCore`'s upper strip (tile 25.84 by 3.30 m; A3's 4.4 m is near its glass, 4.7 m). A3's target, 3.8 m, is itself the mean of a tile laid 7.71 by 1.90 m. Set the metric an axis: a square tile at the strip's height.

**"AIR LOCK"** (`lock`). Flipped top to bottom on both doors and the `Freighter`'s two, by the UV map against the face normal; the image is stored upright. Eleven more text tiles on station parts are mirrored by winding, all on faces that look up or down: 836 m² with the doors. Those I did not see by eye.

**Collar** (`collar`). 72 is right: `d-start` draws three Collars. But the part has six `truss` posts with two blocks each and, between them, six `hull` sleeves with three: 12 uprights, 30 blocks, 24 caps. "Keep four of eight posts" becomes: keep the six posts and their 12 node blocks, remove the six sleeved uprights.

### (e) C4

My C4 measured facet error and bevel width in pixels at the closest view the game shows. It did not judge panel variety, bare caps or lamp housings; A3's does. The closest view is the worst case for a facet and the best for a thin member, and I had applied the thin-member test to `ShieldCoil` alone. That was inconsistent; five numbers move (thickness from `members`; the tablet's full station is 1.7 to 1.8 px a metre, `PixelsPerMeter.csv`).

- **BuildFrame 3 to 2.** My 3 saw one frame at 2.4 times; it stretches 0.60 to 6.8 times and passes through its module at 16 of 32 family levels.
- **ShipyardBay 4 to 3.** A tenth of its member area is under 0.27 m thick: 1.1 px at 4.1 px a metre, where the diagonals break (Software preview `Evidence/Agent3/d-full-dock-close-Shipyard-Depot-native.png`).
- **LabBoom 4 to 3.** Members 0.39 m at the median: 0.7 px on the tablet's full station. The coil's fault, and the coil has 3.
- **ArrayMast 4 to 3.** The dish holds; the lattice is 0.25 m, 0.4 px there.
- **ArrayTip 4 to 3** (not in your list; A3 has 3). Members 0.35 m, 0.6 px. My "approve today" list is then `ShieldField` alone.
- **HabitatRing, hold 4.** 0.35 px out of round at 4.35 px a metre. A3's reasons are repetition, which I do not score.
- **DockArm, hold 4.** Rings under 0.2 px, bevels 1.1 px. A3's reason is the flipped lettering: a UV fault, counted in C7.
- **DepotTier, hold 4.** At 4.09 px a metre a bevel on its struts would be 0.2 px; A3's sheet is closer than any game camera.
- **DepotTank, hold 4.** The facets of A3's Blender close-up are 0.27 px at 4.1 px a metre.
- **DockHub, LabCore, hold 4 as prisms.** Hard-shaded 12-sided drums. If the lead rules they should read round, they are 3: 2.0 and 2.7 px of facet.
- **CommandCap, hold 3.** Its smooth 16-sided disc is 1.6 px out of round on the first screen and 3.6 px in shot 6, centre frame. A3 judged the turnaround.

For the six I hold, 4 means release-ready in form, shading and edge width at the sizes the game shows, and no more. None is release-ready as a file: each has C7 3, with 28% to 53% of its triangles buried.

### (f) What the buried faces pay for

`buried`: 41,931 triangles are buried and 21,321 vertices serve only them: 1,611,864 bytes.

| A3's change | Freed on the parts it touches | Result |
|---|---|---|
| `CommandCore` hero pass, +2,000 vertices | 1,776 vertices, 3,954 triangles, 139,800 bytes | About +224 vertices and no bytes: free |
| Depot tanks restacked (`Top` turn 60 to 0) | `DepotTank` 765 vertices, 1,748 triangles, six drawn | The turn costs nothing. Tanks stand 0.970 m apart in a column, inside the frame. The saving pays for the feed valve |
| Member-thickness floor | Lattice parts: 3,061 vertices, 4,196 triangles | Thickening costs no vertex. 1.4 m is 1.6 to 5.6 times today's medians (0.25 to 0.85 m), so it needs fewer members; the saving pays for A3-08's box-truss posts |
| Tiled build frame | 500 vertices, 672 triangles a frame | A tile is about 1,700 triangles (my estimate) against 3,136, but eleven are 18,800: cheaper a tile, dearer a frame. Frame time unverified |

## 3. Unresolved, unverified, corrected

- **With A5:** more than 20 colours in the hot face at full power needs an exposure in the HOT branch: the owner's question.
- **With A3:** the six C4 holds. The Collar's post count, the 0.55 m pane and the 0.65 to 6.6 range are corrected by measurement.
- **Estimates, not measurements:** the vertices of the throat and chamber, of the square window tiles and of a 12 m frame tile.
- **Unverified:** everything on a device; crawl of the fuel-element gaps in shot 6; whether a module at its shown cap still upgrades; the mirrored text tiles other than the lock doors, by eye; a hand unwrap's cost.
- **Corrections to my filed report:** A4-02's stepped glow discs are withdrawn; `Exhaust` is a rework of its generator, not a rebuild; C4 moves on five parts.
