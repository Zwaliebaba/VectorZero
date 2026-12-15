# The station's states (C-17)

The station on the base screen in each state of 3DPlan section 3, read through light rather than colour alone (D207, D193): a free collar empty and dashed; a planned module's collar outlined; a module in build in its frame; an operational deck lit; a works whose output is lost with its lights out and its mark edged in `warning`; a siege's raiders standing off with their fire on the Shield's glow; a recovering base at a fraction of its light. The free and operational states are the `base-start` and `base-week1` pictures of `../StationScreen/` and `../StationSky/`. ADR-047's amendment of 15 December 2026 records the choices.

These are pictures of the screen preview's software render of the draw list (`Tools/ScreenPreview`), drawn in the Outpost style with the family marks (D209). The station is drawn from the baked table by `Render.py`'s rasterizer, which mirrors `MeshVS.hlsl` and `MeshPS.hlsl` with one sample a pixel, and the type is Inter standing in for Segoe UI. They are not GPU captures.

| Picture | Scenario | Size class | Rendered at |
|---|---|---|---|
| `building-phone.png` | `base-building`: the first week, a Shipyard queued on site 3 and under way: it rises dark in its build frame, the progress ring on its mark | phone | 780 × 1688 |
| `building-tablet.png` | the same | tablet | 2560 × 1706 |
| `building-desktop.png` | the same | desktop | 3200 × 2000 |
| `planned-phone.png` | `base-planned`: the same, with a Habitat queued behind it on site 4: its collar outlined, its place pill on the mark | phone | 780 × 1688 |
| `planned-tablet.png` | the same | tablet | 2560 × 1706 |
| `planned-desktop.png` | the same | desktop | 3200 × 2000 |
| `lost-phone.png` | `base-lost`: the first week with the materials store full: the Mine's lights out, its mark edged in `warning` | phone | 780 × 1688 |
| `lost-tablet.png` | the same | tablet | 2560 × 1706 |
| `lost-desktop.png` | the same | desktop | 3200 × 2000 |
| `siege-phone.png` | `base-siege`: the first week with a Shield of 2 and a siege standing: three raiders 3 km off at true scale, a strike on the Shield's glow | phone | 780 × 1688 |
| `siege-tablet.png` | the same | tablet | 2560 × 1706 |
| `siege-desktop.png` | the same | desktop | 3200 × 2000 |
| `recovering-phone.png` | `base-recovering`: the first week two days before output returns from a sack: the lamps at a quarter (D284) | phone | 780 × 1688 |
| `recovering-tablet.png` | the same | tablet | 2560 × 1706 |
| `recovering-desktop.png` | the same | desktop | 3200 × 2000 |

The siege and recovery pictures carry their cards in "Next news", worded as `RaidRailItems` words them from the feed; the base fixture has no feed, so the preview adds the cards itself. A siege's answers come from the seat's Briefing, which the fixture does not hold either, so the rail's heading reads ALL CLEAR where the game would ask for a decision.

The desktop and tablet pictures are scaled to half size. The phone pictures are at full size.
