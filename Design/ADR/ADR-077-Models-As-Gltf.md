# ADR-077 — The models are glTF files that give the colours and the points

Status: **draft, 16 December 2026, for the leader's review.** It records C-29, built from the owner's decision of 16 December 2026 that the station's and the ships' models are glTF 2.0, that their files give the six surface colours, and that the places ships stand by are named points in them; the leader records it in the log and in `Design/3DPlan.md`. It supersedes ADR-076's format and loader, and amends ADR-072's materials.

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

`GameApp::StationPoints` gathers them (`StationPointsOf`). Its default values are the seed's, which only a table made by hand, or none, falls back to. Two simplifications are named, not hidden. First, the lock's direction is not read: Command's berths and the seat's ship take the face as toward +Z, as before. Second, a berth's nose is taken in the plane of the arm, by its yaw. The modules' heights, the order of the stack and the hulls' sizes stay in code: they are the station's layout, not a part's shape.

**The seed, and the proof.** `Tools/StationModels/Seed/WriteGlb.py` wrote the 26 files on 16 December 2026 from C-28's OBJ files, read by C-28's reader. Each file is one mesh node with an identity transform, one primitive a run of one material, the corners each run uses, and the singles as they were. The palette is `StationMaterials(DEFAULT_THEME)`'s values; the lamp gives its colour by its emission at strength 1, so its colour is unchanged. The points are the constants above. Three things were proved:
- **The geometry is C-28's, byte for byte.** `GltfModel.py` over the files, and the C++ reader compiled with g++ 13 at -O0 and -O2, each lay the table out as the old baked layout. That is 915,836 bytes with SHA-256 `584cd8c56c5587fe75ea259f994f96ff46d7bccddadde73d6b3b83c0a0907f11`, the C-28 seed's. `Seed/Bake.py --check` on `bpy` 5.3.1 rebuilt the parts and found the files are what it writes, reading back as its table.
- **The palette is `StationMaterials(DEFAULT_THEME)`, bit for bit.** The g++ build of the formula gave the 18 singles the files hold, from hull's `3e1ecf2d 3e3d120b 3e551625` to accent's `3e42d9f3 3ea327de 3ed70e9c`. The MSVC build agreed: `BaseStationTests.TheSeedPaletteIsTheOldThemeColorsToTheBit` compared the real function with the palette the files give, on CI in Debug x64 (run 49729805066), before the function was deleted. Both readers give the same 18 singles from the files.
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
- **Files:** 26 GLB files of 1,306,588 bytes, from 11,900 (`ShipyardEnd`) to 165,976 (`Settler`). The 26 OBJ files and their MTL were 1,062,015 bytes. The table they read into is 915,836 bytes in the old layout, as before.
- **Counts:** 26 parts, 23,089 vertices and 22,340 triangles; no triangle dropped; six colours and three points.
- **Load time on Linux:** `LoadGltfFolder` over the 26 files, best of 20 on a four-core container: 15.4 ms with g++ -O2, 161 ms at -O0. `Check.py` takes 0.1 s.
- **Load time on Windows, the figure that matters: 57.0 ms in Release.** Measured by the timed test `GltfModelTests.EveryCommittedFileReadsClean`: one cold call of `LoadGltfFolder` over the 26 files beside the test DLL, reading and parsing included, on CI's `windows-latest` x64 runner, in a manual Release run on the branch (run 49731708043). C-28's OBJ files took 43.3 ms and 34.8 ms the same way (ADR-076). The same test in Debug, as every push and pull request builds it, took 601.4 ms and 827.9 ms (runs 49729805066 and 49731698012). Each is one cold call on a shared runner, not a best of several. It is paid once, at launch, before the first frame.
- **Not measured:** the load on the ARM64 tablet, which is the owner's device run (AGENTS.md section 3).

## What it forecloses

- **The theme no longer colours the station.** A second theme would not recolour it; the files do.
- **No texture is drawn.** A colour only a texture gives is refused rather than drawn white, so the model shows the colour the game will.
- **No extension is required.** A file needing one cannot be read; one that only uses one, such as the emissive strength, can.
- **The lock faces +Z.** Reading its direction would rotate Command's berths and the seat's ship with it, which waits for a design that needs it.

## Done

- `NeuronClient/Json.h`, `.cpp`, and `GltfModel.h`, `.cpp`, which replace `ObjModel`; `ModelTable` with the palette and the points; `StationParts.h` with `STATION_REQUIRED_NODES`.
- `GameApp`:
  - `StationPoints` and `StationPointsOf`;
  - `PlaceShips`, `FramedBerths`, `SeatShipAt` and the arrival's `ArrivalDockPoint`, `ArrivalShipPose` and `ArrivalViewAt` take the points;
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
- `GameAppTests`: the boxed table carries the seed palette and points; a test moves the points in a table and finds the ships move with them.
- `Tools/StationModels`: `GltfModel.py`, `Check.py` and `TestCheck.py` in the standard library, and `Render.py` by Blender's glTF importer. `Seed/` gains `WriteGlb.py` and keeps C-28's `ObjModel.py` for its record. The README is rewritten for the Blender flow. `Tools/ScreenPreview`: the driver reads the files with the game's reader, and `Render.py` with the Python one.
- The build copies `GameData/Models/*.glb` by `CopyFileToFolders`, and CI's step that proves an edited model is copied again reads `Keel.glb`; `.gitattributes` marks `*.glb` binary, and `.gitignore` keeps the folder to the parts' files.
