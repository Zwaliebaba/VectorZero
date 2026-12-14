# What became of the first review

Made on 14 December 2026 by matching each item of the first review (`Design/Reviews/2026-12-04/`) against the decision log, D33 to D262, and the present text of `Design/GameDesign.md`, `Design/Overhaul.md` and `Design/MvpPlan.md`: it is bookkeeping and not a new judgement of the design; State is the item's standing today, so an item whose subject was retired after a decision answered it is `overtaken` with that decision still named; the last column says whether the concern is live in the outpost-first game, whatever the State; and a reading that no document states is marked as an inference.

## Findings F-01 to F-29

| Item | What it said | Answered by | State | Evidence | Carries into the outpost-first game? |
|---|---|---|---|---|---|
| F-01 | The loop is only reactive: the player answers and never proposes; make the operation the unit of initiative. | D40; D51 and D114 for drafted requests | partly | `Design/GameDesign.md:498`: D40 is provisional until the playtest; its one-in-five test was dropped with G2 (D183, `Design/Overhaul.md:816`) | unclear: the player builds and sends ships; D40's one-in-five test is dropped |
| F-02 | Whether the loop is fun is tested last, once, on its author; play it on paper and a console first. | D35, D36, D53 | partly | `Design/GameDesign.md:877`: gate criteria and outside players were kept; the paper and console stages were set aside (D53) | yes: only the owner's play is recorded; G0's newcomer is held (D237) |
| F-03 | Light delay decides nothing for six to eight weeks, though the game is described by it; measure, then fix layout. | D33, D38; layout or thrust is open question 18 | partly | `Design/GameDesign.md:938`: the comparison was run on 5 December and the choice deferred to G1's play half, on hold (D87) | yes: B's colony is 5 light-minutes out (D144); question 18 open |
| F-04 | About six of fifteen responses are live, the fight rule has a dominant policy, and six economic rules are missing. | D55, D57, D61, D63, D75 to D77; the rewritten catalogue has no D number of its own (`Design/MvpPlan.md:683`) | closed | `Design/MvpPlan.md:807`: G1's sweep; Shadow at 71.8% and Buy them off at 85.6% were accepted by the owner | unclear: buy-off is best in 85.6% of assaults, accepted (D77) |
| F-05 | Slow sieges protect walls, not forces: a guard dies overnight; D12's week has no unit and D11's example breaks it. | D42, D43, D45, D54 | closed | `Design/Playtests/Rules1-Checks.md:9`: D54's scripted nights were run and held under both guard rules; `Design/GameDesign.md:926` still says "provisionally", so closed is an inference | no: the shield (D135, D198) and one sack (D167) keep it |
| F-06 | Being at the screen still pays near home; relief cannot be made standing; a stale order executes blindly. | D41, D50, D56, D121 | partly | `Design/GameDesign.md:923`: when relief leaves (D56) is settled provisionally; presence held on G1's nights (`Design/Playtests/Rules1-Checks.md:9`); `Design/Overhaul.md:98` | yes: relief is the fourth Guard research in the overhaul (D108) |
| F-07 | The exposed mark assumes a 1 g attacker and ignores the siege clock; show a response budget instead. | D42, D52 | closed | `Design/GameDesign.md:625` | unclear: Overhaul.md names no response budget (searched budget, exposed, relieved) |
| F-08 | A lone ship that never fights taxes a neighbour for nothing; hops round to zero propellant; a sighting hides size. | D45, D52, D55 as amended on 5 December; `Design/MvpPlan.md:244`, `Design/MvpPlan.md:691` | partly | `Design/GameDesign.md:929`: a raider on rails that goes home unidentified still keeps a settlement standing to, left for the playtest | unclear: A and B's raids are scripted, so nothing feints yet |
| F-09 | The flight model has no frame and no encounter rule; moving moons cost a solver and create no decision. | D37 | closed | `Design/GameDesign.md:225`; but D195 (`Design/Overhaul.md:983`) gives Valen's home moons flights of 3 h 29 to 12 h by date, and neither row marks an amendment | yes: D195 makes home-group flights depend on the date again (inference) |
| F-10 | Knowledge has two tiers where the rules need three, and one seat where they need several; sweeps cost too much. | D39, ADR-009 | closed | `Design/GameDesign.md:392`; the twenty-empire neighbourhood is measured in `Design/ADR/ADR-009-Three-Tiers-Of-Knowledge.md:137` | no: the overhaul builds on it (D246) |
| F-11 | The MVP fortnight has nothing to want, cannot reach its far region, and rests on one sealed raid plan. | D36 | overtaken | D86 and D183: Arden is a test scenario, and stage 7 and G2 are not owed; `Design/MvpPlan.md:790` | yes: nothing replaces the adversarial raid plan (MvpPlan.md:790) |
| F-12 | The console mockup contradicts the documents in eleven places and shows uncomputed percentages; section 4.2 describes a deleted image. | D49 | closed | `Design/GameDesign.md:281`; the image stays in the tree as a reference for the look (`Design/Mockups/README.md:10`) | no: D104 holds the overhaul's mockups to D49's rule |
| F-13 | Of 36 worked figures nine are inconsistent and one is wrong; correct them before tests are written against them. | none found by number; the figures are corrected in the text (inference: with the revision of 4 December) | closed | `Design/GameDesign.md:372`, `Design/GameDesign.md:431`, `Design/GameDesign.md:623`, `Design/GameDesign.md:648`, `Design/MvpPlan.md:244`; searched "go dark" and "12 days away": gone | no: Valen's figures are measured by the game's planner (D195) |
| F-14 | The design centre is undeclared: one human, twenty or five thousand; declare one to fifty, solo first. | D34 | closed | `Design/GameDesign.md:735` | no: D34 stands; stages A and B are played alone |
| F-15 | Nothing drains wealth or strength in a universe that never resets; add upkeep, capped stores and lossy capture. | D45; D127 and D148 for the store's limit | partly | `Design/GameDesign.md:931` and `Design/GameDesign.md:847`: the rate of upkeep is open; `Design/Overhaul.md:583`: upkeep stays out of B (D161); no two-year run found (searched "two years" and "veteran against" in Playtests, MvpPlan.md and Overhaul.md) | yes: upkeep stays out of A and B (D161); risk 11 untested |
| F-16 | No rule says where a newcomer starts, and a lone human runs out of world after the first conquest. | D46 | closed | `Design/GameDesign.md:741` | no: one human in Valen through stages A and B |
| F-17 | The first session and first week are undesigned and untested: three or four taps, then about one event a day. | D50, D78, D94, D118, D122, D184, D262; its test is G0 (D116, D119) | partly | `Design/GameDesign.md:80`: D50 is provisional until someone who has not read the design plays it; `Design/MvpPlan.md:14`: that newcomer is still wanted | yes: it is the overhaul's stage A; G0 is not yet played |
| F-18 | An absence between one day and six months is unprotected, and a visible dormant mark is a target. | D41, D42, D48, D51, D54 | partly | `Design/GameDesign.md:843`: the yardstick for two weeks away is "to be set"; `Design/Overhaul.md:819`: the five-days-away check went with G2 | yes: absence yardstick unset; five-days-away check dropped with G2 (D183) |
| F-19 | Offence has no model, motive or price; a siege is a countdown; never extending is the safe strategy. | D40 (strike as an aim), D43, D47 | partly | `Design/GameDesign.md:926` and `Design/GameDesign.md:939`: what happens in a siege, and whether any attack pays, are open; on Arden three captures repay (`Design/Playtests/Rules1-Checks.md:183`) | yes: Overhaul.md gives the player no strike (searched strike, attack) |
| F-20 | A standing answer is a constant that one free probing ship reads; let it be a function of odds. | D41, D52, D55 | partly | `Design/GameDesign.md:456`: D55 is provisional until an adversarial raid plan probes it; `Design/MvpPlan.md:790`: that plan is superseded | yes: D55's probing plan is superseded; temperaments set the odds (D247) |
| F-21 | The interface is desk-sized, fails its own 9 mm touch rule, and draws no far-frontier state. | D49, D58; then D81, D92, D93, D105 for the screens that replaced them | overtaken | D117: the list screens were retired by SA.9 (`Design/GameDesign.md:314`, `Design/Overhaul.md:254`) | yes: D93's faded colony is the far-frontier state; three-reader test dropped (D183) |
| F-22 | Growth removes decisions and adds none: thirty settlements are the same six items; state a rule of scale. | D51 | closed | `Design/GameDesign.md:526` | unclear: A and B reach one governed colony (D82); campaigns open (GameDesign.md:504) |
| F-23 | AI empires that only react cannot start anything and cost more than the MVP's whole simulation; use one autopilot. | D47, D51 | closed | `Design/GameDesign.md:774` | unclear: Valen's raids are scripted (D122, D150); stage-two settlers not built |
| F-24 | Moving the seat is rarely worth deciding, and instant succession moves the player faster than light. | D44; D40 for moving the seat as an aim | closed | `Design/GameDesign.md:380` | no: Overhaul.md names no succession (searched successor, succession, court ship) |
| F-25 | Waiting has an end and no middle: nothing happens between sending an order and reading its outcome. | D40, D50, D120 | partly | `Design/GameDesign.md:498`: D40's dated expectations are provisional; `Design/Overhaul.md:817`: one expected report per visit was dropped with G2; `Design/Overhaul.md:2481` | yes: week 2 as waiting for timers is Overhaul's open item 6 |
| F-26 | Allies in a voice chat and second accounts step round the delay; D16's two protections do not hold. | D15 as reworded, D16 as restated; D43, D45, D46, D48 | partly | `Design/GameDesign.md:707` and `Design/GameDesign.md:941`: relief by treaty is proposed and not decided; how far a home sees is open (`Design/GameDesign.md:709`) | no: one human until a second seat exists (MvpPlan.md:124) |
| F-27 | Honours reward sprawl and fed accounts, and are awarded only across the whole universe. | D48 | closed | `Design/GameDesign.md:808` | no: no ages or honours in stages A and B (searched honour) |
| F-28 | Who hosts the universe, for how many, and how a never-reset save migrates are all unscoped. | D34, D46; D142 for a first save migration | partly | `Design/GameDesign.md:940`: who hosts, and for how many, is open; the test universe is taken (`Design/GameDesign.md:747`) | no: no server in stages A and B; question 20 stays open |
| F-29 | The screen speaks as a console, not as people; colours and symbols carry several meanings; unknown has no symbol. | D58, D67, D93, D207, D209; none found for a first-person voice in reports | partly | `Design/UIDesignSystem.md:22`: colour never stands alone; D93's outline marked "not heard since" is the nearest to a symbol for unknown; the last transmission is still third person (`Design/Interface.md:330`); searched "voice" and "first person" in GameDesign.md, Interface.md and Overhaul.md: only D67's chamberlain | yes: the reports' voice is undecided; colour and shapes are settled |

## The executive summary's risks and recommendations

| Item | What it said | Answered by | State | Evidence | Carries into the outpost-first game? |
|---|---|---|---|---|---|
| Risk 1 | The core loop may not be fun, and the plan finds out last, on its author (F-02). | D35, D36, D53 | partly | `Design/GameDesign.md:877` | yes: only the owner's play is recorded; G0's newcomer is held (D237) |
| Risk 2 | The game is an inbox: the player answers and never proposes (F-01). | D40 | partly | `Design/GameDesign.md:498`; the risk stays listed with its one-in-five test (`Design/GameDesign.md:898`), which no gate now asks (D183) | unclear: the player builds and sends ships; D40's one-in-five test is dropped |
| Risk 3 | The first month is someone else's game: taps, timers, and the defining mechanic silent until week six (F-03, F-17). | D33, D38, D50, D78, D120, D184, D262 | partly | `Design/GameDesign.md:938`: layout or thrust is open; `Design/MvpPlan.md:14`: G0 awaits its newcomer | yes: the overhaul is that first month; week-2 risk open (Overhaul.md:2481) |
| Risk 4 | The night promise holds for walls only: guards die, relief cannot be delegated, the exposed mark misleads (F-05, F-06, F-07). | D41, D42, D52, D54, D56 | partly | `Design/GameDesign.md:923`: D56 is provisional; the guard and the budget are answered (see F-05 and F-07) | unclear: relief is a research unlock (D108); no response budget in Overhaul.md |
| Risk 5 | A universe that never resets has no drains, no placement rule, costly AI and no server (F-15, F-16, F-23, F-28). | D34, D45, D46, D47 | partly | `Design/GameDesign.md:931`: the rate of upkeep is open; `Design/GameDesign.md:940`: the host is open | yes: upkeep stays out of A and B (D161); host undecided |
| Rec 1 | Run the removed paper sitting this month, twice, with someone else as ruler, plus a paper first week. | D35 took it; D53 then set it aside | set aside | `Design/GameDesign.md:881` | no: G0 plays the built first week with a newcomer instead (D119) |
| Rec 2 | Change the route: simulation and console first, then list screens, then the map; criteria before each gate. | D35, D53 | overtaken | D53 set the console aside and kept lists before the map and gate criteria; D117 and D183 then replaced that route (`Design/MvpPlan.md:145`) | no: stages A and B each have a gate with criteria (D116, D141) |
| Rec 3 | Give the ruler something to say: the operation, thin, with no new screen, tested on paper first. | D40 | partly | `Design/GameDesign.md:498`: provisional until the playtest; its paper test was set aside (D53) | unclear: Overhaul.md names operations only for governors' requests (Overhaul.md:130) |
| Rec 4 | Repair on paper the catalogue, fight rule, guard, relief, response budget and rigid moon groups before stage 4 codes them. | D37, D41, D42, D54, D55 to D57; the catalogue of `Design/MvpPlan.md:683` | closed | Held by G1's checks (`Design/Playtests/Rules1-Checks.md:9`, `Design/Playtests/Rules1-Checks.md:183`) | unclear: D195 makes Valen's moon flights depend on the date again (inference) |
| Rec 5 | Say what the game is, for one to fifty humans; measure the delay scale before fixing the layout. | D33, D34, D38 | closed | `Design/MvpPlan.md:807`: the decisions that differ between delay scales 100, 500 and 0 were counted; the choice they inform is still open (`Design/GameDesign.md:938`, see F-03) | unclear: Valen is laid out (D107, D193) with question 18 open (inference) |

## The owner's decision backlog

| Item | What it said | Answered by | State | Evidence | Carries into the outpost-first game? |
|---|---|---|---|---|---|
| OD-01 | Whether to run the paper sittings before more code is planned. | D35 took it; D53 then set it aside | set aside | `Design/GameDesign.md:881` | no: G0 plays the built first week with a newcomer instead (D119) |
| OD-02 | The route to the first playable: paper, then console, then list screens, then the map. | D35, D53 | overtaken | D53 dropped paper and console and kept lists before the map and gate criteria; D117 and D183 then replaced the route (`Design/MvpPlan.md:145`) | no: stages A and B each have a gate with criteria (D116, D141) |
| OD-03 | The design centre: how many humans the game is designed for. | D34 | closed | `Design/GameDesign.md:735` | no: D34 stands; stages A and B are played alone |
| OD-04 | How the game describes itself, and its pillars. | D33 | closed | `Design/GameDesign.md:31` | no: D33 stands; D80 changes how its tests are held |
| OD-17 | The console mockup's status against the documents. | D49 | closed | `Design/GameDesign.md:281` | no: every mockup is illustrative (D104, Design/Mockups/README.md:3) |
| OD-05 | Motion inside a neighbourhood, and where forces can fight. | D37 | closed | `Design/GameDesign.md:225`; launch windows stay open (`Design/GameDesign.md:936`); see F-09 for D195 | yes: D195 makes home-group flights depend on the date again (inference) |
| OD-06 | How the delay is brought forward: presentation, layout, or thrust and spacing. | D38; open question 18 | partly | `Design/GameDesign.md:938` | yes: B's colony is 5 light-minutes out (D144); question 18 open |
| OD-11 | Three tiers of knowledge in place of two. | D39, ADR-009 | closed | `Design/GameDesign.md:392` | no: the overhaul builds on it (D246) |
| OD-07 | The operation as the unit of initiative. | D40 | partly | `Design/GameDesign.md:498` | unclear: the player builds and sends ships; D40's one-in-five test is dropped |
| OD-08 | Forces at night: the guard inside the walls, withdraw, or slow battles. | D54 | closed | `Design/Playtests/Rules1-Checks.md:9`: run under both rules and held; the text still says provisional (`Design/GameDesign.md:668`), so closed is an inference | no: the shield (D135, D198) and one sack (D167) keep it |
| OD-09 | Doctrine as a function, and relief as a standing answer. | D41, D55, D56 | partly | `Design/GameDesign.md:456`, `Design/GameDesign.md:923`; the plan that was to probe D55 is superseded (`Design/MvpPlan.md:790`) | yes: D55's probing plan is superseded; relief is a research unlock (D108) |
| OD-10 | The response budget, D12's unit, and what plunder takes. | D42, D43, D52 | closed | `Design/GameDesign.md:625`, `Design/GameDesign.md:592` | unclear: Overhaul.md names no response budget (searched budget, exposed, relieved) |
| OD-16 | Succession: how long the gap lasts after the seat is lost. | D44 | closed | `Design/GameDesign.md:380` | no: Overhaul.md names no succession (searched successor, succession, court ship) |
| OD-12 | The playtest's scenario and protocol. | D36 | overtaken | D86 and D183; `Design/MvpPlan.md:790`, `Design/Overhaul.md:819`; D119 keeps a second player | yes: adversarial plan and five-day absence dropped; nothing replaces them |
| OD-13 | What drains the economy. | D45 | partly | `Design/GameDesign.md:931`, `Design/GameDesign.md:847`: the rates are open | yes: upkeep stays out of A and B (D161); risk 11 untested |
| OD-14 | Placement, the lone human's world, and the first universe. | D46; D16 as restated | closed | `Design/GameDesign.md:741`; the treaty of its proposed text stays a proposal (`Design/GameDesign.md:941`), counted under F-26 | no: one human in Valen through stages A and B |
| OD-15 | What an AI empire is, and in what stages it is built. | D47 | closed | `Design/GameDesign.md:774` | unclear: Valen's raids are scripted (D122, D150); stage-two settlers not built |
| OD-18 | Honours and absence. | D48; D26 as amended | closed | `Design/GameDesign.md:808`, `Design/GameDesign.md:829` | no: no ages, honours or dormancy in stages A and B |

## Counts

| Table | closed | partly | open | overtaken | set aside | Rows |
|---|---|---|---|---|---|---|
| Findings F-01 to F-29 | 13 | 14 | 0 | 2 | 0 | 29 |
| Risks and recommendations | 2 | 6 | 0 | 1 | 1 | 10 |
| The owner's decision backlog | 11 | 4 | 0 | 2 | 1 | 18 |

## What is still open and still matters

Findings:

- **F-01** (partly): the operation (D40) is provisional until a playtest, and no gate now asks its one-in-five test (D183).
- **F-02** (partly): gate criteria and outside players were taken, paper and console were not (D53); only the owner's play is recorded.
- **F-03** (partly): the game is redescribed (D33) and the delay measured (D38), but layout or thrust is open (question 18) and B's colony is 5 light-minutes out.
- **F-06** (partly): relief is a standing answer (D41), its two forms are provisional (D56), and in the overhaul it is the fourth Guard research (D108).
- **F-08** (partly): journeys cost and size shows (D45, D52), but an unidentified raider on rails still keeps a settlement standing to (question 9).
- **F-11** (overtaken, carries): the Ruler's Desk fortnight is gone (D86, D183), and nothing replaces its adversarial raid plan.
- **F-15** (partly): the drains are decided (D45), their rates are open, and upkeep stays out of stages A and B (D161).
- **F-17** (partly): the first session is designed and built (D50, D184, D262) and not yet played by a newcomer (G0).
- **F-18** (partly): the yardstick for two weeks away is unset, and the five-days-away check went with G2 (D183).
- **F-19** (partly): a siege has a prize (D43), but what happens in one and whether attack pays are open, and Overhaul.md gives the player no strike.
- **F-20** (partly): the conditional answer (D55) is provisional until an adversarial plan probes it, and that plan is superseded.
- **F-21** (overtaken, carries): the list screens are retired (D117); the far-frontier state is now D93's faded colony, and no gate asks an outside reader to read it.
- **F-25** (partly): dated expectations (D40) are provisional; the overhaul's own open item 6 is week 2 as waiting for timers.
- **F-26** (partly): relief by treaty is proposed and not decided (question 21); nothing bears on it until a second human plays.
- **F-28** (partly): who hosts the universe is open (question 20); the test-universe sentence is taken (D46).
- **F-29** (partly): colour and shapes are settled (D207, D209); a first-person voice for the game's own reports is not decided.

The executive summary:

- **Risk 1** (partly): as F-02.
- **Risk 2** (partly): as F-01.
- **Risk 3** (partly): as F-03 and F-17.
- **Risk 4** (partly): the guard and the budget are answered; relief's form is provisional (D56), as F-06.
- **Risk 5** (partly): drains, placement and staged opponents are decided (D45, D46, D47); upkeep's rate and the host are open.
- **Rec 3** (partly): as F-01.

The backlog:

- **OD-06** (partly): as F-03.
- **OD-07** (partly): as F-01.
- **OD-09** (partly): as F-20 and F-06.
- **OD-12** (overtaken, carries): as F-11, and its five-day absence went with G2.
- **OD-13** (partly): as F-15.

Closed, so outside the list above, but marked as carrying or unclear: F-09 and OD-05 (D195 makes home-group flights depend on the date again, an inference), F-07 and OD-10 (Overhaul.md names no response budget), and F-04, F-22, F-23, OD-15, Rec 4 and Rec 5.
