# Agent 2: measurements of the seven hulls

Everything here was measured from `GameData/Models/<Hull>.glb` through the game's Python loader (`Tools/StationModels/GltfModel.py`, `ReadGltf`) by the scripts in [`Scripts/`](Scripts) (`shells.py`, `kit.py`, `bell.py`, `feat.py`, `flat.py`). A "shell" is a connected piece of the mesh after welding vertices by position. Sizes are x (width) by y (height) by z (length), in metres. A ship's nose is toward -Z and its roof toward +Y. Nothing was changed; the scripts only read.

## 1. The kit: how many different pieces there are

| Hull | Shells | of which the 12-triangle box | of which the 44-triangle bevelled box | Triangles |
|---|---:|---:|---:|---:|
| SeatShip | 53 | 24 | 19 | 2,628 |
| SurveyShip | 96 | 42 | 42 | 4,228 |
| GuardShip | 112 | 20 | 59 | 5,432 |
| Freighter | 328 | 52 | 270 (11,880 of 13,528 triangles) | 13,528 |
| Settler | 192 | 32 | 124 | 12,868 |
| Trader | 166 | 84 | 60 | 8,472 |
| Raider | 67 | 21 | 35 | 3,460 |
| **All seven** | **1,014** | **275** | **609** | 50,616 |

884 of 1,014 shells (87%) are one of two boxes. The 44-triangle box carries a bevel that is about 20% of the box's smallest side on every hull (median 0.18 to 0.23 by hull; Settler 0.10). Bevel widths over the fleet: 5th percentile 0.05 m, median 0.164 m, 95th percentile 0.671 m. Radiator slabs are 0.31 to 0.54 m thick.

Runtime vertices of the repeated pieces: the 12-triangle box 24; the 44-triangle box 24 to 48 (typically 28); the bell 304; the SeatShip's tank 312; the 76-triangle hull loft 144.

## 2. The engine bell: one shell on every hull

All 15 bells are the same 316-triangle, 16-sided shell (304 runtime vertices), rescaled non-uniformly.

| Hull | Bells | Exit diameter x length (m) | Length / diameter | Total exit area (m2) | Radiator area, one face (m2) | Radiator / exit area |
|---|---:|---|---:|---:|---:|---:|
| SeatShip | 1 | 3.88 x 4.48 | 1.15 | 11.8 | 45.8 | 3.9 |
| SurveyShip | 1 | 5.26 x 8.19 | 1.56 | 21.7 | 112 | 5.2 |
| GuardShip | 3 | 6.8 x 5.49 (centre), 2 of 5.44 x 5.81 | 0.81, 1.07 | 82.8 | 116 | 1.4 |
| Freighter | 2 | 5.79 x 3.67 | 0.63 | 52.7 | 224.8 | 4.3 |
| Settler | 4 | 8.33 x 10.69 | 1.28 | 218 | 1,125 | 5.2 |
| Trader | 2 | 4.5 x 3.29 | 0.73 | 31.8 | 134.6 | 4.2 |
| Raider | 2 | 4.76 x 7.66 | 1.61 | 35.6 | 67.4 | 1.9 |

The ratio in the last column is a fleet-consistency figure, not physics. Radiator slabs were found on any orientation by `flat.py` (principal axes of each shell). **Correction:** my first search looked only for slabs square to the axes and so missed the Settler's four diagonal radiators (22 x 12.78 x 0.29 m each, between the tanks); it gave 48.8 m2, which was the four small tank-tip panels. The figure above is the right one, and no hull's radiators are out of family. The Settler's four bells stand at x, y = +/-4.02 m, a pitch of 8.04 m against an 8.33 m exit diameter: neighbouring bells interpenetrate by 0.29 m.

SeatShip bell: throat z = 12.095 m, r = 0.756 m; exit z = 15.0 m, inner r = 1.686 m, outer r about 1.94 m (a 0.26 m lip). `Exhaust.glb` is derived from these figures.

Other segment counts: SeatShip tanks 12; Settler landers 12, tanks 16, drum 32; Trader spheres 24; SurveyShip dish 32.

## 3. Hull by hull

**SeatShip (10.0 x 14.8 x 30.0, 2,812 vertices, 53 shells).** Main hull: one 76-triangle loft, 5.25 x 3.88 x 25.9 (299 m2 of `hull`). Canopy `glass`: 3.06 wide x 2.28 high x 9.25 long (31% of the ship's length), 65.8 m2. Two tanks 2.66 x 2.68 x 7.25, 308 triangles each (more than the hull). Two radiators, each 0.33 thick x 4.23 x 5.42. Ventral docking collar: block 3.7 x 1.66 x 3.72 with a ring 4.12 across. Lamps 0.26 x 0.64 x 1.52. `accent` fairings 13.1 long on each side.

**SurveyShip (41.4 x 21.0 x 45.0, 4,200 vertices, 96 shells).** Dish 19.9 across (636 triangles, `hull` face, `panel` back). Body 7.05 x 6.79 x 23.8 in 60 triangles. Canopy `glass` 4.19 x 2.57 x 8.12 (81 m2). Two radiators 0.31 x 5.84 x 9.58. Booms 15 long to sensor heads at x = +/-20.7. Lamps 0.31 x 1.28 x 3.06 (10 m2 each). Dish feed struts 0.16 wide; probe mast 0.56 wide.

**GuardShip (28.8 x 23.0 x 60.0, 4,976 vertices, 112 shells).** Bridge `glass` 6.86 x 2.97 x 9.94 (142.8 m2, the largest window in the fleet). Lamps 0.41 x 1.34 x 4.06 (14 m2 each). Four radiators 0.31 x 4.85 x 6.0. Flank pods 5.15 x 3.26 x 6.94 with 0.66 m bevels. Two roof gun mounts and one keel mount.

**Freighter (38.0 x 10.78 x 110.0, 9,496 vertices, 328 shells).** Twelve containers in twelve slots (the README says ten in twelve), each one 44-triangle box 10.62 x 9.94 x 12.25 with a 0.67 m bevel, pitch 13.6 (pairs at z = -34, -20.4, -6.8, 6.8, 20.4, 34), each with a louvred door slab 9.46 x 7.45 x 0.55 on its outboard face and separate corner fittings; two are `accent` (at x -8.5, z -6.8 and x +8.5, z +20.4). Cab 10.0 x 7.2 x 11.7 (a 76-triangle loft). Engine block 12.8 x 10.6 x 10.1. Two radiators 11.99 x 0.53 thick x 9.38, horizontal, aft (z 46.6).

**Settler (35.4 x 35.4 x 120.0, 10,744 vertices, 192 shells).** Drum 30.3 across. Nose: plates 14.1 across (z -60.0 to -59.3) and 20.7 across (z -57 to -56); four landers 8.5 across x 13.5 long at x, y = +/-6.4, wide end forward (z -52.5 to -39). Tail: thrust plate 23.4 across (z 46.6 to 48.4); four bells. Four tanks 11.7 across x 21.4. Four radiators 22 x 12.78 x 0.29 on the diagonals between the tanks (centres x, y = +/-8.9, z 26), and four small panels 0.44 x 3.3 x 3.69 at the tanks' outer sides. `lamp` area 190 m2 in two window bands round the drum, which the game shows as rows of lit panes between dark straps. No `glass`.

**Trader (30.0 x 21.98 x 80.0, 7,610 vertices, 166 shells).** Three spheres 20.86 x 20.09 x 22.07, 576 triangles each, centres at y = +1.44, z = -18, +5, +28; the middle one `accent`. Bells at x = +/-2.57, y = -4.8 (the thrust line runs 6.2 m below the spheres' centres). Cab `glass` 28.9 m2. Two radiators 8.91 x 0.3 x 7.55, horizontal, aft.

**Raider (34.8 x 18.0 x 50.0, 3,312 vertices, 67 shells).** Two prongs 5.17 x 4.17 x 38.33, a 76-triangle loft each (same loft primitive as the SeatShip's hull, a different profile). Pod 9.04 x 6.72 x 26 in 60 triangles, mostly `panel`. Canopy `glass` 4.05 x 2.54 x 8.19 (68.5 m2), off centre (x -1.65 to +2.40). One nacelle `accent` (121.6 m2), the other `panel` (140.3 m2). Lamp rings 9.5 m2 each. Two radiators 0.31 x 4.39 x 7.68. `hull` material: 67 m2 in all.

## 4. On screen (from `Metrics/ApparentSizes.csv`)

| Frame | Seat | Survey | Guard | Settler | Freighter | Trader | Raider |
|---|---|---|---|---|---|---|---|
| `p-full` (phone, full station) | 11.5 x 26.7 | 44 x 27.5 | 52 x 28.5 | 95 x 43 | 92 x 26 | 65 x 28 | - |
| `p-dock-close` (phone, Dock shot) | 16 x 31 | 54 x 34 | 60 x 40 | 99 x 60 | - | 75 x 43 | - |
| `t-full` (tablet, full station) | 26 x 59 | 98 x 61 | 116 x 63 | 213 x 95 | 204 x 57 | 145 x 62 | - |
| `d-dock-close` (desktop, Dock shot) | 108 x 207 | 342 x 215 | 406 x 271 | 634 x 389 | - | 506 x 292 | - |
| `p-siege` (phone) | | | | | | | about 21.7 x 15.5 to 18; axis 4.4 to 7.2 |
| `t-siege` (tablet) | | | | | | | about 44.8 x 33 to 38; axis 9.8 to 15.6 |

Box width x height in pixels. "Axis" is the ship's own length as projected: the raiders are seen almost nose-on.

Arrival: the seat's ship is 790 x 897 px in `t-arrival-02-hollin-020`, 1,692 x 2,341 px in `t-arrival-05-bell-072` (it overflows the frame), 21 x 28 px in `t-arrival-06-behind-078`, 71 x 143 px in `p-arrival-07-side-103`. The wreck's box is 170 to 180 px on the tablet (axis 113 to 126 px), 77 x 78 px on the phone.

## 5. Checks that came back clean, and one that under-reports

- `Metrics/Topology.csv`: all seven hulls have 0 open edges, every shell closed, 0 inside-out shells.
- The docked seat's ship does not intersect Command: its ventral radiator reaches z = 31.0 m and Command's lower face lies 5 m or more clear at that height; the belly collar meets the lock face within 1 cm.
- `Metrics/BackFaces.csv` reports 0 magenta pixels for every hull. A looser threshold on the same frames counts 120 px on `Blender/Parts/Settler/Settler-threerear-backfaces.png` (the bell hub), 10 px on `Blender/Parts/Freighter/Freighter-three-backfaces.png` (under the cab's windscreen) and 1 px on the Trader. The csv's threshold misses dim back faces.
- The wreck's unlit `lamp` faces draw as the lamp's base colour times the light: 1 to 2 amber pixels at the dish feed in `t-arrival-03-wreck-033` and `-035` (tablet).

## 6. Surface area by material (m2, both faces of thin slabs counted)

| Hull | `hull` | `panel` | `glass` | `lamp` | `truss` | `accent` | Total | `accent` share | `hull` share |
|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| SeatShip | 448 | 333 | 66 | 5 | 143 | 194 | 1,188 | 16.3% | 37.7% |
| SurveyShip | 1,300 | 950 | 88 | 29 | 546 | 164 | 3,077 | 5.3% | 42.2% |
| GuardShip | 3,208 | 3,338 | 143 | 28 | 983 | 1,613 | 9,313 | 17.3% | 34.4% |
| Freighter | 7,415 | 6,953 | 68 | 15 | 3,988 | 1,365 | 19,805 | 6.9% | 37.4% |
| Settler | 13,244 | 11,192 | 0 | 190 | 4,365 | 427 | 29,418 | 1.5% | 45.0% |
| Trader | 3,559 | 4,061 | 29 | 24 | 2,058 | 1,465 | 11,196 | 13.1% | 31.8% |
| Raider | 67 | 1,789 | 69 | 19 | 1,312 | 308 | 3,564 | 8.6% | 1.9% |

Every hull wears `accent`, the hostile included (308 m2, more than the seat's own ship's 194 m2). The Raider is the only dark hull: 1.9% of its surface is the pale `hull` material, against 32 to 45% on the other six.

## 7. My pictures

Blender frames (`Evidence/Tools/Shoot3D.py`), with the scale each run printed:

| File | Mode | Camera | Width (m) | m/px |
|---|---|---|---:|---:|
| `SeatShip-rear-clay-w12.png` | clay | rear view | 12 | 0.0120 |
| `SeatShip-canopy-nose-clay.png` | clay | az 120, el 22, target 0,1,-6, 1100 x 700 | 20 | 0.0182 |
| `Freighter-cab-star.png` | star | az 135, el 14, target 0,0,-48, 1000 x 700 | 26 | 0.0260 |
| `Raider-as-sieged-star.png`, `Raider-as-sieged-black.png` | star, black | az 180, el 16, 800 x 500 | 44 | 0.0550 |

`Raider-as-sieged-black-at-22px-and-45px.png` is the black frame reduced so the ship's 30 m span is 22 px and 45 px, each also enlarged five times.

Crops of the review's frames (left, top to right, bottom, in the source frame's pixels):

| File | Source | Box |
|---|---|---|
| `p-full-ships-native.png`, `-x4` | `Preview/Gameplay/p-full.png` | 250,320 to 610,420 |
| `p-dock-close-ships-native.png`, `-x5` | `p-dock-close.png` | 525,330 to 765,450 |
| `t-dock-close-ships-native.png` | `t-dock-close.png` | 780,680 to 1740,1140 |
| `d-dock-close-seat-survey-native.png`, `-x2` | `d-dock-close.png` | 1560,790 to 2120,1130 |
| `d-dock-close-guard-native.png` | `d-dock-close.png` | 960,1070 to 1420,1400 |
| `d-dock-close-trader-native.png` | `d-dock-close.png` | 1290,890 to 1850,1230 |
| `d-dock-close-settler-native.png` | `d-dock-close.png` | 1750,700 to 2430,1140 |
| `d-dock-close-overview-half.png` | `d-dock-close.png` halved | 300,150 to 1400,800 of the half |
| `d-full-dock-close-freighter-native.png` | `d-full-dock-close.png` | 975,1025 to 1505,1270 |
| `t-full-dock-close-ships-native.png` | `t-full-dock-close.png` | 790,640 to 1700,1080 |
| `p-siege-station-area-native.png` | `p-siege.png` | 0,60 to 780,700 |
| `p-siege-raiders-x8-and-native.png`, `t-siege-raiders-x5-and-native.png` | `p-siege.png`, `t-siege.png` | each raider's box plus 12 px |
| `SeatShip-at-home-gameplay-crops.png`, `-x3` | `t-dock-rest`, `d-full-dock-close`, `d-full`, `t-full-dock-close` | the ship's box plus 40 px |
| `InGame-Unlabeled-Phone-FullStation.png`, `InGame-Unlabeled-Tablet-FullStation.png` | `p-full` and `p-siege`; `t-full` and `t-siege` | each hull's box plus 4 px |
| `t-arrival-02-hollin-020-half.png`; `-seatship-native.png` | `Preview/Arrival/t-arrival-02-hollin-020.png` | whole frame halved; 600,500 to 1460,1450 |
| `t-arrival-05-bell-072-half.png` | `t-arrival-05-bell-072.png` | whole frame halved |
| `t-arrival-03-wreck-033-half.png`; `t-arrival-03-wreck-031-033-035-native.png`, `-x3` | `t-arrival-03-wreck-031/033/035.png` | whole frame halved; the wreck's box plus 30 px, 240 px square |
| `t-arrival-06-behind-078-seatship-native.png`, `-x4` | `t-arrival-06-behind-078.png` | 263,245 to 404,393 |
| `p-arrival-07-side-103-seatship-native.png` | `p-arrival-07-side-103.png` | 190,600 to 690,1000 |
| `p-motion-turnover-00-02-04-05-seatship-native.png` | `Preview/Motion/p-motion-turnover-00/02/04/05.png` | 300,640 to 700,1000 each |
| `Settler-threerear-backfaces-hub-native.png`, `-x4` | `Blender/Parts/Settler/Settler-threerear-backfaces.png` | 60,440 to 260,640 |
| `Freighter-three-backfaces-cab-native.png`, `-x4` | `Blender/Parts/Freighter/Freighter-three-backfaces.png` | 560,420 to 720,560 |

Enlargements are nearest-neighbour; the native crop is kept beside each.

## 8. The siege camera, derived

In `p-siege` the station's parts are drawn at about 3.3 px/m (Keel 44 m in 143 px; CommandCore 36 m in 126 px) and the raiders at 0.62 px/m (34.8 m in 21.7 px). With the raiders 3,000 m beyond the axis, the camera is about 695 m from the axis and 3,695 m from the raiders. At a stand-off of 1,500 m the raiders would be drawn at about 1.05 px/m. With a full station the camera stands further back (about 2,600 m, from the 0.89 px/m of `p-full`), and the raiders would shrink to about 0.41 px/m, 14 px across on the phone: derived, not seen, since no frame shows a siege of the full station.

## 9. Challenge round: pictures and figures added after the report was filed

| File | Source | Box, or camera |
|---|---|---|
| `Challenge-arrival-06-07-09-10-seatship-native.png` | A `t-arrival-07-side-096`; B `-099`; C `-107`; D `t-arrival-06-behind-090`; E `-095`; F `t-arrival-10-up-7000`; G `p-arrival-10-up-7000` (and enlarged three times); H `t-arrival-09-control-124` | A 1523,798 to 1908,1012; B 1300,760 to 1688,1050; C 1158,689 to 1472,1122; D 283,252 to 429,436; E 300,201 to 556,551; F 1154,309 to 1441,752; G 424,469 to 577,662; H 1173,442 to 1386,861 |
| `Challenge-t-arrival-08-upbell-109-bell-native.png` | `t-arrival-08-upbell-109` | 880,380 to 1680,1180 |
| `Challenge-t-arrival-05-bell-075-bell-native.png` | `t-arrival-05-bell-075` | 900,540 to 1700,1340 |
| `Challenge-wreck-031-033-035-x2-and-amber-x6.png` | `t-arrival-03-wreck-031/033/035` | the wreck's box plus 10 px, enlarged twice; beside each, 48 px round the amber pixels enlarged six times |
| `Challenge-Raider-yaw35-star.png`, `-black.png` (Blender) | `Shoot3D.py --part Raider --az 145 --el 16 --px 800x500 --width 64` | 0.080 m/px |
| `Challenge-Raider-phone-sizes-noseon-vs-yaw35.png` (Blender, reduced) | the two frames above and `Raider-as-sieged-star/-black.png` | reduced to 0.62, 1.05 and 1.64 px/m (the phone at 3,000, 1,500 and 700 m), each also enlarged four times |

Figures:
- Amber pixels on the wreck at Agent 6's threshold (R >= 200, G >= 150, R - B >= 60): 8, 15 and 13 in `t-arrival-03-wreck-031`, `-033`, `-035`; 3 in `p-arrival-03-wreck-033`; median (234,196,141). My report's "one or two" used a narrower colour match and is superseded.
- CommandCore's box in `p-full` and `t-full`: lit lamp faces median (241,211,162); sunlit cream wall median (203,192,174). GuardShip's accent band in `d-dock-close-guard-native.png`: brightest quarter of its pixels median (127,150,158), beside cream at (201,190,171).
- Lights: `SeatShip.glb` has four point lights, all at z = -6.0 m (x = +/-3.58, y = 0.4 and x = +/-2.85, y = 1.22). `Raider.glb` has eight, all at z = 9.3 m, four round each nacelle.
- Raiders on the tablet: station 7.18 px/m and raiders 1.29 px/m in `t-siege`, so the camera is about 655 m from the axis; at 700 m off a raider would span about 121 px (112 to 130 px for 800 to 600 m). On the phone: 57 px (53 to 62 px).
- Settler against a Survey ship on the next arm: dish radius 9.95 m plus the Settler's tank reach 16.75 m is 26.7 m against 24 m between arms: 2.7 m of overlap.

## 10. Second challenge (on Agent 1): block-outs, reductions and figures

**Tools.** `Scripts/blockout.py seat|guard|raider OUT.png` (Blender 5.3.1 as a Python module, Cycles, orthographic). It reads the shipped `.glb` files shell by shell and draws proposals from plain primitives beside them. It writes pictures only: no `.glb`, nothing outside the review folder. Plain diffuse (no gloss), one hard star, 2% sky. Colours are the sunlit values of section 9 used as paint (`truss` 150,148,144 is not measured: the file's colour 0.352 scaled as the others), so **tone is approximate and outline is exact**. `Scripts/blockout_reduce.py` reduces a frame with a box filter and enlarges it with nearest pixels. Three Blender frames were made for this challenge (the limit was four).

| Picture | Kind | Made by | Scale |
|---|---|---|---|
| `Challenge2-SeatShip-today-A1-signed-blockout.png` | Blender block-out | `blockout.py seat` | 30 px/m (the hull is 900 px) |
| `Challenge2-SeatShip-today-A1-signed-at-23px-and-45px.png` | Blender, reduced | the roof views above | 23 px and 45 px long, on black and on an even wall of (203,192,174) |
| `Challenge2-GuardShip-today-A1-signed-blockout.png` | Blender block-out | `blockout.py guard` | 12 px/m |
| `Challenge2-GuardShip-today-A1-signed-at-46px-and-92px.png` | Blender, reduced | the roof views above | 46 px and 92 px long |
| `Challenge2-Raider-today-A1-signed-noseon.png` | Blender block-out | `blockout.py raider` | 16 px/m, nose-on from 16 degrees above, star over the camera's left shoulder |
| `Challenge2-Raider-today-A1-signed-at-22px-45px-57px.png` | Blender, reduced | the frame above | 0.62, 1.29 and 1.64 px/m |

**What each block-out draws.**
- Seat, "A1-03 as read": bow plate and crew drum 5.0 m across and 5.0 m long (A1 gives one figure, "about 5 m"), 24 sides, a 2 m window band; 12-sided body 3.88 m with 0.25 m reveals at z = -9.45, -4.7, +0.3, +5.3; a 0.6 m trench; tanks where they are with `accent` on the last 0.9 m of each end; everything aft of z = +5 as shipped.
- Seat, "signed": boom 0.3 m (z -15 to -13) with a 0.6 m head; bow plate 3.0 m; crew drum 3.4 x 5.0 m (z -12.7 to -7.7) with a 1.8 m window band; neck 2.2 m (z -7.45 to -5.25); 12-sided body 3.88 m (z -5.0 to +8.75); reveals at the three joints; lamp trough 1.2 x 6 m; the shipped tanks moved 3.5 m aft (z +1.4 to +8.65) and painted `accent`; everything aft of z = +5 as shipped.
- Guard, "A1-11 as read": the loft's stations at z = -27 and -17 widened to the mid-body's 24.0 x 12.26 m, the front at z = -26, a 0.8 m mast to z = -30; prow-only shells (spike, cheeks, visor) removed.
- Guard, "signed": the loft's tip station moved from z = -27 (5.06 x 2.82 m) to z = -23 (9.86 x 5.3 m by the loft's own taper); cheeks drawn back with it; visor `glass` painted `panel`; the shipped 9 m spike kept.
- Raider, "A1-09": `accent` to `truss`, `lamp` and `hull` to `panel`. "Signed": the same, the shipped `hull` box kept, and the nacelles' front caps and the pod's front facets painted `hull`.

**Figures.**
- GuardShip's hull is one 76-triangle loft: stations z = -27 (5.06 x 2.82 m), -17 (17.08 x 9.0), 0 and +19 (24.0 x 12.26), +25 (17.04 x 9.14). A `truss` spike 1.36 x 1.42 x 9.0 m already runs from z = -30 to -21. SeatShip's loft: z = -15 (0.8 x 0.64), -10 (3.28 x 2.26), -4 (4.96 x 3.3), +6 (5.24 x 3.88), +10.9 (3.98 x 3.1).
- Seat's roof outline (alpha of the block-out frame, 30 px/m): mean width by thirds from nose to tail: today 3.35, 8.78, 4.37 m; A1 as read 4.45, 7.36, 3.25 m; signed 2.43, 5.65, 5.03 m. Area of the fore half over the aft half: today 0.77, A1 as read 0.96, signed 0.50.
- Raider reduced to 22 px (luma of 255; a ship pixel is one over 12): brightest pixel today 123, A1 124, signed 163; median 62, 58, 66; pixels over 110: 8, 6, 14. At 45 px: brightest 155, 136, 172; over 110: 83, 68, 111. At 57 px: 158, 137, 177; 160, 135, 203.
- Block-out vertex counts: SeatShip today 2,812; the shells kept (aft, tanks, collar, radiators) 1,760, so today's forward shells are 1,052; drawn new for "signed" 664, for "A1 as read" 768. Neither has hatches, thruster blocks, pane geometry or bevels.
- Rim error r(1 - cos(pi/N)) at r = 1.94 m and 147 px/m (A1's figure for shot 5): 16 sides 5.5 px, 48 sides 0.61 px, 64 sides 0.34 px; chord 111, 37 and 28 px. Tank end at r = 1.33 m stays inside half a pixel below 44 px/m at 24 sides and below 78 px/m at 32.
- Size settings: the 27 files hold 94,972 vertices and 361,704 indices (3.81 indices a vertex). At 52 bytes a vertex and 4 an index that is 6,385,360 of `MODEL_BUDGET_BYTES` = 6,500,000 (`NeuronClient/GltfModel.h:56`): 114,640 bytes free, about 1,700 vertices with their indices. Agent 1 measured 113,328 bytes free.
- Command's wall behind the docked ship (ray casts on `CommandCore.glb`, x = 0 and 1.5): the lock's boss stands at z = 35.26 to 35.9 for y = 11 to 17 and the wall falls back to z = 25.4 or less below y = 9.8 and to 26.3 at y = 20; this agrees with section 6.
- A1-01 at 64 sides, counted part by part with hard edges (my estimate, runtime vertices): bell 304 to 1,216 (+912); lip band 384; three hoops of three faces 1,152; manifold ring at 32 sides 256; six 8-sided struts 200; two feed lines 160; two tanks 312 to 832 at 32 sides (+1,040); less 400 for the ten blocks and the ring removed: about +3,700. At 48 sides the bell is +608 and the hoops 864: about +3,100.
- Raider's pale faces in the block-out: `hull` 121.1 m2 of 3,564 m2 (3.4%), of which 67.1 m2 is the box the shipped file already has.
- The even backdrops of the seat and guard reductions (black, and one cream) are two limits. Command's real wall behind the lock is banded with windows and `panel`, so how any of the three hulls reads on it is unverified until the game draws it.
