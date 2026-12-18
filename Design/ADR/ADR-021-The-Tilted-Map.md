# ADR-021 — The tilted map: projection, picking and the cues of depth

Status: accepted, 5 December 2026. Tasks: MvpPlan S5.4, and the view's half of S5.5. Amends ADR-017.

## Context

On 5 December 2026 the owner judged the map of S5.1 too flat, and decided D59:
- an orthographic view tilted about 35° that opens tilted, with a Flat toggle back to today's map;
- four cues of depth: lit spheres, a grid on the plane, shadows under ships and contacts, and the far side dimmer;
- the scale bar in Flat only;
- taps and labels on projected positions;
- after G1, real height (S5.5), for which the view has to be ready now.

ADR-017 built the map in two dimensions: a camera that subtracts its centre in double, lines clipped in double, and large circles drawn as the arc in view. This ADR keeps all of that and adds a tilt. It settles what the decision left to the code:
- the axis of the tilt;
- how a touch finds the plane again;
- how a sphere is shaded without a new pipeline;
- what each cue looks like.

## Decision

### The projection

`NeuronClient::Camera` projects a three-dimensional point. `WorldPoint` gains `z`, the height above the plane of the system, which is zero for everything until S5.5. The camera looks at the plane from an elevation `e`, and is orthographic: a mark is drawn the same size near or far.

For a point `p` and the camera's centre `c`, both in double:
- `right = p.x − c.x`
- `up = (p.y − c.y)·sin e + (p.z − c.z)·cos e`
- `depth = (p.y − c.y)·cos e − (p.z − c.z)·sin e`, away from the viewer.

The pixel is `(W/2 + right·k, H/2 − up·k)`, for `k` pixels to the metre. The subtraction is done first and in double, as in ADR-017, so the precision argument there holds unchanged.

- **The axis: azimuth 0°, by the owner's answer of 5 December 2026.** The view tilts back about the screen's horizontal and never turns: x stays across the screen, and north is up and away. Toggling Flat is a pure tilt, with nothing rotating.
- **The elevation** is `MAP_TILT_ELEVATION_DEGREES`, 35°, in `Tuning.h`. Flat is exactly half pi, and the camera then holds `sin e = 1` and `cos e = 0` exactly rather than computing them. Flat is therefore today's map to the last bit, and every test of ADR-017 runs unchanged against it.
- **The inverse, for touch.** `Camera::ToPlane(pixel, z)` finds the point at height `z` drawn at a pixel:
  - `x = c.x + right`;
  - `y = c.y + (up − (z − c.z)·cos e) / sin e`.

  The map's zoom and pan work on the point of the plane under the finger. A drag carries that point with the finger, and a zoom keeps it under the pivot, tilted or flat. A tap is matched against the marks where they are drawn: `MarksUnder` and the kit's own targets already work on screen positions, so the chooser of ADR-017 is unchanged.
- **Circles of the plane are drawn as their ellipses.** `Camera::CirclePolyline` works in the circle's own plane, in pixels before the tilt. There the view is a rectangle `W` wide and `H / sin e` tall, and the circle is a circle. It finds the arc in view by ADR-017's method, then tilts each point.
  - The chord tolerance holds on the screen, since the tilt only shortens what a chord strays by.
  - Flat may still draw a small circle whole with the pipeline's circle. Tilted, every circle of the plane is a polyline, because the pipeline has no ellipse.
- **Depth** is used only to dim the far side and to draw the far marks first; nothing is sorted for occlusion.
- **Framing.** A framing is fitted with the map's aspect times `sin e`, because the plane in view is deeper than the map is tall.

### The cues of depth

- **Lit spheres.** The shapes pipeline gains a sphere: `ShapeKind::SphereFront` and `ShapeKind::SphereBehind`, drawn on the existing quad and in the same batch. No new shader pair is added.
  - `ShapePS.hlsl` shades the disc with Lambert's law and an ambient share of 0.22, so that the dark side still shows.
  - The light's right and up parts travel in the instance's `thickness` and `padding`. Its part towards the viewer is rebuilt from them, and its sign comes from the kind. `ShapeVS.hlsl` now passes `padding` through.
  - A body is lit from Arden at the middle of the system, as the camera sees that direction. Arden is a sphere lit straight from the viewer, which gives it a darker rim.
  - Flat, a body is lit from the side, so its terminator is a straight line across it.
- **The grid** (`GameApp::GridFor`) is drawn only when tilted.
  - Its lines are at whole multiples of a round length, so they hold still as the view moves. The length is the scale bar's 1-2-5 length for a view half as long as the plane in view, measured along whichever is longer, its width or its depth.
  - Each line is cut into twelve pieces, and each piece fades from full strength at the near edge of the view to a sixth of it at the far edge.
  - No direction has more than 48 lines.
- **Shadows.** Each ship, contact and the seat is drawn over a shadow on the plane.
  - The shadow is a disc twice the mark's width, seen at the tilt, drawn as a capsule as thick as the disc is seen deep.
  - It is drawn in the mark's own colour at three tenths of its strength. Space is drawn nearly black, and a dark shadow on it could not be seen; the first software preview showed exactly that.
  - Today every z is zero, so the shadow lies under the mark and shows round its edge.
  - Flat draws none.
- **The far side dimmer.** Tilted, anything beyond the middle of the view keeps less of its colour with its depth: down to `MAP_FAR_SIDE_DIM_PERCENT` (30) less at the far edge of the view, and no less beyond it.
  - The near side keeps all of its colour, and so does everything in Flat.
  - It applies to marks, plans and a track's geometry. Labels are never dimmed.
  - In S5.5 the same rule dims anything below the plane, since depth grows by `−z·sin e`.

### The scale and the labels

- **The bar is Flat only.** Flat draws ADR-017's bar, "1 AU · 8.32 light-minutes". Tilted, the bar's place says what one grid square is: "Grid squares: 1 AU · 8.32 light-minutes". Every distance and delay written elsewhere is unchanged.
- **Labels** are placed from the projected marks, at both settings, by `PlaceLabelsClear`, beside `PlaceLabels` in `MapLabels`. It refuses a side that would cover any drawn mark, Arden's sphere among them, or that would run past the edge of the map. A label with no clear side is not drawn, and its mark keeps its target, so a tap still names it (UIDesignSystem.md 7).
  - The first previews showed why. "Contact 11 · Held" was drawn across Arden at the whole system. At Home, the same label and "Home Guard · presumed" were placed past the right edge and dropped there, while a clear left side went unused.
  - `PlaceLabels` keeps its signature and is now `PlaceLabelsClear` with no edge and no marks, so S4.12 can move both into `NeuronClient` as one family.
  - *Amended by ADR-022 (S4.12):* the two are now one function, `NeuronClient::PlaceLabels(marks, labels, sizes, gap, bounds)`, which also tries above and below and reports a label with no room. `PlaceLabelsClear` is gone.
- **Marks are drawn far side first,** so that a nearer one is drawn over a farther one.

### The controls

The zoom row gains a button that names what it does: "Flat", or "Tilt" to go back. It keeps the centre and the width, so the point in the middle of the view stays there. "Centre on it" now puts the chosen mark in the middle by its position on the plane, at either setting.

### Ready for height (S5.5)

Every point the map draws already goes through the three-dimensional projection, with z = 0. When S5.5 gives bodies inclined orbits and ships three-dimensional flights, a mark is drawn at (x, y, z) over its shadow at (x, y, 0). The map will draw a line between them. The far side dims what is below the plane, and `ToPlane` finds a point at any height. S5.5 writes its measurement of how far distances and delays move into this ADR.

### Readings, accepted by the conductor for the owner on 5 December 2026

- **(a)** Far-side dimming is by depth beyond the view's centre; labels are never dimmed.
- **(b)** The shadow is a capsule under the mark.
- **(c)** The sphere is a kind in `ShapePS`, not a new shader pair.
- **(d)** The grid is a 1-2-5 grid with the caption "Grid squares: …", and Flat is exactly today's map.
- **(e)** A bounded track's circle is an outline only when tilted, because the pipeline has no filled ellipse.
- **(f)** The pictures of the map with this change are previews rendered from its draw list in software, and are labelled as such.
- **(g)** A bound group's centre is not marked: the map draws its bodies only, as S2.5 and S5.1 do. The owner answered so on 5 December 2026.

## How it was checked

The portable parts were compiled and their tests run on Linux before CI:
- the camera, the draw list, `MapCamera`, `MapMarks`, `MapLabels` and the seat screens;
- under GCC 13, also with the address and undefined-behaviour sanitizers;
- under Clang 18 at `-O2` with AVX2 and FMA contraction allowed.

`MapScreen.cpp` and the shaders' C++ side were checked there for syntax. The HLSL is compiled only by CI's `FXCompile`.

The tests hold:
- the projection, and its inverse onto the plane and above it;
- depth;
- a circle of the plane drawn as its ellipse, to 10⁻⁴ of its radius;
- a 36 AU orbit, seen 100 km wide and tilted, as a run of pixels within a quarter of a pixel of a straight line;
- pan and zoom holding the point under the finger at both settings;
- S5.2's zoom from the Pale to Halla, no frame moving Halla by more than a twentieth of a pixel, at both settings;
- the grid at whole multiples, fading, bounded on a tall map, and absent in Flat;
- the far side dimmer;
- a lit sphere's packing;
- labels clear of their marks and of one another, at two framings and both settings.

## What it costs

- **A distance is harder to read when tilted.** Flat answers that, and the bar is gone from the tilted view.
- **Every orbit is a polyline when tilted,** up to 257 points each, and the grid adds up to about 1,150 short strokes a frame at the most. The usual count is a few hundred.
- **A lit sphere is one more branch in the shapes pixel shader.** It costs nothing for the other shapes.
- **The light's sign is in the shape's kind,** two values for one shape, because the instance has no spare float left.

## What it forecloses

- Perspective, a free tilt, and rotation about the vertical (D59).
- Height that does anything but change distance, travel time and light delay (D59).
- A shader of its own for spheres while the shapes pipeline can carry them.

## What it amends in ADR-017

- The scale bar is drawn only in Flat.
- A circle is drawn whole only in Flat.
- `Camera` projects three-dimensional points from an elevation; looking straight down, it is ADR-017's camera exactly.
