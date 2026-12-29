# Current screen previews

This directory contains the active player screens at `c7a5750be499171e754f780fe4317bb2b46d8039`. These are ScreenPreview software renders of the game's draw lists, with Inter substituted for Segoe UI. They are illustrative. The design documents remain authoritative. Native Direct3D 12 rendering, display gamma and font wrapping can differ.

| Screen | Phone | Tablet | Desktop |
|---|---|---|---|
| Arrival, docked before bringing the station up | [Phone](Arrival/phone.png) | [Tablet](Arrival/tablet.png) | [Desktop](Arrival/desktop.png) |
| Outpost, Cradle at the first week's start | [Phone](Outpost/phone.png) | [Tablet](Outpost/tablet.png) | [Desktop](Outpost/desktop.png) |
| System Map, Hollin's home group | [Phone](SystemMap/phone.png) | [Tablet](SystemMap/tablet.png) | [Desktop](SystemMap/desktop.png) |

The System Map also has a [wider desktop view](SystemMap/wide-desktop.png) and the [ready survey recommendation](SystemMap/survey-desktop.png). Review flight opens the destination sheet. Dispatch requires Send.

## Reproduce the screens

Use the driver and renderer described in [ScreenPreview](../../Tools/ScreenPreview/README.md). Render the resulting JSON with Render.py. The images here retain their full viewport resolution.

| Files | Scenario | Actions after launch |
|---|---|---|
| Arrival | arrival | wait:124000, 2.3 s after the film's last cut |
| Outpost | system-run | No additional actions, Day 1 at 19:01 |
| SystemMap phone, tablet, desktop | system-run | advance:805, hint, tap:System map, settle, Day 2 at 08:26 |
| SystemMap wide-desktop | system-run | The same, then six zoom-out presses and settle |
| SystemMap survey-desktop | system-run-ships | tap:System map, settle, tap:Review flight, settle, tap:Send, advance:225, settle, tap:System map, settle, Day 1 at 23:21 |

The map uses the opening camera at 64 degrees. The survey example explicitly sends the first flight to Veil before waiting for its report and the onward recommendation for Marrow. It follows the live simulation.

| Size | Pixels | Display density |
|---|---|---|
| Phone | 780 × 1688 | 70 mm wide |
| Tablet | 2560 × 1706 | 274 mm wide |
| Desktop | 3200 × 2000 | 192 dpi at 200% |

The System Map images were rendered for the redesign at a8023e2. Its drawing code is identical at the revision above. Arrival and Outpost were regenerated at that revision. Outpost and every System Map image were regenerated again for C-38, with the top bar's gear (D332). Arrival was rendered again for C-44, whose film cuts to this frame and brings its control up later (D351), with the charter's line over the control (D352). All eleven were rendered again on 27 December 2026 for the sky's band of starlight (D441), and reduced to 256 colours. The five of the System Map were rendered again on 29 December 2026 for its new look (D460). Local rendering used a font path override, tiled sky evaluation and accelerated noise verified against the Python implementation.

## Historical artwork

The earlier concepts, comparisons, model renders and their generators are available in the [previous directory in Git](https://github.com/Zwaliebaba/VectorZero/tree/c7a5750be499171e754f780fe4317bb2b46d8039/Design/Mockups). Older retired Desk and tutorial mockups are recorded at [78e941f](https://github.com/Zwaliebaba/VectorZero/tree/78e941f/Design/Mockups). Historical review documents retain their original citations. Links in the current design documents point to the recorded revision where needed.

Keep current screen views here. Put temporary comparisons and model approval renders outside this directory. Replace a screen's image when its presentation changes.

C-44's storyboard of the arrival, its before-and-after comparisons and the frames of the pull-back it set aside (ADR-073) are such pictures: they went to the owner with the pull request and are not in the tree. Any moment of the film is made again with the arrival scenario's `wait:N` and `dump:`.
