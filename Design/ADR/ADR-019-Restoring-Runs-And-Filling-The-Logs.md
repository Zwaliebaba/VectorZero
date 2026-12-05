# ADR-019 — Restoring a run with a base, and filling the run's logs

Status: accepted, 5 December 2026: the first part with PR #13, the second after S4.11's doctrine work landed. Task: MvpPlan S4.9b.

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

## Decision: the server records the three logs from inside its events

**`GameLogic::RunRecorder`** fills `Events.log`, `Choices.csv` and `Beliefs.log` from a real run. It is not part of the run's state. The world holds a pointer to it, which is not saved: a loaded universe has none until it is given one, and a run with a recorder saves the same bytes as one without (tested).

The client never sees any of this (ADR-001). The universe, the world and the governors feed the recorder at five hooks:

| Hook | What it records |
|---|---|
| `Universe::AdvanceTo`, round each fired event | The event, if it sent a message, or if it is an arrival, a fall, a scuttle, a convoy leaving or arriving, an operation's step, a build finished or a store run dry. It becomes a line of `Events.log` with the ids of the messages it sent. |
| `World::Send` | Inside an event, the message joins that event's ids. Outside any event, as an order the seat sends is, it is a line of its own (`order-sent`). |
| `World::Deliver`, to a seat | A line of `Beliefs.log`: the message's id and what it carried, in words. |
| `Governor::Decide`, by doctrine | A row of `Choices.csv`, held until the seat believes the report of it. |
| `HostedRun::Submit` | A row for each answer, standing answer and operation the seat sends in person. |

How each log is filled:

- **Events.log.** Events are numbered by the recorder in the order they fire, so ids rise and times never fall, as `Disagreements` asks. A sensor's sweep that sent nothing, and a delivery that passed nothing on, are left out. A fortnight fires about 600,000 events, and almost all of them are sweeps. An event's where and detail are worked out just after it fired: the body, and the force, settlement or convoy by its index.
- **Beliefs.log.** A line for every message that reaches the seat, sent since the recorder began. Messages from before then were told by no event in this log, and are left out.
- **Choices.csv.** A choice by doctrine waits until a message of the report the governor sent with it reaches the seat. Then it records that message and whether an order sent as it landed could have arrived by act-by: the seat's link to the governor's body, from where the seat is then.
  - Rows are released in order of time. A choice whose report is still on its way holds back every later one, so the file is never out of order.
  - Window: act-by less the moment the situation opened. "In time without the delay": the situation opened no later than act-by.
  - A choice in person takes the situation, the window and whether its order lands by act-by from the seat's own reading of the situation.
  - An operation takes its thrust, with the other two as the alternatives.

**Writing.** `HostedRun::WriteLogs` appends what is new to the three files in the run folder. A new file starts with its header. Main.cpp's save calls it, so the logs are written whenever `Run.sav` is: at the end of a visit, every 10 minutes and on exit. The first write after a run is restored numbers its events after the last id already in `Events.log`. `Visits.csv` stays the client's (ADR-016).

**How it is held** (`GameLogicTests`, `RunRecorderTests`):
- The generated fortnight is run for four days, with one standing answer sent in person. It records events, beliefs, one choice in person and choices by doctrine. With a visit round the choice in person, `Disagreements` finds none.
- What is written to the three files is a header and a line for each record, across two writes.
- A restored run goes on numbering its events after the first run's last.
- Recording changes nothing in the run: three days with a recorder save the same bytes as without.

**What it costs.**
- Choices by doctrine whose reports are still on their way when the client closes are not written. Nor is any choice after them. They are lost with the recorder, which is not saved.
- If the executable stops between two saves, the next run's lines repeat what happened after the last save, because the run restarts from it.
- A developer's new run appends to the same files. Its header lines are not written again.

**What it forecloses.** A client that writes `Events.log`, or that reads the true events behind its beliefs.
