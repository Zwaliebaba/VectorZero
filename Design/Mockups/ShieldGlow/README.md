# The Shield as its field's glow (C-21)

The developer bench (`--dev --station`) with Shield 5 drawn round the full station (D305), for the owner's look at the glow at rest, at a strike, and with four samples a pixel.

These are pictures of the screen preview's software render of the draw list (`Tools/ScreenPreview`), scenario `station-spike` at the desktop size, 3200 × 2000. The solids are drawn by `Render.py`'s mirror of `MeshVS.hlsl` and `MeshPS.hlsl`, and the glow by its mirror of `MeshGlowPS.hlsl`, the same arithmetic in numpy. They are not GPU captures: the frame's 8 bits, the chance rounding and the depth test are mirrored, and the GPU's own sample pattern is not.

| Picture | What it shows | Actions |
|---|---|---|
| `BenchReadout.png` | the whole view at half size, with the readout's line "Redraw: 15 frames a second, the Shield's drift" (D306) | `key:1 wait:2000 settle key:5 wait:30000`, then twenty `wait:66` |
| `BenchAtRest.png` | the station and its Shield at rest, lit, the plasma drifted 31 s; cut to the capsule at full size | the same |
| `BenchStrike200ms.png` | 0.2 s after a strike on the camera's side, at Dock level: the light runs along the field's line | the same, then `key:6 wait:200` |
| `BenchStrike600ms.png` | the same strike at 0.6 s: longer along the line and fading; it is gone at 1 s | the same, then `key:6 wait:600` |
| `BenchAtRestMsaa4x.png` | as `BenchAtRest.png`, with `station-spike-msaa` and `SCREEN_PREVIEW_MSAA=4`: four samples a pixel, resolved as `MeshResolvePS.hlsl` does, the glow added through the resolve | the same |

The glow is meant to be almost unseen at rest: face on it is about 2.5 of the frame's 255 steps, and about five times that at its rim. On a dim screen it may not be seen at all, which is what D305 asks.
