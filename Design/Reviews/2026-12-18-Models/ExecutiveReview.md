# Executive review

Model review of 18 December 2026, revision `34d49ca7`. The lead art director's verdict on the 27 models of `GameData/Models/`, after six independent specialist reviews and a challenge round. **A review and a proposal: nothing in the game was changed.**

**Revised on 18 December 2026, after the owner said the renderer may be opened.** The verdict and the scores describe the models as the game draws them today, and stand. What changes is the plan: section 3's order, the answer on texture, and decisions 1, 3, 7 and 12 to 14 of section 5. The lead had five renderer terms prototyped on six frames before changing a line ([production backlog](ProductionBacklog.md), section 0; [figures 22 to 31](IllustratedReview.md)). The lead then drew its own correction to one of them, the lamps, and found it half wrong: what that changed is said where it applies below. The prototypes are software previews of terms the game does not have.

## The verdict

**No model would be approved for a premium commercial release today.** The bar is 90 of 100 with no category under 4. The best score is 70 (`CommandDeck`). Twenty-two of the 27 sit between 55 and 67. The lowest is the seat's own ship, the subject of the game's only film, at 42. No seat approved a model. The technical seat passed two in its own two categories and withdrew one of them when challenged.

Three things belong beside that verdict.

1. **The direction is right and the pipeline is sound.** A pale, matte station under one hard star, built as a stack of working vessels; 27 parts on three shared images and about 48 MiB; every repository check passes; no inside-out shell in 120,568 triangles; the blind panel named every hull on every sheet, though a sheet that shows each hull once allows naming by elimination, and the seat's own ship drew the most low-confidence answers (6 of 18). What is missing is finish, not an idea. There are four exceptions, where the idea itself is in question: the cage that stands for an empty site, the hull of the seat's ship, radiators that read as solar arrays, and the Shield's coils.
2. **The set has no finished example.** Nothing in it is built for the distance the camera really reaches. The film goes to 189 px a metre and holds for 24 s on a bell with 16 sides. That is why the [first milestone](FirstMilestone.md) makes two benchmarks before anything else.
3. **Nothing could be approved today at any score.** No picture in the review is a native GPU capture: no Windows machine or GPU was available. The software preview draws the game's own screens at the game's sample count and leaves out the lamps' lights and shadows. The repository's Blender pictures show metal and roughness that the game does not draw ([figure 12](IllustratedReview.md)). Every verdict here is provisional until the device captures of the [technical report](TechnicalReport.md), section 7.

4. **Opening the renderer raises what the set can reach and moves no model over the bar** (added in the revision). One renderer change is worth more in play than anything a model file can give: four samples a pixel. A second, smaller one makes a station read as lived in: glass and windows lit above the screen's white. By the lead's arithmetic, a point more in each of the two categories the renderer shares with the models, edge finish (C4) and response to light (C5), is six points of 100, and the best model lacks twenty. No score has been changed on a prototype. A renderer does not make a 16-sided bell round, give a blank hull its joints, or stop one hull passing through another.

Scores, reviewers and evidence for every model are in the [asset scorecard](AssetScorecard.md); the pictures are in the [illustrated review](IllustratedReview.md).

## 1. Which models would be approved today, and why

None. The five nearest, and what each lacks:

| Model | Of 100 | What already works | What keeps it from 90 |
|---|--:|---|---|
| `CommandDeck` | 70 | Outline, family and edge finish are release-ready (C1, C2, C4 at 4) | Every deck carries the same window strip in the same phase; stacked decks shade each other to black; 47 to 59% of its triangles are buried |
| `HabitatRing` | 67 | The cream and dark banding reads at every size; real windows | A bare hub; six identical radiator pairs that line up into one dark wall; lit glass that is flat beige |
| `Keel` | 66 | A clear foot for the tower; seams that pass | Six dark boards on a spar read as a solar array on the first screen |
| `DockArm` | 66 | The station's most purposeful small assembly | A hairline on the phone when empty; lamp slabs half as wide as its lock ring; "AIR LOCK" upside-down |
| `Settler` | 64 | Named at once by drum and landers; windows that read as windows | No reader could give its nose cold from the side; four bells cut into each other; it passes through its neighbours at the Dock |

What is good enough to keep as it is: Command's one dark band, where a lit window stands 5.4 to 1 against its surround and the family has its reference; the outline of the stack, whose families differ by silhouette on a tablet; the identities of the seven hulls; and shots 4, 6 and 7 of the film.

## 2. What prevents the rest

Seven causes, the most widely shared first. Most are not faults of any one model's form, which is why the scores bunch at 60.

| # | Cause | What is seen | Holds back | Backlog |
|--:|---|---|---|---|
| 1 | **Value and state.** The renderer is matte only, so value is the only material cue, and the palette does not use it | Four of seven materials read as one surface. A lit lamp stands 1.2 to 1 against a sunlit hull. An unlit lamp keeps its colour: a dark station shows 1,221 lamp-coloured pixels where a lit one shows 1,797, and the wreck carries amber dots | C5 at 3 or less on all 27 | R3, B5, H2, H5, H16 |
| 2 | **Thin members at one sample a pixel** | In a 1.93 degree turn 39% of the Shipyard's lit pixels change. Booms, whips, lattices and coils break into dashes | `ShipyardBay`, `LabBoom`, `ArrayMast`, `ArrayTip`, `ShieldCoil`, `CommandCap`, `DockArm` | R1, B4, H13 |
| 3 | **No fixed scale** | One tile is laid at 1.34 x 3.57 m on one part and 10.07 x 4.09 m on another; window panes run 1.08 to 5.50 m. 76.7% of all `hull` area sits on one blank texel, 92.9% on the seat's ship | Every textured part; the hero most | H4, B2 |
| 4 | **Nothing built for the film's distance** | A 16-sided bell and a flat throat; a hull that is a blank loft at 900 px; a lock that is a plain drum; a bare disc in the foreground of shot 6 | `SeatShip`, `Exhaust`, `CommandCore`, `CommandCap` | B1, B2, B3 |
| 5 | **The first screen is the set's noisiest** | Three identical cages, 72 identical blocks, are half of a new station. Flanges of 6, 8, 12, 16 and 24 sides meet face to face down the spine | `Collar`, `Keel`, eight spine parts | B6, H3, H1 |
| 6 | **Staging** | Berthed hulls pass through each other (a Settler is 35.4 m across on arms 24 m apart). The build scaffold crosses its own module at 16 of 32 family levels. Three raiders are flecks 22 px long. The seat's ship cannot be found at home | `Settler`, `GuardShip`, `SurveyShip`, `Trader`, `BuildFrame`, `Raider`, `SeatShip` | B7, B8, H6, H7, H14 |
| 7 | **What cannot be seen is paid for, and what can be seen is not checked** | A quarter of the set's triangles can never be seen from outside (24.5%, the stricter of two seats' counts; 34.8% lie mostly inside another shell). 61.6% of the files' bytes are 25 copies of the same three images (counted by the lead). The checks test that a file loads, not how it looks | C7 at 3 on 23 models | H11, O1 |

## 3. The changes that give the largest visible improvement

Five, in the order the lead would fund them. *Revised:* with the renderer open the first place changes hands. Each is priced against the frame as counted in the [technical report](TechnicalReport.md), sections 4 and 9. No frame time has been measured on any ARM64 device, so "within the envelope" here means "adds nothing that the counts say could matter", and the device checks decide the rest.

1. **Open the renderer where the pictures say it pays** (R1, R2, R3; R4 if the owner takes it). It reaches every frame of every session and spends no vertex.
   - *Four samples a pixel.* Still the largest single change in play: 12.9% of the first screen's station pixels move by 16 levels of 255 or more, and 42.8% of the phone's full station with its Shield. It closes every lattice into lines and draws the Shield's thin coils as unbroken rings. Its cost is memory, 133.3 MiB of targets on the tablet's frame where there are 16.7, and a frame time nobody has measured.
   - *Lit rooms.* The design tells state by light, and today's lit glass sits at a third of the screen's white. A curve in place of the clip, a level of three times for lit glass and windows with their amber held, and an unlit lamp drawn dark: lit glass doubles in luminance and the station goes from painted windows to lit ones. It moves few pixels, 1.6% of the first screen's and 4.1% of the Dock's by 16 levels, and they are the ones the eye goes to. It costs about a dozen operations in a lit pixel.
   - *It does not make a lamp brighter, and the first revision said it would.* The prototype's lamps read as lights because they had gone white beside amber windows. The lead drew the same frames with the amber kept: a lamp's face is at the screen's ceiling already, and no level moves it by more than 14 levels of 255. On this screen a lamp can be amber at today's brightness, or brighter and whiter. What makes an amber lamp read as a light is a dark surround (H5) and a bloom of a few pixels (R4). Bloom is the first item that costs a new target, and it is the owner's decision.
   - *First, stop paying for hidden pixels.* The lit pass has no depth pre-pass: by the lead's count 30% to 45% of the fragments it lights end hidden. A pre-pass or a sort returns that before anything is added.
2. **Finish the film's three assets** (B1, B2, B3). A round bell with a chamber behind its throat and a wall that answers the core; a hull with joints, scale cues and plating where the film looks; a lock face with a door, latches and guide lamps. This is the game's first two minutes and its only close-ups. Cost: about 5,500 to 7,700 vertices on parts that are drawn once; no new image, no new draw; one optional light.
3. **Value, state and thickness in the kit** (H2, B4, H5, H16, with B5 landing first as one line). Two palette values separate frame from hull and livery from frame. A thickness floor of 0.7 m on four samples, with thin members merged into fewer, thicker ones, which lowers the vertex count. Lamps in dark housings, five parts first, and windows built as windows: the housing is what gives a lamp its contrast, because its level cannot (item 1).
4. **Quiet the first screen** (B6, B7, H3, H1). Rebuild the Collar as a plain socket with stub arms and lamp strips: 900 to 1,100 vertices where today's has 2,886, drawn three to ten times a station. Open the build scaffold so that modules stop passing through it. One socket profile down the spine. Radiators that show what they are. The first screen gets cheaper: about 17,300 vertices drawn where there are 20,259.
5. **Make the fleet legible in use** (B8, H6, H7, H10, H14). A berth rule so that hulls stop crossing; a mark for the seat's ship at home; raiders that can be seen; a bow and a stern on the Settler and the Freighter; a phone Dock shot that enlarges. Nearly all of it is view code and constants.

**What the open renderer did not buy.** Three terms were prototyped and came back small on this set. They stay in the backlog as options, with the bounds the pictures set.

- *A highlight* (R5). Paint takes none worth having: on a hull of flat faces the hero's hull moves on 0.15% of its pixels. A full metal goes black, because there is one star and the ice to reflect and nothing else: the bell and every boom become silhouettes. The factors already in the files darken the sunlit hull by 17% and must not be read as they are. Within bounds, and judged in motion on a device, it may still earn a place on glass and bare metal. Two things could not be tested: the lamps' own lights, and a turn.
- *Occlusion of the ice fill* (R6). Right, cheap, and not seen at native size in play.
- *Plating drawn by the shader* (R7), below.

**Why "more texture" is still not an item of its own.** The owner asked whether textures would make the surfaces look better, and whether a richer renderer would change the answer. The first version argued the answer; this one tested it. A plating layer of 2.4 x 1.2 m plates with grooves and a 5% step between plates, laid on every hull by the shader for no vertex and no re-unwrap, moves 0.04% of the first screen's station pixels and 0.07% of the Dock's by 16 levels. In play the station is drawn at about 12 px a metre or less, and plating at that scale cannot be seen by any route. In the film it shows, on 1.8% of the hero's pixels, as an even grid on every face whose seams ignore the real joints and cut across round forms. So the plan is unchanged and now measured: texture is spent where the camera gets close (item 2, and H4's one metric), by hand, with seams on joints. The objection that the renderer is matte no longer applies, and the test replaces it: paint does not take a highlight here, so a texture still has only colour and relief to work with. Baking occlusion into images (O9) is superseded by R6, which needs no image.

The whole backlog adds about 6,600 to 10,000 vertices to a set of 94,972, and the renderer track adds none. The two loader settings are today's values and not a limit; the byte setting is reached first, after about 1,700 vertices. Removing buried faces from the files the backlog opens anyway returns more than the list spends. The [production backlog](ProductionBacklog.md), section 5, has the ledger.

## 4. Strongest and weakest

| Strongest | Of 100 | | Weakest | Of 100 | |
|---|--:|---|---|--:|---|
| `CommandDeck` | 70 | polish | `SeatShip` | 42 | substantial rework |
| `HabitatRing` | 67 | polish | `ShieldCoil` | 45 | substantial rework |
| `Keel` | 66 | polish | `Collar` | 47 | rebuild |
| `DockArm` | 66 | polish | `BuildFrame` | 48 | substantial rework |
| `Settler` | 64 | polish | `ShipyardBay` | 55 | substantial rework |

`Exhaust` also totals 64, over the five categories that apply to a glow; it is left out of the strong column because its response to light scores 2.

The weak end matters more than its length suggests. The seat's ship is the film's subject, the Collar is half of the first screen, and the scaffold appears every time the player builds. `CommandCore` scores 59 for one face: in play it is the strongest thing in the set, and at the film's last image its lock is a plain drum.

One model is a **rebuild**: the `Collar`. Two seats asked for it and nobody defended the cage; the technical seat's lesser option, taking out six of its twelve uprights, leaves the idea that is wrong. Five are **substantial rework**: `SeatShip`, `CommandCore`'s lock face, `BuildFrame`, `ShipyardBay` and `ShieldCoil`. The other twenty-one are **polish**, which here means that the form stands, not that the model is near the bar. Four of them carry a score of 2 for a fault that is not in the file: the Settler (berths), the Raider (its distance), the Shield's glow (its designed level) and the `Exhaust` (the bell round it).

## 5. Decisions for the owner

The review changes no recorded decision. Where a recommendation would, it says *reopens*. The lead's recommendation is given with each.

1. **Four samples a pixel on the tablet** (R1). *Revised.* Run device check 2 and decide on its frame time. Recommended if the frame holds: drawn again beside four other renderer terms, nothing changes so many pixels. It costs 133.3 MiB of targets on the tablet's frame where there are 16.7, about what the lamps' shadows cost; R2 lowers that.
2. **The hull of the seat's ship** (B2). The art director and the spacecraft artist agree that the dart belongs to a different school from the rest of the fleet, and settled on one design: a bow plate, a crew drum with one window row, a neck, the present body, and the tanks moved aft ([block-out](Evidence/Agent2/Challenge2-SeatShip-today-A1-signed-blockout.png), Blender, not a game asset). *Reopens* the part's description, "slim hull with a canopy", and the renders D336 confirmed. Recommended: decide on a block-out drawn in the film's shots 2, 5 and 7 and at 23 px, before any hull work. The bell does not wait for this.
3. **May the hot face light the bell's wall?** (B1). *Reopens* D327's "nothing else is drawn". Recommended: yes, one light. A white-hot core next to a wall that does not change by one level is the fault two seats measured. Leave the face itself white-hot: structure inside a clipped face would need a lower exposure, against ADR-073. *Revised:* bloom (decision 13) is a second route, an orange rim on the wall beside the core for no light. Draw shot 8 both ways; they can stand together.
4. **May a radiator be pale?** (H1). *Reopens* the README's `panel` for radiators. Two seats measured that dark opposed boards read as solar arrays wherever they are over about 20 px, and that slats alone cannot cure it on the phone, where a 0.5 m gap is 0.39 px. Recommended: pale slats on a manifold, after one test picture of the Keel and the seat's ship both ways.
5. **Accent only on the seat's own property** (H2). Off the Trader and the Raider, 3% at most on a Collar. Recommended.
6. **The raiders** (H7). *Reopens* ADR-047's 3,000 m. Recommended: 700 to 800 m, nose-on, with no light of their own and three pale faces; or keep the distance and give each raider an interface mark.
7. **The Shield** (H8). *Reopens* D310, which asked for thinner, darker coils. The glow at rest is as faint as the design asks, so the coils carry the Shield and they cannot be seen. *Revised:* at four samples the preview draws today's thin coils as unbroken rings, faint and countable. Recommended now: decide after a four-sample device frame. If the coils hold, D310 stays closed. If they do not, or four samples do not ship: one flat winding 2.0 m thick. Either way leave the glow's level alone, or raise it no more than 2.5 to 3 times.
8. **The Collar's new form** (B6). It keeps the spine and drops the "open ring of struts" of the part's description; its reach constant changes from {16, 23} to about {12, 14} m. Recommended.
9. **Is a ship's berth simulation state?** (B8). If it is, the berth rule touches the save and becomes a design decision.
10. **The two loader settings** (the ledger). Recommended: remove buried faces first, then raise both constants as the work needs.
11. **The ambient constant** (O8). Two seats differ. Recommended: leave it until a device shows the lamps' pools.
12. **What the renderer is opened for** (section 0 of the backlog). *Revised: the owner has said it may be opened.* The matte look was never a recorded decision: ADR-072 is still a draft. Recommended, on the prototypes: take R1, R2 and R3 now; decide R4 (13); hold the highlight, the occlusion and the shader's plating (R5 to R7) as options, each to be tried on the benchmarks and measured on the tablet before it is kept. Approve the look on native captures of the prototype's frames (device check 14) before any surface work on the benchmarks. End the track with ADR-072 accepted and the look written in it.
13. **Bloom** (R4), added in the revision. Whether a camera's glare belongs in a look built on right physics (D193). It is not the plume D327 forbids: it sits on the light and reaches a few pixels, never more than 16 into the sky at the recommended level. It is the first renderer item that costs a new target, 66.6 MiB more than four samples alone on the tablet's frame. It is also the only way the level of a lamp can show while the lamp stays amber. Recommended: yes if the tablet holds it, kept tight. If not, R3 stands without it, the lamps keep the level they have, and H5 alone gives them their contrast.
14. **What a lit lamp looks like** (R3, R4), added in the revision and rewritten after the lead's own draw. Three were drawn (figure 30): amber as today, half way to white, and white. Recommended: amber. With bloom, the lamps' faces at three times, which leaves a recovering lamp at 0.73 of a lit one and without a halo; never four times, which closes that step to 0.79 where it is 0.60 today. Without bloom, the lamps' level as it is. Decide after the native captures as built (device check 14): they show the light a lamp throws on its own wall, which no picture in this review does.

### The owner's answers, 18 December 2026

The lead put all fourteen to the owner after the revision. They are answers to this review's proposals. Where one reopens a recorded decision, the record in `Design/` is changed by the implementation pass, in the way `Design/README.md` section 4 lays down, and not by this review: nothing outside this folder has been touched.

| # | Decision | The owner's answer |
|--:|---|---|
| 1 | Four samples a pixel (R1) | Decide on the device's frame time: check 2 at rest and in a drag, then check 3 through the arrival |
| 2 | The hull of the seat's ship (B2) | Decide on block-outs of both forms in the film's shots 2, 5 and 7 and at 23 px, before any hull work |
| 3 | May the hot face light the bell's wall (B1) | Yes, one light. *Reopens D327* |
| 4 | May a radiator be pale (H1) | Pale slats on a manifold, after one test picture of the Keel and the seat's ship both ways. *Reopens the README's material for radiators* |
| 5 | Accent only on the seat's own property (H2) | Yes |
| 6 | The raiders (H7) | 700 to 800 m, nose-on, three pale faces. *Reopens ADR-047* |
| 7 | The Shield (H8) | Decide after a four-sample device frame. If the coils hold, D310 stays closed |
| 8 | The Collar's new form (B6) | Yes. *Changes the part's description and its reach constant* |
| 9 | Is a ship's berth simulation state (B8) | No: view state. The lead checked the code before asking: the simulation holds berth counts only (`BerthsOf`, `BerthsUsed`, D97) and the arm is chosen in the view by `PlaceShips` (`GameApp/BaseStation.h:202`). The berth rule touches no save, core or wire |
| 10 | The two loader settings | Remove buried faces first, then raise both as the work needs |
| 11 | The ambient constant (O8) | Leave it until a device shows the lamps' pools |
| 12 | What the renderer is opened for | R1, R2 and R3 now. R5 to R7 held as options |
| 13 | Bloom (R4) | Yes, if the tablet holds it |
| 14 | What a lit lamp looks like | Amber kept: with bloom the faces at three times, never four |

The owner also had the review committed: the documents, data, scripts and every file a document links to or names, not the whole capture ([`Evidence/README.md`](Evidence/README.md), section 7).

## 6. Trailer, release, first fix

**In a launch trailer today**, each as a wide or middle shot, and each only after a native capture confirms it: the Command tower with its decks and cap; the Habitat stack; the full spire as a silhouette, and the week-one station against Hollin; the Settler three-quarter at the Dock; the Survey ship alone, and as the wreck crossing Hollin, held wide; the Trader standing clear on the line; arrival shot 4 (the dark station), shot 6 (over Command's cap) and shot 7 (the turn-over beside Command). As stills or slow moves only, because of the crawl at one sample a pixel; that limit goes when R1 ships.

**Hold back release:** the seat's ship and its engine (film shots 2, 5 and 8); the Collars on the first screen; the build scaffold; lamps that look lit on a dark station and on the wreck; Command's lock face in the film's last image; hulls passing through hulls at the Dock; the raiders and the Shield's coils, which cannot be seen; and the absence of any figure from an ARM64 device.

**With one artist and one engineer, first:**

- *Revised.* The engineer takes the device base line and four samples (checks 1 and 2) and lands the one-line lamp fix (B5). Then prototype R of the milestone: the pre-pass (R2) and the curve with the level of glass and windows (R3), each behind a switch, each measured on the tablet, with bloom drawn on and off for the owner. The berth rule (B8) follows.
- The artist builds prototype A of the milestone: the seat ship's bell, throat and tank caps, with `Exhaust.glb` regenerated to match. Then prototype B: the new Collar and Command's lock drum. Neither waits for the renderer: form holds under any of it.
- All three are judged on the milestone's comparison shots, and the owner approves the look on native captures, before any surface work is opened.

## 7. What this review is and is not

- The six reviewers are AI models, and so is the three-reader blind panel. No player saw anything and no playtest is claimed.
- No native GPU capture, no frame time, no memory or battery reading exists in the review or anywhere in the tree for an ARM64 device.
- Vertex figures for proposed work are the seats' estimates. Counts of today's files are measured.
- The renderer prototypes of the revision are software previews of terms the game does not have, drawn by the material seat in a scratch copy of the preview's renderer, and by the lead for its check on the lamps. They are stills of eight frames: nothing in them shows a turn, and the lamps' own lights are not drawn, so none shows the light a lamp throws on its wall. What each term costs is the lead's count from the shader, not a measurement.
- The lead ran the repository's checks and the capture, verified the findings the verdict leans on from the files and frames, and made every final call. Which seat found what, who challenged it and where they still differ is in [`Challenge/Reconciliation.md`](Challenge/Reconciliation.md).
