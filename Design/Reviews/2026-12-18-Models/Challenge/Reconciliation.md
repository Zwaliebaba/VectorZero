# Challenge and reconciliation

Model review of 18 December 2026. What the second round tested, what it settled, what stayed open, and the lead's final calls.

**The rule of the round.** Each seat filed its report before it could read another's ([`SpecialistReviews/`](../SpecialistReviews)). Then every major defect, each proposed rebuild and each disputed approval went to a second seat, which had to test it with its own measurement or picture and answer agree, agree with change, or disagree. A seat could not settle a point by opinion. The challenged seat did not reply: the round is one exchange deep, and the lead decided what was left.

## 1. The exchanges

| File | Challenger | On | What was tested | New evidence made for it |
|---|---|---|---|---|
| [`Agent-1-on-Agent-5.md`](Agent-1-on-Agent-5.md) | Art director | Material and lighting | The blank tile and plating, four samples, the ambient level, the palette, lamps, lit glass, the coils, a specular term | Edge-share counts; the root-cause frames read again |
| [`Agent-2-on-Agent-6.md`](Agent-2-on-Agent-6.md) | Spacecraft artist | Cinematic, gameplay, performance | Berths, the seat's ship at home, the raiders, the hulls' C1 and C6 | Raider sheets at phone sizes; a count of the wreck's amber pixels |
| [`Agent-5-on-Agent-6.md`](Agent-5-on-Agent-6.md) | Material and lighting | Cinematic, gameplay, performance | Lamp states, the Shield's level, the hero in shade, the hot face, the frame-cost table | The Shield drawn at seven times; the cause of the shadow at 95 s; shot 8's wall colour |
| [`Agent-3-on-Agent-1.md`](Agent-3-on-Agent-1.md) | Station artist | Art director | The Collar rebuild, radiators, lamps, decal sizes, the lock face, the coils, sockets, the style guide | Mock sockets in clay; coil heights; a share table measured on every station part |
| [`Agent-6-on-Agent-2.md`](Agent-6-on-Agent-2.md) | Cinematic, gameplay, performance | Spacecraft artist | The bell's numbers, the seat ship's marks, the raiders, which end is the bow, radiators | A mirror test of each hull's ends; raider sizes by distance and turn; a stand-off count |
| [`Agent-2-on-Agent-1.md`](Agent-2-on-Agent-1.md) | Spacecraft artist | Art director | The hero's shape, the two schools of hull, the raider's light, the bell, radiators | Three Blender block-outs, each reduced to the measured sizes |
| [`Agent-4-on-Agents-5-and-3.md`](Agent-4-on-Agents-5-and-3.md) | Technical artist | Material and lighting; station artist | The hot face, the blank tile, lit glass, the normal map; the build frame, decal sizes, the lettering, the Collar; the C4 scores | Exact crossings of the frame and its module at every level; tile sizes an axis; the cost of a re-unwrap; the hot face against the clip |
| [`Agent-5-on-Agent-4.md`](Agent-5-on-Agent-4.md) | Material and lighting | Technical artist | The buried-triangle count, the blank-texel figures, the facet rule, depth precision, the throat | An independent visibility count of all 120,568 triangles; the review's cameras tested against it; lamp shadows with and without the hidden faces; depth steps in shot 4 |

## 2. Major defects: who found them, who tested them, what was settled

"Confirmed" means the challenger reached the defect again by its own measurement. The lead's call is final for this review; an item marked *owner* is not the lead's to decide.

| Defect | Found by | Tested by | Result | Settled change, and the lead's call |
|---|---|---|---|---|
| The seat ship's bell has 16 sides | 1, 2, 4, 6; counted from the file by the lead | 6, 2, 5, 4 | Confirmed three times over: 6.0 px off round on the tablet, straight runs of 122 px | Re-lathe. 48 sides (seats 4, 6) or 64 (seats 1, 2). **Lead: 64.** Backlog B1 |
| The hot face is one colour and lights nothing | 5, 6, 1, 4 | 5, 4 | Confirmed, and narrowed: a flat face of one colour is right for a hot body; the fault is the wall that never answers it. The face is 5,226 times over the clip at full power | A chamber behind the throat, a lip, a `panel` wall; one light on the wall. **Lead: throat radius kept at 0.756 m; no fuel-element gaps; the light is the owner's (D327).** B1 |
| The hero is a blank loft at film distance; 76.7% of `hull` on one blank texel | 1, 2, 5, 4 | 1, 4, 2 | Confirmed: 76.7% of `hull`, 76.3% of `panel`, 92.9% on the seat's ship, at a median 1.76 texels a metre | Plating only where the film looks; one hand re-unwrap. The form of the hull: one design signed by seats 1 and 2. **Lead: the form is the owner's, chosen from block-outs drawn in the film's shots.** B2 |
| Three identical cages are half of the first screen | 1, 3 | 3, 4 | Confirmed: 24 identical blocks a Collar, 72 at the start | One socket design signed by seats 1 and 3. **Lead: rebuild; arms to r 12 m with the reach constant changed.** B6 |
| An unlit lamp looks lit | 5, 6 | 5, 1, 2 | Confirmed; the wreck's count rose from "one or two" to 8, 15 and 13 amber pixels when seat 2 recounted | One shader line; the asset route is the fallback. B5 |
| Thin members break up at one sample a pixel | 3, 5, 6 | 1, 4 | Confirmed in the preview; seat 4 measured member widths of 0.12 to 0.39 m against 1.7 px a metre. Unverified on a device | Measure four samples; a thickness floor either way. B4 |
| Berthed hulls pass through each other | 6, 2 | 2 | Confirmed by bounds: 2.7 m deep on arms 24 m apart | A berth rule in the view; no hull change solves it. B8. *Owner* if a berth is simulation state |
| The build frame and its module are one tangle | 3, 4, 6 | 4 | Confirmed and made worse: crossed at 16 of 32 family levels, and at every Shipyard level, where seat 3 had seen none | Seat 3's four open faces are not enough; the mid-height ring goes too. B7 |
| Radiators read as solar arrays | 1, 2 | 3, 6, 2 | Confirmed wherever a panel is over about 20 px: "a release matter, not taste" (seat 6) | One slat rule, signed by seats 1, 2 and 3. Colour not agreed. **Lead: pale; *owner*.** H1 |
| The raiders cannot be seen | 2, 6, 1 | 2, 6, 2 | Confirmed, and re-diagnosed: they are not dark, they have no shape at 22 px | No light of their own, three pale faces (seats 1 and 2). Distance: 800 m (seat 6); 600 to 700 m (seat 2, who had filed 1,500 m). **Lead: 700 to 800 m, nose-on; *owner* (ADR-047).** H7 |
| The Shield cannot be seen at rest | 1, 3, 4, 5, 6 | 5, 1, 3 | The glow is as faint as the design asks: +2 levels inside, +5 to 6 at the limb. The coils are what fails | One flat winding, no spokes. **Lead: as settled; coil thickness and glow level are the *owner's* (D310).** H8 |
| Command's lock face is unfinished at film distance | 1, 3, 4 | 3 | Confirmed; seat 3 lowered its own scores after seeing shot 8 | One face, +2,500 vertices. B3 |
| Decals have no fixed size | 1, 3, 4 | 3, 4 | Confirmed; seat 4 corrected seat 3's figures (panes 1.08 to 5.50 m, not 0.55 to 4.4) and showed tiles stretched up to 7.8 times | One table, set an axis at a time. H4 |
| Four materials read as one | 5, 1 | 1 | `truss` signed at (0.24, 0.245, 0.25). Accent: move it first, then choose the blue by drawing both | H2 |
| The seat's ship cannot be found at home | 2, 6 | 2, 6 | Confirmed: its nose is 141 of 255 against 139 | Callout first, then an accent mark. A stand-off was measured at 2 px and dropped. H6 |
| Hulls whose ends mirror each other | 2 | 6 | Confirmed by a mirror test: Settler 0.80, Freighter 0.86 to 0.95, Guard 0.36 | H10 |
| The hero is in shade at the burn's peak | 6, 5 | 5 | Cause found: it stands in the station's cast shadow; 73% of its visible vertices face the star and none is lit | Capture on a device first. H12 |
| Five flange profiles down the spine | 1, 3, 4 | 3 | One socket: 12 sides, r 7.00 m, first vertex at -180 degrees | H3 |
| A third of all triangles are buried | 4 | 5 | Confirmed in kind, lower in number. Seat 4: 41,931 (34.8%) lie mostly inside another shell. Seat 5, by asking what the lit pass asks: 29,516 (24.5%) are never seen from outside; the other 12,415 show somewhere and cannot simply be deleted | **Lead: plan on 24.5%.** The lead summed seat 5's table. Removal is accepted on an image difference, not a count. H11 |
| Coincident overlays may flicker in shot 4 | 4 | 5 | Depth steps confirmed (32 to 86 mm), severity cut: 3,829 of 3,920 m2 are one material over itself and cannot show; 91 m2 can | Delete the under faces with H11; one device capture. O7 |

## 3. Proposed rebuilds

| Proposal | By | Tested by | Outcome |
|---|---|---|---|
| Rebuild the `Collar` | 1, 3 | 3, 4 | **Rebuild.** Seats 1 and 3 signed one design. Seat 4 offered a targeted correction, removing the six sleeved uprights (936 vertices fewer). The lead does not take it: it halves the noise and keeps a cage with no lamp where the design wants a site that lights up. This is the review's only rebuild |
| Replace the hero's dart with a blunt stack | 1 | 2 | **Not as proposed.** Seat 2 drew it: at 23 px it is a bar with a lump at each end. The two settled on a third form. It reopens the part's description, so it goes to the owner, with a lesser pass on today's hull as the alternative |
| Rebuild `Exhaust.glb` as stepped glow discs | 4 | 5, then 4 | **Withdrawn by its author.** Added discs add nothing to a clipped value. The file is generated: two constants and a rerun, as seats 4 and 5 both said. The lead first held the file at substantial rework and changed it to polish on that: the rework is the bell's, in `SeatShip` |
| A new section for the `ShieldCoil` | 1, 3 | 3 | **Substantial rework**, one flat winding. It reopens D310 |
| Take the wedge off the `GuardShip` | 1 | 2 | **Rejected.** The wedge is the hull's cue in five of six blind rows; cut back to a bow plate, it stays |
| Tile the `BuildFrame` | 3 | 4 | **Deferred.** Opening the frame fixes the crossings in the file; tiling costs up to 11 draws and is kept as a later engine step |

## 4. Disputed approvals

No seat approved a model outright. These partial approvals were tested:

| Approval | By | Tested by | Outcome |
|---|---|---|---|
| `ArrayTip` passes C4 and C7 | 4 | 3, then 4 | **Withdrawn.** Seat 4 had applied its thin-member test to the coil alone. Applied to the tip, 0.35 m members are 0.6 px: C4 3 |
| `ShieldField` passes on what applies | 4 | 5, 6 | **Not an approval.** The 4 is for the shell's roundness. The lead marks C4 not applicable to a glow, and seat 5 conceded seat 6's C1 of 2 |
| Fourteen parts at C4 4 | 4 | 3, 4 | Seat 4 moved four to 3 (`ShipyardBay`, `LabBoom`, `ArrayMast`, `ArrayTip`) and `BuildFrame` to 2, and held six. **Lead:** with seat 4 on `DockArm`, `DepotTier` and `DepotTank`, where seat 3's objection was a view closer than any game camera or a fault counted elsewhere; with seat 3 on `HabitatRing`, `DockHub` and `LabCore`, where a bare cap and a flat band are seen at Dock distance |
| The `Freighter` "passes in use" | 6 | 2 | **Not upheld.** A van's cab and a back-facing strip at 490 px: C6 3 |
| The `Settler`, `Freighter` and `Trader` at C1 4 | 6 | 2, 6 | Seat 6 moved the Settler and the Freighter to 3 on its own mirror test and held the Trader at 4. **Lead: 3**: the role swap with the Freighter is a C1 fault |
| The `SurveyShip` and `GuardShip` at C1 4 | 2 | 6 | Both seats held: seat 2 scores the hull alone, seat 6 the hull as met at the Dock. **Lead: 3.** The table means the model in use, and the cure is the phone's Dock shot (H14) |

## 5. Scores that moved

| Model | Category | Seat | From | To | Why |
|---|---|---|:-:|:-:|---|
| `SeatShip` | C1 | 6 | 3 | 2 | Named by size alone on the phone at home |
| `CommandCore` | C3, C6 | 3 | 3 | 2 | Shot 8 had not been seen when 3 was given |
| `Collar` | C1, C2 | 3 | 3 | 2 | Joined the art director; verdict rebuild |
| `Keel` | C2 | 3 | 4 | 3 | The solar read is a fault of identity |
| `Settler` | C1 | 6 | 4 | 3 | Mirror test 0.80 |
| `Settler` | C1 | 2 | 3 | 4 | Crossed with seat 6's move; the lead takes 3 |
| `Freighter` | C1 | 6 | 4 | 3 | Mirror test 0.86 to 0.95 |
| `ShieldField` | C1 | 5 | 3 | 2 | Conceded seat 6's measurement |
| `Exhaust` | C1 | 5 | 2 | 4 | The face is found and read; the bell is what fails |
| `Exhaust` | C5 | 5 | 1 | 2 | A flat hot face is right; the unlit wall is the fault |
| `Exhaust` | C6 | 5 | 2 | 3 | The rise is smooth |
| `BuildFrame` | C4 | 4 | 3 | 2 | Crossed at 16 of 32 levels |
| `ShipyardBay`, `LabBoom`, `ArrayMast`, `ArrayTip` | C4 | 4 | 4 | 3 | The thin-member test, applied to all |

The lead's own departures from the lowest filed score, each with its reason in the [scorecard](../AssetScorecard.md): `CommandCore` C2 4; `Keel` C1 4; `DockArm`, `DepotTier`, `DepotTank` C4 4; `Exhaust` C1 4, C2 3, C5 2, C6 3; C4 not applicable to the two glow effects.

## 6. What the seats withdrew or corrected

- **Art director (1):** the priced specular option ("I cannot tell the fourth tile from the first").
- **Spacecraft artist (2):** turning the raiders 35 degrees, after drawing it; the dart of its own A2-02 as first choice; 0.12 m ring steps (a step makes no tone under this renderer); 0.15 m slats; raider lights from 8 to 2, in favour of 8 to 0; the wreck's lamp count.
- **Station artist (3):** lamps on the coils (D310 says none); the -165 degree socket phase; a square 3.8 m window tile; the six-face trench on Command. Corrected by seat 4: the pane widths, the frame's stretch range (0.60 to 6.8), the Collar's upright count (12), and that the Shipyard is crossed too.
- **Technical artist (4):** the stepped glow discs; "rebuild" for the exhaust; C4 on five parts; its approval list, now the Shield's shell alone.
- **Material and lighting (5):** dark gaps between fuel elements; the hot face from blocker to major; the hero's missing self-shadow from major to minor; its own lamp fix, now the fallback to seat 6's shader line.
- **Performance (6):** its 0.5 m spine strip (0.4 px on the phone); its vertex estimate for the bell, which was low; three C1 scores.
- **The lead:** three faults in the review's own capture, listed in the [technical report](../TechnicalReport.md), section 8. The art director's section 5.2 states that the science rules out a pointed nose and a canopy. Seat 2 showed that D302 and the README name wings, fins and swept surfaces, and that the same README lists a "slim hull with a canopy". The lead rules it a matter of style, and the backlog treats it so.

## 7. Differences that stayed open, and the lead's calls

| # | Difference | Positions | The lead's call |
|--:|---|---|---|
| 1 | Sides on the bell | 48: seats 4 and 6 (under one pixel). 64: seats 1 and 2 (under half a pixel). Seat 5: 48 is enough at one sample; at four samples the edge is placed to a quarter pixel and 64 is needed | **64.** One part, drawn once, held for 24 s; 304 vertices; and four samples are recommended |
| 2 | The throat's radius | Seats 4 and 5 both signed a throat narrowed to 0.45 m with a 0.6 m barrel; seat 5 notes that the hot face falls to 37% of its area | **Keep 0.756 m, against two seats.** Neither weighed the design record: by the lead's arithmetic 0.45 m takes ADR-073's area ratio from 4.97 to about 14 and shrinks shot 6's point of light by 40%. The 19 px crescent that both seats want comes from the barrel's depth, which a barrel of today's radius gives too. ***Owner*** if the narrower throat is preferred: ADR-073 is then re-derived |
| 3 | Structure inside the hot face | Seat 4: 37 lit hexagons with dark gaps. Seat 5: withdrew the same idea and does not sign it ("wrong for a hot body"; under a pixel and crawling in shot 6). Seat 1: left the count to the lead | **None.** The physics is seat 5's; the face stays white-hot. A lower exposure is the owner's and is not recommended |
| 4 | A glare quad round the throat | Seat 5 for, seat 1 against | **No.** It draws the plume the design rules out |
| 5 | The hero's form | Today's dart with a lesser pass; or the form seats 1 and 2 signed | ***Owner.*** Decide on block-outs in shots 2, 5 and 7 and at 23 px. The lead leans to the signed form on legibility and family, and notes that nobody has yet drawn it in the film |
| 6 | Plating | Seat 5: the whole set. Seat 1: only where the film looks | **Film parts only.** Seat 4 priced the whole set at +19,964 vertices |
| 7 | Radiator colour | Dark (seat 1); pale (seats 2 and 6) | **Pale**, on the 0.39 px gap. ***Owner***: reopens the README's material for radiators |
| 8 | The accent's blue | (0.10, 0.34, 0.64) or (0.16, 0.42, 0.66) | Neither until both are drawn, after the accent has been moved |
| 9 | Accent reserved for the seat's property | Seats 1 and 2 for | ***Owner.*** Recommended |
| 10 | The ambient level | Seat 5 raises it; seat 1 holds it | **Hold** until a device shows the lamps' pools; never above about 0.006 |
| 11 | The raiders' distance | 800 m (seat 6); 600 to 700 m (seat 2, who had filed 1,500 m) | **700 to 800 m.** ***Owner***: reopens ADR-047 |
| 12 | A pale mark on a hostile | Seat 2 for; seat 1 asked for a dark raider | **Three pale faces**: at 22 px an all-dark raider and today's are the same fleck. ***Owner*** |
| 13 | Spokes from the coils to a hub | Seat 1 for; seat 3 against | **None.** Every coil plane is crossed by a built part |
| 14 | The Shield's resting level | Times 2.5 to 3 (seats 5 and 6); "faint" is the design | **Leave it**, or 3 times at most. ***Owner***: D310 |
| 15 | The Collar's reach | r 12 m with a constant; r 16 m with none | **r 12 m.** At r 16 m the sockets read as a ladder |
| 16 | A stand-off for the docked seat ship | Seat 2 offered it; seat 6 measured 2 px | **No** |
| 17 | The canopy's lit pixels against its false scale | Seat 2 judges scale; seat 6 holds the lit pixels | **Keep the light, change what carries it**: at least 400 amber pixels in shot 7. A device frame settles the rest |
| 18 | The frame in `accent` | Seat 6 for | **No.** Accent is livery; state is told by light |
| 19 | Lit glass | A shader multiply, or the window tile on `panel` | **The asset route.** Seat 4 showed the multiply leaves most glass beige |
| 20 | The normal map | Keep 2,048 px or halve it | **Keep it if B2 and B3's plating is built; otherwise halve it** |
| 21 | `Keel` C1 | 3 (seat 1); 4 (seats 3 and 6) | **4.** The fault is identity, scored under C2 |
| 22 | `DockHub` and `LabCore` as prisms | Seat 4: 4 as prisms, 3 if they should read round | **3.** They are pressure drums with windows, and by the art brief a vessel reads round |
| 23 | The art director's material share table | Seat 3: it fits 3 of 18 station parts as measured by area | Not used as an acceptance test until it is restated on the side view |
| 24 | Which buried count to budget on | 34.8% (seat 4); 24.5% (seat 5) | **24.5%**: what can be deleted without opening a hole |
| 25 | The verdict on `Exhaust` | Seat 4: a rework of its generator. Seat 5: neither rebuild nor substantial rework | **Polish**; its C5 of 2 is answered on `SeatShip` |

## 8. What the round did not do

- No challenged seat answered its challenger. A second exchange might have moved more.
- The art director's seat was challenged twice and challenged once; the technical seat's figures were tested by one seat only, and that test moved its headline figure by ten points.
- Nothing was tested on a device, so every "confirmed" above is confirmed in the software preview or from the files.
- All six seats and the blind panel are AI models of one family. They can share a blind spot, and agreement between them is weaker evidence than agreement between people.

## 9. After the round: the renderer opened

Added in the revision of 18 December 2026. Every call in sections 2 to 7 was made with the renderer taken as fixed: matte, one sample a pixel, light clipped at the screen's white. The owner then said the renderer may be changed. No second challenge round was run. The lead had seat 5 prototype five renderer terms in a review copy of the software preview ([`Evidence/Agent5/Renderer/README.md`](../Evidence/Agent5/Renderer/README.md)), counted their cost from the shader, looked at every sheet, and went through the calls again. Seat 5's prototypes were not tested by a second seat, and the calls below are the lead's alone. One of them the lead tested itself: it drew its own correction to the seat's lamps and windows and found the correction half wrong ([`Evidence/Lead/Renderer/README.md`](../Evidence/Lead/Renderer/README.md)). The rows on lamps below are written from that second look. The items are in the [production backlog](../ProductionBacklog.md), section 0.

| Call made under a fixed renderer | What the open renderer does to it |
|---|---|
| Section 7, row 1: 64 sides on the bell | **Stands, and firmer.** No shading changes an outline, and a highlight (R5) would show the facets that matte shading hides |
| Row 3: no structure inside the hot face | **Stands.** A curve and bloom (R3, R4) give the core a rim of colour beside the white. They do not make structure visible inside it |
| Row 4: no glare quad round the throat | **Stands. Bloom is not that quad**: it is the frame's own light spread by a few pixels, and it sits on the light and does not trail from it. Whether it belongs in the look is the owner's (R4) |
| Row 6: plating on the film's parts only | **Stands, now measured.** Plating by shader moves 0.04% of the first screen's station pixels and 0.07% of the Dock's by 16 levels. It shows in the film as an even grid that ignores the joints and cuts across round forms (R7). The hand unwrap of B2 and B3 stays |
| Row 10: hold the ambient | **Unchanged.** No prototype drew the lamps' own lights, so the black shadow side is still a device question |
| Row 14: leave the Shield's resting level | **Stands, with less at stake.** Four samples draw the coils as unbroken rings in the preview (R1), so the Shield's presence no longer rests on the glow or on a rebuilt winding. D310 need not be reopened if a device frame confirms it |
| Row 17: the canopy's lit pixels | **Helped, not settled.** R3 doubles the luminance of lit glass and keeps it amber; the test of 400 amber pixels in shot 7 stays |
| Row 19: lit glass by the asset route | **Stands.** R3 raises what a window tile emits; it does not turn a beige quad into windows. H16 is still asset work |
| Row 20: the normal map, keep or halve | **Unchanged.** R7 uses no map; the question still waits on B2 and B3 |
| Section 2: thin members and their 1.4 m floor | **Revised.** With four samples as the plan, the floor to build to is 0.7 m; 1.4 m is the fall-back if the tablet cannot hold four samples (B4) |
| The seats' "no specular term" and seat 5's unsigned highlight | **Tested.** Paint takes no highlight worth having on flat faces; full metal goes black with nothing to reflect; the files' own factors darken the hull by 17% and must not be read as they are. A bounded option remains (R5) |
| Seat 5's occlusion baked into the base colour (O9) | **Superseded.** With the renderer open the fill's occlusion is one map from below, with no UV set and no image (R6). At a play distance the lead could not see it without a difference picture |
| Lamps in housings (H5) | **Stands as first written.** The first revision called it less urgent, on the reading that a lamp's level would give the contrast. Drawn with the amber kept, a lamp's face moves by 14 levels of 255 at any level: it is at the screen's ceiling. The contrast is the surround's to give, and the halo's (R4) |
| Seat 5's lamps at four times, which go white | **Not taken.** Amber where people are. With the hue kept the gain is in glass and windows (R3); the lamps' level rises to three times only with bloom, and never to four, because it closes the step between a recovering and a lit base from 0.60 to 0.79 |
| The seven verdicts and all scores | **Unchanged.** No score was moved on a prototype. The renderer raises the ceiling of C4 and C5; it does not round a bell, give the hero a form or stop a hull passing through a hull |
