# Agent 6 on Agent 2: the challenge round

**Read:** Agent 2's report and `Evidence/Agent2/` only. **Evidence:** no new frame (Blender 0 of 6; Software preview 0). Each figure is a projection of a `.glb`'s vertices through a filed Software preview frame's own clip matrix, or a pixel count on that frame; tables in `Evidence/Agent6/Challenge-*.txt`. Every picture cited is **Software preview**. Nothing here is a lamp-light, shadow or device figure.

## 1. The findings

**A2-01, the bell: AGREE WITH CHANGE.** One defect, one set of numbers: 16 chords of 122 px, corners 6.0 px off the circle on the tablet and 2.8 on the phone, on screen for 24.2 s (`Agent6/t-arr05-072-bell.png`, 72 s; `Agent6/t-arr08-109-bell.png`, 109 s; `Challenge-Bell.txt`). A2's 114 and 5.6 px are the same measure. At 48 sides the error is 0.67 px: gone (1.5 px at 32). Tanks at 24 sides: 5.5 px falls to 1.4.
**(c) A2's vertex figure is right; my filed "300 to 600" was low.** The bell holds 304 vertices, its ring 128, each tank 312: the side counts alone add 1,488. My changes:
1. The thrust frame is a second pass: from shot 5's camera the bell hides all within 1.3 to 1.5 m of the axis on the near side and 2.8 to 3.1 m on the far side.
2. Nothing thinner than 0.3 m alone against the sky: A2's 0.15 m lines and 0.2 m legs are 1.5 and 2.0 px in shot 7 on the tablet, the sizes that crawl in A6-09.
3. `Tools/StationModels/MakeExhaust.py:70` holds `cos(pi / 16)`; it must follow the side count, or the hot face stands 1.2 px short of the throat.

**A2-02, the bare hull and the canopy: AGREE WITH CHANGE.** The loft fills shot 2 for 17 s, and A2's parts show there: a pane is 28 x 19 px on the tablet, 13 x 9 on the phone (`Agent6/x4-p-arrival-02-hollin-020.png`). Two conflicts:
1. The canopy is the ship's lit mark: 1,598 px in shot 7 at 96 s, 800 of them amber (`Agent6/t-arr07-096-ship-x2.png`, native beside; `Challenge-Canopy.txt`), and 153 px at the phone hand-over. A2's three panes are 9 x 6 px each in shot 7 and under a pixel at home. **Reconciled:** cut the canopy as a shape; keep its light as rows of panes round the flight-deck band, in the emission image. Test: 400 amber px in shot 7, 40 at the phone hand-over (81 today).
2. The 0.3 m nose boom is under a pixel at home on the phone and takes 3 of the 5 m of A2-03's tip. **Reconciled:** the nose stays solid.

**A2-03, the ship at home: AGREE on the defect, CHANGE the fix (a).** "Cream on cream" is exact: at a full station the nose's pixels are 141 of 255 against 139 round them on the phone, 142 / 142 on the tablet, 141 / 141 on the desktop (`Challenge-SeatMarks.txt`). D302 keeps true scale. Tested:
- **Nose tip to `accent`: works, with A2-10.** 15 px on the phone (0.25 x 0.38 mm), 52 tablet, 88 desktop, beside 95 cream pixels and 3 blue. But the phone frame already shows 685 accent-blue pixels (Guard 161, Settler 92, Freighter 70, Trader 68): the tip names the ship only if `accent` is reserved.
- **Tanks to `accent`: no help at rest**: their pixels are dark on every device (30 against 42). They show in the Dock shot.
- **A 10 m stand-off: DISAGREE.** It moves the ship 2 px on the phone at a full station, 6 px at hand-over (`Challenge-StandOff.txt`), and costs the lock staging of shots 7 and 8.
- **My own 0.5 m spine strip (A6-05)** is 0.4 px wide on the phone: withdrawn.

**Reconciled:** (1) interface first: take the callout dot off the ship's tail ((503,591) of `Agent6/x2-p-arrival-10-up-7000.png`) and mark the seat's ship on the callout layer; (2) A2's solid `accent` tip, with A2-10; (3) no stand-off; (4) no cut to the ship's lamps or glass before a device frame shows what its four lamp lights add at home.

**A2-04, the radiators: AGREE WITH CHANGE.** Section 4.

**A2-05, the raiders: AGREE WITH CHANGE (b).** `p-siege` and `t-siege` confirm A2: every nose points at the axis (dot product +1.00) from 2,930 to 3,034 m, and the 50 m hull spans 5 px on the phone (`Challenge-Siege.txt`). But "dark" is not the fault: each raider has 32 to 42 px over 82 of 255, and the stars beside it peak at 13 to 19. It is seen and has no shape (`Agent6/p-siege-raider1-x6.png`, native beside). Pale caps alone are 3.2 px discs: still lost on the phone. With today's camera:

| Raider 0 | Phone: box, hull length | Tablet |
|---|---|---|
| today | 21 x 11, 5 px | 43 x 24, 10 px |
| yaw 35 degrees, 3,000 m | 30 x 11, 18 px | 63 x 23, 38 px |
| yaw 35 degrees, 1,500 m (A2) | 51 x 19, 32 px (4.6 mm) | 106 x 40, 66 px |
| yaw 35 degrees, 800 m | 74 x 33, 49 px (6.6 mm) | 155 x 73, 104 px |
| no yaw, 800 m (A6-06 as filed) | 51 x 36, 26 px | 106 x 79, 60 px |

The last row corrects my filed "60 to 70 px" and "125 to 150 px". **Reconciled:** A2's alternating yaw, pale leading faces and no `accent`; my lamp lights 8 to 2. The distance is the owner's: 1,500 m is marginal on the phone, 800 m reads. Nearer raiders drop down the screen (centre y 194, 421, 671) into the station and its callouts, so their heights must be reset too. If the distance stays, the phone needs the interface mark. One raider already stands under a panel of Command, 4 px from its frame, and reads as a fitting (`Agent6/p-siege-raider3-x6.png`).

**A2-06, scale told by vehicle parts: AGREE WITH CHANGE.** It reaches the player at 3 px/m and over: the Dock shots on desktop and tablet (`Agent2/d-dock-close-guard-native.png`: a windscreen) and the wreck in shot 3. On the phone at rest (0.75 to 0.85 px/m) an 8 m canopy is 6 px and a 4 m lamp 3 px, and those lit faces are all that says a hull is crewed; A2's 1.2 m pane is 1 px there and a 0.6 m lamp 0.5 px. **Reconciled:** A2's pane limit stands, with the rows in the emission image, where small sizes average them to a band, as the Settler's do (`Agent6/p-full-ships-x4.png`, right, native beside). A lamp face may be 0.6 m wide but 1.5 m long. No hull loses over half its lit pixels at rest without a device frame.

**A2-08, the Freighter's ends: AGREE WITH CHANGE.** My mirror test confirms it: the side outline flipped end for end matches itself 0.86 over the end fifths at 94 x 10 px; the Guard's ends match 0.36 (`Challenge-MirrorTest.txt`). With A2's changes made in memory (`Challenge-MirrorTest-Proposed.txt`), the missing aft pair moves the ends to 0.77 from the side and from 0.48 to 0.29 from above; the long bells change nothing (0.86) and the drum cab little (0.84). So the gap is what reaches the player: a waist 11.6 px long and 9 px deep each side from above. The 0.15 m bevel is 0.66 px in the nearest game view: leave it. **Sign:** the gap first; cab and bells with it, for the Dock shots.

**A2-09, the Trader: AGREE WITH CHANGE.** At Command the spheres lie inside Command's outline (`Agent6/t-dock-close-ships.png`). On the line the same hull is the fleet's clearest small read: three 17 px beads, cream, blue, cream (`Agent6/p-full-ships-x4.png`, upper right). So the berth is the fix. Two changes: (1) one berth rule with A6-03: the first free place whose neighbours pass the pair test (a Trader crosses a Settler, `Agent6/Overlap-pairs.txt`); with no Dock, Command's face is the only berth. (2) If `accent` leaves the middle sphere (A2-10), give it `panel`: the light, dark, light rhythm tells the Trader from the station's tanks.

## 2. Reconciliation (d): the Settler, A2-07 against A6-03

No conflict; both are needed. A 31 m nose plate crosses no neighbour in `p-full` (3.1 m clear of the Trader), and on arms 24 m apart it crosses only another Settler, a pair my rule already bars (`Challenge-SettlerPlate.txt`). One caution: edge-on the 0.9 m plate is 0.8 px wide on the phone, and the Settler's mirror figure moves only from 0.80 to 0.76. A2-07 fixes the Dock shot, not the rest view.

## 3. C1, and the seven hull verdicts

- **SeatShip, 3 v 2: move to 2.** No contrast at rest on any device. My 3 credited the film; the stricter use rules.
- **SurveyShip, 3 v 4: hold; different things.** A2 scores the hull alone (ends match 0.34: I agree). I score it berthed: 44 px, 4.0 mm, marginal on phone and tablet. The cure is A6-04.
- **GuardShip, 3 v 4: hold; different things**, the same way: 51 px, 4.6 mm on the phone.
- **Freighter, 4 v 3: move to 3** (mirror 0.86).
- **Settler, 4 v 3: move to 3** (mirror 0.80).
- **Trader, 4 v 3: hold 4.** Clear on the line; the loss at Command is in my C6 (3).

**Hull verdicts:** I agree with all seven. My Freighter moves from "unverified (passes in use)" to **polish**. None is a rebuild.

## 4. The lead's question: do the radiators read as solar arrays?

**Yes, wherever a panel is a resolved rectangle, about 20 px and up.** On the ship: shot 2 (9 to 26 s), each panel 100 x 203 px on the tablet and 46 x 93 on the phone (`Agent2/t-arrival-02-hollin-020-seatship-native.png`); shot 7 (95.5 to 108 s), 56 x 43 px (`Agent6/t-arr07-096-ship-x2.png`). On the station, which A2 did not review: the Keel's four slabs at a young station on the phone, about 110 x 47 px each (`Evidence/Preview/Gameplay/p-siege.png`, below y 575). Docked, the ship's panels are edge-on, 1 x 5 px on the phone: nothing. In shot 7 the grid is not resolved; the read comes from the dark colour, the opposed pair and the mast, so the colour is the part of A2's change that works.

**A release matter, not taste:** D302 records "a fission reactor in place of solar arrays, and radiators" as a correction under D193, and the film and the base view show what was taken out. Not a blocker: a recolour adds nothing to the frame. **Changes:** include the station's radiators; keep slabs 0.3 m thick (0.15 m is under a pixel edge-on below 7 px/m); make the 0.12 m tubes 0.25 m or drop them (1.2 px in shot 7).

## 5. Unresolved

- **The raiders' distance:** A2 asks 1,500 m, I ask 800 m. The owner's.
- **The seat ship's stand-off:** A2 offers it; I measure 2 px and oppose it.
- **`accent` reserved or not (A2-10):** it decides A2-03's tip and the Trader's sphere. The owner's.
- **Lamp faces and the canopy's light:** A2 judges scale in the Dock shot; I hold the lit pixels at rest. Only a device frame with lamp lights settles it.
- **C1 for the Survey and Guard ships:** two numbers for two things; the lead should say which the table means.
