# Vector:Zero: the base as a station in 3D, the plan

**Archived on 18 December 2026 (D335).** The plan's build is done but for the owner's runs on the devices, `Plan.md`'s C-12. Its rules are live in [Game/Station.md](../Game/Station.md), which holds sections 2 to 7 and 9 whole under their numbers; what stays here is the brief, section 1 and the order of work, section 8, as they were. No rule is read from this page.

**Status.** Written by the leader on 15 December 2026 from the owner's brief of that day. The owner ruled on it the same day, and four decisions stand on this page: D296, D297, D298 and D299, in section 2. D302 approves the shapes' direction and the ships' scale, in sections 4 and 9; D303 places a module by its family, in section 3, and starts C-16 before the device figures, in section 8; D330 makes the arrival a film of about two minutes, in section 5. The rest is the leader's design, which the owner approves from renders and on the device. Section 9 holds what is still open.

**The owner's brief.** The home base is today a 2D planet with boxes. It becomes a station like the reference picture: a tall dark spire in space. The player arrives in a small ship, finds it dark, and switches it on. The modules of today are then built on it. Ships that are built are seen as 3D ships, waiting to be sent. The solar system and the game's logic do not change.

**The reference picture** is a screenshot of another game's station. It sets the mood: a vertical stack of sections, backlit, dark, with fine antennae. The station drawn here is our own shape. Nothing of the picture's model is copied.

## 1. What stands in the way

Four facts shape this plan. Each was read from the tree.

1. **The renderer cannot draw a solid.** It has no depth buffer and no triangle mesh: every pipeline draws quads, and a planet is a sphere worked out in the pixel shader (`Renderer.cpp`, ADR-041, ADR-045). The game holds no asset at all besides the glyph atlas. A station needs a new pipeline, and it is the first engineering decision.
2. **The base screen is a diagram that works.** Ten fixed sites, marks shaped by family, labels, targets of 9 mm, and a form for the phone (ADR-047, D209). A solid hides its far side and overlaps itself. The station must keep every site in sight and in reach without turning it.
3. **A station was not where the design put the base.** Cradle is an ice moon and "the colony lives under domes" (D194). A Mine and an Ice works do not sit on a spire in orbit, and D193 holds every picture to the right physics. D296 answers it.
4. **The first sitting is what G0 measures.** An arrival and a switch come before the first build, inside the thirty minutes D50 and D184 laid out.

## 2 to 7, and 9

In [Game/Station.md](../Game/Station.md), under the same numbers.

## 8. The order of work

Each step is an item of band C in `Plan.md`, and one pull request unless it says otherwise. **Decided (D303):** C-16 starts while the owner measures C-14 on the devices; if the figures are too dear, the texture fallback of section 9 goes under C-16's screen in a follow-up.

| Item | Step | Done when |
|---|---|---|
| C-14 | **The spike.** A depth buffer, one lit pipeline, the baked table's layout, and one dark and one lit spire of plain sections | The owner runs it on the tablet and on x64; frame time at rest and in motion is measured; the ADR is written from the figures |
| C-15 | The Blender scripts and the baker: every section, the collar, the trusses, four hulls | The owner approves the renders; the bake is the same bytes on every run; the software preview draws it |
| C-16 | The station in `BaseScreen` behind the same layout, with callouts | Every existing base test passes; three size classes previewed |
| C-17 | The states of section 3, the Shield's among them | A scenario for each state |
| C-21 | The Shield as the field's glow (D305): a pass of added light in the mesh pipeline, the capsule in place of the lattice, the drift along the field's lines and the brightening where it is struck; then the filaments' contrast and the coils of D310 | The owner approves its look; its cost is measured on x64 and on the tablet as an amendment of ADR-072 |
| C-22 | The system map's sky behind the station's views (D307): the base screen, the bench and the arrival; the stars dimmed while a lit body or the station fills the view | The camera's turn and glide move the stars and the screen does not; the base tests unchanged |
| C-18 | The four hulls at the Dock; tap to send; leaving and arriving | Send-sheet tests unchanged; a ship is told from another in silhouette |
| C-24 | On a tablet, an open sheet over the Operations rail (D311) | The station keeps its size with a sheet open; the sheet tests unchanged; the tablet previewed with a sheet open |
| C-25 | Linear light (D312): the 3D passes lit in linear terms and encoded to sRGB on output, the interface unchanged | The interface's pixels unchanged; before and after of the base screen, the arrival and the system map; the cost measured on x64 and noted for the tablet |
| C-27 | The far discs in linear light (D312): the planets' and Hollin's palettes re-authored so the disc shader lights them in linear terms, and the map's art checks re-baselined | Before and after of the system map and the arrival for the owner's look; the art checks pass on their new baselines |
| C-19 | The arrival and the switch; the first hint after it | The run's first save is byte for byte today's; G0Report reads the first sitting as before |
| C-20 | The handoff from the map, and the other bases | The map's tests; Veil and Marrow previewed |
| C-23 | One base screen and no bench (D308): the old screen and its fallback removed, `--station` and `--station-msaa` and the bench removed, the station's pass time in `--frame-log`'s line | The game starts on the station; a table that cannot be read stops the launch with a message; ADR-072 says how a device is measured now |
| C-12 | The owner's runs, once, on this build | The owner's pass; then C-13, the cut |

D303's second half, C-16 begun before the device figures, is spent: C-16 is done.
