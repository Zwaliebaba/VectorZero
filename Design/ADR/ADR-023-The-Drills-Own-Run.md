# ADR-023 — The drill's own run, kept apart from the real run

Status: accepted, 5 December 2026. Task: MvpPlan S4.18. Design: `Interface.md` 11 and 13.6, D58.

## Context

The drill of `Interface.md` 11 plays the one-raid scenario of `HOSTED_RUN_SEED` on the real screens, with the clock paused while a step is explained and jumping ahead between steps. Its promise to the player is "Nothing you do here carries into your run", and 11.1 makes that a rule: the drill's run is held in memory, never written to `Run.sav` or the logs, never counted, and the real run is untouched while it runs. The test of S4.18 holds it to that byte for byte.

Three things make this harder than it looks. The client reaches the run only through `RunHost` (ADR-001: GameApp never references GameLogic), and the real host's hooks write the run folder. The drill's jumps are the client asking the server to catch up, and a catch-up of the wrong run would advance the real one by days. And the steps' checks have to be tested against a real `HostedRun`, which only GameLogicTests may build, while the drill is client code.

## Decision

**A second `HostedRun`, begun through the host.** `RunHost` gains `beginDrill`. The executable (`VectorZero/Main.cpp`) implements it by building a fresh `HostedRun`, `Begin(LIGHT_DELAY_SCALE_HUNDREDTHS, HOSTED_RUN_SEED, Raids::OneRaid)`, held by the executable beside the real one and replaced the next time a drill begins. It fills a `RunHost` of the drill run's own: `catchUp`, `seat` and `orders`, each bound to the drill run. That host has no `save`, `load`, `newRun`, `revealTruth` or `beginDrill`, and `GameApp::DrillHostOf` clears those five whatever it is given, so no screen reached through it can write the run folder, start a run or nest a drill. Nothing of the drill passes through the real run's host, so the real run is neither caught up nor read while the drill runs.

**The steps are data, and the checks read the drill run's view.** `CommonLogic::Drill` holds the nine steps of 11.2 as a table (`DRILL_STEPS`): what the player does to move on (`DrillAct`), what the clock waits for after it (`DrillWait`) and the longest it waits. Every check is a predicate on the drill run's `PlaceView` and the orders sent since the step was shown, plus three screen events the client reports (`DrillEvents`: Next, a card opened, the visit ended). An answer counts only with a premise (D41). The model sits in CommonLogic rather than in `GameApp::Drill` as 13.6 names it, so that GameLogicTests can play it headless against the real one-raid run; it knows no screen, and the client's `GameApp::DrillSession` holds it with the host, its coach-mark texts and the band.

**The clock jumps a minute at a time.** Between steps the drill catches its run up in steps of `DRILL_CLOCK_STEP` (one minute) until the wait holds, and stops at the first whole minute at which it does. So the clock shows a time the player could have seen, and a figure on screen is the model's at that minute (D49). The one-raid run stops at Mon 07:18, 07:55, Wed 12:07 and 15:39, where 11.2 quotes 07:20, 07:56, 12:06 and 15:38. Those are figures quoted from an earlier measurement, and 11.2 says the texts are filled from the model.

**A wait that does not come is passed over.** Each wait has a cap: a day for the raid to be heard and the answer to be confirmed, five days for the siege and for the end of the raid. A step whose event has not come by then is recorded as passed over and the drill goes on to the next. The coach mark after a passed-over siege says "This time the raiders turned away, so there is no siege to read." No step depends on one answer being chosen (11.2).

**What the client still owes the rule.** The drill session is a model the screens call; it is not yet wired into `Client` (the coach marks wait for the Briefing of S4.14). When it is, the wiring must do three things this ADR depends on. First, the real run's clock anchor is paused while the drill runs and resumes when it ends (11.1), and no save of the real run is made on the drill's account. Second, the drill's visit is written to `Visits.csv` as a drill visit that does not count (11.1); that needs a column the file does not have yet. Third, the offer at the first launch (a launch with no saved run) is shown until begun or skipped, and "⋯ › Run the drill again" is always there; the choice is not persisted.

## What this forecloses

- **The drill is always the one-raid run of `HOSTED_RUN_SEED`.** A drill on another scenario is a second scenario and a second table of steps, not a parameter.
- **Two runs in memory while the drill runs.** The cost is a second `HostedRun`, held until the next drill replaces it. Nothing shares state between the two.
- **The drill cannot be saved or resumed.** Leaving the game mid-drill loses it; the next drill starts from step 1.
- **A drill jump is a catch-up of a minute at a time.** The longest wait, five days, is at most 7,200 catch-ups of the drill run, each of a minute's events. A coarser step would make the stops land later than the moment they explain.
- **The checks read only the view and the orders.** A step whose check needs the truth of the drill run, rather than what the seat has heard, cannot be written without widening the drill host, which this ADR does not do.
