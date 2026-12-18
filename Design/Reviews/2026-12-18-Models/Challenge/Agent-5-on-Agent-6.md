# Agent 5 on Agent 6: the renderer, the effects and the cost model

Paths are relative to `Design/Reviews/2026-12-18-Models/`. Every frame cited is **Software preview**; none is a device capture. I read Agent 6's report and tables only. Late frames used: `t-recovering`, `t-arrival-08-upbell-109` and `-114`, `p-arrival-08-upbell-112`, `p-motion-struck-00` to `-02`. I drew one new phone frame, RC11, to settle (c). Every number is in `Evidence/Agent5/Challenge/Measurements.md`. My filed report is unchanged; section 6 lists where I now differ from it.

## 1. Verdicts

| Finding | Verdict | My evidence | The change I would sign, and its cost |
|---|---|---|---|
| A6-02 unlit lamps drawn lit | **AGREE** | By Agent 6's own pixel test: 1,797 lamp-coloured pixels lit, 1,631 recovering, 1,221 dark (`t-start`, `t-recovering`, `t-founding-dark`). | Agent 6's line. No cost. See (b). |
| A6-07 Shield at rest, coil, strike | **AGREE WITH CHANGE** | Inside the shell the face gains a median 2 levels and the limb 5 to 6. Strike: 293 clipped pixels at 0 s, none at 0.2 s, 25 faint pixels at 0.4 s. | Resting level times 2.5 to 3, the test restated, the limb capped; the coil's lit strip; strike peak 0.8, wider, slower fade. Constants only. See (c). |
| A6-09 one-pixel members crawl | **AGREE** | RC01: four samples change 26.0% of station pixels and 47.8% of `truss` pixels. RC10 repeats Agent 6's coil frame independently. | Device check 2 decides. The mesh rule cannot serve the phone, where one pixel is 1.33 m. Cost: four-sample colour and depth, a resolve, and the lit shader run again on edge pixels, which is where the lattices are. |
| A6-10 hero in shade | **AGREE WITH CHANGE** | The star is not behind the ship. At 95 s and at contact 73% of the vertices the camera sees face the star and 0% are lit: the ship is in the station's cast shadow (`Evidence/Agent5/Challenge/ShadowCause.txt`). | Capture first. The ship's 153 cd lamps give about 18 of 255 at 3 m: raise two to 500 cd (about 38), or give the film an ambient floor. No new light. Test on ship pixels: the box is mostly sky. |
| A6-11 hot face a paper disc | **AGREE WITH CHANGE** | Shot 8: the wall round the disc is (47, 44, 39) at 109, 112 and 114 s while the disc goes white, yellow, orange (`Evidence/Agent5/Challenge/t-arrival-08-upbell-109-114-bell-native.png`). | Major: not minor, and not my blocker. See (a). |
| A6-12 lamp lights unseen | **AGREE WITH CHANGE** | Pool where a lamp equals the ice fill, tablet and phone: Raider 3.5 and 1.7 px wide, DepotTank 10.6 and 4.8, HabitatRing 17.5 and 7.9 (arithmetic). | Measure first. Cut the Raider's eight lights before any other. Add the per-pixel cost of section 5 to the table. |

## 2. (a) Exhaust: the bell is the blocker; the effect's own fault is the dark wall

**Pixels and seconds.** The disc is 216 px across on the tablet (98 on the phone), 0.84% of the frame, for 24.2 s in shots 5 and 8. The core moves 83 K a second, so the disc is clipped white for 4.5 of those seconds, one flat colour that is not white for 14.5, and dark for about 5. In shot 6 it is 3 to 21 px across and the only pure white thing in the sky: it reads.

**Correct as drawn:** one colour across the face. A hot grey body has the same radiance at every angle, and above about 1,600 K a camera set for sunlit hull clips it. I withdraw the fuel-element gaps of A5-01: in a hot cavity the gaps glow as the faces do.

**Not correct:** the wall. By the shader's own `GreyBody` the face at 109 s (1,721 K) is 194 times a white face under the star. A `truss` wall that saw it as 5% of its hemisphere would clip; at 112 s it would gain (156, 82, 19). It is drawn unchanged to the level, for about 7 s in each of shots 5 and 8. That is why the disc reads as a sticker, and a player notices it.

**The bell's faults, not the effect's:** the 16-sided rim and throat round a 32-sided disc, and the hard one-sample edge. A6-01 is the blocker in these shots; the corners are plain in my crop.

**Scores I would now sign:** C1 4 (was 2), C5 2 (was 1), C6 3 (was 2: the cooling is now seen, and is smooth), C7 5. Finding: major.

**Change:** A6-01's 48 segments, the disc remade to match; then the owner's decision on the wall. Two corrections to A6-11. A gradient is possible: the glow vertex carries no radial value today, and one interpolator would give a cooler rim through the 14.5 coloured seconds. An unshadowed light is not: `MeshPS.hlsl:305-308` skips a light with no map. The wall light is one spot with one 256 px face, remade each moving frame beside the ship's 24.

## 3. (b) Unlit lamps: ship Agent 6's line

| Lamp face | Today | A6-02: `base = lerp(panel, lamp, g_lamp)` | A5-07: `lamp` faces on a dark texel |
|---|---|---|---|
| Lit | (241, 211, 162) | the same | the same |
| Recovering, in sun | (245, 208, 152) | (177, 155, 121) | (143, 124, 93) |
| Off, in sun | (247, 207, 149) | (80, 81, 81) | (77, 63, 43) |

Neither changes a lit frame: at share 1, line 386 returns the lamp colour whatever the base is. Both darken recovering and dark frames, as intended. A6-02 is one line and covers every part, present and future. Mine needs no shader change but a UV and material edit in every part with lamps. **Ship A6-02**; mine is the fallback if the shader is frozen.

## 4. (c) Shield: one measurement, and a level

Agent 6's 0.7 and my 7 are one glow measured over different pixels. The part's box is 291 px wide and the shell 220, so the box's empty strips pull its median down. Inside the shell, phone, at the waist: face median +2, limb median +5 to +6; the sky goes from (2, 3, 5) to (3, 6, 8). That cannot be seen in ordinary viewing. **I concede C1 2.** C5 stays 3.

A6-07 is worded two ways. Its change (pixels inside the shell gain 4 to 6) is 2.5 to 3 times today's level. Its acceptance test (a median of 4 in the field's box) needs 4 to 6 times. RC11 is 7 times: face +12, limb median +28 to +34, limb 95th percentile +85 to +91. It draws a closed bright capsule, which is a bubble (`Evidence/Agent5/Challenge/Shield-rest-x1-x3-x7-native.png`, right tile). The limb binds, not the face.

**The level I would sign:** 2.5 to 3 times: 0.0125 to 0.015 at level 5, the lower levels in proportion. Face median about +5, limb median +13 to +16, limb 95th about +40. The sheet's middle tile shows it, but that tile is arithmetic between two frames, not a drawing: a frame at this level is owed, and the owner sets how faint. Restate the test on pixels inside the shell and cap the limb. Presence and level must still ride on the coil, and Agent 6's lit strip is better than my repaint.

## 5. The cost table, and A6-10 against A5-03 and A5-05

Nothing in the table contradicts the shaders. Three notes:

1. **It omits the lit pass's per-pixel work.** A lit pixel takes up to 3 texture reads, 9 star-map loads, 9 to 49 star comparisons, and 9 comparisons for each of up to 8 lamps in reach (`MeshPS.hlsl:163-212`, `:244-292`, `:298-335`). With 47 of 55 parts over the cap, this is the likely cost on a tablet, more than the draw count. A6-12's cut lowers it.
2. The glow takes 2 `atan2` at rest and 4 in a strike, not 3, and the shell fills three quarters of the box's width.
3. Confirmed: a drag turns all 14 part matrices under a fixed star, so the star's map is remade each frame; the lamps' maps turn with the station and are not.

**A6-10 agrees with A5-05** and is its worst case: a cast shadow where the film's ambient is zero. **It corrects A5-03.** The ship is outside the star's 110 x 152 m map in shots 2 and 5 and in shot 6 to 90 s, and wholly inside from 95 s, where the map shades it as it should. The missing self-shadow can be seen only in shot 5.

## 6. What I would now change in my own report

A5-01 from blocker to major, its fuel-element change withdrawn. A5-03 from major to minor, shot 5 alone. Exhaust C1 4, C5 2, C6 3, C7 5. ShieldField C1 2. A5-07's fix becomes the fallback to A6-02. A5-10 gains Agent 6's slower fade.

## 7. Unresolved

- **Exhaust severity:** I say major, Agent 6 filed minor. My frame is the shot 8 crop above. Agent 6's is `Evidence/Agent6/t-arr05-075-bell.png`, which I did not open; I measured its source frame.
- **The Shield's level** is a range: times 3 has not been drawn, and "faint" is the owner's.
- **Lamps** wait on a device: A6-10, A6-12, and whether recovering reads.
