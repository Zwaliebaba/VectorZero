# Agent 5 on Agent 4: challenge

Scripts, tables and logs: `Evidence/Agent5/Challenge/` (`A5C/`; index in `A5C/Agent4-Measurements.md`). No picture is cited and none was made. Nothing here is a device capture.

| # | Agent 4 | Verdict | My number against theirs | Change and cost I would sign |
|---|---|---|---|---|
| 1 | A4-06: 41,931 triangles buried (34.8%), 21,321 vertices | AGREE WITH CHANGE | 29,516 never seen from outside (24.5%), 16,170 vertices; full station 69,300 of 264,220 against 96,386 | Delete the 29,516 less about 170 flagged; cut, not delete, the other 12,415. Frees 1.19 MB, four times the list. M |
| 2 | A4-05: blank tile | AGREE | Same measure: hull 76.7%, SeatShip hull 92.9%; panel 75.6% mine, 76.3% theirs | Nothing open |
| 3 | A4-01, A4-03: sagitta at most 1 px; bell 48 | AGREE WITH CHANGE | 48: 0.67 px tablet, 0.79 desktop. 64: 0.38, 0.44 | 64 on the bell alone, +444 triangles over 48; the 1 px rule elsewhere |
| 4 | A4-08: depth step 81 mm at 5,200 m | AGREE WITH CHANGE | 86 mm at 5,388 m, 32 mm at 3,285 m; but 3,829 of 3,920 m2 of overlays cannot show | Delete the under faces (free with item 1); device check on 91 m2 |
| 5 | A4-02: throat r 0.45 m, barrel 0.6 m, 37 hexagons with dark gaps | AGREE WITH CHANGE | Throat and barrel agreed; hot face 216 to about 131 px across; gaps unverified | One disc at the barrel's back; hexagons only after a frame |
| 6 | ArrayTip C4 3; ShieldField C4 4, form only | AGREE | ArrayTip's spire 1.12 m: 1.0 px on the phone; its 3 matches my C5 3 | None: nothing from light stops ShieldField's 4 on form |

## 1. Buried triangles

**Method** (`A5C/Visibility.py`, `Refine.py`; no line of `Hidden.py`). Ray casts ask what the lit pass asks (back faces culled, `MeshPipeline.cpp:685`): from 7 points of a triangle, by 282 directions, is it the nearest front-facing surface to a far eye? Hidden ones are asked again from points 0.22 m apart, then by 768 more directions.

**Result** (`A5C/Visibility-refined.csv`), mine against theirs: SeatShip 25.0% (37.2%), Keel 26.2% (38.8%), DockHub 42.6% (51.7%), LabCore 35.3% (48.4%), CommandCore 34.8% (47.4%), Collar 14.0% (18.2%), Settler 24.3% (36.1%); all 27 parts 24.5% (34.8%).

**Why lower.** Their rule calls a triangle buried at 3 of 4 points; mine needs every point hidden. At least 12,415 of their 41,931 show somewhere: deleting those opens holes; they need a cut, which adds vertices. Seven points gave me 30,873; denser points returned 1,260 large faces that show between tiles.

**(a) Assembly.** No state exposes one: parts are rigid, solids always cull back faces, nothing is drawn translucent. The review's own cameras (`A5C/NearPlane.txt`, 38 tablet draw lists) put 0.018% of solid pixels, 336 at most in a frame, on 52 hidden triangles seen through slits. Mating hides 2.6% to 3.3% more (820 of 25,176 at the start, 6,869 of 256,156 on the full station; `A5C/Assembly.txt`). Those stay: they show in other states.

**(b) Shadows.** Star: no hidden triangle is the first surface a ray from outside meets, on either side (the shadow passes cull nothing, line 790): its map does not change. Lamps: on parts alone 14 of 730,587 shaded points would light up, through 13 triangles (`A5C/Lamps.txt`); mated, up to 434 points through 107 (`t-dock-close`; 60 m reach, an upper bound). The full station's blockers are unverified: that run was stopped.

**Bytes.** 1,195,032 bytes freed against the list's 275 KB: "fits several times over" survives, at about four times.

## 2. Blank tile

Nothing open: their `Uv.csv` and my `UvUse.json` give the same hull figures; panel differs by counting method. One definition: area with UVs in atlas tile (0,0) over the material's textured area. My "1.8 texels/m" is the blank faces' UV scale, not a density: quote their 108 texels/m on decals.

## 3. Facet rule

The bell's normals are smooth and the shader has no specular, so the interior shades smooth at any count: the rule over-asks inside, and the silhouette is the only giveaway. At one sample 1 px is right; at four the edge is placed to a quarter pixel, and a wobble of 0.67 to 0.79 px every 41 to 48 px shows on the object that fills shot 5: there it under-asks. 64 buys 0.29 px on the tablet. The disc must take the bell's count and phase: 16 sides against 32 leave a gap of 0.3 to 2.4 px round the hot face.

## 4. Depth

Their numbers hold. Depth is D32_FLOAT, 0 at the near plane, 1 at the far, test LESS: not reversed, the weak way round for a float. Shot 4's draw lists give near 20.0 m, far 20,000 m and the station at 5,388, 4,336 and 3,285 m: steps of 86, 56 and 32 mm. The vertex shader's 32-bit clip z and w add about 0.8 of a step each, so the real limit is nearer twice theirs (unverified).

A device would show less than they fear. 3,829 of the 3,920 m2 are one material over itself, and all 1,117 pairs I sampled read the same texel: whichever face wins, the pixel is the same. What can flicker is 91 m2 of two-material pairs (CommandCore 63 m2): tiles of 1.5 to 2.5 px, panel against hull.

**Capture:** shot 4 at 42, 52 and 62 s, 60 consecutive lossless frames each, CommandCore's box; then again with the near plane at 200 m. Pixels that flip in the first and not the second are depth fight; the rest is one-sample crawl (A5-04). A4-07: Freighter's glass at z = -55.0, `t-dock-freighter`, during a drag.

## 5. Throat

Signed with Agent 4: contour curved over six rings to a throat of r 0.45 m, barrel 0.6 m. Mine to add: one disc at the barrel's back, with its count and phase. At 12 degrees off axis the wall covers 19 px of it: that crescent is the depth cue. It is black unless the barrel wall carries an emission tile, which rides the lamp share that heats the core (`MeshPS.hlsl:393`): no shader change. Cost: the hot face falls to 37% of its area.

Dark gaps I do not sign: unverified, and wrong for a hot body. The hot branch returns one radiance and its vertex has no UV, so a gap is a hole onto an unlit wall: at 2 cm, about 3 px in shots 5 and 8 and under a pixel in shot 6, where it crawls. Exhaust needs neither "rebuild" nor "substantial rework": two constants in `MakeExhaust.py` and a rerun (S). "Rebuild" belongs to SeatShip's bell.

## Unresolved

- Whether the budget is planned on 24.5% deleted or 34.8% "buried".
- Dark gaps in the hot face.
- 48 or 64: it turns on whether four samples land.

## For the lead

- `Hidden.csv`'s `buriedTriangles` is not a deletion list; ShieldCoil is 96, not 720.
- A4-08's severity should rest on 91 m2, not 2,499 m2.
- My own set is not airtight (52 triangles met by a camera): accept removal on an image diff over the capture set and on `Assembly.py lamps`, not on a count.
