# ADR-019 — Restoring a run with a base, and filling the run's logs

Status: accepted for its first part, 5 December 2026. Task: MvpPlan S4.9b.

## Context

S4.9 left two gaps, which the owner made S4.9b on 5 December 2026:

1. A hosted run always has a raiders' base: a group of one body that Arden does not have (section 14, ADR-014). The universe's save did not hold it, so `Universe::Load` refused every hosted run, and `Run.sav` could never be restored (ADR-016).
2. `Choices.csv`, `Events.log` and `Beliefs.log` are not filled from a real run, so "the four files agree" holds only on records built by hand (ADR-014).

The second part touches the event handlers of `World`, `Universe` and `Governor`, which S4.11's doctrine and track-loss work is changing at the same time. On the conductor's word it waits until that work has landed. This ADR records the first part now and gains the second when it is built.

## Decision: the save carries the lone groups

- **Universe format 7** opens the world's section with the groups added to the build's Arden. Each is a name and an orbit, and its one body is at its centre. A loader adds them in order, before anything that names a body, so indices match the run that saved them. ADR-006 gives the layout.
- **Two counters, two names.** The run file's frame had been numbered "version 7" as well, and began `VZSV` like the universe's save. It is now **run-file frame 1** and begins `VZRF`. In code the two are `UNIVERSE_FORMAT` and `RUN_FILE_FRAME`. A bare universe's save and a run file are each refused by the other's loader at their first four bytes. No save existed outside the repository, so nothing is lost by renumbering.
- **`HostedRun::Restore`** now succeeds for a hosted run. Main.cpp's `load` restores `Run.sav` at start, as ADR-016 wired it.

How it is held: `HostedRunTests::AHostedRunWithABaseIsRestoredToTheSameState`. A run with a base is saved at 30 hours, restored and caught up to three days. It must save the same bytes as one that ran straight there. A save cut in half must be refused, and the run in play goes on. `RunFileTests` holds the new frame's first eight bytes, and refuses another frame and a bare universe's save.

## What it costs

- The world's section grows by eight bytes for a run without a base, and by about 40 more for each lone group.
- A save of universe format 6 is refused: as ever, a new format starts a new run.

## What it forecloses

- Lone groups whose body is anywhere but at the group's centre, or a group of more than one body added after the build's Arden. Either would need the bodies saved too.
- A run file that could be mistaken for a universe's save.

## Not done yet (S4.9b's second part)

Filling `Choices.csv`, `Events.log` and `Beliefs.log` from a real run, with message ids, so that `Disagreements` can be run on a generated run.
