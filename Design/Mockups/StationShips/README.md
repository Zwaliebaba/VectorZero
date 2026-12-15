# The ships at the station (C-18)

The base's ships waiting at the station as their own hulls, at true scale (D302, `Design/3DPlan.md` section 4), and the camera at the Dock once the Ships panel is open. ADR-047's amendment of 15 December 2026, "the ships at the station", records the choices and their figures.

These are pictures of the screen preview's software render of the draw list (`Tools/ScreenPreview`), in the Outpost style. The station and the hulls are drawn from the baked table by `Render.py`'s rasterizer, which mirrors `MeshVS.hlsl` and `MeshPS.hlsl` with one sample a pixel, and the type is Inter standing in for Segoe UI. They are not GPU captures. The scenarios add a Dock of 2 to the first week on a free site, and the ships, to the fixture's snapshot.

| Picture | Scenario | Size class | Rendered at |
|---|---|---|---|
| `rest-tablet.png` | `base-dock` before the glide: a survey ship and a guard ship at a Dock of 2, a settler and the trader's ship along Command's lock, the seat's ship at the lock, at rest | tablet | 2560 × 1706 |
| `dock-phone.png` | the same, the Ships panel open and the glide ended: the camera at the Dock | phone | 780 × 1688 |
| `dock-tablet.png` | the same | tablet | 2560 × 1706 |
| `dock-desktop.png` | the same | desktop | 3200 × 2000 |
| `survey-tablet.png` | `base-dock-survey`: the survey ship alone, at the first arm, at the Dock | tablet | 2560 × 1706 |
| `settler-tablet.png` | `base-dock-settler`: the settler alone | tablet | 2560 × 1706 |
| `guard-tablet.png` | `base-dock-guard`: the guard ship alone | tablet | 2560 × 1706 |
| `freighter-tablet.png` | `base-dock-freighter`: the freighter alone | tablet | 2560 × 1706 |
| `depart-tablet.png` | `base-depart`: the freighter 2 s into leaving, its back-off done, 56 m clear of its arm | tablet | 2560 × 1706 |

The desktop and tablet pictures are scaled to half size. The phone picture is at full size.
