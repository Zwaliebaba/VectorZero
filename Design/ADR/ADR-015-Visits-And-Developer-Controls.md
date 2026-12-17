# ADR-015 — The run folder, visits and the developer controls

Status: accepted, 5 December 2026, with the owner's answers of that day (below). Task: MvpPlan S4.9, the client's half.

## Context

MvpPlan 3.7 and 3.8 give the client four things to do: find the run folder, tell when the player is visiting, ask two questions at the end of each visit, and offer developer controls behind `--dev`. Section 15 says what the logs hold. The plan is silent on several points that code has to settle. The client may not read the truth (MvpPlan 3.5, ADR-001), which rules out one of the controls 3.8 lists. The log formats and the seeded raid generator are being built separately, so this half must meet them at seams.

## Decision

**The command line** (`GameApp::ParseLaunchOptions`, a pure function).

- It knows `--run <folder>` and `--dev`. Without `--run`, the folder is `%LOCALAPPDATA%\VectorZero\Run`, read from the environment variable.
- Anything else is refused with a message box before the window opens. That includes a repeated `--run`, a `--run` with no folder, and an unknown argument. A mistyped `--dev` should not pass unnoticed.
- `--raid-plan <path>` (section 14) is not known yet. Its owner adds it here.
- The client creates the run folder if it is missing, and refuses to start if it cannot.

**The wall-clock seam** (`ClockAnchor` and `WallClock`).

- Wall time is read from the system clock, in milliseconds since the Unix epoch. It is not read from the steady clock as in stage 2, because an anchor that is saved has to mean the same thing after a restart.
- The anchor is a wall time, the sim time it stands for, and a whole-number speed. Changing the speed or jumping ahead moves the anchor without a break in sim time.
- A wall time earlier than the anchor reads as the anchor's own sim time. So a system clock that is set back cannot take sim time back past the anchor. It can still take sim time back to the anchor; that limit is not enforced.
- `ClockAnchor::Serialize` saves the speed beside the wall time and the sim time. That adds a field to ADR-006's "clock anchor".
- `RunMarks` holds whether the run counts and its delay scale, and is saved too. Without it, a restart would forget that the run stopped counting.
- `Run.sav` does not yet write the anchor or the marks; whoever wires it calls both `Serialize` methods. *Done since: ADR-016, `RunHost::save`.*

**Visits** (`VisitTracker`, which reads no clock, is fed `Attend`, `Leave`, `Activity`, `Tick` and `Close`, and is tested in `GameAppTests`).

- The window has the player's attention while it has the keyboard focus and is not minimised. `NeuronClient::Window` now reports focus from `WM_SETFOCUS` and `WM_KILLFOCUS`. Activity is any input event the window passes on.
- A visit begins when attention returns after `VISIT_AWAY_MINUTES` away. "Away" starts when focus is lost, and also when a visit ends by idling.
- Losing focus does not end a visit straight away. If focus comes back within `VISIT_AWAY_MINUTES` the visit goes on, because that return is not a new visit. Otherwise the visit ends at the moment focus was lost. This is how the rule "begins after 5 minutes away, ends when it loses focus" can hold for both clauses at once, without asking the two questions after every glance away.
- A visit ends by idling after `VISIT_IDLE_MINUTES` without input, and its end is its last input. The next input begins a new visit, even though focus never left.
- Closing the client ends the visit in progress at the moment of closing. A visit that had lost focus and not come back ends at the moment focus was lost.
- Both thresholds are 5 minutes and live in `CommonLogic/Tuning.h`, with the playtest values.

**The two questions** (`VisitQuestionsScreen`).

- They are shown in place of every other screen while the tracker is asking.
- A visit that ends by losing focus cannot ask while it is ending, because the window is not in front. Its questions are shown when the player next looks.
- Each question is one tap, Yes or No. "Not now" closes the questions with whatever has been answered.
- If another visit ends before the questions are closed, the earlier visit's record is completed with no answers.

**The developer controls** (`DevControls` for the rules, `DevScreen` for the page, opened with the 9 key under `--dev`).

- **Speed:** ×1, ×60 or ×3600.
- **Jump ahead:** one hour or one day.
- **A new run:** at a delay scale of 100, 500 or 0, optionally with a raid seed. The seed is stepped with buttons, because there is no text entry anywhere.
- **What using them does:** using any control clears `RunMarks::counting`, and nothing sets it again. A run started from the controls never counts.
- **The delay scale belongs to a run.** `Universe` takes the scale when it is built, so the scale is chosen when a new run starts. It cannot be changed in a run that is under way.
- **Comparison arm:** a run is one when its scale is not `REAL_DELAY_SCALE_HUNDREDTHS` (100). That constant is a definition, separate from the scale in `Tuning.h`, which a playtest may change.

**The seams.**

- **Starting a run.** `Client::SetRunHost` takes the function that starts a run in the server from a `NewRunRequest`, which carries a delay scale and an optional raid seed. The client resets its own anchor and marks only if the server reports that it started the run. `NewRunRequest::raidSeed` is what the seeded raid generator receives. In this build `VectorZero.exe` runs no server, so no host is set, and the page says so.
- **The visit log.** `Client::SetVisitLog` takes the function that receives each completed `Visit` with the run's `RunMarks` at that moment. The log that writes `Visits.csv` sits behind it. This half writes no file format.

**The reveal of the truth is the server's.** MvpPlan 3.8 lists one, but the client half cannot see the truth. That is the plan's own rule (3.5), and `Build/CheckProjectFiles.py` enforces it. So a `--dev` build asks the server, through the run host, to write the truth at the current moment into the run folder, beside `Events.log`. The client draws none of it. Using it marks the run as not counting. The owner chose this reading (below); ADR-016 builds it.

## The owner's answers of 5 December 2026

- **Visit questions.** They keep being asked on return, as built: a visit that ended while the window was not in front asks when the player next looks. The desk also gets an **"End visit"** button, which ends the visit at once and asks its two questions at once.
- **Idle.** No input for `VISIT_IDLE_MINUTES` (5) counts as idle, as built.
- **The reveal of the truth.** Under `--dev`, the client asks the server, through the run host, to write the true state at that moment into the run folder beside `Events.log`. The client draws nothing, and the run no longer counts. The writer is server code, in `GameLogic` or `NeuronServer`, never in `GameApp`.
- **The developer page on the desk.** The page gets a place on the desk, so that it can be opened by touch as well as with the 9 key.

- **The readings above, as a set.** They are confirmed and decided: the first visit begins on the first focus; losing focus ends a visit only after `VISIT_AWAY_MINUTES` away; an idle visit ends at its last input; closing the client ends the visit; questions superseded by a later visit are recorded unanswered; "Not now" keeps whatever was answered; the delay scale is fixed when the run starts; a run started from the developer controls never counts; jump ahead is 1 hour or 1 day.

ADR-016 records how the screens and the one-process server carry these out.

## What it forecloses

- A visit started by input alone while the window never lost focus, except after an idle end.
- Asking the two questions before the window loses focus, except by the desk's "End visit" button (the owner's answer above).
- A delay scale changed during a run.
- A reveal of the truth drawn by the client, or written by client code.

## Amended by SA.9

SA.9 retired the Ruler's Desk (D117), on 8 December 2026. The developer page's new run is a new first week (D138): `NewRunRequest` carries the delay scale alone, and the raid seed, its toggle and its buttons are gone with the runs they chose. The page no longer opens the base view over its fixture. The speed, the jump ahead, the delay scale and the reveal of the truth are as above.
