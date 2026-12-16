# Station models (C-15, C-28, ADR-072, ADR-076)

The station and the ships are models the owner edits by hand in Blender: one Wavefront OBJ file a part in `GameData/Models/`, which the game reads at startup (ADR-076). This folder holds:

- **`PartNames.py`**, every part with its number for good, which `NeuronClient/StationParts.h` repeats by hand;
- **`ObjModel.py`**, the game's loader (`NeuronClient/ObjModel.cpp`) in plain Python: the same rules in the same order;
- **`Check.py`**, which reads every file as the game will, and **`TestCheck.py`**, which tests it; neither needs Blender;
- **`Render.py`**, which draws the pictures in `Design/Mockups/Station/` for the owner's approval from the files, with Blender;
- **`Seed/`**, the scripts that built the parts in code and wrote the files once, on 16 December 2026. They are retired: `Seed/README.md` says what running them again would do.

It is a development tool under `Tools/`: it never ships and never links, so R14 does not bind it. The game's loader is our own code (R14).

## 1. Edit a part

1. **Import** the part in Blender: File, Import, Wavefront (.obj), `GameData/Models/<Part>.obj`, with **Forward Axis -Z**, **Up Axis Y** and **Scale 1.0** (Blender's defaults). The materials come in by name from `Materials.mtl`, in the colours the game draws them.
2. **Edit** it. Keep the conventions of section 2 and assign each face one of the seven materials. Use a modifier if you like: the export applies it.
3. **Export** over the same file: File, Export, Wavefront (.obj), with **Limit to Selected Only** on and only the part selected, **Forward Axis -Z**, **Up Axis Y**, **Scale 1.0**, **Apply Modifiers** on, **Normals** on ("Write normals"), **Materials** on ("Write materials", which writes the `usemtl` lines the game reads), and **UV Coordinates** off, since the game passes them over. **Triangulated Mesh** is optional: the loader triangulates any polygon, concave ones included. The exporter also writes a `<Part>.mtl` beside the file; git ignores it, and the game reads only the names.
4. **Check** it: `python3 Tools/StationModels/Check.py`. A fault names the file and the line.
5. **Run the game.** The build copies the files beside the executable, even when no code changed (F5 is enough), and the game reads them at launch; a file it refuses stops the launch with the same file and line.
6. **Commit** the file, and the pictures if you rendered them. `ObjModelTests.EveryCommittedFileReadsClean` holds every committed file to the same rules on Windows; it pins no shape, so an edit needs no change to it.

```sh
python3 Tools/StationModels/Check.py           # no Blender: every file reads clean, the budget holds, the header names the parts
python3 Tools/StationModels/TestCheck.py       # no Blender: the loader's rules, case by case, and the committed files

python3.13 -m pip install -r Tools/StationModels/requirements.txt   # bpy 5.3.1, for the pictures: Python 3.13 only, 428 MB
python3 Tools/StationModels/Render.py          # every picture, to Design/Mockups/Station/
python3 Tools/StationModels/Render.py Hulls StationPhone      # some of them
python3 Tools/StationModels/Render.py --backfaces --out /tmp/x  # faces seen from behind in magenta
```

Measured on a four-core Linux container, 16 December 2026: `Check.py` takes 0.16 s, all eleven pictures 17 s.

**After changing a part:** check, render, run `Render.py --backfaces` and look for magenta, and commit the file and the pictures together.

## 2. The files and the rules

**Conventions** are glTF's: right-handed, metres, +Y along the spire toward the mast, a front face counter-clockwise. A part that stacks has its origin on the axis at its lower face. A ship's origin is its centre, its nose toward -Z and its roof toward +Y. Blender's OBJ importer and exporter map these with Forward -Z and Up Y.

**The materials** are the names in `Materials.mtl`, in the order of their numbers: 0 `hull`, 1 `panel`, 2 `glass`, 3 `lamp`, 4 `truss`, 5 `accent`, 6 `glow`. The game reads the name of each `usemtl` and nothing else of the MTL; the `Kd` there is the colour the game draws the material in, so that Blender shows it the same. A material named otherwise, `hull.001` for a copy Blender made, is a fault.

**What the loader reads** (`NeuronClient/ObjModel.h`, and `ObjModel.py` beside this file):
- `v`, `vn`, `f` in the forms `v`, `v/vt`, `v//vn` and `v/vt/vn`, negative indices, polygons of three corners or more, `usemtl`, and comments; `vt`, `o`, `g`, `s`, `mtllib`, `l` and any other keyword are passed over.
- A polygon is triangulated by ear clipping in its best-fit plane: a convex one is a fan from its first corner, a concave one is cut correctly.
- A face with no `vn` gets its flat normal; a `vn` off unit length by more than 1e-5 is made unit.
- Corners that share a position, a normal and a material are one vertex. A round surface has smooth normals across its faces and a hard edge has two vertices.
- A triangle whose cross product is no longer than 1e-9 m² has no area to draw: it is dropped and counted, not refused. `Check.py` prints how many.

**What it refuses,** naming the line: a material outside the seven; a face before any `usemtl`; an index out of range, or 0; a number that is not one, or is not finite as a single; a `vn` of zero length; a face with normals at some corners and not at others; a part with no faces; a part with some faces of glow and some not; and the budget.

**The budget** is 100,000 vertices and 3,000,000 bytes over every part, the bytes counted as the old baked layout would hold them (ADR-072: 16 a table, 48 a part, 28 a vertex, 4 an index). The seed holds 23,089 vertices and 22,340 triangles in 915,836 bytes: a quarter of the vertices and a third of the bytes. Its 26 files are 1,061,000 bytes.

**`Check.py` also holds** that every part has its file and no `.obj` names no part, that `Materials.mtl` defines the seven, and that `StationParts.h`'s enum, `STATION_PART_COUNT` and `STATION_PART_NAMES` are `PartNames.py`'s, name for name and number for number. It runs on Python 3.11 or later with the standard library alone; CI's Linux job runs it and `TestCheck.py` on every change.

**What the check cannot see** is a whole face wound inside out, since its normal turns with it. `Render.py --backfaces` shows that: it paints every face seen from behind in magenta, and a sound set of parts shows none. A card seen from both sides is two faces back to back, each on its own vertices: Blender keeps only one of two faces on the same vertices.

**A new part** takes the next free number in `PartNames.py`, the same name and number in `StationParts.h`'s enum and `STATION_PART_NAMES`, and a file `GameData/Models/<Name>.obj`. A number is never given to another part.

## 3. The seed

The files were written once, on 16 December 2026, by `Seed/WriteObj.py` from the table the scripts in `Seed/` last baked, after `Seed/Bake.py --check` on `bpy` 5.3.1 confirmed the committed table was theirs. The game's loader, `ObjModel.py` and `Seed/Bake.py --check` each read the files back as that table, byte for byte (ADR-076).

## 4. Which parts make which module

A **placement** is a part, the height of its origin, its turn about the spire and a stretch along it. The turn is right-handed about +Y: seen from above it is counter-clockwise, and it carries +X toward -Z. The transform of a placed part is `Translate(0, height, 0) · RotateY(turn) · Scale(1, stretch, 1)`. The stretch is 1 for everything but the build frame and the Shield.

**The stack**, from the keel up: the keel, 44 m, always there; then Depot, Shipyard, Habitat, Dock, Command, Lab, Array. A module's foot stands at the sum of the heights under it. A free site is one `Collar`, 14 m. The Mine and the Ice works are on the moon and have no part (D296).

**A module's height is in this table, not in a part's bounds:** antennae, arms and booms stand outside the height a part takes on the spire.

| Module | Level | Parts | Height, m | Lamps |
|---|---|---|---|---|
| Array | 1 | ArrayMast + ArrayTip | 64 | 2 |
| Array | 2 | 2 ArrayMast + ArrayTip | 88 | 4 |
| Array | 3 | 3 ArrayMast + ArrayTip | 112 | 6 |
| Array | 4 | 4 ArrayMast + ArrayTip | 136 | 8 |
| Lab | 1 | LabCore + LabBoom | 24 | 2 |
| Lab | 2 | LabCore + 2 LabBoom | 24 | 4 |
| Lab | 3 | LabCore + 3 LabBoom | 24 | 6 |
| Command | 1 | CommandCore + CommandCap | 44 | 2 |
| Command | 2 | CommandCore + CommandDeck + CommandCap | 56 | 4 |
| Command | 3 | CommandCore + 2 CommandDeck + CommandCap | 68 | 6 |
| Command | 4 | CommandCore + 3 CommandDeck + CommandCap | 80 | 8 |
| Command | 5 | CommandCore + 4 CommandDeck + CommandCap | 92 | 10 |
| Dock | 1 | DockHub + DockArm | 12 | 2 |
| Dock | 2 | 2 DockHub + 2 DockArm | 24 | 4 |
| Dock | 3 | 3 DockHub + 3 DockArm | 36 | 6 |
| Dock | 4 | 4 DockHub + 4 DockArm | 48 | 8 |
| Dock | 5 | 5 DockHub + 5 DockArm | 60 | 10 |
| Habitat | 1 | HabitatRing | 13 | 2 |
| Habitat | 2 | 2 HabitatRing | 26 | 4 |
| Habitat | 3 | 3 HabitatRing | 39 | 6 |
| Habitat | 4 | 4 HabitatRing | 52 | 8 |
| Habitat | 5 | 5 HabitatRing | 65 | 10 |
| Habitat | 6 | 6 HabitatRing | 78 | 12 |
| Shipyard | 1 | 2 ShipyardEnd + ShipyardBay | 48 | 2 |
| Shipyard | 2 | 2 ShipyardEnd + 2 ShipyardBay | 90 | 4 |
| Shipyard | 3 | 2 ShipyardEnd + 3 ShipyardBay | 132 | 6 |
| Depot | 1 | DepotTier + DepotTank | 20 | 2 |
| Depot | 2 | DepotTier + 2 DepotTank | 20 | 4 |
| Depot | 3 | 2 DepotTier + 3 DepotTank | 40 | 6 |
| Depot | 4 | 2 DepotTier + 4 DepotTank | 40 | 8 |
| Depot | 5 | 3 DepotTier + 5 DepotTank | 60 | 10 |
| Depot | 6 | 3 DepotTier + 6 DepotTank | 60 | 12 |

The home station with Command 1 and three free sites is 130 m tall. With every module at its highest it is 626 m.

**Where each part of a module stands,** from the module's foot. Heights are in metres and turns in degrees; k counts from 0.

| Module | Placements |
|---|---|
| Array, level n | `ArrayMast` k at height 24k, turned 90k, for k under n; `ArrayTip` at 24n |
| Lab, level n | `LabCore` at 0; `LabBoom` k at heights 6.5, 12 and 17.5, turned 0, 180 and 0: all in one plane, the long end to one side and the other in turn |
| Command, level n | `CommandCore` at 0; `CommandDeck` k at 36 + 12k, for k under n - 1; `CommandCap` at 36 + 12(n - 1) |
| Dock, level n | `DockHub` and `DockArm` k both at 12(n - 1 - k), the arm turned 180k: the first arm is the topmost, and the arms stand to one side and the other in turn |
| Habitat, level n | `HabitatRing` k at 13k |
| Shipyard, level n | `ShipyardEnd` at 0; `ShipyardBay` k at 3 + 42k; `ShipyardEnd` at 3 + 42n |
| Depot, level n | `DepotTier` t at 20t, turned 60t, for t under (n + 1) / 2 rounded down; `DepotTank` k at tier k / 2 rounded down, turned 60 times the tier, and 180 more when k is odd |
| A free site | `Collar` at 0 |
| A module in build | `BuildFrame` at the module's foot, stretched by the module's height / 20 |
| Shield, level n | `ShieldField` at the keel's foot, stretched by the station's height / 600; `ShieldCoil` k for k under n, not stretched, at the middle of the k-th of n equal shares of the capsule's straight length (115 m to 485 m times that stretch), the shares stepping over the Dock's sections and 15 m either side of them, where its ships stand out past the coils (`Seed/Assembly.py`'s `CoilHeights`). The game also draws both narrower round a station shorter than 600 m, by its share of 600 m and never under a half (`ShieldAcrossShare`, `GameApp/ShieldGlow.h`); the pictures are of the full station, where the share is 1 |

**Where a ship stands.** These are for the game to use or to change; `Render.py` uses them for its pictures.

| Place | In whose space | Point | The ship |
|---|---|---|---|
| A Dock arm's berth | the `DockArm`'s | (55, 6, 0) | its tail at the point, its nose along +X, so its centre is half its length further out |
| Command's lock | the `CommandCore`'s | (0, 15, 36), on the face toward +Z | the seat's ship, nose up the spire and belly to the lock, in the pictures |
| The Shipyard's frame | the `ShipyardBay`'s | the axis | a hull up to 36 m across, its nose up or down the spire; a bay is 42 m long |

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

**Materials.** Hull is the pressure hull and the tanks. Panel is a radiator, a walkway or a dark container. Glass is a row of windows. Truss is a strut, a boom or an engine bell. Accent is a fitting in the seat's colour. Glow is light and never a solid: the faint emission of the plasma the Shield's field holds, which the game draws added over the station by a pass of its own (C-21, ADR-072). A part is all glow or has none, and the loader and `Check.py` refuse one that is half glow.

## 6. The pictures

`Render.py` imports each part's file with Blender's own OBJ importer and the settings of section 1, places the parts by `Seed/Assembly.py`'s tables, and writes eleven PNG files to `Design/Mockups/Station/`, each under 400 KB, and fails if one is over.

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

**The light** is one hard distant light under a dark sky, with no bounce. A face in shadow shows a hundredth of its own colour, so that its edge can be seen. A lit lamp glows for the camera and lights nothing, as in the game, where a lamp's light is a value on the drawn part. The pictures are review material, not the game: the game's renderer draws the same files its own way.

**Three things in the pictures are not in the files,** and are the leader's and the owner's to settle: which sites stand free at Command 1 (the pictures show three collars, which carry no module); which ship waits at which arm; and how the seat's ship sits at the lock.
