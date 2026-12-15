# ADR-050 — The continuous map and the handoff to an outpost

Status: accepted, 10 December 2026, with PR 2 of `Design/Overhaul.md` 2.19. The owner's decisions D219, D220, D221, D222, D223, D224 and D225. It builds on ADR-049's camera. It amends ADR-045's framings and Slice 4, and ADR-037's zoom.

## Context

ADR-049 gave the map one pose and one writer of it. The map was still driven as three framings chosen from a menu, "Inner system ▾" among them. The handoff to an outpost and back had a fifth, dead stage (`ZoomStage::Body`). And only bodies with a base could be selected. Overhaul 2.19 replaced all of that with one continuous view (D219), and the owner answered its open questions in D220 to D225.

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

Overhaul 2.19 put the growth at "about 11%", without saying on which viewport. These figures replace it. The phone's widest falls, because Slice 4's held the system with room to spare.

UiTests passed 21 of 22. `ALabelLineIsCutWithAnEllipsis` fails the same way without this change: it is an artefact of the stand-in's text metrics.

Mutations that disabled the swallowing, the second-tap check, the reveal, the cluster's members and the gesture latch each failed the tests meant to catch them.

## Answered after the build

**A card on a phone turned to landscape does not fit.** The phone keeps its size class when turned, and so its portrait layout: two rows of top bar and the rail's strip leave the map 31.8 mm tall on the bench's 150 × 70 mm screen. A full-width card is 30.8 mm tall, so it covers the title and reaches the cluster's rows. The design places nothing for this case. M53 keeps layout by class, and H5 asks only that a turn mid-glide neither snaps back nor blanks. Nothing was built for it, and the layout test leaves the card out on that screen. The owner decided that it shows the card as a sheet (D229). Where the card would reach the title or the cluster, it stands on the map's foot beside the cluster, with no inset below it, so that its 30.8 mm fit the map's 31.8 mm, and the title and Legend stand aside while it is open. `NothingOverTheMapOverlapsOnAnyScreen` now checks the card on that screen too. The closest zoom's "20,000 km" and the measured widest below were accepted as they stand (D231).

## What it forecloses

- **A named framing,** chosen from a menu or a key. A player who wants the whole system zooms out to the widest. Home and Recenter are the only jumps.
- **A gesture changing owner mid-way.** A pinch that starts on the card can never zoom the map, even after it crosses onto the map.
- **Rebuilding a map pose from a glide.** The glide only reads the map's pose, so a reversed or interrupted glide always lands back where the player left the map.

## Not done here

These are PR 3 and PR 4 of Overhaul 2.19:

- The scene's latches (M35, M40), and the crumb and Hollin's count moving onto them.
- Pips (M37, M38, M17), the sphere ↔ point fade (M39), rings in millimetres (M41) and the star's hand-off (M42).
- The priority order for tags and marks, and PageUp and PageDown (M44, M50).
- "Send a ship here" on far places with flight time at 1 g (D224), and the map-use log (D225).
- The art checklist AC-1 to AC-20, the metric scripts, and the driver's `scale:M`.
- The hardware runs H1 to H9 (`Design/Playtests/SystemMapHardware.md`). They are the owner's.
