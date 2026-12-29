# Vector:Zero: The System Map

**Status.** Section 2.19 of `Overhaul.md`, moved here whole on 14 December 2026 and kept under its number, so that a citation of 2.19 of `Overhaul.md` and 2.19 here name the same text. `Overhaul.md` is archived as [Archive/Overhaul.md](../Archive/Overhaul.md), and its other sections are on pages beside this one, under their numbers, since 18 December 2026 (D335). Where this text cites one of them, it names the page.

## 2.19 One continuous system map

This section holds D219 to D236, and D323.

**Status.**
- The eight items under "Decided" are the owner's (D219).
- **The rest is decided too.** It was proposed on 9 December 2026, and the owner approved it on 10 December, answering every question at the end with its recommendation (D220 to D225).
- D220 amends decided item 3: the wheel zooms in about the cursor.
- D323 amends decided item 3, M10 and M12: the wheel zooms out about the cursor too, and a view zoomed out keeps the group it follows.
- **After PR 4,** the owner answered the questions the build left open, on the same day (D226 to D232, "Questions after PR 4" below).
- **After a playtest of main,** the owner ended the fold: every moon is drawn at every zoom (D236, "After the playtest of main" below). Where an item below speaks of folding, pips or the count, D236 replaces it.
- The jump extension (M25) is approved with the design.
- Where a decided item changes `System-Map-Look.md` 2.18, 2.18 carries a note saying so.

**How it was made.** Seven roles analysed the map on main at 4befe1a and then reviewed one another's work:
- a senior game designer;
- an RTS game designer;
- a game UI/UX director;
- an art director;
- a software architect;
- a graphics engineer;
- a QA engineer.

Each figure below names its source:
- **A draw list from the preview driver** (`Tools/ScreenPreview`), at day 2 08:26 unless stated, on the three preview viewports:

  | Viewport | Pixels | Density |
  |---|---|---|
  | desktop | 3200 × 2000 | 7.56 px/mm |
  | tablet | 2560 × 1706 | 9.34 px/mm |
  | phone | 780 × 1688 | 11.14 px/mm |
- **A probe capture.** These came from a private build of the driver with a set-scale action.
- **Arithmetic** on the code's constants.

The roles' working reports are not committed. This section is the one design.

The preview cannot show any of the following, and all of it is the owner's on hardware (decided item 8):
- motion and fades over time;
- GPU line quality and the shaders as the GPU draws them;
- frame pacing;
- touch.

### Decided by the owner (D219)

1. **One continuous view.** The framing menu and its three framings (Full system, Inner system, Home group) are removed, with every menu, key and preview route to them. The map is one continuous view: zoom, pan, turn and tilt.
2. **The first visit, and later visits.**
   - The first visit glides out from the active Outpost to a local composition that fits the viewport.
   - With no outpost, it frames the seat's known location.
   - Later visits restore the last pose.
   - The pose is remembered for the session only: in memory, not in settings, not in the save.
3. **Zoom anchors.** A pinch zooms about the fingers. The buttons, the keys and the wheel keep the middle of the map fixed. This amends D187 for the pinch only. **Amended by D220:** the wheel zooms in about the cursor, and out about the middle. **Amended by D323:** the wheel zooms out about the cursor too, so that a notch out and a notch in with the cursor still bring the map back to where it was. A notch out that reaches the widest zoom centres the full system on the star.
4. **Selection.**
   - A tap or click selects any body, Hollin included, and opens its card at the current scale (D177).
   - A tap on Hollin no longer frames its group.
   - `View base`, or a second tap, enters an owned outpost.
5. **Recenter and Home.**
   - They glide to centre the selection, else the active Outpost, else the seat's location.
   - They keep the current scale, turn and tilt.
   - Home no longer levels the view.
6. **Back from the Outpost.** Three things return to the map:
   - the System map tab;
   - the 75% closing pinch;
   - an outward wheel notch, once the base is at its widest zoom. Below its widest, the wheel zooms the base.
7. **The art pass** is held to a named checklist that the owner approves first.
8. **Delivery.**
   - The work lands as sequential pull requests, before G0.
   - Native GPU runs, frame pacing, recordings and ARM64 touch runs are the owner's, on hardware, and out of scope here.

### What the map is for

**The map answers questions; it is never required.** Every decision the map shows can also be reached from the Operations panel, so a visit never needs the map (D10).

In A, it answers four questions, each within a 30-second look:
- Where am I, and what is mine?
- What is coming, and when could it arrive?
- Where are my ships going, and when do they land?
- What lies beyond, and how far away is it in light?

B adds two:
- How is my colony, and how old is its news?
- What is moving between my groups, and will help arrive in time?

**Three bands, named by content.** They are not switches: every transition between them is a fade.

| Band | What it shows | What must be legible (texts in the draw list) |
|---|---|---|
| **G, Cradle's group** | The moons apart: the first-visit composition. | "CRADLE · YOU" and "home base · live"; VEIL with its line; HOLLIN; every own ship and contact in view, tagged; Valen's edge light and tag; pointers to Marrow and Tessaly Reach (compact on the phone, D204). |
| **N, Hollin's neighbourhood** | Marrow, the raiders' base once a raid is traced to it (D418), and the approaches. | HOLLIN with its count and "· YOU"; MARROW with its distance, light and report age; the scout, in plain words with its earliest arrival; the survey ship in flight to Marrow. |
| **W, the whole known system** | Valen, Hollin and Tessaly Reach. | VALEN; "HOLLIN · 3 moons · YOU" ("HOLLIN · YOU" since D236); TESSALY REACH with its distance, light and report age. |

- **G and N carry every decision in A and B. W carries none.**
- **Cradle is folded into Hollin over two thirds of the range from G to W.**
  - It folds from 1.36 × 10^8 m/mm. That is ln(4.37 × 10^10 / 1.36 × 10^8) = 5.8 of the 8.55 ln-units from G to W.
  - The fold point is computed from the size rule, and the probe captures agree.
  - So "· YOU" on a folded group is a requirement, not polish.

**Only what the seat knows, and three figures with one meaning each.**
- **Bodies are drawn where their known orbits put them now.** That is knowledge, not light, so it carries no age.
- **What is on a body is drawn as last reported.**
- **A contact is drawn where MvpPlan 3.5's one rule puts it now.**
- **Nothing comes from the truth** (D58).
- **The three figures:**
  - *Distance and light delay* are one way, from the seat, now, at the run's delay scale.
  - *The light age of a sighting* is now minus when its light left the contact.
  - *A report's age* is now minus the moment the reported state held there (`asOf`), never the moment the report arrived.
- **Tags, cards, pointers and the scale readout use the same functions.**
  - Today the card uses `LightDelay` at the run's delay scale (BodyCard.cpp:58).
  - The tags use the true speed of light, measured from home (SystemScene.cpp:102, 373).
  - The two agree only at scale 100.

**One priority order for tags, pointers and the key cycle.** When they compete, they are placed in this order:
1. the selection;
2. a contact with an open decision;
3. an own ship arriving or in flight;
4. the seat's place;
5. other own places;
6. home-group bodies;
7. far places;
8. the star's tag (its light keeps it findable, D200).

The scene's tags and the plane's marks share this one order. Today the plane's marks are placed after every scene tag and try only right and left (SystemView.cpp:1283-1304). On day 3 at 10:10 that leaves the scout, the one object that needs the player, with no tag.

### The pose

**M1. One pose.** `MapPose` is a public aggregate:

```
MapPose {
  double logScale;                 // ln m/mm at the focus
  MapAnchor anchor;                // Star | Group(id) | Body(id) | Mark(id)
  CommonLogic::Vec2 offsetMeters;  // focus = AnchorAt(anchor, t) + offset
  double turnRadians;
  double tiltRadians;
}
```

- **The anchor is sampled from the scene.** It uses the same `StarSystem` call, at the same sim seconds, as the scene being drawn.
- **Mark anchors follow a contact or a ship.** Recenter can follow them as well as a body.
  - A contact after an hour's burn at 1 g moves 35 km/s.
  - At G's scale on the desktop (8.4 × 10^6 m/mm), that is 0.25 mm a minute, so following one is cheap.
- **The selection is kept beside the pose,** not in it, because it does not change the projection. It is saved and restored with the pose.

**M2. One writer for each piece.**

| Piece | Owner |
|---|---|
| `NeuronClient::GestureRecognizer` | Events only. It gains `InputKind::TwoFingersUp`, emitted exactly once at the end of every pinch, twist and tilt. It is game-agnostic, so R9 holds. |
| `NeuronClient` input | Key events gain a KeyUp, or a repeat flag, for M5's held zoom. |
| `GameApp::MapIntent` (new) | A pure function from events to intents. It is given the map rect, the covered rects, the overlay state and the keyboard focus. |
| `GameApp::SystemCamera` | **The only writer of poses**: the target, the shown pose, at most one transition, and anchor rebasing. It offers `Apply(intent)`, `GlideTo(pose, ms)`, `Advance(ms) → moving`, `Shown()` and `CameraAt()`. `Wheel`, `Zoom(factor)` and `Level` go. |
| `GameApp::SystemView` | Turns input into intents and draws `Shown()`. It owns the selection, the retained scene, its latches (M40) and picking. |
| `GameApp::SystemScene` | Its API is unchanged. It becomes the retained record of the last drawn frame, marks and edge tags included. |
| `GameApp::SystemZoom` | The handoff state machine only, with no pose arithmetic. `ViewBetween` moves to the camera as `PoseBetween`. |
| `GameApp::SystemScreen` | Routes requests: the tabs, View base, the second tap, the rail, the closing pinch. It supplies the monotonic clock and consumes the gestures that trigger a glide. |

**M3. One pipeline.**
1. `InputEvent` (float, timestamped).
2. `ReadMapIntents` (double).
3. `SystemCamera::Apply`, which sets the target.
4. `SystemCamera::Advance(monotonic ms)`, which moves the shown pose.
5. One `PerspectiveCamera` per frame.
6. The scene, tags, marks and drawing.

The next frame's picking reads that same scene.

**M4. The session's pose lives in `SystemCamera`, for the process's lifetime.**
- It is never serialized.
- It holds the pose, the selection and the scene's latches.
- A new run, started from the developer page, clears it (D221).
- `m_mapView`, `m_glideFrom` and `m_mapViewInner` are deleted.

### Zoom

**M5. Every zoom is a change of `logScale`, and positive input zooms in.**

| Input | Step |
|---|---|
| A wheel notch | ln 1.5, with fractional notches summed exactly |
| A press of + or − (button or key) | ln 2 (D221) |
| A held + or − | Continuous: crosses the span from the first-visit scale to the widest in 2.5 s, ± 5%. Key repeats add nothing. |

At that rate a held key goes from G to N (ln 40) in about 1.1 s. That is computed, not run.

**M6. A pinch applies −ln(pinchScale), taken to double at once.**
- Each event is read as previous centroid = position − delta, at pinchScale.
- So the recognizer's first bundled 8 mm delta is applied exactly once.
- Split events compose to one event within 1e-9.

**M7. The target is clamped, and overflow is discarded.**
- The range is [ln 10^6, ln widest(viewport)], with the widest as M44 defines it.
- Because overflow is discarded, a reversal at either clamp moves on the next event.
- A control at its clamp is drawn in `mutedText` with a hairline edge and does nothing. The key does nothing either.

**M8. Discrete input eases; gestures do not.**
- **Travel from rest (D331).** Level takes 360 ms. In-view Recenter takes 240 to 480 ms, rounded to the nearest millisecond, increasing linearly with projected distance up to half the viewport diagonal. Use quintic smoothstep on the live destination anchor and the shortest turn. Retarget an active ease with the ordinary response. D323 still governs wheel zoom in both directions.
- **The ease.** The shown pose moves toward the target by α = 1 − exp(−dt / τ), with τ = 80 ms and dt in monotonic milliseconds.
  - Scale, offset, turn and tilt ease together.
  - 95% of a step lands within ln 20 × 80 = 240 ms.
- **The snap.** Motion snaps onto the target when all of these hold:
  - |Δ ln s| < 1e-4;
  - the focus is within 0.05 px;
  - the angles are within 1e-4 rad.
  - A full snap takes about 700 ms after a press, because 80 ms × ln(0.693 / 1e-4) = 707 ms.
- **Frame rate.** Exponential steps compose exactly, so the settled pose does not depend on the frame rate.
- **Gestures** write the shown pose and the target together, cancel any pending ease, and are never eased.
- **There is no inertia.** A visit has nowhere it must reach quickly (D10).

**M9. Input is eased at the time it happened, not the time it was read.**
- The ease is advanced to an event's timestamp before the event is applied.
- **Why:**
  - Applying input at frame boundaries makes the settled pose depend on the frame rate.
  - Measured by arithmetic on AR's rule: + then − 50 ms later settles at ×0.633 at 60 fps and ×0.686 at 144 fps.
- **Reversal.** A discrete input opposite in sign to the pending motion first rebases (target := shown, at the event's time).
  - **The wheel's notches are the exception** (D323), because a wheel is flicked, three out and three back faster than the ease's 240 ms. A notch against the ease under way moves the target by the notch, but never past the shown scale the old way: a notch in after notches out asks min(target − Δ, shown), and out after in the mirror.
  - What the notches ask beyond that limit is kept while the target waits at it and the wheel turns on the same way within 300 ms (the wheel's quiet time, `WHEEL_GESTURE_QUIET_MILLISECONDS`). Each further notch takes its share from it, and the target moves on once the notches have paid it back. So a full flick back lands exactly on the start, and a partial one leaves the view where it turned. Taken alone, min(target − Δ, shown) would spend the whole of a flick's unrealised notches on its first notch back, and k = 3 to 5 measured up to 0.94 in ln s off the start.
  - The pivot is each notch's own cursor; with the cursor still, the point under it is the same through the whole flick.
  - Two cases cannot come back exactly: notches out that reached the widest, which centred the system on the star, and a notch out whose target the bound moved, which dropped its pivot.
  - Keys and buttons keep the rebase above.

**M10. What each input keeps fixed.**
- **Keys and buttons** change `logScale` only. The focus is untouched, so the middle stays fixed in double by construction (decided item 3).
- **The wheel** (D220):
  - Zooming in keeps the plane point under the cursor fixed, by the pinch's solve below, with the same horizon clamp.
  - Zooming out keeps the plane point under the cursor fixed too, by the same solve (D323), with the focus held inside M11's bound. Where the bound moves the target's focus, the point under the cursor cannot stay: the pivot is dropped and the view eases straight to the bound.
  - The eased frames need no bound of their own: the solve is linear in the scale, so the shown focus moves along the segment between where it was and the target's focus, both inside the bound.
  - A notch out that reaches the widest scale lands on the full system, centred on the star with no offset (D323).
  - A wheel event with no cursor over the map zooms about the middle both ways.
- **A pinch** keeps the plane point under the fingers fixed:
  1. W = `ToPlane`(previous centroid), under the shown pose.
  2. Apply the scale.
  3. Solve the offset so that `ToPlane`(new centroid) = W.
  - The solve is closed-form, because `ToPlane(p) − focus` does not depend on the focus (PerspectiveCamera.cpp:82-97).
- **The horizon clamp.** Near the horizon a finger's ray meets the plane very far away.
  - At 75° tilt, one pinch measured by arithmetic moves the focus 2.6 view heights.
  - So W is clamped to at most 4 camera-distances from the focus, along the same screen direction.
  - A ray that misses the plane uses that clamped point.

### Pan and follow

**M11. A pan is M10's solve with the scale unchanged, with two limits.**
- **Its gain is capped.** A drag of d mm moves the focus by at most 3 × d × S, whatever the tilt.
  - Without the cap, one drag at 75° tilt can move the view about 80 screen heights (computed).
- **The focus is bounded.** It stays within the known system's farthest orbit × 1.15, the same bound as the widest clamp (M44).
  - A place the seat does not know, such as the raiders' base while it is unknown, never widens the bound.

**M12. The anchor.**
- **Recenter** anchors on its target, with zero offset.
- **A pinch** keeps the anchor and solves the offset.
- **A pan** re-anchors once its centroid has travelled 2 mm in total. The new anchor is the group containing the focus, or the star.
- **Crossing 10^8 m/mm inward** anchors on the group nearest the focus. A view is narrow only when both its shown and its target scale are narrower than 10^8 m/mm, so a zoom out that will end wide keeps its group from the first frame, and a zoom in from a wide view takes the nearest group once the shown scale crosses.
- **Outward, the group stays the anchor at every scale** (D323): its orbit carries a wide view with it, and zooming back in finds the group where it is now. A pan's re-anchor or the widest notch's centring puts a wide view on the star. An arrow key's step, a tenth of the view and so always past 2 mm, puts a wide view on the star at once.
- **Every re-anchor keeps the world focus within 1e-2 m.** A tighter bound is not meaningful: at 43 AU, one ulp of a double is about 1e-3 m.
- **Re-anchoring is invisible,** so it needs no hysteresis.
- **Why the body, not its group:** with only the group followed, as today, Cradle drifts 8.3 px in 10 sim minutes at 1 cm ≈ 0.1 M km (measured).

**M13. A resize or rotation keeps `logScale`, the anchor and the offset.**
- The middle stays on the same world point.
- Only the clamp may change the scale.
- A glide in progress continues and ends on time.

**M14. Not before G0:** bookmarks, a minimap, edge scrolling and fling. Day 2 has five places, and the Operations panel is the bookmark list.

### Selection and picking

**M15. A tap selects, and moves nothing.**
- **What it selects:** any body (Hollin and Valen included), contact or own ship.
- **What it does:** opens the thing's card at the current scale.
- **The pose stays bitwise equal.**
- **A second tap on an owned outpost enters it,** but only if the camera has not moved between the two taps. Otherwise it counts as a first tap.

**M16. Picking reads what was drawn.**
- A tap is picked against the scene retained from the last drawn frame, before `Apply` and `Advance`.
- Tags, marks, edge pointers and picking all come from that one record.
- Today the tap is picked from the frame being built (SystemView.cpp:814, 1020). Once motion eases, every pick would land a frame off.

**M17. A moon owns its tap target only while it is drawn as its own.** **Replaced by D236:** a moon is always drawn; it owns its target unless it is drawn inside its primary's 9 mm target, and then a tap means the primary. There is no latch.

**M18. A cluster's card lists what is inside it.**
- A tap on a cluster selects the primary.
- Its card lists the moons, ships and contacts inside its target, in order of light from the seat, as 9 mm chips.
- A moon is a chip while it is drawn inside the primary's target, the same test that gives its taps to the primary (D236).
- A chip selects its member without moving the camera.
- Where the chips do not fit, "3 moons ▸" opens them as a popover.

**M19. The selection survives folding.**
- A selected moon keeps its brackets on its own disc, at every zoom (D236).
- The card never closes because of a zoom.

**M20. New cards.**

| Card | What it gives | Actions |
|---|---|---|
| **Hollin** | "HOLLIN" and "Giant planet · centre of the home group"; "Live"; distance and light from the seat; the members per M18 | None: no errand fits a giant, and ships do not orbit (D28) |
| **Valen** | "VALEN · the star"; distance and light | None |
| **A contact** | The card the rail shows, with its decide-by and its answer | As on the rail |

### Recenter, Home, Level and jumps

**M21. Recenter and Home are decided item 5,** with two additions:
- **The target is followed** (M12): Recenter anchors on it.
- **Scale, turn and tilt are kept bitwise.**

**M22. A second Home goes home.** When the view is already on the selection, within 2 mm, Home centres the active Outpost (D221). In B it cycles through the owned outposts.

**M23. A long glide arcs out.**
- **When.** The target lies outside the view.
- **How.** The glide widens until both ends fit with a margin, never past the widest clamp, and returns to the current scale.
- **Easing.** Its first and last 0.3 s change scale by at most 4.5 ln-units a second (0.15 a frame at 30 fps), so the fade bands are not crossed within a frame.
- **Duration.** It runs 450 ms to 1.2 s, by the ln-distance covered. This is a proposed value.
- **Why the arc.** Without it, a Recenter on Tessaly from the tablet's group view crosses about 1,900 empty view-widths.
- **Why "outside the view" rather than two widths.** At a 1.5-width target a straight glide also crosses empty sky. The jump to Marrow from G is 10.6 m of desktop screen at G's scale.

**M24. Level.**
- **When it shows:** the turn or the tilt is more than 5° off the default. It hides again below 3°.
- **The default:** D203's turn in the home group, 0 elsewhere, and a tilt of 64° (D460; 55° before).
- **What it looks like:** a 9 mm button below Recenter.
- **What a tap does:** glides the turn and tilt back about the middle, at the current scale.
- **Why it is needed.** Home no longer levels the view. On touch, a gesture classified as a tilt on its first 8 mm can leave the view at 75°, with nothing to return by (D221).

**M25. A jump from the rail arrives at its subject.**
- **What happens:**
  1. The pose is restored.
  2. The subject is selected.
  3. If the subject is off the view, the jump recenters it (with M23).
- **The old-light hint's subject** is the newest held contact.
- **Why.** Today the hint only glides out, and leaves the scout unlabelled (decided item 2 is extended, not overturned).

### First visit and restore

**M26. The first visit of a session.**
- **Composed for when it is seen (D460).** Where the map is first opened an hour or more after the composition was worked out for the glide onto the base, it is worked out again: the moons have moved on.
- **With an outpost:** a 450 ms glide out from the active Outpost to D203's `HomeGroupView` (fit and turn), the turn taking the shorter arc.
- **With no outpost:** the view sits on the seat's group composition, with no glide.
- **What the composition holds:**
  - Cradle and Veil apart, and tagged (D203);
  - Hollin in view;
  - the readout drawn;
  - on the phone, the pointers to Marrow and Tessaly kept (D204).

**M27. Later visits restore the last pose exactly.**
- The pose is anchor-relative, so a moving body returns to the same pixel within 1 px.
- Today the restore stores an absolute centre. Measured on the tablet after a base visit, Hollin's sphere moved:

  | Sim time in the base | Hollin moved |
  |---|---|
  | 60 min | 6.6 px |
  | 600 min | 64.4 px |
- The restore brings back the latches with the pose, so every tag lands where it was.

### The handoff to the Outpost

**M28. Four states.** `ZoomStage::Body` is deleted.

| From | Event | To |
|---|---|---|
| Map | Enter(b): View base, a second tap, the Outpost tab or key 1, the rail | Entering(b) |
| Entering(b) | the end time is reached | Outpost(b) |
| Entering(b) | Leave | Leaving(b), from the current closeness |
| Outpost(b) | Enter(b′) | Entering(b′), body to body |
| Outpost(b) | Leave: the System map tab, key 2, the 75% pinch, the wheel out | Leaving(b) |
| Leaving(b) | the end time is reached | Map |
| Leaving(b) | Enter(b) | Entering(b), from the current closeness |
| any | the outpost is lost | Map, with no glide |

**M29. A glide never writes the map pose.**
- Entering first snaps the pending ease, so the map pose is the last pose rendered.
- Entering and Leaving draw `PoseBetween(mapPose, BodyPose(b, t), closeness)`.
- `BodyPose` is anchored on b, with zero offset, at the group fit / 8, recomputed each frame from the current aspect.
- The frame that reaches the end time draws closeness exactly 1. So leaving ends on the map pose bit for bit.

**M30. One glide at a time.**
- A reverse request retargets from the current closeness.
- Every other request is dropped.

**M31. The gesture that triggers a glide is consumed.**
- **After a pinch:** the map ignores two-finger events until `TwoFingersUp`.
- **After the wheel:** the map ignores wheel events until 300 ms of monotonic time pass with none. 300 ms rather than 250 ms, to outlast a touchpad's trailing inertia (hardware check H1).
- **Why.** Today a pinch that keeps closing past 0.75 zooms the restored map once the glide ends.

**M32. The base's wheel-out counts within one wheel gesture.**
- The count resets after the same 300 ms of quiet.
- **Why.** Today it never decays (BaseScreen.cpp:729-740): 0.4 of a notch now and 0.6 an hour later leave the base.
- **"At its widest" is vacuous today.** The base has a single zoom, so any outward notch qualifies, as it does now. A zoom range for the base is out of scope (D221).

### Time and frames

**M33. The camera runs on a monotonic clock.**
- **The clock.** `std::chrono::steady_clock`, read through `WallClock::MonotonicNow()` in whole milliseconds and passed to `Show`.
- **Sim time** only places the anchors. With the sim paused, the camera still eases and the bodies stay still.
- **Edge cases:**
  - a negative dt changes nothing;
  - a dt over 2 s snaps.
- **Why.** Today it is `WallNow()`, `system_clock` (WallClock.cpp:56-59). That clock can step backwards, and at 144 fps a frame arrives as 6 or 7 ms.

**M34. Frames are requested only while something moves.**
- Every 16 ms while the camera eases or a glide runs.
- Otherwise today's schedule holds:
  - 0.5 px of mark motion;
  - the star's 250 ms for 60 s.
- Detail adds no frames.

### Detail by approach

**M35. Detail is a function of the pose drawn.**
- Every opacity and fold weight is computed in `BuildSystemScene` from the rendered pose. None runs on a clock of its own.
- The only state carried between frames is the discrete latches. They live in a `SceneMemory` that `SystemView` owns, keyed by stable ids, updated every drawn frame and saved with the session's pose.
- So a settled pose draws identically at 30, 60 and 144 fps, needs no frames of its own, and is testable without a GPU.
- **There is no clock-driven label fade.** Tag switches are instant under hysteresis. **Amended by D228:** a tag that finds or loses its room beside its body, the body still drawn, fades in or out over 0.2 s on the monotonic clock.

**M36. Every fade band spans at least a factor of 1.5 in scale.**
- In a sweep of 1.10× steps, no element's opacity changes by more than 0.25 from one step to the next.
- Nothing appears or disappears above 5% opacity.
- **Why.** A button or wheel step then passes through a band over several eased frames, and reads as approach, not as a cut.

**M37. Moons fold by a ratio that does not change with the turn.** **Replaced by D236:** no moon folds, and none of M37 is built. Its ratio, weight and fold points are in git.

**M38. A folded moon stays visible as a pip on its primary's limb, at its true bearing** (D222). **Replaced by D236:** there are no pips; the moon itself is drawn. The pip's rules are in git.

**M39. A body's sphere and its point mark cross-fade.**
- The cross-fade runs over 0.5 to 0.7 mm of drawn radius. `System-Map-Look.md` 2.18's 0.6 mm sits inside it.
- Both shapes are drawn, at complementary opacity.
- The 9 mm tap target is the same before, during and after the cross-fade.

**M40. Hysteresis, on discrete switches only, in physical units.**
- **A tag keeps last frame's corner** while that corner is still free.
- **Recenter's emphasis and Level's presence** switch at 2 mm and 1 mm, and at 5° and 3°.
- An exponential ease has no overshoot, so the latched state after settling is the same at any frame rate.

**M41. Rings fade by their size in mm, and are drawn once each.**
- **Opacity.** α = smoothstep(1.3 mm, 4.3 mm, D) × (1 − smoothstep(12, 40 view-widths, D)). A moon's orbit is also multiplied by its w (**gone with D236**).
  - D is the analytic projected diameter at the ring centre's depth.
  - This is `System-Map-Look.md` 2.18's 12–40 px, restated in mm at the tablet's density, so a phone and a desktop read alike.
- **Width and colour.** 0.12 mm (at least 1 px), in `accent`, 22% opaque where the ring is farthest off and 66% where it is nearest, in twelve steps, so that the plane's tilt is read off the rings (D460). Before, rings were `mutedText` at 42%.
- **One draw per ring.**
  - Today a ring is 360 overlapping capsules. Their caps overdraw to as much as 4.7× the asked opacity, which reads as beads (measured on the draw list).
  - PR3 draws an adaptive polyline instead: chords of at least 4 px, no caps at interior joints, and max(32, π / acos(1 − 0.25 / R_px)) samples.
  - An analytic ellipse shape in `ShapePS` is deferred, because a ring that crosses the camera's plane projects to a hyperbola, not an ellipse.

**M42. The star hands off between its corona and the edge.**
- Let e be the distance of Valen's centre outside the view, in units of its corona's reach.
- **The edge glow** has strength smoothstep(0.3, 1.0, e). It is three glows about one point just beyond the edge, a wide faint one, one under half as wide and a small bright one, so that the light seems to come from there (D460). They are held low enough for AC-9 and AC-11 at Veil on the phone. And the in-view corona keeps its own falloff. Today both show at once.
- **The tags:**
  - "VALEN n AU" shows at the edge when e > 0.5. **Amended by D230:** it reads "VALEN · 8.59 AU", in the card's words;
  - the in-view tag shows while the disc is in the view;
  - the distance is from the seat, by the three figures above.
- **The edge light is drawn under the rings and bodies.** Today it paints over them.

**M43. The widest zoom fits the whole known system, at any tilt.**
- **The fit.** The known system's farthest orbit × 1.15, in both map dimensions, at the least foreshortened tilt (20°).
- **The source.** It is computed from what the seat knows, not from a desktop constant.
- **Two consequences:**
  - The clamp never changes while the player tilts at the widest.
  - The system fits on every viewport. Today the widest fits the width only.
- **The cost.** The widest scale changes with the size class: the phone −16%, the tablet +18%, the desktop +26% (D231, from ADR-050's measured widest).

**M44. Labels.**
- **Tags follow the priority order above.**
- **A cluster's tag** always carries "· YOU" when the seat is inside it, and adds "· 1 contact" when a contact inside it has an open decision.
  - Where only one word fits, the open decision wins: what needs the player outranks where the player is.
  - Measured: at W on day 3 at 10:10, the scout's disc lies inside Hollin's cluster target.
- **A far place's tag line** is distance · light · report age, for example "0.60 AU · 5 min light · no report yet".
  - An open offer or an own ship bound there shows on the tag.
  - This restores D176 and ADR-040's age stamp, which the 3D tag dropped (SystemScene.cpp:371-374).
- **A home-group body with no survey** reads "Live · not surveyed", not "No report yet" (D81).
- **A survey ship, a settler or a freighter** is drawn as a guard ship is (D251, D411). In flight, its course is drawn from where it left to where it lands, brighter once it is chosen, and its tag reads "to Veil · lands 23:06". Docked away from its base, its mark stays at that body, "docked at Veil", and takes a tap to its card. Docked at its base it has no mark, as the ships strip lists it there; a settler founding is its settlement.
- **A shadow or a scout away** is drawn on its trip (D415, ADR-088), as a ship in flight is: its plume lit while it burns, turned about once it brakes, its course out to where it turns and back home, the part flown dashed and the leg ahead bright, a tick where it passes, a small ring where it turns and the landing ring at home. Its tag reads "shadowing ERRAND · back 16:30" or "scouting Veil · back 15:31", the contact by its name on the map. A shadow split off a guard is a mark of its own, until it is heard to have rejoined it: a force heard at no strength is no ship. The map draws the trip as the seat heard it leave, until it lands.
- **A contact's tag** reads in words and time: "in sight · could reach Cradle Thu 20:45", or the dark states' plain words with "dark 3 h". Today it reads "CONTACT 1 / Held". A contact of a raid the seat has heard is named UNKNOWN SHIPS until a sighting or a siege names it, then RAIDERS (D399); the first raid's contact is ERRAND, the call sign it answers with, throughout (D414), and its line keeps the hour: "inbound for Cradle · Day 4 09:42", then "besieging Cradle" (D284), and once its raid is over what the sensor sees it do: "at Cradle", "holding 32,543 km off Cradle" or "leaving Cradle" (D413). The contact's card wraps the line under its name, so a long one is read whole.

**M45. Precision.**
- **Double:** world positions, orbits, the pose, the focus, the eye, zoom anchors and sim time.
- **Float:** anything relative to the camera, every pixel coordinate and every shader input.
- No world coordinate reaches a shader.
- This is already true of today's code; the rule is stated for the ADR.

**M46. What goes in a shader, and what in the scene.**
- **In the shader** go per-pixel functions of one instance:
  - surfaces, the photosphere, the corona and the backdrop;
  - surface detail by the instance's own radius, each feature fading over 0.5 to 1.5 px of its own width. Today's surface detail has no level of detail and aliases.
- **In `SystemScene`** (CPU, plain data, testable):
  - projection, q, w, every opacity, the latches and the edge-light strength;
  - the tags.
- **`SystemView`** only turns the scene into draw calls.
- **Cost.** A map frame costs 0.15–0.17 ms of CPU in the preview build (measured over 3,000 frames). No new dependency.

### Controls and what the player reads

**M47. The cluster.**
- **Size.** Without the menu it is three 9 mm targets (+, −, Recenter) with 1.5 mm gaps, in a column down the map's right edge, 30 mm high (D460). A map too short for the column with Level, Light and Legend under it, as on a phone turned to landscape, has them in a row. The height of the map alone decides, so no button moves when Level comes or goes.
- **The gap** between + and − is 1.5 mm, not 0.5 mm, because the two do opposite things. This is an assumption until the touch run.
- **Outlines.** The buttons are `Secondary` on one `SURFACE_OVERLAY_ALPHA` panel. A Quiet button over the corona or the nebula has no edge.
- **Recenter's emphasis.** It is `Secondary` while its target is more than 2 mm from the middle, and `Quiet` otherwise. So it lights up when the player drifts away, which teaches what it does.
- **Recenter's label.** The glyph alone, on every class (D460).

**M48. The scale readout is a bar.**
- **Where.** At the map's foot on the left: beside the card in landscape, and over it in portrait (D460). Where the cluster is a row, it sits over the cluster, as it did everywhere before.
- **The bar.**
  - It is horizontal and true at the middle. The camera's right vector is level, so a horizontal length at the focus is exact at any tilt and turn.
  - It is 8 to 24 mm long, showing the largest 1-2-5 distance that fits.
- **The lines.**
  - The distance line is above the bar, bold, in `text`.
  - The light-time line is below it, regular, in `mutedText`.
  - Both are at the body em, on the world-label backing (`background` at 0.82).
- **The units:**

  | Distance | Distance line | Light line |
  |---|---|---|
  | under 1 million km | "200,000 km" | "0.67 s light" |
  | 1 to 10 million km | "2 million km" | "6.7 s light" |
  | from 0.1 AU | "0.5 AU" | "4.2 min light", "2 h 46 min light" |

- **Never "0".** The closest zoom reads "10,000 km". **Corrected by D231:** it reads "20,000 km", the largest 1-2-5 distance within the 24 mm bar. Today, at 0.06 AU, it reads "0 MIN LIGHT".
- **One light function.** The light time comes from the same function as the cards, at the run's delay scale.

**M49. The crumb says where the player is.**
- It names the group at the focus once no moon is inside its primary's 9 mm target ("HOLLIN / NAVIGATION"), and the system otherwise ("VALEN / NAVIGATION") (D236).

**M50. Edge pointers for the selection and the Outpost.**
- The selection and the active Outpost each get an edge pointer when they are off the view.
- In the priority order, they come before the far places.
- PageDown and PageUp cycle the selection through the same order: the selection, contacts with an open decision, own ships in flight, the seat's place, then the bodies by light from the seat.

**M51. Discovery, with no coach mark.**
1. **The first glide out.** The readout counts up during it, so the readout is seen to be the zoom.
2. **The resting composition.** The pointers and Valen's edge light invite zooming out.
3. **The footer, which teaches by interaction mode and stage, at the body em:**

   | Mode | Footer |
   |---|---|
   | Touch, at first | "Pinch to zoom · drag to pan" |
   | Touch, after the player has zoomed and panned this session | "Tap a body for its card · twist to turn" |
   | Mouse | "Click a body · drag to pan · wheel to zoom · right-drag to turn and tilt", with key chips "+ − zoom · Q E turn · R F tilt · Home recenter" |

**M52. The keyboard.**
- **The map holds the focus on arrival,** so the arrows pan (D202).
- **Tab order:** +, −, Recenter, Level (if shown), the card's actions, Legend, Light, the bodies' tags (nearest the middle first), the edge pointers, the rail, the footer tabs, the top bar.
- **Enter on a tag** does what a tap does. A second Enter on an owned outpost enters it.
- **Esc** closes the legend, then gives the focus back to the map, then puts the card away.
- **Focus rings** on the map carry a 0.3 mm `background` keyline outside them. A bare `focus` ring reaches only 2.13:1 against the corona's bright side (measured around the VALEN tag in `d-view-full`).

**M53. Layout by class.**
- **Landscape:** the cluster at the upper right, the card at the lower left with the scale beside it, Legend at the lower right with Light beside it.
- **The phone:** the cluster at the upper right, a full-width card above the footer, the scale and Legend above the card, Light above Legend.
- **The phone's covered strip across the foot (0 to 46.4 mm) is freed** for tags and pointers.
- **A map too short for the card (D229).** On a phone turned to landscape, where the card would reach the title or the cluster, the card is a sheet up from the map's foot beside the cluster, and the title, Legend and Light stand aside while it is open. Without a card, Legend stands beside the cluster's row and Light over it.
- **Interaction mode changes words only, never positions.** A 2-in-1 that folds its keyboard back must not move a control under the finger (ADR-048).

**M54. Tags say what they are of (D460).**
- **A framed tag** stands on a plate of the ground, 80% opaque, with a thin edge in its subject's colour and its sign at the left. These have one:
  - what is selected;
  - the home base and the body the seat is at, unless the body is huddled into its primary (D236);
  - the player's ships in flight;
  - a contact with an open decision.
- **The home base's frame** is in `home`, and so is its line. The line is in `warning` while the base is under siege or recovering (C-06).
- **Every other tag** has no plate. At its left stands a diamond in `accent`, filled for a place of the home group, which is live, and open for one as last reported or charted. A ship or a contact has a thin bar in its own colour.
- **A frame that comes or goes as the view zooms** fades: the tag out as it was over D228's 0.2 s, and then in as it is. One that a tap brings changes at once.

**M55. A body trails the arc of its orbit it has just run (D460).**
- **What.** 1.25 radians behind the body, brightest at the body and gone at the end, in `accent`, or `home` for the home base. It shows which way everything goes round.
- **When.** At its ring's opacity, and fading out as the ring grows from 1.5 to 4.5 view widths across: past that it is a line over the view that says nothing of a turn.
- **It asks for no frames of its own:** it moves as the body does.

**M56. The light layer (D461).**
- **The button.** "Light", beside Legend: off at first, kept while the game runs, and not saved.
- **The rings.** Dashed, in `home`, about the seat: how far a signal from it has gone after a round time, from 0.5 s to 16 h, at the run's delay scale. Each says its time, as "light in 5 min", at the first clear place out from its top. A ring fades in as its radius grows from 7% to 12.5% of the view's width, and out from 60% to 107%, so a few show at any zoom and none pops (M36).
- **The tags.** Each place's line, and each pointer's, says how long an order there takes and until its answer is back: "order 5 min · answer 10 min". The seat's own place keeps its line, and so does a home base in trouble.
- **What it claims.** Only light's travel at this moment, from what the seat knows. It says nothing of when a governor acts, and draws no order that was not sent.
- **Not chosen:** a second layer that showed the age of each place's news on the map. The tags and cards give that age already.

### What goes

- **The framings:** `SystemFraming` and its menu (`FrameHome`, `ShownFraming`, `HomeFraming`, `m_pendingFraming`, `m_framing`, `FRAMING_POPOVER` and the menu's covered rect, SystemScreen.cpp:49, 692-695, 855-885).
- **Hollin's re-framing** (SystemView.cpp:1057-1083).
- **`Level`** and the levelling in Recenter. M24's Level is a new glide, not that code.
- **`ZoomStage::Body` and `_hasBase`.** `Glide` returns before reaching it (SystemScreen.cpp:230), so the stage is dead today.
- **The bench helper `Framed()`,** with its 15 references.
- **The 15 `Shoot.py` routes** that tap "Inner system ▾" (Shoot.py:83-85, 100-111).

### The art checklist, for the owner's approval

**The target.**
- The target is the approved mockups [Design/Mockups/D200/1-full-system-desktop.png](https://github.com/Zwaliebaba/VectorZero/blob/c7a5750be499171e754f780fe4317bb2b46d8039/Design/Mockups/D200/1-full-system-desktop.png) to `4-hollin-group-phone.png`, not `slice4/`. Slice 4 is today's map (D223). The sky is the exception: since D364 it reads as deep space, darker and emptier than the mockups', and since D441 as a natural one, a band of far starlight where the mockups have violet and teal clouds. AC-3, AC-4 and AC-6 say so.
- Each item is judged on the day-2 08:26 fixture, on the desktop, the tablet and the phone, at the widest, mid and near poses.
- "Preview" means a metric script on the software render or on the draw list. Items marked *hardware* are confirmed on WARP or the device, because the preview's lines are aliased.

| # | What changes from today | How it is judged |
|---|---|---|
| AC-1 | Stars sit on the sphere they are seen along. Today a placement bug in `BackdropPS` leaves 7 stars where the formula gives about 838 | At least 0.4 stars brighter than 0.12 per 100 mm² of map on the desktop (the mockup has 0.58; today 0.007), and at least 2.0 brighter than 0.03 (mockup 1 has 2.6; D226). No star is brighter than half a point mark's ring |
| AC-2 | Star density is the same per millimetre of screen on every device (D223) | Per 100 mm², the phone and the tablet within 1.5× of the desktop |
| AC-3 | A few bright stars carry a small cross | Stars forty times AC-1's cap or more, before the cap's soft knee, have four arms of 1.5 mm or less. At least 3 on the desktop's widest view (D364, D441) |
| AC-4 | The sky is mostly empty space, crossed by one band of starlight with its dust and its gas (D441) | Over the whole sphere, the nebula's luminance is over 2/255 above the dark on 15–45% of it, the starlight's on at least 10%, the rose gas's on at least 0.5% and the blue's on at least 1%, and its 98th percentile is 40/255 or less. In any of the nine views, over 2/255 above the dark on at most 65% of the map |
| AC-5 | The nebula has finer structure | At least 4 base noise cells across the desktop map (the mockup has 5.3; today 1.6) |
| AC-6 | The sky stays dim, and its empty space is dark and smooth | The backdrop alone has a mean map luminance of 25/255 or less on every device (today the phone is at 40.7). Its clouds' luminance at the 98th percentile is 28/255 or less, and their chroma at the 90th 27/255 or less (mockup 1: 24.7 and 24.0; D226). Where the nebula adds under 0.5/255, the sky's luminance has a median of 4/255 or less and a standard deviation of 0.5/255 or less (D364) |
| AC-7 | Rings are continuous (M41) | Along a ring, the line's peak luminance varies by 10% or less (today +51% every 15.4 px). On the draw list: blended opacity at Marrow's ring at the widest is within ±15% of the asked value. *Hardware* |
| AC-8 | Rings are hairlines in `accent` (D460) | 0.15 mm wide or less, at M41's fade. *Hardware* |
| AC-9 | No body is a hole | Each drawn disc's mean luminance is at least 1.3× its sky ring at 1.5 to 3 radii (Marrow at mid is 0.84× today). "As last reported" dimming stays, above this floor |
| AC-10 | Valen is the brightest thing at the widest view | Its photosphere's peak is above every other element's on all three devices |
| AC-11 | Text and focus read against the sky | Tag text reaches 4.5:1 against the 95th percentile of the sky within 5 px of its box (the median hides a star or a corona streak), with a 0.3 mm dark halo, `background` at 0.82. The readout's lines reach 4.5:1. Map focus rings reach 3:1 against the corona and lit discs, by M52's keyline. Controls over the world keep an outline |
| AC-12 | Valen is findable from every pose | Off the view: the edge light and "VALEN n AU", clear of every covered rect (the cluster, the title, the card, Legend). In the view: the corona |
| AC-13 | Hollin at mid and near | At least 12 mm at mid on the desktop, with at least 5 band edges across the disc. At near, at least one storm oval on the lit half. Side by side with mockups 2 and 3 |
| AC-14 | Cradle and Veil are distinct at a glance | A lit-half ΔE76 of at least 40 at near on every device (54 today). Cradle's lineae visible at 8 mm or more, side by side with mockup 4 |
| AC-15 | Veil's limb is warm | On the day side, the outer 10% ring has b* at least that of the interior. The hue stays the approved mockup's rust (D223) |
| AC-16 | Overlay sizes in mm hold on every device | The name at 2.9 mm, the line at 2.3 mm, the point mark at 1.2 mm with its ring, measured from the draw list. This is recorded in UIDesignSystem 4 as D200's exception to "nothing smaller than the body em" |
| AC-17 | Nothing pops | M36's sweep, on draw lists, at all three bands and on all three devices |
| AC-18 | Folded moons stay findable (**retired by D236**) | At the phone's widest view, where Hollin is 10.9 px across, pips stand at least 1 mm apart or merge into the count, and the selected pip's brackets stay visible (M38) |
| AC-19 | The world and its overlays are drawn in layers | The draw list is in three layers. 1, the world: the sky, Valen's edge light, the bodies far to near with the corona. 2, the diagram: rings, trails, the light layer, point marks, the selection. 3, the labels: tags, pointers, the readout, the controls. Diagram and labels are flat Theme tokens, never lit. Judged by the order of shape kinds in the draw list, and by Veil's lit half within ΔE 3 with and without the edge light |
| AC-20 | Every overlay colour is a Theme token | No colour literal in the map's overlays. Rings, trails and the diamonds of tags are `accent`, the home base's are `home`, and a bar is its mark's colour (D460); amber keeps meaning "requires attention" (D223) |

### The test plan

**The bench.**
- **The clock.** The camera's clock is injected through `Show`, in milliseconds. `Run(ms, fps)` steps it by round(k × 1000 / fps), counted cumulatively, so every rate meets at whole seconds. `Settle()` steps 16 ms frames until no motion frame is asked for, and fails after 10 s.
- **No test reads real time.**
- **Fixtures in one shared header,** registered in the test project's `.vcxproj` and `.filters`:

  | Fixture | Pixels | Density | Mode |
  |---|---|---|---|
  | Desktop | 3200 × 2000 | 7.559 px/mm | Mouse, matching the preview |
  | Tablet | 2560 × 1706 | 9.343 px/mm | Touch |
  | Portrait phone | 780 × 1688 | 11.143 px/mm | Touch |
  | Landscape phone | 1688 × 780 | | |

  The header also holds:
  - the moment: day 2 08:26, `SimTime{} + 48,360 s`, with Cradle's report heard;
  - day 3 10:10, with the scout;
  - a run with no outpost;
  - delay scale 500;
  - tilts of 20° and 75°.

  `DAY_TWO_SECONDS`, duplicated today in two suites, moves into it.
- **Every loop in a test asserts a minimum count.**

**New tests, by the rule they prove.** All settle unless stated.

| Test | Rule | What must hold |
|---|---|---|
| `TheButtonsAndKeysKeepTheMiddle` | M5, M10 | A step in, a step out and three out, off the star: the middle drifts ≤ 1 px on every eased frame; 8 × 0.25 wheel notches equal 1 × 2 within 1e-12 in ln s |
| `TheWheelZoomsAboutTheCursorBothWays` | M10 (D220, D323) | Wheel +2 with the cursor on Tessaly at the widest, then −1: Tessaly's pixel moves ≤ 1 px on every frame of the way out; at 75° tilt the horizon clamp holds both ways; with no cursor the middle stays within 1e-2 m both ways |
| `AWheelOutAndBackInReturnsToTheStart` | M9, M10 (D323) | −k then +k notches, k = 1, 3, 5, the cursor at (1400, 300) off the middle, tilts 20°, 45° and 70°, at 60 and 144 fps, each notch settled or the next two frames after it, the way back begun once the way out has settled or one or two frames after its last notch: ln s within 1e-12, the focus within 1e-2 m, and the view never further out after the reversal (measured: 0, 1.4e-6 m and 0 over 108 runs) |
| `AWheelOutAndBackInWithTimeRunningKeepsTheGroupInPlace` | M12 (D323) | From 3 × 10^7 m/mm on Hollin, four notches out past 10^8 and four back, two sim hours a second, at 60 and 144 fps, settled or not: Hollin's pixel returns within 1 px and Hollin is still followed (measured: 0 px; 67.8 px with the old rebase to the star) |
| `TheWidestNotchCentersTheSystem` | M7, M10 (D323) | Notches out about an off-centre cursor until the widest: anchor on the star, offset zero, eased onto it, the focus within 1e-2 m of the star; a notch more changes nothing; panned at the widest, a key out changes nothing and a notch out centres; half a notch from the widest, a notch out centres |
| `AWideViewKeepsItsGroupUntilAPan` | M12 (D323) | Zoomed out past 10^8 m/mm from Hollin, the view follows Hollin; a drag under 2 mm keeps it, past 2 mm puts it on the star with the plane still under the finger; an arrow's step puts it on the star and moves the focus within 1e-2 m |
| `APinchKeepsThePointUnderTheFingers` | M10 | A centroid at (0.3w, 0.7h), scale 1.5, delta (40, −25): the plane point follows the fingers within 1 px. One event equals N split events within 1e-9. At 75° the horizon clamp holds |
| `TheFirstBundledPinchIsAppliedOnce` | M6 | The recognizer's output gives Δ ln s = ln 1.25 ± 1e-6 |
| `AReversalRebases` | M9 | Wheel +3, then −3 at 50 ms: ln s returns within 1e-12, and the path never goes further in after the reversal |
| `BothClampsDiscardOverflow` | M7 | At the widest, − ×4 then + ×1 lands one step in. The same at the closest. The control's disabled state is set |
| `HeldZoomRate` | M5 | Held + with no KeyUp: the rate is within ±5%, and repeats add nothing |
| `SameSettledPoseAt30_60_144Fps` | M8, M9 | Wheel +2 at 0 ms, a 200 px pan at 120 ms, wheel −3 at 250 ms. Settled: ln s within 1e-12, the focus within 1 m, the angles exact. Mid-ease within 1e-9 |
| `NinetyFivePercentWithin250Ms` | M8 | A press reaches 95% of its step by 250 ms, and snaps by 1 s |
| `MotionEndsAndStopsAskingForFrames` | M34 | 16 ms while easing; then the star's schedule; then nothing. A dt of −5 s changes nothing; a dt of +600 s snaps; no NaN |
| `APausedSimStillEases` | M33 | The ease completes with bodies bitwise still. At the closest zoom on Cradle, at 1 sim min per frame for 60 frames, Cradle stays within 0.5 px |
| `RecenterFollowsTheBody` | M12, M21 | Scale, turn and tilt are bitwise unchanged. The target stays centred within 1 px over 10 sim minutes |
| `ReanchoringIsInvisible` | M12 (D323) | Star → Group zooming in through 10^8 m/mm, the group kept zooming back out, and Body → Group on a pan: the focus moves within 1e-2 m |
| `ATapOnHollinSelectsItAndMovesNothing` | M15, M20 | Hollin's card shows, and the pose is bitwise equal |
| `ASecondTapEntersOnlyIfNothingMoved` | M15 | Cradle tapped twice enters. A pan between the taps does not. Veil tapped twice stays on the map |
| `ATapPicksWhatWasDrawn` | M16 | During an ease, a tap at X's last drawn pixel selects X |
| `APickChangesOnceInAOneWayPinch` | M17 | A fixed pixel over Cradle and Hollin, in 30 pinch steps outward: the pick changes once |
| `AClusterCardListsItsMembers` | M18 | At W, Hollin's card lists Cradle, Veil and Marrow, and on day 3 the scout. A chip selects without moving the camera |
| `TheGestureThatLeavesIsConsumed` | M31 | 30 pinch steps of 0.95, crossing 0.75 at step 6; and wheel −1 then 15 × −0.1 every 33 ms. Both settle on the captured pose |
| `TwoFingerGesturesEndOnce` | M2 | GestureRecognizerTests: every pinch, twist and tilt ends with exactly one `TwoFingersUp` |
| `TheHandoffTable` | M28 to M30 | One test per row, including both reversals and the lost outpost |
| `TheMapReturnsExactlyAfterTheBase` | M27, M29 | Turn +30°, tilt 40°, a pan, zoom ×4, View base, 60 sim minutes, back: the angles and ln s within 1e-12, the followed body's pixel within 1 px (6.6 px today), the tags in the same places, the last glide frame equal to the destination within 0.01 px |
| `ANewRunStartsFresh` | M4 (D221) | A new run from the developer page opens on the first visit, not the last run's pose |
| `FirstVisitIsLocal` | M26 | On every viewport: Cradle and Veil apart and tagged; Hollin in view; the readout drawn; no text ending in " ▾"; the phone's pointers kept; with no outpost, the seat centred within 1 px |
| `ResizeMidGlide`, `ResizeMidEase` | M13 | A tablet turned to portrait halfway through: ends on time plus one frame, refitted, with Cradle and Veil apart. The middle drifts ≤ 1 px, and no NaN appears |
| `TheWheelOutCountsOneGesture` | M32 | 0.4 of a notch, a 300 ms gap, then 0.6: the player stays in the base |
| `FoldIsTurnInvariant` | M37 | The same folded count at turns of 0°, 90°, 180° and 270°. **Gone with D236;** `NothingAppearsOrGoesAsTheViewZooms` holds every moon in the scene at every step |
| `NothingPops` | M36, AC-17 | 400 steps of 0.05 notch: opacities monotone in size, ≤ 0.25 per 1.10× step, and a ±0.05-notch oscillation makes at most one switch |
| `RingsFadeInMillimetres` | M41 | The same opacity at the same diameter in mm on all three devices |
| `TheStarHandsOff` | M42 | Checks at e = 0.3, 0.5 and 1.0. Never both the corona and the edge tag at full |
| `TheWidestFitsTheKnownSystem` | M43 | No edge pointers at 20° and at 75°. On day 2 Hollin's tag reads "HOLLIN · 3 moons · YOU"; "HOLLIN · YOU" since D236 |
| `ProjectionKeepsPrecision` | M45 | Cradle at the closest zoom with the focus 43 AU away lands on the same pixel within 0.01 px as with the focus at Hollin |
| `TheScaleReadoutFollowsTheScale` | M48 | A table from 10^6 to 2.5 × 10^11 m/mm: the bar's length times the scale equals D within 1%, never "0", and no line cut |
| `TheFiguresAgree` | figures | At delay scale 500, a body's tag and its card give the same light delay |
| `TheScoutIsTaggedFirst` | priority order | Day 3 10:10, at N: the scout's tag is placed |
| `TheOldLightJumpArrives` | M25 | Day 3 10:10, tap the hint: the scout is selected, on screen and tagged |
| `OverlaysOwnTheirInput` | M2 | A wheel over the card or the rail does not zoom. A pinch that starts on the map keeps the map across the rail |
| `KeyboardReachesTags` | M52 | Tab from the map to Cradle's tag, then Enter, gives Cradle's card |
| `TheLayersAreInOrder` | AC-19 | The order of shape kinds in the draw list |

**Existing tests.**

| What changes | Tests |
|---|---|
| **Deleted** | `ABodyWithoutABaseEndsInItsSheet` (dead path); `ATapOnHollinFramesItsGroupAndTheMoonsPart`; the helper `Framed()` |
| **Changed** | `ItOpensOnTheHomeBase…` (drop `ShownFraming()`); `TheStarIsSizedByTheRule…` (start at the widest and settle); `DockedTheSeatIsABadge…` (no menu tap); `EveryZoomKeepsTheMiddle…` (the pinch is split out to M10); `ATapPicksTheBodyUnderItAtEveryFraming` (a loop over scales, where Hollin now gives a card); `TheHomeBaseIsAlwaysTagged`; `TheFullSystemFitsEvenThePhone` (through the clamp); `ATwistTurns…`; `TheKeysTurnTiltAndRecenter` (Home no longer levels); `AtTheStartTheHomeGroupShowsCradleAndVeilApart`; `ThePhonesHomeGroupPoints…`; `TheGlideEases…` (adds turn, tilt and the destination); `SystemCameraTests::TheZoomRange…` (the widest grows about 11%, M43) |
| **Kept and extended** | `AZoomOutAtTheWidest…`; `OutThenInReturns…`; `APinchOutPastTheBasesWidest…`; `ATapSelectsAndViewBase…`; `TheStarBoils…`; `AGlideTakesNoOther…` |
| **Untouched** | The flat `MapScreen`'s suites (FramingTests, MapCameraTests, MapScreenTests, MapLabelsTests, MapMarksTests), which test `FramingKind`, not `SystemFraming` |

**The preview.**
- **New driver actions:**
  - `settle`;
  - `wheel:N[@X,Y]`;
  - `pan:DX,DY`;
  - `pinch:S@X,Y`;
  - `resize:WxH`;
  - `scale:M`, for art captures only and never as a player's route.
- **`Shoot.py`:**
  - The `{d,t,p}-system-home` shots go.
  - The `-view-*` shots are rebuilt as `{d,t,p}-map-{first,widest,mid,turned}`.
  - New shots:
    - `t-map-glide-{0,25,50,75,100}`;
    - `t-map-fade-{1..6}`, in half-notch steps;
    - `t-map-hollin-card`;
    - `t-map-recenter`;
    - `t-map-return-{before,after}`, around `advance:60`;
    - `p-map-rotated`;
    - `d-map-valen-offscreen`.
  - Every shot settles rather than waiting 500 ms.
- **Metric scripts** under `Tools/ScreenPreview/` for AC-1 to AC-6, AC-9 to AC-16 and AC-18. These are development tools (R14).

**The owner's hardware checklist.** It becomes `Design/Playtests/SystemMapHardware.md` in PR2.

| # | What the owner does | What must hold |
|---|---|---|
| H1 | x64, with a detented wheel and then a precision touchpad | The middle holds. Nothing zooms after a base exit or from inertia. 300 ms of quiet is enough |
| H2 | Record a 4-notch zoom on a 60 Hz and a 144 Hz monitor | The ease takes the same time, ± one frame. CPU stays under 6.9 ms during motion at 144 Hz. Frames stop 1 s after settling and after the star's 60 s |
| H3 | ARM64 Snapdragon X, touch: fingertips on Cradle, then pinch | Cradle stays under the fingertips. Twist and tilt classify. The 0.75 pinch leaves without zooming the map. A second tap enters. Targets are ≥ 9 mm. The 1.5 mm gap between + and − holds under a finger |
| H4 | Fold the 2-in-1's keyboard back mid-glide | The layout reflows, and the pose is kept |
| H5 | Rotate or resize mid-glide | No snap-back and no blank frame |
| H6 | The native GPU: the closest zoom on Cradle at high dev speed | No jitter. Valen's edge light shows. A slow touchpad zoom fades rather than pops. Rings are continuous hairlines (AC-7, AC-8) |
| H7 | Sleep, resume, or set the clock back a minute mid-motion | Motion completes or snaps, and never reverses |
| H8 | Hold + on a keyboard | M5's rate, with no stutter from key repeat |
| H9 | Release builds on x64 and ARM64 | H1 to H3 pass |

### Pull requests

| # | What lands | Done when |
|---|---|---|
| 0 | This section and D219 to D225. No code | Done: approved on 10 December 2026 |
| 1 | **Camera core.** `MapPose`, `MapIntent`, the reworked `SystemCamera`, the monotonic clock (M33), easing, clamps and timestamped input (M5 to M10), the pinch about the fingers, anchors and rebasing (M12), glides as camera transitions (M29), picking on the retained scene (M16), the bench's clock and fixture header, the driver's `settle`, `wheel`, `pan` and `pinch`. ADR-049 lands as a file. The framing menu is still there | The camera tests above pass; Debug x64 and ARM64 build; the checkers and CI are green; the previews differ only where the pinch now holds the fingers. **Landed on 10 December 2026 without `MapIntent` and the fixture header, which move to PR 2** (ADR-049, "Not done here"). The previews' only differences are the 2.4 s that `settle` adds, which moves the star's surface and ends the top bar's change flash, and the draw order of two bodies that do not overlap; no route pinches |
| 2 | **The continuous map.** `MapIntent` and the bench's fixture header, from PR 1. Everything under "What goes". The four-state handoff, its reversal and consumption, with `TwoFingersUp` and KeyUp (M28 to M32). The first visit and restore (M26, M27). Recenter, Home, the second Home, the arc and Level (M21 to M24, per the answers). Selection of any body, the new cards and the cluster's card (M15 to M20). The rail's jumps (M25). The widest clamp (M43). The cluster, readout, crumb, discovery footer, keyboard and layout (M47 to M53). The previews rewritten, the hardware checklist, and the amendments to `Archive/Interface.md` 3.3, 8.5 and 8.7, `UIDesignSystem.md` 4 and ADR-045 | The handoff, selection, first-visit, restore, readout and keyboard tests pass; the rewritten shots render; nothing anywhere ends in " ▾". **Landed on 10 December 2026, in five commits** (ADR-050). The latches stay with PR 3, so the crumb reads the scene's fold state until then. The closest zoom's readout reads "20,000 km", not M48's "10,000 km". M43's widest is measured in ADR-050 and replaces the "about 11%" above. The hardware checklist is `Design/Playtests/SystemMapHardware.md` |
| 3 | **Detail by approach.** `SceneMemory` and its latches (M35, M40). The fold ratio, the pips and their picking (M37, M38, M17). The sphere ↔ point fade (M39). Rings in mm, drawn once (M41). The star's hand-off and the edge light under the bodies (M42). One priority order for tags and marks, the cluster tag, far-place ages, "Live · not surveyed", contacts' words, one light function, edge pointers and PageUp/PageDown (M44, M50). A far place's card offers "Send a ship here" for survey and move, and gives its flight time at 1 g (D224). The map-use log (D225) | The detail, label and figure tests pass; `t-map-fade-*` shows no pop on the draw lists; the log's own test pins its header. **Landed on 10 December 2026, in four commits** (ADR-051). M37's band breaks M36 for Marrow by 0.003, left for the owner (ADR-051, Open). The tags give distance in the card's words, so the star's edge tag reads "VALEN  8.59 AU". The map-use log is `MapUse.csv` |
| 4 | **Art.** No camera changes. AC-1 to AC-20: the backdrop's star placement, the teal, the nebula's scale, halos, keylines, layer order and tokens, the surfaces' level of detail (M46). Captures go to the owner, side by side with mockups 1–4 | The metric scripts pass on every capture. The owner approves the captures against the checklist. **Landed on 10 December 2026, in one commit** (ADR-052). `Tools/ScreenPreview/MapMetrics.py` passes AC-1 to AC-6, AC-9 to AC-16 and AC-18 on the nine map shots. `SystemScreenTests` carries AC-17's sweep and AC-19's order. Rings stop where a body stands on them, as the mockups draw them. A moon's tag now fades out with its weight rather than going at the fold latch. Contacts move to `warning`. One tag still loses its room at full opacity in the desktop's sweep, which is left for the owner (ADR-052). The captures and the hardware checks, AC-7 and AC-8, are the owner's |
| 5 | **The owner's answers after PR 4.** D226 to D232: the sky held to the mockups, the band of 1.51, the tag fade on the clock, the turned phone's sheet, " · " in the tags, and the readings confirmed | `MapMetrics.py` passes with AC-1, AC-4 and AC-6 tightened; `NothingPopsOnTheDrawList` follows each fade frame by frame with no pop; the turned phone's card fits. **Landed on 10 December 2026, in one commit** (ADR-052, "After PR 4") |

After PR 5 come the owner's hardware runs, H1 to H9. They are made at G0's day 0 (D339; `Playtests/C12-RunSheet.md`, section 9).

### ADR-049: "The map's camera: one pose, one pipeline"

It was drafted here for review and landed as `Design/ADR/ADR-049-The-Maps-Camera.md` with PR 1, which records what PR 1 left to PR 2. The ADR is where its context, its decision and what it forecloses are read.

### Disagreements settled here

| Between | The disagreement | Settled as | Why |
|---|---|---|---|
| The architect's τ = 80 ms and the RTS designer's "settles within 250 ms" | A full snap takes about 707 ms | "95% within 250 ms" (M8) | With τ = 80 ms, 95% lands by 240 ms. Settling fully in 250 ms needs τ ≤ 28 ms, which reads as a jump |
| The graphics engineer's fold band (1.0–1.3) and the art director's "at least 1.5×, at most 0.25 a step" | 1.48× and 0.34 a step | A band of 1.0–1.5 (M37) | It meets both rules: 1.84× and 0.24 a step |
| The architect's frame-boundary rebase and the graphics engineer's review | ×0.633 against ×0.686 by frame rate | Input applied at its timestamp (M9) | Settled poses must not depend on the frame rate |
| The architect's pinch solve and the graphics engineer's review | 2.6 view heights per pinch at 75° | The horizon clamp (M10) | |
| Rebase tolerance: 1e-6 m or 1e-2 m | | 1e-2 m (M12) | One ulp of a double at 43 AU is about 1e-3 m |
| Follow hysteresis (graphics) against a single threshold (architect) | | A single threshold (M12) | Re-anchoring is exact, so nothing is seen to switch. The graphics engineer withdrew theirs |
| Point ↔ sphere at 0.5–0.7 mm (graphics) or 0.6–0.75 mm (art) | | 0.5–0.7 mm (M39) | The art director adopted it |
| Ring fade at 1.3–4.3 mm (graphics) or 1.6–5.3 mm (art) | | 1.3–4.3 mm (M41) | The art director adopted it. Both are "12–40 px" at different densities |
| A clock-driven label fade (art) against "detail is a function of the pose" (graphics) | | No clock fade; instant switches under hysteresis (M35) | The art director accepted this as the fallback. It keeps settled frames testable |
| Wheel quiet gap: 250 ms (architect) or 300 ms (RTS) | | 300 ms (M31) | It outlasts touchpad inertia; checked on hardware in H1 |
| A long glide: past one view-width (RTS) or two (UI/UX) | | Whenever the target is off the view (M23) | A straight glide at 1.5 widths still crosses empty sky |
| Re-anchoring: on any pinch (architect) or on 2 mm of centroid travel (RTS) | | 2 mm, for a pan; a pinch keeps the anchor (M12) | A pinch about the fingers already holds the point the player is looking at |
| The selection marker on the pip (graphics) or on the primary (UI/UX, RTS) | | On the pip (M38, M19) | UI/UX and art both adopted it. "CRADLE · with Hollin · 3 moons" measured 43.5 mm against 25.9 mm, and the phone's tag already reaches the screen's edge |
| Latches recomputed on restore (art) or saved with the pose (architect) | | Saved (M27, M35) | Otherwise a restored frame can place its tags differently |
| A request during a glide: dropped (QA) or reversed (architect) | | Reversed (M30) | QA adopted it |
| Ring colour: `accent` (art) or `mutedText` (UI/UX) | | `mutedText` (M41) | An accent ring through an accent selection ring hides which one means "selected" |
| The cluster's zoom buttons: Quiet (`UIDesignSystem.md` 6.6) or Secondary | | Secondary on a panel (M47) | A Quiet button over the corona has no edge. 3.3's example is amended in PR2 |
| Cluster tag: the most important hidden thing (RTS) or always "· YOU" (game designer) | | "· YOU" always, and an open decision appended; the decision wins where one word fits (M44) | What needs the player outranks where the player is, and the second never changes in A |
| Step size for "G to N in 3 inputs" | A 3.4× step makes fine zoom coarse | Met by a held key in about 1.1 s (M5), with presses at 2× | The game designer reworded their requirement. D221 settles 2× |

### Dissents from the decided items

**D-1, on decided item 3: the wheel should zoom in about the cursor.** The RTS designer raised it, with the game designer's case added in review. **Accepted (D220).**
- **First case, from the draw list.**
  - *Input:* one wheel notch in, with the cursor on Tessaly Reach.
  - *State:* the desktop's widest view. Tessaly is 1121.8 px right of the middle, and the map's half-width is about 1290 px.
  - *What goes wrong:* Tessaly moves to 1682.7 px, under the rail.
- **Second case, which carries a decision.**
  - *State:* day 3 at 10:10 on the desktop. The scout sits 952 px right of the middle.
  - *Input:* one notch in, toward the scout.
  - *What goes wrong:* the scout moves to about 1428 px right of the middle, past the map's edge. Selecting it, pressing Home and zooming takes three inputs, at the one moment the game is urgent.
- **Their proposal:** the wheel zooms in about the cursor and out about the middle.
  - Zooming out about the middle still answers D187's report.
  - Buttons, keys and the pinch are unchanged.
- **What it costs:**
  - The wheel's middle-fixed test splits in two.
  - The cursor's point needs the same horizon clamp as the pinch (M10).

**The jump extension (game designer, reclassified by the RTS designer).** Decided item 2's "restore the last pose" is kept. A jump from the rail then selects its subject and recenters on it (M25). This adds to item 2 without overturning it. Approved with the design.

No other role found a concrete failure in a decided item.

### Questions for the owner

**Answered on 10 December 2026.** The owner chose the recommendation, marked ✓, on every question (D220 to D225), and deferred Q17 to SB.

- **Q1. Dissent D-1: how does the wheel zoom?**
  - ✓ In about the cursor, out about the middle.
  - Both ways about the middle, as decided.
  - *Recommended* because the scout case loses the threat on the first notch.
- **Q2. What does one press of + or −, as button or key, step?**
  - ✓ 2×, with a held press continuous.
  - 3.4×, so that three presses go from G to N.
  - *Recommended* because a 3.4× step throws a body at 40% of the half-width off the view on one press.
- **Q3. May a folded moon show as a pip on its primary's limb, carrying its selection and "YOU" (M38)?**
  - ✓ Yes.
  - No: the fold leaves only the count on the tag.
  - *Recommended* because without pips, "YOU" and a selected moon are words on Hollin's tag from 2–3 notches out.
- **Q4. Should there be a Level control (M24)?**
  - ✓ Yes, shown only when off the default, back to D203's turn and 55°.
  - Yes, back to north and 55°.
  - No.
- **Q5. Does a second Home, already on the selection, go to the active Outpost (M22)?**
  - ✓ Yes.
  - No.
- **Q6. Does Recenter follow a contact or a ship, as well as a body (M1, M12)?**
  - ✓ Yes.
  - Bodies only.
- **Q7. Tag bars and rings.** D207 makes amber mean "requires attention".
  - Tag bars: ✓ `accent`, or amber as the mockups have them.
  - Rings: ✓ `mutedText`.
- **Q8. Veil.**
  - ✓ The rust of the approved mockup and `PlanetPS.hlsl`, with a warm limb.
  - The ochre haze your brief named, which changes the palette.
- **Q9. Starfield density.**
  - ✓ The same per millimetre of screen.
  - The same per angle of sky, which makes the phone 4.7× denser and can bury Tessaly's 1.2 mm point mark.
- **Q10. When does the session end, for the pose?**
  - ✓ At process exit, or when a new run is started from the developer page.
  - At process exit only.
- **Q11. The base's zoom.**
  - Should the wheel-out count only within one wheel gesture (M32)? ✓ Yes.
  - Does the base gain a zoom range, which would give item 6's "at its widest" a meaning? ✓ Not in this work.
- **Q12. The art target.**
  - ✓ The approved mockups `D200/1.png`–`4.png`.
  - The `slice4/` captures. They are today's map.
- **Q13. Do you approve AC-1 to AC-20 as the named checklist (decided item 7)?** ✓ Approved (D223).

Q14 to Q17 are outside the camera, but the map exposes them.

- **Q14. Marrow's card in A.**
  - ✓ Offer "Send a ship here" for survey and move, as the rules and D192 already allow. This amends D176's "inspected but not acted on".
  - Keep D176, and correct the card's wording.
- **Q15. A log of map use for G0's debrief question 4.**
  - ✓ Yes, in a file of its own, so that Visits.csv's pinned header stays.
  - No.
- **Q16. Flight time on a far place's card** ("flight at 1 g: 2 d 5 h"), amending D177's list.
  - ✓ Yes.
  - No.
- **Q17. Stage B.** Two questions wait for SB:
  - whether B opens on band N rather than the active Outpost's group;
  - whether a governed colony fades by its report's raw age (D93) or by how late its next report is.
  - ✓ Defer both to SB.
  - **Answered on 11 December 2026 (D249, D250):** B opens on band N; a governed colony fades by how late its report is.

### Questions after PR 4

**Answered on 10 December 2026.** PRs 1 to 4 left these open, in ADR-050 to ADR-052 and in the captures put beside mockups 1 to 4. The owner chose the recommendation, marked ✓, on each (D226 to D232).

- **Q18. The nebula is heavier than the mockups'.** Its coverage was within the mockups' range; its clouds were 1.7× as bright and as saturated.
  - ✓ Tone it down to the mockups, and tighten the checklist to hold it there.
  - Keep it.
  - Judge on hardware first.
- **Q19. The stars look sparser and fainter.**
  - ✓ Compare at the same physical size first, and retune only if they still differ. They did: 1.7 stars per 100 mm² against mockup 1's 2.6, each half as bright seen at its 96 dpi, and on a lattice where the mockup's are scattered.
  - Raise the density now.
  - Keep them.
- **Q20. Tag bars.** ✓ Steel `accent`, as D223 has it, not the mockups' amber.
- **Q21. Contacts.** ✓ `warning`, with ships `accent` and traders `standing`, on both maps.
- **Q22. Marrow breaks M36 by 0.003.** ✓ Widen M37's band to 1.51. Or relax M36 to 0.26, or leave the exception.
- **Q23. One tag loses its room at full opacity in the desktop's sweep.** ✓ Fade a tag over about 0.2 s as it finds or loses room, amending M35 and M36. Or accept it for now.
- **Q24. A moon's tag fades with its weight through the fold, so for a moment it can show while the moon is counted in its primary.** ✓ Keep the fade. Or count the moon only once its tag has gone, or hide the tag at the fold.
- **Q25. Rings.** ✓ Keep their 0.42 peak and the cut that ignores depth, and judge both on hardware (AC-7, AC-8). Or lower them to 0.30, or cut a ring only behind a body.
- **Q26. A phone turned to landscape has no room for the card (ADR-050).** ✓ The card as a sheet up from the foot. Or the landscape layout, or not a supported shape.
- **Q27. The widest.** ✓ ADR-050's measured figures. Or never narrower than before.
- **Q28. The closest readout.** ✓ "20,000 km", and M48's example is corrected. Or a closer zoom, or a shorter bar.
- **Q29. The star's edge tag.** ✓ "VALEN · 8.59 AU". Or as built, with two spaces, or the mockup's "VALEN 8.6 AU".
- **Q30. Readings taken while building.** ✓ All four accepted:
  - M40's count follows M17;
  - a folded moon's fading disc takes a tap as its pip would;
  - the scale readout keeps one decimal;
  - "Live · not surveyed" assumes the seat is in the home group, until SB.
- **Q31. AC-3 and AC-11.** ✓ As measured: AC-3 on a star's brightness, AC-11 without the halo.

### After the playtest of main

**Decided on 10 December 2026 (D236).** Playing main, the owner found that moons popped out of Hollin as the view zoomed in, and asked for a regular solar-system view. Of the ways offered, they chose to draw every moon at every zoom, where it is.

- **Drawn.** Every moon, at every zoom, where it is, at the size rule's size. No fold, no weight, no pips, no "· 3 moons".
- **What it costs.** Zoomed out, Cradle and Veil sit on Hollin's disc and cannot be told apart.
- **Picking.** A moon drawn inside its primary's 9 mm target means the primary to a tap. The primary's card lists it as a chip (M18), and the crumb names the system until no moon is inside that target (M49). Edge pointers skip a far moon inside its primary's target.
- **Tags.** A moon's tag is placed like any other. A tag that first finds its room fades in over D228's 0.2 s rather than appearing, and the fade is eased, so that at 60 Hz its first and last frames are under M36's 5%. A sphere fades to nothing rather than to a 1% cutoff, for the same reason.
- **No latch.** The huddle test has no hysteresis. A view held exactly where a moon enters its primary's target can switch the crumb and the chips from one frame to the next; nothing on the map itself changes.
