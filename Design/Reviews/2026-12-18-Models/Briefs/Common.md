# Vector:Zero model review, 18 December 2026: what every reviewer is given

You are one of six independent specialist reviewers of the 3D models of **Vector:Zero**, a slow, persistent 4X strategy game for Windows on ARM64 tablets, handhelds and laptops (Direct3D 12, one developer). The lead art director runs the review and owns the verdict. Your own brief is `Briefs/Agent-<n>.md` beside this file. Read this file first, then your brief.

Everything is under `/home/user/VectorZero`. The review folder is `Design/Reviews/2026-12-18-Models/`, called `R/` below.

## 1. Fixed points

- **This is a review. Change nothing in the game.** Do not edit, regenerate, re-export or overwrite anything under `GameData/`, `Tools/`, `Design/` (outside `R/`), or any code. Never run anything in `Tools/StationModels/Seed/`, `MakeExhaust.py`, or a Blender export over a `.glb`. Do not commit, push or open a pull request. Ask the owner nothing: a question for the owner goes into your report.
- **Write only inside `R/`**: your report to `R/SpecialistReviews/Agent-<n>-<Role>.md`, your own pictures and measurements to `R/Evidence/Agent<n>/`. Scratch files go to `/tmp/claude-0/s/830263597628/scratchpad/agent<n>/`.
- **Independence.** Do not open `R/SpecialistReviews/` files other than your own, another agent's `R/Evidence/Agent<m>/` folder, or `R/Challenge/`. Your findings must be your own before any exchange. The lead runs the exchange afterwards.
- **Never invent evidence.** No made-up screenshots, measurements, playtest results or device performance. If you did not see it or measure it, say **unverified**.

## 2. The three questions the owner asked

1. Which models would you approve for a premium commercial release today, and what earns that approval?
2. What specifically prevents the remaining models from reaching that standard in the game?
3. Which changes will deliver the largest visible improvement within the Windows ARM64 performance envelope?

## 3. The quality bar

Judge what a player actually sees. A ship only a few dozen pixels long needs a distinctive silhouette, readable orientation and stable highlights. The same ship filling a cinematic frame needs convincing construction, surface transitions, scale cues and carefully finished edges. **Apply the stricter requirements wherever an asset serves both uses.** Be uncompromising: a technically valid file earns no artistic approval.

Look for a recognizable industrial design language, credible engineering, disciplined detail, material separation, convincing scale, clean assembly and attractive motion under changing light. Reward restraint. Challenge generic primitives, evenly distributed detail, arbitrary seams, uniform bevels, implausible thickness, unexplained lights, repetitive modules and details that dissolve into noise. **Tie each criticism to an observed example** (a named picture and where to look in it, or a measurement).

Points of comparison, each for one craft principle only: the silhouette clarity of *Homeworld*, the industrial construction of *Alien: Isolation*, the hard-surface finish of *Star Citizen*. Name the principle you are comparing. Preserve Vector:Zero's own identity, its established science and its strategic readability. Do not prescribe copied designs, universal photorealism, larger textures or higher polygon counts as quality targets.

## 4. Rules of evidence

Every picture in this review is one of three kinds. **Label which, every time you cite one.**

| Label | What it is | What it is good for | What it cannot show |
|---|---|---|---|
| **Blender** | Cycles renders of the `.glb` files by `R/Evidence/Tools/Shoot3D.py` and `Tools/StationModels/Render.py` | Form, topology, shading normals, UV and texture layout, silhouettes, assembly by the offline rules | The game's shading. `star` mode uses Render.py's own roughness and metal, which **the game does not have**. |
| **Software preview** | `Tools/ScreenPreview`: the game's real screens, camera, layout and assembly code, drawn by a Python mirror of the game's shaders. One sample a pixel, as the game ships. | What is on screen, how large, in which layout; the game's Lambert shading, textures, star shadow, Shield glow | **The lamps' point lights and their shadows are left out.** Text is Inter, not Segoe UI. Nothing animates between frames. It is not a GPU. |
| **Native GPU** | A capture from the Direct3D 12 renderer on a device | Final appearance | **None exists in this review.** No Windows machine or GPU was available. Anything that needs one is an outstanding device check: say so. |

Native output is the authority for final appearance, and there is none here. So: a defect seen in the software preview is a defect of the game's camera, assembly, mesh, texture or Lambert shading, and is probably real; a defect that depends on lamp lights, lamp shadows, MSAA, the GPU's filtering or frame time is **unverified** until a device run.

For each finding say what kind of cause you believe it has: **mesh**, **material/texture**, **assembly**, **lighting**, **shader**, **camera** or **interface**; and how sure you are.

## 5. What is in the evidence folder (`R/Evidence/`)

- `README.md`: the capture log: revision, tools, settings, every folder.
- `Inventory.md`: the shared inventory: all 27 models, use status with evidence, role, where seen, sizes on screen, geometry and texture figures, lights, points.
- `ProjectConstraints.md`: a cited digest of the design documents and ADRs that bind the models (science rules, pipeline, the arrival's shot list, what stays concealed). `RuntimeTrace.md`: a cited trace of the code: where each part is drawn, the cameras, the draw path, exactly what the shaders compute.
- `Metrics/Inventory.csv`, `Metrics/Topology.csv`, `Metrics/ApparentSizes.csv`: the measurements.
- `Checks/`: the output of the repository's own checks.
- `Blender/Standard/`: the repository's own review pictures (`Render.py`).
- `Blender/Parts/<Part>/`: 18 frames a part: `three`, `threerear`, `front`, `side`, `rear`, `top` in `star`; `three` in `star-dark`, `clay`, `wire`, `normals`, `materials`, `albedo`, `backfaces`; `threerear` in `backfaces`; `side` in `clay`; `side`, `front`, `top` in `black`. 800 px. `Shots-*.log` gives each frame's scale.
- `Blender/Sheets/<Part>-Turnaround.png` and `<Part>-Diagnostics.png`: labeled contact sheets of those frames. **Start with the sheets; open single frames when you need the pixels.**
- `Lineup/`: the seven hulls side by side, normalized and at common scale; `Lineup/Blind/` the unlabeled recognition sheets. **Do not open `Lineup/BlindKey/` unless your brief tells you to.**
- `Preview/Gameplay/`, `Preview/Arrival/`, `Preview/Motion/`: software-preview frames of the game, named `<size>-<what>.png` with `p` phone 780 x 1688, `t` tablet 2560 x 1706, `d` desktop 3200 x 2000. Each has its draw list `<name>.json`. `Preview/Shots.log` gives the scenario and actions of each. Scenarios named `review-*` come from a review-only copy of the preview driver that feeds the game's own base screen a fully built or half-built station; the committed driver has no such scenario.
- `Tools/`: the review's scripts. You may use them; do not edit them (copy one to your scratch folder to change it).
- **The preview queue is still running** when you start: gameplay frames are done for the phone and the tablet, the arrival and motion frames are landing now, a few tablet extras come last. `Preview/Shots.log` lists what is finished; a `.json` without its `.png` is being drawn. Do not wait idle: start with what is there.

**Reading pictures costs you context.** The tablet and desktop frames are large. Open the sheets first, be selective with single frames, and crop with PIL when you need a detail at native pixels (save crops to your `Evidence/Agent<n>/` folder and cite the source frame and the crop box). If you enlarge a crop, say so and keep the native crop beside it.

## 6. Taking your own pictures

**Blender, any part or assembly, any angle** (about 5 to 25 s a frame; the machine has four cores shared by everyone, so take what you need, not a survey: aim for under 40 frames):

```sh
python3 Design/Reviews/2026-12-18-Models/Evidence/Tools/Shoot3D.py --part SeatShip --view rear --mode clay --px 1200 \
  --out Design/Reviews/2026-12-18-Models/Evidence/Agent<n> --name SeatShip-bell-clay --width 6 --target 0,0,14
python3 Design/Reviews/2026-12-18-Models/Evidence/Tools/Shoot3D.py --station full --ships --az 28 --el 10 --mode star --out ... --name Full
python3 Design/Reviews/2026-12-18-Models/Evidence/Tools/Shoot3D.py --help   # prints nothing useful; read the file's docstring instead
```

Read the docstring at the top of `Shoot3D.py` for every option: `--part` or `--station start|full|"Command=2,Dock=2,..."` (`--shield N`, `--building Kind`, `--ships`), `--also Part@x,y,z@yaw`, `--view` or `--az/--el`, `--width`, `--target`, `--fov/--distance` for a perspective camera, `--sun-rel` or `--sun`, `--dark`, and `--mode star|clay|wire|normals|albedo|materials|backfaces|black`. Each run prints a `SHOT` line with the camera and the scale in metres a pixel: keep it with the picture. A ship's nose is toward -Z and its roof toward +Y; a station part's axis is +Y.

**Software preview, a game frame** (expensive: one to four minutes a phone frame, three to six a tablet frame; **at most four extra frames**, phone unless you need another size):

```sh
~/.cache/VectorZero/ScreenPreview/Driver <scenario> <phone|tablet|desktop> [action ...] dump:/abs/path/name.json
python3 Tools/ScreenPreview/Render.py /abs/path/name.json /abs/path/name.png
```

Scenarios and actions are in `Tools/ScreenPreview/README.md`; `~/.cache/VectorZero/ScreenPreview/ReviewDriver` adds `review-full`, `review-mid`, and the suffixes `-dock`, `-shield`, `-dark`, `-siege`. `SCREEN_PREVIEW_MSAA=4` draws the mesh pass at four samples (the pipeline's multisampled path, which the game has off).

**Measurements**: `Tools/StationModels/GltfModel.py` is the game's loader in Python (`ReadGltf(bytes)` gives vertices, indices, bounds, lights, points, UVs, textures). `R/Evidence/Tools/Inventory.py` shows how to use it. `bpy` 5.3.1, numpy and Pillow are installed.

## 7. Facts about the game you must hold (each is cited in `RuntimeTrace.md` or `ProjectConstraints.md`)

**What the renderer does.** The lit pass is **Lambert only**: `colour = base x (ambient + star x N.L x shadow + ice fill + lamp lights)`, where `base` is the material's palette colour times the base-colour texel. There is **no specular, no roughness, no metalness, no reflection, no Fresnel, no transparency, no ambient occlusion, no bloom, no tone mapping, no fog**. Nothing in the lit pass depends on the view direction. The files carry `metallicFactor` and `roughnessFactor`; the loader never reads them. Normal maps are read and lit. Emission images add light to their own face, scaled by the part's lamp share (lit 1, recovering 0.25, dark 0). `glass` is an opaque surface that shows 55% of the lamp colour when lit. `glow` is a separate additive pass (the Shield's plasma, the engine's hot face). **MSAA is off** (`STATION_MULTISAMPLE = false`); the pipeline has a four-sample path whose shipping is the owner's open decision. The star casts one 2,048 x 2,048 shadow map; each lamp light casts a 256 x 256 cube map; at most eight lights light a part.

**What the materials are.** Seven names only: `hull`, `panel`, `glass`, `lamp`, `truss`, `accent`, `glow`. One shared palette: every part must give a material the same colour. Across all 27 files there are **three distinct images**: one 2,048 x 2,048 base colour and one 2,048 x 2,048 normal map shared by every material of 25 parts, and one 1,024 x 1,024 emission image on `panel` and `glass` of 13 parts. So hull, panel, truss and accent differ in the game by their palette colour alone.

**The cameras.** The base (station) view has a 20 degree field and **no zoom and no free orbit**: the camera is fitted to the station and the ships waiting at it, a drag turns the station about its axis and it eases back. The closest supported view is the Dock shot (the Ships panel), about twice the rest size. So a station at Command 1 fills the box and is seen large; a full 626 m station is seen small. The **arrival** (a new run's first two minutes) is the game's only cinematic use: eight shots, and in it the seat's ship is seen from 20 to 300 m through 6 to 40 degree lenses, the engine bell from 30 m. `Metrics/ApparentSizes.csv` gives every part's size in pixels and millimetres in every captured frame.

**Science rules that are design, not taste (D193, D302).** No wings, fins or swept surfaces: every flat panel is a radiator on a short boom. No solar arrays (18 W/m2 out here). A level is a count of something. Ships are drawn at true scale, 30 to 120 m against a station up to 626 m, never enlarged. The Shield is a faint [O III] green plasma glow, never a solid or a bubble. The engine's hydrogen plume is dark and is not drawn; only the core's face through the throat glows. Departing ships show no plume. The expedition wreck in the arrival is the `SurveyShip` hull, unlit and tumbling, sunlit, and **must not read as opened or stripped** (that is the story's first answer). State is told by light, never by colour alone.

**Budgets.** The loader's current settings are 100,000 vertices and 6,500,000 bytes for all parts together as a runtime table (52-byte vertices), and the set uses 94,972 vertices and 6,386,672 bytes. **The owner has said, for this review, not to take the 100,000 vertices as a limit.** Report the figure as the current setting; do not let it cap a recommendation. A recommendation that needs more geometry says how much, and what raising the setting touches (the two constants in `NeuronClient/GltfModel.h:55-56`, their mirror in `Tools/StationModels/GltfModel.py`, a test, and ADR-079's text). **The real envelope is frame time, memory and battery on an ARM64 tablet, and none of it has been measured on a device**: every device figure in the ADRs reads "not yet measured". Do not recommend higher polygon counts or larger textures as a goal; recommend them only where a named, visible defect needs them, and say what they cost in draws, vertices, texture memory and shadow work.

**Pipeline limits to respect or to price.** Parts are `.glb` files hand-edited in Blender, with named empties (`Top`, `Lock`, `Arm`, `Berth`, `Tank1/2`, `Boom1-3`) that the game stacks and berths by. A part is all glow or none. Images are PNG inside the `.glb`, at most 2,048 px, on `TEXCOORD_0` only. Lights are point or spot, at least 0.25 m clear of a surface. One draw call a placed part; no instancing. For any recommendation that needs a new shader feature, a different budget, or a change to an approved design decision: **state the cost and give the best alternative inside the existing pipeline.**

## 8. Scoring (a proposed review rubric, separate from the project's own acceptance rules)

Score each applicable category 0 to 5, with **one sentence of evidence per score**.

| # | Category | Weight |
|---|---|---:|
| 1 | Silhouette, orientation and gameplay readability | 20% |
| 2 | Art direction, identity and family consistency | 15% |
| 3 | Construction, scale and mechanical credibility | 15% |
| 4 | Geometry, shading and edge finish | 15% |
| 5 | Material quality and response to light | 15% |
| 6 | Assembly, close-ups and motion in actual use | 10% |
| 7 | Technical integrity and performance | 10% |

**5** exemplary at the intended viewing distances. **4** release-ready. **3** visible polish gaps. **2** needs substantial rework. **1** placeholder quality. **0** broken. If a category truly does not apply to an asset (a glow effect has no edge finish), say why and mark it **n/a**. Mark a score you cannot support with evidence **unverified** and give no number. Half points are not used.

An **AAA pass** needs a weighted score of at least 90 of 100, no applicable category below 4, no unresolved major defect and adequate evidence for the intended use. Otherwise the verdict is **polish**, **substantial rework**, **rebuild** or **unverified**. Recommend a rebuild only when targeted corrections cannot reasonably solve the underlying problem. A strong average must not hide a failing hero asset.

Your brief says which assets you score and in which categories.

## 9. The shape of your report

Write `R/SpecialistReviews/Agent-<n>-<Role>.md` with these sections, in this order:

1. **Reviewer and method**: your seat, what you looked at (list the pictures you actually opened and the commands you ran), what you could not check.
2. **Headline**: five to ten lines: your answer to the owner's three questions from your seat.
3. **Scores**: one Markdown table, one row per asset you score, columns: `Asset | C1 | C2 | C3 | C4 | C5 | C6 | C7 | Confidence (high/medium/low) | Verdict you would give`, using only the categories your brief assigns (others `-`). Then, per asset, one line per score with its evidence sentence and the picture it rests on.
4. **Findings**: numbered `A<n>-01`, `A<n>-02`, ... Each has exactly these fields: **Asset**; **Scene** (where a player meets it); **Evidence** (file path, and where in the picture; label Blender / Software preview); **What the player sees**; **Likely cause** (mesh / material / assembly / lighting / shader / camera / interface, with confidence); **Severity** (blocker / major / minor); **Exact proposed change** (which form or setting changes, where, by how much, and why it will be visible: "add more detail" is not acceptable); **Disciplines** (Blender artist / material artist / engine developer); **Effort** (S / M / L); **Risks**; **Acceptance test** (a repeatable shot or measurement that passes or fails).
5. **The seat's required work**: whatever your brief names (a style guide, a silhouette test, a root-cause comparison, a cost table).
6. **What I would put in a trailer today, what would hold back release, what I would fix first.**
7. **Unverified and open**: what needs a device, the owner, or another specialist.

Keep observed defects apart from proposed changes. Be specific and be brief: a finding is five to twelve lines. Aim for a report a director can read in fifteen minutes; put long tables in your evidence folder and link them.

When you finish, your final message to the lead is a summary of at most 40 lines: your headline, your scores table, your top five findings by ID with one line each, and anything you could not verify. The full detail stays in the file.
