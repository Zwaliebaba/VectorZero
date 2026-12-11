# ADR-063 — Leave to found, and Splint

Status: drafted for the owner's review, 11 December 2026. The last of SB.6's requests (D114, D160, D243 to D245): a colony's governor asks for leave to found on its group's second body, and on a grant founds there. The second body, Splint, is drafted here; its figures are the leader's, not the model's or the owner's.

## Context

D160 gives the colony's group a second small body so that all four of D114's requests can arise, and D245 says what a grant does: the governor builds a settler at its own Shipyard and founds on that body, which joins the colony's region, so B still holds one colony (D143). D243 says leave to found is granted or refused, nothing else, and D244 that a refused request is asked again only once its condition clears.

Marrow's group held one body. A body added to `MakeValen` changes the numbering of every body after Valen's four, and a stage-A save rebuilds its system from `MakeSystem(kind)` and then re-adds the raiders' base as the next body (ADR-033, ADR-054): the carried save's raiders' base would take the new body's index. The owner chose on 11 December 2026 that the second body is in new runs only (D248).

The stage-B model (`Tools/OverhaulTuning/StageB.py`) drafts the request when the colony's Command 2 is done, and its player refuses a second founding (D143), so the model has no figure for what follows a grant.

## Decision

**Splint is a fourth system kind.** `SystemKind::ValenWithSplint` (value 3) is `MakeValen()` with one body added after Valen's four: Splint, a rock of 150 km on a prograde circle of 40,000 km round Marrow, under Marrow's gravity taken from its 1,200 km radius at a Triton-like 2,060 kg/m³. Its period is 18 to 19 days (`ValenTests::StageBsValenAddsSplintRoundMarrow`, from the orbit). `IsValen` counts it as Valen. `MakeFirstWeek` makes new runs in it. `HostedRun::Restore` makes its week in the save's own kind, so a carried stage-A save keeps stage A's Valen, its raiders' base at the index it was saved with, and no Splint. The figures are in `Tuning.h`, marked as the leader's for the owner's review.

**The governor asks once, at Command 2.** When a module is done at a colony's outpost and it is Command reaching `FOUND_ASK_COMMAND_LEVEL` (2, the model's moment), the governor asks for leave to found if its group has a body no one has settled and it has not asked before (`Governor::AskToFound`). Stage A's Valen has no such body, so a carried run never asks. A refused request is not asked again: its reason, Command reaching 2, does not come round again (D244).

**Leave is read from the request.** The colony keeps no flag of its own: the governor may found while a Found request of its region is Closed with the answer Granted (`Governor::MayFound`). The record is already saved (ADR-059), so the format does not change.

**A grant is carried out at the governor's look.** When the grant lands, and at every look after (`BuildByPlan`), while the second body is unsettled:
- a settler of the colony's outpost docked at the colony is sent to found on the second body, before the stores pay for anything else;
- with no settler built, queued or on its way, the settler is the next build after the plan's project, which the seat set and so goes first: the governor saves for it, building nothing of the dial's choosing while the stores above the plan's keep cannot pay for it;
- where the Shipyard stands below the settler's level, the Shipyard's next level comes first instead, saved for in the same way;
- where the rules stand in the way otherwise (a Shipyard level under way, the berths or the queue full), the plan's builds go on.

Saving rather than building on is the leader's choice, not the model's: a governor that spends on its dial first can starve the settler of 40 materials for days. The project goes before it because the seat set it, as it may on the governor's own request for Defences (D114, D243). The settler needs `SettlerShip` researched, which the charter that founded the colony already required.

The founding is the settler's ordinary one in its base's own group (ADR-032): the new settlement is in the colony's region and shares its stores (D21), with a small body's outpost at Command 1, no charter and no second colony. The governor goes on building at the colony's own outpost, and builds nothing at the new one.

**The seat grants on the request's card.** A Found card drafts no order (D243). Its sheet offers Grant, primary, and Refuse; Grant sends `AnswerRequest` with `Granted`.

## Tests

- `ValenTests::StageBsValenAddsSplintRoundMarrow`: Valen's bodies keep their numbers, Splint comes after them, and it stays 40,000 km from Marrow at 0, 5 and 21 days.
- `CarriedSaveTests::TheRunHostLiftsItAndLogsThePause`: a carried stage-A run keeps stage A's Valen.
- `RequestTests::AColonyAsksToFoundWhenItsCommandReachesTwo`: the request is drafted at Command 2, heard after the light delay, drafts no order and takes no Sent; there is one.
- `RequestTests::ARefusedFoundingIsNotAskedAgain`: refused, six days on there is still one request, no settler, and Splint is unsettled.
- `RequestTests::AGrantedFoundingSettlesSplintInTheColonysRegion`: granted, the governor raises its Shipyard to 2, builds the settler and founds on Splint before B's colony raid launches; the settlement is in the colony's region, there is one colony and no charter, and the colony's outpost is unchanged. In the fixture the request is drafted at hour 223 and Splint is settled by hour 378, measured by stepping the test an hour at a time.
- `RequestTests::NoFoundingIsAskedWithoutAnUnsettledBody`: on stage A's Valen, and on stage B's with Splint settled already, Command 2 asks nothing.
- `RequestRailTests::LeaveToFoundIsGrantedOrRefused` and `GrantOnTheSheetAnswersLeaveToFound`: the card drafts nothing, takes no Sent, and Grant on the sheet answers Granted.

## Not run

Built, not yet run on x64 or the ARM64 tablet: the map with Splint was looked at in `Tools/ScreenPreview`'s software preview only.

## What it forecloses

Splint is not in a carried stage-A run, and a run carried into B never asks to found. A colony asks to found once. The settlement on Splint is not governed: the governor's plan builds at the colony's own outpost only.

## Not done here

- Splint does not fold into Marrow's pointer on the system map: Marrow's group has no primary disc, so a body of it off the view is pointed at alone. SB.8's map for B.
- A settler that docks at the second body without founding there, under hostiles, stays docked; the governor does not send it again.
