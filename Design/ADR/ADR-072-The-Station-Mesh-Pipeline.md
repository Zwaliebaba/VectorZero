# ADR-072 — The station's mesh pipeline: a depth buffer, lit triangles and the baked table

Status: **draft, 15 December 2026, for the leader's review.** It records the spike of C-14 (`Design/Archive/3DPlan.md`, section 8), which D299 put before G0's build is cut. It was written and tested on Linux, where there is no Direct3D, and compiled by CI; the tablet's first figures, on battery, are in it since 28 December 2026, and nothing from the x64 PC but the Shield's. Every other figure that needs hardware reads "not yet measured", and the owner fills them from the base screen, by `--frame-log` and PIX, on an x64 PC and on the ARM64 tablet. The record is not accepted until they are. **Amended for the Shield's glow (C-21, D305, D306)**, below; **by ADR-076 (C-28):** the table is no longer baked into the executable but read at startup from one OBJ file a part in GameData/Models, which the owner edits in Blender, and the sections "The baked table", "The reader" and "The table is a resource of the executable" are history; **by ADR-077 (C-29):** the files are glTF and give the six materials' colours, which were the theme's here (`StationMaterials`, section "Amended, 15 December 2026: light in light"), and the points ships stand by; and **by D308 (C-23):** the developer bench this record built is gone, with `--station` and `--station-msaa`; the base screen is the station at every launch, and a table or a pipeline that cannot be made stops the launch. **By ADR-078 (C-30, D319):** the lamps' lights light what is round them and cast shadows, and every face's tenth of the lamp's colour (section "The light") is gone. **By ADR-079 (C-31, D320):** a part may carry a base colour, an emission and a normal map, and the vertex is 52 bytes.

It adds to ADR-045's renderer and takes nothing from it. Its last line of "What it forecloses", "No depth buffer", now holds for everything but a mesh pass.

## Context

D296 makes a base a station in orbit, drawn in 3D, and D297 makes the station and the ships models that a tool bakes into the build. The renderer could not draw one:
- every pipeline had its depth test off and drew instanced quads (`Renderer.cpp`, ADR-041, ADR-045);
- the executable carried no asset but the glyph atlas;
- the cost of depth and lit triangles on the tablet was not known, and an ADR's figures are measured (AGENTS.md, section 6).

Four conditions shaped the build:
- **The default game must not change.** The six pipelines draw as they did, and a launch without the new option makes no depth buffer.
- **The executable is built from the Windows SDK and nothing else (R14).** It reads no model format. Blender and glTF are tools.
- **Nothing is loaded from disk at run time** (AGENTS.md, section 2), so the models are inside the executable.
- **Two sessions build to one layout.** C-15 writes the Blender scripts and the baker while this is built. The leader fixed the table's layout for both.

## Decision

### The baked table

One file, NeuronClient/Model/StationParts.bin until ADR-076 retired it, little-endian, written by a tool and committed. This is the leader's layout, unchanged:

```
Header, 16 bytes
  char     magic[4]      "VZM1"
  uint32   partCount
  uint32   vertexCount
  uint32   indexCount
Parts, partCount records of 48 bytes
  uint32   partId        a value of enum class StationPart
  uint32   firstIndex    into the index table
  uint32   indexCount    a multiple of 3
  int32    baseVertex    added to each index
  float    boundsMin[3]  metres, in the part's own space
  float    boundsMax[3]
  uint32   reserved[2]   zero
Vertices, vertexCount records of 28 bytes
  float    position[3]   metres, in the part's own space
  float    normal[3]     unit length
  uint32   material      0 hull, 1 panel, 2 glass, 3 lamp, 4 truss, 5 accent, 6 glow
Indices, indexCount values of uint32
```

- **Conventions are glTF's:** right-handed, +Y along the spire toward the mast, a front face counter-clockwise. A part that stacks has its origin on the axis at its lower face. A ship's origin is its centre, its nose toward -Z.
- **The same tool writes `NeuronClient/StationParts.h`,** generated and committed: `enum class StationPart : std::uint32_t` in namespace `NeuronClient`, one name a part, so the C++ and the table cannot disagree.
- **The tool is C-15's baker,** `Tools/StationModels/Seed/Bake.py` since ADR-076, and the table is its: 26 parts, 23,089 vertices and 22,340 triangles in 915,836 bytes, counted by its own `Check.py` after C-21 (before it, 26,292 vertices and 19,940 triangles in 976,720 bytes). `Tools/StationModels/README.md` says how each module is assembled from them.
- **A lamp's light is not in the table.** The table marks which faces are lamps; the game sets how far a drawn part's lamps are lit.
- **The budget** for everything together is 100,000 vertices and 3 MB. The baker refuses to write more.

### The reader

**`NeuronClient::ReadModelTable` (`ModelTable.h`, `.cpp`) reads the table and checks it. It has no Windows in it.**

**It lives in `NeuronClient`, and this is why:**
- The renderer that draws the table is `NeuronClient`'s, and the view that places the parts is `GameApp`'s. `GameApp` may reference `NeuronClient`, and never the reverse (ADR-001), so the reader sits in the lower of the two.
- `NeuronCore` is shared with the server, which draws nothing. A reader of meshes there would be an engine piece the server half carries for no use.
- It builds on Linux with the rest of the portable code: `Tools/ScreenPreview/Build.py` compiles every `NeuronClient` source that is not Direct3D or Win32, and `ModelTable.cpp` is one of them.

**The reader carries a part's id and does not know its name (R9).** `ModelPart::partId` is a number to the engine. `StationParts.h` names a game's thing in an engine folder because the layout puts it there; the reader and the pipeline do not include it. Only `GameApp` does.

**What is accepted can be drawn without another check.** The reader copies the records out, so nothing depends on how the bytes it was given are aligned, and refuses a table for any of these:

| Fault | What is wrong |
|---|---|
| `TooShort` | fewer than 16 bytes |
| `BadMagic` | not "VZM1" |
| `CountsPastEnd` | the header's counts need more bytes than there are, or fewer. The size is exact: a byte left over is refused too |
| `NotWholeTriangles` | a part's indexCount is not a multiple of 3 |
| `PartPastIndices` | a part's run of indices ends beyond the index table |
| `IndexOutOfRange` | an index, with its part's baseVertex added, names no vertex |
| `BadMaterial` | a vertex's material is not 0 to 6 |
| `MixedGlow` | a part has faces of the glow material and faces of another (C-21) |

The sum of the counts is taken in 64 bits, so three counts of 32 bits cannot wrap it. The last two are beyond the brief's four: the pixel shader indexes six colours by the material, and a part is drawn by one pipeline or the other, the solids' or the glow's. The reader marks each part all of glow (`ModelPart::glow`), and the pipeline sends it to the glow's pass by that mark alone.

The reader does not check that a normal is unit length, that `reserved` is zero, or the budget. The pixel shader normalizes, and `Tools/StationModels/Check.py` holds all three and more over the committed file. The Linux job of CI runs that check on every change.

### The table is a resource of the executable

**VectorZero/VectorZero.rc, until ADR-076 removed it, named the committed file as `STATIONPARTS RCDATA`, and the client finds it with `FindResourceW`.** The resource compiler reads the `.bin` as it lies and the linker puts it in the image, where it is mapped with the code. Nothing is read from disk.

The alternative was a generated byte-array source, as the shaders are. It was set aside:
- **The table would be in the tree twice,** as the `.bin` and again as text several times its size, and the two could disagree. A resource has the one file.
- **The baker writes two files, and the layout names them.** A byte array would be a third file for it to write, or a build step that needs Python on every machine that builds. The resource compiler is part of the toolset already.
- **A large array literal is slow to compile.** The budget is 3 MB.

What the choice costs:
- **A resource belongs to the executable, not to a library.** A test DLL and the native preview driver (`Tools/ScreenPreview/NativePreview.cpp`) link the libraries and have no table. The pipeline is therefore made only when asked for, and the reader's tests build their tables in the test.
- **It is the first `.rc` in the tree,** and `Build/CheckProjectFiles.py` does not check a `ResourceCompile` item against its `.filters`. The item is in both by hand.

### The plain parts that came first

The pipeline was first built on five plain parts from a generator of its own, a script named PlainSpire beside C-15's, so that it need not wait for C-15. C-15's table arrived through the same layout before this record was reviewed, and replaced them with no change to the reader. The vertex shader gained the inverse transpose, for the parts C-15 stretches. The generator and its output are gone from the tree; they are in git at `acc11d7`.

### The pipeline

**`NeuronClient::MeshPipeline` (`MeshPipeline.h`, `.cpp`) is the depth buffer and the one lit pipeline.** The renderer owns one and makes it only through `Renderer::CreateMeshes`. Until that is called the renderer has no depth buffer, and a mesh pass in a draw list is drawn as nothing.

**A mesh pass is a batch of the draw list,** `BatchKind::Meshes`, so it is drawn where the screen put it: after what the list drew before it and before what it draws after. `DrawList::DrawMeshes(scene, instances)` adds one. The developer view draws Cradle's disc, then the station, then the interface, and the batches come in that order.

**What a pass does:**
1. clears its depth buffer, which is the pass's alone: nothing else in the frame has a depth;
2. sets a root signature of its own. The shapes' root signature does not allow an input layout, and a vertex buffer needs one;
3. binds the table's vertices and indices, which were uploaded once;
4. draws each solid part with one `DrawIndexedInstanced`, its place and its lamps sent as 16 root constants. A part's place is three rows of four: it may be moved, turned and stretched, as the build frame and the Shield are stretched along the spire;
5. then, if the pass has any part of glow, sets the glow's pipeline and draws those (C-21, below);
6. gives the frame's render target back with no depth.

The renderer then sets its own root signature, heap, constants and topology again, as they were before the first batch.

**The states:**
- depth test on, write on, nearest wins, in a `D32_FLOAT` buffer cleared to 1;
- a front face counter-clockwise and the back not drawn, as the table's conventions have it;
- opaque: a solid covers what is behind it.

**The geometry is uploaded once.** The table's vertex record is the vertex buffer's, 28 bytes, as it lies. Both buffers are the GPU's own (default heap); the first pass copies them from one upload buffer, which is let go once every frame that could still read it has been waited for. They are not left in upload memory, so that a PC with a separate graphics card measures what the game would ship.

**A normal is carried by the inverse transpose.** `MeshVS.hlsl` takes the cross products of the place's three rows, two by two, which are the inverse transpose times the rows' determinant, and the pixel shader makes the result unit again. So a stretched part is lit as its stretched shape, at the cost of three cross products a vertex. A mirrored part, whose determinant is negative, would be lit inside out; nothing is mirrored.

**Feature level 11_0 stays the minimum.** The shaders are compiled into the executable by `FXCompile` like the others: `MeshVS.hlsl`, `MeshPS.hlsl`, for the resolve `MeshResolveVS.hlsl` and `MeshResolvePS.hlsl`, and for the glow `MeshGlowVS.hlsl` and `MeshGlowPS.hlsl`. No package is added.

### The light

`MeshPS.hlsl` lights a face by four things:
- **one directional light, the star;**
- **a dim fill from the body below,** the light Cradle gives back;
- **a little that reaches every face,** 3.5%, as the planets' night side keeps (ADR-041);
- **the part's lamps,** by a factor from 0 to 1 that the game sets for each drawn part. A lit lamp is its own colour whatever falls on it. A lit window shows 55% of the lamps' colour, and every other face of a lit part takes 10% of it, so that a lit deck reads as lit from its dark side.

**A material is a flat colour, one of six, and the game sends the six.** The base screen takes them from the theme's colours (`Ui.h`): steel for the hull and the truss, a darker plate, deep space for glass, amber for a lamp, steel blue for the accent. `DesignTokens.h` holds motion and measures and no colour, so no colour token was there to fit; the lamps' rise takes its time from `MOTION_CHANGE_FLASH_SECONDS`.

There are no shadows and no textures. A face on the night side is close to the sky's own colour, which is the silhouette `Game/Station.md` section 3 asks for.

### Anti-aliasing

**Four samples a pixel is built into the pipeline, because it was a small addition:** one more colour target and a resolve of two short shaders.

- Made with four samples, a pass draws the solids into a target of four samples a pixel, cleared to nothing, with a depth buffer of four samples.
- `MeshResolvePS.hlsl` then lays the mean of each pixel's samples over the frame. A sample a solid covered is opaque and one it did not is nothing, so the mean is the solid's colour premultiplied by how much of the pixel it covers.
- `ResolveSubresource` was not used: it writes whole pixels, and would wipe the body's limb and the sky the station stands over. The alternative, the whole frame at four samples, would make every pipeline pay for what only the solids need.
- Where a device cannot give four samples of the back buffer's format, the pipeline draws at one.

Made with one sample, none of this is made: no second target, no resolve pipeline, no table in the root signature.

**The base screen draws at four samples a pixel** since 28 December 2026 (D453, below), and at one under `--dev --no-msaa`. It drew at one until then, by a constant in `GameApp/Client.cpp`.

### The developer view, removed

C-14 built a bench, `GameApp::StationSpike` behind `--dev --station`, that drew the heaviest station the table can make (Depot 6 to Array 4 with a ship at every arm, 52 draws and 34,152 triangles, 58 and 38,856 with the Shield) over Cradle's disc, with keys to light it, turn it, hide it, count 120 frames and draw the Shield, and a readout of its frames' cost. D308 removed it, its options and its tests: what is left to measure on a device is measured on the base screen. It is in git at `64cae99`.

### The Shield's glow (C-21)

D305 draws the Shield as a magnetic field seen by the plasma it holds, and D193 holds the picture to the physics. The field cannot be seen, so nothing of it is drawn: what is drawn is the faint emission of the thin plasma shell it holds.

**The capsule.** `ShieldField`, part 17, takes the lattice's envelope: a cylinder between two half spheres, 280 m across and 650 m long, from 25 m below the keel's foot to 25 m above the mast's head on the 600 m station it is made for. The game stretches it along the spire as it stretched the ribs, so round the full station of 626 m it is 280 m across and 678 m long, its caps a little longer than round. It is 64 faces round and 12 rings a cap: 1,538 vertices and 3,072 triangles. Its every face is the seventh material, glow. The Dock's longest ships still reach past it: the settler's nose is about 175 m from the axis.

**The coils.** A field needs the current that makes it (D193), and a level is seen as a count (D302), so part 18, once a hoop of the lattice, is `ShieldCoil`: one superconducting loop 250 m across, round the spire inside the capsule, its winding and cryostat drawn as one tube 1 m thick, of the dark panel metal so that it reads as structure behind the glow and not as the Shield itself (D310), and no lamp; 768 vertices and 1,536 triangles. A Shield has a coil a level. They stand along the capsule's straight length, each in the middle of an equal share of it, as a long coil's turns do, which draws the field out along the spire; the shares step over the Dock's sections and 15 m either side, because the docked ships reach out past 125 m (`ShieldCoilHeights`, `GameApp/ShieldGlow.h`, as `Tools/StationModels/Seed/Assembly.py`'s `CoilHeights`). On the full station Shield 5's coils stand at 150, 209, 268, 417 and 476 m. The coils carry no support to the spire: a strut from every coil to the axis would cross the sections. The glow is also a little brighter at a higher level, but the count is what reads.

**A short station's Shield.** Round a station shorter than the 600 m it is made for, the capsule and the coils are drawn narrower as well as shorter, by the station's share of 600 m and never under a half (`ShieldAcrossShare`): the first week's base, under 300 m tall, has a Shield 140 m across with coils 125 m across, which still clears its keel's 94 m. The shader takes the shell's radius from the scene (`MeshScene::eye`'s fourth), so its path through the wall and the field's reach follow.

**On the base screen.** `BaseScreen::ShowShield` adds the Shield to the station's pass once its level, the snapshot's `walls`, is above 0: the capsule, a coil a level up to five, both turned with the station, and the glow's scene from the camera's place (`StationCamera::Eye`) and the screen's clock. `BaseScreen::StrikeShield` lays a strike on it, round the axis and up the capsule, on that clock; a siege's fire is to call it at C-17, and the preview's scenario does now.

**The pass.** A second pipeline state in `MeshPipeline`, on the same root signature and input layout, draws the parts of glow after every solid of the pass:
- depth test on, nearest wins, against the solids' depth, and depth write off: the glow is hidden behind a solid and is never a surface;
- no face culled: a thin shell is seen from either side, and its far wall's light reaches the eye where no solid hides it;
- light added: colour `ONE`, `ONE`; alpha `ZERO`, `ONE`, so the alpha is left as it is;
- at four samples a pixel when the solids are. It draws into the same target of four samples, cleared to nothing, and the resolve's premultiplied blend then adds the glow to the frame wherever no solid covers it and over the solids where one does: a pixel's mean is the solids' colour by their coverage plus the glow, and the frame is kept by one less the coverage. Nothing in the resolve changed.

`MeshScene` grows from 240 bytes to 304 by four rows the glow alone reads: the camera's place, the line's colour with the shell's brightness at rest, the field's middle with the seconds its plasma has drifted, and the last strike with its age. `MeshVS.hlsl` and `MeshPS.hlsl` read the first 240 as before.

**What `MeshGlowPS.hlsl` draws**, each from the physics:
- **An optically thin shell.** What reaches the eye is the emission summed along the line of sight. Through one wall of thickness t on a radius R, a line of sight at angle θ to the normal runs a chord of length R(cos θ − √((1 − t/R)² − sin² θ)), which is t face on, rises to √(2Rt − t²) just inside the rim, and falls to nothing at the outer edge. The shader takes R = 140 m and t = 10 m, so the rim is about 5.2 times as bright as the face, and the edge needs no smoothing. This is the brightening toward the rim that a fresnel term only imitates.
- **A dipole along the spire.** Its lines lie in planes through the axis, so on the shell they run from pole to pole, and the plasma's filaments lie along them: value noise of 56 cells round the axis, with a finer set of 151, and three changes of brightness from pole to pole. A filament is a cell's value to the fourth power over an even haze of 0.25, by a gain of 4.64, so that the drift reads on a tablet without the shell growing brighter (D310): the shell's mean stays 0.90 of its level's brightness, as it was, while the brightest hundredth of the shell stands 2.67 times its median, where it stood 1.68, and a filament at its fullest 19.6 times the bare haze, where it stood 5.0 (the cube over a haze of 0.5 by a gain of 2). Counted over 400,000 points of the preview's mirror of the shader.
- **The drift.** Trapped particles drift round the axis by the gradient and curvature of the field, faster on lines that reach farther out (the drift's angular rate grows with L). The shader turns the filaments once in two minutes on the lines at the waist and up to twice as fast where L is twice the waist's. A filament lives 20 s and two generations cross-fade, half a life apart, so the shear never winds up: a slow swirl, not noise boiling in place.
- **The field's equator.** Trapped plasma gathers there, so the shell is brightest round its waist and a third as bright at the poles.
- **A strike.** Fire or debris heats the plasma where it lands. The heat runs along the field's line at 200 m/s both ways and across it at 10 m/s, dims as it spreads, and is gone in exactly 1 s. Its light is the same line, brighter.
- **Eight bits.** The light is rounded up or down to the frame's levels by chance, in proportion, so a glow of a few levels does not band; nothing is ever subtracted.

**The colour is [O III] at 500.7 nm.** The shell is held round a station orbiting an ice moon, so its plasma is mostly the oxygen and hydrogen sputtered from the ice. At the densities a field holds, far below any laboratory's, the forbidden doublet of doubly ionized oxygen at 500.7 and 495.9 nm is the strongest visible emission, as in a planetary nebula. Hydrogen's Balmer lines are there too but weaker at these temperatures; the colour is the doublet's, both lines the same hue. The line's chromaticity, from the CIE 1931 functions at 500.7 nm and taken to sRGB, lies outside sRGB's gamut, so white is added until it is inside: linear (0, 1, 0.665), (0, 1, 0.835) on the display (`SHIELD_GLOW_COLOR`, `GameApp/ShieldGlow.h`). Its hue, 170°, is 11° from the theme's positive green #79B5A0 (D207), and it reads as the theme's own: a Shield that stands is what runs as it should. It is never the only sign of a state: the Shield's dome and its label stay (D198, D201).

**How bright.** The game sends the shell's brightness at rest by the Shield's level, from 0.003 at level 1 to 0.005 at level 5: a stronger field holds more plasma. At level 5 the shell is about 2.5 of the frame's 255 steps face on, through both walls, and about five times that at its rim. Almost unseen, as D305 asks.

### How the pass is timed

**The pipeline has two timestamp queries of its own for each frame in flight,** one before the pass and one after it, the resolve included. They are resolved into a readback buffer and read when the same frame in flight comes round, after the swap chain has waited for it, as the frame's own are (`SwapChain.cpp`). A queue that cannot time itself still draws, and `--frame-log` writes "-".

Two cautions for whoever reads the figures:
- **A GPU that defers its work,** as a tile-based one does, may not do a pass's work between the pass's two timestamps. PIX is the cross-check: a GPU capture of the base screen times the "Draw Meshes" event the renderer puts round every mesh batch, from what the GPU did, whatever it defers.
- **A frame at rest is a frame after a rest.** The base screen draws only while something changes, so a GPU woken for one frame may be slower than one drawing frame after frame, as while a drag turns the station.

### The rest state

**The base screen draws when something changes and stops when it settles** (`Game/Station.md`, section 6): the client draws a frame only when the window asks for one. While a drag turns the station, input draws the frames; let go, the station holds its turn for 3 s, eases back over 0.6 s, and asks for four frames more, so that the GPU's times, which come back two frames late, are the picture's own; then it asks for none (`StationTurn`, ADR-047's amendment of 15 December 2026).

**The Shield's drift is the one exception (D306),** and it belongs to the station's view on the base screen. The rule is `GameApp::PaceOf` (`ShieldGlow.h`): every frame while anything moves, settles or is struck; fifteen frames a second while a built Shield is drawn, some of it is in the view and nothing else moves; none otherwise. `SecondsToNextFrame` turns a pace into the time the client sets its next frame due, as it does for a run's clock, and `PartInView` says the Shield is out of the view only when every corner of the capsule's box is beyond one and the same plane of the view. The base screen asks for its next frame through them: `BaseScreen::Show` takes the sooner of the station's ease and the Shield's pace, a fifteenth of a second for the drift and the display's 16 ms during a strike, and neither without a clock. The system screen passes it on as it passes the ease.

## The cost of a frame

**How a device is measured.** On the base screen, with `--frame-log`, which writes one line a frame to the debugger:

```
Vector:Zero frame: CPU … ms, GPU … ms, N glyphs, station … ms, sky … ms, ground … ms, its picture … ms
```

- **CPU** is the frame's wall time less what it waited for the GPU before recording and for the display in `Present`, so a display's pace does not read as work; **GPU** is the whole frame on the GPU; **station** is the mesh pass alone, by the pipeline's timestamps, "-" in a frame that drew no station or on a queue that cannot time itself; **sky** is the frame's first sky alone, by the renderer's timestamps, "-" in a frame without one (D446). The sky's clouds are drawn on the first frame that has a sky, which only that frame's GPU figure holds; **ground** is the planet surface's terrain alone, and **its picture** the drawing of its texture, which only the frame that draws it has (ADR-102).
- Launch `VectorZero.exe --frame-log`, under a debugger or DebugView with its output saved to a file, on the device's own screen, and open the home base's Outpost tab.
- **Turning:** drag across the station without letting go for ten seconds or more; every frame of the drag is drawn. **At rest:** let go and wait; the last four frames before the screen stops asking are a station at rest. Take the mean and the most of each column over the frames of each state; the GPU's times come two frames after the frame they time.
- **The cross-check** is a PIX GPU capture of a frame of each state, timing the "Draw Meshes" event; PIX's CPU markers (`Client.Show`, `Renderer.Record`) give the CPU side.
- **One sample a pixel** is measured the same way, under `--dev --no-msaa` (D453).

The station on the base screen is the base's own, not the heaviest the table can make: a fuller base is measured by playing it up, or on a run whose base has grown.

| Device | Resolution | MSAA | Base | State | Station pass GPU, mean (most), ms | Frame GPU, mean (most), ms | Frame CPU, mean (most), ms |
|---|---|---|---|---|---|---|---|
| x64 PC: NVIDIA GeForce RTX 4070 | 1920 × 1080 | off | home at the start | turning | not yet measured | not yet measured | not yet measured |
| | | off | home at the start | at rest | not yet measured | not yet measured | not yet measured |
| ARM64 tablet: Snapdragon X, Adreno X1-85, on battery | 2880 × 1920 | off | home at the start | turning | 1.61 (1.85) | 12.60 (13.67) | 2.40 (20.90) |
| | | off | home at the start | at rest | 1.62 (1.70) | 13.44 (13.53) | 3.47 (14.12) |
| | | 4x | home at the start | turning | 2.69 (3.18) | 13.09 (13.89) | 2.42 (6.81) |
| | | 4x | home at the start | at rest | 2.65 (2.90) | 13.16 (14.70) | 2.63 (4.28) |

**How the tablet was measured,** 28 December 2026 (C-12), by the leader: `Release|ARM64` at 60 Hz, **on battery, at about 61 per cent, on Windows' Balanced power plan**, and not plugged in at Best performance as the run sheet asks (`Design/Playtests/C12-RunSheet.md`, section 0). The build held the change that lets the display pace the animations (commit `fbac64a3`), and for 4x `STATION_MULTISAMPLE` set true for the measure alone. Three drags of ten seconds, made by a script with the mouse, each let go and left: 1,689 frames of turning for each row, and at rest the last four frames after each drag's ease, twelve in all. The GPU's times are moved back to the frame they time. The station turned at 56 to 57 frames a second in both, and nearly every frame took one refresh; the few gaps of six to eight refreshes are where the script's pointer turned back and stood still.

**Four samples cost the station's pass 1.1 ms turning and 1.0 ms at rest,** and the frame 0.5 ms turning; at rest the whole frame was no dearer with them, which is within what the GPU's clock moves it by. The station is an eighth of the frame without them and a fifth with. *They ship since (D453).*

**An idle screen's frames cost more each.** Left alone, the base screen drew four frames a second for the few seconds seen, and their GPU time climbed from one to the next, to 27 ms with four samples off and 42 ms with them on. The GPU most likely lowers its clock when it has so little to do; its clock was not read. These frames are in no row above.

**History: measured on the bench before D308.** The Shield's lattice is the finest thing in the table, and the heaviest station with it was measured on the bench, at rest, lit, the Shield drawn:

| Device | MSAA | Station and Shield pass GPU, mean (ms) | Frame GPU, mean (ms) |
|---|---|---|---|
| x64 PC | off | 0.003 (most 0.010) | 1.064 (most 1.448) |
| x64 PC | 4x | 0.128 (most 0.344) | 1.651 (most 4.258) |

The owner measured both rows on 15 December 2026 on a Release build of main after #180, at 1920 × 1080; the frame's CPU time, less its waits, was 0.519 ms off and 0.541 ms with 4x. The lattice measured there gives way to the Shield's glow (D305, C-21), whose cost is measured again then. The bench's other rows were never measured, and went with it.

**The glow, not yet measured.** It is measured on the base screen: a run with the Shield built, launched with `--frame-log`, whose line a frame gives the frame's CPU and GPU times and the station's pass, and a PIX capture of a frame for the glow's draw alone. The capsule is one draw, but it covers most of the station and both its walls are shaded, so its cost is in the pixels, not the triangles. Take the mean of the lines over 120 frames at rest with the Shield on screen, and again during a strike.

| Device | MSAA | Station and glow pass GPU, mean (ms) | Frame GPU, mean (ms) | Frame CPU, mean (ms) |
|---|---|---|---|---|
| x64 PC | off | not yet measured | not yet measured | not yet measured |
| x64 PC | 4x | not yet measured | not yet measured | not yet measured |
| ARM64 tablet | off | not yet measured | not yet measured | not yet measured |
| ARM64 tablet | 4x | not yet measured | not yet measured | not yet measured |

**The drift's cost in battery (D306), not yet measured.** On the tablet, on battery, the base screen left with a built Shield on screen and nothing else moving, for an hour, against an hour with the Shield off screen; the share of the battery each took. The view draws fifteen frames a second in the first and none in the second.

| Device | Shield on screen, 15 frames a second: battery an hour | Shield off screen, at rest: battery an hour |
|---|---|---|
| ARM64 tablet | not yet measured | not yet measured |

Also not yet measured, and the owner's to judge on the device:
- whether the fine parts, the truss most of all, alias without the four samples, and whether four are enough;
- the video memory the depth buffer and the four-sample targets take at the tablet's size;
- the lit look, which `Game/Station.md` section 9 leaves open until the device shows it.

## What it forecloses

- **One timed pass a frame.** A frame's second mesh pass is drawn and not timed.
- **A part is never mirrored.** A place with a negative determinant would be lit inside out and drawn from behind.
- **Opaque solids, and light added after them.** A part is a solid or it is glow (C-21). A build's frame of struts (`Game/Station.md`, section 3), if it is to be seen through, needs a third, blended pass, or thin solid struts; glow is light and cannot darken what is behind it.
- **A solid has a depth only against other solids of its pass.** A callout or a mark drawn after the pass is over the station wherever it is, which is what the diagram's callouts want.
- **The resource is the executable's.** Whatever draws the station outside `VectorZero.exe` needs the table handed to it another way: the Linux preview reads the committed file, and the native preview driver draws no base.
- **No base screen without the pipeline (D308).** A device that cannot make the mesh pipeline, or a build whose table cannot be read, does not start: there is no 2D base screen to fall back on.

## Done

**The engine, `NeuronClient`:**
- `ModelTable.h`, `.cpp`: the reader.
- `MeshView.h`, `.cpp`: the arithmetic of a view, with no Windows in it. A transform is rows; `MeshLookAt` gives the world to clip space with depth from 0 to 1; nothing is mirrored, so a counter-clockwise face stays counter-clockwise on the screen.
- `DrawList`: `MeshScene`, `MeshInstance`, `MeshPass`, `BatchKind::Meshes` and `DrawMeshes`. `Append` and `Clear` carry them.
- `MeshPipeline.h`, `.cpp`, and the four shaders.
- `Renderer`: `CreateMeshes`, the mesh batch in `Record`, `MeshesMultisampled` and `LastMeshGpuMilliseconds`.
- `Model/StationParts.bin` and `StationParts.h`, C-15's, registered in the project and its filters.

**The game, `GameApp`:**
- `Client`: the table read from the resource and the pipeline made at every launch, or the launch stopped (D308); the station's pass in `--frame-log`'s line.
- `FrameStats`: the mesh pass's GPU time.
- The bench, `StationSpike.h`, `.cpp`, with `--station` and `--station-msaa`, was here until D308 removed it (C-23).

**The executable:** `VectorZero.rc`.

**Tools and CI:** `MeshPipeline` in `Tools/ScreenPreview/Build.py`'s Windows-only list; `Tools/StationModels/Check.py` as a step of the Linux job in `build.yml`.

**Tests:**
- `ModelTableTests`, nine: a table read as written; a bad magic; shorter than a header; counts past the end, each count in turn, a table cut short and one with a byte over; an indexCount not a multiple of 3; a part past the index table, and one that wraps; an index out of range, by itself, by its base vertex and below zero; a material the pipeline lacks; a table of nothing.
- `MeshViewTests`, six: the right hand's turns; the order of two transforms; a stretch along its axis alone; the target in the middle; right is right and up is up; depth from the near plane to the far.
- `DrawListTests.AMeshPassIsABatchOfItsOwnInItsPlace`.
- `LaunchOptionsTests.TheStationsBenchIsRetired`: `--station` and `--station-msaa` are refused with D308's reason. `StationSpikeTests` went with the bench.

**Verified, and how:**
- **On Linux, with g++ 13:** the portable build (`Tools/ScreenPreview/Build.py`) compiles and links, and the `NeuronClient` and `GameApp` suites were run against its objects under a stand-in for `CppUnitTest.h`.
- **The reader accepts C-15's committed table as it is,** and the station was drawn from it on Linux by a throwaway software rasterizer, from the bench's own scene and instances, with the pipeline's rule for a front face, its depth test and its normals: the parts stand where the README puts them, the Shield's ribs reach the station's head, and no face is missing or inside out.
- **A manual run of CI on the branch, Debug, x64 and ARM64,** built the executable with the pipeline, the four shaders and the resource, and ran the client's suites and the application smoke test, which launches the default game. That was a compile and a default launch. Since D308 the default launch draws the station, and C-23's run (49495231624) drew the mesh pass under WARP in the smoke test, its time on `--frame-log`'s line.
- **On the owner's x64 PC (RTX 4070), on 15 December 2026,** the bench drew the station, lit and dark, with 4x and without; the figures are the history rows above. The Direct3D debug layer's one word, a buffer's initial state, was mended in #180.
- `Build/CheckFormat.py`, `Build/CheckProjectFiles.py`, `Build/CheckDesign.py --strict` and `Tools/StationModels/Check.py` are clean.

**Not verified:**
- **The base screen's station has not been drawn on a GPU,** only by WARP in CI: the owner's run of a build after C-23 is the first.
- **ARM64 has been compiled, Debug, and never run.** A pull request builds x64 only; a manual run of CI on the branch built Debug for ARM64 and linked it. The build that ships is Release, which needs the manual run of the workflow with Release chosen, before the owner's run on the tablet.
- **Every figure of "The cost of a frame".**

### Done for the Shield's glow (C-21)

- **The table:** `Tools/StationModels/Seed/Shield.py` builds the capsule and the coil; `Assembly.py` places the coils; `Kit.py` names the glow material; `Check.py` refuses a material past 6 and a part half glow, and `TestCheck.py`, a step of the Linux job, tests that it does; the table re-baked, the same bytes on a second bake and under another `PYTHONHASHSEED`; `Render.py` draws the glow and the coils for the owner's pictures, `Shield.png` and `StationPhone.png`.
- **The engine:** `ModelTable` with the seventh material, `ModelFault::MixedGlow` and `ModelPart::glow`; `MeshScene`'s four rows; `MeshPipeline`'s second pipeline state; `MeshGlowVS.hlsl` and `MeshGlowPS.hlsl`, registered in the project and its filters.
- **The game:** `ShieldGlow.h`, `.cpp`: the pace of D306, the test of a part in the view, the line's colour, the brightness by level, the coils' heights, the width by the station's height, the point a strike lands, the Shield's parts placed, and the scene's glow. `BaseScreen`: `ShowShield`, `StrikeShield`, `ShieldOnScreen` and the pace in `Show`; `StationCamera::Eye`.
- **The preview:** `Tools/ScreenPreview/Render.py` mirrors `MeshGlowPS.hlsl` in numpy and draws the glow after the solids, and with `SCREEN_PREVIEW_MSAA=4` draws a pass at four samples a pixel and resolves it as `MeshResolvePS.hlsl` does; the driver dumps the glow's rows and has the scenarios `base-shield-1` to `base-shield-5` and `base-shield-struck`. The pictures are in [Design/Mockups/ShieldGlow/](https://github.com/Zwaliebaba/VectorZero/blob/c7a5750be499171e754f780fe4317bb2b46d8039/Design/Mockups/ShieldGlow/).
- **Tests:** `ModelTableTests.APartAllOfGlowIsMarkedAndOneHalfGlowIsRefused`; `ShieldGlowTests`, five: the pace by what moves and what is seen, the Shield in the view and out of it, the scene's line, drift and strike, a coil a level along the capsule and clear of the Dock, and the brightness by level; `BaseViewTests`, two: a built Shield is drawn with a coil a level, sends its glow, and has the screen ask for a frame every fifteenth of a second without rest, and none without a Shield or a clock; a strike is drawn at the display's pace for its second and then the drift's pace resumes.

**Verified, and how:** on Linux with g++ 13, the portable build compiles and links, with no warning from `-Wall -Wextra -Wshadow -Wconversion` in the files changed; `ModelTableTests`, `MeshViewTests` and `DrawListTests` pass under a stand-in for `CppUnitTest.h`, and so does the whole of `GameAppTests` but for four tests of the visits' log and the launch folder that fail the same way on main under the stand-in; the two glow shaders and the two they sit beside compile with the DirectX Shader Compiler for Linux at shader model 6.7 with warnings as errors. Manual runs of CI on the branch, Debug, built x64 and ARM64.

**Not verified:** no glow has been drawn by a GPU; every figure of the glow and of the drift's battery above.

## Amended, 15 December 2026: the fill from the ice (C-19)

The fill was a directional light of a blue sky colour from straight below, `STATION_FILL_COLOR` {0.14, 0.18, 0.24}: a sky's convention, and Cradle has no sky. A wall facing the camera got none of it, so a station lit from behind, as the arrival shows it, was a hole in the stars. The fill is now the star's light off the ice of the whole lower field.

**What the ice gives.** From 200 km up the ice fills the cone round straight down out to the horizon, 26.5 degrees below the level: a half-angle α of 63.5 degrees. Taken as a Lambertian ground of the colour it is drawn in and lit at the star's height e over the ground under the station, a face looking straight down receives E · A · sin e · sin² α, where sin² α = (R / (R + h))² = 0.8006 and E is the star's light on a face that looks at it. `ICE_MEAN_COLOR` is A, (0.835, 0.818, 0.791): the mean of Cradle's ice as `PlanetPS.hlsl` draws it, measured on the preview's mirror of the shader over the face of Cradle's disc where its normal is within 60 degrees of the line of sight, divided by the light there. It is warm white, not blue.

**How it falls on a face.** For a face whose normal makes cosine c with straight down, the ice gives a share of the downward face's light. Integrated over the cone by 400,000 directions sampled uniformly in solid angle, the share is 1 at c = 1, 0.575 at 0.5, 0.282 for a wall, 0.074 at −0.5 and nothing for a face turned 150 degrees or more from straight down. `(1 + c) / 2`, the hemisphere's rule, gives a wall 0.5, too much, since the ground fills only the cone. The fit by least squares, with the share held at 1 at c = 1, is 1 − b − k + b·c + k·c², b = 0.507, k = 0.219, never below 0: within 0.015 of the integral everywhere (`ICE_FILL_LINEAR`, `ICE_FILL_SQUARE`). `MeshPS.hlsl` reads b from the fourth part of `fillToward` and k from the fourth part of `fillColor`, so `MeshScene` stays 304 bytes; `fillToward` is straight down and `fillColor` the downward face's light (`StationIceFill`, `BaseStation.h`).

**The figures.** In the arrival the star stands 20 degrees up over the ground under the station: a face looking down gets 0.274 of the star's light times the ice's colour, about 0.22, and a wall 0.274 of that, about 0.06: dark grey with its shape readable against the stars. On the base screen the star takes the map's bearing and the same height (ADR-041's amendment of this date), so its figures are the arrival's. With the star below the level there, the ice under the station is in the night and gives nothing. `IceLightTests.TheIceFillsTheStationWithTheStarsLightOffTheIce` holds the colour, the strength and the curve. `Render.py` mirrors the curve.

## Amended, 15 December 2026: light in light (C-25, D312)

The back buffer is R8G8B8A8_UNORM, and the 3D passes wrote the light they computed to it as it was, so a face given 6% of the star's light was written as 6% of the screen's range and read as black, where an eye sees such light at about a quarter. D312 has the 3D passes lit in light and encoded to sRGB on output, and the interface keep its colours exactly.

**Two views of one back buffer.** A flip-model swap chain's own format may not be sRGB; a view of it may. `SwapChain` makes each back buffer two render-target views: its own, R8G8B8A8_UNORM, and `LINEAR_TARGET_FORMAT`, R8G8B8A8_UNORM_SRGB, `FRAME_COUNT` descriptors on; `FrameTarget` carries both, `renderTarget` and `linearTarget`. The 3D pipelines are made for the sRGB view: the planets, the stars and their coronas (`Renderer::CreatePipeline`'s `_linear`), and the mesh pass, its glow and its resolve. `Renderer::Record` binds the sRGB view for a batch of surfaces, stars or coronas and the buffer's own for the rest, and the mesh pass draws through the sRGB view and leaves the buffer's own bound. **The batches keep their order**: 3D and interface draws interleave in one list, and only the view changes between them, so nothing is composed apart and what lies over what is as before. The view encodes what a pass writes, and a blend through it decodes what lies beneath, blends in light and encodes the result, so the corona's and the glow's added light, and a disc's coverage at its edge, blend in light. With multisampling the four-sample target is sRGB too: its view decodes the samples as the resolve reads them, the resolve takes their mean in light, and it writes through the sRGB view.

**What is decoded, and where.** A colour authored as the screen shows it is decoded where it enters the lighting (`NeuronClient::LinearFromDisplay`, IEC 61966-2-1's transfer), so a face lit full keeps its colour. `MeshScene`'s colours and lights are now light: the game decodes the six materials (`StationMaterials`), the star's colour, the ice's colour in the fill (`StationIceFill`) and the ambient. The ambient is an amount tuned by eye in display values, so it is decoded too, which keeps the lit station's shadows as they were approved; the star's light on a face, n·L, and the ice's fill are light by their geometry and are not. The glow's colour alone stays a display value: `MeshGlowPS.hlsl` rounds the glow to the screen's levels by chance, as before, and decodes the level it chose, so over the dark sky it shows as it did. The lamps' share in a lit window and their spill now mix in light.

**The figures.** A wall of the backlit station in the arrival, given 0.06 of the star's light, is written at 27% of the screen's range where it was written at 6%. The fill, in light, is the star's decoded colour times the ice's decoded colour, (0.665, 0.635, 0.589) for `ICE_MEAN_COLOR`, times sin e · (R / (R + h))²: in the arrival a face looking down gets about 0.18 of the star's light, a wall 0.274 of that, about 0.05, and is written at about 25%.

**The interface is unchanged.** The shapes, text and backdrop pipelines and their colours are untouched, and draw through the buffer's own view as before. `Tools/ScreenPreview` shows it: with the 3D layer off (`SCREEN_PREVIEW_NO_3D=1`, which leaves out the bodies, the star and the station), the base screen, the arrival and the system map draw the same pixels before and after ([Design/Mockups/LinearLight/README.md](https://github.com/Zwaliebaba/VectorZero/blob/c7a5750be499171e754f780fe4317bb2b46d8039/Design/Mockups/LinearLight/README.md)).

**The cost.** The encode and the decode of a blend are done by the output merger at no cost a shader sees; the shaders gain a `pow` or three a pixel where they decode. On WARP, from the application smoke's `--frame-log` lines of CI runs 49535986464 (before) and 49540179587 (after), Debug x64, the base screen's frames of 550 glyphs: the frame's GPU time, median 503 ms before and 518 ms after, five or six frames each, within the run-to-run spread of a shared runner; the station's pass, median 1.16 ms and 1.12 ms. WARP is no measure of the tablet: the device's figures are the owner's, from `--frame-log` and PIX as before.

**Tests.** `ColorTests` hold the transfer at the standard's points, every 8-bit level round-trip, and what a little light now reads as. `ArrivalScreenTests` and `IceLightTests` read the scene's decoded star and fill. `Render.py` mirrors it all: it decodes what the shaders decode, blends each 3D draw in light over the frame decoded, and encodes the result.

## Amended, 16 December 2026: the models are files (C-28, ADR-076)

The owner chose on 16 December 2026 to edit the station's and the ships' models by hand in Blender (D316). ADR-076 records the change: the 26 parts are Wavefront OBJ files in `GameData/Models`, seeded once from this table, copied by the build beside the executable and read at startup by NeuronClient/ObjModel.cpp, since replaced, into a `ModelTable` of exactly the shape `ReadModelTable` produced, so `MeshPipeline` and every consumer are unchanged. `ReadModelTable`, `ModelFault`, the resource and the `.bin` are gone; the stop of D308 stands, and now names the file and line that was refused. What stays of this record is the pipeline, the light, the glow and the cost of a frame.

## Amended, 16 December 2026: the files give the colours (C-29, ADR-077)

The parts' files are glTF 2.0 (D317, ADR-077) and give the six surface colours: `ModelTable::palette` is what `MeshScene::materials` takes, in the base screen and the arrival, and `StationMaterials`, the theme's colours shaded and decoded, is gone. The seed palette is its values for the default theme, to the bit, so nothing drawn changed. The colours are linear, as Blender writes a base colour, so the decode this record added for the materials is now the files' to have done; the star, the fill and the ambient are decoded as before. The Shield's glow keeps its colour in code. The pipeline, its shaders and its cost are unchanged.

## Amended, 16 December 2026: the lamps light, and cast shadows (C-30, ADR-078)

The lamps' lights are point and spot lights in the parts' files (D319, ADR-078). `MeshPS.hlsl` adds to each face the light of up to eight of them, by the inverse square on the star's own scale, each hidden by its shadow map, which a pass of its own makes before the lit pass and only when what the map holds changes. The tenth of the lamp's colour that every face of a lit part took (`LAMP_SPILL_SHARE`, section "The light") is gone; a lit lamp's face still shows its colour and a lit window 55 per cent of it. The pass now times its shadow maps and its lit pass apart, by three timestamps; `--frame-log`'s station figure is both. A pass gives its parts in the station's own space with the station's frame, so that a drag makes no shadow map. The star still casts no shadow.

## Amended, 16 December 2026: the parts carry textures (C-31, ADR-079)

A part's file may carry three images (D320, ADR-079): a base colour that multiplies its material's colour, an emission that adds light to its own face by its part's lamp share, and a normal map in glTF's tangent space. The vertex grows from 28 bytes to 52, with TEXCOORD_0 and a tangent; `MeshVS.hlsl` carries both, and the shadow pass reads position and material alone at the new stride. `MeshPS.hlsl` samples a part's images where its root constants say the face's material takes them, and a part with none binds three neutral textures it never samples, so the untextured station draws as before, bit for bit. The lit pass's root signature gains the part's constants at b2, a table of its three views and a table of its three samplers; the pass's first timestamp now comes before the copies of the first frame, and a fourth after them. The budget counts 52 bytes a vertex.

## Amended, 18 December 2026: the glow's pass draws an engine's face and its plume (C-36, C-46, ADR-073)

The glow's pass draws two things besides the Shield's glow, both the arrival's (ADR-073). On an instance `MESH_INSTANCE_HOT` marks, it draws the core's exit face as a grey body by Planck's law (C-36, D327), cooler at its rim and at the seams of its fuel assemblies (C-46, D355). On an instance `MESH_INSTANCE_PLUME` marks, it draws the burn's plume, summed along the line of sight through the part's room (C-46, D355). `MeshGlowVS.hlsl` hands on the vertex in the part's own frame for both, and the plume reads the scene's eye, which a screen that draws one must set. The pipeline, its root signature and its buffers are unchanged, and the Shield's glow draws as before. The parts are 28 with `Plume.glb`, 96 triangles.

## Amended, 18 December 2026: an unlit lamp is a dark lens, and the lit rooms behind a switch (D360)

The models review of 18 December 2026 (`Design/Reviews/2026-12-18-Models/`, items B5 and R3 of its backlog) found two faults in what the lit pass shows, and the owner chose what to do about each (D360). Every figure here is from `Tools/ScreenPreview/Render.py`, the software mirror of the pass, on the review's own draw lists. None is from a GPU, and none is a frame time.

**An unlit lamp is a dark lens.** A lamp's face kept its own colour whatever its lamps' share, so the star lit it as it lights a pale wall, and a station with no power showed its lamps. On the dark station of `t-founding-dark` 1,279 pixels were of a lamp's colour, and the wreck of the film's third shot showed 8 to 16 in a frame. `MeshPS.hlsl` now takes a lamp's face from the panel's colour to its own by its lamps' share, before the face is lit: `base = lerp(panel, lamp, share)`. At a share of 1 nothing changes: the first screen's 2,191 lamp-coloured pixels on the tablet and 931 on the phone are the same pixels, and no pixel of either frame moves by 4 levels. At a share of 0 both the dark station and the wreck show none. Between the two a lamp is dimmer than it was, which widens the step the design tells a recovery by (D284): the recovering lamp faces of `t-recovering`, at a quarter share, stand at 0.32 of the lit ones of `t-start` by mean luminance, where they stood at 0.60.

**The lit rooms.** The pass clipped at the screen's white, and nothing but a lamp's face came near it: lit glass stood at 0.374 in luminance and the windows of the emission image lower still, so a lit station read as painted. With the look on:

- lit glass and a part's emission show three times their light (`LIT_GLASS_LEVEL`, `EMISSION_LEVEL`);
- a lamp's face shows `lerp(1, 3, share²)` times its colour (`LAMP_FACE_LEVEL`);
- what a face then gives is bent under the screen's white in place of the clip (`Shouldered`): unchanged up to 0.6 in light, and above it `0.6 + 0.4 (1 − e^(−(x − 0.6) / 0.4))`, taken on the largest of the three channels with the other two scaled by the same share, so that an amber stays amber.

A sunlit face is untouched: the palest is 0.65 in light, and the shoulder moves 0.65 by less than half a level. On the Dock in play (`t-full-dock-close`) lit glass goes from (185, 161, 123) to (250, 219, 168), 1.97 times its luminance, with red over blue in light at 2.43 where it was 2.44; a lit lamp's face goes from (239, 210, 161) to (253, 222, 171); 7.1% of the frame's `panel` pixels, which are its windows, and 3.8% of the station's pixels move by 16 levels or more, and no pixel of the sky moves. On the first screen (`t-start`) 2.8% of the `panel` pixels move by 16 and every lamp pixel has red at 250 or more. With the look on, the dark station still shows no lamp, and a recovering lamp stands at 0.30 of a lit one.

**The lamp's level is a reading.** The owner's answer was amber kept, and without bloom the lamp's level as it is. The shoulder makes that impossible to the letter: it carries 1.0 to 0.853, so a face left at its level would fall from red 241 to 231 and stand under the windows beside it at 250. It needs 1.69 times to hold 250. Three times at every share would lift a recovering lamp with it and close the step above. The square of the share keeps a quarter-lit lamp at 1.125 times and gives a fully lit one the whole level: 14 levels brighter than as built, and amber. It is the leader's reading until the owner rules on it.

**Not on the hot face.** The backlog asked for the curve in `MeshGlowPS.hlsl` as well. It is left out. The glow is light added into an 8-bit target, where no curve can reach the sum; and a curve that keeps the hue would hold a 2,700 K face orange at any strength, where ADR-073 has the core's face white-hot.

**The switch.** The look is off, and the game as built draws as it did: `Renderer::SetLitRooms` sets the fourth value of the star's direction in the scene the shaders read (`MeshScene::starToward`, which no builder of a scene sets and no other shader reads), `MeshPS.hlsl` takes the look where it is above 0, and `--lit-rooms`, which needs `--dev`, asks for it. The ambient's fourth value was not free for this: two of the three scenes' builders leave a 1 in it. The as-built path was drawn again after the change and differs in no pixel of `t-start`, `t-founding-dark` and `t-recovering`.

**What it costs** has not been measured. With the look off a lit pixel gains one comparison of a constant and its selects. With it on, a maximum, an exponential, a division and three multiplies more. The frame time is the tablet's to give, by `--frame-log` with and without `--lit-rooms`.

**The mirrors and the tests.** `Render.py` draws the look where a pass's star carries the fourth value or `SCREEN_PREVIEW_LIT_ROOMS=1` is set. `NeuronClient::MeshSurfaceColor` states the rule with `MeshShouldered`, and `TexturesTests` holds it: a lamp that is off is the panel lit, a lit one its own colour, the lit rooms keep an amber's ratios, and a recovering lamp is not lifted. `MeshParityTests` draws the textured slab with the look on WARP against a third preview picture, `TexturedSlabLitRoomsPreview.png`, which `SlabGolden.py` writes, and holds the game's picture to it where the look shows: on the 967 pixels the look moves by 16 levels or more. `LaunchOptionsTests` holds the switch. The slab's two older pictures came out of `SlabGolden.py` byte for byte as they were.

**Provisional.** *On at every launch since D453, below.* The look stays behind its switch until the owner has seen it on native captures beside the look as built. A lamp also lights the hull beside it (ADR-078), which no software preview draws, and that may change what level a face wants. Bloom (the review's R4) is not built: the owner takes it if the tablet holds it, and it is the only way a lamp's level shows beyond its face.

## Amended, 18 December 2026: the solids' depth first, behind a switch (D360)

The models review of 18 December 2026 (item R2 of its backlog) found that the lit pass pays for pixels it never shows: it has no depth pass before it and draws its parts in the list's order, so a face is lit in full and then covered by a nearer one drawn after it. The owner took R2 with the renderer's first group (D360). The backlog asked for both remedies to be measured, and they were.

**The count.** Fragments that pass the depth test for each pixel a solid ends on, counted by the leader in a copy of `Tools/ScreenPreview/Render.py`, which draws the pass's triangles in the pass's order, on the review's own draw lists with the files as they were then. It is a count of a software rasterizer's fragments, at one sample a pixel. It is not a GPU's, and none of it is a frame time.

| Frame | Pixels a solid ends on | As built | Parts sorted by their nearest corner | Sorted by the mean of their box | Depth first |
|---|---|---|---|---|---|
| `t-start`, a new station | 226,990 | 1.575 | 1.532 | 1.473 | 1.000 |
| `t-full`, a full one | 91,581 | 1.832 | 1.614 | 1.578 | 1.000 |
| The arrival's fifth shot, frame 72 | 765,284 | 1.439 | 1.439 | 1.439 | 1.000 |
| The arrival's seventh shot, frame 103 | 390,959 | 1.715 | 1.711 | 1.715 | 1.000 |

**The sort is dropped.** Drawing the parts front to back costs nothing and returns little: at best 14% of the lit fragments, on the full station, and nothing in the arrival, where one hull fills the frame and what it hides is its own. The depth drawn first returns 31% to 45% of them, all there is.

**What is built.** Where it is asked for, `MeshPipeline::Record` draws every solid once with the lit pass's own vertex shader and no pixel shader or target (`m_depthPipeline`), which leaves each pixel its nearest depth, and then the lit pass through a second pipeline that draws only where a fragment's depth equals it and writes none (`m_shadedOncePipeline`). The glow follows as before, tested against the same depth. `MeshPS.hlsl` neither discards nor writes depth, so nothing but the nearest surface is lit. The vertex's position in `MeshVS.hlsl` is now `precise`, which is what HLSL gives for matching depth between passes: one shader runs in two pipelines, and a driver may otherwise build the one without a pixel shader differently. That one word is in the pass as built too: its positions may differ from before in their last bit.

**The picture is the same,** but where two faces lie at one depth on one pixel: there the last drawn shows, where the first did. The count found 7 such pixels on the full station and none on the other three frames. `MeshParityTests` holds the textured slab drawn both ways on WARP to the same bytes.

**What it costs** is every solid's vertices carried twice and its triangles drawn twice to depth, twice the draws, and two more pipelines, made only when it is asked for. Whether that is less than the lit fragments it saves is the tablet's to say, and on battery it is (the last section): its GPU bins a frame's triangles into tiles, and the saving on such a GPU is not the saving on a desktop's.

**The switch.** It is off, and the pass as built draws as it did but for the one word above. `--depth-first`, which needs `--dev`, asks for it: `Renderer::SetDepthFirst` before the pipeline is made. The lamps' lights' measure (`--measure-lights`, ADR-078) times the lit pass with the depth pass inside it, and its record's `device` now says which switches it ran under, `depthFirst` and `litRooms`, so two runs on the tablet, with and without, are the measure.

**Not built.** The sort, for the count above. The pass's targets sized to the station's region of the frame, R2's second item, which waits on the measure of this one. The review's H11 and H15, which are the files' and the lights'.

**Tests.** `MeshParityTests`: the slab's picture with the depth drawn first is the picture without, byte for byte. `LaunchOptionsTests`: the switch is explicit and needs `--dev`. `LightBenchTests`: the record carries the switches. None was run where the change was made, and neither shader was compiled there: they build and run on Windows in CI.

## Amended, 18 December 2026: the faces no ray reaches taken out of the files (D357)

The models review of 18 December 2026 (item H11 of its backlog) found the parts built by standing solids in one another, and what lies inside drawn, lit and never seen. Its material seat counted 29,516 triangles that no view sees, by casting rays from over a thousand directions. That seat's own test of the count found 52 of them that a camera met through a slit, and its lamp test found 14 points on the parts alone where a lamp's light came through once they were gone. The owner took the item ahead of raising the loader's limit of vertices (D357).

**The rule is not the review's count.** A count by sampled rays says that a face was not met, not that it cannot be. What is built takes a triangle only where it follows from the file's geometry that no ray meets it first, and so it takes about half as many. `Tools/StationModels/Edits/Enclosed.py` holds the rule and its reason at its head. A triangle goes when the whole of its front lies inside the part's own closed solids: the winding number of those solids is 1 or more at seven points a tenth of a millimetre before it, no face of a closed solid comes into that tenth of a millimetre over it, and none rises over it from a corner they share. A closed solid is a set of triangles in which every edge has two, running opposite ways. An open shell or a plate of one side hides nothing by this rule, so what is behind it stays.

**Why nothing shows.** A ray from an eye or a light outside every solid begins where the winding number is 0, and to come where it is 1 it crosses a face of a closed solid from that face's front. That face's front is not inside a solid, so the rule keeps it, and it faces the ray: the lit pass draws it, opaque and nearer, and the star's shadow pass, which draws both sides of every solid, holds it as the nearer caster. A triangle the rule takes was never the first a ray met.

**The lamps' pass needed a fourth condition, and a frame found it.** `MeshShadowVS.hlsl` draws no face of the lamp material into a lamp's light's map: a lamp's cover casts no shadow. A solid with a lamp face in it is therefore no cover from a lamp's light, and the argument above does not hold there. The first version of the rule missed this. Frames drawn with the lamps' lights then differed from before by one level at 1 to 5 pixels, in four frames of five, and the cause was traced to one light of a `ShipyardBay`, in 1,199 texels of one face of its map: faces inside the lamps' own housings had been taken, and they had been that light's casters. The rule now asks of every triangle that is not itself a lamp's face that it lie inside the closed solids that hold no lamp face. That gave back 1,754 triangles in five parts: `Settler` 1,522, `Raider` 184, `ShipyardBay` 28, `LabBoom` 14 and `SurveyShip` 6.

**What it leans on.** The lit pass culls back faces and neither discards nor blends (`MeshPipeline.cpp`, `MeshPS.hlsl`). The three parts of the glow material, which the glow's pass draws on both sides and adds, are left as they are. A part casts into a lamp's light's map whole or not at all, by whether it moves, so what casts within one part is the same before and after. Every eye and every light stands outside the solids: the script refuses a part whose own light stands inside one, and 77 of 77 stand outside.

**What it took.** 14,565 of the 110,884 triangles of the 25 parts without a glow, 13.1%, and the 5,749 vertices only they named, out of 23 files; `Collar` and `ShieldCoil` had none. Most came from `Freighter`, 2,611; then `Trader` 1,174, `CommandCore` 1,055, `HabitatRing` 1,020, `LabCore` 992, `Keel` 922 and `GuardShip` 904. As the loader holds the set, `Check.py` measures 89,025 vertices where it had 94,704, 104,511 triangles where it had 119,076, and 5,884,792 bytes as a table where it had 6,354,880: 90.5% of the budget's bytes, from 97.8%. A frame draws fewer triangles in every pass: 7.4% to 16.0% fewer over 44 draw lists, and 198,828 where it drew 233,152 on a full station. Each file's box, nodes, lights, materials and images are as they were, in 28 of 28.

**What it was held to,** all of it on Linux and by the leader:

- `TestEnclosed.py`: sixteen checks on shapes whose answer is known, three of them on the lamps' condition. It is run by hand, since CI's Linux job has no numpy.
- The lamp question as the review asked it, of each part alone: for each of its lights, at seven points of every face that looks at the light, whether the light reaches the point before and after, with both sides casting, no lamp face, and the views' start 0.25 m from the light. 1,014,473 points were asked; 914,278 were dark before and the same 914,278 after. The first version of the rule lit 52 that had been dark.
- Rays: from each triangle taken, random rays walked outward in double precision. 17,755,070 rays over the first version's 16,319 triangles, of which the final 14,565 are a part; none came to the open without crossing a kept face from its front. With 56 seen triangles taken as well, to test the test, 4,572 of 8,448 did.
- Frames of the software preview, drawn from the files before and after: 42 without the lamps' lights, which are 32 of `Shoot.py`'s shots and ten moments of the arrival; and five with the lamps' lights and their shadow maps, which are two views of the base, the arrival at 72 s, and a full station of 55 parts and 223 lights twice. All 47 are the same, byte for byte.
- `Check.py`, `TestCheck.py` and `MakeExhaust.py --check` are clean.

**What it does not hold.** Where a light stands nearer to a solid than the 0.25 m its shadow views start at, its ray is inside the solid before the map sees it, and the first caster it meets there can be a face that is now gone. What lies beyond the solid is shadowed as before, by the solid's far wall; the lamp question above starts its rays as the views do, and found no point changed. A face nearer than 0.01 mm to another counts as touching it. An eye inside a solid sees less than it did. And a face of one part inside another part's solid, hidden only once the station is assembled, is not taken: the rule reads one file.

**What it costs the next edit.** A file now holds the part as assembled and no longer its closed solids. A solid moved or kept alone afterwards shows a hole where it stood in another: the seat's ship's tanks did, when the review's block-outs of a new hull were drawn round them from the edited file. The files of commit `d6901bd` hold the solids closed, and a part that is rebuilt starts from those and is run through the script again.

**Not measured.** What a GPU or the tablet gains from it. A count of triangles is not a frame time.

**Not built.** The rest of H11: a face its part hides only in part has to be cut along the line where the solids meet, which adds vertices, and is left until a part is rebuilt. H15, the lights that cannot show.

## Amended, 18 December 2026: plating drawn by the shader (D365)

The models review of 18 December 2026 found 62.7% of the solid surface on the sheet's plain tile, which is one flat colour, and prototyped plating by the shader as its R7. Its lead held it back: invisible at play distance, an even grid on every face, and skewed on round forms. The owner, told that, asked for it on at every launch.

**What is drawn.** `MeshVS.hlsl` hands the pixel shader the point and the normal in the part's own frame, 24 bytes more a vertex between the stages. In `MeshPS.hlsl`, a face of `hull` or `panel` whose part has a base colour image and whose UV lies in the sheet's first tile has its colour multiplied by `Plating`: plates 2.4 m by 1.2 m in a brick course across the two axes the normal looks least along; a groove 0.03 m wide that darkens by 35%; each plate's value within 5% by a hash of its column, course and side, and one in twelve 12% darker. Groove and value are filtered over what the pixel covers of the part, and fade out with it, the grooves between 0.10 and 0.35 m a pixel and the values between 0.35 and 0.9 m. It reads no texture. `Tools/ScreenPreview/Render.py` mirrors it.

**Where it differs from the prototype.** The groove does not tilt the normal: it darkens only. `panel` is plated as well as `hull`. There is no switch to draw without it.

**Measured**, in the software preview on the tablet's frame of 2,560 by 1,706, against the same frame drawn without it; a pixel changed is one with a channel 4 levels of 255 or more away, and in brackets 16 or more. The arrival at 20 s: 0.38% of the frame (0.036%). The arrival at 64 s, into the bell: 1.38% (0.177%). The base view at the start: 0.21% (0.006%). In the film the hull reads as plated. At the base it does not show.

**Seen and not cured.** The bell's throat plate, a flat disc, carries a cross of grooves until the core lights. The side tanks' round ends carry lines that run as planes through them. The plates take no notice of the panel lines the base colour image paints on other tiles.

**Checked.** `Tools/ScreenPreview/SlabGolden.py` wrote the test pictures again: the textured slab's and its lit rooms' changed, 594 pixels of 144,000 by at most 7 levels in the first, since the slab has faces in that corner of its own image. `MeshParityTests` compares the game's WARP pass with them by a mean over the picture, so it holds the two shaders together only loosely on this term. The shaders were not compiled where the change was made; CI's build is the first. Nothing has run on a GPU, and its cost on the tablet is not measured: the review counted 40 to 60 operations a plated pixel.

## Amended, 20 December 2026, for the arrival review (D397)

The textured hull, panels and glazing return a broad share of the existing planetary fill. The camera axis from perspective clip w approximates the view direction across each face. The return grows at grazing angles and vanishes with the fill. The coating is independent of power. Plate variation is 9 percent and groove darkening 47 percent, with the existing footprint filter. The preview uses the same calculation. Maps, shadows, hot cells, plume and lamp timing are unchanged.

## Amended, 20 December 2026: the models have no budget (D403)

"The budget for everything together is 100,000 vertices and 3 MB" was this record's, written with the draft and never measured. Its bytes had one reason, a large array literal's compile time, which went when the table left the executable (ADR-076). ADR-079 raised the bytes to 6,500,000 for the 52-byte vertex and kept the vertices (D322), and D357 took the hidden faces out of the files before raising it. On 20 December 2026 the owner ruled that the budget is not needed and is removed completely.

**What is built.** `MODEL_BUDGET_VERTICES`, `MODEL_BUDGET_BYTES` and `ModelTableBytes` are gone from `NeuronClient/GltfModel.h` and `.cpp`, and `AddGltfPart` no longer faults on the parts' size. `Tools/StationModels/GltfModel.py` loses its two constants and `CheckBudget`; `Check.py` prints the vertices, the triangles and the bytes as a table and compares them with nothing. `GltfModelTests.NoBudgetHoldsOverTheParts` reads one part of 150,003 vertices, which the budget refused, and takes the place of `TheBudgetHoldsOverEveryPart`; `EveryCommittedFileReadsClean` no longer compares the set with the two constants. `TestCheck.py` loses its case for the budget.

**What still bounds a set.** The table's own sizes, which nothing checks: a part's first index and the buffer views' sizes in bytes are 32 bits, so the vertices' bytes must stay under 4 GiB, 82.5 million vertices of 52 bytes. An image is still at most 2,048 pixels a side (D320), which is the images' limit and not this one.

**Not measured.** What the set costs a frame. The models review said it: what a vertex costs is shadow-map work, and that is the device's to give. With the budget gone, nothing stops the set growing before that measure is taken. The leader advised taking the measure first and setting a budget from it; the owner ruled without it.

**Checked.** `Check.py` reads the 28 parts clean: 95,836 vertices, 108,936 triangles, 6,292,064 bytes as a table. `TestCheck.py` passes every case. The reader compiles under the software preview's Linux build. The tests were not run here: they need Windows, and CI runs them.

## Measured, 28 December 2026: the depth drawn first, on the tablet on battery (C-12)

On the ARM64 tablet: Snapdragon X (X1P64100), Adreno X1-85, driver 31.0.137.0, 2,880 x 1,920 at 60 Hz, one sample a pixel, Release|ARM64 built from commit `c8464409`. **It ran on battery, at 68 to 70 per cent, on Windows' Balanced power plan,** by the owner's choice, and not plugged in at Best performance as the run sheet asks (`Design/Playtests/C12-RunSheet.md`, section 0). The full station of ADR-078's measure, `--measure-lights` with and without `--dev --depth-first`, six runs of each. A range is the least and the most of six runs' own figures, in two sets of three some nine minutes apart.

| GPU time, ms | As built | Depth first |
|---|---|---|
| Frame at rest, median | 10.57 to 10.71 | 9.92 to 9.98 |
| Frame at rest, 95th percentile | 10.68 to 10.76 | 9.96 to 13.58 |
| Lit pass at rest, median | 9.81 to 9.94 | 9.20 to 9.26 |
| Frame in a drag, median | 8.64 to 8.73 | 8.15 to 8.31 |
| Frame in a drag, 95th percentile | 11.04 to 11.16 | 10.29 to 10.37 |
| Every lamp's map made again, median of ten changes | 42.9 to 43.9 | 42.0 to 51.2 |
| The slowest of the ten | 80.8 to 86.4 | 84.5 to 104.0 |

**It saves at rest and in a drag.** Between any run as built and any with the depth first the frame at rest is 0.59 to 0.79 ms less, 5.6 to 7.4 per cent. The 13.58 ms is one run's; the other five gave at most 10.03 ms.

**The slowest making of the lamps' maps was longer with it:** 102.0 to 104.0 ms in five runs of six and 84.5 ms in the sixth. The depth pass takes no part in those maps, and why they took longer is not known.

**The switch stays off.** *On at every launch since D453, below.* **Still open:** the same on the tablet plugged in at Best performance, and on the RTX 4070 desktop. The tables of "The cost of a frame" are `--frame-log`'s on the base screen, and these figures fill none of them. `--lit-rooms` and four samples were not measured.

## Amended, 28 December 2026: four samples, the lit rooms and the depth first at every launch (D453)

By the owner's choice, before the look or its whole cost was seen on a device. `LaunchOptions` holds the three on, `Client` passes them to the renderer, and `--lit-rooms` and `--depth-first` are gone. In their place a developer turns one off, to measure what it costs on the same build: `--no-msaa`, `--no-lit-rooms` and `--no-depth-first`, each with `--dev`. `LightMeasure` records which were on, as before.

**What is known of the cost,** on the tablet on battery: four samples took 1.0 ms more of the station's pass on the base screen, and the depth first gave back 0.6 to 0.8 ms on the full station. **Not measured:** the lit rooms, the three together, and four samples on the full station, whose pass took 9.8 to 9.9 ms at one sample with eight lamps a part. ADR-078 raises that limit in the same build, so the full station may no longer hold 60 frames a second there. The run sheet's section 4 measures each.

**The memory.** At 2,880 x 1,920 the four-sample colour is 88 MB and its depth as much again at four bytes a sample, where one sample's depth is 22 MB: by arithmetic, not read from the device.

**Tests.** `MeshParityTests`: the depth drawn first leaves the slab's picture as it was, byte for byte, at one sample and at four; and four samples change its edges and not its faces. `LaunchOptionsTests`: the look is on at a launch, and only a developer turns a part of it off. `Tools/ScreenPreview` draws the lit rooms by default, and four samples when `SCREEN_PREVIEW_MSAA=4` asks, since they take it four times as long.

## Amended, 28 December 2026: the hulls' wear drawn by the shader (D458)

The owner found the ships and the station too clean and asked for more roughness. The roughness factors in the parts' files are not read; `SurfaceFinish` in `MeshPS.hlsl` gives each material one gloss, broad and low on `hull` and `panel`. So the hulls were matte already, and what they lacked was difference from place to place, which the owner had asked for on 20 December 2026 (D402).

**What is drawn.** `Wear`, on `hull` and `panel` faces with a base colour image. Noise in the part's own frame, over a lattice of 7, 2.3 and 0.7 m, and each plate's own hash, give a share of grime that takes a colour down toward 0.40, 0.35 and 0.29 of itself; the cleanest patches are up to 16% lighter. Dirt gathers within 0.30 m of a plate's edge. Within 0.09 m of it, by noise of 0.22 and 0.07 m, paint is chipped to `truss`. The same patches move the finish's peak between 0.2 and 2.4 times and its focus between 1 and 3 times, and a chip adds 2 to each. Each size fades out before a pixel covers it. Between 0.10 and 0.25 m a pixel the far wear comes in: a lattice of 16 m is added, the grime goes from 70% to 95% at its most with a harder edge, and the light patches double. The sheet's slatted tile takes 15% of the grime and no chips. It reads no texture and adds no memory. It is laid over the station's own plating (D457, ADR-079) as over D365's plates, so a chip is bare of both their colours; the plating's relief and its lit windows stay as they are.

**The ships.** `BaseScreen` gives the ships at the base `MESH_INSTANCE_HIGHLIGHTS`, which ADR-089 had kept to the station and the arrival's ship: without a gloss there is none to vary.

**The switch.** The scene's ambient's fourth value asks for the wear, as the star's does for the lit rooms, and `Renderer::SetWear` sets it. It is on at every launch; `--dev --no-wear` turns it off, to measure its cost on the same build, and `LightMeasure` records which it was.

**Cost: not measured.** Compiled by DXC 1.8.2505.1 for `ps_6_7` at `-O3`, the shader goes from 1,584 to 2,950 instructions of DXIL, counted from its listing as ADR-079 counts them, its branches among them, which are not all taken. In the preview's draw lists the solids cover 0.23 million pixels of the laptop size's 5.5 million at the base view as it stood upright, where the leaning view (D455) shows the wear on 0.25 million, and 2.4 million in the film at 110 s. From those counts alone the leader estimates 0.25 to 0.5 ms on the tablet at the base view and 3 to 5 ms in the film's closest shots. An estimate, and no figure of record: the tablet's measure is the run sheet's. If it is too dear, a small tiling noise texture takes the place of the hashes.

**The mirrors and the tests.** `Tools/ScreenPreview/Render.py` draws the same wear unless `SCREEN_PREVIEW_WEAR=0`. `MeshParityTests.TheGamesPassAndThePreviewDrawTheWearAlike` holds the game's pass on WARP to the preview's picture of the slab worn, with highlights, and to the wear where it shows. `BaseViewTests` holds a docked ship's highlights, `LaunchOptionsTests` the switch. `SlabGolden.py` also wrote the slab's two older pictures again, by at most 4 levels on 582 pixels: main's own preview draws them so, and they had not been written since the plating's amendment of 20 December.
