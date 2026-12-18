# VectorZero models: how they are loaded, assembled, placed and drawn

Scout report, read-only. Nothing was run: this container has no D3D12 and I did not build the game. "Checked" means I read the code, files or docs at the cited line. "Computed" means I did arithmetic on checked numbers. "Inferred" means my reading of how the code behaves. The GLB figures (empties, lights, images, bounds, triangles) come from a read-only Python script over `GameData/Models/*.glb`. They are accessor counts, not the loader's welded table.

## 0. Pipeline in one paragraph

- **Load (checked).** `Client.cpp:160-171` builds a `GltfFile` per part from `STATION_PART_NAMES` (`NeuronClient/StationParts.h:47-51`) and the required empties in `StationParts.h:78-87`. `LoadGltfFolder` reads `<exe>/GameData/Models/<Name>.glb` on a worker thread (`Client.cpp:209-216`). Mips are made on the CPU by `MakeTableMips` (`Client.cpp:216`). `CreateStation` uploads the table with `CreateMeshes(..., STATION_MULTISAMPLE, &mips)` (`Client.cpp:769`).
- **One table.** All parts share one vertex buffer and one index buffer (`MeshPipeline.cpp:845-890`, `ModelTable.h:143-167`).
- **Vertex and index format (checked).**
  - A vertex is 52 bytes (`ModelTable.h:21`, `static_assert` at `:108`). It holds position (float3), normal (float3), material (u32), uv (float2) and tangent (float4) (`ModelTable.h:100-107`, layout at `MeshPipeline.cpp:741-752`).
  - Indices are `DXGI_FORMAT_R32_UINT` (`MeshPipeline.cpp:886`).
- **Budget (checked).** At most 100,000 vertices and 6,500,000 bytes over all parts (`GltfModel.h:55-56`). Computed: the 27 files' POSITION accessor counts sum to 94,972, which is 95% of the vertex budget. The loader welds corners, so the table count can differ; I did not run the loader.
- **Assembly (checked).** `PlanStation` (`BaseStation.cpp:440-533`) turns a base snapshot into sections. `StationInstances` (`:535-696`) turns sections into `MeshInstance`s: a 3x4 world matrix, a `lamp` share and a part index. Stacking heights and turns come from each part's `Top`/socket empties via `StationGeometryOf` (`:782-829`). The README (`Tools/StationModels/README.md`, section 4) and `Seed/Assembly.py` are the offline twin.
- **Draw (checked).** `DrawList::DrawMeshes` (`DrawList.cpp:383-394`) queues one `MeshPass` per call. `Renderer::Record` (`Renderer.cpp:195-215`) calls `MeshPipeline::Record` for each pass.
- **Callers of `DrawMeshes` (checked).** Exactly three screens call it: `BaseScreen.cpp:2498`, `ArrivalScreen.cpp:347` and `LightBench.cpp:261`. The preview's `textured-slab` scenario also calls it (`Driver.cpp:1803`). The system map (`SystemScene.*`, `SystemScreen.*`) draws no GLB part. `SystemScreen` only holds the table to hand it to base screens (`SystemScreen.h:164,274`; no `Mesh*` or `StationPart` match in `SystemScene`/`SystemScreen`).

## 1. Per-part usage table

Notes that apply to every row:
- "Base view" means `BaseScreen::ShowStation` (`BaseScreen.cpp:2104+`). Every base the player owns draws its own station. The body's radius and orbit come from the snapshot (`BaseStation.cpp:444-447`).
- The seed station geometry defaults (`BaseStation.h:100-113`) are only a fallback. A loaded table names every point.
- Levels above the table's top are drawn at the top (`StationLevelOf`, `BaseStation.cpp:47-53,404`). Maxima: Array 4, Lab 3, Command 5, Dock 5, Habitat 6, Shipyard 3, Depot 6.
- "Max" is the most instances at once in one view.

| # | Part | Referenced at | Scene | Condition | Max | Class |
|---|---|---|---|---|---|---|
| 0 | Keel | `BaseStation.cpp:567` (`StationInstances`), `:799` (Top) | base, arrival, bench | Always: first section of every plan (`:458`). Lit at `lampShare`. | 1 | ACTIVE |
| 1 | DepotTier | `BaseStation.cpp:593` | base, arrival, bench | Depot built or rising: one tier per two levels, so level >= 1, 3, 5 gives tier 1, 2, 3 (`:586-593`) | 3 | ACTIVE |
| 2 | DepotTank | `BaseStation.cpp:596` | same | One per Depot level, on socket `Tank1`/`Tank2` of its tier | 6 | ACTIVE |
| 3 | ShipyardEnd | `BaseStation.cpp:602,611` | same | Shipyard built or rising; always 2 (foot and head) | 2 | ACTIVE |
| 4 | ShipyardBay | `BaseStation.cpp:607` | same | One per level, level >= k | 3 | ACTIVE |
| 5 | HabitatRing | `BaseStation.cpp:620` | same | One per level | 6 | ACTIVE |
| 6 | DockHub | `BaseStation.cpp:634` | same | One per Dock level | 5 | ACTIVE |
| 7 | DockArm | `BaseStation.cpp:635` | same | One per Dock level. Arm k turned 180 degrees x k (`:635`), so arms alternate to +X and -X. | 5 | ACTIVE |
| 8 | CommandCore | `BaseStation.cpp:641` | same | Command >= 1 (every base is founded with it) | 1 | ACTIVE |
| 9 | CommandDeck | `BaseStation.cpp:644-647` | same | Command level n gives n-1 decks | 4 | ACTIVE |
| 10 | CommandCap | `BaseStation.cpp:650` | same | With Command, always on the top | 1 | ACTIVE |
| 11 | LabCore | `BaseStation.cpp:655` | same | Lab built or rising | 1 | ACTIVE |
| 12 | LabBoom | `BaseStation.cpp:656-659` | same | One per Lab level, `min(level, 3)`, at `Boom1..3` | 3 | ACTIVE |
| 13 | ArrayMast | `BaseStation.cpp:668` | same | One per Array level | 4 | ACTIVE |
| 14 | ArrayTip | `BaseStation.cpp:672` | same | With the Array, on the top mast | 1 | ACTIVE |
| 15 | Collar | `BaseStation.cpp:571` | base, arrival, bench | One per free site: not built, not a Mine/Ice works, not a rising module (`:482-494`). Command sets 6 to 10 sites (`Design/Game/Station.md:57`). The preview's start base has three (`BaseStation.h:548-549`). `lamp` is 1 only while the site's build is Planned (waiting for a crew). | one per free site | ACTIVE |
| 16 | BuildFrame | `BaseStation.cpp:680-693` | base, arrival | One per section that is Rising or Upgrading (`:680`), stretched to the section's height (`:688`) | one per section in build | CONDITIONAL: a module under construction or upgrade |
| 17 | ShieldField | `ShieldGlow.cpp:171`; `BaseScreen.cpp:1783-1796`; `LightBench.cpp:120` | base, bench | `_base.walls > 0` (`BaseScreen.cpp:1783`), i.e. Shield built. Glow pass, no lamp (`ShieldGlow.cpp:158`). | 1 | CONDITIONAL: Shield level >= 1 |
| 18 | ShieldCoil | `ShieldGlow.cpp:174` | base, bench | One per Shield level, `min(walls, 5)` (`BaseScreen.cpp:1787`), skipping the Dock's band (`ShieldGlow.cpp:119-137`) | 5 | CONDITIONAL: Shield level n gives n coils |
| 19 | SeatShip | `BaseScreen.cpp:1991-1996`; `ArrivalScreen.cpp:292-306`; `LightBench.cpp:116-119` | base, arrival, bench | Base: `_base.seatDocked` and a Command section exist. `seatDocked` is the seat docked at that body, not in flight (`SystemScreen.cpp:244`). Arrival: always, the player's ship. | 1 | ACTIVE (base: when the seat is at that body) |
| 20 | SurveyShip | `BaseStation.cpp:703,713` (`HullOf`); `ArrivalScreen.cpp:321-331` (wreck) | base, arrival, bench | Base: a Survey ship docked at this place, or arriving or leaving. Arrival: also the wreck, drawn in every shot. | one per docked ship | ACTIVE |
| 21 | GuardShip | `BaseStation.cpp:707` | base, bench | Guard ship docked here | one per docked ship | ACTIVE (after Shipyard 2 and the research, `ShipKind.cpp`) |
| 22 | Freighter | `BaseStation.cpp:711` | base, bench | Freighter docked here | one per docked ship | CONDITIONAL: needs Shipyard 3 and the research |
| 23 | Settler | `BaseStation.cpp:705` | base, bench | Settler docked here | one per docked ship | CONDITIONAL: a built settler is spent when it founds |
| 24 | Trader | `BaseStation.cpp:709`; `BaseScreen.cpp:1900-1903` | base, bench | `_base.traderDocked` and `now < traderDocked + TRADER_AT_DOCK` (1 sim hour, `BaseScreen.cpp:90`). It is "never sent" (touch skipped, `:2022`). | 1 | CONDITIONAL: the trader's call |
| 25 | Raider | `BaseScreen.cpp:1733-1754` | base only | `_base.siegeSince` has a value: always 3 instances | 3 | CONDITIONAL: siege |
| 26 | Exhaust | `ArrivalScreen.cpp:335-344` | arrival only | `CoreHeat * 2700 K >= 500 K` (`CORE_DARK_KELVIN`, `ArrivalScreen.cpp:72`). Film time is about 60.7 s to about 123.7 s (computed from `Arrival.cpp:341-359`). | 1 | CONDITIONAL: first launch of a run only (D315 lets the developer page replay it) |

Result:
- All 27 parts are referenced by game code. There are no UNUSED parts.
- No part is TEST-ONLY. The only test-only artifact is the `"Frame"` row in `Tests/GameAppTests/StationTable.h:77`, and the `Tests/NeuronClientTests/Fixtures/TexturedSlab.glb` fixture (section 6).
- The arrival shows only SeatShip, SurveyShip (as the wreck), Exhaust and the station. No other ship is drawn there.

### The seven ships

How each reaches the screen (checked):
- **Which ships and where.**
  - `ReadBerths` (`BaseScreen.cpp:1885-1967`) takes every base ship with `status == Docked && place == _base.place`, plus the trader while it calls.
  - `HullOf` maps `ShipKind` to a part (`BaseStation.cpp:698-714`). `ShipKind` has only five values (`CommonLogic/ShipKind.h:21-28`), so Raider and SeatShip are never berthed.
- **Place by slot, not by class.** Slot is the first free slot, and a ship keeps its slot (`BaseScreen.cpp:1904-1927`). `PlaceShips` (`BaseStation.cpp:831-932`) gives:
  - slots 0 to arms-1: one per Dock arm, topmost arm first (arms = Dock level);
  - the next 2 slots (`COMMAND_PLACES`, `:38`): Command's berths, beside the seat ship at the lock;
  - the rest: in line beyond the arm ships, `SHIP_LINE_PITCH_METERS = 130` apart (`BaseStation.h:201`), an arm at a time;
  - with no Dock (arms == 0): every ship at Command, in pairs, each pair further out from the face (`:914-917`).
- **Berthed ships do not move.** A ship at its berth is a static instance with `lamp = 1.0` (its running lights) (`BaseScreen.cpp:1985`). The `MESH_INSTANCE_MOVES` flag is set only on ships in `m_shipMoves` (`:2006-2009`).
- **Motion** (details in section 2): a ship arriving or leaving is animated for `SHIP_LEAVE_SECONDS = 5 s` of screen time.
- **When a move starts** (`BaseScreen.cpp:1930-1961`), only if all of these hold:
  - a clock runs and reduced motion is off;
  - the previous frame's snapshot is within `SHIP_MOVE_GAP` (10 sim minutes, `:95`);
  - a ship vanished from the berths while the report says Flying, or it is the trader leaving; or a ship appeared that was flying here, or it is the trader arriving.
  - Otherwise the ship simply appears or disappears. Examples: a screen that was away, or reduced motion. This is inferred from the `m_shipMoves.clear()` branch at `:1931-1934`.
- **Is the `Frame` empty of ShipyardBay read by anything? No (checked).**
  - The file has `Top` and `Frame` (`ShipyardBay.glb` empties, from my read).
  - `Frame` is not in `STATION_REQUIRED_NODES` (`StationParts.h:78-87`). No `.cpp`/`.h` under `GameApp` or `NeuronClient` names `"Frame"`.
  - The README says "Not read by the game yet" (`README.md:137`; also `:131`). It exists in `Seed/WriteGlb.py:133` and `Tests/GameAppTests/StationTable.h:77`.
- **Is the Raider drawn at the station? Yes, only during a siege** (`BaseScreen.cpp:1729-1754`):
  - 3 instances, nose to the axis, at `RAIDER_STANDOFF_METERS = 3,000` m beyond the station's axis (`BaseStation.h:295`);
  - screen shares `SIEGE_RAIDER_PLACES = {{0.12,0.10},{0.86,0.24},{0.20,0.42}}` of the spire box (`BaseScreen.cpp:79`), placed by `StationCamera::WorldAt` (`BaseStation.h:503`);
  - `lamp = 1`, flag `MESH_INSTANCE_MOVES` (`:1752-1753`);
  - no fire is drawn (`:1757`).
  - The tests assert 3 under siege and 0 in peace (`BaseViewTests.cpp:3844,3898,3902`).
  - The Raider is not in the light bench's ship list (`LightBench.h:42-44`), so it is never in `--measure-lights`.

## 2. Ship placement and motion

### At a Dock arm (`BaseStation.cpp:855-885`)
- **Berth point.** The `Berth` empty of `DockArm.glb`, read as a position and a `forward` (`BaseStation.cpp:823-827`). The file's berth is at x=55, y=6 (arm bounds x 9.2 to 55, from my read). `StationGeometry` default `berth = {55,6,0}`, `berthNose = {1,0,0}` (`BaseStation.h:112-113`).
- **Tail at the berth.** The ship's centre is half its `HullSizeOf` length further along the nose. Slot `n >= arms` adds `inLine x 130 m`.
- **Hull length is hard-coded.** `HullSizeOf` (`BaseStation.cpp:716-738`): length, half-width, half-height.

| Hull | Length | Half-width | Half-height |
|---|---|---|---|
| SeatShip | 30 | 5 | 7.4 |
| SurveyShip | 45 | 20.7 | 10.5 |
| GuardShip | 60 | 14.4 | 11.5 |
| Freighter | 110 | 19 | 5.5 |
| Settler | 120 | 17.7 | 17.7 |
| Trader | 80 | 15 | 12.1 |
| Raider | 50 | 17.4 | 9 |

  My bounds read of the 7 files matches these.
- **Arm height and turn.** `height = dock foot + hubTop x (hubs below) + dockArm.height + berth y`. Turn = hub and socket turns + 180 degrees x (arm % 2) (`:868-873`).
- **Reach (comment only).** The Assembly.py comment says ships reach 175 m along their arms and 24 m above, 12 m below (`Seed/Assembly.py:27-28`). Coils keep 15 m clear of the Dock section (`DOCK_CLEARANCE`, `ShieldGlow.h:39`).

### At Command (`BaseStation.cpp:887-907`)
- **The lock.** The `Lock` empty of `CommandCore.glb` is read for position only (`BaseStation.cpp:819-822`); the file's lock is z=36 (core z bounds -27.6 to 36). Default `lock = {0,15,36}` (`BaseStation.h:111`).
- **SeatShip** (`SeatShipAt`, `:965-977`):
  - turned 90 degrees about X (nose up the spire, belly to the lock);
  - moved to (lock x, Command foot + lock y, lock z + `SEAT_SHIP_OUT_METERS` 2.4, `BaseStation.h:116`).
  - The README says the game takes the face as +Z "whatever the empty's turn" (`README.md:~133`, table row for the lock).
- **Command berths** (the 2 slots after the arms):
  - x = ±(5 + `SHIP_SIDE_GAP_METERS` 4 + length/2), y = lock height;
  - z = lock z + 1 + the ship's half-width + ring x (2 x 20.7 + 4), where 20.7 is the Survey half-width (`:898-900`);
  - nose along ±X, `away` = +Z. Each further pair stands further out from the face.

### Leave and arrive (`BaseStation.cpp:979-996`, constants `BaseStation.h:228-235`)
- **Constants.**
  - `SHIP_BACK_OFF_MILLI_G = 20` for `SHIP_BACK_OFF_SECONDS = 2` ship time.
  - Then the drive at the kind's thrust (`ShipThrustMilliG`): Survey, Guard, Trader 1,000 mG; Settler, Freighter 300 mG (`CommonLogic/Tuning.h:435-442,160-162,460`).
  - Screen runs `SHIP_LEAVE_TIME_SCALE = 12` times faster; whole move `SHIP_LEAVE_SECONDS = 5 s`.
- **Computed distances at the move's end** (60 s of ship time):
  - back-off 56.5 m, plus 169.5 m more along `away`, about 226 m in total;
  - along the nose: 6,355 m (1,000 mG) or 1,906 m (300 mG).
  - The camera's far plane is `distance + max(around, 3,750)` (`BaseStation.cpp:1129-1130`). A 1,000 mG ship passes it before the 5 s ends (inferred).
- **Direction.** An arriving ship runs the same path backwards: `LeavingBerth(berth, SHIP_LEAVE_SECONDS - seconds)` (`BaseScreen.cpp:2006`). The whole base screen redraws at display pace while a move runs.
- **No plume or beam is drawn.** "nothing in a vacuum for one to light" (`BaseStation.h:226-227`). Sounds are placed from the same path (`BaseScreen.cpp:2057-2090`, D329).
- **Part-specific state.** None of the above uses the part files, only hull size, `Berth` and `Lock`.

### SeatShip and Exhaust (arrival only)
- **Where each is drawn.** SeatShip: `ArrivalScreen.cpp:292-306`. Exhaust: `:335-344`, added after the hull. In the base view Exhaust is never drawn (no `Exhaust` match in `BaseScreen`).
- **Pose.** `ArrivalShipPose` (`Arrival.cpp:556-570`):
  - X-rotation `pitch = PI - PI/2 x ShipTurnShare`, so tail first at the start and nose up the spire at the lock;
  - then Y by the station's turn;
  - then moved to the dock point plus `face x ShipOutMeters`.
  - Dock point = (lock z + 2.4) out along the lock's face at the lock height (`:548-554`).
- **Exhaust pose.** `ArrivalExhaustPose` (`:572-577`) is the ship pose after a move of `SEAT_SHIP_NOZZLE_EXIT_METERS = 15 m` along the ship's +Z (`Arrival.h:64`).
- **Flags and the hot face.**
  - Exhaust instance: `lamp = CoreHeat` (0 to 1) and `flags = MESH_INSTANCE_HOT` (`MeshView.h:32`, `ArrivalScreen.cpp:341-342`).
  - The glow pixel shader sees the flag in the high half of `g_lightCount` (`MeshGlowPS.hlsl:44,131,158`) and returns `g_starColor x GreyBody(2700 K x lamp)` with alpha 0 (`:160`).
  - Computed: at 2,700 K the grey body is 27,963 / 16,940 / 6,640 times a star-lit white face in R/G/B (`MeshGlowPS.hlsl:147-154`, constants `:134-143`). It saturates the 8-bit target. At 1,500 K R/G are still 25.8/7.3.
- **Exhaust.glb is a disc, no light.** The file has 33 vertices and 32 triangles, one `glow` material, no empties, no lights (my script). It is made by `MakeExhaust.py`: a 32-segment disc across the throat, 0.04 m downstream of the ship's throat face (`MakeExhaust.py:41,13`). The throat is `THROAT_IN_BELL_METERS = 2.905` up the bell (`Arrival.cpp:71`).
- **There is no hydrogen plume and no spot light.**
  - "whose plume is dark and whose bell the hydrogen cools" (`ArrivalScreen.cpp:332-334`).
  - "Its light on the station is not drawn (ADR-073)" (`:334`, `ADR-073:80`).
  - `MeshGlowPS.hlsl:17-21` says the same.

## 3. Cameras

### Base view (`StationCamera`, `BaseStation.cpp:1093-1173`)
- **Projection.**
  - Vertical FOV `STATION_FIELD_OF_VIEW_DEGREES = 20` (`BaseStation.h:297`), perspective, aspect = the spire box's width / height.
  - `MeshLookAt` is built with `near = max(1, distance - around)` and `far = distance + max(around, RAIDER_STANDOFF_METERS x 1.25 = 3,750)`. `around = hypot(H/2, reach) x 1.5` (`:1127-1130`).
  - Depth buffer `D32_FLOAT` (`MeshPipeline.h:73`).
- **Pitch** (`BaseStation.cpp:358-366`).
  - `acos(R/(R+h)) - FOV/2`, with `R = 1,700,000 m` and `h = 200,000 m` (`BaseStation.h:77-78`). That is 26.5 degrees minus 10 degrees = 16.5 degrees for Cradle (`BaseStation.h:367-368`).
  - The screen overrides it by `StationPitchOnLine` so the horizon sits where Cradle's does (`BaseScreen.cpp:2303`).
  - Veil and Marrow differ (`BaseStation.h:362-364`). No pitch control for the player.
- **Default distance and fit** (`:1116-1131`).
  - `viewPerMeter = 2 tan(FOV/2) = 0.35265`.
  - `distance = 1.2 x max(H / viewPerMeter, 2 x reach / (aspect x viewPerMeter))`.
  - `H = plan.heightMeters`; `reach` = widest section girth, and the ships' sweep when ships are waiting (`:1104-1114`, `StationCamera` third argument).
  - Eye = (0, H/2 + distance sin(pitch), distance cos(pitch)), aimed at (0, H/2, 0).
- **Fit to the box** (`:1134-1172`).
  - Each section's drum corners are projected through the unframed view to get NDC spans `spanX`, `spanY`.
  - The scale is `m_scaleY = boxHeight / max(spanX, spanY)`, from `share = min(boxW/(spanX x halfW), boxH/(spanY x halfH))`, `m_scaleY = share x halfH`.
  - The axis goes to the box's middle column, and the foot of the station goes to the box's bottom edge (`m_footY = box.bottom`).
- **No zoom and no orbit control.**
  - Pinch and wheel leave for the system map ("A pinch and the wheel are WentOut's", `BaseScreen.cpp:1678`).
  - A horizontal drag turns the station about Y: half a turn across the region (`BaseScreen.cpp:1697`), unbounded, wraps by `remainder`. After release it holds `STATION_HOLD_MILLISECONDS = 3,000` and eases back in `STATION_EASE_MILLISECONDS = 600` (`BaseStation.h:566-567`).
  - The station rests turned `STATION_REST_RADIANS` = 20 degrees (`BaseStation.h:306`).
- **Box.**
  - `spireBox` is the region minus callout columns and marks: top `region.top + mark`, bottom `limbTop - spacing`, `limbTop = area.bottom - area.height x LIMB_SHARE (0.17)` (`BaseScreen.cpp:2182,2281-2284`, `:60`).
  - So box height is at most 0.83 x area height - mark - spacing.
  - Width: labels (desktop, `SizeClass::ThreePanes` with area >= 180 mm, `BaseScreen.cpp:2155-2156`) take columns. Phone and tablet use marks without labels, so the station box is wider. Minimum station width 14 mm (`STATION_LEAST_WIDTH_MILLIMETERS`, `:65`). Marks are max(target/2, 5 mm) (`:63`).
- **Size classes.** Only the layout differs; FOV, pitch, near/far and the fit rule are the same for phone, tablet and desktop.
  - Preview sizes and pixel density (`Driver.cpp:1466-1483`): phone 780x1688 at 780/70 = 11.14 px/mm; tablet 2560x1706 at 2560/274 = 9.34 px/mm; desktop 3200x2000 at 2x96/25.4 = 7.56 px/mm.
  - I did not compute each class's `spireBox` pixels (they depend on the callouts and the preview's chrome): UNRESOLVED without running `Tools/ScreenPreview` (`m_layout.station` after `ShowStation`, `BaseScreen.cpp:2326`, holds it).
- **Pixel formula (computed from the above).**
  - `focalPixels F = m_scaleY / tan(10 degrees) = m_scaleY x 5.671` (`FocalPixels()`, `BaseStation.cpp:1334-1337`).
  - An object of length L at depth z (eye to object, near `m_distance`) covers `about F x L / z` pixels across the view.
  - Rough shortcut at rest, when height binds: `pixels ~ boxHeightPx x L / H_projected`. For the home Command-1 station (H = 130 m per `README.md:~118`) the 30 m SeatShip, nose up, is about 23% of the box height. For the full 626 m station about 4.8%. This ignores pitch foreshortening and the ships' drum (inferred).
  - With ships docked the rest camera frames the ships' drum too, so the station shrinks (`BaseScreen.cpp:2299,2305`).
- **Closest zoom = the Dock shot** (no farther zoom exists besides the map approach).
  - Trigger: the Ships panel heading is tapped, or a send sheet for a ship is open (`BaseScreen.cpp:1860,2864,3326`).
  - Glide: `DOCK_GLIDE_MILLISECONDS = 1,200`, smoothstep (`BaseScreen.cpp:87,1863-1883`).
  - Camera (`BaseStation.cpp:1175-1217`):
    - distance `D(s) = m_distance x (shotDistance / m_distance)^s`;
    - orbit `-0.4 rad` times s (`DOCK_ORBIT_RADIANS`, `BaseStation.h:281`);
    - target moves from the station's middle to the shot's middle;
    - `shotDistance = max(F x halfWidthM / roomX, F x halfHeightM / roomY)`, `room = 0.9 x (distance from the station's middle pixel to the nearest edge of the region)` (`DOCK_SHOT_FILL = 0.9`, `:44`).
  - So at the Dock, pixels per metre at the shot's middle is `min(roomX / halfWidthM, roomY / halfHeightM)`.
  - `halfWidthM`/`halfHeightM` come from `DockShot` (`:998-1067`): the Dock/Command drum plus every berth's box of the "framed" berths (every arm's first place and Command's two, each as the longest hull, so the view does not jump as ships change).
  - Near plane at the Dock: `max(1, min(distance - around, distance x 0.1))` (`:1213-1215`).
- **From the map.** When the player enters from the system map, `StationCamera(... StationApproach)` (`:1219-1314`) comes in from the map's view over a log-distance profile (`ApproachExponent`, `ApproachLogLeft`, `BaseStation.cpp:253-262`): the station is a tenth of its rest size by 60% of the time (`APPROACH_TENTH_SHARE = 0.6`, `BaseStation.h:437`). That is the farthest framing.

### Arrival (`ArrivalViewAt`, `Arrival.cpp:662-809`; shots `Arrival.h:116-125`)
- **Camera and clock.** Perspective `ArrivalCamera` (`Arrival.cpp:421-436`): `focal = frameHeight/2 / tan(FOV/2)`. A shot's field is the horizontal lens in a tall frame: `FieldUpTheHeight` widens it in portrait (`:622-630`). Shot far plane is `FILM_FAR_METERS = 20,000` (`:73`). The film clock includes the black 1.2 s.
- **Station drawn in every shot.** The whole station (`StationInstances`) and the wreck and SeatShip are in every frame; whether you see them is the camera's business (`ArrivalScreen.cpp:284-344`).
- **The wreck is a SurveyShip.** Lamp 0, `MESH_INSTANCE_MOVES`. It tumbles once per 150 s about an axis tipped 0.6 rad (`Arrival.cpp:648-660`). It sits on the line to Hollin at the lock's height (`:634-646`).

| Shot | From (ms) | Field (deg) | Camera position and target | What it is aimed at |
|---|---|---|---|---|
| 1 Stars | 0 (black until 1,200) | 40 | eye = ship centre; looks (-0.2 right + 0.4 face, 0.9 up) (`Arrival.cpp:700-704`); near 10 m | the stars, away from the bodies; premise line 1 (1,200 to 8,500) |
| 2 HollinOverNose | 9,000 | 10 | eye 300 m (`OVER_NOSE_METERS`) back from the ship's nose on the line that puts the nose 3.5 degrees below Hollin; tilts from Hollin down to 2.2 degrees over the limb between +4 s and -3 s of the shot (`:705-720`); near 20 | Hollin, then Cradle's limb |
| 3 HollinCrossing | 26,000 | 10 | eye above the course by `hollin.y x WreckDistanceMeters` (`:721-730`); looks 1.5 degrees below Hollin's middle | the wreck crosses Hollin's face, at 33,000 ms for 5,000 ms (`Arrival.h:128-129`); premise line 2 (27,000 to 39,500) |
| 4 StationAhead | 40,000 | 6 | on the ship: 8 m side, 6 m up, 20 m toward the nose (`AHEAD_MOUNT`, `Arrival.cpp:57`); aimed at 55% of the station's height (`:58`) | the dark station ahead; line 3 (41,000 to 54,000) |
| 5 IntoTheBell | 64,000 | 20 | 30 m from the bell exit (`BELL_METERS`), 12 degrees off the engine axis upward (`:69-70,762-779`); near 2 | the throat; Exhaust visible from about 60.7 s |
| 6 BehindCommand | 76,000 | 36, up the height | at the lock: out `-160` m, side 25 m, up 100 m (`BEHIND_COMMAND`, `:42`), ship held at -0.75 across, 0.65 up (`:739-752`); near 10 | the burn, from behind and above Command |
| 7 Side | 95,500 | 40 | still, 230 m to the side (`SIDE_METERS`) of a point 3.4 m back and 5 m up from the dock point (`:62-64,753-761`); near 20 | the turn-over and docking, the ship small against Command |
| 8 UpTheBell | 108,000 | 20 | 30 m below the docked ship's bell, 12 degrees off axis outward from Command (`:762-779`); near 2 | the core's face cooling |

- **Timings** (`Arrival.h:48-60,114-115`): coast 86,000 ms from 9,617.625 m out at 105.125 m/s; burn 10,000 ms at 10 m/s² to 5.125 m/s (cut-off at 25.625 m); thrusters 10,000 ms; ember 13,000 ms; turn-over in 6,000 ms. Core above 500 K from 60.7 s, burn 87.2 s to 97.2 s, dock 107.2 s, draw-back 120.2 s.
- **Draw-back** (`Arrival.cpp:786-808`; `ARRIVAL_DRAW_BACK_MILLISECONDS = 2,500`): field 24 degrees (`WIDE_FIELD_RADIANS`), margins `WIDE_HEIGHT_MARGIN = 1.6`, `WIDE_WIDTH_MARGIN = 3.0`, limb share 0.15, pitch = horizon depression - 24 degrees x 0.35. Near 2 / far 6,000 at the end.
- **After that.** Climb 2,600 ms, works at 2,800 ms, collars at 3,300 ms, rise complete at 4,400 ms, 350 ms dip to black (`Arrival.h:133-141`).
- **Pixel formula for the arrival.** `focalPixels = frameHeight/2 / tan(fieldVertical/2)`. A 30 m ship at distance z covers `F x 30 / z` pixels. Shot 4 sits 20 m from the nose. Shot 7 is 230 m away. Near the dock shot 8 is 30 m from the bell.

## 4. Draw path and cost model

- **Passes in a mesh `Record` (checked, `MeshPipeline.cpp:373-536`):**
  1. First frame only: copy geometry and textures to GPU memory (`UploadGeometry`, `:390`).
  2. Lamps' shadow maps, "Mesh Shadows" (`:396-401`), made only for lights whose key is new.
  3. Star shadow map, "Mesh Star Shadow" (`:407-410`), made only when its key changes.
  4. Lit pass: solids, `D3D12` back-face culled (`MeshPipeline.cpp:683-695`).
  5. Glow pass in the same render target: after all solids, additive blend, no depth write, both faces (`:698-714,775-781`).
  6. MSAA resolve only if multisampled.
- **MSAA is OFF in shipping code** (checked). `STATION_MULTISAMPLE = false` (`Client.cpp:63`), "whether that ships is open until the tablet's figures are measured". The pipeline can do 4 samples (`MeshPipeline.h:72`; `MeshResolvePS.hlsl`). Target format `R8G8B8A8_UNORM_SRGB`, a view of the back buffer (`SwapChain.h:49-52`). Frames in flight: 2 (`SwapChain.h:48`).
- **No instancing.**
  - One `DrawIndexedInstanced(indexCount, 1, firstIndex, baseVertex, 0)` per placed part, solids first, then glow (`MeshPipeline.cpp:490-512`).
  - Per draw: 16 root constants (the 64-byte `MeshInstance`, `MeshView.h:35-44`) plus a texture descriptor-table set. No frustum cull in the lit pass.
  - Per pass: one 304-byte scene constant buffer (`DrawList.h:132-149`). Lights, light indices and shadow views are uploaded once per pass (`:429-431`). The lit root signature is 50 of 64 DWORDs (`:96-99`).
- **Cost of a full station (computed from checked code and my accessor counts).**
  - Instances: 46 station + 6 Shield + 8 ships = **60 draws per lit/glow pass** (the bench's own set, `LightBench.cpp:92-128`; ADR-078:35 also says 60 parts).
  - Triangles: about 250,700 per frame, 242,600 excluding the glow field. That is the sum over my per-file accessor counts and the instance multiplicities.
  - The home Command-1 start station is about 7 instances and about 27,800 triangles.
  - Max further draws: 3 Raiders in a siege; a few BuildFrames while upgrading.
- **When the base screen draws.** On change only: "draws when something changes and stops when it settles" (ADR-072:196). A built Shield visible on screen draws at 15 fps (`ShieldGlow.h:28`, D306). Ships in motion draw at display pace.
- **Shadow cost, rare:**
  - **Lamp maps.** Per light: 6 faces of 256x256 `D16_UNORM` (`MESH_SHADOW_SIZE`, `MeshLights.h:27`; `MeshPipeline.cpp:1252-1259`).
    - Each face is a draw of every solid whose box the light's reach meets (`:1476-1490`).
    - Maps are cached by key (light position, reach, and the parts in reach by part and world matrix, `MeshLights.cpp:250-275`). A camera glide or drag remakes none.
    - Computed full station: all lamps made = 219 lights x 6 = 1,314 faces = about 1,314 clears plus draws (ADR-078:34-36).
  - **Slice limit.** Array limit 2,048 slices, grows 96 at a time (`MeshLights.h:30-32`). A light with no room is not drawn (`MESH_NO_SHADOW`, `:37`).
  - **Shadow memory.** 1,344 slices x 256 x 256 x 2 B = 176,160,768 B = 168 MiB (ADR-078:36, measured on Linux by arithmetic).
  - **Star map.** One orthographic map, 2,048x2,048 `D16` = 8,388,608 B (`MeshStarShadow.h:20`, ADR-080:41). Remade on star-direction change, a station drag, or a moving ship (`MeshStarShadow.h:56-61`). It draws every solid but never a glow (`MeshPipeline.cpp:1373-1386`). Texel size on the full station is 0.14 to 0.38 m (ADR-080:38).
- **Lights per part.** At most **8** (`MESH_LIGHTS_PER_PART`, `MeshLights.h:22`; `MeshPS.hlsl:148`). A part met by more takes the strongest by nearest point. ADR-078:35: on the full station 52 of its 60 parts meet more than eight.
  - Light counts and kinds: every light in the 27 files is a **point** light (my script; 85 in 26 files per ADR-078:34, now: Keel 6, DepotTank 8, HabitatRing 8, ShipyardBay 8, CommandCore 4, CommandDeck 4, DockArm 2, LabBoom 3, ArrayMast 4, Raider 8, Settler 8, Trader 6, and 4 each on the other hulls). No spot is used, though the code supports spots.
  - Light intensity: Keel's are `1,667.7 cd`, colour (1, 0.67, 0.26) (my read of `Keel.glb`). Star illuminance at the station is `128,000 / 8.6^2 = 1,730.7 lux` (`BaseStation.cpp:309-312`; ADR-073:80 gives 1,731). So a 1,667.7 cd lamp equals the star at about 1 m (computed).
  - A light reaches where it gives 0.1% of the star (`MESH_LIGHT_REACH_SHARE`, `MeshLights.h:24`), 9.4 to 52.5 m on the full station (ADR-078:34).
  - Lights exist only for instances with `lamp > 0` (`MeshLights.cpp:164`). A dark module has none.
- **Samplers.** Images: `D3D12_FILTER_ANISOTROPIC`, `MaxAnisotropy = 8`, trilinear, one static sampler per pair of wraps (9), plus the shadow comparison sampler (`MeshPipeline.cpp:64-70,220-237,607-626`). Shadow: `COMPARISON_MIN_MAG_LINEAR_MIP_POINT` (`:608`), PCF 3x3 for lamps (`MeshPS.hlsl:204-211`).
- **Textures and mips (checked).**
  - Per-part table of 18 views, 3 per material x 6 (`MeshPipeline.h:253-258`). Each distinct (image, kind) pair is one GPU texture: colour/emission `R8G8B8A8_UNORM_SRGB`, normal `R8G8B8A8_UNORM` (`MeshPipeline.cpp:1117`). Uncompressed, no BC format.
  - Full mip chain to 1x1, made on the CPU by a 2x2 box filter averaged in linear light for colour and renormalised for normals (`TextureMips.h:18-31`, `MeshPipeline.cpp:239-248`).
  - Max image size 2,048 (`ModelTable.h:41`).
- **Texture content in the shipped files (computed from the GLB bytes, hashed).**
  - There are only **3 distinct images** across all 27 files: one 2,048² base colour (used in the base slot of hull, panel, glass, truss and accent of 25 files), one 2,048² normal map (in the normal slot of the same materials), and one 1,024² emission (glass and panel, in 13 files).
  - So the GPU holds 3 textures. Computed from texel counts: about 22.4 MiB + 22.4 MiB + 5.6 MiB, about 48 MiB with mips (4 B per texel, full chain), before D3D alignment.
  - ADR-079:30,73 figures (1,024², 26 files, 10.7 MiB) predate this.
- **Frame timing sources** are in section 7.

## 5. Shader capabilities

All from `NeuronClient/Shader/MeshPS.hlsl` unless stated.

- **Diffuse model: Lambert only** (`:376-383`). `color = base x (ambient + starColor x starFacing + fillColor x fill + sum of lamp lights)`. `base` is the material's palette colour (`:357`), times the base-colour texel if the part has one (`:358-361`). `starFacing = saturate(dot(normal, star))`, zero if the geometric face looks away (`:376`).
- **No specular, no roughness, no metalness, no reflection, no Fresnel, no environment map.** I found no such term in `MeshPS.hlsl`. The files carry `metallicFactor` (e.g. hull 0.22, panel 0.55, truss 0.79) and `roughnessFactor` (hull 0.36, panel 0.41, truss 0.325) (my read of the GLB JSON), but `GltfModel.cpp` reads only `baseColorFactor` and the three textures from `pbrMetallicRoughness` (`:597-684`, no `metallic`/`roughness` match). A texture's alpha is ignored (`GltfModel.h:45`), `alphaMode` is unread, and output alpha is 1 (`MeshPS.hlsl:397`): **no transparency, no alpha blending.**
- **Material identity is a palette colour, plus the same shared textures** (`MeshPS.hlsl:350-361`, the part's own textures). hull, panel, truss and accent are shaded identically. The palette is one linear colour per surface, shared by every part (`ModelTable.h:149`, `GltfModel.h:27-30`). Values from the files (linear): hull (0.69, 0.671, 0.623); panel (0.077, 0.086, 0.099); glass (0.028, 0.057, 0.091); lamp (0.88, 0.652, 0.363); truss (0.352, 0.353, 0.35); accent (0.25, 0.39, 0.51). Each distinct image in the shipped files is shared by all materials (section 4), so surface texture detail is the same on hull and panel.
  - **glass** is an opaque lit surface. Only difference: when lit, `color = lerp(color, lamp x 0.55, g_lamp)` (`GLASS_GLOW_SHARE`, `:145,388-391`). A lit window shows 55% of the lamp colour.
  - **lamp**: when lit, `color = lerp(color, lampColor, g_lamp)` (`:384-387`). A lit lamp is its own colour whatever falls on it.
  - **glow**: a separate pass and shader (`MeshGlowPS.hlsl`), additive, no depth write, both faces (`MeshPipeline.cpp:698-714,775-781`). It is the Shield's plasma shell or, with `MESH_INSTANCE_HOT`, the engine's grey-body face. A part is all glow or none (`ModelTable.h:27`); the file's glow colour is never read (`GltfModel.h:29`).
  - **truss**, **accent**, **panel**, **hull**: colour only (plus the shared textures and any per-material emission/normal slot).
- **Emission and lamp states.**
  - `lamp` is one scalar per instance (`MeshInstance::lamp`, `MeshView.h:38`). Emission texture adds `texel x emissionFactor x g_lamp` to its own face (`:393-396`). Which faces can glow: those whose material has an emission image (glass and panel in the shipped files).
  - Lit: 1.0. Dark: 0. Recovery after a sack: `RECOVERY_LAMP_SHARE = 0.25` (`BaseStation.h:71`; `BaseStation.cpp:461-464`).
  - A rising module is dark (`lit = 0`, `BaseStation.cpp:563`); an upgrading one stays lit. A planned collar has lamp 1 (outlined by its lamps' spill). A free collar has 0.
  - Ships and the seat ship: `lamp = 1` always. A founding base (`foundingEnds`) is dark with no ambient (`BaseScreen.cpp:2470-2490`). A new base's light climbs from Command both ways (arrival style).
- **Light terms and their values.**
  - Star: `STATION_STAR_COLOR` display (1.00, 0.96, 0.90) (`BaseStation.h:312`), decoded to linear about (1.0, 0.911, 0.787) (computed with the sRGB transfer in `NeuronClient/Color.h:28`).
  - Ambient: `STATION_AMBIENT` display (0.035, 0.035, 0.04) (`BaseStation.h:313`), decoded about (0.0027, 0.0027, 0.0031) (computed). A dark station has none.
  - Fill from the ice below: `1 - 0.507 - 0.219 + 0.507 c + 0.219 c²` with c = cosine to straight down (`ICE_FILL_LINEAR`, `ICE_FILL_SQUARE`, `BaseStation.h:322-323`; shader `:371-374`); colour from the star's elevation 20 degrees (`BaseStation.h:302`), scaled by `(R/(R+h))²` (`BaseStation.cpp:332-337`).
  - Lamp lights: inverse square, glTF windowed falloff `(1 - (d/r)^4)^2`, cone term, Lambert factor, shadow, no specular (`:322-332`). Nearest distance clamp 0.25 m (`:160`). Shadow bias: normal offset 1.5 texels, plus 0.03 m (`:157-158`).
  - Star shadow: PCSS-style filter with a penumbra from Valen's disc, `STAR_PENUMBRA_PER_METER = 1.0821e-3`, kernel up to 7x7 (`:224-293`).
- **Normal mapping: yes**, per material (`MappedNormal`, `:338-345`). The star's term is still gated by the geometric face (`:376`).
- **Fog, tone mapping, gamma, view-dependence.**
  - No fog and no tone mapping. The result is `saturate(color)` (`:397`) written through the sRGB view of the back buffer (`MeshPipeline.cpp:443-444`; `SwapChain.h:52`). There is no exposure or bloom.
  - View-dependent terms: none in the lit pass (no specular, no Fresnel). The glow shell is view-dependent: path through the shell by `dot(normal, toEye)` (`MeshGlowPS.hlsl:164`).
  - Anti-aliasing: none (MSAA off). The glow's dither is `floor(light + chance)` (`:216-219`).
- **Not supported.** Specular, roughness, metalness, clearcoat, reflections or an environment, transparency or refraction, ambient occlusion, SSAO, bloom, tone mapping, fog, per-part exposure, self-shadowing beyond the shadow maps, spot lights in any shipped file.

## 6. Other model sources

Not from `GameData/Models`:
- **Cradle (limb), Hollin and the star, planets, sky.** Shader-drawn from noise by `PlanetPS.hlsl`, `StarPS.hlsl`, `BackdropPS.hlsl` and `ShapePS.hlsl`, through `DrawList` calls (`FillSurface`, `FillSurfaceNear`, `FillGlow`, `FillPhotosphere`, `FillBackdrop`, `DrawList.h:225-282`).
  - Base view: `DrawStationSky` (`BaseScreen.cpp:2392`, `BaseArt.cpp:356`); Hollin at `:2399`; limb glow at `:2405`; ice at `:2409`; handoff disc `:2433`.
  - Arrival: `ArrivalScreen.cpp:246,251,259,263`.
  - System map: planets, star and sky through the same 2D pipeline, projected by `PerspectiveCamera` (FOV 30 degrees, `PerspectiveCamera.h:34`; tilt 20 to 75 degrees, default 55) over `SystemScene` (`SystemScene.h:20-29`). No mesh.
- **The works on the ice** (Mine and Ice works): two small lamp discs and glows (`FillGlow`, `FillCircle`) drawn at the limb, not models (`BaseScreen.cpp:2503-2531`; arrival `ArrivalScreen.cpp:366-380`).
- **The Shield's glow plasma** is a procedural function in `MeshGlowPS.hlsl` laid over the `ShieldField` capsule mesh (the capsule is a GLB, the light is code).
- **Callouts, hairlines, marks, dashed outlines:** screen-space shapes (`BaseScreen.cpp:2635-2648`, `ArrivalScreen.cpp:393-407`).
- **Raider's fire and the engine's plume:** not drawn at all (`BaseScreen.cpp:1757`; `ArrivalScreen.cpp:332-334`).
- **Test fixtures.**
  - `Tests/NeuronClientTests/Fixtures/TexturedSlab.glb` is made by `MakeTexturedSlab.py`, loaded as part 0 by `MeshParityTests.cpp:71`, with the scene in `TexturedSlabScene.h`. The preview's `textured-slab` scenarios draw it (`Driver.cpp:1795-1804`).
  - `Tests/GameAppTests/StationTable.h` (hand-built `ModelTable`, attaches at `:69-91`).
- **Tool-generated parts and measure inputs.**
  - `MakeExhaust.py` writes `GameData/Models/Exhaust.glb` (measured from `SeatShip.glb`, 32-segment disc).
  - `MakeTextureMeasure.py` writes textured copies of every part into a folder outside `GameData` (three images per part, 1,024² by default, `MakeTextureMeasure.py:3-9`), read only by `--measure-textures`. Launch `--measure-textures <folder>`; the game draws the bench with that table (`Client.cpp:945-949`).
- **Seed and render tools** (offline, not runtime): `Seed/*.py` write the seeds; `Render.py` draws pictures; `Tools/ScreenPreview` mirrors the shaders on the CPU.

## 7. Measurement hooks and recorded results

### Hooks (checked)
- **`--frame-log`** (`LaunchOptions.h:38-41`, `LaunchOptions.cpp:24`). Writes to the debugger one line per frame: `Vector:Zero frame: CPU … ms, GPU … ms, N glyphs, station … ms` (`Client.cpp:702-715`). The fields come from `FrameStats` (`GameApp/FrameStats.h:12-14`): CPU less waits, whole-frame GPU, and `meshGpuMilliseconds` (the mesh pass alone, by timestamps).
- **GPU timestamps.** `QUERIES_PER_FRAME = 5` (`MeshPipeline.cpp:52`): start, end of copies, end of lamp shadow maps, end of star map, end. Read back two frames late (`:325-371`). The getters are `LastGpuMilliseconds`, `LastShadowGpuMilliseconds`, `LastLitGpuMilliseconds`, `LastStarShadowGpuMilliseconds` (`MeshPipeline.h:127-146`).
- **`--measure-lights`** (`LaunchOptions.h:42-43`) and the developer page's button (`DevScreen.cpp:104`). Draws `LightBench` (full station, every module highest, Shield 5, Dock full with Settler, Trader, Freighter, Guard, Survey, Survey, Guard, plus the seat ship, every lamp lit; `LightBench.cpp:92-128`, `LightBench.h:41-44`). Frames: 30 to settle, 600 at rest, 10 station changes of 8 frames each, then a 120-frame drag at 0.01 rad per frame (`LightBench.h:31-39`). Writes `LightMeasure-<date>-<time>.json` into the run folder, with adapter name, size, MSAA flag, light counts, shadow slices and bytes, shadow faults, wall/GPU/shadow/lit/star spreads (median, p95) (`LightBench.cpp:268-314`).
- **`--measure-textures <folder>`** (`LaunchOptions.h:44-46`): the same bench over the textured copies; adds texture count and GPU bytes, mip time, upload GPU time, folder read time. Writes `TextureMeasure-<date>-<time>.json`.
- **Startup timeline** (`StartupTimeline`, `Client.cpp:670+`): milliseconds to the station read, mips, the GPU, the first frame, the first Present (ADR-081).

### Recorded results
- **ADR-072 "The cost of a frame" (`ADR-072:196-230`).** The RTX 4070 and tablet rows all say "not yet measured" (`:216-224`). The only recorded rows are history: x64 PC (device not named in the row; the text at `:292` says the owner's RTX 4070, 15 December 2026), 1920 x 1080, bench, heaviest station with the old lattice Shield, at rest:

| MSAA | Station pass GPU, mean (most) | Frame GPU, mean (most) | Frame CPU |
|---|---|---|---|
| off | 0.003 ms (0.010) | 1.064 ms (1.448) | 0.519 ms |
| 4x | 0.128 ms (0.344) | 1.651 ms (4.258) | 0.541 ms |

  These predate the lamps' lights, the star shadow, the textures and the glow Shield. ADR-072 says so itself (`:230`, "The glow, not yet measured").
- **ADR-072:334 (WARP in CI).** The station's pass, median 1.16 ms and 1.12 ms; the frame's GPU, median 503 ms before and 518 ms after (WARP, Debug x64, about 550 glyphs). "WARP is no measure of the tablet."
- **ADR-081:42-65 (CI, WARP, x64).**
  - First Present: Debug 2,357 ms, Release 458 ms.
  - Station read, waited for: Debug 2,052, Release 379.
  - Release station parts: files read 18 ms, parsed and added 69+5, PNGs decoded 124, mips 126, GPU memory and upload 11, pipelines 6.
  - These were taken on 17 December; the files and images may have changed since (I did not check what changed).
- **ADR-078:33-37, ADR-079:27-31, ADR-080:37-43.** "Measured on Linux" by arithmetic: 85 lights (26 files), 219 lights on the full station, 1,314 slices, 168 MiB; the texel and penumbra figures; the textures' arithmetic. All three ADRs state "to be measured by the owner" on the tablet and the RTX 4070, three runs each (`ADR-078:39-46`, `ADR-079:35-40`, `ADR-080:45-50`, run sheet `Design/Playtests/C12-RunSheet.md:61-66`). I found no recorded owner result for any of these.
- **ADR-072:218-224 and `C12-RunSheet.md:47-55`.** The ARM64 tablet is "not yet measured". I found no recorded Snapdragon or Adreno figure anywhere: a search of `Design/` and `Tools/` for Snapdragon, Adreno, Surface, Qualcomm hits only requirement text (`ADR-045:127` estimates "Adreno 7-class ... unmeasured") and playtest checklists (`Design/Playtests/SystemMapHardware.md`). No `LightMeasure-*.json` or `TextureMeasure-*.json` exists in the tree (`find`).
- `Design/Reviews/2026-12-18-Models/` already exists (untracked in git); it holds `Evidence/Metrics/Inventory.csv` and screenshots. I did not read it.

## 8. Things that look wrong or surprising

1. **Frame empty unread.** `ShipyardBay.glb` has a `Frame` empty at (0, 21, 0) that nothing reads (`README.md:137`; section 1). The Shipyard draws no ship in build; a BuildFrame stretches round the whole section instead (`BaseStation.cpp:680-693`).
2. **Lock rotation unread, SEAT_SHIP_OUT hard-coded.** Only the `Lock` position is read (`BaseStation.cpp:819-822`). The face direction is taken as +Z (README), and the seat ship's 2.4 m stand-off is the constant `SEAT_SHIP_OUT_METERS` (`BaseStation.h:116`), not an empty.
3. **Engine numbers duplicate the SeatShip file** (the code says so): `SEAT_SHIP_NOZZLE_EXIT_METERS = 15` (`Arrival.h:64`), `SEAT_SHIP_NOSE_METERS = 15` (`Arrival.cpp:45`), `THROAT_IN_BELL_METERS = 2.905` (`:71`, the Exhaust disc's z in the file), the thruster and vent offsets (`Arrival.h:69-74`, "Each stands in for an empty SeatShip.glb does not have yet"). `SeatShip.glb` has no empties (my script). If the owner reshapes the ship's engine, `MakeExhaust.py` and `Arrival.h` must be updated together (`MakeExhaust.py:21-22` says `Check.py` holds them equal).
4. **Hard-coded hull sizes and girths duplicate the files.** `HullSizeOf` (`BaseStation.cpp:716-738`) agrees with the seven hulls' bounds (my read). `GirthOf`/`KEEL_GIRTH`/`COLLAR_GIRTH` (`:59-93`) drift from the files by my accessor-bounds read:

| Item | Constant | File |
|---|---|---|
| Shipyard reach / core | 30 / 21 | ShipyardBay x ±23.4 (46.8 m square), corner reach 33.1 |
| Collar reach | 23 | 24.5 |
| Depot reach | 24 | DepotTank 25.0 |
| Array reach | 17 | ArrayMast 18.8 |

   The README still says the bay is "40 m square" (`README.md:149`). These feed the camera fit (`StationCamera`, `:1104-1114`) and callout anchors (`BaseScreen.cpp:2558-2560`). Keel, Command, Dock, Lab and Habitat agree within 1 m.
5. **Ships on the same side of the Dock may interpenetrate (inferred).** Arms two hubs apart (24 m, `DockHub` Top 12 m) are on the same side of the spire, same x range. A Settler (half-height 17.7) beside any ship with half-height above 6.3 m: their boxes overlap vertically (Settler plus Survey: 17.7+10.5 = 28.2 > 24). Settler plus Freighter is 23.2 < 24, fine. Real hulls are not boxes, so I did not test actual volumes.
6. **Wreck comment vs behaviour.** `Arrival.h:331-333` says the wreck is seen "in the film and afterwards in the base view's sky". No `BaseScreen` code draws it, and `Station.md:116` says "seen in the film alone for now (D333)".
7. **Raider lights at 3 km.** Each Raider has 8 point lights and `lamp = 1` (`BaseScreen.cpp:1752`; `Raider.glb` per my script), so 3 raiders add 24 lights = 144 shadow faces. They are `MOVES`-flagged, and their key hashes include their world matrix in station space, which changes as the station is turned (inferred). The raiders add shadow and light cost while a siege is on screen.
8. **Same albedo and normal map on every material of every part** (section 4). The 2,048² base colour and normal image are shared by hull, panel, glass, truss and accent. Hull versus panel differ by palette factor and emission only.
9. **Metalness and roughness authored but never read** (section 5). The files carry per-material metallic and roughness values the loader skips and the shader has no term for.
10. **Light cap binds.** 52 of 60 parts on the full station meet more than 8 lights (`ADR-078:35`); they drop the weakest. With 27 files and new textures this figure has not been re-measured.
11. **Vertex budget nearly full** (section 0): 94,972 accessor vertices against `MODEL_BUDGET_VERTICES = 100,000`. More detail on any part may be refused at load (`GltfModel.h:34-37`: "the budget" is a fault) and stops the launch (`Client.cpp:760-763`, `CreateStation` returns the fault).
12. **MSAA off in shipping.** Fine geometry (truss, coils, whips) draws aliased (`Client.cpp:60-63`). The README asks the owner to judge "whether the fine parts, the truss most of all, alias without four samples" (`C12-RunSheet.md:55`).
13. **Star shadow resolution.** One 2,048² map over the whole station: texel 0.14 to 0.38 m on the full station. ADR-080:39 itself calls the edges "coarse at the Dock's close view", with a 4,096² map and two maps listed as options.
14. **`ShieldField` ships poke through it.** The Shield glow capsule is 140 m in radius (file bounds x ±140). Ships at the arms reach 175 m (`Assembly.py:27`), so docked ships stand out through the glow; the coils keep clear of the Dock's band by 15 m, but the glow shell does not.
15. **Stale ADR figures** (section 4): texture sizes and memory (`ADR-079`) and the 26-file counts (`ADR-078`) predate the current files.

## 9. What I could not check

- Real pixel counts per size class: needs a build or `Tools/ScreenPreview`; I give formulas only.
- Welded table vertex and index counts and the actual GPU memory: need the loader or a device.
- Any recorded device frame time newer than ADR-072's history rows: none found in the repo.
- What the arrival looks like in each shot (hull visible from inside, aliasing, shadow quality): no renders were made.
- How the shipped textures map onto the models (UV layout): not read.

Files relevant to the task (all absolute under `/home/user/VectorZero/`): `NeuronClient/StationParts.h`, `NeuronClient/ModelTable.h`, `NeuronClient/GltfModel.h`, `NeuronClient/MeshPipeline.{h,cpp}`, `NeuronClient/MeshLights.{h,cpp}`, `NeuronClient/MeshStarShadow.h`, `NeuronClient/Shader/MeshPS.hlsl`, `NeuronClient/Shader/MeshGlowPS.hlsl`, `GameApp/BaseStation.{h,cpp}`, `GameApp/BaseScreen.cpp`, `GameApp/Arrival.{h,cpp}`, `GameApp/ArrivalScreen.cpp`, `GameApp/ShieldGlow.cpp`, `GameApp/LightBench.{h,cpp}`, `GameApp/Client.cpp`, `Tools/StationModels/README.md`, `Tools/StationModels/MakeExhaust.py`, `Design/ADR/ADR-072..081`, `Design/Playtests/C12-RunSheet.md`.