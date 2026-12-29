# ADR-043 — The star, and its light on the planets

Status: accepted for review, 8 December 2026. D189 (`Game/Playtest-8-December.md` 2.17): the star looks natural and powerful, and the planets are lit from it. It follows ADR-041, whose planet shader it is modelled on, and amends it (below).

## Context

The owner's words, playtesting on 8 December: the planets look really nice, but the sun still looks like a kind of flat disk; make it look really natural and powerful.

On the system map the star was drawn by the shapes pipeline in three shapes:
- two alpha-blended glow discs;
- `FillStar`, kind 12 of `ShapePS.hlsl`: a disc lit from the viewer, with a fixed noise for texture.

Nothing on it moved, and the frame had no time to move it by.

The planets were already lit from the star on the map. `MapScreen` turns the world's direction from each body to the star through the map's camera (`Camera::ToView`) and hands the light's three parts to the planets pipeline, its side in the kind (13 or 14). That is exact for a body drawn where it is, since the camera is orthographic. It was not exact for a group's mark moved off its place to keep clear of another. The outpost's large planet was lit by a fixed key from the upper left, wherever the star was.

## Decision

### The stars pipeline (D189)

**`NeuronClient/Shader/StarPS.hlsl` is a new pixel shader, with two pipeline states of its own.** It pairs with `ShapeVS.hlsl` and reads the shapes' instance record, so the frame uploads nothing new and `ShapeInstance` stays 48 bytes. This follows ADR-041's pattern:
- `Renderer` creates `m_starPipeline` from the shapes' vertex shader and `g_StarPS` with premultiplied alpha, as every other pipeline blends.
- It creates `m_coronaPipeline` from the same two shaders with **additive** blending: colour `ONE + ONE`, and alpha `ZERO + ONE`, so the target's alpha is kept.
- `DrawList::FillPhotosphere` adds an instance of kind 15, `Photosphere`, in a batch of its own kind, `BatchKind::Stars`. `DrawList::AddCorona` adds one of kind 16, `Corona`, in `BatchKind::Coronas`. `Append` keeps both batch kinds.
- `NeuronClient.vcxproj` compiles the shader by `FXCompile` at shader model 6.7, with warnings as errors, as the other five are compiled. Its header, `CompiledShader/<Configuration>/StarPS.h`, is build output that only `Renderer.cpp` includes.

One shader draws both kinds, chosen by the kind, so the two share their noise. A branch on a value that is the same for every pixel of an instance costs nothing measurable.

**The photosphere (kind 15).** The quad is the disc. Each item below is in the shader:
- **Limb darkening by the quadratic law**, I(μ)/I(1) = 1 − a(1 − μ) − b(1 − μ)², where μ is the cosine of the angle between the line of sight and the surface's normal. It runs per channel:

  | Channel | a | b | Limb, of the centre |
  |---|---|---|---|
  | Red | 0.38 | 0.20 | 0.42 |
  | Green | 0.47 | 0.23 | 0.30 |
  | Blue | 0.58 | 0.27 | 0.15 |

  Green's limb at 0.30 of the centre is about where the Sun's visible limb is. The coefficients are chosen to look right, not fitted to a measured spectrum. Blue darkening most is what makes a real limb redden.
- **The colour shifts** from white-yellow at the centre (1.00, 0.97, 0.86) to deep orange at the limb (1.00, 0.50, 0.14), as (1 − μ)^1.1.
- **Granulation:** cellular noise, about 12 cells across a radius on the sphere's surface. Each cell is bright, and the lanes between cells are dark. Each cell's centre wanders and its brightness swells and fades, so the cells boil. Its contrast falls toward the limb, where the surface is seen edge on. A slow, broad mottle lies over it.
- **Faculae:** bright patches that show near the limb.
- **Four faint spots,** each a darker umbra in a lighter penumbra with a ragged edge. They sit at fixed places on the surface.
- **Rotation:** the surface turns about its upright axis once a period, and the granulation, faculae and spots all turn with it.

**The corona (kind 16).** The quad is its reach. The record's `radius` is the disc's radius in pixels, and its `padding` is the strength, from 0 to 1. The corona has three parts:
- a steep fall from the limb, exp(−9(r − 1)), with r in disc radii;
- a softer glow, r^−2.4, streaked into streamers by noise along each direction from the centre;
- a thin bloom just inside the limb.

The streamers drift slowly. The colour goes from pale gold at the limb to orange further out. Everything fades to nothing before the quad's edge.

**The time is a packed instance field, not a per-frame constant.** It rides in the record's `thickness`, which neither kind needs:
- The value is wall-clock seconds into a period, `STAR_PERIOD_SECONDS`, of 3,600 s.
- `DrawList` wraps the time into that period in double before narrowing it to a float, so the float holds it to better than a millisecond.
- Every motion in the shader turns a whole number of times a period, so the wrap is seamless. The surface turns once, each granule lives 300 to 303 cycles, and the streamers drift 4 times.

The root signature's constants stay visible to the vertex shader alone, and `Renderer::Record` is unchanged. A per-frame constant would have needed a change to the root signature and to `Record`'s signature, and a time the renderer does not otherwise have.

### Drawing order and the labels

**On the system map, the star is drawn where the old one was:**
1. after the grid and the orbits;
2. the photosphere, then the corona added over it and round it;
3. then the marks, the planets and the labels, which cover it.

**The corona's reach is fixed on the screen.** It reaches 2.4 times the disc's radius plus 6 mm on the screen. The disc itself is a fixed 9 mm at every framing (`STAR_RADIUS_MILLIMETERS`), so the corona is the same size whether the map shows the inner system or is zoomed out past Tessaly Reach. That is what keeps the star reading as the system's light source when zoomed out. The star is not drawn in the home group's framing, where it is off the map. Nothing there stands in for it: the planets' lit sides face it.

**A label over the corona sits on a near-opaque plate.** In the system screen's form, a label is drawn on a plate of the background colour at 0.82 alpha (D178). A plate that comes within the corona's reach is drawn at `CORONA_PLATE_ALPHA`, 0.96, so the corona under it adds at most 4% of its light to the label's background. The corona is additive, so it can brighten what is under it but never covers it. Because it is drawn before the labels, every label's text sits on top of it.

The previews show this at every framing: `VALEN · System primary` beside the disc, and Hollin's and Tessaly's labels in the inner system. The desk's form (`SeatScreens`), whose labels have no plates, is being retired, and is not treated here.

### The planets lit from the star

**On the map, the light's bearing is the screen's.** The light's part across the screen keeps the world's length from `Camera::ToView`, and its part toward the viewer and its side (13 or 14) are kept too. Only its direction across the screen is turned, so that it points from where the body is drawn to where the star is drawn. For a body drawn at its place this changes nothing, because the camera is orthographic. For a group's mark moved to keep clear of another, the terminator now faces the star from where the mark actually is.

**The outpost's planet is lit exactly as the map lights it.** The owner decided this, under D193's principle that everything shown follows the right physics. `SystemScreen` takes the world's direction from the outpost's body to the star and turns it through the map's tilt, as `Camera::ToView` does:
- the right part is the world's x;
- the up part is the world's y times the sine of the elevation;
- the part toward the viewer is minus the world's y times its cosine.

It hands all three to `BaseScreen::FaceStar`. There is no key light and no part toward the viewer of its own.

So the outpost shows the map's phase. With Cradle out along the line from Valen, as at the start of the run, Cradle is half lit: its terminator crosses the middle of the disc, facing the star's bearing. The star is never on the outpost's screen.

Outside the system screen, the developer's base view over the fixture keeps the fixed key from the upper left, since it has no star to face.

`PlanetPS.hlsl` and `ShapeInstance` are unchanged. The planets pipeline already took a light of three parts, which `FillSurface` packs into the record's `thickness`, its `padding` and the kind.

### The frame's cost

**The map still idles.** The window draws only on input, a resize, or a timed request (`Window::RequestRedrawAfter`):
- While the star is on the map, `SystemScreen` asks for the next frame `STAR_FRAME_MILLISECONDS` after this one: 250 ms, four frames a second.
- That lasts `STAR_AWAKE_MILLISECONDS`, 60 s, after the last input of any kind.
- After that the star's clock stands still at that moment, and the map is drawn again only when its own clock asks: once a minute, or when something moves half a pixel.
- Any input wakes the star, and its clock jumps on to the wall's.
- With the star off the map, in the home group's framing or on the Outpost tab, nothing animates and no frame is asked for on its account.

The rate and the minute are chosen, not measured. Four frames a second is enough for a boil that changes a granule over about 12 s, and it never brings a full-rate redraw: a glide at 60 frames a second keeps its own pace while it runs. **The GPU cost of the two shaders has not been measured** on any device; the device run below is where it would be.

### The preview

`Tools/ScreenPreview/Render.py` mirrors `StarPS.hlsl` in numpy, as it mirrors `PlanetPS.hlsl`:
- kind 15 is alpha-composited;
- kind 16 is added to what is under it, clipped at white, as the additive pipeline does.

The driver's wall clock starts at 1,000 s and moves only on a `wait` action, so the pictures are reproducible.

### Tests

`DrawListTests` covers:
- the photosphere's and the corona's batches and packing;
- the time's wrap, both past a period and before its start;
- the strength's cap;
- `Append`.

`SystemScreenTests` covers:
- the star's frame every 250 ms on the map;
- the clock as the wall's;
- the map idling, and the star standing still, a minute after the last input;
- an input waking it.

The test that went out to the map after a glide now expects the star's frame rather than none.

## What it forecloses

- **Two more pipeline states are bound each frame the star is drawn.** That makes four pipelines bound wherever the map shows a star and a planet. It is the cost ADR-041 named for surfaces, twice more.
- **A corona is additive, so it can only brighten.** A dark label over it relies on its plate, and a label drawn without a plate within its reach would be washed out.
- **The time has no field of its own.** The star's kinds use `thickness` for it, so a star that also needed an outline, or a second parameter beyond `radius` and `padding`, needs a record of its own.
- **The star stops boiling a minute after the last input.** A player watching without touching sees it stand still. That is the price of a map that idles on a tablet's battery.
- **`ShapePS.hlsl`'s kind 12 and `DrawList::FillStar` are gone.** ShapeKind 12 is left unused rather than renumbering 13 to 16.

## Not done here

- **The renderer has not been run here.** There was no Windows machine. The shader and its two pipelines compile and draw for the first time in CI's build and its WARP smoke test.
- **The shader was checked here only by glslang's HLSL front end,** which compiles it to SPIR-V without an error. DXC at shader model 6.7 with warnings as errors, as CI builds it, has not seen it.
- **There is no device run on ARM64,** and no measure of what the four frames a second cost on a tablet's battery.
- **The star in the pictures is the numpy mirror,** not the shader.

## Amends

**ADR-041.** Two of its statements change:
- Its planets are lit from the star's bearing on the screen, not from the world's direction alone.
- The outpost's planet is lit from the star exactly as the map lights it, rather than by a fixed key.

ADR-041 carries a note saying so.

## Amended

**By D197, 8 December 2026: the star scales with the map.** The section "The corona's reach is fixed on the screen" no longer holds as written.

**The radius.** `StarRadiusMillimeters(home, view)` in `MapScreen.h` gives the star's radius from two widths: the home framing's and the current view's. It is `STAR_HOME_RADIUS_MILLIMETERS` (9) times their ratio, clamped to `STAR_SMALLEST_RADIUS_MILLIMETERS` (2) and `STAR_LARGEST_RADIUS_MILLIMETERS` (18). A width that is not positive gives the home radius.

**The home framing.**
- In the system screen's form, it is the inner system, `HomeFraming(InnerSystem)`, which the map opens on.
- In the Desk's form, it is `FramingKind::Neighborhood`, the first of its three framings. The Desk opens on a view fitted to what is happening, so it has no fixed home.
- Anchoring the Desk on the whole system instead put the star at its cap at the Desk's usual views. There it covered the zoom buttons, and two `MapScreenTests` failed.

**One size, used everywhere.** `MapScreen::Show` works the radius out once per frame and uses it for:
- the photosphere;
- the corona;
- the star's label and its mark rect;
- the obstacle rects that keep group marks, far-place pointers and labels clear of it.

**The corona's reach scales with the star.** It is 2.4 radii plus `CORONA_REACH_MILLIMETERS` (6) times the star's radius over 9 mm, so it stays 3.07 radii at every size.

**The figures are chosen, not measured.**
- The cap was picked from the previews. At 24 mm, two steps of + filled a phone's map. 18 mm is exactly one step of + from the inner system.
- In the system screen the map widens to at most 1.5 times the inner system (D176), so the star is never smaller than 6 mm there. The floor binds only on the Desk's map.

**Tests.**
- `StarRadiusTests` checks that the radius is 9 mm at the home width, never grows as the view widens, and is clamped at both ends.
- `SystemScreenTests.TheStarScalesWithTheZoomFromNineMillimetresAtTheInnerSystem` checks the drawn star: 9 mm on the opening map, smaller after −, and the cap after several +. It also checks that the corona's reach keeps its ratio.

**By D199, 8 December 2026: every disc by true radius.** D197's `StarRadiusMillimeters` and its 2 and 18 mm clamp on the star alone are replaced, so the star and every body follow one rule. These functions are in `MapScreen.h`:
- `MapZoom(home, view)` is the home width over the view's, held between `MAP_ZOOM_SMALLEST` (0.2) and `MAP_ZOOM_LARGEST` (6).
- `DiscRadiusMillimeters(radiusKm, zoom)` is `DISC_CAP_MILLIMETERS` (18) × tanh(gain × (radius / 696,000 km)^0.3 × zoom / 18). The gain is 18 × atanh(9/18) = 9.89, which puts the Sun's radius at 9 mm at a zoom of 1. It is strictly increasing in the radius at every zoom, and below 18 mm.
- `HitRadiusPixels(disc, target)` is the larger of the disc and half a target. It goes to `Ui::Mark`, so a small disc still answers a full target.

**The radii are in the model.**
- `StarSystem` holds a star radius, a `primaryRadiusKilometers` per group (the body at its centre that it is named for, as Hollin) and a `radiusKilometers` per body.
- They are set with `SetStarRadius`, `SetPrimaryRadius` and `SetBodyRadius`, from `Tuning.h`'s `*_RADIUS_KILOMETERS`.
- Zero is not modelled. The map then uses `UNMODELLED_STAR_RADIUS_KILOMETERS` (the Sun's) and `UNMODELLED_BODY_RADIUS_KILOMETERS` (1,000), as Arden does.
- Nothing is saved: the radii are rebuilt with the system, as its orbits are.

**What the map does.**
- A group with a primary is drawn as one world only when every moon is within a target of its centre. It is drawn there, at the primary's size, with the primary's look (D196).
- A group whose moons are drawn apart draws its primary at its centre by the same rule. On the system screen the primary has its surface; on the Desk it is a sphere. The primary's disc is an obstacle for the labels.
- The star's corona keeps its 3.07 radii.
- The Desk's home framing stays `FramingKind::Neighborhood`.

**Tests.**
- `MapScreenTests.DiscRadiusTests`:
  - Valen, Hollin, Veil, Cradle, Tessaly Reach and Marrow keep their order at the zoom's two ends and at 1;
  - the sun is 9 mm at home, with Hollin and the moons clearly smaller;
  - the curve is strictly increasing and under the cap;
  - the zoom is held at both ends;
  - the sun never grows as the view widens;
  - a mark's hit radius is never under half a target.
- `SystemScreenTests.TheStarScalesWithTheZoomFromNineMillimetresAtTheInnerSystem` checks 9 mm on the opening map, smaller after −, and the held zoom's size after six steps of +.

**On a phone (D199, the owner's answer).** The phone is the one-column size class (`SizeClass::OneColumn`). Three things change there:
- **The zoom is held lower.** `MapZoom` takes the largest zoom, and the map passes `MAP_ZOOM_LARGEST_PHONE` (2) instead of `MAP_ZOOM_LARGEST` (6).
- **The home group's framing has more room.** `MapScreen::HomeFraming(HomeGroup)` widens it by `HOME_GROUP_PHONE_ROOM` (1.5).
- **The far places' pointers keep clear of a group's primary,** as they keep clear of the star.

Both figures were picked from the previews:
- At a zoom of 6 or 3, the moons met Hollin's disc.
- At 2 they did not, but the moons still sat about 7 mm from the map's left edge. Their labels, centred above and below, had no room on any side, so the framing was given the extra room.

With both:
- Veil and Cradle are labelled.
- The Marrow and Tessaly Reach pointers sit above and below Hollin.
- Hollin is 9.3 mm, and the moons 3.6 and 3.2 mm.

`DiscRadiusTests` checks the phone's held zoom at both ends, that it is below the general one, and that the order holds at it.

