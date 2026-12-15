# The map's sky behind the station (C-22)

The base screen with the system map's sky behind its station (D307, ADR-052's amendment of 15 December). The stars are laid on the station camera by direction, so they would move as a real sky does when the camera moves, and the screen never drags them along. A drag turns the station and not the camera, so under a drag they stay where they are, with Hollin, the limb and the light. They are dimmed while the lit limb, Hollin and the station fill the view (D193): the phone, mostly limb, draws them at 0.34 of the map's brightness, the tablet at 0.57 and the desktop at 0.48.

These are pictures of the screen preview's software render of the draw list (`Tools/ScreenPreview`): the sky is `Render.py`'s numpy mirror of `BackdropPS.hlsl`, the station its rasterizer's, and the type is Inter standing in for Segoe UI. They are not GPU captures.

| Picture | Scenario | Size class | Rendered at |
|---|---|---|---|
| `base-start-phone.png` | `base-start`: the base view alone over its fixture at D94's start | phone | 780 × 1688 |
| `base-start-tablet.png` | the same | tablet | 2560 × 1706 |
| `base-start-desktop.png` | the same | desktop | 3200 × 2000 |
| `base-turned-tablet.png` | the same, the station dragged 600 px and held (`t-base-turned`): the station turned, the sky's every pixel as at rest | tablet | 2560 × 1706 |

The desktop and tablet pictures are scaled to half size. The phone picture is at full size.
