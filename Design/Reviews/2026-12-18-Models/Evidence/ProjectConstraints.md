# Digest of project constraints bearing on the station and ship models (VectorZero, read 18 Dec 2026)

Scope and method. I read all the listed documents and the glTF tooling README (`Tools/StationModels/README.md`). Statements are "documented" unless marked **(checked)** or **(inferred)**. I changed nothing. I ran `python3 -B Tools/StationModels/Check.py` and a read-only Python script that parsed the `.glb` headers. Paths are relative to `/home/user/VectorZero`. D-numbers are cited with their log file and line, and ADRs as `Design/ADR/ADR-nnn-*.md:line`, shortened to `ADR-nnn:line`.

---

## 1. Authority and status

**Order of authority**
- For code: `AGENTS.md` first, then ADRs, then the surrounding code (`AGENTS.md:13-17`).
- Design is not above or below these. The design docs say what is built, and AGENTS.md says how (`AGENTS.md:19`).
- A design question the docs leave open goes to the owner, and the answer is written into the docs before any code (`AGENTS.md:19`).
- A topic page says what the rule is. The log says it was decided and when. An ADR says how the build does it. A mismatch is a defect (`Design/README.md:56-63`).
- Every statement is in one of four states: decided, a reading, open (marked **Proposed**), or set aside (`Design/README.md:65-74`).
- A leader's reading stays a reading until the owner confirms it (`Design/README.md:86`).

**The authoritative documents for models**
- `Design/Game/Station.md` is the topic page. It holds the sections of the old 3D plan under their old numbers (`Station.md:3`; D335, `Design/Log/D301-D400.md:41`).
- ADR-072 (pipeline, light, Shield glow, cost of a frame), ADR-073 (arrival), ADR-076/077 (files and glTF), ADR-078 (lamp lights), ADR-079 (textures), ADR-080 (star shadows).
- `Tools/StationModels/README.md` is the working spec for the files. It is not in the brief's list, but it carries the conventions, the part table and the lamp tables.
- `Tools/StationModels/PartNames.py:12-90` and `NeuronClient/StationParts.h` are the part numbers and required nodes. `Check.py` holds them equal (`README.md:64`).
- `Design/Mockups/README.md:3` says the design documents are authoritative over the preview images, which are illustrative.
- Statuses of the ADRs:
  - ADR-072 and ADR-073 are "draft ... for the leader's review" (`ADR-072:3`, `ADR-073:3`). `Design/README.md:35` counts these two as draft until the owner's device measures.
  - ADR-076 and ADR-077 are accepted, 16 Dec (`ADR-076:3`, `ADR-077:3`).
  - ADR-078, ADR-079 and ADR-080 are "accepted for its design ... cost figures open until the owner's measure" (`ADR-078:3`, `ADR-079:3`, `ADR-080:3`).

**Superseded, amended or retired**
- ADR-072's baked `VZM1` table, its reader (`ReadModelTable`, `ModelFault`), and the `STATIONPARTS RCDATA` resource are history. ADR-076 replaced them, then ADR-077 replaced ADR-076's OBJ format and loader (`ADR-072:3`, `:338-340`; `ADR-076:3`, `:68-69`; `ADR-077:3`).
- The six material colours are now the files', not the theme's. `StationMaterials` is gone, and the seed palette equalled the old theme bit for bit (`ADR-072:344`; `ADR-077:35`, `:51`; D317, `D301-D400.md:23`).
- ADR-072's "There are no shadows and no textures" (`ADR-072:135`) is superseded by:
  - ADR-078 / D319: lamp lights and their shadows (`ADR-072:348`);
  - ADR-079 / D320: textures (`ADR-072:352`);
  - ADR-080 / D321: star shadows (`ADR-078:69-75`).
- ADR-072's lamp spill is gone: every face's tenth of the lamp colour (`ADR-072:131`, `:348`; `ADR-078:25`).
- ADR-072's fill was a blue-sky directional light from below. It is replaced by the ice fill, "the star's light off the ice", amended 15 Dec (`ADR-072:312-320`).
- ADR-072's materials were "decoded from the theme". The "light in light" amendment (D312) moved the 3D passes to linear light with sRGB output (`ADR-072:322-336`).
- D308 removed the developer bench (`StationSpike`, `--station`, `--station-msaa`). The base screen is the station at every launch, and a table or pipeline that cannot be made stops the launch (`ADR-072:3`, `:152`, `:261`; D308, `D301-D400.md:14`; `Station.md:162`).
- ADR-073's original "The course", "The ship and the camera" and "The premise" are superseded by C-39's amendment, which also supersedes C-36's "The camera" and "The premise" (`ADR-073:96`).
- D327 amended the original 2 km start and 10 m/s² course (`ADR-073:30`, `:66-72`; `D301-D400.md:33`).
- D330 amended D275, D327 and D328. D333 amended D330. D334 amended D333. D338 amended D330 (`D301-D400.md:36`, `:39`, `:40`, `:44`).
- D336 amended D302 (`D301-D400.md:42`; `Station.md:179`).
- D316 (OBJ) is amended by D317 (glTF) (`D301-D400.md:22-23`; `Station.md:17`).
- D297's "Blender scripts bake it into the build" is amended by D316 (`D001-D100`: D297 at `Design/Log/D201-D300.md:92`).
- `Station.md:132` and `:134` carry inline "Amended by D316 / D317, D319 and D320" notes. `Station.md:132` ("Blender scripts build each part, a baker bakes ... R14") describes how the parts were first made. It is history.
- D181's "no image assets" is amended by D297. D194's "colony under domes" is amended by D296 (`Design/Log/D101-D200.md:67`, `:76`).
- D193 is amended by D328: sound is the one exception (`D101-D200.md:75`).
- ADR-078's first foreclosure ("the star casts no shadow yet") is lifted by ADR-080 (`ADR-078:69-75`).
- ADR-079's amendment "a texture set per material" replaced "one image a slot a part". The byte budget went from 3,000,000 to 6,500,000 (`ADR-079:61-75`; D322, `D301-D400.md:28`).
- ADR-072's 28-byte vertex is now 52 bytes (`ADR-072:352`; `ADR-079:17`).
- ADR-072's budget counted 28-byte vertices (100,000 vertices, 3 MB). It is now 100,000 vertices and 6,500,000 bytes (`ADR-072:51`; `ADR-079:75`).

**Retired log rows.** `Design/Log/Retired.md` has no row that concerns the station or ship models. The nearest are D185, overruled by D193 (Marrow and the raiders' base, `Retired.md:50`), and D173, overruled by D206 (`Retired.md:48`).

**Files the ADRs name that moved or no longer exist (checked)**

Gone:
- `NeuronClient/Model/StationParts.bin`, `VectorZero/VectorZero.rc` and the resource: gone (`ls`: no `NeuronClient/Model/`, no `.rc` in `VectorZero/`).
- `ObjModel.h` / `.cpp`, `Materials.mtl`, and `Seed/WriteObj.py`: gone. The `Seed/` folder does not list `WriteObj.py` but does list `ObjModel.py` (kept as record, `ADR-077:105`).
- `GameApp/StationSpike.*`: gone. It is in git at `64cae99` (`ADR-072:152`).
- The `StationMaterials` function is gone (`ADR-077:89`).

Still present:
- `NeuronClient/GltfModel.{h,cpp}`, `ModelTable.{h,cpp}` and `StationParts.h` exist.
- `Tools/StationModels/Seed/` (Array, Assembly, Bake, Command, Depot, Dock, Frames, Habitat, Hulls, Keel, Kit, Lab, ObjModel, Parts, Shield, Shipyard, WriteGlb, README) exists.
- `Design/Archive/3DPlan.md` exists. The plan moved there and its sections 2-7 and 9 moved to `Station.md` (D335).
- `GameApp/{Arrival,ArrivalScreen,ShieldGlow,LightBench}.*` exist.

Mockup images the ADRs link are no longer in the worktree:
- ADR-072, ADR-079, ADR-041 and ADR-047 link `Design/Mockups/{Station,StationScreen,ShieldGlow,LinearLight,OtherBases}/` by GitHub blob URL at `c7a5750be499171e754f780fe4317bb2b46d8039`.
- Current `Design/Mockups/` holds only `Arrival/`, `Outpost/`, `SystemMap/` and `README.md`. `Mockups/README.md:37-39` says older model renders are in git history.
- **(checked)** The commit `c7a5750…` is an ancestor of HEAD, and `git ls-tree` shows those folders and their PNGs exist there.
- `Design/Reviews/2026-12-18-Models/` is untracked in the worktree (`git status`). I did not read it.

---

## 2. Art-direction constraints

**Physics governs everything drawn**
- D193: "Everything the game shows follows the right physics: the owner's principle" (`Design/Log/D101-D200.md:75`). Sound is the one exception (D328, `D301-D400.md:34`).
- Star light at the station is about 18 W/m², 1/74 of Earth's. An unlit hull is a silhouette against the limb (`Station.md:31-33`).
- The star gives 1,730.67 lux = 128,000 lux / 8.6² (`ADR-078:13`).
- Valen is the Sun's twin, a disc of 0.062° from 8.6 AU. Shadows are near hard: an edge about 11 cm wide from a caster 100 m away (`Station.md:140`; `ADR-080:7`, `:38-40`).

**Nothing is a wing (the radiator rule)**
- D302's corrections under D193: "no wings or fins on a hull, a fission reactor at the keel in place of solar arrays, which would gather 18 W/m² out here, and radiators where heat is made" (`Station.md:177`; `D301-D400.md:8`). D336 confirms the revised renders under these corrections (`Station.md:179`; `D301-D400.md:42`).
- `Tools/StationModels/README.md:179`: "There is no air, so no hull has a wing, a fin or a swept surface. Every flat panel is a radiator: a rectangle on a short boom, edge on to the axis of the ship or of the spire. Heat is shed where it is made: the keel's reactor, Command's core and each of its decks, and each ring of the Habitat carry their own pair, so the area grows with the level. At 18 W/m² nothing here is a solar array."
- **(checked)** `Check.py` cannot see wings. `README.md:66` says the only blind spot it names is inside-out faces, found by `Render.py --backfaces`.

**The Shield**
- D305: a magnetic field seen by the plasma it holds. The field cannot be seen; what shows is "the faint glow of the thin plasma it holds, an aurora in small: almost invisible at rest, a pale glow that drifts slowly along the field's lines, and brighter where fire or debris strikes it" (`Station.md:75`).
- It is a rounded capsule that hugs the spire, some 280 m across on a full station and narrower on a short one.
- It replaced the lattice. Coils stand inside it, one a level.
- It is drawn as light added, never as a solid surface.
- Set aside: an energy bubble (no physics), and a sphere about 680 m across (`Station.md:75`).
- D310: the glow stays as faint as built. Filaments stand out slightly more against the haze. Coils are thinner and in the hull's dark metal (the `panel` material, per `ADR-072:160`), so they read as structure behind the glow. Set aside: a brighter glow overall, and one coil whatever the level (`Station.md:77`; `D301-D400.md:16`).
- Colour is [O III] at 500.7 nm: linear (0, 1, 0.665), (0, 1, 0.835) on the display (`SHIELD_GLOW_COLOR`, `GameApp/ShieldGlow.h`). The hue is 170°, 11° from the theme's positive green #79B5A0 (D207). It is never the only sign of a state (`ADR-072:182`).
- Brightness at rest is 0.003 at Shield 1 to 0.005 at Shield 5. At level 5 the shell is "about 2.5 of the frame's 255 steps face on" and about five times that at the rim (`ADR-072:184`).
- The files never give the glow colour. The `glow` material name only marks a part as glow (`ADR-077:35`; D317, `D301-D400.md:23`).
- Capsule: 280 m across, 650 m long, from 25 m below the keel's foot to 25 m above the mast's head on a 600 m station (`ADR-072:158`). `ShieldField`: 1,538 vertices, 3,072 triangles, 64 faces round, 12 rings per cap.
- Coil (`ShieldCoil`): one loop 250 m across, a tube 1 m thick, of the dark panel metal, no lamp. 768 vertices, 1,536 triangles (`ADR-072:160`).
- On the full station of 626 m, Shield 5's coils stand at 150, 209, 268, 417 and 476 m (`ADR-072:160`). The coil heights step over the Dock's sections and 15 m either side, because docked ships reach out past 125 m.
- A short station's Shield is narrower, by the share of 600 m and never under a half. A first-week base under 300 m tall has a Shield 140 m across and coils 125 m across (`ADR-072:162`).
- The Dock's longest ships reach past the capsule. The settler's nose is about 175 m from the axis (`ADR-072:158`).

**What each module is.** Spire order, mast to keel: Array, Lab, Command, Dock, Habitat, Shipyard, Depot, keel (`Station.md:37-49`, `:177`). The Shield is a field round the whole once built.
- Every level is "a count of something" (`README.md:175`; D302 "levels shown as a count", `Station.md:177`; `Station.md:53`). Counts: dishes (Array), booms (Lab), decks (Command), arms (Dock), rings (Habitat), bays (Shipyard), tanks (Depot), coils (Shield).
- Two lights a level (ADR-047; `Station.md:53`, `:70`; `README.md:177`).
- Part descriptions (`Tools/StationModels/README.md:143-171`):
  - `Keel`: lifter's berth, reactor and two radiators, 94 m across, 44 m tall.
  - `DepotTier`: spine with two cradles and two holds.
  - `DepotTank`: 15 m across.
  - `ShipyardBay`: one bay of an open frame, 40 m square and 42 m long.
  - `HabitatRing`: 52 m across, a radiator to either side along Z.
  - `DockHub`: 12 m.
  - `DockArm`: along +X, berth 55 m out.
  - `CommandCore`: hexagon 60 m across, lock toward +Z, a radiator to either side along X.
  - `CommandDeck`: 44 m across, with its own radiators.
  - `CommandCap`: roof with three whips.
  - `LabCore`: drum 26 m across.
  - `LabBoom`: sensor head at +X, dish at -X.
  - `ArrayMast`: 24 m lattice mast with a 16 m dish toward +X.
  - `ArrayTip`: pole, yard and whips.
  - `Collar`: a free site, a thin spine in an open ring of struts.
  - `BuildFrame`: scaffold 64 m across, 20 m tall, stretched to its section.
- The Mine and the Ice works are not parts. They stand on the moon (D296; `README.md:78`).
- A free site is an empty collar with a dashed outline, and the free collars stand together above the keel (`Station.md:51`, D303).
- State is seen through light, never colour alone (D207; `Station.md:63-73`):
  - Building: a frame of struts round the deck.
  - Operational: the deck lit, two lights a level.
  - Output lost: the deck's lights out.
  - Recovering: lights at a quarter (D284).

**Ships and sizes** (`README.md:164-170`; `PartNames.py:41-48`)

| Hull | Length | Description |
|---|---|---|
| `SeatShip` | 30 m | Slim hull with a canopy, a tank each side, two radiators aft. |
| `SurveyShip` | 45 m | Great dish forward, a probe, a boom each side, two radiators. |
| `GuardShip` | 60 m | Broad armoured wedge, three gun mounts, four radiators. |
| `Freighter` | 110 m | Spine with ten containers in twelve slots. |
| `Settler` | 120 m | Shield plate, four landers, habitat drum, four tanks, four radiators. |
| `Trader` | 80 m | Three cargo spheres on a keel beam, two radiators aft. |
| `Raider` | 50 m | Two long prongs ahead of a pod, an engine out on a boom each side. |

- D302 scale: station about 600 m tall, ships 30 to 120 m, true proportion. "No hull is enlarged." Set aside: ships drawn 2-3 times larger (`Station.md:83-85`).
- Each hull "can be told apart in silhouette" (`Station.md:81`).
- The trader's ship is seen when it calls (`Station.md:81`). It is drawn at the first free slot for one game hour after it docks (`ADR-047:249`).
- The seat's ship is the small ship of the arrival. At home it is the one at Command's lock (`Station.md:87`).
- Station heights: home at Command 1 with three free sites is 130 m; every module at its highest is 626 m (`README.md:129`).
- Keel 94 m across (`README.md:145`).

**Materials (meaning)** (`README.md:181`)
- hull: pressure hull and tanks.
- panel: radiator, walkway or dark container.
- glass: row of windows.
- truss: strut, boom or engine bell.
- accent: fitting in the seat's colour.
- glow: light, never a solid.
- lamp: the lit faces.

**Raiders at siege** (`ADR-047:229-230`)
- Three raiders stand 3 km beyond the station (`RAIDER_STANDOFF_METERS`, `GameApp/BaseStation.h:295`), nose toward the axis, at true scale.
- Their fire is not drawn: "A slug or a beam in vacuum is not seen on its way (D193)".
- Where it lands on a built Shield, the glow brightens (once every six seconds at most).

**The engine and drives**
- Nuclear thermal, hydrogen (D327, `D301-D400.md:33`; `ADR-073:74-80`).
- The plume is dark and the bell is dark. The core's exit face, seen through the throat, is white-hot while it burns. Nothing else is drawn.
- Leaving and arriving ships have no plume or beam and no glow: "nothing in the design says what these drives burn" (`ADR-047:269`).

**Concealment rules** (story)
- The wreck "shows no light of its own and stands too far off for its state to be read, since showing it opened and stripped would give away the story's first answer" (`Station.md:116`; D330).
- Ring 1 answer is "Its ships did not fail: they were opened and stripped" (`Story.md:95`).
- The premise is deliberately partial. It "still leaves unsaid why the ruler is at Valen, who the raiders are and why they stay, and who the trader is" (`Story.md:38`).
- No discovery card names the derelict as expedition ship, so the story is not tied to a card that pays (`Story.md:107`).

**Palette**
- The six surface colours come from the files. The seed values equal the old theme's default colours.
- **(checked)** Files give: hull (0.69, 0.671, 0.623), panel (0.077, 0.086, 0.099), glass (0.028, 0.057, 0.091), truss (0.352, 0.353, 0.35), accent (0.25, 0.39, 0.51), lamp emissive (0.88, 0.652, 0.363). These are the factors in the `.glb` JSON as I read them. Alpha is omitted, and the lamp's base equals its emission.
- Some parts also give emissive (0.97, 0.65, 0.36) to the panel and glass materials with an emission texture.

---

## 3. Pipeline constraints

**Files**
- One glTF 2.0 binary a part: `GameData/Models/<Part>.glb`, named as in `PartNames.py` (`ADR-077:21`; `Station.md:17`, `:19`).
- **(checked)** 27 files exist, so 27 parts numbered 0-26. `Exhaust` is part 26 (`PartNames.py:36-37`; `README.md:171`; `ADR-073:82`). `Check.py` output: "27 parts, 94972 of 100000 vertices, 120568 triangles, 6386672 of 6500000 bytes as a table, 0 triangles dropped, 85 lights, 63 images (3 distinct, held once)".
- The exact text "26 parts" survives in `Station.md:17`, `ADR-076`, `ADR-077`, `ADR-081:7` and `README.md:62` (partly). See section 8.
- Edits are by hand in Blender; the scripts in `Seed/` are a retired record. Running them again would overwrite hand edits (`Station.md:17`; `ADR-076:42`).
- Export settings (`README.md:22`):
  - Format glTF Binary, Limit to Selected Objects (or nothing else in the scene).
  - +Y Up on.
  - Mesh: Apply Modifiers on, Normals on, UVs on, Tangents on.
  - Material: Export, Images: PNG.
  - Lighting: Punctual Lights on, Lighting Mode Standard.
  - Compression off (Draco is refused).
- The build copies each `.glb` beside the executable by `CopyFileToFolders`, one item per file in both `VectorZero.vcxproj` and `NeuronClientTests.vcxproj`, never by wildcard. A new part's file goes into both by hand (`ADR-077:106`). CI's step that proves an edited model is copied reads `Keel.glb`.
- A new part takes the next free number in `PartNames.py` and `StationParts.h`, and its number is never reused (`README.md:68`, `:173`).

**Axes, scale, origin** (`README.md:47`; `ADR-072:47`)
- glTF conventions: right-handed, metres, +Y along the spire toward the mast, front face counter-clockwise.
- A part that stacks has its origin on the axis at its lower face.
- A ship's origin is its centre, nose toward -Z, roof toward +Y.
- Blender shows parts +Z up; the export turns them back (`README.md:18`).
- Nothing may be mirrored. A negative-determinant placement would be lit inside out (`ADR-072:121`, `:256`). A mirrored node reverses winding in the loader (`ADR-077:27`).
- Non-uniform scale is carried by the inverse transpose (`ADR-072:121`).

**Materials the loader accepts** (`README.md:49`; `ADR-077:35`)
- Seven names, in number order: 0 `hull`, 1 `panel`, 2 `glass`, 3 `lamp`, 4 `truss`, 5 `accent`, 6 `glow`.
- `hull.001` is refused.
- A surface's colour is `baseColorFactor` (Blender writes it linear).
- The lamp's colour is `emissiveFactor` times `KHR_materials_emissive_strength`, otherwise its base colour, each channel clamped to 1. The lamp colour is "the light a lit lamp shows".
- **One palette:** every part using a material must give it the same colour within 1/1000 a channel, or the load fails naming both files. A material no part uses is black.
- A colour only a texture gives is refused. The fault names the Mix node (`ADR-077:31`; `ADR-079:15`).
- A part is all glow or has none. A part with some faces glow and some not is refused (`ADR-072:75`; `ADR-077:29`). A glow part takes no image (`ADR-079:11`).
- How a lit window and lamp read: a lit lamp is its own colour whatever falls on it; a lit window shows 55% of the lamps' colour (`ADR-072:131`, kept by `ADR-078:25`).

**Textures** (`ADR-079:11-23`, `:61-75`; `README.md:252-298`)
- Three optional images per material per part: base colour (multiplies the material colour so the palette holds), emission (adds light to its own face by the part's lamp share, and lights nothing else), normal map (glTF tangent space, +Y green up).
- PNG inside the `.glb` only. Refused: JPEG, WebP, KTX2, an image with a `uri`, interlaced, over 2,048 px a side (`MODEL_IMAGE_MOST_PIXELS`), another `texCoord`, `KHR_texture_transform`, a textured material on a mesh with no TEXCOORD_0, two images in one slot of one material, an image on a glow part.
- 8-bit and 16-bit grey, grey+alpha, RGB, RGBA, palettes 1-8 bits. Alpha is read and not used; nothing is transparent.
- Each material gives the same images, factor and scale wherever the part uses it, or the file is refused (e.g. "hull takes two base colour images in this part", `ADR-079:65`).
- Base colour and emission are `R8G8B8A8_UNORM_SRGB`. The normal map is `R8G8B8A8_UNORM`. Filtering is trilinear with 8x anisotropy, from mipmaps made at load (`ADR-079:17`). The file's sampler filters are not read.
- Blender: base colour needs an Image Texture into a **Mix (Multiply)** node, with the material colour in B. A texture straight into Base Color writes no factor and is refused (`README.md:266`).
- Emission uses the same Mix node pattern. Normal map: Image Texture set to Non-Color, into a Normal Map node.
- Tangents: Blender's travel if Tangents is on. Otherwise `MakeTangents` at load; it matched MikkTSpace within 0.02° on a smooth sphere.
- An image the parts share, pixel for pixel, is held once (`ADR-079:73`).
- The images' budget "is set from" the owner's measure and is not set yet (`README.md:62`; `ADR-079:39`).

**Lights** (`ADR-078:11-19`; `README.md:206-216`)
- `KHR_lights_punctual` point and spot only. Refused: directional, another type, negative intensity, range of 0 or less, colour outside 0 to 1, cone out of order (needs 0 <= inner < outer <= pi/2), a node naming an undefined light.
- Intensity in candela. Blender needs Lighting Mode: Standard (683 / 4π cd per watt).
- A scale on a light's node moves it, never stretches it. A spot's direction is the node's -Z.
- One scale with the star: lux is 5.3233e-4 of the scene's units (`StationLightScale().scenePerLux`). A lamp of I cd adds c·I·5.3233e-4 / d² (`ADR-078:13`).
- Reach: the glTF range, or the distance at which it gives 1/1000 of the star's illuminance (1.7307 lux), d = sqrt(I / 1.7307). A 1,000 cd lamp reaches 24 m (`README.md:212`).
- At most 8 lights light a part (`MESH_LIGHTS_PER_PART`, `MeshLights.h` and `MeshPS.hlsl`), chosen as the strongest at the part's nearest box point. Fade (1 - (d/r)^4)². A light closer than 0.25 m gives what it gives there.
- A light must stand at least 0.25 m clear of any surface it lights past, or its shadow map does not see the surface (`README.md:214`; `ADR-078:19`).
- A light exists only while its part's lamp share is above 0, and its intensity is multiplied by that share (`ADR-078:17`).
- Every light has a shadow map: six faces for a point, one view for a spot. 256 × 256 texels of 16-bit depth in one `Texture2DArray`, growing 96 slices at a time up to 2,048. A lamp's own faces cast no shadow, and the Shield's glow casts none.
- A light with no map is not drawn (`ADR-078:23`).
- Moving parts (seat's ship, ships coming and going, raiders) are flagged `MESH_INSTANCE_MOVES` and cast no shadow from still lamp lights. They do cast the star's shadow (`ADR-078:52`, `:69-75`).
- Seed lights: 85 in the files, made by a rule from lamp faces (a fifth of the cluster's area per side, 0.5 m out). They are "a starting point for the owner to tune" (`ADR-078:27`; `README.md:216`).
- **(checked)** Per-part light counts in the files match `README.md:218-235`: Keel 6, DepotTank 8, ShipyardBay 8, HabitatRing 8, DockArm 2, CommandCore 4, CommandDeck 4, LabBoom 3, ArrayMast 4, SeatShip 4, SurveyShip 4, GuardShip 4, Freighter 4, Settler 8, Trader 6, Raider 8. Parts without lights: ArrayTip, BuildFrame, Collar, CommandCap, DepotTier, DockHub, LabCore, ShieldCoil, ShieldField, ShipyardEnd, Exhaust.

**Named empties** (`ADR-077:37-47`; `PartNames.py:67-94`; `README.md:78-80`)
- A named node with no mesh, camera or light is a point: its position and its -Z.
- Required, 22 entries:
  - `Keel`: Top.
  - `DepotTier`: Top, Tank1, Tank2.
  - `ShipyardEnd`: Top. `ShipyardBay`: Top. `HabitatRing`: Top.
  - `DockHub`: Top, Arm. `DockArm`: Berth.
  - `CommandCore`: Top, Lock. `CommandDeck`: Top. `CommandCap`: Top.
  - `LabCore`: Top, Boom1, Boom2, Boom3.
  - `ArrayMast`: Top. `ArrayTip`: Top. `Collar`: Top. `BuildFrame`: Top.
- `Check.py` refuses a Top or socket off the axis.
- Seed values, all in `README.md:97-115`:
  - Tops (m): Keel 44, Collar 14, BuildFrame 20, DepotTier 20 (turn 60°), ShipyardEnd 3, ShipyardBay 42, HabitatRing 13, DockHub 12, CommandCore 36, CommandDeck 12, CommandCap 8, LabCore 24, ArrayMast 24 (turn 90°), ArrayTip 40.
  - Sockets: Tank1 at 0; Tank2 at 0 turned 180°; Boom1 6.5; Boom2 12 turned 180°; Boom3 17.5.
  - Shield capsule bounds: -25 to 625 m, 140 m from the axis.
- Points the game places ships by (`README.md:131-137`):
  - `Berth` on `DockArm`: seed (55, 6, 0), -Z = +X. The ship's tail is at the point and its nose along -Z.
  - `Lock` on `CommandCore`: seed (0, 15, 36), -Z = +Z (out of the face).
  - `Frame` on `ShipyardBay`: seed (0, 21, 0), -Z = +Y. Not read by the game yet. Not a required node (`README.md:137`).
- The game takes Command's face as toward +Z whatever the Lock's turn (`ADR-077:45`, `:78`).
- A turn on a Top or socket is read to the whole degree where it is within a ten-thousandth (`README.md:20`).
- Blender writes an empty's rotation to a single's precision, so `Berth` and `Frame` face their axis within 1.4e-7 and 3e-7 (`ADR-077:58`).
- The rules (counts, which parts make a module, stretch rules, 600 m, Dock's 15 m clearance, hulls' sizes) stay in code (`ADR-077:47`; `README.md:80`).
- Which parts make which module is `README.md:84-95`.
- Stretch: `BuildFrame` is stretched along the spire to the module's height over the frame's own Top. `ShieldField` is stretched by the station's height / 600. Everything else has stretch 1 (`README.md:76`).

**Budgets and how they are counted**
- 100,000 vertices and 6,500,000 bytes over every part, counted "as the table holds them" (a 52-byte vertex: position 12, normal 12, material 4, UV 8, tangent 16; 4-byte indices) (`README.md:62`; `ADR-079:17`, `:75`).
- 6,500,000 = 16-byte header + 27 records × 48 B + 100,000 × 52 + 3 × 100,000 × 4, rounded up (`ADR-079:75` states 26 records; with 27 it is 6,401,312, still under).
- **(checked)** Current: 94,972 of 100,000 vertices and 6,386,672 of 6,500,000 bytes (`Check.py`). The headroom is small, about 5,000 vertices. The text figures 72,868 vertices and 4,436,480 bytes (`ADR-079:77`; `README.md:62`) are the earlier set.
- Corners that share a position, normal, material, UV and tangent are one vertex. A triangle whose cross product is no longer than 1e-9 m² is dropped and counted, not refused (`ADR-077:29`; `README.md:58`). A normal off unit length by more than 1e-5 is made unit.
- Blender stores normals to about 1e-4, so vertices grow 5 to 40 per cent on a round trip (`ADR-077:59`).

**What the loader refuses** (`README.md:60`; `ADR-077:31`)
- A container that is not GLB 2, bad JSON, any `extensionsRequired`, a buffer with a `uri`, sparse accessors, Draco, mode not 4, wrong accessor type or past view, index out of range, a primitive with no material, a material named outside the seven, a colour only a texture gives, a normal of zero length, a part with no faces, a part half glow, a part without a required point, two parts giving a material two colours, the light and image faults above, and the budget.
- A fault names the file and a JSON path, such as `meshes[0].primitives[1].mode`. A model that cannot be read stops the launch (D308, D316).
- It passes over skins, animations, cameras, and a node's light that has no definition (`ADR-077:33`; `README.md:43`).

**Draw and sampling facts a modeller must know**
- One draw per instance. The full station with the Dock full is 60 draws (`ADR-079:67`).
- Front faces counter-clockwise; the back is not drawn (`ADR-072:116`). `doubleSided: true` from Blender is passed over; a closed part's back faces are culled (`README.md:274`).
- Ships' points ordering and slots: first slots one at each arm (topmost first), then Command's two berths along the lock's face, then a line beyond the arms `SHIP_LINE_PITCH_METERS` = 130 m apart (`ADR-047:240-243`).
- Depth buffer: `D32_FLOAT` cleared to 1. The pass owns its depth (`ADR-072:116`).
- MSAA: four samples are built in. The base screen draws at one sample for now (`STATION_MULTISAMPLE` in `GameApp/Client.cpp`). "Whether four samples ship is open until the tablet's figures are measured, and the owner decides it then" (`ADR-072:148`). Fine parts, "the truss most of all", may alias without four samples. That is "the owner's to judge on the device" (`ADR-072:250`).
- Anisotropic filtering: 8x, trilinear. Nine static samplers (`ADR-079:69`). The pixel stage has 10 samplers of resource-binding tier 1's 16 (`ADR-080:31`).
- Shadow rules:
  - The star casts shadows through a 2,048 × 2,048 `D16_UNORM` orthographic map in the station's space (8,388,608 bytes). It is made again on every frame of a drag and on every frame a ship moves, and not on a camera glide (`ADR-080:11`, `:23-29`).
  - Everything casts except glow. A lamp's face is solid for the star's map (`ADR-080:13`).
  - Normal maps cast no shadow, change no silhouette, and a light behind a face gives nothing whatever the map says (`ADR-079:15`, `:49`).
- Load: the station is read on its own thread, side by side. The loader refuses what the serial reader would refuse by falling back to serial order (`ADR-081`, "The read, side by side").

---

## 4. Rendering facts stated in ADRs

**Lighting model** (`ADR-072:127-135`, as amended)
- One directional light, the star, with a shadow map from the star (ADR-080).
- A fill from the ice below. It is a Lambertian ground at A = (0.835, 0.818, 0.791) over the cone out to the horizon, α = 63.5°, with a share fitted by 1 − b − k + b·c + k·c², b = 0.507, k = 0.219, never below 0 (`ADR-072:312-320`).
- Ambient is 3.5% (the planets' night side keeps it, ADR-041), decoded to linear.
- Lamps: point and spot lights, up to 8 per part, with shadow maps (ADR-078).
- Emissive: a lit lamp face shows its own colour. A lit window shows 55% of the lamp colour (`ADR-072:131`; `ADR-078:25`).
- Specular: **none stated** in any ADR I read. The mesh shader is described as a Lambertian lit pass (ice fill, star term, lamps). I found no specular term in ADR-072, ADR-078 or ADR-079.
- Textures: base colour times palette, emission by lamp share, normal map in tangent space (ADR-079).
- Light in light (D312): the 3D passes write through the sRGB view. A wall at 0.06 of the star's light is written at 27% of range, not 6% (`ADR-072:324-330`).
- The `glow` pass: added light (`ONE`, `ONE`), depth test on, depth write off, no culling, drawn after every solid (`ADR-072:166-170`). It draws the Shield and the exhaust hot face. `MeshGlowPS.hlsl` draws an instance flagged `MESH_INSTANCE_HOT` as a grey body at the core's temperature by Planck's law (`ADR-073:82`).
- Star shadows: PCSS on a floor of 3 × 3 PCF. The edge is never sharper than the floor and never softer than the disc gives where the disc is wider (`ADR-080:17-21`).
- Measured on a 100 m caster a penumbra reaches a texel of 0.19 m only 175 m behind its caster (`ADR-080:39`). The full station's texel is 0.138 × 0.332 m to 0.215 × 0.206 m, so edges there are "softer than the physics there, by the map's size" (`ADR-080:38-39`).

**Measured figures the ADRs record (quote exactly)**

Per-device GPU figures that exist (the only ones):
- Lattice-era bench, x64 PC, 15 Dec 2026, Release, 1920 × 1080 (`ADR-072:225-232`):

| MSAA | Station and Shield pass GPU, mean | Frame GPU, mean |
|---|---|---|
| off | 0.003 ms (most 0.010) | 1.064 ms (most 1.448) |
| 4x | 0.128 ms (most 0.344) | 1.651 ms (most 4.258) |

  The frame's CPU time less waits was 0.519 ms off and 0.541 ms with 4x. The Shield lattice is superseded by the glow (D305), "whose cost is measured again then" (`ADR-072:232`).
- ADR-072 says the measurement was on "x64 PC (RTX 4070)" (`:218`, `:292`).
- WARP (CI): the station pass median 1.16 ms before and 1.12 ms after the C-25 change. Frame GPU median 503 ms before, 518 ms after (Debug x64, the base screen with 550 glyphs). The ADR says "WARP is no measure of the tablet" (`ADR-072:334`).
- ADR-081 launch times: in Debug the first Present went from 9,313 ms to 2,357 ms, and in Release from 1,529 ms to 458 ms (`ADR-081:73`). These are CI numbers, and the owner's machine is not measured (`ADR-081:76`). I did not open the table rows around `ADR-081:53-54`, which hold per-step values.
- Load time of the glTF files: `LoadGltfFolder` took 57.0 ms in Release and 601.4 / 827.9 ms in Debug (CI x64) when the files carried no images (`ADR-077:70`). With the images, `EveryCommittedFileReadsClean` took "1.66 s in Debug x64 and 0.13 s in Release x64 with 2 [decodes]" (`ADR-079:73`).
- Texture memory: the owner's two shared 1,024² images held once are 11,184,808 bytes (10.7 MiB) (`ADR-079:73`).
- **Not measured, stated as "not yet measured"** (`ADR-072:216-252`; `ADR-078:39-45`; `ADR-079:35-39`; `ADR-080:45-48`):
  - Every ARM64 tablet figure.
  - Frame GPU, CPU and the station pass on the base screen on any real device.
  - The glow's cost, and the drift's battery cost (D306).
  - The lit pass with 8 lights per part.
  - The shadow arrays' GPU memory: ADR-078 gives arithmetic 1,344 slices × 256 × 256 × 2 B = 176,160,768 bytes (168 MiB) before alignment, and ADR-080 adds the star's 8,388,608.
  - The textures' GPU memory and cost on a device, and the video memory of the depth and four-sample targets at the tablet's size.
- Light and shadow statistics measured on Linux (`ADR-078:33-37`):
  - 85 lights; the full station with the Dock full has 219 lights (153 to 4,775 cd, reaching 9.4 to 52.5 m, 28.1 m on the mean). The home station at Command 1 has 10.
  - "The limit of eight binds": 52 of the full station's 60 parts are met by more than eight lights.
- Star shadow texel at the home station at Command 1 (137 m): 0.031 × 0.068 m, 0.054 × 0.075 m and 0.035 × 0.057 m (`ADR-080:38`).
- Game against preview parity: the textured slab differs from the preview by 0.651 levels of 255 on the mean (the bare one by 0.002) (`ADR-079:31`).

**What the shader does not do (documented)**
- No transparency, no second UV set, no compressed textures, one emission factor and normal scale per material per part (`ADR-079:43-50`, `:65`).
- One timed mesh pass a frame (`ADR-072:256`).
- Opaque solids and added glow only. A build frame "if it is to be seen through, needs a third, blended pass, or thin solid struts" (`ADR-072:258`).
- The preview has no lamp lights (`ADR-078:53`).

---

## 5. The arrival

**Authority:** `Station.md:89-128` (section 5), D298, D309, D315, D327, D330, D333, D334, D338. The build's figures are in ADR-073 as amended by C-36 and C-39.

**Shot list** (`ADR-073:104-113`, C-39; `Station.md:106-117`)

| # | Shot | Film time | Camera | Lens |
|---|---|---|---|---|
| 1 | The stars | 0-9.0 s | on the ship, 64° up, away from the star, Hollin and the ice | 40° |
| 2 | Hollin over the nose | 9.0-26.0 s | 300 m back from the nose, on the line 3.5° under Hollin; tilts 2.75° to 2.2° over the limb from 13 to 23 s | 10° |
| 3 | The wreck crosses Hollin | 26.0-40.0 s | 1,238.5 m above the ship, 1.5° under Hollin | 10° |
| 4 | The station ahead | 40.0-64.0 s | on the ship, 8 m to its side, 6 m up, 20 m toward the nose | 6° |
| 5 | Into the bell | 64.0-76.0 s | 30 m ahead of the bell's exit, 12° off its axis upward | 20° |
| 6 | Behind Command | 76.0-95.5 s | 160 m behind the lock's face, 25 m aside, 100 m up | 36° up the height |
| 7 | From the side | 95.5-108.0 s | still, level, 230 m to the side the star lights | 40° |
| 8 | Up the bell | 108.0-120.2 s | 30 m below the bell's exit, 12° off its axis outward from Command (44.6 m from the axis, 12.7 m above the keel) | 20° |

- Then the draw-back to the control (122.7 s) and the one control, **Bring the station up** (`ADR-073:30`, `:98`, `:115`).
- Order by shots: Hollin full over the nose, then down to Cradle's limb; wreck crosses Hollin; station ahead; the core warms close on the bell; the burn from behind Command; the turn and docking from the side; the docked ember; the control and the light climbing by the player's hand (`Station.md:107-117`).
- Course (`ADR-073:98`):
  - Coasts at 105.125 m/s for 86,000 ms from 9,617.625 m.
  - Then 10,000 ms of burn at 10 m/s² from 576.875 m to 25.625 m out at 5.125 m/s.
  - Then 10,000 ms on thrusters to rest at the lock, turning in the first 6,000 ms.
  - The ship rests 13,000 ms while the core cools. The approach is 119,000 ms. The control comes at 120.2 s.
  - On the film's clock: burn starts 87.2 s, cuts off 97.2 s, docks 107.2 s.
- Camera lens is across the frame's shorter side except where it says "up the height" (`ADR-073:102`).
- Each shot is a camera of its own, cut to with nothing between. No cut skips time (`Station.md:103-105`).
- A drag turns the camera within a shot and a cut brings it home (D338, `D301-D400.md:44`; `Station.md:120`). The look round stays (D298).
- Skip is a visible control at top right from the first frame, and Escape also skips (`ADR-073:40`, original; C-39 does not change this).
- With reduced motion (D331) the arrival lands at the lock on its first frame, no shot or cut played (`ADR-073:121`).

**What each shot must show** (`Station.md:107-117`; `ADR-073`)
- Shot 1: black, then stars and the first line (`Station.md:108`).
- Shot 2: Hollin, full. "Hollin is full and behind the player, opposite the star", because at the run's start Cradle stands on Hollin's sunward side. A crescent "would break D193" (`Station.md:93`; `ADR-073:36`, `:58`). Hollin is 4.5° across. Hollin appears full because the star is behind whoever looks at it (D338).
- Shot 3: the wreck crosses Hollin's face in 5.00 s (30.65 to 35.65 s), 62 × 78 px against Hollin's 351 on the phone and 159 × 200 px against 899 on the desktop (`ADR-073:119`).
- Shot 4: the station ahead, "a shape that hides stars" (`Station.md:110`; `ADR-073:32`).
- Shot 5: the throat in the middle of the frame, 50.9 px radius on the phone and 130.5 on the desktop. The core's face is seen lit by the star behind the camera, 33° off the bell's axis.
- Shot 6: seen from behind Command, the throat is 1.0 px radius on the phone at 76 s, 2.7 px at the burn's start, 8.7 px at 95.4 s; 1.2, 3.2 and 10.3 px on the desktop (`ADR-073:115`).
- Shot 7: turn-over and docking, the ship small against Command (`Station.md:113`).
- Shot 8: the same throat framing as shot 5 (`ADR-073:115`).
- Premise: three sentences, one to a quiet shot, at the top under "Skip", each laid in and out over 0.5 s, standing whole 6.3, 11.5 and 12.0 s (`ADR-073:121`; `Station.md:105`).
- Premise text, the one block of words (`Story.md:44`): "You are not the first to come to Valen. An expedition came before you and never sent word home. Its ships are still out there, dark, where they stopped."

**The wreck** (`ADR-073:119`; `Station.md:116`)
- It is the table's `SurveyShip`, 45 m, "its lamp share 0, so no new vertex". It shows no light of its own.
- It stands 9,503 m from the station's axis, 9.5° from the lock's face toward its right, at the lock's height, on the station's own orbit. It turns once in 150 s about an axis tipped 0.6 rad from its own.
- Sunlit, not a silhouette (D338, `D301-D400.md:44`; `Station.md:122`). What marks it dead: "it carries no light and turns slowly, with nothing holding it".
- The base screen does not draw it. Its camera cannot look round, and the wreck lies behind it (D333, `Station.md:116`, `:124`).
- It is in no other shot's frame. From behind Command it would be about 10° to the ship's left, so the ship is held where the frame's left edge falls short of it by at least 237 px on every size tried (`ADR-073:119`).
- Why `SurveyShip`: "the smallest hull", with a share of Hollin's disc of 0.16 against 0.28 (Trader), 0.38 (Freighter), 0.42 (Settler) (`ADR-073:119`).
- **What stays concealed:**
  - No discovery or card text (`Story.md:107`).
  - "Its state ... opened and stripped" must not be readable (`Station.md:116`).
  - The base view never shows it.
  - It adds no rule and nothing to the save (`Station.md:116`).
  - The story's first discovery, A-05, will make it the first place a ship is sent (`Station.md:116`). **(inferred)** Any model visible detail that reads as "opened and stripped" at that distance would pre-empt ring 1's answer (`Story.md:95`).

**The hydrogen plume.** It is dark and is not drawn. Hydrogen is homonuclear; atomic hydrogen's Balmer lines need n = 3 at 12.09 eV, whose Boltzmann factor at 2,700 K is 2.7 × 10⁻²³; exit gas is about 950-1,200 K, Mach 2.95 to 3.13 (`ADR-073:75`). The cooldown is vented through balanced side vents square to the station and unseen, the leader's reading, confirmed by the owner on 17 Dec (`ADR-073:79`; D327, `D301-D400.md:33`).

**The engine, the bell, `Exhaust`**
- Measured bell, from `SeatShip.glb`: throat at z = 12.095 m, radius 0.756 m; exit at z = 15.000 m, inner radius 1.686 m; area ratio 4.97 (`ADR-073:74`). `MakeExhaust.py` reads these. It must be run again after reshaping the ship's engine, and `Check.py` fails until the two agree (`README.md:11`).
- The bell is dark. At an area ratio of 5 the whole bell is in the hydrogen-cooled section, with its hot-gas wall at most about 1,000 K at the throat (0.9% of a white face under the star in red) (`ADR-073:76`).
- The tail must clear Command: the bell's nearest approach to the lock's face plane over the whole approach is 0.451 m (docked); 13.0 m clear tail-first at cut-off (`ADR-073:72`). Any hull edit near the engine bell changes this clearance.
- The core's exit face is seen through the throat, 1.796 m². Its luminance is 1.01 × 10⁷ cd/m². Visible only wholly within 17.8° of the engine's axis, not at all past 40.1° (`ADR-073:77`).
- `Exhaust.glb`: a disc of `glow` across the throat, 4 cm downstream of the ship's throat face, 33 vertices and 32 triangles. The bell walls hide it except from near its axis (`ADR-073:82`).
- The core heats and cools at 83 K/s (D327, D333). `CoreHeat` is 0 until 32.5 s before the burn, passes 500 K (first drawn) at 60.7 s, rises to 1 at 87.2 s, and falls from the cut-off.
- Colour sequence, shot 5 (star behind camera lights the face): (152,145,135) at 66 s, 940 K; (223,161,136) at 69 s, 1,189 K; (255,255,182) at 72 s, 1,438 K; (255,255,255) at 75 s, 1,687 K. Shot 8 (bell in shade): (255,255,255) at 109.0 s; (255,186,73) at 114.1 s; (122,77,60) at 116.2 s; (76,67,59) at 117.7 s (`ADR-073:117`).
- D333/D334: grey, salmon, pale yellow, then white (shot 5); white, orange, red and out (shot 8) (`D301-D400.md:39-40`). The ember is "white for about 14 s after the cut-off and gone by about 21 s" (`Station.md:114`).
- The face's light on the station is not built (cost not measurable) (`ADR-073:80`; D327).
- The stated reason a CPU-side lamp-less surface must be an exact grey body: it is "a grey body of 0.85, carbide and graphite", 2,700 K.

**The lock contact.** The ship's pose at the lock is nose up the spire, belly to the lock, its centre 2.4 m out from the lock's face at (0, 15, 36) of Command's core (`ADR-073:30`; `README.md:136`). The nearest the bell comes to the lock's face plane is 0.451 m. The ship's hull edits therefore change a closed-form clearance check (`TheEnginesBellNeverComesNearerCommandsFaceThanWhenDocked`, `ADR-073:72`).

**Lighting of the arrival** (`ADR-073:34`)
- The star stands 20° above the level, ahead and to the left of the ship (`ARRIVAL_SUN_TOWARD`), so the station is lit from behind.
- While dark, its only light is reflected sunlight: the star's and the ice's fill. No lamp and no ambient. A wall has about 0.05 of the star's light, written at about 25% (`ADR-072:330`).
- The star's light on a face looking down is about 0.18 of the star, and on a wall 0.274 of that.
- Brought up, lamps come on with a climb, Command's lock both ways to the keel and the head, 2.6 s. The works on the ice come on at 2.8 s, the free collars show their dashed outlines at 3.3 s, and the light is up at 4.4 s (`ADR-073:30`).

---

## 6. Station view and camera

- Camera and framing, documented:
  - Field: `STATION_FIELD_OF_VIEW_DEGREES = 20.0` (`GameApp/BaseStation.h:297`, **checked**; `Design/ADR/ADR-041:185`, "20 degrees from top to bottom").
  - Original pitch 16.5° (horizon's depression 26.5° less half the field) (`ADR-041:183-185`). C-20 later chose a pitch per station so the horizon stands on one line per box. Cradle's start keeps 16.53° (`ADR-047:297-309`).
  - Rest turn: `STATION_REST_RADIANS` = 20° (`BaseStation.h:306`; `ADR-073:32`).
  - The camera looks "from near +Z" (`BaseStation.h:450`, one line seen).
  - Orbit 200 km above a 1,700 km body (`STATION_ORBIT_HEIGHT_METERS`, `BaseStation.h:78`; `Station.md:31`). The horizon is 26.5° below the level.
  - Star 20° above the ground under the station (`STATION_STAR_ELEVATION_DEGREES`).
- **Default camera distance:** no document gives a metre figure. The station is framed in its box. The camera's focal length is `StationCamera::FocalPixels` (`ADR-041:186`). The distance is fitted. ADR-050 guesses 1,000 m before it has been drawn (`STATION_REST_DISTANCE_GUESS_METERS`, `ADR-050:133`). The rest distance D is what the approach ends at (`ADR-050:130`). **I searched** `Design/` for "closest", "nearest", "zoom", "distance" and "field of view" together with "station". **I did not find** a stated minimum or closest-supported camera distance, or a near-plane value for the base screen.
- **Zoom:** the base gains no zoom range; the wheel is counted within one gesture, reset after 300 ms of quiet (D221, `D201-D300.md:25`). A pinch, the wheel and a tap are as before. Only a drag that starts on the station's region and on no panel turns it (`ADR-047:205`).
- A drag turns the station about its axis. On release it holds 3 s and eases back over 0.6 s (`StationTurn`; `ADR-047:205`; `ADR-072:196`). "Turning is for pleasure and changes nothing that can be tapped" (`Station.md:61`).
- **Closest view in practice (the Dock glide):** the Ships panel opens the Dock. The glide takes 1.2 s (`DOCK_GLIDE_MILLISECONDS`). The camera goes in and round the spire by `DOCK_ORBIT_RADIANS` = -0.4 (`BaseStation.h:281`). At the Dock a ship is drawn "about twice as large as at rest, on a station about 400 m tall". The ratio is bounded by true scale. A steeper orbit at -0.8 gave 2.7× but turned a first-arm ship nose away (`ADR-047:251-260`). The gain is less on a short station and on a phone, "whose width binds".
- "A larger gain would need the shot to crop the long hulls at the edge of the view, which is not built" (`ADR-047:260`).
- At rest the camera frames the station and the ships waiting at it, "and no more" (`ShipsReach`). A station with no ship docked is framed as C-19 framed it (`ADR-047:258`). Ships in line beyond the arms (130 m pitch, reaching 300 m out) come after Command's berths so they do not shrink the station at rest (`ADR-047:245`).
- Phone: ships in the line beyond the arms can be smaller than a fingertip and their touches overlap. The smaller touch is laid last (`ADR-047:260`).
- Keel to Command 1 etc.: Cradle at the start is 130 m tall, Command 4 with eight collars 208 m, an outpost on Veil or Marrow at Command 1 with one collar 102 m (`ADR-047:309-312`).
- Siege raiders stand 3 km off; the far plane reaches past them (`ADR-047:229`).

**The three size classes** (`Design/Mockups/README.md:27-31`)

| Class | Pixels | Density |
|---|---|---|
| Phone | 780 × 1688 | 70 mm wide |
| Tablet | 2560 × 1706 | 274 mm wide |
| Desktop | 3200 × 2000 | 192 dpi at 200% |

- Station.md says: "A phone in portrait suits a spire best: it stands the full height with the callouts beside it. A tablet in landscape leans it a little and keeps the stats column clear, as `TheBodyLeavesTheStatsClear` requires" (`Station.md:61`).
- Marks and labels per size class:
  - A tablet takes the phone's rule: marks with a level badge, no labels, so the station is drawn larger. A mark's label shows when that mark is selected (D304, `Station.md:57`).
  - A tablet with its keyboard on keeps the tablet's marks (D324, `Station.md:57`). The columns of labels need an area at least 180 mm wide (`STATION_LABEL_AREA_MILLIMETERS`, `ADR-047:329`).
  - The desktop keeps its columns of labels (`Station.md:57`; D313: labels as plain text beside marks of the tablet's size, `D301-D400.md:19`).
  - A tablet's open sheet covers the Operations rail so the station keeps the middle of the screen at the size it has with no sheet (D311, `Station.md:59`).
  - A phone has the station on the screen's middle strip. The premise is told in the arrival, so the first hint holds the build alone and the strip does not grow (D309, `Station.md:110`; `ADR-047:196`).
  - Marks are 5 mm half-size, never under half a target. Tight spacing: at 3.5 mm narrow where a sheet leaves a narrow room (`ADR-047:185`, `:194`).
  - The risk named: "Ten callouts beside a spire at 70 mm are tight. If they do not fit at 9 mm, the phone keeps a list beside a smaller spire" (`Station.md:174`).
- Limb: at the three sizes the limb's circle has a radius of 7,889 px on the tablet's 2560 × 1706, 8,878 px on the desktop's 3200 × 2000, and 1,911 px on the phone's 780 × 1688 (`ADR-041:190`). D324 keeps at least 5 mm of limb above the area's foot (`LIMB_LEAST_MILLIMETERS`, `ADR-047:331`).
- The phone preview picture, `StationPhone.png`: "the station as a phone shows it: 70 mm tall at 160 dpi, a pixel of the picture to a pixel of the phone" (`README.md:191`).
- Station box example: a 1,000 × 1,250 px box on a 2,560 × 1,706 frame (`ADR-047:305`). The preview's Surface (2,880 × 1,920 at 267 dpi) put the box at 435 px before D324 and 1,036 px by touch (`ADR-047:327`). After D324 the tablet bench box is 983 px (`ADR-047:333`).
- The arrival's draw-back: "Drawn back, the field is 24 degrees, the station's middle in the view's, the limb a sixth of its foot, and the station is turned to the base screen's rest" (`ADR-073:32`, original, not superseded by C-39). During the film, shot 6 lens is 36° up the height. Frame taller than wide is 17° across, per the C-36 camera section (`ADR-073:84`).
- Documents for station views on the three size classes in the arrival: `ADR-073:44` (premise clear of the station on all three, nearest 37, 287 and 588 px) is C-36-superseded in its premise placement, so I did not rely on it. The C-39 section gives the throat and wreck sizes at phone 780 × 1688 and desktop 3200 × 2000 (`ADR-073:96`).
- The stars are the system map's, laid on the sky by direction, faint, and dimmer while a sunlit moon or station fills the view (D307, `Station.md:144`; `ADR-052:125-145`). A station section counts in full for the lit share (`ADR-052:139`).
- **Not found:** a documented *minimum* or *closest* camera distance for the base screen; a documented rest distance in metres; a documented base-screen far/near plane. I searched `Design/` and read `ADR-041`, `ADR-047`, `ADR-050`, `ADR-051` and `ADR-052`'s station passages, and `BaseStation.h` constants.

---

## 7. Open questions and owner-reserved decisions concerning models

- The lit look on the device: "Open, for the owner: the lit look on the device, from C-14, in C-12's runs" (`Station.md:181`). D339 puts the runs at G0's day 0, on band C's finished build (`D301-D400.md:45`; `Plan.md:125`). D336 leaves it open (`D301-D400.md:42`).
- All device figures: the cost of the mesh pass, the glow, the drift's battery, the lamp lights, the textures, and the star shadows (`ADR-072:216-252`; `ADR-078:39-45`; `ADR-079:35-39`; `ADR-080:45-48`). ADR-072 and ADR-073 stay draft until then.
- Whether 4× MSAA ships: "open until the tablet's figures are measured, and the owner decides it then" (`ADR-072:148`). Whether the fine parts, the truss most of all, alias without it is "the owner's to judge on the device" (`ADR-072:250`).
- The images' budget (how many, how large, RG8 for normal maps, compression): "set from" the owner's measure (`ADR-079:39`; `README.md:62`). Not set yet.
- Whether eight lights a part is enough: "for the owner's pictures and figures" (`ADR-078:35`). It could instead lower the count of lights or their reach.
- The star's shadow map resolution: 4,096 × 4,096 (32 MiB, halves the texel), or two maps fixed in the station's space. "Proposed, not chosen: ... Which, if either, is for the owner's pictures and figures" (`ADR-080:39`).
- The seed lights "are the owner's to tune in Blender" (`ADR-078:27`).
- "Three things in the pictures are not in the files, and are the leader's and the owner's to settle: which sites stand free at Command 1 ... which ship waits at which arm; and how the seat's ship sits at the lock" (`README.md:204`).
- The Shipyard's `Frame` point: "nothing yet: the ship in build has its place for when the game draws one" (`ADR-077:43`). A ship in build is not drawn.
- Hollin's eclipse of the station is not drawn: "a design question of its own" (`ADR-080:54`). The orbit takes about 2 h 15 min and passes into Cradle's shadow about ten times a day (`Station.md:31`), yet the station is drawn at a fixed moment, 20° star elevation, "a choice, which the leader confirmed on 15 December 2026" (`ADR-041:208`).
- Reachable wreck: A-05 will make it the first place a ship is sent (`Station.md:116`; `Story.md:107`). Before then it adds no rule.
- Who the raiders are and why they stay, and what Tessaly Reach is in the story: owner's, at G1B's close (`Story.md:126-135`). These bear on any art for those, but there is no model for either.
- Story open table: working names fixed or not (D107) (`Story.md:131`).
- Phone: "If they do not fit at 9 mm, the phone keeps a list beside a smaller spire" (`Station.md:174`).
- A drive glow or plume for departing and arriving ships was left out because "nothing in the design says what these drives burn, so nothing could justify a glow's colour or strength" (`ADR-047:269`).
- The Shield's glow cost in pixels (`ADR-072:234`: "so its cost is in the pixels, not the triangles").

---

## 8. Anything surprising

1. **The part count is 27, not 26.** Docs saying "26 parts": `Station.md:17` (D316), `ADR-076`, `ADR-077`, `ADR-081:7`, and `ADR-079:75` ("26 parts' records"). `README.md:62` says both (the "26 parts' records" sentence, then "27 parts ... part 26"). `PartNames.py:12-37` and `Check.py` (**checked**) give 27 (ids 0-26) with `Exhaust` as part 26. Nothing in the documents names this as an amendment of D316.
2. **ADR-079's description of the committed files is out of date.** `ADR-079:77` says the owner's files carry "base colour alone; no emission or normal map", with two distinct 1,024² images. **(checked)** The current files carry:
   - `hull`, `panel`, `truss`, `accent` and `glass` base-colour textures plus normal textures, and `panel` and `glass` emission textures;
   - 63 images, 3 distinct (`Check.py`), of which 50 are 2,048 × 2,048 (25 of 62,159 bytes and 25 of 220,169 bytes) and 13 are 1,024 × 1,024 (15,718 bytes), by my read of the PNG headers.
   - `ADR-081:9` agrees with this ("two distinct images of 2,048 pixels a side and one of 1,024"). `ADR-079:77` and `README.md:62` ("48 images, two of them distinct") are older.
   - 2,048 px is exactly the cap (`MODEL_IMAGE_MOST_PIXELS`).
3. **The vertex budget is nearly full:** 94,972 of 100,000 (`Check.py`). A Blender round trip adds 5 to 40 per cent per part (`ADR-077:59`). The loader refuses a model over it and stops the launch. `README.md:62` still prints 72,868 and 4,436,480 as "the owner's set".
4. **`UIDesignSystem.md:371` is stale:** "This section describes the build until the station replaces the planet". The station has replaced it (D308). `Station.md:183` also lists pages that "describe today's build until the station replaces it".
5. **`ADR-073` carries superseded text.** Its first sections (the 20 s course, 2 km start, chase camera, premise placement) are overridden by C-36 and then C-39. Only the C-39 section describes the film. The 20 s "draw-back" and "free look" paragraphs still describe the final frames as built.
6. **`Station.md` section 6 text is partly history.** "A baker turns the parts into one table ... the baked table is committed ... The executable reads no model format, so R14 stands" (`Station.md:132`) describes the original pipeline. The game now reads `.glb` at launch with its own loader. R14 still holds (the reader is our code), as `ADR-076:11` says.
7. **The materials are NOT the theme's.** `UIDesignSystem.md:31` and D317 say the files give the six colours. The theme (`Ui.h`) no longer colours the station (`ADR-077:75`).
8. **Linear colours.** Blender writes base colour linear and the mesh pass reads linear. The files' colours are what the game draws (`ADR-072:344`; `README.md:49`). The comparison between parts is on the factor, not the images.
9. **Shield coil colour:** `ShieldCoil` is described as "of the dark panel metal" (D310; `ADR-072:160`). In the files `ShieldCoil` carries only the panel's base-colour image (`ADR-079:77`; **checked**: images [2048, 2048]).
10. **Lamp faces are solid for the star's shadow** but cast no shadow from their own lamp light (`ADR-078:19`; `ADR-080:13`).
11. **Glow parts cannot carry an image.** A glow part has all-glow faces. `ShieldField` and `Exhaust` have 0 images (**checked**).
12. **Glow draws as light, and the Shield's light is added over solids.** It does not darken anything (`ADR-072:258`).
13. **A hull edit near the seat ship's engine bell can break the arrival.** `Exhaust.glb` is derived from `SeatShip.glb`'s measured bell. `Check.py` fails until they agree (`README.md:11`; `ADR-073:82`). The bell's clearance of Command (0.451 m) is a tested closed form. `SEAT_SHIP_NOZZLE_EXIT_METERS` in `GameApp/Arrival.h` is held to the exit it measures.
14. **Mirroring is forbidden.** A negative-determinant place is lit inside out (`ADR-072:121`). Also the shader indexes six material colours by material number and a part is drawn by exactly one pipeline, solids or glow (`ADR-072:77`).
15. **The `Berth` rule has a subtle simplification.** A berth's nose is taken in the plane of the arm by its yaw, and a direction within a millionth of an axis is that axis (`ADR-077:45`). Command's berths and the seat's ship assume the face is toward +Z.
16. **Command's berths lie along the lock's face**, not nose up the spire, because a 120 m settler beside Command "would stretch the Dock's shot over most of the station" (`ADR-047:245`).
17. **Ships are never enlarged and the closest view is limited by true scale:** a settler's 120 m from a 55 m arm sets the shot width (`ADR-047:260`). A ship at the Dock is only about 2× its rest size.
18. **Moving parts cast star shadows but not lamp shadows.** The seat's ship, ships coming and going and raiders (`ADR-078:52`, `:72`).
19. **Which `Berth` ship sits where is code, not files.** The slot rule, seat's ship at the lock, and Command's two berths are in `PlaceShips` (`README.md:204`).
20. **The loader's `Tools/StationModels/README.md:62`** says "The 26 files are 3,180,780 bytes" in one sentence and "27 parts" in another; `Check.py` reports 11,797,948 bytes of files (**checked**). The first figure is stale.
21. **The `Render.py` count:** `README.md:185` says "thirteen PNG files"; the table lists 13 names/rows but the earlier prose says "eleven pictures". Not load-bearing.
22. **The arrival is "built before G0's build is cut"** but the base view still cannot look round (D333), so any model detail on the wreck's near side, or behind the camera, is never seen except in shot 3.
23. **Star disc is 0.062°, "near hard"** but the game's shadow edge floor is 2 texels, 0.4 to 0.8 m wide on the full station at its full height ("softer than the physics there, by the map's size", `ADR-080:39`). The Blender pictures use the true disc.
24. **ADR-072's 1/2/4 MSAA statement:** "Where a device cannot give four samples of the back buffer's format, the pipeline draws at one" (`ADR-072:144`).
25. **A stated ADR/AGENTS mismatch:** `ADR-072:12` cites "AGENTS.md, section 2" for "Nothing is loaded from disk at run time". `AGENTS.md:162` says only shaders are not loaded from disk. Models are loaded from disk since ADR-076, so the line is history.
26. **`Design/README.md:35`** says "ADR-001 to ADR-083" and counts 53 + 24 + 3 + 2 statuses. I did not recount this.

**Not checked.** I did not open the brief's `Design/Archive/3DPlan.md`, the unread omitted-long lines of `ADR-072`, `ADR-073` (lines 3, 17, which I read via the file view anyway), `ADR-081` lines 15-34, `ADR-082`, ADR-083 (13 lines, no model content) beyond grep, and `Design/Reviews/2026-12-18-Models/`. I ran no tests and built nothing. I did not verify that any ADR figure matches the code or a device. All device figures above are as the ADRs state them.
