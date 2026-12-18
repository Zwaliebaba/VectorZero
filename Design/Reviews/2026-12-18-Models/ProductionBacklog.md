# Production backlog

Model review of 18 December 2026, revision `34d49ca7`. **A proposal for a later implementation pass. Nothing here has been done and no game file was changed.**

**Revised on 18 December 2026: the renderer is open.** The first version of this backlog took the renderer as fixed: matte, one sample a pixel, light clipped at the screen's white. The owner has since said the renderer may be changed. Before rewriting anything the lead had the material seat prototype five renderer terms in a review copy of the software preview, on six frames, and counted what each would cost from the game's own shader. Section 0 is the result: a renderer track, R1 to R8. The lead then drew its own correction to the lamps and windows item and found it half wrong; R3, R4 and H5 below are written from that second look ([`Evidence/Lead/Renderer/README.md`](Evidence/Lead/Renderer/README.md)). Items B1 to B9, H1 to H16 and O1 to O10 keep their numbers, because the scorecard cites them. Where the open renderer changes one, the change is marked *Revised*. Every prototype picture is a software preview of terms the game does not have: none is the game, and none is a device figure.

Each item names the findings it answers (`A1-01` is finding 1 of seat 1; all 77 are in [`SpecialistReviews/`](SpecialistReviews) and, as data, in [`Evidence/Metrics/Findings.json`](Evidence/Metrics/Findings.json)), the figure of the [illustrated review](IllustratedReview.md) that shows it, and what the challenge round settled ([`Challenge/Reconciliation.md`](Challenge/Reconciliation.md)).

**How to read the columns.**

- **Scope.** *Shared*: one change that moves many models (a palette value, a shader line, a rule for the kit). *Model*: work on named files.
- **Who.** **B** the Blender artist (form, topology, points). **M** the material artist (UVs, the three shared images, material assignment, the palette). **E** the engine developer (shaders, constants, view code, tools, device runs).
- **Effort.** S: one sitting on one file or one constant. M: one file rebuilt, or one rule carried across several. L: a redesign with review rounds. No durations are claimed.
- **Vertices.** The seats' estimates, not counts, unless it says counted. The loader's two settings are today's values and not a limit ([technical report](TechnicalReport.md), section 3); section 5 below gives the ledger.
- **Frame.** What the item adds to a frame, by the table in the technical report, section 4. No frame time has been measured on any ARM64 device.
- **Owner.** A decision only the owner can make. *Reopens* means the item would change a recorded decision; the review changes none.

## 0. The renderer track

Added in the revision of 18 December 2026. One engine developer, with the material artist for R3 and R5. No vertex and no model file. The order is the order of work.

**What the prototypes showed.** The share of the station's pixels that move by 16 levels of 255 or more against the game as built, with the looser count of 4 levels or more in brackets. Software preview, review prototype: terms the game does not have; the lamps' own lights are not drawn in any tile. Frames, sheets, method and the material seat's reading: [`Evidence/Agent5/Renderer/README.md`](Evidence/Agent5/Renderer/README.md). Figures 22 to 31 of the [illustrated review](IllustratedReview.md).

| Term | First screen, phone | Hero ship, shot 2 | Engine, shot 5 | Dock in play, tablet |
|---|---:|---:|---:|---:|
| Four samples a pixel (R1) | 12.9% (26.0%) | not drawn | not drawn | not drawn |
| Lit lamps and windows at four times, a curve on each channel, bloom: seat 5's, the lamps go white | 4.7% (13.4%); every lamp pixel | - | 3.8% (9.5%), with emission as built: the hot face's glare alone | 10.2% (27.7%) |
| The same with the amber kept, at three times, no bloom (R3): the lead's | 1.6% (2.6%); no lamp pixel | - | - | 4.1% (6.1%) |
| The same with bloom (R3, R4): the lead's | 2.5% (10.1%); no lamp pixel | - | - | 6.5% (19.4%) |
| A highlight, the files' own factors (R5) | 35.8% (87.7%) | - | - | - |
| A highlight, paint as paint and frames as full metal (R5) | 17.0% (66.1%) | 22.2% (47.2%) | 36.9% (62.8%) | - |
| A highlight, frames at a quarter metal (R5) | 4.2% (63.4%) | 7.6% (46.7%) | 5.9% (61.5%) | - |
| The ice fill hidden by the station (R6) | 4.8% (20.2%) | - | - | 2.8% (15.2%) |
| Plating drawn by the shader (R7) | 0.04% (2.6%) | 1.8% (10.7%) | - | 0.07% (2.4%) |
| All of them at one sample | 24.6% (74.8%) | 20.1% (58.7%) | 40.8% (67.3%) | 28.3% (69.5%) |

On the phone's full station with its Shield, four samples alone move 42.8% (68.2%). The two rows marked as the lead's were drawn by the lead from the seat's layers; the rest are the seat's.

**The lead's reading, before the items.** Opening the renderer does not turn the plan over. It adds one item that is worth more in play than anything a model file can give (R1), a smaller one that makes a station read as lived in (R3, with R4 for its lamps), one piece of engineering that makes the rest affordable (R2), and it tests three things the first version could only list as untried: a highlight, an occlusion term and plating by shader. All three came back small on this set, for reasons the pictures show, and are kept as options with their bounds. The first revision ranked R3 beside R1. The lead's own draw took it down: most of what the seat's tile showed was lamps turning white, and with the amber kept a lamp's face cannot be made brighter on this screen at all. No model's verdict changes: a renderer does not make a 16-sided bell round or stop a hull passing through a hull.

| # | Item | Who | Effort | Adds to a frame | Owner |
|---|---|---|---|---|---|
| R1 | Four samples a pixel | E | S to switch on | Targets of 133.3 MiB on the tablet's frame where there are 16.7; the glow and the resolve at four samples | The frame time on the tablet |
| R2 | Stop paying for hidden pixels | E | M | Less: 30% to 45% of the lit fragments computed today end hidden | - |
| R3 | Lit rooms: a curve for the clip, glass and windows above the screen's white, an unlit lamp dark | E, M | M | About a dozen operations a pixel | That a lit lamp stays amber |
| R4 | Bloom: what makes an amber lamp read as a light | E | M to L | A float colour target, 66.6 MiB more than R1 on the tablet's frame, and six to eight small passes | Whether a camera's glare belongs in the look |
| R5 | A highlight for glass and bare metal | E, M | M | Arithmetic only: no read, no map | The look, judged in motion |
| R6 | The ice fill hidden by the station | E | M | One map from below; 9 to 25 comparisons a pixel | - |
| R7 | Plating drawn by the shader | E, M | M to L | 40 to 60 operations a hull pixel, or two reads | - |
| R8 | The mirror, the factors and the record | E | M | - | ADR-072 accepted, with the look in it |

The counts are the lead's, from `MeshPS.hlsl` and `MeshPipeline.cpp` ([technical report](TechnicalReport.md), section 9). No frame time has been measured.

### R1. Four samples a pixel

*Was B4, step 1.* **Seen.** Figures 11, 18, 22 and 24. Drawn again beside every other term, it is still the largest single change in play. It closes every lattice and boom into lines. It also draws the Shield's coils, 0.54 m tubes 250 m across, as unbroken rings, which no other term does: the highlight of R5 leaves them as dashes.

**One cost in the picture.** Four samples dim the thinnest lamp strips: on the first screen the lamp pixels' mean luminance falls from 0.679 to 0.553 (the seat's figure, checked by the lead on the filed frames), because a strip narrower than a pixel is now averaged with its wall where one sample used to give it the whole pixel. That is the right picture of a strip that thin. The cures are a strip at least a pixel wide at rest (H5's 0.5 to 0.8 m), or a level kept above the white until after the samples are averaged, which R4's target gives.

**Do.** `STATION_MULTISAMPLE` at `GameApp/Client.cpp:63`; the path and its resolve exist. Device check 2 at rest and in a drag, then check 3 through the arrival, whose shot 5 lights 765,284 pixels of the tablet's frame. The lit shader still runs once for each covered pixel of a triangle; what grows is the target, about as much as the lamps' shadow array costs. If the tablet cannot hold it: the target sized to the station's region (R2), then two samples, which the preview cannot draw and a device must show.

**Test.** B4's.

### R2. Stop paying for hidden pixels

**Seen.** The lit pass has no depth pre-pass and draws its parts in the list's order (`NeuronClient/MeshPipeline.cpp:488-512`, depth test at `:725`), so a fragment that a later part covers is lit in full and thrown away. Counted by the lead in the preview's rasterizer, which draws the same triangles in the same order: 1.57 fragments lit for each pixel seen on a new station, 1.83 on a full one, 1.44 in shot 5 of the arrival and 1.72 in shot 7 ([`Evidence/Lead/Overdraw.md`](Evidence/Lead/Overdraw.md)). A lit fragment is the heaviest thing the frame does: up to three texture reads, nine loads of the star's map and 9 to 49 comparisons against it, and 9 comparisons for each of up to eight lamps.

**Do.**
1. A depth-only pass before the lit pass, on the pattern of the shadow passes' position-only pipeline, or the parts sorted front to back. Measure both: the first transforms every vertex once more, the second is free and returns less.
2. The mesh pass's targets sized to the station's region of the frame and not to the window (`MeshPipeline.cpp:437, 971-1017`).
3. H11 and H15 as they stand: buried faces out of each file as it is opened, and lamp lights that cannot show cut after device checks 4 and 5.

**Why second.** R3 to R7 each add work to every lit fragment. This returns 30% to 45% of that work before any is added, and it lowers R1's cost too.

**Test.** Device check 10: pixel-shader invocations against pixels covered, before and after. The picture identical over the review's 116 preview frames.

### R3. Lit rooms

*Takes in B5. Rewritten after the lead drew its own correction: [`Evidence/Lead/Renderer/README.md`](Evidence/Lead/Renderer/README.md).* **Seen.** Figures 23, 25, 30 and 31. The shader clips at the screen's white and nothing sunlit reaches it: the palest sunlit face is 0.65 in light. The design tells state by light (D207, D284). Seat 5's prototype put a curve in place of the clip (unchanged up to 0.6 in light, then a shoulder), let a lit lamp face, lit glass and the window image emit four times their present value, and added R4's bloom. On the Dock in play the station went from painted windows to lit ones. Its lamp strips also went white, (255, 255, 250), beside amber windows, and the brief is amber where people are. So the lead drew the same frames with the hue kept.

**What that showed.**
- **A lamp's face cannot be made brighter on this screen and stay amber.** Its red is at 241 of 255 today. With the hue kept it becomes (255, 223, 172) at any level from 2.5 times up: 14 levels, and at most 0.3% of lamp pixels move by 16. The level shows only where it leaves the face, as R4's bloom. The seat's tile read as lights because its lamps had gone white.
- **Glass and windows take the level in full.** They are far under the screen's white today. At three times, lit glass doubles in luminance, 0.374 to 0.738, and stays amber; 3.3% of the first screen's `panel` pixels and 7.6% of the Dock's, which are the windows, move by 16 levels. That is the item: 1.6% of the first screen's station pixels and 4.1% of the Dock's by 16 levels, gathered where the eye goes.
- **Raising the lamps' level costs state.** A recovering base is told from a lit one by its lamps. The recovering lamp faces of `t-recovering` stand at 0.60 of the lit ones of `t-start` today, at 0.73 with the level at three times and at 0.79 at four: both are pushed to the ceiling.
- **The curve alone changes nothing in play:** at most 6.4% of a station's pixels are above 0.6 in light and none is above 1.0. It is what lets glass and windows have a level.

**Do.**
1. The curve in `NeuronClient/Shader/MeshPS.hlsl` in place of the `saturate` at line 397, and in `MeshGlowPS.hlsl`. It is applied to the pixel's largest channel and the other two are scaled with it, so that an amber stays amber. The first revision said luminance; that leaves an amber's red above 1.0, where it clips and the hue bends again.
2. A level of three times for lit glass and for the emission image: one constant each. The lamp's face keeps the level it has. Only with R4 does it take three times too, and never four.
3. B5's rule in the same change: an unlit lamp is a dark lens. It was not in the prototypes.
4. The same in `Tools/ScreenPreview/Render.py` (R8).

**Not known here.** In the game a lamp also lights the hull beside it, and no software preview draws that. It may do more for a lamp reading as a light than anything in this item. Device check 14 comes before the levels are fixed.

**Test.** B5's test. Lit glass at least 1.8 times its present luminance, with red over blue in light within 5% of today's. A lit lamp face with red at 250 or more and red over blue in light of at least 2.3. The recovering lamp faces of `t-recovering` at no more than 0.75 of the lit ones of `t-start` by mean luminance. The first revision's test, a lamp face at three times the sunlit wall, is withdrawn: no amber on this screen can meet it.

### R4. Bloom

**Seen.** Figures 25, 29, 30 and 31. The glare a camera or an eye adds round a light much brighter than its surround. *Revised after the lead's draw:* it is the only way the level of a lamp can show while its face stays amber. With lamps at three times and the hue kept, the pixels within 3 px of a lit lamp gain 16% in luminance and those beside a recovering lamp gain nothing, because a quarter share is under 1.0: a lit lamp has a halo, a recovering one has none, an unlit one is a dark lens. It is a soft gain and not a large one: 2.5% of the first screen's station pixels by 16 levels against 1.6% without it, 6.5% against 4.1% on the Dock. Alone, with today's emission, it moves no pixel of the first screen by 16 levels. In the film it shows on the engine only: an orange rim round the white core in shot 5, 3.8% of the frame's station pixels (9.5% by 4). The rim is orange because a 2,700 K face is orange where it is not clipped; the white is the clip.

**Do.** Light above 1.0, clamped at 16 so the hot face does not flood the frame, blurred and added back before the interface is drawn, never over it. With it, the lamp face's level goes to three times, and the curve moves from the lit shader to the pass that adds the bloom. It is the one term here that needs a new target: light above 1.0 cannot be kept in the 8-bit one. A 16-bit float colour target is 66.6 MiB more than R1 alone on the tablet's frame (199.9 MiB against 133.3), or 33.3 MiB more at one sample, and the blur is six to eight small passes.

**The halo is tight.** Measured by the lead on the Dock frame at three times with the hue kept: of the sky pixels the bloom moves by 4 levels, 93% are within 8 px of the station and all are within 16 px; none moves by 16 levels beyond 8 px. At the seat's four times it is 84% within 8 px and all within 32 px. The sky stays black.

**Owner.** Whether a camera's glare belongs in a look built on right physics (D193). The lead's reading: it does, as the star's own corona does, and it is not the plume D327 forbids, because it sits on the light and does not trail from it. If the answer is no, R3 stands without it, the lamps keep their level, and a lamp's contrast is H5's alone to give.

**Test.** No pixel of sky more than 16 px from the station moves by 4 levels. The pixels within 3 px of a lit lamp gain at least 10% in luminance over the same frame without bloom; those beside a recovering lamp gain under 2%. The interface's lines are identical with and without.

### R5. A highlight for glass and bare metal

*Replaces "Not signed: a specular term" in H2.* **Seen.** Figures 26 and 27. Prototyped three ways, each with the star's lobe and a reflection of the ice below.

- **The files' own factors must not be read as they are.** `hull` at 0.22 metal and 0.36 roughness and `truss` at 0.79 metal darken the sunlit hull by 17% (0.282 to 0.233 in light) and the frames by 60%, and move 35.8% of the first screen by 16 levels. They were written for the Blender review pictures, not for this game.
- **Paint takes no highlight worth having.** With `hull` as a rough dielectric (roughness 0.55) the lobe adds 0.16 at the mirror angle to a diffuse of 0.65, and in shot 2 the hero's hull moves by 16 levels on 0.15% of its pixels. A hull of flat faces rarely meets the mirror angle, and when it does a whole face lights at once.
- **Full metal is black.** With one star and the ice to reflect and nothing else, `truss` at metal 1 falls from 0.148 to 0.038 in light: the bell, the collars and every boom become silhouettes. At a quarter metal and roughness 0.45 the frames keep their form and darken by about 12%.

- **Flat frames flash.** Under full metal, 443 of the Dock frame's 27,111 `truss` pixels reach the screen's white: one family of lattice struts and one trim strip as white lines beside black neighbours ([`Sheet-6-full-dock-close-truss-3x.png`](Evidence/Agent5/Renderer/Sheet-6-full-dock-close-truss-3x.png)). At a quarter metal none does, in any frame.
- **Glass is the unknown.** At roughness 0.08 the seat computes a lobe of 363 inside 3.5 degrees of turn. No glass face meets it in the stills. On a flat pane it can only be a flash and nothing between.

What a highlight buys on this set is small and local: a band on a hoop or a ring (figure 28), a lift of the dark panels from the ice below (0.025 to 0.034 in light), a glint on glass where the angle is met, which none of the six stills caught.

**The lead's call.** An option, after R1 to R3, judged in motion on a device, within these bounds: no metal above 0.25; `hull` and `accent` at roughness 0.45 to 0.55 with no metal; `glass` starting at 0.08 and raised until a pane does not flash in a turn; the factors written again in the files so that Blender and the game agree (R8). `truss` then does two jobs that pull apart, as the seat notes: the lattice must keep its value to be counted, and the bell and the docking ring are the parts that could be metal. More metal than a quarter means a material of its own for those two, which is a change to the palette and the owner's. Two things were not tested and are the reason not to dismiss it. The lamps' own lights, which the preview does not draw, sit a few metres from the hulls they light. And a turn: stills cannot show whether flat faces flash. If R5 is taken, the round forms the film holds on need their 64 sides and smooth normals (B1), because a highlight shows the facets that matte shading hides.

**Test.** On a device, the home base in a slow drag: no face goes from dark to white in one frame. The bell's ring shows one unbroken band in shot 5.

### R6. The ice fill hidden by the station

*Supersedes O9.* **Seen.** The fill from the ice reaches every face that looks down, buried or not. The prototype read five depth maps from below, as the star's map is read. It darkens undersides near joints: 4.8% of the first screen by 16 levels and 2.8% of the Dock in play. In shot 5, which looks into the bell, 14.2% of the station's pixels see under 5% of the ice: D327's dark bell. At native size in play the lead could not tell the frame from the baseline without the difference picture. It has a cost in the film: the last shot is lit by the fill alone, and there the term takes the hull from 0.074 to 0.042 in light (the seat's figure, from the layers; no frame of it is filed). The film's darkest shot gets darker by four tenths. In the closest shots the map's edges also show: one texel of a 1,024 px map is seven pixels across.

**The lead's call.** An option, and only together with R5: R5's reflection of the ice would otherwise glow inside cavities. One map from straight down is enough to ship, and it does not change in a drag, because the turn's axis is straight down. The seat points to a cheaper route still, the share worked out for each vertex when the assembly changes, with no read in the pixel ([technical report](TechnicalReport.md), section 9.2). Either way the film's last shot is looked at first, and the ship in the arrival may have to be left out of it. It does nothing for the black shadow side (O8), which a device must show first.

### R7. Plating drawn by the shader

*The owner's question about texture, tested.* **Seen.** Figures 26 and 28. The prototype laid 2.4 x 1.2 m plates in a brick course on `hull`, in each part's own space, with a 0.03 m groove and each plate's value varied within 5%, fading out with distance.

- **In play it is nothing:** 0.04% of the first screen's station pixels by 16 levels and 0.07% of the Dock's. The grooves are gone before any play distance, and a 5% step between plates is under what the eye takes from a shaded face.
- **In the film it shows:** 1.8% of the hero's pixels by 16 levels and 10.7% by 4, a grid that gives the blank loft a scale. But it is an even grid on every face, where the brief asks for detail gathered and half of each face quiet; its seams ignore the real joints and lie across the panel lines the base colour image already paints, so the two would have to be reconciled; and on a round form the projection cuts across the curve, so that on the lock's drum the courses run as planes through a cylinder.

**The lead's call.** Not for the set, and not as prototyped. The film's three assets keep the hand unwrap of B2 and B3, with seams on real joints. What the test adds is a measurement for H4: plating at this scale cannot be seen in play by any route, so it is spent only where the film looks. A projection that follows a part's axis would cure the drum. It is the one version worth a second look, after the benchmarks.

### R8. The mirror, the factors and the record

- Each term lands in the game's shader and in `Tools/ScreenPreview/Render.py` in one change. The review's prototypes are a scratch copy of that file with switches ([`Evidence/Agent5/Renderer/Render-look.diff`](Evidence/Agent5/Renderer/Render-look.diff)): a starting point, not the mirror.
- If R5 is taken, the two factors of each material are written again in all 27 files, read by the loader, and used by `Tools/StationModels/Render.py`, so that the Blender pictures and the game show one look (O2).
- ADR-072 is still a draft, so the look is not a recorded decision today. The track ends with it accepted: what is lit by what, the curve, the lamps' level. ADR-078, 079 and 080 are amended only where R5 to R7 are taken; ADR-073 only if the owner changes what the hot face may do.
- One more check for O1: the three light states differ by a stated share of lamp luminance.

Nothing in the track touches the save, the deterministic core or the wire.

## 1. Release blockers

An item is here if a player meets it in the first session or in the film and it reads as unfinished or wrong, or if without it nothing can be approved at all.

| # | Item | Scope | Who | Effort | Vertices | Frame | Owner |
|---|---|---|---|---|---:|---|---|
| B1 | The engine of the seat's ship: bell, throat, hot face | Model: `SeatShip`, `Exhaust` | B, E | M | +1,900 to +3,700 | none; one spot light if the wall is lit | May the hot face light the bell's wall (reopens D327: "Nothing else is drawn") |
| B2 | The seat's ship at film distance: hull, scale cues, lamps | Model: `SeatShip` | B, M | L | +950 to +1,250 | none | The hull's form: reopens the part's description |
| B3 | Command's lock face, the film's last image | Model: `CommandCore`, `CommandCap` | B, M | M | +2,650, less 1,300 to 1,800 once the part's buried faces go | one light (the cap's beacon) | - |
| B4 | Thin members: the kit's thickness floor (four samples are R1) | Shared: the kit | B | M for the rule | fewer | none | With R1 |
| B5 | A lamp that is off must look off | Shared: one shader line | E | S | 0 | none | - |
| B6 | The empty site: rebuild the `Collar` | Model: `Collar`; one constant | B, E | M | -1,800 to -1,950 a file | less, three to ten times a station | The new form against the part's description; the reach constant |
| B7 | The build scaffold | Model: `BuildFrame`; view code | B, E | M | -300 | none; up to ten more draws while something builds, only if tiled | - |
| B8 | Berths: hulls must not pass through hulls | Shared: view code | E | S to M | 0 | none | Only if the berth is simulation state |
| B9 | Native captures and device figures | Evidence | E, owner | S each | - | - | The run itself |

### B1. The engine of the seat's ship

**Seen.** Figures 3 and 5. The film holds on the bell for about 24 s. Every ring has 16 sides (counted from the file by the lead); the rim's straight runs are 122 px and its corners stand 6.0 px off a circle on the tablet, 2.8 on the phone, 7.1 on the desktop. The throat is a flat plate; the hot face is one colour across 216 px and lights nothing; the tank caps beside it have 12 sides. Findings A1-01, A1-02, A2-01, A4-01, A4-02, A4-03, A5-01, A6-01, A6-11: five seats, each on its own evidence, and four exchanges of the challenge round.

**Do.**
1. Bell and bell ring re-lathed at **64 sides** on the present profile (throat r 0.756 m at z 12.095, exit inner r 1.686 m at z 15.0). Three seats measured the same thing: 48 sides leave 0.6 to 0.8 px of error and straight runs of 37 px, which clears a one-pixel rule; 64 leave 0.34 px and 28 px, which clears the art director's half-pixel rule, for 304 vertices more on a part that is drawn once. The lead takes 64 for the one round form the film holds on. Lip from 0.26 m to 0.08 m; three hoops 0.08 m proud.
2. A real chamber behind the throat: the core's face at the back of a barrel at least 0.6 m deep, in `panel`, with a flat `panel` back plate in place of today's `truss` plate, which is a sunlit (152, 145, 135) in shot 5. The lip then hides part of the face off axis: at 12 degrees it slides 19 px across the face on the tablet. **The lead keeps the throat's radius at 0.756 m.** The technical and material seats both signed a throat narrowed to about 0.45 m. By the lead's arithmetic that takes the bell's area ratio from 4.97 to about 14, cuts the hot face to 37% of its area, and shrinks the point of light that marks the ship in shot 6 by 40%. It would reopen ADR-073's measured figures for a depth cue that a barrel of today's radius gives as well: the 19 px crescent comes from the barrel's depth, not from the throat's width. If the owner prefers the narrower throat, ADR-073 is re-derived in the same change.
3. The bell's inner wall in `panel`: 252 of the bell's 316 triangles are `truss` today, which binds no image on this part. The prototypes add a reason: a dark wall is what D327's "dark bell" asks for, and it is the material that gives it, not a metal (R5: `truss` as full metal turns the whole bell to a black hole with no form). A polar unwrap in four gores onto the ribbed tile at 128 texels a metre or more, not a box projection, which would lay the ribs as planes cut through a cone.
4. Tank caps at **32 sides**.
5. `Exhaust.glb` regenerated by `Tools/StationModels/MakeExhaust.py` at the bell's side count (line 70 holds `cos(pi / 16)` and must follow it). The disc takes the barrel's side count and its phase: today a 32-sided disc in a 16-sided throat leaves a gap of 0.3 to 2.4 px round the hot face. The generator puts the disc at the wall's narrowest point and would plug the new chamber: it must find the back plate. The figures copied into `GameApp/Arrival.h`, and `THROAT_IN_BELL_METERS` with its 17.8 degree note in `GameApp/Arrival.cpp:66-71`, change in the same commit. The bell's exit plane does not move: its 0.451 m clearance from the lock's face is a tested closed form.
6. If the owner agrees: one spot light at the throat that follows the core's temperature and lights the bell's inner wall. It is one 256 px face beside the 24 the ship already remakes each frame. A cheaper half-measure from the material seat: an emission tile on the barrel's wall, which follows the same lamp share as the core with no shader change and no light. It makes the barrel glow and lights nothing beyond it. *Revised:* R4's bloom is a third route. In the prototype it lays an orange rim from the core onto the wall beside it (figure 29) for no light and no geometry. It reaches a few pixels, where a light reaches down the wall: draw shot 8 both ways before choosing, and the two can stand together.
7. Optional: a radial term in the glow shader, so the rim of the face runs cooler than its middle. It shows only while the core is under about 1,800 K, the first 11 s of heating and the cooling. No shader change is needed for the rest.
8. Second pass, after the shots are redrawn: a thrust frame of six struts in three V pairs, a manifold and feed lines in place of the blank stern blocks, no member under 0.3 m.

**Not signed.**
- Structure inside the face at full power. The technical seat measured that the face is 5,226 times over the clip at 2,700 K, so no added geometry and no temperature term can show there; only a lower exposure can, and ADR-073 asks for white-hot. The lead leaves the face white and puts the structure round it: the lip, the barrel and the lit wall. *Revised:* R3's curve does not change this. 5,226 times over is white under any curve; what the curve and R4 add is the orange rim where the face's light falls off.
- Dark gaps between fuel elements, as 37 lit hexagons with glow behind them (the technical seat). The material seat withdrew the same idea: in a hot cavity the gaps glow as the faces do. The gaps would also be 28% of a face that is 1 to 10 px across in shot 6.
- A glare quad round the throat: it draws the plume the science forbids. *Revised:* R4's bloom is not this. A quad is drawn geometry of a chosen size; bloom is the frame's own light spread by a few pixels, and it is the owner's decision under R4.

**Test.** [`Evidence/Agent4/Bell.py`](Evidence/Agent4/Bell.py) reports at most 0.5 px for every ring of the bell at the shot's 189 px a metre. In a redrawn `t-arrival-05-bell-072` no straight run on the rim is longer than 40 px. From shot 5's camera the lip covers part of the face. With step 6, the wall's brightest pixel rises and falls with the core between 109 and 114 s of shot 8. `Check.py` passes with `Exhaust.glb` matching the new bell, and the throat in shot 6 is the size ADR-073 gives.

### B2. The seat's ship at film distance

**Seen.** Figure 2. At 900 px the hero is a loft of flat faces: 2,812 vertices, 92.9% of its `hull` area on one blank texel, a 9.25 m canopy that tells the eye the ship is a quarter of its size, lamps as cream boxes, accent on 16.3% of it. At home, at 23 px, the spacecraft seat's blind rows read it as "a spindle, nearly symmetric end to end" and named it by size alone. Findings A1-03, A2-02, A2-06, A4-05, A5-02, A6-01.

**First, the owner's decision on the form.** The art director asked for a blunt stack of vessels in place of the dart. The spacecraft artist challenged that with three block-outs and the two settled on one design ([`Evidence/Agent2/Challenge2-SeatShip-today-A1-signed-blockout.png`](Evidence/Agent2/Challenge2-SeatShip-today-A1-signed-blockout.png) and [the same at 23 and 45 px](Evidence/Agent2/Challenge2-SeatShip-today-A1-signed-at-23px-and-45px.png); Blender block-outs, not game assets): a 3.0 m bow plate with a short sensor boom; a 24-sided crew drum 3.4 m across and 5.0 m long with the ship's one window row; a 2.2 m neck; the present 12-sided body; reveals at the three joints only; the two tanks moved 3.5 m aft and wholly `accent`. Kept: the 30 m length, the hull's box, the centre, the belly, the docking collar, the bell's throat and exit. Its mass sits aft (fore outline 0.50 of the aft; today 0.77), so the nose reads at 23 px.

- This **reopens** the part's description in `Tools/StationModels/README.md`, "slim hull with a canopy", and the renders D336 confirmed. D302 does not forbid a pointed nose or a canopy: it names wings and fins. The case against the dart is style and legibility, not science.
- **The lead's call:** do not choose on argument. Draw both, the signed design and the lesser pass below, as block-outs in the film's shots 2, 5 and 7 and at 23 px on Command's wall, and let the owner choose from the pictures. The bell (B1) waits for none of this.
- The lesser pass, if the dart stays: steps 1 to 6 below on today's outline, about +800 vertices; the faults at 23 px stay.

**Do, on whichever form.**
1. Joints as 0.25 m `panel` reveals, gathered where modules meet, and one service trench carrying the feed lines aft. A step makes no tone under this renderer; a reveal does.
2. Scale cues at their one real size (H4): one 2.4 m hatch, eight thruster blocks, no pane over 1.2 m, in place of evenly spaced insets.
3. Plating where the film looks: a hand re-unwrap at about 16 texels a metre on the hull and 64 on the aft 8 m, seams on real joints, one 2.4 m plate module, half of each primary face left unbroken. An atlas tile cannot repeat by wrap, so every repeat is an edge loop: the technical seat counts about 16% more vertices on this part for a box projection, and a hand unwrap that unfolds bevels with their faces costs less.
4. The flight deck's light kept, whatever shape carries it: at least 400 amber pixels in shot 7 at 96 s and 40 at the phone's hand-over (81 today).
5. Lamps as strips in `panel` housings (H5). Accent reserved (H2) and moved to where it survives at 23 px: the spacecraft seat measures that only the tanks do, at about 9% of the hull.
6. Buried faces removed while the file is open: 656 triangles that are never seen by the material seat's count, 978 mostly buried by the technical seat's (H11).

**Test.** In a redrawn `t-arrival-02-hollin-020` no hull face runs more than 150 px without a reveal or a change of material, and pixels with four identical neighbours fall from 62% to under 25%. `Evidence/Agent5/UvUse.py`: `hull` area under 4 texels a metre on this part under 10%. An unbriefed reader gives the ship's nose from a 23 px crop.

### B3. Command's lock face

**Seen.** Figures 1 and 6. In play the Command is the best thing in the set. In shot 8, at about 86 px a metre, the lock is a plain drum with two hoops whose facets are 3 px tall, on a wall of one value; one window tile measures 6.19 x 4.18 m and 25.84 x 3.30 m on the same part; "AIR LOCK" is upside-down, though the door is in no frame of the film. Findings A1-08, A3-03, A3-05, A4-03, A4-05, A1-15.

**Do.** One scope, on the lock and its one face, not on all six.
1. The drum gets a 0.4 m door collar, four latch housings, two guide-lamp strips in `panel` housings and one umbilical arm; the struts become brackets faired into the hull. Rim rings at 64 sides and hoops at 48.
2. The face gets a 0.25 m `panel` reveal at each deck line and one row of the 2.4 m hatch tile.
3. The door re-cut to the 3.0 m air-lock tile, lettering upright: V mirrored on 64 triangles, here, on `DockArm` and on the `Freighter`'s two doors. The technical seat found eleven more lettered tiles mirrored by winding on faces that look up or down; nobody saw those by eye.
4. On the other five faces UV work only: the metric of H4, the seam tile at 6.0 m, the window strip shifted on three of them.
5. `CommandCap`: the centre disc at 32 sides with the hatch tile, three masts of 0.5 m, one beacon in a housing on the tallest.

**Test.** Redrawn `t-arrival-08-upbell-109` and `p-arrival-08-upbell-112`: at least three tonal zones on the lock face, no unbroken run over 200 px, a door frame and latches that can be pointed at, no facet over a pixel on rim or hoop. `Shoot3D.py --part CommandCore --az 0 --el 0 --mode albedo --width 9 --target=0,15,36` reads "AIR LOCK" upright.

### B4. Thin members at one sample a pixel

**Seen.** Figures 11 and 18. In a 1.93 degree turn 39% of the Shipyard's lit pixels change. Four samples change 26% of the start station's pixels and 48% of its `truss` pixels, and close every lattice, boom and coil into a line. Findings A3-13, A5-04, A6-09; Software preview at the game's own sample count, so probably right, and unconfirmed on a device.

**Do.**
1. *Revised.* Four samples a pixel are now R1 of the renderer track, with their cost counted and R2 beside them.
2. A thickness floor for the kit: nothing under 0.25 m; a member that carries a count (boom, arm, rail, mast, coil) at least **0.7 m**, which is the floor to plan on now that R1 is a planned item. 1.4 m is the fall-back, only if the tablet cannot hold four samples or two. Merge the thinner ones into fewer, thicker members: the vertex count falls.
3. The parts it bites: `ShipyardBay` (H13), `LabBoom`, `ArrayMast`, `ArrayTip`, `CommandCap`'s whips, `ShieldCoil` (H8), `SurveyShip`'s struts (H10).

**Test.** The `p-motion-turn` pair on a device capture: the lattice's share of changed pixels is no more than twice Command's; no ring or diagonal shows a gap; the frame time holds at the owner's figure.

### B5. A lamp that is off must look off

**Seen.** Figures 13 and 15. A dark station shows 1,221 lamp-coloured pixels where a lit one shows 1,797; a recovering lamp in sun is brighter than a lit one; the wreck, which the design says shows no light of its own, carries 8 to 15 amber pixels. The design tells state by light (D207, D284), and the three states differ in 2.5% of a station's pixels. Findings A5-07, A6-02; confirmed by seats 1, 2 and 5 in the challenge round and by the lead in `MeshPS.hlsl`.

**Do.** In `NeuronClient/Shader/MeshPS.hlsl` at line 357, for the lamp material, `base = lerp(panel, lamp, g_lamp)`; the same line in `Tools/ScreenPreview/Render.py`. A lit lamp is unchanged; an unlit one becomes a dark lens. *Revised:* this is step 3 of R3. It does not wait for R3: it is one line and lands first. The asset fall-back of the first version, lamp faces mapped to a dark texel on all 16 parts, is no longer needed.

**Test.** Lamp-coloured pixels on `t-founding-dark` and on the three wreck frames: 0. `t-start` within 5% of today's count.

### B6. The empty site

**Seen.** Figures 1 and 17. Three identical cages, 72 identical blocks, are half of the first station and the busiest thing in the first frame; a Collar takes 14.3% accent, eight times Command's, to say "nothing built here"; half of each collar's pixels on the phone are edges. A planned site is meant to light up and the part has no lamp face. Findings A1-04, A3-06, A1-12, A6-08. Two seats ask for a rebuild; nobody defended the cage. The technical seat counted it: six `truss` posts and six `hull` sleeves, 12 uprights at 30 degrees, 24 `panel` blocks each under an identical `accent` cap.

**Do.** One design, signed by the art director and the station artist: two 12-sided plates of r 7.0 m with a 0.4 m `panel` reveal, `Top` kept at 14 m; a 12-sided spine of r 6.0 m; six plain `hull` stub arms of 1.2 m to r 12 m, each ending in a `panel` cap with one recessed `lamp` strip; one accent band; no ring, no wires, no `truss`. 900 to 1,100 vertices where today's part has 2,886.

**The lesser option, not taken.** The technical seat would keep the six posts with their 12 node blocks and remove the six sleeved uprights: 936 vertices fewer. It halves the noise and keeps what is wrong: a cage that stands for nothing, with no lamp on a part that must light up.

**The lead's call on the reach.** Arms to r 12 m, with `COLLAR_GIRTH` in `GameApp/BaseStation.cpp:67` changed from {16, 23} to about {12, 14} and the README's table with it, once the engineer has traced how picking uses that constant. Arms to r 16 m need no code and read as a ladder (`Evidence/Agent3/C04-MockSocket-r16-start-clay.png`, Blender).

**Owner.** `Tools/StationModels/README.md` describes the part as "a thin spine in an open ring of struts". The new form keeps the spine and drops the ring.

**Test.** Black silhouettes of `Collar`, `BuildFrame` and `ShipyardBay` at 60 px are told apart without labels. `Evidence/Agent1/EdgeDensity.py` on redrawn `t-start` and `p-start`: each collar's edge share is at most Command's. A planned collar shows its six strips lit.

### B7. The build scaffold

**Seen.** Figure 10. Building is the game's most frequent event. The frame and the module inside it are one tangle of the same grey members. Measured by the technical seat in the challenge round, with the frame stretched as the game stretches it: it passes through its own module at 16 of 32 family levels (Habitat 1, 3, 5, 6; Command 1, 2, 4, 5; Dock 1, 3, 5; Lab 2, 3; every Shipyard level); its ring stands 26.5 to 36 m out and radiators, arms and booms reach 38 to 55 m; one mesh is stretched 0.60 to 6.8 times. It has no lamp, so nothing says work is going on. Findings A3-01, A4-14, A6-08, A1-12.

**Do.**
1. Asset: delete the ring beam and X brace on the four faces that lie on the X and Z axes, leaving 26 m gates. That alone still leaves nine levels crossed, so the mid-height ring with its arms goes too (896 triangles), and the four flats that remain stand at least 33.5 m out, to clear the Shipyard's corner blocks. The file falls from 3,136 triangles to 2,176 at most.
2. Plain nodes with no accent band, so that a stretched post is only a longer post; posts kept at 1.2 m and diagonals at 0.7 m; four work-lamp strips in housings.
3. Engine: place the frame's instance with its lamp share at 1 while the build runs (`GameApp/BaseStation.cpp:680-690`). Emissive faces add no light and no shadow map.
4. Engine, can follow, and only if a stretched frame still reads wrong: draw copies of a 12 m frame, which holds the stretch within 0.83 to 1.11 for every height the code can ask for. It is up to 11 draws and about 18,800 triangles for the tallest build where one stretched frame is 3,136: cheaper a tile and dearer a frame.

**Not signed.** Moving the frame to `accent` (A6-08): accent is the seat's livery, and state is told by light.

**Test.** The technical seat's crossing count (`Evidence/Agent4/Challenge.py frame`) reports no module triangle crossed at any of the 32 family levels. On the phone's `base-building` frame the frame's corners are the brightest pixels of the section. With step 4, no `BuildFrame` row in a draw list has a height scale outside 0.8 to 1.25.

### B8. Berths

**Seen.** Figure 4. Arms on one side are 24 m apart and the Settler is 35.4 m across. On a full Dock it crosses a Survey ship 326 times, a Guard 375 to 705, the Trader 684 to 1,587 and another Settler 2,080, edge against triangle; only a Freighter is clear. The Trader at Command's face dissolves into the station. Findings A6-03, A2-09; both seats signed one rule.

**Do.** A berth rule in the view. A Settler takes an arm only where the same-side arms next to it are empty or hold a Freighter, and waits on the line when none is. A Trader never sits beside a Settler; the visiting Trader goes to the first free place on the line that passes the pair test, and to Command's face only when there is no Dock. No model changes.

**Owner.** If which arm a ship takes is simulation state and not view state, the rule touches the save and is a design decision. *Answered on 18 December 2026: view state.* The simulation holds berth counts only (`BerthsOf`, `BerthsUsed`, D97); the arm is chosen in the view by `PlaceShips` (`GameApp/BaseStation.h:202`). The rule is view code.

**Test.** The performance seat's overlap script over `review-full` and over every pair: 0 crossings.

### B9. Native captures and device figures

Nothing in this review is a device capture, so every verdict in it is provisional and no asset could be approved even if its score allowed. The nine checks are in the [technical report](TechnicalReport.md), section 7. The ones that gate other items: check 2 (four samples, B4), check 9 (the look: lamp pools, the shadow side, the three light states, the Shield at rest, the film at 33, 72, 95, 105 and 112 s), checks 3 to 5 (what moving lights cost, H15).

## 2. High-impact work

| # | Item | Scope | Who | Effort | Vertices | Frame | Owner |
|---|---|---|---|---|---:|---|---|
| H1 | Radiators that do not read as solar arrays | Shared: 18 ship radiators, ten station boards | B, M | M | +1,900 to +2,300 | none | Pale: reopens the README's `panel` for radiators |
| H2 | Two palette moves: `truss` darker; `accent` moved, then strengthened | Shared: one value in each file | M | S | 0 | none | Accent reserved for the seat's own property |
| H3 | One socket for the spine | Shared: eight parts | B | M | +450 | none | - |
| H4 | One metric for the decal sheet, and one re-unwrap | Shared: 25 files | M, B | L | +500 to +1,000 | none | - |
| H5 | Lamps in housings | Shared: 16 parts, five first | B | M | +500 to +800 | none | - |
| H6 | The seat's ship at home | Interface; `SeatShip` | E, M | S | 0 | none | With H2 |
| H7 | The raiders | View constant; `Raider` | E, M | S | 0 | 24 fewer moving lights | Reopens ADR-047's 3,000 m |
| H8 | The Shield: its count, its strike, its level | `ShieldCoil`; constants | B, E | M | about -500 | none | Reopens D310 |
| H9 | A level is a count on the phone | Shared: points and members | B | S to M | small | none | - |
| H10 | The hull family: which end is the bow, who is who | Model: `Settler`, `Freighter`, `Trader`, `SurveyShip`, `GuardShip` | B | M | +500 | none | Ten containers or twelve |
| H11 | Remove buried faces | Shared: 25 files | B | M to L | fewer | less, in every pass | - |
| H12 | The film's light on the hero | Renderer set-up; `SeatShip` lights | E | S | 0 | none | After check 9 |
| H13 | The Shipyard as a frame, not sticks | Model: `ShipyardBay` | B | M | about 0 | none | - |
| H14 | The phone's Dock shot | View code | E | S | 0 | none | - |
| H15 | Lamp lights where they can be seen | Files' lights | B, E | S | 0 | up to 60 fewer lights, 360 fewer faces | Reopens "two lights a level" where it cuts |
| H16 | Lit glass on the hulls | Shader line, or material assignment | E or M | S | 0 | none | - |

**H1. Radiators.** Seen: figures 1 and 2. Dark, cell-gridded rectangles opposed on a mast are the picture of a solar array wherever a panel is more than about 20 px: both ship shots of the film and the Keel on the first screen. D302 took solar arrays out of the design; findings A1-05, A2-04, confirmed by seats 3 and 6, who called it a release matter and not taste. After two exchanges the seats hold one rule for form and still differ on colour.

- *Form, signed by seats 1, 2 and 3.* The unit is a slat: about 5 m of board, 0.25 m thick, 0.5 m from the next. A radiator is a count of slats: one on the seat's ship, the Guard and the Raider, four on the Settler, six on a Keel board. Today's mid-spar moves to the board's forward edge and becomes the manifold (0.6 m on the station, 0.35 m on ships); the root block becomes the feed elbow. The fin tile is re-mapped as lengthwise tubes at 5 m a tile, with no cross lines.
- *Colour, not agreed.* Seat 1: dark slats, as the README has it. Seats 2 and 6: pale. A 0.5 m gap is 0.39 px on the phone at home, so only tone can stop the solar read there, and on three hulls the radiator is a single slat with no gap at all.
- **The lead's call:** the form on every board; and pale slats, in `hull`, on the measurements of seats 2 and 6. `Tools/StationModels/README.md` gives `panel` to radiators, so the colour is the owner's decision and reopens that line. Before it is put to the owner: draw the Keel and the seat's ship both ways and ask an unbriefed reader "solar panel or radiator?".

Vertices: Keel +800 to +1,200; Core, Deck and Habitat +700; Settler about +300; the seat's ship about +60. The tile's repaint re-exports all 25 textured files once. Test: a majority says radiator; each station board shows at least five slats and a manifold in a redrawn `t-start`.

**H2. Palette.** Seen: figure 19. `truss` and `accent` share one luminance and `hull` and `truss` are too close: four of the seven materials read as one surface. Findings A5-06, A1-13, A1-09, A2-10. Do: `truss` from (0.352, 0.353, 0.35) to (0.24, 0.245, 0.25), signed by seats 1 and 5: the middle value between hull and panel. Accent in this order: first move it (2 to 5% on the seat's own parts, 3% at most on a Collar, none on the Trader or the Raider, whose faces become `panel` or `truss`; the VZ plate off the Trader), then choose the blue by drawing both candidates, (0.10, 0.34, 0.64) and (0.16, 0.42, 0.66), by the method of the material seat's frame RC09. A stronger blue before the move puts 51% of it on the three Collars. *Revised:* the first version did not sign a specular term, on a sketch that changed 0.5% of pixels. It has now been prototyped in full (R5): paint takes no highlight worth having and full metal goes black. So the `truss` move stays and matters more: it does in value what a metal does in the prototype, without losing the form. If R5 is taken with its quarter metal, `truss` darkens by about 12% more: judge the two together on frame RC09's method. Test: `Evidence/Agent5/PaletteSeparation.py` ladder; accent shares inside the bands in `Evidence/Metrics/Topology.csv`.

**H3. One socket.** Seen: flanges of 6, 8, 12, 16 and 24 sides meet face to face down the spine, three times on the first screen. Findings A1-14, A3-07, A4-04. Do: one 12-sided socket of r 7.00 m with its first vertex at -180 degrees and a reveal ring on each part's foot. To change: the Keel's head (24 to 12), `CommandCap`'s head (16 to 12), the Collar (B6), the flanges of `DockHub` and `LabCore` turned 15 degrees. Kept: Command's own hexagon joints, the Shipyard's frame joint, the Array's 4.0 m plate. Test: `Evidence/Agent4/SpineJoints.py` finds one profile and one phase at every foot and `Top`.

**H4. One metric and one re-unwrap.** Seen: figure 14. The sheet's tiles are laid at any size, so nothing on a hull says how large it is: one tile is 1.34 x 3.57 m on `ArrayTip` and 10.07 x 4.09 m on `CommandCore`, and a window pane with its frame is 1.08 m wide on `DockHub` and 5.50 m on `CommandCore` (the technical seat's measurements in the challenge round, which correct the station seat's means); 76.7% of all `hull` area sits on one blank texel at 1.76 texels a metre; texel density is highest where no camera goes. Findings A1-07, A3-04, A4-05, A5-02, A1-13. Do: one table, set an axis at a time and held within 15% on both, so that a tile is never stretched: windows 6.0 x 2.0 m, hatch 2.4 m, air lock 3.0 m, label plate 2.4 x 1.2 m, grille 3.0 m, seam and access lines 6.0 m, radiator fins 5 m. Plating is tertiary detail and goes only where the film looks: the seat's ship, Command's lock face, `CommandCap` (B2, B3). Elsewhere a face stays plain; nothing in play needs more than about 25 texels a metre. No new image, no more memory. Plating the whole set by box projection was priced in the challenge round and is not proposed: it adds 19,964 vertices and fits only after the buried faces go. *Revised:* the open renderer offered the same plating for no vertices, drawn by the shader, and the prototype measured it (R7): 0.04% of the first screen's pixels and 0.07% of the Dock's move by 16 levels. Plating at this scale cannot be seen in play by any route, so the rule stands as written. Each of the 25 lit files embeds its own copy of the shared images, so tile 0 stays flat art: noise painted into it is paid for 25 times in the download. Test: `Evidence/Agent4/Uv.py`: decal stretch at most 1.25 and tile spans within 15% on every part.

**H5. Lamps in housings.** Seen: a lit lamp stands 1.2 to 1 against a sunlit hull: a cream box on a cream wall; Command's band, where a lit window stands 5.4 to 1, shows the cure. Findings A1-06, A3-12. Do: a lamp face is a strip or ring 0.5 to 0.8 m wide (at least 1.5 m long where it must read at rest), set 0.2 m deep in a `panel` housing whose rim is at least as wide as the lamp; no free-standing lamp solid. First `DockArm`, `LabBoom`, `ShipyardBay`, `ArrayMast`, `DepotTank`; each other part when it is next opened. After B5. *Revised twice.* The first revision said R3 gives a lit lamp three times the wall by its own level, so that the housing was no longer the cure for contrast and no part need be opened for it. The lead's own draw shows that is wrong: with the amber kept, no level moves a lamp's face by more than 14 levels of 255, because the face is at the screen's ceiling already. A lamp's contrast against its wall is the surround's to give, which is this item, and the halo's (R4). H5 stands as first written, five parts first. Test: in a redrawn `d-dock-close` every lamp is at least five times the median of the 8 px ring round it.

**H6. The seat's ship at home.** Seen: figures 4 and 7. Its nose is 141 of 255 against 139 round it on the phone. Findings A2-03, A6-05, A2-10. Do, in the order that reaches the phone: move the callout's anchor off the ship's tail and mark the seat's ship on the callout layer; then a solid `accent` nose tip (the first 5 m) with a 1 m `panel` band behind it, which shows only if accent is reserved (H2). No stand-off from the lock: it moves the ship 2 px on the phone and costs the film's staging. No cut to the ship's lamps or glass before a device frame shows what its four lights add. Test: on `review-full`, phone, at least 12 pixels inside the ship's box are nearer the lit accent than the lit hull.

**H7. The raiders.** Seen: figures 8 and 20. Three hulls of 50 m at 3,000 m, nose-on: 21 x 11 px on the phone. They are not dark (32 to 42 pixels each over 82 of 255); they have no shape. Findings A2-05, A6-06, A1-09. Do: the distance is the owner's and reopens ADR-047 (`RAIDER_STANDOFF_METERS`). **The lead recommends 700 to 800 m, nose-on**: about 51 x 36 px on the phone, a mask of two pods and four prongs that no friendly resembles. The three heights must be reset with it, because nearer raiders drop into the station's part of the phone screen. If the distance stays, an interface mark for each raider. Either way, signed by seats 1 and 2: no light of its own, as the wreck has none: lamp faces and canopy glass to `panel`, accent and CAUTION stencil off, lamp lights from 8 to 0 a ship, which takes 24 moving lights and 144 shadow faces out of a siege. And three star-lit pale faces, the two nacelle caps and the pod's front, under 5% of the hull: at 22 px today's raider and an all-dark one are the same grey fleck (brightest pixel 123 and 124 of 255), and with the pale faces it is three dots (163). Whether a hostile may carry a pale mark is the owner's. The seats differ on turning the raiders 35 degrees: its author withdrew it after drawing it; the performance seat measures that it lengthens the hull on screen. Test: `base-siege` on the phone: each raider's box at least 50 px.

**H8. The Shield.** Seen: figure 16. At rest the glow adds 2 levels of 255 inside the shell and 5 to 6 at the limb, as ADR-072 says it should: "almost invisible at rest" is the design (D305, D310). So the Shield's presence and its level rest on the coils, and those are two 0.54 m tubes 250 m across: broken hairlines, dimmer than the callout lines. A strike clips to a flat teal spot that is gone in 0.4 s. Findings A1-10, A3-09, A4-10, A5-09, A5-10, A6-07. Do: (1) the coil as one flat winding 2.0 m thick and 4.0 m tall with 12 housings, in `truss` with one accent band a housing, no lamp: 1.4 px on the phone, about 500 vertices fewer. (2) The strike: peak 0.8 so nothing clips, the spot from 8 m to about 20 m, a slower fade, the far wall at 35%. (3) The resting level only if the owner reopens D310: two seats settled on 2.5 to 3 times today's (limb about +13 to +16 levels); at 7 times it is a bubble. Not settled: spokes from the coil to a hub (seat 1) or none (seat 3: every coil plane is crossed by a module). *Revised:* with four samples (R1) today's 0.54 m coils draw as unbroken rings in the preview (figure 24): a mean of 40 of 255 against a sky of 11 on the coils' own pixels, measured by the lead, faint and countable. A highlight (R5) does not help them: at one sample they stay dashes. So item (1) becomes the fall-back for a tablet that cannot hold four samples, and D310 need not be reopened if a device frame confirms the preview. Items (2) and (3) are unchanged. Owner: D310 asks for thinner, dark, unlit coils; item (1) reopens it. Test: on `p-full-shield` every coil is an unbroken ring at least three times the sky's luminance; no pixel of a strike frame at 250 or more.

**H9. A level is a count on the phone.** Seen: on the phone's full station the station seat could read the level of three families of eight. Finding A3-02. Do: `DepotTier`'s `Top` turn from 60 to 0 degrees, so the tanks stand in two columns; `LabBoom` sockets from 6.5 and 17.5 m to 4 and 20 m; the Shipyard by H13; the Shield by H8; the Dock after a phone frame of a full Dock with no ships. Test: an observer given the phone crop names the level of at least six families of eight.

**H10. The hull family.** Seen: figure 9. Identity is sound; direction is not. The Settler's and the Freighter's ends mirror each other (0.80 and 0.86 to 0.95 on the performance seat's mirror test; the Guard's ends 0.36); cold, the spacecraft seat swapped Freighter and Trader. Findings A2-07, A2-08, A2-09, A2-12, A4-09. Do: `Settler`: nose plate from 20.7 to 31 m, thrust plate from a 23.4 m disc to a 17 m frame, bell pitch from 8.04 to 8.7 m so the four bells no longer cut into each other. `Freighter`: remove the aft pair of containers, which is the change that reaches the player (mirror figure 0.86 to 0.77 from the side, 0.48 to 0.29 from above); a drum cab with three window rows in place of the van's face. `Trader`: its own stern, and `panel` on the middle sphere if accent leaves it, so the light, dark, light beads stay. `SurveyShip`: struts from 0.16 to 0.45 m. `GuardShip`: the wedge stays, cut back into a bow plate: the loft's tip station moved from z = -27 to z = -23, which gives a 9.9 x 5.3 m plate in `panel`, the 9 m mast kept, and the 142.8 m2 visor closed to `panel` with three 0.5 m slits; no new vertices. Not signed: a flat bow in place of the wedge (A1-11). The spacecraft seat drew it: a slab at 46 px, where the wedge is the Guard's cue in five of six blind rows. The house style binds construction; outline goes by role. Test: an unbriefed panel names nose and role on a rerun of the cold sheets.

**H11. Remove buried faces.** Seen: the parts are built from overlapping primitives. Finding A4-06, counted twice by different methods. The technical seat calls a triangle buried when three of four points on it lie inside another closed shell: 41,931 of 120,568 (34.8%). The material seat asked what the lit pass asks, whether a triangle is ever the nearest front-facing surface from outside, from over a thousand directions and a 0.22 m lattice: 29,516 (24.5%) are never seen, served by 16,170 vertices. The 12,415 between the two counts show somewhere: deleting them opens holes, and they need a cut along the intersection, which adds vertices. On a full station with its Shield, 69,300 of the 264,220 triangles drawn can never be seen. The lead summed the material seat's table and takes the stricter figure. Do: in each file, as it is next opened, delete the never-seen triangles and keep the shells closed where they show; cut the partly buried ones only where the file is being rebuilt anyway. The star's shadow does not change, because no hidden triangle is the first surface a ray from outside meets; a lamp's shadow can, at up to 434 sampled points when parts are mated. Test: an image difference of zero over the review's 116 preview frames and over the lamp test of `Evidence/Agent5/Challenge/Assembly.py`, not a count: the material seat's own set still had 52 triangles that a camera met through a slit.

**H12. The film's light on the hero.** Seen: at the burn's peak (95 s) and at lock contact the ship is inside the station's cast shadow: 73% of the vertices the camera sees face the star and none is lit. Its 153 cd lamps give about 18 of 255 at 3 m. In shot 5 it lies outside the star's map and takes no shadow of its own. Findings A6-10, A5-03. Do: capture both seconds on a device first. If the body is under 30 levels, move the outer pair of the ship's lamp lights to the radiator boom tips, or raise two to 500 cd. No new light. Fit the star's map to the ship while it is the shot's subject. Test: device captures at 95 and 105 s: the median of the ship's own pixels at least 30 of 255.

**H13. The Shipyard.** Seen: 132 m of members one to two pixels wide that break into dots, and that cannot be told from the scaffold while building. Findings A3-08, A1-12, A6-08. Do: closed 2.0 m box rails for posts and ring beams, 6 m corner gussets in place of face wires, one cradle, one housed lamp strip a bay so bays count by light. Test: on `review-full`, phone, no Shipyard member is broken along its length and three ring beams can be counted.

**H14. The phone's Dock shot.** Seen: on the phone the Dock shot enlarges a young station by 1.03. Finding A6-04. Do: glide the shot's middle to the middle of the free room and take the bound from half the room's width. Test: `base-dock`, phone: the seat's ship is at least 50 px long (26 today) and no hull is cut by the region's edge.

**H15. Lamp lights where they can be seen.** Seen: 47 of a full station's 55 parts are reached by more lights than the eight a part may take; a raider's light pool is 1.7 to 3.5 px wide. Findings A6-12, A4 (light clearance). Do: measure first (device checks 4 and 5). Then, if the first show of a full station or a docking is felt: `Raider` 8 to 0 (H7), `DepotTank` 8 to 2, `HabitatRing` 8 to 4, the windows' emission carrying the ring. Owner: ADR-047 gives two lights a level. Test: `--measure-lights` and a `--frame-log` run through a docking, before and after, on the tablet.

**H16. Lit glass.** Seen: a lit canopy is a flat beige quad; the Settler's and Command's bands, built as window tiles on `panel` with emission, read as windows. Finding A5-08. Do: the asset route, signed by seats 1 and 5: ship glazing becomes the window tile on `panel` with emission. *Revised:* R3 lifts lit glass from 0.37 to 0.74 in luminance with its amber kept, so a lit canopy reads as lit. It is still one flat colour with no frame, so the asset route stays. Test: the Guard's glazing in `t-dock-close` holds more than one colour.

## 3. Optional polish

| # | Item | Who | Findings |
|---|---|---|---|
| O1 | Checks that would hold these faults: roundness against the nearest camera, tile sizes, buried share, UV winding on lettered tiles, light clearance | E | A4 section 5.3; [technical report](TechnicalReport.md), section 1 |
| O2 | A `Render.py` mode that shows the game's look, without the files' metal and roughness. *Revised:* it matters more now. The files' factors are wrong for the game (R5: they darken the hull by 17%), and they are what the Blender pictures show. Until R5 is decided the mode stands; if R5 is taken, one set of factors serves both (R8) | E | figure 12; challenge of seat 5 by seat 1 |
| O3 | The normal map: in play the decals are read at mip 1.5 to 4.1 and its full size is never sampled. Let it earn its 22.4 MiB through the plating of B2 and B3, or halve it to 1,024 px and return 16.8 of 48 MiB. *Revised:* if R5 is taken the map has a second use, since a highlight answers a tilted normal far more than matte shading does; that was not prototyped apart from R5, so the choice waits for the benchmarks | M | A5-11; challenge of seat 5 by seat 4 |
| O4 | Repeats out of phase: three lit layouts on `CommandDeck` and a 180 degree turn; `DockHub` and `LabCore` told apart | B, M | A3-10, A3-11 |
| O5 | Small deletes: faces in one plane on two hulls, open and sliver geometry, six loose origins and points | B | A4-07, A4-12, A4-13 |
| O6 | Three bell profiles and three bevel classes across the hulls (about +2,100 vertices) | B | A2-11 |
| O7 | Coincident overlays in shot 4, where a depth step is 32 to 86 mm: 3,829 of their 3,920 m2 are one material over itself and cannot show; 91 m2 can, 63 of it on `CommandCore`. Delete the under faces with H11; capture shot 4 at 42, 52 and 62 s on a device, and only if it flickers consider reversed depth | B, E | A4-08; challenge of seat 4 by seat 5 |
| O8 | The ambient constant, last and only after check 9: no higher than about 0.006 | E, owner | A5-05; challenge of seat 5 by seat 1 |
| O9 | Occlusion and grime baked into the base colour. *Revised: superseded by R6.* With the renderer open, occlusion of the ice fill can be computed from one map with no UV set, no image and no download cost, and the prototype shows how little it moves in play (2.8% to 4.8% of pixels by 16 levels). Baking it into images is not proposed | - | none |
| O10 | A richer renderer, raised by the owner during the review. *Revised: now section 0.* The owner opened the renderer; each term this row listed as untried has been prototyped and priced as R3 to R7 | E, owner | A5 section 5; challenge of seat 5 by seat 1; [`Evidence/Agent5/Renderer/`](Evidence/Agent5/Renderer) |

## 4. By discipline

**Blender artist.** B1 (bell, throat, tanks), B2 with the material artist, B3, B6, B7, then H1, H3, H5, H8's coil, H10, H13, H9, and H11 on each file as it is opened.

**Material artist.** H4's table first, because B2 and B3 are built on it; then the plating and re-unwrap of the seat's ship and the lock face; H2; H16; H1's fin tile; O3. With the engine developer: the windows' and the glass's level and the hue of R3, and the lamps' level if R4 is taken, on the three state frames; the factors of R5 if it is taken.

**Engine developer.** *Revised.* B9's device runs first: the base line, then four samples (R1), which gate H12 and H15 too. B5 (one line) at once. Then the renderer track in its order: R2 (hidden pixels), R3 (the curve, and the level of glass and windows), R4 if the owner takes bloom (with it the lamps' level), each behind a developer switch and each measured on the tablet before the next; R5 to R7 only as the benchmarks ask for them; R8 with each. Beside the track, as the artist's work needs them: B1's `MakeExhaust.py`, `Arrival.h` and `Arrival.cpp` figures, B8, B7's lamp share and tiling, B6's constant, H6's callout anchor, H14, H7's constant, H8's strike constants, O1, O2.

## 5. The geometry ledger

The set stands at 94,972 vertices and 6,386,672 table bytes, against settings of 100,000 and 6,500,000 that the owner has said are not a limit. The seats' estimates, as they stood after the challenge round:

| Items | Vertices | Source |
|---|---:|---|
| B1: the engine of `SeatShip` | +1,900 to +3,700 | Bell, chamber and tank caps alone, or with hoops, lip band, manifold, struts and feed lines (seats 4 and 2) |
| B2: the hull of `SeatShip` | +950 to +1,250 | +500 for the signed form or +800 for the lesser pass (seat 2), and about +450 for the re-unwrap (seat 4) |
| B3: `CommandCore`, `CommandCap` | +2,650 | Seat 3 |
| B6: `Collar` | -1,800 to -1,950 | Seats 1 and 3 |
| B7: `BuildFrame` | -300 | Seat 3; 960 triangles fewer by seat 4's count |
| H1: radiators | +1,900 to +2,300 | Seats 2 and 3 |
| H3: sockets | +450 | Seat 3 |
| H4: edge loops for decals | +500 to +1,000 | Seats 3 and 4 |
| H5: lamp housings | +500 to +800 | Seats 1 and 3 |
| H8: `ShieldCoil` | -500 | Seat 3 |
| H10: hulls | +500 | Seat 2 |
| **Blockers alone** | **+3,250 to +5,500** | |
| **Blockers and high-impact** | **+6,600 to +10,050** | |

*Revised:* the renderer track adds no vertex. One row above now depends on it: H8's 500 fewer are spent only if four samples do not ship. H5's 500 to 800 stand as first written; the first revision called them no longer urgent, and H5 says why that was wrong. The totals below are left as the seats gave them.

Blockers alone bring the set to about 98,200 to 100,500 vertices; the whole list to about 101,600 to 105,000. Today's byte setting has room for about 1,700 vertices, so either total passes it. Three things follow.

1. **The frame gets cheaper where it matters.** A new station draws three Collars: the first screen falls from 20,259 vertices to about 17,300 with every blocker done. The arrival stays about where it is, because it draws the same three Collars: 27,304 today, about 27,000 to 29,500 after.
2. **H11 pays for all of it.** Two seats counted independently. By the stricter count 16,170 vertices serve only triangles that can never be seen: 1,195,032 bytes of table, against the 6,600 to 10,050 vertices the whole list asks for. With those out of the files this backlog opens anyway, `SeatShip` returns about 550 vertices and `CommandCore` about 1,300 before any is spent.
3. **Otherwise raise the two constants** in the four places the technical report names. Ten thousand vertices are about 0.67 MB of table; the lamps' shadow array is 168 MiB. What a vertex costs is shadow-map work, and that is device checks 3 to 5.

## 6. Which models each item touches

R1 to R4 touch every model and no file: they are not listed in the rows below. R5, if taken, rewrites two numbers a material in all 27 files.

| Model | Blockers | High-impact |
|---|---|---|
| `SeatShip` | B1, B2, B5 | H1, H2, H4, H5, H6, H11, H12 |
| `Exhaust` | B1 | |
| `CommandCore` | B3, B5 | H1, H3, H4, H11 |
| `CommandCap` | B3, B4 | H3 |
| `CommandDeck` | B5 | H1, H4, H11 |
| `Keel` | B5 | H1, H3, H4, H11 |
| `Collar` | B6 | H2, H3 |
| `BuildFrame` | B7 | |
| `ShipyardBay`, `ShipyardEnd` | B4, B5 | H13, H5 |
| `HabitatRing` | B5 | H1, H4, H15 |
| `DepotTier`, `DepotTank` | B5 | H9, H5, H15 |
| `DockHub`, `DockArm` | B3 (door), B5, B8 | H3, H5 |
| `LabCore`, `LabBoom` | B4, B5 | H3, H5, H9 |
| `ArrayMast`, `ArrayTip` | B4, B5 | H5 |
| `ShieldField`, `ShieldCoil` | B4 | H8 |
| `SurveyShip` | B5 (the wreck), B8 | H1, H10, H16 |
| `GuardShip` | B8 | H1, H2, H16 |
| `Freighter` | | H10, H2 |
| `Settler` | B8 | H10, H1 |
| `Trader` | B8 | H2, H10 |
| `Raider` | | H7, H2, H15 |
