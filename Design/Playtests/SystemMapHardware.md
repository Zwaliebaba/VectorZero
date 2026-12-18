# System map hardware checklist — 10 December 2026

The continuous system map of `Design/Game/System-Map.md` 2.19 (PR 2, ADR-050) was built and tested in the Linux cloud environment, on the preview driver and on the test benches. The preview cannot show any of what follows: real input devices, refresh rates, a GPU, a 2-in-1 that changes shape, or the ARM64 build at all. Every item is the owner's, on hardware (decided item 8). H6 also judges the art, so it waits for PR 4.

Run each item on the first week's run, at day 2 08:26 unless the item says otherwise, from the developer page's new run. Note the device, the build (Debug or Release, x64 or ARM64) and what was seen against "What must hold".

| # | What the owner does | What must hold | Result |
|---|---|---|---|
| H1 | x64, with a detented wheel and then a precision touchpad | The middle holds. Nothing zooms after a base exit or from inertia. 300 ms of quiet is enough | |
| H2 | Record a 4-notch zoom on a 60 Hz and a 144 Hz monitor | The ease takes the same time, ± one frame. CPU stays under 6.9 ms during motion at 144 Hz. Frames stop 1 s after settling and after the star's 60 s | |
| H3 | ARM64 Snapdragon X, touch: fingertips on Cradle, then pinch | Cradle stays under the fingertips. Twist and tilt classify. The 0.75 pinch leaves without zooming the map. A second tap enters. Targets are ≥ 9 mm. The 1.5 mm gap between + and − holds under a finger | |
| H4 | Fold the 2-in-1's keyboard back mid-glide | The layout reflows, and the pose is kept | |
| H5 | Rotate or resize mid-glide | No snap-back and no blank frame | |
| H6 | The native GPU: the closest zoom on Cradle at high dev speed | No jitter. Valen's edge light shows. A slow touchpad zoom fades rather than pops. Rings are continuous hairlines (AC-7, AC-8) | |
| H7 | Sleep, resume, or set the clock back a minute mid-motion | Motion completes or snaps, and never reverses | |
| H8 | Hold + on a keyboard | M5's rate, with no stutter from key repeat | |
| H9 | Release builds on x64 and ARM64 | H1 to H3 pass | |

## What to look for beyond the table

These were built on a reading of the design that the benches cannot settle (ADR-050, "Readings"):

- **A pinch that crosses the Operations panel or the card** stays the map's until the fingers lift, and one that starts on the card never becomes the map's (M2). On H3, start a pinch on the map and drag both fingers over the rail.
- **Tab from the map** reaches +, −, Recenter, Level when shown, the card's actions and Legend, then the bodies' tags, nearest the middle first. Enter on a tag selects, and a second Enter on Cradle's tag enters the Outpost (M52). The ring around a tag over the corona should keep its dark keyline.
- **The scale readout** counts up during the first glide out (M51) and never reads "0". Its closest reading is 20,000 km, not the design's 10,000 km (ADR-050).
- **The footer** on touch reads "Pinch to zoom · drag to pan" until the player has both zoomed and panned, then "Tap a body for its card · twist to turn". With a mouse, it shows the key chips (M51). Folding the keyboard back changes its words and nothing's position (M53, ADR-048).

## Reproducing the previews

`python3 Tools/ScreenPreview/Shoot.py --only <names>` renders the map's shots: `{d,t,p}-map-{first,widest,mid,turned}`, `t-map-glide-{0,25,50,75,100}`, `t-map-fade-{1..6}`, `t-map-hollin-card`, `t-map-recenter`, `t-map-return-{before,after}`, `p-map-rotated` and `d-map-valen-offscreen`. They are draw lists rendered by the software preview, with aliased lines. They show where things are, not how they look on the GPU.
