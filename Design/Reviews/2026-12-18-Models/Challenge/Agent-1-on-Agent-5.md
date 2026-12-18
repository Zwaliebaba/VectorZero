# Agent 1 (art director) on Agent 5 (material, lighting, rendering)

Paths are relative to `Design/Reviews/2026-12-18-Models/`; `A1/` is `Evidence/Agent1/`, `A5/` is `Evidence/Agent5/`, `RC/` is `A5/RootCause/`. Every picture is labeled **Blender** or **Software preview**. I took no new frame of either kind; my measurements on Agent 5's frames are `A1/ChallengeA5.txt` (script beside it). Tablet shot 8 has landed and confirms my A1-01, A1-02 and A1-08 at tablet size.

## The eight findings

**A5-01 hot face: AGREE WITH CHANGE (settles e).**
- Evidence: `A1/t-arrival-08-upbell-114-x0.5.png` (Software preview, half size), centre: at 114 s the bell's wall is already in shadow and the face is still a flat orange disc. A dark wall alone, my A1-02 (a), is not enough: the face needs form.
- One proposal, in this order. (1) Mesh: bell and throat rings to 64 sides (A1-01; they are 16-sided in `A1/Measurements.txt` section 1, not 32). (2) Asset: the bell's inner wall and the throat's cap to `panel`. (3) `MakeExhaust.py`: a 64-segment rim at the throat's inradius, the face as fuel-element ends with dark gaps. (4) Shader: the cooler rim. (5) One shadowless light on the bell's inner wall, in Agent 5's cheaper form, replacing my A1-02 (c).
- Changes: the element count is set so a gap is 2 px or more on the phone's shot 5, where the disc is 100 px: 37 elements at a 15% gap by my arithmetic; 61 gives 1.3 to 1.7 px. I do not sign the glare quad: a halo outside the throat is the plume the science forbids.
- The owner decides step 5 alone ("Nothing else is drawn"). Steps 1 to 4 sit inside D327.

**A5-02 blank texel: AGREE WITH CHANGE (settles b).**
- It is one job with my A1-07 and A1-13 (b): a single re-unwrap that gives every face a known texel density and every decal one real size.
- Not signed: plating on every blank face, with the test "hull under 4 texels a metre below 10%": evenly distributed detail by rule.
- Evidence: `A1/ChallengeA5.txt` section 5. A 2-texel seam at 12 texels a metre is 0.17 m: 1.0 px at the tablet's start, 0.5 px at the phone's, 0.25 px at the tablet's full station. In the base view plating is under a pixel; it shows only in the film (1.7 px in shot 7, 3.4 px on the ship in shot 2).
- The material artist's rule: (1) plating is tertiary detail, allowed where the film looks: `SeatShip` all over, Command's lock face, `CommandCap`; elsewhere a face stays plain. (2) A seam is a real joint: planar projection a face, aligned to the part's axis, seams on face edges and frame stations, whole plates to a face, no box projection across facets. (3) One plate module, 2.4 m, the hatch's size; value step 4% at most; fasteners only at 64 texels a metre. (4) Half of every primary face stays unbroken. (5) Guard: a part's edge share in `A1/EdgeDensity.py` at `t-start` rises by no more than 2 points.

**A5-04 one sample: AGREE.**
- Evidence: `RC/Pair-RC01-msaa-collars-3x.png`, `RC/Pair-RC10-shield-coils-msaa-3x.png` (Software preview): the lines close up. But `A1/ChallengeA5.txt` section 3: the collars' edge share is 46.6, 52.1, 47.2% at one sample and 46.8, 52.3, 47.3% at four. Four samples cure the dashes, not the busyness: A1-04 stands beside it.
- I sign the device measurement first, and a thickness rule either way: a member that must read is 0.7 m with four samples, 1.0 m without (1 and 1.5 px at the tablet's full station).

**A5-05 shadow side: DISAGREE with the remedy (settles d).**
- The defect is real: `A5/t-full-dock-close-dock-native.png` (Software preview), the Settler at (490-720, 140-260): engines and tanks are lost, while its window rows read well.
- Against the constant: `A1/ChallengeA5.txt` section 4. At the Dock shot the sky beside the station runs from level 7 to 39 (10th to 90th percentile, median 13). A shadowed hull at 6 is under the sky's darkest tenth and reads as a shape against any glow; at 22 it sits inside the sky's own range, neither silhouette nor lit form.
- As direction: hard vacuum, a black shadow side, with windows, lamps and the ice fill carrying it. I sign: (1) no change before a device shows the lamps' pools; (2) if docked ships are still lost, re-aim or strengthen the `DockArm`'s two existing lights at the berth, with no new light; (3) the constant last, as the owner's science call, and no higher than keeps a shadowed hull under the sky's median: about 0.006 by my arithmetic.

**A5-06 palette: AGREE WITH CHANGE (settles a).**
- Truss: signed as written. 0.244 is the middle value between hull and panel (geometric mean 0.239): hull to truss 2.75 and truss to panel 2.87, where today they are 1.90 and 4.15 (`A1/ChallengeA5.txt` section 1).
- Accent: direction signed, value amended, order conditional. `RC/Pair-RC09-palette.png` (Software preview), right tile: the new blue lands on the collars' beads and the Keel's collar. Section 2: of 1,762 saturated blue pixels on the phone's start station, 51% are on the three Collars, 26% on the Keel, 23% on Command. A stronger accent makes the wrong things louder, so A1-04 and A1-09 come first: accent 2 to 5% on the seat's own parts, 3% at most on a Collar, none on visitors.
- Amended value: (0.16, 0.42, 0.66), which keeps the accent's luminance between hull and truss, 1.56 over truss and 1.76 under hull, so trim separates without colour; Agent 5's is 1.27 over truss. Mine is arithmetic, not drawn: it needs a frame by the RC09 method before anyone signs a blue.

**A5-07 lamp states: AGREE (settles c).**
- Both, Agent 5's first. `MeshPS.hlsl:383-386` (read): the texel darkens only the unlit state, as claimed. `RC/Pair-RC04-RC05-lamp-states.png` (Software preview): the three states are alike.
- A5-07 does not touch the lit lamp, which stays (241, 211, 162) on a sunlit hull of (208, 196, 177): 1.2 to 1 (`A1/Measurements.txt` section 6).
- Order: (1) A5-07 on all 16 parts, which also removes the wreck's warm dot, a story point; (2) my A1-06 housings on the five worst (`DockArm`, `LabBoom`, `ShipyardBay`, `ArrayMast`, `DepotTank`), then on each other part when it is next opened.

**A5-08 lit glass: AGREE WITH CHANGE.**
- Evidence: `A5/t-dock-close-guard-3x-settler-2x.png` (Software preview): the GuardShip's canopy, left tile, is a beige quad; the Settler's band, right tile, reads as windows.
- I sign the asset route, not the shader line: ship glazing becomes the one window tile on `panel` with emission, and canopies go with A1-03 and A1-11. Unlit blue glass is lost, which I accept: blue is the seat's livery.

**A5-09 Shield coils: AGREE WITH CHANGE.**
- Evidence: `RC/Pair-RC10-shield-coils-msaa-3x.png` (Software preview), right tile: at four samples the coils are continuous and still faint orbit lines. A third more on a 0.54 m tube is 0.72 m: 0.5 px on the phone, a third of Agent 5's own 1.5 px rule; 2.0 m gives 1.4 px there and 3 px on the tablet.
- I sign A1-10's 2.0 m tube, spokes and 12 housings, in Agent 5's material: `truss`, one accent band a housing. A5-06 darkens `truss`, so the "three times the sky" test is run on the new value. The owner decides on D310.

## (f) Specular, and which look

Agent 5 is right; I withdraw the priced specular option of A1-13. In `RC/Pair-RC06-RC07-RC08-lighting-terms.png` (Software preview) I cannot tell the fourth tile from the first.

The style guide commits to what the game draws: pale, matte, painted surfaces under one hard star, dark radiators and bands, amber where people are. Dark metal needs reflections this renderer does not have.

In `RC/Sheet-start-station-neutral-vs-game.png` the fourth tile (Blender, `star`) shows dark steel and the fifth (Software preview) shows cream: the repository's review pictures promise a look the game cannot draw. I recommend the leader give `Tools/StationModels/Render.py` a mode without the files' metal and roughness, so an artist judges what ships.

## Unresolved

1. **Ambient:** Agent 5 raises it; I hold it until a device shows the lamps' pools.
2. **The accent's exact blue:** neither value is signed until one is drawn.
3. **Element count on the face,** 61 or 37: the lead's call on a phone frame.
4. **The glare quad:** Agent 5 proposes it; I reject it.
5. **Tested by neither of us:** a highlight on the film's curved parts (bell, tank domes).
