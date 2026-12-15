# The station's frame at rest, before and after its fix (C-18)

As C-18 first shipped, the camera at rest framed the Dock's places, Command's two berths among them, each sized for a 120 m hull, even with no ship and no Dock. A Command 1 station stood small and low in its area, with the limb out of view, on every size class and on both the developer's view and the Outpost tab. The fix frames the station and the ships waiting at it, and no more: a station with no ship is framed as C-19 framed it, which `AtRestAStationWithNoShipIsFramedAsBeforeItHadShips` pins to C-19's numbers. ADR-047's amendment of 15 December 2026, "the ships at the station", records it.

These are pictures of the screen preview's software render of the draw list (`Tools/ScreenPreview`), not GPU captures. "Before" is main at 7485059, with C-18 merged; "after" is the fix, on main with C-24 and C-25 (linear light) merged; `system-outpost-tablet-after` and `base-start-desktop-after` are shot on C-26's frame too.

| Picture | What | Size class | Rendered at |
|---|---|---|---|
| `base-start-phone-before.png` | `base-start` on main at 7485059, after C-18 | phone | 780 × 1688 |
| `base-start-tablet-before.png` | `base-start` on main at 7485059, after C-18 | tablet | 2560 × 1706 |
| `base-start-desktop-before.png` | `base-start` on main at 7485059, after C-18 | desktop | 3200 × 2000 |
| `system-outpost-tablet-before.png` | `system-run` on the Outpost tab, on main at 7485059 | tablet | 2560 × 1706 |
| `dock-rest-tablet-before.png` | `base-dock` at rest, its ships framed with the station, on main at 7485059 | tablet | 2560 × 1706 |
| `base-start-phone-after.png` | `base-start` with the fix | phone | 780 × 1688 |
| `base-start-tablet-after.png` | `base-start` with the fix | tablet | 2560 × 1706 |
| `base-start-desktop-after.png` | `base-start` with the fix | desktop | 3200 × 2000 |
| `system-outpost-tablet-after.png` | `system-run` on the Outpost tab, with the fix | tablet | 2560 × 1706 |
| `dock-rest-tablet-after.png` | `base-dock` at rest, its ships framed with the station, with the fix | tablet | 2560 × 1706 |

The desktop and tablet pictures are scaled to half size. The phone pictures are at full size.
