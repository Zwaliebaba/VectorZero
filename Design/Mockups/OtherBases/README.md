# The other bases and the handoff from the map (C-20)

ADR-050's and ADR-047's amendments of 15 December 2026 record these. They show:
- an outpost on Veil and the colony at Marrow, each over its own body;
- a base while its settler founds;
- a grown Cradle before and after the horizon was put on Cradle's start line;
- the handoff from the map to the station, as a strip of frames.

These are pictures of the screen preview's software render of the draw list (`Tools/ScreenPreview`), not GPU captures. Every picture is scaled to half size. The strip is scaled to a quarter and was shot on main with C-27's far discs.

| Picture | What | Shot | Size class |
|---|---|---|---|
| `veil-tablet.png` | An outpost on Veil: one collar, since an outpost has two sites fewer (D314); Veil's rust with its air's rim; 200 km up, its horizon 22.2° below the level | `t-base-veil` | tablet |
| `veil-desktop.png` | The same | `d-base-veil` | desktop |
| `marrow-tablet.png` | The colony at Marrow: Marrow's ash, no air; its horizon 31.0° below the level | `t-base-marrow` | tablet |
| `marrow-desktop.png` | The same | `d-base-marrow` | desktop |
| `founding-tablet.png` | Veil while its settler founds: the station dark, Command 1 alone with its callout, the rail, and "Founding · ends Day 2 09:00"; nothing to order | `t-base-founding` | tablet |
| `founding-desktop.png` | The same | `d-base-founding` | desktop |
| `cradle-command4-tablet-before.png` | Cradle at Command 4 (its stats at Command 4: 3 of 9 sites, 9 staff housed), eight collars, at the old pitch (16.53°): horizon at y 1,447 | `t-base-command4`, the new rule switched off | tablet |
| `cradle-command4-tablet-after.png` | The same on Cradle's start line (15.18°): horizon at y 1,549 | `t-base-command4` | tablet |
| `handoff-strip-tablet.png` | The handoff onto Cradle, 100, 200, 250, 290, 350, 440, 550 and 700 ms after "View base ↗" (`HANDOFF_MILLISECONDS`, 700): the map's leg to 250 ms, which ends on the disc at the speed the approach starts at, then the station's camera from that view to its rest, the limb held on the rest's horizon line and the station coming into view down the rest camera's line of sight | `t-handoff-*` | tablet |

The Veil, Marrow and founding scenarios are the start's fixture renamed and given that body's radius. They are not runs of the rules, so their stats and rail are the fixture's.
