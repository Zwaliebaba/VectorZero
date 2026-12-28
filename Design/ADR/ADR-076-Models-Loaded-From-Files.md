# ADR-076 — The models are files the game loads at startup

Status: accepted, 16 December 2026. It records C-28, built from D316: the station's and the ships' models are files the owner edits by hand in Blender, and the game reads them (`Design/Game/Station.md`). It amends ADR-072, whose baked table, reader and resource it replaces; its pipeline, light and glow are unchanged. **Amended by ADR-077 (C-29):** the files are glTF 2.0 binaries that give the colours and the points as well as the triangles, read by `NeuronClient/GltfModel.cpp`; this record's format and loader are history, and its copy step, its folder beside the executable and its rules for the triangles stand.

## Context

Until now nobody modelled by hand (ADR-072, `Tools/StationModels`): each of the 26 parts was a function in a Blender script, `Bake.py` baked them into one binary table, NeuronClient/Model/StationParts.bin, and the executable carried that table as a resource. A change to a shape was a change to code. The owner now wants to shape the parts in Blender, by hand, and see the result in the game without a programmer between the two.

Four conditions shaped the change:
- **Nothing that draws the station may change.** `MeshPipeline::Create`, `BaseStation`, `ShieldGlow`, the arrival and the preview all take a `ModelTable`; the loaded table must have exactly the shape the old reader produced.
- **No third-party code (R14).** A glTF or FBX library is not Microsoft's; the reader is ours.
- **A model that cannot be read stops the game, as C-23 made a table that cannot be read stop it,** and now says which file and which line.
- **The save, the deterministic core and the wire do not change.** Nothing in `CommonLogic` or `GameLogic` reads a part's geometry: neither includes `ModelTable.h`, `StationParts.h` or `ObjModel.h`, and neither references `NeuronClient`, as `Build/CheckProjectFiles.py`'s edge table holds.

## Decision

**One Wavefront OBJ file a part, in `GameData/Models/`, named as in `Tools/StationModels/PartNames.py`, and one shared `Materials.mtl`.** OBJ is text, so a change to a model is a diff git can show, Blender reads and writes it with its own importer and exporter, and a reader fits in some five hundred lines. glTF was the other candidate: binary buffers in a JSON wrapper, a larger reader, and a diff nobody can read. The units are metres and the axes glTF's, which Blender's OBJ importer and exporter map with forward -Z and up Y; `Tools/StationModels/README.md` gives the settings.

**The materials are names.** A face takes its material from the last `usemtl`, which must be one of `hull panel glass lamp truss accent glow`, in the order of their numbers. `Materials.mtl` gives each the colour the game draws it in, so that Blender shows the parts as the game does; the game reads only the names.

**The reader, NeuronClient/ObjModel.h until ADR-077 replaced it, is a pure function over text** that adds one part to a `ModelTable`, after the parts before it, as the baker laid them out: the part's indices count from 0, `baseVertex` is where its vertices begin, and the bounds are its vertices'. `LoadObjFolder` reads the files in the order of the parts' numbers. Its rules:
- `v`, `vn`, `f` in the forms `v`, `v/vt`, `v//vn` and `v/vt/vn`, negative indices, polygons of three corners or more, `usemtl` and comments are read; `vt`, `o`, `g`, `s`, `mtllib`, `l` and any other keyword are passed over.
- A polygon is cut into triangles by ear clipping in the plane of its Newell normal, the first ear after the first corner each time, so a concave polygon is cut correctly and a convex one becomes a fan from its first corner. Triangulating in Blender is therefore optional.
- A face with no `vn` gets its flat normal. A `vn` further than 1e-5 from unit length is made unit, so Blender's four decimals read clean, and one of zero length is a fault.
- Corners that share a position, a normal and a material are one vertex, in the order they are first used, as the baker did.
- A triangle whose cross product is no longer than 1e-9 m² is dropped and counted, not refused, since Blender exports such triangles.
- A fault names its line: a material outside the seven, a face before any `usemtl`, an index out of range, a number that is not one or is not finite as a single, a face with normals at some corners only, a part with no faces, a part with some faces of glow and some not, and the budget of ADR-072 over all the parts so far, 100,000 vertices and 3,000,000 bytes as the old layout would hold them.

**`Tools/StationModels/Seed/ObjModel.py`, then beside `Check.py`, applies the same rules in plain Python,** in the same order, so `Check.py` can say on Linux, without Blender and without the game, whether the committed files read clean; CI's Linux job runs it and `TestCheck.py`, which holds the mirror to the same cases as `ObjModelTests`.

**Where the files live.** The build copies the `.obj` files and `Materials.mtl` to `$(OutDir)GameData\Models\`, from `VectorZero.vcxproj` and from `NeuronClientTests.vcxproj`, whose test reads them, by the project system's own `CopyFileToFolders` items, their sources named relative to the project file. A copy step after the build would not do: Visual Studio's fast up-to-date check skips the build of a project whose code has not changed, so the owner's loop of export and F5 would run the old model. `CopyFileToFolders` writes tracking logs that the check reads, so a changed model is a reason to build, and the build copies it. CI's app leg holds this on a built tree: every copy is its source, a tracking log names a model, and a model changed with no code changed is copied by the next build. `Client::CreateStation` finds the folder from the executable's own path, `GetModuleFileNameW`, never the working directory. CI's artifact carries the folder beside `VectorZero.exe`. The resource and its script, VectorZero/VectorZero.rc, `ReadModelTable`, `ModelFault` and their tests are gone; `StationParts.h` is now edited by hand, with `STATION_PART_NAMES` beside the enum, and `Check.py` holds both equal to `PartNames.py`.

**The seed, and the proof that it is faithful.** Tools/StationModels/Seed/WriteObj.py, since removed, wrote the 26 files and the MTL once, on 16 December 2026, from the table as the scripts last baked it; `Bake.py --check` on `bpy` 5.3.1 confirmed first that the committed table was the scripts' output. Every number is the shortest decimal that reads back as the same single, and a face whose vertices another face already uses (the back of a card two faces thick) gets copies of its own, which Blender's importer would otherwise drop and which the reader merges again by value. On 16 December 2026, three readings of the seed gave the old table byte for byte, all 915,836 bytes, SHA-256 `584cd8c56c5587fe75ea259f994f96ff46d7bccddadde73d6b3b83c0a0907f11`, 64-bit FNV-1a `0xcf466d7c1e8d5437`:
- `ObjModel.py` over the files, laid out as the old table;
- the C++ reader, compiled with g++ 13 at -O0 and -O2 on Linux, laid out the same way; and on Windows, in Debug and in Release on CI (runs 49713132780 and 49714513860, at commit `ccbf1e0`), a test that compared each part's counts and the FNV-1a of the table in the old layout with the old file's;
- `Seed/Bake.py --check`, which builds the parts in Blender again, finds the committed files are what it writes, and reads them back as its table.

That test was removed once the proof was taken: the files are the source now, and a pin on the seed would fail on the owner's first edit. This paragraph is the record of the seed.

A round trip through Blender 5.3.1, importing each file and exporting it with the README's settings, reads clean under the reader: all 22,340 triangles, none dropped, the bounds within 31 µm, 22,249 vertices where the seed has 23,089, because the exporter rounds normals to four decimals and corners that then agree are shared. `Render.py` now imports the files with Blender's importer, and its eleven pictures match the committed ones (the largest difference 36 of 255 on a few pixels, the mean under 0.001), so they were not committed again.

**The scripts are retired.** The part scripts, `Kit.py`, `Assembly.py` and `Bake.py` are in `Tools/StationModels/Seed/`, whose README says they ran once and that running `Bake.py` again would overwrite every hand edit. `Assembly.py` is kept as the record of section 4's tables, which `Render.py` still uses to place parts; the game does not import it.

## The figures

Measured, on the committed files:
- **Files:** 26 OBJ files of 1,061,000 bytes, from 5,454 (`DockArm`) to 186,123 (`ShieldField`), and `Materials.mtl` of 1,015 bytes. The table they read into is 915,836 bytes in the old layout, as before.
- **Counts:** 26 parts, 23,089 vertices and 22,340 triangles, a quarter of the vertex budget and a third of the byte budget; no triangle dropped.
- **Load time on Linux:** `LoadObjFolder` over the 26 files, best of 20 runs on a four-core container, 12.6 ms compiled with g++ -O2 and 127 ms at -O0. `Check.py` takes 0.16 s.
- **Load time on Windows, the figure that matters:** **43.3 ms and 34.8 ms in Release**, on two runners, measured by the timed test of the committed files in `ObjModelTests` (then named `TheCommittedFilesReadCleanAndAreTheSeedTable`, now `EveryCommittedFileReadsClean`), which times one call of `LoadObjFolder` over the 26 files copied beside the test DLL, reading and parsing included, on CI's `windows-latest` x64 runner, in a manual Release run on the branch (run 49714513860, its first attempt and the re-run of its x64 leg). The same test in Debug, as every push and pull request builds it, took 587.5 ms (run 49713132780): the debug standard library's checked iterators and `std::map` dominate. Each is one cold call, not a best of several. The first attempt's leg failed afterwards in the application smoke test, inside the harness's `ReadProcessMemory` of a debug string (Windows error 299, after the game had drawn its frames and its station pass); the re-run passed, and main's last Release run passed the same step. It is paid once, at launch, before the first frame.
- **The load on the ARM64 tablet** (Snapdragon X), 28 December 2026, `Release|ARM64`, on battery on Windows' Balanced power plan, three launches of new runs, the files most likely in Windows' cache: the parts are read by 115 to 126 ms after the launch, their mipmaps made by 149 to 159 ms, and the station is on the GPU at 173 to 182 ms (ADR-081's timeline).

## What it forecloses

- **The executable no longer stands alone.** It needs `GameData\Models` beside it; a copy of `VectorZero.exe` alone stops at launch, naming the first missing file.
- **No hot reload.** The files are read once, at startup; an edit is seen at the next launch.
- **The models are not a format of their own.** A feature OBJ cannot carry, such as a second set of normals or a vertex colour, needs a new decision; colours and texture coordinates in a file are passed over.

## Done

- NeuronClient/ObjModel.h and .cpp, since replaced: the reader; `ModelTable.h`, `.cpp`: the types alone.
- `GameApp/Client.cpp`: the folder found from the executable, the files read, and the stop naming file and line.
- `NeuronClientTests/ObjModelTests.cpp`: every form, negative indices, a fan and a concave polygon in two planes, shared corners, flat and long normals, dropped triangles, each fault with its line, the glow rule, a part after another, the budget, a missing file, and the committed files: each reads clean, none is empty, no triangle is dropped, and the whole is within the budget.
- `Tools/StationModels`: `ObjModel.py`, `Check.py`, `TestCheck.py`, `Render.py`, the README, and `Seed/` with `WriteObj.py`; `Tools/ScreenPreview`: the driver reads the files with the game's reader, and `Render.py` with the Python one.
- `.github/workflows/build.yml`: the artifact carries the models, and the Linux job's steps are renamed for them.

## Amended, 16 December 2026: the models are glTF (C-29, ADR-077)

The owner chose glTF 2.0 over OBJ the same day (D317), so that the files give the six surface colours and the points ships stand by as well as the triangles. ADR-077 records it. Each part is now `GameData/Models/<Part>.glb`, written from these OBJ files, which are gone, and read by `NeuronClient/GltfModel.cpp` with a JSON reader of our own. What this record decided for the triangles stands: one file a part, the folder copied beside the executable by `CopyFileToFolders`, found from the executable's own path, corners shared by value, triangles with no area dropped and counted, glow all or none, the budget, and a fault naming the file. The seed's proof here stands as the record of C-28's seed: the glTF files read back as the same table, the same SHA-256.
