# Vector:Zero — MVP Implementation Plan

How the first playable build of Vector:Zero is built, in stages and in tasks the size of a pull request. It turns the MVP proposal into work: `GameDesign.md` section 9 has the decisions behind it (D30, D31 and D32, D36, D53), and `AGENTS.md` governs how every line of it is written.

**Status.** Accepted by the owner on 3 December 2026 (D32) and revised on 4 December 2026 after the design review (D36, D53; the review's record is in [Reviews/2026-12-04/](Reviews/2026-12-04/ExecutiveSummary.md)). The MVP is built directly as the application it will be, drawn and under the finger: there is no paper stage and no console version (D53), because how the game looks and feels is part of what is being tested. Inside it the loop is played on list screens first; the map of beliefs is built next, and before the playtest. Every number in this file is a playtest value. Nothing here belongs in the tuning table of `GameDesign.md` until the playtest has earned it a place there. **What comes next is in [Plan.md](Plan.md)** (D276, 14 December 2026): this file stays the record of the stages built and of how they were built, and where the two differ on what comes next, `Plan.md` is followed.

## Paused, 7 December 2026

**A record.** This section was last kept in December 2026, before `Plan.md` became the one live plan of work (D276). What it lists as open is followed there, chiefly in C-12 and C-13.

The owner paused development on 7 December 2026, with stage A short of gate G0. Main stood at 4809b2c. This section says where the plan stands, and the rest of the plan is unchanged.

**Where it stands, 9 December 2026.** Every task of stage A is on main, SA.9 included (#78). Since the pause, three pieces of presentation have landed, each ahead of G0 by the owner's decision: the 3D system view (D200, ADR-045, all five slices with D203 and D204), the UI review's design system and outpost (D206 to D210, ADR-047), and the layout by how the machine is used (D211, ADR-048). The PIX markers (ADR-046) are a development tool. What stands between the tree and G0 is now the owner's alone:
- the run of the first week on the ARM64 tablet, which SA.5, ADR-045 and ADR-047 each still ask for, and which none of this work has had;
- the owner's review of the 3D view (ADR-045: "G0's device run on the ARM64 tablet, and the owner's review, are what remain");
- a newcomer for G0's second pass condition, who plays on the hints alone;
- fixing the build G0 is played on. D142 fixes A's save format from that build, and SB.2's carried save is a fixture written by it, so nothing that changes the save or the first week's rules goes in after it.

**The continuous system map lands before G0** (D219 to D225, approved 10 December 2026). It removes the framing menu and makes the map one view to zoom, pan, turn and tilt, in four pull requests in order: the camera core, the continuous map, detail by approach, and the art pass against its checklist. `Game/System-Map.md` 2.19 has each one's scope and what makes it done. The owner's hardware runs, its H1 to H9, follow the art pass and come before G0.

**B's foundations begin before G0's newcomer plays** (D237, 10 December 2026). The owner's device runs and review of the 3D view still come before the combined test. G0's newcomer is held and plays A and B together through day 28, judged against G0 and G1B in one test. B's foundations are SB.12 and SB.2. The owner moved past them the same day: SB.3 is built next (D239, ADR-055). The owner chose on 10 December 2026 not to wait for the device runs: SB.2's fixture is written by main, and is written again if a fix on the device changes A's save. SB.8 waits for SB.3 and SB.4, since what it has left draws what they make. SB.1's retune reads the owner's own runs' logs until the combined test's are in.

The UI review's item 2, the tablet's body over the stats, was fixed on 9 December 2026 (ADR-047). Its other leftovers wait for after G0. SB.1, which touches no code of the game, is begun beside G0 (2.2).

**On main.** Each stage A task, with the pull requests that built it:

| Task | State on main |
|---|---|
| SA.1 The base model | Done: #50, and the outpost report and build orders, #54 (ADR-029, ADR-034). |
| SA.2 Research | Done: #52 (ADR-031). Research orders from the seat, the Lab's sheet and the research rows of the build-queue panel: ADR-031's "Extended: research orders". |
| SA.3 Ships and founding | Done: #56, with the walls of #53 (ADR-032). Ship orders from the seat: #64 and #68 (ADR-034's "Extended: the ship orders"). |
| SA.4 The scenario | Done: #57, run as a hosted first week, #58, with its hooks, #59, and as the default launch, #60 (ADR-033, ADR-035). Opportunities and trade news on the rail: #70 (ADR-033's "Extended: the seat's view of the stream"). |
| SA.5 The base view | Built: #51 and #55 (ADR-030). Its "done when" asks for a run on the ARM64 tablet, which is the owner's and is not yet recorded. |
| SA.6 The event rail | Done: #51, with the raid cards of #61 (ADR-036), and one raid as one story, #69 (D163, D167). |
| SA.7 The chamberlain's hints | Built (ADR-042): D184's steps with D190's two research items and D192's onward survey, and D118's threat and old light. A newcomer on the hints alone reaches D50's first session about an hour into the run. D262 reorders the steps and brings the first opportunity into the session: a newcomer who looks in every minute is done 29 minutes in and never waits more than 8 minutes. |
| SA.8 Tap a body to zoom | Done: #65 (ADR-037). |
| SA.9 Retirement | Done: #78. The seat screens, the drill and `--desk` are gone, and the CI smoke runs on the first week only. |
| SA.10 The logs G0 needs | Done: #66 (ADR-038). |

Also on main: the unreadable save set aside rather than overwritten, #63 (ADR-006). And, built after the pause began: the system map's look, #75 (D175 to D178, ADR-040), and the outpost's look, #76 (D179 to D182, ADR-041).

**Begun.**
- SB.1, the tuning model extended to B: `Model.py --stage b`, its figures and findings in `Game/Outpost-Modules.md` 3.1, "Stage B's figures and what the model shows". The owner set its open questions on its run on 9 December 2026 (D212 to D217): B runs to day 28, since the settler waits days for propellant and the colony is founded only between day 19 and day 23; the colony's raid is strength 1, launched on day 24; the Mine curve is the flatter one; and SB.4's three rules are settled. What remains of SB.1 is its retune once G0's logs are in.

- SB.2, the save carried forward (ADR-054): universe format 14, which lifts stage A's format 13 as it is and refuses 12, and D155's resume and logged pause. The owner fixed A's format at main's on 10 December 2026, ahead of the device runs; the fixture is written again if a fix on the device changes A's save.
- SB.12, the logs G1B needs (D237): empty visits, counted from the decisions the seat sent in each, and the report by week through day 28 (ADR-038, "Extended: the weeks of B"). Its colony, request and pause rows land with SB.3, SB.6 and SB.2; the colony's has landed with SB.3 (ADR-055), the pause's with SB.2 (ADR-054), and the request rows after SB.6's cards: a row of `Choices.csv` for each request the seat sent as drafted, altered, refused or granted, counted by week in the report, which prints the day the colony was founded too (ADR-038, "The request rows").
- SB.3, the charter and the far founding (ADR-055, D239): the charter lifts the settler's refusal outside the home group, and a founding there makes a governed colony, a region of its own whose stores hold the settler's cargo, under a governor of the temperament chosen at the send. The seat's builds there are refused. The temperament does nothing until SB.6, and the colony builds nothing until SB.5's plan.
- SB.5, the governor's plan (ADR-056, D240): every colony starts on the model's plan, grow with Mine 3, and the seat changes it with `SetPlan`, which lands after the light delay. The governor builds by it at its founding, when a plan lands and every hour: the project first, then the dial, never below the keep. The surplus's region is recorded for SB.4, and the screen that sets the plan is SB.9's.
- SB.4, the freighter and the supply rule (ADR-057, D241): Shipyard 3 builds the freighter once Freighter is researched. A region's rule, a colony's plan or home's `SetSupplyRule`, sends a full load of what lies above its keep, its flight paid as one point, as one convoy for each good, and the empty freighter flies home to wait. With no rule set, home still loses its surplus, as in A. D215's charge was already in A. Home's rule is set, and lifted, from home's planet screen, under its ships (D259, D260). Escort's research gate is still to come: it is A-17 in `Plan.md`, after G1B, as D340 settled it.
- SB.10, the raid on the colony and the retune of scale (ADR-058, D242): the first week's raid plan gains B's raid, strength 1, leaving the base at 10:00 on day 24 for Marrow and landing late on day 26. A colony neither dug in nor reinforced is besieged and sacked, and its governor waits while its output is stopped; one dug in or reinforced holds. A carried stage-A save gains the raid when the run host lifts it. The Mine curve is D214's flatter one for the whole game. Built before SB.6, so that its reinforcement request has a real threat to answer.
- SB.6, first part, the temperament and the requests (ADR-059, D243 to D247): a colony takes its governor's preset and a lookout at founding. On sighting a raid its governor asks, as readily as its temperament, for reinforcements, and for Defences when it foresees a siege; it asks for a new project when its project is done. Each request is heard at the seat after the light delay, offers the order it drafted, and is answered by an order the governor marks answered when it lands. The goods request and its convoy, permission to found with D160's second body, and the rail's cards follow as three more pull requests.
- SB.6, second part, the goods request and the cargo (ADR-060): a colony below its reserve asks for goods once until both stores recover. Its drafted order is a cargo, `SendCargo`: a freighter docked at its base carries up to half a hold of each good from above the base's reserves to the colony, as a haul, and comes home empty.
- SB.6, third part, the seat hears of a request (ADR-061): each request is told to the seat as a report that lands when it is heard, and the seat's view keeps it. The order it asks for is drafted on the client, from that report and the seat's own outpost reports, by one CommonLogic drafter; so is the answer. The rail's cards follow.
- SB.6, fourth part, the request cards (ADR-062): a request heard and unanswered is a decision on the rail, and its sheet offers the drafted order. Send carries the order and then the answer. Alter opens the send sheet for reinforcements, and a load split held to what the base spares for a cargo; a project has no editor until SB.9. Refuse sends the refusal alone. Built, not yet run on x64 or the ARM64 tablet. Permission to found follows.
- SB.6, fifth part, leave to found and Splint (ADR-063, D245, D248), accepted by the owner: new runs are made in Valen with Splint, a second body of Marrow's group, which the seat is told of only from stage B; a carried stage-A run keeps stage A's Valen. A colony whose Command reaches 2 asks once for leave to found there, and its card offers Grant or Refuse. Granted, its governor raises its Shipyard, builds a settler and founds on Splint, in the colony's region. Built, not yet run on x64 or the ARM64 tablet.
- SB.7, first part, a governor replaced by travel (ADR-064): any ship of the home base docked at home carries a new governor of the temperament chosen at the send to a colony's own body. Until it lands the old governor keeps the colony. When it lands, the new temperament's preset replaces the old, and the plan stays. A ship lost on the way, or one that turns back, brings none. The seat's send sheet follows.
- SB.7, second part, the seat's send (ADR-064): a ship of the home base docked at home is offered, on the send sheet, a new governor of each temperament for each colony the seat has heard from, at the flight's propellant and no colony's cargo.
- SB.8, first part, the seat's ships on the map (ADR-065, D251): a base's report carries when each ship in flight left, so the map draws survey ships, settlers and freighters on their convoys along their flights, as it draws guard ships. Built, not yet run on x64 or the ARM64 tablet.
- SB.8, second part, a far colony fades by how late its report is (ADR-066, D250, D93): full colour while its daily report is on time, fading over the next day once it is overdue; a ship its base's report did not cover is an outline marked "not heard since". Built, not yet run on x64 or the ARM64 tablet.
- SB.8, third part, the opening once a far colony is held (ADR-067, D249, D91): the game opens on the system map at band N, the home group's centre framed out to the colony, instead of the home base; the Outpost tab still goes to the home base, and a far colony's card offers "View base" as the home base's does. Built, not yet run on x64 or the ARM64 tablet.
- SB.9, first part, the far colony's plan (ADR-068): on a governed colony's planet screen the plan stands in a line where "+ Queue construction" stood, as confirmed and as sent; its sheet edits the dial, the project and the supply rule's days and sends them whole as SB.5's order. No site takes a build or a cancel there. Built, not yet run on x64 or the ARM64 tablet.
- SB.9, second part, a project request altered on the plan sheet (ADR-069): a governor's project request opens on its colony's planet screen, where Alter opens the plan sheet with the project asked for, over the plan last sent, and sending the plan answers the request as one act. Built and tested, not run.
- SB.9, third part, Send on a project request builds on the seat's latest plan (ADR-071, D256), as Alter does. Built and tested, not run.
- SB.11, accepted by the owner (ADR-070, D252 to D254): the chamberlain's hints for B's firsts. The charter, from a week into the run, walks Reach's research by the client's own rules to a settler sent to found in another group; the first far report points at the colony's plan; the first request at its sheet; the first cargo at where it lands. Each is anchored on the seat's own order records, so none comes back once done. Built and tested, not run. Extended by D261 (12 December 2026, ADR-070): the Shield against the first threat in A's week, Shield 2 against the raid after it from B, the charter's levels by the rules of the queue and its Ice Works raised to 4 while it waits, and the first request kept until any is answered. With them, a newcomer who does only what the hints say founds at Marrow on day 22, and the colony holds B's raid: the day-28 run in `ChamberlainHintTests` is the gate, and it passes.

**Not started.**
- The rest of stage B (2.2).

**Built since the pause: research orders.** The seat starts and cancels research with order kinds 17 (`StartResearch`) and 18 (`CancelResearch`), from the Lab's site sheet, and the Lab's queue is a row of the build-queue panel (ADR-031, "Extended: research orders"). With them, a scripted newcomer has D50's three things in flight and a standing answer 9 minutes into the run, where it took until Command 2, about 16 hours in, before (ADR-038, "Measured again"). A format-12 save from before them still loads (ADR-006).

**What stands between the tree and G0:** as of 7 December, the owner's runs of the first week on the device, below. As of 9 December, see "Where it stands" above.

**The owner's readings**, which the work could not settle, were answered on 7 December 2026 as D168 to D174 (`Game/Stage-A.md` 2.14), and the Whys of D164 to D166 were confirmed. None is open.

**Next steps after the pause,** besides the views session's below:
- **"You" on the system map (D169).** Built with the system map's look (D175 to D178, ADR-040): docked, a "You" badge on the base's label, or its group's when the group is drawn as one; undocked, its own mark.
- **The logs' run clock, a fix.** Every log's run-time column read its clock from the Ruler's Desk's 07:00, so in the first week the clock part was 12 hours off what the player sees. Fixed by #82: the logs read the run's own start, as the top bar does (ADR-038, "Not done here").
- **SA.9's leftovers: removed before G0** (D238, the owner's decision of 10 December 2026, replacing the 8 December's "after G0"). Gone: the Briefing button that was never drawn and `OfferBriefing`, in `BaseScreen` and `SystemScreen`, with the top bar's and the result's `briefing`; the `BriefingText` functions only the Briefing used; `SeatReading::ReadSeatTimeline` and the readings only it and the Ruler's Desk used; the whole of `MapScreen`, which nothing had constructed since the 3D system view (ADR-045), and `MapCamera`, which only it used, with their tests; and the four columns of `Visits.csv` nothing filled, with `ReportsLanded`, an older file being set aside as `Visits-old.csv` (ADR-038, amended). `MapResult` moved to a header of its own; `FramingScreen` stays, since the developer workbench draws it.

**The owner's to-dos:**
- **Run the first week natively,** on x64 and on the ARM64 device. The first launch of the new build cannot read the old save. It sets it aside, keeping it, and starts a new first week (#63).
- **CppWinRT is pinned in every project,** though only the client calls Windows Runtime APIs (ADR-028, "Narrowing the pins").
- **Byte-order marks and final newlines.** Every `packages.config` starts with a byte-order mark, and the `.vcxproj`, `.vcxproj.filters` and `packages.config` files end without a final newline. Both are as Visual Studio writes them; `.editorconfig` asks for UTF-8 without a mark and a final newline.

**The views session's next steps,** as it left them:
- refusals on the send sheet worked out client-side from the seat's `SurveyReading`;
- a test of an opportunity that lapses, through `TakeOpportunity`;
- a rerun of `Tools/OverhaulTuning/Model.py` with D167;
- the edge of D163's joiner, checked against B's raid plan;
- ScreenPreview's `Build.py` dropping objects whose sources are gone;
- optionals bound once, for older clang-tidy.

**How to use it.** Work through the stages in order. Each task has an identifier such as `S1.3`, which is used in the branch name and the PR title. A task is done when its "done when" line is true and the checklist in `AGENTS.md` section 7 is ticked. Where a task makes an engineering decision, it writes the ADR named beside it in the same commit. Two stages end at a gate: a question about play, with what counts as a pass and what as a reason to change course written down before it is played (section 15). When the build teaches something that contradicts this plan, change the plan in the same PR: the plan has to describe the work as it actually is.

Some task numbers differ from the plan of 3 December. Section 19 says where each old task went.

---

## 1. What is being built

The MVP is the smallest build of the real game that someone can play for a week in real time and come back from with answers. It tests risks 1 to 4 and 8 to 10 in `GameDesign.md` section 9: whether commanding by report and doctrine is fun, whether the pace holds, whether the catalogue is deep enough, whether old information is readable on a touch screen, whether the game is an inbox, whether the delay decides anything, and whether presence still pays. It does not test risk 5: it contains scripted raiders and no ruler run by the game. Nor does it test the first session (D50): it starts in month 3.

**Decided for it (D31, as amended by D36 and D53).**

- It is the application itself, drawn by the engine and played by touch and by mouse. Nothing is played on paper or from a console first.
- It starts in month 3 with the empire already built: the Ruler's Desk scenario (section 12).
- The seat of command can move aboard the court ship, and it cannot be lost. The run starts with the ruler aboard it.
- Text is laid out by DirectWrite and drawn by D3D12 from a glyph atlas.
- The owner is not the only player. At least one other person plays the build, and people who did not build it read its screens. The design partner writes the raid plans, and no player opens them.
- Touch is tested on a Snapdragon X-class tablet or 2-in-1.
- The scenario has something to want: an aim, one founding, and a far frontier that can be acted on inside the run.

**In.**

- **The world.** The star Arden, the giant planet Oro and its moons, and two outer clusters, in one plane. Each cluster is a rigid bound group (D37); the groups move round Arden in real time.
- **Ships.** Flight under continuous thrust at a chosen thrust, up to 1 g, with its propellant cost. Forces fight only where they are slow (D37).
- **Light delay.** It applies to every report and every order, including those to and from a moving seat, through one named scale (D38).
- **Detection and doctrine.** Detection by brightness at three levels, with size shown for a burning force (D52). Doctrine from a catalogue of five situations and three responses each, one accepted-odds value per region, and relief as a standing answer (D41).
- **Operations.** An aim, a force and thrust, one end condition, and dated expectations (D40).
- **Regions and logistics.** Three regions, each with one pool and a reserve. Convoys between them, fights, slow sieges, sack and the last transmission. A response budget for every settlement (D42).
- **Knowledge.** Three tiers: the truth, what each region knows, what the seat knows (D39).
- **The screen.** A desk, an order composer, the regions with their doctrine, and a list of what is expected; then a map of beliefs and a timeline (D49).
- **Opponents.** Scripted raiders with a base that can be found and struck, one trader and one passive AI empire.
- **Running between visits.** The game saves itself and catches up after being closed. It writes a visit log, an event log, a belief log and a choice log, and has developer controls for testing only.

**Out.** A paper stage and a console version (D53). Network, server, a second human, chat, research, full AI empires, the autopilot and governors' development policy, losing the seat, upkeep and store limits (a week cannot show a drain), ages and honours, inactivity, notifications and audio. A built first hour (founding from nothing, a build queue, surveys). Each one is a later stage. Views are indexed by seat from the start (3.5), so that a second seat is data when its day comes.

---

## 2. The route

| Stage | What exists at its end | Gate | The question it answers |
|---|---|---|---|
| 0. Foundations | An empty window on both platforms, with every CI gate live | — | — |
| 1. The simulation core | The universe runs, headless and under test | — | — |
| 2. Drawing | Shapes, text and a list under the finger | — | — |
| 3. Knowledge | Each place knows only what has reached it | — | Can the knowledge model keep pace? (risk 6) |
| 4. Command | The loop, played by touch on four list screens | G1 | Does the loop hold on real rules? Is any response dominated? Does the delay decide anything? Does presence still pay? |
| 5. The map and the timeline | The map of beliefs | — | — *Superseded by D183: what was built of it stands, and S5.5 is not owed.* |
| 6. The scenario and the run | A build ready for a week of play | — | — *Superseded by D183: what was built of it stands; what readies stage 7 (S6.4 to S6.6) is not owed.* |
| 7. The playtest | Two weeks of play by more than one person | G2 | *Superseded by D183: G0 and G1B replace G2, which is not owed after B.* Does anyone return unprompted? Is it readable, and does it look and feel like the game? |
| A. The overhaul's first week (2.1) | The first week at an outpost, on the base view and the rail | G0 | Do people come back? |
| B. Through the charter (2.2) | Weeks 2 to 4 of the same run, weeks 2 and 3 judged (D212), with one governed colony, convoys and the system map | G1B | Do the returns hold into week 3? |

The loop is on screen at the end of stage 4, before the map exists, so that the first played loop comes as early as an engine-drawn build allows. The map follows at once and is in the playtest.

**Superseded (D183, 8 December 2026).** Stage 7, the playtest, and its gate G2 are superseded by stage A with G0 and stage B with G1B, and are not owed after B; stages 5 and 6 go with them as far as they were not built. Their rows stay as the record. What G2 asked that neither G0 nor G1B asks is dropped, not moved; D183 lists it.

### 2.1 The overhaul's first playable A

**Decided (D124).** The tasks of stage A, the first of the overhaul's two stages (`GameDesign.md` D115; `Game/Stage-A.md` 2.8). Stages 0 to 7 above stand as they are. A builds on stages 0 to 3 and on the rule work of stage 4 (stage 7 and G2 were later superseded by D183); it replaces the list screens of stage 4 when its own are playable (D117), and G1's sweeps go on headless on the Arden scenario (D86).

| Task | Work | Done when |
|---|---|---|
| **SA.1** | The base model, in `CommonLogic` and `GameLogic`: sites, modules and levels; staffing against the Habitat cap (D98); the build queue; costs and times in `Tuning.h`, on D95's curve; the region's pool (D21, D45). | Tests: a module builds in its time; the queue continues while the game is closed, and catches up; staffing refuses past the cap. |
| **SA.2** | Research: the Lab and the tree of D108. A needs the first items: Settler ship, Deep array, Low-thrust drive, Guard ship, Dug-in defences. | Test: an item unlocks what it names and nothing else (D88). |
| **SA.3** | Ships and founding: the shipyard builds the survey ship, the settler and the guard ship; the survey operation; founding a settlement on Veil, which shares the home pool. | Tests against the flight and light-delay rules already built. |
| **SA.4** | The scenario: the Valen, Hollin, Cradle and Veil layout (D107), the start of D94, and the scripted raider scout on day 3, with at least a day of warning. | Tests (ADR-033): the layout's distances match 3.1; the start matches D94 and D128; the scout is sighted at least a day ahead and arrives on day 5, and a guard ship holds against it; the week-2 raid arrives on day 11; D120's stream offers 56±3 in 14 days, in 3.1's mix, each expiring on time; catch-up across saves gives the same state hash. |
| **SA.5** | The base view, in `NeuronClient` and `GameApp`: the lit body with its sites (D102); tapping a site opens its sheet; the queue panel and the top bar. | **Run:** on x64, and on the ARM64 tablet. |
| **SA.6** | The event rail (D92, D103): decisions, news, in flight, coming up, and next news. | To be set with the task. |
| **SA.7** | The chamberlain's hints (D118). | Test (ADR-042): a scripted newcomer on the hosted first week, who does only what the shown hints point at, reaches D50's first session, three things in flight and a standing answer, and writes the `first-session` milestone in the first sitting. Never more than two hints are shown; a hint that has left does not come back; a run restored from its save shows the same hints. **Run:** on x64. |
| **SA.8** | Tap a body to zoom (D100), within the home group, reusing the tilted map of D59. The trader's ship becomes visible on the map here, by ADR-032's plan (D140); until then a trade shows on the rail as news when the ship docks. | To be set with the task. |
| **SA.9** | Retirement (D117): the list screens, the drill and the dashboard capture, and `--desk`'s launch of the Ruler's Desk with them. The first week is already the default launch (D138). | The application smoke test in CI runs on the new screens only: its `--desk` run goes. |
| **SA.10** | The visit and return logs G0 needs: the length of each visit, and the days returned. | Three tests (ADR-038). `GameLogicTests`' `FirstSessionTests`: a first week run at speed through the run host, with a scripted player who queues builds and sends a standing answer, writes one `first-session` row to `Milestones.csv` at the moment the third thing went in flight, naming what was in flight; a run with two things in flight, or with no standing answer, writes none; and a restored run writes no second row. `GameAppTests`' `VisitLogTests`: a week of scripted visits fed through the visit tracker, the record and the file, six days of seven with one visit past midnight, gives `Visits.csv` rows with the expected lengths and local times, and pins the file's header. `Tools/G0Report/TestReport.py`, run in CI: the report on a fixture run folder in that format gives the expected days returned, visits a day, means of the first and last three days, median lengths by day and over days 1 to 4, and the first session's visit. |

Then **gate G0**, "the first week" (D116, played by the owner alone, D372):

| Gate | Pass | Change course |
|---|---|---|
| **G0** The first week, A, in real time for 7 days; whole in section 15 | Each player returns on at least 5 of the 7 days without being asked, and the visits a day hold steady from the first three days to the last three. The newcomer's condition, the first session finished with only the hints in the game, is dropped (D372). | None on a visit's length: the line of a median visit over 10 minutes on day 4 is dropped (D381). Visit length is measured, and is not a pass criterion. |

**Before SA.1 is accepted,** `Game/Outpost-Modules.md`'s open item "levels, costs and times" needs a first set of provisional values. They are tuned on G0.

### 2.2 The overhaul's first playable B

**Proposed for the owner's review, and built** from 10 December 2026 (D237); what is still to be run on the devices is `Plan.md`'s C-12. The tasks of stage B, "through the charter", the second of the overhaul's two stages (D115). Its gate is D141's, its start D142's and its scope D143's (`Game/Stage-B.md` 2.12). The questions it raised are decided by D144 to D162, and each task names the ones it builds. Every figure in a row is 3.1's, measured by the model, worked from 3.1 and marked so, or a guess.

B continues each player's own run (D142), so it builds on everything A built, and on A's save. Its first two tasks need nothing of B's: the model extended to B, which comes before any of B's figures is tuned, and the save carried forward, which comes before any task of B's changes the save.

| Task | Work | Builds on | Needs | Done when |
|---|---|---|---|---|
| **SB.1** | The tuning model extended to B, in `Tools/OverhaulTuning`, before anything of B's is tuned. It plays from day 1 to B's last day (D154), on the three visit patterns and both research orders: the charter's founding in the colony's group (D144), with Tessaly run beside it for comparison; a governor who plays the dial and the project by D147's rule; the freighter and the supply rule (D148); the governor's requests as decisions at a visit (D114); B's raids (D150); D123's options for scale (D153); and upkeep on and off (D161). It chooses B's provisional figures, each marked a guess: the freighter's cost, build time, cargo and thrust, the colony's start (D146), and the week-3 raid's strength. | `Model.py`, `Tables.py` and their README; `Game/Outpost-Modules.md` 3.1 | — | `Model.py` prints B's checks: the day each run founds its colony; the empty visits in week 2 and in week 3, D141's measure; decisions a visit and the longest visit, under 10 minutes (D10); and each raid's harm. `Game/Outpost-Modules.md` 3.1 gains B's tables, chosen or measured as A's are, and the owner sets D150's raid and D153's curve on its run. |
| **SB.2** | The save carried forward (D142). Universe format 13, and the stated rule for loading a save of format 12: it is read by format 12's loader and lifted. B's new state starts empty: no colony, no freighter, no convoy between groups and no plan. B's scripted content (D150) is added as a new run would have it; D160's second body is in new runs only (D248). Anything derived from a figure B retunes (D153) is derived again from the levels, as a store's limit already is. The run file's clock anchor follows D155. 3.7 and ADR-006 change with it, and after it B extends format 13 in place until a format-13 save leaves the repository, as A did with 12. Writes an ADR. | ADR-006's format-12 sections; ADR-029's pool limit; ADR-033's `SystemKind`; ADR-035's `HostedRun::Restore` and `SavedSystem`; ADR-015's run folder and `GameApp::RunFile` | A's format fixed: the build G0 is played on | Tests: a format-12 save written by G0's build on day 7 of a first week, kept as a fixture, loads into B's build, is saved as format 13 and loads again to the same state hash; from there, running to a time, and saving, loading and catching up to it, give the same hash (ADR-005); formats 11 and 14 are refused, read as 12 and 15 by the note of 9 December below. |
| **SB.3** | The charter and the far founding (D90). The Governor's charter lifts `SendRefusal::OutsideHomeGroup` for the settler. A founding in another bound group makes a region of its own (D37), with its own stores (D21) and a governor of the temperament chosen when the settler is sent (D156). The colony's outpost is the governor's: the seat's Build and CancelBuild are refused there (D101). The group is Marrow (D144): at 0.6 AU and 5 light-minutes, a 0.3 g settler reaches it in 4 d 1 h (measured), and it is founded between day 19 and day 23, the settler waiting days after the charter for propellant (SB.1's model, D212). Tessaly, at 34.8 AU, takes the settler 30 d 19 h (measured), past B's end. | ADR-031's `IsUnlocked` and `GovernorsCharter` (`CommonLogic/ResearchTree.h`); ADR-032's settler, `SendRefusal` and `FoundingDone`; ADR-011's `GameLogic::Governor`; ADR-029's outpost; ADR-033's Valen layout | SB.2; D144, D145, D146 and D156 | Tests: without the charter the settler is refused; with it, it founds at the colony's body after `FOUND_BUILD_DAYS`, in a region with its own stores, under a governor of the chosen temperament; the colony's report reaches the seat after its light delay, by D145's rule; a Build from the seat to the colony is refused. |
| **SB.4** | The freighter and convoys between groups (D21, D45). Shipyard 3 builds the freighter once Freighter is researched (3.1, D108). A convoy is ADR-011's, between the two regions: loaded from above the store's reserve, paying its flight (D45), a hull of no strength as one point of strength (D215, which also charges the survey ship's flight to Marrow, D192, free in A), and met only at the ends of its flight. A region's supply rule ships what lies above its keep (D148), days of its own output and never under the reserve (D216), and an empty freighter returns to where it was sent from (D217): D45's policy for a full store, which D127 deferred to B. With no rule set, home loses it as in A. Escort follows D149. | ADR-011's `Convoy` and `ConvoyRoute` (event kinds 16 to 18); ADR-012's Escort aim; ADR-032's `ShipKind`, `Shipyard` and berths; ADR-031's `IsUnlocked` | SB.3; D148 and D149 | Tests: the freighter is refused below Shipyard 3 and without Freighter; a convoy from home lands its cargo at the colony after its flight; a store above its keep under a supply rule ships the surplus rather than losing it; home with no rule loses it, as in A. |
| **SB.5** | The governor's plan (D110, D112), and its orders from the seat. The governor builds on its colony by the plan: the project first, then the dial (D147), keeping the supply rule's reserve. The plan is a new order kind, sent to the colony's governor and landing after the light delay, as Build does; the plan in force is reported back, and the seat reads it as sent and as confirmed. | ADR-034's order and report pattern (`OrderKind`, `OrderResult`, `OutpostReport`); `CommonLogic::RefusalFor`, which the governor asks as the seat does; ADR-029's `Universe::OrderBuild`; ADR-011's `Governor::Assess` | SB.3; the supply rule after SB.4; D147 | Tests: a plan lands after the light delay and not before; on grow the governor queues the economy, and on arm Defences and then guard ships, with the project's next level first when the stores can pay; every build it makes passes `RefusalFor`; the plan in force reaches the seat. |
| **SB.6** | The temperament and the requests (D111, D114, D51). A temperament is a preset of the colony's doctrine defaults, its accepted odds and its governor's default answers, and of how readily it asks. A request is drafted by the governor and arrives at light speed as a drafted operation: reinforcements as a Reinforce operation, goods as a convoy (SB.4), a change of project as a plan (SB.5), and permission to found (D160). Each is a decision card on the rail, to send, alter or refuse. | ADR-011's doctrine, situations and the governor's default; ADR-012's `OperationPlan`; ADR-013's drafted request (D51); ADR-030's `RailCards` | SB.4, SB.5 | Tests: each temperament sets its preset; each request is drafted when its condition holds, and heard after the light delay; send, alter and refuse each do what they say. **Run:** on x64 and on the ARM64 tablet, a request is sent, altered and refused from the rail. |
| **SB.7** | Replacing a governor by travel (D113). A ship from home carries a new governor and its temperament (D156, D157). Until it lands the old governor keeps the colony; when it lands, the new temperament's preset replaces the old. | ADR-032's `ShipErrand` and `SendShip`; ADR-011's `Governor`; SB.6's temperament | SB.3; SB.6 for the temperament; D157 | Tests: nothing changes at the colony before the ship lands; on landing the temperament changes; a ship lost on the way leaves the old governor in place. |
| **SB.8** | The system map (D91, D93, D99, D105). The home group bright and live; far places faded and drawn as last reported, with an age stamp, and what no report covered drawn as an outline marked "not heard since" (D93), of which D176 brought the fade and the age stamp into A (ADR-040); contacts in the four states of a track (D105); freighters, convoys and the player's ships drawn as SA.8 draws the trader's ship (D140; ADR-032, "The trader's ship on the map: the plan for SA.8"). SA.8's tap-to-zoom (D100) reaches beyond the home group. The game opens on the map once a far colony is held (D91). | ADR-017's map view; ADR-021's tilted map; ADR-009's tiers and `PlaceView`; SA.8's zoom; ADR-035's `Client::SystemOf` | SA.8; wired after SB.3, and begun before it on a fixture, as ADR-030's base view was | Test: the fade follows the age of the seat's report, never the truth (ADR-009). **Run:** on x64 and on the ARM64 tablet. |
| **SB.9** | The far colony's planet screen (D101, D102). Drawn as last reported (D93), with the plan only: the dial, the supply rule and the project, each change sent as SB.5's order, and the plan shown as sent and as confirmed. No site takes a build there. | ADR-030's base view and `BaseFeed`; ADR-034's report; SB.5's order | SB.5, SB.8 | Test: no site of a governed colony offers a build. **Run:** on x64 and on the ARM64 tablet. |
| **SB.10** | B's threats, and the retune of scale (D123, D137). B's raids in Valen, sized on SB.1's run (D150, D213: strength 1, launched on day 24), and the scale the owner set on it (D153, D214: the flatter Mine curve), in `Tuning.h`. A carried A save gains them by SB.2's rule. | ADR-014's raid plans; ADR-033's Valen raid plan and its `ApplyRaidPlan` overload; ADR-032's walls; ADR-010's sieges and sacks | SB.1; D150 and D153; SB.3, and SB.6 for reinforcements | Tests, as ADR-033's: each raid is sighted at least a day ahead and arrives when SB.1 says; a colony that neither digs in nor is reinforced is besieged and sacked, and one that does either holds. |
| **SB.11** | The chamberlain's hints for B's firsts (D118): the charter, the first far report, the first request and the first convoy. | SA.7 | SA.7; the task each hint names | To be set with the task. |
| **SB.12** | The logs G1B needs: SA.10's returns and visit lengths, counted by week through B's last day; the visits with no decision in each week, the model's measure; the day the colony was founded; each request sent, altered or refused; and the pause between builds (D155). | SA.10; ADR-015's run folder and `Visits.csv`; ADR-019's filling of the logs | SA.10 | Test: a run at speed writes returns and empty visits by week, and the owner can read weeks 2 and 3 from them. |

**The format, 9 December 2026.** Universe format 13 was taken by D193's moons (ADR-006, "Universe format 13: moons"), so the build G0 is played on writes 13. SB.2's "format 13" and "format 12" read as the next format after the one G0's build writes, and that one: B lifts a format-13 save, and refuses the formats either side of the two it reads. ADR-006 already says so.

**What can run in parallel.** SB.1, SB.2 and SB.12 can start at once, and SB.8 as soon as SA.8 lands, on a fixture. SB.3 waits for SB.2. After SB.3, SB.4, SB.5's dial and project, and SB.7's travel can run side by side; SB.5's supply rule waits for SB.4, and SB.6 for both. SB.9 follows SB.5 and SB.8; SB.10 follows SB.1 and the owner's settings on its run; it was built before SB.6, whose reinforcement request it gives a threat to answer, and its test of a reinforced colony sends a guard ship directly. SB.11 follows the tasks its hints name.

Then **gate G1B**, "through the charter" (D141):

| Gate | Pass | Change course |
|---|---|---|
| **G1B** Through the charter, B, in real time through weeks 2 and 3 of the run A began, and week 4 measured (D212); whole in section 15 | Each player returns on at least 5 of 7 days without being asked, through week 2 and through week 3, as G0 asks of week 1; and each player founds a governed colony by day 28. | D158: more than about 1 visit in 5 empty in week 2 or in week 3 sends the stream of opportunities and the governor's requests back for revision before more is built. The empty visits of week 2, about 1 in 10 in the model (3.1), are checked against SB.12's logs, and are not a pass criterion. |

---

## 3. Architecture

### 3.1 Solution and projects

The projects are the owner's (4 December 2026) and are recorded in [ADR-001](ADR/ADR-001-Projects-Edges-And-Namespaces.md): three engine libraries and three game-logic libraries, each split into shared, client-only and server-only, and one executable.

| Project | Kind | Namespace | May reference | Holds |
|---|---|---|---|---|
| `NeuronCore` | static library | `NeuronCore` | — | Engine code both halves use: `WindowsHeaders.h`, the QUIC transport ([ADR-003](ADR/ADR-003-Microsoft-Packages-And-MsQuic.md)). |
| `NeuronClient` | static library | `NeuronClient` | `NeuronCore` | The window, the D3D12 device and frame, 2D shapes, text, pointer input and the interface kit. It knows nothing of the game (R9). |
| `NeuronServer` | static library | `NeuronServer` | `NeuronCore` | Engine code only a server uses. Empty in stage 0. |
| `CommonLogic` | static library | `CommonLogic` | `NeuronCore` | The rules both halves need: time, positions, flight, light delay, the catalogue, what a place knows (`PlaceView`), the desk and ledger models, and the messages between the halves. |
| `GameLogic` | static library | `GameLogic` | `CommonLogic`, `NeuronServer`, `NeuronCore` | The world as it truly is (`World`), the event queue, sensors, fights and sieges, the scenario, the raid plans and saving. |
| `GameApp` | static library | `GameApp` | `CommonLogic`, `NeuronClient`, `NeuronCore` | The client: the loop, the wall-clock seam, the screens, the logs and the developer controls. |
| `VectorZero` | Windows executable | — | all six | `wWinMain`, which runs the client and the server in one process. |
| `<Library>Tests` | native unit-test DLL, one per library | `<Library>Tests` | its library and what that library may reference | The tests of that library. `CommonLogicTests` and `GameLogicTests` hold the bulk, including the generated fortnights of S4.11. |

The solution is `VectorZero.slnx` at the repository root, built with Visual Studio's MSBuild. The edges run one way, and the client half (`NeuronClient`, `GameApp`) never references the server half (`NeuronServer`, `GameLogic`): only the executable joins them. `Build/CheckProjectFiles.py` fails any other edge.

**Where the rest of this plan says** `Engine`, read `NeuronClient`; `Simulation`, read `CommonLogic` for what the client also needs and `GameLogic` for what reads the truth; `Client`, read `GameApp`. A type that reads `World` belongs in `GameLogic`; everything else the client must see belongs in `CommonLogic`.

`GameApp` owns the client half and `GameLogic` owns the `Universe`, the class that runs the simulation; in the MVP both run in `VectorZero.exe`, and the client talks to the server only through message types in `CommonLogic`. The desk and the ledger (3.5) are models in `CommonLogic`, not code in a screen, so that every figure a screen shows is worked out in one place and can be tested without a window.

**The Windows header.** `NeuronCore/WindowsHeaders.h` is the one header that defines `NOMINMAX`, `WIN32_LEAN_AND_MEAN`, `NOMCX`, `NOSERVICE` and `NOHELP` and includes `<windows.h>` (`AGENTS.md` section 4). Any library may include it (ADR-001); none includes `<windows.h>` directly.

### 3.2 Time

- **Sim time** is a `std::int64_t` count of milliseconds since the run began, wrapped in a strong type `SimTime`, with a `SimDuration` beside it. It never holds wall time.
- **The wall-clock seam.** `Client::WallClock` is the only code that reads the system clock. It maps wall time to sim time through an anchor stored in the save: the run's start, in wall time and as a sim time. At 1 : 1 that is plain subtraction. The speed switch moves the anchor and marks the run as not counting.
- **Display.** Sim time is shown as local clock time and weekday, because the game runs at 1 : 1. The scenario starts on "Monday 07:00", which is the next local Monday 07:00 after the run is created.
- **The delay scale.** Every light delay passes through one function and one value, `LIGHT_DELAY_SCALE_HUNDREDTHS` (100 is the real speed of light; 0 switches the delay off; 500 is five times the delay). A run records its scale in every log. A run at any scale but 100 is a comparison arm and is marked as one (D38).

### 3.3 Space and motion

- **Positions** are `Vec2` of `double` in metres, in one plane (D28). At 1,000 AU a `double` resolves about 3 cm. The renderer subtracts the camera position before converting to `float`.
- **Bound groups are rigid (D37).** A group is a parent body and what is bound to it: Oro and its moons; the Vesper cluster; the Pale. Inside a group the simulation holds a listed separation for each pair of settlements, and those do not change. The group's centre moves round Arden on a circle: a radius, a period and a phase at sim time 0, so its position is a formula of time and nothing is stepped. The moons of the picture still circle Oro; that is drawing, and no rule reads it.
- **A journey inside a group** takes `2·√(d / a)` for the pair's listed separation `d`, whatever the date.
- **A journey between groups** is a straight line in Arden's frame, from the centre of the group it leaves to where the centre of the destination group will be on arrival: accelerate to the midpoint, turn and brake. The arrival time is found by bisection on `T = t0 + 2·√(|P(T) − start| / a)`, which is monotonic for every thrust in the game. The profile also allows burn, coast, brake, which raiders use to arrive dark.
- **The approaches.** A force in flight between groups is in the approaches for the first and last `APPROACH_DURATION_HOURS` (24) of its flight. A journey inside a group is in the approaches throughout. Forces meet only at bodies and in the approaches (D37). A force on a scouting operation does not brake: it passes through, looks, and can neither fight nor be fought.
- **Propellant** is charged on the whole force: strength × `Δv / 910 km/s`, where `Δv = 2·√(d·a)`, rounded to a tenth of a unit and never less than a tenth. A journey inside a group has a listed cost per point: 0.2 at more than 0.3 g, 0.1 at 0.3 g or less. Section 12 has the tables. Linear in `Δv` is a playtest choice; D22 allows a steeper curve.
- **Who pays.** A move is paid from the pool of the region the force leaves. An operation that returns is charged for both legs when it leaves. With an empty pool a region's industry stops and its forces do not move.

### 3.4 Light, sensors and messages

- **Arrival at a moving receiver.** A message emitted at position `E` and time `te` arrives at the first `t` with `|R(t) − E| = c·(t − te)`, with the delay scaled as 3.2 says. It is solved by fixed-point iteration, `t ← te + |R(t) − E| / c`, which converges in a few steps because every receiver in the game moves far slower than light. Times are rounded up to the next millisecond.
- **What a sensor sees.** It sees each ship where the ship was when its light left: the retarded position, solved the same way in reverse. A track's age runs from when the light left the ship.
- **Three levels of brightness.** Hard burn: more than 0.3 g. Low burn: 0.3 g or less. Coasting: the drive is off. A burning contact also shows its strength within a band of one point either way, because what is seen is strength times thrust (D52). A coasting contact shows neither.
- **Sensor sweeps** are periodic events, every 10 s of sim time per sensor. A sweep changes a track only when something changes: a contact appears, disappears or changes its burn. Each change is one message to the view of the sensor's region, and from there to the seat. Stage 3 measures the cost for a neighbourhood of twenty empires (risk 6); if it fails, sweeps move to computed entry and exit times.
- **Every deed is a message** (D15): reports, track changes, orders, operations, doctrine changes, acknowledgements and offers. A `Message` carries its kind, its payload, the position and time it was emitted, its sender and its recipient. Delivery is an event in the queue.

### 3.5 Truth, place and seat: the one hard boundary

The client never sees the true state (D5, D39; `GameDesign.md` 4.5 and 10).

- `Simulation::World` holds the truth. It is internal to `Simulation` and its tests.
- `Simulation::PlaceView` holds what a place knows. There is one for each region and one for the seat, each an observer whose position is a function of time. A view holds:
  - tracks, one record per contact, changed only by messages: the observed position, the velocity, the burn level, the strength band, the time the light left, the time received and the source;
  - the last report on each of the player's own forces, convoys, settlements and pools, with its age;
  - for the seat: the desk and the ledger.
- A local commander, a doctrine trigger, an act-by moment and a raider read the view of their own region, never `World` and never the seat's view. "Doctrine will apply at 07:42" reaches the seat as the commander's own estimate, in a message.
- `Simulation::Universe` is the facade: `AdvanceTo(SimTime)`, `View(SeatId)`, which returns `const PlaceView&`, `Draft(SeatId, order)` and `Submit(SeatId, order)`. Views are indexed by seat from the start, so a second seat is data when its day comes.
- **Enforced, not trusted.** `World` lives in `GameLogic`, which `GameApp` and `NeuronClient` may neither reference nor include from (ADR-001). `Build/CheckProjectFiles.py` fails any such edge or include directory, from stage 0 on.

**A track has one of four states (D49),** and the state is worked out in `Simulation` by one rule:

| State | When | What is shown |
|---|---|---|
| Held | Burning in view | Its position and course. Once it has turned round at the midpoint: its destination and its hour of arrival |
| On rails | Gone dark inside the low-burn reach of a sensor that was watching it | Its line, inside a corridor that widens with age by the uncertainty of when the drive cut (up to one sweep) |
| Bounded | Dark where only a hard burn would have been seen | A radius of `½·a·age²`, with `a` the low-burn ceiling of 0.3 g |
| Lost | Outside all cover | "Lost since" and its last position; no geometry |

For every state the view also holds the earliest time the contact can arrive and stop at each of the player's settlements: `√(2d / g)` for a contact of unknown speed, the flight time from rest for one seen at rest. That time is what the desk shows first.

The player's own ships are beliefs too. Each is shown at its last reported position, then extrapolated along the plan the seat last heard of, and is marked "presumed" from the moment an order should have landed until it is acknowledged.

**The desk** is the seat's first page. It has four groups, in this order:

1. **In motion.** The player's operations, each with the next report due and when. A report past its time is marked overdue.
2. **Decide.** Situations an order can still reach, sorted by when the order must leave. A situation whose window is shorter than a waking gap (`SHORT_WINDOW_HOURS`, 6) is not listed here: it is doctrine's from the start, and appears below with "keep or change".
3. **Handled by doctrine.** One line per region, opening to its reports. A threat whose contact could have arrived, with no siege heard, reads "Watch: no siege heard" here (D60). A report of applied doctrine and a last transmission always open in full, and each says what the other answers would have done, from what that report itself observed.
4. **Optional.** Opportunities, each an operation already filled in.

The desk ends with one line: "nothing known needs you before 19:40", the earliest moment of the first two groups.

**The ledger** is how a distant report is read: rows of "there" and "here", each marked *known* or *not yet heard*, then what an order sent now would still reach ("still in reach: lands 12:05, 14 h 28 min before it can fall") and what it would not ("too late"). An order's path has four named moments: *lands*, *acknowledged*, *done*, *result known*.

The Farpoint example, used in the tests and at both gates. The seat is at Halla, five light-hours from the Pale, and it is Tuesday 07:05. Times are to the minute and rounded down, as the game draws them, and leave out the day when the moment falls today (the owner's answer of 5 December 2026).

| There | Here | | |
|---|---|---|---|
| 02:00 | 07:00 | Contacts at 20,000 km, drives off | known |
| 02:00 | 07:00 | Doctrine answered: stand to | known |
| from 02:33 | from 07:33 | They can have arrived | not yet heard |
| from 03:33 | from 08:33 | Doctrine answers the assault | not yet heard |
| 12:05 | sent 07:05 | An order sent now lands | still in reach: 14 h 28 min before Farpoint can fall |
| | 17:05 | Earliest its result can be known | |
| from Wed 02:33 | from Wed 07:33 | Earliest Farpoint can fall, and be heard to have fallen | |

For the first answers an order would have had to leave Halla on Monday at 20:59, five hours before anything was seen: too late. The order that matters is still in reach: the Pale Guard, 3.1 hours from Farpoint.

### 3.6 Events and reproducibility

- The simulation is a queue of events ordered by `(time, sequence number)`. `AdvanceTo` pops events until the next one is later than the target time. Thresholds, such as a reserve falling under 10 days, are scheduled as events at the predicted time, and an order that replaces a plan cancels the events that plan had predicted.
- **State is held in integers** and changes only inside events: strength in whole points, pools and propellant in tenths of a unit, time in milliseconds. A pool is a value, a rate and the time of its last event; it is never rebased between events, so a run saved and reloaded cannot drift from one that was not.
- **Randomness** comes from one in-house PCG32 generator, seeded per run and saved with the state. It is the published algorithm, not a dependency. Nothing reads `std::random_device`, addresses or the wall clock.
- **The guarantee for the MVP.** Within one build on one machine, running continuously to time `T`, and saving, closing, loading and catching up to `T`, give the same state, bit for bit. A test holds that true from stage 1. The same results across x64 and ARM64 are **not** promised, and nor is a fully deterministic core (R16). A run may move between the desktop and the tablet through its save: the state travels, never a replay.

### 3.7 Saving

A versioned binary format: a magic number, a version, the whole `World`, every `PlaceView`, the state of the random generator, the clock anchor and the delay scale. It is written to the run folder as `Run.sav` through a temporary file and a rename, at the end of every visit, every 10 minutes while the game is open, and on exit. The run folder is `%LOCALAPPDATA%\VectorZero\Run` unless `--run <folder>` names another, so that one run can live in a folder both devices reach. Since D138 that is the Ruler's Desk's folder, behind `--desk`; the first week, the default launch, keeps its run in `%LOCALAPPDATA%\VectorZero\FirstWeek` (ADR-035). A loader refuses a version it does not know. There is no migration in the MVP: a new version starts a new run. Stage B is the one exception: it loads the first week's format-12 saves into its own format 13 (D142, SB.2). Beside `Run.sav` and the logs of 3.8, a developer's reveal of the truth writes `Truth.log` there (3.8).

### 3.8 The run: logs and developer controls

Both live in `Client`.

- **The logs** are written to the run folder (3.7): `Visits.csv`, `Choices.csv`, `Events.log` and `Beliefs.log`. Section 15 lists what each holds. A visit begins when the window gains focus after 5 minutes away, and ends when it loses focus, is minimised or has been idle for 5 minutes. At the end of a visit the build asks two things, one tap each: "did you want this visit?" and "do you want the next one?". A visit that ended while the window was not in front asks when the player next looks; the desk also has an "End visit" button, which ends the visit there and then and asks at once (the owner's answers of 5 December 2026). A visit counts as idle after 5 minutes without input. Decided with ADR-015 (the owner's answers of 5 December 2026): the first visit begins on the first focus; losing focus ends a visit only after 5 minutes away, and the visit then ends when focus was lost; an idle visit ends at its last input; closing the client ends the visit; questions superseded by a later visit are recorded unanswered; "Not now" keeps whatever was answered.
- **Developer controls** sit behind `--dev`: speed ×1, ×60 and ×3600; jump ahead; a new run; the delay scale; a generated raid plan from a seed; and a reveal of the truth. Any use marks the run as not counting, in `Visits.csv`. The reveal draws nothing: the client asks the server, through the run host, to write the true state at that moment into `Truth.log` in the run folder, beside `Events.log`, and the client never reads it (3.5). The writer is server code. The developer page is opened with the 9 key, and by a button on the desk for touch (the owner's answers of 5 December 2026). A run at a delay scale other than 100 is a comparison arm and is marked as one. Decided with ADR-015: the delay scale is fixed when the run starts; a run started from the developer controls never counts; jump ahead is 1 hour or 1 day.

### 3.9 Drawing

- **Frame.** A flip-model swap chain with two frames in flight, one fence, and a per-frame upload ring for instance data. There is no multisampling: edges are smoothed by signed distances in the pixel shader. The frame is redrawn on input and on events, not continuously: a desk that has not changed costs no power.
- **Shapes pipeline** (`Engine/Shader/ShapeVS.hlsl`, `ShapePS.hlsl`): instanced quads for filled and rounded rectangles, circles, rings and lines of any width, each smoothed by a signed distance.
- **Text pipeline** (`Engine/Shader/TextVS.hlsl`, `TextPS.hlsl`): quads sampled from an R8 glyph atlas.
  - DirectWrite lays the text out and wraps it, through `IDWriteTextLayout`.
  - A custom `IDWriteTextRenderer` collects the glyph runs.
  - Missing glyphs are rasterised to grayscale coverage by DirectWrite's glyph-run analysis (`IDWriteGlyphRunAnalysis`) and copied into the atlas.
  - The font is Segoe UI, which is a system font and so ships nothing.

  This is the D31 choice.
- **Libraries linked:** `d3d12`, `dxgi`, `dwrite` and `setupapi`, all from the Windows SDK (R14).
- **Window.** Opens borderless full screen; F11, Alt+Enter and (from the interface kit) a button for touch switch to a resizable window and back. It is per-monitor DPI aware, version 2, set in code and not through a manifest. When the device is lost, the game saves, says so in a message box, and exits; recovering the device is not in the MVP.
- **Sizes.** The interface scales with the DPI. A touch target is never smaller than 9 mm, whatever the size of what is drawn on it, and body text is never smaller than a 3.5 mm em. A millimetre is a physical one where the display reports its size, and never smaller than Windows' scale makes it (ADR-008). There are three size classes: one column under about 180 mm of width, two panes up to about 290 mm, three above. The one-column layout is designed first.

### 3.10 Input and interface

- **Pointer input.** `EnableMouseInPointer(TRUE)` routes the mouse through `WM_POINTER`, so touch and mouse share one path. `Engine::GestureRecognizer` turns pointers into tap and pan; long-press exists and is never the only way to reach anything; pinch arrives with the map (stage 5). On the desktop the arrow keys, 1 to 3, Enter and Esc work everything. There is no text entry anywhere.
- **The interface kit** lives in `Engine` and is immediate-mode: panel, label, button, toggle, a single-choice group, a paged list whose rows wrap, tabs and a grid. Nothing in it knows the game. Colour never carries a meaning alone.
- **Screens** live in `Client`, one class per screen, each with its own file. The loop is first played on four screens of lists (stage 4), each drawing a model that `Simulation` works out; the map and the timeline follow (stage 5):

| Screen | Content |
|---|---|
| `DeskScreen` | The desk of 3.5. An opened entry shows the report, the ledger, and the responses with "make standing for this region". |
| `OrderComposer` | An operation: aim, force, three thrust buttons (each with its arrival time, its propellant and from how far it is seen), the end condition, the expected reports, and what its absence leaves without relief. |
| `RegionsScreen` | The regions on a ladder of light-time from the seat. Each row: the pool with the age of its figures, the settlements with their response budgets, the forces, and the region's doctrine with its accepted odds. A doctrine change in flight shows "in force there" and "confirmed here". |
| `ExpectedScreen` | What is expected and when, grouped as today, tomorrow, this week and later. |
| `MapScreen` | Orbits and bodies, the seat, own ships along their plans, and tracks in their four states. Three fixed framings, then free zoom. A scale bar in AU and in light-time. |
| `TimelineStrip` | Two linear strips, the next 24 hours and the next 14 days: arrivals, completions, act-by moments, orders in flight and reports due. |

**Redesign (D58).** These screens are being redesigned to [Archive/Interface.md](Archive/Interface.md): a Briefing in place of the desk, Regions with a Standing orders page, and What's coming in place of `ExpectedScreen` and the strips. The tasks are S4.12 to S4.19. The owner approved it on 5 December 2026; on a phone the map becomes a tab (ADR-017, amended).

On a screen narrower than about 180 mm the screens stack as a sequence (desk, then entry, then map) instead of standing side by side. With three panes the map is the third, beside the desk and its entry. With two, the desk and its entry stay side by side and the map follows them in sequence, reached by a Map button or the 4 key and left by Back (the owner's answer of 5 December 2026, ADR-017).

### 3.11 When doctrine applies

This is the rule that decides whether a situation comes to the player or to the local commander. `GameDesign.md` 5.1 leaves it open. The plan fills it with one rule for every distance, so that near and far need no separate case.

- Every situation has an **act-by** moment: the latest time the local commander can still respond, as that commander estimates it from its own region's view.
- The commander waits until act-by for an order. If one has arrived, the commander carries it out. If not, the commander applies the region's standing answer, or the governor's default when there is none.
- The desk offers the situation as a decision when an order sent now would arrive before act-by and the window is at least `SHORT_WINDOW_HOURS`. Otherwise it is doctrine's, and the desk says so.
- An order that arrives after its situation is over lapses, and reports that it did (D41). An order that arrives while the situation still stands replaces what was done, from the moment it arrives.

| Situation | Act-by (playtest value) |
|---|---|
| Unknown contact inbound | when the contact is predicted to be 2 hours from the settlement, or at once if it is closer |
| Settlement under assault | 1 hour after the siege clock starts |
| A settlement of the region is threatened | at once for "relieve at once"; when the clock starts for "relieve when the clock starts" |
| Convoy threatened | when the convoy is 2 hours from the approach the threat is in |
| Supply running low | when the reserve equals the flight time of an emergency run plus one day |

This is a design default made to unblock the build, and it is marked for the owner to confirm at the debrief of G0 (D183: G2's debrief is not owed).

### 3.12 Where values live

All playtest values are kept in `Simulation/Tuning.h` as `inline constexpr` constants with their units in their names (R3, R6): sensor reach, act-by margins, siege clocks, costs, build times, the delay scale, and the guard rule (section 13), which is decided (D54) and kept as a value so that its alternative can be tested. Changing a value is a one-line PR that names the finding behind it.

---

## 4. Stage 0: Foundations

**Goal.** An empty window on both platforms, with every CI gate live.

| Task | Work | Done when |
|---|---|---|
| **S0.1** | `Build/CheckFormat.py`: runs clang-format over every hand-written `.h` and `.cpp`, skipping `CompiledShader/`. Takes `--fix` and `--clang-format <exe>`, as the CI step already passes. | It passes on the tree and fails on a file deliberately misformatted. |
| **S0.2** | `VectorZero.slnx` with the six libraries of 3.1 and their six test DLLs (each with `SuiteSmoke`); every setting in `AGENTS.md` section 3 for Debug and Release, on x64 and ARM64; `pch.h`, `WindowsHeaders.h`, and functional filters. Add the project folders to `HeaderFilterRegex` in `.clang-tidy`. **ADR-001:** projects, edges and namespaces (3.1). **ADR-003:** Microsoft's NuGet packages, and MsQuic in `NeuronCore`, proved by a test that opens and closes the MsQuic table. | Both platforms build through the solution, and every suite runs. |
| **S0.3** | `Build/CheckProjectFiles.py`. It checks R2 affixes, R7 file names and registration in both `.vcxproj` and `.filters`, R11 spellings, flat directories and the two shader folders, shader names, functional filters, and that Debug and Release, and x64 and ARM64, agree except where `AGENTS.md` section 3 allows. It also checks the edges of ADR-001, which keep the client half from reaching `GameLogic` from the start. | It passes on the tree, and fails on a planted fault of each kind. |
| **S0.4** | `Build/RunClangTidy.py`. It builds each command line from the project's settings, runs with `--driver-mode=cl` and the pinned version, and fails on any finding. | It passes on the tree, and fails on a planted naming fault. |
| **S0.5** | In `NeuronClient`: the window, the D3D12 device and the swap chain. In `GameApp`: the loop that clears the window to a colour, redrawn only when asked. The `VectorZero` executable: opening borderless full screen, resizing, DPI, F11 and Alt+Enter, and the device-lost path. **ADR-002:** window and presentation (3.9). | **Run** on x64 and on the tablet: the game opens full screen, switches to a window and back, resizes, and closes cleanly. |
| **S0.6** | Remove from `.github/workflows/build.yml` the guards whose inputs are now there for good: the checker scripts and the solution (`AGENTS.md` section 6). | CI is green on both legs with every step running; none is skipped. |

---

## 5. Stage 1: The simulation core, headless

**Goal.** The universe runs, under test, with no graphics.

| Task | Work | Done when |
|---|---|---|
| **S1.1** | `SimTime`, `SimDuration` and the formatting of clock time. `Tuning.h` started. | Tests on arithmetic and formatting. |
| **S1.2** | `Vec2`, `Orbit`, `BoundGroup`, `StarSystem`: the Arden layout of section 12, with the listed separations inside each group. **ADR-004:** units, time, the flat world, rigid groups and their frames (3.2, 3.3). | A test derives every delay and every journey time in section 12 from the layout, at the start of the run and on day 14. Inside a group the two days give the same figures. |
| **S1.3** | `Flight`: journeys inside a group and between groups, the burn–coast–brake profile, the approaches, and propellant (3.3). | Tests reproduce both tables of section 12 to a tenth of a unit and a tenth of a day; the solver converges for every pair of groups at 1 g, 0.3 g and 0.1 g at a hundred departure times; a journey's time inside a group does not depend on the date. |
| **S1.4** | `EventQueue` and the `Universe` skeleton with `AdvanceTo`. **ADR-005:** reproducibility within one build; integer state (3.6). | Tests: order of events, ties broken by sequence, an event scheduled in the past is rejected, a cancelled event does not fire. |
| **S1.5** | `LightDelay`: arrival at a moving receiver, the retarded position, and the delay scale. | Tests: the Earth–Moon distance gives 1.28 s; a receiver moving at 1 g converges within 5 iterations; the retarded position is right for a ship in flight; at scale 0 every delay is zero and at 500 every delay is five times as long. |
| **S1.6** | `Random`: PCG32 with its seed. | A test against the published reference sequence. |
| **S1.7** | `SaveArchive`: write and read, with version checks. **ADR-006:** the save format (3.7). | Tests: a round trip leaves the state unchanged. **The catch-up test:** a run straight to day 14, against a run saved and reloaded at day 3 and day 9, gives the same state hash. |

---

## 6. Stage 2: Drawing

**Goal.** Text and a list under the finger, on both platforms.

| Task | Work | Done when |
|---|---|---|
| **S2.1** | The frame, the upload ring and the shapes pipeline, with shaders compiled into the executable through `FXCompile` (3.9). Redraw on input and events. | **Run:** a test card of every shape at 100%, 150% and 200% scaling, with smooth edges on both platforms; the GPU idles while nothing changes. |
| **S2.2** | Text: the DirectWrite format and layout, the glyph-run collector, the atlas rasterised by DirectWrite's glyph-run analysis, and the text pipeline. **ADR-007:** text rendering. | **Run:** paragraphs wrap, glyphs are crisp at every scaling, and the frame time is recorded with 2,000 glyphs on screen. |
| **S2.3** | `GestureRecognizer` and `WM_POINTER` handling: tap, pan, long-press; keys. | Tests turn recorded pointer sequences into gestures. **Run:** pan on the tablet, drag and wheel on the desktop. |
| **S2.4** | The interface kit (3.10), with the three size classes and the two minimum sizes. | Tests on layout and hit testing, including a 3 mm mark with a 9 mm target. **Run:** a paged list of thirty wrapped entries under the finger at one column and at two panes. |
| **S2.5** | Precision and framings: a camera that holds its position in `double`, and three fixed framings (a neighbourhood, two regions, the whole system) with orbits, bodies and labels. | A test: at 36 AU with a view 100 km wide, two points 1 m apart are drawn apart. **Run:** each framing shows Arden's bodies moving in real time with nothing jittering. |

---

## 7. Stage 3: Knowledge

**Goal.** Each place knows only what has reached it, and nothing outside `Simulation` can see more.

| Task | Work | Done when |
|---|---|---|
| **S3.1** | `Sensor` and brightness: reach for each level, sweeps that emit only changes, retarded positions, the strength band of a burning contact (3.4). | Tests: a hard burn is seen at 10 AU by the Home array; a coasting ship is unseen at 300,000 km and seen at 150,000 km; a contact that burns steadily for a day produces one message, not thousands. |
| **S3.2** | `Message` and its delivery to a moving place; track changes relayed from sensor to region to seat. | A test: a raider sighted by Vesper Works reaches Vesper's view at once and the view of a seat at Halla 20 ± 2 min later. |
| **S3.3** | `PlaceView`, keyed by place and indexed by seat: one for each region, one for the seat. **ADR-009:** the three tiers and their check (3.5). | Tests: Vesper's view holds a contact the seat's view does not yet hold; a second seat added as data has its own view. |
| **S3.4** | `Track`: the four states, the corridor, the bound, and the earliest arrival at each settlement, by one rule (3.5). | Tests: the state of a contact that burns, turns round, goes dark inside cover, and leaves cover; the earliest arrival for a dark contact first seen at 20,000 km is 33.7 minutes. |
| **S3.5** | `Order`: draft and submit; the order travels, is carried out on arrival and acknowledged; `Draft` works from believed positions and returns the four moments. | A test: an order to the Pale gives "result known" 10 hours after sending, plus the time to carry it out; an order to a force in flight gives its moments as estimates. |
| **S3.6** | The boundary, tested: `World` is in `GameLogic`, and the client half reaches it only through message types in `CommonLogic`. | The checker fails a planted reference from `GameApp` to `GameLogic`, as it has since S0.3. |
| **S3.7** | Moving the seat aboard the court ship: delays measured from the ship, and messages delivered to it in flight. | A test: during the last day of the flight to Vesper the delay to Vesper falls from 2 minutes to seconds and the delay to Home rises from 18 minutes to 20, with messages arriving at the right moments. |
| **S3.8** | Scale, measured: a headless neighbourhood of twenty empires, each with ten sensors and thirty ships, run for fourteen days. | Events, messages and bytes per simulated day are recorded in ADR-009. Catching up fourteen days of the MVP scenario takes under 2 s on x64 in Release. If it does not, sweeps move to computed entry and exit times before stage 4. |

---

## 8. Stage 4: Command — the loop becomes playable

**Goal.** Set something in motion; read, decide or set doctrine; wait; read the outcome. By touch, on four screens of lists. The screens may still be plain.

The catalogue lands two situations at a time, "convoy threatened" and "settlement under assault" first, so that the first played loop comes before all fifteen responses have tests.

| Task | Work | Done when |
|---|---|---|
| **S4.1** | `Region` and its pool: lazy rates, the reserve, each settlement's share of the rate, the low-supply event, and cargo arriving. | Tests: Home's propellant lasts 12.5 days without convoys; the low-supply situation fires under 10 days; a sacked settlement's share stops for 7 days. |
| **S4.2** | `Force` and `Fight` by the rules in section 13, with dice from `Random`, and the guard rule as a tuning value. | Tests for each case: double strength, even strength, the dug-in point, forces in one place fighting as one, refusing battle at worse than the accepted odds under each guard rule, and a die of 1 and of 6. |
| **S4.3** | `Siege`, sack, the last transmission, and the response budget: the shortest warning a dark approach could give, the clock, and the time help needs including both message legs (D42). | Tests: the clocks of 24 h, 72 h and Halla's 7 days; the clock restarts on relief and when the besieger leaves; at the start Pale Harbor reads "cannot be relieved: help 17 days" and Farpoint and Brask read "holds without you"; with the Pale Guard sent away Farpoint reads "cannot be relieved"; a sensor built at Farpoint changes its shortest warning from 34 to 53 minutes and not its line. |
| **S4.4** | `Catalogue`, `Situation` and `Doctrine`: triggers read from the region's view, the responses with their conditions, standing answers per region, accepted odds, the governor's defaults, act-by (3.11), lapsing orders, and doctrine changes as orders. | Tests for each response, and one that works every response through strengths 1 to 12 and fails if a response is never the best answer or always is. **The timeline tests:** the raid of D7 (5 light-hours, 02:00, the report at 07:00 and the outcome after it), the siege of D13 and the coasting raider of D27 each play out as `GameDesign.md` tells them. |
| **S4.5** | `Convoy`: routes, the weekly Vesper convoy, P-2, the convoy-threatened situation, and raiding in the approaches. | Tests: a convoy cannot be met in mid-flight; standing off adds a day; turning back is offered only before the midpoint. |
| **S4.6** | `Operation` and the plain orders of section 12: aim, force and thrust, one end condition that answers to engagements, and the expected reports with an overdue state. | A test for each aim and each end condition; a sighting does not end an operation; a report past its time is overdue. |
| **S4.7** | `Desk` and `Ledger` (3.5). | Tests: the four groups and their order; a short window is doctrine's; "nothing known needs you before" is the earliest deadline; the ledger of the Farpoint example (3.5) is reproduced row for row. |
| **S4.8** | `DeskScreen`, `OrderComposer`, `RegionsScreen` and `ExpectedScreen` (3.10). | Built. **Its device run has moved to S4.19 (D58)** and is made on the redesigned screens. As first written: **Run:** on a test scenario of one raid, the whole loop is played by touch and by mouse, an operation included. The Farpoint example reads on the tablet as the test says it should. A doctrine change for the Pale shows "in force there 12:05, confirmed here 17:05". |
| **S4.9** | The logs and the developer controls (3.8), and a seeded raid generator in `Simulation`. | A test run produces all four files, and they agree with one another. **Run:** a generated fortnight played at ×3600 in a few minutes. **Done with S4.9b** (the owner's answer of 5 December 2026): the generator, `Visits.csv`, the developer controls, the reveal and `Run.sav` (ADR-014, ADR-015, ADR-016), then the two gaps below (ADR-019). The **Run** is still to be played on a device. |
| **S4.9b** | The two gaps S4.9 left. (1) Restoring a hosted run that has a raiders' base, through the save-version fix ADR-014 proposes. (2) Filling `Choices.csv`, `Events.log` and `Beliefs.log` from a real run, with message ids, so that the four files can be checked against one another on a generated run. | Tests: a hosted run with a base is saved, restored and caught up to the same state as one that was not; a generated run produces all four files, and `Disagreements` finds none. Then S4.9's **Run** above. Built (ADR-019): (1) with universe format 7; (2) with the server's `RunRecorder`. |
| **S4.10** | Summaries: a region more than one light-hour from the seat reports once a day, at 07:00, and a near region sends its stores at the same hour (D60); anything with a clock breaks through at once (D51); asking a governor for detail costs a round trip. | Tests: a question sent to the Pale is answered 10 hours later; an assault at the Pale is reported at once. |
| **S4.11** | The rules held by tests, headless, under fixed policies in `SimulationTests`: a thousand generated fortnights, counting how often each response is the best answer; the same fortnights at delay scales 100, 500 and 0, counting the decisions that differ; one scripted night for a ruler who visits four times a day, one who checks every half hour and one who never leaves, under each guard rule; and the attacker's bill and prize for every target in the scenario. | The four results are written to `Design/Playtests/Rules1-Checks.md`, with how each was measured. |

### The redesign of the seat screens (D58)

The owner played the S4.8 screens on 5 December 2026 and judged them too complex to understand. `Archive/Interface.md` specifies their redesign, and the owner approved it on 5 December 2026. The work runs alongside S4.9b and S4.11, which it does not touch: S4.11 is headless, and S4.9b fills logs the redesign only renames a column of. It lands before G1's play, so that G1's "can say why each outcome happened" is asked of the screens the playtest will use. G1's headless half, S4.11, does not wait for it. S4.12 and S4.13 can be built at once and in parallel; S4.14 to S4.18 need both; S4.19 needs all of them.

| Task | Work | Done when |
|---|---|---|
| **S4.12** | The kit additions of `Archive/Interface.md` 12: button emphasis, the selected option and its group, the popover on a second drawing layer whose targets take precedence, coach marks, tags and time chips, the bottom tab bar, the pinned footer, and `NeuronClient::PlaceLabels`, moved from `GameApp` and extended to avoid marks. **ADR** (next number): the kit's overlay layer. | Tests: a target under an open popover takes no touch; an option group returns the row chosen and draws one selected state; no placed label overlaps another label or a mark, and a label with no room is reported. **Run:** a test card of every addition at the three size classes, by touch and by mouse. |
| **S4.13** | The model of `Archive/Interface.md` 13 in `CommonLogic`: the Briefing's five groups and the raid card; decide-by and change-by for every card an order still reaches; the next news; `CompareAnswers`; the delay bar's model. | Tests, on the runs `Archive/Interface.md` 15 names: at Mon 07:03 of the fortnight of `HOSTED_RUN_SEED`, one raid card for Vesper, "yours to change", with Vesper Works and Vesper Cut in it; at Mon 07:20 of the one-raid run, one raid card for Home with Halla, Brask and Tuve; at Thu 07:00 of the one-raid run, after a standing-order change to the Pale, the next news is 17:00; `CompareAnswers` says a guard of 3 against 8 to 10 refuses at up to 3 to 2 against. The Farpoint ledger of 3.5 is still reproduced row for row. |
| **S4.14** | The Briefing, the top bar with "Done for now" and the next news, the "⋯" menu, the tabs, the explainers, the first-encounter hints and the glossary page (`Archive/Interface.md` 3, 5, 10). `DeskScreen` is replaced. | `SeatScreensTests` rewritten to the new words: the headline of the owner's moment; a decision sent from the card is the same order as before; "Compare outcomes" shows the Farpoint example row for row; "Done for now" ends the visit as "End visit" did; on a phone the owner's-moment decision card is no taller than one and a half screens; the delay bar places every label of the owner's moment and the drill's step 4 at the three size classes with none overlapping another label or a mark. |
| **S4.15** | The Regions tab and the Standing orders page (`Archive/Interface.md` 6). | Tests: the ladder is by light; a change for the Pale shows "in force there 12:05, confirmed here 17:05" in its section; several changes are sent as one order each, from one button. |
| **S4.16** | What's coming (`Archive/Interface.md` 7), which takes in S5.3: `CommonLogic::Timeline` and `GameApp::TimelineStrip`, on main since S5.3 (ADR-018), placed on this screen only, with the change-by and decide-by moments added. `ExpectedScreen` is replaced. `Visits.csv`'s timeline column records whether What's coming was opened. | S5.3's own tests and run: a 5-hour delay is seen as a length on the first strip; an overdue report is marked. |
| **S4.17** | The map follows the selection, has a legend, places labels clear of marks, has a short caption with details on tap, and compact controls (`Archive/Interface.md` 8). Amends S5.1 and S5.2, which stand. | Tests: choosing a card chooses its contact; at the owner's framing no label overlaps a mark. **Run:** S5.1's and S5.2's runs again. |
| **S4.18** | The drill (`Archive/Interface.md` 11): a run of its own in the client, the nine steps, the coach marks, the drill band, and its entry at the first launch and in "⋯". **ADR** (next number): the drill's run, and why it never touches the real run. | A test plays the nine steps headless with scripted taps and passes every check; the real run's `Run.sav` and logs are byte for byte the same before and after. **Run:** the drill by touch on the tablet. |
| **S4.19** | S4.8's device run, moved, on the redesigned screens; then the first-time test of `Archive/Interface.md` 17. | **Run:** on the one-raid scenario, the whole loop is played by touch and by mouse, an operation included; the Farpoint example reads under "Compare outcomes" as the test says it should; a change for the Pale shows "in force there 12:05, confirmed here 17:05". The first-time test's answers are in Design/Playtests/FirstTime1-Log.md, which was never written: the test went with the Desk's screens, retired by SA.9 (D117). |

### The tutorial (D66, D67 and D68)

The owner played the drill of S4.18 and was still lost, and decided on 5 and 6 December 2026 that a tutorial replaces it (`GameDesign.md` D66), with the ruler's chamberlain as its adviser (D67). It lands before G1's play half, which waits on it (D68); G1's headless half does not. Until it lands, the drill stays as it is.

**On hold (D87, 7 December 2026).** S4.20 and G1's play half are on hold while the overhaul is designed (`Game/Stage-A.md`): nothing new is built on today's screens until the new interaction is decided, and the tutorial is then redesigned for it.

| Task | Work | Done when |
|---|---|---|
| **S4.20** | **On hold (D87).** The tutorial (`GameDesign.md` D66, D67, D69 to D74), in this order. (1) **Design:** `Archive/Tutorial.md`, the mockups and the owner's answers, recorded before any code. (2) **Screen problems first:** a screen the tutorial would otherwise have to explain at length is fixed first, capped at what the tutorial needs (the owner's decision of 6 December 2026). These are `Archive/Tutorial.md`'s P-2 (a report tells what happened, not only which rule applied) and P-4 (an answer says what each place will do) first, then P-1 (plain orders in the composer, which the real run's first step needs, D72), P-3, P-7, P-8, P-10 and P-12. The others, P-5, P-6, P-9, P-11 and P-14, wait until after G1. P-13, how a jump of the clock is shown, is part of the tutorial itself (D70), not a fix to the game's screens. (3) **`GameLogic`, the tutorial world:** the tutorial's world and the raider's scripted plan, run as a run of its own as the drill's is (held in memory, never saved, never logged), on the real rules. **ADR-027**: the engineering choices. (4) **`GameApp`, the tutorial flow:** a `TutorialFlow` replaces `DrillFlow`, with chapters, resume, skip and replay; a kit element for the chamberlain's card, which never covers its subject at any size class; a progress file in place of `Drill.txt`; and the wording in one table, `TutorialText`, compiled into the build with named slots for the model's figures, as **ADR-027** records when it is implemented (the conductor's engineering call of 6 December 2026). The drill's code is retired in the same change, so there are never two guides. (3) and (4) can be built in parallel once (1) has fixed the step tables. (5) **Checks**, as in the next column. | `Archive/Tutorial.md`, its mockups and the owner's answers are in the repository before the first line of code. Tests: each chapter's events happen when `Archive/Tutorial.md` says, on every path the player's answers can take; the real run's `Run.sav` and logs are byte for byte the same before and after the tutorial; resume, skip and replay each reach the chapter they name; the chamberlain's card covers its subject at no size class; no drill code is left. **Run:** ScreenPreview renders of every step at phone, tablet and desktop size; a first-time test on someone who has never seen the game, who can say what they are looking at and what they are trying to do; and the owner's device run on the tablet. |

**D63 and its rerun** (`GameDesign.md` D63: the price of buying raiders off follows the loot) proceed in parallel with S4.20 (D68).

**Gate G1** is in section 15. Its play half waits on S4.20 (D68).

---

## 9. Stage 5: The map of beliefs and the timeline

**Goal.** The game looks like itself: what is known, how old it is and how uncertain, drawn.

The owner chose to start this stage before gate G1 (5 December 2026): the map draws beliefs, which G1 cannot change, and nothing of the catalogue or of the wording of the reports, which G1 may change.

| Task | Work | Done when |
|---|---|---|
| **S5.1** | `MapScreen` on the three fixed framings: bodies, the seat, own ships along their plans, and tracks drawn in their four states (3.5). Map marks have a 9 mm target and a chooser where two overlap. | **Run:** a test raider appears late, in proportion to its distance from the seat; it goes from held to on rails to lost, and reads so. |
| **S5.2** | Free zoom, with pinch and the wheel, from 10⁵ m to 10¹³ m across the screen; a scale bar in AU and in light-time. | **Run:** zooming in from the Pale to Halla is smooth with nothing jittering. |
| **S5.3** | Model and strip built (ADR-018). **Their placement, and the run below, moved into S4.16 (D58):** the strips are drawn on one "What's coming" screen only. As first written: `TimelineStrip`: two linear strips, the next 24 hours and the next 14 days, showing arrivals, completions, act-by moments, orders in flight and reports due. | **Run:** a 5-hour delay is seen as a length on the first strip; an overdue report is marked. |
| **S5.4** | The tilted map (D59, **ADR-021**). An orthographic camera tilted back 35° about the screen's horizontal, opening tilted, with a **Flat** toggle that is S5.1's map exactly. The four cues: lit spheres for the sun and the bodies (a sphere kind in the shapes pipeline), a grid on the plane fading with distance, a shadow under each ship and contact, and the far side dimmer. The scale bar in Flat only; tilted, the grid square is named. A point is projected from three dimensions (z = 0 for now), and taps, zoom and pan resolve on projected positions. | Tests: the projection and its inverse onto the plane, above it too; depth; a circle of the plane drawn as its ellipse, and a 36 AU orbit seen 100 km wide as a short run of pixels; pan and zoom keeping the point under the finger at both settings; S5.2's Pale-to-Halla zoom smooth at both settings; the grid at whole multiples, fading, and absent in Flat; the far side dimmer; labels clear of their marks and of one another at both settings. **Run:** the map opens tilted and reads as a place; Flat reads distances as S5.1 did; nothing jitters at either setting; a tablet or phone run. |
| **S5.5** | **After G1, not before (D59).** Real height. Each bound group orbits on a plane inclined 0–7°, set in `MakeArden`; ships fly straight lines in three dimensions; `Vec2` becomes a three-dimensional position wherever a distance is worked out. Height changes distance, and through it travel time and light delay, and nothing else: no tactical height, no effect on sight. The map draws a mark at (x, y, z) over its shadow at (x, y, 0), with a line between them. | Tests: a group's position on its inclined orbit; a flight's length and time in three dimensions; a light delay over a distance with height; the map's mark and shadow apart by the height. **Every calibrated figure is read again and its new value written down:** the Farpoint ledger of 3.5 row for row, "in force there 12:05, confirmed here 17:05", the reach of relief and every response budget of S4.3, and both journey tables of section 12. **How far distances move is measured**, not estimated: every pair of bodies of section 12, every hour for the first fourteen days, flat and inclined, with the largest and the median change in distance and in light delay written to ADR-021 with the method. |

**S5.3: the owner's answers of 5 December 2026.**

1. **Arrivals** are of two kinds. Own forces arrive by the flight plans the seat last heard of. Contacts are shown only against the settlements an open situation names, at the earliest each can arrive there by the track's rule. A contact is not shown against every settlement.
2. **Completions** are builds and foundings finishing, and an operation's expected end. A convoy arriving is an arrival. An order's "done" belongs to that order's bar.
3. **An order in flight** is one bar, from when it was sent to when its result is known, with marks where it lands, is acknowledged and is done. The stretch from sent to lands is the delay, seen as a length. The order leaves the strip once its result is known.
4. **Act-by moments** are those of the desk's "decide" group only. A situation that is doctrine's is not on the strip. *Widened by the redesign (D58, `Archive/Interface.md` 7, S4.16):* the strip also carries the act-by of a "Yours to change" card, and every card an order still reaches adds its decide by or change by. What is handled for the player still has none.
5. **The 14-day strip** shows the same five kinds. It is divided into days with 6-hour ticks. Items within a 9 mm target of each other merge into a count, and a tap on the count opens a chooser. This is the same rule as for overlapping map marks (S5.1).
6. **An overdue report** is pinned at the left edge, which is now, with an overdue mark. It reads "no word since HH:MM", from `OrderRecord::OverdueAt`.
7. **A known moment** is a filled mark, and **an estimated one** a hollow outline. The shape carries the difference, never colour alone (D49).

**S5.3: decided by the owner on 5 December 2026,** confirming the readings of [ADR-018](ADR/ADR-018-The-Timeline-Strip.md):

- The day strip is divided into hours, with every sixth labelled.
- Moments merge on both strips. An order's bar is never merged, and each bar is a full-height target.
- Bars that do not fit in the area given are not drawn. The screen that places the strip gives it the height it needs.
- A contact is shown against a settlement only for a situation that names both: an unknown contact inbound.
- An own force's arrival, a contact's earliest arrival and an operation's expected end are estimated. A build's completion and an order's marks are estimated when the order's moments are.
- **Placement: withdrawn on 5 December 2026.** The owner first placed both strips along the bottom of every seat screen and beside the map, and at the top of the expected list on a phone. That was withdrawn the same day, when the redesign of the seat screens began. The strips move into a merged "What's coming" screen, the expected list with the two strips. Their place comes from the redesign (`Design/Archive/Interface.md`, to be written).

**Open under S5.3: convoy arrivals.** They come as a follow-up, once the seat's view hears convoy reports. Until then the strip does not show them.

---

## 10. Stage 6: The scenario and the run

**Goal.** A build ready for a week of play.

| Task | Work | Done when |
|---|---|---|
| **S6.1** | `RulersDesk`: the scenario of section 12 as starting data. The ledger test that sets Home's propellant. | A test reproduces every figure in section 12 at the start of the run. With every convoy on time no supply alarm fires; with V-7 lost, act-by is reached inside the seven days. |
| **S6.2** | `RaidPlan`, `Raider`, the raiders' base, the trader and the Compact (section 14). Founding an outpost was built and tested in S4.6 (the owner's answer of 5 December 2026). | Tests: the parser accepts the format and rejects errors with a line number; each raider behaviour plays out; a raider reads only its base's view; the base can be found by each of its three means and falls to a siege. |
| **S6.3** | Catching up on launch, autosave, the run folder, and "while you were away" as desk entries that coarsen with age. | Measured, Release build, x64 and tablet: catching up 14 days takes under 2 s. A run saved on one device opens on the other. |
| **S6.4** | Release builds on x64 and ARM64, deployed to the tablet and to another player's machine by copying the output folder. | **Run** in Release on both: a dry run of two days at ×60 with a test raid plan, with no crash and logs that agree. |
| **S6.5** | The design partner writes three raid plans for seven days each: two ordinary, and one written to break the rules (section 14). | The files exist outside the repository, and their hashes are noted in the playtest log. |
| **S6.6** | A three-day shakedown in real time, with a plan that does not count. | No crash; the logs agree; the save survives sleep, resume and a change of device. |

---

## 11. Stage 7: The playtest

**Superseded (D183, 8 December 2026).** G0 and G1B replace G2, and this stage is not owed after B. Its tasks stay below as the record of what was planned.

| Task | Work | Done when |
|---|---|---|
| **S7.1** | Two runs of seven days in real time, on two of the plans, on the desktop and on the tablet, with no developer controls. The owner visits when he wants to. At least one other person plays a run on their own machine. After the second run, five days away and a return. One arm of three real days at a delay scale of 500. | `Visits.csv` and the other logs for each run and each player. |
| **S7.2** | Three people who did not build it read the build for ten minutes each on the tablet: the desk, the Farpoint example and the map. | Their answers to the three questions of G2 are in the playtest log. |
| **S7.3** | The debrief. Open the raid plans and read `Events.log` beside `Beliefs.log`. Answer the questions of section 15, using the logs as the evidence. | Design/Playtests/Playtest1-Log.md is written. Never written: the stage is superseded (D183). |
| **S7.4** | The findings go into `GameDesign.md`: section 9 for the risks, the open questions for what changes, and the tuning table for any value that has earned a place. The act-by rule (3.11) is confirmed or replaced; D54, D55 and D56, which are provisional, are confirmed or reopened on what the tests and the play showed. | `GameDesign.md` is updated, and this plan is closed. |

**Gate G2** is in section 15.

---

## 12. The scenario: the Ruler's Desk

It is month 3. The empire has three regions around the star Arden. The clock starts on Monday at 07:00, and a run lasts seven days.

**What the ruler wants.** Two aims, stated on the desk from the first visit:

1. **Find and strike the raiders' base.** Raiders have hit shipping near Vesper twice this month. They have a base within 1 AU of Vesper Works (section 14).
2. **Bring the Farpoint consignment home.** Convoy P-2 carries it.

And one thing the ruler may found: an outpost at Ashfall, a surveyed rock in the Vesper cluster.

**Where the ruler is.** The seat starts aboard the court ship, one day short of Vesper Works on a visit from Halla: 2 light-minutes from Vesper, 18 from Halla, about 5 hours from the Pale. It arrives on Tuesday at 07:00. From there the ruler may stay, with Vesper seconds away and Home 20 minutes, or go back.

| Region | Where | Settlements | Delay from Halla, one way | Delay from Vesper Works |
|---|---|---|---|---|
| **Home** | the moons of the giant planet Oro | Halla (home), Brask (mine), Tuve (yard) | 1–3 seconds | 20 minutes |
| **Vesper** | a cluster of icy rocks | Vesper Works (governor, propellant plant), Vesper Cut (ice mine) | 20 minutes | 1 second |
| **The Pale** | a cluster of dwarf worlds, far out | Pale Harbor (governor), Farpoint (rich) | 5 hours | about 5 hours |

**Inside the groups** (listed separations; they do not change).

| Pair | Separation | 1 g | 0.3 g | 0.1 g |
|---|---|---|---|---|
| Halla–Brask | 400,000 km | 3.5 h | 6.5 h | 11.2 h |
| Halla–Tuve | 650,000 km | 4.5 h | 8.3 h | 14.3 h |
| Brask–Tuve | 900,000 km | 5.3 h | 9.7 h | 16.8 h |
| Vesper Works–Vesper Cut, and Vesper Works–Ashfall | 300,000 km | 3.1 h | 5.6 h | 9.7 h |
| Pale Harbor–Farpoint | 300,000 km | 3.1 h | 5.6 h | 9.7 h |

**Between the groups**, at the start of the run. These drift with the orbits; over seven days the drift is under a tenth of a day. The layout that gives these figures, with the Pale trailing Home and Vesper in their orbits, is in [ADR-004](ADR/ADR-004-Units-Time-And-The-Flat-World.md).

| Journey | 1 g | 0.3 g | 0.1 g |
|---|---|---|---|
| Home to Vesper (2.4 AU) | 4.4 days | 8.1 days | 14.0 days |
| Home or Vesper to the Pale (36 AU) | 17.2 days | 31.3 days | 54.3 days |

**Propellant** per point of strength (3.3 gives the formula). The charge is on the whole force, in tenths.

| Journey | 1 g | 0.3 g | 0.1 g |
|---|---|---|---|
| Inside a group | 0.2 | 0.1 | 0.1 |
| Home to Vesper | 4.1 | 2.3 | 1.3 |
| Home or Vesper to the Pale | 16.0 | 8.8 | 5.1 |

Warships burn up to 1 g. Freighters normally fly at 0.3 g and can reach 0.5 g.

**Forces.**

| Force | Strength | Where |
|---|---|---|
| Home Squadron | 6 | Halla |
| Escort E-1 | 2 | Halla |
| The court ship, which carries the seat | 1 | a day short of Vesper Works |
| Vesper Guard | 3 | Vesper Works |
| Pale Guard | 2 | Pale Harbor |
| Relief R-1 | 2 | in flight from Vesper Works to Pale Harbor, due Thursday |

R-1 left before the run began. It can be given an operation for when it arrives, at a delay of five hours: stay at Pale Harbor, or go on to Farpoint.

**Pools.** The reserve is the part of a store that cannot be plundered.

| Region | Materials (reserve) | Propellant (reserve) | Each day |
|---|---|---|---|
| Home | 120 (70) | 50 (28) | Brask +10 materials; Halla −3 propellant, Tuve −1 propellant |
| Vesper | 40 (20) | 90 (42) | Vesper Works +4 propellant, Vesper Cut +2 propellant |
| The Pale | 30 (15) | 80 (56) | Pale Harbor +3 propellant, Farpoint +5 propellant |

Home makes no propellant. At 4 a day its store lasts 12.5 days, and the supply alarm fires under 10 days. The figure of 50 is set by the ledger test of S6.1: with every convoy on time no alarm fires in the seven days, and with V-7 lost the alarm fires on Wednesday evening and act-by is reached on Saturday.

**Convoys.**

| Convoy | Route | Cargo | Due |
|---|---|---|---|
| V-7 | Vesper to Halla | 30 propellant | Wednesday 12:00 |
| V-8 | Vesper to Halla, leaves Tuesday | 30 propellant | Wednesday of next week |
| P-2 | Pale Harbor to Halla | 20 propellant and the Farpoint consignment | Saturday 18:00 |

Vesper sends a convoy of 30 propellant every Tuesday. Each region has one freighter beyond its scheduled convoys.

**Sensors.** Hard burn is more than 0.3 g; low burn is 0.3 g or less.

| Sensor | Hard burn | Low burn | Coasting | Shortest warning of a dark approach |
|---|---|---|---|---|
| Home array | 10 AU | 1 AU | 200,000 km | 106 minutes |
| Vesper Works | 3 AU | 0.3 AU | 100,000 km | 75 minutes |
| Pale Harbor | 1 AU | 0.1 AU | 50,000 km | 53 minutes |
| Farpoint | none | none | 20,000 km | 34 minutes |

**What the ruler can set in motion.** An operation (`GameDesign.md` 5.2) has one of these aims:

- **Reinforce:** move a force to a settlement, to stay or to return.
- **Strike:** go to a place and besiege it.
- **Scout:** pass a place without braking and look.
- **Found:** an outpost at Ashfall. 40 materials from Vesper's pool above its reserve, a founding ship from Vesper Works, and two days of building after it arrives. It adds 2 propellant a day to Vesper and has an outpost's clock and no guard.
- **Escort:** leave with a convoy, on its profile.
- **Move the seat** aboard the court ship.

And these plain orders:

- Hold a convoy in port, or send the region's spare freighter.
- Build one point of strength at Tuve or Vesper Works, for 20 materials and 3 days, one at a time at each yard.
- Build a sensor at a settlement, for 30 materials and 2 days. It has the reach of Pale Harbor's.
- Point the Home array at one region for a day, which doubles its reach in that direction.
- Ask a governor for detail.
- Answer an offer.

**Payments keep the reserve** (the owner's answer of 5 December 2026). A founding and a build, of a point of strength or a sensor, are paid only from what the region's store holds above its reserve. An order the store cannot pay that way lapses, and the region reports that it lapsed, as it does for any payment that cannot be made. Two payments are exempt and may spend the reserve: buying raiders off and buying from the trader. They are emergency payments, which is what a reserve is for. Vesper makes no materials and holds 40 with a reserve of 20, so the founding at Ashfall cannot be paid at the start: it waits until materials are shipped in, for example a load of 30 by Home's spare freighter. The owner chose that.

**How operations are carried out** (ADR-012). The engine read section 12 as follows, and the owner confirmed each reading as decided on 5 December 2026:
- An operation is taken in hand when it lands, and lapses if it cannot be done there.
- A scout passes its target without braking, and is back when its trip lands (D415, ADR-088): out at the operation's thrust, turned about past the target to rest at twice the distance, and home rest to rest at that thrust, which is four times its time to pass, rounded up to the millisecond. While away it stays unseen and untouchable, and the seat hears its trip as it leaves.
- A founding ship is met only where it arrives: a hostile force docked at the site takes it as it arrives or as the building ends.
- An escort waits at its convoy's port and leaves with it.
- A returning operation pays both legs at departure, each at the outbound price.

---

## 13. The catalogue and the rules

Written to the findings of the review of 4 December 2026, and not yet played by anyone. S4.4 and S4.11 hold these rules by test, and the playtest confirms or changes them. They are public; the ruler may plan with them.

**Accepted odds.** Each region carries one number: the most by which an enemy may outnumber its forces and still be fought. It is evens, one and a half to one, two to one, or any odds, and it starts at one and a half to one. A force on an operation may carry its own. A commander counts the enemy as its own region's view shows it: a burning contact within a point either way; a dark one not at all, until it brakes.

**Situations and responses.** Where a region has no standing answer, its governor applies the default shown in italics. Each response carries its own condition.

| Situation | Responses |
|---|---|
| **1. Unknown contact inbound** (a burning contact whose known course ends at the settlement, or any contact that could arrive within 24 hours at a warship's thrust, √(2d/g); it ends when the contact arrives, turns away or is identified) | ***Stand to:*** freighters dock and the guard stays in. The threatened settlement's output falls by a quarter until the contact arrives, turns away or is identified. The default where the guard, without its dug-in point, would accept the contact. ***Shadow:*** one point splits off the guard as a force of its own, flies out past the contact without braking and looks: who, and how strong. It cannot fight or be fought, and it is away for the round trip; it rejoins the guard when it is back. The default where the guard, without its dug-in point, would refuse the contact. **Cover the approach:** the guard meets the contact in the settlement's approach, if, without its dug-in point, it outnumbers the contact. Ships in the approach are protected; the guard fights without the dug-in point. |
| **2. Settlement under assault** | ***Hold:*** the settlement waits for relief. **Evacuate and scuttle:** carried out only in the clock's last six hours: the crew and any garrison leave, the stores are destroyed, and the attacker's prize is the bare site. **Buy them off:** raiders only. 20 materials the first time in a region and double each time after; they leave and the clock stops. |
| **3. A settlement of the region is threatened** (answered by the region's reserve) | ***Relieve when the clock starts:*** the reserve leaves when a siege clock starts, if the odds on arrival are accepted. A contact that never arrives cannot draw it off; it fights without the dug-in point. **Relieve at once:** the reserve leaves on the sighting. If it arrives first it is the settlement's guard and fights dug in; a feint can draw it off. **Stay:** the reserve moves only on an order. |
| **4. Convoy threatened** (a hostile or unknown track is in the approach the convoy is about to enter: a convoy is met only at the ends of its flight, and the approach is where a threat to it is seen) | ***Press on:*** it arrives as planned. **Stand off:** it delays its braking burn and arrives a day late, entering when the approach is clear or the day is spent. **Turn back:** offered only before the midpoint; the delivery does not happen. |
| **5. Supply running low** (under 10 days) | ***Ration:*** use and output are halved, and forces may only burn low. **Emergency run:** the nearest region with stock sends its spare freighter at 0.5 g, and a third of the cargo is burned on the way. **Buy:** 4 materials for each propellant, delivered by the trader's next call. |

"Outnumbered" is no longer a situation; it is the accepted odds. Sortie and Delay are gone: nothing is fought in mid-flight (D37).

**A fight.** Everything one side has at a place fights as one force. A guard at its own settlement counts one point more, because it is dug in, and that point counts in every comparison below. It counts only in comparisons: the losses each side deals are halves of its real strength (the owner's answer of 4 December 2026).

- A force that would fight at worse than its accepted odds refuses battle. In an approach it withdraws whole to its nearest settlement. At its own settlement, see "the guard at night" below.
- If one side has at least double the other's strength, it wins and loses half the loser's strength, rounded down. The other side is destroyed.
- Otherwise each side loses half the other's strength, rounded down and at least 1. The side with more left holds the field, and the other falls back. A tie goes to the side that was there first. One die adds luck: on a 1 the stronger side loses one more point, and on a 6 the weaker side does. When neither side is stronger, the die changes nothing.

**The guard at night.** Decided as *inside the walls* (D54), and kept as a tuning value (`GUARD_RULE`) so that S4.11 can run the same scripted night under the alternative. Under *inside the walls*, a guard that refuses battle at its own settlement is taken inside: it does not stand in the way, it is lost with the settlement or when a home is plundered, and before that it may sally without its dug-in point or leave. Under *withdraw*, it leaves whole for the region's nearest other settlement, and is taken inside only where there is none. The playtest is played inside the walls unless S4.11 gives a reason not to.

**A siege** runs while an attacker is at a settlement and no guard stands in the way. Its clock restarts if relief drives the attacker off or the attacker leaves.

| Settlement | Clock |
|---|---|
| Outposts: Farpoint, Vesper Cut, Brask, Ashfall, the raiders' base | 24 hours |
| Developed settlements: Vesper Works, Pale Harbor, Tuve | 72 hours |
| Halla | It cannot fall. After 7 days of siege it is plundered, and the clock restarts. |

When the clock runs out:

- **Raiders sack.** They load half of what the region's store holds above its reserve, as cargo that has to be carried away and can be raided in the approach as they leave. The settlement's share of the region's output stops for 7 days: what it makes stops, and what it uses goes on (the owner's answer of 4 December 2026). Then they go.
- **An empire captures.** The captor keeps half of what the settlement makes, for good, and any garrison taken inside the walls, at 20 a point; it takes none of the region's stores (D43, as confirmed on 5 December 2026). No empire attacks in the MVP.
- A garrison inside is lost with the settlement.

A settlement that is captured, scuttled or sacked, or a home that is plundered, always sends its last transmission: what it saw, which answer applied, and what was saved or taken (the owner's answer of 5 December 2026). A siege that nothing can reach in time is one entry on the desk, not a countdown repeated at every visit.

**Where the rules were silent**, the engine read them as follows (S4.2, S4.3; ADR-010), and the owner confirmed each on 5 December 2026:
- Forces with different accepted odds at one place fight by the most cautious of them.
- A side's losses fall on its forces in the order they were raised.
- Two sides that came at the same moment count the settlement's own as there first, and otherwise the lower-numbered empire.
- A force that withdraws, falls back or goes home flies at 1 g. With nowhere to go, it is taken inside if it is at its own settlement, and otherwise stays where it is without fighting.
- Raiders who plunder a home stay, and its clock restarts.
- What a sack takes rides on the first of the raiders.

**The owner's answers of 5 December 2026** (S4.4, S4.5, S4.10):
- **Shadow** splits one point off the guard. It flies as its own force past the contact without braking, and rejoins the guard on its return.
- **Unknown contact inbound** opens for a burning contact whose known course ends at the settlement, or for any contact whose earliest arrival, √(2d/g), is under 24 hours. It ends when the contact arrives, turns away or is identified.
- **Summaries.** A region more than one light-hour from the seat sends one summary a day, at 07:00. Anything with a clock breaks through at once (D51). Which regions are far is worked out again whenever one sends, so it changes when the seat moves. *Amended 5 December 2026 (D60):* every region sends the daily summary to every seat of its empire, near ones included; see the decisions on act-by at the seat, below.
- **Convoys** are met only at the ends of their flights: a hostile force docked at the origin or the destination engages a convoy as it leaves or arrives. The 24-hour approach is where a threat to a convoy is seen, and what raises "convoy threatened".

**The owner's answers on the response sweep, 5 December 2026** (S4.4):
- **Relieve at once goes to the settlement that would fall first.** On the sighting, while a contact threatens several settlements of a region, the reserve goes to the threatened settlement that would fall first: one with no guard before one with a guard, then the shortest clock, then the first in Arden's order. A raid on another settlement can draw it off; that is the feint the catalogue names. (The owner first chose to wait until the threat names one settlement, and changed the answer the same day: in Arden a region's settlements lie 300,000 to 650,000 km apart inside one group, while the 24-hour reach is about 36 million km, so the threat never narrows before the contact arrives.)
- **Turn back has its own act-by.** When a region's standing answer to "convoy threatened" is Turn back, act-by is the convoy's midpoint, less the light delay of the governor's word to the convoy, so that doctrine can turn a convoy back. With any other answer, act-by stays two hours before the convoy enters the approach.
- **An empty store stops its region.** While a store is empty, every settlement of its region makes nothing, and that output is lost for good under D57. They make again from the moment the store holds anything. Without this, Buy lost nothing for good (the trader's price is D57's value of propellant) and was the best answer to situation 5 at every level of stock. (The owner first answered that the settlements using the store stop, and changed it the same day: in Arden Home's propellant is used only by Halla and Tuve, which make nothing, so that reading cost nothing.)
- **Rationing bridges to the next delivery.** It ends when a convoy, an emergency run or a purchase lands in the rationed store, not when the store is back above ten days of use. The situation stays answered; if the store is still low, it runs on unrationed.
- **The trader sells at a premium.** Propellant costs 4 materials a unit from the trader, one above D57's value of 3, so a load bought loses 30 for good. Measured with an empty store stopping its region and rationing ending at the next delivery, Buy was still the best answer to situation 5 in every state at 3. At 4 each response is best somewhere: the emergency run when no convoy is due, Ration when one is, and Buy when no region can spare a run (Vesper at its reserve). At 5 Buy was never best.
- **The sweep varies what matters.** Situations 1 to 3 are swept through raider strengths 1 to 12. Situation 4 is swept through how long the raider stays at the convoy's destination, from 0 to 48 hours; situation 5 through the days of stock left and whether the trader calls there. In each, a response that is never or always the best answer fails the test. Situation 4 is run at Halla against a raider of 12, which holds the port (since the default shadows it, the Home Squadron refuses it rather than fighting and losing): a weaker raider is chased off by Home's reserve within hours, and at Brask any raider leaves at the sack, a day after it docks, so its stay never outlasts a convoy standing off. Situation 5 is run on Home's propellant, where the trader calls at Halla, in three states: no convoy due, convoys due, and no region able to spare a run; at the Pale, where the trader does not call, Buy gives way to Ration and is never on offer. The test holds each response to a named state where the sweep found it best and to one where it is not; the sweep itself is run outside CI and recorded in ADR-011, because it takes about 80 seconds optimized and CI's Debug build runs the engine about 13 times slower (ADR-011).

**The owner's decisions on the scripted nights, 5 December 2026** (S4.11; `GameDesign.md` D54 and D55, amended):
- **The default shadows, as a ruler at the desk would.** An absent ruler's governor answers an unknown contact as a waking ruler's policy would, so that the night costs the same asleep and awake. The default to an unknown contact is Shadow where a shadow can go and the guard, counted without its dug-in point, would refuse the contact as its view counts it at the region's accepted odds; otherwise it is Stand to. It applies where the region has no standing answer, and where the standing answer's own condition does not hold. A standing answer of Shadow shadows whatever the odds.
- **A cover never trades a holding position for a losing field.** Cover the approach applies only when the guard, counted without its dug-in point, outnumbers the contact as the region's view counts it, the middle of its band; otherwise the default applies. Since the band is a point either way, the guard then holds the field even against the most the contact can be, a tie going to it as the side there first, and every accepted odds allows it.
- **Both readings are decided.** They were the engine's first, and the owner confirmed them the same day. **Rejected:** the looser reading of the cover, a guard that at least equals the contact as counted. It was measured over the set and failed G1 on stream 101: a waking ruler covered a raider of 5 counted 4, lost the field that the guard holds dug in, and paid 20 to buy the raider off.
- **The weaker defence is accepted.** A guard the default shadows refuses at home as well, so Pale Harbor falls to a raider of 3, and its capture repays inside six weeks flown in at 0.1 g or 0.3 g (`Design/Playtests/Rules1-Checks.md`).
- **A lost track stops counting as inbound.**
- **G1 is measured over one day after the raider arrives**, and must hold on every night of the set (section 15).

**The owner's decisions on act-by at the seat, 5 December 2026** (S4.7; ADR-011, ADR-013):
- **The governor reports act-by when a situation opens, and again whenever it moves.** The report that opens a situation carries the act-by its governor worked out, and each later move before the situation is answered is a new report. The seat therefore holds the commander's own estimate (3.5) for every situation that has one, and the desk and the ledger read it. A threat answered "relieve when the clock starts" has none until its siege begins; for it, and for any report that carries none, the seat works one out from the arrival: two hours before the soonest the contact can arrive for an unknown contact inbound (3.11), and for a threatened settlement, the soonest any contact inbound to it can arrive.
- **A siege is a contact's arrival only if the contact is the besieger.** The seat reads the start of a settlement's siege as the arrival of a contact only when the settlement reported that contact among the forces there. Otherwise the contact's earliest arrival comes from its own track, so a second raider is not taken to have arrived because the first one has.
- **A near seat hears the daily summary too** (D60). The summary a far region sends goes to near seats as well, so the seat hears every region's stores once a day. A near seat is sent the stores only, not the tracks, since it heard each track at once (confirmed by the owner the same day; ADR-011).
- **"Watch: no siege heard"** (D60). A threat whose contact could have arrived, with no siege heard and no act-by, is its own state in the handled group, not "too late": the contact could have arrived, nothing has been heard, and standing orders hold. It goes by when news could arrive here: only once the arrival plus the light from the region to the seat has passed; before that the row reads "not yet heard", as any moment past whose news is on its way. The desk files it so (CommonLogic), and its ledger row and the verdict on an order sent now read the same words (ADR-013).

**How the engine reads the catalogue** (S4.4, S4.5, S4.10; ADR-011). These are readings where the table is silent. They are the engine's until the owner confirms or changes them:
- **A known course.** Until a burning contact brakes, its course is known only as far as its group: a contact whose line of thrust leads into the region's group threatens every settlement of the region. Once it brakes, the 24-hour rule names the settlements it can reach.
- **At the settlement.** A contact within a kilometre of the settlement is there, docked or leaving, and does not threaten it.
- **Reach is measured from where the contact would be now.** Its last report is carried on as its track allows: held, its burn continued, or at rest where its braking ends. A steady burn is reported once (S3.2), so measuring from the report would measure from where the burn began. While a contact threatens its region, the governor looks again every 30 minutes, and act-by for an inbound contact only ever moves earlier.
- **Stand to** cuts what the settlement makes by a quarter, and not what it uses. Convoys due to leave it wait in port until the situation ends.
- **Shadow** comes from the guard of the threatened settlement; with no guard there, the settlement stands to. It meets the contact when a 1 g flight from the settlement first reaches where the contact truly is, and sends what it sees from there at the speed of light. With no meeting inside a day it passes where the contact is then, as far as 1 g takes it. **Its trip (D415, ADR-088)** is planned once as it leaves: out along the line from the settlement to the meeting point, as the settlement moves, burning at what puts it there at the meeting and never above 1 g; past it at full speed, turned about and at rest at twice the gap at twice the time; and home rest to rest at 1 g. It is back when the trip lands. While away it stays unseen and untouchable, and the seat hears its trip from the settlement it left, with that settlement's light delay. **Back** (D416), it rejoins the guard if the guard is there and nothing hostile is. Into raiders, it lands as a force of its own and meets them, whatever is left of its guard: at the Ruler's Desk it is lost, and the point it costs the raider is what lets the relief drive it off.
- **Cover the approach** applies only where the owner's decision above allows it. A covering guard is not dug in, and one that refuses battle withdraws rather than going inside. The cover is spent at the first meeting: after it, the guard is dug in again.
- **Evacuate and scuttle** is carried out six hours before the clock runs out, or at once if that has passed. The garrison leaves for the region's nearest other settlement, what a sack would take is destroyed, output stops as after a sack, and the last transmission is sent. The raiders go home with nothing.
- **Buy them off** is paid from the region's materials and needs them to hold the price. It may spend the reserve, as the trader's price may: both are emergency payments, which is what a reserve is for (the owner's answer of 5 December 2026; section 12).
- **The reserve** is every force of the region docked at its governor's settlement and not inside the walls. Relief sends all of it, and the relieving force stays at the settlement. "If the odds on arrival are accepted" counts the enemy as the region's view shows it, by the rule of accepted odds.
- **Convoy threatened** is the destination region's situation. It is raised only before the convoy enters the approach, for a track inbound to its destination by situation 1's rule. **Stand off** adds one day to the arrival. **Turn back** flies the convoy home in as long as it has flown, and its cargo goes back into the origin's store.
- **Ration** halves every share of the region's settlements, what they make and what they use, and the region's own responses fly at low burn.
- **Emergency run** comes from the nearest region, by a 0.5 g flight, whose store of the same resource holds a convoy load of 30 above its reserve and whose spare freighter is at home. 20 arrive.
- **Buy** is open only where the trader calls, at Halla and Vesper Works, every 3 days from the start. It buys a convoy load of 30 for 120 materials, paid at once, and delivered at the next call.
- **Orders.** An answer sent to a region carries its premise: the situation and the settlement, convoy or store it is about. If that situation is open when the answer lands, it is carried out at once and replaces what was done; what is already in flight stays in flight. If not, it lapses, and the region reports that it lapsed. A change of doctrine is in force when it lands. Doctrine is applied at act-by unless an order has been.
- **The governor's word travels.** What a governor decides takes effect where it acts after the light delay from the governor: seconds inside a group, more for a convoy in flight.
- **What breaks through at once** (D51): a situation opening, with its act-by, each move of its act-by, the response applied to it, and its end; the outcome of a fight and the start or end of a siege; a last transmission; what a shadow saw; and every answer to an order. The daily summary carries the region's stores to every seat of its empire, and to a far seat the tracks that changed since the last one (D60).

**The response budget.** Every settlement shows the shortest warning a dark approach could give (the table of section 12), its clock, and how long help needs, counting the report's flight to the seat and the order's flight back. The desk and the regions screen reduce them to one line.

---

## 14. Opponents and the raid plans

- **Raiders** have a base. It lies within 1 AU of Vesper Works and outside its low-burn reach, at a place the raid plan fixes; it has a guard of 2 to 4 and an outpost's clock. Arden has no body there, so the base is a body of its own: a group of one body, on its own orbit, which the raid plan sets between 0.3 and 1 AU from Vesper Works (the owner's answer of 4 December 2026). A raid from it is a journey between groups. It is not drawn, and is not named to the player, until it has been found. Raids leave from it. A raider reads the view of its base and nothing else: it has a sensor of Pale Harbor's class, and it sees what that sees, as old as the light. When outnumbered beyond its accepted odds it refuses battle, by the same rule as anyone (D19, D39).
- **Finding the base.** Three ways: a Shadow report on a raider that was seen leaving it, because where a track began says whose it is; the Home array pointed at Vesper for a day; or a tip from the trader. Once found it is a target for a strike. When it falls, raids stop for the rest of the run, and the first aim is met.
- **The Lantern Line** calls at Vesper Works and at Halla every few days. It sells propellant for materials (response 5, "buy"), by its own freighter, and from time to time offers an opportunity: a tip about a contact, or about the base. Offers travel at light speed, like any other deed. It cannot be attacked.
- **The Meridian Compact** holds two of Oro's moons. Its ships move between them at low burn and are seen by the Home array. It never attacks in the MVP. Its strength is reported as 4 to 6.

**The raid-plan file** is plain text, one line per raid, kept outside the repository and passed with `--raid-plan <path>`. It starts with a seed line and a line that places the base. Each raid line gives the start time, the strength, the target, a behaviour (`burn`, `low`, `coast` or `convoy`), the thrust and the accepted odds.

**Three plans, and a generator.** *The three plans are superseded with stage 7 (D183), and nothing takes their place: B's scripted raids (D150) test the colony's defence and its governor, not the rules these plans were written to break. The seeded generator stays, for S4.11's sweeps.* The design partner writes three plans before stage 7 and no player opens one until its debrief. Two are ordinary. The third is written to break the rules, and contains at least: a probe that reads a standing answer followed by a strike inside the delay; a contact held near a settlement for three days without arriving; an arrival at double strength timed for just after the ruler's last evening visit; and a feint at one settlement with the real force at another. A seeded generator in `Simulation` produces further fortnights from the same vocabulary, for the thousand runs of S4.11 and so that no single author's sense of drama sets the pace.

---

## 15. The gates

The reasoning behind the thresholds is in Reviews/2026-12-04/MvpValidationPlan.md (removed on 14 December 2026; in git at Design/Reviews/2026-12-04/MvpValidationPlan.md, commit `6eb5c67`), which was written for a route with a paper and a console stage; what survives of it is here. The thresholds are judgement, not measurement; the owner changes any he disagrees with before the gate is played and not after.

**G0 and G1B, whole.** These are the two gates the plan plays (D183). Section 2's rows hold their pass and change of course; this table holds the whole of each, and the debriefs follow it. One run plays both: stages A and B through day 28, judged against both gates (D237), played by the owner alone (D372).

| | **G0** The first week, A, days 1 to 7 | **G1B** Through the charter, B, weeks 2 to 4 |
|---|---|---|
| Who plays | The owner alone (D372). No newcomer is found, and what only a newcomer could answer is dropped: the unaided first session, questions 12 and 13 below, and question 1 of G1B's debrief. One person who does not know the story plays the first week before the cut, outside the gate, and is asked questions 12, 13 and 18 (D469; C-81 of `Plan.md`). | G0's players, on the run G0 began (D159, D237). A player who missed G0 starts at day 1 on the same build. |
| The build | One build, cut at item C-13 of `Plan.md`. A's save format is fixed by it, and SB.2's fixture is written by it (D142, D237). From G0's first day to G1B's close nothing goes into it (`Plan.md`, section 5). | The same build as G0. A run goes on past day 28 (D268). |
| What is logged | `Visits.csv`, with each visit's two answers, "Did you want this visit?" and whether the player wants the next; `MapUse.csv` (D225); the `first-session` row of `Milestones.csv`; `Choices.csv`; `Events.log` beside `Beliefs.log`. `Orders.csv`, each order by its kind and what began it, the station's work named: the runs set, the looks, the works and the foot moved, the parts built and the Array pointed (C-64). `Tools/G0Report` prints days returned, visits a day, the median visit and the mean actions a visit by day, and the orders by kind (ADR-038). | G0's logs, and SB.12's: the empty visits by week through day 28, counted from the decisions the seat sent in each; the `colony-founded` row; a row of `Choices.csv` for each request sent, altered, refused or granted; the pause between builds (D155). `Tools/G0Report --weeks` prints them by week, with the mean actions a visit (ADR-038, "Extended: the weeks of B"). |
| Pass | Each player returns on at least 5 of the 7 days without being asked, and the visits a day hold steady from the first three days to the last three (D116). The second condition, a newcomer's first session on the hints alone, is dropped (D372). | Each player returns on at least 5 of 7 days without being asked, through week 2 and through week 3; and each founds a governed colony by day 28 (D141, D212). A founding outside a visit takes the day the player's calendar gave it (D258). |
| Change of course | None on a visit's length: the line of a median visit over 10 minutes on day 4 is dropped (D381), since a visit is now about 15 minutes (D376). | More than about 1 visit in 5 empty in week 2 or in week 3: the stream of opportunities and the governor's requests are revisited before more is built (D158). The empty visits are read from SB.12's logs (D263). |
| Measured, and not a criterion | Visit length (D116). Whether every visit ends with something in motion (D116's set-aside). Whether besieged players stop returning, for the siege's tuning (D172). Beside D158's count, the answers to "Did you want this visit?" and whether a card or the player began each order (D264; the origin of every order is logged once C-01 is in). The actions a visit, against D376's about 20, and the station's work among the orders: whether the runs, the looks and the moves are done, and how often (C-64). | The share of empty visits, about 1 in 10 in week 2 in the model (D141's set-aside). Week 4 (D212). D264's lines, and the actions a visit and the station's work, as at G0. Who was away between day 24 and day 26, when the raid on the colony fell (D267). Whether the freighter, its research and the supply rule earned their place in B (`Game/Outpost-Modules.md` 3.1). The two answers for the stage after B's aim (D268, D372): whether players changed anything at the colony between the raid's sighting and its landing, read from the logs; and week 4's visits holding a decision that is not a stream card, beside the model's 9 to 15 of 28. |
| The debrief | Below (D188), with questions 17 to 19. | Below, written for G1B. |

**What is logged for G1 and G2**, from S4.9 onward, in the run folder:

- `Visits.csv`: start, end, length, entries shown, actions taken; expected reports that landed since the last visit; whether the expected list or the timeline was opened with nothing to decide; and the two questions asked at the end of every visit.
- `Choices.csv`: every response, chosen or applied; whether it began from a report or from the player; whether it was decided in person or by doctrine; the window from sighting to act-by; whether an order could have arrived in time, and whether it could have with the delay off; the thrust chosen and the alternatives; whether the standing answer was the governor's default.
- `Events.log`: the true course of events. `Beliefs.log`: what the seat believed when each event was received.
- Per pool, per day: the lowest reserve reached. Per day: doctrine changes and operations started. For any run at a delay scale other than 100: the time from each order at home to its confirmation.

| Gate | Pass | Change course |
|---|---|---|
| **G1** The loop on list screens, with time sped up | From S4.11: across a thousand generated fortnights no response is best in under 10% or over 70% of its situation's decisive occurrences, those where some answer changes what is lost for good by more than a material, a tie within a material counting as best for each response in it (the owner's decision of 5 December 2026), except Shadow, whose 71.8% of decisive inbound contacts on the rerun the owner accepted on 5 December 2026 as a known edge, to be revisited after G1's play half, and Buy them off, whose 85.6% of decisive assaults on the rerun of 6 December 2026 the owner accepted the same day as the usual right answer to an assault the defence cannot win (`GameDesign.md` D77); the decisions that differ between delay scales 100, 500 and 0 have been counted; on every night of the set (`Design/Playtests/Rules1-Checks.md`), measured over one day after the raider arrives, what was lost for good differs between the three rulers by under a tenth of a week's output under at least one guard rule; at least one target repays its capture inside about six weeks, and raiding stores at range does not pay. From play, once the tutorial of S4.20 has landed (D68), and on hold with it under D87: the owner and one other person each play a generated fortnight on the build in under an hour, and can say why each outcome happened. | A dominated response: change the catalogue before the map is built. Players cannot say why an outcome happened: fix the report before anything else is drawn. At the Pale, fewer than one decision in five differs between scale 100 and 0: the delay is decoration there, and "layout or thrust" (`GameDesign.md` 3.2) is decided on the scale-500 run. Presence still pays under both guard rules: slow battles are considered. No target pays the attacker: a protection comes out. |
| **G2** The playtest. *Superseded by D183: not owed; G0 and G1B replace it.* | The owner's visits a day in the last three days of a run are at least 70% of the first three, unprompted, and the other player returns on five days of seven without being asked. Each can retell one outcome they put down to their own standing answer. At least one action in five is started by the player. At least one expected report lands per visit, on average. No single thrust is used in more than four moves of five. After the five days away, what was lost feels earned and the catch-up is read in under ten minutes. All three readers can say how old a report is, where a contact could be now, and when they would know an order worked; of the Farpoint example (3.5), two of three answer "can you still do anything, by when, and when will you know?". | By day 4, under one visit a day and "nothing to do": the loop needs something to want before anything else is built. Fewer than one action in five self-started: it is an inbox, and operations (D40) are reopened. Under one expected report per visit: tune the supply of events, not the interface. The scale-500 arm is preferred, and home confirmation times are tolerable to someone who is not the owner: thrust and spacing are reopened. The two clocks are misread: one "you hear at" clock. |

**G0's debrief (D188, 8 December 2026).** The owner set it before G0 is played; it replaces the G2 debrief below. Questions 12 and 13 were for the newcomer alone and are not asked, since the gates are played by the owner, who knows the answers (D372). Each says whether it is kept from G2's eleven, adapted from one, or new.

*Evidence,* in place of the raid plans and `Events.log` beside `Beliefs.log` for every event:
- `Visits.csv`;
- `MapUse.csv`, for question 4: each visit's time on the System map tab and the cards opened there (D225);
- the `first-session` row of `Milestones.csv`;
- `Tools/G0Report`: days returned, visits a day, the median visit and the mean actions a visit by day, and the orders by kind, the station's work named;
- the run's `Events.log` beside `Beliefs.log`, for the scout and the day-9 raid.

1. **Adapted.** Which choices felt real and which were obvious: what to build on the free sites, what to research, which opportunities to take? Did one expire before you could act (D120, D121)?
2. **Adapted.** When your standing answer for unknown ships acted on the scout (day 3 to 5), did the outcome feel like yours? Would you have answered differently in person?
3. **Kept.** Was there a moment of helplessness, and was it drama or annoyance?
4. **Adapted.** Did Cradle, Veil and the far places on the map (Marrow, Tessaly) feel like different places? Did the far ones make you want to reach them (D176)? Did you go to the System map tab, and what for (D175)?
5. **Adapted.** What did the rail, a body card or the outpost's report fail to tell you that you needed?
6. **Adapted.** What did you want to build, order or send that the game did not let you do?
7. **Kept.** What were you trying to achieve this week?
8. **Adapted.** If the scout or the day-9 raid cost you anything, would being there at the time have prevented it?
9. **Adapted.** After the first raid was sighted, what was the first thing you tried to do?
10. **Kept.** Did it look and feel like the game you meant? What on the screen got in the way?
11. **Adapted.** At the end of each visit, did you want the next one? Did "next news" tell you when it was worth coming back, and did you come back then?
12. **Dropped (D372): newcomer only.** At which step of the first session did you need help? Did the hint on the rail tell you enough, too much, or too late? (G0 judges the first session "with only the hints", D116.)
13. **Dropped (D372): newcomer only.** Did you understand that a report or a contact was hours old when you saw it, the first "old light" (D118)?
14. **New.** What did you do in a visit with nothing to decide? Was a visit ever longer than you wanted? (A visit is meant to be about 15 minutes, D376; the line of 10 minutes on day 4 is dropped, D381.)
15. **New, only if Cradle was besieged.** Did the siege make you want to come back, or keep you away? (D172: G0's logs are to show whether besieged players stop returning.)
16. **New.** Did the day-9 raid's outcome feel like the result of what you built in week 1, or like luck? The margin is knife-edge: in the model, Veil founded about 2 hours later (D195) turns a balanced player's week from losing nothing to losing a guard (`Game/Outpost-Modules.md` 3.1). Does a margin that thin matter to a player, or is it invisible?
17. **New.** When the scout was sighted on day 3, by when did you think an answer was needed? (The act-by rule is confirmed or replaced on the answers, 3.11.)
18. **New, asked first.** What did you want to find out? It is asked before any question that names the raiders or the first expedition (D275; `Game/Story.md`, section 6).
19. **New (C-64).** Did the station's work, the runs, the looks and the moves, feel like choices of yours or like upkeep? When a run's end brought you back, did you want that visit? (Whether the work is wanted is G0's to say, `Game/Station-Work.md`; read beside D264's answers and the orders by kind.)

None of G2's eleven is dropped outright. Questions 4, 6, 8 and 9 lose their Arden specifics: the Pale and Vesper, the response catalogue, the raid plans' losses, and "the first loss".

**G1B's debrief.** Written for the first time here, from the review of 14 December 2026 (P-19, P-14). It is asked once, when G1B closes, of each player, with the logs of the table above as the evidence. Question 1 was for the newcomer alone, since the owner knows the two candidate aims, and is not asked (D372).

1. **Dropped (D372): newcomer only.** What will you do next week? (It was the second of three answers for the aim, D268. It is asked before any question that names the raiders' base or Tessaly Reach.)
2. **New.** When the raid on Marrow was sighted, what did you expect to lose there? Did you change anything at the colony before it landed? (Read beside the logs for the first of the two answers, and for who was away, D267.)
3. **New.** When the raid on Marrow was sighted, by when did you think an answer was needed? (The act-by rule of 3.11, as G0's question 17 asks it of the scout.)
4. **Adapted from G0's 7.** What were you trying to achieve in weeks 2 and 3?
5. **Adapted from G0's 14.** What did you do in a visit with nothing to decide? (D158's count, read beside the player's answers to "Did you want this visit?", D264.)
6. **Adapted from G0's 19.** Once the colony needed you too, did the station's work keep its place in your visits, or wear on you? (Read beside the actions a visit by week.)

**The debrief, written for G2** and the Ruler's Desk at Arden. It is kept as written, and is not G0's: G0's is above (D188). It opens the raid plans, reads `Events.log` beside `Beliefs.log`, and answers, with the logs as the evidence:

1. Which decisions felt like real choices, and which were obvious?
2. When a standing answer fired, did the outcome feel like yours? For each one: would you have chosen or ordered differently in person?
3. Was there a moment of helplessness, and was it drama or annoyance?
4. Did the Pale feel different from Vesper, and Vesper from Home?
5. What did a report fail to tell you that you needed?
6. Which responses did you never choose, and what did you want to do that the catalogue did not allow?
7. What were you trying to achieve this week?
8. Which losses would being awake have prevented?
9. After the first loss: what was the first thing you tried to do?
10. Did it look and feel like the game you meant? What on the screen got in the way?
11. At the end of each visit, did you want the next one?

---

## 16. ADRs this plan writes

| ADR | Decision | Task |
|---|---|---|
| ADR-001 | Projects, edges and namespaces | S0.2 |
| ADR-002 | Window and presentation | S0.5 |
| ADR-003 | Microsoft's NuGet packages, and MsQuic for UDP traffic | S0.2 |
| ADR-004 | Units, time, the flat world, rigid groups and their frames | S1.2 |
| ADR-005 | Reproducibility within one build; integer state; no cross-platform determinism | S1.4 |
| ADR-006 | The save format | S1.7 |
| ADR-007 | Text through DirectWrite and a glyph atlas | S2.2 |
| ADR-008 | Physical millimetres, from the display's EDID | S2.4 |
| ADR-009 | The three tiers of knowledge and their check; the measured cost of sensing | S3.3, S3.8 |
| ADR-010 | The conflict engine: settlements, arrivals, fights, sieges and the response budget | S4.1 to S4.3 |
| ADR-011 | Doctrine: situations, responses, act-by, convoys and summaries | S4.4, S4.5, S4.10 |
| ADR-012 | Operations and the plain orders of section 12 | S4.6 |
| ADR-013 | The desk and the ledger, from the seat's view | S4.7 |
| ADR-014 | Raid plans, the raid generator and the records of the run logs | S4.9 |
| ADR-015 | The run folder, visits and the developer controls | S4.9 |
| ADR-016 | The seat screens and the one-process run host | S4.8, S4.9 |
| ADR-017 | The map's view: precision, free zoom, following a group, and the chooser | S5.1, S5.2 |
| ADR-018 | The timeline strip | S5.3 |
| ADR-019 | Restoring a run with a base, and filling the run's logs | S4.9b |
| ADR-020 | Tests in parallel shards, and clang-tidy in a job of its own | none: CI, outside the plan |
| ADR-021 | The tilted map: projection, picking and the cues of depth; amends ADR-017 | S5.4, S5.5 |
| ADR-022 | The interface kit's overlay layer: popovers and coach marks (D58) | S4.12 |
| ADR-023 | The drill's run, kept apart from the real run (D58) | S4.18 |
| ADR-024 | The Briefing screen: pages of whole blocks, the delay bar's layout, and the hints file | S4.14 |
| ADR-025 | The command dashboard (D64) | none: the owner's redesign |
| ADR-026 | Complete the native dashboard (D65) | none: the owner's redesign |
| ADR-027 | Reserved for the tutorial's engineering choices, and not yet written | S4.20, on hold (D87) |
| ADR-028 | C++/WinRT, for calling Windows Runtime APIs from the client | S4.20 |
| ADR-029 | The outpost and its build queue | SA.1 |
| ADR-030 | The base view and the event rail | SA.5, SA.6 |
| ADR-031 | Research and the Lab | SA.2 |
| ADR-032 | Ships, surveys and founding | SA.3 |
| ADR-033 | The first week's scenario: Valen, the scripted raids and the opportunity stream. Extended: the seat's view of the stream | SA.4 |
| ADR-034 | The outpost report and the build orders. Extended: the ship orders | SA.1, SA.3 |
| ADR-035 | The first week as a hosted run | SA.4 |
| ADR-036 | The rail reads the Briefing | SA.6 |
| ADR-037 | The system screen, and the trader's ship as a contact | SA.8 |
| ADR-038 | The logs G0 reads | SA.10 |
| ADR-039 | CI runs what a change needs | none: CI, outside the plan |
| ADR-040 | The system map's look (D175 to D178) | SA.8, after the pause |
| ADR-041 | The outpost's look, and the planet shader (D179 to D182) | SA.5, after the pause |
| ADR-042 | The chamberlain's hints (D118, D184, D190, D192, D262) | SA.7 |

ADR-006's save format has a section for each format and each extension of format 12, in the order they landed: format 12 itself (SA.1); as SA.4 extends it; the outpost report and the build orders; research (SA.2); as SA.3 extends it; the ship orders; the seat's view of the opportunities; research orders, the first to leave earlier saves readable; and format 12 as a whole, in byte order. ADR-031 and ADR-033 each carry a "Universe format 12, extended" section of their own. Each ADR's status line says what it implements.

The numbers are given in the order the tasks are expected to land. If they land in another order, the ADRs are numbered in the order they land.

## 17. Risks to the plan

- **The first answer comes late.** Whether the loop is fun is first learnt at the end of stage 4, after the engine, the text and the interface kit exist (D53). Three things shorten the wait: the loop is played on lists before the map is built; the catalogue lands two situations at a time; and S4.11 finds a dominated response by test, before a person has to.
- **The catalogue goes into code unplayed.** Section 13 was written to arithmetic, not to anyone's experience of it. Changing a response after stage 4 means changing its tests, so G1 is where the catalogue is expected to change.
- **The interface is the largest piece.** The text, the interface kit, four list screens, the map and the timeline are likely to cost more than the simulation. The order of work is the mitigation: stage 4 accepts plain screens, and the map follows the first played loop.
- **Few people can play it.** A player needs a Windows machine with AVX2 or a Snapdragon X-class device (`AGENTS.md` R16), and nothing can be played by chat. G0 is played by the owner and at least one newcomer (D119), and G1B by each player through weeks 2 and 3 (D141); more is better. G2's three readers are not owed (D183).
- **The sensing cost** rests on an estimate. It is measured in S3.8, early, with the remedy named.
- **Touch on the tablet** is tested from stage 0 onward, not at the end.
- **The act-by rule** is a design default made to unblock the build (3.11). If the playtest shows it is wrong, it changes the feel of doctrine more than any other single value.
- **Three rules are decided and unplayed** (D54, D55, D56). The guard rule is kept as a tuning value so that S4.11 can test its alternative; the other two are what the adversarial raid plan is written to probe, and with that plan superseded (D183) they go unprobed until play.

## 18. Points raised against `AGENTS.md`

Both were raised on 3 December and neither is open now.

1. **R7 and headers with no primary type.** Settled on 4 December: R7 now says that such a header is named for what it holds, which covers `WindowsHeaders.h` and `Tuning.h`.
2. **`HeaderFilterRegex` matches only `*Tests` folders today.** Settled in S0.2: it lists every project of ADR-001, and `CheckProjectFiles.py` fails when a project is missing from it.

## 19. Where the old task numbers went

Against the plan of 3 December. Tasks not listed kept their number.

| Old task | Now |
|---|---|
| S2.5 (the map, first pass) | S2.5 (precision and three framings) and S5.2 (free zoom) |
| S3.3 (`Order`) | S3.5 |
| S3.4 (`SeatView`) | S3.3 (views by place) and S3.4 (tracks) |
| S3.5 (the boundary) | S3.6 |
| S3.6 (the map draws beliefs) | S5.1 |
| S4.6 (the plain orders) | S4.6, as operations |
| S4.7 (six screens) | S4.7 (the desk and ledger models), S4.8 (four list screens), S5.1 and S5.3 (the map and the timeline) |
| S4.8 (summaries) | S4.10 |
| S5.1, S5.2, S5.3 | S6.1, S6.2, S6.3 |
| S5.4, S5.5 (logs, developer controls) | S4.9 |
| S5.6 (Release builds) | S6.4 |
| S6.1 (the raid plan) | S6.5 |
| S6.2 (the playtest) | S7.1 |
| S6.3, S6.4 (debrief, findings) | S7.3, S7.4 |
| New | S3.8 (scale, measured), S4.11 (the rules held by tests), S6.6 (shakedown), S7.2 (readers) |
