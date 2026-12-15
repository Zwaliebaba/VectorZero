# Station models (C-15, D296, D297)

The station and the ships are models, built by the Blender scripts in this folder and baked into the build (D297). Nobody models by hand: a part is a function in a script, so a change to a shape is a diff that can be reviewed. This folder holds:

- **a script for each family of part**, which builds its geometry in code on `Kit.py`;
- **`Bake.py`**, which writes the table the game reads, `NeuronClient/Model/StationParts.bin`, and the enum that names its parts, `NeuronClient/StationParts.h`, and checks the table by reading it back;
- **`Check.py`**, the same check alone, over the committed files, which needs no Blender;
- **`Render.py`**, which draws the pictures in `Design/Mockups/Station/` for the owner's approval;
- **`Assembly.py`**, which says which parts make which module at which level. The game assembles from the same table, in section 4 below.

It is a development tool under `Tools/`: it never ships and never links, so R14 does not bind it. The executable reads the baked table and no model format (R14, `Design/3DPlan.md` section 6). There is no `.blend` file, no downloaded asset and no image texture here: every vertex comes from these scripts.

## 1. Install, bake, render

It needs **Python 3.13** and Blender as a Python module, `bpy` 5.3.1, which `requirements.txt` pins. The wheel is 428 MB and is built for Python 3.13 alone, so another Python finds no `bpy` 5.3.1 to install.

```sh
python3.13 -m pip install -r Tools/StationModels/requirements.txt

python3 Tools/StationModels/Bake.py            # build every part, write the two files, read the table back and check it
python3 Tools/StationModels/Bake.py --check    # write nothing; fail unless the committed files are these bytes
python3 Tools/StationModels/Check.py           # no Blender: is the committed table sound, and does the header name its parts
python3 Tools/StationModels/TestCheck.py       # no Blender: does Check.py refuse a material past the last and a part half glow

python3 Tools/StationModels/Render.py          # every picture, to Design/Mockups/Station/
python3 Tools/StationModels/Render.py Hulls StationPhone      # some of them
python3 Tools/StationModels/Render.py --backfaces --out /tmp/x  # faces seen from behind in magenta
python3 Tools/StationModels/Assembly.py        # print section 4's table of modules
```

Measured on a four-core Linux container, 15 December 2026: a bake takes 0.85 s, of which building the 26 parts is 0.3 s and the rest is loading Blender; `Check.py` takes 0.1 s; all eleven pictures take 14 s.

**After changing a part:** bake, render, run `Render.py --backfaces` and look for magenta, and commit the scripts, the two generated files and the pictures together.

## 2. The baked table

The layout is the leader's and is fixed. One file, little-endian:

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

**Conventions** are glTF's: right-handed, +Y along the spire toward the mast, a front face counter-clockwise. A part that stacks has its origin on the axis at its lower face. A ship's origin is its centre, its nose toward -Z and its roof toward +Y.

**How the baker fills it.** The parts are in the order of their numbers, so record k is part k. Each part's indices and vertices follow the part before it, and its indices count from 0 within the part, so `baseVertex` is where its vertices begin. Corners that share a position, a normal and a material are one vertex. A round surface has smooth normals across its faces and a hard edge has two vertices; a solid of fewer than eight sides is faceted, as Command's hexagon is.

**The budget** is 100,000 vertices and 3 MB for everything. The table holds 23,089 vertices and 22,340 triangles in 915,836 bytes: a quarter of the vertices and a third of the bytes.

**The check.** `Bake.py` reads the written file back, and `Check.py` reads the committed one, and each fails on: a wrong magic or a size the counts do not explain; a count over the budget; a part number that is unknown or used twice; reserved words that are not zero; an index count that is not a multiple of 3; parts that do not follow one another or do not use every index and vertex; an index out of range; a vertex no triangle uses; bounds that are not its vertices'; a normal that is not finite or not unit length within 0.00001; a material above 6; a triangle with no area; a triangle wound against its normals; a part with some faces of glow and some not; and a header whose enum is not `PartNames.py`'s, name for name and number for number.

**`Check.py` needs no Blender.** It imports only the standard library and `PartNames.py`, and runs on Python 3.11 and 3.12 as well as 3.13, so a build can run it where `bpy` cannot be installed. It says whether the committed table is sound. Whether the table is what the scripts bake is `Bake.py --check`'s question, and that one needs Blender.

**What the check cannot see** is a whole face wound inside out, since its normal turns with it. `Render.py --backfaces` shows that: it paints every face seen from behind in magenta, and a sound set of parts shows none.

## 3. The same bytes on every run

The same scripts and the same Blender give the same table, byte for byte. Three bakes in a row gave one SHA-256, and so did bakes under two other values of `PYTHONHASHSEED`. Three things make it so:

- every position is rounded to a millimetre as it is made, so a last bit of a sine cannot reach the file;
- every normal is rounded to 0.0001 and made unit again, so a last bit of Blender's normal cannot either;
- nothing is iterated in an order that a hash or a clock decides, and faces are split into triangles by a fixed rule.

The promise is for one version of Blender, the one pinned. `Bake.py` prints the version it ran on. Another version may give other bytes, and then the new table is committed with the new pin.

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
| Shield, level n | `ShieldField` at the keel's foot, stretched by the station's height / 600; `ShieldCoil` k for k under n, not stretched, at the middle of the k-th of n equal shares of the capsule's straight length (115 m to 485 m times that stretch), the shares stepping over the Dock's sections and 15 m either side of them, where its ships stand out past the coils (`Assembly.CoilHeights`). The game also draws both narrower round a station shorter than 600 m, by its share of 600 m and never under a half (`ShieldAcrossShare`, `GameApp/ShieldGlow.h`); the pictures are of the full station, where the share is 1 |

**Where a ship stands.** These are for the game to use or to change; `Render.py` uses them for its pictures.

| Place | In whose space | Point | The ship |
|---|---|---|---|
| A Dock arm's berth | the `DockArm`'s | (55, 6, 0) | its tail at the point, its nose along +X, so its centre is half its length further out |
| Command's lock | the `CommandCore`'s | (0, 15, 36), on the face toward +Z | the seat's ship, nose up the spire and belly to the lock, in the pictures |
| The Shipyard's frame | the `ShipyardBay`'s | the axis | a hull up to 36 m across, its nose up or down the spire; a bay is 42 m long |

A stretched part needs its normals carried by the inverse transpose and made unit again, as any non-uniform scale does.

## 5. The parts

| Number | Part | Script | What it is |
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

**Materials.** Hull is the pressure hull and the tanks. Panel is a radiator, a walkway or a dark container. Glass is a row of windows. Truss is a strut, a boom or an engine bell. Accent is a fitting in the seat's colour. Glow is light and never a solid: the faint emission of the plasma the Shield's field holds, which the game draws added over the station by a pass of its own (C-21, ADR-072). A part is all glow or has none, and `Check.py` refuses one that is half glow.

## 6. The pictures

`Render.py` writes eleven PNG files to `Design/Mockups/Station/`, each under 400 KB, and fails if one is over.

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

**The light** is one hard distant light under a dark sky, with no bounce. A face in shadow shows a hundredth of its own colour, so that its edge can be seen. A lit lamp glows for the camera and lights nothing, as in the game, where a lamp's light is a value on the drawn part. The pictures are review material, not the game: the game's renderer draws the baked table its own way.

**Three things in the pictures are not in the table,** and are the leader's and the owner's to settle: which sites stand free at Command 1 (the pictures show three collars, which carry no module); which ship waits at which arm; and how the seat's ship sits at the lock.
