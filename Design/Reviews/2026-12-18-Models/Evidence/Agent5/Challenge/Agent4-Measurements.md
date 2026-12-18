# Agent 5 on Agent 4: what was measured, and how

No picture was made for this note: 0 of 2 Software-preview frames and 0 of 10 Blender frames used. Everything here is
read from `GameData/Models/*.glb`, the review's draw lists (`Evidence/Preview/**.json`, written by the Software preview's
driver) and the game's source. Nothing is a device capture.

## 1. Triangles no outside eye sees (A4-06)

Scripts, run from the repository's root, in this order (they share nothing with `Evidence/Agent4/Hidden.py`):

| Script | Question | Output |
|---|---|---|
| `Visibility.py` | 7 points a triangle, 282 directions, back faces culled as the lit pass culls them | `Visibility.csv` |
| `Refine.py` | the hidden ones again: a 0.22 m lattice of points (up to 400), then 768 more directions | `Visibility-refined.csv` |
| `Assembly.py lamps` | each part alone: does a lamp reach a seen point once the hidden triangles go? | `Lamps.txt` |
| `Assembly.py mated` | the same triangles in five draw lists, mated; and the lamps again | `Assembly.txt` |
| `NearPlane.py` | the review's own cameras, a ray every fourth pixel from the near plane | `NearPlane.txt` |

Rays are cast with Blender 5.3's `mathutils.bvhtree`. Columns of `Visibility-refined.csv`: `hiddenBySevenPoints` (first
pass), `seenByDensePoints` and `seenByMoreDirections` (returned to "seen" by the second), `hidden` (final),
`freedVertices` (vertices only hidden triangles use), `freedBytes` (52 a vertex, 12 a triangle).

Totals: 30,873 hidden by seven points; 1,260 (6,958 m2) seen by the lattice; 97 seen by more directions; 29,516 hidden
(24.5% of 120,568); 16,170 vertices and 1,195,032 bytes. In the first pass (`Visibility.csv`, `backOnly`) no hidden
triangle was the first surface a ray from outside met, on either side.

Not finished: the lamp lines of `d-full-shield.json` in run 2 of `Assembly.txt` (stopped at the lead's call). An
air-pocket flood test was tried twice and withdrawn: its cache was wrong where a face crosses a hull, so no "sealed"
count is filed.

## 2. Blank tile (A4-05 against A5-02)

Summed from `Evidence/Agent4/Uv.csv` (area times `flatAreaShare`) and from `Evidence/Agent5/UvUse.json`:

| Measure | Agent 4 | Agent 5 |
|---|---|---|
| `hull` area in tile (0,0), all parts | 76.67% of 66,065 m2 | 76.67% |
| `panel` area in tile (0,0), all parts | 76.89% of 72,893 m2 | 75.63% |
| SeatShip `hull` | 92.9% of 447.5 m2 | 92.9% |
| SeatShip, all textured surface | 77.1% of 1,039.9 m2 | 77.1% |
| all surface with no decal (untextured counted) | 81.7% of 182,027 m2 | 81.2% |

Agent 4 counts a triangle as blank when it lies wholly in the tile; Agent 5 sampled six points a triangle.

## 3. Bell (A4-01)

Rim radius 1.9435 m (32 rim vertices at z over 14.9 m in `SeatShip.glb`); sagitta = r (1 - cos(pi / N)).
On the bell's 304 wall triangles the vertex normal stands 10.92 degrees (median; 11.31 at most) off the face normal:
the normals are smooth.

| Sides | Sagitta | Tablet, 161.3 px/m | Desktop, 189 px/m | Phone, 73.8 px/m | Chord, tablet | Corner |
|---|---|---|---|---|---|---|
| 16 | 37.3 mm | 6.02 px | 7.06 px | 2.76 px | 122 px | 22.5 deg |
| 32 | 9.4 mm | 1.51 px | 1.77 px | 0.69 px | 62 px | 11.25 deg |
| 48 | 4.2 mm | 0.67 px | 0.79 px | 0.31 px | 41 px | 7.5 deg |
| 64 | 2.3 mm | 0.38 px | 0.44 px | 0.17 px | 31 px | 5.6 deg |

Triangles (shell 35 has 316 at 16 sides, shell 38 has 128, from Agent 4's report): 1,332 at 48 sides, 1,776 at 64.
Throat (16 sides, corner radius 0.758 m) against the exhaust disc (32 sides, 0.7415 m): the gap between them runs from
1.9 mm to 16.5 mm, 0.3 to 2.4 px at the throat's 145.7 px/m (216 px measured across 1.483 m in the first challenge).

## 4. Depth (A4-07, A4-08)

`NeuronClient/MeshPipeline.h:73` D32_FLOAT; `MeshPipeline.cpp:118` cleared to 1.0; `:725` LESS; `:685` back faces
culled; `:790` the shadow passes cull nothing. `NeuronClient/MeshView.cpp:109` depth 0 at the near plane, 1 at the far.
`GameApp/Arrival.cpp:73` far 20,000 m; `:736` near 20.0 m in the station-ahead shot.

From the clip matrix of the draw lists (near and far recovered, then the view depth of CommandCore's origin):

| Draw list | Near, far | CommandCore | Step, 2^-24 z^2 / near | Half a float32 step of w |
|---|---|---|---|---|
| `t-arrival-04-station-042` | 20.0, 20,003 m | 5,387 m | 86.4 mm | 0.244 mm (0.76 of a depth step) |
| `p-arrival-04-station-052` | 20.0, 20,001 m | 4,336 m | 56.0 mm | 0.244 mm (0.94) |
| `t-arrival-04-station-062` | 20.0, 19,998 m | 3,284 m | 32.1 mm | 0.122 mm (0.62) |

Agent 4's 81 mm at 5,200 m and 29 mm at 3,100 m: 80.5 and 28.6 by the same formula. 45 mm cannot be told apart beyond
3,886 m, 15 mm beyond 2,243 m: both confirmed. Reversed depth (1 at the near plane, d = near / z) would step 0.34 mm
at 5,388 m: computed, not built.

Overlays, from `Evidence/Agent4/Overlays.csv`: 3,920 m2 in all; 3,829 m2 are the same material over itself
(CommandCore panel over panel 2,436 m2, CommandDeck 1,212 m2, HabitatRing hull over hull 176 m2); 91 m2 are two
materials (CommandCore 63 m2, CommandDeck 22 m2). For the faces of `Evidence/Agent4/HiddenFaces.csv`, 30 random points
each, the face 0 to 60 mm under or over was found by a ray along the normal and both base texels read from the atlas:
the 1,117 same-material samples (3,669 m2) all read the same texel, (249,248,247) on CommandCore and CommandDeck.
CommandCore's under faces (triangles 436 to 439, 213 m2 each) are in the hidden set.

## 5. Throat (A4-02), computed, no frame

Scale at the throat: 145.7 px/m (the hot face measured 216 px across 1.483 m on the tablet, first challenge). A throat
of r 0.45 m is 131 px across and (0.45 / 0.7415)^2 = 37% of today's hot area. A barrel 0.6 m deep seen 12 degrees off
its axis shifts its back by 0.6 tan 12 = 0.128 m, 19 px. Seven hexagons across 0.9 m are 19 px each; a gap of 2 cm
(my assumption: Agent 4's gap width is not known to me) is 2.9 px. In shot 6 the hot face was a blob of 4 to 154 px in
area, so 1.5 to 57 px at 37%: gaps there are under a pixel. `MeshGlowPS.hlsl:160` returns one radiance for the hot
face; `MeshPS.hlsl:393-396` adds a material's emission image times the lamp share. None of this was rendered.

## 6. ArrayTip

The part is 40.0 m tall; from 28 m up nothing is wider than 1.12 m (`accent`, `truss`). At 0.931 px/m (`p-dock-close`)
that is 1.0 px; at 2.40 px/m (`d-full`) 2.7 px (both scales from `Evidence/Agent4/PixelsPerMeter.csv`). `truss`, with no
image, is 248.1 of its 433.4 m2 (`Evidence/Agent4/Uv.csv`).
