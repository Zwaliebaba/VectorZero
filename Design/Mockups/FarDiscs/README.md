# The far discs in light (C-27, D312)

The far disc, which draws the system map's bodies and Hollin, is now lit in light. It is the decoded palette times the light that falls on it, as the ground under the station is lit (ADR-041, amended 15 December 2026). Each picture is a pair: `-before` is the far disc as C-25 left it, its display-space shading decoded whole, and `-after` is this change. Both render the same draw lists.

These are pictures of the screen preview's software render of the draw list (`Tools/ScreenPreview`), which mirrors `PlanetPS.hlsl` in numpy. They are not GPU captures. The full frames are at half scale; the two zooms are crops at full scale.

| Pair | Scenario and actions | What changes |
|---|---|---|
| `map-tablet`, `map-desktop` | `system-run`, `advance:805`, `hint`, `tap:System map`, `settle` | Valen stands to the side, so every body is half lit. The day side now falls off from the sub-solar limb to the terminator as the cosine does, where before it stayed full to 0.45 of the way and then faded softly. The terminator is sharp. |
| `zoom-veil` | `system-run`, `tap:System map`, `settle`, `body:Veil`, `wheel:14@149,876`, `settle` | Veil's warm limb is kept on the lit side. Its face is darker toward the terminator. Its air glows in the star's light alone, so the night limb is darker than before. |
| `zoom-hollin` | `system-run`, `tap:System map`, `settle`, `body:Hollin`, `wheel:3@1473,875`, `settle` | Hollin's bands fall off by Minnaert's law. The lit limb is no longer darkened by the old eye-tuned factor, since the sun stands square on it. |
| `arrival-tablet-3` | `arrival`, the look round to Hollin, 10.5 s in | Hollin is full, and darkens to its limb by Minnaert's law with k = 0.9, close to the approved profile. |

**A face in full sun keeps its colour.** On a disc lit from the eye, the five palettes' centres are within 0.1 of a level of what they were.

**The map's art checks** (`MapMetrics.py`, AC-1 to AC-16 on the nine map shots) pass at the thresholds they had. Only AC-11 on `t-map-widest` fails, as before; it is not this change's. The values that moved are listed in ADR-041's amendment.
