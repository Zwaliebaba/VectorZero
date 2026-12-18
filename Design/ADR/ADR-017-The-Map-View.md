# ADR-017 — The map's view: precision, free zoom, following a group, and the chooser

Status: accepted, 5 December 2026. Tasks: MvpPlan S5.1 and S5.2.

The readings below were confirmed by the owner on 5 December 2026: they are decided, not open. They are:
1. a view narrower than about a tenth of an AU follows the nearest bound group, so the neighbourhood framing now moves with Home;
2. the zoom: a wheel notch of ×1.5, buttons of ×2, a drag that pans, and a pinch that pans and zooms;
3. the scale bar's units, down to light-microseconds;
4. the chooser;
5. the four looks of a track;
6. own ships placed along their reported plans, and "presumed";
7. contacts named by their id, and a body's light-time from the seat;
8. the redraw interval.

**Amended on 5 December 2026 (D58, the owner's decision):** on a phone, one column, the map is a tab of the bottom tab bar (Archive/Interface.md 3.1), not a screen in sequence reached by a button. With two panes it stays as below; with three it stays the third pane.

Where the map stands is MvpPlan 3.10's: beside the desk and the entry, and on a screen narrower than about 180 mm, after them in sequence. It has no tab of its own. As built:
- With three panes, the map is the third pane, beside the desk and its entry.
- With two panes, the desk and its entry stay side by side, and the map follows them in sequence, as it does on one column. The owner confirmed this on 5 December 2026.
- In sequence, "Map" in the row of buttons, or the 4 key, goes to it. "Back", the key again, or a tab comes back.
- The client wakes for the map when something on it would move half a pixel, divided by the speed factor, and never sooner than the seat screens' floor of 0.1 s. The timeline strips of S5.3 run along the bottom of every seat screen and beside the map; the map leaves room for them and does not draw them.

## Context

S5.1 asks for `MapScreen` on the three fixed framings of S2.5: the bodies, the seat, the player's own ships along their plans, and tracks in their four states (MvpPlan 3.5). Its marks have a 9 mm target and a chooser where two overlap. S5.2 asks for free zoom, with pinch and the wheel, from 10⁵ m to 10¹³ m across the screen, and a scale bar in AU and in light-time. Its run is "zooming in from the Pale to Halla is smooth with nothing jittering".

The map reads the seat's `CommonLogic::PlaceView` and the client's own `StarSystem`, and nothing else (3.5, ADR-001, ADR-009).

The plan leaves several things open that the code has to settle:
- how a view a hundred kilometres wide, 36 AU from Arden, is drawn without jitter;
- what the view is fixed to once it is narrow enough that a body crosses it in seconds;
- how two fingers become a zoom;
- which marks a touch means where targets overlap;
- what each state of a track looks like;
- when one of the player's ships is "presumed".

## Decision

### Precision: double until the last moment, and nothing large reaches the GPU

- **The view's centre is held in double,** as an offset from what the view is fixed to: Arden, or a group's centre. It becomes a position in Arden's frame only when a frame is drawn. `NeuronClient::Camera` then subtracts it from each position, still in double, and only then narrows to float pixels (S2.5).
- **Every line is clipped in double before it is narrowed.** `Camera::ClipSegment` clips a world line against the viewport in double, by Liang and Barsky's method. A plan from Home to the Pale, seen 100 km wide, reaches the shapes pipeline as a segment a few thousand pixels long, not as one whose ends are 10¹¹ pixels away.
- **A large circle is drawn as the part of it in view.** `Camera::CirclePolyline` works out, in double, the arc round the point of the circle nearest the middle of the view. It returns chords that stray from the circle by at most a quarter of a pixel, and never more than 257 points. The map draws a circle whole, through the pipeline's own circle, only when it is under 4,096 pixels across and lies inside the map. Every orbit, every bound of a bounded track, and every circle larger than that goes through the polyline.
- **Why this does not jitter, as arithmetic.** A `double` at 36 AU (5.4 × 10¹² m) resolves about a millimetre. The narrowest view puts 62.5 m on a pixel of a 1,600-pixel map, so the error is about 10⁻⁵ of a pixel. What is narrowed to float is always within a few thousand pixels of the screen, where a float resolves a thousandth of a pixel. Sim time is whole milliseconds, read as seconds in double; nothing is stepped, so two frames at the same time draw the same pixels.

### Free zoom

- **The limits** are `MAP_NARROWEST_VIEW_METERS` (10⁵) and `MAP_WIDEST_VIEW_METERS` (10¹³), in `Tuning.h`.
- **Zoom holds the point under the pivot.** A zoom narrows the view by a factor about a pivot: the pointer for the wheel, the point between the fingers for a pinch, the middle for the buttons. The world point under the pivot stays under it, at the limits too.
- **The wheel:** one notch away from the player narrows the view by `MAP_WHEEL_NOTCH_ZOOM_PERCENT` (150, so two thirds of the width), and a notch towards widens it as much. Fractions of a notch zoom by as much of a notch.
- **The buttons:** "Zoom in" and "Zoom out" halve or double the width, so that the keys and a mouse with no wheel reach every width.
- **A drag pans the map;** a pinch pans it with the fingers' middle and zooms by their spread. Panning or zooming leaves the fixed framing, and the line above the map says "Free zoom".

### What a narrow view is fixed to

- **Wide views hold still.** A view wider than `MAP_FOLLOW_GROUP_BELOW_VIEW_METERS` (1.5 × 10¹⁰ m, about a tenth of an AU) holds still in Arden's frame, as S2.5's framings did.
- **Narrow views move with a group.** A narrower view moves with the centre of the bound group nearest it. Halla moves at about 13 km/s round Arden. Without this, a view 100 km wide would lose Halla in eight seconds, and a pinch on Halla would chase it.
- **Bodies hold still inside a followed view.** A group is rigid (D37, ADR-004), so its bodies hold still in such a view, and the moons of the picture do not turn (ADR-004).
- **Changing anchor moves nothing.** The view re-chooses its anchor on every frame, and after every zoom or pan. Changing what it is fixed to keeps its centre where it is at that moment, so nothing on screen jumps.
- **The neighbourhood framing now moves with Home.** It is about 1.4 × 10⁹ m wide. The other two framings hold still.

### Pinch, in the gesture recognizer

`NeuronClient::GestureRecognizer` makes a pinch of a second finger that lands while the first is down: a `Cancel` that ends whatever the first had begun, then `Pinch` events. Each `Pinch` carries:
- the point midway between the fingers;
- how far that point moved since the last one;
- the ratio of the fingers' distance apart now to before.

A finger left down after a pinch does nothing until it lifts. A third finger is ignored. Until stage 5, a second finger was ignored (S2.3); that test now holds a pinch instead.

### Marks and the chooser

- **Every mark has a 9 mm target,** a square about the mark, through the interface kit's `Mark` (S2.4, ADR-008). Only marks inside the map are drawn or touched.
- **The chooser.** A touch inside the map is matched against the marks of the frame it was made on, as the kit matches its own targets:
  - one target holds it: that mark is chosen;
  - two or more hold it: a chooser opens over the map, naming them nearest first. Of two at the same distance, the one on top comes first;
  - none holds it: the choice is cleared.

  Enter on a mark that the keys gave the focus to chooses it directly. Esc closes the chooser, or clears the choice. The chosen mark is described in the line above the map, and "Centre on it" pans to it.

### What is drawn

Everything is drawn as the seat believes it is at the client's present moment. Tracks are placed by `PlaceView::Assess`, which is the one rule of 3.5.

| State | Mark | Geometry | Words |
|---|---|---|---|
| Held | a filled disc | its course: a 6 mm stroke ahead of it; once it has turned round, a line to where it stops | "Held · seen 4 min ago", or "Held · stops Tue 14:05" |
| On rails | a ring | its line from where it was last seen, inside a wedge that widens to the corridor's half-width | "On rails · dark 3 h 12 min" |
| Bounded | a ring with a dot | the circle of `½·a·age²`, faintly filled while it is small enough to draw whole | "Bounded · dark 5 h" |
| Lost | a cross, where it was last seen | none | "Lost since Tue 02:00" |

- **Shape and word, not colour alone.** Each state has its own shape and its own word, so that colour never carries the state alone (3.10). Contacts are one colour, and the player's own ships another.
- **The player's own forces** are filled squares. Each sits at its last reported place, carried along the plan the seat last heard of: `PlanFlight` runs again on the reported `FlightPlan`, and `ForcePositionAt` places the force on it. While it flies, its plan is drawn as a line.
- **"Presumed."** A force is presumed, and drawn as a hollow square marked "presumed", when an order sent to its command should have landed by now (the drafted *lands*) and the seat has heard neither its acknowledgement nor its result. An order that lapsed has been heard of.
- **The seat** is a square with a dot.
- **Bodies** are discs, named as S2.5 named them: marks closer than a target share one label.
- **Labels for tracks and ships are placed first,** so that where there is room for only one label, it goes to them.

### The scale bar

S2.5's bar is kept: at most a quarter of the view, rounded down to 1, 2 or 5 times a power of ten. It is in AU from half an AU up and in kilometres below, because "0.000134 AU" says nothing.

Its light-time follows S2.5's own rule, "the largest unit that gives at least one", now extended down to milliseconds and microseconds. Without that, the narrowest view's bar would have read "6.67e-05 light-seconds". It now reads "20 km · 66.7 light-microseconds"; the widest view's reads "10 AU · 1.39 light-hours". S2.5's neighbourhood bar now reads "200 000 km · 667 light-milliseconds", where it read "0.667 light-seconds".

### Redrawing

The map asks to be drawn again when its fastest thing would have moved half a pixel, within S2.5's bounds of 0.05 s and 60 s. Its fastest thing is the fastest of:
- the orbits;
- the peak speed of each plan;
- each track's believed speed, or the rate its circle or corridor grows.

## How it was checked

The portable parts were compiled and their tests run on Linux before CI:
- `MapCamera`, `MapMarks`, `Framing`, `Camera` and `GestureRecognizer`, with `CommonLogic`;
- under GCC 13, with and without the address and undefined-behaviour sanitizers;
- under Clang 18 at `-O2` with AVX2 and FMA contraction allowed, which stands in for what `/arch:AVX2` allows MSVC.

`MapScreen.cpp` was checked for syntax there, with Clang's conversion warnings on. CI builds everything for x64 and ARM64 under MSVC, and runs the tests on x64. Two of the tests carry S5.2's acceptance in figures:
- **`MapCameraTests::ZoomingFromThePaleToHallaIsSmooth`** zooms out from Pale Harbor to the widest view, drags Halla to the middle, and zooms in on Halla to the narrowest. Each frame is 16 ms and a twentieth of a notch: about 900 frames. Halla never moves by more than a twentieth of a pixel between frames or through a zoom.
- **`MapCameraTests::ANarrowViewMovesWithTheGroupNearestIt`** holds Halla in the middle of a view 100 km wide, to a hundredth of a pixel, a day after it was put there.

## What it costs

- **A narrow view does not hold still in Arden's frame.** Anything not in the followed group drifts across it at its speed relative to that group: a ship, or a body of another group. That is the honest picture in the group's frame, but it is not the picture S2.5 drew.
- **The anchor is the nearest group's centre, by distance alone.** A narrow view of empty space between two groups follows whichever centre is nearer. It changes anchor without a jump when the other becomes nearer.
- **A deep zoom can redraw often.** Anything fast in view brings the frame interval down to 0.05 s, 20 frames a second, and costs power while it is there.
- **The chooser covers the middle of the map** until a mark is chosen or it is closed.
- **Every orbit is a polyline of up to 257 points** whenever it is larger than 4,096 pixels or crosses the edge of the map. At the widest framings that is a few hundred segments a frame, not one shape.

## What it forecloses

- A view that holds still in Arden's frame at every width. A setting to keep one is possible, and would be a new decision.
- Sending the shapes pipeline any coordinate that has not been clipped near the screen.
- A second finger that does anything but pinch, while the map is the only screen that reads a pinch.
