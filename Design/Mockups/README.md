# Mockups

Pictures that set or record a direction for the game's look. They are illustrative, not a specification: where they differ from the design documents, the documents are right.

| Folder or file | What it is | Decided by |
|---|---|---|
| `D200/` | The approved mockups of the 3D system view: the full system, Hollin with Marrow, Hollin's group, and the group on a phone. The system map's art target (D223). | D200, D223 |
| `UIReview/` | The outpost before and after the UI review's design system, and the tablet's body clear of the stats. | D206, D207, D208, D209 and D210, ADR-047 |
| `Overhaul/` | The far colony's planet screen in stage B, drawn as last reported, with the governor's plan. | D104 |
| `Station/` | The station in 3D and its ships, rendered from the Blender scripts of `Tools/StationModels/`: the whole station dark and lit, on a phone, each family, the Shield, the hulls, and ships at the Dock. | D296, D297, D302 |
| `StationSky/` | The base screen with the system map's sky behind its station, at three sizes and turned by a drag; software previews. | D307 |
| `StationStates/` | The station's states on the base screen: planned, building, output lost, under siege and recovering, at three sizes; software previews. | ADR-047 |
| `StationShips/` | The ships at the station's Dock as their own hulls at true scale, at rest and at the Dock, each hull alone, and one leaving; software previews. | D302, ADR-047 |
| `RestFrame/` | The station's frame at rest before and after the fix to C-18's framing: base-start at three sizes, the Outpost tab, and a Dock with ships; software previews. | ADR-047 |
| `OtherBases/` | Veil's outpost and Marrow's colony over their own bodies, a base while its settler founds, a grown Cradle before and after the horizon's line, and the handoff from the map as a strip of frames; software previews. | ADR-047, ADR-050 |
| `BaseFrame/` | The base screen before and after its frame from the owner's review, on the three size classes; software previews. | D313 |
| `VECTOR_ZERO Command Console.webp` | The owner's original reference image for the look. | D49 |

## Removed on 10 December 2026

These showed screens that are retired or superseded. They are in git at `78e941f`: `git show 78e941f:<path>` or `git checkout 78e941f -- <path>`. Documents written before the removal still cite their paths.

| Path | What it showed | Why it went |
|---|---|---|
| Redesign/ | The Ruler's Desk: Briefing, Regions, Standing orders, Coming up, the map, the drill (`Interface.md` 16) | The Desk was retired by SA.9 (D117) |
| Tutorial/ | The Arden tutorial's chapters, and the drill's steps (`Tutorial.md`) | The tutorial is on hold (D87), and the drill went with the Desk |
| Previews/ | Software previews of the flat 2D map (S5.4) | The 2D map went with the Desk; the 3D view replaced it (D200) |
| CommandDashboard/ | D64's three-pane Briefing concepts | Retired with the Desk |
| D201/ | The outpost's cues before the UI review | Superseded by `UIReview/` (ADR-047); D201's decisions stand |
| D200/slice4/ | Captures of the 3D view with its framing menu | The framing menu is removed (D219) |
| `Overhaul/` base, site sheet, outpost and system map | The overhaul's first mockups | Superseded by D200, D201 and the UI review |
