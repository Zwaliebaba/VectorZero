# Asset scorecard

Model review of 18 December 2026, revision `34d49ca7`. Every model in `GameData/Models/`, each seat's score as filed before any exchange, and the lead's score after the challenge round. The same table as data: [`AssetScorecard.csv`](AssetScorecard.csv). Both are written by [`Evidence/Tools/BuildScorecard.py`](Evidence/Tools/BuildScorecard.py) from the seats' filed scores and the lead's calls in [`Evidence/Metrics/LeadScores.json`](Evidence/Metrics/LeadScores.json).

**No model passes.** The bar is 90 of 100 with no category under 4, no open major defect, and evidence fit for the model's use. The highest score here is 70. No picture in the review is a native GPU capture, so no model could be approved today even at 90: every verdict below is provisional until device check 9 of the [technical report](TechnicalReport.md).

**Categories and weights.** C1 silhouette, orientation and readability, 20. C2 art direction, identity and family, 15. C3 construction, scale and mechanical credibility, 15. C4 geometry, shading and edge finish, 15. C5 material and response to light, 15. C6 assembly, close-ups and motion in use, 10. C7 technical integrity and performance, 10. A score of 5 is exemplary at the intended viewing distances, 4 release-ready, 3 visible polish gaps, 2 needs substantial rework, 1 placeholder quality.

**How the lead scored.** Each seat scored only its own categories. The lead's score for a category is the lowest that any seat filed, because each seat tests a different necessary condition: a bell that passes the technical seat's pixel test at play distance and fails the artist's eye at film distance has failed. Where the lead departs from the lowest score, or where the challenge round moved a score, the reason is in section 3 under the model and in [`Challenge/Reconciliation.md`](Challenge/Reconciliation.md).

**Verdicts.** *Polish*: the form stands, and the model's faults are met by the shared changes and local fixes of the [production backlog](ProductionBacklog.md). *Substantial rework*: a category scores 2 for a fault in the file, and a named part of the model must be designed again. *Rebuild*: targeted corrections cannot solve it. Polish does not mean near the bar: no model is within 20 points of it.

**Confidence.** *Medium*: the judgment rests on form, outline, assembly or texture, which the software preview draws as the game does. *Low*: it rests on what the preview leaves out or on motion that was barely seen (lamp lights, the glow pass, a siege) and waits for a device. No model has high confidence, because none was seen in a native capture.

## 1. The whole inventory

P is the primary reviewer's seat and S the secondary seats; the seats are numbered as in section 2. A score is 0 to 5; n/a means the category does not apply and its weight is left out of the total.

| Model | Status | P | S | C1 | C2 | C3 | C4 | C5 | C6 | C7 | Of 100 | Verdict | Confidence |
|---|---|:-:|:-:|:-:|:-:|:-:|:-:|:-:|:-:|:-:|--:|---|---|
| [CommandDeck](#commanddeck) | active | 3 | 4 | 4 | 4 | 3 | 4 | 3 | 3 | 3 | 70 | polish | medium |
| [HabitatRing](#habitatring) | active | 3 | 4 | 4 | 4 | 3 | 3 | 3 | 3 | 3 | 67 | polish | medium |
| [Keel](#keel) | active | 3 | 4 | 4 | 3 | 3 | 3 | 3 | 4 | 3 | 66 | polish | medium |
| [DockArm](#dockarm) | active | 3 | 4 | 3 | 3 | 4 | 4 | 3 | 3 | 3 | 66 | polish | medium |
| [Exhaust](#exhaust) | conditional | 5 | 4, 6 | 4 | 3 | n/a | n/a | 2 | 3 | 4 | 64 | polish | low |
| [Settler](#settler) | conditional | 2 | 4, 6 | 3 | 4 | 4 | 3 | 3 | 2 | 3 | 64 | polish | medium |
| [CommandCap](#commandcap) | active | 3 | 4 | 3 | 4 | 3 | 3 | 3 | 3 | 3 | 63 | polish | medium |
| [DepotTier](#depottier) | active | 3 | 4 | 3 | 3 | 3 | 4 | 3 | 3 | 3 | 63 | polish | medium |
| [DepotTank](#depottank) | active | 3 | 4 | 3 | 3 | 3 | 4 | 3 | 3 | 3 | 63 | polish | medium |
| [ArrayTip](#arraytip) | active | 3 | 4 | 3 | 3 | 3 | 3 | 3 | 3 | 4 | 62 | polish | medium |
| [ShipyardEnd](#shipyardend) | active | 3 | 4 | 3 | 3 | 3 | 3 | 3 | 3 | 3 | 60 | polish | medium |
| [DockHub](#dockhub) | active | 3 | 4 | 3 | 3 | 3 | 3 | 3 | 3 | 3 | 60 | polish | medium |
| [LabCore](#labcore) | active | 3 | 4 | 3 | 3 | 3 | 3 | 3 | 3 | 3 | 60 | polish | medium |
| [LabBoom](#labboom) | active | 3 | 4 | 3 | 3 | 3 | 3 | 3 | 3 | 3 | 60 | polish | medium |
| [ArrayMast](#arraymast) | active | 3 | 4 | 3 | 3 | 3 | 3 | 3 | 3 | 3 | 60 | polish | medium |
| [SurveyShip](#surveyship) | active | 2 | 4, 6 | 3 | 3 | 3 | 3 | 3 | 3 | 3 | 60 | polish | medium |
| [GuardShip](#guardship) | active | 2 | 4, 6 | 3 | 3 | 3 | 3 | 3 | 3 | 3 | 60 | polish | medium |
| [Freighter](#freighter) | conditional | 2 | 4, 6 | 3 | 3 | 3 | 3 | 3 | 3 | 3 | 60 | polish | medium |
| [Trader](#trader) | conditional | 2 | 4, 6 | 3 | 3 | 3 | 3 | 3 | 3 | 3 | 60 | polish | medium |
| [CommandCore](#commandcore) | active | 3 | 4 | 4 | 4 | 2 | 3 | 2 | 2 | 3 | 59 | substantial rework | medium |
| [ShieldField](#shieldfield) | conditional | 5 | 6, 4 | 2 | 3 | n/a | n/a | 3 | 3 | 4 | 57 | polish | low |
| [Raider](#raider) | conditional | 2 | 4, 6 | 2 | 3 | 3 | 3 | 3 | n/a | 3 | 56 | polish | low |
| [ShipyardBay](#shipyardbay) | active | 3 | 4 | 3 | 3 | 2 | 3 | 3 | 2 | 3 | 55 | substantial rework | medium |
| [BuildFrame](#buildframe) | conditional | 3 | 4 | 2 | 3 | 2 | 2 | 3 | 2 | 3 | 48 | substantial rework | medium |
| [Collar](#collar) | active | 3 | 4 | 2 | 2 | 2 | 3 | 2 | 2 | 4 | 47 | rebuild | medium |
| [ShieldCoil](#shieldcoil) | conditional | 3 | 4 | 2 | 2 | 2 | 3 | 2 | 2 | 3 | 45 | substantial rework | medium |
| [SeatShip](#seatship) | active | 2 | 4, 6 | 2 | 2 | 2 | 2 | 2 | 2 | 3 | 42 | substantial rework | medium |

**Why the scores bunch at 60.** Most parts fail in the same three ways, and none of the three is in the part's own form. C5 is 3 or less on every model: the palette puts four of seven materials at one value, a lit lamp stands 1.2 to 1 against a sunlit hull, and an unlit lamp looks lit. C7 is 3 on most: a quarter to a third of the set's triangles are buried inside other shells, and no device figure exists. C4 and C6 are held at 3 by members under a pixel wide at one sample a pixel and by a decal sheet with no fixed size. That is why the backlog's shared items come before most model work: they move twenty models at once.

**Four scores of 2 are not faults of the file.** The Settler's C6 (berths 24 m apart for a hull 35.4 m across: backlog B8), the Raider's C1 (three hulls of 50 m shown at 3,000 m: H7), the Shield glow's C1 (a resting level the design chose: H8) and the `Exhaust`'s C5 (a bell wall that does not answer the hot face: B1, on `SeatShip`). Their verdict is polish and their fault is in the backlog under the item named.

**The table is ordered by score, and the score is not the order of work.** The weakest scores belong to the models the player meets first and the film looks at longest: the seat's ship, the Collar, the build scaffold.

## 2. Coverage

Which seat scored which categories of which model, as filed before any exchange. **Bold** is the primary reviewer. Every model has a primary reviewer, at least one secondary reviewer, and at least four seats in all.

| Model | 1 Art director | 2 Spacecraft artist | 3 Station artist | 4 Technical artist | 5 Material and lighting | 6 Cinematic, gameplay, performance | Seats |
|---|---|---|---|---|---|---|--:|
| SeatShip | C1 2 3 5 | **C1 2 3 4** |  | C4 7 | C5 | C1 6 7 | 5 |
| CommandCore | C1 2 3 5 |  | **C1 2 3 4 6** | C4 7 | C5 | C1 6 7 | 5 |
| CommandCap | C1 2 3 5 |  | **C1 2 3 4 6** | C4 7 | C5 | C1 6 7 | 5 |
| Keel | C1 2 3 5 |  | **C1 2 3 4 6** | C4 7 | C5 | C1 6 7 | 5 |
| Collar | C1 2 3 5 |  | **C1 2 3 4 6** | C4 7 | C5 | C1 6 7 | 5 |
| DepotTier | C2 |  | **C1 2 3 4 6** | C4 7 | C5 | C1 6 7 | 5 |
| DepotTank | C2 |  | **C1 2 3 4 6** | C4 7 | C5 | C1 6 7 | 5 |
| ShipyardEnd | C2 |  | **C1 2 3 4 6** | C4 7 | C5 | C1 6 7 | 5 |
| ShipyardBay | C2 |  | **C1 2 3 4 6** | C4 7 | C5 | C1 6 7 | 5 |
| HabitatRing | C2 |  | **C1 2 3 4 6** | C4 7 | C5 | C1 6 7 | 5 |
| DockHub | C2 |  | **C1 2 3 4 6** | C4 7 | C5 | C1 6 7 | 5 |
| DockArm | C2 |  | **C1 2 3 4 6** | C4 7 | C5 | C1 6 7 | 5 |
| CommandDeck | C2 |  | **C1 2 3 4 6** | C4 7 | C5 | C1 6 7 | 5 |
| LabCore | C2 |  | **C1 2 3 4 6** | C4 7 | C5 | C1 6 7 | 5 |
| LabBoom | C2 |  | **C1 2 3 4 6** | C4 7 | C5 | C1 6 7 | 5 |
| ArrayMast | C2 |  | **C1 2 3 4 6** | C4 7 | C5 | C1 6 7 | 5 |
| ArrayTip | C2 |  | **C1 2 3 4 6** | C4 7 | C5 | C1 6 7 | 5 |
| BuildFrame | C2 |  | **C1 2 3 4 6** | C4 7 | C5 | C1 6 7 | 5 |
| ShieldField | C2 |  |  | C4 7 | **C1 2 3 4 5 6 7** | C1 6 7 | 4 |
| ShieldCoil | C2 |  | **C1 2 3 4 6** | C4 7 | C5 | C1 6 7 | 5 |
| SurveyShip | C2 | **C1 2 3 4** |  | C4 7 | C5 | C1 6 7 | 5 |
| GuardShip | C2 | **C1 2 3 4** |  | C4 7 | C5 | C1 6 7 | 5 |
| Freighter | C2 | **C1 2 3 4** |  | C4 7 | C5 | C1 6 7 | 5 |
| Settler | C2 | **C1 2 3 4** |  | C4 7 | C5 | C1 6 7 | 5 |
| Trader | C2 | **C1 2 3 4** |  | C4 7 | C5 | C1 6 7 | 5 |
| Raider | C2 | **C1 2 3 4** |  | C4 7 | C5 | C1 6 7 | 5 |
| Exhaust | C2 |  |  | C4 7 | **C1 2 3 4 5 6 7** | C1 6 7 | 4 |

Every model was scored by its primary reviewer and by at least one secondary reviewer. Seat 1 scored C2 on every model, and C1, C3 and C5 on the five models of the first screen and the film. Seat 4 scored C4 and C7 on every model, seat 5 scored C5 on every model, and seat 6 scored C1, C6 and C7 on every model. The two glow effects have four seats each; every solid has five.

## 3. Each model

For each category: the lead's score, what each seat filed (seat=score), and one sentence of evidence. A quoted sentence is the named seat's own, unchanged, from its independent report. In a quoted sentence `A<n>/` means `Evidence/Agent<n>/`, `E/` means `Evidence/`, `TT` means `Evidence/Agent4/TechnicalTable.md`, and a bare file name is in the quoted seat's own evidence folder.

### SeatShip

Active. The player's own ship: the arrival's subject, then docked at Command's lock. On screen: Arrival: always, the hero. Base: when the seat is docked there.

**42 of 100, substantial rework.** Confidence: medium. Blockers: a 16-sided bell and a flat throat that the film holds on for about 24 s (B1); a hull that is a blank loft at 900 px, with a 9.25 m canopy that makes the ship look a quarter of its size (B2). Major: not found at home without the draw list (H6); radiators that read as solar arrays (H1); inside the station's cast shadow at the burn's peak (H12). The weakest score in the set, on the film's subject.

| | Lead | Filed | Evidence |
|---|:-:|---|---|
| C1 | 2 | 1=3, 2=2, 6=3 | Lead: Seats 1 and 6 filed 3 for the docked tablet view; in the challenge round seat 6 moved to 2 and seat 2 held 2: on the phone at home the hull is named by size alone and its nose reads low. Seat 2: at home it is a cream spike 11.5 x 27 px against a cream wall with its lower half behind other ships (Software preview, `Evidence/Agent2/SeatShip-at-home-gameplay-crops-x3.png`, the pale blade at the centre of each of the four crops). |
| C2 | 2 | 1=2, 2=2 | Seat 1: needle nose, canopy and wedge are a fighter's, beside a station of drums and frames. Lineup, cell 1 against cells 2, 5, 6, 7 (Blender); `A1/t-arrival-07-side-099-x0.5.png` at (680-815, 425-500) (Software preview, half size). |
| C3 | 2 | 1=2, 2=2 | Seat 2: the canopy is 9.25 m of a 30 m ship and the stern is plain chamfered blocks with no thrust structure (Blender, `Evidence/Agent2/SeatShip-canopy-nose-clay.png` and `SeatShip-rear-clay-w12.png`). |
| C4 | 2 | 2=2, 4=2 | Seat 4: Finding A4-01 to A4-03: a 16-segment bell 6.0 px out of round with 122 px straight rim edges, a plate for a throat, 12-sided tanks: Software preview `Evidence/Agent4/Crop-t-arrival-05-bell-072-940-600-1620-1280.png`. |
| C5 | 2 | 1=2, 5=2 | Seat 5: the hero at 790 px is blank cream facets, a flat grey bell, black radiator slabs and a peach block for a lamp; 62% of its pixels sit in perfectly flat colour. `A5/t-arrival-02-hollin-020-seatship-native.png`. |
| C6 | 2 | 6=2 | Seat 6: shots 5 and 8 show a 16-sided bell and bare faces (A6-01). |
| C7 | 3 | 4=3, 6=unverified | Seat 4: No open edge, no face in another's plane, lights 0.55 m clear, but 37.2% buried, no engine empties (the numbers live in `GameApp/Arrival.h`), 0.64 texels a pixel in the bell shots: `TT`. |

Evidence: [turnaround](Evidence/Blender/Sheets/SeatShip-Turnaround.png) and [diagnostics](Evidence/Blender/Sheets/SeatShip-Diagnostics.png) (Blender); largest in play, 207 px / 27.4 mm: [d-dock-close](Evidence/Preview/Gameplay/d-dock-close.png) (Software preview); largest in the arrival, 2744 px / 363.1 mm: [d-arrival-05-bell-072](Evidence/Preview/Arrival/d-arrival-05-bell-072.png) (Software preview).

### CommandCore

Active. Command: the first thing a new player owns; the lock the seat ship docks to. On screen: Always (every base is founded with Command 1).

**59 of 100, substantial rework.** Confidence: medium. Blocker: the lock face at film distance (B3). Major: one window tile at 6.19 x 4.18 m and at 25.84 x 3.30 m on the same part (H4); radiators (H1). The rework is of one face. In play this is the strongest thing in the set.

| | Lead | Filed | Evidence |
|---|:-:|---|---|
| C1 | 4 | 1=4, 3=4, 6=4 | Seat 3: a hexagonal lantern with buttresses, radiators and a lock tunnel, unmistakable from 82 px to 1,086 px (Software preview: `A3/d-start-CommandCore-native.png`, `A3/t-arrival-07-side-105-CommandCore-native.png`). |
| C2 | 4 | 1=4, 3=3 | Lead: The art director's score stands: the six-sided mass and its one dark band are the family's reference. Seat 3's objection is to the lock and the decal sizes, which the lead counts under C3 and C6. Seat 1: it sets the station's language: plain mass, detail in one band, decks counted above it. `A1/d-full-dock-close-crop-1150` at (330-580, 210-560) (Software preview). |
| C3 | 2 | 1=2, 3=3 | Seat 1: in the film the lock is a plain three-hooped drum on two square bars against a blank wall, and one window tile is 6.19 x 4.18 m and 25.84 x 3.30 m on the same part. `A1/a1-p-arrival-08-upbell-112.png` below y = 1000 (Software preview); `A1/DecalAxisScale.txt`. |
| C4 | 3 | 3=3, 4=3 | Seat 4: It holds at 11.6 and 25 px/m (Software preview `Crop-d-start-command-1300-150-2100-750.png`, `Crop-t-arrival-06-behind-090-command-300-850-1500-1706.png`), but its lock tunnel is a bare 20-gon in the last shot (Software preview `Crop-t-arrival-08-upbell-109-lock-880-1150-1680-1690.png`: the ring edges are straight runs) and its foot is a hexagon on an octagon (`SpineJoints.csv`). |
| C5 | 2 | 1=2, 5=3 | Seat 1: the lit band is the best light in the game, a window at 5.4:1 against its surround, but 61.0% of the part is one `panel` tone, 69.2% is the blank tile, and the face shot 8 shows is a single value. The same frame below y = 1410 (Software preview); `A1/PicturedShare.txt`. |
| C6 | 2 | 3=3, 6=3 | Lead: Seat 3 moved from 3 to 2 in the challenge round: in shot 8, the film's last image, the lock is a plain drum with faceted hoops on a wall of one value. |
| C7 | 3 | 4=3, 6=unverified | Seat 4: 47.4% buried, 844 slivers with a 5 mm shortest edge, 2,499 m² of faces 15 to 45 mm over others, hull decals stretched 4.5 times at the median over 3,622 m²: `Hidden.csv`, `Topology.csv`, `Overlays.csv`, `Uv.csv`. |

Evidence: [turnaround](Evidence/Blender/Sheets/CommandCore-Turnaround.png) and [diagnostics](Evidence/Blender/Sheets/CommandCore-Diagnostics.png) (Blender); largest in play, 1086 px / 143.7 mm: [d-start](Evidence/Preview/Gameplay/d-start.png) (Software preview); largest in the arrival, 16427 px / 2173.1 mm: [d-arrival-08-upbell-112](Evidence/Preview/Arrival/d-arrival-08-upbell-112.png) (Software preview).

### CommandCap

Active. Command: the cap and its aerials. On screen: Always, on top of Command.

**63 of 100, polish.** Confidence: medium. Major: a bare 16-sided disc about 260 px across in the foreground of shot 6 for 19.5 s (B3 step 5); whips of 0.24 to 0.32 m, under half a pixel at the full station (B4). No lamp and no light of its own.

| | Lead | Filed | Evidence |
|---|:-:|---|---|
| C1 | 3 | 1=3, 3=4, 6=4 | Seat 1: a clear stepped roof, but the whips are 0.24 to 0.32 m thick: 1 to 2 px here, under half a pixel at the full station. `A1/t-start-crop-command` at (275-430, 55-130) (Software preview); `A1/Measurements.txt` section 2. |
| C2 | 4 | 1=4, 3=4 | Seat 1: plates, grilles and accent-footed masts continue the Core, and it holds the foreground of the film's best frame. `A1/a1-p-arrival-06-behind-090.png` (Software preview). |
| C3 | 3 | 1=3, 3=3 | Seat 3: with a Lab above, its whips stand 4 to 7 m up beside the Lab drum, 1.3 m clear (Software preview: `A3/t-week1-station-native.png`, a whip crossing the Lab drum). |
| C4 | 3 | 3=4, 4=3 | Seat 4: The 16-sided disc (r 7.44 m, sagitta 0.143 m) is 1.6 px on the first screen and up to 3.6 px in the behind shot (25.4 px/m at `t-arrival-06-behind-078`), where it is centre frame: Software preview `Crop-t-arrival-06-behind-090-command-300-850-1500-1706.png`, the raised disc. |
| C5 | 3 | 1=3, 5=3 | Seat 5: almost wholly the blank tile; form is carried by the facets' Lambert steps alone. `A5/t-start-station-native.png`, the roof's centre. |
| C6 | 3 | 3=3, 6=3 | Seat 6: its central drum is a bare disc about 260 px across in the foreground of shot 6 for 19.5 s (`Agent6/t-arr06-090-command.png`, top centre), and its whips are under a pixel in the base view. |
| C7 | 3 | 4=3, 6=4 | Seat 4: 41.3% buried: `Hidden.csv`. (Its whips rise 7.2 m above `Top`; I checked them against LabCore: they stand at r 14.4 m or more and the drum's foot reaches r 14.15 m, so they clear it.) |

Evidence: [turnaround](Evidence/Blender/Sheets/CommandCap-Turnaround.png) and [diagnostics](Evidence/Blender/Sheets/CommandCap-Diagnostics.png) (Blender); largest in play, 564 px / 74.7 mm: [d-start](Evidence/Preview/Gameplay/d-start.png) (Software preview); largest in the arrival, 3616 px / 478.3 mm: [d-arrival-08-upbell-112](Evidence/Preview/Arrival/d-arrival-08-upbell-112.png) (Software preview).

### Keel

Active. The truss foot of the spire, toward the body; carries the first lamps. On screen: Always: the first section of every station.

**66 of 100, polish.** Confidence: medium. Major: six dark boards on a 1.2 m spar read as a solar array on the first screen (H1); a 24-sided head on the spine (H3); a 12-sided accent ring 2.6 px out of round on the first screen. Seat 3 lowered its C2 from 4 to 3 in the challenge round.

| | Lead | Filed | Evidence |
|---|:-:|---|---|
| C1 | 4 | 1=3, 3=4, 6=4 | Lead: Seat 1's 3 is for the radiator boards, which the lead counts once, under C2. The outline itself is a clear foot for the tower at every size, as seats 3 and 6 scored it. Seat 3: body, cone shoulder, radiator pairs and leg ring read at once, and still as the spire's foot on the phone (Software preview: `A3/d-start-Keel-native.png`; `A3/p-full-1x-vs-msaa4-x2.png`, bottom). |
| C2 | 3 | 1=3, 3=4 | Seat 1: body, grille belt and accent collar belong to the family; the boards say "solar array". The same crop; `E/Blender/Sheets/Keel-Turnaround.png` (Blender). |
| C3 | 3 | 1=3, 3=3 | Seat 3: eight identical vent panels with the same grey label box, and no door, ladder or hatch to give a human scale (Blender: `A3/P10-Keel-body-star.png`, band at y 620 to 900). |
| C4 | 3 | 3=3, 4=3 | Seat 4: Its smooth 12-sided `accent` ring (r 7.39 m, sagitta 0.252 m) is 2.6 px out of round on the first screen and the cone under it shows its flats: Software preview `Evidence/Agent4/Crop-d-start-keel-1400-1150-2000-1500.png`, lower centre; `CurvedForms.csv`. |
| C5 | 3 | 1=3, 5=3 | Seat 5: the radiators are near-black slabs (58% of its pixels under 32 of 255) and the cone is plain cream; the lamp ring and grille tiles at the foot are the only material events. `A5/t-start-station-native.png`, bottom third. |
| C6 | 4 | 3=4, 6=4 | Seat 6: it carries the stack with no gap or clipping in `t-full` and holds in shot 7 (`t-arrival-07-side-096`, lower left). |
| C7 | 3 | 4=3, 6=unverified | Seat 4: 38.8% of 4,836 triangles buried, 84 open edges in three open shells, radiator tile laid 19.5 m across (26 texels/m): `Hidden.csv`, `Metrics/Topology.csv`, `UvTiles.csv`. |

Evidence: [turnaround](Evidence/Blender/Sheets/Keel-Turnaround.png) and [diagnostics](Evidence/Blender/Sheets/Keel-Diagnostics.png) (Blender); largest in play, 962 px / 127.2 mm: [d-start](Evidence/Preview/Gameplay/d-start.png) (Software preview); largest in the arrival, 1368 px / 146.5 mm: [t-arrival-06-behind-095](Evidence/Preview/Arrival/t-arrival-06-behind-095.png) (Software preview).

### Collar

Active. An empty site: the ring a module will be built on; lit while a build waits. On screen: One per free building site (the start base has three).

**47 of 100, rebuild.** Confidence: medium. Blocker: three identical cages are half of the first station and the busiest thing in the first frame (B6). 14.3% accent to say that nothing is built; no lamp face on a part that is meant to light up while a build waits. Two seats asked for a rebuild and nobody defended the cage. Seat 3 lowered its C1 and C2 from 3 to 2 in the challenge round.

| | Lead | Filed | Evidence |
|---|:-:|---|---|
| C1 | 2 | 1=2, 3=3, 6=3 | Seat 1: an outline of beads: on the phone each collar is 41 px tall and half its pixels are edges. `E/Preview/Gameplay/p-start.png` (Software preview); `A1/EdgeDensity.txt`. |
| C2 | 2 | 1=2, 3=3 | Seat 1: the loudest object in the family stands for "nothing built here" and takes 14.3% accent, eight times Command's. `A1/t-start-crop-command` below y = 370 (Software preview); `A1/Measurements.txt` section 5. |
| C3 | 2 | 1=2, 3=2 | Seat 3: a thin spine, two bare octagon plates and eight posts each carrying three blocks that nothing explains (Blender: `A3/P01-Collar-clay.png`). |
| C4 | 3 | 3=3, 4=3 | Seat 4: Its end flanges are smooth-shaded octagons of r 7.0 m (sagitta 0.533 m): 5.6 px on the first screen, three times over, against a 24-gon below and a hexagon above: Blender `Evidence/Agent4/Blender/Joint-Collar-CommandCore-clay.png`, `Joint-Keel-Collar-clay.png`; `SpineJoints.csv`. |
| C5 | 2 | 1=2, 5=3 | Seat 1: four materials alternate in 2 m pieces every few pixels, so none reads as a surface. `A1/StartStation-materials-az20-el12.png` (Blender); `A1/t-arrival-07-side-099-x0.5.png` at (370-550, 530-760) (Software preview, half size). |
| C6 | 2 | 3=2, 6=3 | Seat 3: three identical collars put 72 identical blocks under the hero, and the octagon plate overhangs the Core's hexagonal neck by up to 0.9 m (Software preview: `A3/d-start-Collars-native.png`; Blender: `A3/J02-Start-Collar-Core-clay.png`). |
| C7 | 4 | 4=4, 6=4 | Seat 4: No open edge, 18.2% buried, no overlays: `Hidden.csv`. |

Evidence: [turnaround](Evidence/Blender/Sheets/Collar-Turnaround.png) and [diagnostics](Evidence/Blender/Sheets/Collar-Diagnostics.png) (Blender); largest in play, 446 px / 59.0 mm: [d-start](Evidence/Preview/Gameplay/d-start.png) (Software preview); largest in the arrival, 744 px / 79.6 mm: [t-arrival-06-behind-090](Evidence/Preview/Arrival/t-arrival-06-behind-090.png) (Software preview).

### DepotTier

Active. Depot: a frame tier that carries two tanks. On screen: Depot level 1, 3, 5 each add a tier.

**63 of 100, polish.** Confidence: medium. Major: none of its own. Hidden by its tanks at 20 px on the phone; the 60 degree turn a tier spirals the tanks behind each other, so the level cannot be counted (H9); bare 14 m end discs. Shared: B5, H2, H11.

| | Lead | Filed | Evidence |
|---|:-:|---|---|
| C1 | 3 | 3=3, 6=3 | Seat 3: at 22 px on the phone the tier is only its tanks' carrier (Software preview: `A3/p-full-station-x3.png`, just above the Keel). |
| C2 | 3 | 1=3, 3=3 | Seat 1: dark racks and a 7.05 x 5.61 m CAUTION hatch between two plain discs: a tier of stores, finished as a cabinet between two plates. Sheet 1, left (Blender). |
| C3 | 3 | 3=3 | Seat 3: the cradle arms convince; both end flanges are bare 14 m discs (Blender: same sheet, three-quarter front). |
| C4 | 4 | 3=3, 4=4 | Lead: Seat 3's 3 is from a Blender sheet closer than any game camera. Seat 4 held 4 in the challenge round by measurement: at the part's closest view, 4.09 px a metre, a bevel on its struts would be 0.2 px wide. Seat 4: Nothing exceeds a pixel at its closest view, 4.09 px/m (12-gon drum 0.98 px, bevel median 0.31 m = 1.3 px): `TT`; Blender `Evidence/Blender/Sheets/DepotTier-Diagnostics.png`. |
| C5 | 3 | 5=3 | Seat 5: the tanks take a clean terminator, which Lambert does well on a sphere; the tier is dark trim. `A5/t-full-station-native.png`, the Depot section. |
| C6 | 3 | 3=3, 6=4 | Seat 3: tier-to-tier seams pass, but the 60 degree turn per tier spirals tanks behind each other (Blender: `A3/J05-Full-Keel-Depot-clay.png`). |
| C7 | 3 | 4=3, 6=4 | Seat 4: 28.5% buried; access-panel tile stretched 7.4 times; `Tank1`/`Tank2` sit at the origin inside the solid: `Hidden.csv`, `UvTiles.csv`, `Points.csv`. |

Evidence: [turnaround](Evidence/Blender/Sheets/DepotTier-Turnaround.png) and [diagnostics](Evidence/Blender/Sheets/DepotTier-Diagnostics.png) (Blender); largest in play, 118 px / 15.6 mm: [d-full-dock-close](Evidence/Preview/Gameplay/d-full-dock-close.png) (Software preview).

### DepotTank

Active. Depot: a storage tank on a tier socket. On screen: One per Depot level.

**63 of 100, polish.** Confidence: medium. Major: none of its own. Lamp bands as wide as the tank (H5); a faceted equator in outline; eight lights where two can show (H15); a tank cluster, not six tanks, on the phone (H9).

| | Lead | Filed | Evidence |
|---|:-:|---|---|
| C1 | 3 | 3=3, 6=3 | Seat 3: a banded sphere says "tank", but four or five of six can be found on the phone (Software preview: `A3/p-full-1x-vs-msaa4-x2.png`, y 850 to 900). |
| C2 | 3 | 1=3, 3=4 | Seat 1: a plain belted sphere is house style; its two lamp bands are bright hoops as wide as the tank. Sheet 1, middle (Blender). |
| C3 | 3 | 3=3 | Seat 3: the feed line is a flat bar leaving the cap with no valve, flange or bracket (Blender: `A3/P09-DepotTank-clay.png`, x 160 to 560, y 120 to 180). |
| C4 | 4 | 3=3, 4=4 | Lead: Seat 3's 3 is for facets seen in a Blender close-up. Seat 4 held 4 in the challenge round by measurement: at the tank's closest view the facets stand 0.27 px off the curve. Seat 4: 24 segments on r 7.78 m is 0.27 px at 4.1 px/m; its 0.17 m bevels are 0.7 px there (below a pixel: spent vertices): `TT`. |
| C5 | 3 | 5=3 | Seat 5: the tanks take a clean terminator, which Lambert does well on a sphere; the tier is dark trim. `A5/t-full-station-native.png`, the Depot section. |
| C6 | 3 | 3=3, 6=4 | Seat 3: neighbouring tiers' tanks clear each other by about 1 m and never intersect (Blender: `A3/J05-Full-Keel-Depot-clay.png`). |
| C7 | 3 | 4=3, 6=unverified | Seat 4: 43.8% buried, 96 open and 2 non-manifold edges, `truss` binds both images on 536 triangles whose UVs are one point, 107 vertices up to 0.875 m inside the tier: `Hidden.csv`, `Topology.csv`, `Uv.csv`, `Joints.csv`. |

Evidence: [turnaround](Evidence/Blender/Sheets/DepotTank-Turnaround.png) and [diagnostics](Evidence/Blender/Sheets/DepotTank-Diagnostics.png) (Blender); largest in play, 116 px / 15.3 mm: [d-full-dock-close](Evidence/Preview/Gameplay/d-full-dock-close.png) (Software preview).

### ShipyardEnd

Active. Shipyard: the foot and head plates of the yard. On screen: Shipyard built or rising: always two.

**60 of 100, polish.** Confidence: medium. Major: none of its own. Reads only as the line that closes a bay; its diagonals change their dash pattern from frame to frame under a drag (B4); flat cream lamp squares (H5). Follows H13.

| | Lead | Filed | Evidence |
|---|:-:|---|---|
| C1 | 3 | 3=3, 6=3 | Seat 3: a 3 m plate that reads only as the line closing a bay (Blender: `E/Blender/Sheets/ShipyardEnd-Turnaround.png`, front). |
| C2 | 3 | 1=3, 3=3 | Seat 1: a flat frame that ends the bays: consistent, with no identity of its own. Sheet 1, right (Blender). |
| C3 | 3 | 3=3 | Seat 3: its central disc marks a spine that the bays do not have (Blender: `A3/J06-Full-Depot-Shipyard-clay.png`). |
| C4 | 3 | 3=3, 4=3 | Seat 4: Smooth 12-sided end drum (r 7.25 m, sagitta 0.247 m): 1.5 px at `d-dock-close`, 1.9 px at `t-building` (7.79 px/m); more bare 90 degree edge (1,413 m) than bevelled (1,165 m): `CurvedForms.csv`, `Shading.csv`. |
| C5 | 3 | 5=3 | Seat 5: an open frame whose diagonals change their dash pattern from frame to frame under a drag, studded with flat cream lamp squares. `A5/p-motion-turn-00-03-shipyard-truss-3x.png`; `A5/t-dock-close-dock-native.png`, bottom. |
| C6 | 3 | 3=3, 6=4 | Seat 3: seams to `DepotTier` and `HabitatRing` pass, tight at the corner blocks (Blender: `A3/J06-Full-Depot-Shipyard-clay.png`, `A3/J07-Full-Shipyard-Habitat-clay.png`). |
| C7 | 3 | 4=3, 6=4 | Seat 4: 8 non-manifold edges; `hull` ribbed tile stretched 6.3 times over 379 m²: `Topology.csv`, `UvTiles.csv`. |

Evidence: [turnaround](Evidence/Blender/Sheets/ShipyardEnd-Turnaround.png) and [diagnostics](Evidence/Blender/Sheets/ShipyardEnd-Diagnostics.png) (Blender); largest in play, 370 px / 49.0 mm: [d-dock-close](Evidence/Preview/Gameplay/d-dock-close.png) (Software preview).

### ShipyardBay

Active. Shipyard: an open building bay. On screen: One per Shipyard level.

**55 of 100, substantial rework.** Confidence: medium. Major: 132 m of members one to two pixels wide that break into dots, and that cannot be told from the build scaffold (B4, H13). A tenth of its member area is under 0.27 m thick; seat 4 moved its C4 from 4 to 3 on that in the challenge round. It runs 0.276 m past its origin and its `Top`, into both end caps (O5).

| | Lead | Filed | Evidence |
|---|:-:|---|---|
| C1 | 3 | 3=3, 6=3 | Seat 3: the cage says "yard" on the tablet; on the phone three bays are one hatch of grey lines (Software preview: `A3/t-full-station-native.png`; `A3/p-full-1x-vs-msaa4-x2.png`, left half, y 620 to 830). |
| C2 | 3 | 1=3, 3=3 | Seat 1: a gantry in the same bars and banded nodes as the Collar and the scaffold, with a floating white cube for a work light. Sheet 2, left, at (280, 165) (Blender). |
| C3 | 2 | 3=2 | Seat 3: four thin longerons 28 m from the axis, and no spine, carry the 390 m of station above (Blender: `A3/J07-Full-Shipyard-Habitat-clay.png`). |
| C4 | 3 | 3=3, 4=4 | Seat 3: braces are flat ribbons and the gantry lamp is a bare white cube (Blender: `E/Blender/Sheets/ShipyardBay-Turnaround.png`, three-quarter front). |
| C5 | 3 | 5=3 | Seat 5: an open frame whose diagonals change their dash pattern from frame to frame under a drag, studded with flat cream lamp squares. `A5/p-motion-turn-00-03-shipyard-truss-3x.png`; `A5/t-dock-close-dock-native.png`, bottom. |
| C6 | 2 | 3=2, 6=3 | Seat 3: in the game its diagonals are 1 to 2 px wide and break into dots (Software preview: `A3/d-full-dock-close-Shipyard-Depot-native.png`, upper half). |
| C7 | 3 | 4=3, 6=unverified | Seat 4: 16 non-manifold edges, geometry 0.276 m below the origin and above `Top` (so its frame pokes into both end caps), an unread `Frame` empty, 29.4% buried: `Origins.csv`, `Joints.csv`, `Hidden.csv`. |

Evidence: [turnaround](Evidence/Blender/Sheets/ShipyardBay-Turnaround.png) and [diagnostics](Evidence/Blender/Sheets/ShipyardBay-Diagnostics.png) (Blender); largest in play, 385 px / 50.9 mm: [d-dock-close](Evidence/Preview/Gameplay/d-dock-close.png) (Software preview).

### HabitatRing

Active. Habitat: a crew ring with windows. On screen: One per Habitat level.

**67 of 100, polish.** Confidence: medium. Major: six identical radiator pairs line up into one dark wall on a full station (H1). A bare hub under a bare disc; lit glass that is flat beige (H16); eight lights where four can show (H15).

| | Lead | Filed | Evidence |
|---|:-:|---|---|
| C1 | 4 | 3=4, 6=4 | Seat 3: a banded ring with a lit window belt; six count on the tablet and roughly on the phone (Software preview: `A3/t-full-station-native.png`; `A3/p-full-1x-vs-msaa4-x2.png`, y 500 to 620). |
| C2 | 4 | 1=4, 3=4 | Seat 1: one ring, one window band, one level: the clearest count in the set, though its square dark boards repeat the solar read. `A1/d-full-dock-close-crop-1200` (Software preview); sheet 2, middle (Blender). |
| C3 | 3 | 3=3 | Seat 3: the hub is a bare cylinder under a bare disc, and the spokes carry blue blocks nothing explains (Blender: `A3/P08-HabitatRing-close-star.png`, x 400 to 900, y 240 to 520). |
| C4 | 3 | 3=3, 4=4 | Seat 3: sixteen identical roof panels, and an inner wall that is one flat band (Blender: same picture, y 150 to 380). |
| C5 | 3 | 5=3 | Seat 5: the cream and dark banding reads at full-station size; its lit `glass` is the flat beige of A5-08. `A5/t-full-dock-close-dock-native.png`, lower centre. |
| C6 | 3 | 3=3, 6=4 | Seat 3: ring-to-ring seams pass with 4 m gaps; six identical radiator pairs line up into one dark wall (Software preview: `A3/d-full-dock-close-Command-Dock-Habitat-native.png`, lower third). |
| C7 | 3 | 4=3, 6=unverified | Seat 4: 144 open edges in five open shells, 176.7 m² of `hull` lying 30 mm over `hull`, 32.5% buried: `Topology.csv`, `Overlays.csv`, `Hidden.csv`. |

Evidence: [turnaround](Evidence/Blender/Sheets/HabitatRing-Turnaround.png) and [diagnostics](Evidence/Blender/Sheets/HabitatRing-Diagnostics.png) (Blender); largest in play, 382 px / 50.5 mm: [d-full-dock-close](Evidence/Preview/Gameplay/d-full-dock-close.png) (Software preview).

### DockHub

Active. Dock: the hub a docking arm stands on. On screen: One per Dock level.

**60 of 100, polish.** Confidence: medium. Major: none of its own. `LabCore` at half height (O4); panes about 0.55 m wide, an eighth of Command's above it (H4); its flange 15 degrees out of phase with the Habitat's (H3); 43 to 52% of its triangles buried, by two seats' counts (H11).

| | Lead | Filed | Evidence |
|---|:-:|---|---|
| C1 | 3 | 3=3, 6=3 | Seat 3: 22 px on the phone and covered by the ships at its arms (Software preview: `A3/p-full-station-x3.png`, mid height). |
| C2 | 3 | 1=4, 3=3 | Seat 3: a 12-sided drum with a window belt: `LabCore` at half height (Blender: `E/Blender/Sheets/DockHub-Turnaround.png` beside `LabCore-Turnaround.png`). |
| C3 | 3 | 3=3 | Seat 3: its panes are about 0.55 m wide, an eighth of the Command's directly above (Blender: same sheet, front; `A3/DecalScale.csv`). |
| C4 | 3 | 3=3, 4=4 | Seat 3: a flat 12-sided cap and a bare bevel beneath (Blender: same sheet, top). |
| C5 | 3 | 5=3 | Seat 5: reads as a banded drum; up to a quarter of its pixels are under 16. `A5/t-full-dock-close-dock-native.png`, centre. |
| C6 | 3 | 3=3, 6=4 | Seat 3: hub and arm-root seams pass; its flange is 15 degrees out of phase with the Habitat's (Blender: `A3/J08-Full-Habitat-Dock-clay.png`; `A3/Flanges.csv`). |
| C7 | 3 | 4=3, 6=4 | Seat 4: 1,188 of 2,300 triangles (51.7%) are buried: `Hidden.csv`. |

Evidence: [turnaround](Evidence/Blender/Sheets/DockHub-Turnaround.png) and [diagnostics](Evidence/Blender/Sheets/DockHub-Diagnostics.png) (Blender); largest in play, 181 px / 23.9 mm: [d-dock-close](Evidence/Preview/Gameplay/d-dock-close.png) (Software preview).

### DockArm

Active. Dock: the arm ships berth at. On screen: One per Dock level, alternating sides.

**66 of 100, polish.** Confidence: medium. Major: two arms on one side stand 24 m apart, which lets berthed hulls cross (B8). An empty arm is a hairline on the phone (B4); lamp slabs half as wide as the lock ring (H5); "AIR LOCK" upside-down on the door (B3); 41 to 53% of its triangles buried, by two seats' counts (H11).

| | Lead | Filed | Evidence |
|---|:-:|---|---|
| C1 | 3 | 3=3, 6=3 | Seat 3: an empty arm is a hairline on the phone; arms are found through the ships at them (Software preview: `A3/p-motion-fullturn-strip-native.png`). |
| C2 | 3 | 1=3, 3=4 | Seat 1: a good working boom and lock ring, spoiled by two white lamp slabs half as wide as the lock ring. Sheet 3, lower left (Blender); `A1/d-dock-close-crop-guard-trader` at (396, 247) (Software preview). |
| C3 | 4 | 3=4 | Seat 3: six clamps round a door, a stay strut and a root sunk 1.3 m into the hub make a credible berth (Blender: `A3/P07-DockArm-door-albedo.png`, `A3/J08-Full-Habitat-Dock-clay.png`). |
| C4 | 4 | 3=3, 4=4 | Lead: Seat 3's 3 is for the upside-down lettering alone. Seat 4 confirmed the fault in the challenge round as a UV fault and counts it under C7, where this part has 3; in form, shading and edge width the arm holds at every size the game shows (rings under 0.2 px, bevels 1.1 px). Seat 4: Rings of 20 and 24 segments are under 0.2 px, bevels 1.1 px at 6.1 px/m: `TT`; Blender `Evidence/Blender/Sheets/DockArm-Diagnostics.png`. |
| C5 | 3 | 5=3 | Seat 5: 30% of its pixels are under 16 in both full-station frames; the arms are black strokes on a black sky. `A5/t-full-dock-close-dock-native.png`, the arms either side of the hub. |
| C6 | 3 | 3=3, 6=3 | Seat 6: two arms on one side stand 24 m apart, which is what lets berthed hulls cross (A6-03, `Agent6/Overlap-pairs.txt`). |
| C7 | 3 | 4=3, 6=unverified | Seat 4: 52.6% buried, including 302 `lamp` triangles; `Berth` lies on the arm's end plane (x = 55.0), so hulls touch it with their bells: `Hidden.csv`, `Points.csv`, `Joints.csv`. |

Evidence: [turnaround](Evidence/Blender/Sheets/DockArm-Turnaround.png) and [diagnostics](Evidence/Blender/Sheets/DockArm-Diagnostics.png) (Blender); largest in play, 228 px / 30.2 mm: [d-dock-close](Evidence/Preview/Gameplay/d-dock-close.png) (Software preview).

### CommandDeck

Active. Command: an added deck. On screen: Command level n gives n-1 decks.

**70 of 100, polish.** Confidence: medium. The highest score in the set. Every deck carries the same window strip in the same phase, so a dark pane runs up four decks as one column (O4); stacked decks shade each other to black; 47 to 59% of its triangles buried, by two seats' counts (H11).

| | Lead | Filed | Evidence |
|---|:-:|---|---|
| C1 | 4 | 3=4, 6=4 | Seat 3: each deck is a band with a radiator pair, countable on the tablet (Software preview: `A3/t-full-station-native.png`). |
| C2 | 4 | 1=4, 3=4 | Seat 1: a deck is a storey with its own pair of boards, so Command 5 reads as five. `A1/d-full-dock-close-crop-1150` at (370-545, 210-430) (Software preview). |
| C3 | 3 | 3=3 | Seat 3: every deck carries the same strip in the same phase, so the dark third pane runs up four decks as one column (Software preview: `A3/d-full-dock-close-Command-Dock-Habitat-native.png`, x 243 to 262, y 320 to 465). |
| C4 | 4 | 3=4, 4=4 | Seat 4: Nothing above 0.6 px at 6.28 px/m, bevel median 1.4 px: `TT`; Blender `Evidence/Blender/Sheets/CommandDeck-Diagnostics.png`. |
| C5 | 3 | 5=3 | Seat 5: the window bands read, but stacked decks shade each other to black (41% of pixels under 32). `A5/t-full-station-native.png`, the Command stack. |
| C6 | 3 | 3=3, 6=4 | Seat 3: the deck-to-deck reveal (a 1.4 m lip) passes; repetition is the visible fault (Blender: `A3/J10-Full-Command-Lab-clay.png`). |
| C7 | 3 | 4=3, 6=unverified | Seat 4: 58.7% of its triangles are buried, the highest in the set; 1,234 m² of near overlays; 512 slivers: `Hidden.csv`. |

Evidence: [turnaround](Evidence/Blender/Sheets/CommandDeck-Turnaround.png) and [diagnostics](Evidence/Blender/Sheets/CommandDeck-Diagnostics.png) (Blender); largest in play, 554 px / 73.3 mm: [d-dock-close](Evidence/Preview/Gameplay/d-dock-close.png) (Software preview).

### LabCore

Active. Lab: the core the instrument booms stand on. On screen: Lab built or rising.

**60 of 100, polish.** Confidence: medium. Major: none of its own. `DockHub`'s twin at twice the height, with the sheet's tiles spread evenly over all twelve faces: nothing says laboratory (O4, H4). Flange phase (H3).

| | Lead | Filed | Evidence |
|---|:-:|---|---|
| C1 | 3 | 3=3, 6=3 | Seat 3: a 29 px drum on the phone, found only through its booms (Software preview: `A3/p-full-station-x3.png`). |
| C2 | 3 | 1=3, 3=3 | Seat 1: DockHub's drum carrying most of the sheet's tiles at even spacing: a family member with no hierarchy. Sheet 3, middle (Blender). |
| C3 | 3 | 3=3 | Seat 3: vents, CAUTION panels and boom sockets are plausible; nothing says "laboratory" (Blender: same sheet, front). |
| C4 | 3 | 3=3, 4=4 | Seat 3: detail is spread evenly over all twelve faces under a flat stepped cap (Blender: same sheet, top). |
| C5 | 3 | 5=3 | Seat 5: cream spheres with a blue-grey middle sphere: the one place `accent` reads as a second colour. `A5/t-dock-close-dock-native.png`, centre. |
| C6 | 3 | 3=3, 6=4 | Seat 3: the Array's 4 m base plate lands cleanly on its 7 m flange (Blender: `A3/J11-Full-Lab-Array-clay.png`). |
| C7 | 3 | 4=3, 6=4 | Seat 4: 48.4% buried: `Hidden.csv`. |

Evidence: [turnaround](Evidence/Blender/Sheets/LabCore-Turnaround.png) and [diagnostics](Evidence/Blender/Sheets/LabCore-Diagnostics.png) (Blender); largest in play, 242 px / 32.1 mm: [d-dock-close](Evidence/Preview/Gameplay/d-dock-close.png) (Software preview).

### LabBoom

Active. Lab: an instrument boom. On screen: One per Lab level, at most 3.

**60 of 100, polish.** Confidence: medium. Major: three booms 5.5 m apart are broken dashes on the phone: members of 0.39 m at the median are 0.7 px on the tablet's full station (B4, H9). A lamp at the tip that is a white square several times the boom's thickness (H5).

| | Lead | Filed | Evidence |
|---|:-:|---|---|
| C1 | 3 | 3=3, 6=4 | Seat 3: three booms 5.5 m apart are broken dashes on the phone (Software preview: `A3/p-full-station-x3.png`, below the mast). |
| C2 | 3 | 1=3, 3=4 | Seat 1: boom and dish read as instruments; the lamp at its end is a white square several times the boom's thickness. Sheet 3, right (Blender); `A1/d-full-dock-close-crop-1150` at (275-310, 150-170) (Software preview). |
| C3 | 3 | 3=3 | Seat 3: the tip instrument is a 12-sided plate with a white square in it (Blender: `E/Blender/Sheets/LabBoom-Turnaround.png`, side). |
| C4 | 3 | 3=3, 4=4 | Seat 3: truss chords are hair-thin and the lamp face is a bare square (Blender: same sheet, front and side). |
| C5 | 3 | 5=3 | Seat 5: its hull carries no texture; 28% of pixels under 16. `A5/t-full-station-native.png`, the Lab section. |
| C6 | 3 | 3=3, 6=4 | Seat 3: the root seats in `LabCore`; in the game the boom breaks up at one sample a pixel (Blender: `A3/J10-Full-Command-Lab-clay.png`; Software preview: `A3/p-full-station-x3.png`). |
| C7 | 3 | 4=3, 6=unverified | Seat 4: 31.9% buried; `hull` has no image here though it has on most parts (finding A4-11): `Hidden.csv`, `Uv.csv`. |

Evidence: [turnaround](Evidence/Blender/Sheets/LabBoom-Turnaround.png) and [diagnostics](Evidence/Blender/Sheets/LabBoom-Diagnostics.png) (Blender); largest in play, 435 px / 57.5 mm: [d-dock-close](Evidence/Preview/Gameplay/d-dock-close.png) (Software preview).

### ArrayMast

Active. Array: a mast section with a dish. On screen: One per Array level.

**60 of 100, polish.** Confidence: medium. Major: a 0.25 m lattice is 0.4 px on the tablet's full station and merges with the sky (B4). The feed is a bare white box and the base ring one more large lamp (H5); the lattice turns 90 degrees a mast, so longerons do not meet; four dishes are three or four blobs on the phone (H9).

| | Lead | Filed | Evidence |
|---|:-:|---|---|
| C1 | 3 | 3=4, 6=3 | Seat 6: on the phone its dishes are white dots on a line at 23 px; on the tablet it reads (`Agent6/t-full-upper.png`, top). |
| C2 | 3 | 1=3, 3=4 | Seat 1: at once an antenna, but a lattice tower carrying a dish is a ground station's form, and its base ring is one more large lamp. Sheet 4, left (Blender). |
| C3 | 3 | 3=3 | Seat 3: the triangular lattice turns 90 degrees per mast, so one mast's longerons do not meet the next's; the base plate hides it (Blender: `A3/J12-Full-Array-Tip-clay.png`; `A3/Flanges.csv`). |
| C4 | 3 | 3=3, 4=4 | Seat 3: the feed is a bare white box (Blender: `E/Blender/Sheets/ArrayMast-Turnaround.png`, front). |
| C5 | 3 | 5=3 | Seat 5: thin members and a dark tip (41% under 16) that merge with the sky. `A5/t-full-station-native.png`, top. |
| C6 | 3 | 3=3, 6=4 | Seat 3: mast-to-mast seams pass; on the phone four dishes are three or four blobs (Blender: `A3/J11-Full-Lab-Array-clay.png`; Software preview: `A3/p-full-1x-vs-msaa4-x2.png`, top). |
| C7 | 3 | 4=3, 6=unverified | Seat 4: 24 open and 14 non-manifold edges; `truss` binds images over degenerate UVs (844 triangles); `Top` is 5.3 m above the last surface on the axis; stacked masts interleave (15 vertices inside): `Topology.csv`, `Uv.csv`, `Origins.csv`, `Joints.csv`. |

Evidence: [turnaround](Evidence/Blender/Sheets/ArrayMast-Turnaround.png) and [diagnostics](Evidence/Blender/Sheets/ArrayMast-Diagnostics.png) (Blender); largest in play, 179 px / 23.6 mm: [d-dock-close](Evidence/Preview/Gameplay/d-dock-close.png) (Software preview).

### ArrayTip

Active. Array: the tip of the spire. On screen: With the Array, on the top mast.

**62 of 100, polish.** Confidence: medium. Major: no element has the thickness to hold a pixel: 0.35 m members are 0.6 px on the tablet's full station, and the 0.20 m whip breaks into dashes (B4). The technical seat first passed it on C4 and C7, then applied its own thin-member test in the challenge round and moved C4 to 3.

| | Lead | Filed | Evidence |
|---|:-:|---|---|
| C1 | 3 | 3=4, 6=3 | Seat 6: a whip 0.20 m thick is under a pixel at every full-station view (`Agent6/t-full-upper.png`, very top). |
| C2 | 3 | 1=3, 3=4 | Seat 1: a fine top to the tower, made of members I expect to vanish at game scale; I did not find it in a game frame. Sheet 4, middle (Blender). |
| C3 | 3 | 3=3 | Seat 3: a believable antenna farm whose every element is under a pixel wide in the full-station view (Software preview: `A3/t-full-station-native.png`, top). |
| C4 | 3 | 3=3, 4=4 | Seat 3: no element has the thickness to hold a pixel (Software preview: same crop). |
| C5 | 3 | 5=3 | Seat 5: thin members and a dark tip (41% under 16) that merge with the sky. `A5/t-full-station-native.png`, top. |
| C6 | 3 | 3=4, 6=3 | Seat 6: the whip breaks into dashes at one sample. |
| C7 | 4 | 4=4, 6=4 | Seat 4: No open or non-manifold edge, 16.8% buried, lowest point 0.087 m below the origin its only blemish: `Topology.csv`, `Hidden.csv`, `Origins.csv`. |

Evidence: [turnaround](Evidence/Blender/Sheets/ArrayTip-Turnaround.png) and [diagnostics](Evidence/Blender/Sheets/ArrayTip-Diagnostics.png) (Blender); largest in play, 264 px / 35.0 mm: [d-dock-close](Evidence/Preview/Gameplay/d-dock-close.png) (Software preview).

### BuildFrame

Conditional. Scaffold around a module under construction. On screen: A module rising or upgrading; stretched to the section height.

**48 of 100, substantial rework.** Confidence: medium. Blocker: the scaffold and the module inside it are one tangle of the same grey members. It passes through its module at 16 of 32 family levels; its ring stands 26.5 to 36 m out and radiators, arms and booms reach 38 to 55 m; one mesh is stretched 0.60 to 6.8 times; it has no lamp, so nothing says work is going on (B7). Building is the game's most frequent event.

| | Lead | Filed | Evidence |
|---|:-:|---|---|
| C1 | 2 | 3=2, 6=2 | Seat 3: round the Shipyard the scaffold is a lattice inside a lattice in the same grey (Software preview: `A3/t-building-frame-native.png`). |
| C2 | 3 | 1=3, 3=3 | Seat 1: a believable scaffold, in the same bars and banded nodes as what it covers. Sheet 4, right (Blender); `A1/t-building-crop` at (100-480, 20-330) (Software preview, 75%). |
| C3 | 2 | 3=2 | Seat 3: the frame, with flats about 31 m from the axis, is smaller than what it builds: Habitat reaches 38 m and Command 44 m (Blender: `A3/S02-BuildFrame-Habitat1-clay.png`). |
| C4 | 2 | 3=2, 4=3 | Lead: Seat 4 moved from 3 to 2 in the challenge round and joined seat 3: measured, the frame stretches 0.60 to 6.8 times and passes through its own module at 16 of 32 family levels. Seat 3: one 20 m mesh stretched 0.65 to 6.6 times turns node blocks into slabs (Blender: `A3/S01-BuildFrame-Shipyard3-star.png`). |
| C5 | 3 | 5=3 | Seat 5: the frame's beams (`truss`) and its node blocks (`hull`) are nearly one colour, so the scaffold reads as one cream lattice. `A5/t-building-buildframe-native.png`, the node blocks at mid height. |
| C6 | 2 | 3=2, 6=2 | Seat 6: in `Agent6/p-building-frame.png` and `Agent6/t-building-frame.png` (640 x 504 px) the frame and the bay inside it are one tangle of hull-coloured lattice. |
| C7 | 3 | 4=3, 6=4 | Seat 4: 8 non-manifold edges; 0.4 m below the origin and above `Top`: `Topology.csv`, `Origins.csv`. (Normals survive the stretch: `NeuronClient/Shader/MeshVS.hlsl:54-60` carries them by the inverse transpose.) |

Evidence: [turnaround](Evidence/Blender/Sheets/BuildFrame-Turnaround.png) and [diagnostics](Evidence/Blender/Sheets/BuildFrame-Diagnostics.png) (Blender); largest in play, 561 px / 74.2 mm: [d-dock-close](Evidence/Preview/Gameplay/d-dock-close.png) (Software preview).

### ShieldField

Conditional. Effect: the [O III] plasma glow held around the station. On screen: Shield level >= 1; glow pass only.

**57 of 100, polish.** Confidence: low. At rest the glow adds 2 levels of 255 inside the shell and 5 to 6 at the limb, as the design asks (D305, D310): seat 5 conceded seat 6's C1 of 2. Major: a strike clips to one flat teal spot that is gone in 0.4 s (H8). Never seen on a GPU; the pass covers up to 878 x 1,764 px and holds the screen at 15 frames a second (device check 6). Motion barely seen.

| | Lead | Filed | Evidence |
|---|:-:|---|---|
| C1 | 2 | 5=3, 6=2 | Seat 6: at rest it adds a median 0.7 of 255 levels to the sky inside it (`p-full-shield` against `p-full`, same camera). |
| C2 | 3 | 1=3, 5=4 | Seat 1: nearly invisible at rest, which suits "faint, never a bubble"; under strike, a saturated teal patch of a colour found nowhere else in the frame. `A1/t-full-shield-crop`, `A1/t-siege-crop` (Software preview). Drift and filaments are unverified: nothing animates. |
| C3 | n/a | 5=n/a | Seat 5: C3 and C4 are n/a for the two effects: a glow has no construction and no edge finish. |
| C4 | n/a | 4=4 (form only), 5=n/a | Lead: Not applicable: a glow shell has no shading and no edge finish. The technical seat's 4 is for the shell's roundness alone (112 segments, 0.15 px). |
| C5 | 3 | 5=3 | Seat 5: correct and unclipped at rest; a strike clips to one flat teal over 1,188 px. `A5/p-siege-shield-native.png`. |
| C6 | 3 | 5=3, 6=3 | Seat 6: the strike is a clipped spot on the spine that is gone in under 0.4 s (`Agent6/p-siege-shield.png`, `Agent6/p-motion-struck-strip.png`). |
| C7 | 4 | 4=4, 5=unverified, 6=unverified | Seat 4: One closed shell, 4,034 vertices, nothing buried, no UVs: `Hidden.csv`. Low confidence: the glow pass was never seen on a GPU. |

Evidence: [turnaround](Evidence/Blender/Sheets/ShieldField-Turnaround.png) and [diagnostics](Evidence/Blender/Sheets/ShieldField-Diagnostics.png) (Blender); largest in play, 1764 px / 233.3 mm: [d-full-shield](Evidence/Preview/Gameplay/d-full-shield.png) (Software preview).

### ShieldCoil

Conditional. Shield: a field coil around the spire. On screen: One per Shield level, at most 5.

**45 of 100, substantial rework.** Confidence: medium. Major: two 0.54 m tubes 250 m across draw as broken hairlines, dimmer than the callout lines, and they carry the Shield's presence and its level (H8, B4). The cure, one flat winding 2.0 m thick, reopens D310, which asked for thinner coils.

| | Lead | Filed | Evidence |
|---|:-:|---|---|
| C1 | 2 | 3=2, 6=3 | Seat 3: a dark 1.7 m tube 250 m across is a broken one-pixel ellipse on the phone (Software preview: `A3/p-full-shield-x2.png`). |
| C2 | 2 | 1=2, 3=3 | Seat 1: two 250 m hoops held by nothing, drawn a pixel wide: an interface's orbit line, not hardware. `A1/t-full-shield-crop` (Software preview); sheet 5, left (Blender). |
| C3 | 2 | 3=2 | Seat 3: five rings float round the spire with no stay, mast or tether in any picture (Software preview: same crop). |
| C4 | 3 | 3=3, 4=3 | Seat 4: Its tubes are 0.54 to 0.62 m thick: 1.4 to 1.6 px at the full station, where they break into dashes: Software preview `Evidence/Agent4/Crop-d-full-shield-coil-1250-700-1850-1100.png`; they hold at 8.9 px/m (`Crop-t-siege-coil-560-440-1160-840.png`). |
| C5 | 2 | 5=2 | Seat 5: `panel`-dark rings 1.4 to 1.6 px wide on the phone, dotted on a black sky; the Shield's level cannot be counted from them. `A5/RootCause/Pair-RC10-shield-coils-msaa-3x.png`, left half. |
| C6 | 2 | 3=2, 6=2 | Seat 6: at one sample 12% of the pixels on its path fail to light (`Agent6/p-full-shield-1x-vs-4x.png`, with `-x2` enlargement beside it). |
| C7 | 3 | 4=3, 6=3 | Seat 4: 5,184 triangles a coil, 25,920 for five (9.8% of the full station's frame), for lines a pixel and a half thick: `RoundByHand.csv`, `Metrics/FrameCost.csv`. |

Evidence: [turnaround](Evidence/Blender/Sheets/ShieldCoil-Turnaround.png) and [diagnostics](Evidence/Blender/Sheets/ShieldCoil-Diagnostics.png) (Blender); largest in play, 1280 px / 136.9 mm: [t-siege](Evidence/Preview/Gameplay/t-siege.png) (Software preview).

### SurveyShip

Active. Survey ship; and the lost expedition ship (unlit). On screen: Docked, arriving or leaving; also the tumbling wreck in the arrival.

**60 of 100, polish.** Confidence: medium. The hull the blind panel named with most confidence. Major: as the wreck, which the design says shows no light, it carries 8 to 15 amber lamp pixels (B5). 0.16 m feed struts draw as dashes in its only close-up (H10); at the Dock the Settler passes through it (B8); the same 8 m canopy as two other hulls.

| | Lead | Filed | Evidence |
|---|:-:|---|---|
| C1 | 3 | 2=4, 6=3 | Seat 6: two white dishes carry it at 44 px; the body is lost (`Agent6/p-full-ships.png`). |
| C2 | 3 | 1=4, 2=3 | Seat 2: an instrument-first probe suits the game and gives the wreck its meaning, yet it carries the same 8 m glasshouse as the courier and the raider (Blender, `Evidence/Blender/Sheets/SurveyShip-Turnaround.png`, three-quarter frame, roof). |
| C3 | 3 | 2=3 | Seat 2: dish, feed, booms, 112 m2 of radiator and one long bell sit where they should; the body is a 60-triangle box and each lamp is 3 m long (Blender, `SurveyShip-Diagnostics.png`, clay frame; measurement). |
| C4 | 3 | 2=3, 4=4 | Seat 2: the 0.16 m feed struts draw as dashes in the hull's only close-up (Software preview, `Evidence/Agent2/t-arrival-03-wreck-031-033-035-x3.png`, between dish rim and feed). |
| C5 | 3 | 5=3 | Seat 5: as the wreck it reads whole and sunlit, which is what the story needs; its unlit lamp still shows as a warm dot. `A5/t-arrival-03-wreck-033-3x.png`. |
| C6 | 3 | 6=3 | Seat 6: as the wreck it reads at 170 px (`Agent6/t-arr03-033-wreck.png`) but its lamps are drawn lit (A6-02), and at the Dock the Settler passes through it. |
| C7 | 3 | 4=3, 6=unverified | Seat 4: 31% buried, 942 more partly: `Hidden.csv`. |

Evidence: [turnaround](Evidence/Blender/Sheets/SurveyShip-Turnaround.png) and [diagnostics](Evidence/Blender/Sheets/SurveyShip-Diagnostics.png) (Blender); largest in play, 342 px / 45.2 mm: [d-dock-close](Evidence/Preview/Gameplay/d-dock-close.png) (Software preview); largest in the arrival, 180 px / 19.2 mm: [t-arrival-03-wreck-031](Evidence/Preview/Arrival/t-arrival-03-wreck-031.png) (Software preview).

### GuardShip

Active. The armed defender. On screen: Docked here (after Shipyard 2 and research).

**60 of 100, polish.** Confidence: medium. Read by its wedge and its turrets. Major: 705 edge crossings with the Settler on the arm above (B8). A 142.8 m2 window on the armoured ship, which lights as beige paint (H10, H16); 17.3% accent (H2). The wedge stays: seat 2 drew the flat bow that seat 1 proposed, and it is a slab at 46 px.

| | Lead | Filed | Evidence |
|---|:-:|---|---|
| C1 | 3 | 2=4, 6=3 | Seat 6: a small dark wedge at 51 px on the phone (`Agent6/p-full-ships.png`). |
| C2 | 3 | 1=3, 2=3 | Seat 1: armoured blocks are right; the wedge prow and 17.3% accent are not. Lineup, cell 4 (Blender). |
| C3 | 3 | 2=3 | Seat 2: three bells, three mounts and four radiators are believable; a 142.8 m2 window on the armoured ship is not (measurement; Blender, `Evidence/Blender/Sheets/GuardShip-Turnaround.png`, three-quarter frame). |
| C4 | 3 | 2=3, 4=4 | Seat 2: the pods' 0.66 m bevels show as soft bands 4 to 5 px wide in the desktop Dock shot (Software preview, `d-dock-close-guard-native.png`, flank pods). |
| C5 | 3 | 5=3 | Seat 5: the blue-grey panels give it an identity; its lit canopies read as beige paint. `A5/t-dock-close-guard-3x-settler-2x.png`, left. |
| C6 | 3 | 6=3 | Seat 6: 705 edge crossings with the Settler on the arm above it (`Agent6/Overlap-full.csv`). |
| C7 | 3 | 4=3, 6=unverified | Seat 4: 41.1% buried; `truss` binds images over degenerate UVs on 2,584 triangles; the VZ sign is stretched 4.1 times over 53 m²: `Hidden.csv`, `Uv.csv`, `UvTiles.csv`. |

Evidence: [turnaround](Evidence/Blender/Sheets/GuardShip-Turnaround.png) and [diagnostics](Evidence/Blender/Sheets/GuardShip-Diagnostics.png) (Blender); largest in play, 406 px / 53.7 mm: [d-dock-close](Evidence/Preview/Gameplay/d-dock-close.png) (Software preview).

### Freighter

Conditional. Bulk cargo hauler. On screen: Docked here (needs Shipyard 3 and research).

**60 of 100, polish.** Confidence: medium. Major: its ends are near twins, so nose and tail cannot be told, and cold the spacecraft seat called it the Trader on both sheets (H10). A van's cab makes 110 m read as a road train; "AIR LOCK" upside-down on both doors (B3). The best material rhythm of the hulls.

| | Lead | Filed | Evidence |
|---|:-:|---|---|
| C1 | 3 | 2=3, 6=4 | Seat 2: the bead string reads at 92 x 26 px, but the end blocks are near twins, there is no roof or keel, and cold I called it the trader on both sheets (Blender, `Evidence/Lineup/Blind/Cold-1` G and `Cold-2` P; Software preview, phone sheet letter A). |
| C2 | 3 | 1=4, 2=3 | Seat 2: a container train is a good idea shared too closely with the Trader: same cab, bells, aft radiator pair and whiskers (Blender, `Evidence/Lineup/Ships-top-Normalized-black.png`, the two tails in the lower row). |
| C3 | 3 | 2=3 | Seat 2: spine, posted containers with louvred doors and a radiator pair are built believably, but the crew cab is a van's, so 110 m reads as a road train, and the bells are 3.7 m stubs (Software preview, `Evidence/Agent2/d-full-dock-close-freighter-native.png`, cab at lower left; Blender, `Evidence/Agent2/Freighter-cab-star.png`). |
| C4 | 3 | 2=3, 4=4 | Seat 2: at its largest (490 x 205 px) the containers hold up, with corners rounded by a 0.67 m bevel and a cab of soft facets; a back-facing strip lies under the windscreen (Software preview, `d-full-dock-close-freighter-native.png`; Blender, `Evidence/Agent2/Freighter-three-backfaces-cab-x4.png`, magenta line). |
| C5 | 3 | 5=3 | Seat 5: the best material rhythm of the hulls: cream, dark and blue containers in a row. `A5/t-full-dock-close-dock-native.png`, left. |
| C6 | 3 | 6=4 | Lead: Seat 6 filed 4 because the hull can be found. Seat 2 showed that at its largest, 490 x 205 px, the cab is a van's with a back-facing strip under the windscreen, and seat 6's own mirror test puts its two ends 0.86 to 0.95 alike. |
| C7 | 3 | 4=3, 6=unverified | Seat 4: Two `glass` triangles (4.91 m²) lie in the plane of `hull` on the nose face, z = -55.0 (Blender `Evidence/Agent4/Crop-Freighter-three-backfaces-580-440-720-560.png` shows a speckled strip on the front of the hull); 924 slivers; the heaviest file (9,496 vertices) with 26% of its triangles under a pixel at its closest view: `Hidden.csv`, `TT`. |

Evidence: [turnaround](Evidence/Blender/Sheets/Freighter-Turnaround.png) and [diagnostics](Evidence/Blender/Sheets/Freighter-Diagnostics.png) (Blender); largest in play, 490 px / 64.8 mm: [d-full-dock-close](Evidence/Preview/Gameplay/d-full-dock-close.png) (Software preview).

### Settler

Conditional. Colony ship with landers. On screen: Docked here until it founds a base (spent).

**64 of 100, polish.** Confidence: medium. Major: 35.4 m across on arms 24 m apart, so it crosses every neighbour but a Freighter; the fault is the berth's (B8). Cold and from the side, no reader of the blind panel could give its nose (0 of 3); four bells cut 0.29 m into each other (H10). Seat 6 lowered its C1 from 4 to 3 in the challenge round.

| | Lead | Filed | Evidence |
|---|:-:|---|---|
| C1 | 3 | 2=3, 6=4 | Seat 2: named cold at once by drum and landers, but in outline each end is a plate with four cups and I got its nose right only by reasoning (Blender, `Evidence/Lineup/Ships-side-Normalized-black.png`, Settler cell; `Evidence/Lineup/Blind/Cold-1` and `Cold-2`). |
| C2 | 4 | 1=4, 2=4 | Seat 1: the nearest to the standard (section 5.1). `A1/d-dock-close-crop-settler-seat` (Software preview). |
| C3 | 4 | 2=4 | Seat 2: the most convincingly built hull: tanks, four 22 x 12.8 m radiators between them, a drum with rows of lit panes, landers and a four-bell stern each read as what they are and at their size; the 20.7 m shield plate is narrower than the 30.3 m drum behind it (Software preview, `Evidence/Agent2/d-dock-close-settler-native.png`; measurement). |
| C4 | 3 | 2=3, 4=3 | Seat 4: Four bells 8.33 m across on 8.03 m centres cut 0.30 m into each other: Blender `Evidence/Agent4/Blender/Settler-bells-backfaces.png` and `Settler-bells-clay.png`, the four lens shapes; `Bells.csv`. |
| C5 | 3 | 5=3 | Seat 5: `panel` with emission gives it real windows; in the station's shadow it is a black mass with dots (30% under 16). `A5/t-dock-close-dock-native.png`, right; `A5/t-full-dock-close-dock-native.png`, centre right. |
| C6 | 2 | 6=2 | Seat 6: it crosses every neighbour but the Freighter (A6-03). |
| C7 | 3 | 4=3, 6=unverified | Seat 4: 18 exposed triangles in another face's plane (8.66 m², in the bells' exit plane), a tile stretched 44.7 times over 270 m², `truss` textured over degenerate UVs on 4,620 triangles: `Hidden.csv`, `UvTiles.csv`, `Uv.csv`. |

Evidence: [turnaround](Evidence/Blender/Sheets/Settler-Turnaround.png) and [diagnostics](Evidence/Blender/Sheets/Settler-Diagnostics.png) (Blender); largest in play, 634 px / 83.8 mm: [d-dock-close](Evidence/Preview/Gameplay/d-dock-close.png) (Software preview).

### Trader

Conditional. Visiting merchant, never the player's. On screen: The trader's call: one sim hour at the dock.

**60 of 100, polish.** Confidence: medium. Major: a ship that is never the player's wears the seat's accent on 13.1% and the VZ plate on both flanks (H2). At Command's berth its spheres read as part of the station, and it crosses a Settler on the next arm (B8). 144 of its 166 shells are the two shared boxes.

| | Lead | Filed | Evidence |
|---|:-:|---|---|
| C1 | 3 | 2=3, 6=4 | Seat 2: three spheres read from 65 x 28 px and I never mistook the shape, but berthed along Command it becomes station tankage, and cold I gave it the freighter's role twice (Software preview, `Evidence/Agent2/d-dock-close-trader-native.png`). |
| C2 | 3 | 1=3, 2=3 | Seat 1: three spheres on a spine is right, but a ship that is "never the player's" wears the seat's accent on 13.1% and the VZ plate on both flanks. Lineup, cell 5 (Blender); `A1/DecalAxisScale.txt`. |
| C3 | 3 | 2=3 | Seat 2: pressure spheres on a keel beam are credible; the two bells push 6.2 m below the spheres' centre line (measurement; Blender, `Trader-Turnaround.png`, side frame). |
| C4 | 3 | 2=3, 4=4 | Seat 2: the spheres hold round at 130 px (24 sides, corner error about 0.6 px); everything else is the two shared boxes, 144 of 166 shells (measurement; Software preview, `d-dock-close-trader-native.png`). |
| C5 | 3 | 5=3 | Seat 5: spheres again, with the blue middle sphere; reads cleanly at Dock distance. `A5/t-full-dock-close-dock-native.png`, top right. |
| C6 | 3 | 6=3 | Seat 6: at Command's berth its spheres stand in front of Command and read as part of it (`Agent6/t-dock-close-ships.png`), and it crosses a Settler on the next arm. |
| C7 | 3 | 4=3, 6=unverified | Seat 4: 43.9% buried; ribbed tile stretched 21.4 times over 200 m²; box centre 1.11 m above the origin: `Hidden.csv`, `UvTiles.csv`, `Origins.csv`. |

Evidence: [turnaround](Evidence/Blender/Sheets/Trader-Turnaround.png) and [diagnostics](Evidence/Blender/Sheets/Trader-Diagnostics.png) (Blender); largest in play, 506 px / 67.0 mm: [d-dock-close](Evidence/Preview/Gameplay/d-dock-close.png) (Software preview).

### Raider

Conditional. The hostile. On screen: Siege only: three, 3,000 m beyond the axis.

**56 of 100, polish.** Confidence: low. Fails in use and not as a file. Major: in its only scene it is three flecks about 22 px long on the phone, nose-on at 3,000 m (H7; the distance reopens ADR-047). It wears the seat's amber lamps, accent and CAUTION stencil (H2). Eight moving lights a ship for a pool 1.7 to 3.5 px wide (H15). No frame is large enough to judge C6, and no siege motion was drawn.

| | Lead | Filed | Evidence |
|---|:-:|---|---|
| C1 | 2 | 2=2, 6=2 | Seat 2: in its only scene it is three dim flecks about 22 x 6 px, nose-on, dark on black (Software preview, `Evidence/Agent2/p-siege-station-area-native.png` at 227,128, 534,219 and 260,337; `p-siege-raiders-x8-and-native.png`). |
| C2 | 3 | 1=3, 2=3 | Seat 1: the fork is distinct and foreign, yet it is dressed in the seat's amber lamps, accent and CAUTION stencil. Lineup, cell 3 (Blender); `A1/t-siege-raiders-x4-nearest.png` (Software preview, enlarged four times). |
| C3 | 3 | 2=3 | Seat 2: engines on booms, radiators and a crew pod are placed believably; the two 38 m prongs have no visible job (Blender, `Evidence/Lineup/Ships-top-Normalized-black.png`, Raider cell). |
| C4 | 3 | 2=3, 4=4 | Seat 2: 76-triangle prongs and a 60-triangle pod are enough at the 45 px it reaches (Blender, `Evidence/Blender/Sheets/Raider-Diagnostics.png`; Software preview, `Evidence/Agent2/t-siege-raiders-x5-and-native.png`). |
| C5 | 3 | 5=3 | Seat 5: seen only at 45 px; its lit `glass` makes a beige face. Low confidence. `A5/t-siege-raiders-6x.png`. |
| C6 | n/a | 6=unverified | Seat 6: no frame shows one large enough to judge, and no siege motion landed. |
| C7 | 3 | 4=3, 6=unverified | Seat 4: A light 0.253 m from `truss` against a 0.25 m rule nothing enforces; 8 lights and 3,460 triangles of which 74% are under a pixel there: `Lights.csv`, `TT`. |

Evidence: [turnaround](Evidence/Blender/Sheets/Raider-Turnaround.png) and [diagnostics](Evidence/Blender/Sheets/Raider-Diagnostics.png) (Blender); largest in play, 45 px / 4.8 mm: [t-siege](Evidence/Preview/Gameplay/t-siege.png) (Software preview).

### Exhaust

Conditional. Effect: the hot face of the seat ship's engine core, seen through the throat. On screen: Arrival only, while the core is above 500 K (about 60.7 to 123.7 s).

**64 of 100, polish.** Confidence: low. Major, and not in this file: one flat colour across 216 px of the tablet for the 24 s the film holds on it, lighting nothing. The face is 5,226 times over the clip at full power, so nothing can be drawn inside it; the rework is the bell's, in `SeatShip` (B1): a chamber, a lip, a wall that answers the core and, if the owner allows it, one light on that wall (D327). This file is 33 vertices made by a script: two constants and a rerun, as seats 4 and 5 both said. A glow pass never seen on a GPU.

| | Lead | Filed | Evidence |
|---|:-:|---|---|
| C1 | 4 | 5=2, 6=4 | Lead: Seat 5 filed 2 and moved to 4 in the challenge round: the face is found and read in every shot that shows it. What fails round it is the bell, which is scored on `SeatShip`. Seat 6: the lit throat reads at 220 px in shot 5 and marks the ship as a point of light at 3 to 21 px in shot 6 (`Agent6/t-arr06-078-ship.png` beside `-x6`). |
| C2 | 3 | 1=2, 5=3 | Lead: Seat 1's 2 is for a flat disc of one colour that lights nothing. The challenge round found the flat disc right for a hot solid core (D327) and put the fault in the response to light, which the lead counts once, under C5. Seat 5: a grey body by Planck's law behind a dark plume is honest and on identity; the execution is a constant. |
| C3 | n/a | 5=n/a | Seat 5: C3 and C4 are n/a for the two effects: a glow has no construction and no edge finish. |
| C4 | n/a | 4=2 (form only), 5=n/a | Lead: Not applicable: a glow has no shading and no edge finish. The technical seat's 2 is for the disc as form; its outline is the bell's and is scored there. |
| C5 | 2 | 5=1 | Lead: Seat 5 filed 1 and moved to 2 in the challenge round: the face is one colour across 216 px for 24.2 s, 4.5 s of it clipped and 14.5 s flat, and the bell's wall beside it stays (47, 44, 39) while the core goes from red to white. |
| C6 | 3 | 5=2, 6=3 | Lead: Seat 5 moved from 2 to 3 in the challenge round: the nine-second rise is smooth; then nothing moves. The cooling was not seen. Seat 6: by 75 s it is a hard-edged pure white disc of 36,644 px (`Agent6/t-arr05-075-bell.png`). |
| C7 | 4 | 4=4, 5=4, 6=5 | Seat 4: 33 vertices; r 0.7415 m inside the plate's r 0.758 m; pinned by `Check.py`: `Bell.py`. |

Evidence: [turnaround](Evidence/Blender/Sheets/Exhaust-Turnaround.png) and [diagnostics](Evidence/Blender/Sheets/Exhaust-Diagnostics.png) (Blender); largest in the arrival, 258 px / 34.1 mm: [d-arrival-05-bell-072](Evidence/Preview/Arrival/d-arrival-05-bell-072.png) (Software preview).
