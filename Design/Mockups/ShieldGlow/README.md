# The Shield as its field's glow, on the base screen (C-21)

The base screen with the Shield built (D305): its field's faint glow round the station and a coil a level (D193, D302), for the owner's look at rest, at each level, and when struck.

These are pictures of the screen preview's software render of the draw list (`Tools/ScreenPreview`), scenarios `base-shield-1` to `base-shield-5` and `base-shield-struck`: the first week's base (`BaseFixture::Moment::WeekOne`, Command 2, no Dock yet) with the snapshot's Shield level set over it. The solids are drawn by `Render.py`'s mirror of `MeshVS.hlsl` and `MeshPS.hlsl`, and the glow by its mirror of `MeshGlowPS.hlsl`, the same arithmetic in numpy; the body is the mirror of `PlanetPS.hlsl`, and the type is Inter for Segoe UI. They are not GPU captures.

| Picture | Scenario and actions | Size class |
|---|---|---|
| `shield-1-phone.png` to `shield-5-phone.png` | `base-shield-1` to `base-shield-5`, `wait:30000`: the plasma drifted 30 s | phone, 780 × 1688, at full size |
| `shield-1-tablet.png` to `shield-5-tablet.png` | the same | tablet, 2560 × 1706, at half size |
| `shield-5-desktop.png` | `base-shield-5`, `wait:30000` | desktop, 3200 × 2000, at half size |
| `shield-struck-phone.png`, `-tablet.png`, `-desktop.png` | `base-shield-struck`, `wait:200`: Shield 5 struck on the camera's side half way up, 0.2 s before; the light runs along the field's line and is gone at 1 s | each |
| `detail-rest-tablet.png` | `shield-5-tablet` before scaling, cut to the station, at full size | tablet |
| `detail-rest-tablet-msaa4x.png` | the same with `SCREEN_PREVIEW_MSAA=4`: four samples a pixel, resolved as `MeshResolvePS.hlsl` does, the glow added through the resolve | tablet |

The desktop's levels 1 to 4 are left out to keep the folder small: they are the tablet's pictures at another size, and `Driver base-shield-N desktop wait:30000 dump:x.json` then `Render.py x.json x.png` makes them.

The glow is meant to be almost unseen at rest: face on it is about 2.5 of the frame's 255 steps at level 5, and about five times that at its rim. The coils are what reads the level. A short station's Shield is drawn narrower, here at half its 280 m (`ShieldAcrossShare`).
