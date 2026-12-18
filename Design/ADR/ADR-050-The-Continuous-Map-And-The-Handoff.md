# ADR-050 — The continuous map and the handoff to an outpost

Status: accepted, 10 December 2026, with PR 2 of `Design/Game/System-Map.md` 2.19. The owner's decisions D219, D220, D221, D222, D223, D224 and D225. It builds on ADR-049's camera. It amends ADR-045's framings and Slice 4, and ADR-037's zoom.

## Context

ADR-049 gave the map one pose and one writer of it. The map was still driven as three framings chosen from a menu, "Inner system ▾" among them. The handoff to an outpost and back had a fifth, dead stage (`ZoomStage::Body`). And only bodies with a base could be selected. `Game/System-Map.md` 2.19 replaced all of that with one continuous view (D219), and the owner answered its open questions in D220 to D225.

## Decision

**One view, no framings.** `SystemFraming`, its menu, its popover, Hollin's re-framing and `ZoomStage::Body` are gone. So are every key and preview route that reached them. The map is zoomed, panned, turned and tilted, and nothing else.
- **The first visit** glides out to D203's composition of the home group. With no outpost, it opens on the seat's place (M26). A new run's first launch opens on the arrival first (D298, ADR-073), and the system screen's first visit follows once the station is up; a later launch opens on the system screen as before.
- **Later visits** restore the pose the player left, anchor-relative, so a moving body comes back to the same pixel (M27).
- **The widest zoom** fits the farthest known body on any viewport at any tilt: 2R × 1.15 across, at the least foreshortened tilt (M43). Before the system is known, it falls back to ADR-045's widest.

**Recenter, Home and Level** (M21 to M24).
- Recenter and Home centre the selection, else the active Outpost, else the seat. They keep the scale, turn and tilt bitwise.
- A second Home, already on the selection, goes on to the Outpost.
- A target off the view is reached by an arc of 450 ms to 1.2 s.
- Level shows past 5° off the default turn or tilt, hides below 3°, and glides back.

**The handoff is four states:** Map, Entering, Outpost, Leaving (M28).
- A request during a glide reverses it from the current closeness (M30).
- A glide draws `PoseBetween` the map's pose and the body's, and never writes the map's pose (M29).
- The pinch or wheel that took the outpost out to the map is swallowed. Two fingers are swallowed until `TwoFingersUp`, and the wheel until it has been still for `WHEEL_GESTURE_QUIET_MILLISECONDS`, 300 ms (M31).
- The outpost counts wheel notches only within one turn of the wheel (M32).

**Input ends explicitly.**
- `NeuronClient` emits `TwoFingersUp` once at the end of every pinch, twist and tilt, from the recognizer and from the right-button drag. It passes `KeyUp` and the repeat flag, and it lets go of any key still down when the window loses the keyboard.
- A held + or − zooms on at the rate that crosses from the first visit's scale to the widest in 2.5 s. It never moves less than a press's step, and repeats add nothing (M5).
- A key heard neither repeating nor let go for 1.5 s is taken as let go.

**`ReadMapIntents` is the map's one reader of input** (M2, M3).
- It is a pure function. It takes a frame's events, the map's rect, what covers it, whether a popover is over it, whether a control holds the keyboard focus, and the clock. It returns intents in the camera's units, each stamped with when its event happened, never after the clock.
- A `MapIntentLatch` carries ownership from frame to frame. A drag or a two-finger gesture is the map's if it started on the map: it stays the map's across the card or the rail, and one that started on them never becomes the map's. The swallowing of M31 lives in the same latch.
- `SystemView` keeps what needs the camera or the clock: the held zoom, picking, and whether the player has zoomed and panned.

**Selection and cards** (M15 to M20, M25).
- A tap selects any body, Hollin, the star, a contact or a ship of the seat's, and moves nothing. Its card follows in the same frame, and a zoom never closes it.
- A cluster's card lists what is folded into it as chips, or behind "N moons ▸" where they do not fit. A chip selects without moving the view.
- A second tap enters an outpost only if the view has not moved since the first tap.
- A rail jump lands on its subject and arcs to it when it is off the view.

**What sits on the map** (M47 to M53).
- **The cluster:** +, − and Recenter, 9 mm targets 1.5 mm apart, Secondary on one overlay panel. Recenter is Quiet while on its target.
- **The scale readout** takes the menu's slot above the cluster. It shows the largest 1-2-5 distance whose bar, true at the middle, is at most 24 mm. Its light time comes from the cards' light function at the run's delay scale.
- **The crumb** reads "HOLLIN / NAVIGATION" while Hollin's moons are unfolded at the middle, and "VALEN / NAVIGATION" otherwise.
- **The footer** teaches by interaction mode and by what the player has done.
- **Tab** reaches the controls, the card's actions and Legend, then the tags (nearest the middle first) and the edge pointers. Enter on a tag is a tap. A focused tag's ring carries a 0.3 mm `background` keyline.
- **On the phone,** the strip that used to cover the foot of the map is freed.

## Readings

Where the design left a choice, this is what was built:

- **"Over the cluster" is above it.** The readout sits where the menu was, and the cluster moves down by its height and a gap.
- **The crumb reads the scene's fold state,** not M40's latch. The latches land with PR 3, and the crumb moves onto them there.
- **The crumb counts modelled primaries only.** A group with no modelled primary never names the crumb.
- **Enter on a tag acts on the next frame.** The tags are registered after the map has read the frame's input, so the activation is queued and read as a tap at the next frame's start. A real tap in that frame wins.
- **A map too short for Legend below the cluster** puts Legend beside the cluster, on its row, to its left. A phone turned to landscape is the case: it keeps the phone's layout, and its map is 32 mm tall. M53 places Legend at the foot, where it would cover +, − and Recenter.
- **"Zoomed and panned this session" means this `SystemView`'s lifetime, which is the process's (M4).
- **The closest zoom reads "20,000 km", not M48's "10,000 km".** At the closest zoom, 10^6 m/mm, the largest 1-2-5 distance that fits in 24 mm is 20,000 km. 10,000 km would need a 10 mm cap or a closer zoom. The rule was kept and the example is wrong. It never reads "0", which was the point.

## How it was measured

Every figure above is a constant in the code or a test's assertion. None was measured on hardware. The suites ran on the Linux stand-in (g++ 13, `-std=c++23`), not under MSVC:

| Suite | Passed |
|---|---|
| SystemScreenTests | 68 of 68 |
| MapIntentTests | 5 of 5 |
| SystemCameraTests | 20 of 20 |
| SystemSceneTests | 7 of 7 |
| MapScreenTests | 17 of 17 |
| BaseViewTests | 41 of 41 |
| GestureRecognizerTests | 17 of 17 |

**The widest (M43),** from `SystemCamera::WidestMetersPerMillimeter` on the preview driver's three viewports, with Valen's farthest known body set as the reach and without it:

| Viewport | Slice 4's widest | M43's widest | Change |
|---|---|---|---|
| Phone, 780 × 1688 at 11.14 px/mm | 2.54 × 10^11 m/mm | 2.13 × 10^11 m/mm | −16% |
| Tablet, 2560 × 1706 at 9.34 px/mm | 6.49 × 10^10 m/mm | 7.69 × 10^10 m/mm | +18% |
| Desktop, 3200 × 2000 at 7.56 px/mm | 4.20 × 10^10 m/mm | 5.30 × 10^10 m/mm | +26% |

`Game/System-Map.md` 2.19 put the growth at "about 11%", without saying on which viewport. These figures replace it. The phone's widest falls, because Slice 4's held the system with room to spare.

UiTests passed 21 of 22. `ALabelLineIsCutWithAnEllipsis` fails the same way without this change: it is an artefact of the stand-in's text metrics.

Mutations that disabled the swallowing, the second-tap check, the reveal, the cluster's members and the gesture latch each failed the tests meant to catch them.

## Answered after the build

**A card on a phone turned to landscape does not fit.** The phone keeps its size class when turned, and so its portrait layout: two rows of top bar and the rail's strip leave the map 31.8 mm tall on the bench's 150 × 70 mm screen. A full-width card is 30.8 mm tall, so it covers the title and reaches the cluster's rows. The design places nothing for this case. M53 keeps layout by class, and H5 asks only that a turn mid-glide neither snaps back nor blanks. Nothing was built for it, and the layout test leaves the card out on that screen. The owner decided that it shows the card as a sheet (D229). Where the card would reach the title or the cluster, it stands on the map's foot beside the cluster, with no inset below it, so that its 30.8 mm fit the map's 31.8 mm, and the title and Legend stand aside while it is open. `NothingOverTheMapOverlapsOnAnyScreen` now checks the card on that screen too. The closest zoom's "20,000 km" and the measured widest below were accepted as they stand (D231).

## What it forecloses

- **A named framing,** chosen from a menu or a key. A player who wants the whole system zooms out to the widest. Home and Recenter are the only jumps.
- **A gesture changing owner mid-way.** A pinch that starts on the card can never zoom the map, even after it crosses onto the map.
- **Rebuilding a map pose from a glide.** The glide only reads the map's pose, so a reversed or interrupted glide always lands back where the player left the map.

## Not done here

These are PR 3 and PR 4 of 2.19 of `Game/System-Map.md`:

- The scene's latches (M35, M40), and the crumb and Hollin's count moving onto them. *Done since: ADR-051.*
- Pips (M37, M38, M17), the sphere ↔ point fade (M39), rings in millimetres (M41) and the star's hand-off (M42). *Done since: ADR-051.*
- The priority order for tags and marks, and PageUp and PageDown (M44, M50). *Done since: ADR-051.*
- "Send a ship here" on far places with flight time at 1 g (D224), and the map-use log (D225). *Done since: `SendSheet` and `MapUse` (D224, D225).*
- The art checklist AC-1 to AC-20, the metric scripts, and the driver's `scale:M`. *The checklist and the metric script landed with ADR-052. The driver's `scale:M` was not built: the scenarios zoom by `wheel:`.*
- The hardware runs H1 to H9 (`Design/Playtests/SystemMapHardware.md`). They are the owner's.

## Amended, 15 December 2026: the handoff goes on to the station (C-20)

**Where the station is drawn.** This is the moment of the orbit the views are drawn at, fixed to the star (`StationFrameOn`). The map's glide onto a base ends on the body's disc, as `BodyPose` frames it. The station stands on that disc's limb, in the map's view, at the point where the star stands `STATION_STAR_ELEVATION_DEGREES` (20°) above the local level. Of the two such points, it takes the one nearer the top of the disc, which is on the star's side of the top. The station's frame is rigid in the map's world:
- y is straight up from the body's centre through the station;
- z points toward where the map's camera stood;
- x is y × z.

The sky behind the station is therefore the map's sky seen from there (D307). The star over the station is the true direction to the star, so its height is 20° by construction. This replaces `StationStarSeen`'s bearing on the system screen. That bearing still lights a screen with no frame: the developer's view and the arrival.

**Where 20° cannot be had.** The map can be turned or tilted until the star stands nearly along the line of sight, in front of the body or behind it. Every limb point then sees it lower than 20°. The station takes the limb point that sees it highest, which is the point under the star's direction across the view. With the star exactly along the line of sight, it takes the top of the disc. What the player sees:
- **Star behind the body:** a station on the limb with the star low behind it, a thin crescent of lit ground and a dark station face.
- **Star in front:** the same point with the ground lit full on and the star low behind the camera.
- **Star exactly along the line of sight:** the star on the level. That is the arrival's dawn, with the ice nearly dark.

**The handoff takes 700 ms, in two legs** (`HANDOFF_MILLISECONDS`, the lead's decision; provisional, to be tuned on the owner's run). The handoff was the only glide `ZOOM_MILLISECONDS` timed, so it is replaced and M28's state machine is unchanged. The constant sits in `SystemZoom.h`, beside the machine that runs on it, and not in `Tuning.h`: `CommonLogic` is the deterministic core, which this work does not change.
- **The map's leg** takes the first 250 ms (`HANDOFF_MAP_MILLISECONDS`). It runs to `BodyPose`, as before, leaving the map's pose from rest.
- **The station's approach** takes the other 450 ms. The planet screen draws its station's camera coming on from the map's view (`StationCamera` with a `StationApproach`). The eye starts where the map's camera would stand to see the true sphere at the disc's drawn size, on the ray through the disc's middle.
- **The approach's pace is set by its log-distance from the station's middle,** ℓ = ln(d / D), with D its distance at rest. ℓ falls as (1 − u)^a of the approach's time u (`ApproachLogLeft`), fast while far and slowing to rest as it comes near. a is 2, or more where the log-distance is long, so that the station is a tenth of its rest size by 60% of the approach (`APPROACH_TENTH_SHARE`) and grows to it over the last 40% or more.
- **The eye's path.** Its bearing from the station's middle bends, over the first half of ℓ (`APPROACH_BEND_SHARE`), from the map camera's to the line the rest camera looks along. So it comes in down that line: the station stays in front of it, and the horizon stands below it as at rest. The camera turns to look at the station's middle over the first 15% of ℓ (`APPROACH_AIM_SHARE`), and rolls from the map's axes to the rest's over the whole of it. Its focal length and axis go from the map's to the rest's with ℓ.
- **The limb is held in view.** The axis is moved on the screen so that the top of the body's limb above it stands on the rest's horizon line, eased in over the first 40% of ℓ. A move on the screen turns no direction, so the sky, the light and the lit side are unchanged by it. Without this the camera, looking down by less than at rest on its way, lost the limb out of the view's foot and showed an empty sky.
- **No stop at the switch.** The map's leg ends at the log-scale speed the approach starts at (`HandoffLegsAt`), so the eye's log-distance speed is continuous where they hand over. The map's leg is a cubic from rest that ends at that slope, or a power of its time where a cubic would turn back. Where the map has little scale to cover, its leg holds back and then runs into the switch. Measured on the tablet's first visit, whose map covers 1.47 of ln scale to Cradle's disc, the two speeds are 0.0522 and 0.0523 a millisecond. The approach's span comes from the station's rest distance as its planet screen last drew it, or 1,000 m before it has been drawn (`STATION_REST_DISTANCE_GUESS_METERS`). Since only its logarithm counts, a guess off by half moves the speed by about 6%.
- **Body to body,** the station left goes back out to its disc first, the map's leg runs, and then the approach. Each takes a third of 700 ms, and the map's leg meets both stations' speeds.
- **Going out** is the same legs backwards.

**The light across the switch.** The lead saw Cradle's disc lit on the left in the strip's map frames and on the right just after the switch. Measured on the frames, the lit side is on the left throughout, before C-27 and after it:
- **The drawn light:** at share 0 the planet screen draws the disc with the map's light vector to 1e-3, and on through the approach it moves smoothly: (−1.0000, 0.0005), (−0.9999, 0.0136) and (−0.9978, 0.0654) at shares 0.001, 0.02 and 0.1 on the tablet.
- **The sub-solar point:** its direction on the screen from the disc's middle turns by at most 6.1° in any tenth of the approach, where the body fills the view and its middle is near the view's edge; the test allows 8°.
- **The test:** `TheLitSideMovesSmoothlyThroughTheGlide` holds both, at the switch and at every tenth.

**The panels come in with the marks.** The stats, the Ships and Construction panels and the standing orders' line fade in over the last fifth of the approach, with the marks and hairlines (`DrawList::FadeSince`). Going out, they fade over its first fifth. The frame's bar and the rail stand throughout.

**Continuity at the switch.** At share 0 the planet screen draws the following:
- **The sky:** the map's basis, focal length and middle.
- **The body:** as the map's disc (`FillSurface` with the map's surface basis, light, tint and air halo), as long as the eye is more than 4 radii off. Between 4 and 1.6 radii it gives way to the near ground (`FillSurfaceNear`), which is drawn under it throughout.
- **The marks, the hairlines and the works:** they come in over the last fifth of the approach.

The two shaders light differently, a soft terminator and rim against Lambert's law. The crossfade hides that, and no shader changed. `PlanetPS.hlsl` is C-27's.

**Assumptions.**
- Every station is drawn 200 km above its body (`STATION_ORBIT_HEIGHT_METERS`). There is no moon mass in the rules, so there is no period to derive an orbit from.

**A base being founded** (C-20, client side only):
- **The view.** While a settler of the seat's founds on a body where no outpost stands, the system screen keeps a planet screen for it. Its card offers "View base ↗". The station there is dark: Command 1 alone, no lamp and no ambient, with no collars, works or walls' callout, and Command's callout alone. Only the frame's bar and rail stand. The stats area holds one plain line, "Founding · ends Day 3 10:21", from the settler's `ends`. No sheet opens and no mark takes a tap, so nothing can be ordered.
- **The light's climb.** Once the outpost exists, the first time a launch draws its screen within one game day of its founding, the light climbs from Command both ways, as the arrival's does (`ARRIVAL_CLIMB_MILLISECONDS`), and the ambient comes up with it. It does this once. The founding time is `FoundedAt`'s: the settler's `ends`, or the send's planned founding. Which bases have climbed is held in memory only.

**Tests.** `HandoffTests`:
- **At the switch, on phone and tablet:** the map's last frame draws `HandoffOnto`'s camera and Cradle's disc. The station's first frame draws the same sky basis to 1e-4, focal length and middle, and the disc within a pixel (measured: 0.0001 px). The star stands 20° up to 1e-3°.
- **The approach:** it closes monotonically, the body only grows, and at share 1 it is the rest camera.
- **The speed:** the map's log-scale speed as its leg ends is the eye's log-distance speed as the approach starts, within 10% (measured: 0.999 of it).
- **The station's size:** at least a tenth of its rest height from 60% of the approach on (measured: 0.15 at 60%, 0.34 at 70%, 0.62 at 80%, 0.89 at 90%), and under a tenth at 40%.
- **The lit side:** as above.
- **Going out:** the station's leg first, the map's after.
- **The frame's rule:** 20° on the star's side of the top, the nearest point behind the body, and the top along the line of sight.

`FoundingViewTests`:
- the founding view is dark, with Command's callout alone, no queue or ships, the line, and no sheet from a tap;
- the light climbs once, a second view is lit at once, and a base founded more than a day ago never climbs.

The map's existing tests pass. Their only change is the glide's constant, `ZOOM_MILLISECONDS` to `HANDOFF_MILLISECONDS`, which they wait on.
