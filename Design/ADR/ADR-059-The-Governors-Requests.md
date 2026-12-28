# ADR-059 — The governor's requests

Status: accepted for review, 11 December 2026. The first part of SB.6, the temperament and the requests (D111, D114, D51), with the owner's rulings of 11 December 2026 (D243, D244, D245 and D246) and the leader's presets (D247).

## Context

D114 lets a colony's governor ask the seat for reinforcements, goods, a change of project, or permission to found in its own group. Each request arrives at light speed as a drafted order (D51), which the seat sends, alters or refuses. D111 makes the temperament a preset of the colony's doctrine defaults and of how readily it asks. The stage-B model (`Tools/OverhaulTuning/StageB.py`) drafts each request and says when. Goods are asked for when a store falls below its reserve, once until it rises above again. Reinforcements are asked for on sighting B's raid, as readily as the temperament asks against what the governor foresees, and Defences become the asked project when it foresees the colony would fall. A new project is asked for when the project is done, and permission to found when Command 2 is built.

Two things the model takes for granted were missing here.

- **Nothing in the colony could sight the raid.** Only the home has a sensor, and a sensor's tracks reach its own region alone. The owner ruled that a colony has a lookout from founding (D246).
- **A request had no record and no way to the seat.** The nearest pattern is ADR-033's opportunity stream. An opportunity arises at its origin, the seat hears of it when the light arrives, the seat answers it, and the loader counts every pending event against its state.

## Decision

- **A request is a record of the universe**, `CommonLogic::GovernorRequest`, saved with it.
  - Its fields: kind, colony region, seat, when drafted and heard, state and answer. A request about a raid also carries the raid's contact, points and earliest arrival. A project request carries the module and level; a goods request, the good.
  - Its states: on its way, open at the seat, answered at the seat, closed when the answer reaches the governor.
  - `Universe::DraftRequest` addresses it to the first seat of the colony's empire. It sets the time it is heard by `ArrivalAtReceiver` from the colony to the seat, the same light solve the opportunities use, and schedules `EventKind::RequestHeard` (30, a free value) for that moment.
  - The loader holds every request on its way to exactly one pending `RequestHeard` at its time, and every request to a colony and a seat of its empire.
  - The requests are appended to format 14's trailing section after the hauls, as SB.4 appended its records (ADR-057). Format 14 has not shipped. A save without colonies, a lifted stage-A save among them, still keeps every byte.
- **Every answer is an order, `OrderKind::AnswerRequest` (21),** carrying the request's index and the answer: sent, refused, or granted for a founding only. The seat may answer a request once, and only once it is open. The governor closes the request when the order lands (D244).
  - Sending is two orders. The drafted order (or the one the seat altered from it) goes to whoever carries it out, and an answer of "sent" goes to the governor. That way the governor learns of every answer the same way, by light.
  - On disk the request's index takes the opportunity's place and the answer the convoy's, neither of which the kind uses, so no byte of the order moves. This is the pattern of ADR-031, SB.3 and ADR-056.
- **`Universe::DraftedOrderFor` gives the order a request drafts,** for the seat to send or open in its editor (D243). ADR-061 moved it to CommonLogic, drafting from the seat's view.
  - For reinforcements: the first guard docked at a base of the colony's empire outside the colony, sent to the colony, or nothing when none is docked.
  - For a project: the colony's plan with that project.
  - The governor drafts only what it knows: the raid's strength and arrival, not which ship to send. The seat picks the ship.
- **What the governor foresees is the model's reading of the fight,** `CommonLogic::Foresee`, ported from `StageB.py`'s `Resolve` and `Foresee` without the die. It has four outcomes: holds whole, holds at a cost, siege, no defender.
  - Its inputs are the raid's band middle (`BandPointsOf`, as the governor counts any contact), the strength of its own forces docked at the settlement, its walls' dug-in points, and its region's odds. The raider is taken to fight at the default odds.
  - `AsksForReinforcements` is the model's rule by temperament (D247). `Governor::AskOnSighting` runs at the end of every assessment for a colony's region. It drafts once for each raid and kind, for any track that may be hostile, is inbound to the settlement, and shows its strength by burning.
  - `Governor::AskForANewProject` runs when a colony's outpost finishes its plan's project. It drafts the project's next level, held at the module's highest.
- **The temperament's preset is one function,** `Universe::ApplyTemperament`. It applies `PresetOf`'s odds and standing answers to the region at founding, and SB.7 will call it again when a new governor lands. The values are the leader's (D247). Since D445 (28 December 2026) cautious stands at `Evens` and bold at `TwoToOne`, the other way round from before. A colony already founded keeps the odds it was given, since a region's odds are saved.
- **The lookout is a sensor of `PaleHarborReach`,** the home's reach, added at the colony's body for its region when it is founded (D246).

## Measured

All of this was measured on the Linux g++ shim on 11 December 2026, by `RequestTests` and `TemperamentPresetTests`.

- **Sighting and the light delay.** In SB.10's game, with no defender, the governor drafts both requests within an hour of the raid's launch. The seat hears each exactly when the light from Marrow, as it was when drafted, reaches the seat's place.
- **A dug-in colony.** The governor on the arm dial has Defences 1, one point of walls, when the raid shows. Against the raid's one point that holds at a cost, so only the cautious governor asks.
- **The colony's odds never change the outlook.** Over guards 0 to 8, walls 0 to 5 and raids 1 to 12, the four odds give the same outcome. By the model's reading, a guard that would refuse at its odds would lose the fight anyway. So a temperament's odds tell in the fight itself, through the die and the guard's withdrawal, and not in how readily it asks.
- **Existing suites.** The lookout and the steady preset change nothing the existing suites check. `ColonyRaidTests`, `ColonyTests`, `FirstWeekTests`, `CarriedSaveTests`, `HostedRunTests`, `SupplyTests` and `SweepTests` pass unchanged.

## Tests

- **`TemperamentPresetTests`:**
  - `Foresee` is checked against the model's printed outcomes for twelve cases.
  - The colony's odds never change the outlook.
  - Each temperament asks as the model's table says.
  - Each preset.
- **`RequestTests`:**
  - Each temperament sets its preset and the lookout.
  - A colony with no defender asks on sighting, once per raid, and each request is heard at the computed light time.
  - A dug-in colony asks only if cautious.
  - A refusal can be sent only once the request is open, and only once. It closes the request when it lands and not before.
  - The drafted reinforcements send a home guard that holds the colony.
  - The drafted project changes the plan.
  - A finished project draws a request for the next level.
  - Requests on their way and answered survive a save.

## What it forecloses

- **A request is the governor's, about its own colony.** Requests from a home region, or between colonies, need another drafting site.
- **A request goes to one seat,** the first of its empire, as the opportunity stream does.
- **The governor reads its own forces and walls from the world.** They are its own, at its own settlement. It reads the raid only from its view.

## Not done here

- **The goods request and the convoy it drafts (SB.6, second part).** A one-off freighter load needs a new errand, since the ship world only moves freighters by supply rule. Landed as ADR-060, with an order rather than an errand.
- **Permission to found and D160's second body (third part).** The body is drafted for the owner's review, and a body added to Valen needs its own check against saved body counts. *Landed as ADR-063.*
- **The rail's request cards, with send, alter and refuse (fourth part).** That part also gives the cards their wording. *Landed as ADR-062.*
- **The logs' request rows (SB.12).** Landed: ADR-038, "The request rows".
