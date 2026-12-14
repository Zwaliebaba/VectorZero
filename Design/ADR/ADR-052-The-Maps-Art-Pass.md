# ADR-052 — The map's art pass

Status: accepted, 10 December 2026, with PR 4 of `Design/Overhaul.md` 2.19. It holds the system map to 2.19's checklist, AC-1 to AC-20 (D223), on ADR-049's camera, ADR-050's continuous map and ADR-051's detail by approach. The captures go to the owner, side by side with the approved mockups `Design/Mockups/D200/1-full-system-desktop.png` to `4-hollin-group-phone.png`.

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

The owner answered what PR 4 left open on the same day, with the captures beside the mockups (D226 to D232, `Overhaul.md` 2.19, "Questions after PR 4"). This is what changed.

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
- A sky brighter or busier than the approved mockups: AC-1, AC-4 and AC-6 now hold it to them (D226).
