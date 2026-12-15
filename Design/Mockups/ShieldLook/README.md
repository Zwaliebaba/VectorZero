# The Shield's look, before and after D310 (C-21)

The owner's choices of D310 on the Shield as C-21 built it: the drifting filaments stand out more against the even haze, at the same overall brightness, and the coils are drawn thinner and in the dark panel metal, so that they read as structure behind the glow and not as the Shield itself.

These are pictures of the screen preview's software render of the draw list (`Tools/ScreenPreview`), at half size: the base screen over the first week's fixture with the Shield at level 5 (`base-shield-5`, `wait:30000`, the plasma drifted 30 s) and struck on the camera's side 0.2 s before (`base-shield-struck`, `wait:200`). The glow is drawn by `Render.py`'s mirror of `MeshGlowPS.hlsl`. They are not GPU captures.

| Picture | What it shows | Size class |
|---|---|---|
| `rest-tablet-before.png`, `rest-tablet-after.png` | Shield 5 at rest | tablet, 2560 × 1706 |
| `rest-desktop-before.png`, `rest-desktop-after.png` | the same | desktop, 3200 × 2000 |
| `struck-tablet-before.png`, `struck-tablet-after.png` | Shield 5, 0.2 s after a strike | tablet |
| `struck-desktop-before.png`, `struck-desktop-after.png` | the same | desktop |

"Before" is main at `5cd371e`; "after" is this change. ADR-072's paragraph on the Shield gives the filaments' contrast before and after.
