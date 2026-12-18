# Agent 3: lead environment and modular station artist

Model review of 18 December 2026, the 18 station models. Paths are shortened: `E/` is `Design/Reviews/2026-12-18-Models/Evidence/` and `A3/` is `E/Agent3/` (my own pictures and measurements). Every picture cited is labelled **Blender** or **Software preview**. No native GPU capture exists, so nothing here is a statement about final appearance on a device.

The seat covers 18 models, so the file is long. The fifteen-minute read is section 2, the table in section 3, each finding's "What the player sees" and "Exact proposed change", and sections 5.3 and 6. The per-score lines and the join table are reference.

## 1. Reviewer and method

**Seat.** The station: `Keel`, `DepotTier`, `DepotTank`, `ShipyardEnd`, `ShipyardBay`, `HabitatRing`, `DockHub`, `DockArm`, `CommandCore`, `CommandDeck`, `CommandCap`, `LabCore`, `LabBoom`, `ArrayMast`, `ArrayTip`, `Collar`, `BuildFrame`, `ShieldCoil`. Scored on C1, C2, C3, C4 and C6.

**Pictures I opened.**
- Blender, the evidence set: all 18 `E/Blender/Sheets/<Part>-Turnaround.png`; `E/Blender/Sheets/CommandCore-Diagnostics.png`; `E/Blender/Standard/StationCommand5Lit.png`, `StationPhone.png`, `FamiliesKeelCollarFrame.png`.
- Blender, my own: 24 frames in `A3/` (`J01` to `J12` at the stack seams, `S01` and `S02` build states, `P01` to `P10` part close-ups). Each command and its `SHOT` line is in `A3/Shots.log`.
- Software preview, whole frames: `E/Preview/Gameplay/p-start.png`, `p-full.png`; at reduced size `E/Preview/Arrival/t-arrival-04-station-062.png`, `t-arrival-07-side-105.png` and `E/Preview/Motion/p-motion-lock-00`, `-02`, `-05.png`.
- Software preview, native-pixel crops I cut from `t-start`, `d-start`, `t-full`, `p-full`, `d-full-dock-close`, `d-dock-close`, `t-building`, `t-week1`, `t-founding-dark`, `t-full-shield`, `p-full-shield`, `t-arrival-07-side-105` and `p-motion-fullturn-00..03`. `A3/Crops.csv` gives each crop's source frame and box, and says which are enlarged. One crop listed there, of `t-arrival-04-station-062`, I cut but did not open at native size.
- Software preview, one extra frame of my own (one of the four allowed): `A3/p-full-msaa4.png`, the full station on the phone with the mesh pass at four samples, paired with the shipped one-sample frame in `A3/p-full-1x-vs-msaa4-x2.png`.

**Measurements I ran** (read-only scripts over `Tools/StationModels/GltfModel.ReadGltf`): mating flange polygon, radius, phase and height of every part (`A3/Flanges.csv`); real size of each atlas tile on each part and its UV winding (`A3/DecalScale.csv`); reach from the axis of radiators, arms, booms and whips; pixel statistics of the Shield coil against the sky.

**What I could not check.** The frames `t-mid`, `t-command4`, `t-full-dark`, `t-full-turned-1800`, `t-recovering`, `t-lost` and arrival shots 8 and 9 had not landed as pictures when I wrote this. The lamps' point lights and shadows are not in the software preview. Nothing was run on a device. I did not re-run the repository's checks (the lead's run is in `E/Checks/`). I opened no other reviewer's files and not `Lineup/BlindKey/`.

## 2. Headline

1. **Approved for a premium release today: none of the 18.** Nothing is broken, the palette holds and the families differ by silhouette on a tablet. Six parts are one polish pass away (`Keel`, `CommandDeck`, `CommandCap`, `ArrayMast`, `ArrayTip`, `HabitatRing`). No part reaches 4 in every category of my seat, and `CommandCore`, the hero, has a tidy mid-detail finish where it needs a hero's.
2. **What holds the rest back is assembly and scale, not polygon count.**
   - The station cannot be counted on a phone for five of eight families (Depot, Shipyard, Dock, Lab, Shield), although "a level is a count" is a design rule.
   - The `BuildFrame` is run through by the radiators of the module it builds, is stretched from 0.65 to 6.6 times, and cannot be told from the Shipyard.
   - One decal tile is mapped at anything from 2.2 m to 6.4 m, and a window pane is 0.55 m wide on the Dock and 4.4 m wide on the Command, so the station has no single human scale.
   - Half the height of the first station a player owns is three identical `Collar` cages: 72 identical blocks.
   - The lock door reads "AIR LOCK" upside-down on both parts that carry one.
3. **Largest visible gains inside the envelope**, none needing a new shader or a larger texture: one station-wide metric for windows and decals (UV work only); a thickness floor for lattice members, or the four-sample path, which in my software-preview pair turns the Shipyard from dots into beams; Depot tanks restacked so six can be counted; a build frame that is open where radiators leave and is tiled, not stretched; and a hero pass on `CommandCore` of about 2,000 vertices, which fits the current 100,000 setting (94,972 used).

## 3. Scores

| Asset | C1 | C2 | C3 | C4 | C5 | C6 | C7 | Confidence | Verdict |
|---|---|---|---|---|---|---|---|---|---|
| Keel | 4 | 4 | 3 | 3 | - | 4 | - | high | polish |
| DepotTier | 3 | 3 | 3 | 3 | - | 3 | - | medium | polish |
| DepotTank | 3 | 4 | 3 | 3 | - | 3 | - | medium | polish |
| ShipyardEnd | 3 | 3 | 3 | 3 | - | 3 | - | medium | polish |
| ShipyardBay | 3 | 3 | 2 | 3 | - | 2 | - | high | substantial rework |
| HabitatRing | 4 | 4 | 3 | 3 | - | 3 | - | high | polish |
| DockHub | 3 | 3 | 3 | 3 | - | 3 | - | medium | polish |
| DockArm | 3 | 4 | 4 | 3 | - | 3 | - | medium | polish |
| CommandCore | 4 | 3 | 3 | 3 | - | 3 | - | high | polish (hero standard not met) |
| CommandDeck | 4 | 4 | 3 | 4 | - | 3 | - | high | polish |
| CommandCap | 4 | 4 | 3 | 4 | - | 3 | - | medium | polish |
| LabCore | 3 | 3 | 3 | 3 | - | 3 | - | medium | polish |
| LabBoom | 3 | 4 | 3 | 3 | - | 3 | - | medium | polish |
| ArrayMast | 4 | 4 | 3 | 3 | - | 3 | - | medium | polish |
| ArrayTip | 4 | 4 | 3 | 3 | - | 4 | - | medium | polish |
| Collar | 3 | 3 | 2 | 3 | - | 2 | - | high | substantial rework |
| BuildFrame | 2 | 3 | 2 | 2 | - | 2 | - | high | substantial rework |
| ShieldCoil | 2 | 3 | 2 | 3 | - | 2 | - | medium | substantial rework |

C5 and C7 belong to other seats. `A3/Scores.csv` adds each part's weighted share of my five categories (44% to 73%). `CommandCore` is scored against the stricter hero standard, which is why its C2 and C4 sit below its own decks'.

**Keel**
- C1 4: body, cone shoulder, radiator pairs and leg ring read at once, and still as the spire's foot on the phone (Software preview: `A3/d-start-Keel-native.png`; `A3/p-full-1x-vs-msaa4-x2.png`, bottom).
- C2 4: it sets the family's language of beige hull, dark service band and pale-blue accents (Blender: `A3/P10-Keel-body-star.png`).
- C3 3: eight identical vent panels with the same grey label box, and no door, ladder or hatch to give a human scale (Blender: `A3/P10-Keel-body-star.png`, band at y 620 to 900).
- C4 3: the top drum is a bare cylinder under a flat cap, and the legs are plain box beams (Blender: same picture, y 60 to 300 and y 950 to 1,300).
- C6 4: seams to `Collar` and `DepotTier` close with no gap or overlap (Blender: `A3/J01-Start-Keel-Collar-clay.png`, `A3/J05-Full-Keel-Depot-clay.png`).

**DepotTier**
- C1 3: at 22 px on the phone the tier is only its tanks' carrier (Software preview: `A3/p-full-station-x3.png`, just above the Keel).
- C2 3: a dark vented body with a CAUTION plate, on palette and anonymous (Blender: `E/Blender/Sheets/DepotTier-Turnaround.png`, front).
- C3 3: the cradle arms convince; both end flanges are bare 14 m discs (Blender: same sheet, three-quarter front).
- C4 3: 992 vertices of flat discs and unbevelled struts (Blender: same sheet, top and side).
- C6 3: tier-to-tier seams pass, but the 60 degree turn per tier spirals tanks behind each other (Blender: `A3/J05-Full-Keel-Depot-clay.png`).

**DepotTank**
- C1 3: a banded sphere says "tank", but four or five of six can be found on the phone (Software preview: `A3/p-full-1x-vs-msaa4-x2.png`, y 850 to 900).
- C2 4: bands and strap blocks sit squarely in the family (Blender: `A3/P09-DepotTank-clay.png`).
- C3 3: the feed line is a flat bar leaving the cap with no valve, flange or bracket (Blender: `A3/P09-DepotTank-clay.png`, x 160 to 560, y 120 to 180).
- C4 3: the outline is visibly faceted at the equator and dome (Blender: same picture, outline at x 250 to 850).
- C6 3: neighbouring tiers' tanks clear each other by about 1 m and never intersect (Blender: `A3/J05-Full-Keel-Depot-clay.png`).

**ShipyardEnd**
- C1 3: a 3 m plate that reads only as the line closing a bay (Blender: `E/Blender/Sheets/ShipyardEnd-Turnaround.png`, front).
- C2 3: square frame, ribbed diagonals and corner blocks are on language and anonymous (Blender: same sheet, top).
- C3 3: its central disc marks a spine that the bays do not have (Blender: `A3/J06-Full-Depot-Shipyard-clay.png`).
- C4 3: clean and plain, with a flat central disc (Blender: same sheet, three-quarter front).
- C6 3: seams to `DepotTier` and `HabitatRing` pass, tight at the corner blocks (Blender: `A3/J06-Full-Depot-Shipyard-clay.png`, `A3/J07-Full-Shipyard-Habitat-clay.png`).

**ShipyardBay**
- C1 3: the cage says "yard" on the tablet; on the phone three bays are one hatch of grey lines (Software preview: `A3/t-full-station-native.png`; `A3/p-full-1x-vs-msaa4-x2.png`, left half, y 620 to 830).
- C2 3: the same stick-and-block lattice as `Collar` and `BuildFrame`, so it cannot be told from scaffolding (Software preview: `A3/t-building-frame-native.png`).
- C3 2: four thin longerons 28 m from the axis, and no spine, carry the 390 m of station above (Blender: `A3/J07-Full-Shipyard-Habitat-clay.png`).
- C4 3: braces are flat ribbons and the gantry lamp is a bare white cube (Blender: `E/Blender/Sheets/ShipyardBay-Turnaround.png`, three-quarter front).
- C6 2: in the game its diagonals are 1 to 2 px wide and break into dots (Software preview: `A3/d-full-dock-close-Shipyard-Depot-native.png`, upper half).

**HabitatRing**
- C1 4: a banded ring with a lit window belt; six count on the tablet and roughly on the phone (Software preview: `A3/t-full-station-native.png`; `A3/p-full-1x-vs-msaa4-x2.png`, y 500 to 620).
- C2 4: the clearest family statement on the station (Blender: `A3/P08-HabitatRing-close-star.png`).
- C3 3: the hub is a bare cylinder under a bare disc, and the spokes carry blue blocks nothing explains (Blender: `A3/P08-HabitatRing-close-star.png`, x 400 to 900, y 240 to 520).
- C4 3: sixteen identical roof panels, and an inner wall that is one flat band (Blender: same picture, y 150 to 380).
- C6 3: ring-to-ring seams pass with 4 m gaps; six identical radiator pairs line up into one dark wall (Software preview: `A3/d-full-dock-close-Command-Dock-Habitat-native.png`, lower third).

**DockHub**
- C1 3: 22 px on the phone and covered by the ships at its arms (Software preview: `A3/p-full-station-x3.png`, mid height).
- C2 3: a 12-sided drum with a window belt: `LabCore` at half height (Blender: `E/Blender/Sheets/DockHub-Turnaround.png` beside `LabCore-Turnaround.png`).
- C3 3: its panes are about 0.55 m wide, an eighth of the Command's directly above (Blender: same sheet, front; `A3/DecalScale.csv`).
- C4 3: a flat 12-sided cap and a bare bevel beneath (Blender: same sheet, top).
- C6 3: hub and arm-root seams pass; its flange is 15 degrees out of phase with the Habitat's (Blender: `A3/J08-Full-Habitat-Dock-clay.png`; `A3/Flanges.csv`).

**DockArm**
- C1 3: an empty arm is a hairline on the phone; arms are found through the ships at them (Software preview: `A3/p-motion-fullturn-strip-native.png`).
- C2 4: boom, stay, clamp ring and lock are the station's most purposeful small assembly (Blender: `E/Blender/Sheets/DockArm-Turnaround.png`).
- C3 4: six clamps round a door, a stay strut and a root sunk 1.3 m into the hub make a credible berth (Blender: `A3/P07-DockArm-door-albedo.png`, `A3/J08-Full-Habitat-Dock-clay.png`).
- C4 3: the door's "AIR LOCK" is upside-down (Blender: `A3/P07-DockArm-door-albedo.png`, x 390 to 600, y 660 to 685).
- C6 3: in the dock shot the arm lies under the ship it holds (Software preview: `A3/d-full-dock-close-Command-Dock-Habitat-native.png`).

**CommandCore** (hero standard)
- C1 4: a hexagonal lantern with buttresses, radiators and a lock tunnel, unmistakable from 82 px to 1,086 px (Software preview: `A3/d-start-CommandCore-native.png`, `A3/t-arrival-07-side-105-CommandCore-native.png`).
- C2 3: clean and on palette, but at hero size a neat toy: six faces alike, each with the same window strip (Software preview: `A3/d-start-CommandCore-native.png`, both front faces).
- C3 3: upper panes are about 4.4 m by 2.4 m, and only the lock door gives a human scale (Blender: `A3/P04-CommandCore-corner-star.png`, `A3/P02-CommandCore-lock-star.png`).
- C4 3: buttresses and lock are well bevelled; the two chamfer bands are large flat faces with a hairline each (Software preview: `A3/t-arrival-07-side-105-CommandCore-native.png`, x 40 to 520, y 170 to 300 and x 60 to 560, y 470 to 560).
- C6 3: it holds in arrival shot 7 as a clean form; the lock lettering is upside-down; shot 8 was not seen (Software preview: same crop; Blender: `A3/P05-CommandCore-door-albedo.png`).

**CommandDeck**
- C1 4: each deck is a band with a radiator pair, countable on the tablet (Software preview: `A3/t-full-station-native.png`).
- C2 4: it continues the Core's faces and buttresses without a break (Blender: `A3/J10-Full-Command-Lab-clay.png`).
- C3 3: every deck carries the same strip in the same phase, so the dark third pane runs up four decks as one column (Software preview: `A3/d-full-dock-close-Command-Dock-Habitat-native.png`, x 243 to 262, y 320 to 465).
- C4 4: reveals and buttress feet are clean at its largest size (Blender: `E/Blender/Sheets/CommandDeck-Turnaround.png`, side).
- C6 3: the deck-to-deck reveal (a 1.4 m lip) passes; repetition is the visible fault (Blender: `A3/J10-Full-Command-Lab-clay.png`).

**CommandCap**
- C1 4: a stepped roof and three whips finish the Command (Software preview: `A3/t-arrival-07-side-105-CommandCore-native.png`, top).
- C2 4: roof facets, vents and blue whip bases match the Core (Blender: `A3/J04-Start-Core-Cap-star.png`).
- C3 3: with a Lab above, its whips stand 4 to 7 m up beside the Lab drum, 1.3 m clear (Software preview: `A3/t-week1-station-native.png`, a whip crossing the Lab drum).
- C4 4: clean facets and step (Blender: `E/Blender/Sheets/CommandCap-Turnaround.png`, three-quarter front).
- C6 3: the whips are one pixel wide and stair-step (Software preview: `A3/t-arrival-07-side-105-CommandCore-native.png`, x 230 to 240 and x 478 to 486, y 30 to 130).

**LabCore**
- C1 3: a 29 px drum on the phone, found only through its booms (Software preview: `A3/p-full-station-x3.png`).
- C2 3: `DockHub`'s twin at twice the height (Blender: `E/Blender/Sheets/LabCore-Turnaround.png`, three-quarter front).
- C3 3: vents, CAUTION panels and boom sockets are plausible; nothing says "laboratory" (Blender: same sheet, front).
- C4 3: detail is spread evenly over all twelve faces under a flat stepped cap (Blender: same sheet, top).
- C6 3: the Array's 4 m base plate lands cleanly on its 7 m flange (Blender: `A3/J11-Full-Lab-Array-clay.png`).

**LabBoom**
- C1 3: three booms 5.5 m apart are broken dashes on the phone (Software preview: `A3/p-full-station-x3.png`, below the mast).
- C2 4: a long truss with a tip instrument reads as a science boom on the tablet (Software preview: `A3/d-dock-close-Array-Lab-Command-native.png`).
- C3 3: the tip instrument is a 12-sided plate with a white square in it (Blender: `E/Blender/Sheets/LabBoom-Turnaround.png`, side).
- C4 3: truss chords are hair-thin and the lamp face is a bare square (Blender: same sheet, front and side).
- C6 3: the root seats in `LabCore`; in the game the boom breaks up at one sample a pixel (Blender: `A3/J10-Full-Command-Lab-clay.png`; Software preview: `A3/p-full-station-x3.png`).

**ArrayMast**
- C1 4: a dish on a lattice mast is the station's clearest functional read (Software preview: `A3/t-full-station-native.png`, top).
- C2 4: dish, yoke and lattice belong together (Blender: `E/Blender/Sheets/ArrayMast-Turnaround.png`).
- C3 3: the triangular lattice turns 90 degrees per mast, so one mast's longerons do not meet the next's; the base plate hides it (Blender: `A3/J12-Full-Array-Tip-clay.png`; `A3/Flanges.csv`).
- C4 3: the feed is a bare white box (Blender: `E/Blender/Sheets/ArrayMast-Turnaround.png`, front).
- C6 3: mast-to-mast seams pass; on the phone four dishes are three or four blobs (Blender: `A3/J11-Full-Lab-Array-clay.png`; Software preview: `A3/p-full-1x-vs-msaa4-x2.png`, top).

**ArrayTip**
- C1 4: whip, comb antenna and tripod make a proper finial (Blender: `E/Blender/Sheets/ArrayTip-Turnaround.png`).
- C2 4: it finishes the mast in the mast's language (Software preview: `A3/d-dock-close-Array-Lab-Command-native.png`, top).
- C3 3: a believable antenna farm whose every element is under a pixel wide in the full-station view (Software preview: `A3/t-full-station-native.png`, top).
- C4 3: no element has the thickness to hold a pixel (Software preview: same crop).
- C6 4: it seats 0.09 m into the mast with no gap (Blender: `A3/J12-Full-Array-Tip-clay.png`).

**Collar**
- C1 3: it reads as a cage, not as an empty site waiting for a module (Software preview: `A3/t-arrival-07-side-105-Collars-native.png`).
- C2 3: the same stick-and-block lattice as `BuildFrame` and the Shipyard (Blender: `A3/P01-Collar-clay.png`).
- C3 2: a thin spine, two bare octagon plates and eight posts each carrying three blocks that nothing explains (Blender: `A3/P01-Collar-clay.png`).
- C4 3: the blocks are cleanly bevelled; the rods are hair-thin (Blender: same picture).
- C6 2: three identical collars put 72 identical blocks under the hero, and the octagon plate overhangs the Core's hexagonal neck by up to 0.9 m (Software preview: `A3/d-start-Collars-native.png`; Blender: `A3/J02-Start-Collar-Core-clay.png`).

**BuildFrame**
- C1 2: round the Shipyard the scaffold is a lattice inside a lattice in the same grey (Software preview: `A3/t-building-frame-native.png`).
- C2 3: its language matches the `Collar` (Blender: `E/Blender/Standard/FamiliesKeelCollarFrame.png`).
- C3 2: the frame, with flats about 31 m from the axis, is smaller than what it builds: Habitat reaches 38 m and Command 44 m (Blender: `A3/S02-BuildFrame-Habitat1-clay.png`).
- C4 2: one 20 m mesh stretched 0.65 to 6.6 times turns node blocks into slabs (Blender: `A3/S01-BuildFrame-Shipyard3-star.png`).
- C6 2: radiators pass through its struts (Blender: `A3/S02-BuildFrame-Habitat1-clay.png`, x 360 to 440, y 800 to 940).

**ShieldCoil**
- C1 2: a dark 1.7 m tube 250 m across is a broken one-pixel ellipse on the phone (Software preview: `A3/p-full-shield-x2.png`).
- C2 3: dark panel metal as D310 asks, with nothing tying it to the station (Software preview: `A3/t-full-shield-station-native.png`).
- C3 2: five rings float round the spire with no stay, mast or tether in any picture (Software preview: same crop).
- C4 3: twin tube and clamp block are clean at close range (Blender: `A3/P06-ShieldCoil-node-clay.png`).
- C6 2: five coils count on the tablet and not on the phone (Software preview: `A3/t-full-shield-coil-x3.png`, `A3/p-full-shield-native.png`).

## 4. Findings

### A3-01 The build frame is pierced by what it builds, stretched, and unreadable round the Shipyard
- **Asset:** `BuildFrame` (with `HabitatRing`, `CommandCore`, `CommandDeck`, `ShipyardBay`).
- **Scene:** the base view whenever a module is under construction.
- **Evidence:** Blender `A3/S02-BuildFrame-Habitat1-clay.png`, a radiator slab crossing a strut at x 360 to 440, y 800 to 940. Blender `E/Blender/Standard/FamiliesKeelCollarFrame.png`, panel "build frame: Command 2". Software preview `A3/t-building-frame-native.png` and Blender `A3/S01-BuildFrame-Shipyard3-star.png`, frame and Shipyard indistinguishable. Measured: frame ring 26.5 to 36.0 m from the axis; reach of Habitat 38.0 m, Command 44.1 m, `DockArm` 55.1 m, `LabBoom` 53.1 m.
- **What the player sees:** radiators poking through scaffolding; node blocks drawn out into tall slabs (6.6 times round Shipyard 3) or squashed (0.65 round Habitat 1); round the Shipyard, no scaffold at all.
- **Likely cause:** assembly (one fixed radius, one mesh stretched in height), high confidence; mesh (same grey lattice as the Shipyard), high.
- **Severity:** major. In the tablet game frame of Habitat 1 (`A3/t-week1-station-native.png`) I could not pick out the crossing itself, so its visibility in play is from the Blender assembly.
- **Exact proposed change:** (1) Mesh: delete the ring beam and X brace on the four octagon faces that face +X, -X, +Z and -Z, leaving four corner gantries; each open face is 26 m wide, and the Habitat's radiators (on Z, 1.4 m thick) and the Command's (on X, 2 m thick) pass through the middle. (2) Assembly: author the frame 12 m tall and draw `round(height / 12)` copies, each scaled to fit, so stretch stays within 0.75 to 1.25. (3) Mesh: one 0.3 m by 4 m `lamp` strip on the outside of each post, so the scaffold reads by light.
- **Disciplines:** Blender artist; engine developer for (2).
- **Effort:** M.
- **Risks:** up to 11 draws for a 132 m Shipyard in place of 1, cost on device unmeasured. Dock arm and Lab boom azimuths were not measured: if they are not on the X or Z axis the frame must be turned to them.
- **Acceptance test:** `Shoot3D.py --station "Command=2,Habitat=1" --building Habitat --mode clay` and the same for Command, Dock and Lab show no part of the module crossing a frame member; a post's node block measures the same height in pixels round Habitat 1 and Shipyard 3, within 25%.

### A3-02 A level is not a count on the phone
- **Asset:** `DepotTier`, `DepotTank`, `ShipyardBay`, `DockArm`, `LabBoom`, `ShieldCoil`; marginal for `ArrayMast`.
- **Scene:** the base view of a grown station on a phone, about 0.74 px a metre (626 m in 465 px).
- **Evidence:** Software preview `A3/p-full-station-native.png` and its three-times enlargement `A3/p-full-station-x3.png`; `A3/p-motion-fullturn-strip-native.png`; against the tablet, `A3/t-full-station-native.png`. The family-by-family read is the table in section 5.3.
- **What the player sees:** Depot 6 shows four or five tanks; Shipyard 3 is one hatch of lines; Dock 5 is two or three ships; Lab 3 is a pair of broken dashes; Shield 5 is a faint broken line. Habitat 6 and Command 5 can be counted, roughly.
- **Likely cause:** assembly (the 60 degree turn hides tanks; 5.5 m boom spacing is 4 px), high confidence; mesh (members under 1.4 m are under a pixel), high; camera (one sample a pixel), medium.
- **Severity:** major: it is a design rule, and the phone is a supported size.
- **Exact proposed change:** Depot: set `DepotTier`'s `Top` turn from 60 to 0 degrees, so tanks stand in two columns on X and all six show from the rest view. Lab: move `Boom1` and `Boom3` from 6.5 m and 17.5 m to 4 m and 20 m (6 px between booms, up from 4). Shipyard, Shield and thin members: A3-08, A3-09 and A3-13. Dock: first take a phone frame of a full Dock with no ships (not in the set); if the arms fail, widen the berth ring from 5.7 m to 9 m (a 6 to 7 px disc at each arm's end).
- **Disciplines:** Blender artist (empties and two meshes).
- **Effort:** S for Depot and Lab; M with the rest.
- **Risks:** the Depot's 60 degree turn is a documented stacking rule (`Tools/StationModels/README.md`), so changing it is the lead's and the owner's decision; tanks in a column sit 1 m apart. `Boom1` at 4 m enters the height band of the `CommandCap`'s whips (0 to 7.2 m): check clearance or shorten the whips.
- **Acceptance test:** on `review-full phone`, an observer given the cropped station names each family's level correctly in at least six of eight families; today my own read is three of eight.

### A3-03 The Command Core has a tidy finish where it needs a hero's
- **Asset:** `CommandCore`.
- **Scene:** the first station owned (692 px wide on the tablet), and arrival shots 7 and 8.
- **Evidence:** Software preview `A3/t-arrival-07-side-105-CommandCore-native.png`: upper chamfer at x 40 to 520, y 170 to 300 is four flat panels with a hairline each; lower chamfer at x 60 to 560, y 470 to 560 is one unbroken tone. Software preview `A3/d-start-CommandCore-native.png`: both visible faces carry the same strip, lit, lit, dark, lit. Blender `A3/P04-CommandCore-corner-star.png`. Measured: the two chamfer bands (2,764 m²) carry the seam tile at 17 to 18.5 m a tile, so a 20 m face shows about one seam; a further 15,757 m² is on the plain tile at about 2 texels a metre (`A3/DecalScale.csv`).
- **What the player sees:** a clean, well-proportioned block with a finish that stops at the first level of detail; six interchangeable faces; windows like shop fronts.
- **Likely cause:** mesh (two chamfer bands carry no secondary form), high confidence; material/texture (seam tile at twice the useful size, one window layout for every face), high.
- **Severity:** major, because this is the hero.
- **Exact proposed change:** (1) Cut a 0.4 m deep, 2.5 m tall equipment trench round the lower chamfer and put a different fitting on each face: approach lights and a handrail run on the lock face, a 1 m by 2 m hatch with a ladder on two faces, a tank or antenna cluster on three. (2) Remap the chamfer bands' seam tile from 17 to 18.5 m a tile to 8 to 9 m (two repeats a face, one loop cut each), so panel lines and relief appear at hero size with no new image. (3) Give three of the six faces a window strip shifted by one pane. About 2,000 vertices; the set would be near 97,000 of the 100,000 setting.
- **Disciplines:** Blender artist; material artist for the remap.
- **Effort:** M.
- **Risks:** detail that dissolves into noise at 82 px on the phone: keep new forms at 1 m and above, and check the phone crop.
- **Acceptance test:** the software-preview crop of `t-arrival-07-side-105` at the same box shows no flat face wider than 120 px without a form or seam, and a turn of the station in `d-start` shows three distinguishable faces.

### A3-04 The station has no single scale: one tile at 2.2 m to 6.4 m, panes at 0.55 m to 4.4 m
- **Asset:** all textured parts; worst on `CommandCore`, `CommandDeck`, `DockHub`.
- **Scene:** every view where two families are in frame, most plainly the dock shot.
- **Evidence:** `A3/DecalScale.csv` (measured): the CAUTION hatch tile is 6.41 m on `CommandCore`, 4.67 m on `DockHub`, 2.18 m on `ArrayTip`; the window tile is 9.23 m on `CommandCore`, 7.72 m on `CommandDeck`, 3.83 m on `HabitatRing`, 3.05 m on `DockHub`. Blender `A3/P02-CommandCore-lock-star.png`: an upper pane is about 180 px at 0.0243 m a pixel, 4.4 m. Blender `A3/P04-CommandCore-corner-star.png`: the upper row's four panes span the whole face, so one four-pane tile is stretched about six to one across it (my reading of the picture against the atlas tile, whose panes are 0.21 of a tile wide and 0.7 tall). Software preview `A3/d-full-dock-close-Command-Dock-Habitat-native.png`: Command panes above Habitat panes at about three times their size.
- **What the player sees:** a Command block that looks like a small building with picture windows on top of a Habitat that looks far away; the eye cannot settle on how big anything is.
- **Likely cause:** material/texture (UV scale chosen per face, not per metre), high confidence.
- **Severity:** major.
- **Exact proposed change:** fix one metric and remap to it: window tiles unstretched at 3.8 m a tile (a pane about 0.8 m by 2.7 m, one deck tall: the `HabitatRing`'s value), CAUTION hatch 4.8 m, lock door 4.2 m (the `DockArm`'s value, so `CommandCore`'s door drops from 6.65 m). On the Core's and decks' faces this means five or six repeats of the window tile along each strip, with a loop cut at each repeat: a ribbon of about 22 narrow windows a face where there are four picture windows. UV and a few edge loops only; no image changes.
- **Disciplines:** material artist; Blender artist.
- **Effort:** M.
- **Risks:** narrow panes on the Command are under a pixel wide on the phone (0.8 m is 0.6 px), so the lit belt must still read as a belt; check the phone frame. It changes the Core's face, so it should be done with A3-03.
- **Acceptance test:** rerun the measurement behind `A3/DecalScale.csv`: every window tile within 3.4 to 4.2 m with its two UV axes within 10% of each other, every CAUTION tile within 4.3 to 5.3 m, both doors within 4.0 to 4.4 m.

### A3-05 "AIR LOCK" is upside-down on both lock doors
- **Asset:** `CommandCore`, `DockArm`; possibly the text tiles of `HabitatRing`, `CommandCap`, `DepotTier`, `ShipyardEnd`, `LabBoom`, `BuildFrame`.
- **Scene:** the lock the arrival ends against; every berth.
- **Evidence:** Blender (albedo) `A3/P05-CommandCore-door-albedo.png`, bottom centre, with the native crop `A3/P05-crop-text-native.png` and its four-times enlargement `A3/P05-crop-text-x4.png`. Blender (albedo) `A3/P07-DockArm-door-albedo.png`, "AIR" at x 395 to 435 and "LOCK" at x 540 to 590, y 665 to 685: each glyph is flipped top to bottom. `A3/DecalScale.csv`, last column: both door tiles have the opposite UV winding to the right-reading majority, so the flip does not depend on a viewer's convention.
- **What the player sees:** today, nothing: the letters are about 0.2 m tall, under 3 px in the base view. At 159 to 186 px a metre (arrival shot 8, per `E/Inventory.md`) they would be about 35 px tall and plainly inverted, if the door is in frame.
- **Likely cause:** mesh (door faces UV-mapped mirrored), high confidence.
- **Severity:** minor as seen today; major if arrival shot 8 or 9 frames the door (unverified, the shots had not landed).
- **Exact proposed change:** on each part, select the 22 door triangles and mirror their UVs in V about the tile's centre. Then take an albedo close-up of each text tile whose winding column reads 0: `HabitatRing` CAUTION and ACCESS 07, `CommandCap` ACCESS 07 and THERMAL 04, `DepotTier`, `ShipyardEnd` and `BuildFrame` THERMAL 04, `LabBoom` CAUTION. I have not seen those by eye.
- **Disciplines:** Blender artist.
- **Effort:** S.
- **Risks:** none beyond re-export hygiene.
- **Acceptance test:** `Shoot3D.py --part CommandCore --az 0 --el 0 --mode albedo --width 9 --target=0,15,36` and the `DockArm` equivalent read "AIR LOCK" upright; the winding column reads 1.00 for every text tile.

### A3-06 Half of the first station is three identical cages
- **Asset:** `Collar`.
- **Scene:** the start (Command 1 on three empty sites) and arrival shots 4 to 7.
- **Evidence:** Software preview `A3/t-arrival-07-side-105-Collars-native.png`, the whole crop; Software preview `A3/d-start-Collars-native.png`; Blender `A3/P01-Collar-clay.png` and `A3/J01-Start-Keel-Collar-clay.png`.
- **What the player sees:** under the hero, 42 m of busy lattice: 24 blocks a collar, 72 in all, with a block in the middle of every post that does nothing. It reads as scaffolding, the same as the `BuildFrame`, not as three sockets waiting to be filled.
- **Likely cause:** mesh (even detail, no hierarchy, no socket feature), high confidence; assembly (three identical copies in the same phase), high.
- **Severity:** major: it is the player's first and largest view of the station.
- **Exact proposed change:** keep four of the eight posts; delete the mid-post blocks; keep node blocks only where a ring meets a post (8 a collar, down from 24). Make the vacancy legible: on the top plate add a raised mounting ring at 6 m radius with twelve bolt bosses (the "clamp" tile), and one `lamp` marker on the plate's rim. Roughly halves the part's 2,886 vertices (my estimate).
- **Disciplines:** Blender artist.
- **Effort:** S to M.
- **Risks:** too little structure under a 6,424-vertex Core looks spindly: keep the spine at its 7 m flange and thicken the four posts to 1.4 m.
- **Acceptance test:** the software-preview crop of `t-arrival-07-side-105` at box 720,1040,1130,1540 shows at most 24 blocks, and an observer shown `p-start` calls the three sites "empty mounts", not "scaffold".

### A3-07 The spine flange has one radius and five polygons
- **Asset:** `Keel`, `Collar`, `CommandCore`, `CommandCap`, `HabitatRing`, `DockHub`, `LabCore`, `DepotTier`, `ArrayMast`.
- **Scene:** every stack seam, most visible at the start between Collar and Core.
- **Evidence:** `A3/Flanges.csv` (measured): radius 7.0 m throughout, but 24 sides on the Keel's top, 8 on the Collar, 6 under the `CommandCore`, 16 on the `CommandCap`, 12 elsewhere at phases of -150, -165 and -180 degrees; `ArrayMast`'s base is 4.0 m. Blender `A3/J02-Start-Collar-Core-clay.png`, centre: the octagon plate's corners stand proud of the hexagonal neck. Blender `A3/J08-Full-Habitat-Dock-clay.png`.
- **What the player sees:** at each seam a corner that lines up with nothing: up to 0.9 m of overhang between octagon and hexagon, 0.5 m between the Keel's drum and the Collar.
- **Likely cause:** mesh (each part's end was modelled alone), high confidence.
- **Severity:** minor.
- **Exact proposed change:** one standard flange on every spine end: 12 sides, 7.0 m radius, first vertex at -165 degrees, 0.6 m thick with a 0.15 m chamfer and the bolt-circle relief. `ArrayMast` keeps 4.0 m on a 12-sided adaptor cone.
- **Disciplines:** Blender artist.
- **Effort:** S a part, M for the nine.
- **Risks:** the `CommandCore`'s hexagon neck is part of its look: put the 12-sided flange under the neck, not in place of it.
- **Acceptance test:** rerun the flange measurement: every `Top` and bottom ring that mates on the spine reports 12 sides, 7.0 m, -165 degrees.

### A3-08 The Shipyard is 132 m of thin sticks that carry the station and break into dots
- **Asset:** `ShipyardBay`, `ShipyardEnd`.
- **Scene:** the base view from Shipyard 1 on; a fifth of the full spire.
- **Evidence:** Blender `A3/J07-Full-Shipyard-Habitat-clay.png`: the Habitat, Dock, Command, Lab and Array stand on four longerons with no spine between the end plates. Software preview `A3/d-full-dock-close-Shipyard-Depot-native.png`, upper half: diagonals 1 to 2 px wide, broken. Software preview `A3/p-full-1x-vs-msaa4-x2.png`, left half, y 620 to 830: dots.
- **What the player sees:** the largest block of the station is its weakest: a flimsy cage holding up everything above, flickering into dotted lines, with no bay boundary to count.
- **Likely cause:** mesh (member thickness and number), high confidence; camera (one sample a pixel), medium.
- **Severity:** major.
- **Exact proposed change:** make the four corner posts 2.4 m box trusses and the top and bottom ring beams 2 m deep, so each bay is a visible frame (1.8 px and 1.5 px on the phone). Keep one diagonal a face, not two, at 1.4 m or more across. Put the bay's `lamp` on the ring beam as a strip, one a bay, so bays count by light. I did not measure today's brace width in metres.
- **Disciplines:** Blender artist.
- **Effort:** M.
- **Risks:** a heavier cage hides a ship in the bay; whether the game ever draws a hull there I did not see.
- **Acceptance test:** in `review-full phone` at one sample, no Shipyard member is broken along its length, and three ring beams can be counted in the crop box 250,150,610,650.

### A3-09 The Shield's coils are a broken hairline that floats
- **Asset:** `ShieldCoil`.
- **Scene:** the base view with the Shield built, levels 1 to 5.
- **Evidence:** Software preview `A3/p-full-shield-native.png` and its enlargement `A3/p-full-shield-x2.png`: measured in the box 100,140 to 150,175, the coil is present in 45 of 50 columns, and its brightest pixels reach about 42 of 255 over a sky median of 3. Software preview `A3/t-full-shield-coil-native.png` and `A3/t-full-shield-coil-x3.png`: five thin ellipses, countable. Blender `A3/P06-ShieldCoil-node-clay.png`. Measured tube: 1.66 m across, 2.04 m tall, 125 m radius.
- **What the player sees:** on the tablet, five faint rings hanging in space; on the phone, a few stray dashes that could be a rendering error.
- **Likely cause:** mesh (a 1.7 m dark tube is 1.2 px on the phone), high confidence; assembly (nothing joins coil to station), high.
- **Severity:** major for the count; whether a free-flying coil is intended is for the lead to check against D310.
- **Exact proposed change:** make the coil a band 6 m tall and 1.7 m thick (4 px on the near and far arcs), still dark panel metal. Turn its clamp blocks into `lamp` beacons, so a powered coil is a dotted ring of light and coils count by rings. If D310 allows structure, add three 2 m stays from the nearest spine flange.
- **Disciplines:** Blender artist.
- **Effort:** S.
- **Risks:** lamps beside the Shield's green glow may fight it; the glow pass was not judged here.
- **Acceptance test:** the same pixel box on `p-full-shield` shows the coil in 50 of 50 columns, and five coils can be counted in the phone crop.

### A3-10 `DockHub` and `LabCore` are the same drum
- **Asset:** `DockHub`, `LabCore`.
- **Scene:** the full station, where one sits 100 m above the other.
- **Evidence:** Blender `E/Blender/Sheets/DockHub-Turnaround.png` and `E/Blender/Sheets/LabCore-Turnaround.png`, three-quarter front cells: both are a 12-sided drum with bevelled cap, mid window belt, CAUTION panels and blue frames.
- **What the player sees:** two families whose bodies cannot be told apart; each is recognised only by what sticks out of it.
- **Likely cause:** mesh (one base form used twice), high confidence.
- **Severity:** minor.
- **Exact proposed change:** `DockHub`: reduce the drum from 10.9 m to 8.5 m radius and give the arm root a 6 m shoulder block standing 3 m proud, so the hub reads as a joint. `LabCore`: replace the stepped cap with three visible boom collars at the socket heights.
- **Disciplines:** Blender artist.
- **Effort:** M.
- **Risks:** the arm's root is sunk 1.3 m into today's hub; the `Arm` empty and the arm's root must move together.
- **Acceptance test:** the two parts' `black` side silhouettes at equal scale differ in outline, not only in height.

### A3-11 Repeated parts repeat in phase
- **Asset:** `CommandDeck`; in part `CommandCore`, `HabitatRing`.
- **Scene:** Command 2 and above; the dock shot.
- **Evidence:** Software preview `A3/d-full-dock-close-Command-Dock-Habitat-native.png`, x 243 to 262, y 320 to 465: the dark third pane of four decks forms one vertical column.
- **What the player sees:** copy and paste.
- **Likely cause:** mesh (one window layout on all six faces) and assembly (`Top` turn of 0), high confidence.
- **Severity:** minor.
- **Exact proposed change:** give the deck's six faces three different lit layouts so that opposite faces differ, then set `CommandDeck`'s `Top` turn to 180 degrees. The radiators stay on the X axis, so the radiator column that carries the deck count is unchanged.
- **Disciplines:** Blender artist; material artist.
- **Effort:** S.
- **Risks:** none known.
- **Acceptance test:** in `d-full-dock-close` no dark pane lines up over more than two decks.

### A3-12 Lamps are bare white boxes
- **Asset:** `LabBoom`, `ArrayMast`, `ShipyardBay`, `BuildFrame`, `DockArm`.
- **Scene:** any lit view at tablet size or closer.
- **Evidence:** Blender `E/Blender/Sheets/LabBoom-Turnaround.png`, side cell: a white square fills the tip plate. Blender `E/Blender/Sheets/ArrayMast-Turnaround.png`, front: the feed is a white box. Software preview `A3/d-dock-close-Dock-BuildFrame-native.png`: pale cubes at about x 150, y 340; x 450, y 345; x 510, y 70.
- **What the player sees:** unexplained glowing cubes; a light with no fitting.
- **Likely cause:** mesh (a `lamp` face with no housing), high confidence.
- **Severity:** minor.
- **Exact proposed change:** recess each lamp face 0.15 m into a 0.2 m bezel in `truss` or `panel`, and split faces over 1 m with one dark mullion. On `LabBoom`, replace the 3 m square with a dark aperture and a 0.5 m lamp ring. About 24 vertices a lamp.
- **Disciplines:** Blender artist.
- **Effort:** S.
- **Risks:** a lamp's point light must stay 0.25 m clear of the new bezel.
- **Acceptance test:** a `star` close-up of each lamp shows a rim of non-lamp material on all sides.

### A3-13 Thin members break up at one sample a pixel
- **Asset:** `ShipyardBay`, `LabBoom`, `ArrayTip`, `ArrayMast`, `CommandCap` whips, `Collar` rods, `ShieldCoil`.
- **Scene:** every base view; worst on the phone.
- **Evidence:** Software preview `A3/p-full-1x-vs-msaa4-x2.png` (two-times enlargement; native pair in `A3/p-full-1x-vs-msaa4-native.png`): left is the shipped one-sample frame, right is my frame with the mesh pass at four samples. Shipyard at x 250 to 330 against x 985 to 1,065, y 620 to 830: dots become beams. Command radiator column at x 225 to 255 against x 960 to 990, y 295 to 400: five lines separate.
- **What the player sees:** lattices that sparkle and dot; with four samples, a station that looks built.
- **Likely cause:** camera/shader (multisampling off) and mesh (members thinner than a pixel), high confidence for the software preview; the device result is unverified.
- **Severity:** major on the phone.
- **Exact proposed change:** either ship the pipeline's four-sample path for the station pass (the owner's open decision), or hold a floor of 1.4 m on any member of a part that is only ever seen at full-station scale. Both together are best. Four samples do not fix Depot occlusion, Lab spacing or the Dock: A3-02 is still needed.
- **Disciplines:** engine developer; Blender artist.
- **Effort:** S to switch on, plus a device measurement; M for the meshes.
- **Risks:** frame time, memory and battery for four samples on an ARM64 tablet are unmeasured.
- **Acceptance test:** a device capture of the full station on a phone-sized window with no member broken along its length, at the frame time the owner accepts.

## 5. The seat's required work

### 5.1 The modular kit

The kit shares one palette and one spine radius (7.0 m), and that is all it shares. It speaks three form languages: hard-surface drums and lanterns (Keel, Command, Habitat, Dock, Lab); stick lattice with node blocks (Collar, BuildFrame, Shipyard, Array mast); and bare primitive discs wherever one part meets the next. Module heights (3, 8, 12, 12, 13, 14, 20, 24, 24, 36, 40, 42, 44 m) follow no grid, which is why the build frame has to stretch.

| Family | Reusable | One-off | Where the grid or socket logic breaks |
|---|---|---|---|
| Foundation | `Collar`, once an empty site | `Keel` | Keel top has 24 sides, Collar 8; three collars repeat in phase (A3-06, A3-07) |
| Depot | `DepotTier` a tier, `DepotTank` twice a tier | none | the 60 degree turn hides tanks; tank feed is a bare bar (A3-02) |
| Shipyard | `ShipyardBay` a level, `ShipyardEnd` at both ends | none | the only family with no spine; end plates carry a central disc that mates with nothing in the bay (A3-08) |
| Habitat | `HabitatRing` a level | none | flange phase -150 against the Dock's -165; radiators stack in one plane |
| Dock | `DockHub` and `DockArm` a level | none | hub is the Lab's drum (A3-10); arm count hidden by ships |
| Command | `CommandDeck` a level | `CommandCore`, `CommandCap` | hexagon neck on 8- and 12-sided flanges; inside the family the 20.0 m and 21.4 m hexagon interface works well |
| Lab | `LabBoom`, up to three | `LabCore` | boom sockets 5.5 m apart; the Cap's whips stand beside the drum |
| Array | `ArrayMast` a level | `ArrayTip` | 4.0 m base on a 7.0 m flange; triangular lattice turned 90 degrees a mast |
| States | `BuildFrame` (stretched), `ShieldCoil` (one a level) | none | frame radius fixed at 34 m against modules reaching 38 to 55 m (A3-01); coil joins nothing (A3-09) |

The Command family is the model for the rest: a one-off head, a repeating middle and a one-off cap that share an interface designed as a visible reveal. The Dock, Lab and Depot would gain most from the same treatment.

### 5.2 Join table

All Blender frames are clay unless named `star`; each is in `A3/`.

| Seam | Picture | Result |
|---|---|---|
| Keel to Collar | Blender `J01-Start-Keel-Collar-clay.png` | pass; 24-sided drum under 8-sided plate, step up to 0.5 m |
| Collar to Collar | Blender `J01`, `J02-Start-Collar-Core-clay.png` | pass; identical, in phase |
| Collar to CommandCore | Blender `J02`, `J03-Start-Core-underside-clay.png` | pass, with fault: octagon overhangs hexagon neck up to 0.9 m |
| CommandCore to CommandCap | Blender `J04-Start-Core-Cap-star.png` | pass |
| Keel to CommandCore (founding) | Software preview `t-founding-dark-station-native.png` | pass |
| Keel to DepotTier | Blender `J05-Full-Keel-Depot-clay.png` | pass |
| DepotTier to DepotTier, with tanks | Blender `J05` | pass; tanks 1 m apart, never touching |
| DepotTier to ShipyardEnd | Blender `J06-Full-Depot-Shipyard-clay.png` | pass |
| ShipyardEnd to Bay to Bay | Blender `J06`, `J07-Full-Shipyard-Habitat-clay.png` | pass; 0.28 m overlap is hidden; no spine (A3-08) |
| ShipyardEnd to HabitatRing | Blender `J07` | pass; ring 2 m above the plate, tight at the corner blocks |
| HabitatRing to HabitatRing | Blender `J07`, `J08-Full-Habitat-Dock-clay.png` | pass; 4 m gap |
| HabitatRing to DockHub | Blender `J08` | pass; flanges 15 degrees out of phase |
| DockHub to DockHub; DockArm root | Blender `J08`, `J09-Full-Dock-Command-clay.png` | pass; arm sunk 1.3 m into the hub |
| DockHub to CommandCore | Blender `J09` | pass; hexagon neck on 12-sided flange |
| CommandCore to Deck to Deck to Cap | Blender `J09`, `J10-Full-Command-Lab-clay.png` | pass; clean 1.4 m reveals |
| CommandCap to LabCore | Blender `J10` | pass; whips 1.3 m clear of the drum, no contact |
| LabCore and LabBoom roots | Blender `J10`, `J11-Full-Lab-Array-clay.png` | pass |
| LabCore to ArrayMast | Blender `J11` | pass; 4 m plate on 7 m flange |
| ArrayMast to ArrayMast | Blender `J11`, `J12-Full-Array-Tip-clay.png` | pass; lattice phase mismatch hidden by the plate |
| ArrayMast to ArrayTip | Blender `J12` | pass |
| BuildFrame round Habitat 1 | Blender `S02-BuildFrame-Habitat1-clay.png` | **fault**: radiators through struts |
| BuildFrame round Command 2 | Blender `E/Blender/Standard/FamiliesKeelCollarFrame.png` | **fault**: radiators through the frame |
| BuildFrame round Shipyard 3 | Blender `S01-BuildFrame-Shipyard3-star.png`; Software preview `t-building-frame-native.png` | no crossing seen; **fault** of reading: frame and yard merge, blocks stretched 6.6 times |
| ShieldCoil to station | Software preview `t-full-shield-station-native.png` | no join: the coils float |

### 5.3 Level as a count

Read from the review's full station (Array 4, Lab 3, Command 5, Dock 5, Habitat 6, Shipyard 3, Depot 6, Shield 5). Phone: Software preview `A3/p-full-station-native.png`, its enlargement `A3/p-full-station-x3.png`, and `A3/p-full-shield-native.png`. Tablet: Software preview `A3/t-full-station-native.png` and `A3/t-full-shield-coil-native.png`. The last column is my extra frame with four samples, `A3/p-full-msaa4-station-native.png`.

| Family | What is counted | Phone, as shipped | Tablet | Phone, four samples | Why it fails |
|---|---|---|---|---|---|
| Array | dishes | marginal: three or four blobs for 4 | yes | better: dishes separate | dishes overlap along one mast line |
| Lab | booms | no | hard | no | booms 4 px apart and under a pixel thick |
| Command | decks, radiator pairs | roughly | yes | yes: five radiator lines | works: one pair a deck, in a column |
| Dock | arms | no | only through the ships | no | ships at the berths cover hubs and arms |
| Habitat | rings | roughly | yes, six | yes | works: one lit band a ring |
| Shipyard | bays | no | plausible, three | plausible | no bay boundary; braces under a pixel |
| Depot | tanks | no: four or five of six | no | no | tanks spiral behind the spine |
| Shield | coils | no: a broken line | yes, five | not taken | 1.7 m dark tube on a dark sky |

Three of eight families count on the phone as shipped (Array only just), five of eight on the tablet. The two that work, Command and Habitat, share a method worth copying: one bold, lit, horizontal feature a level, repeated in a clean column.

At Command 1 there is nothing to count and the station reads at once (Software preview `A3/t-start-station-native.png`): head, three sites, foot.

## 6. Trailer, release, first fixes

**In a trailer today:** arrival shot 7, the Core from the side with the ship on its lock (Software preview `A3/t-arrival-07-side-105-CommandCore-native.png`), cropped above the collars; the upper station from the dock shot, Array over Lab over Command (Software preview `A3/d-dock-close-Array-Lab-Command-native.png`); the full spire on a tablet as a silhouette (Software preview `A3/t-full-station-native.png`). Each needs a device capture first.

**What would hold back release:** radiators through the build frame (A3-01); a station that cannot be counted on a phone (A3-02); the upside-down lock lettering if any shot shows it (A3-05); the collars under the hero (A3-06).

**What I would fix first, in order:**
1. A3-05, the door UVs: an hour's work that removes an error from the hero.
2. A3-04, one metric for windows and decals: UV work that changes how large the whole station feels.
3. A3-01, the build frame: the only seam fault in the join table.
4. A3-02 with A3-08 and A3-09: Depot turn, Lab sockets, Shipyard members, Shield band.
5. A3-06 and A3-03: the start view, collars first and then the Core's hero pass.

Net vertices for all of it: about +2,000 on the Core, +200 for lamp bezels, about -1,400 on the Collar (estimates), which stays inside the current 100,000 setting.

## 7. Unverified and open

**Needs a device.** Lamp point lights and their shadows on every part; the four-sample path's frame time, memory and battery; whether thin members shimmer in motion; the cost of up to ten extra draws for a tiled build frame.

**Needs a frame that had not landed.** Arrival shots 8 and 9 (is the lock door in frame at 159 to 186 px a metre?); `t-command4` (collars beside decks); `t-mid`; `t-full-dark`, `t-recovering`, `t-lost` (state by light on the full station); `t-full-turned-1800`. A full Dock with no ships at phone size is in no frame.

**Not verified by eye.** The mirrored mapping of text tiles other than the two lock doors (winding sign only). Dock arm and Lab boom azimuths in the assembled station against the build frame's members. Today's Shipyard brace width in metres. Whether a hull is ever drawn inside a Shipyard bay.

**For the lead or the owner.**
- Is a free-flying Shield coil intended by D310, or may it have stays?
- May `DepotTier`'s documented 60 degree turn change to 0 so that tanks can be counted?
- May the `Collar` change its post count, given that it is the start view?
- The four-sample decision: my software-preview pair says it is the single largest gain for the station's lattices on a phone, and it is unmeasured on a device.

**For another specialist.** C5 and C7 for all 18. The 84, 96, 144 and 24 open edges reported in `E/Inventory.md` for `Keel`, `DepotTank`, `HabitatRing` and `ArrayMast`: I saw no hole in any picture, and did not look for back faces.
