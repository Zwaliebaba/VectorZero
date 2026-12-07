# ADR-035 — The first week as a hosted run

Status: accepted for review, 7 December 2026. The base view (ADR-030) moves from its fixture onto SA.4's first week (ADR-033). The default launch is unchanged until SA.9 retires the old screens (D117).

## Context

VectorZero.exe hosts one `GameLogic::HostedRun` (ADR-016), and that run is built around the Ruler's Desk of section 12:

- it is built by `BuildDesk`;
- its seat's brief comes from `BriefOf(RulersDesk)`;
- its seat's position comes from `SeatLocationOf(RulersDesk)`;
- a save is restored by building a fresh desk to name the ids the loaded universe holds.

The client's map is Arden's, made once (`MakeArden`).

SA.4 built the first week, `MakeFirstWeek`, in Valen, and nothing in the executable used it. `--base` showed the base fixture over a run that has no outpost (ADR-030). The save already says which system a run is in: `World` carries a `SystemKind` (ADR-033).

## Decision

**A hosted run is one of two scenarios.** `HostedRun::Scenario` is `RulersDesk` or `FirstWeek`, and a run holds exactly one.

- `HostedRun(Scenario)` builds the first run of either. The default is the Ruler's Desk, as before.
- `Begin` begins a new Ruler's Desk, as before, and `BeginFirstWeek` begins a new first week.
- The seat, its view, its orders, the recorder, the logs, the reveal and the save all work the same way for both.
- `BriefOf(FirstWeek)` gives one region, Cradle, with its settlement and its two stores, and no forces.
- `SeatLocationOf` now takes a universe and a seat, so it works for either scenario.

**A save names its scenario by its system, and is never restored into the other.**

- `Restore` refuses a universe whose system is not the run's: Arden for the desk, Valen for the first week.
- `SavedSystem` reads which system a save is in.
- A restored first week is named by a fresh `MakeFirstWeek`, as the desk is by a fresh `MakeRulersDesk`. A test holds the first week's ids to a fixed order.

**The brief names its system, and the client's map follows it.** `SeatBrief::system` is new.

- `Client::SystemOf` makes the system the brief names, once, when it changes.
- The seat screens' map and the base view's names read from that map.
- The drill stays on Arden.

**`--base` runs the first week, in a folder of its own.**

- Without `--run`, `--base`'s run folder is `%LOCALAPPDATA%\VectorZero\FirstWeek`, and the default launch's stays `...\Run`. A first week and a Ruler's Desk do not share a `Run.sav` unless someone names the same folder for both.
- At launch, `--base` asks the host for a new first week before loading. A dev page's "new run" under `--base` is a new first week too.
- If the folder's `Run.sav` is a run of the other scenario, the client says so in a message box. It does not load that file, save over it, or log beside it, and the new run plays unsaved. The file is left as it was.
- The drill is not offered under `--base`. It is the Ruler's Desk's.

**Under `--base` the base view is the only screen.**

- The top bar's "Briefing" is offered only with `--dev`, whose page still reaches the old screens.
- The base fixture now serves only the dev page's base view over the Ruler's Desk, the previews and the tests.
- The base view reads the seat's first outpost report, as ADR-034 laid out.

**The base view's clock reads from the run's own start.** `BaseFeed::Names::startSinceMonday` is when the run starts, counted from the Monday 00:00 of its first day: 07:00 for the Ruler's Desk and `FIRST_WEEK_START_HOUR` (19:00) for the first week.

- The rail, the queue and the sheet pass it to the new overloads of `ClockText` and `DayClockText`.
- The top bar counts days from that Monday too, so day 2 of the first week begins at midnight, not at 19:00.
- The old seat screens keep 07:00.

The queue now says "New, round the base" for Defences, which stand on no site (D131), instead of a site number that overflowed.

## What it forecloses

- A save holds one scenario. Moving a run between the two is not offered, and a save of the other is not converted.
- The client picks its start hour from the brief's system: Valen means the first week. A second Valen scenario with another start would need the brief to carry the start itself.
- The first week takes its first weekday to be a Monday, as the Ruler's Desk does. The design gives day numbers and hours, not weekdays. If the first week should start on another day, that is the owner's, and only the start offset changes.

## Not done here

- The rail's real raid cards, the scout's sighting and its decide-by, come from the seat's view in the next slice. Until then the real run's rail holds the free-site decision and the outpost's news.
- The map under `--base` waits for SA.8. With `--dev` the old screens are reachable and draw Valen's map, but their one-region brief was not checked.
- The default launch moves to the first week with SA.9 (D117).
