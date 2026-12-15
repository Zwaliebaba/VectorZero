# Light in light (C-25, D312)

The 3D passes lit in light and written through an sRGB view of the back buffer, and the interface kept exactly (ADR-072 and ADR-041, amended 15 December 2026). Each picture is a pair: `-before` is main before C-25, drawn by main's preview from its own tree, and `-after` is this change.

These are pictures of the screen preview's software render of the draw list (`Tools/ScreenPreview`), which mirrors the shaders and now the sRGB view: it decodes what the shaders decode, blends each 3D draw in light over the frame decoded, and encodes the result. They are not GPU captures.

| Pair | Scenario and actions | What changes |
|---|---|---|
| `base-tablet`, `base-phone` | `system-run`, the first week a minute in | the ice lit from its own normal, now in light; the station's shadowed faces read |
| `arrival-tablet-3` | `arrival`, the look round to Hollin, 10.5 s in | the ice turned from the star, at the frame's foot, from 6 of 255 to 36; the night band at the horizon still black |
| `arrival-tablet-6` | `arrival`, docked, the camera drawn back | the backlit station's walls, lit by the ice's fill, read as dark grey shapes |
| `map-tablet` | `system-run`, `tap:System map`, `settle` | the map's bodies keep their approved shading: 821 of the 4.4 million pixels move by more than 8 levels, where a disc's coverage or a translucent tint blends in light |

**The interface is unchanged.** With the 3D layer off, the bodies, the star and the station left out of the draw list, each scenario's interface was drawn before and after, by main's preview and this one's (`SCREEN_PREVIEW_NO_3D=1`): the five pairs are the same pixels, every one, and the draw lists' interface items are the same items.

**The map's art checks** (`MapMetrics.py`, AC-1 to AC-16 on the nine map shots) give the same results before and after: every check passes but AC-11 on `t-map-widest`, the tag "VEIL" at 2.9:1 without its halo, which fails on main as well and is not this change's.
