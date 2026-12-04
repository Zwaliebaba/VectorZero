# Vector:Zero — MVP Implementation Plan

How the first playable build of Vector:Zero is built, in stages and in tasks the size of a pull request. It turns the MVP proposal into work: `GameDesign.md` section 9 has the decisions behind it (D30 to D32, D35, D36), and `AGENTS.md` governs how every line of it is written.

**Status.** Accepted by the owner on 3 December 2026 (D32) and revised on 4 December 2026 after the design review (D35, D36; the review's record is in [Reviews/2026-12-04/](Reviews/2026-12-04/ExecutiveSummary.md)). The destination is unchanged: an engine-drawn build of the real game. The route is different: paper, then the simulation played from a console, then four list screens, then the map. Every number in this file is a playtest value. Nothing here belongs in the tuning table of `GameDesign.md` until a playtest has earned it a place there.

**How to use it.** Work through the stages in order; the drawing track (section 10) runs beside them at the owner's pace and nothing in stages 1 to 5 waits for it. Each stage ends at a gate: a question about play, with what counts as a pass and what as a reason to change course written down before it is played (section 17). Each task has an identifier such as `S2.3`, which is used in the branch name and the PR title. A task is done when its "done when" line is true and the checklist in `AGENTS.md` section 7 is ticked. Where a task makes an engineering decision, it writes the ADR named beside it in the same commit. When the build teaches something that contradicts this plan, change the plan in the same PR: the plan has to describe the work as it actually is.

Task numbers changed with the revision. Section 21 says where each old task went.

---

## 1. What is being built

The MVP is the smallest build of the real game that someone can play in real time and come back from with answers. It tests risks 1 to 4 and 8 to 10 in `GameDesign.md` section 9: whether commanding by report and doctrine is fun, whether the pace holds, whether the catalogue is deep enough, whether old information is readable on a touch screen, whether the game is an inbox, whether the delay decides anything, and whether presence still pays. It does not test risk 5: it contains scripted raiders and no ruler run by the game.

**Decided for it (D31, as amended by D36).**

- It starts in month 3 with the empire already built: the Ruler's Desk scenario (section 14).
- The seat of command can move aboard the court ship, and it cannot be lost. The run starts with the ruler aboard it.
- Text is laid out by DirectWrite and drawn by D3D12 from a glyph atlas.
- The owner is not the only player. Someone else plays from the paper sitting onward, and at least once someone plays to break it. The design partner writes the raid plans, and no player opens them.
- Touch is tested on a Snapdragon X-class tablet or 2-in-1.
- The scenario has something to want: an aim, one founding, and a far frontier that can be acted on inside the run.

**In.**

- **The world.** The star Arden, the giant planet Oro and its moons, and two outer clusters, in one plane. Each cluster is a rigid bound group (D37); the groups move round Arden in real time.
- **Ships.** Flight under continuous thrust at a chosen thrust, up to 1 g, with its propellant cost. Forces fight only where they are slow (D37).
- **Light delay.** It applies to every report and every order, including those to and from a moving seat, through one named scale (D38).
- **Detection and doctrine.** Detection by brightness at three levels, with size shown for a burning force (D52). Doctrine from a catalogue of five situations and three responses each, one accepted-odds value per region, and relief as a standing answer (D41).
- **Operations.** An aim, a force and thrust, one end condition, and dated expectations (D40).
- **Regions and logistics.** Three regions, each with one pool and a reserve. Convoys between them, fights, slow sieges, sack and the last transmission. A response budget for every settlement (D42).
- **Knowledge.** Three tiers: the truth, what each region knows, what the seat knows (D39).
- **The console.** The whole loop played as text: the desk, the ledger, the composer, the list of what is expected, the regions with their doctrine.
- **The first drawn build.** The same four as list screens on the engine, by touch and by mouse.
- **Opponents.** Scripted raiders with a base that can be found and struck, one trader and one passive AI empire.
- **Running between visits.** The game saves itself and catches up after being closed. It writes a visit log, an event log, a belief log and a choice log, and has developer controls for testing only.

**Out.** Network, server, chat, research, full AI empires, the autopilot and governors' development policy, losing the seat, upkeep and store limits (a fortnight cannot show a drain), ages and honours, inactivity, notifications and audio. The free-zoom map of beliefs and the graphical timeline are in the plan and after the gates (stage 8). A second human is in, by file, at stage 7.

---

## 2. The route

| Stage | What exists at its end | Gate | The question it answers |
|---|---|---|---|
| 0. Paper | The catalogue and the rules of section 15, played and repaired; a first week played | G0 | Are the responses real choices? Does a standing answer's outcome feel mine? Do operations make the ruler speak first? |
| 1. Foundations | The solution, the checkers, CI | — | — |
| 2. The simulation core | The universe runs, headless and under test | — | — |
| 3. Knowledge | Each place knows only what has reached it | — | Can the knowledge model keep pace? (risk 6) |
| 4. Command | The loop, played from the console, compressed | G1 | Does the loop hold on real rules? Is any response dominated? Does the delay decide anything? Does presence still pay? |
| 5. The scenario and the run | Seven days in real time from text, twice | G2 | Does anyone return unprompted? |
| R. Drawing (parallel) | A window, shapes, text, a list under the finger | — | — |
| 6. The first drawn build | Four list screens on the tablet | G3 | Can someone who did not build it read old, uncertain information on a handheld? |
| 7. Two seats | Two players by file, seven days | G4 | Do a human neighbour, a 24-hour siege and free talk produce play? |
| 8. The map and the timeline | The map of beliefs | — | — |

A built first hour (founding, a build queue, surveys) is beyond this plan; its paper version is in stage 0.

---

## 3. Architecture

### 3.1 Solution and projects

| Project | Kind | Namespace | Depends on | Holds |
|---|---|---|---|---|
| `Simulation` | static library | `Simulation` | standard library only | The universe, its rules, the three tiers of knowledge, the desk and ledger models, the scenario and saving. It includes no Windows header, so it can move to a server unchanged. |
| `Session` | static library | `Session` | `Simulation`, standard library | What a run is: the wall-clock seam, the run folder, the logs, the exchange of digests and orders by file, and the developer controls. Both executables use it. |
| `VectorZeroConsole` | Windows console executable | `Console` | `Simulation`, `Session` | The text driver: prints the desk and the ledger, reads a choice. It stays on as a test harness. |
| `Engine` | static library | `Engine` | Windows SDK | The window, the D3D12 device and frame, 2D shapes, text, pointer input and the interface kit. It knows nothing of the game (R9). |
| `VectorZero` | Windows executable | `Client` | `Engine`, `Simulation`, `Session` | The entry point and the screens. |
| `SimulationTests` | native unit-test DLL | `SimulationTests` | `Simulation` | The bulk of the testing. |
| `SessionTests` | native unit-test DLL | `SessionTests` | `Session` | The logs, the clock seam, the file exchange. |
| `EngineTests` | native unit-test DLL | `EngineTests` | `Engine` | Tests that need no GPU: geometry, gestures, the interface layout. |

The solution is `VectorZero.slnx` at the repository root. The edges run one way: the executables reach the libraries, `Session` reaches `Simulation`, `Engine` reaches neither of the other two and they do not reach it, and the tests reach only their own library. `Simulation`, `Session`, `VectorZeroConsole` and their tests are created in stage 1; `Engine`, `EngineTests` and `VectorZero` in the drawing track.

The desk and the ledger (3.5) are models in `Simulation`, not code in a screen, so that the console and the client print and draw the same thing and every figure either shows is worked out in one place.

**The Windows header.** `Engine/WindowsHeaders.h` is the one header that defines `NOMINMAX`, `WIN32_LEAN_AND_MEAN`, `NOMCX`, `NOSERVICE` and `NOHELP` and includes `<windows.h>` (`AGENTS.md` section 4). `Engine` and `VectorZero` include it. `Simulation`, `Session` and `VectorZeroConsole` never do; the console uses the standard library's streams.

### 3.2 Time

- **Sim time** is a `std::int64_t` count of milliseconds since the run began, wrapped in a strong type `SimTime`, with a `SimDuration` beside it. It never holds wall time.
- **The wall-clock seam.** `Session::WallClock` is the only code that reads the system clock. It maps wall time to sim time through an anchor stored in the save: the run's start, in wall time and as a sim time. At 1 : 1 that is plain subtraction. The speed switch moves the anchor and marks the run as not counting.
- **Display.** Sim time is shown as local clock time and weekday, because the game runs at 1 : 1. The scenario starts on "Monday 07:00", which is the next local Monday 07:00 after the run is created.
- **The delay scale.** Every light delay passes through one function and one value, `LIGHT_DELAY_SCALE_HUNDREDTHS` (100 is the real speed of light; 0 switches the delay off; 500 is five times the delay). A run records its scale in every log. A run at any scale but 100 is a comparison arm and is marked as one (D38).

### 3.3 Space and motion

- **Positions** are `Vec2` of `double` in metres, in one plane (D28). At 1,000 AU a `double` resolves about 3 cm. The renderer subtracts the camera position before converting to `float`.
- **Bound groups are rigid (D37).** A group is a parent body and what is bound to it: Oro and its moons; the Vesper cluster; the Pale. Inside a group the simulation holds a listed separation for each pair of settlements, and those do not change. The group's centre moves round Arden on a circle: a radius, a period and a phase at sim time 0, so its position is a formula of time and nothing is stepped. The moons of the picture still circle Oro; that is drawing, and no rule reads it.
- **A journey inside a group** takes `2·√(d / a)` for the pair's listed separation `d`, whatever the date.
- **A journey between groups** is a straight line in Arden's frame, from the centre of the group it leaves to where the centre of the destination group will be on arrival: accelerate to the midpoint, turn and brake. The arrival time is found by bisection on `T = t0 + 2·√(|P(T) − start| / a)`, which is monotonic for every thrust in the game. The profile also allows burn, coast, brake, which raiders use to arrive dark.
- **The approaches.** A force in flight between groups is in the approaches for the first and last `APPROACH_DURATION_HOURS` (24) of its flight. A journey inside a group is in the approaches throughout. Forces meet only at bodies and in the approaches (D37). A force on a scouting operation does not brake: it passes through, looks, and can neither fight nor be fought.
- **Propellant** is charged on the whole force: strength × `Δv / 910 km/s`, where `Δv = 2·√(d·a)`, rounded to a tenth of a unit and never less than a tenth. A journey inside a group has a listed cost per point: 0.2 at more than 0.3 g, 0.1 at 0.3 g or less. Section 14 has the tables. Linear in `Δv` is a playtest choice; D22 allows a steeper curve.
- **Who pays.** A move is paid from the pool of the region the force leaves. An operation that returns is charged for both legs when it leaves. With an empty pool a region's industry stops and its forces do not move.

### 3.4 Light, sensors and messages

- **Arrival at a moving receiver.** A message emitted at position `E` and time `te` arrives at the first `t` with `|R(t) − E| = c·(t − te)`, with the delay scaled as 3.2 says. It is solved by fixed-point iteration, `t ← te + |R(t) − E| / c`, which converges in a few steps because every receiver in the game moves far slower than light. Times are rounded up to the next millisecond.
- **What a sensor sees.** It sees each ship where the ship was when its light left: the retarded position, solved the same way in reverse. A track's age runs from when the light left the ship.
- **Three levels of brightness.** Hard burn: more than 0.3 g. Low burn: 0.3 g or less. Coasting: the drive is off. A burning contact also shows its strength within a band of one point either way, because what is seen is strength times thrust (D52). A coasting contact shows neither.
- **Sensor sweeps** are periodic events, every 10 s of sim time per sensor. A sweep changes a track only when something changes: a contact appears, disappears or changes its burn. Each change is one message to the view of the sensor's region, and from there to the seat. Stage 3 measures the cost for a neighbourhood of twenty empires (risk 6); if it fails, sweeps move to computed entry and exit times.
- **Every deed is a message** (D15): reports, track changes, orders, operations, doctrine changes, acknowledgements and offers. A `Message` carries its kind, its payload, the position and time it was emitted, its sender and its recipient. Delivery is an event in the queue.

### 3.5 Truth, place and seat: the one hard boundary

No executable ever sees the true state (D5, D39; `GameDesign.md` 4.5 and 10).

- `Simulation::World` holds the truth. It is internal to `Simulation` and its tests.
- `Simulation::PlaceView` holds what a place knows. There is one for each region and one for the seat, each an observer whose position is a function of time. A view holds:
  - tracks, one record per contact, changed only by messages: the observed position, the velocity, the burn level, the strength band, the time the light left, the time received and the source;
  - the last report on each of the player's own forces, convoys, settlements and pools, with its age;
  - for the seat: the desk and the ledger.
- A local commander, a doctrine trigger, an act-by moment and a raider read the view of their own region, never `World` and never the seat's view. "Doctrine will apply at 07:42" reaches the seat as the commander's own estimate, in a message.
- `Simulation::Universe` is the facade: `AdvanceTo(SimTime)`, `View(SeatId)`, which returns `const PlaceView&`, `Draft(SeatId, order)` and `Submit(SeatId, order)`. Views are indexed by seat from the start, so the second seat of stage 7 is data.
- **Enforced, not trusted.** `Session`, `VectorZeroConsole` and `VectorZero` may include only the public headers of `Simulation`: `Universe.h`, `PlaceView.h`, `Desk.h`, `Ledger.h`, `Order.h`, `Operation.h`, `Catalogue.h`, `SimTime.h` and `Vec2.h`. `Build/CheckProjectFiles.py` fails any other include across that edge.

**A track has one of four states (D49),** and the state is worked out in `Simulation` by one rule:

| State | When | What is shown |
|---|---|---|
| Held | Burning in view | Its position and course. Once it has turned round at the midpoint: its destination and its hour of arrival |
| On rails | Gone dark inside the low-burn reach of a sensor that was watching it | Its line, inside a corridor that widens with age by the uncertainty of when the drive cut (up to one sweep) |
| Bounded | Dark where only a hard burn would have been seen | A radius of `½·a·age²`, with `a` the low-burn ceiling of 0.3 g |
| Lost | Outside all cover | "Lost since" and its last position; no geometry |

For every state the view also holds the earliest time the contact can arrive and stop at each of the player's settlements: `√(2d / g)` for a contact of unknown speed, the flight time from rest for one seen at rest. That time is what the desk shows first.

The player's own ships are beliefs too. Each is shown at its last reported position, then extrapolated along the plan the seat last heard of, and is marked "presumed" from the moment an order should have landed until it is acknowledged.

**The desk** is the seat's first page. It has four groups, in this order:

1. **In motion.** The player's operations, each with the next report due and when. A report past its time is marked overdue.
2. **Decide.** Situations an order can still reach, sorted by when the order must leave. A situation whose window is shorter than a waking gap (`SHORT_WINDOW_HOURS`, 6) is not listed here: it is doctrine's from the start, and appears below with "keep or change".
3. **Handled by doctrine.** One line per region, opening to its reports. A report of applied doctrine and a last transmission always open in full, and each says what the other answers would have done, from what that report itself observed.
4. **Optional.** Opportunities, each an operation already filled in.

The desk ends with one line: "nothing known needs you before 19:40", the earliest moment of the first two groups.

**The ledger** is how a distant report is read: rows of "there" and "here", each marked *known* or *not yet heard*, then what an order sent now would still reach ("still in reach: lands 12:05, 14 h 29 min before it can fall") and what it would not ("too late"). An order's path has four named moments: *lands*, *acknowledged*, *done*, *result known*.

The Farpoint example, used in the tests and at gate G3. The seat is at Halla, five light-hours from the Pale, and it is Tuesday 07:02.

| There | Here | | |
|---|---|---|---|
| Tue 02:00 | 07:00 | Contacts at 20,000 km, drives off | known |
| Tue 02:00 | 07:00 | Doctrine answered: stand to | known |
| from 02:34 | from 07:34 | They can have arrived | not yet heard |
| from 03:34 | from 08:34 | Doctrine answers the assault | not yet heard |
| Tue 12:05 | sent 07:05 | An order sent now lands | still in reach: 14 h 29 min before Farpoint can fall |
| | 17:05 | Earliest its result can be known | |
| Wed 02:34 | Wed 07:34 | Earliest Farpoint can fall, and be heard to have fallen | |

For the first answers an order would have had to leave Halla on Monday at 21:00, five hours before anything was seen: too late. The order that matters is still in reach: the Pale Guard, 3.1 hours from Farpoint.

### 3.6 Events and reproducibility

- The simulation is a queue of events ordered by `(time, sequence number)`. `AdvanceTo` pops events until the next one is later than the target time. Thresholds, such as a reserve falling under 10 days, are scheduled as events at the predicted time, and an order that replaces a plan cancels the events that plan had predicted.
- **State is held in integers** and changes only inside events: strength in whole points, pools and propellant in tenths of a unit, time in milliseconds. A pool is a value, a rate and the time of its last event; it is never rebased between events, so a run saved and reloaded cannot drift from one that was not.
- **Randomness** comes from one in-house PCG32 generator, seeded per run and saved with the state. It is the published algorithm, not a dependency. Nothing reads `std::random_device`, addresses or the wall clock.
- **The guarantee for the MVP.** Within one build on one machine, running continuously to time `T`, and saving, closing, loading and catching up to `T`, give the same state, bit for bit. A test holds that true from stage 2. The same results across x64 and ARM64 are **not** promised, and nor is a fully deterministic core (R16). A run may move between the desktop and the tablet through its save: the state travels, never a replay.

### 3.7 Saving

A versioned binary format: a magic number, a version, the whole `World`, every `PlaceView`, the state of the random generator, the clock anchor and the delay scale. It is written to the run folder as `Run.sav` through a temporary file and a rename, at the end of every visit, every 10 minutes while the game is open, and on exit. The run folder is `%LOCALAPPDATA%\VectorZero\Run` unless `--run <folder>` names another, so that one run can live in a folder both devices reach. A loader refuses a version it does not know. There is no migration in the MVP: a new version starts a new run.

### 3.8 The console

`VectorZeroConsole` plays the whole loop as text, 80 columns wide and readable at 40.

- It prints the desk. A number opens an entry: the report, its ledger, and the responses, each with its cost and its trade-off. A number chooses one; a second key makes it standing for the region.
- `o` composes an operation in five prompts: aim, force, thrust (each thrust shown with its arrival time first, then its propellant and from how far it is seen), end condition, and a confirmation that shows the expected reports and what the force's absence leaves without relief.
- `e` lists what is expected and when. `r` lists the regions by light-time from the seat, each with its pool, the age of its figures, its response budgets and its doctrine. `d` opens doctrine for a region.
- **Play by file.** With `--digest-out <file>` and `--orders-in <file>` the console writes one seat's desk as a text file and reads that seat's choices from another. That is how someone who has not installed anything plays by chat, with the owner as postman, and how two seats play in stage 7.
- It never prints anything a screen will not be able to show, and nothing from `World`.

### 3.9 Drawing

- **Frame.** A flip-model swap chain with two frames in flight, one fence, and a per-frame upload ring for instance data. There is no multisampling: edges are smoothed by signed distances in the pixel shader. The frame is redrawn on input and on events, not continuously: a desk that has not changed costs no power.
- **Shapes pipeline** (`Engine/Shader/ShapeVS.hlsl`, `ShapePS.hlsl`): instanced quads for filled and rounded rectangles, circles, rings and lines of any width, each smoothed by a signed distance.
- **Text pipeline** (`Engine/Shader/TextVS.hlsl`, `TextPS.hlsl`): quads sampled from an R8 glyph atlas.
  - DirectWrite lays the text out and wraps it, through `IDWriteTextLayout`.
  - A custom `IDWriteTextRenderer` collects the glyph runs.
  - Missing glyphs are rasterised with Direct2D onto a WIC bitmap and copied into the atlas.
  - The font is Segoe UI, which is a system font and so ships nothing.

  This is the D31 choice.
- **Libraries linked:** `d3d12`, `dxgi`, `dxguid`, `dwrite`, `d2d1` and `windowscodecs`, all from the Windows SDK (R14).
- **Window.** Resizable, with a borderless full-screen toggle (F11, and a button for touch). It is per-monitor DPI aware, version 2, set in code and not through a manifest. When the device is lost, the game saves, says so in a message box, and exits; recovering the device is not in the MVP.
- **Sizes.** The interface scales with the DPI. A touch target is never smaller than 9 mm, whatever the size of what is drawn on it, and body text is never smaller than a 3.5 mm em. There are three size classes: one column under about 180 mm of width, two panes up to about 290 mm, three above. The one-column layout is designed first.

### 3.10 Input and interface

- **Pointer input.** `EnableMouseInPointer(TRUE)` routes the mouse through `WM_POINTER`, so touch and mouse share one path. `Engine::GestureRecognizer` turns pointers into tap and pan; long-press exists and is never the only way to reach anything; pinch arrives with the map (stage 8). On the desktop the arrow keys, 1 to 3, Enter and Esc work everything. There is no text entry anywhere.
- **The interface kit** lives in `Engine` and is immediate-mode: panel, label, button, toggle, a single-choice group, a paged list whose rows wrap, tabs and a grid. Nothing in it knows the game. Colour never carries a meaning alone.
- **Screens** live in `Client`, one class per screen, each with its own file. The first drawn build has four, and each draws a model the console already prints:

| Screen | Content |
|---|---|
| `DeskScreen` | The desk of 3.5. An opened entry shows the report, the ledger, and the responses with "make standing for this region". |
| `OrderComposer` | An operation: aim, force, three thrust buttons (each with its arrival time, its propellant and from how far it is seen), the end condition, the expected reports, and what its absence leaves without relief. |
| `RegionsScreen` | The regions on a ladder of light-time from the seat. Each row: the pool with the age of its figures, the settlements with their response budgets, the forces, and the region's doctrine with its accepted odds. A doctrine change in flight shows "in force there" and "confirmed here". |
| `ExpectedScreen` | What is expected and when, grouped as today, tomorrow, this week and later. |

Stage 8 adds `MapScreen` and `TimelineStrip`.

### 3.11 When doctrine applies

This is the rule that decides whether a situation comes to the player or to the local commander. `GameDesign.md` 5.1 leaves it open. The plan fills it with one rule for every distance, so that near and far need no separate case.

- Every situation has an **act-by** moment: the latest time the local commander can still respond, as that commander estimates it from its own region's view.
- The commander waits until act-by for an order. If one has arrived, the commander carries it out. If not, the commander applies the region's standing answer, or the governor's default when there is none.
- The desk offers the situation as a decision when an order sent now would arrive before act-by and the window is at least `SHORT_WINDOW_HOURS`. Otherwise it is doctrine's, and the desk says so.
- An order that arrives after its situation is over lapses, and reports that it did (D41). An order that arrives while the situation still stands replaces what was done, from the moment it arrives.

| Situation | Act-by (playtest value) |
|---|---|
| Unknown contact inbound | when the contact is predicted to be 2 hours from the settlement, or at once if it is closer |
| Settlement under assault | 1 hour after the siege clock starts |
| A settlement of the region is threatened | at once for "relieve at once"; when the clock starts for "relieve when the clock starts" |
| Convoy threatened | when the convoy is 2 hours from the approach the threat is in |
| Supply running low | when the reserve equals the flight time of an emergency run plus one day |

This is a design default made to unblock the build, and it is marked for the owner to confirm at the debrief of G2.

### 3.12 Where values live

All playtest values are kept in `Simulation/Tuning.h` as `inline constexpr` constants with their units in their names (R3, R6): sensor reach, act-by margins, siege clocks, costs, build times, the delay scale, and the two rules still open in `GameDesign.md` (the guard at night, section 15; the form of a conditional answer). Changing a value is a one-line PR that names the finding behind it.

---

## 4. Stage 0: Paper

**Goal.** The rules of section 15 played by people before any of them is code. No task here touches the solution; none delays stage 1.

| Task | Work | Done when |
|---|---|---|
| **P0.1** | Restore `Design/PaperPlaytest.md` from commit `cb7bf77` and bring it up to sections 14 to 16 of this plan. | The file is in the tree and every figure in it agrees with this plan. |
| **P0.2** | Desk checks, as scripts under `Tools/` or as one page each: every response worked through over strengths 1 to 12 under section 15; the attacker's bill and prize for every target in the scenario; each pool day by day with no, one and two convoys lost; for each response, the cheapest action that triggers it and what it costs each side. | The four results are in `Design/Playtests/Paper0-DeskChecks.md`. A response that is never best, or always best, has been changed in section 15. |
| **P0.3** | The Ruler's Desk on paper, three sittings on sealed plans: as section 15 without operations; the same plan with operations; and one in which a player takes only the attacker's part and is told to be unpleasant. Someone other than the owner is the ruler in at least one. | `Design/Playtests/Paper1-Log.md` is written. Every ruling the universe had to make on the spot is listed as a finding. |
| **P0.4** | A first week on paper, from `GameDesign.md` 2.2 (D50), played by someone who has not read the design. | `Design/Playtests/Paper2-FirstWeek.md` records the items, decisions and minutes of every visit. |
| **P0.5** | The findings go into section 15 of this plan and into `GameDesign.md`. The two open rules get their paper answer: the guard at night, and the form of a conditional answer. | Both documents are updated; gate G0 is recorded as passed, or the catalogue has been reworked and P0.3 repeated. |

**Gate G0** is in section 17.

---

## 5. Stage 1: Foundations

**Goal.** A solution that builds on both platforms, with every CI gate live.

| Task | Work | Done when |
|---|---|---|
| **S1.1** | `Build/CheckFormat.py`: runs clang-format over every hand-written `.h` and `.cpp`, skipping `CompiledShader/`. Takes `--fix` and `--clang-format <exe>`, as the CI step already passes. | It passes on the tree and fails on a file deliberately misformatted. |
| **S1.2** | `VectorZero.slnx` with `Simulation`, `Session`, `VectorZeroConsole`, `SimulationTests` and `SessionTests` (each test project with `SuiteSmoke`); every setting in `AGENTS.md` section 3 for Debug and Release, on x64 and ARM64; functional filters. Add the project folders to `HeaderFilterRegex` in `.clang-tidy`. **ADR-001:** projects, edges and namespaces (3.1), including the three projects the drawing track adds later. | Both platforms build through the solution, `SuiteSmoke` runs, and the console prints one line and exits. |
| **S1.3** | `Build/CheckProjectFiles.py`. It checks R2 affixes, R7 file names and registration in both `.vcxproj` and `.filters`, R11 spellings, flat directories and the two shader folders, shader names, functional filters, and that Debug and Release, and x64 and ARM64, agree except where `AGENTS.md` section 3 allows. It also checks the include rule of 3.5, which goes live in S3.6. | It passes on the tree, and fails on a planted fault of each kind. |
| **S1.4** | `Build/RunClangTidy.py`. It builds each command line from the project's settings, runs with `--driver-mode=cl` and the pinned version, and fails on any finding. | It passes on the tree, and fails on a planted naming fault. |
| **S1.5** | Remove from `.github/workflows/build.yml` the guards whose inputs are now there for good: the checker scripts and the solution (`AGENTS.md` section 6). | CI is green on both legs with every step running; none is skipped. |

---

## 6. Stage 2: The simulation core, headless

**Goal.** The universe runs, under test, with no graphics.

| Task | Work | Done when |
|---|---|---|
| **S2.1** | `SimTime`, `SimDuration` and the formatting of clock time. `Tuning.h` started. | Tests on arithmetic and formatting. |
| **S2.2** | `Vec2`, `Orbit`, `BoundGroup`, `StarSystem`: the Arden layout of section 14, with the listed separations inside each group. **ADR-002:** units, time, the flat world, rigid groups and their frames (3.2, 3.3). | A test derives every delay and every journey time in section 14 from the layout, at the start of the run and on day 14. Inside a group the two days give the same figures. |
| **S2.3** | `Flight`: journeys inside a group and between groups, the burn–coast–brake profile, the approaches, and propellant (3.3). | Tests reproduce both tables of section 14 to a tenth of a unit and a tenth of a day; the solver converges for every pair of groups at 1 g, 0.3 g and 0.1 g at a hundred departure times; a journey's time inside a group does not depend on the date. |
| **S2.4** | `EventQueue` and the `Universe` skeleton with `AdvanceTo`. **ADR-003:** reproducibility within one build; integer state (3.6). | Tests: order of events, ties broken by sequence, an event scheduled in the past is rejected, a cancelled event does not fire. |
| **S2.5** | `LightDelay`: arrival at a moving receiver, the retarded position, and the delay scale. | Tests: the Earth–Moon distance gives 1.28 s; a receiver moving at 1 g converges within 5 iterations; the retarded position is right for a ship in flight; at scale 0 every delay is zero and at 500 every delay is five times as long. |
| **S2.6** | `Random`: PCG32 with its seed. | A test against the published reference sequence. |
| **S2.7** | `SaveArchive`: write and read, with version checks. **ADR-004:** the save format (3.7). | Tests: a round trip leaves the state unchanged. **The catch-up test:** a run straight to day 14, against a run saved and reloaded at day 3 and day 9, gives the same state hash. |

---

## 7. Stage 3: Knowledge

**Goal.** Each place knows only what has reached it, and nothing outside `Simulation` can see more.

| Task | Work | Done when |
|---|---|---|
| **S3.1** | `Sensor` and brightness: reach for each level, sweeps that emit only changes, retarded positions, the strength band of a burning contact (3.4). | Tests: a hard burn is seen at 10 AU by the Home array; a coasting ship is unseen at 300,000 km and seen at 150,000 km; a contact that burns steadily for a day produces one message, not thousands. |
| **S3.2** | `Message` and its delivery to a moving place; track changes relayed from sensor to region to seat. | A test: a raider sighted by Vesper Works reaches Vesper's view at once and the view of a seat at Halla 20 ± 2 min later. |
| **S3.3** | `PlaceView`, keyed by place and indexed by seat: one for each region, one for the seat. **ADR-005:** the three tiers and their check (3.5). | Tests: Vesper's view holds a contact the seat's view does not yet hold; a second seat added as data has its own view. |
| **S3.4** | `Track`: the four states, the corridor, the bound, and the earliest arrival at each settlement, by one rule (3.5). | Tests: the state of a contact that burns, turns round, goes dark inside cover, and leaves cover; the earliest arrival for a dark contact first seen at 20,000 km is 33.7 minutes. |
| **S3.5** | `Order`: draft and submit; the order travels, is carried out on arrival and acknowledged; `Draft` works from believed positions and returns the four moments. | A test: an order to the Pale gives "result known" 10 hours after sending, plus the time to carry it out; an order to a force in flight gives its moments as estimates. |
| **S3.6** | The boundary goes live: `World` becomes private to `Simulation`, and `CheckProjectFiles.py` enforces the include rule. | The checker fails a planted `#include "World.h"` in `Session` and in `VectorZeroConsole`. |
| **S3.7** | Moving the seat aboard the court ship: delays measured from the ship, and messages delivered to it in flight. | A test: during the last day of the flight to Vesper the delay to Vesper falls from 2 minutes to seconds and the delay to Home rises from 18 minutes to 20, with messages arriving at the right moments. |
| **S3.8** | Scale, measured: a headless neighbourhood of twenty empires, each with ten sensors and thirty ships, run for fourteen days. | Events, messages and bytes per simulated day are recorded in ADR-005. Catching up fourteen days of the MVP scenario takes under 2 s on x64 in Release. If it does not, sweeps move to computed entry and exit times before stage 4. |

---

## 8. Stage 4: Command — the loop becomes playable

**Goal.** Set something in motion; read, decide or set doctrine; wait; read the outcome. From the console.

The catalogue lands two situations at a time, the two chosen at P0.5, so that the first played loop comes before all fifteen responses have tests.

| Task | Work | Done when |
|---|---|---|
| **S4.1** | `Region` and its pool: lazy rates, the reserve, each settlement's share of the rate, the low-supply event, and cargo arriving. | Tests: Home's propellant lasts 12.5 days without convoys; the low-supply situation fires under 10 days; a sacked settlement's share stops for 7 days. |
| **S4.2** | `Force` and `Fight` by the rules in section 15, with dice from `Random`, and the guard rule as a tuning value. | Tests for each case: double strength, even strength, the dug-in point, forces in one place fighting as one, refusing battle at worse than the accepted odds under each guard rule, and a die of 1 and of 6. |
| **S4.3** | `Siege`, sack, the last transmission, and the response budget: the shortest warning a dark approach could give, the clock, and the time help needs including both message legs (D42). | Tests: the clocks of 24 h, 72 h and Halla's 7 days; the clock restarts on relief and when the besieger leaves; at the start Pale Harbor reads "cannot be relieved: help 17 days" and Farpoint and Brask read "holds without you"; with the Pale Guard sent away Farpoint reads "cannot be relieved"; a sensor built at Farpoint changes its shortest warning from 34 to 53 minutes and not its line. |
| **S4.4** | `Catalogue`, `Situation` and `Doctrine`: triggers read from the region's view, the responses with their conditions, standing answers per region, accepted odds, the governor's defaults, act-by (3.11), lapsing orders, and doctrine changes as orders. | Tests for each response. **The timeline tests:** the raid of D7 (5 light-hours, 02:00, the report at 07:00 and the outcome after it), the siege of D13 and the coasting raider of D27 each play out as `GameDesign.md` tells them. |
| **S4.5** | `Convoy`: routes, the weekly Vesper convoy, P-2, the convoy-threatened situation, and raiding in the approaches. | Tests: a convoy cannot be met in mid-flight; standing off adds a day; turning back is offered only before the midpoint. |
| **S4.6** | `Operation` and the plain orders of section 14: aim, force and thrust, one end condition that answers to engagements, and the expected reports with an overdue state. | A test for each aim and each end condition; a sighting does not end an operation; a report past its time is overdue. |
| **S4.7** | `Desk` and `Ledger` (3.5). | Tests: the four groups and their order; a short window is doctrine's; "nothing known needs you before" is the earliest deadline; the ledger of the Farpoint example (3.5) is reproduced row for row. |
| **S4.8** | The console plays the loop (3.8). | **Run:** on a test scenario of one raid, the whole loop is played from the console, an operation included. |
| **S4.9** | In `Session`: the four logs with the columns of section 17, the speed switch, the delay scale, a reveal of the truth for the developer, and a seeded raid generator beside the authored plans. Any developer control marks the run as not counting. | A test run produces all four files and they agree with one another. **Run:** a generated fortnight played at ×3600 in a few minutes. |
| **S4.10** | Summaries: the Pale reports once a day; anything with a clock breaks through at once (D51); asking a governor for detail costs a round trip. | Tests: a question sent to the Pale is answered 10 hours later; an assault at the Pale is reported at once. |

**Gate G1** is in section 17.

---

## 9. Stage 5: The scenario and the run

**Goal.** Seven days in real time from text, twice, with people who did not build it.

| Task | Work | Done when |
|---|---|---|
| **S5.1** | `RulersDesk`: the scenario of section 14 as starting data. The ledger test that sets Home's propellant. | A test reproduces every figure in section 14 at the start of the run. With every convoy on time no supply alarm fires; with V-7 lost, act-by is reached inside the seven days. |
| **S5.2** | `RaidPlan`, `Raider`, the raiders' base, the trader and the Compact (section 16). Founding an outpost. | Tests: the parser accepts the format and rejects errors with a line number; each raider behaviour plays out; a raider reads only its base's view; the base can be found by each of its three means and falls to a siege; a founded outpost joins its region's pool. |
| **S5.3** | Catching up on launch, autosave, the run folder, and "while you were away" as desk entries that coarsen with age. | Measured, Release build, x64 and tablet: catching up 14 days takes under 2 s. A run saved on one device opens on the other. |
| **S5.4** | Play by file: a seat's desk written as text, its choices read back (3.8). | **Run:** a second person plays a day by chat without installing anything. |
| **S5.5** | The design partner writes three raid plans for seven days each: two ordinary, and one written to break the rules (section 16). | The files exist outside the repository, and their hashes are noted in the playtest log. |
| **S5.6** | A three-day shakedown in real time, with a plan that does not count. | No crash; the logs agree; the save survives sleep, resume and a change of device. |
| **S5.7** | Two runs of seven days in real time, on two of the plans. The owner visits when he wants to. Two or three other people play by chat. After the second run, five days away and a return. One arm of three real days at a delay scale of 500. | `Design/Playtests/Playtest1-Log.md` is written, with the logs as its evidence. |

**Gate G2** is in section 17.

---

## 10. Track R: Drawing

**Goal.** A list under the finger on both platforms. It runs beside stages 1 to 5 and nothing there waits for it.

| Task | Work | Done when |
|---|---|---|
| **R.1** | `Engine`, `EngineTests` (with `SuiteSmoke`) and the `VectorZero` executable; `pch.h`, `WindowsHeaders.h`; the window, the D3D12 device, the swap chain, clearing to a colour, resizing, DPI, F11, and the device-lost path. Add the project folders to `HeaderFilterRegex`. **ADR-006:** window and presentation (3.9). | **Run** on x64 and on the tablet: the window opens, resizes, goes full screen and closes cleanly. |
| **R.2** | The frame, the upload ring and the shapes pipeline, with shaders compiled into the executable through `FXCompile`. Redraw on input and events. | **Run:** a test card of every shape at 100%, 150% and 200% scaling, with smooth edges on both platforms; the GPU idles while nothing changes. |
| **R.3** | Text: the DirectWrite format and layout, the glyph-run collector, the atlas through Direct2D on WIC, and the text pipeline. **ADR-007:** text rendering. | **Run:** paragraphs wrap, glyphs are crisp at every scaling, and the frame time is recorded with 2,000 glyphs on screen. |
| **R.4** | `GestureRecognizer` and `WM_POINTER` handling: tap, pan, long-press; keys. | Tests turn recorded pointer sequences into gestures. **Run:** pan on the tablet, drag and wheel on the desktop. |
| **R.5** | The interface kit (3.10), with the three size classes and the two minimum sizes. | Tests on layout and hit testing, including a 3 mm mark with a 9 mm target. **Run:** a paged list of thirty wrapped entries under the finger at one column and at two panes. |
| **R.6** | Precision and framings: a camera that holds its position in `double`, and three fixed framings (a neighbourhood, two regions, the whole system). | A test: at 36 AU with a view 100 km wide, two points 1 m apart are drawn apart. **Run:** each framing shows Arden's bodies moving with nothing jittering. |

---

## 11. Stage 6: The first drawn build

**Goal.** The loop on the tablet, as four screens of lists.

| Task | Work | Done when |
|---|---|---|
| **S6.1** | `DeskScreen`, with the opened entry and its ledger. | **Run:** the Farpoint example (3.5) reads on the tablet as it does in the console. |
| **S6.2** | `OrderComposer`. | **Run:** an operation is sent by touch in under two minutes. |
| **S6.3** | `RegionsScreen`: the ladder, the response budgets and doctrine. | **Run:** a doctrine change for the Pale shows "in force there 12:05, confirmed here 17:05". |
| **S6.4** | `ExpectedScreen`. | **Run:** an overdue report is marked. |
| **S6.5** | Release builds on x64 and ARM64, deployed to the tablet by copying the output folder. | **Run** in Release on both: a dry run of two days at ×60, with no crash and logs that agree. |
| **S6.6** | Three people who did not build it read the build for ten minutes each on the tablet. | Their answers to the three questions of G3 are in `Design/Playtests/Playtest2-Readers.md`. |

**Gate G3** is in section 17.

---

## 12. Stage 7: Two seats

**Goal.** A human neighbour, with no network code, no accounts and no server.

| Task | Work | Done when |
|---|---|---|
| **S7.1** | A two-seat scenario: two homes and one outpost each on Oro's moons. The console as referee: it reads each seat's choices from a shared folder and writes each seat's desk. | A test: neither seat's file ever holds what only the other could know. |
| **S7.2** | Seven days in real time, two people, talking on whatever chat they already use (D15). | `Design/Playtests/Playtest3-TwoSeats.md` is written. |

**Gate G4** is in section 17.

---

## 13. Stage 8: The map of beliefs and the timeline

Built once the loop has been played on lists, and sooner if G3 shows that lists do not carry the far region.

| Task | Work | Done when |
|---|---|---|
| **S8.1** | `MapScreen` on the three fixed framings: bodies, the seat, own ships along their plans, and tracks drawn in their four states. Map marks have a 9 mm target and a chooser where two overlap. | **Run:** a test raider goes from held to on rails to lost, and reads so. |
| **S8.2** | Free zoom, with pinch and the wheel, from 10⁵ m to 10¹³ m across the screen; a scale bar in AU and in light-time. | **Run:** zooming in from the Pale to Halla is smooth with nothing jittering. |
| **S8.3** | `TimelineStrip`: two linear strips, the next 24 hours and the next 14 days. | **Run:** a 5-hour delay is seen as a length on the first strip. |

---

## 14. The scenario: the Ruler's Desk

It is month 3. The empire has three regions around the star Arden. The clock starts on Monday at 07:00, and a run lasts seven days.

**What the ruler wants.** Two aims, stated on the desk from the first visit:

1. **Find and strike the raiders' base.** Raiders have hit shipping near Vesper twice this month. They have a base within 1 AU of Vesper Works (section 16).
2. **Bring the Farpoint consignment home.** Convoy P-2 carries it.

And one thing the ruler may found: an outpost at Ashfall, a surveyed rock in the Vesper cluster.

**Where the ruler is.** The seat starts aboard the court ship, one day short of Vesper Works on a visit from Halla: 2 light-minutes from Vesper, 18 from Halla, about 5 hours from the Pale. It arrives on Tuesday at 07:00. From there the ruler may stay, with Vesper seconds away and Home 20 minutes, or go back.

| Region | Where | Settlements | Delay from Halla, one way | Delay from Vesper Works |
|---|---|---|---|---|
| **Home** | the moons of the giant planet Oro | Halla (home), Brask (mine), Tuve (yard) | 1–3 seconds | 20 minutes |
| **Vesper** | a cluster of icy rocks | Vesper Works (governor, propellant plant), Vesper Cut (ice mine) | 20 minutes | 1 second |
| **The Pale** | a cluster of dwarf worlds, far out | Pale Harbor (governor), Farpoint (rich) | 5 hours | about 5 hours |

**Inside the groups** (listed separations; they do not change).

| Pair | Separation | 1 g | 0.3 g | 0.1 g |
|---|---|---|---|---|
| Halla–Brask | 400,000 km | 3.5 h | 6.5 h | 11.2 h |
| Halla–Tuve | 650,000 km | 4.5 h | 8.3 h | 14.3 h |
| Brask–Tuve | 900,000 km | 5.3 h | 9.7 h | 16.8 h |
| Vesper Works–Vesper Cut, and Vesper Works–Ashfall | 300,000 km | 3.1 h | 5.6 h | 9.7 h |
| Pale Harbor–Farpoint | 300,000 km | 3.1 h | 5.6 h | 9.7 h |

**Between the groups**, at the start of the run. These drift with the orbits; over seven days the drift is under a tenth of a day.

| Journey | 1 g | 0.3 g | 0.1 g |
|---|---|---|---|
| Home to Vesper (2.4 AU) | 4.4 days | 8.1 days | 14.0 days |
| Home or Vesper to the Pale (36 AU) | 17.2 days | 31.3 days | 54.3 days |

**Propellant** per point of strength (3.3 gives the formula). The charge is on the whole force, in tenths.

| Journey | 1 g | 0.3 g | 0.1 g |
|---|---|---|---|
| Inside a group | 0.2 | 0.1 | 0.1 |
| Home to Vesper | 4.1 | 2.3 | 1.3 |
| Home or Vesper to the Pale | 16.0 | 8.8 | 5.1 |

Warships burn up to 1 g. Freighters normally fly at 0.3 g and can reach 0.5 g.

**Forces.**

| Force | Strength | Where |
|---|---|---|
| Home Squadron | 6 | Halla |
| Escort E-1 | 2 | Halla |
| The court ship, which carries the seat | 1 | a day short of Vesper Works |
| Vesper Guard | 3 | Vesper Works |
| Pale Guard | 2 | Pale Harbor |
| Relief R-1 | 2 | in flight from Vesper Works to Pale Harbor, due Thursday |

R-1 left before the run began. It can be given an operation for when it arrives, at a delay of five hours: stay at Pale Harbor, or go on to Farpoint.

**Pools.** The reserve is the part of a store that cannot be plundered.

| Region | Materials (reserve) | Propellant (reserve) | Each day |
|---|---|---|---|
| Home | 120 (70) | 50 (28) | Brask +10 materials; Halla −3 propellant, Tuve −1 propellant |
| Vesper | 40 (20) | 90 (42) | Vesper Works +4 propellant, Vesper Cut +2 propellant |
| The Pale | 30 (15) | 80 (56) | Pale Harbor +3 propellant, Farpoint +5 propellant |

Home makes no propellant. At 4 a day its store lasts 12.5 days, and the supply alarm fires under 10 days. The figure of 50 is set by the ledger test of S5.1: with every convoy on time no alarm fires in the seven days, and with V-7 lost the alarm fires on Wednesday evening and act-by is reached on Saturday.

**Convoys.**

| Convoy | Route | Cargo | Due |
|---|---|---|---|
| V-7 | Vesper to Halla | 30 propellant | Wednesday 12:00 |
| V-8 | Vesper to Halla, leaves Tuesday | 30 propellant | Wednesday of next week |
| P-2 | Pale Harbor to Halla | 20 propellant and the Farpoint consignment | Saturday 18:00 |

Vesper sends a convoy of 30 propellant every Tuesday. Each region has one freighter beyond its scheduled convoys.

**Sensors.** Hard burn is more than 0.3 g; low burn is 0.3 g or less.

| Sensor | Hard burn | Low burn | Coasting | Shortest warning of a dark approach |
|---|---|---|---|---|
| Home array | 10 AU | 1 AU | 200,000 km | 106 minutes |
| Vesper Works | 3 AU | 0.3 AU | 100,000 km | 75 minutes |
| Pale Harbor | 1 AU | 0.1 AU | 50,000 km | 53 minutes |
| Farpoint | none | none | 20,000 km | 34 minutes |

**What the ruler can set in motion.** An operation (`GameDesign.md` 5.2) has one of these aims:

- **Reinforce:** move a force to a settlement, to stay or to return.
- **Strike:** go to a place and besiege it.
- **Scout:** pass a place without braking and look.
- **Found:** an outpost at Ashfall. 40 materials from Vesper's pool, a founding ship from Vesper Works, and two days of building after it arrives. It adds 2 propellant a day to Vesper and has an outpost's clock and no guard.
- **Escort:** leave with a convoy, on its profile.
- **Move the seat** aboard the court ship.

And these plain orders:

- Hold a convoy in port, or send the region's spare freighter.
- Build one point of strength at Tuve or Vesper Works, for 20 materials and 3 days, one at a time at each yard.
- Build a sensor at a settlement, for 30 materials and 2 days. It has the reach of Pale Harbor's.
- Point the Home array at one region for a day, which doubles its reach in that direction.
- Ask a governor for detail.
- Answer an offer.

---

## 15. The catalogue and the rules

Written to the review of 4 December 2026 and to be confirmed or changed at gate G0. These rules are public; the ruler may plan with them.

**Accepted odds.** Each region carries one number: the most by which an enemy may outnumber its forces and still be fought. It is evens, one and a half to one, two to one, or any odds, and it starts at one and a half to one. A force on an operation may carry its own. A commander counts the enemy as its own region's view shows it: a burning contact within a point either way; a dark one not at all, until it brakes.

**Situations and responses.** Where a region has no standing answer, its governor applies the default shown in italics. Each response carries its own condition.

| Situation | Responses |
|---|---|
| **1. Unknown contact inbound** | ***Stand to:*** freighters dock and the guard stays in. The threatened settlement's output falls by a quarter until the contact arrives, turns away or is identified. **Shadow:** one point flies out past the contact without braking and looks: who, and how strong. It cannot fight or be fought, and it is away for the round trip. **Cover the approach:** the guard meets the contact in the settlement's approach, if the odds are accepted. Ships in the approach are protected; the guard fights without the dug-in point. |
| **2. Settlement under assault** | ***Hold:*** the settlement waits for relief. **Evacuate and scuttle:** carried out only in the clock's last six hours: the crew and any garrison leave, the stores are destroyed, and the attacker's prize is the bare site. **Buy them off:** raiders only. 20 materials the first time in a region and double each time after; they leave and the clock stops. |
| **3. A settlement of the region is threatened** (answered by the region's reserve) | ***Relieve when the clock starts:*** the reserve leaves when a siege clock starts, if the odds on arrival are accepted. A contact that never arrives cannot draw it off; it fights without the dug-in point. **Relieve at once:** the reserve leaves on the sighting. If it arrives first it is the settlement's guard and fights dug in; a feint can draw it off. **Stay:** the reserve moves only on an order. |
| **4. Convoy threatened** (a hostile or unknown track is in the approach the convoy is about to enter) | ***Press on:*** it arrives as planned. **Stand off:** it delays its braking burn and arrives a day late, entering when the approach is clear or the day is spent. **Turn back:** offered only before the midpoint; the delivery does not happen. |
| **5. Supply running low** (under 10 days) | ***Ration:*** use and output are halved, and forces may only burn low. **Emergency run:** the nearest region with stock sends its spare freighter at 0.5 g, and a third of the cargo is burned on the way. **Buy:** 3 materials for each propellant, delivered by the trader's next call. |

"Outnumbered" is no longer a situation; it is the accepted odds. Sortie and Delay are gone: nothing is fought in mid-flight (D37).

**A fight.** Everything one side has at a place fights as one force. A guard at its own settlement counts one point more, because it is dug in, and that point counts in every comparison below.

- A force that would fight at worse than its accepted odds refuses battle. In an approach it withdraws whole to its nearest settlement. At its own settlement, see "the guard at night" below.
- If one side has at least double the other's strength, it wins and loses half the loser's strength, rounded down. The other side is destroyed.
- Otherwise each side loses half the other's strength, rounded down and at least 1. The side with more left holds the field, and the other falls back. A tie goes to the side that was there first. One die adds luck: on a 1 the stronger side loses one more point, and on a 6 the weaker side does.

**The guard at night.** Open in `GameDesign.md` 7.2, and a tuning value here (`GUARD_RULE`) so that both candidates can be played. Under *inside the walls*, a guard that refuses battle at its own settlement is taken inside: it does not stand in the way, it is lost with the settlement or when a home is plundered, and before that it may sally without its dug-in point or leave. Under *withdraw*, it leaves whole for the region's nearest other settlement, and is taken inside only where there is none. The paper sitting plays both; G1 scripts the same night under both.

**A siege** runs while an attacker is at a settlement and no guard stands in the way. Its clock restarts if relief drives the attacker off or the attacker leaves.

| Settlement | Clock |
|---|---|
| Outposts: Farpoint, Vesper Cut, Brask, Ashfall, the raiders' base | 24 hours |
| Developed settlements: Vesper Works, Pale Harbor, Tuve | 72 hours |
| Halla | It cannot fall. After 7 days of siege it is plundered, and the clock restarts. |

When the clock runs out:

- **Raiders sack.** They load half of what the region's store holds above its reserve, as cargo that has to be carried away and can be raided in the approach as they leave. The settlement's share of the region's output stops for 7 days. Then they go.
- **An empire captures.** The settlement keeps its site and half of what was built. No empire attacks in the MVP.
- A garrison inside is lost with the settlement.

A settlement that is captured or scuttled always sends its last transmission: what it saw, which answer applied, and what was saved. A siege that nothing can reach in time is one entry on the desk, not a countdown repeated at every visit.

**The response budget.** Every settlement shows the shortest warning a dark approach could give (the table of section 14), its clock, and how long help needs, counting the report's flight to the seat and the order's flight back. The desk and the regions screen reduce them to one line.

---

## 16. Opponents and the raid plans

- **Raiders** have a base. It lies within 1 AU of Vesper Works and outside its low-burn reach, at a place the raid plan fixes; it has a guard of 2 to 4 and an outpost's clock. Raids leave from it. A raider reads the view of its base and nothing else: it has a sensor of Pale Harbor's class, and it sees what that sees, as old as the light. When outnumbered beyond its accepted odds it refuses battle, by the same rule as anyone (D19, D39).
- **Finding the base.** Three ways: a Shadow report on a raider that was seen leaving it, because where a track began says whose it is; the Home array pointed at Vesper for a day; or a tip from the trader. Once found it is a target for a strike. When it falls, raids stop for the rest of the run, and the first aim is met.
- **The Lantern Line** calls at Vesper Works and at Halla every few days. It sells propellant for materials (response 5, "buy"), by its own freighter, and from time to time offers an opportunity: a tip about a contact, or about the base. Offers travel at light speed, like any other deed. It cannot be attacked.
- **The Meridian Compact** holds two of Oro's moons. Its ships move between them at low burn and are seen by the Home array. It never attacks in the MVP. Its strength is reported as 4 to 6.

**The raid-plan file** is plain text, one line per raid, kept outside the repository and passed with `--raid-plan <path>`. It starts with a seed line and a line that places the base. Each raid line gives the start time, the strength, the target, a behaviour (`burn`, `low`, `coast` or `convoy`), the thrust and the accepted odds.

**Three plans, and a generator.** The design partner writes three plans before stage 5 and no player opens one until its debrief. Two are ordinary. The third is written to break the rules, and contains at least: a probe that reads a standing answer followed by a strike inside the delay; a contact held near a settlement for three days without arriving; an arrival at double strength timed for just after the ruler's last evening visit; and a feint at one settlement with the real force at another. A seeded generator in `Session` produces further fortnights from the same vocabulary, for G1's thousand runs and so that no single author's sense of drama sets the pace.

---

## 17. The gates

The reasoning behind each gate is in [Reviews/2026-12-04/MvpValidationPlan.md](Reviews/2026-12-04/MvpValidationPlan.md). The thresholds are judgement, not measurement; the owner changes any he disagrees with before the gate is played and not after.

**What is logged**, from S4.9 onward, in the run folder:

- `Visits.csv`: start, end, length, entries shown, actions taken; expected reports that landed since the last visit; whether the expected list was opened with nothing to decide; "did you want this visit?" and "do you want the next one?", asked at every visit. A visit begins when the window gains focus, or a file of choices arrives, after 5 minutes away.
- `Choices.csv`: every response, chosen or applied; whether it began from a report or from the player; whether it was decided in person or by doctrine; the window from sighting to act-by; whether an order could have arrived in time, and whether it could have with the delay off; the thrust chosen and the alternatives; whether the standing answer was the governor's default.
- `Events.log`: the true course of events. `Beliefs.log`: what the seat believed when each event was received.
- Per pool, per day: the lowest reserve reached. Per day: doctrine changes and operations started. For any run at a delay scale other than 100: the time from each order at home to its confirmation.

| Gate | Pass | Change course |
|---|---|---|
| **G0** Paper | Of about twelve decisions at least four felt like real choices; every situation had two responses seriously weighed; the ruler asks for another sitting. The sitting with operations earns a clearer "yes" to wanting the next visit than the one without. The attacker is unsure of the outcome of at least two strikes before launching them. In the first week, six visits in ten hold a decision the player cared about, and after ten minutes the player can say what they are waiting for and when they will know. On the attacker's bill and prize (P0.2), at least one target repays its capture inside about six weeks, and raiding stores at range does not pay. | Fewer than three real choices: rework the catalogue and repeat for an evening; after three flat rounds the catalogue model itself is reopened. Operations make no difference: they come out of the first playable (D40). Every strike can be written down in advance: repair section 15 again before S4.2. No target pays the attacker: a protection comes out. |
| **G1** Console, compressed | Across a thousand generated fortnights no response is best in under 10% or over 70% of its situation's occurrences. The owner and two others each play a compressed fortnight in under an hour, can say why each outcome happened, and two ask for another. The same fortnights at delay scales 100, 500 and 0, under one fixed policy: the decisions that differ are counted. One scripted night for a ruler who visits four times a day, one who checks every half hour and one who never leaves, under each guard rule: what was lost for good differs by under a tenth of a week's output. | A dominated response: change the catalogue before more tests are written. Players cannot say why: fix the report before any screen. At the Pale, fewer than one decision in five differs between scale 100 and 0: the delay is decoration there, and "layout or thrust" (`GameDesign.md` 3.2) is decided on the scale-500 run. Presence still pays under both guard rules: try slow battles on paper. |
| **G2** Text, real time | Two of three outside players visit twice a day on five days of seven without being asked. Each can retell one outcome they put down to their own standing answer. At least one action in five is started by the player. At least one expected report lands per visit, on average. No single thrust is used in more than four moves of five. After the five days away, what was lost feels earned and the catch-up is read in under ten minutes. | By day 4, under one visit a day and "nothing to do": screen work stops until the loop has something to want. Fewer than one action in five self-started: it is an inbox. Under one expected report per visit: tune the supply of events, not the interface. The scale-500 arm is preferred and home confirmation times are tolerable to someone who is not the owner: thrust and spacing are reopened. |
| **G3** Engine, tablet | All three readers can say how old a report is, where the contact could be now, and when they would know an order worked. Of the Farpoint example (3.5), two of three answer "can you still do anything, by when, and when will you know?". The owner follows the Pale for three days on lists alone. | The two clocks are misread: one "you hear at" clock. The Pale cannot be followed: stage 8 moves forward. |
| **G4** Two seats | Each player acts on something only the other told them, and neither sets an alarm. | The more active player simply wins: what a siege allows is reworked before any server. |

**The debrief** after G2 opens the raid plans, reads `Events.log` beside `Beliefs.log`, and answers, with the logs as the evidence:

1. Which decisions felt like real choices, and which were obvious?
2. When a standing answer fired, did the outcome feel like yours? For each one: would you have chosen or ordered differently in person?
3. Was there a moment of helplessness, and was it drama or annoyance?
4. Did the Pale feel different from Vesper, and Vesper from Home?
5. What did a report fail to tell you that you needed?
6. Which responses did you never choose, and what did you want to do that the catalogue did not allow?
7. What were you trying to achieve this week?
8. Which losses would being awake have prevented?
9. After the first loss: what was the first thing you tried to do?

The findings go into `GameDesign.md`: section 9 for the risks, the open questions for what changes, and the tuning table for any value that has earned a place. The act-by rule (3.11) is confirmed or replaced.

---

## 18. ADRs this plan writes

| ADR | Decision | Task |
|---|---|---|
| ADR-001 | Projects, edges and namespaces | S1.2 |
| ADR-002 | Units, time, the flat world, rigid groups and their frames | S2.2 |
| ADR-003 | Reproducibility within one build; integer state; no cross-platform determinism | S2.4 |
| ADR-004 | The save format | S2.7 |
| ADR-005 | The three tiers of knowledge and their check; the measured cost of sensing | S3.3, S3.8 |
| ADR-006 | Window and presentation | R.1 |
| ADR-007 | Text through DirectWrite and a glyph atlas | R.3 |

The numbers are given in the order the tasks are expected to land. If they land in another order, the ADRs are numbered in the order they land.

## 19. Risks to the plan

- **The console may not hold the owner.** A text prompt is less of a reward than a window. The drawing track exists for that reason, and nothing drawn is stopped on text evidence alone.
- **The additions outweigh the cuts.** The review's estimate, one reviewer's and not a measurement, is that this plan is somewhat larger than the one it replaces. What it buys is where the first answer falls: the loop is played on paper at once, and from code at the end of stage 4, before any screen exists.
- **The paper sitting can be flat for reasons the code would not share,** and the reverse. Its job is to find rules that conflict and responses nobody would choose, which it does cheaply.
- **The sensing cost** rests on an estimate. It is measured in S3.8, early, with the remedy named.
- **The interface is still the largest piece of the drawn build.** Four list screens on a kit with a wrapping list are less than seven screens and a free-zoom map, and still more than the simulation.
- **Touch on the tablet** is tested from R.1 onward, not at the end.
- **The act-by rule** is a design default made to unblock the build (3.11). If the playtest shows it is wrong, it changes the feel of doctrine more than any other single value.
- **Two rules are open** and built both ways: the guard at night, and the form of a conditional answer. Each is a tuning value until its gate has settled it.

## 20. Points to raise against `AGENTS.md`

None is a deviation yet. The first two need the owner's word before S1.2.

1. **R7 and headers with no primary type.** `WindowsHeaders.h` owns a family of macros, and `Tuning.h` holds constants. Neither has a type to be named after. The proposal is to name such a header for what it holds and to add the rule to R7, rather than inventing a type to satisfy it.
2. **`HeaderFilterRegex` matches only `*Tests` folders today.** Every new project folder has to be added to it, as the pull-request template already asks, or that project's headers go unchecked. S1.2 adds `Simulation`, `Session` and `VectorZeroConsole`; R.1 adds `Engine` and `VectorZero`.
3. **`AGENTS.md` still says that no design document exists and that the tree is empty.** `Design/GameDesign.md` is the design authority it says is missing.
4. **A console executable is not "a Direct3D 12 game".** It is a development and test tool that happens to be built by the solution; it links nothing but the standard library and ships to nobody. If the owner would rather it lived under `Tools/`, S1.2 is where to say so.

## 21. Where the old task numbers went

| Old task (plan of 3 December) | Now |
|---|---|
| S0.1 | S1.1 |
| S0.2 | S1.2 (`Simulation`, `Session`, the console) and R.1 (`Engine`, `VectorZero`) |
| S0.3, S0.4 | S1.3, S1.4 |
| S0.5 | S1.2 (`Simulation` projects) and R.1 (the window) |
| S0.6 | S1.5 |
| S1.1 to S1.7 | S2.1 to S2.7 |
| S2.1, S2.2 | R.2, R.3 |
| S2.3, S2.4 | R.4, R.5, without pinch and with a paged list |
| S2.5 | R.6 (precision and three framings) and S8.2 (free zoom) |
| S3.1, S3.2 | S3.1, S3.2 |
| S3.3 | S3.5 |
| S3.4 | S3.3 (views by place) and S3.4 (tracks) |
| S3.5 | S3.6 |
| S3.6 | S8.1 |
| S3.7 | S3.7 |
| S4.1 to S4.5 | S4.1 to S4.5 |
| S4.6 | S4.6, as operations |
| S4.7 | S4.7 (models), S4.8 (console), S6.1 to S6.4 (screens), S8.3 (timeline) |
| S4.8 | S4.10 |
| S5.1, S5.2, S5.3 | S5.1, S5.2, S5.3 |
| S5.4, S5.5 | S4.9 |
| S5.6 | S6.5 |
| S6.1 | S5.5 |
| S6.2 | S5.6, S5.7 |
| S6.3, S6.4 | The debrief of section 17, and P0.5 for the paper findings |
| New | P0.1 to P0.5; S3.8; S5.4; S6.6; S7.1, S7.2 |
