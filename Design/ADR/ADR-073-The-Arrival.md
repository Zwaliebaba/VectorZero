# ADR-073 — The arrival: a new run's first launch, before the run begins

Status: **draft, 15 December 2026, for the leader's review.** It records C-19 (`Design/3DPlan.md`, sections 5 and 8), built from D298 as D309 amends D288. It was written and tested on Linux, where there is no Direct3D, and compiled by CI. Nothing in it has run on a GPU or on the tablet: its cost there is ADR-072's to measure, and no figure below is a frame time.

## Context

D298 opens a new run on an arrival: the player's small ship closes on the dark station, docks at Command, and the player brings the station up with one control. The run begins at that moment. D309 moves the story's premise there, on every device, and out of the first hint. Section 5 of the plan holds the arrival to four conditions:
- **It changes no rule.** Nothing of it is saved, logged or sent. The run's first save stays byte for byte what it was.
- **`Tools/G0Report` reads the first sitting as before**, and the arrival is not play time.
- **D193 throughout:** the ship's own hull from the baked table, true scale, a plausible approach, no beams in vacuum, and a dark station lit only by reflected sunlight at 18 W/m².
- **D306 and ADR-072:** it animates, so it draws at the display's pace while it runs, and stops when it rests.

Until now a new run began when the client was made: `WallClock` anchored sim time's start at that moment, the server was caught up to the client's clock every pass of the loop, the first visit began when the window had focus, and the save policy's interval ran from launch.

## Decision

**A screen of its own, and a course with no drawing in it.** `GameApp/Arrival.*` is the course in time and space: its phases (black, the approach, docked, the climb, done), the ship's distance and turn, the light's climb, the camera's pose, and the camera's arithmetic, `ArrivalCamera`, which lays the sky on it (D307) and finds Cradle's horizon. It reads no clock; every call is told the time. `GameApp/ArrivalScreen.*` draws it and reads its input. Neither holds a run or an order: the station's shape is D94's start, which `ArrivalBase` builds from the rules both halves share, CommonLogic's `START_COMMAND_LEVEL`, `START_MINE_LEVEL`, `START_ICE_WORKS_LEVEL` and `CommandSites`, at the body the seat is docked at. The station places each module by its family whichever site it stands on (D303), so nothing of the server's site layout is copied. Nothing in them can reach the save, the logs or the wire. `BaseScreen` is not touched beyond moving the station's light, its rest turn and its materials into `BaseStation.h`, which both screens now share.

**When the run begins.** `Client::Run` opens the arrival when no saved run was restored and there is a server to run beside (`OpensOnArrival`); a restored run begins at launch as before and opens on the lit station. Until the station is brought up:
- the server is not stepped at all: the run is as `newRun` made it, and the arrival reads nothing of it but the seat's place. (A first build caught it up to its first millisecond, where the seat hears its outpost's first report, to draw that report's station; the leader preferred the shared rules, which make "the arrival is the client's alone" literal.)
- no visit is tracked: neither focus nor input reaches `VisitTracker`;
- there is no save policy, so nothing is saved, at an interval or on exit. A player who closes the game during the arrival comes back to it.

When a frame reports `begun`, `Client::BeginRun` anchors sim time's start at that wall moment by `RunStartsAt`, the rule `WallClock()` itself now anchors by; it starts the save policy's interval from then; and it begins the first visit if the window has the player. A run a developer begins from the developer page opens on its arrival as well (D315): the arrival is made afresh, the run is no longer begun, the save policy is dropped until the station is brought up, and the developer page closes. `BeginRun` then anchors it by `RunStartsAt`, which is the developer's anchor at the later moment, and the developer's marks are kept. A developer who quits during that arrival comes back to the run the folder held before, since nothing of the new run was saved.

**Why the first save is the same bytes.** The run file is the universe's save, the anchor and the marks (ADR-006). The marks are untouched. The anchor is `RunStartsAt` of the moment the run begins, as a launch without the arrival anchored at launch. The universe receives no call between `newRun` and the press, so from the press on it is driven exactly as a run begun then without the arrival, by the same calls from the same state: whatever it fires or draws from its generator, it fires and draws the same. `ArrivalSaveTests.TheRunsFirstSaveAfterTheArrivalIsTheSaveWithoutItByteForByte` drives the arrival whole, frame by frame with a look round, beside a stand-in for the server that fires events at fixed moments and saves what it fired and where it stands, asserts that the stand-in received no call before the press, and compares the `RunFile` bytes a minute in with those of a run begun at the same moment without the arrival; it also shows they differ had the clock run from launch. `OnlyANewRunOpensOnTheArrival` holds that a launch that restores a run opens on the lit station, and `TheArrivalsStationIsD94sStartFromTheSharedRules` that the arrival's station is the one the base fixture's start plans. `ANewClockAnchorsTheRunAsTheArrivalDoes` holds that `WallClock()` and `RunStartsAt` are one rule. `Client` itself is not unit-tested: it needs a window. Its gate is the few lines above, read in review.

**G0's reading.** `Visits.csv` is written from `VisitTracker`, which the arrival never reaches, so the first visit's row starts at the moment the station is brought up, at run time `+0d 00:00:00`, 19:00 on day 1, and its length counts from there: the arrival is in no row. `Milestones.csv`, `Choices.csv` and `Orders.csv` are the server's, written at a save, of a run that has not begun during the arrival. `Tools/G0Report` reads the same columns as before, unchanged, and its test passes on its fixture unchanged.

**The course.** Black for 1.2 s; the stars, the limb and the premise come up over 2.5 s while the approach begins; the approach takes 20 s, so the whole is about twenty seconds, as section 5 asks. The ship's centre starts 2 km out along the lock's face and is braked by its main engine at a constant 10 m/s², from 200 m/s to rest at the lock (`ShipOutMeters`): what a small ship's engine gives, about 1 g. It therefore comes in tail first, belly away from the spire, and its thrusters turn it over the last 6 s to its pose at the lock: nose up the spire, belly to the lock, its centre 2.4 m out from the lock's face at (0, 15, 36) of Command's core, as `Tools/StationModels/README.md` section 4 and `Render.py` place it. Its exhaust is not drawn: there is nothing in vacuum for it to light. At the lock the camera draws back to the whole station over 2.5 s, and the one control stands at the foot: **Bring the station up**. Brought up, the light climbs from Command's lock both ways, to the keel and the head of the spire, over 2.6 s; the works on the ice come on at 2.8 s and the free collars show their dashed outlines at 3.3 s; at 4.4 s the light is up. A dip through black of 0.35 s each way hands over to the base screen, whose first hint follows.

**The ship and the camera.** The ship is the baked table's `SeatShip`, 30 m, the seat's own (D302, section 4), its running lights lit. As it comes in, the camera stands 190 m behind it, 40 m above and 22 m to its right, looking 12 degrees down over a field of 36 degrees: the station near the top third, the ship below it, Cradle's limb across the foot. Drawn back, the field is 24 degrees, the station's middle in the view's, the limb a sixth of its foot, and the station is turned to the base screen's rest (`STATION_REST_RADIANS`), so the handoff is to the same station seen the same way round. Both are the station's true size: at 2 km the station of D94's start, 130 m tall, is some 4 degrees, a small dark shape that hides stars.

**The light.** The star stands 20 degrees above the level, ahead and to the left of the ship coming in (`ARRIVAL_SUN_TOWARD`), so the station is lit from behind: a dark shape against the stars, its edges lit. While it is dark its only light is reflected sunlight: the star's, `STATION_STAR_COLOR`, the light the ice is drawn in, so hull and ice are seen at one exposure of the same 18 W/m², and the star's light off the ice below, about 0.06 of it on a wall (ADR-072's amendment of this date); no lamp and no ambient. The ice is lit from its own normal (ADR-041's amendment of this date): turned from the star the limb dims to a sharp terminator and a degree of black night at the horizon. Brought up, its lamps come on with the climb and the ambient rises with it to the base screen's. The sky's stars are dimmed by what of the view is lit (D193, ADR-052).

**Hollin is full, and behind the player.** At the run's start Cradle is in conjunction on Hollin's sunward side (`MOONS_START_PHASE_DEGREES`), so Hollin stands opposite the star: a full disc 4.5 degrees across, never the crescent section 5 names, and behind a camera that looks toward the star. It is drawn where it truly is, and the free look finds it.

**The free look.** A drag anywhere but on a control turns the camera: across the whole frame half a turn about the vertical, down its height a quarter, and no more than 0.6 rad up or down. It turns the camera and not the world, so the sky, Hollin, the limb and the light on the station go round together. Let go, it holds for 3 s and eases back, by the station's own `StationTurn`. The ship flies on whatever the player does.

**Skipping.** "Skip", a visible control at the top right from the first frame, so that a tablet with no keyboard can skip, and Escape, go straight from the black or the approach to the ship at the lock with the camera drawn back, and from the climb to its end. Enter presses the control. The application's smoke test, which launches from an empty run folder, now presses Escape, Enter and Escape before its own keys, so that it reaches the base screen.

**Frames (D306, ADR-072).** While anything moves, the black, the approach, the draw back, the climb and the dip, the arrival asks for the next frame at `STATION_FRAME_MILLISECONDS`, the display's pace. At rest at the lock it asks for none, except while the free look holds or eases back.

**The premise.** It stands in the arrival, low in the frame above the limb, from the moment the stars come up until the camera draws back. Once it has stood for its reading time, 8 s for its 29 words, a look round fades it aside in proportion, whole at 0.35 rad, so that it hides nothing the player turns to find, Hollin on a phone among them; it comes back as the view eases home (`ALookRoundMovesThePremiseAsideOnceItHasBeenRead`). The first hint holds the build alone on every device: C-16's interim line on tablet and desktop and its phone special case are gone (ADR-042, ADR-047).

## What it forecloses

- **A saved flag for the arrival.** Whether to show it is read from whether a saved run was restored, so a run saved once never shows it again, and a new run always does.
- **Play before the station is up.** Nothing of the run moves during the arrival, so no event can fall into it.
- **A ship flown by hand.** The course is a function of time; the player only looks.

## Not done here

- **Its cost on the tablet,** measured as ADR-072's other frames are, on the base screen's `--frame-log` line, which the arrival also writes.
- **A new base elsewhere coming up without a switch** (section 5's last line): C-20's.
- **Sound.**

**Hollin, decided.** The leader kept true geometry under D193, over the plan's "crescent", and corrects section 5 of `3DPlan.md`.

## Amends

- ADR-042's paragraph on the premise on the first hint, and ADR-047's "The phone's room": the premise is told in the arrival, on every device.
- ADR-050's first visit: a new run's first launch opens on the arrival, and the system screen's first visit follows it.
- D315's amendment of this ADR: the developer page's new run opens on the arrival, where it went on at once.
