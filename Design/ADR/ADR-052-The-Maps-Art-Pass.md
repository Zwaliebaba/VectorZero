# ADR-052 — The map's art pass

Status: accepted, 10 December 2026, with PR 4 of `Design/Game/System-Map.md` 2.19. It holds the system map to 2.19's checklist, AC-1 to AC-20 (D223), on ADR-049's camera, ADR-050's continuous map and ADR-051's detail by approach. The captures go to the owner, side by side with the approved mockups [Design/Mockups/D200/1-full-system-desktop.png](https://github.com/Zwaliebaba/VectorZero/blob/c7a5750be499171e754f780fe4317bb2b46d8039/Design/Mockups/D200/1-full-system-desktop.png) to `4-hollin-group-phone.png`.

## Context

The slice-4 map drew a sky with almost no stars, a nebula too coarse to read as one and without its teal, overlays in colour literals, and its rings and point marks under the bodies they belong to. 2.19 measured each fault against the mockups and wrote the checklist that this pass is held to. It also asked for the checks to be scripts rather than opinions, where a script can make them.

## Decision

**The backdrop's stars are laid in cells of a fixed size on the screen, and each sits on the sphere it is seen along** (AC-1, AC-2, AC-3).
- A cell is 6 mm on a side on every device (`BACKDROP_STAR_CELL_MILLIMETERS`). `DrawList::FillBackdrop` carries the side in pixels in the shape's thickness, beside the focal length in its radius, so `BackdropPS.hlsl` lays as many cells across a radian as fit in the focal length.
- The slice-4 shader placed a star at a random point of a 3D cell, which almost never lay on the sphere the pixels look along, so 7 stars were seen where the formula gave about 838. A cell's point is now a star only where it lies within half a cell of the sphere, and the eight cells nearest the pixel are searched, so no star is cut at a cell's edge.
- A star is projected to the screen and measured in screen pixels, so it is round and its cross is as long anywhere in the view.
- Three in four cells hold a star. Its brightness b is 0.65 + 0.15h + 0.2h⁶⁰ for a hash h, at most 1, and its peak luminance is 0.19 b. The brightest star at a pixel is drawn, not the sum, so two that touch never pass the cap. A star with b above 0.8 carries four arms a quarter of a cell long, 1.5 mm.

**The nebula is finer, and its teal is back** (AC-4, AC-5, AC-6). Its noise is laid at 5.4 per unit of direction, where slice 4 had 2.2, so the desktop's widest view spans 5.2 cells. The violet weight is smoothstep(0.48, 0.68) of its cloud and the teal smoothstep(0.50, 0.66) of its drift, where slice 4 had (0.45, 0.85) and (0.55, 0.90).

**The map is drawn in three layers** (AC-19).
- The world comes first: the sky, Valen's edge light, and the bodies far to near with the star's corona among them.
- The diagram comes next, in flat theme tokens: the rings, the point marks, the pips, orders in flight, courses and the marks.
- The labels come last: tags, pointers, the readout and the controls.
- A ring is drawn over the world and stops where a body stands on it, as the approved mockups draw it. Each segment is cut at every drawn disc, plus the ring's own width. The cut opens as the disc fades in, from no cut at a quarter of its opacity to the whole at three quarters, so the gap never pops.

**Every overlay colour is a theme token** (AC-20, D223).
- A tag's name is `text`, its line `mutedText` and its bar and leader `accent`.
- Point marks and pips are `text`, and the star's words at the edge are `text`.
- The marks' colours are `DEFAULT_THEME` tokens, on the flat map and the system map alike: a contact `warning`, an own ship `accent`, and the trader `standing`, as before.
- What is left as a literal is the world's: the edge light, the bodies' air and the legend's samples of the star and a lit body.

**Tag words stand on a halo** (AC-11, AC-16). The words are drawn eight times round themselves, 0.3 mm out, in `background`. Each copy is 1 − √0.18 opaque, so where two lie over each other, as round most of a glyph, the halo is 0.82. The name is 2.9 mm, the line 2.3 mm and a point mark 1.2 mm across; `UIDesignSystem.md` 4 records these as D200's exception to "nothing is smaller than the body em". The star's own tag stands 1.6 of its radii from its centre (`SCENE_STAR_TAG_CLEAR_SHARE`), past the corona's bright core.

**No body is a hole in its sky** (AC-9). Valen's edge light is 0.20 opaque at its brightest, where it was 0.30, and Veil's rust is a tenth brighter, in the mockup's hue (D223). Either alone would have had to move further: with the edge light alone, Veil on the phone needs it at 0.14.

**Nothing pops on the draw list** (AC-17).
- A moon's tag carries its weight and fades out with its disc, folded or not. The latch decides where the moon is counted (M40), not whether its tag is drawn. ADR-051 dropped a folded moon's tag at the latch, at w = 0.35, which broke M36's 5%.
- A moon's disc is drawn down to w = 0.001, not 0.01. In a 1.10× step the last weight above that before q passes 1 is at most 0.046.

**The checks are a script** (`Tools/ScreenPreview/MapMetrics.py`).
- It dumps the nine map shots (desktop, tablet and phone; first, mid and widest) and measures AC-1 to AC-6, AC-9 to AC-16 and AC-18 through `Render.py`'s own drawing.
- `Render.py` gains `BackdropLayers`, the sky's parts apart, and `Draw`, the draw list as an image without its text or cut short.
- The script says what the shaders are written to draw, not what a GPU drew.
- `SystemScreenTests` carries AC-17's sweep and AC-19's order.

## Readings

- **AC-1's "half a point mark's ring"** is the ring's luminance over the median sky: `text`'s luminance × 0.45 plus the sky × 0.55. That is 0.21 to 0.212 on the nine shots, now that the point mark is in `text`.
- **AC-3's "brighter than 0.8"** is the star's own brightness b, on its scale of 0 to 1. Its luminance is capped at 0.19 by AC-1, so no star reaches 0.8 in luminance.
- **AC-9's sky ring** is the world layer alone, everything drawn before the first ring chord. It leaves out other bodies and what lies outside the map. Measured with the overlays, Veil's own tag bar and Cradle's disc lit its ring.
- **AC-11** is measured against the sky without the halo, which the AC's 5 px band round the box mostly lies outside. The halo is there for the glyphs' edges. The readout's lines and the focus keylines are on their plates and are not in the script.
- **AC-17** compares nothing that crosses the map's edge in a step: it slides in or out. Nor does it compare the tag of a body that crosses the edge, which comes and goes with its body's centre.
  - A tag that comes or goes while its body stays drawn has found or lost its room by the priority order (M44). That is a placement, not a fade, and M36 cannot hold for it without a fade carried between frames, which ADR-051 rules out.
  - The sweep counted these and allowed at most one. One occurred, on the desktop, where Valen's disc pushes Hollin's tag across Marrow's. *Since D228 such a tag fades on the clock, and the sweep follows it frame by frame; see "After PR 4".*
- **AC-19's cut ignores depth.** A ring that passes in front of a body is cut as one behind it is. At the map's tilts the difference is under a disc's width.
- **AC-20's contact colour moves** from a salmon literal to `warning`, the theme's muted red, what threatens. It is the visible change of this pass that the mockups did not show.
- **AC-13's storm oval, AC-14's lineae, AC-7 and AC-8** are judged on the captures and on hardware. The script measures Hollin's size and bands, the two moons' ΔE and Veil's limb.

## Measured

`python3 Tools/ScreenPreview/MapMetrics.py` on the nine shots, 10 December 2026, every check passing:

| Check | Desktop | Tablet | Phone |
|---|---|---|---|
| AC-1 bright stars per 100 mm² (at least 0.4 on the desktop) | 0.72 | 0.71 | 0.58 |
| AC-1 brightest star (under half a ring, 0.21) | 0.170 | 0.174 | 0.157 |
| AC-2 per 100 mm², against the desktop | 1.00× | 1.00× | 0.81× |
| AC-3 crosses at the widest (at least 3 on the desktop) | 61 | 27 | 10 |
| AC-4 teal (10–30%) and violet (25–45%) | 19%, 36% | 19%, 34% | 25%, 36% |
| AC-5 nebula cells across the map (at least 4 on the desktop) | 5.2 | 4.4 | 2.3 |
| AC-6 backdrop mean (at most 25/255) | 14.5 | 14.3 | 15.2 |

AC-9's narrowest margin is Veil on the phone at first view, 1.34× its sky. AC-10 has Valen at 1.000 against 0.913 for anything else on the desktop. AC-13 has Hollin at 15.2 mm, with 9 band edges down its middle, at mid on the desktop. AC-14 has Cradle and Veil 60 apart, against 40 asked. AC-15 has Veil's limb at b* 33.7 against 29.8 for its face. AC-18 has the phone's two pips 2.08 mm apart at its widest. The weakest tag against its sky, without the halo, is "34.8 AU · 4 h 49 min light" on the phone at first view, at 6.1:1.

## After PR 4

The owner answered what PR 4 left open on the same day, with the captures beside the mockups (D226 to D232, `Game/System-Map.md` 2.19, "Questions after PR 4"). This is what changed.

**The sky is held to the mockups** (D226).
- *Measured first.* The mockups were rendered at 3.78 px/mm (`Tools/SystemViewMockup/Mockup.py`), half the desktop bench's 7.56, so the side-by-side was near true size already.
  - *How.* With a one-off script, not kept, on mockup 1 and on the desktop's widest dump.
    - The clouds: the mockup's outer fifths, median-filtered over 7 px to take out its stars, against `Render.BackdropLayers`' nebula.
    - The stars: local maxima of luminance above a 9 px median, against the stars layer. Our stars were also averaged 2 × 2 to the mockup's 96 dpi. Their scatter is the spread of each one's distance to its nearest neighbour.
  - The nebula's coverage was within the mockups' range: teal 19% and violet 36% on the desktop, against 17–26% and 30–42%.
  - Its clouds were brighter and more saturated than mockup 1's sky, which is the mockup with the least overlay to filter out. Luminance was 35.4 against 20.2 at the 90th percentile, and 43.3 against 24.7 at the 98th. Chroma was 39.4 against 24.0 at the 90th (all /255).
  - The stars were sparser: 1.70 visible per 100 mm² against 2.58. Seen at the mockup's 96 dpi, each was half as bright, with a median peak of 0.068 against 0.134. A star was sized in device pixels, so on the desktop's denser screen it covered a quarter of the area.
  - The stars' scatter was even, one to a cell, where the mockup's is clumped. The coefficient of variation of each star's distance to its nearest neighbour was 0.38, against the mockup's 0.86 (a random scatter gives about 0.52). Their brightness was even too: at 96 dpi a star's peak ran from 0.116 at the 25th percentile to 0.139 at the 90th, against the mockup's 0.082 to 0.217.
- *The change.*
  - The clouds' colours are halved: violet (0.05, 0.025, 0.08) and teal (0.01, 0.045, 0.06).
  - A star's core and its arms' width are shares of its cell squared, so a star is as large in millimetres on every device. The shares are the mockup's 1.6 and 0.35 square pixels at 96 dpi.
  - The cell is 2.5 mm, where it was 6, and one in 0.195 holds a star, where it was three in four, so the stars fall nearly at random. A cross's arms are half a cell, 1.25 mm, as far as the eight cells searched reach for certain.
  - A star's brightness b runs from 0.4 to 0.8, where it ran from 0.65 to 0.8, and the steep spike still lifts a few to 1. Only those few pass 0.8 and carry a cross. Its peak luminance is 0.22 b, where it was 0.19 b.
- *The result.*
  - The desktop's clouds sit at 21.4 and 25.5 luminance, at the 90th and 98th percentiles, and 23.8 chroma at the 90th.
  - Seen at 96 dpi, the desktop holds 2.70 stars per 100 mm², with a nearest-neighbour variation of 0.45.
  - Their peaks run from 0.086 at the 25th percentile through 0.102 at the median to 0.133 at the 90th.
  - *What still differs.* The mockup's brighter half is brighter than AC-1 allows. Its 90th-percentile star, 0.217, is above the cap of half a point mark's ring, so seen at 96 dpi only 0.70 of ours per 100 mm² pass 0.12, against its 1.50. Matching it would mean raising AC-1's cap, which is the owner's to decide. Brightness bands narrower than 0.4 to 0.8 gain little: at 0.55 to 0.8, 0.89 pass 0.12.
- *The checks tightened.*
  - AC-4 narrows to teal 15–28% and violet 28–44%.
  - AC-6 adds a ceiling on the clouds: 28/255 for luminance at the 98th percentile, and 27/255 for chroma at the 90th.
  - AC-1 adds a floor of 2.0 stars per 100 mm² on the desktop.
  - AC-3's arm is measured to where it goes dark or rises into a neighbour's, against the AC's own 1.5 mm, with the probe for a cross at half its new length.

**The tag fade** (D228).
- A tag's share of its room lives in `SceneMemory` beside its corner. It moves towards 1 or 0 at one over `SCENE_TAG_FADE_SECONDS`, 0.2 s, on the monotonic clock that `SystemView` passes as `SceneInput::clockSeconds`.
- A tag that has lost its room is drawn where it last stood beside its body, in its last words. It holds no room: tags, pointers and the keyboard's targets pass it by.
- A tag new to the scene takes its share at once, since it came in by its weight or across the edge, which already fade or slide. With no clock, as in the scene's unit tests, tags switch at once.
- While a share is between 0 and 1 the scene says it is fading, and the screen asks for a frame each 16 ms until it ends.
- `NothingPopsOnTheDrawList` follows those frames after each pinch step, holds every frame to 0.25 and requires that each fade end. On the desktop it meets the tag that used to pop. `ATagFadesOutOfTheRoomItLost` holds the fade's timing.
- Without the fade, at 0.01 s, the sweep fails.

**The rest.**
- M37's band is 1.51 (D227).
- A phone turned to landscape shows the card as a sheet (D229, ADR-050).
- Tags set their parts apart with " · ", and the star's edge tag reads "VALEN · 8.59 AU" (D230).
- The readings above stand as written (D231, D232).

## What this forecloses

- A star field drawn from a texture or a catalogue: the sky stays procedural (R14, D200), and its density is set per millimetre of screen.
- Overlays in colours of their own. A new overlay colour is a theme token first.
- Rings under the bodies, and point marks among them.
- A second clock-driven fade. D228's tag fade is the one; every other opacity on the map stays a function of the pose.
- A sky brighter or busier than AC-1, AC-4 and AC-6 allow. They held it to the approved mockups (D226) until D364 made it darker and emptier than the mockups; see the amendment of 18 December 2026. D441 changes what AC-4 asks; see the amendment of 27 December 2026.

## Amended, 15 December 2026: the sky behind the station (D307, C-22)

**The base screen draws the map's sky behind its station, laid on the station camera.** The flat field of `DrawStarField`, which was laid on the screen and would slide with it once the camera moved, is gone, and so is the function. `DrawStationSky` (`GameApp/BaseArt.h`) draws one backdrop over the whole screen, through `BackdropPS.hlsl`, on a `StationSky`: the camera's right, up and toward, its focal length and where its axis meets the screen. `StationCamera::Sky` fills it, and the patch under the queue and the rail is drawn from the same sky, so the two meet without a seam. C-23 had already removed the old body screen and the developer bench (D308), so the station's views are the only base screen this touches; a screen with no station draws no stars.

**The backdrop learns where the camera's axis is.** The system map's camera is centred on the viewport, so `BackdropPS.hlsl` took the viewport's middle as the axis. The station camera's axis is wherever its box puts it: in the middle of the station's column, near its foot. `ViewBasis` gains `axisOffsetPixels`, the axis's place right of and below the viewport's middle, carried in the padding of the right and up constants, which no shader read. Zero, the default, is the old behaviour, so the system map draws exactly as before. The preview's dump carries it as `"a"`, and `Render.py` lays the sky about it.

**A drag leaves the sky where it is; a camera that moves takes it round.** A drag turns the station about its spire under a still camera, and the light stays fixed in the world (Design/Game/Station.md section 3, `StationTurn`). So under a drag the stars stay put, with Hollin, the limb and the light. The base screen asks for `Sky(0)`, and `TheSkyBehindTheStationIsTheMapsAndADragLeavesItsStarsWhereTheyAre` holds every star to the same pixel after a drag, at all three sizes. The preview agrees: the dragged picture differs from the resting one only on the station, 4.2% of the tablet's pixels, and nowhere in the sky. `Sky(orbit)` turns the camera's axes about the spire for real camera motion, the glide to the Dock (C-18) and the arrival's free look (C-19). There, the stars, Hollin and the light then go round together. `TheSkyOfACameraGoneRoundTheSpireIsWhereAFarPointOfTheWorldIs` holds a star to where a world point 10^8 m along its direction is drawn from the camera gone round, within half a pixel, at three orbits. A box moved by a scroll or a panel moves the station and its sky together, and a box twice the size draws both twice the size about the station's foot (`MovingOrResizingTheStationsBoxKeepsItsSky`). The arrival fills a `StationSky` from its own camera and calls `DrawStationSky`.

**The density is the map's.** The star cell is `SKY_STAR_CELL_MILLIMETERS`, 2.5 mm, one constant now shared by the map and the station, so a millimetre of every device holds as many stars behind the station as on the map (D223), and no star is brighter than AC-1 allows.

**The stars dim while the view is lit** (D193). At 8.6 AU the star gives 18 W/m², 1.3% of Earth's light. That is still far brighter than the sky, so a sunlit moon or station fills an eye's or a camera's exposure, and the stars fade from it.
- *The curve.* An eye or a camera sets its exposure from the light of the whole view. A star's own light is fixed, so its brightness in the picture goes as one over the view's mean light, the dark sky's plus the lit share s times the lit surface's. Taken against the dark view, that is `SkyBrightness(s) = 1 / (1 + 3 s)`: 1 with nothing lit, which is the system map's, 0.57 at a quarter lit, 0.4 at half, and 0.25 with the whole view lit. It falls smoothly and has no step. It is clamped to s between 0 and 1, so the stars are never brighter than the map's.
- *The gain of 3 is a choice, not physics.* The true ratio of sunlit ice to the dark sky would put the stars out at any share a limb or a station takes. The gain keeps them as a faint hint, a quarter of the map's at the most light.
- *The tint dims the whole sky.* It scales the nebula with the stars, as an exposure does. `BackdropPS.hlsl` already multiplied the sky by the instance's colour, so the shader needs nothing more for it.
- *The lit share.* `LitShare` samples the screen on a 64 × 64 grid. A sample counts if it falls on the day side of the limb or of Hollin's disc, from the one light all three share (ADR-041). Hollin counts at the 0.55 it is drawn at. A sample on one of the station's sections, each taken as the box of its core on the screen, counts in full. Where these overlap, the brightest counts once.
- *Measured.* From the preview's dumps of `base-start`, Cradle at Command 1, at rest: the phone, 780 × 1688, is 66% lit and draws the sky at 0.34; the tablet, 2560 × 1706, 25% and 0.57; the desktop, 3200 × 2000, 37% and 0.48. The phone's limb takes most of its height. A drag leaves the share as it was, since a section's box does not turn.
- `TheSkyDimsSmoothlyAsTheViewFillsWithLightAndNeverPassesTheMaps` holds the curve's two ends and checks that it falls at every step. `TheLitShareIsTheDaySideAndCountsEachPlaceOnce` holds the sampling. `TheSkyBehindTheStationIsTheMapsAndTurnsWithTheDrag` holds the screen at all three sizes: the sky covers the screen, sits on the camera's own axis, and is dimmed but opaque; a drag leaves it as it was.

**What this forecloses.** A second star generator for the station's views, and stars laid on the screen behind any camera that moves. A sky behind a station brighter than the map's.

**Not done.** Hollin and the light going round with the stars when the camera itself moves, on the base screen: C-18's glide. The arrival's free look moves its camera, and its sky, Hollin and light go round together (C-19, ADR-073).

## System Map dust and stars

*Replaced by D364: the dust layer and this star distribution are gone; see the amendment of 18 December 2026.*

The same directional cloud warp now displaces the finer dust layer. The dim end of the star distribution falls to 0.34 and the spread rises to 0.46, keeping the maximum and the cross threshold. Star positions, physical density, edge light and station exposure are unchanged.

## Home and the handoff

The home ring fades as its moon approaches the primary's shared tap target. The diagram and its labels fade together on the existing map leg of the handoff. Their opacity follows the same pose on the way back. A direct glide between stations has no intervening chart annotations. This uses the draw list's existing fade and adds no animation clock, stored pose or input state.

## Amended, 18 December 2026: deep space (D364)

**Why.** The owner saw the arrival's opening shot, which is sky alone, as noisy and not like space. Measured on that shot through `Render.py`, at half its size:
- A single octave of dust at eight times the clouds' scale multiplied the whole sky by 0.64 to 1.30, the empty sky included. Where neither colour stood, 15% of the shot, the sky sat at 7.3/255 and varied by 1.37/255; without the dust it varied by a tenth of that.
- The clouds covered most of the view, and the whole nebula spanned 29 levels of the 8-bit target, without dither.
- The stars' peaks ran from 18.0/255 at the 10th percentile to 43.0 at the 99th, so they read as grain rather than a field. `System-Map-Look.md` asked for a power law, and the shader's brightness was linear in its hash.

**The sky** (`BackdropPS.hlsl`, mirrored by `Render.py`'s `BackdropLayers`).
- *Empty space* is (0.007, 0.008, 0.012), about 2/255, with nothing laid over it. The dust is gone.
- *The clouds* are one field of four octaves, warped by two of two, each octave turned from the last so that no lattice lines up. A cloud starts at 0.54 of its noise and is full 0.22 above, on a curve of 1.6, so most of the sky is empty, and a skirt of 0.12 of its light lets it fade into the dark. Violet (0.22, 0.10, 0.34) and teal (0.04, 0.19, 0.25) are mixed by one slow octave.
- *Filaments and lanes* come from three octaves of ridged noise at 1.7 times the clouds' scale, computed only where there is a cloud: they carry 0.3 of a cloud's light, and where the ridge passes 0.75 a lane takes up to 0.8 of it, and 0.85 of the light of the stars behind.
- *The stars* keep their cells, their places on the sphere and their sizes in millimetres. Three cells in four hold one. Its brightness before the knee is 0.015 u^(−1/0.97) for a hash u, a power law, brought under the cap of 0.20 by a soft knee, 0.2 (1 − e^(−b/0.2)). A faint star's core is half the old share and the brightest's 1.2 times. A star ten times the cap before the knee carries the cross. Its colour runs from warm (1.0, 0.80, 0.62) through white to cool (0.72, 0.84, 1.0).
- *The dither* is a hash of the pixel, under half a level of the 8-bit target, so the dark sky and the skirts do not band.
- *The cost.* Twelve octaves of noise a pixel, where there were thirteen: two and two for the warp, four for the clouds, three for the filaments and one for the colour. The filaments' three run only inside a cloud, in a branch that whole regions of the screen take alike. The stars keep their eight cells, with a `pow` and an `exp` more each. Nothing of the GPU's time was measured here.

**The checks** (`MapMetrics.py`).
- AC-1 and AC-2 are unchanged. AC-3's cross is for a star ten times the cap before the knee.
- AC-4 asks for a mostly empty sky with both colours: a cloud's light above 0.05 on 15–40% of the map on the desktop and the tablet and 15–50% on the phone, and teal and violet each on at least 5%. *The leader's reading:* the bands were set from the nine shots below, around what they measured.
- AC-6 keeps its ceilings and adds a floor for the empty sky, where a cloud's light is under 0.01: its median 4/255 or less, and its standard deviation 0.5/255 or less.

**Measured.** On the nine map shots, through `Render.py` with its float32 hash; all 136 of `MapMetrics.py`'s checks pass, and every pose of a device gives the same figures, since the sky turns only with the camera.

| Check | Desktop | Tablet | Phone |
|---|---|---|---|
| AC-1 bright stars per 100 mm² (at least 0.4 on the desktop) | 0.76 | 0.86 | 0.77 |
| AC-1 stars per 100 mm² (at least 2.0 on the desktop) | 4.29 | 4.45 | 4.54 |
| AC-1 brightest star (under half a ring, 0.20) | 0.198 | 0.198 | 0.192 |
| AC-3 crosses at the widest (at least 3 on the desktop) | 92 | 25 | 9 |
| AC-4 clouds, teal and violet | 24%, 9%, 16% | 23%, 10%, 13% | 33%, 17%, 17% |
| AC-6 backdrop mean (at most 25/255) | 4.2 | 4.0 | 5.1 |
| AC-6 clouds at the 98th percentile, chroma at the 90th (/255) | 15.5, 9.6 | 13.6, 8.8 | 22.2, 11.0 |
| AC-6 empty sky: share, median, standard deviation (/255) | 56%, 2.1, 0.08 | 57%, 2.1, 0.08 | 42%, 2.1, 0.10 |

On the arrival's opening shot, at half size: the empty sky, now 34% of it, sits at 2.1/255 and varies by 0.10/255, against 7.3 and 1.37 before. The nebula spans 44 levels, its median at 3.6/255 and its 98th percentile at 28.5, against 13.3 and 28.7. The stars' peaks run from 3.1/255 at the 10th percentile through 5.9 at the median to 43.2 at the 99th. The variation between 1.5 and 10 pixels over the whole shot rose, from 0.87/255 to 1.24: it is now the lanes and the clouds' edges, where before it was the dust over everything.

**Held to the shader.** `MeshParityTests.TheGamesBackdropAndThePreviewDrawTheSkyAlike` draws the sky through the game's renderer on WARP, on a camera turned, tilted and off the middle, and compares it with `BackdropPreview.png`, which `SlabGolden.py` draws with `Render.py`. DXC at shader model 6.7 with warnings as errors compiles it in CI. The first run differed by 0.534 levels on the mean over 144,000 pixels: the noise's hash reaches products of some 10^4, where the GPU's float32 and the preview's float64 part, and emulating float32 there reproduced 0.528. `Render.py` now hashes the sky in float32 (`BackdropHash`, `BackdropHash3`, `BackdropNoise`), and CI's WARP then gave 0.000 levels. The test fails above 0.05.

**What this forecloses.** A layer of noise over the empty sky. Stars of one brightness band.

**Not done.** The sky on a GPU and on a screen is the owner's to see. A sky baked once into a cube texture, which would allow costlier noise, and a brighter sky for the arrival than for the map were set aside.

## Correction, 20 December 2026 — Stable stars and continuous clouds

The two changing lenses in the arrival exposed a placement error. The shader used the instantaneous focal length both to choose stars and to project them. A change of one cell in the sphere radius could replace the whole visible set. For a continuous zoom, the shot now supplies its widest field. Its shortest focal length fixes the grid radius in cells for the whole shot. The live lens still projects the stars, nebula and scene. The narrow lens sees fewer stars and each keeps its physical size. Fixed lenses keep their previous density. ShapeInstance carries the reference focal length in the backdrop's padding. The software preview accepts old dumps with zero in that slot.

The upper-left diagonal beside Hollin followed the second cloud octave across lattice y = 14. At the shared corner (-1, 14, 19), rounding 14 times the scale differently from 13 times the scale plus the scale can wrap the hash fraction from nearly one to zero. The shader now forms integer corner addresses before conversion and requires precise evaluation of the products and sums. This keeps the existing noise, colour, exposure and seed.

**Verification.** On an Adreno X1-85 at 2878 by 1918, the old and revised shaders were rendered offscreen through the same camera. At film 26.4 s the absolute step in trimmed mean luma across the recorded diagonal fell from 5.43 to 0.06 levels out of 255. Samples were four pixels either side of the line at y = 721.68 minus 0.814 times x, for x from 120 through 479, dropping the lowest 10 and highest 60 values on each side. In the upper right, the correlation of high-pass green samples after reprojecting the same sky directions 100 ms later rose from 0.016 to 0.947 at 33 s and from 0.007 to 0.946 at 81 s. These are frame comparisons, not a frame-rate benchmark.

ArrivalTests checks both zooms on each frame size. MeshParityTests checks matching rays at threefold magnification, the recorded diagonal and the unchanged fixed-lens fixture. The diagonal was device-specific, so repeat the hardware check in C-12 even when WARP passes.

## Amended, 27 December 2026: a natural sky (D441)

**Why.** The owner saw the arrival's first shot on a device and found that the space does not look natural, above all the nebula. D364's clouds were smooth noise bent by more smooth noise, which reads as marble: round blobs with hard dark folds, no structure finer than a fold, violet and teal in equal strength, and nothing to say what they are. The stars were as many everywhere, and many of them carried the same small cross.

**The sky** (`BackdropPS.hlsl`, mirrored by `Render.py`'s `BackdropNebula` and `BackdropStars`).

- *One band.* Far starlight lies about a great circle whose pole is `BAND_POLE`, 0.20 wide as the sine of the angle off it, bent by slow noise. It is warm in the middle, (0.158, 0.135, 0.114), and cool at the edges, (0.064, 0.080, 0.114). Its clouds are five octaves, drawn out along the band by laying the noise 1.8 times finer across it.
- *Dust.* Five more octaves, only where the band is. It absorbs rather than being painted dark: what is behind it is multiplied by e^(−depth × (0.75, 1.0, 1.3)), up to a depth of 3, so its thin parts redden and its thick parts go dark, as dust between the stars does. The stars behind it take 0.8 of the same depth.
- *Gas.* Pockets of rose and blue where a slow noise is high, mostly in the band, and blue wisps at 0.30 of that light off it.
- *The stars* keep their cells, their sizes and their cap. A cell off the band holds one at 0.35 and in its middle at 1.0, where it was 0.75 everywhere. The chance is taken along the star's own direction, so a star does not depend on the pixel that asks. The faintest rises from 0.015 to 0.017. The cross starts at forty times the cap, where it was ten.
- *The band's faint stars* are a second set in cells 2.6 times finer, at most 0.07 bright, only where the band is. They are laid on the reference lens too, so a zoom keeps them.
- *The pole* is a choice of composition: the band crosses the arrival's first shot from corner to corner, stands at the left of the map's first view on the tablet and the desktop, and is out of the phone's first view of the map, where the labels need the room. Behind the station only its faint outskirts show at rest.

**The cost.** Nine octaves of noise a pixel off the band and fourteen in it, against nine off a cloud and twelve in one before. In the band the faint stars add a second search of eight cells. Nothing of the GPU's time was measured here, and the arrival's first shot, which is sky alone and mostly band, is where to measure it.

**The checks** (`MapMetrics.py`). AC-4 asked every view to hold both violet and teal, which one band cannot do, nor should it. It now measures the whole sphere, 100,000 directions, for the band, both gases and the dark, and caps the share of any one map view at 65%. The leader set its figures around what was measured. AC-3's cross moves to forty times the cap. AC-6's empty sky is where the nebula adds under 0.5/255. AC-1, AC-2, AC-5 and AC-6's ceilings stand as they were.

**Measured.** On the nine map shots through `Render.py`, every one of the 137 checks passes. Each device gives the same sky at its three poses.

| Check | Desktop | Tablet | Phone |
|---|---|---|---|
| AC-1 bright stars per 100 mm² (at least 0.4 on the desktop) | 0.46 | 0.52 | 0.38 |
| AC-1 stars per 100 mm² (at least 2.0 on the desktop) | 6.28 | 7.02 | 2.42 |
| AC-3 crosses (at least 3 on the desktop) | 18 | 7 | 1 |
| AC-4 clouds in the view (at most 65%) | 55% | 59% | 14% |
| AC-6 backdrop mean (at most 25/255) | 7.8 | 8.1 | 3.0 |
| AC-6 clouds at the 98th percentile (at most 28), chroma at the 90th (at most 27) | 27.9, 8.0 | 26.9, 8.2 | 7.9, 4.5 |
| AC-6 empty sky: share, median, standard deviation (/255) | 30%, 2.1, 0.13 | 27%, 2.1, 0.13 | 64%, 2.1, 0.11 |
| AC-11 the weakest tag, without its halo | 9.2:1 | 7.2:1 | 9.7:1 |

Over the whole sphere the nebula is on 42%, the starlight on 27%, the rose on 1.8% and the blue on 19.4%, with 28.0/255 at the 98th percentile. The desktop's clouds sit 0.1 under AC-6's ceiling, so a brighter band needs that ceiling raised first. A map turned by the player can bring the band's middle behind the tags; the nine shots do not measure that.

**Held to the shader.** `BackdropPreview.png` is drawn again, and `TheGamesBackdropAndThePreviewDrawTheSkyAlike` compares it with WARP in CI. The figures of the two other sky tests were worked out in the preview before the push: 0.16 levels across the recorded diagonal, against a limit of 2, and 11.4 between the stars of the wide and the narrow lens, against a limit of 12. The second is close because the test averages five sampled pixels.

**What this forecloses.** Clouds with no place in the sky's one structure, and a view that is held to show every colour.

**Not done.** The sky on a GPU, its frame time on the ARM64 tablet and its look on a screen are the owner's to see.

## Amended, 28 December 2026: the clouds are drawn once (D446)

**Why.** The tablet's figures of C-12 put the arrival's opening shot, which is sky alone, at 13.0 ms a frame on the GPU with the station's pass at 0.6 (ADR-073), and the starting station at rest at 13.4 ms with its pass at 3.5 (ADR-072). The measure of the lamps' lights, a frame with no sky, spends under 1 ms outside its lit pass (ADR-078). So the sky took some 10 to 12 ms, by subtraction: nothing timed it alone. ADR-045 had estimated some 250 operations a pixel for it, and left a texture for a later slice if the device showed a cost.

**What is built.**

- `NebulaPS.hlsl` holds the clouds, D441's noise and figures unchanged, and draws them into a cube texture: the light in its colour, the dust's depth in its alpha. `Renderer` draws the six faces on the first frame whose list has a sky, and never again, since the clouds stand still on the sphere of directions.
- `BackdropPS.hlsl` reads the cube along each pixel's look and works out only the stars, which the dust still dims and reddens, and the dither. The stars stay in the frame because a texture would blur them at every zoom.
- The cube is 1,024 texels a side of `R16G16B16A16_FLOAT`, 48 MiB before Direct3D's own alignment. Six faces are 6.3 million pixels, a little more than one frame of the tablet, so the first sky should cost about one old sky more.
- `--frame-log` ends its line with the sky's own time, `sky … ms`.

**Measured,** in the preview's arithmetic (float64, the hash in float32), a cube read between its texels against the noise itself, in levels of 255:

| Side, texels | Memory | In the band: mean, 99th percentile, most | Anywhere: mean, 99th percentile, most |
|---|---|---|---|
| **1,024** | 48 MiB | 0.083, 0.63, 2.75 | 0.022, 0.31, 1.74 |
| 1,536 | 108 MiB | 0.041, 0.32, 1.36 | 0.011, 0.16, 1.13 |
| 2,048 | 192 MiB | 0.024, 0.19, 0.86 | 0.006, 0.09, 0.71 |

The dither alone moves a pixel by up to half a level, so the smallest is enough. At the arrival's narrowest lens, ten degrees, where a texel covers eleven pixels of the tablet, no edge of a texel shows in the band at three times its light. A half float's rounding is not in these figures.

**Held to the shader.** `TheGamesBackdropAndThePreviewDrawTheSkyAlike` compares the game's sky on WARP with the preview's, which works the clouds out at every pixel, so it holds the cube to its noise too. It now looks both ways along its camera, since one view sees three of the six faces. The limit stays 0.05 levels; the arithmetic above gives 0.003 and 0.004.

**What this forecloses.** Clouds that move or change with time, unless the cube is drawn again.

**Not done.** What it saves was the tablet's to measure, and is measured below; nothing else here was run on a device. The stars' own cost, two searches of eight cells in the band, is what is left; the new figure says whether it is worth work. Clouds at half the screen's resolution each frame were set aside: they cost again whenever the camera moves.

**Measured on the tablet,** 28 December 2026 (C-12): Snapdragon X, Adreno X1-85, 2,880 x 1,920 at 60 Hz, one sample a pixel, `Release|ARM64` built from `7d52228e`, **on battery, on Windows' Balanced power plan**, as the figures before it were. The arrival film was played whole once, and the starting station dragged three times for ten seconds, with `--frame-log`. "Before" is the build with the animations' pacing mended and the sky as it was (ADR-073).

| | Frames a second, before | After | GPU, the frame, mean, before, ms | After | The sky alone, after, ms |
|---|---|---|---|---|---|
| The film, 0 to 121.7 s | 53.4 | 58.8 | 14.4 | 12.6 | 0.7 |
| The sky alone, 0 to 10 s | 58.5 | 59.6 | 13.2 | 11.8 | 0.8 |
| 9.0 to 26.0 s | 41.0 | 59.8 | 16.7 | 13.0 | 0.8 |
| 76.0 to 95.5 s | 43.5 | 53.9 | 15.7 | 13.2 | 0.5 |
| The burn, 87.2 to 97.2 s | 35.1 | 48.6 | 17.9 | 13.4 | 0.3 |
| The whole station, 121.7 s on | 29.8 | 59.6 | 16.6 | 13.0 | 0.7 |
| The station turned by a drag | 56 | 57 | 12.6 | 13.1 | 0.5 |

- **The sky is no longer a cost to work on:** 1.3 ms at the most of any frame of the film. The stars' two searches are inside that.
- **The first sky did not lengthen the launch's worst frame:** the dearest frame of the film's start took 54 ms on the GPU, and 56 ms before.
- **The burn still misses refreshes.** Its 95th percentile is 19.6 ms a frame, of which the sky is 0.7 ms at the most; what takes the rest was not measured.
- **A GPU time on the tablet is not a cost alone.** The station's pass, whose work did not change, took 2.6 ms in the drag where it had taken 1.6, while the frame stayed near 13 ms. The GPU most likely lowers its clock when a frame leaves it time; its clock was not read. The frames a second are the surer figure.

Whether the clouds look as they did is the owner's to judge.

## Amended, 29 December 2026: the new look (D460)

**The star's edge light is three glows about one point** 6% of the way beyond the edge, at 115%, 44% and 12% of the view's smaller side. Veil stands close to that edge on the phone, where the light is held by AC-9 and AC-11. The pictures the owner chose from had the middle and small glows at 0.13 over 55% and 0.32 over 17%; there the weakest tag was at 3.7:1, on the first view as it stood before the fix below. As built, by `Tools/ScreenPreview/MapMetrics.py` on the software preview, on day 2 at 08:26:

| Device, the first view | Veil against its sky (AC-9, at least 1.3) | The weakest tag, without its halo (AC-11, at least 4.5:1) | The clouds' 98th percentile (AC-6, at most 28) |
|---|---|---|---|
| Phone | 2.00 | 5.3:1 | 8.7 |
| Tablet | 1.74 | 8.0:1 | 18.2 |
| Desktop | 1.87 | 9.1:1 | 19.2 |

**The first view is composed for when it is seen.** M26's composition was worked out at the launch, for the glide onto the base, and kept. A map first opened hours later was turned to where the moons' line had been, and on the phone Cradle was off the view, before this change as well as after it. It is now worked out again when the map is first opened an hour or more on. `TheMapFirstOpenedHoursOnShowsTheHomeGroupAsItStandsNow` holds it at 6, 13, 27 and 40 hours on three devices.

**A ring is drawn in up to twelve shades,** each a polyline that starts where the last ended, with no gap between them. **A trail** is 72 chords, each twice: a line and a faint glow under it.

**What it adds to a frame,** in shapes and pieces of text on the draw list, before and after, by the preview's driver:

| View | Before | After | With Light on |
|---|---|---|---|
| The phone, the first view | 386 | 700 | 889 |
| The tablet, the first view | 587 | 914 | 1189 |
| The desktop, the first view | 592 | 935 | 1258 |
| A laptop's window, the first view | 625 | 952 | 1227 |
| A laptop's window, a ship in flight | 1127 | 1211 | 1342 |

What that costs in time was not measured on a device.

**The framed tag's plate** is the ground at 80%, so its words need no halo.

**On a phone turned to landscape** the home base's framed tag may find no room at the opening view, 24.6 mm of map high, and is then left off. Its ring and its house still mark it.
