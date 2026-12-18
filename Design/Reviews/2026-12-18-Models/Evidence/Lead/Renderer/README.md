# The lead's check on "light that reads as light"

Every picture in this folder is a **Software preview, review prototype: terms the game does not have**. None is the game, none is a native GPU capture, none says anything about speed. The lamps' own lights and their shadows are in no frame, as in every software preview of this review. The frames marked "as built" in the sheets are the review's own `Evidence/Preview` frames.

Nothing outside `Design/Reviews/2026-12-18-Models/` was changed.

## 1. Why this was drawn

Seat 5's L3b ([`../../Agent5/Renderer/README.md`](../../Agent5/Renderer/README.md)) put a curve in place of the clip, let lit lamps, lit glass and the window image emit four times their value, and added bloom. Its lamp strips came out white, (255, 255, 250), beside amber windows. The lead's first correction was "keep the hue and start at 2.5 to 3 times". That correction had not been drawn, and the arithmetic said it might cancel the gain it was correcting. So the lead drew it.

## 2. How

A copy of seat 5's scratch renderer with three more variables. `Lead-look.diff` is the whole difference, against the seat's scratch copy: apply [`../../Agent5/Renderer/Render-look.diff`](../../Agent5/Renderer/Render-look.diff) to `Tools/ScreenPreview/Render.py` first, then this one.

| Variable | Does |
|---|---|
| `LEAD_EMIT=<n>` | The level of L3b: lit lamp faces, lit glass and the emission image emit n times. Seat 5's is 4 |
| `LEAD_CURVE=max` | The curve is applied to the pixel's largest channel and the other two are scaled with it, so a hue is kept. Seat 5's curve bends each channel alone |
| `LEAD_CURVE=half` | The mean of the two: a light far above the screen's white goes half way to white |
| `LEAD_BLOOM=0` | No bloom |

Each frame's notice names the variables it was drawn with. The frames were shaded from the layers seat 5 kept, and from layers of their own for `t-start` and `t-recovering`.

**Proof that the copy is the seat's.** With `A5L_POST=b` and none of the lead's variables set, the copy redraws `p-start` identical to the filed `Agent5/Renderer/p-start-L3b.png`: no pixel differs.

| In the file names | Means |
|---|---|
| `R3-3x` | hue kept, 3 times, no bloom |
| `R3R4-3x`, `R3R4-4x` | hue kept, with bloom, 3 and 4 times |
| `R3R4-half-3x` | half way to white, 3 times, with bloom |
| `L3b` | seat 5's L3b alone on the Dock frame, which the seat had drawn only inside L5 |

## 3. What was measured

`Measure.py` writes `Measurements.txt`. Changed means one channel differs from the filed baseline by 4 levels of 255 or more, and by 16 or more. The notice strip is left out of every count.

| Frame | Variant | Station pixels by 4 | by 16 | Lamp face, mean level | Lit glass, mean level |
|---|---|---:|---:|---|---|
| `p-start`, the phone's first screen | as built | - | - | 241, 211, 162 | none in view |
| | seat 5's L3b | 13.4% | 4.7% | 255, 255, 250 | |
| | hue kept, 3 times, no bloom | 2.6% | 1.6% | 255, 223, 172 | |
| | hue kept, 3 times, bloom | 10.1% | 2.5% | 255, 223, 171 | |
| | hue kept, 4 times, bloom | 13.4% | 3.9% | 255, 223, 172 | |
| | half way, 3 times, bloom | 10.1% | 3.2% | 255, 239, 210 | |
| `t-full-dock-close`, the Dock in play | as built | - | - | 239, 210, 161 | 185, 161, 123 |
| | seat 5's L3b | 27.7% | 10.2% | 253, 253, 248 | 254, 250, 226 |
| | hue kept, 3 times, no bloom | 6.1% | 4.1% | 254, 222, 171 | 250, 219, 168 |
| | hue kept, 3 times, bloom | 19.4% | 6.5% | 253, 222, 170 | 250, 218, 168 |
| | hue kept, 4 times, bloom | 27.9% | 8.7% | 253, 222, 171 | 254, 222, 170 |
| | half way, 3 times, bloom | 19.4% | 8.2% | 254, 238, 209 | 250, 230, 187 |

**The lamp's face.** With the hue kept a lit lamp face moves from (241, 211, 162) to (255, 223, 172) at any level from 2.5 times up: 14 levels. At most 0.3% of lamp pixels move by 16. Against the hull within 6 px of it the face stands 2.3 to 1 today and 2.6 to 1 after on the first screen, 2.0 and 2.3 on the Dock.

**Glass and windows.** Lit glass doubles in luminance, 0.374 to 0.738, and stays amber (red over blue in light 2.44 before and 2.43 after). Of `panel`'s pixels, which carry the window image, 3.3% move by 16 on the first screen and 7.6% on the Dock, with no bloom.

**The halo.** The pixels within 3 px of a lit lamp gain 16% in luminance at 3 times and 26% at 4 times (`t-start`); beside a recovering lamp they gain nothing, because a lamp at a quarter share is under 1.0 at every level tried. On the Dock frame at 3 times the bloom moves 18,470 pixels of sky by 4 levels: 93% within 8 px of the station, all within 16 px. None moves by 16 levels beyond 8 px.

**The step between the states.** The mean luminance of the lamp faces in `t-recovering` (a quarter share) over that in `t-start` (lit):

| | Recovering over lit | Halo beside a lit lamp | beside a recovering one |
|---|---:|---:|---:|
| As built | 0.60 | none | none |
| Hue kept, 3 times, no bloom | 0.73 | none | none |
| Hue kept, 3 times, bloom | 0.73 | 1.16 of as built | 1.00 |
| Hue kept, 4 times, bloom | 0.79 | 1.26 | 1.01 |

The two frames are of different stations from different cameras, so the ratio compares two populations of lamp faces, most of them sunlit. For a lamp face in shadow, computed from the curve and not drawn: a quarter share stands at 0.25 of full as built, 0.55 at 2.5 times, 0.66 at 3 times and 0.80 at 4 times (the last table of `Measurements.txt`).

## 4. The lead's reading

1. **A lamp's face cannot be made brighter on this screen and stay amber.** Its red is at 241 of 255 today. The level a renderer gives it above the screen's white does not show on the face; it shows only where it leaves the face, as bloom. Seat 5's L3b tile read as lights because its lamps went white.
2. **What the level buys is lit rooms.** Glass and windows are far under the screen's white today and take a level of 3 times in full, with their colour. This is the visible gain of the curve and the level without bloom (`Sheet-C-dock-lamps-2x.png`, third tile; `Sheet-D-states-2x.png`).
3. **Bloom is what makes an amber lamp read as a light** (`Sheet-C`, fourth tile against the third). It is a soft gain, not a large one: 2.5% of the first screen's station pixels by 16 levels with it, 1.6% without.
4. **Raising the lamps' level costs state.** The design tells a recovering base from a lit one by its lamps (D284). A higher level pushes both towards the ceiling: 0.60 as built, 0.73 at 3 times, 0.79 at 4. With bloom the halo tells them apart again; without it nothing does. So without bloom the lamp's face keeps the level it has, and only glass and windows are raised. With bloom, 3 times and not 4.
5. **The first correction was wrong in one detail.** It said the curve should work on luminance. A curve on luminance leaves an amber's red above 1.0, where it clips and the hue bends again. The curve works on the largest channel.
6. **What still cannot be seen here.** In the game a lamp also lights the hull beside it. No software preview draws that, and it may do more for "a lamp reads as a light" than anything above. A native capture comes before the level is fixed.

What follows from this for the plan is in the [production backlog](../../../ProductionBacklog.md), R3, R4 and H5.

## 5. Files

- Frames, whole: `p-start-R3-3x.png`, `-R3R4-3x.png`, `-R3R4-4x.png`, `-R3R4-half-3x.png`; `t-full-dock-close-L3b.png`, `-R3-3x.png`, `-R3R4-3x.png`, `-R3R4-4x.png`, `-R3R4-half-3x.png`; `t-start-R3-3x.png`, `-R3R4-3x.png`, `-R3R4-4x.png`; `t-recovering-R3-3x.png`, `-R3R4-3x.png`, `-R3R4-4x.png`.
- `t-start-material.png`, `t-recovering-material.png`: the material of each pixel, as in seat 5's masks (0 none, 40 hull, 80 panel, 120 glass, 160 lamp, 200 truss, 240 accent).
- `Sheet-A-p-start-lamps-4x.png`: the first screen's lamps and windows, crop (300, 440, 500, 545), enlarged 4 times, six tiles.
- `Sheet-B-dock.png`: the Dock in play, crop (790, 640, 1700, 1220), native, six tiles.
- `Sheet-C-dock-lamps-2x.png`: the same frame, crop (1060, 700, 1560, 960), enlarged 2 times, six tiles.
- `Sheet-D-states-2x.png`: lit (`t-start`, crop (1060, 500, 1460, 760)) above recovering (`t-recovering`, crop (920, 520, 1320, 780)), enlarged 2 times: as built; hue kept at 3 times; the same with bloom.
- `Measure.py`, `Measurements.txt`, `Lead-look.diff`.
