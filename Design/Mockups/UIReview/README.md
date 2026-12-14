# UI review, before and after (9 December 2026)

The Outpost tab before and after the UI review (`Design/UIImprovementReview.md`, ADR-047, D206, D207, D208, D209 and D210).

These are pictures of the screen preview's software render of the draw list (`Tools/ScreenPreview`). The planet is the numpy mirror of `PlanetPS.hlsl`, and the type is Inter standing in for Segoe UI. They are not GPU captures. Each "before" is the commit before the review, and each "after" is the branch's head. Both were rendered from the same fixture at the same moment of the run.

| Picture | Fixture | Size class | Rendered at |
|---|---|---|---|
| `outpost-desktop-*` | the first week, on the Outpost tab | desktop | 3200 × 2000 |
| `outpost-tablet-*` | the same | tablet | 2560 × 1706 |
| `outpost-phone-*` | the same | phone | 780 × 1688 |
| `outpost-ships-desktop-*` | the first week with a Shipyard and a survey ship docked | desktop | 3200 × 2000 |
| `outpost-tablet-stats-clear.png` | the first week, on the Outpost tab, after section 4's item 2: the body clears the stats | tablet | 2560 × 1706 |

The desktop and tablet pictures are scaled to 1600 pixels wide. The phone pictures are at full size.
