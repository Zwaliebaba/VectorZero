# ADR-098 — Requests taken unanswered

Status: accepted for review, 22 December 2026. Built by D431. Amends ADR-006 ("Extended by D431"), ADR-059 and ADR-061 (a request has a second end) and ADR-062 (its items on the rail).

## Context

A colony's governor asks for Defences when it sights a raid, and until D431 it then waited. The raid on Marrow is sighted on day 24 and lands on day 26, so a player who was away for those two days lost the colony's output for a week over a question they never saw. D267 placed the change after G1B; the owner took it up in the order of features of 22 December 2026.

## Decision

**Which requests.** `IsTakenUnanswered` is the one rule, in CommonLogic, read by the core, the seat's view and the screens: a `Project` request for Defences, asked on sighting a raid that could arrive only after the seat's time to answer. Where the raid could be there sooner, nothing changes and the request waits as before.

**When.** The seat may answer until twelve hours after it heard the request (`GOVERNOR_TAKES_AFTER_HOURS`, `AnswerUntil`). The governor takes it one millisecond after an answer sent at that last moment would land. An answer in time therefore always comes first, and `Submit` refuses one sent later. `EventKind::RequestTaken` is scheduled as the request is drafted.

**What counts as an answer.** An `AnswerRequest`, or a plan that names another project than the one in force. The second sets the request's `cleared` when it lands; a plan that changes only the dial or the keep does not.

**What the governor does.** `Governor::TakeUnanswered` changes the plan's project and level, leaves the rest of the plan as the seat set it, closes the request as `Taken`, builds at once, and tells the seat by a second `RequestReport`, at light speed. The report carries when, and the plan then in force.

**What the seat knows.** `PlaceView` replaces the first report by the second and keeps when it was heard. `PlanOf` gives the governor's plan until a plan of the seat's has landed after it. `StandingOf` says where a request stands: it asks, it is answered, it is with its governor, or it is taken. Between the end of the seat's time and the word that it was taken, the rail says the governor decides, and not that it has.

**An older save.** `HostedRun::Restore` calls `AwaitAnswers`, which schedules the taking of every such request still open.

## What was measured

- At Marrow, 4 minutes of light away, a request drafted at 10:07 on day 24 is heard at 10:12, taken at 22:16 and known to be taken at 22:21 the same day, some 30 hours before the raid could land.
- A taken request is 8 bytes longer in the universe's report and 16 in the seat's reading. A save with none keeps every byte.

## Tests

- `GameLogicTests/RequestTests.cpp`: a request for Defences is taken at its hour and not before, the word comes by light, an answer at the last moment is first and one after it is refused, a save halfway loads and does the same; another project sent is an answer too.
- `GameLogicTests/ColonyRaidTests.cpp`: the colony that is sacked is now one whose request was refused.
- `GameAppTests/BaseViewTests.cpp`: the decision with its hour, the item while the governor decides, the news and its card, and the news gone once a new plan is sent.
- `Tools/ScreenPreview/Shoot.py`: `t-governor-asks`, `t-governor-decides`, `t-governor-took`, `t-governor-sheet` and `p-governor-sheet`.

## Not done here

- A wait set by the governor's temperament.
- The other kinds of request, and guards sent from the home base unasked.
- A Keep button: to do nothing keeps it.
