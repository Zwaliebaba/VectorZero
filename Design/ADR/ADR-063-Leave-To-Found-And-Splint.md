# ADR-063 — Leave to found, and Splint

Status: accepted, 11 December 2026, with the owner's change that Splint comes only from stage B (D248). The last of SB.6's requests (D114, D160, D243, D244 and D245): a colony's governor asks for leave to found on its group's second body, and on a grant founds there. The second body, Splint, is drafted here; its figures are the leader's, not the model's, and the owner took them as they stand.

## Context

D160 gives the colony's group a second small body so that all four of D114's requests can arise, and D245 says what a grant does: the governor builds a settler at its own Shipyard and founds on that body, which joins the colony's region, so B still holds one colony (D143). D243 says leave to found is granted or refused, nothing else, and D244 that a refused request is asked again only once its condition clears.

Marrow's group held one body. A body added to `MakeValen` changes the numbering of every body after Valen's four, and a stage-A save rebuilds its system from `MakeSystem(kind)` and then re-adds the raiders' base as the next body (ADR-033, ADR-054): the carried save's raiders' base would take the new body's index. The owner chose on 11 December 2026 that the second body is in new runs only, and then that it comes only from stage B, not in A's week (D248).

The stage-B model (`Tools/OverhaulTuning/StageB.py`) drafts the request when the colony's Command 2 is done, and its player refuses a second founding (D143), so the model has no figure for what follows a grant.

## Decision

**Splint is a fourth system kind.** `SystemKind::ValenWithSplint` (value 3) is `MakeValen()` with one body added after Valen's four: Splint, a rock of 150 km on a prograde circle of 40,000 km round Marrow, under Marrow's gravity taken from its 1,200 km radius at a Triton-like 2,060 kg/m³. Its period is 18 to 19 days (`ValenTests::StageBsValenAddsSplintRoundMarrow`, from the orbit). `IsValen` counts it as Valen. `MakeFirstWeek` makes new runs in it. `HostedRun::Restore` makes its week in the save's own kind, so a carried stage-A save keeps stage A's Valen, its raiders' base at the index it was saved with, and no Splint. The figures are in `Tuning.h`, marked as the leader's.

**Splint is told only from stage B.** A new run's truth holds Splint from its start, but the seat's brief names stage A's Valen until `StageBStart()`, `STAGE_B_FROM_DAYS` after the start, day 8 at 19:00, and stage B's from then on. D252's week is the leader's reading of where "from B" begins; the owner was also offered the charter and the founding, and named neither (D248) (`SeatSystemAt`, read when the brief is made, restored or caught up). The client draws the system its brief names (ADR-035), and the two number their bodies alike, Splint after A's four, so every body the seat already knows keeps its id when Splint appears. Nothing in the truth reaches Splint before B: the seat cannot name it, the stream and the raiders do not use it, and the governor does not ask to found while the seat is told of A's Valen. That last gate cannot be reached at today's figures: in the founding fixture the colony, its settler sent at hour 7, is founded at hour 153 and reaches Command 2 at hour 225, after stage B starts at hour 168 (measured with a diagnostic test, stepping the fixture an hour at a time). It is there so that a retune cannot settle a body the seat's map does not have.

Telling rather than adding keeps one geography for the run: a body added to the truth at stage B would land after the raiders' base, at an index the client's `MakeSystem` cannot know.

**The governor asks once, at Command 2.** When a module is done at a colony's outpost and it is Command reaching `FOUND_ASK_COMMAND_LEVEL` (2, the model's moment), the governor asks for leave to found if its group has a body no one has settled and it has not asked before (`Governor::AskToFound`). Stage A's Valen has no such body, so a carried run never asks. A refused request is not asked again: its reason, Command reaching 2, does not come round again (D244).

**Leave is read from the request.** The colony keeps no flag of its own: the governor may found while a Found request of its region is Closed with the answer Granted (`Governor::MayFound`). The record is already saved (ADR-059), so the format does not change.

**A grant is carried out at the governor's look.** When the grant lands, and at every look after (`BuildByPlan`), while the second body is unsettled:
- a settler of the colony's outpost docked at the colony is sent to found on the second body, before the stores pay for anything else;
- with no settler built, queued or on its way, the settler is the next build after the plan's project, which the seat set and so goes first: the governor saves for it, building nothing of the dial's choosing while the stores above the plan's keep cannot pay for it;
- where the Shipyard stands below the settler's level, the Shipyard's next level comes first instead, saved for in the same way;
- where the rules stand in the way otherwise (a Shipyard level under way, the berths or the queue full), the plan's builds go on.

Saving rather than building on is the leader's choice, not the model's: a governor that spends on its dial first can starve the settler of 40 materials for days. The project goes before it because the seat set it, as it may on the governor's own request for Defences (D114, D243). The settler needs `SettlerShip` researched, which the charter that founded the colony already required.

The founding is the settler's ordinary one in its base's own group (ADR-032): the new settlement is in the colony's region and shares its stores (D21), with a founded outpost at Command 1 (D314), no charter and no second colony. The governor goes on building at the colony's own outpost, and builds nothing at the new one.

**The seat grants on the request's card.** A Found card drafts no order (D243). Its sheet offers Grant, primary, and Refuse; Grant sends `AnswerRequest` with `Granted`.

## Tests

- `ValenTests::StageBsValenAddsSplintRoundMarrow`: Valen's bodies keep their numbers, Splint comes after them, and it stays 40,000 km from Marrow at 0, 5 and 21 days.
- `CarriedSaveTests::TheRunHostLiftsItAndLogsThePause`: a carried stage-A run keeps stage A's Valen.
- `HostedRunTests::SplintIsToldOnlyFromStageB`: a new run saves stage B's Valen and tells the seat stage A's a minute before stage B starts, stage B's at its start; a run restored after it is told stage B's.
- `RequestTests::AColonyAsksToFoundWhenItsCommandReachesTwo`: the request is drafted at Command 2, heard after the light delay, drafts no order and takes no Sent; there is one.
- `RequestTests::ARefusedFoundingIsNotAskedAgain`: refused, six days on there is still one request, no settler, and Splint is unsettled.
- `RequestTests::AGrantedFoundingSettlesSplintInTheColonysRegion`: granted, the governor raises its Shipyard to 2, builds the settler and founds on Splint before B's colony raid launches; the settlement is in the colony's region, there is one colony and no charter, and the colony's outpost is unchanged. In the fixture the request is drafted at hour 223 and Splint is settled by hour 378, measured by stepping the test an hour at a time.
- `RequestTests::NoFoundingIsAskedWithoutAnUnsettledBody`: on stage A's Valen, and on stage B's with Splint settled already, Command 2 asks nothing.
- `RequestRailTests::LeaveToFoundIsGrantedOrRefused` and `GrantOnTheSheetAnswersLeaveToFound`: the card drafts nothing, takes no Sent, and Grant on the sheet answers Granted.

## Not run

Built, not yet run on x64 or the ARM64 tablet: the map with Splint was looked at in `Tools/ScreenPreview`'s software preview only.

## What it forecloses

Splint is not in a carried stage-A run, and a run carried into B never asks to found. In a new run Splint appears at a time, not an event: if the owner ever marks stage B's start in the run, `SeatSystemAt` should read that instead. A colony that reaches Command 2 before stage B never asks to found: the ask comes once, when Command 2 is done, and is not put off to B. At today's figures no colony can (above). A colony asks to found once. The settlement on Splint is not governed: the governor's plan builds at the colony's own outpost only.

## Not done here

- **The charter hint may point at Splint.** From stage B, the hint's founding target (ADR-070) is the nearest far body with no base, surveyed first. With nothing surveyed in Marrow's group, Splint or Marrow is nearer by its phase round Marrow: over 28 days from stage B in 6-hour steps, a diagnostic test (since removed) found Splint named 59 times and Marrow 53. A colony founded on Splint makes Marrow the group's second body, which its governor then asks to found on. No rule was invented; it is the owner's. *Decided since: Marrow, always (D448, ADR-070).*

- Splint does not fold into Marrow's pointer on the system map: Marrow's group has no primary disc, so a body of it off the view is pointed at alone. SB.8's map for B.
- A settler that docks at the second body without founding there, under hostiles, stays docked; the governor does not send it again. *Done since: D447, below.*

## Amended, 28 December 2026: the governor founds once the enemy has left (D447)

`Governor`'s plan sent a settler to the second body only when it was docked somewhere else, so one that had landed among raiders was never told to found again, and stood as a settler built, so no other was built either. The condition is gone: at every look the governor gives the order again, `SendRefusal::HostilesThere` refuses it while an enemy is there, and once it has left the settler founds where it is docked (ADR-055). `RequestTests`' `AGovernorsSettlerPreventedOnSplintFoundsOnceTheRaidersLeave` holds it, and that no second settler is built.
