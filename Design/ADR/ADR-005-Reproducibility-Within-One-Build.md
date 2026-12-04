# ADR-005 — Reproducibility within one build; integer state

Status: accepted, 4 December 2026. Written with stage 1 of the MVP plan (S1.4).

## Context

AGENTS.md R16 says that if the game needs a deterministic core, that is a decision recorded as an ADR. The MVP plan (3.6) asks for something narrower: a run saved, closed, loaded and caught up to a time must reach the same state, bit for bit, as one that ran there without stopping, on the same build and the same machine. It explicitly does not promise the same results on x64 and ARM64, and does not ask for a fully deterministic core. This ADR records how stage 1 meets that and what it gives up.

## Decision

- **The simulation is a queue of events** (`GameLogic::EventQueue`), ordered by time and then by a sequence number given out when the event is scheduled. Events at the same millisecond fire in the order they were scheduled. Nothing is scheduled in the past; an event at the current moment fires after those already due then. An event is plain data (a kind, a subject and a value), so the queue can be saved. Whoever predicted an event can cancel it through the handle it got back.
- **`Universe::AdvanceTo(T)`** fires every event due at or before `T`, each at its own time, and then sets the clock to `T`. Catching up in one leap and in many small steps give the same state, and a test holds that.
- **State is held in integers and changes only inside events.** Strength is in whole points, pools and propellant in tenths of a unit, and time in milliseconds.
- **A pool is an amount, a rate and the time of its last event** (`CommonLogic::Pool`). Between events its amount is a formula of time, rounded down to the tenth and never below zero, and it is rebased only inside an event. Saving and loading do not rebase it, so a run that was saved cannot drift from one that was not.
- **Thresholds are events at their predicted time.** The supply alarm (under `SUPPLY_ALARM_DAYS` of use) and a pool running dry are scheduled at the exact millisecond the formula crosses them. A change that invalidates the prediction cancels them and predicts again.
- **Randomness** comes from one PCG32 generator (`NeuronCore::Random`), the published pcg-c-basic algorithm written out here, seeded per run and saved with the state. Nothing reads `std::random_device`, an address or the wall clock in its place.
- **Doubles are allowed where they are computed, not stored.** Positions, flights and light delays are worked out in `double` from integer inputs, and enter the state only as whole milliseconds. Within one build on one machine the same inputs give the same bits, so the same milliseconds.

## How it is held

`GameLogicTests` holds the contract, and every figure was measured by running it:

- **`CatchingUpAfterALoadGivesTheSameState`.** Six pools take 300 deliveries, withdrawals and rate changes at random moments over a fortnight. A run straight to day 14 is compared, by the FNV-1a hash of its save, with a run saved and reloaded at day 3 and day 9.
- **`SmallStepsGiveTheSameStateAsOneLeap`.** It compares the same fortnight run as one leap with the same fortnight run in 37-minute steps.

The queue's own tests hold its order, its ties, its refusal of the past, and that a canceled event does not fire.

## What it costs

- **Two machines, or x64 and ARM64, may disagree.** The back ends differ, and `/arch:AVX2` lets MSVC contract a multiply and an add into an FMA even under `/fp:precise` (R16). A flight time can differ by a millisecond between them. A run may move between devices through its save: the state travels, and it is never replayed.
- **Every change to the state must be an event**, including the ones that feel immediate. A pool added at the start predicts its thresholds at once, and from then on only events change it.

## What it forecloses

- Lockstep networking, and replays that recompute a run from its inputs on another machine.
- Stepped simulation, in which state advances by ticks whether or not anything happens.
- Any second source of randomness.
