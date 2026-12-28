# ADR-080 — The star casts shadows

Status: accepted for its design, 16 December 2026; its cost figures are open until the owner's measure. It records C-33, built from D321 (`Design/Game/Station.md`): every solid part and ship shades what lies behind it from the star, with the edge Valen's disc gives. Its cost figures are **to be measured by the owner**, on the ARM64 tablet and the RTX 4070 desktop, with `--measure-lights` as section 7 of `Tools/StationModels/README.md` says; CI's runner has no real GPU, so none are given here but in the last section, the tablet's on battery. It is a record of its own rather than an amendment of ADR-078, since the star's map is a second shadow system beside the lamps', with its own view, filter and remake rule; ADR-078's amendment of the same day records where the two differ.

## Context

ADR-078 gave the lamps' lights their shadows and left the star's out (D319's step), naming the way in: one orthographic view over the station's bounds, in the station's space. D321 asks for it now. The star is Valen, seen from Cradle as a disc 0.062 degrees across, so a shadow's edge widens by tan(0.062°) = 1.0821 mm for every metre between caster and receiver: near-hard on the station, where most casters are metres from what they shade. The planet's shadow, Hollin's eclipse of the station, has no code yet and stays out.

## Decision

**One view from the star, in the station's space.** `NeuronClient/MeshStarShadow.h` makes the view: its axes from the star's direction in the station's own space (`MeshStarInStation`, the station's turn undone), the helper axis +Y unless the star is within 26 degrees of it, then +X; fitted to the corners of the boxes of every solid part that stands still, a metre wider each way; depth 0 at the face nearest the star. The map is 2,048 x 2,048 of `D16_UNORM`, 8,388,608 bytes, drawn by `Shader/MeshStarShadowVS.hlsl` with no pixel shader and depth clipping off, so a caster beyond the fit's ends still writes its depth, clamped. The fit holds every solid at both heights the station takes (`LightBenchTests`, `StarShadowTests`).

**What casts.** Every part but the glow: the hull, the panels, the truss, the glass and the lamps' faces. A lamp's face is the fixture's matter, solid as a hull, and its light comes from the lamp's own point light, which ADR-078 places at the face; letting the star through it would leave a hole in the shadow where the lamp is. The glow, the Shield's field, is light added with no matter, so it neither casts nor is shaded. A part that moves (`MESH_INSTANCE_MOVES`) is drawn into the map, so the seat's ship and the ships coming and going cast; it does not stretch the fit, so a ship beyond the station's bounds casts nothing on it until it is inside them.

**What it shades.** The star's term in `MeshPS.hlsl` alone: the ambient, the ground's fill and the lamps' lights are as they were. A face that looks away from the star already has no star term, and keeps exactly its darkness: the map is read only where `starFacing` is above 0, so nothing is darkened twice.

**Its edge, by the disc.** PCSS on the C-30 floor. `StarShadow` moves the point out along its face's normal by 1.5 of the map's larger texel and takes 0.05 m off its depth; then:
1. a blocker search: nine depths on a 3 x 3 grid spread across the widest penumbra the point could have, half of its depth's distance x 1.0821 mm a metre, never closer than a texel apart; the casters among them are those nearer the star than the point;
2. the penumbra: the casters' mean distance to the point, in metres, times 1.0821 mm a metre, half each side;
3. the filter: a (2n + 1)^2 grid of `SampleCmpLevelZero` comparisons, each itself the hardware's 2 x 2 filtered compare, spread over the half-width but never less than a texel either side, with n = ceil of the half-width in texels, from 1 to 3.
At n = 1 it is the lamps' 3 x 3 PCF, the floor; the edge is never softer than the disc gives where the disc is wider than the floor, and never sharper than the floor. With no caster in the search, or outside the map, the point sees the whole star. The cost per pixel that faces the star: 9 point loads and 9 to 49 filtered compares, 9 where the disc is under a texel, which is almost everywhere (below).

**When it is made.** The map is kept by its key (`MeshStarShadowKey`): the star's direction in the station's space and every solid instance's part, place and moving flag. The camera is in no key.
- **At rest, nothing:** the key is the same every frame (`BaseViewTests.TheStarsMapIsMadeAgainByADragAndNotByTheGlideToTheDockOrAFrameAtRest`).
- **The glide to the Dock, nothing:** it moves the camera alone, and the star is taken from the rest camera (`BaseScreen.cpp`, `worldLight = rest.WorldToward(light)`), which the glide leaves; the same test holds the key halfway and at the Dock. The approach from the map, which also moves the camera alone from the rest camera, is the same by the same line.
- **A drag, every frame:** it turns the station under the star, so the star's direction in the station's space changes on each frame of it (the same test, two steps).
- **The ease of the frame as ships come and go:** with the station's place in the map's world (`StationFrame`), as the game has it, the star is the world's and the ease changes nothing; without it, as in the fixtures and the preview, the star is set against the rest camera, whose pitch the ease changes, so the map is made on each frame of the ease. Either way the ship that comes or goes moves, and is the cause below.
- **A ship that moves, every frame:** its place is in the key. While any ship moves at the station the map is made on every frame, at the cost of one drag frame's remake.
- **A layout change, once:** a part built, grown or lost changes the instances.

**The root signature.** The lit pass gains the map's table, t8, and 20 root constants at b3: the world to the map's rows, its texels' width in metres along u and v, its depth's range, and 1 when there is a map. With ADR-079's layout (the images' table in space 1, the looks at t0 space 2, nine static samplers in space 1) it is 50 DWORDs of 64, asserted in `MeshPipeline.cpp`, and the pixel stage's samplers stay 10 of resource binding tier 1's 16, the star's map reusing the shadows' comparison sampler, s0. The shader-visible heap gains one view, `HEAP_STAR`. A fifth timestamp times the star's pass apart.

**Every renderer.** The game; the preview, whose `Render.py` makes the map on the processor from the same table, places and fit (`StarView`, `StarMap`, a rasterizer that keeps the nearest of both sides) and reads it by the shader's rule (`StarVisibility`), held to `MeshStarVisibility` by `Tools/ScreenPreview/StarParity.py`; and `Tools/StationModels/Render.py`, whose sun has the disc's angle, 0.062 degrees, so Cycles softens the edges by the same physics.

## The figures

Measured on Linux, from the committed files and the game's own code, 16 December 2026:
- **The texel.** The home station at Command 1, 137 m to its top: 0.031 x 0.068 m with the star from the side, 0.054 x 0.075 m with the measure's star, 0.035 x 0.057 m with the star high; depth 96 to 154 m. The full station with the Dock full, 652 m: 0.138 x 0.332 m, 0.192 x 0.378 m and 0.215 x 0.206 m; depth 317 to 769 m.
- **The disc against the texel.** The penumbra reaches a texel of 0.19 m only 175 m behind its caster, and 0.38 m at 350 m. On the home station the disc is under a texel everywhere but the longest shadows; on the full station it is under a texel almost everywhere, so the edge is the 3 x 3 floor, two texels of filter, some 0.4 to 0.8 m wide at full height: softer than the physics there, by the map's size. One map is enough at the home station's size; at the full station's, the edges are coarse at the Dock's close view. **Proposed, not chosen:** a map of 4,096 x 4,096, 32 MiB, halves the texel to 0.10 x 0.19 m at full height with no other change; or two maps fixed in the station's space, one over the core's 150 m and one over the whole. Cascades that follow the camera, the usual kind, would put the camera in the key and make every glide remake them, against D321's rule. Which, if either, is for the owner's pictures and figures.
- **The edge.** On a known case, a caster's edge over a floor 100, 200 and 300 m below with a centimetre texel, the share of the star rises from 10 to 90 per cent over 0.104, 0.212 and 0.321 m, against the disc's 0.108, 0.216 and 0.325 m (`StarShadowTests`). A caster 1 m above its floor has the floor's edge, 0.012 to 0.03 m at that texel. A floor lit 8 degrees from its plane does not shadow itself.
- **The preview against the shader.** `StarParity.py`: the view's rows agree within 7.5e-9 and its depth within 2.1e-7 m; over 600 points on a known map, 21 of them in a penumbra, the share of the star differs by at most 0.00002.
- **The memory.** 8,388,608 bytes for the map before Direct3D's alignment, which the measure reports, added to the shadows' bytes beside ADR-078's array.
- **The pictures.** `Tools/StationModels/Render.py` with the disc: at the pictures' scales its penumbra is under a pixel, so at most 174 pixels of a picture change by more than 8 of 255 against a hard sun; the preview's base screens gain the station's own shadows.

**To be measured by the owner**, on the tablet and the desktop, three runs each, from `--measure-lights`' `starShadow`:
- the frame at rest: the star's pass's GPU time, which should be none, and the lit pass's, against ADR-078's figure without the star's map;
- a drag of 120 frames, 0.01 radians a frame: the remake's GPU time, the frame's GPU time and the lit pass's, each as median and 95th percentile; the remake is also the cost of every frame a ship moves at the station;
- the map's GPU memory as Direct3D allocates it.

## What it forecloses

- **One map over the station.** Its texel is set by the station's size, not the camera's distance: coarse at the Dock's close view of the full station (above).
- **Hollin's shadow.** The planet's eclipse of the station is not drawn: with it the station would go dark for part of an orbit, which is a design question of its own.
- **A ship beyond the station's bounds casts no star shadow on it,** since moving parts do not stretch the fit; and nothing beyond the bounds is shaded.
- **The lamps' lights still cast no shadow of a moving part** (ADR-078); only the star's does.

## Done

- `NeuronClient/MeshStarShadow.h`, `.cpp`: the disc, the texel's offset, the bias, the kernel's limit and the fit's margin; `MeshStarView`, `MeshStarInStation`, `MeshStarShadowView`, `MeshStarShadowKey`, `MeshStarPenumbraMeters`, `MeshStarMap` and `MeshStarVisibility`, the shader's rule, all without Windows.
- `MeshPipeline`: the map, its view, its pipeline and its key; the star's table and constants in the lit pass's root signature; a fifth timestamp; the map's memory in the shadows' bytes. `Shader/MeshStarShadowVS.hlsl`; `Shader/MeshPS.hlsl`'s `StarShadow`. `Renderer` passes the figures through.
- `GameApp`: `LightBench`'s drag and the `starShadow` section of `--measure-lights`; the client fills the readings.
- Tests: `StarShadowTests` (the fit, the key, the moving parts, the penumbra against the distance, the floor, no grazing acne); `LightBenchTests` (the fit at both heights, the texels, the drag phase); `BaseViewTests` (the remake rules above).
- `Tools/ScreenPreview`: `Render.py`'s star map and its reading; `Driver`'s table carries each part's box and its pass its parts' moving flags; `Driver --star-parity` and `StarParity.py`; the station's shots taken again. `Tools/StationModels/Render.py`: the sun's disc, and the pictures rendered again.

## Measured, 28 December 2026: the tablet, on battery (C-12)

On the ARM64 tablet: Snapdragon X (X1P64100), Adreno X1-85, driver 31.0.137.0, 2,880 x 1,920 at 60 Hz, one sample a pixel, Release|ARM64 built from commit `c8464409`. **It ran on battery, at 68 to 70 per cent, on Windows' Balanced power plan,** by the owner's choice, and not plugged in at Best performance as the run sheet asks (`Design/Playtests/C12-RunSheet.md`, section 0). `starShadow` of `--measure-lights`, six runs, over the full station with the Dock full. A range is the least and the most of six runs' own figures, in two sets of three some nine minutes apart.

| GPU time, ms | Median | 95th percentile |
|---|---|---|
| The star's pass at rest | 0.0003 | 0.0003 |
| The star's map made again, in a drag | 0.518 to 0.522 | 0.661 to 0.663 |
| The frame in a drag | 8.64 to 8.73 | 11.04 to 11.16 |
| The lit pass in a drag | 7.50 to 7.58 | 9.61 to 9.72 |

- **The map's GPU memory** as Direct3D allocates it: 8,585,216 bytes. Its texel at this station was 0.151 x 0.297 m, over a depth of 398.4 m.
- **At rest nothing is made,** as D321 asks: 0.0003 ms is what the timestamps give for an empty pass.
- **The lit pass at rest** is ADR-078's, 9.81 to 9.94 ms. There is no figure without the star's map to set beside it, since no build draws without it.

**The choice of map is still the owner's:** the 2,048 x 2,048 kept, one of 4,096 x 4,096, or two. Only the first was measured. **Still open:** the same on the tablet plugged in at Best performance, and on the RTX 4070 desktop.
