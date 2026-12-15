# ADR-072 — The station's mesh pipeline: a depth buffer, lit triangles and the baked table

Status: **draft, 15 December 2026, for the leader's review; amended the same day for the Shield's glow (C-21, D305, D306).** It records the spike of C-14 (`Design/3DPlan.md`, section 8), which D299 put before G0's build is cut. Nothing in it has run on a GPU: it was written and tested on Linux, where there is no Direct3D, and compiled by CI. Every figure that needs hardware reads "not yet measured", and the owner fills them from the developer view on an x64 PC and on the ARM64 tablet. The record is not accepted until they are.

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

One file, `NeuronClient/Model/StationParts.bin`, little-endian, written by a tool and committed. This is the leader's layout, unchanged:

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
- **The tool is C-15's baker,** `Tools/StationModels/Bake.py`, and the table is its: 26 parts, 23,089 vertices and 22,340 triangles in 915,836 bytes, counted by its own `Check.py` after C-21 (before it, 26,292 vertices and 19,940 triangles in 976,720 bytes). `Tools/StationModels/README.md` says how each module is assembled from them.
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

**`VectorZero/VectorZero.rc` names the committed file as `STATIONPARTS RCDATA`, and the client finds it with `FindResourceW`.** The resource compiler reads the `.bin` as it lies and the linker puts it in the image, where it is mapped with the code. Nothing is read from disk.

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

**A material is a flat colour, one of six, and the game sends the six.** The developer view takes them from the theme's colours (`Ui.h`): steel for the hull and the truss, a darker plate, deep space for glass, amber for a lamp, steel blue for the accent. `DesignTokens.h` holds motion and measures and no colour, so no colour token was there to fit; the lamps' rise takes its time from `MOTION_CHANGE_FLASH_SECONDS`.

There are no shadows and no textures. A face on the night side is close to the sky's own colour, which is the silhouette `3DPlan.md` section 3 asks for.

### Anti-aliasing

**Four samples a pixel is built, behind a second option, because it was a small addition:** one more colour target and a resolve of two short shaders. The owner can compare the look and the cost.

- With the option, a pass draws the solids into a target of four samples a pixel, cleared to nothing, with a depth buffer of four samples.
- `MeshResolvePS.hlsl` then lays the mean of each pixel's samples over the frame. A sample a solid covered is opaque and one it did not is nothing, so the mean is the solid's colour premultiplied by how much of the pixel it covers.
- `ResolveSubresource` was not used: it writes whole pixels, and would wipe the body's disc and the sky the station stands over. The alternative, the whole frame at four samples, would make every pipeline pay for what only the solids need.
- Where a device cannot give four samples of the back buffer's format, the pipeline draws at one and the view says "MSAA off".

Without the option none of this is made: no second target, no resolve pipeline, no table in the root signature.

### The Shield's glow (C-21)

D305 draws the Shield as a magnetic field seen by the plasma it holds, and D193 holds the picture to the physics. The field cannot be seen, so nothing of it is drawn: what is drawn is the faint emission of the thin plasma shell it holds.

**The capsule.** `ShieldField`, part 17, takes the lattice's envelope: a cylinder between two half spheres, 280 m across and 650 m long, from 25 m below the keel's foot to 25 m above the mast's head on the 600 m station it is made for. The game stretches it along the spire as it stretched the ribs, so on the bench's 626 m station it is 280 m across and 678 m long, its caps a little longer than round. It is 64 faces round and 12 rings a cap: 1,538 vertices and 3,072 triangles. Its every face is the seventh material, glow. The Dock's longest ships still reach past it: the settler's nose is about 175 m from the axis.

**The coils.** A field needs the current that makes it (D193), and a level is seen as a count (D302), so part 18, once a hoop of the lattice, is `ShieldCoil`: one superconducting loop 250 m across, round the spire inside the capsule, its winding and cryostat drawn as one tube 2.4 m thick, plain hull and no lamp; 768 vertices and 1,536 triangles. A Shield has a coil a level. They stand along the capsule's straight length, each in the middle of an equal share of it, as a long coil's turns do, which draws the field out along the spire; the shares step over the Dock's sections and 15 m either side, because the docked ships reach out past 125 m (`ShieldCoilHeights`, `GameApp/ShieldGlow.h`, as `Tools/StationModels/Assembly.py`'s `CoilHeights`). On the full station Shield 5's coils stand at 150, 209, 268, 417 and 476 m. The coils carry no support to the spire: a strut from every coil to the axis would cross the sections. The glow is also a little brighter at a higher level, but the count is what reads.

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
- **A dipole along the spire.** Its lines lie in planes through the axis, so on the shell they run from pole to pole, and the plasma's filaments lie along them: value noise of 56 cells round the axis, with a finer set of 151, and three changes of brightness from pole to pole.
- **The drift.** Trapped particles drift round the axis by the gradient and curvature of the field, faster on lines that reach farther out (the drift's angular rate grows with L). The shader turns the filaments once in two minutes on the lines at the waist and up to twice as fast where L is twice the waist's. A filament lives 20 s and two generations cross-fade, half a life apart, so the shear never winds up: a slow swirl, not noise boiling in place.
- **The field's equator.** Trapped plasma gathers there, so the shell is brightest round its waist and a third as bright at the poles.
- **A strike.** Fire or debris heats the plasma where it lands. The heat runs along the field's line at 200 m/s both ways and across it at 10 m/s, dims as it spreads, and is gone in exactly 1 s. Its light is the same line, brighter.
- **Eight bits.** The light is rounded up or down to the frame's levels by chance, in proportion, so a glow of a few levels does not band; nothing is ever subtracted.

**The colour is [O III] at 500.7 nm.** The shell is held round a station orbiting an ice moon, so its plasma is mostly the oxygen and hydrogen sputtered from the ice. At the densities a field holds, far below any laboratory's, the forbidden doublet of doubly ionized oxygen at 500.7 and 495.9 nm is the strongest visible emission, as in a planetary nebula. Hydrogen's Balmer lines are there too but weaker at these temperatures; the colour is the doublet's, both lines the same hue. The line's chromaticity, from the CIE 1931 functions at 500.7 nm and taken to sRGB, lies outside sRGB's gamut, so white is added until it is inside: linear (0, 1, 0.665), (0, 1, 0.835) on the display (`SHIELD_GLOW_COLOR`, `GameApp/ShieldGlow.h`). Its hue, 170°, is 11° from the theme's positive green #79B5A0 (D207), and it reads as the theme's own: a Shield that stands is what runs as it should. It is never the only sign of a state: the Shield's dome and its label stay (D198, D201).

**How bright.** The game sends the shell's brightness at rest by the Shield's level, from 0.003 at level 1 to 0.005 at level 5: a stronger field holds more plasma. At level 5 the shell is about 2.5 of the frame's 255 steps face on, through both walls, and about five times that at its rim. Almost unseen, as D305 asks.

### The developer view

**`GameApp::StationSpike` is a bench, behind `--station`, and no screen of the game.** It draws Cradle's disc across the foot of the view, by the planets pipeline as the base view draws it, and over it the full station of C-15's parts, placed as `Tools/StationModels/README.md` section 4 places them:
- the keel, then Depot 6, Shipyard 3, Habitat 6, Dock 5, Command 5, Lab 3 and Array 4: 626 m from the keel's foot to the mast's head;
- a ship at each of the Dock's five arms, its tail at the berth and its nose out: the survey ship, the guard ship, the freighter, the trader and the settler, from the topmost arm down;
- the seat's ship at Command's lock, nose up the spire;
- with key 5, Shield 5 round it all: the glow's capsule stretched along the spire to the station's height, and five coils (C-21).

It is the heaviest station the table can make, so that what is measured is the most a base can cost. Which ship waits at which arm, and how the seat's ship sits at the lock, are the bench's choices and settle nothing for the game.

Counted from the table: the station with its ships is 52 draws and 34,152 triangles, and with the Shield 58 draws and 44,904: the capsule is one draw of 3,072 triangles and each coil one of 1,536. Before C-21 the lattice made it 58 draws and 38,856. The camera looks from near +Z, the side the arms, the radiators and the Lab's booms are seen from, and stands back until the station has two thirds of the view's height.

| Launch option | What it does |
|---|---|
| `--dev --station` | the bench in place of the game |
| `--dev --station --station-msaa` | the same, the solids at four samples a pixel |
| `--frame-log`, with either | the frame's line to the debugger, then the bench's own |

`--station` needs `--dev`, and `--station-msaa` needs `--station`. Under `--station` no run is begun, loaded, saved or logged, and a run already in the folder is left as it is.

| Key | Button | What it does |
|---|---|---|
| 1 | "1 Lit" or "1 Dark" | brings the station up, or lets it go dark, over 1.5 s; the light climbs from Command to the keel and the mast's head |
| 2 | "2 Turn" or "2 Stop" | turns the station about its axis at 20° a second, or stops it |
| 3 | "3 Hide" or "3 Show" | leaves the station out, so the frame's GPU time without it can be read |
| 4 | "4 Measure" | counts 120 frames in the state the view is in, after 30 it lets pass |
| 5 | "5 Shield" or "5 No Shield" | draws the Shield round the station, or leaves it out. The bench sets no glow in its scene, so it shows the coils and the capsule adds no light (D308: the bench is not built on) |
| Q, E | none | turn by 15° |
| a drag | none | turns by hand: the whole width is half a turn |

**It shows, top left:** the view's size in pixels and its state; the CPU time and the GPU time of the last frame (the CPU time is the frame's wall time less what it waited for the GPU before recording and for the display in `Present`, so a display's pace does not read as work); the GPU time of the station's pass alone; the parts and triangles drawn; and each measure's means and most, the last six.

**It writes to the frame log,** after the frame's own line, which is unchanged:

```
Vector:Zero station: pass GPU … ms, lamps 1.00, turned 12.5 deg, 52 parts, 34152 triangles
Vector:Zero station measure: at rest, lit, station drawn, MSAA off: station pass GPU mean … ms, most … ms; frame GPU mean … ms, most … ms; CPU mean … ms, most … ms; 120 frames
```

Every time in that example is left as "…": none has been measured.

### How the pass is timed

**The pipeline has two timestamp queries of its own for each frame in flight,** one before the pass and one after it, the resolve included. They are resolved into a readback buffer and read when the same frame in flight comes round, after the swap chain has waited for it, as the frame's own are (`SwapChain.cpp`). A queue that cannot time itself still draws, and the view shows "-".

Two cautions for whoever reads the figures:
- **A GPU that defers its work,** as a tile-based one does, may not do a pass's work between the pass's two timestamps. Key 3 is the cross-check: the frame's GPU time with the station and without it, measured the same way, is the station's cost whatever the GPU defers.
- **"At rest" is not a frame in a second.** A measure at rest draws 120 frames one after another of a station that does not move. A GPU woken for one frame after a rest may be slower than that.

### The rest state

**The view draws when something changes and stops when it settles** (`3DPlan.md`, section 6), as the base screen and the system view do: the client draws a frame only when the window asks for one.

- `StationSpike::Show` says whether another frame should follow at once, and the client asks the window for one only then.
- It says so while the station turns, while the lamps rise or fall, while a measure counts, and for a strike's second.
- After the last change it says so for four frames more, and then no more.
 The GPU's times come back two frames late, so the four are what it takes for the figures on screen to be those of the picture on screen.
- Any input is a change. Left alone, the view asks for nothing and the GPU does nothing.
- **The Shield's drift is the one exception (D306),** and it belongs to the station's view on the base screen, not to the bench, which D308 removes. The rule is `GameApp::PaceOf` (`ShieldGlow.h`): every frame while anything moves, settles or is struck; fifteen frames a second while a built Shield is drawn, some of it is in the view and nothing else moves; none otherwise. `SecondsToNextFrame` turns a pace into the time the client sets its next frame due, as it does for a run's clock, and `PartInView` says the Shield is out of the view only when every corner of the capsule's box is beyond one and the same plane of the view. The base screen asks for its next frame through them: `BaseScreen::Show` takes the sooner of the station's ease and the Shield's pace, a fifteenth of a second for the drift and the display's 16 ms during a strike, and neither without a clock. The system screen passes it on as it passes the ease.
- The time since the last frame counts toward a turn only if that frame moved, so a view that rested does not jump when it wakes.

`3DPlan.md` says "stops a second after it settles". The bench stops after four frames. The station's own screen, at C-16, takes its figure from the plan.

## The cost of a frame

**Not yet measured.** The owner fills this table from the developer view: for each row, set the state with keys 1 and 2, press 4, and copy the measure's line. Launch once without `--station-msaa` and once with it. The device's name and the view's size are the owner's to write; the size is on the readout's first line.

| Device | Resolution | MSAA | State | Station pass GPU, mean (ms) | Station pass GPU, most (ms) | Frame GPU, mean (ms) | Frame CPU, mean (ms) |
|---|---|---|---|---|---|---|---|
| x64 PC: NVIDIA GeForce RTX 4070 | 1920 × 1080 | off | at rest, dark | not yet measured | not yet measured | not yet measured | not yet measured |
| | | off | at rest, lit | not yet measured | not yet measured | not yet measured | not yet measured |
| | | off | turning, dark | not yet measured | not yet measured | not yet measured | not yet measured |
| | | off | turning, lit | not yet measured | not yet measured | not yet measured | not yet measured |
| | | 4x | at rest, dark | not yet measured | not yet measured | not yet measured | not yet measured |
| | | 4x | at rest, lit | not yet measured | not yet measured | not yet measured | not yet measured |
| | | 4x | turning, dark | not yet measured | not yet measured | not yet measured | not yet measured |
| | | 4x | turning, lit | not yet measured | not yet measured | not yet measured | not yet measured |
| ARM64 tablet: not yet measured | not yet measured | off | at rest, dark | not yet measured | not yet measured | not yet measured | not yet measured |
| | | off | at rest, lit | not yet measured | not yet measured | not yet measured | not yet measured |
| | | off | turning, dark | not yet measured | not yet measured | not yet measured | not yet measured |
| | | off | turning, lit | not yet measured | not yet measured | not yet measured | not yet measured |
| | | 4x | at rest, dark | not yet measured | not yet measured | not yet measured | not yet measured |
| | | 4x | at rest, lit | not yet measured | not yet measured | not yet measured | not yet measured |
| | | 4x | turning, dark | not yet measured | not yet measured | not yet measured | not yet measured |
| | | 4x | turning, lit | not yet measured | not yet measured | not yet measured | not yet measured |

The Shield's lattice is the finest thing in the table. One more measure a device and each way, with key 5: at rest, lit, the Shield drawn.

| Device | MSAA | Station and Shield pass GPU, mean (ms) | Frame GPU, mean (ms) |
|---|---|---|---|
| x64 PC | off | 0.003 (most 0.010) | 1.064 (most 1.448) |
| x64 PC | 4x | 0.128 (most 0.344) | 1.651 (most 4.258) |
| ARM64 tablet | off | not yet measured | not yet measured |
| ARM64 tablet | 4x | not yet measured | not yet measured |

The owner measured both x64 rows on 15 December 2026 on a Release build of main after #180, at 1920 × 1080; the frame's CPU time, less its waits, was 0.519 ms off and 0.541 ms with 4x. Those are the lattice's, which the Shield's glow replaced (D305, C-21).

**The glow, not yet measured.** D308 removes the bench, so the glow is measured on the base screen: a run with the Shield built, launched with `--frame-log`, whose line a frame gives the frame's CPU and GPU times and the station's pass, and a PIX capture of a frame for the glow's draw alone. The capsule is one draw, but it covers most of the station and both its walls are shaded, so its cost is in the pixels, not the triangles. Take the mean of the lines over 120 frames at rest with the Shield on screen, and again during a strike.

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

The cross-check, once a device and once each way: the frame's GPU time with the station hidden (key 3, then key 4).

| Device | MSAA | Frame GPU, station hidden, mean (ms) |
|---|---|---|
| x64 PC | off | not yet measured |
| x64 PC | 4x | not yet measured |
| ARM64 tablet | off | not yet measured |
| ARM64 tablet | 4x | not yet measured |

Also not yet measured, and the owner's to judge on the device:
- whether the fine parts, the truss most of all, alias without the four samples, and whether four are enough;
- the video memory the depth buffer and the four-sample targets take at the tablet's size;
- the lit look, which `3DPlan.md` section 9 leaves open until the device shows it.

The bench draws every triangle of the heaviest station, so these figures are the real parts' and need no second measuring for C-15. They do not hold the callouts, the marks and the panels the base screen draws over the station at C-16.

## What it forecloses

- **One timed pass a frame.** A frame's second mesh pass is drawn and not timed.
- **A part is never mirrored.** A place with a negative determinant would be lit inside out and drawn from behind.
- **Opaque solids, and light added after them.** A part is a solid or it is glow (C-21). A build's frame of struts (`3DPlan.md`, section 3), if it is to be seen through, needs a third, blended pass, or thin solid struts; glow is light and cannot darken what is behind it.
- **A solid has a depth only against other solids of its pass.** A callout or a mark drawn after the pass is over the station wherever it is, which is what the diagram's callouts want.
- **The resource is the executable's.** Whatever draws the station outside `VectorZero.exe`, as the native preview driver would, needs the table handed to it another way.
- **The Linux preview does not draw a mesh pass.** `Tools/ScreenPreview/Driver.cpp` and `Render.py` are unchanged. The software rasterizer `3DPlan.md` section 6 names for the screen's preview is still to be written, at C-16; `Tools/StationModels/Render.py` draws the parts for approval, not a screen.

## Done

**The engine, `NeuronClient`:**
- `ModelTable.h`, `.cpp`: the reader.
- `MeshView.h`, `.cpp`: the arithmetic of a view, with no Windows in it. A transform is rows; `MeshLookAt` gives the world to clip space with depth from 0 to 1; nothing is mirrored, so a counter-clockwise face stays counter-clockwise on the screen.
- `DrawList`: `MeshScene`, `MeshInstance`, `MeshPass`, `BatchKind::Meshes` and `DrawMeshes`. `Append` and `Clear` carry them.
- `MeshPipeline.h`, `.cpp`, and the four shaders.
- `Renderer`: `CreateMeshes`, the mesh batch in `Record`, `MeshesMultisampled` and `LastMeshGpuMilliseconds`.
- `Model/StationParts.bin` and `StationParts.h`, C-15's, registered in the project and its filters.

**The game, `GameApp`:**
- `LaunchOptions`: `--station` and `--station-msaa`.
- `StationSpike.h`, `.cpp`: the bench.
- `Client`: under `--station`, no run host, the table read from the resource, the bench in place of the game, and its lines in the frame log.
- `FrameStats`: the mesh pass's GPU time.

**The executable:** `VectorZero.rc`.

**Tools and CI:** `MeshPipeline` in `Tools/ScreenPreview/Build.py`'s Windows-only list; `Tools/StationModels/Check.py` as a step of the Linux job in `build.yml`.

**Tests:**
- `ModelTableTests`, nine: a table read as written; a bad magic; shorter than a header; counts past the end, each count in turn, a table cut short and one with a byte over; an indexCount not a multiple of 3; a part past the index table, and one that wraps; an index out of range, by itself, by its base vertex and below zero; a material the pipeline lacks; a table of nothing.
- `MeshViewTests`, six: the right hand's turns; the order of two transforms; a stretch along its axis alone; the target in the middle; right is right and up is up; depth from the near plane to the far.
- `DrawListTests.AMeshPassIsABatchOfItsOwnInItsPlace`.
- `StationSpikeTests`, ten: the full station of the README's table, each module on the ones below it and each turn the README's way; a ship at each arm with its nose out, and the seat's at the lock; the Shield stretched to the station with no lamp; a turn about the axis; the station after the body and before the interface, and every part inside the view; left alone it stops drawing; the lamps climb and then it rests; turning draws every frame until stopped; hidden, no pass, and key 5 adds the Shield; a measure counts its frames and says what it found.
- `LaunchOptionsTests.TheStationsSpikeIsADeveloperViewAndOffByDefault`.

**Verified, and how:**
- **On Linux, with g++ 13:** the portable build (`Tools/ScreenPreview/Build.py`) compiles and links, and the `NeuronClient` and `GameApp` suites were run against its objects under a stand-in for `CppUnitTest.h`.
- **The reader accepts C-15's committed table as it is,** and the station was drawn from it on Linux by a throwaway software rasterizer, from the bench's own scene and instances, with the pipeline's rule for a front face, its depth test and its normals: the parts stand where the README puts them, the Shield's ribs reach the station's head, and no face is missing or inside out.
- **A manual run of CI on the branch, Debug, x64 and ARM64,** built the executable with the pipeline, the four shaders and the resource, and ran the client's suites and the application smoke test, which launches the default game. That is a compile and a default launch. It is not a run of the bench: CI never passes `--station`, so no mesh pass has been drawn by Direct3D.
- `Build/CheckFormat.py`, `Build/CheckProjectFiles.py`, `Build/CheckDesign.py --strict` and `Tools/StationModels/Check.py` are clean.

**Not verified:**
- **No mesh pass has been drawn by a GPU, or by WARP.** `MeshPipeline.cpp`, the four shaders and the resource are compiled and linked, and nothing more. The first launch with `--station` is the owner's, and the Direct3D debug layer's first word on the pipeline comes then.
- **ARM64 has been compiled, Debug, and never run.** A pull request builds x64 only; a manual run of CI on the branch built Debug for ARM64 and linked it. The build that ships is Release, which needs the manual run of the workflow with Release chosen, before the owner's run on the tablet.
- **Every figure of "The cost of a frame".**

### Done for the Shield's glow (C-21)

- **The table:** `Tools/StationModels/Shield.py` builds the capsule and the coil; `Assembly.py` places the coils; `Kit.py` names the glow material; `Check.py` refuses a material past 6 and a part half glow, and `TestCheck.py`, a step of the Linux job, tests that it does; the table re-baked, the same bytes on a second bake and under another `PYTHONHASHSEED`; `Render.py` draws the glow and the coils for the owner's pictures, `Shield.png` and `StationPhone.png`.
- **The engine:** `ModelTable` with the seventh material, `ModelFault::MixedGlow` and `ModelPart::glow`; `MeshScene`'s four rows; `MeshPipeline`'s second pipeline state; `MeshGlowVS.hlsl` and `MeshGlowPS.hlsl`, registered in the project and its filters.
- **The game:** `ShieldGlow.h`, `.cpp`: the pace of D306, the test of a part in the view, the line's colour, the brightness by level, the coils' heights, the width by the station's height, the point a strike lands, the Shield's parts placed, and the scene's glow. `BaseScreen`: `ShowShield`, `StrikeShield`, `ShieldOnScreen` and the pace in `Show`; `StationCamera::Eye`. The bench only places the Shield through it, as D308 asks.
- **The preview:** `Tools/ScreenPreview/Render.py` mirrors `MeshGlowPS.hlsl` in numpy and draws the glow after the solids, and with `SCREEN_PREVIEW_MSAA=4` draws a pass at four samples a pixel and resolves it as `MeshResolvePS.hlsl` does; the driver dumps the glow's rows and has the scenarios `base-shield-1` to `base-shield-5` and `base-shield-struck`. The pictures are in `Design/Mockups/ShieldGlow/`.
- **Tests:** `ModelTableTests.APartAllOfGlowIsMarkedAndOneHalfGlowIsRefused`; `ShieldGlowTests`, five: the pace by what moves and what is seen, the Shield in the view and out of it, the scene's line, drift and strike, a coil a level along the capsule and clear of the Dock, and the brightness by level; `StationSpikeTests` with the capsule and the coils in place of the lattice; `BaseViewTests`, two: a built Shield is drawn with a coil a level, sends its glow, and has the screen ask for a frame every fifteenth of a second without rest, and none without a Shield or a clock; a strike is drawn at the display's pace for its second and then the drift's pace resumes.


**Verified, and how:** on Linux with g++ 13, the portable build compiles and links, with no warning from `-Wall -Wextra -Wshadow -Wconversion` in the files changed; `ModelTableTests`, `MeshViewTests` and `DrawListTests` pass under a stand-in for `CppUnitTest.h`, and so does the whole of `GameAppTests` but for four tests of the visits' log and the launch folder that fail the same way on main under the stand-in; the two glow shaders and the two they sit beside compile with the DirectX Shader Compiler for Linux at shader model 6.7 with warnings as errors. Manual runs of CI on the branch, Debug, built x64 and ARM64.

**Not verified:** no glow has been drawn by a GPU; every figure of the glow and of the drift's battery above.
