# ADR-102 — The ground on a slant, drawn once

Status: accepted for review, 29 December 2026. Built by D460, which records the owner's choice of the look. Amends ADR-047 ("the ground takes the whole screen") and ADR-072 (five more parts, and two more figures in the frame log). Its GPU cost is open until the owner's measure.

## Context

The planet surface was drawn by the close view of a body, straight down (D442). The owner chose a slant with mountains beyond the fields and a panel beside it (D460). `PlanetPS.hlsl` marches no heights: on a slant its ground is a flat sheet with painted relief. Ground with real height needs a march through a height field, and shadows need a second one. That is far too much work for every pixel of every frame on the ARM64 tablet, where a frame has 16.7 ms.

## Decision

**The camera does not move, so the ground is drawn once.** `TerrainPipeline` draws it in two passes, when it is first seen and when the camera, the seed, the fields' places or the area's size change:

1. **A map of heights,** 2,048 by 2,048 texels, over the wedge of ground the camera sees, denser near the eye.
2. **The picture,** a texel for each pixel of the area: the ground's colour as lit, how much of the pixel it covers, and how far off it is.

Both are in `TerrainBakePS.hlsl`. In every frame `TerrainPS.hlsl` lays the picture down and, from each pixel's distance, finds its place on the ground and draws the marks there: the patches, their arcs, the threads of light, and the shadow and lamplight about a building. So a mark follows the relief, and a field that is read, picked or built on draws no picture again.

**A move is not a change.** `TerrainArea` says where the picture lies and what of the screen it is drawn over. On a tall screen the ground slides up over its card and the picture stays, 35 per cent taller than the area so that the slide leaves no gap.

**One arithmetic for the shader and the screen.** `TerrainView` has no Windows in it. `TerrainPixelAt` puts a place on the screen for tags and touch, and `TerrainClip` gives the mesh pipeline the same camera, so that the buildings stand where the ground shows their field.

**The pipeline knows no game concept.** It draws sites, which are places kept level, and marks of five kinds. `GameApp/GroundSurface` gives those their meaning.

**The buildings are parts of the station's table,** numbers 28 to 32, written by `Tools/StationModels/MakeWorks.py`: `MineHead`, `MineBin`, `IceStill`, `IceTank` and `LifterFoot`. `GroundSurface` sets a bin or a tank for each level on a ring, and draws the station's build frame before the first level. A length of the ground is 600 m to the models.

**The mountains are the body's own,** from the seed its disc on the map has. They rise only outside the disc the fields lie on. Nothing about them is a fact of the game.

**It can be turned off:** `--dev --no-terrain` draws the screen without it, to measure it by.

## What was measured

| | |
|---|---|
| The least between two fields' middles over 400 grounds laid out by D391's rule, on a 70 mm phone | 9.69 mm |
| The same on the 274 mm tablet, beside the panel | 10.19 mm |
| The shaders translated and run on a CPU against the preview's own copy, over 720 by 429 pixels: the mean difference | 0.005 of 255 levels |
| The parts' triangles, `MineHead`, `MineBin`, `IceStill`, `IceTank`, `LifterFoot` | 892, 436, 1,304, 468, 1,184 |

The least a finger needs is 9 mm. On a phone the first study's slant of 56 degrees left 7.5 mm; 64 degrees from farther off is what the row above measures.

By their formats, and not measured, the map takes 16 MiB, and the picture 8 bytes a pixel: 38 MiB at 2,880 by 1,718.

**Not measured:** the GPU's time, for a frame or for the picture, on any device. The frame log has both (`Playtests/C12-RunSheet.md`, section 4). The picture is one longer frame as the surface opens, and again at each step of a window being resized.

## What it forecloses

- A ground the player turns or zooms. Each step would draw the picture again. A camera that moves needs another way to draw the ground.
- Two grounds in one frame. The renderer draws the first alone.

## Tests

- `NeuronClientTests/TerrainViewTests.cpp`: a place's pixel, the map that holds all the ground the area sees, the solids' camera against the ground's, and the draw list's batch.
- `NeuronClientTests/MeshParityTests.cpp`: the game's shaders on WARP against `Tools/ScreenPreview/Terrain.py`, and that neither other marks nor a move draws the picture again.
- `GameAppTests/GroundSurfaceTests.cpp`: the fields' distance on a phone and a tablet over 400 grounds.
- `GameAppTests/BaseViewTests.cpp`: a field acted on from its card, on both.

## Not done here

- Weather, dust or a day that passes on the ground: its star stands still.
- Models for a works that moves. It stands on its field with its lamps low until it has moved.
