# Station models (C-15, C-28, C-29, C-30, ADR-072, ADR-077, ADR-078)

The station and the ships are models the owner edits by hand in Blender: one glTF 2.0 binary file a part, `GameData/Models/<Part>.glb`, which the game reads at startup (ADR-077). A file gives the part's triangles, the colours of its materials, and its named points. This folder holds:

- **`PartNames.py`**, every part with its number for good, and the points the game needs, which `NeuronClient/StationParts.h` repeats by hand;
- **`GltfModel.py`**, the game's loader (`NeuronClient/GltfModel.cpp`) in plain Python: the same rules in the same order;
- **`Check.py`**, which reads every file as the game will, and **`TestCheck.py`**, which tests it; neither needs Blender;
- **`Render.py`**, which draws the pictures in `Design/Mockups/Station/` for the owner's approval from the files, with Blender;
- **`Seed/`**, the scripts that built the parts in code and wrote the first files. They are retired: `Seed/README.md` says what running them again would do.

It is a development tool under `Tools/`: it never ships and never links, so R14 does not bind it. The game's loader and its JSON reader are our own code (R14).

## 1. Edit a part

1. **Import** the part in Blender: File, Import, glTF 2.0 (.glb/.gltf), `GameData/Models/<Part>.glb`, with the importer's defaults. Blender shows it with +Z up, as Blender does; the export turns it back.
2. **Edit** it. Keep the conventions of section 2. Give each face one of the seven materials, **named exactly** `hull`, `panel`, `glass`, `lamp`, `truss`, `accent` or `glow`: a copy Blender names `hull.001` is refused. A surface's colour is its Principled BSDF **Base Color**; the lamp's is its **Emission** colour times its strength, where that is not black. The glow's colour is never read. Use a modifier if you like: the export applies it.
3. **Keep the points.** A point the game places by is an **empty**, named exactly, its position the point and its -Z the way it faces (section 4). Every stacking part needs its `Top`, on the spire's axis at the height the next part stands on; the Lab's core needs `Boom1` to `Boom3`, a Depot tier `Tank1` and `Tank2`, a Dock hub `Arm`, Command's core `Lock` and a Dock arm `Berth`. A file without one is refused. Move them to reshape the station: the game stacks by them. Turn an empty about the spire's axis to turn what stands on it, and a repeated part's Top to turn the next one; the game reads the turn to the whole degree where it is within a ten-thousandth of one.
4. **Light it, if you like.** A lamp's light is a Blender **point** or **spot** light (ADR-078, section 7), a child of the part or beside it, placed where the light comes from, at least 0.25 m clear of any surface it lights past. Its colour and power are the light's own. A sun light is refused: the star is the scene's. Each light casts shadows in the game, whatever Blender's shadow setting says, and goes up and down with its part's lamps.
5. **Export** over the same file: File, Export, glTF 2.0 (.glb/.gltf), with **Format: glTF Binary (.glb)**; Include **Limit to Selected Objects** with the part and its empties selected, or nothing else in the scene; Transform **+Y Up** on; Data, Mesh: **Apply Modifiers** on, **Normals** on, **UVs** off; Material: **Materials: Export**; Lighting: **Punctual Lights** on, **Lighting Mode: Standard**, so that Blender's watts become candela as glTF defines them; **Compression** off (Draco is refused). Images do not matter: the game draws no texture, and a material whose colour is only a texture is refused.
6. **Check** it: `python3 Tools/StationModels/Check.py`. A fault names the file and where in it.
7. **Run the game.** The build copies the files beside the executable, even when no code changed (F5 is enough), and the game reads them at launch; a file it refuses stops the launch with the same file and place. `GltfModelTests.EveryCommittedFileReadsClean` holds every committed file to the same rules on Windows; it pins no shape, so an edit needs no change to it.
8. **Commit** the file, and the pictures if you rendered them.

```sh
python3 Tools/StationModels/Check.py           # no Blender: every file reads clean, one palette, the points there, the budget holds
python3 Tools/StationModels/TestCheck.py       # no Blender: the loader's rules, case by case, and the committed files

python3.13 -m pip install -r Tools/StationModels/requirements.txt   # bpy 5.3.1, for the pictures: Python 3.13 only, 428 MB
python3 Tools/StationModels/Render.py          # every picture, to Design/Mockups/Station/
python3 Tools/StationModels/Render.py Hulls StationPhone      # some of them
python3 Tools/StationModels/Render.py --backfaces --out /tmp/x  # faces seen from behind in magenta
```

Measured on a four-core Linux container, 16 December 2026: `Check.py` takes 0.1 s, all eleven pictures 18 s before the lamps' lights lit them.

**After changing a part:** check, render, run `Render.py --backfaces` and look for magenta, and commit the file and the pictures together.

**What Blender does to a file on the way through,** measured by importing every seed file and exporting it with the settings above, on `bpy` 5.3.1: every triangle, material name, colour (to the bit), empty and bound survives. Blender writes one primitive a material where the seed has one a run, reorders the nodes, keeps an empty's rotation to a single's precision, and stores normals to about 0.0001, so corners that were one vertex can become two: 5 to 40 per cent more vertices a part, well inside the budget. It writes `KHR_materials_emissive_strength` only for a strength above 1.

**What does nothing yet.** Textures, UVs, tangents, skins, animations and cameras are passed over. A light is read (section 7). A file may require no extension (`extensionsRequired`), and Draco compression and sparse accessors are refused.

## 2. The files and the rules

**Conventions** are glTF's: right-handed, metres, +Y along the spire toward the mast, a front face counter-clockwise. A part that stacks has its origin on the axis at its lower face. A ship's origin is its centre, its nose toward -Z and its roof toward +Y.

**Materials.** The seven are known by name, in the order of their numbers: 0 `hull`, 1 `panel`, 2 `glass`, 3 `lamp`, 4 `truss`, 5 `accent`, 6 `glow`. A surface's colour is its `baseColorFactor`, which Blender writes linear, as the mesh pass reads it. The lamp's is `emissiveFactor` times `KHR_materials_emissive_strength`'s strength when that is not black, otherwise its base colour; each channel is clamped to 1, since the lamp's colour is the light it shows and the screen shows no more. The glow's colour is never read: the game draws the Shield in the [O III] green of `GameApp/ShieldGlow.h` (D193), and the name alone marks a part as glow. **There is one palette:** every part that uses a material gives it the same colour within 1/1000 a channel, or the load fails naming both files. A material no part uses is black. The seed palette is the one the game drew the station in before, from the theme (ADR-077).

**What the loader reads** (`NeuronClient/GltfModel.h`, and `GltfModel.py` beside this file):
- the GLB container, version 2, its JSON chunk and one BIN chunk, which is buffer 0;
- the default scene's node tree, each node by its translation, rotation and scale or by a matrix; every mesh node's triangles are placed in the part's space, its normals by the inverse transpose and made unit, and a node that mirrors has its triangles' winding reversed;
- primitives of mode 4, triangles; POSITION as float32 VEC3; NORMAL as float32 VEC3, or the triangle's flat normal when there is none; indices of 8, 16 or 32 bits, or none; any byteStride and byteOffset;
- each named node with no mesh, camera or light, as a point: its position in the part's space and its -Z.
- each node with a `KHR_lights_punctual` light, as one of the part's lights (ADR-078): its type, point or spot; its colour, linear, 0 to 1 a channel; its intensity in candela, no less than 0; its range, above 0, where it has one; a spot's cone, 0 <= inner < outer <= pi/2; its position, the node's origin in the part's space; and a spot's direction, the node's -Z. A scale moves a light and never stretches it.
- Corners that share a position, a normal and a material are one vertex. A triangle whose cross product is no longer than 1e-9 m² has no area to draw: it is dropped and counted, not refused. `Check.py` prints how many.

**What it refuses,** naming the file and a JSON path: a container that is not GLB 2; JSON that does not parse; any `extensionsRequired`; a buffer with a `uri`; a sparse accessor; Draco; a mode other than 4; an accessor of another type, or past its view; an index out of range; a primitive with no material; a material named outside the seven; a colour only a texture gives; a normal of zero length; a part with no faces; a part with some faces of glow and some not; two parts giving a material two colours; a part without a point the game needs; a directional light, a light of another type, a negative intensity, a range of 0 or less, a colour outside 0 to 1, a cone out of order, or a node naming a light the file does not define; and the budget.

**The budget** is 100,000 vertices and 3,000,000 bytes over every part, the bytes counted as the old baked layout would hold them (ADR-072). The seed holds 23,089 vertices and 22,340 triangles in 915,836 bytes, and 85 lights. Its 26 files are 1,323,948 bytes.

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
| 15 | `Collar` | `Frames.py` | a free site: a thin spine in an open ring of struts |
| 16 | `BuildFrame` | `Frames.py` | scaffold 64 m across and 20 m tall, stretched to its section |
| 17 | `ShieldField` | `Shield.py` | the Shield's glow: a capsule of glow round a station 600 m tall, 280 m across and 650 m long, from 25 m below the keel's foot; once the lattice's six ribs |
| 18 | `ShieldCoil` | `Shield.py` | one superconducting coil of the field, 250 m across, its winding and cryostat one tube 1 m thick, of the dark panel metal (D310) and no lamp; once a hoop of the lattice |
| 19 | `SeatShip` | `Hulls.py` | the seat's own ship, 30 m: a slim hull with a canopy, a tank to either side, two radiators aft |
| 20 | `SurveyShip` | `Hulls.py` | 45 m: a great dish forward, a probe, a boom to either side, two radiators |
| 21 | `GuardShip` | `Hulls.py` | 60 m: a broad armoured wedge with three gun mounts, four radiators over and under the engines |
| 22 | `Freighter` | `Hulls.py` | 110 m: a spine with ten containers in twelve slots |
| 23 | `Settler` | `Hulls.py` | 120 m: a shield plate, four landers, a habitat drum, four tanks and four radiators |
| 24 | `Trader` | `Hulls.py` | 80 m: three cargo spheres on a keel beam, two radiators aft |
| 25 | `Raider` | `Hulls.py` | 50 m: two long prongs ahead of a pod, an engine out on a boom to either side |

**A part's number is for good.** It is its value in `enum class StationPart` and its `partId` in the table. A new part takes the next free number in `PartNames.py`, and a number is never given to another part.

**A level is a count of something:** dishes on the Array, booms on the Lab, decks on Command, arms on the Dock, rings on the Habitat, bays on the Shipyard, tanks on the Depot, coils on the Shield. A coil is a current that makes the field (D193); the game also draws a stronger Shield's glow a little brighter.

**Lamps.** The faces that are lights carry material 3, and the game sets their light for each drawn part. A module has two lamps a level (ADR-047), and section 4's table counts them. The part a level adds carries both: a mast's lit collar and the feed of its dish, a boom's two ends, a deck's two rows, an arm's two berth lights, a ring's two rows of ports, a bay's two floodlights, a tank's two bands. The Command core carries level 1's two rows. The keel has two lamps of its own, and each hull has running lights. The Shield has no lamp: it is all glow, and the game sets how bright it is drawn.

**Nothing is a wing (D193).** There is no air, so no hull has a wing, a fin or a swept surface. Every flat panel is a radiator: a rectangle on a short boom, edge on to the axis of the ship or of the spire. Heat is shed where it is made: the keel's reactor, Command's core and each of its decks, and each ring of the Habitat carry their own pair, so the area grows with the level. At 18 W/m² nothing here is a solar array.

**Materials.** Hull is the pressure hull and the tanks. Panel is a radiator, a walkway or a dark container. Glass is a row of windows. Truss is a strut, a boom or an engine bell. Accent is a fitting in the seat's colour. Glow is light and never a solid: the faint emission of the plasma the Shield's field holds, which the game draws added over the station by a pass of its own (C-21, ADR-072). A part is all glow or has none, and the loader and `Check.py` refuse one that is half glow. The colours are the files' (section 2).

## 6. The pictures

`Render.py` imports each part's file with Blender's own glTF importer, places the parts by `Seed/Assembly.py`'s rules with the files' Tops, sockets, lock and berth (the Depot's tanks and the Dock's arms keep the seed's turns there), and writes twelve PNG files to `Design/Mockups/Station/`, each under 400 KB, and fails if one is over.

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

**The light** is one hard distant light under a dark sky, with no bounce, and on a lit part its lamps' lights, each as strong against the star as the game makes it (section 7): Blender's point light of 4 pi x the sun's strength x I / 1,731 W for a light of I candela. A face in shadow shows a hundredth of its own colour, so that its edge can be seen. A lit lamp's own face glows for the camera. The pictures before `DockAtNight.png` were rendered before the lights lit them; rendered again, fewer than 300 pixels of `DockWithShips.png` change by more than 8 of 255, since the star outshines a lamp on any face it reaches. The pictures are review material, not the game: the game's renderer draws the same files its own way.

**Three things in the pictures are not in the files,** and are the leader's and the owner's to settle: which sites stand free at Command 1 (the pictures show three collars, which carry no module); which ship waits at which arm; and how the seat's ship sits at the lock.

## 7. The lamps' lights

A part's lights (ADR-078, D319) are glTF's `KHR_lights_punctual` point and spot lights on its nodes, which Blender exports with Punctual Lights on. They light the station and the ships near them by the inverse square, go up and down with their part's lamps (lit, dark, the recovery's quarter, a free collar dark), and every one casts shadows, so none reaches through a hull. A lamp's own faces are the cover its light shines through: they cast no shadow.

**How strong.** A light of I candela gives I / d² lux at d metres, on the same scale as the star, whose illuminance at the station is the Sun's 128,000 lux at 1 AU over Hollin's 8.6 AU squared: 1,731 lux, 1.35 per cent of the Sun's (D193). A lamp is therefore as strong against the star as it would be out there. In Blender, export with **Lighting Mode: Standard**: the exporter then writes a point light's watts as candela the way glTF defines them, 683 / (4 pi) cd a watt.

**How far.** A light reaches where it falls to a thousandth of the star's illuminance, 1.73 lux, or to its glTF range if that is shorter: a 1,000 cd lamp reaches 24 m. A part is lit only by the lights whose reach meets its box, the strongest eight at its nearest point (`MESH_LIGHTS_PER_PART`).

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
| `Raider` | 8 | 344 |

That is 85 lights in the files; the full station at every module's highest level with the Dock full (five arms' ships, Command's two and the seat's ship) has 219, from 153 to 4,775 cd, reaching 9.4 to 52.5 m, 28.1 m on the mean. The home station at Command 1 has 10.

### Measuring their cost, on the tablet and on the desktop

The game measures the lamps' lights itself: the full station at every module's highest level, with the Shield at 5, every lamp lit and the Dock full, in a fixed pose, drawn 30 frames to settle and 600 frames at rest, and then every shadow map made again 10 times, as a change of the station makes them. It writes what it found, as JSON, into the run folder. CI's runner has no real GPU, so these figures are the owner's to take.

1. **Build Release** for the machine: on the desktop `Release|x64`, on the tablet `Release|ARM64`, in Visual Studio from `VectorZero.slnx`, or take the artifact of a manual Release run of CI for that platform.
2. **Plug the tablet in** and set Windows' power mode to Best performance on both machines; close other programs. Leave the display at its own resolution and refresh rate.
3. **Start the measure.** Either run `VectorZero.exe --measure-lights` from a terminal in the build's folder (`x64\Release` or `ARM64\Release`), or launch with `--dev`, press 9 for the developer page and tap **Measure the lamps' lights**. The game opens full screen; touch nothing.
4. **Wait** about 700 frames, some 12 seconds at 60 Hz. A line at the bottom in red would say how many lights had no shadow map and were not drawn; there should be none.
5. **Read where it wrote.** The screen names the file: `LightMeasure-<date>-<time>.json`, in UTC, in the run folder, `%LOCALAPPDATA%\VectorZero\FirstWeek` unless `--run` names another. Close the message with the cross.
6. **Run it three times** on each machine and send the six files.

Each file holds the adapter, the frame's size, the scene (parts, lights, the limit of eight and the most lights meeting one part, the shadow array's slices, its GPU memory in bytes, and lights with no map), the frames at rest (the wall time between frames, the GPU's time for the frame, the shadow maps' and the lit pass's GPU times, each as median and 95th percentile), the first making of every map, and the ten changes of the station, each one's shadow maps' GPU time with their median and 95th percentile and the views each made.
