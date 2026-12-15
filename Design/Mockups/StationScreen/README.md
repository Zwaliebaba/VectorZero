# The station on the base screen (C-16)

The base screen with the base drawn as its station (D296, D303), for the owner's look at the framing and the callouts. The desktop labels every mark; a tablet and a phone draw the marks with their level badges and no labels, and show a selected mark's label (D304). The limb is drawn from the orbit's geometry (D193, ADR-041's amendment).

These are pictures of the screen preview's software render of the draw list (`Tools/ScreenPreview`). The station is drawn from the baked table by `Render.py`'s rasterizer, which mirrors `MeshVS.hlsl` and `MeshPS.hlsl` with one sample a pixel; the body is the numpy mirror of `PlanetPS.hlsl`, and the type is Inter standing in for Segoe UI. They are not GPU captures.

| Picture | Scenario | Size class | Rendered at |
|---|---|---|---|
| `outpost-phone.png` | `system-run`: the first week a minute in, on the Outpost tab, as the game opens | phone | 780 × 1688 |
| `outpost-tablet.png` | the same | tablet | 2560 × 1706 |
| `outpost-desktop.png` | the same | desktop | 3200 × 2000 |
| `outpost-tablet-selected.png` | the same, Command's mark tapped: its sheet open and its label shown (D304) | tablet | 2560 × 1706 |
| `outpost-tablet-selected-before.png` | the same before D311 (C-24): the sheet between the stats and the rail, and the station a sliver beside it. In `outpost-tablet-selected.png` the sheet takes the Operations rail's place and the station keeps its size | tablet | 2560 × 1706 |
| `base-start-phone.png` | `base-start`: the base view alone over its fixture at D94's start | phone | 780 × 1688 |
| `base-start-tablet.png` | the same | tablet | 2560 × 1706 |
| `base-start-desktop.png` | the same | desktop | 3200 × 2000 |

The desktop and tablet pictures are scaled to half size. The phone pictures are at full size.
