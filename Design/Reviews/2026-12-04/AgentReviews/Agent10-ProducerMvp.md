# Vector:Zero design review — Indie Game Producer and MVP Specialist

Reviewer: Agent 10 — Indie Game Producer and MVP Specialist. Reviewed commit abe29a5 (main). Phase 1 independent review, written without sight of any other specialist's findings.

**About the figures.** Hours, months and shares of effort are my estimates, not measurements; PR-1 states the assumptions. Figures marked "arithmetic" follow from the design's own numbers and can be reproduced.

## 1. Verdict in brief

The MVP plan is the best-engineered document in the repository and its weakest experiment. It is a sound way to build a client and a simulation, and a slow and biased way to learn whether the game is worth building. On my estimate about four fifths of the work is done before the loop named as risk 1 can be played once, and the fortnight that finally answers it has one subject, who designed the rules, wrote the code and has by then played the loop many times at ×3600 while debugging. The scenario's own distances mean that nothing the player sends to the far region arrives inside the test, and the protocol prescribes the visit pattern that risk 2 is meant to measure. None of this needs the destination changed: an engine-drawn MVP is a reasonable thing for this owner to want. It needs the route changed — one evening on paper, then the `Simulation` library played from a console, with rendering as a parallel track — so that every stage ends in an answer and not only in a build. Beyond the MVP, the two largest unpriced items are AI empires (D18–D20) and everything the word "MMO" asks of one person: a server, a universe that is never wiped, and a population.

## 2. Strongest aspects

1. **The truth/belief boundary is a build rule** (MvpPlan 2.5, S3.5). The game's one promise, that a client holds only what its seat could know, is enforced by a checker. It is cheap now and could not be retrofitted.
2. **`Simulation` is headless by construction** (2.1, 2.6): no Windows header, positions as formulas of time, an event queue. Every cheap experiment in this review rests on it. The plan built the instrument and scheduled its use last.
3. **Tests replay the design's own stories** (S4.4: the D7 raid, the D13 siege, the D27 raider), so the design is executable.
4. **The debrief instrument** (S5.4, S6.1): a sealed plan with a recorded hash, and `Events.log` read beside `Beliefs.log`. It is the right way to examine this game on any medium.
5. **The scenario is tight on purpose** (MvpPlan 9; arithmetic). Home holds 60 propellant and burns 4 a day: with every convoy on time the reserve never falls below 13 days, and with V-7 lost the low-supply situation fires on day 5. The Home Squadron's trip to Vesper at 1 g costs 24 of those 60; to the Pale it would cost 96.
6. **The month-three start serves the right question** (D31). D23 itself puts the first 40-minute-old report in week 2, so a day-one start could not reach the delay inside a fortnight.

## 3. Significant weaknesses

**PR-1 — The first gameplay answer comes after about four fifths of the work.** MvpPlan 3–8 and 12; GameDesign 9 (D30, risk 1). *Confirmed as to task order; the hours are estimates.*

Every task, sorted by what it retires:

| Stage | Retires a technical risk | Retires a gameplay risk | Neither: rules the answer needs | Neither: infrastructure and process |
|---|---|---|---|---|
| S0 | S0.5 | — | — | S0.1, S0.2, S0.3, S0.4, S0.6 |
| S1 | S1.7 | — | S1.1–S1.6 | — |
| S2 | S2.1–S2.5 | — | — | — |
| S3 | — | S3.6 (risk 4, first sight) | S3.1–S3.4, S3.7 | S3.5 |
| S4 | — | S4.7 (risk 1, first loop) | S4.1–S4.6, S4.8 | — |
| S5 | S5.3, S5.6 | — | S5.1, S5.2 | S5.4, S5.5 |
| S6 | — | S6.2, S6.3 | — | S6.1, S6.4 |
| **Count** | **9** | **4** | **20** | **10** |

The loop of risk 1 can first be played at S4.7, the 32nd of 43 tasks. The real-time run starts after 39. The written answer is S6.3, task 42.

Effort, assuming one experienced C++ and Direct3D 12 developer writing by hand, each task including its tests, project-file edits, its ADR, a green CI on both platforms and the device run where the task says "Run", and nothing carried over from the sibling trees:

| Stage | Tasks | Estimate, hours | Share |
|---|---|---|---|
| S0 Foundations | 6 | 50–95 | 10% |
| S1 Simulation core | 7 | 45–75 | 8% |
| S2 Drawing | 5 | 110–220 | 22% |
| S3 Knowledge | 7 | 65–115 | 12% |
| S4 Command | 8 | 165–300 | 31% |
| S5 Scenario and run | 6 | 80–150 | 15% |
| S6 Playtest | 4 | 15–25, plus 14 days that cannot be shortened | 3% |
| **Total** | **43** | **about 530–980** | |

At 6, 10 and 15 hobby hours a week that is 21–38, 12–23 and 8–15 months. Two things would move it. If the three checkers and a D3D12 frame can be carried over from `Outpost.Warzone` (`AGENTS.md` says code can move between the trees; I cannot see that tree), take perhaps 60–120 hours off S0 and S2. If coding agents write most of the code (`AGENTS.md` is addressed to them), I would take 40–50% off the build hours and nothing off review, device runs or the fortnight: 6–14 months at 10 hours a week.

On these figures 81% of the effort is spent by the end of S4.7 and 97% before S6 begins. Presentation (`Engine` and the client) is 47% of the total, `Simulation` 43%, build tooling 8%.

**The critical path** is S0.2 → S0.5 → S2.1 → S2.2 → S2.4 → S4.7 → S5.6 → S6.2, with the simulation chain S1 → S3.1–S3.4 → S4.1–S4.6 joining at S4.7. The four largest tasks are S4.7 (six screens), S4.4 (the catalogue), S2.2 (text) and S2.4 (the interface kit); three of the four are presentation. No `Simulation` task depends on anything in S2.

Consequence: if the loop is dull, the owner learns it a year in, with a finished engine and a catalogue hardened into tests.

**PR-2 — The fortnight is too short for the scenario's own distances.** MvpPlan 9 and 12; D1, D2, D5, D31. *Confirmed by arithmetic.*

| Journey, one way | 1 g | 0.3 g | 0.1 g |
|---|---|---|---|
| Home to Vesper | 4.4 days; one round trip (8.9 days) fits | 8.1 days; no return | 14.0 days; arrives as the test ends |
| Home or Vesper to the Pale | 17.2 days; never arrives | 31 days | 54 days |

- Nothing the player sends to or from the Pale arrives. Strength is built only at Tuve and Vesper Works, so the Pale cannot be reinforced. Its pool holds 30 materials and earns none: one sensor (30) or one buy-off (20). What remains is doctrine changes, orders to convoy P-2 and the Pale Guard, and questions to the governor at ten hours a round trip.
- The seat cannot reach the Pale, and one round trip to Vesper is all that fits; it brings Vesper within seconds and puts Home 20 minutes away. "Where should the ruler be?" (D5) is built (S3.7) and cannot be felt.
- A 20-minute delay is invisible at the cadence the game asks for. With visits at 07:00, 12:30, 19:00 and 22:30 (the paper playtest's usual times) the gaps are 3.5 to 8.5 hours, and a 40-minute order-and-answer cycle is over before the next visit. At Home and Vesper, what decides whether doctrine fires is whether the player is at the screen during a one- or two-hour act-by window (2.10): absence, not light. Only the Pale's ten-hour cycle is on the scale of a day.

This is structural, not a tuning slip. At 1 g a ship covers 1.5 AU in 3.5 days, which is 12.5 light-minutes; a place one light-hour away is 7.7 days' flight, and five light-hours is 17 days. Any region where the delay is hours is more than a week away by ship. A two-week test can show ruling the far frontier by letter and never acting on it; a run that shows the action takes three to five weeks at 1 g.

Consequence: debrief question 4 ("did the Pale feel different from Vesper, and Vesper from Home?") has a predictable answer for the wrong reason, D5 goes untested although it is built, and the result of D22's slow, cheap flight mostly arrives after the test ends.

**PR-3 — The subject of the experiment is its author, and the protocol prescribes the result.** MvpPlan 1, 11, 12; D31; GameDesign 9, risks 1, 2, 4, 5. *Confirmed from the text.*

- Risk 2 asks whether a player returns three times a day. S6.2 instructs "a few visits a day", so `Visits.csv` records compliance. Only debrief question 7 measures desire, self-reported by someone with several hundred hours invested.
- Risk 4 asks whether old information is readable on a touch screen. The reader drew every mark and knows what each means.
- Risk 5 asks whether a simple AI ruler is a believable neighbour. The MVP has no AI ruler: raiders follow a file, the Compact "never attacks", the trader is a counter, and the judge wrote and tested "each raider behaviour" (S5.2). MvpPlan 1 claims risks 1 to 5; this build cannot test risk 5.
- By S6 the owner has played the loop many times: S5.5 is done at "a full raid played at ×3600 in a few minutes". The fortnight is not a first contact.
- The evidence is small. If the sealed plan holds six raids of two decisions each, that is a dozen decisions across some 56 visits, 0.2 a visit — the same dozen loops the paper sitting offered (PaperPlaytest, history, section 1).

The run has one real strength: it is a valid **stop** test. If its own author does not want the next visit, the loop is in trouble. It is not a valid **go** test.

**PR-4 — The scenario has nothing to want.** MvpPlan 1 ("Out"), 9, 10; D11, D31. *Confirmed from the text; the effect on play is a hypothesis.* Founding and research are out, and there is no target to attack, no milestone and no end condition. Each of the five situations is something done to the player. This is the inbox of H1 in its purest form, built on purpose: if the run is dull, it cannot say whether the loop is dull or the ruler was given no aim. It also blunts the signature moment. D11's fairness rule rests on the player having taken the risk ("and the player accepts that"), and here the scenario's author exposed Farpoint. A loss the player neither risked nor built measures neither the drama nor the annoyance.

**PR-5 — Presentation is half the build, and its acceptance tests exceed what the game needs.** MvpPlan 2.8, 2.9, S2, S4.7, 14; the current mockup. *The mismatches are confirmed from the text; the hours are estimates.*

- S2.4 is done when "a list of 200 entries scrolls with inertia". D9 says a visit holds about six items.
- S2.5 asks for smooth zoom across eight orders of magnitude. The Pale is 13,500 times farther from Home than Oro's moons are from each other (36 AU against 400,000 km), so at any scale that shows two regions each is a dot. The map is a three-level drill-down however it zooms.
- The circle of possibility (2.5) is 64,000 km in radius after one hour and 1.6 million km after five (arithmetic). A track from the Pale arrives five hours old, with a circle wider than the 400,000–900,000 km between Oro's moons; if the Pale's worlds are spaced alike, it covers the cluster. The map says least where the game is most distinctive.
- The mockup shows what S2 does not build: some twenty icons, planet art, dashed curved routes, a shaded cone, radio buttons, drop-downs, confidence percentages that need a model behind them, and tabs for Diplomacy and Contingency. The shapes pipeline draws rectangles, circles, rings and lines, and nothing says the mockup is not the acceptance target.

**PR-6 — The run cannot move between its two devices, and one sealed plan is one chance.** MvpPlan 2.7, S5.6, S6.1, S6.2. *Confirmed from the text.* S6.2 plays "on the desktop and on the tablet"; 2.7 writes one save under `%LOCALAPPDATA%` on each machine; nothing says how the run or its four logs travel. The only rehearsal is two days at ×60 (48 minutes of wall time), so sleep, resume and a real fortnight of the wall-clock seam are first exercised in the counted run. A fix that touches the save format ends it ("a new version starts a new run"), and by then the owner has seen the first days of the only plan.

**PR-7 — The rules have gaps that an hour on paper finds and that code will settle silently.** MvpPlan 10, S4.2, S4.4. *Confirmed from the text.* Three found by reading:

1. "Delay" costs 1 point in the catalogue table, but under the fight rule a delaying force that is doubled "escapes with half". Six against twelve leaves 5 by one sentence and 3 by the other.
2. The dug-in point is counted in a fight; whether it counts towards "the side with more left" is not said.
3. "Withdraw" sends a force "to the nearest settlement"; whether "outnumbered" applies to a guard already at its settlement is not said.

On paper each is a ruling and a finding: "The universe notes it as a finding and rules on the spot" (PaperPlaytest, history, section 5). In S4.4 each is decided alone and frozen into a test.

**PR-8 — The simulation is single-seat by construction.** MvpPlan 2.1, 2.5, 11; GameDesign 10 (D5, D19), risk 6. *Confirmed from the text.* `Universe::View()` returns one `SeatView`, and raiders take their targets from the plan, outside the knowledge model. The claim that `Simulation` "can move to a server unchanged" is not earned, and neither a second human nor an AI ruler bound by D19 can be put to this code. Indexing views by seat at S3.4 is small now and large later.

**PR-9 — AI empires are a second game, and D18 puts them in front of the first.** D7, D18, D19, D20; open question 17. *Hypothesis; the hours are estimates.* See scenario 8. D7 set aside commanders with judgement as "the hardest thing in this design for one developer to build"; an AI ruler that plans expansion and war is that judgement at empire scale, under fog.

**PR-10 — The process tax is real and front-loaded.** `AGENTS.md` 3, 6, 7; MvpPlan S0. *A cost, not a defect.* Five of S0's six tasks retire nothing. After them every pull request edits `.vcxproj` and `.filters`, passes three checkers and builds on two platforms; ten tasks end in a hands-on run and seven need the tablet in hand. I allow one to two hours a task for this, inside the totals above. The rigour is how the owner likes to work and is not the problem. The order is.

**PR-11 — The MMO half is unscoped.** D16, D17, D25, D26; `DesignPartnerPrompt.md` ("Nothing about the server has been decided"). *Hypothesis.* A universe that never resets needs a migration for every save-format change after it opens (2.7 has none), a host for years, and players. The client runs on Windows only, with an AVX2 floor on x64 and an ARMv8.7 floor on ARM64 (`AGENTS.md` R16). A realistic population is the owner and friends; second accounts, neighbourhoods of twenty, ages and inactivity are designed for a crowd that may not come.

## 4. Unvalidated assumptions

- That the owner, playing a build they wrote, is a player.
- That a visit is worth making at about 0.2 decisions a visit plus opportunities (D24), which in the MVP are of two kinds: a trader's offer and pointing the array.
- That what is built survives a "no". `Engine` does; S4.4–S4.8 and the six screens are shaped by the catalogue model.
- That "hobby, no deadline" makes cost free. Motivation is the budget, and a year without an answer spends it (risk 7).
- That the checkers and a D3D12 frame can be ported, and that a Snapdragon X tablet is to hand from S0.5.
- That decisions taken in one day are stable enough to build on for a year: D1 to D32, the reversal of D29 and the acceptance of a 6,500-word plan are all dated 3 December.
- That one human among scripts validates anything about many humans (D18, D31).

## 5. Unintended consequences

- **The raid plan becomes a demo reel.** Its author knows five situations must show in fourteen days. The scenario as the paper playtest told it had raiders hit shipping near Vesper "twice this month"; a plan with six raids in a fortnight tests a universe several times busier.
- **Farpoint is Chekhov's outpost.** The owner coded the exposure rule, the coasting raider and the last transmission, and knows which settlement is "rich, and exposed".
- **The catalogue hardens before it is tested.** A test for each of fifteen responses makes the first catalogue the expensive one to change, the opposite of what risk 3 needs.
- **Absence is mistaken for light.** Doctrine will fire at Home and Vesper because the player was away (PR-2), and the debrief may credit the delay.

## 6. Hypotheses H1–H9

**H7 — The MVP validates the wrong experience: confirmed as to coverage.** Onboarding, progression, retention by anyone but the author, and every multiplayer assumption are outside it by its own list (MvpPlan 1 "Out"; D31). Strategic depth is tested in its reactive half only, on about a dozen decisions (PR-3, PR-4). What it does validate is technical: the knowledge model, catching up, touch, text. Risk 1 is the right first question; the plan asks it last and of the wrong person. Settled by the gates in section 10.

**H8, cost side — partly confirmed.** True scale is cheap to build: `double` positions, formula orbits and an event queue (MvpPlan 2.3, 2.6) cost little more than a toy scale would, and the wide zoom can be cut (PR-5). The expensive decision is 1 : 1 time, and the designer pays for it before any player does: a pace question costs a fortnight a data point, a far-frontier action three to five weeks (PR-2), and physics forbids placing an hours-delayed region inside a short test. A hobbyist gets a handful of such experiments a year. What would settle it: play one seed at ×60 from text and at 1 : 1 for a week. If the compressed runs predict the answers to debrief questions 1, 2 and 6, most iteration can happen compressed and only question 7 needs real days.

**H9, D30 against the primary risk — confirmed.** GameDesign 9 calls risk 1 the one where "nothing else matters", and D30 moves its test behind 31 tasks; the document says so itself. It is a contradiction of sequence, not of intent. Section 9 argues both sides.

**H9, D17 against D18 — partly confirmed.** It is not a logical contradiction. It is an economic one: D18 makes a satisfying single-player 4X, AI opponents included, a precondition of the MMO, so the owner builds two games. Three further collisions follow from the text:

- D17 opens a second neighbourhood when the first is full. With one human and four AI empires it never fills, so D18's lone player has no stated way to reach the far game.
- D20 lets AI homes fall for good, which "clears places as humans arrive". For a lone player none arrive, and the first conquest is in month 2: the neighbours run out.
- With one human nothing is being synchronised, yet D1's clock still applies, and the lone player is denied the switch the developer keeps for testing (S5.5).

**Further inconsistencies.** MvpPlan 1 claims risk 5 while its "Out" list removes every AI ruler (PR-3). D31 keeps a seat that moves, and the window cannot show it (PR-2).

**H1 and H2, in passing.** The MVP as scoped is the inbox by construction (PR-4), so it cannot refute H1. In the MVP the player's own absence outweighs the light delay everywhere except the Pale (PR-2), which supports H2 for anything nearer than an hour or two of light.

## 7. Scenario stress tests

### Scenario 8 — a lone human among AI empires

The walk-through uses the timelines of D20, D23 and D17.

| When | What the design says | What it needs built |
|---|---|---|
| Day 1, 19:00–19:20 | An outpost is founded among four labelled AI empires: a trader, two settlers, a raider. Every delay is under 3 seconds. Twenty minutes, two things in flight. | Founding, building, surveys; a trader that prices and offers. |
| Day 3 | A raider scout is sighted two hours out; first standing answer. | A raider that picks a target from its own `SeatView` (D19) and chooses burn or coast (D27) inside a propellant budget (D22). |
| Week 2 | The trader offers metals; the raider probes the exposed mine. First expedition to another neighbourhood, 40 light-minutes away: 4.8 AU, 6.3 days at 1 g (arithmetic). | Somewhere to go: D17 opens the next neighbourhood when this one is full, and it holds one human. |
| Month 2 | The player besieges the raider's home; it falls after three days. | Offence, and what a besieger does for 72 hours (open, 7.2): twelve visits at four a day. An AI that defends a home and calls for help. |
| Months 2–6 | Three AI empires remain, each conquerable for good. | A rule for replacing them, or the lone player empties the neighbourhood. |
| Month 4 | A second human joins. | A second human. |

- **What the player knows:** the near surroundings (D16), and that every neighbour is a machine (D20).
- **What the player can decide:** building, surveys, trades, standing answers, and in time a siege.
- **What the player risks:** an exposed mine; never the home (D11).
- **What makes it enjoyable:** the first conquest and the milestone ladder (D25).
- **What frustrates:** neighbours that are passive or absurd; real-time waits with nobody else on the clock; running out of opponents.
- **Does the design support it?** Decided in outline (D18–D20). Open in every detail (question 17). Missing: what opens beyond the neighbourhood for one player, the replacement of conquered AI empires, and AI diplomacy.

**What the AI costs (estimate, low confidence).** Scripted raiders and a trader are in the plan (S5.2, 20–36 hours). A raider that picks its own targets under fog: a further 60–120. Settler empires that expand and defend: 100–200. War planning and the weighing of treaties: 100–250, and never finished. That is a further 260–570 hours, more than the MVP's whole `Simulation` half on the same basis (about 240–410), plus a tax on every later mechanic, which must be taught to the AI as well as drawn for the human. And because each AI empire commands distant forces under its own delay, it must be competent at doctrine, the skill the game is about.

**What should change.** Build one autopilot and use it three times: the governor's development policy (D9, which must already be "at least as effective as managing by hand"), the absent player's empire (D26), and the AI settler. Keep raiders and traders as environment arriving from outside the neighbourhood, and postpone AI rulers that plan war. This reopens "environment only" in part; the reason is cost, and D7's own argument. Problem C in section 9 compares the options.

### Scope note on scenarios 1 and 2 (not a full walk-through)

D23's first twenty minutes hold four decisions by its own telling (found, build a mine, send a survey, accept an offer) and ten minutes of waiting for the mine. Testing them needs founding, a build queue and surveys, all outside the MVP, with open question 13 underneath. The first hour is the cheapest thing in the design to storyboard with a stopwatch and the last thing the plan reaches.

## 8. Recommendations

| # | Change | Player benefit | Cost | Depends on | Validated by | Confidence |
|---|---|---|---|---|---|---|
| 1 | Run the paper sitting now. The file is in history and takes one evening. Put a second person in the ruler's chair if at all possible, and watch. | A catalogue changed while change is free. | S | Nothing | G0 | High |
| 2 | Put every `Simulation` task ahead of every `Engine` task on the critical path, and add a console driver that prints the digest from `SeatView` and reads a number. It is C++23 with no dependency, fits `AGENTS.md` as one more project in ADR-001, and stays on as a test harness. Rendering (S0.5, S2) becomes the owner's parallel track. | The first played loop at about a quarter of the effort instead of four fifths. | S: 15–30 hours new, nothing thrown away | S0.2 | G1 | High |
| 3 | Land the catalogue two situations at a time, starting with "unknown contact" and "settlement under assault", and let the bodies stand still in the first slice, as the paper playtest did. | Rules corrected before fifteen response tests exist. | Saves M | 1 | G1 | Medium |
| 4 | Move the logs and the speed switch (S5.4, S5.5) to the console stage, and add a seeded raid generator beside the authored plan. | Dominated responses found over many runs, not one. | S | 2 | G1 | High |
| 5 | Give the scenario something to want and something far away to act on: one fortnight objective, one founding, a reinforcement already in flight to the Pale that can be redirected, and a ruler who starts aboard the court ship a day out from Vesper. | Tests the proactive half of H1, and D5. | S–M | 3 | G2 | Medium |
| 6 | Write the pass and pivot criteria into the plan before each gate is played. | A test that is able to say no. | S | Nothing | Section 10 | High |
| 7 | Bring in other players early: a friend at G0, two or three by chat at G2, three readers at G3. The owner plays alone only for the shakedown. | Answers from people who did not build it. | S, and minutes a day as postman | 1, 2 | G0–G3 | High |
| 8 | Index `SeatView` by seat from S3.4 and give raiders a view. | The smallest multiplayer test becomes a scenario file, and D19 holds from the first opponent. | S now | S3.4 | G4 | High |
| 9 | Cut S2 to what six digest items need: a paged list, tap and pan only, three fixed map scales, the timeline as a sorted list. Postpone S3.7 unless change 5 makes the move visible. If D31's atlas is open to review, whole laid-out strings cached as textures would be cheaper than a glyph atlas behind a custom text renderer (a preference; the atlas is the owner's choice). | Nothing is lost for risks 1–5. | Saves M | Nothing | G3 | Medium |
| 10 | Say in MvpPlan that the mockup is not the acceptance target, and restate section 1's claim as risks 1, 3 and 4 in part. | Expectations that match the build. | S | Nothing | — | High |
| 11 | One autopilot, three uses; postpone AI rulers (scenario 8). Read D18 as "the universe runs with one human", and set the floor for fun at a small group. | Neighbours that grow and defend, far sooner. | Saves L | The owner reopening part of D18–D19 | G4, then a solo month | Medium |
| 12 | Before any counted fortnight: a run folder that both devices reach, a three-day real-time shakedown, and three sealed plans. | A run that survives its first bug. | S | S5 | The shakedown | High |
| 13 | Decide who hosts, and for how many, before more design goes into D16, D17, D25 and D26. | Design effort spent on the game that will exist. | S to decide, saves L | Nothing | — | Medium |

**Built, simplified, postponed, removed.**

| Verdict | What |
|---|---|
| Build first | `Simulation` (S1, S3.1–S3.5, S4.1–S4.6), a console driver, logs, speed, a raid generator |
| Build as the parallel track | S0.5, S2.1, S2.2: the frame and the text, at the owner's pace |
| Simplify | S2.3, S2.4, S2.5 and `TimelineStrip`; the catalogue in two steps; S0.3 in two steps if the checker cannot be ported (the owner's call: `AGENTS.md` names it early work) |
| Postpone | S3.7; S4.8 until the far region is in play; full AI empires; second accounts, ages, inactivity and the growth of neighbourhoods |
| Remove from the MVP's claims | Risk 5, and risk 2 for anyone but the owner |

## 9. Alternative solutions

### Problem A — how to reach the first gameplay answer (D30)

**The owner's side, as strongly as I can put it.** Motivation is the scarce resource of a hobby, and an evening of pretend with an AI is not what brings someone to the keyboard; projects die of boredom more often than of a wrong design. The interface is part of the hypothesis: whether commanding by report is fun depends on how a report reads and on watching a circle grow, and paper shows neither. The paper "universe" would have worked light delays by hand, which invites error. Most of the build survives any design outcome. There is no deadline, so a wasted month has no invoice. And the plan already puts the headless core first and accepts plain screens at S4.

Those arguments defend the destination. They do not defend the order.

| Option | Cost (estimate) | Retires | Cannot tell you |
|---|---|---|---|
| Paper sitting (the removed D29 file, about twelve visits) | One evening, no code | Risk 3 in outline; risk 1 as far as choices and authorship go; rule gaps (PR-7) | Pace (the file says so), touch, real waiting; hand-worked delays may be wrong |
| Spreadsheet | 2–6 hours | Scenario sanity (PR-2), the economy over the window, dominated responses in the fight rules | Anything about feel |
| Headless `Simulation` and a console | About 145–250 hours to a two-situation loop, of which only the driver is new work | Risks 1 and 3 on real rules and real delays; risk 2 at 1 : 1 for those who will play in a console; dominance by simulation | Risk 4, and whether drawing turns waiting into anticipation. A "no" on pace from a console is weak evidence; a "yes" is strong |
| Play-by-chat, with the console as postman | An evening to prepare, then minutes a day for each player | Risks 1 and 2 for people who did not build it; with two players, D13 and D15 | The interface. Worked by hand it does not last a week |
| Browser throwaway | 30–60 hours, every rule written twice | Reach: a link and no install | Nothing the console and chat do not. R14 would allow it under `Tools/`, since it never ships; the objection is cost, and that it is work the owner does not enjoy |
| Direct2D-only client | Saves perhaps 40–80 hours of S2 | What the MVP retires | It needs an exception to R12 by ADR, and removes the part the owner most wants to build |
| The plan as written | 530–980 hours | What it claims, late | PR-1 to PR-4 |

**I would choose** paper, then the console with the spreadsheet beside it, then chat for outsiders, then the engine MVP with its destination unchanged. Aurora 4X, as far as I know one person's hobby over many years, found its players through forms and tables. The lesson is that depth carried the interface, not that Vector:Zero should look like it.

### Problem B — the fortnight

| Option | For | Against |
|---|---|---|
| As written: one player, one plan, 14 days | Simple; a valid stop test | PR-2, PR-3, PR-6 |
| One six-week run | The Pale becomes reachable (17 days) | One data point every six weeks, and still one subject |
| Two seven-day runs on different seeds, with far action staged (change 5) and outsiders by chat | Several subjects; restartable; the far frontier is acted on | The staging is itself authored |

I would choose the third.

### Problem C — the lone human (D18)

| Option | For | Against |
|---|---|---|
| Full AI empires, as decided | Answers "nobody to fear, negotiate with or conquer" | 260–570 hours and a tax on every mechanic; D7's objection |
| One autopilot for governor, absentee and AI settler, with raiders and traders as environment | One system, three uses; D9 needs it anyway | AI neighbours do not wage planned war |
| Raise the floor to a small group; environment only | Cheapest | The owner cannot play alone |

I would choose the second. Distant Worlds, as I understand it, runs its AI empires and its player automation on the same machinery; that is the lesson, not its scale.

## 10. Validation experiments

A sequence in which every stage ends on a gameplay question, with criteria set before play:

| Gate | Build | Question | Pass | Pivot or stop |
|---|---|---|---|---|
| G0 Paper | None | Are the responses real choices, and does a standing answer's outcome feel mine? | Of about twelve decisions at least four felt like real choices; every situation had two responses seriously weighed; the ruler asks for another sitting | Fewer than three real choices, or no wish to go on: rework the catalogue or add an objective, and repeat for an evening. After three flat rounds, reopen D7's catalogue model under D8 |
| G1 Console, compressed | `Simulation` with two situations, the driver, generator, logs, speed | Does the loop hold on real rules, and is any response dominated? | Across 1,000 generated fortnights no response is best in under 10% or over 70% of its situation's occurrences; the owner and two others each play a fortnight in under an hour, and two ask for another | A dominated response: change the catalogue before more tests are written. Players cannot say why an outcome happened: fix the report before any screen |
| G2 Text, real time, 7 days | Five situations, convoys, supply; the digest by chat for outsiders | Does anyone return unprompted? | Two of three outside players visit twice a day on five days of seven, and each can retell one outcome they put down to their own standing answer | By day 4, under one visit a day and "nothing to do": design the proactive loop before the interface. This is the gate at which I would pause screen work |
| G3 Engine, tablet | The MVP's `Engine` and screens | Can someone who did not build it read old, uncertain information on a handheld? | Three people, ten minutes each: all can say how old a report is, where the contact could be now, and when they would know an order worked | Redesign the belief display; the rules are not in question |
| G4 Two seats, 7 days | A seat-indexed `Universe`, play-by-file | Do a human neighbour, a 24-hour siege and free talk produce play? | Each player acts on something only the other told them; neither sets an alarm | The more active player simply wins: D13's values, and what a siege allows, need work before any server |
| G5 First hour | Founding and building | Are the first twenty minutes worth a second visit (D23)? | A newcomer returns the same evening unasked | Redesign what the outpost offers (open question 13) |

**The smallest multiplayer test** is G4: two people, each with a home and one outpost on the moons of one planet, for seven days. The console is the referee, reading each seat's orders from a shared folder and writing each seat's digest; the talk happens on whatever chat they already use (D15). It needs no network code, no accounts and no server. Play-by-mail Diplomacy shows that a slow game of negotiation needs only text and a referee.

**The design partner** appears to be an AI collaborator (`DesignPartnerPrompt.md`), and it did flag D30's risk once, as its brief requires. Its bias in the playtest is structural, not a fault of character:

- One author wrote the catalogue, the scenario, the act-by rule, the risk list, the debrief questions and the raid plan. A blind spot in one is a blind spot in all.
- It knows what the test is for, so the plan will be eventful (section 5).
- The hash guards against changing the plan during play, not against how it was written.
- It cannot be bored, so it cannot stand in for a player on risk 2. It can play a hundred compressed runs through the console as a tireless probe for dominated responses.

The remedy is the seeded generator, with the authored plan as one run among several.

**What would change my mind.** If the sibling trees supply the checkers, the frame and the text, so that S0 and S2 are a few weekends, the cost argument for reordering mostly falls, and I would hold only to the paper evening and to outside players. If two outsiders at G2 find the text loop flat and then light up at a drawn map, the interface is more of the hypothesis than I have allowed.

## 11. Scorecard

| Dimension | Score | Rationale | Confidence |
|---|---|---|---|
| Technical feasibility | 3 | The client and simulation architecture is sound and would score 4 alone; the server, persistence without a reset and live migration are undecided. | Medium |
| Single-developer feasibility | 2 | On my estimate the MVP alone is 530–980 hours for a defensive fortnight without founding, growth, AI rulers, network or onboarding; the game as designed is several times that. | Medium |
| MVP effectiveness | 2 | It retires technical risks well and gameplay risks late, once, on its own author, in a window its distances outrun. | High |
| Onboarding | 2 | D23 is a good principle with open question 13 beneath it, and the MVP tests none of it. | Medium |
| Core gameplay loop | 3 | Promising and wholly unvalidated; the only planned test covers the reactive half. | Low |
| User experience | 3 | The belief display is well thought through; the mockup is desk-sized and far beyond what the plan draws. | Low |
| Social gameplay | 2 | D15 is a sound stance; everything it needs is open, and nothing in the plan can test it. | Medium |
| Game identity | 4 | One seat, a truth the client never holds, and delay from true scale: coherent and distinct. | Medium |

## 12. Disagreements I expect

- **"The interface is the hypothesis."** The strongest form: risk 1 is about feel, and the timeline and the growing circle are what turn waiting into anticipation, so a console's "no" is noise. I agree about the "no". That is why G1 and G2 judge only what text can show, and why nothing visual is stopped on text evidence alone. Dominance in the catalogue does not depend on the interface.
- **"Five situations at once, or risk 3 is not tested", and "pace cannot be tested compressed".** Both are true. Paper buys the catalogue's breadth for an evening, so code can buy depth two situations at a time; and only the 1 : 1 gates count for risk 2.
- **"AI empires make a lone player's world alive, and environment-only was set aside for a reason."** The reason is good. The price is the question, and the autopilot option keeps neighbours that grow and defend.
- **"The estimates are too high."** With ported code and agents they may be, by half. The ordering argument stands at half the hours.
- **"It is a hobby, and the engine is the point."** A project that is a pleasure to build gets built. That is why the destination stays and rendering remains the owner's parallel track. What I ask for is one evening of paper and a console window before the catalogue sets.
