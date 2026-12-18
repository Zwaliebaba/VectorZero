# Vector:Zero UI interaction and motion design

**Archived after implementation in [PR #237](https://github.com/Zwaliebaba/VectorZero/pull/237).** The current rules are in [the UI design system](../UIDesignSystem.md) and [the System Map specification](../Game/System-Map.md) (D331).

**Adopted · 17 December 2026 · Built with PR #237.** This is the implementation brief for the player interface. It covers the System Map, Outpost, Operations, shared controls and first arrival. The owner adopted its camera changes, its single confirmation stroke and its reduced-motion policy as D331, and ADR-083 records how they are built. It changes no gameplay. Its durations and distances are tuning targets, not measurements: frame pacing, input latency and touch on the ARM64 tablet wait for the owner's runs on the devices.

## 1. What the player should experience

Touching a control should feel immediate. Moving between places should feel deliberate. When the game responds later, the player should recognise what happened and where to look.

Consider a survey of Marrow. The Operations row darkens under the finger. On release the ship sheet opens with the destination visible. The player can read it immediately. Pressing Send depresses the button. A successfully queued order gets a small outward stroke and the words “Order queued”. Only when the player's reports show the ship in flight does the flight appear. The camera stays where the player left it unless the player asks to follow the action.

**Three signals must remain distinguishable.**

| Question | Visual answer | Lifetime |
|---|---|---|
| Did the game feel my input? | Inset outline and pressed fill on the control | While held, then a short release |
| What did I choose? | Solid marker and label on the current item, one settling accent | Until changed or dismissed |
| What actually happened? | Result icon and words beside the affected item, one outward confirmation stroke when warranted | The stroke ends. The reported state remains readable |

Use the [UI design system](../UIDesignSystem.md) for colours, type, minimum 9 mm targets and touch-first navigation. Keep [System Map behaviour](../Game/System-Map.md), [station and arrival behaviour](../Game/Station.md) and [the design decision process](../README.md) authoritative. This brief is independent of the System Map's visual redesign, which is on main since 17 December 2026 (D325). It works with today's layout and does not reorder Operations.

## 2. Timing vocabulary

Use one monotonic timestamp in whole milliseconds for the whole frame. For a finite transition, let `u = clamp((now - start) / duration, 0, 1)`. At zero duration or without a presentation clock, render the destination immediately. Interpolate from the sampled start value to the destination with the named curve. At completion assign the exact destination and release the transition.

| Curve | Progress | Use |
|---|---|---|
| Direct | Input or reported state on this frame | Finger tracking, focus, numbers, availability |
| Respond | `1 - (1 - u)^3` | Fast initial response, soft landing on a small UI element |
| Settle | `3u² - 2u³` | Panels, indicators and short camera turns with a gentle start and stop |
| Travel | `6u⁵ - 15u⁴ + 10u³` | Deliberate camera travel from rest to rest, with zero speed and acceleration at both ends |
| Fade | `u` | Opacity of a single secondary layer |

**Reading a timing below.** A transition starts on the triggering frame unless a delay is given. Millimetres refer to screen space using the current display metrics. Opacity is a multiplier on the theme value. Draw semantic text, focus and essential icons at full contrast. Motion never delays a command, turns an unavailable option into a live one or advances a simulation clock.

**Interruption.** Sample before changing direction. For a reversible scalar such as panel openness, retain normalised time, reverse its direction and traverse only the remaining fraction. At 40% of a 200 ms opening, closing takes 80 ms. For a new endpoint, start at the current displayed value. Never replay a queue of intermediate destinations. Direct manipulation takes control on its first recognised frame.

## 3. Controls and selection

### 3.1 Press, release and cancellation

| Trigger | Visual treatment | Behaviour |
|---|---|---|
| Pointer or touch down on an enabled control | Show the pressed outline immediately. Blend the fill to `pressed` over 55 ms, Respond. Inset the outline 0.3 mm. | Keep the label, footprint and hit area stationary. Record the pressed identity and the subject it refers to. |
| Valid tap or Enter | Restore the fill and outline over 90 ms, Respond. If down and up arrived together, start the release from the full pressed treatment. | Activate once through the existing input path. Never activate on a timer. |
| Pan, pinch, long press taking over, capture loss or cancelled tap | Clear the pressed treatment in 65 ms, Respond. | Do not activate the old target. Continue the recognised gesture without an extra delay. |
| Keyboard focus changes | Place the focus outline on the new target immediately. | No travelling ring or hover dependency. Focus and selection can be different items. |
| Unavailable action | Keep its reason and disabled appearance. If already inspectable, emphasise its reason once for 800 ms. | No success cue, activation or shaking. Keep non-interactive targets non-interactive. |

A control that disappears or changes subject between press and release cancels that press. A newly inserted row must never inherit an old press. Preserve tap-only input paths where the recogniser supplies no separate press. Do not invent a second activation path.

### 3.2 Common widgets

| Element | Behaviour on change |
|---|---|
| Tab or segmented choice | Set selected text and semantic state immediately. Move the underline's left and right edges together over 160 ms, Settle. On a quick return, start from the displayed edges. Snap at a size-class change. |
| Toggle or radio option | Set the value and tick immediately. Move a switch thumb over 120 ms, Settle. Bring up the selected row's leading bar over 100 ms, Respond. No overshoot. |
| Stepper or repeated key | Show every actual value immediately. Give the held key one pressed state. Do not flash on every repeat or change the repeat rate. |
| Keyboard list navigation | Move focus on the input frame. Keep the newly focused row visible. Page changes use the content replacement rule below. |
| Body, site, ship or construction row | Show its stable selection marker immediately. Settle a second thin accent from 0.8 mm outside the marker to its edge over 180 ms, Respond, fading to zero. Do not scale the object or move its label. |
| Changing selection | Remove the old semantic marker at once. Its decorative edge can fade for 70 ms. Only the new selection has a solid marker. Reselecting the same item keeps the existing second-tap action. |

On the map distinguish ownership, selection and keyboard focus by shape. Keep the home glyph at home when another body is selected. Track the selected body's projected centre each frame. If it leaves the view, use the existing edge pointer and stop the accent. A selection does not implicitly recenter the map.

## 4. Panels, lists and crossfades

### 4.1 Opening and closing

Place text and controls at their final geometry from the first visible frame. Animate a backing surface, separator or accent independently of the controls. This avoids a moving Send button and keeps narrow screens readable.

| Surface | Open | Close |
|---|---|---|
| Store popover or Legend | Show content immediately. Raise the backing from 85% to full and settle its accent from 0.6 mm toward the anchor to rest in 110 ms, Respond. | Drop content and targets immediately. Fade only the empty backing in 80 ms. |
| Body card, site, ship, offer or decision sheet | Show the heading, values and actions immediately on an opaque-enough sheet. Reveal the leading edge over 170 ms, Respond, travelling at most 1.5 mm inward. Bring any existing scrim to its normal strength in 120 ms. | Remove actions immediately. Fade the empty sheet and scrim together over 120 ms. |
| Operations in landscape | Interpolate the boundary from folded to full width over 200 ms, Settle. The handle follows the boundary. Keep row layout at the expanded width. | Run the boundary in reverse over 200 ms. Remove rows from interaction at close start. |
| Operations in portrait | Keep the summary bar available. Reveal the panel upward from the bar over 200 ms, Settle. Use the existing portrait bounds. | Reverse to the bar. Keep the bar's current count and urgency readable. |
| Coach mark or guided hint | Once its anchor is visible and steady, fade in the connector and backing over 140 ms, Respond. | Remove on dismissal or target loss. No trailing arrow pointing into empty space. |

**Operations layout.** Use one sampled boundary for panel paint, occlusion, map viewport and picking. Preserve the map's centre world point and scale while the width changes, without starting a second camera glide. Lay out rows once for the destination width. Reveal complete rows only when their text and full hit areas fit. If clipping is unavailable, reveal the header and backing first and show the rows together at the endpoint. Keep a pressed fold handle captured by identity. If the boundary would invalidate an active world gesture, commit the layout at gesture end. On rotation or DPI change settle to the requested layout and remeasure before accepting input.

**Input ownership.** The topmost applicable layer owns the opening tap. A dismissing tap cannot also select a planet. Keep the outgoing empty area protected from click-through until clear. If a sheet is replaced, transfer ownership directly and discard its old backing. Preserve the existing close button, Escape order, focus return and popover rules. Close during opening must never produce a full-strength flash.

### 4.2 When to crossfade

- **Related content in one slot.** Keep the container and shared heading steady. For decorative imagery or a non-interactive diagram use a 140 ms dissolve. Draw the new image over an opaque old image with opacity `u`, then discard the old image. For transparent art, fade the old art to zero over 70 ms then reveal the new art over 70 ms. Do not fade the backing twice.
- **Changing body cards, list pages or sheet options.** Replace names, costs, action labels, expiry times and targets atomically. Use a 120 ms fading separator or illustration to connect the two states. Never superimpose old and new strings. If no decorative layer exists, a clean replacement is sufficient.
- **Different places.** Use spatial camera travel for Map ↔ Outpost. Keep the top bar steady. Do not dissolve two star systems, add an opaque curtain or fade the whole screen on every navigation.
- **A disappearing subject.** Clear invalid content and access immediately, including any cached artwork. Show the real loss, expiry or unavailable state. Never prolong a stale decision for visual continuity.

### 4.3 Operations and changing lists

Keep the existing group order and sorting. Key each row by the underlying event or order, never its position. Preserve the first visible surviving item and its relative offset where scrolling permits. For paged lists preserve the selected subject's page when possible.

- New item: insert at its real rank. Reveal the leading rule over 160 ms, Respond. Keep the existing 12 s NEW treatment only for genuinely unseen items. Do not mark the initial snapshot, reopen or repaint as new.
- Updated item: change its text in place. If urgency rises, show the icon, count and explanation immediately. Emphasise the leading rule once for 800 ms. Never pulse the whole rail or auto-open it over another decision.
- Expired or removed item: disable immediately. Reflow once, without sliding click targets past a finger. If a press is in progress, reserve the removed row's space until release, cancel its action and then reflow. Preserve focus by identity, falling back to the next surviving row, previous row, then the group control.
- Multiple changes in one snapshot: apply the whole update together. Only the highest-priority visible change receives the transient emphasis. Keep all persistent counts, labels and urgency marks. Never stagger the availability of actions.

## 5. Confirmations, failures and live information

### 5.1 A single confirmation pulse

Treat a confirmation like a small stamp beside the result. It plays once in a **360 ms** window. Repeating pulses remain reserved for work under way. This one-shot treatment is an exception to the design system's two-second pulse rule, which the owner settled in D331.

1. On a confirmed change, draw the result word and its small icon immediately. Use an arrow for a queued order, a tick for a known successful result, or a warning triangle with a reason for failure. Use the existing semantic colours.
2. On the first eligible acknowledgement, draw one additional 0.25 mm outline around the icon. Its outward offset is `1.2 mm × Respond(u)` and its opacity is `0.65 × (1 - u)²`. At 180 ms the offset is 1.05 mm and opacity is 16.25%. It never paints over the text. Remove it exactly at 360 ms. A refusal uses the error treatment instead.
3. Put it at the **destination** of the change. Prefer the visible queue row, ship or site. If the source sheet closes and no destination is visible, use the relevant Operations header icon with a brief caption in reserved space for 2.4 s. If there is no space, use the existing result area. Do not cover another action or move keyboard focus.
4. Give one action one stroke. If the authoritative result is already available in the same update, show that result alone. If a queued acknowledgement already played, update later success quietly. Always show a later refusal. Repeated snapshots, opening a panel and revisiting the map must not repeat the stroke.

### 5.2 Orders and recovery

| Evidence available to the player | Show | Avoid |
|---|---|---|
| Pressed Send, Build, Accept or Decline | Ordinary press, then existing validation | Announcing success from the button event |
| Local validation failed | Keep the current choices. Explain the problem beside the relevant field. Highlight its edge at full strength for 200 ms, then fade the extra edge over 600 ms. | Shaking, resetting input or silently closing the sheet |
| Existing order path reports queued | “Order queued” and arrow once. Respect the sheet's existing close behaviour. | A success tick, an invented flight path or speculative deduction |
| Order on its way or awaiting a report | Existing sent state, arrival or report time if known. Use the clock glyph. | Fake progress, a made-up timeout or an indefinite full-screen spinner |
| A report confirms the change | Actual state, such as “In flight”, “Construction started” or “Completed”, as supported by that report | Equating accepted, started and finished |
| Refused, expired or superseded | Explain why using the available report. Keep a persistent route to the detail. Offer retry only if already legal. | A second command from animation completion or automatic retry |

Bind feedback to the existing order or event identity and stage. A sheet that no longer exists must not reopen on a late response. If the client cannot correlate a report, show the reported state without claiming it resulted from a particular tap. Keep identical-looking independent orders distinct. Suppress duplicate dispatch from a single interaction, without blocking legitimate repeated builds.

### 5.3 Stores, progress and alerts

- **Stores and staff.** Change numbers, rates, fill ratios and threshold states together on the snapshot frame. Keep the existing 1.5 s fading highlight on a changed figure. Never count through intermediate values. No flash on initial display or switching outposts. For repeated changes update the amount immediately and reuse the same highlight, without additive brightness.
- **Construction and research.** Draw the real progress and remaining time. Keep the existing 2 s pulse on LIVE and the active job only, from 35% to 100% and back while awake. Waiting jobs retain their queue position. When completion becomes known, transfer the active mark immediately and emphasise the completed site once. Never infer completion from a meter reaching its end.
- **Flight and threat.** Keep movement tied to known reports and simulation time. Never reveal hidden activity, move an idle ship for atmosphere or pan away from an open decision. An urgent report updates the persistent count and warning mark ahead of routine feedback. No camera shake, full-screen tint or repeating alarm flash.

## 6. Camera choreography

### 6.1 Direct control versus directed travel

The map stays still while the player reads it, apart from the motion already required to follow the selected anchor. Put slow, natural movement into the start and end of an intentional trip. A finger should never have to chase a drifting target.

| Action | Motion and timing | End condition |
|---|---|---|
| Drag, pinch, twist or tilt | Direct, including the first frame. Stop any interruptible map ease at the displayed pose. No coasting after release. | Preserve gesture anchors, bounds and the current follow rules. |
| Wheel, zoom buttons, repeated pan or turn keys | Keep the existing exponential response `1 - exp(-dt / 80 ms)`, about 95% in 240 ms. Accumulate requests on the target. | Preserve cursor anchoring on wheel-in, centre on wheel-out and the existing snap thresholds. No second filter. |
| Recenter or Home with an on-screen target | **Changed by D331.** From rest, glide with Travel over `round(240 + 240 × clamp(d / h, 0, 1))` ms. Here `d` is the projected distance to the viewport centre in pixels and `h` is half the viewport diagonal in pixels. | Follow the chosen body. Preserve target scale, turn and tilt exactly. If already within the camera's snap tolerance, place it directly. Keep second-Home behaviour. |
| Level | **Changed by D331.** From rest, use Travel over 360 ms. Interpolate the shortest signed turn and the clamped tilt together. | Default view angles, unchanged focus and scale. Preserve show and hide thresholds. |
| Off-screen Recenter or reveal | Keep the existing 450–1,200 ms widening arc. Show the relationship between origin and destination before closing in. | Respect the widest clamp and the 4.5 log-units/s bound in the first and last 300 ms. Do not ease the arc twice. |
| Map ↔ Outpost | Preserve the 700 ms handoff and matched camera speeds. Enter over 250 ms on the map and 450 ms approaching the station. Reverse the order on exit. | End at the station's rest pose or the stored map pose. For Outpost ↔ Outpost retain the existing three equal legs. |
| Outpost ↔ Dock | Preserve 1,200 ms for the full travel, Settle. Reverse the current progress when Ships closes mid-move. | Ship size stays truthful. Never restart at the station centre when a berth changes. |
| Rotate station and release | Direct while dragging. Hold for 3,000 ms, then return over 600 ms, Settle. | A new drag takes over at the visible angle. Retain the existing settling frames and then sleep. |

**Why the two changes matter.** Before D331, the on-screen Recenter and Level used the same exponential response as the wheel. Its speed is highest immediately. A deliberate trip should accelerate from rest, reach its fastest point in the middle and slow to rest. With Travel, the camera covers about 10.35%, 50% and 89.65% of its path at one quarter, half and three quarters of its time. For a 360 ms trip these checkpoints fall at 90, 180 and 270 ms.

**Implementation boundary.** The two changes above require an owner ruling on the scope of the existing discrete-input rule in [the System Map specification](../Game/System-Map.md). Until adopted, retain the 80 ms response there. Do not change the wheel or gesture paths to obtain the new feel. Keep the camera as the sole pose writer. Rebase endpoints onto the destination anchor at the same simulation time, interpolate relative offsets and log scale, and sample the live anchor each frame. Skip interpolation of unchanged components. If a discrete ease is already moving when a new in-view command arrives, retarget with the existing ease from the displayed pose. Do not introduce a stop just to accelerate again.

### 6.2 Crossing between places

- **Entering.** Change the active tab immediately. Retract only contextual map chrome over the first 100 ms. Keep global resources and time stable. Pass from the moon to the station at the existing geometric handoff. Reveal station accents during the last 120 ms where the station layer exists. If it only becomes available on landing, reveal them there. Do not hide enabled controls.
- **Leaving.** Play the same route backwards. Restore the exact previous camera pose, or the prescribed opening composition on first visit. Use normal label placement and the existing 200 ms label-room fade. A reverse request retraces the current handoff at its present progress. Preserve the existing suppression of other requests and of the initiating pinch or wheel tail.
- **Navigation from Operations.** Emphasise the pressed row immediately. Travel once using its existing route. After landing and resolving the destination, play the selection accent on the actual subject. If the subject disappears, cancel the accent and use the existing fallback. A jump to a ship sheet never sends an order.
- **First arrival.** Keep the authored approach, turn, docking and lighting timeline. Use the existing gradual reveal from black here. Keep Skip available in its current phases. Skipping the approach reaches the docked decision, never “Bring the station up” automatically. Transition to playable controls only once.
- **After arrival.** Let the last part of the approach provide the slow movement. Do not add a periodic pan, random camera noise or a breathing zoom. Keep physical motion such as the visible Shield's existing drift independent of the camera.

### 6.3 Two sequences to tune by eye

**Slow movement at the dock.** Use the existing 2,500 ms pullback after the first arrival as the reference for a quiet camera move. Keep the existing interpolation from the chase view to the full station. The eye, pitch and field of view share one Settle curve. At 250 ms the camera has covered only 2.8% of its path. At 1,250 ms it has covered half. At 2,250 ms only 2.8% remains. Keep the station's light direction coherent and the start control fixed on screen. Free look, Skip and an early press on “Bring the station up” retain their existing priority. Do not add a second pullback or wait for the shot to finish before accepting input.

**A fast trip from a map label to a decision.** Use this sequence to check that UI motion overlaps naturally instead of making the player wait.

| Time from the valid tap | Cradle selected from the map |
|---|---|
| 0 ms | The marker, body name, current values and available actions are readable. The release, card edge and selection accent start together. The map stays still. |
| 90 ms | The pressed fill has cleared. A second valid tap or View base can already have started the Outpost transition. |
| 170–180 ms | If still selected, the sheet edge and selection accent finish. Only the persistent marker and card remain. |
| At any interruption | If a handoff starts, discard remaining selection decoration and use the handoff clock from that input. If another body is selected, transfer the card immediately. No queued animation may restore Cradle's card. |

## 7. Reduced motion, interruptions and rendering

**Accessibility policy (D331).** Respect the Windows animation preference at startup and when it changes. Pass a presentation flag through the client. A separate in-game setting is outside this brief. Where no preference is available, retain the current normal presentation. Tests must be able to force either mode.

| Situation | Reduced motion |
|---|---|
| Tap, toggle, selection, result or error | Show pressed, selected and result states immediately. Use a static icon and label instead of an expanding stroke or flash. Keep the same information lifetime. |
| Panel, page or tab | Switch directly to final geometry. No sliding, crossfade or underline travel. Preserve dismissal and focus rules. |
| Recenter, Level, Dock or screen handoff | Place the destination directly through the normal completion path. Restore pose and pending navigation exactly once. Direct gestures remain direct. |
| Arrival | Use stationary story and docked views with the premise readable. Keep the player's explicit start action. After that action show the lit destination without the travelling camera. |
| Ambient motion | No periodic pulse, decorative drift or boiling star animation. Use steady LIVE and active marks at full opacity. Continue to show genuine time, location, progress and impact information. |

A switch to reduced motion during a transition settles it immediately. Switching back does not replay old events. On window deactivation cancel held feedback and stop presentation-only redraws. On resume resample the current snapshot before painting. For a gap longer than 2 s, land ordinary camera and UI transitions, expire elapsed accents and retain pending decisions. Evaluate the arrival by its own phase rules. Do not silently skip a player decision. Ignore negative time deltas.

**Rendering budget.** Use the earliest deadline requested by any visible transition. While a short interaction or camera trip runs, request frames at the existing glide cadence or the remaining duration, whichever is shorter. Paint the exact final frame, then release that request. A delay such as the station's hold needs a deadline, not continuous frames. Keep the existing 60 s awake window for LIVE and the star, simulation-driven updates and the visible built Shield's 15 Hz exception. A UI transition must never keep the renderer awake indefinitely.

## 8. Implementation map for the agent

| Existing code | Work to do |
|---|---|
| `NeuronClient/DesignTokens.h`, `NeuronClient/Ui.h`, `NeuronClient/Ui.cpp` | Put shared durations and physical distances alongside existing tokens. Give immediate-mode controls a presentation clock and reduced-motion flag. Preserve the previous displayed frame's hit-test contract. |
| `NeuronClient/DrawList.h` | Use existing marks and `FadeSince` for isolated shapes and text. It scales individual draw commands. Keep opaque backings separate and never fade the same child twice. No full-screen capture is needed. |
| `GameApp/SystemScreen.cpp`, `GameApp/BaseScreen.cpp` | Own surface visibility, fold geometry, sheet transitions, attention priority and the earliest redraw deadline. Check both the map and Outpost routes to the same sheet. |
| `GameApp/TopBar.cpp`, `GameApp/ChamberlainRail.cpp`, `GameApp/EventRail.cpp`, `GameApp/OutpostCues.h` | Reuse existing quantity highlights, NEW lifetime and pulse. Resolve stable subject identities, visible result destinations and event deduplication here in game code. |
| `GameApp/Client.cpp`, `GameApp/WallClock.h` | Sample `WallClock::MonotonicNow()` once per presentation frame. Combine UI deadlines with the screen's existing redraw request. An immediate follow-up frame handles input changes. Do not use a permanent redraw request as a timer. |
| `GameApp/SystemView.cpp`, `GameApp/SystemCamera.cpp`, `GameApp/SystemZoom.cpp`, `GameApp/SystemScene.cpp` | Separate intentional travel from incremental input, preserve anchors and reversals, drive selection and label visibility from the displayed pose. |
| `GameApp/BaseStation.cpp`, `GameApp/ArrivalScreen.cpp`, `GameApp/ShieldGlow.cpp` | Preserve station return, authored arrival and low-rate scheduling. Route reduced motion through the same logical endpoints. |

**State lifetime.** Store only presentation state across immediate-mode frames. Key a transition by screen instance, stable subject, widget and effect. Keep the sampled value, target, start time, duration and curve or reversible progress. Keep pending order identity in the existing game layer. Never cache a live widget, a snapshot pointer or a command callback for later playback. Remove completed effects and orphaned subjects. Clear run-specific history on a new run. Do not persist animations, modify the wire format or put game concepts into the engine.

**Suggested delivery order.** First build the clock, reduced-motion path and press feedback with tests. Then implement selection, panels and safe dismissal. Next implement Operations and order outcomes. Finally tune the approved camera changes and check everything together. Respect existing project registration and engineering decision rules in [AGENTS.md](../../AGENTS.md). Keep a stage independently testable even if a different stage awaits a design decision.

## 9. Acceptance tests

Use injected monotonic timestamps and real input events. Check the first frame, intermediate geometry, final frame and the first quiet frame. Recommended starting suites include [UI](../../Tests/NeuronClientTests/UiTests.cpp), [camera](../../Tests/GameAppTests/SystemCameraTests.cpp), [handoff](../../Tests/GameAppTests/HandoffTests.cpp), [system screen](../../Tests/GameAppTests/SystemScreenTests.cpp), [station](../../Tests/GameAppTests/BaseStationTests.cpp) and [arrival](../../Tests/GameAppTests/ArrivalTests.cpp).

| Case | Required observation |
|---|---|
| Fast tap, held press, Enter, drag out, lost capture | The first presented response is visible. One valid activation generates one action. Cancelled gestures generate none. A tap-only input still works. |
| Fold, reverse after 80 ms, repeat rapidly | No jump in the boundary. The first reversal closes in 80 ms. Final viewport, hit areas and focus agree. No duplicate panel or stale row target survives. |
| Replace one body card with another, dismiss over a planet | No mixed text or obsolete action, no accidental planet selection. Focus returns to a surviving control. |
| Insert a decision above a held offer, then expire that offer | Its replacement receives no tap. The warning count is current. Focus remains on a valid subject. |
| Survey Marrow, delay acknowledgement, then refuse | Opening the hint sends nothing. Send queues once. No invented ship movement or early success. The refusal remains legible even after the sheet has closed. |
| Complete one job while a second starts and a store changes | One primary emphasis, correct new amounts and queue state, no replay after reopening Operations. |
| Level from rest, Recenter off-screen, interrupt with drag | Approved Travel checkpoints agree within 0.1 percentage point at exact sample times. The distant route still arcs. Drag starts from the displayed pose. |
| Reverse Map ↔ Outpost on both sides of the handoff, then lose the target | No jump in displayed position, extra order or corrupted saved pose. Loss returns safely to the map. |
| Rotate device mid-sheet, enable reduced motion mid-flight, resume after sleep | No stranded overlay, duplicate navigation, motion replay or skipped decision. No continuous UI-only redraw after settling. |
| Run at 30, 60 and 120 Hz, include a 100 ms missed frame | Equal elapsed times give the same finite transition progress. Endpoints are reached by the first rendered frame at or after the deadline. |

**Device review before sign-off.** Record the same short sequence on x64 desktop and native ARM64 touch hardware. Tap Cradle, switch to Veil, inspect a store, fold and reopen Operations, review a survey, reverse a handoff, open Ships and return. Repeat with reduced motion. Check portrait and landscape, narrow layouts and a busy Operations feed. Capture motion at normal speed and inspect the handoffs frame by frame. Compare frame intervals and idle redraw counts with the same baseline scene. Report device, build, resolution, refresh rate, input method, any dropped frames and untested paths. Static previews help verify layout. They cannot establish smoothness or input latency.
