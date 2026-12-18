# Agent 5 measurements: the long tables

Everything here was computed by me from the `.glb` files (read only, through `Tools/StationModels/GltfModel.py`), from the draw lists beside the review's software-preview frames, or from the pixels of those frames. Nothing is a device measurement. Colours are sRGB of 255 unless a line says linear.

The scripts are beside this file (`PaletteSeparation.py`, `UvUse.py`, `PartPixelStats.py`; `SCRATCH/` in them was my scratch folder) and `RootCause/Render-switches.diff` is the whole difference between my scratch renderer and `Tools/ScreenPreview/Render.py`.

## 1. The constants the frames were drawn with (from `p-start.json`)

| Term | Linear value |
|---|---|
| Star colour | (1, 0.911, 0.787) |
| Ambient | (0.0027, 0.0027, 0.0031); 0 in the founding and arrival scenes |
| Ice fill colour | (0.182, 0.158, 0.127), weight `saturate(0.274 + 0.507 c + 0.219 c^2)`, c the cosine to straight down |
| `hull` | (0.69, 0.671, 0.623) |
| `panel` | (0.077, 0.086, 0.099) |
| `glass` | (0.028, 0.057, 0.091) |
| `lamp` | (0.88, 0.652, 0.363) |
| `truss` | (0.352, 0.353, 0.35); 0.333 in the four parts whose truss is textured |
| `accent` | (0.25, 0.39, 0.51) |
| Shield glow | (0, 1, 0.835) times a rest brightness of 0.003 (level 1) to 0.005 (level 5) |

## 2. The three images

| Image | Size | What it carries | Measured |
|---|---|---|---|
| `Cladding` (base colour) | 2,048 x 2,048 | A 4 x 4 atlas of flat vector decals: tile 0 blank; access line; thermal grille; window strips (tiles 3 and 15); blue radiator (4); caution panel (5); "VZ // CRADLE / ORBITAL" (6); hatch (7); shutters (8); cargo (9); air lock (10); panel (11); line (12); blue glazing with mullions (13); pipes (14) | Blank tile 0.94 of white; median texel luminance 0.54. No wear, no grime, no occlusion, no value variation inside a tile |
| `Relief` (normal map) | 2,048 x 2,048 | Bevels around the same decals | 70.4% of texels flat (tilt under 0.5 degrees); 95th percentile tilt 26.9 degrees; most 58 |
| `Interiors` (emission) | 1,024 x 1,024 | Window interiors in tiles 3 and 15 (three of four windows lit, at varied brightness) and indicator dots | 4.09% of texels are not black; in tile 13 (the glazing) 0.7%. Factor (0.97, 0.65, 0.36) |

Pictures: `Images/BaseColour-Cladding-2048-shown-at-1024.png`, `Images/Normal-Relief-2048-shown-at-1024.png`, `Images/Emission-Interiors-1024-native.png`, `Images/Emission-Interiors-lit-tiles-2x.png`.

## 3. Where the surfaces sit in the atlas (area-weighted, all 25 lit parts; full table in `UvUse.json`)

| Measure | `hull` | `panel` |
|---|---:|---:|
| Share of surface area mapped into the blank tile 0 | 76.7% | 75.6% |
| Median texel density of those faces | 1.8 texels a metre | 1.8 texels a metre |
| Share of area that lands on relief (normal tilt over 2 degrees) | under 1.9% | 14.9% |
| Share of the area of the seven emissive-panel parts that emits | - | 1.8% |

- `SeatShip`: 92.9% of its hull area is in the blank tile; 38% of its panel area is on relief.
- `Keel`: 54% of its panel area is the radiator tile.
- `glass` on the seven parts that give it the emission image (Freighter, GuardShip, HabitatRing, Raider, SeatShip, SurveyShip, Trader): every glass UV lies in tile 13, where the emission image is black. Measured emitting share 0.0. Their lit glass is the shader's flat `lamp x 0.55`.
- `truss` is textured in four parts only (ArrayMast, DepotTank, GuardShip, Settler) and maps to one blank point, so those four draw truss 5% darker than the other parts.
- `hull` of LabBoom and `panel` of ArrayMast carry no texture.
- The files' unread factors (metallic / roughness): hull 0.22 / 0.36, panel 0.55 / 0.41, glass 0.31 / 0.13, truss 0.79 / 0.325, accent 0.34 / 0.33.

## 4. The palette as the game lights it (computed from section 1; blank texel)

| Surface | `hull` | `panel` | `truss` | `accent` |
|---|---|---|---|---|
| Side face square to the star | (215, 204, 185), L* 82.5 | (78, 79, 78), L* 33.4 | (164, 157, 146), L* 65.1 | (140, 164, 174), L* 66.0 |
| Side face in shadow (ice fill 27%) | (52, 48, 41) | (12, 12, 12) | (37, 34, 30) | (30, 36, 38) |
| Shadowed face tilted 45 degrees up | (15, 14, 12) | (2, 2, 2) | - | - |
| Shadowed face looking up (ambient only) | (6, 6, 6) | (1, 1, 1) | - | - |

| Pair | CIEDE2000, sunlit | Luminance ratio, sunlit | CIEDE2000, shadow side |
|---|---:|---:|---:|
| hull / panel | 45.4 | 7.9 : 1 | - |
| hull / truss | 13.3 | 1.8 : 1 | 4.5 |
| hull / accent | 21.1 | - | - |
| truss / accent | 14.4 | 1.0 : 1 | 6.0 |

- Sun to shadow on a side face: about 20 to 1. Under the star alone nothing clips: `hull` clips only where the light sum reaches 1.54.
- Lamps: lit `lamp` face (241, 211, 162). An unlit `lamp` face square to the star (246, 207, 148). Lit `glass` (185, 161, 123). Emission at its brightest texel (252, 211, 162); mean lit window texel (111, 87, 57); at the recovering share 0.25 the mean window texel is (56, 43, 26) and a lamp face on shadowed panel (130, 113, 86).
- The candidate of RC09 (truss (0.24, 0.245, 0.25), accent (0.10, 0.34, 0.64)): sunlit CIEDE2000 hull / truss 21.4, truss / accent 22.9, hull / accent 31.9; shadow side hull / truss 6.8, truss / accent 10.7.

## 5. `p-start` by material (Software preview, phone; exact, from the renderer's own buffers; 53,078 station pixels)

| Material | Share of station pixels | Mean, sunlit | Mean, in shadow |
|---|---:|---|---|
| `hull` | 29.6% | (164, 155, 139) | (50, 46, 40) |
| `panel` | 49.3% | (42, 43, 43) | (9, 9, 8) |
| `truss` | 14.9% | (127, 122, 113) | (36, 34, 31) |
| `accent` | 5.5% | (102, 121, 128) | (29, 35, 36) |
| `lamp` | 0.8% | - | - |

74.9% of station pixels are sunlit. 13.9% have their brightest channel under 16 and 7.6% under 8; none reaches 250. Shadowed pixels by facing: up (10, 10, 9), sideways (25, 24, 22), down (70, 66, 59). The 99th percentile of luminance is 0.59.

Per part and per frame (approximate instance mask; instance level only): `PartPixelStats.txt`. Columns: part, instances, pixels, mean colour, share under 16, share under 32, share at 250 or over.

## 6. The engine's hot face

The shader's HOT branch returns `starColour x GreyBody(CORE_KELVIN x lamp)`, one value for the whole part, added to what is behind it and clipped by the back buffer.

| Core temperature | Display colour of the grey body alone |
|---|---|
| under about 850 K | black |
| 1,000 K | (25, 4, 0) |
| 1,189 K | (174, 74, 8) |
| 1,250 K | (255, 124, 23) |
| 1,438 K | (255, 255, 130) |
| 1,500 K | (255, 255, 195) |
| about 1,600 K and over (lamp share about 0.59) | (255, 255, 255) |
| 2,700 K | 27,963 / 15,439 / 5,229 times white before the clip |

The arrival raises the core about 83 K a second, so the colour passes from first red to clipped white in about 9 seconds and holds white for the rest of the burn.

Measured in the frames (Software preview, tablet, `Preview/Arrival/t-arrival-05-bell-*`, throat box 220 x 215 px):

| Frame | Core | Disc centre | Colours in the centre 60 x 60 px | Bell wall beside the disc, darkest to brightest |
|---|---|---|---:|---|
| 066 | 940 K | (152, 145, 135): the sunlit `truss` throat face | 1 | (23, 21, 18) to (143, 138, 128) |
| 069 | 1,189 K | (223, 161, 136) | 1 | unchanged |
| 072 | 1,438 K | (255, 255, 182) | 1 | unchanged |
| 075 | 1,687 K | (255, 255, 255) | 1 | unchanged, to the level |

Phone, `Preview/Motion/p-motion-bell-00` to `-03` (70.0 to 70.3 s): the disc is (255, 200, 139), (255, 206, 139), (255, 213, 140), (255, 221, 141), one colour in each frame over about 7,660 px. Crop: `p-motion-bell-00-03-throat-2x.png`.

Shot 6 at 90 s (`t-arrival-06-behind-090`, full burn, seen from behind Command): 63 clipped white pixels inside a grey cup. Crops: `t-arrival-06-behind-090-ship-native.png`, `-4x.png`.

## 7. The Shield

- `t-full-shield` (Software preview, tablet, level 5): the rim band averages green 13 against a sky of 6, over about 30 px; single pixels exceed the sky by at most 24 levels; face-on the glow is at the edge of measurement (2.5 of 255 by design).
- Coils: 3.3 px wide on the tablet and 1.4 to 1.6 px on the phone, of `panel` colour against a black sky.
- Drift: `p-motion-shield-00` against `-01` (1.5 s apart, phone): 4,060 of 1,316,640 pixels change by 4 levels or more, 387 by 8 or more, the most 14.
- Strike at its first instant (`p-siege`, `t-siege`): 221 px (phone) and 1,188 px (tablet) are clipped to one teal, (0 to 3, 255, 213 to 229). The strike was on the far wall and shows through the collar cage.

## 8. Lamp pools (analytic, from the shader's law; no picture, no device)

A lamp of I candela gives `I x 5.3233e-4 / d^2` of the star, coloured (1, 0.67, 0.26). The radius at which a lamp equals the ice fill on a shadowed side face of `hull`:

| Part | Brightest lamp | Radius |
|---|---:|---:|
| SeatShip | 153 cd | 1.2 m |
| Keel | 1,668 cd | 4.1 m |
| HabitatRing | 2,617 cd | 5.1 m |
| CommandDeck | 3,151 cd | 5.6 m |
| Settler | 3,994 cd | 6.4 m |
| CommandCore | 4,775 cd | 7.0 m |

The red channel clips on shadowed hull inside 0.23 to 1.29 m. On the tablet's start station (about 7.3 px a metre) the pools are 18 to 100 px wide; on the full station (about 1.7 px a metre) 4 to 24 px.

## 9. Sizes on screen used in the report

- Arrival shot 2: SeatShip about 790 px for 30 m on the tablet, 26 px a metre.
- Arrival shots 5 and 8: the bell from 30 m through a 20 degree lens: about 161 px a metre on the tablet, 189 on the desktop.
- Arrival shot 6: the throat 1 to 10 px; the Command roof about 28 px a metre.
