# ADR-045 — The 3D system view: its camera and its renderer

Status: accepted for review, 8 December 2026. This is D200, as `Game/System-Map-Look.md` 2.18 has it. It is built in slices, and this record grows with them.

It supersedes, for the system screen:
- ADR-040's 2D map;
- D199's size curve, as ADR-043 records it.

The Desk's map (ADR-021) is unchanged until the Desk is retired.

## Context

The owner approved a 3D system view at true distances. Its parts:
- a perspective camera that tilts and turns;
- bodies as lit spheres, sized by a rule with no cap;
- rings that fade by their size;
- a star that is always findable;
- a procedural nebula and starfield;
- compact tags;
- touch gestures for turning and tilting.

The map in use today has two parts:
- `MapScreen`, over `MapCamera` and `NeuronClient::Camera`, an orthographic camera at a fixed elevation;
- the shapes pipeline with its planets and stars pipelines (ADR-041, ADR-043).

Two conditions shape the build:
- **The game must stay playable after every slice.** The present map stays until the new view replaces it.
- **Only what the seat knows may be shown (D58).** The first mockups counted the raiders' base, which the seat does not know on day 2.

## Decision

### The camera

**`NeuronClient::PerspectiveCamera` is a new engine class.** `Camera` stays as it is for the Desk and the outpost. The new class looks at a focus, a point of the plane z = 0, and has:
- a vertical field of view of 30°;
- a tilt from the plane's normal, held to [20°, 75°] (`TILT_LEAST_DEGREES`, `TILT_MOST_DEGREES`), 64° by default since D460, 55° before;
- a turn about the normal through the focus, all the way round;
- a scale at the focus, in world units per pixel. This sets the camera's distance from the focus, so that the view is the scale times the viewport wide at the focus.

**Precision.** Positions are double, relative to the focus. A point is turned into the camera's frame in double, and narrowed to float only as a pixel. So a moon 2 million km from Hollin, which is 8.6 AU from the origin, lands on the right pixel, as ADR-017 has it for the flat map.

**What it gives:**
- a point's pixel and depth;
- the plane point under a pixel, for picking and for a zoom or a pan about a finger;
- the pixels of a world length at a depth;
- the camera's basis, right, up and toward the viewer, in world terms, for shading and the backdrop.

**`GameApp::SystemCamera` holds the system view's camera state, as `MapCamera` does for the map:**
- **The focus** is an offset from what it follows, held in double. It follows a body or a group's centre as it moves, and it is freed by a pan.
- **The scale** is in metres per millimetre of screen, between 10^6 (close on a moon) and 3.5 × 10^10 (the full system). That is a range of 35,000.
  - The widest is the full system with room round it, 118 AU across, which is 3.5 × 10^10 on a 508 mm desktop. A narrower view widens further, so that it holds the full system too: about 2.5 × 10^11 on a phone's 70 mm (slice 4).
- **The tilt and the turn.**
- **Recenter** returns the focus to the home group, the tilt to its default and the turn to 0.

### What is drawn, and from what

**`GameApp::SystemScene` builds the view's contents each frame, as plain data:**
- discs, each with a position, a drawn radius, a palette and a light;
- rings;
- point markers;
- tags, with the bodies folded into their primaries.

`SystemView` draws what `SystemScene` builds, and its tests read the same data. So the rules are tested without a GPU. The rules are 2.18's:
- **The size rule:** 5 mm × (R/R☉)^0.42 × (S_ref/S)^(1/3), and never less than the true size, with no cap.
- **Point markers** below 0.6 mm.
- **Rings** fade between 12 px and 40 px across, and again between 12 and 40 screen widths.
- **A moon folds into its primary** when its disc would touch the primary's.
- **Tags** try right, left, above and below in turn.

**`SystemScene` reads only the seat's known system.** That is `SeatFeed::system`, the system the seat's brief names, as `MakeSystem` builds it on the client, with what the seat's view has heard. It is never the world's truth: `GameLogic` is not reachable from `GameApp` (ADR-001), and the scene takes no other input. On day 2 Valen's known system is Hollin's group (Cradle, Veil), Marrow and Tessaly Reach, so Hollin folds to "3 moons". A known-only test asserts that.

### The renderer

**It keeps the shapes pipeline's instance record, `ShapeInstance`, at 48 bytes, and its vertex shader.** Every new draw is a shape instance in a batch of its own kind, as ADR-041 and ADR-043 laid down. There are no new packages: bloom, the nebula and the starfield are all procedural in HLSL, compiled by `FXCompile` into `CompiledShader` headers (R14).

**Bodies are sphere impostors from the planets pipeline (`PlanetPS.hlsl`), turned to the world.**
- The shader rebuilds a pixel's normal in view terms, as now, and turns it into the world with the camera's basis.
- So its palettes (D181, D194, D196) are laid on the body's own sphere, and Hollin's bands lie along its equator, in the plane, at every tilt and turn.
- The light comes from the star's true direction, packed as now, in view terms (D189, D193).
- The night side keeps 3.5% of full light, the planets shader's existing term (2.18).

**The basis is three root constants per surface batch, not a per-instance field.** There is no room in the 48 bytes for it:
- The root signature's constants grow from 4 to 16 floats: the viewport, the time, and the camera's right, up and toward vectors. They become visible to the pixel shader as well as the vertex shader.
- `DrawList::SetViewBasis` records the basis for the surfaces and backdrop batches that follow it. The renderer sets it before each such batch, which is one `SetGraphicsRoot32BitConstants` call.
- The identity basis, which is the default, reproduces today's drawing exactly, so the outpost and the Desk are unchanged.

**The star is `StarPS.hlsl`'s photosphere and corona (D189), unchanged.**
- Its bloom is the corona's reach, drawn larger: up to 8 radii, so the star is the brightest thing on screen at every zoom.
- Off the view, a corona instance centred beyond the edge it lies past lets its light rise from that edge, with the tag "VALEN 8.6 AU".
- There is no post-process pass and no extra render target.

**The backdrop is a new pixel shader, `BackdropPS.hlsl`, with a pipeline of its own:**
- one full-screen shape instance, kind 17, in `BatchKind::Backdrop`, drawn first;
- a nebula of three octaves of warped value noise, in dim violet and teal;
- a starfield from a hash grid, points with a power-law brightness.
- Both are laid on the view's direction from the basis, so they turn with the camera's turn and tilt, and do not move with a pan or a zoom: they read as far away.

**Rings, routes and tags stay on the shapes and text pipelines.** A ring is projected on the CPU in double, as `Camera::CirclePolyline` does today, adapted to perspective, and drawn as segments.

**Draw order is far to near, with no depth buffer.**
1. the backdrop;
2. the rings;
3. the star;
4. the discs, sorted by depth;
5. the markers;
6. the tags.

### Touch and keys

**`NeuronClient::GestureRecognizer` learns a two-finger twist and a two-finger tilt.**
- **Classifying.** Until the two fingers have moved 8 mm between them, a two-finger gesture is unclassified. It is then classified by what dominates:
  - the change of the distance between them is a pinch;
  - the change of the angle between them, as an arc at their spread, is a twist;
  - a common vertical movement, with little change of spread or angle, is a tilt.
- After that it stays that gesture until the fingers lift.
- **The events.** `InputKind::Twist` carries an angle in radians, and `InputKind::Tilt` a vertical movement in pixels, beside today's `Pinch`.
- **The keys and the mouse:**
  - Q and E turn;
  - R and F tilt;
  - a right drag turns across and tilts up and down;
  - the wheel and + and − zoom;
  - the arrows pan;
  - Home recenters.

### The cost of a frame

These are **estimates, unmeasured until the owner's device run**, for a phone-class GPU of about 2 TFLOPS (Adreno 7-class, or Snapdragon X's GPU, which is larger). The figures are the pixel shaders' arithmetic per frame. Bandwidth and fixed costs are left out.

| Pass | Pixels | Operations a pixel | Per frame |
|---|---|---|---|
| Backdrop, the full screen of a 2560 × 1600 tablet | 4.1 M | ~250 | ~1.0 GFLOP |
| Star and corona, the corona up to 8 radii | up to ~1 M | ~400 | ~0.4 GFLOP |
| Bodies, Hollin at 26 mm and four moons | up to ~0.6 M | ~900 (warped fractal) | ~0.5 GFLOP |
| Rings, tags, shapes | small | | < 0.1 GFLOP |
| **Total** | | | **~2 GFLOP** |

How the frame rate turns that into load, as estimates:
- At the view's resting four frames a second (ADR-043, D189), it is about 8 GFLOP/s, well under 1% of the GPU.
- During a gesture or a glide, at 60 frames a second, it is about 120 GFLOP/s, about 6%. That is high enough that the backdrop could be cached in a texture on a later slice, if the device run shows a cost.

The view still idles as ADR-043 has it: no frame is asked for after a minute with no input.

### Slices

Each slice is one or two pull requests, green on CI, with the game playable after each:
1. **The camera and the gestures:**
   - `PerspectiveCamera`, with projection, picking and tilt held to its range;
   - `SystemCamera`, with the zoom range and following;
   - twist and tilt in `GestureRecognizer`, with a test for each gesture.
   - Nothing in the game uses them yet.
2. **The scene:**
   - `SystemScene` from the known system;
   - the size rule, markers, rings, folding, tags and picking;
   - tests of the order at every zoom, the moon ratios, the known-only rule and picking.
3. **The renderer:**
   - the view basis in the root constants;
   - the impostors on the world normal;
   - the backdrop pass;
   - the star's bloom and its light from the edge.
4. **`SystemView`.** It draws the scene through the camera, and replaces the system screen's map. The previews of the four mockup views are shot on all three sizes.
5. **Touch and keys, wired to the view;** then the device run and G0.

## What it forecloses

- **Two map implementations live side by side until SA.9** retires the Desk's.
- **The surfaces and backdrop batches cost a root-constants call each.** That is fine at today's handful, and the first thing to look at if many are drawn.
- **No depth buffer.** Bodies that interpenetrate on the screen are drawn whole, the nearer over the farther. That is right for spheres that do not truly meet.
- **The sizes are a stated convention (2.18),** so nothing may be computed from a drawn size.

## Done, slice by slice

The first commit was the record and the decision, with no code.

### Slice 1: the camera and the gestures

**`NeuronClient::PerspectiveCamera`** (`PerspectiveCamera.h`, `.cpp`):
- `Frame` sets the focus, the scale in units per pixel at the focus, and the viewport.
- `SetTilt` holds the tilt to [20°, 75°]; `SetTurn` wraps the turn.
- `Project` gives a pixel and a depth; `ToPlane` gives the plane point under a pixel.
- It also gives `PixelsPerUnitAt`, `ToView` and the basis: `Right`, `Up`, `Toward`.
- The camera stands `focal × scale` from the focus, so a unit at the focus is the scale in pixels.
- Everything is relative to the focus in double.

**`GameApp::SystemCamera`** (`SystemCamera.h`, `.cpp`):
- The scale in m/mm is held to [10^6, 3.5 × 10^10], the widest widened for a narrow view in slice 4.
- `Zoom` and `Wheel` keep the point under the pivot.
- `Pan` moves the plane with the finger.
- `Turn`, `Tilt` and `Level`.
- The focus follows the nearest group below 10^8 m/mm, as `MapCamera` follows below its width.

**`NeuronClient::GestureRecognizer`:**
- `Desc::classifyPixels` turns the two-finger classifier on, at 8 mm (`TWO_FINGER_CLASSIFY_MILLIMETERS`).
- At zero, the default, every two-finger movement is a pinch at once, as before. So nothing in the game changes until the view turns it on.
- When classified, the first event carries what the fingers did while they waited.
- `InputKind::Twist`, with `twistRadians` clockwise, and `InputKind::Tilt`, with `delta.y`, are new.
- `Ui`, `BaseScreen` and the input test screen take the new kinds as nothing, or log them.

**Tests:**
- `PerspectiveCameraTests`, seven:
  - the focus and its scale;
  - the plane round trip at a turn;
  - the tilt's range;
  - the turn's wrap;
  - perspective;
  - a moon's pixel 8.6 AU out;
  - the basis.
- `SystemCameraTests`, six:
  - the zoom range;
  - Tessaly in the widest view on day 2;
  - zoom about a pivot;
  - pan;
  - following Hollin;
  - tilt and turn held and levelled.
- `GestureRecognizerTests`, five more:
  - nothing before 8 mm;
  - a pinch with its waiting scale;
  - a twist;
  - a tilt;
  - a two-finger drag that pans.

Nothing in the game uses the camera or the classifier yet, so there are no previews for this slice.

### Slice 2: the scene

**`GameApp::SystemScene`** (`SystemScene.h`, `.cpp`). `BuildSystemScene` takes the seat's known system, the time, the camera, the density, the home body and a text measure. It builds:
- **Discs.** The star, each group's primary at its centre (Hollin), and every body. Each disc has a pixel and a depth, a drawn radius from `SceneRadiusMillimeters`, a point flag below 0.6 mm, and its light from the star in view terms. They are sorted far to near.
- **Folding.** A moon whose disc would come within 3 px of its primary's is folded and counted on the primary's tag: "HOLLIN  · 3 moons". Its primary is its own group's, or its parent group's, as for Marrow.
- **Rings.** Every orbit: round the star, round a parent group's centre, or round a group's centre for a moon. Each is projected at 360 points into runs in front of the camera. It fades in between 12 and 40 px across, and out between 12 and 40 screen widths.
- **The star's edge.** When the star is off the view, its light rises at the edge it lies beyond, with "VALEN  8.6 AU", measured from home. Behind the camera, the direction comes from the view vector.
- **Tags.** They are placed greedily, the star first, then primaries and planets, then moons. Each tries right, left, above and below, clear of discs and other tags. The second line is the distance and light time from home: "home base"; "home group · … from Valen"; or AU and minutes or hours; or million km and seconds.

`SystemScene::Pick` is the nearest drawn disc whose hit radius holds the touch, the hit radius being the larger of its disc and half a target. A folded moon is reached through its primary.

**Tests: `SystemSceneTests`, seven:**
- **The order of true radii.** It holds at 41 scales over the whole range, and in the scenes of the mockups' three zooms.
- **Moon to primary.** Each moon is a quarter to a sixth of Hollin at every scale from 1.5 × 10^6 m/mm out. Closer in, Hollin's true size takes over, 78.6 mm at 10^6, and the moons are smaller still. That is 2.18's true-size floor, and the order holds.
- **The known-only rule.** Day-2 Valen folds "3 moons", with no base disc or ring. The same system with the base added, as the world's truth would be, counts four. That shows the scene draws exactly what it is given, and the system screen gives it only the known system.
- **Picking.** Every drawn disc is picked under its own pixel at the three zooms, and a folded moon through its primary.
- **Moons parting.** Folded at the mid zoom, apart in Hollin's group, where Cradle is tagged.
- **The star's edge light** off the view at the mid zoom, on the left.
- **Rings fading.** Cradle's ring is absent in the full system; Hollin's is absent in Hollin's group.

The game still does not draw the scene, so there are no previews for this slice.

### Slice 3: the renderer

**The root constants** grow from 4 to 16 floats:
- the viewport, the time and a spare;
- the view basis's right, up and toward, each padded to four.

They are visible to both stages (`D3D12_SHADER_VISIBILITY_ALL`). The frame starts on the identity basis. A batch laid on another basis sets the 12 basis floats before it is drawn, once per change.

**`NeuronClient::ViewBasis` and `DrawList::SetViewBasis`:**
- A batch now carries `basis`, an index into the list's `Bases()`. 0 is the identity, which every screen but the 3D view uses.
- `Extend` splits a batch where the basis changes.
- `Append` keeps each batch's basis, and goes back to the basis in force before it.
- `Clear` resets the bases.

**`PlanetPS.hlsl`:**
- The palettes are laid on the body's frame: `normal.x × right + normal.y × up + normal.z × toward`. The system view passes a basis whose y is the plane's normal, so bands and caps sit on the body's pole.
- The light, the rim and the limb stay in view terms. The gas giant's limb darkening now takes μ from the view, not from the surface's frame.
- Under the identity basis the outpost draws exactly as before, as its preview shows.
- The night side keeps the existing 3.5% ambient (2.18).

**`BackdropPS.hlsl`, with a pipeline of its own:**
- One shape instance, kind 17 (`ShapeKind::Backdrop`), in `BatchKind::Backdrop`, from `DrawList::FillBackdrop(rect, focal, tint)`. The focal length in pixels rides in the record's radius.
- Each pixel's look direction comes from the basis and the focal length.
- The nebula is three octaves of noise, warped, in violet and teal over a dark sky, mottled by dust.
- The stars come from a grid of cells on the direction, about 1/60 rad apart. A cell has a star with a chance of 0.45, at a hashed place, with a power-law brightness, a pixel or so wide.
- It is opaque, and drawn first.
- It is compiled by `FXCompile` like the others. No package and no texture are added.

**The preview** follows:
- The driver dumps a batch's basis, as `"v"`, when it is not the identity.
- `Render.py` mirrors the body-frame surfaces and the backdrop (kind 17).

**Tests.** `DrawListTests.AViewBasisSplitsBatchesAndTheIdentityIsTheDefault` checks:
- the batches and the bases;
- the backdrop's packing;
- that `Append` keeps the basis;
- that `Clear` resets the bases.

**Not in this slice: the star's larger bloom and its light at the edge.** They are not shader changes, so they come with `SystemView` in slice 4:
- the bloom is a corona drawn with a larger reach;
- the edge light is a corona centred beyond the edge.

### Slice 4: the view replaces the system screen's map

**`GameApp::SystemView`** (`SystemView.h`, `.cpp`) is the system screen's map now. It keeps the calls the screen made on the flat map's confined form, so the screen steers it the same way: framings, zoom steps, recenter, selection, the legend, a glide's place, what is drawn over it, and the star's clock. It draws, back to front:
- **The backdrop,** on the camera's own basis, so the sky turns and tilts with the camera and does not move with a pan.
- **The rings,** thin, pale and slightly blue, at the scene's fade.
- **The discs, far to near.**
  - The star: its photosphere, then its glow out to 6 radii and 6 mm more.
  - Every body as `FillSurface` on the body basis (the world turned so the plane's normal is the body's y), lit from the star in view terms.
  - A halo where there is air (D194, D196).
  - A point with a ring below 0.6 mm.
  - A far place, outside the home group, faded as last reported, as the flat map drew it (D176, D193's principle): 0.42 of its light, and its tag dimmed.
- **The star off the view:** a warm glow at the edge it lies beyond, and its "VALEN  8.6 AU", slid along that edge until it is clear of the discs. The other tags keep off it.
- **What is on the plane,** from the seat's view and brief only:
  - its orders in flight, dashed;
  - its ships' courses;
  - the tracks' geometry, as the flat map drew it:
    - a held track's course, or its stop;
    - an on-rails track's line inside its corridor;
    - a bounded track's circle;
  - the marks, in the flat map's shapes and colours, now shared in `MapMarks` (`DrawMarkShape`, `MARK_*_COLOR`).
- **The tags:**
  - the scene's;
  - each mark's where there is room;
  - pointers at the edge to far places and contacts off the view (D176).
    - Each is a chevron at the edge, pointing the way, with its tag beside it.
    - The two move together along the edge, a step at a time, until the tag is clear of the screen's overlays, the tags and the drawn discs.
    - A pointer with no clear place is left off.
- **Four corners** round the chosen thing (D178).

**Input:**
- A drag pans the plane.
- The wheel, a pinch, the + and − buttons and keys zoom about the middle (D187).
- A tap chooses, in this order: a pointer at the edge, a mark within half a target, then the body under it by `SystemScene::Pick`.
  - A tap on a group's primary, as Hollin, frames its group, and its moons part.
  - A tap on nothing clears the selection.
- Twist, tilt and their keys come in slice 5.

**Framings (D178, D200):**
- **Full system,** new: the farthest orbit with 15% round it.
- **Inner system,** as before.
- **Home group:** the group's widest orbit with 30% round it, on every size.
  - The flat map's room for boxed labels is not needed for spheres with compact tags.
  - A wider view would not part the moons. Distances shrink with the scale, and sizes only with its cube root, so a phone's extra room drew Cradle into Hollin.
  - Moons that overlap, as Cradle and Veil do on a phone on day 2, keep their tags.
- Each framing levels the view to 55°, as recenter does (2.18).

**The scene:**
- It takes what the screen draws over as obstacles for its tags.
- The home base's line is "home base · live", and the seat docked there is "YOU" on its tag (D169).
- A tag with no room for its line is tried again with a short one ("home group", or the name alone).
- The home base is tagged first after the star. A home-group body with no room beside it gets its tag farther out, on up to five rings in eight directions, with a leader line to it.
- Above and below its body, a tag slides along so as to stay on the screen.

**The system screen:**
- The outpost's light is `SystemView::LightAt`, the direction to the star through the view's tilt and turn.
- A group's framing for the glide uses the view's plane aspect.
- The grid's line under the legend is now the scale at the focus: "1 CM ≈ 0.25 AU · 2 MIN LIGHT". The grid is dropped (2.18).
- The framing menu has three entries.

**The Desk** keeps the flat map (`MapScreen`), unchanged but for its switch taking the new input kinds as nothing.

**Tests:**
- `SystemScreenTests` follow the view:
  - the inner system on opening;
  - the star sized by the scene and glowing past 6 radii, smaller zoomed out and larger in;
  - "CRADLE  · YOU" and "home base · live" in the home group;
  - Tessaly's pointer;
  - every zoom about the middle;
  - the widest bound.
- `SystemViewTests`, new:
  - a tap picks the body under it at the three framings on the phone and the tablet;
  - the full system fits even the phone;
  - the home base is tagged on the phone and the tablet;
  - a tap on Hollin frames its group and the moons part;
  - the view draws one disc for each body of the known system and nothing else.

**Previews:** `Shoot.py` has the mockups' three zooms on every size at day 2, 08:26: `{d,t,p}-view-full`, `-mid` and `-group`. The mockups' turn and tilt come with slice 5.

### Slice 5: touch and keys

**The classifier is on.** `Client` gives `GestureRecognizer` its 8 mm (`TWO_FINGER_CLASSIFY_MILLIMETERS`) as `classifyPixels`. Two fingers are a pinch, a twist or a tilt from their first 8 mm until they lift. A pinch's first event carries the scale it gathered while it waited, so the base view's pinch out to the map (D165) is unchanged.

**The view answers to:**

| Gesture | Mouse or keys | Effect |
|---|---|---|
| Twist | Right drag across: the whole width is half a turn, clockwise to the right (`TurnAndTiltFromDrag`) | Turns the view about its middle, so what is drawn turns with the fingers |
| Tilt | Right drag up or down | Tilts it, 60° for the view's height: up toward edge-on, down toward top-down, held to 20° to 75° |
| — | Q and E | Turn by 15° |
| — | R and F | Tilt by 5° |
| — | Home | Recenter: the home group, or the chosen body, and level to 55° with no turn, as the recenter button does |
| — | The arrow keys, while the map holds the focus | Pan by a tenth of the view's shorter side (D202) |

- **Pinch and wheel** keep the middle of the view (D187), as before.
- **The arrow keys pan while the map holds the focus (D202).**
  - The view claims the arrows on each frame it draws (`Ui::ClaimArrows`). On the next frame, while no control holds the keyboard focus (`Ui::KeyboardFocus`), `Ui` leaves the arrows to the view, which pans a tenth of its shorter side a press.
  - Tab moves the focus into the controls, and the arrows then move it.
  - Escape gives the focus back to the map and goes no further, and so does a tap on nothing. The system screen's card now closes on `Ui::EscapePressed`, so the Escape that gave the focus back does not also close it.
  - Screens that do not claim the arrows are unchanged.

**`Window`:**
- A right-button press alone starts the drag, with the mouse captured.
- Each move turns into a twist and a tilt.
- The release, or a lost capture, ends it.
- The keys Q, E, R and Home are mapped. `Ui` and the input test screen take them as nothing, or log them.

**Tests:**
- `GestureRecognizerTests.ARightDragAcrossTurnsAndUpOrDownTilts`.
- `SystemViewTests`:
  - a twist turns what is drawn clockwise about the middle, and the focus stays;
  - the tilt is held to 20° and 75°;
  - Q, E, R, F and Home;
  - an arrow with nothing focused pans and moves no focus;
  - an arrow with a control focused moves the focus and does not pan;
  - Esc, or a click on the map, gives the focus back.

**Previews:** `{d,t,p}-view-turned` is the home group turned as mockup 4 is: a twist of 98° counter-clockwise, as the mockup's azimuth turns, and two presses of F, to 45°. `Design/Mockups/D200/slice4/4-hollin-group-turned-*.png` held them (removed on 10 December 2026; in git at `78e941f`, see [Design/Mockups/README.md](https://github.com/Zwaliebaba/VectorZero/blob/c7a5750be499171e754f780fe4317bb2b46d8039/Design/Mockups/README.md)).

Not verified here: `Window.cpp` and `Client.cpp` are Windows-only, so they are built and run only by CI and on the device. G0's device run on the ARM64 tablet, and the owner's review, are what remain.

### After the slices: D203 and D204

**D203: the Home group starts with its moons apart.** `SystemView::HomeGroupView` gives the Home group framing's turn and its fit, for the opening view, for a framing the player chooses and for recenter (Home).
- **The line:** the group's two bodies farthest apart, Cradle and Veil, where they are at that moment.
- **Two ways to see it:**
  - side-on across the view, with the star on the viewer's side, or on the left when it lies on the line;
  - up the view, with the star below, as mockup 4 has it.
- **The fit.** Each way is fitted on the drawn discs where they are: the primary's and the bodies', each its drawn radius across, and more in depth for the tilt.
  - Hollin's drawn size follows the scale, so the fit iterates.
  - It is then checked through the camera itself, and widened a step at a time until every disc is in the view and clear of what the screen draws over it.
- **The choice:** the way that draws the two farther apart for their drawn radii. Up the line must part them by a tenth more to win.
- **On a new game,** the moons share a phase on the line to the star and are 0.4 million km apart. A landscape view sees them side-on. A phone sees them up the line, close, at about 2 × 10^7 m/mm, which is mockup 4's view: Hollin above, the moons below and apart, Valen's light from below. The flat orbit fit of slice 4 put the phone at 9 × 10^7 m/mm, where no turn could part them: there 0.4 million km is 4.4 mm, against 7.6 mm of drawn radii.
- **A player's own twist** stays theirs until they choose a framing or press Home.
- It is presentation only.
- **Test:** `AtTheStartTheHomeGroupShowsCradleAndVeilApart`, on phone, tablet and desktop. The keys test measures turns from the framing's own.

**D204: compact edge pointers.** A pointer whose full tag has no clear place within nine steps of its true place along its edge takes a compact form: its chevron and the name alone.
- **Where it may stand:** anywhere along any of the four edges, or up to six rows in from one, as where the phone's top band is all title and controls. Spots nearest the true place are tried first.
- **What stays true:** the chevron still points the true way, and it is kept clear of what is drawn, as the tag is.
- **The distance** is on the card a tap on the pointer opens.
- **It is left off** only when no spot is clear.
- **Test:** `ThePhonesHomeGroupPointsToMarrowAndTessaly`.

## Amended by ADR-050, 10 December 2026

`Game/System-Map.md` 2.19's continuous map (D219) removes Slice 4's framings: the framing menu, its three entries, the framing popover, the levelling that each framing and Recenter did, and Hollin's re-framing. D203's composition of the home group survives as the first visit's pose. Its turn is the one Level and Home's default return to. A player's twist stays theirs until they press Level, not until they choose a framing.

The previews were renamed: `{d,t,p}-view-full`, `-mid`, `-group` and `-turned` are now `{d,t,p}-map-widest`, `-mid`, `-first` and `-turned`, and they settle rather than wait 500 ms. The widest is now fitted on the known system at the least foreshortened tilt (M43). Against Slice 4's, it is 26% wider on the desktop and 18% on the tablet, and 16% narrower on the phone, whose old widest held far more than the system (ADR-050 says how this was measured).
