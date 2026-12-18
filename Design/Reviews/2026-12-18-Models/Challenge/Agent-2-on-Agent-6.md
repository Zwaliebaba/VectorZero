# Agent 2 on Agent 6: the hulls

Seat: spacecraft artist. I read Agent 6's report and `Evidence/Agent6/`, no other agent's. A bare file name is in `Evidence/Agent2/`. Every picture is **Software preview** unless marked **Blender**. My report stays as filed; section 5 says what I now correct in it.

**New evidence of mine** is listed, with crop boxes, cameras and figures, in `Evidence/Agent2/Measurements.md` section 9. Crops A to H below are the tiles of `Challenge-arrival-06-07-09-10-seatship-native.png` (new tablet arrival frames and the phone hand-over). Two new **Blender** frames of the Raider, `Challenge-Raider-yaw35-star.png` and `-black.png`, are reduced to the phone's size in `Challenge-Raider-phone-sizes-noseon-vs-yaw35.png`.

## 1. Finding by finding

| Finding | Verdict | My evidence | The proposed change, tested as form |
|---|---|---|---|
| A6-01 bell and bare faces | AGREE WITH CHANGE | Shot 8 crop: sixteen flats, a double lip, plain blocks above. My A2-01, in a second shot. | 48 sides: yes. The figure is low: the bell alone is +608 vertices. Insets 3 to 5 cm deep are under a pixel at shot 2's 20 to 26 px/m, and every 2 to 3 m they are even detail: use 0.12 m steps at the two module joints. See 2(c). |
| A6-03 Settler through its neighbours | AGREE | `t-full-dock-close-ships-native.png`, right cluster: survey dishes inside the Settler's tank zone. By bounds: dish radius 9.95 m plus tank reach 16.75 m is 26.7 m on arms 24 m apart: 2.7 m deep, A6's figure. | The rule is the right fix: the drum alone (15.15 m radius) leaves 8.85 m for a neighbour, and only the Freighter (5.4 m) fits. No hull change solves it. See 2(d). |
| A6-05 seat's ship lost at home | AGREE WITH CHANGE | Crop G (phone hand-over): lost, the callout's dot on its tail. F (tablet): reads. H (dark Command): reads well. | Move the anchor: yes. Lamp strips: changed. See 2(a). |
| A6-06 raiders are specks | AGREE WITH CHANGE | My `p-siege` crops; the Blender size sheet. | Distance: yes, and my own test favours it over my yaw. Lights 8 to 2: yes. See 2(b). |
| A6-10 hero in shade | AGREE | Crop E (95 s): a black shape and a white disc. Crop C (107 s): dark body, one lit nose facet. All four of the ship's lights sit at z = -6 m beside the canopy, so none reaches the stern or the aft flanks. | Device first. Then move the outer pair to the radiator boom tips (y = +/-7.6, z = 7.7), the one place with 5 m of stand-off. An emissive strip lights only its own face and will not lift the body; lit port rows (my A2-02) add dots of light at no light cost. |
| A6-11 white paper disc | AGREE WITH CHANGE | `Challenge-t-arrival-05-bell-075-bell-native.png`: a hard white disc about 218 px across. | Form can answer it inside the pipeline: a dark core-support web just downstream of the face (a ring and six 0.08 m spokes, `panel`, about 150 vertices). Each bar is about 12 px, black on white: a furnace seen through its grid. Unverified: that the glow pass is depth-tested, and that `MakeExhaust.py` ignores the web. |

## 2. Reconciled changes

**(a) The seat's ship at home.** In CommandCore's box of `p-full` and `t-full` a lit lamp face is (241,211,162) and the sunlit wall (203,192,174): 21 levels of brightness apart, where A6-05's test asks 60. Sunlit accent on the GuardShip's band is (127,150,158) (brightest quarter of its pixels, `d-dock-close-guard-native.png`): 47 levels below such a wall, with a change of hue. Against a dark Command the ship already reads (H). So amber is weakest where the ship is lost, and it is the colour of Command's own window band. The booms are 0.44 m wide (0.4 px on the phone), and from home the roof faces the camera (F, H): the dorsal boom is foreshortened, the ventral one hidden. I would sign:
1. Move the callout's anchor off the lock (A6).
2. Accent on the nose's first 5 m and both tanks, a 1 m `panel` band behind the tip (mine): the mark for a sunlit wall.
3. One lamp mark for shade (A6's, changed): a trough 1.2 m wide (a whole pixel at the phone's 0.89 px/m) and 6 m long on the dorsal box aft of the flight deck, in 0.5 m cells so the hero shots show a row of lights. None on the booms.
4. Tests: A6's 60 levels against a shaded wall, my 12 accent pixels against a sunlit one, no interface mark in the box.

**(b) The raider.** By my derivation (`Measurements.md` section 8) a raider 700 m off is 57 px on the phone (53 to 62 px for 800 to 600 m; 112 to 130 on the tablet), a little under A6's figures. On the Blender sheet, nose-on at 57 px is a fanged mask unlike any friendly; my 35 degree yaw gives a spiky dart with the prongs across the pod, not the trident I claimed. **I withdraw the yaw.** I would sign:
1. Owner's decision: stand-off 600 to 700 m, nose-on kept.
2. At either distance: pale `hull` caps on both nacelles and the pod's front face, `accent` off (mine): three dots at 3,000 m, the mask's eyes at 700 m.
3. Lights 8 to 2 (A6). All eight ring the nacelles at z = 9.3 m; keep one ahead of each nacelle cap, inboard, washing the faces shown nose-on.
4. If the distance stays: an interface mark (A6).

Unresolved: whether the hull is dark on a device; the preview leaves out its eight lights.

**(c) The bell.** One scope, the SeatShip's hero pass, one part, one draw: bell at 48 sides over its whole length on the same profile, thinner lip (+608 vertices); tanks at 32 sides (+1,040; at 24 the caps still err by about 1.3 px in shot 5, derived); a thrust frame and feed lines for the stern blocks (about +300); two 0.12 m ring steps, one hatch and eight thruster blocks in place of even insets (about +450). **One figure: about +2,400 vertices, 97,400 of the 100,000 setting.** It replaces my +1,500 and A6's 300 to 600; the canopy (A2-02) and the web of A6-11 are separate and small. The lead reruns `MakeExhaust.py` and `Check.py`.

**(d) The Settler.** No conflict; I sign both: A6's berth rule, with the line as the place a Settler waits when no clear arm exists, and my hull changes. My 31 m nose plate (radius 15.5 m) sits 116 to 117 m out, beyond a Freighter's 110 m, and 15.5 + 5.4 m is under 24 m: it adds no crossing under the rule. The heap is the berth's; the bells that run 0.29 m into each other are the hull's.

## 3. C1, where we differ

- **SeatShip 2 v 3: hold.** A6 averages the film's side view (crop A, a clean dart) with home; I score home, where A6 too has it lost on the phone.
- **SurveyShip 4 v 3: different things; hold.** Mine is the form, named cold at once; A6's is its 4 mm on the phone and the heap of A6-03.
- **GuardShip 4 v 3: hold.** A "small dark wedge at 51 px" is still a wedge with a nose and a roof.
- **Freighter 3 v 4: hold.** A6 measures that it can be seen; nose and tail cannot be told, and cold I named it the trader twice.
- **Settler 3 v 4: I move to 4.** Lit, its ends differ (`d-dock-close-settler-native.png`) and it berths tail-in; I had already rated the mirror minor.
- **Trader 3 v 4: different things; hold 3.** A6 counts the merge into Command under C6; I count it, and the role swap with the Freighter, under C1.

## 4. A6's C6 scores and verdicts

Agree: SeatShip 2 (substantial rework); SurveyShip 3, GuardShip 3, Trader 3 (polish; the Guard's 705 crossings are the Settler's berth, not its hull); Settler 2 (polish, the berth's fault; add the bells); Raider unverified (rework of how it is shown, and of its front faces). **Disagree on the Freighter's "passes in use":** it reads, but at 490 x 205 px (`d-full-dock-close-freighter-native.png`) its cab is a van's and a back-facing strip lies under the windscreen: C6 3, polish.

## 5. What the new frames change in my own report

- `t-arrival-07-side-096` (A): the hull's best view. In it the radiator pair, dark gridded squares on a mast above and below the hull, reads as a satellite's solar wings: A2-04 is stronger, and is in the film's best frame. No score moves.
- `t-arrival-08-upbell-109`: A2-01 again, in a second shot. `-06-behind-095`, `-07-side-107` (E, C): a black hull; lighting, outside my categories. No change.
- `t-arrival-09-control-124`, `-10-up-7000`, `p-arrival-10-up-7000` (H, F, G): **a correction to A2-03.** "At every size" was too wide: against a dark Command and on the tablet's hand-over the ship reads; it is lost on the phone and at a full station.
- **The wreck** (`t-arrival-03-wreck-031/033/035`). Sunlit: pass. Not opened or stripped: pass. Tumbling: still unverified: three stills show about 10 degrees of turn, and no motion sequence of the wreck exists.
- **A6-02 changes one line of my read.** At A6's threshold I count 8, 15 and 13 amber pixels on the tablet (3 on the phone), not the "one or two" in my report: my colour match was too narrow. The largest group, 7 pixels, sits at the dish's feed, where the eye goes. The wreck still does not read as opened or stripped, but it shows a light on a ship that carries none. I agree with A6-02 and its shader line; my A2-06 would shrink the count, not remove it.
