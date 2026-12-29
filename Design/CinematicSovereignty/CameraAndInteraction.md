# Camera and interaction design

The objective is spatial continuity, not autonomous cinematics. A camera is an instrument; the player must always know where they are, what they selected, and whether their action was accepted. Existing SystemCamera, SystemZoom, SystemScene, MapTransit and screen navigation are the foundation.

## Interaction choreography

| Trigger | Visual feedback | Interruption / safety |
| --- | --- | --- |
| Pointer or touch down on control | Existing 55 ms press | Cancel on gesture recognition; no accidental submit |
| Release / cancel | 90 / 65 ms | Existing action timing, not end of visual tween |
| Selection | short bracket emphasis, contextual rail update | retain actual ID; a new select replaces old; pending command state separate |
| Tab / context switch | 160 / 120 ms | latest request wins, preserve focus |
| Panel / popover / sheet | 200 / 110 / 170 ms | geometry and hit regions track display; no invisible overlay stealing input |
| Map object focus | existing 450–1200 ms arc glide | first direct gesture cancels; preserve orientation and target |
| Direct pinch / pan / drag | existing exact tracking, no ease between fingers and camera | pinch centroid stable; no unexpected selection |
| Indirect zoom or focus adjustment | existing 80 ms exponential, ~95% by 240 ms | interrupt and retarget from current state |
| Submit result | existing semantic result with brief accent | only authoritative acknowledgement implies success; failure remains legible |
| Attention | bounded emphasis on real event | no infinite pulsing decoration; existing acknowledged/unacknowledged rules |

These are inherited D331 timings, not a second timing system. Implement via existing monotonic animation/cadence paths with bounded delta handling on resume. Use ease-in-out for indirect spatial travel when the current transition expects it, fast-out for content entrance, no overshoot that makes coordinates inaccurate. Avoid double smoothing by composing only one transition on each camera degree of freedom. Reduced motion uses existing setting: instant/reduced transitions with static focus, no parallax, pulse or long glide; content and picking unchanged. No cutscene mode that blocks inputs.

## Orbital station photogenic defaults

Frame the actual D303 assembly using visible bounds, selected target and viewport not arbitrary distance. Set an oblique, slightly elevated arrival angle that preserves module silhouette and planet limb when practical under existing scene conventions; choose direction from actual lighting/geometry subject to camera limits, not changing world state. Preserve sun direction. Avoid clipping the planet or station when arriving from another view; ensure fit with open/closed rail. Compose against dark background if bright ice reduces edge contrast. Space to breathe; no orbiting decorative camera in idle. Do not fabricate planetary terrain or work-site coordinates to improve composition.

Station interaction: user can manipulate view using currently supported gestures; if the existing station view does not support a particular orbit/dolly control, confirm a presentation-only extension with owner. Propose single finger pan/tap, two-finger pinch and existing orbit gesture/buttons; maintain scroll vs drag priorities, pointer equivalents and accessible reset/fit control. Never hijack rail gestures. Separate rotation around anchor from selection; validate touch centroid and multi-touch cancellation. Fit/reset is interruptible and returns to a safe pose. Camera should never fly through station geometry; bound near plane and target radius based on visible scene. Fix visual clipping with frustum/bounds before increasing depth complexity.

## World continuity

Define explicit transition inputs: source view pose/layout, destination identity resolved from seat snapshot, target bounds, source projection, destination projection, reduced-motion flag. Use existing handoff design and SystemZoom; do not make a second universe or blend physical camera units indiscriminately. Match selected world anchor through handoff if supported; otherwise controlled fade with persistent location/selection label. If target unknown/unavailable, land at valid known overview, explain why with current knowledge. No fabricated route during transition. Returning to map keeps saved zoom/focus where current rules allow. If location or selected object changes while animate, cancel stale motion and reconcile via real screen state rather than freeze simulation.

## Cadence and testing

60-second awake policy and on-demand render are preserved; no permanent animation timer. Presentation timers use wall/monotonic UI time, game deadlines remain server/seat time. Simulation continues while camera eases, application unfocused, or screen hides; no pause or fast-forward. On resume consume current snapshot, not increment outdated tween. Track start/end/abort, target error and frame time in diagnostic capture only; never use per-frame telemetry as gameplay source. Test rapid pinch then tap, rotate then navigate, cancel, resize, sleep/resume, target disappearing, stale intelligence, low framerate and reduced motion. Verify input never issues duplicate commands, touch completion feels immediate, and animation stops on idle.
