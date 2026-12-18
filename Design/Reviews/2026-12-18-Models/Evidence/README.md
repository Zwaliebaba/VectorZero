# Capture log: how the evidence of this review was made

Everything here can be made again from the commands below. Nothing in the game, its models, its tools or its design was changed to make it.

## 1. What was reviewed, and on what

| | |
|---|---|
| Revision | `34d49ca7bc0fe0aadd2df1d400a1f3d81cfda5a4` (branch `claude/tender-pascal-hqnexc`), clean tree apart from this folder. [`Checks/Revision.txt`](Checks/Revision.txt) |
| Models | The 27 files of `GameData/Models/*.glb`, unmodified |
| Machine | A Linux x86-64 cloud container, 4 cores of an Intel Xeon at 2.1 GHz, **no GPU, no Windows, no ARM64** |
| Python | 3.13.18, with `bpy` 5.3.1 (Blender as a module, Cycles on the CPU), Pillow 13.0.0, numpy 2.5.3, fontTools |
| Compiler | g++ 13.3.0, for `Tools/ScreenPreview`'s driver |
| Date | 18 December 2026 |

## 2. The three kinds of evidence

| Label | Made by | Authority |
|---|---|---|
| **Blender** | `Tools/StationModels/Render.py` (the repository's own review pictures) and `Tools/Shoot3D.py` here (an inspection camera built on `Render.py`'s `Stage`). Cycles, the files as they are on disk, `Render.py`'s materials: its roughness and metalness are **not** the game's. | Form, topology, normals, UVs, silhouettes, assembly. Not the game's shading. |
| **Software preview** | `Tools/ScreenPreview`: the game's own screens, camera, layout and station assembly compiled for Linux and run against a recording device, then drawn by `Tools/ScreenPreview/Render.py`, a Python mirror of the game's shaders. One sample a pixel, as the game ships. **The lamps' point lights and their shadows are left out; text is Inter, not Segoe UI.** | What is on screen, where and how large; the Lambert shading, textures, star shadow and Shield glow. Not a GPU, not a frame time. |
| **Software preview, review prototype** | A scratch copy of `Tools/ScreenPreview/Render.py` with switches for terms the game does not have (a highlight, the fill's occlusion, a curve with bloom, plating by shader, four samples), run on six of the review's own draw lists. The copy is kept as a patch, [`Agent5/Renderer/Render-look.diff`](Agent5/Renderer/Render-look.diff); the repository's file is untouched. | What a renderer change would do to the picture, and nothing else. Not the game, not a GPU, not a cost. |
| **Native GPU** | Nothing. No Windows or ARM64 device was attached to this session. | It is the authority for final appearance, and it is missing. Every conclusion that needs it is listed as an outstanding device check. |

## 3. Checks the repository itself provides

| Command | Result | Output |
|---|---|---|
| `python3 Tools/StationModels/Check.py` | exit 0: 27 parts, 94,972 of 100,000 vertices, 120,568 triangles, 6,386,672 of 6,500,000 bytes as a table, 0 triangles dropped, 85 lights, 63 images (3 distinct), 11,797,948 bytes of files | [`Checks/Check.txt`](Checks/Check.txt) |
| `python3 Tools/StationModels/TestCheck.py` | exit 0: every case as expected | [`Checks/TestCheck.txt`](Checks/TestCheck.txt) |
| `python3 Tools/StationModels/Render.py --out Blender/Standard` | exit 0: 14 pictures | [`Checks/RenderStandard.log`](Checks/RenderStandard.log) |
| `python3 Tools/ScreenPreview/Build.py` | exit 0: driver built from 138 sources | [`Checks/ScreenPreviewBuild.log`](Checks/ScreenPreviewBuild.log) |

## 4. Folders

| Folder | Label | What | Made by |
|---|---|---|---|
| [`Inventory.md`](Inventory.md) | measurement | The shared inventory: use, size on screen, construction | `Tools/BuildInventory.py Metrics Inventory.md` |
| [`ProjectConstraints.md`](ProjectConstraints.md) | reading | Cited digest of the design documents and ADRs that bind the models | a read-only scout, checked by the lead |
| [`RuntimeTrace.md`](RuntimeTrace.md) | reading | Cited trace of the code: where each part is drawn, cameras, draw path, shaders | a read-only scout, checked by the lead |
| `Metrics/Inventory.csv`, `Inventory.md`, `Topology.csv` | measurement | Per-model figures through the game's loader in Python; welded topology, shells, open edges, edge angles, slivers, UV density, area by material | `Tools/Inventory.py` |
| `Metrics/ApparentSizes.csv` | measurement | Every placed model's projected box and axis length, in pixels and millimetres, in each of the 116 preview shots | `Tools/PixelSizes.py <dumps> Metrics/ApparentSizes.csv` |
| `Blender/Standard/` | Blender | The repository's 14 review pictures | `Tools/StationModels/Render.py` |
| `Blender/Parts/<Model>/` | Blender | 18 frames a model, 800 x 800, orthographic: six views in the star's light, and `three` in lamps-out, clay, wireframe, shading normals, false-colour materials, unlit base colour and back faces; `Shots-*.log` holds every camera and scale | `Tools/BatchTurnarounds.py` (486 frames) |
| `Blender/Sheets/` | Blender | Two labeled contact sheets a model (turnaround, diagnostics), resized copies with a scale bar | `Tools/ContactSheets.py Blender/Parts Blender` |
| `Lineup/` | Blender | The seven hulls side by side: normalized, and at one common scale; six views; silhouette, clay and lit | `Tools/ContactSheets.py` |
| `Lineup/Blind/`, `Lineup/BlindKey/` | Blender, resampled | Six unlabeled sheets in random order with random mirroring, two cold and four at measured gameplay sizes; the key apart | `Tools/BlindTest.py Blender/Parts Metrics/ApparentSizes.csv Lineup/Blind Lineup/BlindKey` (seed 20261218) |
| `Preview/Gameplay/`, `Preview/Arrival/`, `Preview/Motion/` | Software preview | 116 frames of the game: `p` phone 780 x 1688, `t` tablet 2560 x 1706, `d` desktop 3200 x 2000; each with its draw list (`.json`) | `Tools/PreviewShots.py Preview`; `Preview/Shots.log` gives scenario, actions and time of each |
| `Tools/` | - | The review's scripts | - |
| `Agent1/` ... `Agent6/` | as labeled | Each specialist's own pictures, crops and tables | the specialists |
| `Metrics/SpecialistScores.json`, `SpecialistEvidence.json`, `Findings.json` | data | The six seats' scores, their evidence sentences and their 77 findings, taken from the filed reports unchanged | `Tools/BuildFindings.py`; the evidence sentences were extracted by a worker and checked against the reports by the lead, 334 of 334 verbatim |
| `Metrics/LeadScores.json` | data | The lead's calls after the challenge round: each departure from the lowest filed score with its reason, and each model's verdict | written by the lead; `Tools/BuildScorecard.py` turns it into the scorecard |
| `Lead/` | Software preview | The lead's own crops | - |
| [`Lead/Overdraw.md`](Lead/Overdraw.md), `Lead/Overdraw.diff` | measurement | How many fragments the lit pass shades for each pixel seen, counted in the preview's rasterizer in the draw list's order, on eight frames | a scratch copy of `Tools/ScreenPreview/Render.py` with a counter, kept as the patch |
| [`Agent5/Renderer/`](Agent5/Renderer) | Software preview, review prototype | The revision's renderer prototypes: 26 frames of six shots under terms the game does not have, their material masks, twelve sheets, `Measurements.csv`, `Layers.txt` and the patch | seat 5, on the lead's brief; `Measure.py`, `Layers.py`, `Sheets.py`, `Trials.py` |
| [`Lead/Renderer/`](Lead/Renderer) | Software preview, review prototype | The lead's check on the lamps: 15 frames of four shots with the hue kept, with and without bloom, at three and four times; four sheets; `Measurements.txt` and the patch | the lead, on a copy of seat 5's scratch renderer; `Measure.py` |

## 5. Capture settings

**Blender turnarounds.** Orthographic camera fitted to the model, 800 x 800. Ships: `front` azimuth 180, `side` 90 (nose right), `rear` 0, `top` 90/89.9, `three` 135/24, `threerear` 40/24. Station parts: `front` 0, `side` 90, `rear` 180, `top`, `three` 35/20, `threerear` 215/20. The star sits 40 degrees to the camera's left and 30 up in every lit frame. Modes: `star` (Render.py's materials and the files' own lamps), `star-dark` (lamps out), `clay` (one grey, flat or smooth as the file's normals say), `wire`, `normals` (the shading normal as colour), `materials` (one false colour a material name), `albedo` (base colour and texture, unlit), `backfaces` (a face seen from behind is magenta), `black` (silhouette).

**Software preview scenarios.** `base-*` and `arrival` are the committed tool's own scenarios (`Tools/ScreenPreview/README.md`). `review-full`, `review-mid` and the suffixes `-dock`, `-shield`, `-dark`, `-siege` come from a review-only copy of `Tools/ScreenPreview/Driver.cpp`, kept here as the 112-line patch [`Tools/ReviewDriver.patch`](Tools/ReviewDriver.patch). It adds one branch that hands the game's own base screen a fuller station, and a start point for a drag (`from:X,Y`): `review-full` is the light bench's highest plan (levels Depot 6, Shipyard 3, Habitat 6, Dock 5, Command 5, Lab 3, Array 4) with seven ships, the seat's ship and the trader docked. The original driver is untouched. To rebuild the copy: `sed 's/\r$//' Tools/ScreenPreview/Driver.cpp > ReviewDriver.cpp`, `patch ReviewDriver.cpp < ReviewDriver.patch`, then compile it with `Build.py`'s flags and objects in place of `Driver.cpp`. Arrival frames are taken at a named film second (`wait:<ms>`); the name carries the shot and the second, e.g. `t-arrival-05-bell-072` is shot 5 at 72 s on the tablet.

**Motion.** Consecutive preview frames at fixed steps: the turnover and the lock contact at 0.25 s, the bell at 0.1 s, a ship's departure at 0.2 s, the Dock shot's glide at 0.3 s, a drag of the station at 8 px a frame. The software preview takes one sample a pixel as the game does, so crawl on thin members between frames is evidence of the game's aliasing; anything that depends on the GPU's filtering is not.

## 6. What this evidence cannot show

1. **Final appearance on the GPU.** No native capture. The software preview mirrors the shaders but is not the renderer.
2. **Lamp point lights and their shadows.** The preview leaves them out, so every lit-station frame here is darker around lamps than the game, and no lamp shadow can be judged.
3. **Frame time, memory, battery, thermal behaviour.** No device. The repository's own ADRs say "not yet measured" for every ARM64 figure.
4. **Animation between frames.** Sequences are discrete samples.
5. **Human recognition.** The blind test was taken by the reviewers and by a panel of language-model readers. It is not a playtest.

## 7. What is committed

The repository holds the whole capture. By the owner's first choice of 18 December 2026 it held the review's documents, its data and scripts, and every picture a document links to or names by its path, a linked folder's pictures with it: 109 MiB. The rest, 808 PNG files of 182 MiB, was added later the same day on the owner's word, and [`AddedLater.txt`](AddedLater.txt) lists those files. They show the models as the review found them, before any edit. Each can still be made again from the draw lists, tables, scripts and patches beside it.

| Added later | Files | Made again by |
|---|---:|---|
| `Blender/Parts/`: the turnaround frames behind the contact sheets | 484 | `Tools/BatchTurnarounds.py` (section 4). The sheets in `Blender/Sheets/` are committed |
| `Preview/`: game frames no document links to or names by path | 97 | `Tools/ScreenPreview/Render.py` on the frame's draw list, which is committed beside it, or `Tools/PreviewShots.py Preview` for all of them |
| `Lineup/`, `Lineup/Blind/` | 21 | `Tools/ContactSheets.py`, `Tools/BlindTest.py` (section 4) |
| The seats' own crops and sheets that no document names (`Agent1/` to `Agent6/`), among them the 25 prototype frames behind the sheets of `Agent5/Renderer/` | 191 | each seat's scripts, in its folder; for the prototype frames, `Agent5/Renderer/Render-look.diff` on the committed draw lists |
| `Lead/`: the lead's prototype frames behind its sheets, and crops | 15 | `Lead/Renderer/Lead-look.diff` on the committed draw lists (`Lead/Renderer/README.md`) |

With them added, the two consequences of the first choice no longer hold. The measurement scripts of the renderer prototypes (`Agent5/Renderer/Measure.py`, `Lead/Renderer/Measure.py`) read whole frames, and both now run on a checkout as it is: run on 18 December 2026 with every picture in place, they left their filed outputs (`Measurements.csv`, `Measurements.txt`) unchanged. And every draw list under `Preview/` has its picture beside it, so a frame that a document names only by its short name, such as `t-start`, is found as `Preview/Gameplay/t-start.png`.
