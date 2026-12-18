# Agent 5, challenge round: measurements behind `Challenge/Agent-5-on-Agent-6.md`

All frames are **Software preview**. Nothing is a device measurement. Colours are sRGB of 255.

## 1. The engine's face and the bell wall (review frames, tablet unless marked)

Core temperature from each frame's draw list (lamp share x 2,700 K): 608 K at 62 s, 940 at 66, 1,189 at 69, 1,438 at 72, 1,687 at 75, 1,936 at 78, 2,700 from 90 to 96, 2,551 at 99, 2,385 at 101, 2,219 at 103, 2,053 at 105, 1,887 at 107, 1,721 at 109, 1,472 at 112, 1,306 at 114. That is 83 K a second up and 83 K a second down.

| Frame | Core | Disc | Disc centre | Colours in centre 41 x 41 px | Wall ring 1.05 to 1.5 disc radii, median | 1.5 to 2.2 radii | 2.2 to 2.8 radii |
|---|---|---|---|---:|---|---|---|
| `t-arrival-05-bell-072` (shot 5, sunlit) | 1,438 K | 36,644 px, 216 across | (255, 255, 182) | 1 | (93, 88, 81) | (126, 121, 112) | (142, 136, 127) |
| `t-arrival-05-bell-075` | 1,687 K | 36,644 px | (255, 255, 255) | 1 | (93, 88, 81) | (126, 121, 112) | (142, 136, 127) |
| `t-arrival-08-upbell-109` (shot 8, in shade) | 1,721 K | 36,631 px, 216 across | (255, 255, 255) | 1 | (47, 44, 39) | (47, 44, 39) | (48, 44, 39) |
| `p-arrival-08-upbell-112` (phone) | 1,472 K | 7,659 px, 98 across | (255, 255, 172) | 1 | (47, 44, 39) | (47, 44, 39) | (48, 44, 39) |
| `t-arrival-08-upbell-114` | 1,306 K | 36,631 px | (255, 196, 74) | 1 | (47, 44, 39) | (47, 44, 39) | (48, 44, 39) |

The disc is 0.84% of the tablet frame. Film seconds, from the 83 K a second: shot 5 (64 to 76 s): no visible glow to about 67 s, one flat colour from red to yellow for about 7 s, clipped white for the last 2 s. Shot 8 (108 to 120.2 s): white for 2.5 s, one flat colour for about 7.5 s, dark for the last 2 s. Of 24.2 s at 216 px: 4.5 s white, 14.5 s one colour that is not white, about 5 s dark.

Shot 6 (`t-arrival-06-behind-078`, `-090`, `-095`): the face is the only blob in the upper frame whose three channels all reach 200: 4 px, 63 px, 154 px. No star reaches it.

The shader's own grey body (`GreyBody`, times the star's colour), as multiples of a white face under the star: 1,189 K (0.42, 0.07, 0.00); 1,306 K (2.49, 0.50, 0.03); 1,472 K (19.1, 4.8, 0.4); 1,721 K (194, 62, 7.7); 2,700 K (27,963, 15,439, 5,229). A wall of `truss` albedo 0.35 that sees the face as 5% of its hemisphere (my assumption) would return, alone: (21, 4, 0) at 1,189 K; (59, 23, 1) at 1,306 K; (156, 82, 19) at 1,472 K; clipped (255, 255, 103) at 1,721 K.

Crop: `t-arrival-08-upbell-109-114-bell-native.png` (box (950, 523, 1610, 1183) of each frame, native pixels).

## 2. Lamp faces: today and under each fix (computed from `MeshPS.hlsl:357-386` and the palette)

| Lamp share | Face | Today | A6-02's line | A5-07's dark texel (0.08) |
|---|---|---|---|---|
| 1 | sun or shade | (241, 211, 162) | (241, 211, 162) | (241, 211, 162) |
| 0.25 | sun | (245, 208, 152) | (177, 155, 121) | (143, 124, 93) |
| 0.25 | shade | (138, 119, 89) | (132, 115, 87) | (130, 113, 85) |
| 0 | sun | (247, 207, 149) | (80, 81, 81) | (77, 63, 43) |
| 0 | shade | (61, 48, 31) | (13, 13, 12) | (12, 8, 4) |

Lamp-coloured pixels by Agent 6's own test (R >= 200, G >= 150, R - B >= 60) in the box (600, 300, 1900, 1400) of the tablet frames: `t-start` (lit) 1,797, median (241, 211, 162); `t-recovering` (share 0.25) 1,631, median (212, 177, 121); `t-founding-dark` (share 0) 1,221, median (240, 201, 144); `t-lost` (shares 0 and 1) 2,705, median (241, 211, 162).

## 3. The Shield at rest (phone, `p-full-shield` minus `p-full`, green channel, pixels darker than 40 in `p-full`, waist rows y 297 to 530)

The glow is exactly zero left of x = 282 and right of x = 503: the shell is about 220 px wide inside a part box of 291 px (255 to 546).

| Where | Today (level 5, 0.005) | x 3, arithmetic between the two frames, not drawn | x 7 (frame RC11, 0.035) |
|---|---|---|---|
| Face of the shell (x 333 to 465) | median +2, mean +3.4, 95th +6 | median +5, mean +6.9, 95th +15 | median +12, mean +14.1, 95th +32 |
| Limb, left (x 285 to 297) | median +5, mean +5.7, 95th +15 | median +13, mean +14.5, 95th +38 | median +28, mean +32.2, 95th +85 |
| Limb, right (x 489 to 501) | median +6, mean +10.4, 95th +16 | median +16, mean +20.9, 95th +42 | median +34, mean +41.8, 95th +91 |
| Whole part box, dark pixels | median +1.0, mean +2.2 | - | median +7, mean +9.7 |

Sky under the shell (2, 3, 5); with the Shield today (3, 6, 8); at x 7 (3, 18, 18). Away from the waist toward the poles the gain today is +1.

RC11 is the unmodified `Tools/ScreenPreview/Render.py` on a copy of `p-full-shield.json` with `glowColor[3]` 0.005 changed to 0.035 and nothing else; outside the part box no pixel differs from `p-full-shield`. Sheet: `Shield-rest-x1-x3-x7-native.png` (box (236, 100, 566, 730), native pixels).

Strike (`p-motion-struck-00` to `-02`, the strike at (18.1, 154.5, 67.6)): at 0 s 1,413 teal pixels, 293 clipped, 48 px across; at 0.2 s 2,799 teal pixels over 38 x 171 px, none clipped, at most 90 levels of green over red; at 0.4 s 25 pixels, at most 46.

## 4. Why the seat's ship is dark late in the film (`ShadowCause.py`, output in `ShadowCause.txt`)

The preview's own `StarShadowOf` and `StarVisibility` (the game's rule mirrored), run on the ship's vertices in each frame's draw list. The star's map covers 110 x 152 m about the station in every frame.

| Frame | Ship inside the map | Angle of the star from the camera's side of the ship | Of the vertices facing the camera: facing the star | lit after the map | shaded by the map |
|---|---:|---:|---:|---:|---:|
| `t-arrival-02-hollin-020` | 0% | 5 deg | 99% | 99% | 0% |
| `t-arrival-05-bell-072` | 0% | 28 deg | 84% | 84% | 0% |
| `t-arrival-06-behind-090` | 0% | 30 deg | 79% | 79% | 0% |
| `t-arrival-06-behind-095` | 100% | 31 deg | 73% | 0% | 73% |
| `t-arrival-07-side-096` | 100% | 55 deg | 86% | 35% | 51% |
| `t-arrival-07-side-099` | 100% | 60 deg | 80% | 16% | 65% |
| `t-arrival-07-side-103` | 100% | 62 deg | 73% | 2% | 71% |
| `t-arrival-07-side-107` | 100% | 63 deg | 73% | 0% | 73% |
| `t-arrival-08-upbell-109` | 100% | 117 deg | 15% | 0% | 15% |

## 5. Lamp pools (arithmetic; radius where a lamp equals the ice fill on a shadowed side face)

DepotTank, 8 lamps of 954 cd: 3.2 m, 4.8 px wide on the phone's full station and 10.6 px on the tablet's. HabitatRing, 8 of 2,617 cd: 5.3 m, 7.9 px and 17.5 px. Raider, 8 of 344 cd: 1.9 m, 1.7 px wide on the phone's 22 px raider and 3.5 px on the tablet's 45 px raider. SeatShip, 4 of 153 cd: 1.3 m; one of them 3 m from a flank gives hull about 18 of 255, and about 38 at 500 cd.

## 6. What a drag changes (`p-motion-turn-00` against `-01`)

All 14 part matrices differ; the camera's clip matrix and the star's direction are equal. So a drag turns the station under a fixed star and the star's map is remade each frame of it. `MeshPS.hlsl:174-175`: the lamps' cube faces "are the station's axes, which a turn of the station carries with it".
