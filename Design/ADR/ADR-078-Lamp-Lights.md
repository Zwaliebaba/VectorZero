# ADR-078 — The lamps light what is round them, and cast shadows

Status: accepted for its design, 16 December 2026; its cost figures are open until the owner's measure. It records C-30, built from D319 (`Design/Game/Station.md`): point and spot lights placed on the parts in Blender light the station and its ships by the inverse square, go up and down with their part's lamps, and cast shadows. Its cost figures are **to be measured by the owner**, on the ARM64 tablet and the RTX 4070 desktop, with the measure this record describes; CI's runner has no real GPU, so nothing below but the last section, the tablet's on battery, was measured on one. It is not accepted until those figures are in, the desktop's and the tablet's plugged in among them. It amends ADR-072's light and ADR-077's files. **Amended by ADR-079 (C-31):** a normal map turns the normal the lamps' lights meet.

## Context

ADR-072's light gave each lit part a tenth of the lamp's colour on every face, so that a lit deck read as lit from its dark side. That light reached nothing but its own part: not a neighbour, not a docked ship, and it lit the far side of a wall as brightly as the near. D319 replaces it with real lights. Out here the star gives 1.3 per cent of Earth's light (D193), so near a lamp the lamp is often the stronger light; it must also never pass through a hull. The owner set aside lights without shadows, and light baked into each part, and asked that the cost be measured on the two machines first.

## Decision

**The lights are glTF's.** A part's lights are `KHR_lights_punctual` point and spot lights on the nodes of its `.glb`, in the part's space as its points are. The loader (`NeuronClient/GltfModel.cpp`, and `Tools/StationModels/GltfModel.py`) reads each one's type, colour, intensity in candela, range where given, a spot's inner and outer cone, its position (the node's origin) and a spot's direction (the node's -Z); a scale moves a light and never stretches it. It refuses a directional light (the star is the scene's), another type, a negative intensity, a range of 0 or less, a colour outside 0 to 1 and a cone out of order. `ModelTable::lights` holds them part by part, each part naming its run. `Check.py` reads them too, and prints the count.

**One scale for the star and the lamps.** The star's illuminance at the station is derived from the code's own constants: Valen is the Sun's twin (D199), so its illuminance at 1 AU is the solar illuminance constant, 128,000 lux (`SOLAR_ILLUMINANCE_AT_ONE_AU_LUX`); Cradle goes with Hollin at `HOLLIN_ORBIT_RADIUS_AU`, 8.6 AU, so the star gives 128,000 / 8.6² = **1,730.67 lux** (`StationStarLux`), 1.35 per cent of the Sun's. Cradle's own orbit round Hollin, 0.013 AU, moves that by less than a per cent and is left out. The renderer held the star as a unitless value, `STATION_STAR_COLOR` decoded, (1, 0.9114, 0.7874) in linear light; its luminance by the Rec. 709 weights of the scene's primaries is **0.92129**. That luminance is what 1,730.67 lux look like, so a lux is **5.3233e-4** of the scene's units (`StationLightScale().scenePerLux`), and a lamp of I candela, colour c, at d metres adds c x I x 5.3233e-4 / d² to a face's light, in the same linear units as the star, before the face's colour and the angle it meets the light. A lamp is therefore exactly as strong against the star as it would be out there. Blender's exporter, with **Lighting Mode: Standard**, writes a point light's watts as candela as glTF defines them, 683 / (4 pi) cd a watt; the README says so.

**How far a light reaches, and which parts it lights.** A light's reach is its glTF range, or else the distance at which it gives a thousandth of the star's illuminance, 1.7307 lux (`MESH_LIGHT_REACH_SHARE`), for its brightest channel: d = sqrt(I / 1.7307). It is the reach at full strength whatever its lamp's share, so that dimming a lamp never changes its shadow map. A part is lit only by the lights whose reach meets its box in the world, the strongest at the box's nearest point first, at most **eight** (`MESH_LIGHTS_PER_PART`, named in `MeshLights.h` and in `Shader/MeshPS.hlsl`'s loop). The light fades to nothing at its reach by glTF's window, (1 - (d / r)^4)^2, so it ends without a step; a spot's cone is glTF's, the cosine's share between the inner and outer angle, squared; nearer than 0.25 m a light gives what it gives there.

**Each light goes up and down with its part's lamps.** A light exists while its part's lamp share is above 0 and gives its intensity times that share: lit, dark, the recovery's quarter (D284), a free collar dark, the arrival's climb and a founding base's dark all reach it through the share the game already sets on the drawn part.

**Every light casts shadows, and the maps are cached.** Each light has a shadow map: six faces for a point light, a little wider than a quarter turn each so that the filter's taps at a face's edge stay inside it, and one view for a spot, its outer cone. Every map is a slice of one `Texture2DArray` of 256 x 256 texels of 16-bit depth, which grows as the lights need it, 96 slices at a time, up to Direct3D's 2,048. A texel holds the distance from the light to the nearest solid it sees, over the light's reach (`MeshShadowPS.hlsl`), so its 16 bits measure alike at every distance and on every face: 1.5 mm in a 100 m reach. The near plane is 0.25 m, and a light must stand that far clear of a surface it lights past. A lamp's own faces are the cover its light shines through and cast no shadow; the Shield's glow casts none. A map is made only when what it holds changes: `MeshShadowCache` keeps each map by a key, a hash of the light's place, cone and reach and of every solid part its reach meets, by part and place, and a light whose key a map already has takes that map. The camera is in no key, so a glide or a drag makes none. A pass gives its instances and lights in the station's own space with the station's frame beside them (`DrawList::DrawMeshes`): the base screen's drag turns the station, not the camera, and the maps are kept in the station's space, so a turn of it makes none either; the lit pass carries the lights and the views to the world by the frame. A change of the station's layout makes again the maps whose reach meets what changed, a lamp that comes on makes its new light's map, and dimming makes none. Docked ships are part of the layout. A part that moves against the station, the seat's ship coming in during the arrival, a ship leaving or arriving at the Dock, and the raiders, is flagged `MESH_INSTANCE_MOVES`: its own lights' maps are made every frame it moves, and only then, and it casts no shadow from the lights that stand still.

**Filtering and bias.** The lit pass compares nine taps, 3 x 3 texels round the point, each filtered between texels by the hardware's comparison (PCF). Its bias is in the world: the point looked up is moved out along its normal by 1.5 of the map's texels at its distance, and taken 3 cm nearer the light. A point light's face is the one whose view puts the point farthest ahead.

**A light with no shadow map is not drawn.** Where the array cannot hold every light, at 2,048 slices, the lights without a map are left out of the light, never drawn unshadowed, and the developer sees "N of M lamp lights have no shadow map and are not drawn" at the bottom of the screen, behind `--dev` or during the measure.

**The lamp-colour spill goes.** `LAMP_SPILL_SHARE` is removed from `MeshPS.hlsl` and from `Tools/ScreenPreview`'s mirror of it. A lit lamp's own face still shows its colour, and a lit window 55 per cent of it.

**The seed lights.** One rule makes them from each part's lamp faces (`Seed/WriteGlb.py`): the faces that touch are a cluster; its faces are split by the axis their normal is nearest; each side with a fifth of its cluster's area has a point light at its centroid, 0.5 m out, in the lamp's colour. A cluster's own centroid would not do: most clusters are bands round a hull, whose centroid is on the part's axis, inside it. A lit band is taken to shine as a lit sign does at night, some 320 cd/m², which sends 1,000 lm out of each square metre, and its light goes into the half of space its side faces: its intensity is that flux over 2 pi. They are the owner's to tune in Blender.

**The measure.** `GameApp/LightBench.h` draws the full station at every module's highest level, the Shield at 5, every lamp lit, the Dock full (a Settler, a Trader, a Freighter, a Guard ship and a Survey ship at the arms, a Survey and a Guard ship at Command's berths, and the seat's ship at the lock), in a fixed pose with the star behind it and to its right: 30 frames to settle, 600 at rest, and then 10 changes of the station, each one invalidating every map and watched 8 frames for its timestamps to come back. The mesh pipeline times a frame's first pass by three timestamps, its start, the end of its shadow maps and its end. The measure records, at rest, the wall time between frames, the GPU's time for the frame (the swap chain's), the shadow maps' and the lit pass's GPU times, each as median and 95th percentile; the first making of every map; each change's shadow maps' time, with their median and 95th percentile and the views each made; the adapter, the frame's size, the lights, the most lights meeting one part, the shadow array's slices and its GPU memory as Direct3D allocates it (`GetResourceAllocationInfo`). It writes them as `LightMeasure-<date>-<time>.json` into the run folder. It starts from the developer page's **Measure the lamps' lights** or from `--measure-lights`. The owner's steps are in `Tools/StationModels/README.md`, section 7.

## The figures

Measured on Linux, from the committed files and the game's own code (`LightBenchInstances`, `LightStation`), 16 December 2026:
- **Lights:** 85 in the 26 files; the full station with the Dock full has 219, from 153 to 4,775 cd, reaching 9.4 to 52.5 m, 28.1 m on the mean; the home station at Command 1 has 10.
- **The limit of eight binds.** The full station's 60 parts are met by up to 48 lights each, and 52 of them by more than eight: they take the eight strongest at their nearest point and lose the rest. Whether eight is enough, or the count of lights or their reach must come down, is for the owner's pictures and figures.
- **Shadow memory:** 219 point lights take 1,314 slices; the array grows to 1,344, which at 256 x 256 x 2 bytes is 176,160,768 bytes, 168 MiB, before Direct3D's own alignment, which the measure reports.
- **The geometry and the palette are unchanged by the lights:** the VZM1 table's SHA-256 is still `584cd8c5…7f11`, and `Seed/Bake.py --check` passes.

**To be measured by the owner**, on the tablet and the desktop, three runs each:
- the frame at rest: wall time and GPU time, median and 95th percentile;
- the lit pass's GPU time at rest, with eight lights a part;
- the shadow maps' GPU time at rest, which should be none;
- the cost of a change of the station: every map made again;
- the shadow array's GPU memory;
- whether any light went without a map.

## What it forecloses

- **The star casts no shadow yet.** It stays out of scope (D319's step). The facility allows it: it would be one more view, an orthographic one over the station's bounds in the station's space, at higher resolution than a lamp's 256, so a texture of its own beside the array, for example 2,048 x 2,048 of 16-bit depth, 8 MiB; the star's term in `MeshPS.hlsl` multiplied by its comparison, as a lamp's is; and its map made again whenever the star's direction changes in the station's space, which a drag that turns the station does every frame, a single view of the whole station.
- **Every lamp light has its map.** A light without one is not drawn: none passes through a hull.
- **Eight lights a part.** *Sixty-four since D454, below.* More need the limit raised in `MeshLights.h` and `MeshPS.hlsl` together, or lights culled by screen tiles rather than by part.
- **The moving parts cast no shadow from the lamps that stand still.** Making the still lights' maps again every frame a ship moves would make dozens of maps a frame; the seat's ship, the ships under way and the raiders are seen lit, but do not shade the station from its lamps.
- **The preview has no lamp lights.** `Tools/ScreenPreview` has no shadow maps, and a light without its map would reach through a hull.

## Done

- `NeuronClient/ModelTable.h`: `ModelLight`, `ModelLightKind`, `ModelTable::lights`, each part's run. `GltfModel.cpp`: the lights read and refused as above.
- `NeuronClient/MeshLights.h`, `.cpp`: `MeshLight`, the GPU's record; `MeshLightReach`, `MeshLightsOf`, `AssignMeshLights`, `MeshShadowKey`, `MeshShadowView`, `MeshRigidInverse`, `MeshClipAfter`, `MeshLightAt` and `MeshShadowCache`, all without Windows.
- `DrawList`: a mesh pass carries its lights, their indices and the station's frame. `MeshView.h`: `MeshInstance` names its run of lights and carries `MESH_INSTANCE_MOVES`.
- `MeshPipeline`: the shadow array, its views and its cache; `MeshShadowVS.hlsl` and `MeshShadowPS.hlsl`; the lit pass's lights, views and array in its root signature, with a comparison sampler; three timestamps; the faults, the views made, the slices and the memory. `MeshPS.hlsl` and `MeshVS.hlsl`: the lamps' lights, their PCF, the point in the world, and no spill. `Renderer` passes them through and reserves their upload memory.
- `GameApp`: `StationStarLux`, `StationLightScale`, `LightStation`; the base screen and the arrival draw their lights, the base screen in the station's space with its turn as the frame, the moving parts flagged; `LightBench`; `--measure-lights` and the developer page's button; the faults' line. `GraphicsDevice::AdapterName`.
- Tests: `GltfModelTests` reads point and spot lights with their range and cone and refuses the faults; `MeshLightsTests` holds the reach, the lights' places and lamps, the ranking and the limit, the cache (made on a layout or lamp change, never on a camera move or a turn of the station, every frame for a moving light, a fault with no room), and the views; `BaseStationTests` holds the scale on known values; `LightBenchTests` the spread, the scene and the phases; `LaunchOptionsTests` the option. `Check.py` and `TestCheck.py` read the lights and refuse a directional light, a negative intensity, a range of 0, a colour over 1 and a cone out of order.
- `Tools/StationModels`: the seed lights in the files; `Render.py` lights a lit part's pictures with them at the game's scale, and `DockAtNight.png` shows the Dock's night side; the README's section 7 and its export setting.

## Amended, 16 December 2026: normal maps (C-31, ADR-079)

Where a part has a normal map (D320, ADR-079), a lamp's light meets the turned normal, and a light behind the face itself gives nothing, whatever the map says. The shadow maps are unchanged and still looked up from the face's own normal: a normal map casts no shadow. An emission image adds light to its own face by the lamp share and lights nothing else; it is not a lamp light. The measure's JSON gains a `textures` section, and the mesh pass's first timestamp now comes before the first frame's copies, with a fourth after them, so its shadow and lit times are as before. `--measure-textures <folder>` runs this record's measure over textured parts.

## Amended, 16 December 2026: the star's shadows (C-33, ADR-080)

The star now casts shadows (D321), by a map of its own that ADR-080 records; this record's first foreclosure is lifted by it. Where the two differ:
- **Moving parts.** A lamp's map still leaves out the parts that move, so that a moving ship does not make every still light's map again each frame. The star's map takes them in: a ship that moves at the station is drawn into it, and the map is made again on every frame a ship moves, one map, at the cost of one frame of a drag, which the measure gives. The seat's ship and the ships coming and going cast the star's shadows, and still no lamp's.
- **The camera's turn.** A lamp's maps are kept in the station's space and a drag remakes none of them. The star stands still in the world while a drag turns the station under it, so the star's map is made again on each frame of a drag; a glide, which moves the camera alone, makes neither again.
- **The edge.** The lamps' 3 x 3 PCF is the floor of the star's filter, which widens to the disc's penumbra where that is wider.
- **The measure.** `--measure-lights` gains a drag of 120 frames after the changes of the station, a fifth timestamp for the star's pass, and a `starShadow` section; the shadows' bytes include the star's map, 8,388,608 bytes.

## Amended, 18 December 2026: a light a screen adds, with a lobe (C-46, ADR-073)

The arrival adds one light that is in no part's file: the core's face lighting the engine's bell (D355, ADR-073). Two things follow here.
- **`BaseStation::LightStation` takes further lights** and assigns them with the station's own, by each part's box within the light's reach, as before.
- **A light of six views may fall off round an axis.** `MeshPS.hlsl` has always applied a light's cone whatever its kind; a point light's is 1 everywhere. The core's light has six shadow views and a cone of scale and offset 0.5, which is cos⁴ of half the angle from its axis. No shader changed for it, and `MeshLight`'s 64 bytes are as they were.

It is marked as moving while its ship moves, so its maps are made each frame then; what that costs on a GPU is not measured (ADR-073).

## Measured, 28 December 2026: the tablet, on battery (C-12)

On the ARM64 tablet: Snapdragon X (X1P64100), Adreno X1-85, driver 31.0.137.0, 2,880 x 1,920 at 60 Hz, one sample a pixel, Release|ARM64 built from commit `c8464409`. **It ran on battery, at 68 to 70 per cent, on Windows' Balanced power plan,** by the owner's choice, and not plugged in at Best performance as the run sheet asks (`Design/Playtests/C12-RunSheet.md`, section 0). `--measure-lights`, six runs. A range is the least and the most of six runs' own figures, in two sets of three some nine minutes apart.

| | Median, ms | 95th percentile, ms |
|---|---|---|
| Wall time between frames at rest | 15.90 to 16.03 | 31.82 to 32.17 |
| GPU, the frame at rest | 10.57 to 10.71 | 10.68 to 10.76 |
| GPU, the lit pass at rest, eight lights a part | 9.81 to 9.94 | 9.91 to 9.99 |
| GPU, the shadow maps at rest | 0.0003 | 0.0003 |

- **A change of the station,** every map made again, 1,314 views: a median of 42.9 to 43.9 ms over a run's ten changes. The slowest, 80.8 to 86.4 ms, was the first of the ten in every run. Either is longer than a frame of 60 Hz.
- **The first making of every map:** 101.5 to 153.1 ms.
- **The shadows' GPU memory** as Direct3D allocates it: 193,003,520 bytes, 184 MiB, for 1,344 slices and the star's map (ADR-080).
- **No light went without a map,** in any run.

**Frames are missed at rest.** At least one frame in twenty took about 32 ms of wall time, two refreshes, in every run, while the GPU's 95th percentile stayed under 10.8 ms. The GPU's drawing does not account for it. The cause was the animations' timer (ADR-073), and the section below has the figures without it.

**The limit of eight is not settled by this.** *It was raised the same day (D454), below.* The figures give what eight cost, not whether eight look right, nor what more would cost. **Still open:** the same on the tablet plugged in at Best performance, and on the RTX 4070 desktop.

### Measured again the same day, with the display keeping the pace

The measure asks for its next frame at once, but `Client::Redraw` made even that a `SetTimer`, whose shortest wait is 10 ms. ADR-073's change took the timer away, and the missed frames went with it. Three more runs of each kind, Snapdragon X, Adreno X1-85, 2,880 x 1,920 at 60 Hz, one sample a pixel, `Release|ARM64` built from `7d52228e`, **on battery, on Windows' Balanced power plan**, at 49 to 50 per cent of the battery:

| Median of a run, ms | As built | Depth first (ADR-072) | 75 images (ADR-079) |
|---|---|---|---|
| Wall time at rest | 16.65 to 16.66 | 16.66 to 16.70 | 16.62 to 16.65 |
| Wall time at rest, 95th percentile | 18.70 to 18.74 | 19.05 to 19.11 | 18.75 to 18.97 |
| GPU, the frame at rest | 10.71 to 10.74 | 9.99 to 10.04 | 10.94 to 10.98 |
| Every map made again, median of ten changes | 43.5 to 43.7 | 40.5 to 43.7 | 38.5 to 43.6 |
| The slowest of the ten | 80.1 to 84.9 | 101.8 to 102.1 | 82.9 to 84.6 |
| The star's map made again (ADR-080) | 0.52 | 0.52 to 0.53 | 0.52 |

The GPU's figures agree with the first runs', and so does what they say: the depth drawn first saves about 0.7 ms a frame and lengthens the slowest making of the maps. The making of every map on a change of the station is still longer than two refreshes. No light went without a map.

## Amended, 28 December 2026: sixty-four lamps a part (D454)

By the owner's choice the limit of eight goes. `MESH_LIGHTS_PER_PART` is 64 in `MeshLights.h` and in `MeshPS.hlsl`: the full station's most lit part is met by 48, so no lamp is left out anywhere today, and the limit stays only to bound the shader's loop. The lamps still come strongest first.

**The cost is not measured.** The maps are the same, since every lamp had one already. A lit pixel now walks up to 48 lamps where it walked eight. One beyond its reach or behind the face costs a read and a comparison; one that lights the pixel costs its map's nine taps. Eight took 9.8 to 9.9 ms of the tablet's 16.7 ms on battery, so on the full station this may cost the 60 frames a second. `--lamps <most>`, with `--dev`, holds each part to its strongest lamps, 1 to 64, so that one build measures both: `--measure-lights` alone and with `--dev --lamps 8`. The record's `lightsPerPartLimit` is the limit it ran under, and `partsMetByMore` the parts that limit kept from some of their lamps. If it costs too much, the next step is to give each region of the screen the lamps that reach it, rather than each part.

**Tests.** `MeshLightsTests`: a part met by two more than the limit takes the strongest. `LaunchOptionsTests` and `LightBenchTests`: the switch, and the record's limit.
