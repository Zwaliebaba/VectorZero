# Vector:Zero — MVP Implementation Plan

How the first playable build of Vector:Zero is built, in stages and in tasks the size of a pull request. It turns the MVP proposal into work: `GameDesign.md` section 9 has the decisions behind it (D30, D31, D32), and `AGENTS.md` governs how every line of it is written.

**Status.** Accepted by the owner on 3 December 2026 (D32). Every number in this file is a playtest value. Nothing here belongs in the tuning table of `GameDesign.md` until the playtest has earned it a place there.

**How to use it.** Work through the stages in order. Each task has an identifier such as `S1.3`, which is used in the branch name and the PR title. A task is done when its "done when" line is true and the checklist in `AGENTS.md` section 7 is ticked. Where a task makes an engineering decision, it writes the ADR named beside it in the same commit. When the build teaches something that contradicts this plan, change the plan in the same PR: the plan has to describe the work as it actually is.

---

## 1. What is being built

The MVP is the smallest build of the real game that one person can play for two weeks in real time and come back from with answers. It tests risks 1 to 5 in `GameDesign.md` section 9: whether commanding by report and doctrine is fun, whether the pace holds, whether the catalogue is deep enough, whether old information is readable on a touch screen, and whether simple opponents are believable.

**Decided for it (D31).**

- It starts in month 3 with the empire already built: the Ruler's Desk scenario (section 9).
- The seat of command can move aboard the court ship, and it cannot be lost.
- Text is laid out by DirectWrite and drawn by D3D12 from a glyph atlas.
- The owner is the only player. The design partner writes the raid plan, and the owner does not open it.
- Touch is tested on a Snapdragon X-class tablet or 2-in-1.

**In.**

- **The world.** The star Arden, the giant planet Oro and its moons, and two outer clusters, all on circular orbits in one plane, moving in real time.
- **Ships.** Flight under continuous thrust at a chosen thrust, up to 1 g, with its propellant cost.
- **Light delay.** It applies to every report and every order, including those to and from a moving seat.
- **Detection and doctrine.** Detection by brightness at three levels. Doctrine from a catalogue of five situations and three responses each, with one standing answer per situation per region.
- **Regions and logistics.** Three regions, each with one pool. Convoys between them, fights, slow sieges and the last transmission.
- **The screen.** A digest, a decision panel, an order composer that shows the delay and the earliest confirmation, a doctrine screen, a map of beliefs and a timeline.
- **Opponents.** Scripted raiders, one trader and one passive AI empire.
- **Running between visits.** The game saves itself and catches up after being closed. It writes a visit log and an event log, and has a speed switch for development only.

**Out.** Network, server, a second human, chat, founding settlements, research, full AI empires, governors' development policy, losing the seat, ages and honours, inactivity, notifications and audio. Each one is a later stage. None of them is needed to answer risks 1 to 5.

---

## 2. Architecture

### 2.1 Solution and projects

| Project | Kind | Namespace | Depends on | Holds |
|---|---|---|---|---|
| `Engine` | static library | `Engine` | Windows SDK | The window, the D3D12 device and frame, 2D shapes, text, pointer input and the interface kit. It knows nothing of the game (R9). |
| `Simulation` | static library | `Simulation` | standard library only | The universe, its rules, the knowledge model, the scenario and saving. It includes no Windows header, so it can move to a server unchanged. |
| `VectorZero` | Windows executable | `Client` | `Engine`, `Simulation` | The entry point, the wall-clock seam, the screens, the logs and the developer controls. |
| `EngineTests` | native unit-test DLL | `EngineTests` | `Engine` | Tests that need no GPU: geometry, gestures, the interface layout. |
| `SimulationTests` | native unit-test DLL | `SimulationTests` | `Simulation` | The bulk of the testing. |

The solution is `VectorZero.slnx` at the repository root. The edges run one way: `VectorZero` reaches both libraries, the two libraries never reach each other, and the tests reach only their own library.

The executable's namespace is `Client` because that is the role its code plays: when a server arrives, `Simulation` moves behind it and the screens stay where they are. The executable owns the `Simulation::Universe`, the class that runs the simulation, in-process, and talks to it only through the public interface in 2.5.

**The Windows header.** `Engine/WindowsHeaders.h` is the one header that defines `NOMINMAX`, `WIN32_LEAN_AND_MEAN`, `NOMCX`, `NOSERVICE` and `NOHELP` and includes `<windows.h>` (`AGENTS.md` section 4). `Engine` and `VectorZero` include it, and `Simulation` never does.

### 2.2 Time

- **Sim time** is a `std::int64_t` count of milliseconds since the run began, wrapped in a strong type `SimTime`, with a `SimDuration` beside it. It never holds wall time.
- **The wall-clock seam.** `Client::WallClock` is the only code that reads the system clock. It maps wall time to sim time through an anchor stored in the save: the run's start, in wall time and as a sim time. At 1 : 1 that is plain subtraction. The speed switch moves the anchor and marks the run as not counting.
- **Display.** Sim time is shown as local clock time and weekday, because the game runs at 1 : 1. The scenario starts on "Monday 07:00", which is the next local Monday 07:00 after the run is created.

### 2.3 Space and motion

- **Positions** are `Vec2` of `double` in metres, in one plane (D28). At 1,000 AU a `double` resolves about 3 cm. The renderer subtracts the camera position before converting to `float`.
- **Orbits** are circular and hierarchical: Arden, then Oro, then Oro's moons. Each orbit has a radius, a period and a phase at sim time 0. A position is a formula of time, so nothing is stepped.
- **Flight** is a straight line to the point where the target will be on arrival: accelerate to the midpoint, turn and brake. The profile also allows a burn, coast, brake sequence, which raiders and convoys that go dark use. The arrival time against a moving target is found by iteration on `T = t0 + 2·√(|P(T) − start| / a)`, starting from the target's present position.
- **Propellant**, per point of strength, is `Δv / 940 km/s`, rounded to the nearest whole unit, where `Δv = 2·√(d·a)`. That constant was fitted to the paper playtest's propellant table. Computed for each of its nine cells, it reproduces the table to within one unit: 4, 2, 1 for Home to Vesper; 16, 9, 5 for the Pale; and 0 between Oro's moons. Linear in `Δv` is a playtest choice. D22 allows a steeper curve.

### 2.4 Light, sensors and messages

- **Arrival at a moving receiver.** A message emitted at position `E` and time `te` arrives at the first `t` with `|R(t) − E| = c·(t − te)`. It is solved by fixed-point iteration, `t ← te + |R(t) − E| / c`. That converges in a few steps, because every receiver in the game moves far slower than light. Times are rounded up to the next millisecond.
- **What a sensor sees.** It sees each ship where the ship was when its light left: the retarded position, solved the same way in reverse.
- **Sensor sweeps** are periodic events, every 10 s of sim time per sensor. At each sweep the sensor tests every ship against its reach for that ship's brightness: hard burn, low burn or coasting. A ship that passes produces a sighting, which then travels from the sensor to the seat as a message. Fourteen days of sweeps for about ten sensors and twenty ships is a few tens of millions of distance tests: cheap enough for catching up. Stage 5 measures it.
- **Every deed is a message** (D15): reports, sightings, orders, doctrine changes, acknowledgements and offers. A `Message` carries its kind, its payload, the position and time it was emitted, its sender and its recipient. Delivery is an event in the queue.

### 2.5 Truth and belief: the one hard boundary

The client never sees the true state (D5; `GameDesign.md` section 10).

- `Simulation::World` holds the truth. It is internal to `Simulation` and its tests.
- `Simulation::SeatView` holds what has reached the seat:
  - tracks of sightings, each with the observed position, a velocity estimated from two sightings, the brightness, the time observed, the time received and the source;
  - the last report on each of the player's own forces, convoys, settlements and pools, with its age;
  - the digest entries.
- `Simulation::Universe` is the facade: `AdvanceTo(SimTime)`, `View()`, which returns `const SeatView&`, `Draft(order)` and `Submit(order)`.
- **Enforced, not trusted.** `VectorZero` may include only the public headers of `Simulation`: `Universe.h`, `SeatView.h`, `Order.h`, `Catalogue.h`, `SimTime.h` and `Vec2.h`. `Build/CheckProjectFiles.py` fails any other include across that edge.

**Prediction.** A track is drawn three ways: where it was observed, where it is predicted to be now (`p + v·age`), and a circle of everywhere it could be. The circle's radius is `½·a_max·age²` with `a_max = 1 g`. That radius is not a guess: it is exactly how far a ship at full thrust could have moved off its last known course since it was seen.

The player's own ships are beliefs too. Each is shown at its last reported position, then extrapolated along the flight plan the seat last heard of.

### 2.6 Events and reproducibility

- The simulation is a queue of events ordered by `(time, sequence number)`. `AdvanceTo` pops events until the next one is later than the target time. Pools and production are worked out lazily, as a value plus a rate since a time. Thresholds, such as a reserve falling under 10 days, are scheduled as events at the predicted time.
- **Randomness** comes from one in-house PCG32 generator, seeded per run and saved with the state. It is the published algorithm, not a dependency. Nothing reads `std::random_device`, addresses or the wall clock.
- **The guarantee for the MVP.** Within one build on one machine, running continuously to time `T`, and saving, closing, loading and catching up to `T`, give the same state, bit for bit. A test holds that true from stage 1. The same results across x64 and ARM64 are **not** promised, and nor is a fully deterministic core (R16). ADR-004 records that position.

### 2.7 Saving

A versioned binary format: a magic number, a version, the whole `World`, the whole `SeatView`, the state of the random generator and the clock anchor. It is written to `%LOCALAPPDATA%\VectorZero\Run.sav` through a temporary file and a rename, at the end of every visit, every 10 minutes while the game is open, and on exit. A loader refuses a version it does not know. There is no migration in the MVP: a new version starts a new run.

### 2.8 Drawing

- **Frame.** A flip-model swap chain with two frames in flight, one fence, and a per-frame upload ring for instance data. There is no multisampling: edges are smoothed by signed distances in the pixel shader.
- **Shapes pipeline** (`Engine/Shader/ShapeVS.hlsl`, `ShapePS.hlsl`): instanced quads for filled and rounded rectangles, circles, rings and lines of any width, each smoothed by a signed distance.
- **Text pipeline** (`Engine/Shader/TextVS.hlsl`, `TextPS.hlsl`): quads sampled from an R8 glyph atlas.
  - DirectWrite lays the text out and wraps it, through `IDWriteTextLayout`.
  - A custom `IDWriteTextRenderer` collects the glyph runs.
  - Missing glyphs are rasterised with Direct2D onto a WIC bitmap and copied into the atlas.
  - The font is Segoe UI, which is a system font and so ships nothing.

  This is the D31 choice. ADR-006 records it.
- **Libraries linked:** `d3d12`, `dxgi`, `dxguid`, `dwrite`, `d2d1` and `windowscodecs`, all from the Windows SDK (R14).
- **Window.** Resizable, with a borderless full-screen toggle (F11, and a button for touch). It is per-monitor DPI aware, version 2, set in code and not through a manifest. The interface scales with the DPI, and a touch target is never smaller than 9 mm. When the device is lost, the game saves, says so in a message box, and exits; recovering the device is not in the MVP. ADR-002 records the window and presentation.

### 2.9 Input and interface

- **Pointer input.** `EnableMouseInPointer(TRUE)` routes the mouse through `WM_POINTER`, so touch and mouse share one path. `Engine::GestureRecognizer` turns pointers into tap, pan, pinch and long-press. The wheel maps to zoom.
- **The interface kit** lives in `Engine` and is immediate-mode: panel, label, button, toggle, list with inertial touch scrolling, and tabs. Hit testing uses the same geometry that is drawn. Nothing in it knows the game.
- **Screens** live in `Client`, one class per screen, each with its own file:

| Screen | Content |
|---|---|
| `DigestScreen` | Situations first, then reports, then opportunities. Every entry shows when it was observed, when it was received and its source. |
| `DecisionPanel` | The three responses to a situation, each with its cost, duration and trade-off. "Make standing for this region". When an order can no longer arrive in time, it says so. |
| `OrderComposer` | Target, thrust and cost. The time the order arrives, the time it is carried out, and the earliest time its result can be known. |
| `DoctrineScreen` | Regions against situations, one standing answer in each cell. Shows changes still in flight. |
| `RegionPanel` | The pool, with the age of its figures; settlements; forces; the "exposed" mark. |
| `MapScreen` | Orbits and bodies. Tracks drawn observed, predicted and with their circle of possibility. Own ships, convoys and the seat. A scale bar in AU and in light-time. |
| `TimelineStrip` | Arrivals, completions, act-by moments, orders in flight and expected confirmations, over the coming two weeks. |

On a screen narrower than about 120 mm the screens stack as a sequence (digest, then decision, then map) instead of standing side by side, as `GameDesign.md` 4.2, point 6, asks.

### 2.10 When doctrine applies

This is the rule that decides whether a situation comes to the player or to the local commander. `GameDesign.md` 5.1 leaves it open. The plan fills it with one rule for every distance, so that near and far need no separate case.

- Every situation has an **act-by** moment: the latest time the local commander can still respond.
- The commander waits until act-by for an order. If one has arrived, the commander carries it out. If not, the commander applies the region's standing answer, or the governor's default when there is none.
- The digest offers the situation as a decision when an order sent now would arrive before act-by. Otherwise it shows "Doctrine will apply at 07:42". Either way, an order sent later replaces what was done, from the moment it arrives.

| Situation | Act-by (playtest value) |
|---|---|
| Unknown contact sighted | when the contact is predicted to be 2 hours from the settlement, or at once if it is closer |
| Settlement under assault | 1 hour after the siege clock starts |
| Convoy threatened | when the raiders are predicted to be 2 hours from the convoy |
| Supply running low | when the reserve reaches 5 days |
| Outnumbered | 1 hour before contact |

This is a design default made to unblock the build, and it is marked for the owner to confirm at the debrief.

### 2.11 Where values live

All playtest values are kept in `Simulation/Tuning.h` as `inline constexpr` constants with their units in their names (R3, R6): sensor reach, act-by margins, siege clocks, costs and build times. Changing a value is a one-line PR that names the finding behind it.

---

## 3. Stage 0: Foundations

**Goal.** An empty window on both platforms, with every CI gate live.

| Task | Work | Done when |
|---|---|---|
| **S0.1** | `Build/CheckFormat.py`: runs clang-format over every hand-written `.h` and `.cpp`, skipping `CompiledShader/`. Takes `--fix` and `--clang-format <exe>`, as the CI step already passes. | It passes on the tree and fails on a file deliberately misformatted. |
| **S0.2** | `VectorZero.slnx` with `Engine` and `EngineTests` (with `SuiteSmoke`); every setting in `AGENTS.md` section 3 for Debug and Release, on x64 and ARM64; `pch.h`, `WindowsHeaders.h`, and functional filters. Add the project folders to `HeaderFilterRegex` in `.clang-tidy`. **ADR-001:** projects, edges and namespaces (2.1). | Both platforms build through the solution, and `SuiteSmoke` runs. |
| **S0.3** | `Build/CheckProjectFiles.py`. It checks R2 affixes, R7 file names and registration in both `.vcxproj` and `.filters`, R11 spellings, flat directories and the two shader folders, shader names, functional filters, and that Debug and Release, and x64 and ARM64, agree except where `AGENTS.md` section 3 allows. It also checks the truth/belief include rule (2.5), which goes live in S3.5. | It passes on the tree, and fails on a planted fault of each kind. |
| **S0.4** | `Build/RunClangTidy.py`. It builds each command line from the project's settings, runs with `--driver-mode=cl` and the pinned version, and fails on any finding. | It passes on the tree, and fails on a planted naming fault. |
| **S0.5** | `Simulation` and `SimulationTests` (with `SuiteSmoke`), and the `VectorZero` executable: the window, the D3D12 device, the swap chain, clearing to a colour, resizing, DPI, F11, and the device-lost path. **ADR-002:** window and presentation (2.8). | **Run** on x64 and on the tablet: the window opens, resizes, goes full screen and closes cleanly. |
| **S0.6** | Remove from `.github/workflows/build.yml` the guards whose inputs are now there for good: the checker scripts and the solution (`AGENTS.md` section 6). | CI is green on both legs with every step running; none is skipped. |

---

## 4. Stage 1: The simulation core, headless

**Goal.** The universe runs, under test, with no graphics.

| Task | Work | Done when |
|---|---|---|
| **S1.1** | `SimTime`, `SimDuration` and the formatting of clock time. `Tuning.h` started. | Tests on arithmetic and formatting. |
| **S1.2** | `Vec2`, `Orbit`, `StarSystem`: the body tree and the Arden layout. Oro's moons 400,000–900,000 km apart; the Vesper cluster about 2.4 AU from Oro; the Pale about 36 AU out. **ADR-003:** units, time and the flat world (2.2, 2.3). | A test: at the start of the run, the delays from Halla are 1–3 s to the other moons, 20 ± 2 min to Vesper Works and 5 h ± 15 min to Pale Harbor. |
| **S1.3** | `Flight`: the kinematics of thrust to the midpoint, the burn–coast–brake profile, intercept of a moving target, and propellant (2.3). | Tests reproduce both scenario tables of journeys and propellant (section 9) to within rounding, and intercept a moving moon within 1 km. |
| **S1.4** | `EventQueue` and the `Universe` skeleton with `AdvanceTo`. **ADR-004:** reproducibility within one build (2.6). | Tests: order of events, ties broken by sequence, an event scheduled in the past is rejected. |
| **S1.5** | `LightDelay`: arrival at a moving receiver, and the retarded position. | Tests: the Earth–Moon distance gives 1.28 s; a receiver moving at 1 g converges within 5 iterations; the retarded position is right for a ship in flight. |
| **S1.6** | `Random`: PCG32 with its seed. | A test against the published reference sequence. |
| **S1.7** | `SaveArchive`: write and read, with version checks. **ADR-005:** the save format (2.7). | Tests: a round trip leaves the state unchanged. **The catch-up test:** a run straight to day 14, against a run saved and reloaded at day 3 and day 9, gives the same state hash. |

---

## 5. Stage 2: Drawing

**Goal.** The real system on screen, moving, under the finger.

| Task | Work | Done when |
|---|---|---|
| **S2.1** | The frame, the upload ring and the shapes pipeline, with shaders compiled into the executable through `FXCompile` (2.8). | **Run:** a test card of every shape at 100%, 150% and 200% scaling, with smooth edges on both platforms. |
| **S2.2** | Text: the DirectWrite format and layout, the glyph-run collector, the atlas through Direct2D on WIC, and the text pipeline. **ADR-006:** text rendering. | **Run:** paragraphs wrap, glyphs are crisp at every scaling, and the frame time is recorded with 2,000 glyphs on screen. |
| **S2.3** | `GestureRecognizer` and `WM_POINTER` handling. | Tests turn recorded pointer sequences into gestures. **Run:** pan and pinch on the tablet, drag and wheel on the desktop. |
| **S2.4** | The interface kit (2.9). | Tests on layout and hit testing. **Run:** a list of 200 entries scrolls with inertia under the finger. |
| **S2.5** | `MapScreen`, first pass: a camera holding its position in `double` with logarithmic zoom from 10⁵ m to 10¹³ m across the screen; orbits, bodies, labels, and the scale bar in AU and light-time. | **Run:** Arden's bodies move in real time, and zooming in from the Pale to Halla is smooth with nothing jittering. |

---

## 6. Stage 3: Knowledge

**Goal.** The screen shows only what has reached the seat.

| Task | Work | Done when |
|---|---|---|
| **S3.1** | `Sensor` and brightness: reach for each level, sweeps, retarded positions, anonymous tracks (2.4). | Tests: a hard burn is seen at 10 AU by the Home array; a coasting ship is unseen at 300,000 km and seen at 150,000 km. |
| **S3.2** | `Message` and its delivery to a moving seat; sightings relayed from sensor to seat. | A test: a raider sighted by Vesper Works reaches the `SeatView` 20 ± 2 min later. |
| **S3.3** | `Order`: draft and submit; the order travels, is carried out on arrival and acknowledged; `Draft` returns the arrival time, the completion time and the earliest confirmation. | A test: an order to the Pale gives an earliest confirmation 10 hours after sending, plus the time to carry it out. |
| **S3.4** | `SeatView`: tracks, prediction and the circle of possibility, own forces as last reported, and pools with their age (2.5). | Tests: the predicted position and the radius after 1 hour and after 1 day; the age of a pool shown for the Pale. |
| **S3.5** | The boundary goes live: `World` becomes private to `Simulation`, and `CheckProjectFiles.py` enforces the include rule. **ADR-007:** the truth/belief boundary. | The checker fails a planted `#include "World.h"` in `VectorZero`. |
| **S3.6** | `MapScreen` draws beliefs: observed and predicted markers, the circle, the age, the seat, own ships along their plans. | **Run:** a test raider appears late, in proportion to its distance from the seat, and its circle grows while it is unobserved. |
| **S3.7** | Moving the seat aboard the court ship (D31): delays measured from the ship, and messages delivered to it in flight. | A test: during the move to Vesper, the delay to Vesper falls and the delay to Home rises, with messages arriving at the right moments. |

---

## 7. Stage 4: Command — the loop becomes playable

**Goal.** Read, decide or set doctrine, wait, read the outcome. The screens may still be plain.

| Task | Work | Done when |
|---|---|---|
| **S4.1** | `Region` and its pool: lazy rates, the event when the reserve falls low, and cargo arriving. | Tests: Home's reserve of propellant lasts 15 days without convoys; the low-supply situation fires at under 10 days. |
| **S4.2** | `Force` and `Fight` by the rules in section 10, with dice from `Random`. | Tests for each case: double strength, even strength, the dug-in bonus, withdraw and delay, and a die of 1 and of 6. |
| **S4.3** | `Siege`, the last transmission and "exposed". A settlement is exposed when relief would arrive after the warning: the order delay plus the fastest guard's flight, compared with the warning a 1 g attacker would give from the edge of sensor reach. | Tests: the clocks of 24 h, 72 h and Halla's 7 days; the clock resets on relief; Farpoint is exposed at the start. |
| **S4.4** | `Catalogue`, `Situation` and `Doctrine`: triggers, the 15 responses, standing answers per region, governors' defaults, act-by (2.10), and doctrine changes as orders. | Tests for each response. **The timeline tests:** the raid of D7 (5 light-hours, 02:00, report at 07:00), the siege of D13 and the coasting raider of D27 each play out as `GameDesign.md` tells them. |
| **S4.5** | `Convoy`: routes, the weekly Vesper convoy, P-2, the convoy-threatened situation and raiding. | Tests: going dark doubles the remaining time; pressing on costs 5 cargo and makes the convoy visible from far off. |
| **S4.6** | The plain orders: move a force, act on a convoy, build strength or a sensor, point the array, ask a governor, answer an offer, move the seat. | A test for each order. |
| **S4.7** | `DigestScreen`, `DecisionPanel`, `OrderComposer`, `DoctrineScreen`, `RegionPanel` and `TimelineStrip` (2.9). | **Run:** on a test scenario of one raid, the whole loop can be played by touch and by mouse. |
| **S4.8** | Summaries: the Pale reports once a day; asking a governor for detail costs a round trip. | A test: a question sent to the Pale is answered 10 hours later. |

---

## 8. Stage 5: The scenario and the run

**Goal.** A build ready for two weeks of play.

| Task | Work | Done when |
|---|---|---|
| **S5.1** | `RulersDesk`: the scenario of section 9 as starting data. | A test: every figure in section 9 is reproduced at the start of the run. |
| **S5.2** | `RaidPlan`, `Raider`, the trader and the Compact (section 11). | Tests: the parser accepts the format and rejects errors with a line number; each raider behaviour plays out. |
| **S5.3** | Catching up on launch, autosave, and "while you were away" through the digest. | Measured, Release build, x64 and tablet: catching up 14 days takes under 2 s. If it does not, profile the sweeps before anything else. |
| **S5.4** | The logs, in `%LOCALAPPDATA%\VectorZero\`. `Visits.csv`: start, end, length, digest entries and actions. `Events.log`: the true course of events. `Beliefs.log`: what the seat believed when each event was received. `Choices.csv`: every response, chosen or applied. A visit begins when the window gains focus after 5 minutes away, and ends when it loses focus, is minimised or has been idle for 5 minutes. | A test run produces all four files, and they agree with one another. |
| **S5.5** | Developer controls behind `--dev`: speed ×1/×60/×3600, jump ahead, new run, and a reveal of the truth on the map. Any use marks the run as not counting, in `Visits.csv`. | **Run:** a full raid played at ×3600 in a few minutes. |
| **S5.6** | Release builds on x64 and ARM64, deployed to the tablet by copying the output folder. | **Run** in Release on both: a dry run of two days at ×60 with a test raid plan, with no crash and logs that agree. |

---

## 9. The scenario: the Ruler's Desk

It is month 3. The empire has three regions around the star Arden. The clock starts on Monday at 07:00.

| Region | Where | Settlements | Delay to the seat, one way |
|---|---|---|---|
| **Home** | the moons of the giant planet Oro | Halla (home and seat), Brask (mine), Tuve (yard) | 1–3 seconds |
| **Vesper** | a cluster of icy rocks | Vesper Works (governor, propellant plant), Vesper Cut (mine) | 20 minutes |
| **The Pale** | a cluster of dwarf worlds, far out | Pale Harbor (governor), Farpoint (rich, and exposed: no guard, no sensor cover) | 5 hours |

**Journeys.**

| Journey | 1 g | 0.3 g | 0.1 g |
|---|---|---|---|
| Between Oro's moons | 3.5–5.5 hours | 6–10 hours | 11–18 hours |
| Home to Vesper | 4.4 days | 8 days | 14 days |
| Home or Vesper to the Pale | 17 days | 31 days | 54 days |

**Propellant** per point of strength (2.3 gives the formula).

| Journey | 1 g | 0.3 g | 0.1 g |
|---|---|---|---|
| Between Oro's moons | free | free | free |
| Home to Vesper | 4 | 2 | 1 |
| Home or Vesper to the Pale | 16 | 9 | 5 |

Warships burn up to 1 g. Freighters normally fly at 0.3 g and can reach 0.5 g.

**Forces.**

| Force | Strength | Where |
|---|---|---|
| Home Squadron | 6 | Halla |
| Escort E-1 | 2 | Halla |
| The court ship, which carries the seat when the ruler travels | 1 | Halla |
| Vesper Guard | 3 | Vesper Works |
| Pale Guard | 2 | Pale Harbor |

**Pools.**

| Region | Materials | Propellant | Each day |
|---|---|---|---|
| Home | 120 | 60 | +10 materials, −4 propellant |
| Vesper | 40 | 90 | +6 propellant |
| The Pale | 30 | 50 | +8 propellant |

**Convoys in flight.**

| Convoy | Route | Cargo | Due |
|---|---|---|---|
| V-7 | Vesper to Halla | 30 propellant | Wednesday |
| V-8 | Vesper to Halla, leaves Tuesday | 30 propellant | Wednesday of next week |
| P-2 | Pale Harbor to Halla | 60 propellant and rare cargo | Friday of next week |

After V-8, Vesper sends a convoy of 30 propellant every Tuesday.

**Sensors.**

| Sensor | Hard burn | Low burn | Coasting |
|---|---|---|---|
| Home array | 10 AU | 1 AU | 200,000 km |
| Vesper Works | 3 AU | 0.3 AU | 100,000 km |
| Pale Harbor | 1 AU | 0.1 AU | 50,000 km |
| Farpoint | none | none | 20,000 km |

**Plain orders.**

- Move a force, naming the destination and the thrust.
- Send, hold or reroute a convoy.
- Move the seat aboard the court ship.
- Build one point of strength at Tuve or Vesper Works, for 20 materials and 3 days.
- Build a sensor at a settlement, for 30 materials and 2 days. It has the reach of Pale Harbor's.
- Point the Home array at one region for a day, which doubles its reach in that direction.
- Ask a governor for detail.
- Answer an offer.

---

## 10. The catalogue and the rules

**Situations and responses.** Where a region has no standing answer, its governor applies the default shown in italics.

| Situation | Responses |
|---|---|
| **1. Unknown contact sighted** | **Shadow:** one point goes out to identify the contact (who, and how strong), and is at risk. ***Stand to:*** freighters dock and the guard stays in, and output falls by a quarter while it lasts. **Sortie:** the guard meets the contact away from the settlement, without the dug-in bonus, and burns 2 propellant even if the contact was harmless. |
| **2. Settlement under assault** | ***Hold:*** the guard fights dug in, and is lost if the settlement falls. **Evacuate and scuttle:** the crew is saved, the stores are destroyed and the settlement is lost. **Buy them off:** 20 materials and raiders leave, though they may come back; an empire does not accept. |
| **3. Convoy threatened** | ***Press on:*** full thrust; the convoy arrives a quarter sooner, burns 5 cargo and is seen from far away. **Go dark:** it coasts and is found only by bad luck, and the time remaining doubles. **Turn back:** the delivery does not happen. |
| **4. Supply running low** (under 10 days) | ***Ration:*** use and output are halved, and forces may only burn low. **Emergency run:** the nearest region with stock sends a convoy at full thrust, and a third of the cargo is burned on the way. **Buy:** 3 materials for each propellant, and only where the trader is in reach. |
| **5. Outnumbered** (by half again or more) | ***Withdraw:*** the force falls back to the nearest settlement without a fight. **Delay:** the force skirmishes and falls back, costing 1 point and delaying the enemy by 12 hours. **Stand:** the force fights where it is. |

**A fight.** A guard at its own settlement counts one point more.

- If one side has at least double the other's strength, it wins and loses 1 point. The other side is destroyed, unless it was withdrawing (it escapes whole) or delaying (it escapes with half).
- Otherwise each side loses half the other's strength, rounded down and at least 1, and the side with more left holds the field. A tie goes to the defender. One die adds luck: on a 1 the stronger side loses one more point, and on a 6 the weaker side does.

**A siege** runs while an attacker is at a settlement and no guard stands in the way, and it resets if relief drives the attacker off.

| Settlement | Clock |
|---|---|
| Outposts: Farpoint, Vesper Cut, Brask | 24 hours |
| Developed settlements: Vesper Works, Pale Harbor, Tuve | 72 hours |
| Halla | It cannot fall. After 7 days of siege it is plundered and loses half the Home pool. |

When the clock runs out, raiders plunder and destroy the settlement. A settlement that falls always sends its last transmission: what it saw, which answer applied, and what was saved.

---

## 11. Opponents and the raid plan

- **Raiders** do only what the raid plan says. When outnumbered, they choose a response from the same catalogue as the player (D19). They read no `World` state beyond their own ships and the targets the plan names. That is acceptable for scripts and is the line a real AI ruler must not cross (`GameDesign.md` section 10, D19).
- **The Lantern Line** calls at Vesper Works every few days. It offers propellant for materials (response 4, "buy") and from time to time an opportunity: rare cargo bought, or a tip about a contact. Offers travel at light speed, like any other deed.
- **The Meridian Compact** holds two of Oro's moons. Its ships move between them at low burn and are seen by the Home array. It never attacks in the MVP. Its strength is reported as 4 to 6.

**The raid-plan file** is plain text, one line per raid, kept outside the repository and passed with `--raid-plan <path>`. It starts with a seed line. Each raid line gives the start time, the strength, the starting position (bearing and distance from a named body), the target, a behaviour (`burn`, `low`, `coast` or `convoy`), the thrust, and a withdrawal threshold. The design partner writes it before the run; the owner does not open it until the debrief.

---

## 12. Stage 6: The playtest

| Task | Work | Done when |
|---|---|---|
| **S6.1** | The design partner writes the raid plan for 14 days. | The file exists outside the repository, and its hash is noted in the playtest log. |
| **S6.2** | The owner plays 14 days in real time: a few visits a day, on the desktop and on the tablet, with no developer controls. | 14 days of `Visits.csv`. |
| **S6.3** | The debrief. Open the raid plan and read `Events.log` beside `Beliefs.log`. Answer the seven questions below, using the visit and choice logs as the evidence. | `Design/Playtests/Playtest1-Log.md` is written. |
| **S6.4** | The findings go into `GameDesign.md`: section 9 for the risks, the open questions for what changes, and the tuning table for any value that has earned a place. The act-by rule (2.10) is confirmed or replaced. | `GameDesign.md` is updated, and this plan is closed. |

**The questions.**

1. Which decisions felt like real choices, and which were obvious?
2. When a standing answer fired, did the outcome feel like yours?
3. Was there a moment of helplessness, and was it drama or annoyance?
4. Did the Pale feel different from Vesper, and Vesper from Home?
5. What did a report fail to tell you that you needed?
6. Which responses did you never choose, and what did you want to do that the catalogue did not allow?
7. At the end of each visit, did you want the next one?

---

## 13. ADRs this plan writes

| ADR | Decision | Task |
|---|---|---|
| ADR-001 | Projects, edges and namespaces | S0.2 |
| ADR-002 | Window and presentation | S0.5 |
| ADR-003 | Units, time and the flat world | S1.2 |
| ADR-004 | Reproducibility within one build; no cross-platform determinism | S1.4 |
| ADR-005 | The save format | S1.7 |
| ADR-006 | Text through DirectWrite and a glyph atlas | S2.2 |
| ADR-007 | The truth/belief boundary and its check | S3.5 |

The numbers are given in the order the tasks are expected to land. If they land in another order, the ADRs are numbered in the order they land.

## 14. Risks to the plan

- **The interface is the largest piece.** The text, the interface kit and seven screens are likely to cost more than the simulation. The mitigation is in the order of work: stage 4 accepts plain screens, and polish comes only after the loop has been played.
- **The catch-up cost** rests on the sweep estimate in 2.4. It is measured in S5.3. If it fails, sweeps move to computed entry times: when a ship crosses into a sensor's reach.
- **Touch on the tablet** is tested from stage 2 onward, not at the end.
- **The act-by rule** is a design default made to unblock the build (2.10). If the playtest shows it is wrong, it changes the feel of doctrine more than any other single value.

## 15. Points to raise against `AGENTS.md`

Neither point is a deviation yet. Both need the owner's word before S0.2.

1. **R7 and headers with no primary type.** `WindowsHeaders.h` owns a family of macros, and `Tuning.h` holds constants. Neither has a type to be named after. The proposal is to name such a header for what it holds and to add the rule to R7, rather than inventing a type to satisfy it.
2. **`HeaderFilterRegex` matches only `*Tests` folders today.** Every new project folder has to be added to it, as the pull-request template already asks, or that project's headers go unchecked. S0.2 adds `Engine`, `Simulation` and `VectorZero`.
