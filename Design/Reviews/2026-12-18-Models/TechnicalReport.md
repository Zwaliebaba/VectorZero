# Technical report

Model review of 18 December 2026, revision `34d49ca7`. This report holds the validation output, the budgets, the cost of a frame as counted from the draw lists, the pipeline's limits, and the device checks still owed. The art judgments are in the [executive review](ExecutiveReview.md) and the [scorecard](AssetScorecard.md).

**Revised on 18 December 2026, after the owner said the renderer may be opened.** Sections 1 to 8 describe the game as it is drawn today and stand as written, apart from the marked rows of sections 4, 6 and 7. Section 9 is new: how the lit pass is built, what each renderer change would need and add, and the device checks they owe.

**No figure in this report is a frame time, a memory reading or a battery reading.** No Windows or ARM64 device was attached to the review. Everything below is a count from the files, the code or the draw lists, and is labeled as such.

## 1. Validation

| Check | Result |
|---|---|
| `python3 Tools/StationModels/Check.py` | Exit 0. 27 parts, 94,972 vertices, 120,568 triangles, 6,386,672 bytes as a runtime table, 0 triangles dropped, 85 lights, 63 image slots holding 3 distinct images, 11,797,948 bytes of files. One colour for each material name across the set; `StationParts.h` names every part and point; `Exhaust.glb` matches `SeatShip.glb`'s bell. [`Evidence/Checks/Check.txt`](Evidence/Checks/Check.txt) |
| `python3 Tools/StationModels/TestCheck.py` | Exit 0: every case as expected. [`Evidence/Checks/TestCheck.txt`](Evidence/Checks/TestCheck.txt) |
| `python3 Tools/StationModels/Render.py` | Exit 0: the repository's 14 review pictures. [`Evidence/Blender/Standard/`](Evidence/Blender/Standard) |
| `python3 Tools/ScreenPreview/Build.py` | Exit 0: 138 sources. |
| Back faces (review) | No inside-out shell in any file ([`Evidence/Metrics/Topology.csv`](Evidence/Metrics/Topology.csv)). The back-face frames show under 0.4% of any model's pixels as a face seen from behind, all at places where shells interpenetrate ([`Evidence/Metrics/BackFaces.csv`](Evidence/Metrics/BackFaces.csv)); the technical seat traced the two largest to the Settler's bells and the Freighter's cab. |

The repository's checks pass. They test that a file loads, fits the budgets and keeps its names. **They do not test anything a player sees**, and four of the review's findings are of the kind a check could hold:

| Not checked today | Found by the review | A check that would hold it |
|---|---|---|
| Roundness against the closest camera | The seat ship's bell has 16 sides at every ring (counted by the lead from the file's vertices; rim error 6.0 px on the tablet in shots 5 and 8, technical seat) | For each round form, sagitta times the closest pixels a metre is at most 1 px. The closest views are in `Arrival.h` and the base camera's fit. |
| One real size for each decal tile | The same tile is laid 1.34 x 3.57 m on `ArrayTip` and 10.07 x 4.09 m on `CommandCore`; a window pane with its frame is 1.08 m to 5.50 m wide (technical seat, challenge round) | Each tile's width and height in metres, per part, within 15% of a table. |
| Faces buried inside other shells | 29,516 of 120,568 triangles (24.5%) can never be seen from outside, and 41,931 (34.8%) lie mostly inside another closed shell (two seats, two methods; see section 3) | A warning above a share, per file. |
| Text mapped mirrored | "AIR LOCK" reads upside-down on `CommandCore`, `DockArm` and the `Freighter`'s two doors, 64 triangles (station seat; confirmed from the UV map by the technical seat, who found eleven more lettered tiles mirrored on faces that look up or down, unseen by eye) | UV winding of the triangles on lettered tiles. |

## 2. What is in the set

The full table is [`Evidence/Inventory.md`](Evidence/Inventory.md); the technical seat's per-model measurements are [`Evidence/Agent4/TechnicalTable.md`](Evidence/Agent4/TechnicalTable.md).

- **27 models**, 19 active and 8 conditional, none unused. 25 are lit solids and 2 are glow effects (`ShieldField`, `Exhaust`).
- **Geometry:** 94,972 vertices, 120,568 triangles. The largest are the Settler (10,744 vertices), the Freighter (9,496) and the Trader (7,610). The hero of the arrival, the seat's ship, has 2,812.
- **Images:** three in the whole set. One 2,048 px base colour and one 2,048 px normal map are shared by every textured material of 25 models; one 1,024 px emission image serves `panel` and `glass` on 13. By texel count with full mip chains that is about 48 MiB of uncompressed GPU memory (22.4 + 22.4 + 5.6), computed, not measured.
- **Lights:** 85 point lights in the files; 223 on a full station by the draw list.
- **On disk:** the 27 files are 11,797,948 bytes, and 7,262,534 of them (61.6%) are images: each of the 25 lit files embeds its own copy of the shared images. The three distinct images are 298,046 bytes together (found by the technical seat; counted again by the lead, by hashing each file's image bytes). The game holds each image once in memory, so this costs download and install size only: about 7 MB that one shared copy would return.

## 3. Budgets, and what the owner's instruction changes

| Setting | Where | Value | Used | Free |
|---|---|---:|---:|---:|
| Vertices | `NeuronClient/GltfModel.h:55` (`MODEL_BUDGET_VERTICES`) | 100,000 | 94,972 | 5,028 |
| Runtime table bytes | `NeuronClient/GltfModel.h:56` (`MODEL_BUDGET_BYTES`) | 6,500,000 | 6,386,672 | 113,328 |

A vertex is 52 bytes in the table and a triangle 12. **The byte setting binds first:** 113,328 bytes is about 1,700 vertices with their triangles at the set's ratio, while the vertex setting still has 5,028 free.

**The owner has said not to take the 100,000 vertices as a limit.** The review therefore reports both settings as today's values and prices every recommendation instead of capping it:

- Raising either setting touches four places: the two constants above, their mirror in `Tools/StationModels/GltfModel.py`, the test at `Tests/NeuronClientTests/GltfModelTests.cpp:1013`, and ADR-079's text.
- The memory a vertex costs is small beside what the frame already holds. Ten thousand more vertices with their triangles are about 0.67 MB of table. The lamps' shadow array is 168 MiB by ADR-078's own arithmetic and the three images about 48 MiB.
- **What a vertex really costs is work, not bytes.** Each is transformed once in the lit pass, once more whenever the star's shadow map is remade (every frame in which anything moves), and once in each lamp cube-map face whose light reaches its part (a full station's part is reached by 7.7 lights on average). So the constraint on geometry is how often shadow maps are remade, and that is unmeasured on any ARM64 device.
- **The whole backlog fits without raising anything, if the buried faces go.** The parts are built from overlapping primitives, and two seats counted what that hides, by different methods.

  | | Technical seat | Material seat, in the challenge round |
  |---|---|---|
  | Test | Three of four points on the triangle lie inside another closed shell | The triangle is never the nearest front-facing surface from outside: 1,050 directions, then a lattice of points 0.22 m apart |
  | Triangles | 41,931 (34.8%) | 29,516 (24.5%) |
  | Vertices that serve only them | 21,321 | 16,170 |
  | Table bytes | 1,611,864 | 1,195,032 |
  | On a full station with its Shield | 96,386 of 264,220 drawn | 69,300 of 264,220 |
  | Worst parts | `CommandDeck` 58.7%, `DockArm` 52.6%, `DockHub` 51.7% | `CommandDeck` 46.7%, `DockHub` 42.6%, `DockArm` 40.7% |

  The stricter count is the one to plan on. The 12,415 triangles between the two are partly buried: they show somewhere, so deleting them opens holes, and cutting them along the intersection adds vertices. The lead summed the material seat's table ([`Evidence/Agent5/Challenge/Visibility-refined.csv`](Evidence/Agent5/Challenge/Visibility-refined.csv)): 29,516 triangles, 16,170 vertices, 1,195,032 bytes. That is still more than the 6,600 to 10,050 vertices the whole backlog asks for. Removal is accepted on an image difference over the capture set, not on a count: the stricter set still held 52 triangles that one of the review's cameras met through a slit.

The lead's position: treat the two settings as bookkeeping. Spend geometry where a named defect is seen at a measured size (section 5 of the [backlog](ProductionBacklog.md) gives each item's cost), remove what cannot be seen, and let a device measurement, not the constant, say when to stop.

## 4. The cost of a frame, counted

Counted by the lead from the software preview's draw lists ([`Evidence/Metrics/FrameCost.csv`](Evidence/Metrics/FrameCost.csv)) and independently by the performance seat, whose table agrees and adds the shadow work ([`SpecialistReviews/Agent-6-CinematicGameplayPerformance.md`](SpecialistReviews/Agent-6-CinematicGameplayPerformance.md) section 5.3). One draw call for each placed part; there is no instancing.

| Frame | Draws | Vertices | Triangles | Lamp lights | Cube-map faces | Parts over the 8-light cap |
|---|---:|---:|---:|---:|---:|---:|
| New station, Command 1 | 6 | 20,259 | 25,176 | 10 | 60 | 0 |
| Week 1 | 14 | 36,525 | 45,524 | 37 | 222 | 10 |
| Dock in use | 22 | 71,789 | 85,960 | 67 | 402 | 16 |
| Half built | 27 | 86,855 | 110,320 | 99 | 594 | 25 |
| Full station, 7 ships and the trader | 55 | 181,017 | 230,236 | 223 | 1,338 | 47 of 55 |
| Full station with Shield 5 | 61 | 199,451 | 264,220 | 223 | 1,338 | 51 |
| Siege at Command 1 | 12 | 39,989 | 53,988 | 34 | 204 | 0 |
| Arrival, any shot | 9 | 27,304 | 32,064 | 4 moving | 24 every frame | 0 |

What the counts say, without a device:

1. **The lit pass is light.** 230,000 triangles in 55 draws is modest for any current GPU. The base screen also draws only when something changes.
2. **The lamps' shadows are where the cost can hide.** Every lamp light owns six 256 px depth faces and each face draws every solid its reach meets. Making every map of a full station once is about 7,600 draws and 33 million triangles (performance seat's count). The maps are cached, so this is paid when a station is first shown and whenever a lit thing moves, not every frame.
3. **Anything that moves remakes maps.** A departing Freighter remakes 24 faces a frame for five seconds; three raiders, each with eight lights, 144 faces; the seat's ship in the arrival 24 faces every frame for two minutes, on top of the star's 2,048 px map. A drag turns every part under a fixed star, so the star's map is remade in each frame of a drag; the lamps' maps turn with the station and are not (material seat, challenge round).
4. **The light cap already binds.** 47 of a full station's 55 parts are reached by more than the eight lights a part may take, so lights are being paid for that cannot show.
5. **The Shield's glow** is one additive draw over both faces of a shell that covers up to 643 x 1,299 px on the tablet, and holds a built Shield's screen at 15 frames a second.
6. **The counts above leave out the work a lit pixel does**, which the material seat read from `MeshPS.hlsl` in the challenge round: up to 3 texture reads, 9 loads of the star's map, 9 to 49 star comparisons, and 9 comparisons for each of up to 8 lamps in reach. With 47 of 55 parts at the light cap, this is the likelier cost on a tablet than the draw count, and it is what the backlog's H15 would lower.

What each kind of recommendation adds:

| Recommendation | Adds to a frame |
|---|---|
| More vertices on a part | Their triangles in the lit pass, in the star's map when remade, and in each cube face that reaches the part |
| A new placed part (a tiled build frame, say) | One lit draw, one star-map draw, one draw in each cube face in reach |
| A new lamp light | Six faces; every 16th light grows the array and remakes every map |
| A `lamp` or emission strip | Nothing: emissive faces only, no light and no map |
| A palette value, a UV remap, a repainted tile | Nothing |
| One shader line or constant | Nothing measurable |
| Four samples a pixel | Unmeasured: the lit, glow and resolve passes at four samples. Counted in section 9: the lit shader still runs once for each covered pixel of a triangle, the target grows from 16.7 to 133.3 MiB on the tablet's frame |
| A renderer term (specular, fill occlusion, tone curve, bloom, a plating layer) | Work in every lit pixel, and for two of them a map or a target: section 9 |
| Removing buried faces | Less, in every pass |

Most of the review's highest-value items sit in the rows that add nothing. The renderer track of the revised [backlog](ProductionBacklog.md) does not: its items are the first in this review that add work to every lit pixel, and section 9 counts them.

## 5. What has been measured, and on what

| Source | Machine | What | Still valid? |
|---|---|---|---|
| ADR-072 "The cost of a frame" | x64 PC, RTX 4070, 15 December 2026 | Station pass 0.003 ms without and 0.128 ms with four samples, heaviest station of the time | No: it predates the lamps' lights, the star shadow, the textures and the glow Shield (the ADR says so) |
| ADR-072, ADR-081 | WARP in CI | Startup timeline; station pass about 1.1 ms | "WARP is no measure of the tablet" (the ADR's own words) |
| ADR-078, 079, 080 | arithmetic on Linux | Light counts, shadow slices and bytes, texel sizes | Arithmetic only; ADR-079's texture figures predate the present images |
| Any ARM64 tablet | - | - | **Nothing recorded anywhere in the tree.** No `LightMeasure-*.json` or `TextureMeasure-*.json` exists. |

## 6. The pipeline's limits that shape the recommendations

| Limit | Where | Consequence for the art |
|---|---|---|
| Lambert only: no specular, roughness, metalness, reflection, Fresnel, ambient occlusion, tone mapping. *Open since the revision: R3 to R6* | `NeuronClient/Shader/MeshPS.hlsl:350-398` (read by the lead) | Value and form are the only material cues. Bevels catch no highlight. The files' `metallicFactor` and `roughnessFactor` are never read, so the repository's Blender review pictures (dark metal) do not show the game's look (matte cream): see figure 12 of the [illustrated review](IllustratedReview.md). |
| One sample a pixel. *Open: R1* | `GameApp/Client.cpp:63` (`STATION_MULTISAMPLE = false`) | Members thinner than about 1.5 px break into dashes and crawl. A four-sample path exists in the pipeline and is the owner's open decision. |
| Seven material names, one palette colour each, shared by every part | `ModelTable.h`, `GltfModel.h` | A palette change is one value in each file and moves the whole set at once. |
| Three shared images, PNG in the file, at most 2,048 px, `TEXCOORD_0` only | `ModelTable.h:41`, loader | New surface detail must come from repainting tiles of the shared image and remapping UVs, at no memory cost. |
| A part is all glow or none | `ModelTable.h:27` | The engine's hot face must stay a separate file from the bell around it. |
| The hot face is one value for the whole part, 5,226 times over the clip at 2,700 K. *Not lifted by R3: that is white under any curve* | `NeuronClient/Shader/MeshGlowPS.hlsl` (technical seat, challenge round) | Nothing can be drawn inside the face at full power without a lower exposure, and ADR-073 asks for white-hot. Structure must come from the lit solids round it. |
| An atlas tile cannot repeat by wrap. *R7 would lift it, and is not proposed as prototyped* | the shared 4 x 4 atlas | UVs past a tile's edge read the next tile, so every repeat of plating is an edge loop and costs vertices. |
| An unlit `lamp` face keeps the lamp's colour in sunlight. *B5, now a step of R3* | `MeshPS.hlsl:357, 384-386` | A dark station and the wreck show amber lamps. One shader line or one texel fixes it (backlog). |
| Ambient 0.0027 (linear), no fill but the ice below. *Not answered by any prototype: R6 darkens, it does not lift* | `BaseStation.h:313` | The shadow side of every hull is near black; whether lamps lift it cannot be judged without a device. |
| One draw a placed part, no instancing; at most eight lights a part; no depth pre-pass. *Open: R2* | `MeshPipeline.cpp:490-512`, `MeshLights.h:22` | Repeats cost draws; lights beyond eight are paid for and not shown; 30% to 45% of lit fragments end hidden (section 9.2). |
| The station's parts stack by named points; the game stretches one `BuildFrame` to a section's height | `BaseStation.cpp:680-693` | A tiled frame is an engine change; a re-shaped frame is not. |
| Hard-coded copies of file figures | `Arrival.h:64-74`, `Arrival.cpp:45,71`, `BaseStation.cpp:59-93, 716-738`, `MakeExhaust.py` | Reshaping the seat ship's engine means updating `MakeExhaust.py` and `Arrival.h` together; module girths in code already drift from the files (Collar 23 m in code, 24.5 m in the file). |

## 7. Device checks still owed

Nothing below could be taken in this review. Each is a command the owner can run; the run sheet is `Design/Playtests/C12-RunSheet.md`. On the ARM64 tablet first, then the development PC.

| # | Check | Command | Settles |
|---:|---|---|---|
| 1 | Frame cost at rest and in a drag, home base | `VectorZero.exe --frame-log` | The base line every other figure is compared with |
| 2 | The same with four samples | a build with `STATION_MULTISAMPLE` true | Whether four samples ship: the cost and the look. The largest single open decision for thin members. |
| 3 | The whole arrival without Skip | `VectorZero.exe --frame-log` | The star map and 24 cube faces remade every frame for 120 s |
| 4 | Lamp shadow cost and memory | `VectorZero.exe --measure-lights`, three runs | Whether lights can be afforded where they are, and the cut list in the backlog |
| 5 | The fullest save, across a ship docking and leaving | `--frame-log` | The frame in which the shadow array grows; five seconds of moving lights |
| 6 | The Shield on screen, at rest and through a strike; a battery hour with and without it | `--frame-log` | The glow's pixel cost |
| 7 | Textures | `python Tools\StationModels\MakeTextureMeasure.py <folder>` then `--measure-textures <folder>`, three runs | Texture memory and upload on the device |
| 8 | The star's shadow at 2,048 px, 4,096 px and as two maps | run sheet section 5 | Shadow edges in the Dock shot and the arrival |
| 9 | Native captures for the look: the film at 33, 72, 95, 105 and 112 s; the first base screen; a dark and a lit station; a siege; a Shield at rest | run sheet section 6 | Everything in this review marked unverified: lamp pools and their shadows, the shadow side, the three light states, the raiders' visibility, the Shield at rest |

Added in the revision, for the renderer track. Each is run with the term behind a developer switch, one term at a time, on the tablet first.

| # | Check | Command | Settles |
|---:|---|---|---|
| 10 | Lit fragments against pixels covered, home base and shot 5 of the arrival | A pipeline-statistics query round the mesh pass, before and after R2 | What a pre-pass or a sort returns, from the GPU and not from the preview's count |
| 11 | R3 on and off: the home base at rest and in a drag; the arrival | `--frame-log` with the switch | That the curve and the level of glass and windows cost what the count says: nothing that shows |
| 12 | R4 on and off, at one sample and at four: frame time and the process's memory | `--frame-log` with the switch | Whether the float target and the blur fit beside four samples |
| 13 | R5, R6 and R7, each alone, if the benchmarks ask for them; R5 in a slow drag, filmed | `--frame-log` with the switch | Their frame cost; whether flat faces flash in a turn, which no still can show |
| 14 | Native captures of the prototype's six frames, and of `t-start` and `t-recovering`, as built and with R1 and R3 on | run sheet section 6 | The look the owner is asked to approve, from the game and not from the preview. The captures as built come first: they show what no preview here draws, the light a lamp throws on the hull beside it, and the levels of R3 and R4 are fixed after that |

Until check 9 exists, the software preview is the best evidence there is, and it is not the authority.

## 8. Faults found in the review's own capture, and what was done

- The phone's full-station drag sequence (`p-motion-fullturn-00..03`) was first drawn with a drag that began over a panel, so the station did not turn (found by the performance seat). The review's driver copy was given a start point and the four frames were redrawn; the note is in `Evidence/Preview/Shots.log`.
- The first back-face count used too strict a colour test and reported zero (found by the spacecraft seat). It was recounted with a looser test; both columns are in `Evidence/Metrics/BackFaces.csv`.
- The 10 m scale bar on the seat ship's contact sheet draws as a 1 m bar because of the sheet tool's threshold. The bar is correct as drawn.
- In `Evidence/Agent5/Challenge/Visibility.csv` the column `hiddenByMaterial` carries four wrong labels (disclosed by the material seat in the revision). Its script wrote the materials in the order hull, panel, truss, accent, lamp, glass where the true order is hull, panel, glass, lamp, truss, accent: so "truss" there is glass, "accent" is lamp, "lamp" is truss and "glass" is accent. The counts are right for each index. No figure in the seat's challenge, the reconciliation or the six deliverables is taken from that column; the file is left as filed.
- In the revision the lead's first correction to the lamps and windows item was written before it was drawn, and was half wrong: it asked for a lamp face at three times the sunlit wall with its amber kept, which no amber on this screen can be. The lead drew it, withdrew the test and rewrote R3, R4 and H5 ([`Evidence/Lead/Renderer/README.md`](Evidence/Lead/Renderer/README.md)).
- The review first kept a full copy of its patched preview driver as a `.cpp` file, which `Build/CheckFormat.py` rightly flagged (found by the art director's seat). It is now a 112-line patch, [`Evidence/Tools/ReviewDriver.patch`](Evidence/Tools/ReviewDriver.patch), against `Tools/ScreenPreview/Driver.cpp`; `Build/CheckFormat.py` and `Build/CheckProjectFiles.py` are clean with the review folder in the tree.

## 9. The renderer, opened

Added in the revision of 18 December 2026. The owner has said the renderer may be changed, so the limits of section 6 that are choices of the renderer are no longer fixed. This section is what an engineer needs to price the renderer track of the [backlog](ProductionBacklog.md), items R1 to R8. Everything in it is read from the code or computed from it by the lead. **Nothing is a frame time.**

### 9.1 How the lit pass is built today

Read by the lead in `NeuronClient/MeshPipeline.cpp:436-514`, `NeuronClient/Shader/MeshPS.hlsl`, `MeshVS.hlsl`, `MeshResolvePS.hlsl` and `NeuronClient/DrawList.h:132-149`.

- **One forward pass, no depth pre-pass, no sorting.** The parts are drawn in the list's order with a depth test of less-than and back faces culled (`MeshPipeline.cpp:685, 725`). A fragment that a later part will cover is shaded in full before it is hidden. With per-pixel work as heavy as section 4 item 6 counts it, and a quarter of the set's triangles buried, this is paid today; section 9.2 has the lead's count.
- **The viewport is the whole frame** (`MeshPipeline.cpp:437`), and so are the depth target and the four-sample colour target (`:971-1017`).
- **Light is clipped, not mapped.** The shader computes `base * (ambient + star + fill + lamps)`, adds emission, and returns `saturate(color)` (`MeshPS.hlsl:382-397`) through an sRGB view of an 8-bit back buffer (`SwapChain.h:49-52`). The star's illuminance is 1.0 and the palest material is 0.69 with a blank texel of 0.94, so no sunlit matte face reaches the clip: today only a lamp's light at close range, the emission image and the glow pass can. Any highlight will.
- **The four-sample path is complete and off.** With `STATION_MULTISAMPLE` true (`GameApp/Client.cpp:63`) the solids are drawn into a four-sample target of the same 8-bit format, cleared to nothing, and `MeshResolvePS.hlsl` lays the mean of each pixel's samples over the frame. That resolve is a full-frame pass that reads every sample: it is the natural place for anything done once a pixel after lighting.
- **The eye is in the scene's constants but is set only for the Shield.** `MeshScene.eye` is written by `SetShieldGlow` (`GameApp/ShieldGlow.cpp:186-190`) and is zero in a frame without a Shield (the review's `p-start` draw list). `MeshPS.hlsl` does not read it.
- **The files' gloss and metal are not loaded.** No `metallicFactor` or `roughnessFactor` appears in `NeuronClient/GltfModel.cpp`, `ModelTable.h` or `Tools/StationModels/GltfModel.py`. The lead read all 27 files: each material name carries one pair across the set (`hull` 0.22 metal and 0.36 roughness, `panel` 0.55 and 0.41, `glass` 0.31 and 0.13, `truss` 0.79 and 0.325, `accent` 0.34 and 0.33, `lamp` 0.05 and 0.27). No file has a metal-roughness image or an occlusion image.
- **The pixel shader is handed the point in the world, not in the part** (`MeshVS.hlsl`). Anything laid on a surface by position must be laid in the part's own space, or it slides when the station turns.
- **Straight down is the station's own axis.** `fillToward` is (0, -1, 0) in every draw list and a drag turns the station about that axis. A map made along it does not change in a drag; the star's map does (section 4, item 3).

### 9.2 What each change needs and adds

The lead's count from the shader, for the terms as the material seat prototyped them in the software preview ([`Evidence/Agent5/Renderer/`](Evidence/Agent5/Renderer)), numbered as the backlog numbers them. What each one changes on the screen is in the backlog, section 0. "ALU" is arithmetic without a texture read; the figures are rough counts of operations, good for ranking and for nothing else.

| Item | Needs that the pass lacks | Adds to a lit pixel | Adds to a frame | Memory |
|---|---|---|---|---|
| R1. Four samples | Nothing: one constant | The lit shader still runs once for each covered pixel of a triangle; more than once only where triangles share a pixel, which is where thin members are | The glow pass at four samples; the resolve, four loads a pixel over the frame | The targets of 9.3 |
| R2. A depth pre-pass, or parts drawn front to back | Nothing: the shadow passes' position-only pipeline is the pattern | Removes the shading of every fragment that ends hidden | A pre-pass transforms every vertex once more; a sort costs nothing | None |
| R3. A curve for the clip, on the largest channel; glass and windows above 1.0 | Nothing: it replaces the `saturate` in `MeshPS.hlsl` and the clip in `MeshGlowPS.hlsl`; three constants | About a dozen ALU: a maximum of three, one exponential, one division, three multiplications | Nothing | None |
| R4. Bloom | A colour target that holds light above 1.0. The 8-bit target cannot | Nothing | The bright part of the frame reduced and blurred in about six to eight small passes, then added in the resolve | A 16-bit float colour target: 9.3 |
| R5. A highlight: star and ground | The eye set in every frame; six pairs of factors (48 bytes of constants, or two spare components of each part's look); the loader reading the two factors | No texture read. One lobe for the star, which shares the star's shadow already taken; one reflected ray tested against the ground's cone. About 60 to 80 ALU by the lead's count of vector instructions; the seat counts about 140 scalar operations in its prototype's own arithmetic. The two counts are of different units and neither is a time | Nothing | None |
| R5. A highlight from the lamps | The same | One lobe for each lamp in reach, sharing that lamp's nine comparisons: up to 8 lobes, about 25 ALU each | Nothing | None |
| R6. Fill occlusion | One orthographic depth map from straight below, made as the star's is made | 9 to 25 comparisons, as the star's shadow takes at its narrowest and one step wider. The prototype read five maps with the star map's widest filter, up to 58 reads a map and 290 a pixel on a face that looks straight down: a way to draw the term, not a proposal. The seat points to a cheaper route than a map: the share worked out for each vertex when the assembly changes and carried to the pixel, which is no read at all. It needs a value for each vertex of each placed part, which the shared model table does not carry today | The map is remade when the station's layout or a docked hull changes. Not in a drag. In the arrival the ship moves every frame: leave the ship out of this map, or pay one more map a frame beside the star's | 1,024 px at 16 bits: 2 MiB. 2,048 px: 8 MiB |
| R7. A plating layer | The part's own position in the pixel shader (12 bytes more a vertex between the stages; the vertex shader already has it) | Drawn by arithmetic: no read, about 40 to 60 ALU with its filtering by the lead's count; about 150 scalar operations in the seat's prototype. Drawn from a shared repeating image: two reads through the repeat sampler the pass already has | Nothing | None, or one small repeating image of about 1.4 MiB with its mips |

Three things follow from the table.

1. **The two items the pictures favour are the cheap ones.** R3, the curve and the level of glass and windows, is a few operations in two pixel shaders and nothing else. R1 costs memory, not shading. That is luck, and it is why the track starts there. The lead's own draw narrows it: this holds for glass and windows. A lamp's face is at the screen's ceiling already and gains nothing from a level, so what makes a lamp read as a light is the bloom, which is the item that costs ([`Evidence/Lead/Renderer/README.md`](Evidence/Lead/Renderer/README.md)).
2. **The bloom is the first thing that costs.** It needs a float target, which is 66.6 MiB more than R1 alone on the tablet's frame, and its own passes.
3. **A highlight is arithmetic.** It adds no read and no map. Beside up to 49 comparisons for the star and 72 for eight lamps, the star's and the ground's highlight are small. The lamps' highlights are where it could add up, because 47 of a full station's 55 parts are at the eight-light cap (section 4, item 4): H15's cut list lowers this too.
4. **A pre-pass, or drawing front to back, should come before any of them but R1.** Every term in the table multiplies the cost of a fragment that is shaded and then covered. The lead counted them in the software preview, which draws the same triangles in the same order: 1.57 fragments are lit for each pixel seen on a new station, 1.83 on a full one, 1.44 in shot 5 of the arrival and 1.72 in shot 7 ([`Evidence/Lead/Overdraw.md`](Evidence/Lead/Overdraw.md); a count on the CPU, not a GPU reading). So 30% to 45% of the lit fragments computed today are thrown away, and so would be the same share of every term added. Device check 10 takes the figure from the GPU.

### 9.3 The targets, computed

Bytes for the mesh pass's own targets at the preview's three frame sizes. Computed from the formats in the code; not read from any device. The ARM64 tablet's own panel may differ from the preview's tablet frame.

| | Phone, 780 x 1,688 | Tablet, 2,560 x 1,706 | Desktop, 3,200 x 2,000 |
|---|---:|---:|---:|
| Today: one sample, 32-bit depth only | 5.0 MiB | 16.7 MiB | 24.4 MiB |
| Four samples as the pipeline has them: 8-bit colour and depth | 40.2 MiB | 133.3 MiB | 195.3 MiB |
| Four samples with a 16-bit float colour (for bloom) | 60.3 MiB | 199.9 MiB | 293.0 MiB |
| One sample with a 16-bit float colour | 15.1 MiB | 50.0 MiB | 73.2 MiB |

For scale: the lamps' shadow array is 168 MiB by ADR-078's own arithmetic and the three images about 48 MiB. Four samples on the tablet cost about what the lamps' shadows cost. The station fills a part of the frame, not all of it: a target the size of the station's region and not of the window would lower every row, and is part of R2.

### 9.4 What has to change with the shader

- **The preview's mirror.** `Tools/ScreenPreview/Render.py` draws the game's passes on the CPU and the repository's screens are reviewed through it. Each shader term lands in both, in one change, as B5 already says for its one line. The prototypes of this review are a scratch copy of that file with switches ([`Evidence/Agent5/Renderer/Render-look.diff`](Evidence/Agent5/Renderer/Render-look.diff)); they are a starting point for the mirror, not the mirror.
- **The Blender review pictures.** `Tools/StationModels/Render.py` already shows the files' metal and gloss. Once the game reads factors, the two must use the same ones (backlog O2 turns from "show the game's matte look in Blender" into "one set of factors for both").
- **The record.** ADR-072 is still a draft, so the look is not a recorded decision today. The renderer track should end with it accepted, stating the material model. ADR-078 (the lamps' lights) gains their highlight; ADR-079 (textures) gains the two factors and, if R6 uses an image, a fourth shared one; ADR-080 (the star's shadow) gains the map from below; ADR-073 (the arrival) is touched only if the owner changes what the hot face may do (decision 3 of the executive review).
- **Nothing here touches the save, the deterministic core or the wire.** Every item is in `NeuronClient`'s renderer, the shaders, the loader's table and the view code.
