# ADR-077 — The models are glTF files that give the colours and the points

Status: accepted, 16 December 2026. It records C-29 and C-32, built from D317 and D318 (`Design/Game/Station.md`): the station's and the ships' models are glTF 2.0, their files give the six surface colours, the places ships stand by are named points in them, and the modules' heights and the stack come from the files too. It supersedes ADR-076's format and loader, and amends ADR-072's materials. **Amended by ADR-078 (C-30):** the files carry the lamps' lights; **by ADR-079 (C-31):** and their images.

## Context

C-28 made the 26 parts OBJ files the owner edits in Blender (ADR-076). Two things stayed in code that belong to the models:
- **the colours.** The six materials were drawn in the theme's colours, shaded and decoded (`StationMaterials`, ADR-072), so a colour chosen in Blender never reached the game;
- **the places ships stand by,** constants in `GameApp/BaseStation.cpp` and `Arrival.cpp`: a Dock arm's berth at (55, 6, 0) of the arm, its nose along +X, and Command's lock at (0, 15, 36) of the core. A part moved or reshaped in Blender left its ships where they were.

OBJ carries neither well: a material's colour is in a separate MTL file the loader did not read, and a point is no part of the format. glTF carries both, and Blender reads and writes it with its own add-on.

The conditions were C-28's:
- nothing that draws the station changes, apart from where the colours and points come from;
- no third-party code (R14), and a loader that builds on Linux, so the preview and the tests read the same files the same way;
- a model that cannot be read stops the game, saying where;
- the save, the deterministic core and the wire do not change. Nothing in `CommonLogic` or `GameLogic` reads a part's geometry, colour or point: neither includes `ModelTable.h`, `StationParts.h` or `GltfModel.h`, and neither references `NeuronClient`, as `Build/CheckProjectFiles.py`'s edge table holds.

## Decision

**One glTF 2.0 binary file a part, `GameData/Models/<Part>.glb`,** named as in `Tools/StationModels/PartNames.py`. Binary, so a part is one file and Blender writes it in one step; nothing else is in the folder.

**The reader is ours: `NeuronClient/GltfModel.h`, with a JSON reader of our own, `NeuronClient/Json.h`.** `Windows.Data.Json` would have tied the loader to Windows, and the Linux preview and the g++ proof read it too. The JSON reader takes RFC 8259 text, holds a number as a double with whether it was written as an integer, keeps an object's members in order and the last of a repeated key, and refuses nesting deeper than 64. `AddGltfPart` is a pure function over bytes that adds one part to a `ModelTable` exactly as `AddObjPart` did, and `LoadGltfFolder` reads the files in the order of the parts' numbers. A fault names the file and a JSON path, such as `meshes[0].primitives[1].mode`, since a binary file has no lines.

**What it reads.**
- The GLB container, version 2: its JSON chunk, and one BIN chunk, which is buffer 0.
- The default scene's node tree, each node by its translation, rotation and scale, or a matrix, in double precision. Every mesh node's triangles go into the part's space, its normals by the inverse transpose of its transform and made unit. A node whose transform mirrors reverses its triangles' winding, as glTF asks. A node that is exactly the identity leaves its singles untouched, which keeps the seed exact.
- Primitives of mode 4, triangles. POSITION is float32 VEC3; NORMAL is float32 VEC3, or the triangle's flat normal when it is missing. Indices are 8, 16 or 32 bits, or none. Any byteStride and byteOffset is followed.
- C-28's rules for the triangles stand: a normal off unit length by more than 1e-5 is made unit; corners that share a position, a normal and a material are one vertex; a triangle whose cross product is no longer than 1e-9 m² is dropped and counted; a part is all glow or has none; the budget.

**What it refuses,** each with its path: sparse accessors; Draco; any `extensionsRequired`; a mode other than 4; a buffer with a `uri`; an accessor of another type or past its view; a primitive with no material; a material named outside the seven, such as `hull.001`; a colour only a texture gives; a part with no faces.

**What it passes over:** textures, UVs, tangents, skins, animations, cameras and lights (`KHR_lights_punctual`). The renderer draws no texture and has no point light; a light exports from Blender and does nothing yet, which the README says.

**The colours come from the files.** A material's name is one of `hull panel glass lamp truss accent glow`. A surface's colour is its `baseColorFactor` RGB, which Blender writes linear, and the mesh pass reads linear (ADR-072, "light in light"). The lamp's is `emissiveFactor` times `KHR_materials_emissive_strength` where that is not black, otherwise its base colour. Each lamp channel is clamped to 1, because the shader uses the lamp's colour as the light a lit lamp shows and spills on its part, and the screen shows no more than 1. The glow's colour is never read: the game draws the Shield in `SHIELD_GLOW_COLOR`, the [O III] line (D193), and the glow material's name alone marks a part as glow. **There is one palette.** Every part that uses a material gives it the same colour within 1/1000 a channel, or the load fails, naming both files. `ModelTable::palette` holds it, black for a material no part uses, and `BaseScreen` and `ArrivalScreen` hand it to the mesh pass as `MeshScene::materials`. `StationMaterials` is gone, and the theme no longer colours the station.

**The points come from the files.** A named node with no mesh, camera or light is a point: its position in the part's space, and its -Z as a unit direction, both in `ModelTable::attaches`. The game reads two, which `StationParts.h` names in `STATION_REQUIRED_NODES`, and a file without one is refused:

| Part | Empty | Seed point | Its -Z | Read by |
|---|---|---|---|---|
| `CommandCore` | `Lock` | (0, 15, 36) | +Z, out of the face | `SeatShipAt`, Command's berths in `PlaceShips`, and the arrival's dock point and camera |
| `DockArm` | `Berth` | (55, 6, 0) | +X | `PlaceShips`: a ship's tail at the point, its nose and its line out along the point's -Z |
| `ShipyardBay` | `Frame` | (0, 21, 0) | +Y | nothing yet: the ship in build has its place for when the game draws one |

`GameApp::StationGeometry` gathers them with the stack below (`StationGeometryOf`), and a `StationPlan` carries the geometry it was planned by, so the ships, the seat's ship and the camera's reference station use the same. Its default values are the seed's, which only a table made by hand, or none, falls back to. Two simplifications are named, not hidden. First, the lock's direction is not read: Command's berths and the seat's ship take the face as toward +Z, as before. Second, a berth's nose is taken in the plane of the arm, by its yaw, and a point's direction within a millionth of an axis is that axis, so the seed's quaternion dust does not move a ship.

**The stack comes from the files too.** Every part that stacks on the spire carries an empty named `Top` on the axis, at the height the next part stands on; a repeated part's Top also turns the next one by its turn about the axis. A module's foot is the sum of the Tops under it, the keel's and a free site's Collar's included, and its height is the sum its placements give: Command is its core's Top, n - 1 decks' Tops and its cap's. A **socket** is an empty a part carries another on, of which the game reads the height and the turn: the Lab's `Boom1` to `Boom3`, a Depot tier's `Tank1` and `Tank2`, and a Dock hub's `Arm`. A turn is read to the whole degree where it is within a ten-thousandth of one, which a direction held in singles cannot tell apart. The loader refuses a part without the Tops and sockets the game needs (22 entries of `STATION_REQUIRED_NODES` in all), and `Check.py` also refuses a Top or a socket off the axis. The build frame's stretch reads the frame's own Top; the Shield's coil rule reads the capsule's ends and radius from the `ShieldField` part's bounds (`ShieldShape`). What stays in code: the levels, the counts and which parts make a module, the Dock's arms to one side and the other in turn, the stretch rules (the frame's, and the Shield's 600 m), the coils' shares and the Dock's 15 m clearance, the hulls' sizes and the sections' girths, which are not section 4's numbers.

**The seed, and the proof.** `Tools/StationModels/Seed/WriteGlb.py` wrote the 26 files on 16 December 2026 from C-28's OBJ files, read by C-28's reader. Each file is one mesh node with an identity transform, one primitive a run of one material, the corners each run uses, and the singles as they were. The palette is `StationMaterials(DEFAULT_THEME)`'s values; the lamp gives its colour by its emission at strength 1, so its colour is unchanged. The points are the constants above. Three things were proved:
- **The geometry is C-28's, byte for byte.** `GltfModel.py` over the files, and the C++ reader compiled with g++ 13 at -O0 and -O2, each lay the table out as the old baked layout. That is 915,836 bytes with SHA-256 `584cd8c56c5587fe75ea259f994f96ff46d7bccddadde73d6b3b83c0a0907f11`, the C-28 seed's. `Seed/Bake.py --check` on `bpy` 5.3.1 rebuilt the parts and found the files are what it writes, reading back as its table.
- **The palette is `StationMaterials(DEFAULT_THEME)`, bit for bit.** The g++ build of the formula gave the 18 singles the files hold, from hull's `3e1ecf2d 3e3d120b 3e551625` to accent's `3e42d9f3 3ea327de 3ed70e9c`. The MSVC build agreed: `BaseStationTests.TheSeedPaletteIsTheOldThemeColorsToTheBit` compared the real function with the palette the files give, on CI in Debug x64 (run 49729805066), before the function was deleted. Both readers give the same 18 singles from the files.
- **The stack is the constants', bit for bit.** `SeedStackTests` loads the committed files as the client does and enumerates every placement the assembly produces: every module at every level, standing and in its build frame, over a free site, at two turns of the station, 641 placements, and the full station at every highest level. It compares each with the code it replaced, copied with its constants from `GameApp/BaseStation.cpp`, by its bits, so 0 and -0 differ. Every module's height and every section's foot are compared the same way. The test also compares the ships' berths for a Dock of 0 to 5 arms with 14 ships, the seat's ship, and the Shield's coils at 130, 450, 600 and 626 m for levels 0 to 5 with and without a Dock. The home station is 130 m at Command 1 with three free sites and 626 m at every highest level. It passed under g++ on Linux and under MSVC on CI (Debug x64, run 49736866191: "641 placements, each bit-equal to the old constants'"), and the copied constants were then deleted with the test.
- **The points are the constants.** Both readers give `Lock` at (0, 15, 36) facing (0, 0, 1), `Berth` at (55, 6, 0) facing (1, 0, 2.2e-16) and `Frame` at (0, 21, 0) facing (0, 1, 2.2e-16), the dust the quaternion's last bit leaves. The Linux preview of the Dock with its ships, drawn by the new loader and the table's palette, is pixel for pixel the picture C-28 drew.

**A round trip through Blender.** On `bpy` 5.3.1, each file was imported with the importer's defaults and exported with the README's settings: glTF Binary, +Y Up, Apply Modifiers, Normals, no UVs, Materials, no lights. The exports read clean, and every triangle (22,340), material name, colour (to the bit) and empty survives, with the bounds unchanged. Blender changes some things:
- it writes one primitive a material;
- it reorders the nodes;
- it keeps an empty's rotation to a single's precision, so `Berth` faces +X within 1.4e-7 and `Frame` within 3e-7;
- it stores normals to about 1e-4, so corners that were one vertex become two: 22,249 vertices on export would be 23,089 shared, and the parts grow by 5 to 40 per cent, 26,000 vertices in all, a quarter of the budget;
- it writes `emissiveFactor` and no strength extension while the strength is 1.

`Render.py` imports the files with `bpy.ops.import_scene.gltf` and turns Blender's +Z up back to the game's axes. Its eleven pictures match the committed ones within 36 of 255 on a few pixels.

## The figures

Measured, on the committed files:
- **Files:** 26 GLB files of 1,308,184 bytes with the Tops and sockets (1,306,588 before them), from 11,972 (`ShipyardEnd`) to 165,976 (`Settler`). The 26 OBJ files and their MTL were 1,062,015 bytes. The table they read into is 915,836 bytes in the old layout, as before.
- **Counts:** 26 parts, 23,089 vertices and 22,340 triangles; no triangle dropped; six colours; 23 named points, of which 22 are required; a Blender round trip keeps all 23, every position bit-equal.
- **Load time on Linux:** `LoadGltfFolder` over the 26 files, best of 20 on a four-core container: 15.4 ms with g++ -O2, 161 ms at -O0. `Check.py` takes 0.1 s.
- **Load time on Windows, the figure that matters: 57.0 ms in Release.** Measured by the timed test `GltfModelTests.EveryCommittedFileReadsClean`: one cold call of `LoadGltfFolder` over the 26 files beside the test DLL, reading and parsing included, on CI's `windows-latest` x64 runner, in a manual Release run on the branch (run 49731708043). C-28's OBJ files took 43.3 ms and 34.8 ms the same way (ADR-076). The same test in Debug, as every push and pull request builds it, took 601.4 ms and 827.9 ms (runs 49729805066 and 49731698012). Each is one cold call on a shared runner, not a best of several. It is paid once, at launch, before the first frame.
- **The load on the ARM64 tablet** (Snapdragon X), 28 December 2026, `Release|ARM64`, on battery on Windows' Balanced power plan, three launches of new runs, the files most likely in Windows' cache: the parts are read by 115 to 126 ms after the launch, their mipmaps made by 149 to 159 ms, and the station is on the GPU at 173 to 182 ms (ADR-081's timeline).

## What it forecloses

- **The theme no longer colours the station.** A second theme would not recolour it; the files do.
- **No texture is drawn.** A colour only a texture gives is refused rather than drawn white, so the model shows the colour the game will.
- **No extension is required.** A file needing one cannot be read; one that only uses one, such as the emissive strength, can.
- **The lock faces +Z.** Reading its direction would rotate Command's berths and the seat's ship with it, which waits for a design that needs it.

## Done

- `NeuronClient/Json.h`, `.cpp`, and `GltfModel.h`, `.cpp`, which replace `ObjModel`; `ModelTable` with the palette and the points; `StationParts.h` with `STATION_REQUIRED_NODES`.
- `GameApp`:
  - `StationGeometry`, `StationMark` and `StationGeometryOf`, kept in `StationPlan`;
  - `PlanStation` and `ModuleHeightMeters` take the geometry; `StationInstances`, `PlaceShips`, `FramedBerths`, `SeatShipAt`, `StationPitchOnLine` and the arrival's camera read it from the plan, `ArrivalDockPoint` and `ArrivalShipPose` take it;
  - the Shield's coils, radius, strike point and glow read `ShieldShape`, from the `ShieldField`'s bounds;
  - `BaseScreen` and `ArrivalScreen` draw in the table's palette;
  - `Client` loads the files with the points the game needs;
  - `StationMaterials` is gone.
- `NeuronClientTests/GltfModelTests.cpp`:
  - the JSON reader;
  - the square with its colour;
  - every index form, a stride and an offset;
  - a flat normal;
  - a parent's rotation, a translation, a matrix, a scale that is not uniform on the normals, and a mirror;
  - shared corners and a dropped triangle;
  - each fault with its path;
  - the glow rule;
  - the palette, within and beyond the tolerance, and across two files;
  - the lamp's emission;
  - the points, and a missing one;
  - the budget;
  - the committed files.
- `GameAppTests`: the boxed table carries the seed palette, Tops, sockets and points; a test moves the points in a table and finds the ships move with them, and another lengthens Command's decks and moves a boom's socket and finds the stack follows; `SeedStackTests`, for one CI run (49736866191), proved the stack bit-equal to the old constants.
- `Tools/StationModels`: `GltfModel.py`, `Check.py` and `TestCheck.py` in the standard library, and `Render.py` by Blender's glTF importer. `Seed/` gains `WriteGlb.py` and keeps C-28's `ObjModel.py` for its record. The README is rewritten for the Blender flow. `Tools/ScreenPreview`: the driver reads the files with the game's reader, and `Render.py` with the Python one.
- The build copies `GameData/Models/*.glb` by `CopyFileToFolders`, one item a file in both `VectorZero.vcxproj` and `NeuronClientTests.vcxproj`, as Visual Studio keeps them (the owner's list of 17 December 2026, in place of a wildcard): `Build/CheckProjectFiles.py` refuses a project that copies any model and leaves one of the folder's out, names one that is not there, or copies by a wildcard. A new part's file is added to both projects by hand, and CI's step that proves an edited model is copied again reads `Keel.glb`; `.gitattributes` marks `*.glb` binary, and `.gitignore` keeps the folder to the parts' files.

## Amended, 16 December 2026: the files carry the lamps' lights (C-30, ADR-078)

A part's lights are `KHR_lights_punctual` point and spot lights on its nodes (D319, ADR-078), which the loader now reads, where this record passed them over: type, colour, intensity in candela, range, a spot's cone, position and direction. A directional light, a negative intensity, a range of 0 or less, a colour outside 0 to 1 and a cone out of order are refused. A light's node is still no point. `Seed/WriteGlb.py --relight` added 85 seed lights to the 26 files from their own lamp faces; the files are 1,323,948 bytes, the table's SHA-256 is still `584cd8c5…7f11`, and the palette and the points are as they were. Export with Punctual Lights on and Lighting Mode: Standard.

## Amended, 16 December 2026: the files carry images (C-31, ADR-079)

A material's base colour, emission and normal images are read, where this record passed them over (D320, ADR-079): each a PNG in a bufferView, with its sampler's wraps, on TEXCOORD_0, with TANGENT or tangents made at load. A JPEG, WebP or KTX2 image, an image beside the `.glb`, one over 2,048 pixels a side, another coordinate set, `KHR_texture_transform`, a textured material without TEXCOORD_0, two images in one slot of a part and an image on a glow part are refused. "A colour only a texture gives" is still refused, and the fault now names the Mix node that writes the factor (`bpy` 5.3.1). Corners are one vertex when they share a UV and a tangent too. The committed files carry no image: the table's SHA-256 is still `584cd8c5…7f11`. Export with UVs on, Tangents on and Images: PNG.

## Amended, 20 December 2026: the reader holds no budget (D403)

"The budget" leaves C-28's rules for the triangles above, and the tests' list. The reader refuses no set of parts for its size (ADR-072 has what was built and what still bounds a set).
