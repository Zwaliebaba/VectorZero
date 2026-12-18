# Agent 1: AAA art director and industrial designer

Model review of 18 December 2026. `E/` is `Design/Reviews/2026-12-18-Models/Evidence/`; `A1/` is `E/Agent1/`, my own pictures and measurements. Every picture is labeled **Blender** or **Software preview**. No native GPU picture exists in this review.

The fifteen-minute path: section 2, the table in section 3, each finding's title with its "What the player sees" and "Exact proposed change", then sections 5.1, 5.2 and 6.

## 1. Reviewer and method

**Seat.** The whole family: is there a house style, which asset sets the standard, which models break it. I score C2 for all 27 models and C1, C3, C5 for `SeatShip`, `CommandCore`, `CommandCap`, `Keel`, `Collar`.

**How pictures are cited.** A crop of mine is cited by the start of its file name, for example `A1/t-start-crop-command` for `A1/t-start-crop-command-900-400-1700-1000.png`: the full name carries the source frame in `E/Preview/` and the crop box. Positions are (x, y) pixels in the cited file. "Sheet 1" to "sheet 5" are `A1/Parts-three-side-star-640px-sheet<n>.png`; "lineup" is `E/Lineup/Ships-three-Normalized-star.png`.

**Pictures I opened.**
- Blender, the repository's own (`E/Blender/Standard/`): `Hulls`, `FamiliesKeelCollarFrame`, `FamiliesCommandHabitatDepot`, `StationCommand5Lit`, `Textured`, `DockWithShips`, `Shield`.
- Blender sheets (`E/Blender/Sheets/`): turnarounds of `SeatShip`, `CommandCore`, `CommandCap`, `CommandDeck`, `Keel`, `Collar`, `Settler`; diagnostics of `SeatShip`.
- Blender, the other 15 station parts and effects: the `three-star` and `side-star` frame of each at 640 px, composed as sheets 1 to 5; `three-clay` and `three-albedo` of `CommandCore`, `three-albedo` of `Keel` and `HabitatRing`, reduced.
- Blender lineups: `Ships-side-Normalized-star`, `Ships-three-Normalized-star`, `Ships-three-Normalized-clay`.
- Blender, my own five frames (`SHOT` lines in `A1/Shots-Agent1.log`): `A1/StartStation-clay-az20-el12.png`, `A1/StartStation-materials-az20-el12.png`, `A1/SeatShip-bell-shot5-like-star.png`, `A1/SeatShip-bell-shot5-like-clay.png`, `A1/SeatShip-belly-clay-az25-el-40.png` (too small to use).
- Software preview, whole: `E/Preview/Gameplay/p-start.png`, `E/Preview/Arrival/p-arrival-07-side-103.png`. Reduced: `t-start`, `t-full`, `t-dock-close`, `t-full-shield`, `t-siege`, `t-arrival-02-hollin-012`, `t-arrival-04-station-062`, and the half-size copies `A1/t-arrival-05-bell-072-x0.5.png`, `A1/t-arrival-06-behind-078-x0.5.png`, `A1/t-arrival-07-side-099-x0.5.png`.
- Software preview, native crops: the 17 `A1/*-crop-*.png` files (two are at 75% and say so in their names), and `A1/t-siege-raiders-x4-nearest.png`, enlarged four times, with its native strip `A1/t-siege-raiders-native-3x120x80.png`.
- Software preview, my own two frames of four allowed, phone, committed driver, scenario `arrival`: `A1/a1-p-arrival-08-upbell-112.png` (`wait:112000`), `A1/a1-p-arrival-06-behind-090.png` (`wait:90000`).
- The shared base-colour and normal images, extracted from `CommandCore.glb` to scratch.

**Commands.** `E/Tools/Shoot3D.py` five times; `Driver arrival phone wait:<ms> dump:` with `Tools/ScreenPreview/Render.py` twice; my read-only scripts `A1/Measure.py`, `A1/AtlasTileUse.py`, `A1/DecalAxisScale.py`, `A1/EdgeDensity.py`, `A1/HotFace.py`, each with its output beside it (`A1/PicturedShare.txt` sums `A1/AtlasTileUse.csv`); `Build/CheckFormat.py` and `git status --short`, to confirm nothing outside the review folder changed.

**Not opened.** The blind sheets and key, other seats' folders, `t-week1`, the Motion frames, `t-arrival-02-hollin-020`, `t-arrival-03-wreck-033` and `-035`, `t-arrival-04-station-042`, tablet shot 6 at 90 and 95 s, shot 7 at 96 s, and the turnaround sheets of the 20 parts not named above. `t-arrival-05-bell-075` was sampled, not viewed. **Not landed when I wrote:** tablet shot 8, the control and draw-back, the light-up.

**Screen scale**, from each part's axis in `E/Metrics/ApparentSizes.csv`: tablet start 6.0 px/m, phone start 3.0, tablet full station 1.5, phone full 0.7, tablet Dock shot 3.5, desktop Dock shot 5.5, arrival shot 7 on the tablet 10.2, shot 5 at the throat 147.

## 2. Headline

1. **Approve today: none of the 27, from this seat.** No hero asset has my four categories at 4. Nearest: the `Settler` among ships; on the station the Command stack, `HabitatRing` and `DockHub`, at play distance. What earns that: a plain primary mass, detail gathered into one band, a level that reads as a count.
2. **The film is shot on the cheapest ship in the fleet.** `SeatShip` has 2,812 vertices (`Settler` 10,744, `Trader` 7,610), and the arrival holds its bell at 147 px/m: a 16-sided cup round a flat yellow disc (A1-01, A1-02). The film's last image is a plain drum on a blank wall (A1-08).
3. **The first base frame leads the eye to the wrong thing.** Three empty-site `Collar`s are twice as busy as Command (31 to 36% edge pixels against 15.6%), and the `Keel` reads as a satellite with solar wings, which the science forbids (A1-04, A1-05).
4. **The renderer's ceiling is real, but it is not the first problem.** Lambert only, one colour a material, and the blank tile on 55 to 88% of the surface of 15 of the 25 textured parts: hull, truss and accent are one surface (A1-13). Lamps are cream boxes on a cream hull at 1.2:1 (A1-06). One decal sheet is used at any real size (A1-07).
5. **There are two schools of ship**, darts and stacks of working vessels, and the hero is a dart beside a station that is all stack (A1-03, A1-11).
6. **Largest visible gain inside the envelope, all mesh and UV work with no shader change:** rebuild the `SeatShip` aft of z = +9 m and darken its throat; make the `Collar` a quiet socket; house every lamp in the dark; make the radiator boards slats on a manifold; give each decal one real size. About +4,850 to +7,850 vertices by my estimate, which passes the byte setting before the vertex setting (section 5.5).

## 3. Scores

| Asset | C1 | C2 | C3 | C4 | C5 | C6 | C7 | Confidence (high/medium/low) | Verdict you would give |
|---|---|---|---|---|---|---|---|---|---|
| SeatShip | 3 | 2 | 2 | - | 2 | - | - | high | substantial rework |
| CommandCore | 4 | 4 | 2 | - | 2 | - | - | high in play, medium in the film | polish in play; substantial rework of the lock face for the film |
| CommandCap | 3 | 4 | 3 | - | 3 | - | - | high | polish |
| Keel | 3 | 3 | 3 | - | 3 | - | - | high | polish, with the radiators reworked |
| Collar | 2 | 2 | 2 | - | 2 | - | - | high | rebuild |
| DepotTier | - | 3 | - | - | - | - | - | medium | polish |
| DepotTank | - | 3 | - | - | - | - | - | medium | polish |
| ShipyardEnd | - | 3 | - | - | - | - | - | medium | polish |
| ShipyardBay | - | 3 | - | - | - | - | - | medium | polish |
| HabitatRing | - | 4 | - | - | - | - | - | medium | polish |
| DockHub | - | 4 | - | - | - | - | - | medium | polish |
| DockArm | - | 3 | - | - | - | - | - | medium | polish |
| CommandDeck | - | 4 | - | - | - | - | - | high | polish |
| LabCore | - | 3 | - | - | - | - | - | medium | polish |
| LabBoom | - | 3 | - | - | - | - | - | medium | polish |
| ArrayMast | - | 3 | - | - | - | - | - | medium | polish |
| ArrayTip | - | 3 | - | - | - | - | - | low | unverified in the game |
| BuildFrame | - | 3 | - | - | - | - | - | medium | polish |
| ShieldField | - | 3 | - | - | - | - | - | low | unverified (motion) |
| ShieldCoil | - | 2 | - | - | - | - | - | high | substantial rework |
| SurveyShip | - | 4 | - | - | - | - | - | medium | polish |
| GuardShip | - | 3 | - | - | - | - | - | medium | substantial rework of the prow |
| Freighter | - | 4 | - | - | - | - | - | medium | polish |
| Settler | - | 4 | - | - | - | - | - | high | polish |
| Trader | - | 3 | - | - | - | - | - | medium | polish |
| Raider | - | 3 | - | - | - | - | - | medium | polish |
| Exhaust | - | 2 | - | - | - | - | - | high | substantial rework |

A verdict on a part scored in C2 alone is this seat's view of its place in the family, not a whole verdict. Where a part serves both the film and the base view, the score is the stricter reading.

**SeatShip**
- C1 3: docked, it is a pale dart whose heading is plain, but the outline is a generic arrow and at film size the bell's rim is a polygon. `A1/d-full-dock-close-crop-1150` at (560-580, 475-530), `A1/t-arrival-05-bell-072-crop` (Software preview).
- C2 2: needle nose, canopy and wedge are a fighter's, beside a station of drums and frames. Lineup, cell 1 against cells 2, 5, 6, 7 (Blender); `A1/t-arrival-07-side-099-x0.5.png` at (680-815, 425-500) (Software preview, half size).
- C3 2: at 147 px/m the engine is a cup with a 0.26 m lip and no thrust frame or feed, and the long flank has no joint. `A1/t-arrival-05-bell-072-crop`; `A1/t-arrival-02-hollin-012-crop` from (180, 330) to (640, 70) (Software preview); `A1/Measurements.txt` section 1.
- C5 2: every face is one flat tone, accent covers 16.3%, and the hot face lights nothing. `A1/t-arrival-05-bell-throat-sequence-crop` (Software preview); `A1/HotFace.txt`.

**CommandCore**
- C1 4: a six-sided drum with corner pilasters and one dark window band reads as the seat at 112 px on the phone, and the lock gives it a front. `A1/t-start-crop-command`, upper half; `E/Preview/Gameplay/p-start.png` (Software preview).
- C2 4: it sets the station's language: plain mass, detail in one band, decks counted above it. `A1/d-full-dock-close-crop-1150` at (330-580, 210-560) (Software preview).
- C3 2 (4 in play): in the film the lock is a plain three-hooped drum on two square bars against a blank wall, and one window tile is 6.19 x 4.18 m and 25.84 x 3.30 m on the same part. `A1/a1-p-arrival-08-upbell-112.png` below y = 1000 (Software preview); `A1/DecalAxisScale.txt`.
- C5 2 (3 in play): the lit band is the best light in the game, a window at 5.4:1 against its surround, but 61.0% of the part is one `panel` tone, 69.2% is the blank tile, and the face shot 8 shows is a single value. The same frame below y = 1410 (Software preview); `A1/PicturedShare.txt`.

**CommandCap**
- C1 3: a clear stepped roof, but the whips are 0.24 to 0.32 m thick: 1 to 2 px here, under half a pixel at the full station. `A1/t-start-crop-command` at (275-430, 55-130) (Software preview); `A1/Measurements.txt` section 2.
- C2 4: plates, grilles and accent-footed masts continue the Core, and it holds the foreground of the film's best frame. `A1/a1-p-arrival-06-behind-090.png` (Software preview).
- C3 3: the roof plates are plausible; the centre disc is bare and nothing says what the roof is for. The same frame, centre; `E/Blender/Sheets/CommandCap-Turnaround.png` (Blender).
- C5 3: 77.1% `hull` in two clean values, with no lamp face and no light, so it has nothing of its own to show on the night side. `A1/Measurements.txt` sections 3 and 5.

**Keel**
- C1 3: a clear foot for the tower, but the widest thing in its outline is a pair of flat boards on a spar. `A1/t-start-crop-keel` at (90-290, 180-325) and (450-640, 135-275) (Software preview).
- C2 3: body, grille belt and accent collar belong to the family; the boards say "solar array". The same crop; `E/Blender/Sheets/Keel-Turnaround.png` (Blender).
- C3 3: legs, foot ring and nozzle are a lander's undercarriage on a part that never lands, and 33 m boards hang from a 1.2 m spar with no feed. The same crop at (280-460, 330-425); `A1/Measurements.txt` section 2.
- C5 3: three clear values and a thin lit ring, but 44.2% is `panel` and the fin tile is stretched to 35.62 x 10.69 m. The same crop; `A1/DecalAxisScale.txt`.

**Collar**
- C1 2: an outline of beads: on the phone each collar is 41 px tall and half its pixels are edges. `E/Preview/Gameplay/p-start.png` (Software preview); `A1/EdgeDensity.txt`.
- C2 2: the loudest object in the family stands for "nothing built here" and takes 14.3% accent, eight times Command's. `A1/t-start-crop-command` below y = 370 (Software preview); `A1/Measurements.txt` section 5.
- C3 2: 54 boxes of 2.1 to 2.7 m on a ring 32.5 m across have no evident job: neither a socket nor a truss under load. `A1/StartStation-clay-az20-el12.png` (Blender); `A1/Measurements.txt` section 2.
- C5 2: four materials alternate in 2 m pieces every few pixels, so none reads as a surface. `A1/StartStation-materials-az20-el12.png` (Blender); `A1/t-arrival-07-side-099-x0.5.png` at (370-550, 530-760) (Software preview, half size).

**C2 only**
- DepotTier 3: dark racks and a 7.05 x 5.61 m CAUTION hatch between two plain discs: a tier of stores, finished as a cabinet between two plates. Sheet 1, left (Blender).
- DepotTank 3: a plain belted sphere is house style; its two lamp bands are bright hoops as wide as the tank. Sheet 1, middle (Blender).
- ShipyardEnd 3: a flat frame that ends the bays: consistent, with no identity of its own. Sheet 1, right (Blender).
- ShipyardBay 3: a gantry in the same bars and banded nodes as the Collar and the scaffold, with a floating white cube for a work light. Sheet 2, left, at (280, 165) (Blender).
- HabitatRing 4: one ring, one window band, one level: the clearest count in the set, though its square dark boards repeat the solar read. `A1/d-full-dock-close-crop-1200` (Software preview); sheet 2, middle (Blender).
- DockHub 4: CommandCore's language one size down: 12-sided drum, one window band, pilasters. Sheet 2, right (Blender).
- DockArm 3: a good working boom and lock ring, spoiled by two white lamp slabs half as wide as the lock ring. Sheet 3, lower left (Blender); `A1/d-dock-close-crop-guard-trader` at (396, 247) (Software preview).
- CommandDeck 4: a deck is a storey with its own pair of boards, so Command 5 reads as five. `A1/d-full-dock-close-crop-1150` at (370-545, 210-430) (Software preview).
- LabCore 3: DockHub's drum carrying most of the sheet's tiles at even spacing: a family member with no hierarchy. Sheet 3, middle (Blender).
- LabBoom 3: boom and dish read as instruments; the lamp at its end is a white square several times the boom's thickness. Sheet 3, right (Blender); `A1/d-full-dock-close-crop-1150` at (275-310, 150-170) (Software preview).
- ArrayMast 3: at once an antenna, but a lattice tower carrying a dish is a ground station's form, and its base ring is one more large lamp. Sheet 4, left (Blender).
- ArrayTip 3: a fine top to the tower, made of members I expect to vanish at game scale; I did not find it in a game frame. Sheet 4, middle (Blender).
- BuildFrame 3: a believable scaffold, in the same bars and banded nodes as what it covers. Sheet 4, right (Blender); `A1/t-building-crop` at (100-480, 20-330) (Software preview, 75%).
- ShieldField 3: nearly invisible at rest, which suits "faint, never a bubble"; under strike, a saturated teal patch of a colour found nowhere else in the frame. `A1/t-full-shield-crop`, `A1/t-siege-crop` (Software preview). Drift and filaments are unverified: nothing animates.
- ShieldCoil 2: two 250 m hoops held by nothing, drawn a pixel wide: an interface's orbit line, not hardware. `A1/t-full-shield-crop` (Software preview); sheet 5, left (Blender).
- SurveyShip 4: a bus, a dish and a boom: the probe everyone knows, and the right school; as the wreck it reads whole. Lineup, cell 2 (Blender); `A1/t-arrival-03-wreck-031-crop` at (320-430, 290-400) (Software preview).
- GuardShip 3: armoured blocks are right; the wedge prow and 17.3% accent are not. Lineup, cell 4 (Blender).
- Freighter 4: a spine of crates with a small cab: function first, and countable. Lineup, cell 6 (Blender); `A1/d-full-dock-close-crop-1150` at (215-610, 545-690) (Software preview).
- Settler 4: the nearest to the standard (section 5.1). `A1/d-dock-close-crop-settler-seat` (Software preview).
- Trader 3: three spheres on a spine is right, but a ship that is "never the player's" wears the seat's accent on 13.1% and the VZ plate on both flanks. Lineup, cell 5 (Blender); `A1/DecalAxisScale.txt`.
- Raider 3: the fork is distinct and foreign, yet it is dressed in the seat's amber lamps, accent and CAUTION stencil. Lineup, cell 3 (Blender); `A1/t-siege-raiders-x4-nearest.png` (Software preview, enlarged four times).
- Exhaust 2: a flat disc of one colour that lights nothing belongs to an interface, not to the world the bell is in. `A1/t-arrival-05-bell-throat-sequence-crop` (Software preview); `A1/HotFace.txt`.

## 4. Findings

Vertex figures in a proposed change are my estimates, not measurements.

### A1-01 The film's close-up is a 16-sided cup
- **Asset:** `SeatShip`, aft of z = +9 m. **Scene:** arrival shot 5 (64 to 76 s, 30 m, 20 degree lens) and shot 8; the bell at 147 px/m on the tablet.
- **Evidence:** Software preview `A1/t-arrival-05-bell-072-crop`: follow the pale rim from (400, 175): 16 straight runs of 100 to 120 px; the hull above, (70-730, 0-260), is three flat slabs. Blender `A1/SeatShip-bell-shot5-like-clay.png`: the same camera in clay, the same facets. `A1/Measurements.txt` section 1: exit and throat rings 16 sides, lip 0.26 m thick.
- **What the player sees:** at the film's one engineering close-up, a low-polygon cup with no cooling hoops, thrust frame or feed lines. The engine the story turns on looks like the simplest object in the game.
- **Likely cause:** mesh, high confidence: a hull built for 4 to 20 px/m, shown at 147. **Severity:** blocker for the arrival as a premium opening.
- **Exact proposed change:** rebuild aft of z = +9 m only. Every bell and throat ring 16 to 64 sides, so the rim departs from a circle by 0.4 px, not 6. Lip 0.26 to 0.08 m, with a stiffening band 0.3 m behind it. Add three hoops on the outer wall, a manifold ring at the throat, a six-strut thrust frame to the hull, two feed lines from the tank pods, 24-sided tank ends. Keep the throat at z = 12.095 m, r = 0.756 m and the exit at z = 15.000 m, inner r = 1.686 m. About +2,000 to +2,500 vertices.
- **Disciplines:** Blender artist; the leader runs `MakeExhaust.py` and `Check.py` after. **Effort:** M. **Risks:** `Check.py` and the clearance test hold the bell's figures; members under 0.3 m may crawl at the Dock shot with one sample a pixel (device check); the byte setting.
- **Acceptance test:** re-shoot `t-arrival-05-bell-072` and `p-arrival-08-upbell-112`. Pass if no rim run is straight for more than 35 px on the tablet, three separate structures can be named between lip and tank ends, and `Tools/StationModels/Check.py` exits 0.

### A1-02 The hot face is a flat disc that lights nothing
- **Asset:** `Exhaust`, with the inside of the `SeatShip` bell. **Scene:** arrival shots 5 and 8, as the core heats.
- **Evidence:** Software preview `A1/t-arrival-05-bell-throat-sequence-crop` (66, 69, 72 s side by side): three flat fills, grey, salmon, pale yellow, hard-edged, in a wall that does not change. `A1/HotFace.txt`: face against wall 2.8:1 at 66 s, 4.3:1 at 69 s, 9.6:1 at 72 s, 10.0:1 at 75 s, where the face is (255, 255, 255); the wall's median luminance is 0.100 at every time and its sunlit side, 0.257, nearly matches the cold face, 0.287. `A1/Measurements.txt` section 1: a 32-sided disc of r 0.741 m in a 16-sided throat of r 0.756 m leaves a sliver at each corner.
- **What the player sees:** a sticker that changes colour and ends in clipped white. The hottest thing in the game throws no light on a wall 0.75 m away.
- **Likely cause:** shader and lighting by design (the glow pass adds one colour and lights nothing: `E/RuntimeTrace.md` lines 145-147), material (the wall is mid-grey `truss`), mesh. High confidence. **Severity:** major.
- **Exact proposed change:** (a) in the pipeline: the bell's inner wall and the throat's cap take `panel` on the blank tile, so a cold core is a dark hole and a hot one sits in the dark; the surround falls about four times (palette 0.35 to 0.09), as "the bell is dark" asks (`E/ProjectConstraints.md` line 169). (b) In the pipeline: the disc takes the throat's side count and inradius. (c) Priced engine option: one point light at the face, following the core's heat, lighting the `SeatShip` only, so the wall brightens toward the throat through the existing lamp-light code. Cost: a fifth light on the part, one 256 px cube shadow map or none, and an amendment to ADR-073. Best alternative without engine work: (a) and (b).
- **Disciplines:** Blender artist, the leader for (b), engine developer for (c). **Effort:** S; M for (c). **Risks:** (c) changes an approved decision; a light inside a 16-sided bell shows its facets, so (c) follows A1-01.
- **Acceptance test:** re-shoot the four bell frames and run `A1/HotFace.py`. Pass (a) if face against wall is at least 8:1 at 69 s and the 66 s face is no brighter than the wall. Pass (c) if the wall's median rises from 66 s to 75 s.

### A1-03 The hero is the family's outlier, and bare at film distance
- **Asset:** `SeatShip`, forward of z = +9 m. **Scene:** arrival shot 2 (612 px long on the tablet) and shot 7; then docked at Command's lock in every base frame.
- **Evidence:** Software preview `A1/t-arrival-02-hollin-012-crop`: the flank from (180, 330) to (640, 70) is two flat tones with no joint; the gridded boards at (230-325, 85-280) and (235-330, 465-590) read as solar wings. Blender lineup, cell 1: needle, canopy, wedge. `A1/PicturedShare.txt`: 67.5% blank tile. `A1/Measurements.txt` section 5: 16.3% accent.
- **What the player sees:** in the film's first minute, a toy dart; at the Dock, a fighter parked on a station of drums.
- **Likely cause:** mesh and design, high confidence; the remedy is the lead's call. **Severity:** major.
- **Exact proposed change:** keep the 30 m length, the dorsal port and the bell's fixed points. Replace the forward taper by a blunt stack: a 24-sided crew drum of about 5 m with the ship's only window tile, behind a flat bow plate. Cut a 0.25 m `panel` reveal at each frame station, about every 5 m, and one service trench carrying the feed lines aft. Accent from 16.3% to at most 5%: port collar and tank caps. About +1,000 to +1,500 vertices. Lesser option, if the outline must stay: reveals, trench and accent only.
- **Disciplines:** Blender artist; the lead for the outline. **Effort:** L; M for the lesser option. **Risks:** a dart is the easiest heading to read at 23 px, and the stack must keep that through bell and boards; the arrival's course was fitted to this hull.
- **Acceptance test:** re-shoot `t-arrival-02-hollin-012`: no hull face runs over 150 px without a reveal or a change of material; accent at most 5% in `Topology.csv`; the silhouette seat's heading test passes on a re-shot `p-full`.

### A1-04 The empty site is the busiest thing in the first frame
- **Asset:** `Collar`. **Scene:** the first base frame (three collars at Command 1), arrival shots 4, 6, 7, and every unbuilt site after.
- **Evidence:** Software preview `A1/t-start-crop-command` below y = 370: a cage of dark nodes and pale boxes on thin wires; `A1/t-arrival-07-side-099-x0.5.png` at (370-550, 530-760), half size. Blender `A1/StartStation-clay-az20-el12.png`: the same in clay, so it is form, not texture. `A1/EdgeDensity.txt`: edge pixels 31.0, 35.5, 31.9% on the collars against 15.6% on CommandCore and 11.5% on the Keel (tablet); 46.6 to 52.1% against 23.2% (phone). `A1/Measurements.txt` section 2: 63 shells, 54 of them boxes of 2.1 to 2.7 m; 2,886 vertices.
- **What the player sees:** the eye lands on a tangle in the middle of the tower. The seat is quieter than three places where nothing has been built.
- **Likely cause:** mesh and design, high confidence. **Severity:** major.
- **Exact proposed change:** a quiet socket. One 12-sided spine drum between two 12-sided plates of r 7.00 m, `Top` kept at 14 m; six plain `hull` stub arms of 1.2 m section to r 12 m, each ending in one `panel` cap, the hard point a module will take; one accent band on the spine; no ring, no wires, no `truss`. About 16 shells and 900 vertices; the site becomes 24 m wide, not 32.5 m: narrower than anything built.
- **Disciplines:** Blender artist. **Effort:** M. **Risks:** free sites must stay countable, so the plates between them must show; the scaffold was sized to this part.
- **Acceptance test:** re-shoot `t-start` and `p-start`, run `A1/EdgeDensity.py`: each collar's edge share is at most CommandCore's in the same frame, and three sites can be counted in `p-start`.

### A1-05 Radiators read as solar arrays
- **Asset:** `Keel` first; the same board and tile on `SeatShip`, `SurveyShip`, `CommandCore`, `CommandDeck`, `HabitatRing`, `Settler`. **Scene:** the first base frame and every frame after.
- **Evidence:** Software preview `A1/t-start-crop-keel`: the boards at (90-290, 180-325) and (450-640, 135-275) are dark, thin, gridded in cells and carried on a mid-spar; `A1/d-full-dock-close-crop-1150` at (310-380, 240-440): four more. `A1/Measurements.txt` section 2: four boards of 0.46 x 10.06 x 33.0 m on 1.2 m spars. `A1/DecalAxisScale.txt`: the fin tile is 35.62 x 10.69 m on the Keel, 5.73 x 4.43 m on the SeatShip.
- **What the player sees:** solar panels, the one thing D193 rules out, as the first read of the first frame. With its legs and foot ring the Keel is a satellite on a lander.
- **Likely cause:** mesh (a thin board on a mid-spar) and texture (a near-black cell grid); high confidence that it reads so, and it is a judgement. **Severity:** major.
- **Exact proposed change:** show what a radiator is: hot, piped, fed. Split each board into six slats of about 5 m with 0.5 m gaps, hung from a 0.6 m manifold along one long edge, a return pipe on the other and a feed elbow into the body. Repaint the fin tile as lengthwise tubes with no cross lines, used at 5 m a tile everywhere. About +800 to +1,200 vertices on the Keel; texture only on the others.
- **Disciplines:** Blender artist, material artist. **Effort:** M. **Risks:** the tile is in the one image all 25 textured files carry, so every file is re-exported; 0.5 m gaps are under a pixel at the full station.
- **Acceptance test:** re-shoot `t-start`: each board shows at least five slats and a manifold on one edge, with no cross grid; the Keel crop goes in the lead's blind sheet with "solar panel or radiator?" and passes on a majority for radiator.

### A1-06 Lamps are cream boxes on a cream hull
- **Asset:** the 16 parts with `lamp` faces; worst on `DockArm`, `LabBoom`, `ShipyardBay`, `ArrayMast`, `DepotTank`. **Scene:** every lit base frame on the day side.
- **Evidence:** Software preview `A1/d-dock-close-crop-guard-trader`: lamp blocks at (396, 247) and (770, 326) are (241, 211, 162), luminance 0.679; the sunlit hull at (520, 170) is 0.561: 1.2:1 (`A1/Measurements.txt` section 6). `A1/d-full-dock-close-crop-1150` at (275-310, 150-170) and (590-625, 65-80): boxes on the Lab's boom ends. Blender sheet 3: DockArm's two slabs, LabBoom's square; sheet 2 at (280, 165): ShipyardBay's cube.
- **What the player sees:** not lights: pale blocks stuck on. Where state is to be told by light, a lit lamp and the hull beside it are one value.
- **Likely cause:** mesh and material, under a renderer with no bloom or tone mapping, where nothing is brighter than white; high confidence. What the lamps' point lights add is unverified. **Severity:** major.
- **Exact proposed change:** one rule, applied to each of the 16 parts. A lamp face is a strip or ring 0.5 to 0.8 m wide, set 0.2 m deep in a `panel` housing whose rim is at least as wide as the lamp. No free-standing lamp solid; no lamp face touching `hull`. The model is CommandCore's band, where a lit window stands 5.4:1 against its surround.
- **Disciplines:** Blender artist. **Effort:** M. **Risks:** a light must stay 0.25 m clear of a surface, and a housing changes what its cube shadow lets out (device check).
- **Acceptance test:** re-shoot `d-dock-close`: every lamp's luminance is at least five times the median of the 8 px ring round it.

### A1-07 One decal sheet, at any real size
- **Asset:** all textured parts; worst on `CommandCore`, `CommandDeck`, `Freighter`, `DepotTier`, `Raider`. **Scene:** the Dock shot, the start frame, arrival shots 6 to 8.
- **Evidence:** a measurement, `A1/DecalAxisScale.txt`. The four-pane window tile is 5.08 x 1.83 m on DockHub, 7.71 x 1.90 on HabitatRing, 6.52 x 1.26 on ShipyardBay, 17.13 x 3.48 on CommandDeck, and both 6.19 x 4.18 and 25.84 x 3.30 on CommandCore. The CAUTION hatch runs from 1.34 x 3.57 m (ArrayTip) to 10.07 x 4.09 (CommandCore) and 8.54 x 6.90 (Freighter); on the Raider it is 1.11 x 10.09 m.
- **What the player sees:** no steady sense of how big a person is: a 1.3 m storey on one module, a 4.2 m storey on the next, a pressure hatch 10 m wide. The cue that should sell 626 m contradicts itself.
- **Likely cause:** texture (UV mapping), high confidence. **Severity:** major.
- **Exact proposed change:** one real size for each picture tile, re-mapped, UV only: windows 6.0 x 2.0 m, hatch 2.4 m, air lock 3.0 m, label plate 2.4 x 1.2 m, grille 3.0 m, within 15%. A longer face repeats the tile across added edge loops. About +500 to +1,000 vertices over the set.
- **Disciplines:** material artist, Blender artist. **Effort:** M. **Risks:** windows become 3 px tall at the full station instead of 6, and the band must still read as a band.
- **Acceptance test:** `A1/DecalAxisScale.py`: every picture tile within 15% of its set size on every part, and no part with one tile at two sizes.

### A1-08 Command's lock face in the film: a plain drum on a blank wall
- **Asset:** `CommandCore`, the lock and the face that carries it. **Scene:** arrival shots 6 to 8; the film's last image before control.
- **Evidence:** Software preview `A1/a1-p-arrival-08-upbell-112.png` (phone): the lock at (215-565, 1000-1370) is a plain drum with three hoops; the struts at (0-240, 960-1330) and (540-780, 960-1300) are square bars; below y = 1410 Command's hull is one tone with one hairline, at y = 1485, across all 780 px. `A1/PicturedShare.txt`: 69.2% blank, 15.6% hairline only.
- **What the player sees:** the seat of the realm as a pipe and a wall: no door frame, latches, guide lights or umbilical. Nothing says a ship docks here.
- **Likely cause:** mesh and material, high confidence on the phone; the tablet's shot 8 had not landed. **Severity:** major.
- **Exact proposed change:** a film pass on the lock and its one face, not on all six. The drum gets a 0.4 m door collar, four latch housings at 90 degrees, two guide-lamp strips in `panel` housings and one umbilical arm; the struts become brackets faired into the hull; the face gets a 0.25 m `panel` reveal at each deck line and one row of the 2.4 m hatch tile. About +2,000 to +3,000 vertices.
- **Disciplines:** Blender artist. **Effort:** M. **Risks:** at 6 px/m in the base view the new forms are 1.5 to 2.5 px: keep them in the dark band, where they cannot crawl against a pale ground; the byte setting.
- **Acceptance test:** re-shoot `p-arrival-08-upbell-112` and its tablet twin: below y = 1410 on the phone there are at least three tonal zones and no unbroken run over 200 px, and a door frame and latches can be pointed at.

### A1-09 The seat's colour and lights are spent on the wrong things
- **Asset:** the family; chiefly `Collar`, `BuildFrame`, `Trader`, `Raider`, `GuardShip`, `SeatShip` against Command. **Scene:** the Dock shot; a siege.
- **Evidence:** `A1/Measurements.txt` section 5, accent share: GuardShip 17.3%, SeatShip 16.3, Collar 14.3, BuildFrame 13.6, Trader 13.1, Raider 8.7; CommandCore 1.8, CommandCap 1.7, Settler 1.5. Section 3: all 85 lights in all files are one colour, (1.0, 0.67, 0.26), the Raider's eight included. `A1/DecalAxisScale.txt`: the "VZ // CRADLE / ORBITAL" plate is on the Trader. Software preview `A1/t-siege-raiders-x4-nearest.png`, enlarged four times: three raiders of 45 px, grey with amber lamps.
- **What the player sees:** no ownership of colour. Friend, visitor, enemy and scaffolding wear the same blue and the same amber, and the seat itself wears least.
- **Likely cause:** material, how the palette is spent; high confidence. Whether the Raider must differ is the owner's decision. **Severity:** major for Raider and Trader, minor elsewhere.
- **Exact proposed change:** accent is the seat's livery: 2 to 5% on the seat's own parts, 0% on Trader and Raider (those faces become `truss` or `panel`), at most 3% on Collar and BuildFrame. The VZ plate comes off the Trader and the CAUTION stencil off the Raider. The Raider runs dark: no `lamp` face, no light, a black shape against the Shield's strike.
- **Disciplines:** material artist. **Effort:** S. **Risks:** the Trader's blue sphere may be what marks it as a trader; an unlit Raider needs an outline that reads against space.
- **Acceptance test:** accent shares in `Topology.csv` inside those bands; `A1/DecalAxisScale.py` lists no VZ plate on Trader or Raider; a re-shot `t-siege` shows no amber pixel on a raider.

### A1-10 The Shield's coils: 250 m hoops held by nothing, drawn a pixel wide
- **Asset:** `ShieldCoil`. **Scene:** a built Shield at the full station; a siege.
- **Evidence:** Software preview `A1/t-full-shield-crop`: broken lines one pixel wide circle the station like drawn orbits. Blender sheet 5, left: a bare hoop with specks. `A1/Measurements.txt` section 2: two hoops 250.62 m across, tube 0.54 m, 48 small node pieces; every vertex lies between r 124.2 and 125.8 m, so nothing joins a coil to the station.
- **What the player sees:** a diagram over the picture, not a machine. A new Shield level adds a thin ellipse.
- **Likely cause:** mesh and design at this camera's scale: 0.54 m is 0.8 px on the tablet, 0.4 px on the phone. High confidence. **Severity:** major.
- **Exact proposed change:** tube 0.54 to 2.0 m (3 px on the tablet, 1.4 on the phone); six open-truss spokes 1.5 m deep from the hoop to a hub ring on the axis; the 48 node pieces become 12 coil housings of about 4 x 3 m. About +400 vertices.
- **Disciplines:** Blender artist; the assembly seat for clearances. **Effort:** M. **Risks:** spokes 125 m long sweep the space ships berth in; a heavier ring competes with the station's outline.
- **Acceptance test:** re-shoot `t-full-shield` and `p-full-shield`: each coil unbroken along its visible arc, at least 3 px wide on the tablet and 1.5 px on the phone, its spokes visible.

### A1-11 Two schools of ship
- **Asset:** `GuardShip`, with `SeatShip` (A1-03) and `Raider` (A1-09). **Scene:** the Dock shot, where they hang side by side.
- **Evidence:** Blender lineup: cells 1, 3, 4 have needle noses, a wedge prow and canopies; cells 2, 5, 6, 7 are a bus with a dish, spheres on a spine, a spine of crates, a drum with pods.
- **What the player sees:** two games' ships at one dock. The stacks match the station; the darts do not.
- **Likely cause:** design, high confidence. **Severity:** major for the family.
- **Exact proposed change:** the stack is the house style (section 5.2). GuardShip keeps its armoured mid-body and loses the wedge: a flat armoured bow plate with the sensor mast before it. The Raider may keep its fork as the one foreign outline.
- **Disciplines:** Blender artist; the lead for the direction. **Effort:** L. **Risks:** each hull must stay distinct at 23 to 45 px; the silhouette seat's test decides.
- **Acceptance test:** in a re-shot lineup, a reader without the key sorts all the seat's ships into one school.

### A1-12 Three states of a site, one look
- **Asset:** `Collar`, `BuildFrame`, `ShipyardBay`. **Scene:** an empty site, a site being built, a finished Shipyard.
- **Evidence:** Software preview `A1/t-building-crop` (75%): at (100-480, 20-330) the scaffold and what is inside it are one tangle of bars and banded nodes, and the collar below, (200-380, 335-450), is a smaller copy. Blender sheet 2, left, and sheet 4, right. `A1/Measurements.txt` section 5: accent 14.3, 13.6, 7.4%.
- **What the player sees:** "nothing here", "being built" and "a shipyard" told in the same grey bars and blue-banded blocks.
- **Likely cause:** design and mesh, high confidence. **Severity:** major.
- **Exact proposed change:** one grammar each. Collar: closed and quiet, no `truss` (A1-04). BuildFrame: the only open lattice with diagonals, 0.5 m members, plain nodes with no band, and four work lamps in housings, so that building is told by light. ShipyardBay: a heavy gantry of closed 2 m box rails with one cradle and no diagonal wires.
- **Disciplines:** Blender artist. **Effort:** M. **Risks:** four lights on the scaffold are four cube shadow maps while a site builds.
- **Acceptance test:** `Shoot3D.py --mode black` of the three at 60 px tall are told apart without labels; `truss` share at most 5% on the Collar and 25% on ShipyardBay.

### A1-13 Four of the seven materials are one surface
- **Asset:** every solid. **Scene:** everywhere; most plainly when the station turns under the finger.
- **Evidence:** `E/RuntimeTrace.md` lines 272-294: Lambert only, nothing depends on the view. Software preview `A1/t-arrival-02-hollin-012-crop`: hull, bell (`truss`) and fairings (`accent`) differ by flat colour alone. `A1/PicturedShare.txt`: the blank tile covers 88.3% of DepotTank, 82.1% of Settler, 79.3% of DockHub, 79.2% of HabitatRing, 77.8% of CommandDeck.
- **What the player sees:** painted card. Bare metal, painted skin and livery answer the star alike, and turning the station moves no glint.
- **Likely cause:** shader by design, and material; high confidence. It caps C5 at 3 for every part at film distance. **Severity:** major.
- **Exact proposed change:** in the pipeline: (a) build every part in three values (hull 0.69, truss 0.35, panel 0.09) with a dark reveal at every joint, since value is the only material cue Lambert gives; (b) map hull faces to the lightly relieved tiles (seam-line, access-line, bolt-plate) at the sizes of A1-07, so the normal map lets the star rake across them as the station turns. Priced engine option: a star-only specular term, with a strength and a power for each of the seven names from a table and no new image. Cost: the view vector and a few instructions a pixel in the lit pass, the same in the preview's mirror, the shader's tests and ADR-072's text; frame time unmeasured. Best alternative: (a) and (b).
- **Disciplines:** material artist, Blender artist; engine developer for the option. **Effort:** M, riding on A1-07. **Risks:** relief at 1.5 px/m with one sample a pixel may crawl (device check); a highlight would show every 12- and 16-sided drum's facets.
- **Acceptance test:** blank tile at most 40% on the five hero parts in `A1/PicturedShare.txt`; in re-shot `p-motion-turn-00` to `-03` the light inside at least one hull face of each part changes between frames, not only at its edges.

### A1-14 Sockets of 6, 8, 12 and 24 sides meet face to face
- **Asset:** `Keel`, `Collar`, `CommandCore` against the 12-sided modules. **Scene:** every joint of the tower; arrival shot 6.
- **Evidence:** `A1/Measurements.txt` section 4, all at r 7.00 m: Keel head 24 sides, Collar foot and head 8, CommandCore foot 6, the module cores 12. At that radius an 8-sided plate's flats sit 0.53 m inside the circle and a 6-sided one's 0.94 m: 3 to 6 px at the tablet's start. In Software preview `A1/t-start-crop-command` at (325-410, 365-385) the collar's cage hides the joint: measured, not seen.
- **What the player sees:** probably a ledge at each joint that changes as the tower turns: unverified in a picture.
- **Likely cause:** mesh, high confidence for the figures. **Severity:** minor.
- **Exact proposed change:** one socket everywhere: 12 sides at r 7.00 m, with a 0.4 m `panel` reveal ring at each mating face.
- **Disciplines:** Blender artist. **Effort:** S. **Risks:** none to stack heights; `Top` stays.
- **Acceptance test:** `A1/Measure.py` section 4 prints 12 sides for every foot and head at r 7.00 m.

### A1-15 The crown carries no light and its whips vanish
- **Asset:** `CommandCap`. **Scene:** the top of every station; arrival shot 6.
- **Evidence:** `A1/Measurements.txt` section 3: no light, no lamp face; section 2: whips 0.24 to 0.32 m thick, 5 to 10 m long. Software preview `A1/t-start-crop-command` at (275, 55-100), (403, 65-130), (430, 55-95): lines of 1 to 2 px; `A1/a1-p-arrival-06-behind-090.png`: the cap's centre disc is bare.
- **What the player sees:** the top of the seat, where a beacon belongs, is unlit, and the whips are under half a pixel at the full station.
- **Likely cause:** mesh, high confidence; flicker on the turn is unverified. **Severity:** minor.
- **Exact proposed change:** three masts of 0.5 m, the tallest with a `lamp` tip in a `panel` housing and the part's one light; a raised 12-sided hatch with the 2.4 m hatch tile on the centre disc. About +150 vertices and one light.
- **Disciplines:** Blender artist. **Effort:** S. **Risks:** one more cube shadow map above Command's roof.
- **Acceptance test:** re-shoot `t-full` and `t-start`: the beacon is at least 2 px in the first, and each mast an unbroken line in the second.

## 5. The seat's required work

### 5.1 The standard-setting asset

**None reaches the bar.** Lambert shading and blank surface cap material quality for all of them (A1-13). The nearest is the **`Settler`**: `E/Blender/Sheets/Settler-Turnaround.png` (Blender) and `A1/d-dock-close-crop-settler-seat` (Software preview). What it does that the others do not:

- **It is a stack of working vessels.** Engine cluster (175-275, 225-345), two tank spheres (300-450, 150-320), habitat drum (455-640, 95-330), lander pods (600-720, 90-225): each a plain form with one job, on one axis.
- **Curves are smooth and structure is faceted**, so the eye sorts pressure vessels from frames without a material's help.
- **Detail is gathered.** Windows and ribs are all in the drum's band; the spheres and the drum's ends are quiet.
- **It reads in three values**, and spends accent on 1.5%.

On the station the reference is **`CommandCore`** with its decks and cap at play distance (`A1/t-start-crop-command`, Software preview), with the film's caveat of A1-08. Bring the rest to the Settler's form and to Command's band.

### 5.2 Visual style guide: a stack of working vessels

**Form and proportion.**
- A thing is a stack of plain vessels and frames on one axis, each a known function: pressure drum, tank sphere, crate, lattice, dish, bell, radiator. Nothing is streamlined.
- Command is six-sided and nothing else is. Every other drum and every socket is 12-sided. Spheres, tanks and bells are smooth: 24 sides or more, and any ring the film shows above 50 px/m has enough sides to stay within half a pixel of a circle.
- One primary mass takes at least 60% of a part's outline. The widest thing on a module is its pressure hull, unless the attachment is the function: a ring, a dish, an arm.
- An empty or temporary thing is narrower and quieter than a built one.

**Hierarchy of detail.**

| Class | Size | Must read at | Where allowed |
|---|---|---|---|
| Primary | 8 m and over | phone, full station (6 px) | at most three to a part |
| Secondary | 1.5 to 8 m | tablet start and Dock shot (5 px and over) | grouped in one band, one end or one face; half of every primary face stays quiet |
| Tertiary | 0.25 to 1.5 m | the film only | `SeatShip` all over, Command's lock face, `CommandCap`; nowhere else |

Nothing is thinner than 0.25 m. Anything that must be seen in the base view is at least 0.7 m thick, one pixel on the tablet at the full station. Detail gathers; it is never spread evenly.

**Edges and bevels.**
- With no specular a bevel catches no highlight: it only makes a third tone. Bevel only where it is two pixels wide in the part's nearest shot: 0.3 m on a module's primary masses, 0.1 m on the `SeatShip`, 0.05 m at its bell. Delete smaller ones.
- A joint is drawn by a dark reveal, not a bevel: where two masses or two materials meet, a recessed strip of `panel` 0.25 to 0.4 m wide.
- Smooth shading on true curves only. Flats are flat.

**The seven materials.**

| Name | Share of a part's area | Where |
|---|---|---|
| `hull` | 45 to 70% | the skin: pressure hulls, tanks, crates |
| `panel` | 20 to 35%, in at most two continuous zones | the window band, reveals, lamp housings, radiator slats, the bell's inside |
| `truss` | at most 15%; a frame part up to 60% | open structure only: lattices, booms, hoops, thrust frames; never a skin |
| `accent` | 2 to 5%; 0% on anything not the seat's | the seat's livery: one band a part, at collars and the feet of masts |
| `lamp` | at most 1% | only inside a `panel` housing |
| `glass` | real panes only | inside the band |
| `glow` | - | the Shield's field and the hot face, nothing else |

Squint test: at 100 px a part reads in three values.

**Lights.**
- The lit band says people are here. One window size.
- The work lamp is a strip or ring 0.5 to 0.8 m wide in a dark housing, where work happens: a lock, a berth, a bay.
- One beacon a station, on the cap.
- None on the wreck; none on the Raider, if the owner agrees.
- Lit, recovering and dark are told by the band and the lamps, never by a change of colour.

**Scale cues**, each at one real size within 15%: window tile 6.0 x 2.0 m, hatch 2.4 m, air lock 3.0 m, label plate 2.4 x 1.2 m, grille 3.0 m. The VZ stencil goes on the seat's property only.

**What the science forbids** (D193, D302): wings, fins and swept planes, and with them pointed noses and canopies; solar arrays, so a radiator is slats on a manifold with a feed, never a celled board on a mid-spar; a visible plume; a solid Shield; a level that is not a count; a wreck that looks opened; state told by colour alone.

**Do** (each Software preview):
1. `A1/t-start-crop-command`, upper half: one mass, one dark band holding every window and the lock, quiet pale faces.
2. `A1/d-dock-close-crop-settler-seat`: plain vessels in a row, detail in one drum.
3. `A1/d-full-dock-close-crop-1150` at (370-545, 210-430): four decks, four pairs of boards: a level is a count.

**Do not** (each Software preview):
1. `A1/t-start-crop-command` below y = 370: the Collar's cage of small boxes.
2. `A1/t-start-crop-keel` at (90-290, 180-325): a dark celled board on a mid-spar.
3. `A1/t-arrival-05-bell-072-crop`: a curve with too few sides for its shot, round a light that lights nothing.

### 5.3 Family consistency

- **Station.** One family, led by Command; `DockHub`, `LabCore`, `HabitatRing`, `CommandDeck` and the Depot follow it. Three parts break it: the `Collar` (loud where it should be silent), the `Keel` (a lander with solar wings), the `ShieldCoil` (a line, not an object).
- **Frames.** `Collar`, `BuildFrame` and `ShipyardBay` share one look for three meanings (A1-12).
- **Ships.** Two schools (A1-11), with the hero in the wrong one. Geometry is spent against exposure: the ship the film holds at 147 px/m has 2,812 vertices, and the `Freighter`, seen no closer than the Dock shot, has 9,496.
- **Visitors and enemies** wear the seat's livery, lamps and stencils (A1-09).
- **Effects against solids.** `ShieldField` is restrained at rest and fits; its strike is the only saturated colour I saw. `Exhaust` is a flat disc. Neither lights the solid beside it, so both sit on the picture, not in the world.

### 5.4 The first five minutes

Judged as a premium game's opening, from the frames I saw (each Software preview).

- **Shot 2, over Hollin** (`A1/t-arrival-02-hollin-012-crop`): the planet carries the frame; the ship before it is a bare dart with solar-looking boards.
- **Shot 3, the wreck** (`A1/t-arrival-03-wreck-031-crop`): about 110 px against the planet: whole, unlit, a probe. Restrained and right. Nothing in this frame reads as opened or stripped.
- **Shot 5, into the bell:** the film's key image fails on the hero asset (A1-01, A1-02).
- **Shot 6, behind Command** (`A1/a1-p-arrival-06-behind-090.png`, phone; `A1/t-arrival-06-behind-078-x0.5.png`, tablet, half size): the best frame of the film: the cap's plates in the foreground give scale and craft.
- **Shot 7, the side** (`A1/t-arrival-07-side-099-x0.5.png`, half size): the dark Command is handsome; the eye goes to the collars' cage below it and the dart beside it.
- **Shot 8, up the bell** (`A1/a1-p-arrival-08-upbell-112.png`): a yellow disc over a plain drum and a blank wall (A1-08).
- **Control, draw-back, light-up:** not landed; unverified.
- **The first base frame** (`E/Preview/Gameplay/p-start.png`, `A1/t-start-crop-command`): Command is a strong top; under it the centre of the frame is three cages and the foot is a satellite. `A1/t-founding-dark-crop` (75%), Command on the Keel with no collars, is the stronger composition, which says what the collars cost.

The direction is right: slow, physical, quiet, a dark station that wakes. But the two shots that carry the story are on the least finished model, and the first frame of play puts its busiest object where nothing is.

### 5.5 What the proposals cost in vertices (my estimates)

| Change | Part today | Estimate |
|---|---:|---:|
| A1-01 `SeatShip` aft | 2,812 | +2,000 to +2,500 |
| A1-03 `SeatShip` hull | | +1,000 to +1,500 |
| A1-08 `CommandCore` lock face | 6,424 | +2,000 to +3,000 |
| A1-05 `Keel` radiators | 3,797 | +800 to +1,200 |
| A1-07 edge loops for decals | the set | +500 to +1,000 |
| A1-10 `ShieldCoil` | 2,880 | +400 |
| A1-15 `CommandCap` | 1,380 | +150 |
| A1-04 `Collar` | 2,886 | -2,000 to -1,900 |
| **Net** | 94,972 | **+4,850 to +7,850** |

The set would stand at about 99,800 to 102,800 vertices against the current setting of 100,000. The byte setting binds sooner: 113,328 bytes are free, which is 2,179 vertices at 52 bytes each before any index, so the first of the larger changes passes it. Both constants would rise (`NeuronClient/GltfModel.h:55-56`, their mirror in `Tools/StationModels/GltfModel.py`, a test, ADR-079's text). Nothing here adds a draw, an image or a texel. Lights: A1-15 adds one, A1-12 four, A1-02 (c) one; A1-09 removes the Raider's eight. Frame time, memory and battery on a device are unmeasured.

## 6. What I would put in a trailer today, what would hold back release, what I would fix first

**In a trailer today** (each Software preview):
- arrival shot 6 with the cap in the foreground: `A1/a1-p-arrival-06-behind-090.png`;
- the Command 5 tower with the Lab at the Dock shot: `A1/d-full-dock-close-crop-1150`;
- the Settler at the Dock: `A1/d-dock-close-crop-settler-seat`;
- the wreck against Hollin: `A1/t-arrival-03-wreck-031-crop`;
- the dark station before its collars: `A1/t-founding-dark-crop` (75%).

**Would hold back release:** arrival shots 5 and 8 (A1-01, A1-02, A1-08); the start frame's collars (A1-04); the Keel as a solar satellite (A1-05); lamps as cream boxes (A1-06); the Shield's coils (A1-10).

**Fix first, in this order:**
1. `SeatShip` aft and a dark throat (A1-01; A1-02 a and b).
2. `Collar` (A1-04).
3. The lamp rule (A1-06).
4. Radiators (A1-05).
5. Command's lock face and one decal scale (A1-08, A1-07).

## 7. Unverified and open

**Needs a device.** Final appearance of everything. The lamps' point lights and their shadows, which the preview leaves out and which bear on A1-06. Crawl and flicker of thin members at one sample a pixel (A1-04, A1-10, A1-15). How the normal map filters at 1.5 px/m (A1-13). Frame time, memory and battery for any change.

**Not seen by me.** Tablet shot 8, the control and draw-back, the light-up. Motion between frames: the Shield's drift and filaments, a strike, the station's turn. `ArrayTip` in a game frame. The socket steps of A1-14 in a picture. The turnaround sheets of 20 parts: my C2 for those rests on two reduced Blender frames each and the game frames named.

**For the owner.**
- May a radiator be pale, or glow dull red, and not near-black (A1-05)? It is the plainest way to stop the solar read, and it touches how state is told by light.
- Is a pointed nose a swept surface under D193 (A1-03, A1-11)?
- Should the Raider run dark, and should visitors and enemies be barred from the seat's accent and stencils (A1-09)?
- May the hot face light the bell (A1-02 c)? It amends ADR-073.
- To what should the two settings rise (section 5.5)?

**For other seats.** Assembly: the `Freighter` hangs across Command's foot at the Dock shot, `A1/d-full-dock-close-crop-1150` at (215-610, 545-690) (Software preview). Interface: callout lines cross the station in `A1/t-start-crop-command` at y = 238, 418 and 506 (Software preview). Lighting: the throat's cap is evenly sunlit at the bottom of a 2.9 m bell at 66 s (`A1/HotFace.txt`).

**For the lead.** `Build/CheckFormat.py` reports one file not formatted: `E/Tools/ReviewDriver.cpp`, the review's own tool. I did not touch it.
