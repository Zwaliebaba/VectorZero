# Vector:Zero — Design Review: Executive Summary

Review date: 4 December 2026. Reviewed: `main` at `abe29a56e1fa03eb92b680d4b5a94d4e8996e90a`. Review branch: `claude/vector-zero-design-review-wtzxp6`.

**Status.** This is a review. Nothing in it is a design decision; every change it describes is a proposal for the owner. `GameDesign.md` and `MvpPlan.md` were not modified.

**How it was made.** Ten independent specialist reviews, run as ten separate parallel agents that could not see each other's work; a scenario stress test of twelve situations; one round of cross-agent debate on seven motions; and a lead reviewer's consolidation. The reviewers are instances of one AI model, so "independent" means separate context, not independent minds, and nobody played anything: there is no code, no prototype and no playtest result to review. Findings marked as confirmed are confirmed by arithmetic or logic from the documents themselves, and can be checked by hand. The full record, with what was unavailable, is in ConsolidatedReview.md (removed on 14 December 2026; in git at Design/Reviews/2026-12-04/ConsolidatedReview.md, commit `6eb5c67`), section 1.

## 1. Verdict

Vector:Zero has one idea worth a game, and none of ten reviewers could name a shipped persistent strategy game built on it: the ruler is in exactly one place, and everything they know and everything they order crosses real distance no faster than light. Round that idea the documents build a careful model of how a ruler *hears* and *answers*. They do not yet design what a ruler *wants*, what holding an empire costs, or what an attacker does. And the plan tests the one question on which everything rests, whether commanding by report is fun, after about four fifths of the build, on the person who wrote the rules.

Three results matter more than the rest.

1. **Only the reactive half of the game is designed.** All five catalogue situations happen to the player; direct orders are the single word "Open"; three of the four Xs are empty. Six reviewers reached this from six different seats.
2. **Light delay is not what the player experiences for the first six to eight weeks.** At a few visits a day a report waits 3.3 hours to be read; a 40-minute delay sits beneath that and changes nothing. By one reviewer's count the delay touches about one decision in a hundred in the first month. Even at five light-hours the ten-hour round trip fits inside every siege clock. Five reviewers computed this separately, and the board agreed without dissent that the game should stop describing itself as "the light-delay game".
3. **The order of work is the cheapest thing to fix and the most valuable.** No simulation task depends on any drawing task, and the paper playtest that D30 cancelled still exists in the repository's history. It is one evening.

Nothing found is fatal, and almost nothing calls for a bigger game. The largest improvements are subtractions, re-pointings and one change of order.

## 2. Scorecard

Scale: 1 fundamentally unresolved; 2 significant design work required; 3 promising but unvalidated; 4 strong and coherent; 5 demonstrated by evidence or playtesting. No 5 was available: nothing has been played. Scores are the lead's judgement after weighing the specialists' scores (the matrix by seat is in ConsolidatedReview, Appendix A). A design whose every decision is one day old should be expected to score mostly 2; that is a description, not a reproach.

| Dimension | Score | Rationale | Confidence |
|---|---|---|---|
| Game identity | 3 | The idea is strong and can be said in a paragraph. The identity as written is two constraints, a decision that nothing is fixed (D8), a label the board agreed to drop, and "MMO" for a game one person will play alone. Six of seven seats scored the concept 4; the lead scores what the documents commit to. | Medium |
| Originality | 4 | One seat with one point of view, belief computed on the server, reports stamped with age and source, and stealth priced in time are new in combination as far as ten reviewers know. The original part first bites in week six. | Medium |
| Core gameplay loop | 2 | Only the reply half is specified. Checked against the plan's own fight rules, about six of fifteen responses are live choices. | High |
| Player agency | 2 | Authored doctrine and the shown risk are the right principles. There is no place to state an intention; far out the first answer is always doctrine's and the second is an undesigned plain order; near home agency depends on the hour of the visit. | Medium |
| Strategic depth | 2 | Thrust as a triple choice and the geometry of relief are real depth. It lives in allocation made through plain orders that are not designed; three of four Xs are empty. | Medium |
| Onboarding | 2 | A sound principle (D23) and one worked timeline of three or four taps. The content is an open question, no screen has a first-run state, and nothing planned tests it. | High |
| Long-term progression | 2 | Ages and honours are a frame without contents. No new verb after month three, nothing drains accumulated wealth, and a lone human runs out of world after the first conquest. | Medium-high |
| Economy | 2 | Two sound foundations (regional pools with real convoys; speed costs propellant). Sources, sinks, plunder and half the rules are undefined, and the only numbers there are produce no scarcity. | High |
| Warfare | 2 | A sound floor and a fine stealth law. A defender-only design, a fight rule with a dominant policy, a siege that is a countdown, no model of offence, and an "exposed" mark computed against the wrong attacker. | High |
| Social gameplay | 2 | One strong and original idea (words are instant, deeds obey light, so a local ally is the cure for lag) and no rules. It needs humans the game will not have for a long time. | Medium |
| Multiplayer fairness | 2 | Existence is protected cheaply and structurally. Relevance is not: placement, farming, absence, accumulation and second accounts are unanswered. | Medium |
| User experience | 2 | The right primitives are specified. The only picture contradicts them in eleven places, fails the plan's own touch rule on its target device, and miscalculates its signature number; the far-frontier state is not designed. Two seats scored 3. | Medium |
| Respect for player time | 3 | The best-defended intent in the design. Settlements are safe overnight in every time zone. Forces, a day off, near-home decision windows and the first week still reward presence. | Medium |
| Technical feasibility | 3 | The simulation architecture is sound and small and would score 4 alone. Reference frames, encounters, a third tier of knowledge, a server and persistence without resets are unspecified but solvable. | Medium |
| Single-developer feasibility | 2 | One reviewer's estimate for the MVP alone is 530–980 hours for a defensive fortnight; AI empires, a server and a live world are several times that. | Medium |
| MVP effectiveness | 2 | It retires technical risks well and gameplay risks late, once, on its author, in a window its own distances outrun. | High |

## 3. The five strongest design elements

1. **One seat of command, one point of view, enforced by the build (D5; MvpPlan 2.5).** The most original decision in the document. A client that is never sent the truth cannot be made to show it; that is the genre's most valuable anti-cheat property, obtained for free, and it cannot be retrofitted.
2. **Speed, propellant and brightness as one choice (D22, D27).** Fast is expensive and bright; slow is cheap and dim. Stealth has a law that needs no tuning to exist: *warning × dark approach time = distance ÷ thrust*.
3. **A floor that needs no policing (D11, D13).** A home that endures and a 24-hour clock are one-sentence rules a hobby project can enforce, and the physics adds something the document does not claim: a relief force covers only 0.12 AU inside 24 hours, so power is local and no alliance can be everywhere.
4. **The shown risk and the last transmission (D11).** Consent in advance and closure afterwards turn the concept's most dangerous moment into its best theatre.
5. **Earliest confirmation, on a 1 : 1 clock (GameDesign 4.2; MvpPlan S3.3).** Before committing, the game can say when the player will know whether it worked, in the player's own clock time. No other game can, and it is the design's best device for anticipation.

## 4. The five most significant risks

1. **The core loop may not be fun, and the plan finds out last (F-02).** The loop is first playable at task 32 of 43. The fortnight that answers it has one subject, its author; a visit pattern prescribed by the protocol; and a scenario in which the best possible result is that nothing was lost.
2. **The game is an inbox (F-01).** The player answers; the player never proposes. An AI built from the same catalogue can only react too.
3. **The first month is someone else's game (F-03, F-17).** Three taps and a timer in session one, about one event a day against several visits, and the defining mechanic silent until week six. People who come for the premise will judge it there.
4. **The night promise holds for walls only (F-05, F-06, F-07).** A double-strength arrival at 02:40 destroys a home squadron for one point and starts every clock in the region; relief cannot be delegated; a four-visit player decides a fifth to a third of fast near-home situations in person and none that an attacker has timed. The screen that is meant to show the risk overstates the warning about a hundredfold.
5. **A universe that never resets, with nothing that sustains it (F-15, F-16, F-23, F-28).** Nothing drains wealth, no rule says where a newcomer starts, a lone human runs out of world, the AI that would fill it is estimated at more than the MVP's whole simulation, and no server is decided.

## 5. The five highest-value recommendations

1. **Run the paper sitting this month.** The removed Ruler's Desk playtest, twice on one sealed plan (as written, and with operations), with a second person in the ruler's chair and once a hostile one; plus a first week on paper with someone who has not read the design. Evenings, no code, nothing delayed.
2. **Change the route, not the destination.** Build the simulation first and play it from a console that prints the desk as text; keep the renderer as a parallel track; then four list screens; then the map. Estimated first coded loop: 210–400 hours instead of 434–794. Write pass and pivot criteria before each gate.
3. **Give the ruler something to say: the operation.** A move order that also carries an aim, one end condition and dated report-due marks. Thin, no new screen, tested on paper first. All six seats that debated it were for it.
4. **Repair on paper what stage 4 is about to harden.** The catalogue and the fight rule; a guard that is taken inside the siege instead of destroyed; relief as a standing answer; a truthful response budget in place of "exposed"; rigid moon groups and "forces fight only where they are slow". Each is days, in code the plan writes anyway, and one of them removes a solver.
5. **Say what the game is, and measure the delay before fixing the map.** Rule by standing word, for one to fifty humans, solo first. Make the delay scale a named constant and run the same fortnights at three settings before the Arden layout is drawn.

## 6. Recommendation on the MVP

**Proceed with modifications.**

Not *unchanged*: as written, the plan answers the question it ranks first after an estimated four fifths of the effort, with a test that can justify stopping and cannot justify going on. Not *reconsidered*: the destination, an engine-drawn build of the real game on Windows, is a reasonable thing for this owner to want; the simulation architecture is sound; and most of what would be built survives any design outcome.

The modifications, in full in MvpValidationPlan.md (removed on 14 December 2026; in git at Design/Reviews/2026-12-04/MvpValidationPlan.md, commit `6eb5c67`):

- **Route.** Paper, then console, then list screens, then the map; rendering in parallel throughout.
- **Rules.** The repairs of recommendation 4, decided on paper before S4.2 and S4.4.
- **Scenario.** One aim and one founding; a far frontier that can be acted on inside the window; values derived from a test; three sealed raid plans, one of them adversarial, and a seeded generator.
- **Protocol.** The owner visits when he wants to; criteria are written before day one; someone else plays; a deliberate five-day absence is added.
- **Claims.** The MVP tests risks 1, 3 and part of 4. It cannot test risk 5 (it contains no AI ruler) or risk 2 for anyone but its author, and should say so.

## 7. Recommended next steps

1. Take the five decisions marked "now" in [OwnerDecisionBacklog.md](OwnerDecisionBacklog.md): whether to run the paper sittings, the route, the design centre, the identity statement, and the mockup's status.
2. Run them.
3. Correct the figures listed in ConsolidatedReview F-13, give the mockup a status and bring GameDesign 4.2 up to date.
4. Before stage 1: rigid groups, the encounter rule, propellant charged in tenths, the delay scale as a constant.
5. Simulation first, with a console driver, logs and a seeded raid generator.
6. At the console: the thin operation, the repaired rules, then the runs at three delay scales; only then fix the layout of the system.
7. Four list screens; a two-seat week by file; then the map.

## 8. The eleven closing questions, in a line each

The full answers are in ConsolidatedReview, section 9.

| | Question | Answer |
|---|---|---|
| 1 | Why would someone play? | To rule at a distance and sleep: a 07:00 dispatch about something that ended at 02:00, decided by an order you wrote last week. |
| 2 | Why would someone stop? | The first week is a builder with timers; then nothing to want; then feedback that slows with success. |
| 3 | What is distinctive? | One point of view enforced by the server; every fact with its age; knowing in advance when you will know. |
| 4 | Greatest unrealised potential? | Earliest confirmation, turned into dated expectations: "overdue: no word since Tuesday 14:00". |
| 5 | Most unnecessary complexity? | Live orbital motion inside a neighbourhood. On the roadmap: AI that plans war. |
| 6 | Riskiest assumption? | That commanding by report and doctrine is fun, and that a standing answer's outcome feels like your own. |
| 7 | Simplify or remove? | Moon motion as physics, deep-space interception, the circle, every invented percentage, the map from the first playable. |
| 8 | Strengthen? | The ruler's intent, plain orders, offence and its prize, the first week, the test of the core loop. |
| 9 | Leave unchanged? | The seat, the truth/belief boundary, the 1 : 1 clock and real c, the burn triangle, the floor, the last transmission. |
| 10 | Cheapest test of fun? | One evening on paper, with someone else in the ruler's chair. |
| 11 | What next? | Decide the design centre, run the paper sittings, repair the rules, then simulation and console first. |
