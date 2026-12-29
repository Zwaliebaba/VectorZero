# Station models (C-15, C-28, C-29, C-30, C-31, ADR-072, ADR-077, ADR-078, ADR-079)

The station and the ships are models the owner edits by hand in Blender: one glTF 2.0 binary file a part, `GameData/Models/<Part>.glb`, which the game reads at startup (ADR-077). A file gives the part's triangles, the colours of its materials, its named points, its lamps' lights and, if it has them, its three images. This folder holds:

- **`PartNames.py`**, every part with its number for good, and the points the game needs, which `NeuronClient/StationParts.h` repeats by hand;
- **`GltfModel.py`**, the game's loader (`NeuronClient/GltfModel.cpp`) in plain Python: the same rules in the same order;
- **`Check.py`**, which reads every file as the game will, and **`TestCheck.py`**, which tests it; neither needs Blender;
- **`Render.py`**, which draws the pictures in the output directory chosen with `--out` for the owner's approval from the files, with Blender;
- **`TexturedPart.py`**, which makes a textured part in Blender as section 8 says, exports it, and checks what comes through, with Blender;
- **`MakePlating.py`**, which draws the station's plating, `GameData/Textures` (section 8, D457), with `--write`, and without it checks that the files are what it draws;
- **`MakeTextureMeasure.py`**, which writes the textured parts the measure of textures draws (section 8); **`MakeTexturedSlab.py`**, which writes the slab `MeshParityTests` draws on WARP against the preview (`Tests/NeuronClientTests/Fixtures/TexturedSlab.glb`); and **`MakePngCorpus.py`**, which writes the PNG decoder's test corpus (`Tests/NeuronClientTests/PngCorpus.h`); neither needs Blender;
- **`MakeExhaust.py`**, which measures the bell of the seat's ship from `SeatShip.glb` and writes `Exhaust.glb`, the hot face of its engine (C-36), and `Plume.glb`, the room its plume is drawn in (C-46): run it again after reshaping the ship's engine; `Check.py` fails until they agree, and until the glow's shader and the preview's mirror of it hold the bell's figures it measures. It needs no Blender;
- **`MakeWorks.py`**, which writes the five parts that stand on the planet surface (ADR-102): run it only to begin one of them afresh, since it writes over the file. It needs no Blender;
- **`Edits/`**, the edits made to the files by script since the seed, one script an edit: a record of what was done to a file and how, so that it can be read and judged, and not a generator to run again. `Glb.py` reads a file and writes it back without Blender, changing only what the edit changes: every number, node, material and image of a file comes back as it was read. The order of the buffer is its own, so the first time it writes a file Blender or `MakeExhaust.py` wrote, the images move behind the geometry and the file's length changes, by 56 bytes at most over the 28 files; a file it wrote itself comes back the same bytes. It is there because a round trip through Blender is not exact: importing the seed's `Collar.glb` and exporting it untouched, with step 3's settings, kept its images byte for byte and took its vertices from 2,886 to 4,193, and a colour comes back rounded to 32 bits. So Blender is for geometry that is rebuilt, and `Glb.py` for a colour, a light or a face's material. `Collar.py` rebuilt the free site's part in Blender (D357); `Raider.py` took the raider's lights and its accent (D358), `Palette.py` darkened `truss` in every file and `Trader.py` took the Trader's accent and Cradle's plate off it (D357), all three without Blender. `BuildFrame.py` kept the build frame's post sleeves and node blocks, moved them out, and wrote plain posts, beams, crossed braces and four lamp housings where the welded lattice was (D357), also without Blender: every new member is a box. `SeatShipBell.py` turned the seat's ship's bell again at 64 sides on the throat, the exit and the last wall's spread `MakeExhaust.py` had measured, so that `Exhaust.glb` and `Plume.glb` did not change, and `SeatShipTanks.py` its two side tanks at 32 (D357, ADR-073), both without Blender: every new face is a band between two rings. `SeatShipBellWall.py` laid the bell's inner wall again in `panel` on the sheet's ribbed tile, in four gores of eight ribs, by the owner's word on the two pictures (D362, ADR-073): no vertex of the wall moved, so `MakeExhaust.py` measures what it measured. `Accent.py` set `accent` to the stronger blue the owner chose, (0.16, 0.42, 0.66), in every file, as `Palette.py` set `truss`; and `Radiators.py` moved every face on the sheet's fin tile from `panel` to `hull`, in every part but the Raider, so that the radiators are pale (D366), both without Blender. `SeatShipChamber.py` took the plate across the seat's ship's throat out and laid a barrel 0.6 m deep with a back plate in its place (D366, ADR-073), and `MakeExhaust.py` stands the hot face at the barrel's back. `SeatShipHull.py` rebuilt the seat's ship's hull forward of the bell from the review's block-out that narrows forward (D366, D367, ADR-047), and put back the faces of the tanks, the collar and the radiators' roots that `Enclosed.py` had taken out under the old hull. `SeatShipFittings.py` laid the seat's ship's fittings into it, by the owner's request on the arrival's close shot of its engine (D402, ADR-073): two retaining bands, their tensioners and four tie rods a tank, a fuel line with its valve from each tank to the engine's block, a pressurant line along each tank, a coolant manifold round the bell's neck with two lines to each radiator's root, 24 ribs down the bell's outer wall, two insulation panels on each of the skirt's twelve faces, and the sheet's caution hatch, thermal grille and access line as its markings. It takes nothing out and moves no vertex, lays nothing in `hull` aft of the skirt, and refuses to write unless `MakeExhaust.py` would measure the bell it measured: 3,668 triangles more, and 3,652 vertices as the table holds them. `GuardAccent.py` moved the Guard's two flank walls from `accent` to `hull`, so that accent stands on 5.5% of it (D368). `RadiatorSlats.py` split every radiator board of 11 parts into slats on a manifold (D369): a slat 0.25 m thick, 0.5 m from the next, as many as round((edge + 0.5) / 5.5) along the manifold's edge, its broad faces on a rib-free band of the fin tile so that its four columns run as tubes along the slat; the spar along the Keel's and Command's boards is their manifold, and elsewhere the spar across the board is a pipe along its root edge, or its forward edge where the board is one slat. `Decals.py` laid patterned tiles back on the free site and the build frame, which `Collar.py` and `BuildFrame.py` had written with every face on the sheet's plain tile, by the owner's word (D363, ADR-047): each tile is the top of a block 0.25 m proud of a wall, as the seed's are, 24 of them on the free site and 32 on the frame, also without Blender. `Enclosed.py` took out of 23 files the 14,565 triangles that lie inside the part's own closed solids, where no eye and no light reaches, and the 5,749 vertices only they named (D357, ADR-072): the rule and why it is enough stand at the head of the script, and `TestEnclosed.py` holds it to sixteen checks whose answer is known, run by hand, since CI's Linux job has no numpy. What it leaves is the part as assembled and no longer its closed solids: a tank or a box moved in Blender afterwards shows a hole where it stood in the hull, as the seat's ship's tanks did when the hull's block-outs were drawn round them. The solids closed are in the files of commit `d6901bd`, and a part that is rebuilt starts from those. `Lettering.py` turned every lettered tile that was mapped mirrored, so that its letters read as drawn (D357): 228 of the 582 triangles that lie on a lettered tile, in 13 files, the lock doors of `CommandCore`, `DockArm` and the `Freighter` among them, whose "AIR LOCK" stood upside-down. It mirrors an island's coordinates about the middle of its own span on the sheet and turns its tangents with them; no position, normal or index moves, and the table's counts are the same. `DepotTier.py` set the tier's `Top` to no turn, where it turned the tier above 60 degrees on (D357): one rotation in the file's JSON, and its binary chunk as it was. A file they wrote is the owner's to edit like any other;
- **`Seed/`**, the scripts that built the parts in code and wrote the first files. They are retired: `Seed/README.md` says what running them again would do.

It is a development tool under `Tools/`: it never ships and never links, so R14 does not bind it. The game's loader and its JSON reader are our own code (R14).

## 1. Edit a part

1. **Import** the part in Blender: File, Import, glTF 2.0 (.glb/.gltf), `GameData/Models/<Part>.glb`, with the importer's defaults. Blender shows it with +Z up, as Blender does; the export turns it back.
2. **Edit** it. Keep the conventions of section 2. Give each face one of the seven materials, **named exactly** `hull`, `panel`, `glass`, `lamp`, `truss`, `accent` or `glow`: a copy Blender names `hull.001` is refused. A surface's colour is its Principled BSDF **Base Color**; the lamp's is its **Emission** colour times its strength, where that is not black. The glow's colour is never read. Use a modifier if you like: the export applies it.
3. **Keep the points.** A point the game places by is an **empty**, named exactly, its position the point and its -Z the way it faces (section 4). Every stacking part needs its `Top`, on the spire's axis at the height the next part stands on; the Lab's core needs `Boom1` to `Boom3`, a Depot tier `Tank1` and `Tank2`, a Dock hub `Arm`, Command's core `Lock` and a Dock arm `Berth`. A file without one is refused. Move them to reshape the station: the game stacks by them. Turn an empty about the spire's axis to turn what stands on it, and a repeated part's Top to turn the next one; the game reads the turn to the whole degree where it is within a ten-thousandth of one.
4. **Light it, if you like.** A lamp's light is a Blender **point** or **spot** light (ADR-078, section 7), a child of the part or beside it, placed where the light comes from, at least 0.25 m clear of any surface it lights past. Its colour and power are the light's own. A sun light is refused: the star is the scene's. Each light casts shadows in the game, whatever Blender's shadow setting says, and goes up and down with its part's lamps.
5. **Export** over the same file: File, Export, glTF 2.0 (.glb/.gltf), with **Format: glTF Binary (.glb)**; Include **Limit to Selected Objects** with the part and its empties selected, or nothing else in the scene; Transform **+Y Up** on; Data, Mesh: **Apply Modifiers** on, **Normals** on, **UVs** on, **Tangents** on; Material: **Materials: Export**, **Images: PNG** (or Automatic, which keeps a PNG a PNG); Lighting: **Punctual Lights** on, **Lighting Mode: Standard**, so that Blender's watts become candela as glTF defines them; **Compression** off (Draco is refused). UVs and Tangents matter only to a part with images (section 8); they do no harm to one without.
6. **Check** it: `python3 Tools/StationModels/Check.py`. A fault names the file and where in it.
7. **Run the game.** The build copies the files beside the executable, even when no code changed (F5 is enough), and the game reads them at launch; a file it refuses stops the launch with the same file and place. `GltfModelTests.EveryCommittedFileReadsClean` holds every committed file to the same rules on Windows; it pins no shape, so an edit needs no change to it.
8. **Commit** the file, and the pictures if you rendered them.

```sh
python3 Tools/StationModels/Check.py           # no Blender: every file reads clean, one palette, the points there
python3 Tools/StationModels/TestCheck.py       # no Blender: the loader's rules, case by case, and the committed files

python3.13 -m pip install -r Tools/StationModels/requirements.txt   # bpy 5.3.1, for the pictures: Python 3.13 only, 428 MB
python3 Tools/StationModels/Render.py --out /tmp/VectorZeroStationModels
python3 Tools/StationModels/Render.py Hulls StationPhone --out /tmp/VectorZeroStationModels
python3 Tools/StationModels/Render.py --backfaces --out /tmp/x  # faces seen from behind in magenta
```

Measured on a four-core Linux container, 16 December 2026: `Check.py` takes 0.1 s, all eleven pictures 18 s before the lamps' lights lit them.

**After changing a part:** check, render, run `Render.py --backfaces` and look for magenta, and commit the file and the pictures together.

**What Blender does to a file on the way through,** measured by importing every seed file and exporting it with the settings above, on `bpy` 5.3.1: every triangle, material name, colour (to the bit), empty and bound survives. Blender writes one primitive a material where the seed has one a run, reorders the nodes, keeps an empty's rotation to a single's precision, and stores normals to about 0.0001, so corners that were one vertex can become two: 5 to 40 per cent more vertices a part. It writes `KHR_materials_emissive_strength` only for a strength above 1.

**What does nothing yet.** Skins, animations and cameras are passed over. A light is read (section 7), and a part's images, its UVs and its tangents (section 8). A file may require no extension (`extensionsRequired`), and Draco compression and sparse accessors are refused.

## 2. The files and the rules

**Conventions** are glTF's: right-handed, metres, +Y along the spire toward the mast, a front face counter-clockwise. A part that stacks has its origin on the axis at its lower face. A ship's origin is its centre, its nose toward -Z and its roof toward +Y.

**Materials.** The seven are known by name, in the order of their numbers: 0 `hull`, 1 `panel`, 2 `glass`, 3 `lamp`, 4 `truss`, 5 `accent`, 6 `glow`. A surface's colour is its `baseColorFactor`, which Blender writes linear, as the mesh pass reads it. The lamp's is `emissiveFactor` times `KHR_materials_emissive_strength`'s strength when that is not black, otherwise its base colour; each channel is clamped to 1, since the lamp's colour is the light it shows and the screen shows no more. The glow's colour is never read: the game draws the Shield in the [O III] green of `GameApp/ShieldGlow.h` (D193), and the name alone marks a part as glow. **There is one palette:** every part that uses a material gives it the same colour within 1/1000 a channel, or the load fails naming both files. A material no part uses is black. The seed palette is the one the game drew the station in before, from the theme (ADR-077).

**What the loader reads** (`NeuronClient/GltfModel.h`, and `GltfModel.py` beside this file):
- the GLB container, version 2, its JSON chunk and one BIN chunk, which is buffer 0;
- the default scene's node tree, each node by its translation, rotation and scale or by a matrix; every mesh node's triangles are placed in the part's space, its normals by the inverse transpose and made unit, and a node that mirrors has its triangles' winding reversed;
- primitives of mode 4, triangles; POSITION as float32 VEC3; NORMAL as float32 VEC3, or the triangle's flat normal when there is none; indices of 8, 16 or 32 bits, or none; any byteStride and byteOffset;
- each named node with no mesh, camera or light, as a point: its position in the part's space and its -Z.
- each node with a `KHR_lights_punctual` light, as one of the part's lights (ADR-078): its type, point or spot; its colour, linear, 0 to 1 a channel; its intensity in candela, no less than 0; its range, above 0, where it has one; a spot's cone, 0 <= inner < outer <= pi/2; its position, the node's origin in the part's space; and a spot's direction, the node's -Z. A scale moves a light and never stretches it.
- a part's three images (ADR-079, section 8): a material's `baseColorTexture`, `emissiveTexture` and `normalTexture` with its `scale`, each a PNG in a bufferView, with its sampler's wraps; TEXCOORD_0 as float32 VEC2; TANGENT as float32 VEC4, or tangents made at load where a normal map has none.
- Corners that share a position, a normal, a material, a UV and a tangent are one vertex. A triangle whose cross product is no longer than 1e-9 m² has no area to draw: it is dropped and counted, not refused. `Check.py` prints how many.

**What it refuses,** naming the file and a JSON path: a container that is not GLB 2; JSON that does not parse; any `extensionsRequired`; a buffer with a `uri`; a sparse accessor; Draco; a mode other than 4; an accessor of another type, or past its view; an index out of range; a primitive with no material; a material named outside the seven; a colour only a texture gives; a normal of zero length; a part with no faces; a part with some faces of glow and some not; two parts giving a material two colours; a part without a point the game needs; a directional light, a light of another type, a negative intensity, a range of 0 or less, a colour outside 0 to 1, a cone out of order, or a node naming a light the file does not define; an image that is not PNG inside the .glb (JPEG, WebP, KTX2, or a file beside it), over 2,048 pixels a side, interlaced, or whose chunks or data do not check; a texture on another coordinate set than TEXCOORD_0, or moved by `KHR_texture_transform`; a textured material on a mesh with no TEXCOORD_0; one material naming two images in one slot of a part, or two emission factors or two normal scales in a part; and an image on a glow part.

**There is no budget** (D403): the loader and `Check.py` refuse no set of parts for its size, and `Check.py` prints the vertices, the triangles and the bytes as a table. Until 20 December 2026 the parts together were held to 100,000 vertices and 6,500,000 bytes, the bytes counted as the table holds them, a vertex of 52 bytes since images came (ADR-079; 28 before, as ADR-072's baked layout held it), and the figures below say "of the budget" where they were measured against it. The owner's set (PR #218) holds 72,868 vertices and 53,840 triangles in 4,436,480 bytes, 85 lights and 48 images, two of them distinct: a hull image and a panel image every part shares. The seed held 23,089 vertices and 22,340 triangles. The images have no budget yet: it is set from the measure of section 8. The 26 files are 3,180,780 bytes. On 17 December 2026, with the engine's hot face (C-36), part 26, `Check.py` measures 27 parts, 94,972 vertices and 120,568 triangles, 6,386,672 bytes as a table, 85 lights and 63 images, three of them distinct; the hot face is 33 vertices and 32 triangles of them. On 18 December 2026, with the free site rebuilt and the raider's lights out (D357, D358), it measures 27 parts, 93,142 vertices and 117,728 triangles, 6,257,432 bytes as a table, 77 lights and 63 images, three of them distinct; and with the build frame's four gantries, 91,766 vertices and 116,064 triangles, 6,165,912 bytes as a table. With the plume's room (C-46), part 27, of 50 vertices and 96 triangles, it measures 28 parts, 91,816 vertices and 116,160 triangles, 6,169,712 bytes as a table. With the seat's ship's bell at 64 sides and its tanks at 32, 94,704 vertices and 119,076 triangles, 6,354,880 bytes as a table: 97.8% of the budget's bytes. With the faces no eye or light can reach taken out (D357), 89,025 vertices and 104,511 triangles, 5,884,792 bytes as a table: 90.5% of the budget's bytes. With the bell's wall laid again (D362), 88,969 vertices and 104,511 triangles, 5,881,880 bytes; and with the tiles back on the free site and the build frame (D363), 90,089 vertices and 105,071 triangles, 5,946,840 bytes as a table: 91.5% of the budget's bytes. On 20 December 2026 it measured 92,184 vertices and 105,268 triangles, 6,058,144 bytes as a table; and with the seat's ship's fittings (D402), 95,836 vertices and 108,936 triangles, 6,292,064 bytes as a table: 96.8% of the budget's bytes, the last figure measured against it.

**`Check.py` also holds** that every part has its file and the folder holds nothing else, that every Top and socket stands on the spire's axis, and that `StationParts.h`'s enum, `STATION_PART_COUNT`, `STATION_PART_NAMES` and `STATION_REQUIRED_NODES` are `PartNames.py`'s, name for name and number for number. It runs on Python 3.11 or later with the standard library alone; CI's Linux job runs it and `TestCheck.py` on every change.

**What the check cannot see** is a whole face wound inside out, since its normal turns with it. `Render.py --backfaces` shows that: it paints every face seen from behind in magenta, and a sound set of parts shows none.

**A new part** takes the next free number in `PartNames.py`, the same name and number in `StationParts.h`'s enum and `STATION_PART_NAMES`, and a file `GameData/Models/<Name>.glb`. A number is never given to another part. A new point the game reads goes in `PartNames.py`'s `REQUIRED_NODES` and `StationParts.h`'s `STATION_REQUIRED_NODES` together.

## 3. The seed

The files were written on 16 December 2026 by `Seed/WriteGlb.py` from C-28's OBJ files, which the scripts in `Seed/` had seeded (ADR-076), with the palette the game then drew the station in and the points its code then held. The game's loader, `GltfModel.py` and `Seed/Bake.py --check` each read the files back as C-28's table, byte for byte, and the palette and the points as they were (ADR-077). On 16 December 2026 `Seed/WriteGlb.py --relight` added the seed lights (C-30, section 7) from each part's own triangles; the table, the palette and the points are unchanged, and `Bake.py --check` still passes.

## 4. Which parts make which module

A **placement** is a part, the height of its origin, its turn about the spire and a stretch along it, all from the parts' files (D318). The turn is right-handed about +Y: seen from above it is counter-clockwise, and it carries +X toward -Z. The transform of a placed part is `Translate(0, height, 0) · RotateY(turn) · Scale(1, stretch, 1)`. The stretch is 1 for everything but the build frame and the Shield.

**The stack**, from the keel up (D318): the keel, always there; then Depot, Shipyard, Habitat, Dock, Command, Lab, Array. Every part that stacks on the spire carries an empty named **`Top`** on the axis, at the height the next part stands on: a module's foot is the sum of the Tops under it, the keel's included, and a free site is one `Collar` and its Top. A repeated part is spaced by its own Top, and turned on from the one below by its Top's turn. The Mine and the Ice works are on the moon and have no part (D296).

**A module's height is the sum its placements give from the Tops,** never a table in code; antennae, arms and booms stand outside it. The levels, the counts and which parts make a module are the game's rules and stay in `GameApp/BaseStation.cpp`; only the geometry is in the files. A **socket** is a named empty a part carries another part on, on the axis: the game reads its height and its turn. Command's lock, a Dock arm's berth and the Shipyard's frame are points ships stand by (below). `Check.py` refuses a Top or a socket off the axis.

**How each module stacks,** from its foot. k counts from 0; "a Top" is that part's Top, its height and its turn.

| Module | Placements |
|---|---|
| Array, level n | n `ArrayMast`, each on the Top of the one below and turned on by it; then `ArrayTip` on the last mast's Top, not turned. Height: n mast Tops and the tip's Top |
| Lab, level n | `LabCore`; then `LabBoom` k for k under n, at `LabCore`'s socket `Boom1`, `Boom2` or `Boom3`, at its height and turn. Height: the core's Top |
| Command, level n | `CommandCore`; then n - 1 `CommandDeck`, the first on the core's Top and each on the Top of the one below; then `CommandCap` on the last Top. Height: the core's, the decks' and the cap's Tops |
| Dock, level n | n `DockHub`, each on the Top of the one below; on each hub its `DockArm` at the hub's socket `Arm`, turned by it, and by 180 more for every arm, so that the first arm, the topmost, and the next stand to one side and the other. Height: n hub Tops |
| Habitat, level n | n `HabitatRing`, each on the Top of the one below. Height: n ring Tops |
| Shipyard, level n | `ShipyardEnd`; n `ShipyardBay`, the first on the end's Top and each on the Top of the one below; a second `ShipyardEnd` on the last bay's Top. Height: two end Tops and n bay Tops |
| Depot, level n | a `DepotTier` for every two tanks, each on the Top of the one below and turned on by it; on each tier its first `DepotTank` at the tier's socket `Tank1` and its second at `Tank2`, each at its height and turn. Height: the tiers' Tops |
| A free site | `Collar`. Height: its Top |
| A module in build | `BuildFrame` at the module's foot, stretched along the spire by the module's height over the frame's own Top |
| Shield, level n | `ShieldField` at the keel's foot, stretched by the station's height / 600; `ShieldCoil` k for k under n, not stretched, at the middle of the k-th of n equal shares of the capsule's straight length, the shares stepping over the Dock's sections and 15 m either side of them (`Seed/Assembly.py`'s `CoilHeights`). The capsule's ends and radius are the `ShieldField` part's bounds, its lowest and highest points and its reach from the axis; the stretch, the 600 m it is made for, the shares and the 15 m are rules and stay in code. The game also draws both narrower round a station shorter than 600 m, by its share of 600 m and never under a half (`ShieldAcrossShare`, `GameApp/ShieldGlow.h`) |

**The seed's numbers,** which the files were written with and the code held before D318. Each is a Top's or a socket's height, in metres, and a turn in degrees where it has one:

| Part | Top | Sockets |
|---|---|---|
| `Keel` | 44 | |
| `Collar` | 14 | |
| `BuildFrame` | 20 | |
| `DepotTier` | 20, turned 60 | `Tank1` at 0; `Tank2` at 0, turned 180 |
| `ShipyardEnd` | 3 | |
| `ShipyardBay` | 42 | |
| `HabitatRing` | 13 | |
| `DockHub` | 12 | `Arm` at 0 |
| `CommandCore` | 36 | |
| `CommandDeck` | 12 | |
| `CommandCap` | 8 | |
| `LabCore` | 24 | `Boom1` at 6.5; `Boom2` at 12, turned 180; `Boom3` at 17.5 |
| `ArrayMast` | 24, turned 90 | |
| `ArrayTip` | 40 | |
| `ShieldField` | bounds from -25 to 625 m, 140 m from the axis | |

They give these heights, in metres, and two lamps a level (ADR-047):

| Module | Levels 1 to the highest |
|---|---|
| Array | 64, 88, 112, 136 |
| Lab | 24, 24, 24 |
| Command | 44, 56, 68, 80, 92 |
| Dock | 12, 24, 36, 48, 60 |
| Habitat | 13, 26, 39, 52, 65, 78 |
| Shipyard | 48, 90, 132 |
| Depot | 20, 20, 40, 40, 60, 60 |

The home station with Command 1 and three free sites is 130 m tall. With every module at its highest it is 626 m.

**Where a ship stands.** These are named empties in the parts' files (ADR-077), and the game reads them from there: `Lock` and `Berth` are required, `Frame` is there for the Shipyard's ships to come. `Render.py` uses the same places for its pictures.

| Place | Empty | In whose space | Seed point | Its -Z | The ship |
|---|---|---|---|---|---|
| A Dock arm's berth | `Berth` | the `DockArm`'s | (55, 6, 0) | +X | its tail at the point, its nose along the point's -Z, so its centre is half its length further out |
| Command's lock | `Lock` | the `CommandCore`'s | (0, 15, 36) | +Z, out of the face | the seat's ship 2.4 m out, nose up the spire and belly to the lock; Command's berths along the face to either side. The game takes the face as toward +Z whatever the empty's turn |
| The Shipyard's frame | `Frame` | the `ShipyardBay`'s | (0, 21, 0), the middle of the bay on the axis | +Y | a hull up to 36 m across, its nose up or down the spire; a bay is 42 m long. Not read by the game yet |

A stretched part needs its normals carried by the inverse transpose and made unit again, as any non-uniform scale does.

## 5. The parts

| Number | Part | Seeded by, in `Seed/` | What it is |
|---|---|---|---|
| 0 | `Keel` | `Keel.py` | the lifter's berth, the reactor and two radiators: 94 m across, 44 m tall |
| 1 | `DepotTier` | `Depot.py` | a length of spine with two cradles and two holds |
| 2 | `DepotTank` | `Depot.py` | one tank at +X of its tier, 15 m across |
| 3 | `ShipyardEnd` | `Shipyard.py` | the spider between the spire's joint and the frame's four longerons |
| 4 | `ShipyardBay` | `Shipyard.py` | one bay of the open frame, 40 m square and 42 m long |
| 5 | `HabitatRing` | `Habitat.py` | one ring, 52 m across, on its length of spine, a radiator to either side along Z |
| 6 | `DockHub` | `Dock.py` | one length of the hub, 12 m, the socket of one arm |
| 7 | `DockArm` | `Dock.py` | one arm along +X, its berth 55 m from the axis |
| 8 | `CommandCore` | `Command.py` | Command at level 1: a hexagon 60 m across, the lock toward +Z, a radiator to either side along X |
| 9 | `CommandDeck` | `Command.py` | one deck, 44 m across, with its own pair of radiators |
| 10 | `CommandCap` | `Command.py` | the roof, with three whips |
| 11 | `LabCore` | `Lab.py` | a drum 26 m across |
| 12 | `LabBoom` | `Lab.py` | one boom through the drum: a sensor head at +X, a dish at -X |
| 13 | `ArrayMast` | `Array.py` | 24 m of lattice mast with a 16 m dish toward +X |
| 14 | `ArrayTip` | `Array.py` | the mast's head: a pole, a yard and whips |
| 15 | `Collar` | `Frames.py`; rebuilt by `Edits/Collar.py`, its tiles by `Edits/Decals.py` | a free site: a length of spine between two plates, with six stub arms, each ending in a housing that holds a lamp strip, lit while the site is planned (D357); on the spine, six access panels and eighteen clamps (D363) |
| 16 | `BuildFrame` | `Frames.py`; rebuilt by `Edits/BuildFrame.py`, its tiles by `Edits/Decals.py` | scaffold 70 m across and 20 m tall, stretched to its section: four corner gantries with crossed braces, open for 30 m along X and along Z, a work-lamp strip up one post of each, lit while the build runs (D357); up each side of a lamp housing, two access panels and two grilles (D363) |
| 17 | `ShieldField` | `Shield.py` | the Shield's glow: a capsule of glow round a station 600 m tall, 280 m across and 650 m long, from 25 m below the keel's foot; once the lattice's six ribs |
| 18 | `ShieldCoil` | `Shield.py` | one superconducting coil of the field, 250 m across, its winding and cryostat one tube 1 m thick, of the dark panel metal (D310) and no lamp; once a hoop of the lattice |
| 19 | `SeatShip` | `Hulls.py`; edited by `Edits/SeatShipBell.py`, `Edits/SeatShipTanks.py`, `Edits/SeatShipBellWall.py` and `Edits/SeatShipFittings.py` | the seat's own ship, 30 m: a slim hull with a canopy, a tank of 32 sides to either side, two radiators aft, and its engine's bell of 64 sides with a dark ribbed inner wall, whose throat, exit and last wall `MakeExhaust.py` measures; its fittings are bands and tie rods on the tanks, fuel, pressurant and coolant lines, ribs down the bell and insulation on the skirt |
| 20 | `SurveyShip` | `Hulls.py` | 45 m: a great dish forward, a probe, a boom to either side, two radiators |
| 21 | `GuardShip` | `Hulls.py` | 60 m: a broad armoured wedge with three gun mounts, four radiators over and under the engines |
| 22 | `Freighter` | `Hulls.py` | 110 m: a spine with ten containers in twelve slots |
| 23 | `Settler` | `Hulls.py` | 120 m: a shield plate, four landers, a habitat drum, four tanks and four radiators |
| 24 | `Trader` | `Hulls.py`; edited by `Edits/Trader.py` | 80 m: three cargo spheres on a keel beam, two radiators aft; no accent and no plate of Cradle's, since it is a caller from elsewhere (D357) |
| 25 | `Raider` | `Hulls.py`; edited by `Edits/Raider.py` | 50 m: two long prongs ahead of a pod, an engine out on a boom to either side; dark but for three pale faces, with no light of its own (D358) |
| 26 | `Exhaust` | `MakeExhaust.py`, not in `Seed/` | the seat's ship's nuclear thermal engine's core, seen through the throat: a disc of glow across the throat, in the frame of the bell's exit (C-36, ADR-073) |
| 27 | `Plume` | `MakeExhaust.py`, not in `Seed/` | the room the engine's plume is drawn in while it burns: a cone of glow from the bell's exit along its last wall's slope, 60 m long, in the frame of the bell's exit (C-46, ADR-073) |
| 28 | `MineHead` | `MakeWorks.py`, not in `Seed/` | the Mine on the ground (D462, ADR-102): a hall with its headframe over the shaft, 77 m tall, its middle on the axis and its foot on y = 0 |
| 29 | `MineBin` | the same | one bin on its legs, one a level, on a ring round the head, its conveyor toward the middle |
| 30 | `IceStill` | the same | the Ice works on the ground: a hall with its columns and two radiators |
| 31 | `IceTank` | the same | one tank, one a level, on a ring round the still |
| 32 | `LifterFoot` | the same | the foot of the lifter: a round pad with its mast, 78 m tall, from whose top the game draws the cable |

**A part's number is for good.** It is its value in `enum class StationPart` and its `partId` in the table. A new part takes the next free number in `PartNames.py`, and a number is never given to another part.

**A level is a count of something:** dishes on the Array, booms on the Lab, decks on Command, arms on the Dock, rings on the Habitat, bays on the Shipyard, tanks on the Depot, coils on the Shield. A coil is a current that makes the field (D193); the game also draws a stronger Shield's glow a little brighter.

**Lamps.** The faces that are lights carry material 3, and the game sets their light for each drawn part. A module has two lamps a level (ADR-047), and section 4's table counts them. The part a level adds carries both: a mast's lit collar and the feed of its dish, a boom's two ends, a deck's two rows, an arm's two berth lights, a ring's two rows of ports, a bay's two floodlights, a tank's two bands. The Command core carries level 1's two rows. The keel has two lamps of its own, and each hull has running lights. The Shield has no lamp: it is all glow, and the game sets how bright it is drawn.

**Nothing is a wing (D193).** There is no air, so no hull has a wing, a fin or a swept surface. Every flat panel is a radiator: slats on a manifold (D369), edge on to the axis of the ship or of the spire. Heat is shed where it is made: the keel's reactor, Command's core and each of its decks, and each ring of the Habitat carry their own pair, so the area grows with the level. At 18 W/m² nothing here is a solar array.

**Materials.** Hull is the pressure hull and the tanks. Panel is a radiator, a walkway or a dark container. Glass is a row of windows. Truss is a strut, a boom or an engine bell. Accent is a fitting in the seat's colour, kept for the seat's own station and ships (D357): the Trader and the Raider carry none. Glow is light and never a solid: the faint emission of the plasma the Shield's field holds, which the game draws added over the station by a pass of its own (C-21, ADR-072), and the core of the seat's ship's engine seen through its throat, white-hot (C-36, ADR-073). A part is all glow or has none, and the loader and `Check.py` refuse one that is half glow. The colours are the files' (section 2).

## 6. The pictures

`Render.py` imports each part's file with Blender's own glTF importer, places the parts by `Seed/Assembly.py`'s rules with the files' Tops, sockets, lock and berth (the Depot's tanks and the Dock's arms keep the seed's turns there), and writes thirteen PNG files to the output directory chosen with `--out`, each under 400 KB, and fails if one is over.

| File | What it shows |
|---|---|
| `StationCommand1Dark.png` | the home station at Command 1 with three free sites, its lamps out, the star behind it |
| `StationCommand5Lit.png` | the home station with every module at its highest, lit |
| `StationPhone.png` | the station as a phone shows it: 70 mm tall at 160 dpi, a pixel of the picture to a pixel of the phone. Dark at Command 1, full and lit, full with Shield 5, and full as a black shape against a lit limb |
| `FamiliesArrayShipyard.png`, `FamiliesCommandHabitatDepot.png`, `FamiliesDockLab.png` | each of those families alone, at its lowest level and its highest |
| `FamiliesKeelCollarFrame.png` | the keel, a collar, and the build frame round a Habitat 3 and a Command 2 |
| `Shield.png` | the full station inside Shield 1 and Shield 5: one coil and five, and the glow as faint as the game draws it at rest, an even glow brightest at the rim, without the game's drifting filaments, which `Tools/ScreenPreview` shows |
| `Hulls.png`, `HullsSilhouette.png` | the seven hulls at one scale: lit and three quarters on, then side on as black shapes |
| `DockWithShips.png` | ships at the Dock's arms and the seat's ship at the lock, at true scale |
| `DockAtNight.png` | the same from the side the star does not light, where the lamps' lights are all there is |
| `Textured.png` | a part with its three images (section 8): the slab `TexturedPart.py` makes, exported as section 8 says and imported again, drawn in the pictures' own materials as every part is, its images kept: its panels and seams in the base colour, its lit windows in the emission, its seams' grooves in the normal map, the star low from its right |

A part's images are drawn in every picture: the pictures give each material their own colour and finish, and keep the images the file gives it (`Stage.WithImages`), the base colour multiplying the colour, the emission added when the lamps are lit, the normal map at the file's scale. [The recorded TexturedPreview.png](https://github.com/Zwaliebaba/VectorZero/blob/c7a5750be499171e754f780fe4317bb2b46d8039/Design/Mockups/Station/TexturedPreview.png), beside them, is `Tools/ScreenPreview`'s picture of the station with `MakeTextureMeasure.py`'s textured parts (its README says how).

**The light** is one distant light under a dark sky, the star, its disc 0.062 degrees across as Valen's is, so its shadows' edges widen by 1.08 mm a metre behind their caster as the game's do (D321, ADR-080), with no bounce, and on a lit part its lamps' lights, each as strong against the star as the game makes it (section 7): Blender's point light of 4 pi x the sun's strength x I / 1,731 W for a light of I candela. A face in shadow shows a hundredth of its own colour, so that its edge can be seen. A lit lamp's own face glows for the camera. The pictures before `DockAtNight.png` were rendered before the lights lit them; rendered again, fewer than 300 pixels of `DockWithShips.png` change by more than 8 of 255, since the star outshines a lamp on any face it reaches. The pictures are review material, not the game: the game's renderer draws the same files its own way.

**Three things in the pictures are not in the files,** and are the leader's and the owner's to settle: which sites stand free at Command 1 (the pictures show three collars, which carry no module); which ship waits at which arm; and how the seat's ship sits at the lock.

## 7. The lamps' lights

A part's lights (ADR-078, D319) are glTF's `KHR_lights_punctual` point and spot lights on its nodes, which Blender exports with Punctual Lights on. They light the station and the ships near them by the inverse square, go up and down with their part's lamps (lit, dark, the recovery's quarter, a free collar dark), and every one casts shadows, so none reaches through a hull. A lamp's own faces are the cover its light shines through: they cast no shadow.

**How strong.** A light of I candela gives I / d² lux at d metres, on the same scale as the star, whose illuminance at the station is the Sun's 128,000 lux at 1 AU over Hollin's 8.6 AU squared: 1,731 lux, 1.35 per cent of the Sun's (D193). A lamp is therefore as strong against the star as it would be out there. In Blender, export with **Lighting Mode: Standard**: the exporter then writes a point light's watts as candela the way glTF defines them, 683 / (4 pi) cd a watt.

**How far.** A light reaches where it falls to a thousandth of the star's illuminance, 1.73 lux, or to its glTF range if that is shorter: a 1,000 cd lamp reaches 24 m. A part is lit only by the lights whose reach meets its box, up to 64 of them, the strongest at its nearest point first (`MESH_LIGHTS_PER_PART`).

**Where.** A light must stand at least 0.25 m clear of any surface it lights past: nearer than that its shadow map does not see the surface.

**The seed lights** are made by one rule (`Seed/WriteGlb.py`): the lamp faces that touch are a cluster; its faces are split by the axis their normal is nearest; each side with a fifth of its cluster's area has one point light at its centroid, 0.5 m out, in the lamp's colour. A lit band is taken to shine as a lit sign does at night, about 320 cd/m², which sends 1,000 lm out of each square metre; its light goes into the half of space its side faces, so its intensity is its flux over 2 pi: a side of 16.4 m² of a Habitat ring gives 2,617 cd. They are a starting point for the owner to tune.

| Part | Lights | Candela each |
|---|---|---|
| `Keel` | 6 | 1,668 (4), 883 (2) |
| `DepotTank` | 8 | 954 |
| `ShipyardBay` | 8 | 917 |
| `HabitatRing` | 8 | 2,617 |
| `DockArm` | 2 | 770 |
| `CommandCore` | 4 | 4,775 |
| `CommandDeck` | 4 | 3,151 |
| `LabBoom` | 3 | 1,432, 180 (2) |
| `ArrayMast` | 4 | 821 (2), 223 (2) |
| `SeatShip` | 4 | 153 |
| `SurveyShip` | 4 | 306 (2), 1,019 (2) |
| `GuardShip` | 4 | 891 |
| `Freighter` | 4 | 573 |
| `Settler` | 8 | 3,994 |
| `Trader` | 6 | 306 (4), 796 (2) |

That is 77 lights in the files, since the raider's eight of 344 cd were taken out (D358); the full station at every module's highest level with the Dock full (five arms' ships, Command's two and the seat's ship) has 219, from 153 to 4,775 cd, reaching 9.4 to 52.5 m, 28.1 m on the mean. The home station at Command 1 has 10.

### Measuring their cost, on the tablet and on the desktop

The game measures the lamps' lights itself: the full station at every module's highest level, with the Shield at 5, every lamp lit and the Dock full, in a fixed pose, drawn 30 frames to settle and 600 frames at rest, then every shadow map made again 10 times, as a change of the station makes them, and then dragged round for 120 frames, 0.01 radians a frame, which makes the star's map again on every one (ADR-080, D321). It writes what it found, as JSON, into the run folder. CI's runner has no real GPU, so these figures are the owner's to take.

1. **Build Release** for the machine: on the desktop `Release|x64`, on the tablet `Release|ARM64`, in Visual Studio from `VectorZero.slnx`, or take the artifact of a manual Release run of CI for that platform.
2. **Plug the tablet in** and set Windows' power mode to Best performance on both machines; close other programs. Leave the display at its own resolution and refresh rate.
3. **Start the measure.** Either run `VectorZero.exe --measure-lights` from a terminal in the build's folder (`x64\Release` or `ARM64\Release`), or launch with `--dev`, press 9 for the developer page and tap **Measure the lamps' lights**. The game opens full screen; touch nothing.
4. **Wait** about 830 frames, some 14 seconds at 60 Hz. The station turns slowly at the end: that is the drag. A line at the bottom in red would say how many lights had no shadow map and were not drawn; there should be none.
5. **Read where it wrote.** The screen names the file: `LightMeasure-<date>-<time>.json`, in UTC, in the run folder, `%LOCALAPPDATA%\VectorZero\FirstWeek` unless `--run` names another. Close the message with the cross.
6. **Run it three times** on each machine and send the six files.

Each file holds the adapter, the frame's size, the scene (parts, lights, the limit on a part's lights and the most lights meeting one part, the shadow array's slices, its GPU memory in bytes, and lights with no map), the frames at rest (the wall time between frames, the GPU's time for the frame, the shadow maps' and the lit pass's GPU times, each as median and 95th percentile), the first making of every map, and the ten changes of the station, each one's shadow maps' GPU time with their median and 95th percentile and the views each made. The shadow maps' bytes include the star's map. Under `starShadow`: the map's bytes (`mapBytes`), its texel in metres along u and v and its depth's range; the star's pass's GPU time at rest (`atRestMilliseconds`), which should be none, since the map is not made again at rest; and the drag's: the remake's GPU time, the frame's and the lit pass's (`remakeMilliseconds`, `gpuFrameMilliseconds`, `litPassMilliseconds`), each as median and 95th percentile over its frames. The remake is also what each frame costs while a ship moves at the station.

## 8. Texture a part

A part's file may carry three images (ADR-079, D320), each optional:
- a **base colour**, which multiplies its material's colour, so that the palette holds: the palette still compares the materials' factors, never the images;
- an **emission**, a pattern of light such as rows of windows, which goes up and down with its part's lamps: full when they are lit, none when dark, a quarter in the recovery. It adds light to its own face and lights nothing else: a lit window does not light the hull beside it, which is the lamps' lights' work (section 7);
- a **normal map**, fine relief in glTF's tangent space, lit by the star and the lamps' lights. Shadows stay the geometry's: a groove casts none.

An image is the owner's, or made by a tool; never third-party art.

### In Blender

Measured with `TexturedPart.py` on `bpy` 5.3.1, which builds exactly this and checks the file.

1. **Unwrap the part.** The game reads the first UV map alone, TEXCOORD_0. Blender's exporter turns its v, which runs up the image, into glTF's, which runs down it.
2. **Base colour.** Add an **Image Texture** with the image, and a **Mix** node: Data Type **Color**, Blending **Multiply**, Factor **1**. Link the image's Color to **A**, set **B** to the material's colour, and link the Mix's Result to the Principled BSDF's **Base Color**. Blender then writes B as `baseColorFactor` and the image as `baseColorTexture` (either order of A and B does). An image linked straight to Base Color writes no factor, and nor does the legacy MixRGB node: the game refuses a material whose colour is only an image, and says to use the Mix node, rather than let it in as white and fail the palette.
3. **Emission.** The same: an Image Texture, a Mix node set to Multiply with the emission's colour in B, its Result to **Emission Color**, and **Emission Strength** 1; a strength above 1 is written as `KHR_materials_emissive_strength`, which the game reads. Linked straight, the image is written with a factor of 1. Any material may take an emission; on the `lamp` material its factor is also the lamp's colour, which only the `lamp` material gives the palette.
4. **Normal map.** An Image Texture with the image, its **Color Space** set to **Non-Color**, into a **Normal Map** node (Tangent Space, the first UV map), its Normal to the Principled BSDF's **Normal**. The node's **Strength** is written as the normal map's `scale`. The map is glTF's and Blender's convention, green up the image (+Y); a map made for DirectX, green down, needs its green channel inverted first.
5. **How it wraps.** The Image Texture's **Extension** is the image's wrap: Repeat repeats, Extend clamps, Mirror mirrors. Its Interpolation is not read: the game filters every image trilinearly with 8 times anisotropy, from mipmaps it makes at load, whatever the file's sampler asks.
6. **Export** as section 1 says, with **UVs** on, **Tangents** on and **Images: PNG**. With Tangents on, Blender's own tangents travel in the file; without, the game makes them at load, by the corners' angles and without splitting a vertex, which matched Blender's within 0.02 degrees on a smooth sphere.

**The rules.** An image is a PNG inside the `.glb`: JPEG, WebP, KTX2 and a file beside the `.glb` are refused. It is 8- or 16-bit grey, grey and alpha, RGB, RGBA, or a palette of 1 to 8 bits, 16 bits taken to 8, not interlaced (Blender never interlaces), at most 2,048 pixels a side; its alpha is read and not used, since nothing is transparent. A texture reads TEXCOORD_0 alone and is not moved by `KHR_texture_transform`. Each material of a part has its own images, one in each slot, and its own emission factor and normal scale: the hull and the panel of a part may each have their own base colour image. A material gives the same images wherever it is used in the part. An image several parts share, pixel for pixel, the game holds once. A glow part takes no image.

**What Blender does on the way through,** measured with `TexturedPart.py`: it kept each PNG byte for byte; it wrote the factor, the emission's factor and the normal map's scale exactly, to a single's precision; the UVs came through with v turned down the image, and the tangents unit, at right angles to their faces, along +u with w = +1. It writes `doubleSided: true`, which the game passes over (a closed part's back faces are culled), and a sampler that names its filters and, for Repeat, no wraps. Importing the file and exporting it again with the same settings changed nothing.

```sh
python3 Tools/StationModels/TexturedPart.py                 # with bpy: the textured slab made, exported, read back, round-tripped
python3 Tools/StationModels/Render.py Textured --out /tmp/VectorZeroStationModels
```

**The arriving ship (ADR-089).** `Edits/SeatShipMaterials.py --write` records the edit of the fitted D402 ship and needs NumPy and Pillow. Its embedded `Aft finishes` image keeps the hull lettering in its upper half and reserves the lower half for the tank ends and bell. Keep this image name when exporting so that `Edits/Lettering.py` checks the correct tiles. The hull also reads `Dome relief`. The truss uses white on the plain tile except at the bell. The rest of the ship retains the station sheets.

**Station materials (ADR-089).** `Edits/StationMaterials.py --write` records the six hull edits after the ship pass. It uses NumPy and Pillow. `Station jackets` and `Station relief` keep the common layout at half resolution with a new last row for Command's panels, the two lock sleeves and the spire jackets. The game shares matching images by content. `Edits/FinishSheet.py` holds the tools for both material passes. Keep the image names so the lettering check measures the right resolution.

**The station's plating (D457).** The plain walls of the station's parts, whose UVs lie on the sheets' first tile, take a drawing that repeats every 38.4 m in the part's own frame, so they need no unwrapping: `GameData/Textures/PlatingColor.png` and `PlatingRelief.png`, which `MakePlating.py --write` draws. A hull face on the jackets' row or on the lined plate takes its tones too. Which parts take it, and which light its windows, is `StationPartPlating` in `NeuronClient/StationParts.h`. Every image the game holds, with its mipmaps, stays under 96 MiB, which `GltfModelTests` checks.

**How the game draws them.** Base colour and emission are `R8G8B8A8_UNORM_SRGB`, read as light; a normal map is `R8G8B8A8_UNORM`. Each has its full chain of mipmaps, made at load: a colour's averaged in linear light, a normal map's averaged and made unit again. A vertex is 52 bytes: position, normal, material, UV and tangent. A part without images draws exactly as before them.

### Measuring their cost, on the tablet and on the desktop

The game measures the textures as it measures the lamps' lights (section 7): the same full station, frames and changes, over parts that each carry three images of 1,024 x 1,024, made by `MakeTextureMeasure.py` and kept out of `GameData`. Their budget is set from these figures. CI's runner has no real GPU, so they are the owner's to take.

1. **Build Release** for the machine, as in section 7.
2. **Make the textured parts**, on any machine with Python 3.11 or later: `python Tools\StationModels\MakeTextureMeasure.py C:\VZ\TextureMeasure`. It writes the 28 parts with 75 images (the Shield, the exhaust and the plume, which are glow, take none), about 105 MB, in some 25 seconds. If you made them on another machine, copy the folder to the tablet. Never write it into `GameData`.
3. **Plug the tablet in** and set Windows' power mode to Best performance on both machines; close other programs. Leave the display at its own resolution and refresh rate.
4. **Start the measure:** run `VectorZero.exe --measure-textures C:\VZ\TextureMeasure` from a terminal in the build's folder (`x64\Release` or `ARM64\Release`). The game reads the station's own parts, then the textured ones, which takes some seconds before the first frame; then it opens full screen. Touch nothing.
5. **Wait** about 830 frames, some 14 seconds at 60 Hz.
6. **Read where it wrote.** The screen names the file: `TextureMeasure-<date>-<time>.json`, in UTC, in the run folder, `%LOCALAPPDATA%\VectorZero\FirstWeek` unless `--run` names another. Close the message with the cross. The game then draws its own parts again.
7. **Run `--measure-lights` once** on each machine with the same build, for the same figures without images beside them.
8. **Run the measure of textures three times** on each machine, and send the files.

Each file holds what the lamps' lights' measure holds, and under `textures`: the count of textures, the neutral three among them; their GPU memory as Direct3D allocates it (`gpuBytes`); the CPU's time to make their mipmaps and lay them in upload memory (`mipsAndUploadMemoryMilliseconds`); the GPU's time to copy them, the vertices and the indices at the first frame (`uploadGpuMilliseconds`); the images, and the CPU's time to read the folder, every PNG decoded and every tangent made (`folderReadMilliseconds`).

On a four-core Linux container, 16 December 2026, the folder reads in 2.4 s and the mipmaps take 1.5 s: a hint of the order, not the tablet's figure. The 75 images take about 419 MB of GPU memory with their mipmaps, and as much again in upload memory until the first frames have copied them.
