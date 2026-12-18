# Agent 5 renderer look prototypes: what each candidate term buys on this set

Every picture in this folder is a **Software preview, review prototype: terms the game does not have**. None is the game, none is a native GPU capture, and none says anything about speed on a device. The lamps' point lights and their shadows are absent from every frame, baseline included, as in every software preview of this review. The baseline tiles are the review's own `Evidence/Preview` frames: a Software preview of the game as built.

Nothing outside `Design/Reviews/2026-12-18-Models/` was changed. `Tools/ScreenPreview/Render.py` was not edited. No seed generator was run and no `.glb` was written.

## 1. How the frames were made

The frames come from a scratch copy of `Tools/ScreenPreview/Render.py` kept outside the repository. `Render-look.diff` is the whole difference: 519 lines, one line of the original replaced (the notice at the foot of the frame) and the rest added. The copy draws exactly what `Render.py` draws unless one of five variables is set.

| Variable | Term |
|---|---|
| `A5L_LAYERS=<file.npz>` | where a frame's layers are kept: made on the first run, read on the next |
| `A5L_SPEC=a`, `b` or `c` | L1 specular; a, the files' factors; b, the lead's; c, the lead's with one pair changed by seat 5 |
| `A5L_FILLOCC=1` | L2 fill occlusion |
| `A5L_POST=a` or `b` | L3 tone curve and bloom; b, lamp faces and lit glass emit 4 times |
| `A5L_DETAIL=1` | L4 hull plates and grooves |

L5 is `A5L_SPEC=b A5L_FILLOCC=1 A5L_POST=b A5L_DETAIL=1`, at one sample and with `SCREEN_PREVIEW_MSAA=4`.

One draw a frame writes linear float layers for every solid sample: its place in the world and in its part, the face's normal, the mapped normal, the base colour and emission as the images give them, material, part, lamp share, the star's shadow share, the ice's share (L2), and what a pixel covers of the part in metres. The glow parts' light is kept apart, unclamped. Every variant is then a run of the scratch copy that reads the layers, shades them again and redraws the rest of the frame. The four-sample frames have layers of their own (a 2 x 2 grid, as the preview's own four-sample mode).

When any variable is set, the notice at the foot of the frame reads "Software preview, REVIEW PROTOTYPE: terms the game does not have (...)" and lists the terms.

**Proof that the switches do nothing unset.** Each of the six baselines was redrawn from the scratch copy with no variable set and compared with the filed `Evidence/Preview` frame: 0 pixels differ in all six, the whole frame. Drawn through the layers with no term set, the frames are identical above the notice in `p-start` and `t-arrival-02`, and differ by 1 level on 1 to 3 pixels in the other four (the layers are kept as 32-bit floats). The four-sample path with no term is identical to the filed `RootCause/RC01-p-start-msaa4.png` and within 1 level of `RC10-p-full-shield-msaa4.png` (587 pixels). In the 15 one-sample frames without L3, no pixel outside the station differs from the baseline.

**A correction to the brief.** The tablet frames are 2,560 x 1,706, not 2,360 wide. The crop boxes given all fit.

**Frames beyond the list.** No frame was added. Seven variants were added on listed frames, each for one question of this file: `L1c` on frames 1, 2, 3 and 6 (the value seat 5 would change), `L1b` alone on frame 6 (the one still where a flat face clips), and `L3a` and `L3b` on frame 1 (frame 3 has no lamp face in view, so its two L3 frames are identical to the pixel).

## 2. The terms as built

**L1, specular.** Cook-Torrance. GGX with alpha = roughness squared. Smith's height-correlated visibility, `0.5 / (NL sqrt(NV^2 (1 - a2) + a2) + NV sqrt(NL^2 (1 - a2) + a2))`, not the Schlick fit. Schlick's Fresnel with F0 = lerp(0.04, base colour, metal). The star, ice and ambient diffuse terms are scaled by (1 - metal); the lamp and glass lerp and the emission are left as they are. The star's lobe is radiance times pi, to match the shader's convention, times N.L, the star's shadow share and the star's colour. The mapped normal shapes the lobe; the face's own normal decides the star's side and its shadow, as the diffuse term does. The ground: the view ray turned about the mapped normal meets `fillColor.rgb / 0.8006` where it falls inside the cone of 63.5 degrees round straight down. The cone's edge is a smoothstep of half width max(alpha, 0.02) in cosine round cos 63.5 = 0.446. Its weight is the roughness-aware Schlick, `F0 + (max(1 - roughness, F0) - F0)(1 - NV)^5`. A ray turned into its own face gets nothing. With L2 on, the ice's share multiplies it. Sky and night side are black.

| Set | hull | panel | glass | lamp | truss | accent |
|---|---|---|---|---|---|---|
| L1a, the files' (metal / roughness) | 0.22 / 0.36 | 0.55 / 0.41 | 0.31 / 0.13 | 0.05 / 0.27 | 0.79 / 0.325 | 0.34 / 0.33 |
| L1b, the lead's | 0 / 0.55 | 0 / 0.70 | 0 / 0.08 | 0 / 0.30 | 1 / 0.35 | 0 / 0.45 |
| L1c, seat 5's change to L1b | as L1b | as L1b | as L1b | as L1b | 0.25 / 0.45 | as L1b |

**L2, fill occlusion.** Five orthographic depth maps of 1,024 x 1,024 over the solids, from below: one straight down and four tilted 35 degrees from it at quarter turns. Each is read as the star's map is read (bias 0.05 m, normal offset 1.5 texels, a 3 x 3 search and up to 7 x 7 comparisons), with one declared change: the penumbra is 2 tan 17.5 degrees = 0.63 m a metre in place of the star's 0.00108, because each map stands for a cone of the ground and not for a point. The five are averaged by how squarely the face looks along each. A face that looks along none keeps its fill. A part that moves and stands outside the station's maps is read from five maps of its own. The share multiplies the fill's diffuse term and the ground's specular. It does not touch the ambient.

**L3, exposure, curve and bloom.** Exposure 1. The curve, each channel alone: x up to 0.6; above it `0.6 + 0.4 (1 - exp(-(x - 0.6) / 0.4))`. It meets the identity with its slope and reaches 1.0 only at infinity: 0.853 at 1, 0.988 at 2, 0.9999 at 4. Bloom: the light above 1.0, the source clamped at 16, blurred by Gaussians of sigma 0.2%, 0.8% and 3% of the frame's height (3.4, 13.6 and 51 pixels here) and added at strengths 0.08, 0.04 and 0.015, before the curve. The post step runs over the whole 3D frame, under the interface. At four samples the samples are averaged first (each clamped at 16) and the bloom and curve run on the result. L3b multiplies by 4 the lamp face's own colour, the lit glass share, and the emission image's term.

**L4, detail on hull.** In the part's own space, along the dominant axis of the part-space normal. Plates 2.4 m x 1.2 m, each course offset by half a plate. A groove 0.03 m wide darkens by 35% and tilts the normal as walls at 45 degrees; both are box-filtered analytically over what the pixel covers of the part, so a groove narrower than a pixel becomes a fraction and never a broken line. Each plate's value varies within 5% by a hash of its column, course and face; one in twelve is 12% darker. Grooves fade out between 0.10 and 0.35 m a pixel, plate values between 0.35 and 0.9 m a pixel.

## 3. The table

Station pixels are the pixels a solid covers in the one-sample draw. Changed means one channel differs from the filed baseline by 4 levels of 255 or more, and by 16 or more: the definition of RC01 to RC10. Clipping is the share of station pixels with a channel at 250 or more. "How": L, the frame's one-sample layers shaded again; L+P, the same with the post step over the frame; 4, layers of its own at four samples. The four-sample rows are measured against the one-sample baseline, so they hold what four samples alone change (RC01: 26.0% and 12.9% in `p-start`; RC10: 68.2% and 42.8% in `p-full-shield`).

| Frame | Term | How | Changed by 4 or more | by 16 or more | Clipping before | after |
|---|---|---|---|---|---|---|
| 1 `p-start` (53,078 station pixels) | L1a | L | 87.7% | 35.8% | 0.00% | 0.03% |
| | L1b | L | 66.1% | 17.0% | 0.00% | 0.03% |
| | L2 | L | 20.2% | 4.8% | 0.00% | 0.00% |
| | L4 | L | 2.6% | 0.0% | 0.00% | 0.00% |
| | L5 | L+P | 74.8% | 24.6% | 0.00% | 0.89% |
| | L5, four samples | 4 | 79.0% | 30.9% | 0.00% | 1.15% |
| | L1c (added) | L | 63.4% | 4.2% | 0.00% | 0.00% |
| | L3a (added) | L+P | 0.8% | 0.0% | 0.00% | 0.00% |
| | L3b (added) | L+P | 13.4% | 4.7% | 0.00% | 0.87% |
| 2 `t-arrival-02-hollin-020` (135,100) | L1b | L | 47.1% | 22.2% | 0.00% | 0.00% |
| | L4 | L | 10.7% | 1.8% | 0.00% | 0.00% |
| | L5 | L+P | 58.7% | 20.1% | 0.00% | 0.43% |
| | L1c (added) | L | 46.7% | 7.6% | 0.00% | 0.00% |
| 3 `t-arrival-05-bell-072` (765,284) | L1b | L | 62.8% | 36.9% | 4.79% | 4.79% |
| | L3a | L+P | 9.5% | 3.8% | 4.79% | 4.79% |
| | L3b | L+P | 9.5% | 3.8% | 4.79% | 4.79% |
| | L5 | L+P | 67.3% | 40.8% | 4.79% | 4.79% |
| | L1c (added) | L | 61.5% | 5.9% | 4.79% | 4.79% |
| 4 `t-arrival-08-upbell-109` (1,715,002) | L5 | L+P | 74.6% | 42.7% | 2.14% | 2.85% |
| 5 `p-full-shield` (20,253) | L1b | L | 59.1% | 15.6% | 0.00% | 0.03% |
| | L5, four samples | 4 | 85.6% | 50.0% | 0.00% | 2.19% |
| 6 `t-full-dock-close` (192,176) | L2 | L | 15.2% | 2.8% | 0.00% | 0.00% |
| | L4 | L | 2.4% | 0.1% | 0.00% | 0.00% |
| | L5 | L+P | 69.5% | 28.3% | 0.00% | 3.07% |
| | L1b (added) | L | 55.3% | 15.2% | 0.00% | 0.23% |
| | L1c (added) | L | 53.4% | 4.0% | 0.00% | 0.00% |

The 4.79% in frame 3 and the 2.14% in frame 4 are the engine's hot face, which clips as built and stays clipped under every term.

By material, the share changed by 4 or more and by 16 or more. `Measurements.txt` and `Measurements.csv` hold every row, with each material's mean light before and after.

| Frame | Term | hull | panel | glass | lamp | truss | accent |
|---|---|---|---|---|---|---|---|
| 1 | L1a | 92% / 43% | 83% / 14% | none in view | 0% / 0% | 96% / 88% | 96% / 53% |
| 1 | L1b | 11% / 0% | 95% / 7% | none | 0% / 0% | 100% / 90% | 18% / 1% |
| 1 | L1c | 11% / 0% | 95% / 7% | none | 0% / 0% | 81% / 5% | 18% / 1% |
| 1 | L2 | 35% / 11% | 9% / 0% | none | 0% / 0% | 27% / 8% | 31% / 5% |
| 1 | L4 | 9% / 0% | 0% / 0% | none | 0% / 0% | 0% / 0% | 0% / 0% |
| 1 | L5 | 40% / 7% | 93% / 17% | none | 100% / 100% | 97% / 87% | 39% / 7% |
| 2 | L1b | 5% / 0% | 100% / 24% | none | 0% / 0% | 100% / 98% | 9% / 0% |
| 2 | L4 | 22% / 4% | 0% / 0% | none | 0% / 0% | 0% / 0% | 0% / 0% |
| 3 | L1b | 22% / 0% | 90% / 7% | none | none | 98% / 93% | 37% / 0% |
| 3 | L3a, L3b | 0% / 0% | 4% / 0% | none | none | 23% / 10% | 0% / 0% |
| 4 | L5 | 91% / 66% | 50% / 3% | 100% / 100% | 100% / 99% | 81% / 53% | 43% / 5% |
| 5 | L1b | 14% / 0% | 89% / 9% | 0% / 0% | 0% / 0% | 97% / 85% | 17% / 2% |
| 6 | L2 | 22% / 6% | 7% / 0% | 0% / 0% | 0% / 0% | 20% / 2% | 16% / 3% |
| 6 | L4 | 6% / 0% | 0% / 0% | 0% / 0% | 0% / 0% | 0% / 0% | 0% / 0% |
| 6 | L5 | 41% / 6% | 92% / 28% | 100% / 100% | 100% / 100% | 96% / 86% | 31% / 7% |

Mean light of each material's pixels in `p-start`, before to after (light, not levels):

| Term | hull | panel | lamp | truss | accent |
|---|---|---|---|---|---|
| L1a | 0.282 to 0.233 | 0.025 to 0.019 | 0.679 to 0.682 | 0.148 to 0.059 | 0.137 to 0.099 |
| L1b | 0.282 to 0.291 | 0.025 to 0.034 | 0.679 to 0.680 | 0.148 to 0.038 | 0.137 to 0.142 |
| L1c | 0.282 to 0.291 | 0.025 to 0.034 | 0.679 to 0.680 | 0.148 to 0.131 | 0.137 to 0.142 |
| L2 | 0.282 to 0.272 | 0.025 to 0.024 | 0.679 to 0.679 | 0.148 to 0.144 | 0.137 to 0.132 |
| L3a | 0.282 to 0.282 | 0.025 to 0.025 | 0.679 to 0.662 | 0.148 to 0.148 | 0.137 to 0.137 |
| L3b | 0.282 to 0.284 | 0.025 to 0.035 | 0.679 to 0.997 | 0.148 to 0.149 | 0.137 to 0.138 |
| L4 | 0.282 to 0.280 | 0.025 to 0.025 | 0.679 to 0.679 | 0.148 to 0.148 | 0.137 to 0.137 |

## 4. The reading, term by term

### L1, specular

**What it does.** It changes more pixels than any other term (47% to 66% by 4 levels or more under L1b), but most of that is two things that are not highlights: the truss losing its diffuse light to metal, and dark panel faces lifted by the ground's reflection at a glancing angle (panel 0.025 to 0.034 in `p-start`). Highlights proper are scarce in these stills: under L1b the star's lobe and the ground together add more than 0.25 of light on 0.0% of hull pixels in every frame, and on 0.0% to 2.4% of truss pixels (`Layers.txt`).

**Where it does nothing.** On hull as paint (roughness 0.55) the lobe adds at most 0.16 at the mirror angle and the largest it adds in any frame is 0.12; hull changes by 16 levels or more on 0% of its pixels in every L1b frame. The lamp faces do not change (0% to 1% of their pixels). In the shot that the fill alone lights (frame 4) no pixel sees the star (236,404 of its 1,715,002 station pixels face it and all are in shadow), so there is no star lobe at all, only the ground's reflection.

**What it makes worse.** Truss at metal 1 reads as a black cage and a black bell: its mean light falls from 0.148 to 0.038 in `p-start` (the lattice ends at panel's value, 0.034), from 0.198 to 0.024 on the hero ship, and from 0.143 to 0.041 on the full station. Flat faces do flash, on truss: in `t-full-dock-close` 443 of 27,111 truss pixels reach 250, one family of lattice struts and one trim strip as white lines while their neighbours are black (`Sheet-6-full-dock-close-truss-3x.png`). On hull the steps between neighbouring facets do not grow under L1b (pairs of neighbouring hull pixels 8 levels or more apart: 17.4% before, 17.5% after in `p-start`; 3.1% and 2.8% on the hero ship). Under L1a they would: its hull lobe adds 3.7 at the mirror angle and stays above 0.05 through 27 degrees of turn, so a 16-sided hull form would switch facet by facet between white and nothing. That is a computed figure from the prototype's own formula (`Layers.txt`, first table), and flashing is a matter of motion, which no still here shows.

**Frame 3, the bell.** The bell is truss material. Under L1b its inner wall loses all diffuse light and keeps a faint soft band (the lobe adds more than 0.05 on 48% of truss pixels in that frame, more than 0.25 on 0.5%, never more than 0.35): the wall reads black. The band is smooth across the facets, because the bell's normals are smooth. The tank domes are hull: they take a broad sheen of at most 0.11 and look as they did. The 16 sides are neither fewer nor more, but I read them as worse: the black wall sets the lip's straight inner edges off at full contrast, and the lip's flat facets each take their own tone. Under L1c the wall keeps its star-lit gradient (truss 0.286 to 0.262) with a sheen over it, and the outline reads as it does today (`Sheet-3-arrival-05-bell.png`, `Sheet-L1-truss-trials.png`).

**Frame 5, the Shield coils.** No glint. The coils are 1,998 pixels, 1,869 of them panel and 129 truss. Panel as paint at roughness 0.70 adds at most 0.06 at the mirror angle. Under L1b the coils' mean light moves from 0.0360 to 0.0373, their median level from 40 to 49 and their 95th percentile falls from 98 to 83: a slight grey lift from the ground's reflection, which works against "dark" in D310, and no bright point to count by. At one sample the coils stay dashes with or without L1b. What closes the rings is four samples (`Sheet-5-p-full-shield-coils-3x.png`, the third tile, no new term). A glint would need the coil at its own lower roughness (a lobe of 1.8 at 0.30), which is a seventh material or a factor a part, and it would then come and go as the station turns. That is a change to D310's reading and the lead's call.

### L2, fill occlusion

**What it does.** Undersides, recesses and the faces under an overhang lose part of the ice's light: 15% to 20% of station pixels change by 4 levels or more and 3% to 5% by 16 or more in the two gameplay frames. A station pixel sees 0.63 to 0.76 of the ice on average, and 18% to 35% of pixels see less than half (`Layers.txt`).

**Where it does nothing.** On faces the star lights, the change is under the star's light: hull's mean light moves from 0.282 to 0.272 in `p-start`. Panel hardly moves (9% and 7% of its pixels by 4 levels, 0% by 16). A face that looks more than 35 degrees above the horizon is asked of no map, and its fill is already below 6% of the fill's colour.

**What it makes worse.** A shot that the fill alone lights goes dark as a whole. In frame 4 no pixel sees the star, and L2 alone takes hull's mean light from 0.074 to 0.042 (frame 4's layers shaded with L2 alone; no frame of it is filed). The edges of the held-back fill are ragged in the closest shots: a texel of the station's maps is 0.090 m and a hull pixel in frame 4 covers 0.012 m, so each texel is seven pixels across (`Sheet-4-arrival-08-lock-and-bell.png`, the blotches on the hull in the first pair). As prototyped it is also the dearest term by far in reads (section 6).

### L3, exposure, curve and bloom

**What it does.** L3a, with emission as built, changes almost nothing where there is no engine: 0.8% of station pixels by 4 levels in `p-start`, none by 16, and no pixel above 1.0 to feed the bloom. In frame 3 the engine's face (36,644 pixels above 1.0, clamped at 16) puts a warm halo on the bell's wall: 0.74 of light one pixel from the face, 0.31 at six pixels, 0.17 at twelve, and 23% of truss pixels, which there are the bell and the collar, change by 4 levels or more; nothing outside the station changes, because the face sits inside the bell from that angle. L3b turns every lit lamp face white and gives it a halo: in `p-start` the halo adds 0.024 one pixel from a lamp, 0.007 at six pixels and 0.002 at twelve, and 1,103 pixels outside the station change by 4 levels or more.

**Where it does nothing.** The curve alone leaves 94% to 100% of station pixels exactly as they are (the share above 0.6 in light before any term is 0.0% to 6.4% by frame). L3a and L3b are identical to the pixel in frame 3: no lamp face, lit glass or emission image is in view there.

**What it makes worse.** At 4 times, a lamp face is (255, 255, 250): the lamp's amber survives only in the halo. Lit glass goes from (185, 161, 123) to (253, 249, 225). The steps of the lamp share collapse on the face (section 6, the lamp table). On the full station the halos add up: in `t-full-dock-close` the bloom gives 0.01 of light or more to 46,242 pixels and L5 changes 36,871 pixels outside the station by 4 levels or more, a fifth as many as the station covers. And the curve does move two entries of the palette: a lamp face at full share goes from (241, 211, 162) to (231, 211, 162), and a hull face fully lit by star and ice (0.81) goes from level 233 to 227.

### L4, detail on hull

**What it does.** In the film's close shots the hull reads as plated: grooves, courses and the odd darker plate (`Sheet-2-arrival-02-hero.png`, `Sheet-3`, `Sheet-4`). A hull pixel covers 0.070 m of its part on the hero ship (median), 0.026 m at the engine and 0.012 m under the bell, and the grooves keep more than half their strength on 99% to 100% of hull pixels there. On the hero ship 22% of hull pixels change by 4 levels or more.

**Where it does nothing.** At the base at rest on the phone a hull pixel covers 0.44 m: no groove is left (0% of hull pixels above half strength), plate values are left on 71% of hull pixels at up to 5%, and 2.6% of station pixels change by 4 levels, none by 16. On the full station on the tablet (0.63 m a pixel) it is 2.4%. On the full station on the phone (1.95 m a pixel at the median, 1.47 m at the 10th percentile) both fades have reached nothing; no frame of it was drawn.

**What it makes worse.** The projection is along the part's axes, so on a face that is not square to an axis the plates skew, and where the dominant axis changes the courses change direction: the hero ship's tapered nose (`Sheet-2`) and the chamfered faces above the bell, where they run diagonally (`Sheet-3`, the L5 tile). The plates take no notice of the panel lines the base colour image already paints (section 6). It adds to hull only, so a ship close to the camera shows plated hull beside panel, truss and accent faces that stay flat.

## 5. L1a against L1b, and the value I would change

L1b reads better. L1a treats paint as part metal, so every diffuse term drops with it: hull by 17% (0.282 to 0.233), panel by 24%, accent by 28%, truss by 60%. The whole palette shifts down and greyer, 88% of station pixels change, and its hull lobe is strong enough to flash on flat facets (3.7 at the mirror angle). L1b holds hull (+3%) and accent (+4%) where the owner has them.

I would change one pair: truss from metal 1 / roughness 0.35 to metal 0.25 / roughness 0.45 (L1c). `Sheet-L1-truss-trials.png` shows five pairs on the lattice, the bell and the hero ship's stern. At metal 1 there is nothing for the metal to mirror but the star and the ice, since sky and night side are black, so the lattice, the bell and the docking ring go black; at metal 0.5 the lattice still falls below the accent nodes it carries (the trials' count of the lattice's mean light, from the layers: 0.030 at metal 1, 0.093 at 0.5, 0.123 at 0.25, 0.148 as paint; the accent nodes are at 0.142); at 0.25 it holds (0.131 in the filed L1c frame, 11% under today's 0.148) and the bell keeps a sheen that reads as metal. L1c also ends the clipping: no truss pixel above 1.0 in any frame, against 1.6% in `t-full-dock-close` under L1b. A second point for the lead, with no picture: glass at roughness 0.08 has a lobe of 363 inside 3.5 degrees of turn. No glass face meets it in these stills (the most it adds is 0.04), so the stills cannot show what it does in motion; on flat panes it can only be an on and off flash.

## 6. Art consequences for the models, if a term is adopted

- **The truss material is doing two jobs.** The lattice wants to keep its value so that it can be counted; the bell and the docking ring could be metal. One pair of factors cannot serve both. Either truss stays near paint (L1c), or the bell gets a material of its own.
- **Bevels.** With hull as paint a bevel's highlight is at most 0.16 on a face already at 0.3 to 0.7, and at the base at rest a hull pixel covers 0.44 m, so a bevel narrower than that is under a pixel. A bevel earns its vertices only on a ship or part the film brings close (0.012 to 0.07 m a pixel), and only in a material with a lobe above roughly 0.3: truss, lamp, accent at 0.36. This is inferred from the lobe table and the footprints; no bevel was drawn with and without.
- **Smooth normals.** The bell, which has them, takes its highlight as one soft band. The lattice struts and trim strips, which are flat, go white one family at a time under L1b. Any round form in a material with a strong lobe needs smooth normals. On hull as paint the facets do not show more than today.
- **Side counts.** Specular does not hide a 16-sided outline and does not add sides. It makes the outline read more where the form behind it goes dark.
- **The palette's value steps.** They hold under L1c and L2. Under L1b the truss step is lost. Under L1a every step moves. Under L3 the curve moves the lamp's red by 10 levels and the brightest hull by 6.
- **Lamps and glass.** At 4 times the lamp face is white and its share no longer reads on the face:

| Lamp share | as built | L3b, 4 times |
|---|---|---|
| 0.1 | 84, 72, 54 | 160, 140, 106 |
| 0.25 | 129, 112, 85 | 231, 211, 162 |
| 0.5 | 177, 155, 118 | 253, 247, 219 |
| 0.75 | 212, 186, 142 | 255, 253, 241 |
| 1 | 241, 211, 162 | 255, 255, 250 |

  From a share of 0.5 up the face is within 2 levels in red and 8 in green of full. "The lights at a fraction until output returns" (D284, `Game/Station.md`) would then be told by the halo, whose source at half share is under a third of its source at full, or by a share below a quarter. If the amber is to stay amber, the multiplier has to be near 1.5 (247, 237, 195), or the curve has to work on the pixel's largest channel and scale the others with it, which keeps (255, 223, 172) at 4 times. Both figures are computed from the curve; neither was drawn.
- **One-pixel lamps at four samples.** With no new term, four samples dim the thin lamp strips (lamp pixels' mean light 0.679 to 0.553 in `p-start`, RC01). With L3b they hold (0.972), because a sample at 3.5 still averages above the shoulder. That is a gain for thin lamps and a loss for edges: the border of anything far above 1.0 keeps its steps after the average.
- **L4 and the base colour image.** The plates are laid in part space, not in the UVs, so they ignore the panel lines the base colour image already paints. In `Sheet-1-p-start-command-3x.png` the plate values lie across the image's dashed lines. If L4 is adopted the image's own lines on hull should go, or the two will cross.

## 7. What each term needs from the game's shader, and what it adds to a lit pixel

Counted from the prototype's own arithmetic. These are counts of work, not times.

| Term | Needs that `MeshPS.hlsl` does not have today | Adds to a lit pixel |
|---|---|---|
| L1 | The eye's position (the scene constants carry the clip rows only). Metal and roughness for each of the six materials (the files carry them and neither the game nor the preview reads them; `MeshPS.hlsl` reads only the rgb of `g_materials`). The ground's radiance, which is `g_fillColor.rgb / 0.8006`, and the cone's cosine. | No texture read: the star's shadow share is the one the diffuse term already reads. About 140 scalar operations: the star's lobe about 100 (two normalisations, three dot products, two square roots, two divisions, a fifth power), the ground about 40 (a reflection, two dot products, a smoothstep, a second fifth power). One comparison. A lobe for each lamp light was not prototyped. |
| L2 | As prototyped: five depth maps beside the star's, their views in constants. | As prototyped, for each map the face looks along: 9 depth reads and 9 to 49 comparison reads, so up to 58 a map and up to 290 a pixel on a face that looks straight down. That is the star map's own filter five times over and is not a proposal. Straight down is the station's own axis, so the share does not change when the player turns the station: it can be computed when the assembly changes and carried per vertex, which is one interpolated value and two multiplications a pixel, no read. A ship then carries its own share, and the station's shade on a ship is lost unless a map is read. |
| L3 | A float target for the pass in place of the R8G8B8A8 back buffer through its sRGB view; the `saturate` moves to a full-screen pass. Three blurred copies of the light above 1.0. L3b is a change of constants only. | Nothing on the lit pixel. On every screen pixel of the final pass: 4 texture reads (the frame and three blurred levels) and about 15 scalar operations with three exponentials. The blur passes' reads depend on the chain chosen and were not prototyped as passes. At four samples it has to be decided whether the curve runs before or after the average; the prototype averages first. |
| L4 | The part's own position and normal in the pixel shader: two more interpolated float3 (`MeshVertex` carries world, normal, material, uv and tangent). Their screen derivatives. The plate's sizes as constants. | No texture read. About 150 scalar operations: the dominant axis, the course and column, two box-filtered grooves, two fades, two integer hashes, and the turned normal carried to the world. About 4 comparisons. |

## 8. What could not be tested here

- **The lamps' lights.** The preview draws no lamp light and no lamp shadow. That hides the highlights most likely to matter: a lamp's glint on the hull and glass beside it, on the night side and in the fill-only shots where the star gives none. It hides whether surfaces near a lamp pass 1.0 and feed the bloom. It hides whether the lamps' lights have to rise with the faces when the faces emit 4 times, since the face and its light would otherwise disagree.
- **Motion.** Every frame is a still. Flashing of flat faces as the station turns, the shimmer of a specular lobe on a normal-mapped face at one sample, and whether the plates hold still on a part that turns (they are in part space, so they should) are unverified.
- **A device.** No native GPU capture: the GPU's own four-sample pattern, a float target's precision in the dark end, banding of the bloom on an 8-bit screen and every question of speed are unverified.
- **Sky.** Sky and night side are black as the brief said, so a metal has only the star and the ice to mirror. Whether a sky term would let truss be metal was not tried.
- **L2 by itself in the film.** L2 alone was drawn on frames 1 and 6 only; its figure for frame 4 comes from the layers, not from a filed frame.
- **L2's two causes.** How much of L2 is a part shading itself and how much is one part shading another was not separated. It decides whether the share can be baked into a part's file.

## 9. Files

Frames (whole frames, `p-` 780 x 1,688, `t-` 2,560 x 1,706), all **Software preview, review prototype**:

- `p-start-L1a.png`, `-L1b.png`, `-L1c.png`, `-L2.png`, `-L3a.png`, `-L3b.png`, `-L4.png`, `-L5.png`, `-L5x4.png`
- `t-arrival-02-hollin-020-L1b.png`, `-L1c.png`, `-L4.png`, `-L5.png`
- `t-arrival-05-bell-072-L1b.png`, `-L1c.png`, `-L3a.png`, `-L3b.png`, `-L5.png`
- `t-arrival-08-upbell-109-L5.png`
- `p-full-shield-L1b.png`, `-L5x4.png`
- `t-full-dock-close-L1b.png`, `-L1c.png`, `-L2.png`, `-L4.png`, `-L5.png`

Sheets (baseline first; every tile says its frame, crop box, term, and native or enlarged):

- `Sheet-1-p-start.png`: nine tiles, native. `Sheet-1-p-start-command-3x.png`: the Command module, enlarged 3 times. `Sheet-1-p-start-lattice-4x.png`: the depot lattice under L1a, L1b, L1c, enlarged 4 times. `Sheet-1-p-start-lamps-4x.png`: baseline, L3a, L3b, L5, enlarged 4 times.
- `Sheet-2-arrival-02-hero.png`: native, crop (577, 471, 1487, 1486).
- `Sheet-3-arrival-05-bell.png`: native, crop (940, 600, 1620, 1280).
- `Sheet-4-arrival-08-lock-and-bell.png`: native, crops (880, 1150, 1680, 1670) and (950, 523, 1610, 1183). The first is the lead's box cut 20 rows short, to keep the notice out of the tile.
- `Sheet-5-p-full-shield.png`: native. `Sheet-5-p-full-shield-coils-3x.png`: the coils, enlarged 3 times. The four-sample tile with no new term is the filed `RootCause/RC10-p-full-shield-msaa4.png`.
- `Sheet-6-full-dock-close.png`: native, crop (790, 640, 1700, 1220), the box of `../t-full-dock-close-dock-native.png`. `Sheet-6-full-dock-close-truss-3x.png`: two crops of the truss under L1b and L1c, enlarged 3 times.
- `Sheet-L1-truss-trials.png`: five pairs of truss factors on three crops. These tiles are the frames' layers shaded by the scratch copy's own `LookShade` and laid over the baseline, not whole draws. The first of each row was checked against the filed L1b frame: 0 pixels differ on the two arrival frames; in `p-start` 312 pixels differ, where the interface's callout marks lie over the station and a whole draw puts them back.

Measurements and how they were made:

- `Measure.py`, `Measurements.txt`, `Measurements.csv`: counted on the pictures in this folder. `<frame>-material.png` is each frame's material buffer at one sample (0 none, 40 hull, 80 panel, 120 glass, 160 lamp, 200 truss, 240 accent); `p-full-shield-coils.png` is the coils' pixels.
- `Layers.py`, `Layers.txt`: counted on the layers, which are not filed (70 to 300 MB a tablet frame). The lobe table and the lamp table in it are computed from the formulas, not measured on a frame.
- `Sheets.py`, `Trials.py`: the sheets.
- `Render-look.diff`: the scratch copy against `Tools/ScreenPreview/Render.py`.
