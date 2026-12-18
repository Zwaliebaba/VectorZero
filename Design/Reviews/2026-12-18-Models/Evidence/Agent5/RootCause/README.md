# Agent 5 root-cause frames: one variable at a time

Every frame here is a **Software preview** (phone, 780 x 1688, one sample a pixel unless it says MSAA 4) or a **Blender** picture, as labeled. None is a native GPU capture. The software preview leaves out the lamps' point lights and their shadows in every frame, baseline included.

The baseline for RC01 to RC09 is the review's own `Evidence/Preview/Gameplay/p-start.png` (scenario `base-start`, phone), drawn from `p-start.json`. Each variant is drawn from the same draw list, so the camera, layout and assembly are identical to the pixel. Pixels outside the station are identical in RC02 to RC09 (0 changed, measured), which shows the scratch copy of the renderer changes nothing but the switched term.

The baseline for RC10 is `Evidence/Preview/Gameplay/p-full-shield.png` (scenario `review-full-shield`, phone).

| Frame | The one thing changed | How | Station pixels changed by 4 levels of 255 or more (of 53,078) |
|---|---|---|---|
| `RC01-p-start-msaa4.png` | Samples a pixel: 4 in place of 1 | the unmodified `Tools/ScreenPreview/Render.py` with `SCREEN_PREVIEW_MSAA=4` | 26.0% (truss 47.8%, accent 42.2%, lamp 50.4%) |
| `RC02-p-start-no-base-colour-image.png` | The base-colour image is not read; the palette colour alone | scratch copy of `Render.py`, `A5_NO_BASE=1` | 55.3% (most of it the blank tile's 0.94 becoming 1.0; panel 64.9%, hull 75.6%, truss 0%) |
| `RC03-p-start-no-normal-map.png` | The normal map is not read | scratch copy, `A5_NO_NORMAL=1` | 2.1%; none by 16 levels or more; mean change 0.53 levels |
| `RC04-p-start-lamp-0.png` | Every part's lamp share 0 in place of 1 (ambient kept) | the unmodified `Render.py` on a copy of the draw list with every `l` set to 0 | 2.5% |
| `RC05-p-start-lamp-025.png` | Every part's lamp share 0.25 (the recovering share) | as RC04, `l` = 0.25 | 2.5% |
| `RC06-p-start-no-star-shadow.png` | The star's shadow map is not read | scratch copy, `A5_NO_STARSHADOW=1` | 18.1% |
| `RC07-p-start-no-ice-fill.png` | The fill from the ice below is black | the unmodified `Render.py` on a copy of the draw list with `fillColor` rgb = 0 | 43.3% |
| `RC08-p-start-specular-sketch.png` | **A term the game does not have**, added: a normalised Blinn-Phong highlight of the star alone, from the `metallicFactor` and `roughnessFactor` the files carry and the loader never reads; the diffuse term untouched | scratch copy, `A5_SPEC=1`. A sketch of a proposed shader term, not the game | 0.5% |
| `RC09-p-start-palette-candidate.png` | **A proposed palette**, two entries: truss (0.352, 0.353, 0.35) to (0.24, 0.245, 0.25); accent (0.25, 0.39, 0.51) to (0.10, 0.34, 0.64) | the unmodified `Render.py` on a copy of the draw list with `materials[4]` and `materials[5]` changed | 19.4% (truss 94.6%, accent 97.2%, hull and panel 0%) |
| `RC10-p-full-shield-msaa4.png` | Samples a pixel: 4 in place of 1, on the full station with Shield 5 | the unmodified `Render.py` with `SCREEN_PREVIEW_MSAA=4` on `p-full-shield.json` | not measured (no material buffer for this frame) |

Side-by-side sheets made from the frames above (crops; the label on each tile says what it is and whether it is enlarged):

- `Pair-RC01-msaa-collars-3x.png`: the collars' cage at 1 and 4 samples, enlarged 3 times, nearest neighbour.
- `Pair-RC02-RC03-texture-normal.png`: baseline, base-colour image off, normal map off; native pixels.
- `Pair-RC04-RC05-lamp-states.png`: lamp share 1, 0.25, 0; native pixels.
- `Pair-RC06-RC07-RC08-lighting-terms.png`: baseline, star shadow off, ice fill off, specular sketch; native pixels.
- `Pair-RC09-palette.png`: baseline and the palette candidate, enlarged 2 times, nearest neighbour.
- `Pair-RC10-shield-coils-msaa-3x.png`: the full station's Shield coils and Habitat at 1 and 4 samples, enlarged 3 times, nearest neighbour.

Neutral light against the game's light, same angle (the base view's rest angle: azimuth -20, elevation 16.5, the star 45.4 degrees to the camera's left and 20 up, as `p-start.json` gives it):

- `Blender-start-gameangle-clay.png`, `-albedo.png`, `-materials.png`, `-star.png`: **Blender**, `Evidence/Tools/Shoot3D.py --station start --az=-20 --el 16.5 --sun-rel=-45.4,20 --px 760x1000`, orthographic, 0.177 m a pixel. `star` uses `Render.py`'s roughness and metal, which the game does not have.
- `Sheet-start-station-neutral-vs-game.png`: those four beside the **Software preview** crop `../t-start-station-native.png`.

The scratch copy of the renderer differs from `Tools/ScreenPreview/Render.py` only by switches that do nothing unless their variable is set. The original was not edited. The material and sunlit buffers behind the percentages came from the same scratch copy (`A5_BUFFERS`), which writes them beside the picture without changing it.

`Render-switches.diff` is the whole difference between that scratch copy and `Tools/ScreenPreview/Render.py`.

Added after the frames above, from the review's own motion frames (not one of the ten): `../p-motion-bell-00-03-throat-2x.png`, **Software preview**, the engine's throat in `Preview/Motion/p-motion-bell-00` to `-03` (70.0 to 70.3 s of the arrival), crop box (300, 755, 480, 935), enlarged 2 times, nearest neighbour. `../t-building-buildframe-native.png`, **Software preview**, `Preview/Gameplay/t-building.png`, crop box (840, 330, 1560, 900), native pixels.
