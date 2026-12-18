# Agent 3 on Agent 1: the station findings

`A3/` is `Evidence/Agent3/`; this round's measurements are in `A3/ChallengeMeasures.txt`. Vertex figures are my estimates unless marked measured. Five new Blender frames: `A3/C01`, `C02`, `C04`, `C05`, `C06` (`C03` joins two). The "mock" frames are primitives drawn by a scratch copy of `Shoot3D.py`: a proposal drawing, not a game file.

## Late frames, and corrections to my own report

- **"AIR LOCK" (A3-05) is in frame nowhere in the arrival.** Software preview `A3/t-arrival-08-upbell-109-lock-native.png` (shot 8, native crop): the lock is seen from its side, a plain drum with faceted hoops and square struts; its door is mated to the ship. Shot 7 sees the door edge-on (Software preview `A3/t-arrival-07-side-105-CommandCore-native.png`). In shots 9 and 10, opened at reduced size, the Core is about 6 px a metre and the letters about 1 px. **A3-05 stays minor**; fix the flip when the doors are re-cut under (d).
- Wrong in my report: `ShieldCoil` is two 0.54 m tubes, as A1 says (my "1.7 m" was the envelope with its clamps); `Collar` has 12 posts with two banded blocks each, not "eight with three"; `BuildFrame` has no lamp face and no light (A3-12 listed it).
- Withdrawn: lamps on the coils (D310: "no lamp"), the -165 degree phase of A3-07, the square 3.8 m window tile of A3-04, and the six-face trench of A3-03.

## Verdicts

| Finding | Verdict | My evidence | Change I would sign, and vertices |
|---|---|---|---|
| A1-04 Collar rebuild | AGREE WITH CHANGE | Blender `A3/C03-Today-vs-MockSocket-pair.png`; measured: wire net 1,164 of 2,886 vertices, 24 banded blocks | settlement (a): about -1,900 |
| A1-05 radiators | AGREE WITH CHANGE | Blender `A3/P10-Keel-body-star.png`; ten boards measured on four parts; `A3/AtlasTiles-fin-and-slat-x0.75.png`: the fin tile is four framed columns, which is the cell grid | A1's slats and manifold on the Keel (+970); slats on Core, Deck and Habitat too (+700), since the guide's rule binds all ten boards; no repaint of the shared image: map one column of the tile, fins lengthwise, at 5 m |
| A1-06 lamps | AGREE | my A3-12; lamp share over 1% on seven parts | A1's rule as written: +500 to +800, a cost missing from A1's table 5.5 |
| A1-07 decals | AGREE WITH CHANGE | `A3/DecalScale.csv`; atlas panes are 0.21 x 0.7 of a tile | settlement (d): +500 to +1,000, as A1 says |
| A1-08 lock face | AGREE WITH CHANGE | Software preview `A3/t-arrival-08-upbell-109-lock-native.png`: at about 86 px a metre the drum's 24 sides (measured) stand 3 px off a circle, and nothing says a ship docks here | settlement (e): +2,500 |
| A1-10 Shield coils | AGREE WITH CHANGE; DISAGREE on spokes | coil heights computed: 149.6, 208.8, 268.0, 417.2, 476.4 m. Those planes hold the Shipyard cage (31 m out), Habitat radiators (38 m), Command radiators (44 m) and a Lab boom (53 m): spokes and a hub ring would run through built parts, as the BuildFrame does | one flat winding 2.0 m thick and 4.0 m tall (3 px on the phone's arcs, 1.5 px at the ends), 12 housings, no spokes, no lamp: about -500 |
| A1-12 three states | AGREE WITH CHANGE | measured: frame posts 1.20 x 1.39 m, bay posts 1.19 to 1.55 m; Blender `A3/S02-BuildFrame-Habitat1-clay.png` | settlement (c): about -300 on the frame; the bay about even |
| A1-13 one surface | AGREE WITH CHANGE | material shares measured; CommandCore's chamfer bands carry the seam tile at 17 to 18.5 m a tile | (a) and (b) as written, with a size for the relief tiles: 6.0 m. Reveals are counted under A1-14, loops under A1-07. No view on the specular option |
| A1-14 sockets | AGREE WITH CHANGE | `A3/Flanges.csv`; phases measured | settlement (b): about +450 |
| Style guide 5.2 | AGREE WITH CHANGE | below | six amendments |

**The style guide as it binds the 18.** I sign its form rules, hierarchy, reveals and forbidden list. Six amendments:
1. **The share table fits no station part as measured by area**, the guide's own reference included: CommandCore is 61.0% `panel` and 29.9% `hull`; hull 45 to 70% holds on 3 of 18. State the shares on the side view, or leave out radiator boards and mating faces, and give frame parts their own band. `ShieldCoil` is 92% `panel` by D310.
2. "The widest thing is the pressure hull" fails on Keel, CommandCore, CommandDeck and HabitatRing: their boards are widest, and they carry Command's count (A1's third "Do"). Except radiator boards.
3. "A temporary thing is narrower" cannot bind a scaffold, which must enclose what it builds. Say: an empty site is narrower and quieter.
4. The 0.7 m floor is one pixel on the tablet and half a pixel on the phone. Count carriers (booms, arms, rails, mast, coil) need 1.4 m, or 0.7 m with four samples (Software preview `A3/p-full-1x-vs-msaa4-x2.png`).
5. "Every other drum is 12-sided" holds today on DockHub, LabCore and DepotTier (measured). Class the Keel's body (24 and 32 sides) and the HabitatRing (80) as smooth vessels.
6. Lights: allow a planned site's marker lamp and one lamp a Shipyard bay and a Dock berth.

## Settlements

**(a) Collar: rebuild, one design.** Targeted corrections do not solve it: with the cage gone only a 98-vertex spine is left, and a cage of any size keeps an empty site in the scaffold's grammar. The pair shows the gain: three sites count by their plates and the Core carries the frame (Blender `A3/C03`; silhouettes `A3/C05`, `A3/C06` at 1.7 px a metre). The design:
- 12-sided plates of r 7.0 m with a 0.4 m `panel` reveal, `Top` at 14 m; a 12-sided spine of **r 6.0 m** (the mock's r 5.0 looks spindly); one accent band;
- six `hull` stub arms of 1.2 m to **r 12 m**, each with a `panel` cap holding **one recessed `lamp` strip**;
- 900 to 1,100 vertices (the mock measures 792 without bevels).

*Lit:* the code already places a planned collar with lamp 1 (`BaseStation.cpp:571`), but the part has no lamp face, so the strips make this asset-only. *Readable:* the arrival draws a free site's dashed outline at the reach. *Reach:* `COLLAR_GIRTH` is {16, 23} (`BaseStation.cpp:67`); at r 12 a callout's hairline would end 4 m off the arm. **Option 1 (mine): r 12 and one constant, to about {12, 14}.** **Option 2: no code, arms to r 16**, which reads as a ladder (Blender `A3/C04-MockSocket-r16-start-clay.png`). How picking uses the reach: unverified.

**(b) Sockets.** One 12-sided socket at r 7.00 m works if a phase is fixed: **first vertex at -180 degrees**. DepotTier and HabitatRing have it, and the Core's hexagon neck shares its six vertices, so the neck stays. To change: Keel head (24 sides to 12), CommandCap head (16 to 12), ShipyardEnd's disc (7.25 m to 7.00), the flanges of DockHub and LabCore turned 15 degrees, the Collar by rebuild. Kept: Command's own hexagon joints, the Shipyard's End-to-Bay frame, the ArrayMast's 4.0 m foot. Reveal ring on each part's foot only: about +60 on nine parts, less 100 on the Keel.

**(c) Build states, merged.**
- *Asset-only:* Collar as (a). BuildFrame stays the only open lattice: ring beam and X brace deleted on the four faces that meet the X and Z axes (26 m gates for radiators and booms), plain nodes with no accent band, posts kept at 1.2 m and diagonals at 0.7 m (A1's 0.5 m is under the guide's floor). ShipyardBay: closed 2.0 m box rails, corner gussets in place of face wires, one cradle, one housed lamp strip a bay.
- *Engine:* work lamps on the frame need its instance's lamp set (`BaseStation.cpp:680-690`, placed with lamp 0 today). Tiling a 12 m frame in place of the one stretched instance is the same block, up to ten more draws, and the offline mirror.
- Plain nodes hide most of the stretch (a stretched post is only a longer post), so: asset first, tiling after.

**(d) One metric**, within 15% on both axes:

| Tile | Size | Note |
|---|---|---|
| windows | 6.0 x 2.0 m | A1's; the bands are 1.8 to 2.0 m tall on Habitat, DockHub and LabCore, and the panes are drawn to be stretched |
| CAUTION hatch | 2.4 m | A1's |
| AIR LOCK door | 3.0 m, both parts | discs re-cut from 6.12 m (Core) and 3.90 m (DockArm); the UV flip is fixed then |
| label plate; grille | 2.4 x 1.2 m; 3.0 m | A1's |
| seam and access lines | 6.0 m | added |
| radiator fins | 5 m, one column | added |

**(e) Command's lock face: one scope, +2,500 vertices** (6,424 to about 8,900). A1-08's list on the lock and its face, with the lock's two rims raised to 64 sides and its hoops to 48, so that a facet is under a pixel in shot 8. From A3-03 only the UV work on the other five faces: the metric, the seam tile, the window strip shifted on three faces. The trench and per-face fittings go: the guide keeps tertiary detail to the film face.

**(f) Scores.**
- CommandCore C3: **move to 2**, and C6 to 2. My 3 was given with shot 8 unseen.
- Collar: **move C1 and C2 to 2**, hold C3 at 2; verdict rebuild.
- Keel C1: **hold 4**. Its outline and its place are never in doubt at 73 px; the solar read is a fault of identity, so I lower my Keel C2 from 4 to 3.

## Unresolved

1. Shield coils: spokes and hub (A1) against none (me); and D310's dark, unlit coil against a count on the phone. For the owner.
2. Collar reach: r 12 with a constant, or r 16 with none. For the lead.
3. Keel C1: 4 against 3.
4. The share table needs A1's restatement before it can be an acceptance test; the thickness floor depends on the four-sample decision.

Station ledger, my estimate: Collar -1,900, lock +2,500, radiators +1,700, lamps +500 to +800, decals +500 to +1,000, sockets +450, coils -500, frame -300: **+2,950 to +3,750**, so 97,900 to 98,700 of 100,000 before the SeatShip.
