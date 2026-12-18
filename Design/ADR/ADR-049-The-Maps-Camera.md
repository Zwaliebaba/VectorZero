# ADR-049 — The map's camera: one pose, one pipeline

Status: accepted, 10 December 2026, with PR 1 of `Design/Game/System-Map.md` 2.19. The owner's decisions D219, D220 and D221. It amends ADR-045's camera and ADR-037's glide.

## Context

ADR-045 gave the 3D system view a camera, `GameApp::SystemCamera`, holding a focus, a scale, a tilt and a turn. `Game/System-Map.md` 2.19 found six faults in how it was driven:

- **The pose was held in three places.** `SystemCamera` had the focus and the scale. `SystemView` had pending framings and views. `SystemScreen` kept the map's place as an absolute `Framing` in `m_mapView` and `m_glideFrom`.
- **A return from the base drifted.** The view kept was an absolute centre, so a group that moved while the player was in the base came back somewhere else. Measured on the tablet, Hollin's sphere moved 6.6 px after 60 sim minutes in the base and 64.4 px after 600.
- **Discrete input jumped.** A button, a key or a wheel notch moved the view at once, a factor of 2 in a frame.
- **The pinch zoomed about the middle.** The fingers' point slid away, and split events did not compose to one.
- **The clock was `system_clock`.** It can step backwards, and the input it eased against was read at the frame, not at the time it happened.
- **A tap was picked after the view had moved.** It read the scene built after the frame's own input, so during any motion it could select something the player never saw under the finger.

## Decision

**One pose.** `MapPose` is a public aggregate: `logScale` (ln of metres per millimetre at the focus), a `MapAnchor` (the star, a group or a body), the focus's `offsetMeters` from the anchor, `turnRadians` and `tiltRadians`. The focus is `MapAnchorAt(anchor, t) + offset`, sampled at the sim time of the frame being drawn. A pose kept while the bodies move still looks at the same thing.

**`SystemCamera` is the only writer of poses.** It holds the pose shown and the pose asked for, and at most one zoom pivot. Its operations fall into three kinds:

| Kind | Calls | Behaviour |
|---|---|---|
| Placed at once | `Frame`, `SetAngles`, `Place`, `Hold` | Shown and target together. For framings, a glide's frames and a restore |
| Discrete, eased | `ZoomBy`, `TurnBy`, `TiltBy`, `PanBy`, `EaseTo` | The target moves; the shown pose follows |
| Gestures | `Drag`, `Pinch`, `Twist`, `TiltDrag` | Shown and target together, cancelling any ease, never eased |

`Advance(milliseconds)` moves the shown pose toward the target by α = 1 − exp(−dt / 80 ms), in ln-scale, offset, turn (the shorter way) and tilt together. It snaps onto the target once |Δ ln s| < 1e-4, the focus is within 0.05 px and the angles within 1e-4 rad. A step back changes nothing, and a step over 2 s lands. It returns whether the view still moves, which `MapResult::moving` carries to the screen, and the screen asks for a frame every 16 ms while it does.

**What each input keeps fixed** (D220, M10):

- Buttons, keys and the wheel out change `logScale` only, so the middle stays fixed in double (the wheel out amended by D323, below).
- The wheel in keeps the plane point under the cursor fixed, as a pivot: the point under the cursor, held relative to the anchor, and the offset solved from it on every eased frame, not only the last.
- A pinch keeps the plane point under the fingers. The previous centroid is position − delta, so the recognizer's bundled first step is applied once, and split events compose to one.
- The solve is closed form, because `ToPlane(p) − focus` grows with the scale and does not depend on the focus. Near the horizon the point is held to 4 camera distances from the focus, along the pixel's direction, and a ray that misses the plane uses that point.

**Clamps** (M7, M11). The target's scale is held to [ln 10^6, ln widest], and overflow is discarded, so a reversal at a clamp moves on the next press. A step against the zoom under way starts from where the view is (M9). A drag of d mm moves the focus by at most 3 × d × the scale. A drag, a pinch or an arrow keeps the focus within the farthest known orbit × 1.15.

**Anchors** (M12). Narrower than 10^8 m/mm the view follows the group nearest its focus, and wider, the star (amended by D323, below: wider, the group it followed). Recenter anchors on the selected body, or the home group. A drag of 2 mm in all frees the view from a body. Every re-anchor moves both poses and the pivot by the same exact difference of anchor positions, so the focus moves less than 1e-2 m.

**Amended by D323 (C-34).** The wheel zooms out about the cursor too, by the same pivot and horizon clamp, so a notch out and a notch back in with the cursor still return the view: `SystemCamera::WheelBy` takes the wheel's notches, `ZoomBy` the buttons' and keys'. A step out's target focus is held inside M11's bound; where the bound moves it, the pivot is dropped and the view eases straight there. A notch out that reaches the widest scale, even in part, lands on the full system, centred on the star with no offset; at the widest and centred, a notch is discarded. A view wider than 10^8 m/mm keeps the group it follows rather than taking the star; a view is narrow only when both its shown and target scales are, and then follows the group nearest its focus. A drag of 2 mm, an arrow's step, or the widest notch puts a wide view on the star. The opening pose is anchored on the home group at every scale. M9's rebase on a reversal no longer applies to the wheel: a notch against the ease under way moves the target by the notch, never past the shown scale the old way, and what the notches ask beyond that is kept while the wheel turns on the same way within its 300 ms quiet time, so a flick out and back lands exactly on the start; keys and buttons keep the rebase.

**A viewport** is set on the camera each frame (`SetViewport`). A change of size keeps the scale, the anchor and the offset, refits the widest, and ends a pivot where its target already is (M13).

**The clock** (M33). Input events carry `timeMilliseconds`, stamped by `Window::WindowProc` from `NeuronClient::MonotonicMilliseconds()`, the steady clock. `WallClock::MonotonicNow()` reads the same clock, and `Client` passes it to `SystemScreen::Show`. `SystemView` advances the camera to each event's time before applying it; an unstamped event, as the bench and the preview send, is taken at the frame's time.

**Glides never write the map's pose** (M29). Entering a base first ends the ease with `HoldPose`, so the pose kept is the last one drawn. Each glide frame interpolates from `FramingOf(mapPose, t)`, recomputed at the frame's sim time, and the glide out ends with `PlacePose(mapPose)`, the pose exactly.

**A tap reads what was drawn** (M16). `SystemView` keeps the last frame's edge pointers, plane marks and scene, and picks a tap against them inside the input loop, before any later event in the same frame moves the view. A tap on a group's primary still frames the group until the cards of PR 3 replace that.

## How it was measured

The figures above were checked by tests on the Linux stand-in of the test runner (`Tools/ScreenPreview`'s objects linked into the test sources), not on Windows:

- `SystemCameraTests` holds 18 tests. They include M5's fractional notches equal to whole ones within 1e-12 in ln s, and the pivot's point within 0.5 px on every eased frame. They also show 95% of a press by 250 ms and a snap by 1 s, and the same settled pose at 30, 60 and 144 fps within 1e-12 in ln s and 1 m in the focus. Re-anchoring moves the focus within 1e-2 m, and a body followed for an hour of sim time at the closest zoom stays within 0.5 px.
- `SystemViewTests::TheMapReturnsExactlyAfterTheBase` holds the followed group's pixel within 1 px after 60 sim minutes in the base, where 6.6 px was measured before. `ATapPicksWhatWasDrawn` taps Cradle mid-ease, on a frame where Cradle moves further than a target, and selects it.

## What it forecloses

- Momentum after a pan.
- Keeping the pose beyond the session.
- Easing by frame count, or at frame boundaries.
- A screen writing the camera other than through `SystemView`'s requests.
- An absolute framing kept for a restore.

## Not done here

These were later PRs of `Game/System-Map.md` 2.19. All of them landed with PR 2, and ADR-050 records them:

- **`MapIntent`**, the pure function from events to intents (M2). PR 1 read the events in `SystemView` directly, through the camera's operations above. `ReadMapIntents` now reads them, and its latch holds who owns each gesture.
- **The shared fixture header for the tests:** `Tests/GameAppTests/SystemBench.h`.
- **`TwoFingersUp`, the held zoom and KeyUp** (M2, M5, M31).
- **The four-state handoff** (M28). The system screen's `wall` milliseconds were not renamed. They are the monotonic clock's, as `SystemCamera` reads them.
- **The removal of the framing menu.**
- **Level** (M24). Recenter no longer levels the view.
