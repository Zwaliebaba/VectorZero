# Vector:Zero — Owner Decision Backlog

Review of 4 December 2026. Eighteen decisions that need the owner, in the order in which postponing them starts to cost something.

**Outcome, 4 December 2026.** After reading this backlog the owner decided every recommendation the review had made outright, and left open the questions it had said to settle by test. The decisions are recorded in `GameDesign.md` as D33 to D56, and `MvpPlan.md` was revised to match. The text below is kept as it was written, before those decisions.

| Backlog entry | Outcome | Recorded as |
|---|---|---|
| OD-01, OD-02 | Decided as recommended (D35), then changed the same day: the owner chose to build the MVP application directly, with no paper stage and no console stage, so that its look and feel is part of the first test. Lists before the map, gates with criteria and rules held by tests were kept | D53 |
| OD-03 | Decided as recommended | D34 |
| OD-04 | Decided as recommended | D33 |
| OD-17 | Decided as recommended | D49 |
| OD-05 | Decided as recommended (rigid groups for the first playable; launch windows stay open) | D37 |
| OD-06 | The method is decided; layout or thrust stays open until the comparison has been run, which the owner confirmed when asked again | D38; open question 18 |
| OD-11 | Decided as recommended | D39 |
| OD-07 | Decided as recommended, provisional until the paper sitting | D40 |
| OD-08 | First left open; then decided when asked again: the guard inside the walls, provisional until the scripted night has been run under both rules | D54 |
| OD-09 | The principle, standing relief and lapsing orders were decided first; the form (a condition inside the response and one number per region) and relief as two answers were decided when asked again | D41, D55, D56 |
| OD-10 | Decided as recommended | D42, D43, D52 |
| OD-16 | Decided as recommended | D44 |
| OD-12 | Decided as recommended | D36 |
| OD-13 | Decided as recommended; the rates stay open | D45 |
| OD-14 | Decided as recommended; the treaty record stays a proposal, because one objection to it was never answered, which the owner confirmed when asked again | D46 |
| OD-15 | Decided as recommended | D47 |
| OD-18 | Decided as recommended | D48 |

Two further decisions come from proposals that had no backlog entry: the first session's contract (D50, provisional) and the rule of scale (D51).

**Nothing below was decided when it was written.** Each entry gives the problem, two or three options that the review considers viable, their trade-offs, the review's recommendation, and what happens if the decision waits. "Recommended" is the lead reviewer's view after the debate; where the board was split, the entry says so. Findings (F-nn) are in ConsolidatedReview.md (removed on 14 December 2026; in git at Design/Reviews/2026-12-04/ConsolidatedReview.md, commit `6eb5c67`), section 4; proposed text (PC-nn) is in ProposedDesignChanges.md (removed on 14 December 2026; in git at Design/Reviews/2026-12-04/ProposedDesignChanges.md, commit `6eb5c67`); gates (G0–G5) are in MvpValidationPlan.md (removed on 14 December 2026; in git at Design/Reviews/2026-12-04/MvpValidationPlan.md, commit `6eb5c67`).

| When | ID | Decision | Would amend |
|---|---|---|---|
| **Now** | OD-01 | Run the paper sittings before more code is planned? | D30 (route) |
| | OD-02 | The route to the first playable | D30, D32 |
| | OD-03 | The design centre: how many humans is this designed for? | D17, D18 (reading) |
| | OD-04 | How the game describes itself, and its pillars | Section 1; open question 16 |
| | OD-17 | The mockup's status | GD 4.2 |
| **Before stage 1 is coded** | OD-05 | Motion inside a neighbourhood, and where forces can fight | D1 (narrowed), D28 |
| | OD-06 | How the delay is brought forward | D2, D23 (tuning) |
| **Before stages 3 and 4** | OD-11 | Three tiers of knowledge | GD 10 |
| | OD-07 | The operation as the unit of initiative | GD 5.2 |
| | OD-08 | Forces at night | D13 (coverage) |
| | OD-09 | Doctrine as a function, and relief as a standing answer | D7 (open list) |
| | OD-10 | The response budget, D12's unit, and plunder | D11, D12 |
| | OD-16 | Succession | D6 (open detail) |
| **Before the playtest** | OD-12 | The scenario and the protocol | D31 |
| **Before anyone else plays a persistent world** | OD-13 | What drains the economy | Open question 11 |
| | OD-14 | Placement, the lone human's world, and the first universe | D16, D17, D20, D26 |
| | OD-15 | What an AI empire is | D19 (staging) |
| **Later** | OD-18 | Honours and absence | D25, D26 |

---

## Now

### OD-01 — Run the paper sittings before more code is planned?

**The problem.** `GameDesign.md` section 9 ranks "commanding by report and doctrine may not be fun" first: "if that feels helpless or dull, nothing else matters". D30 skipped the paper playtest that would have tested it in an evening, and the risk note beside D30 says so. The catalogue the paper test would have exercised has since been checked by arithmetic: about six of its fifteen responses are live choices, and three of its rules conflict.

| Option | Buys | Costs |
|---|---|---|
| A. Run them now: the Ruler's Desk twice (as written, and with operations), once with a hostile attacker, and a first week with someone who has not read the design | Rule gaps and solved responses found while change is free; a first answer on risk 1 this month; the review's central recommendation (operations) tested before anyone builds it | Two or three evenings and an afternoon. An evening of pretend is not why the owner started this project |
| B. Do the desk checks only: scripts and ledgers, no sitting | Finds dominated responses and the rule conflicts | Says nothing about whether any of it is fun, or whether a standing answer's outcome feels like one's own |
| C. Keep D30 as it stands | No change of plan | The first answer arrives after an estimated 434–794 hours, on its author |

**Recommended: A.** Six of ten reviewers asked for it independently, and it delays nothing in stages 0 and 1.

**If postponed.** Stage 4 codes fifteen responses and a test for each. The first catalogue becomes the expensive one to change, which is the opposite of what risk 3 needs.

### OD-02 — The route to the first playable

**The problem.** The loop of risk 1 is first playable at S4.7, the 32nd of 43 tasks. No simulation task depends on any drawing task.

| Option | First played loop (estimate) | Trade-off |
|---|---|---|
| A. The plan as written | 434–794 h | The build the owner wants, in the order that is most satisfying; the answer last |
| B. Four list screens on the engine; the map deferred | 370–680 h | Six to twelve weeks sooner; still most of a year at ten hours a week |
| C. Paper, then the simulation played from a console, then B, then the map; rendering as a parallel track throughout | 210–400 h for the first coded loop | A console is less motivating than a window, and a console "no" on feel is weak evidence. One more project in the solution (15–30 hours, kept as a test harness) |

**Recommended: C.** The destination of D30 is unchanged. The UX reviewer, who had proposed B, conceded the order to C in the debate; the producer, who proposed C, adopted B as its second stage.

**If postponed.** The order hardens by default into A. Every week spent on stage 2 before the loop has been played is a week whose value depends on an answer nobody has.

### OD-03 — The design centre: how many humans is this designed for?

**The problem.** D15, D16, D17 and D25 are tuned to hundreds of rulers and about ten arrivals a month. D18–D20 and the MVP are tuned to one. Nothing is designed for two to fifty, where a hobby game is likely to sit for years. On illustrative retention curves, a cohort of twenty holds two to four active humans after six months, so one human among absentees and AI is every veteran's steady state, not only the launch state.

| Option | Buys | Costs |
|---|---|---|
| A. One to fifty humans, solo first; five hundred a stretch; five thousand out of scope. The floor for fun is one | Every rule is judged at the population the game will have; design effort goes where the player is | A smaller promise than "MMO" |
| B. A small group as the floor; environment only when alone | Cheapest: no AI neighbours needed | The owner cannot play alone, and the game would usually sit below its floor |
| C. Keep "MMO" as the centre and treat solo as the bootstrap | The original ambition | Design effort keeps going into rules for a crowd (placement at scale, second accounts, honours for thousands) while the experience people will actually have stays undesigned |

**Recommended: A.** Four reviewers reached it independently; the two who examined B rejected it.

**If postponed.** OD-13, OD-14 and OD-15 cannot be decided sensibly, and the lone player's game, which is the first one anybody will play, is nobody's priority.

### OD-04 — How the game describes itself, and its pillars

**The problem.** The game is introduced by a mechanic a newcomer does not meet for six to eight weeks. Its two working goals say what cannot happen, not what the player does. And "an artificial rule" has been used as a reason to set alternatives aside that the accepted decisions (D11, D13, D16, D28) would not themselves pass.

| Option | Buys | Costs |
|---|---|---|
| A. Adopt a description by what the player does ("ruling at a distance": distance is time; intent before events; every fact has an age; the game waits for you; few rules doing several jobs), with a list of what the game is not (PC-01, PC-02) | Later decisions have something positive to be measured against; the pitch is true on day one | Less striking than "nothing travels faster than light" |
| B. Keep the two goals; add only the "is not" list | Smallest change | A dull game still satisfies both goals |
| C. Leave it until something has been played | Nothing decided on no evidence | Successive decisions keep pulling in different directions, which section 1 already notes as a risk |

**Recommended: A**, as working tests under D8, not as laws. The board agreed without dissent that the game should stop calling itself the light-delay game.

**If postponed.** Low cost in code, real cost in coherence. It should at least be settled before anything is written for outsiders.

### OD-17 — The mockup's status

**The problem.** `GameDesign.md` 4.2 describes and links to an image that was deleted. The image now in the tree contradicts the documents in eleven places, miscalculates its own earliest confirmation, shows percentages no rule can compute, and draws far more than stage 2 builds.

| Option | Trade-off |
|---|---|
| A. State that it is visual direction only and not an acceptance target; describe the image that is in the tree; list the known differences (PC-09) | An hour. Nothing lost |
| B. Redraw it to match the documents | Worth doing eventually for the far-frontier case that 4.2 point 1 asks for; not now |

**Recommended: A now.**

**If postponed.** Whoever builds S4.7, person or agent, has two sources that disagree.

---

## Before stage 1 is coded

### OD-05 — Motion inside a neighbourhood, and where forces can fight

**The problem.** Three moons on circular orbits cannot stay "400,000–900,000 km apart"; a hop would vary between 2.8 and 5.9 hours on plausible orbits; the planned solver failed to converge for some low-thrust hops; and nothing in the flight model lets one force meet another in flight, which five catalogue answers assume.

| Option | Buys | Costs |
|---|---|---|
| A. Bound groups are rigid (listed hop times and costs; the moons still move on screen); between groups, slow drift is kept; forces fight only where they are slow, at bodies and in the approaches (PC-05, PC-06) | Removes a solver; geography that stays learnt; one sentence that says where an escort belongs | It narrows the pitch's "targets really do move"; no interception in deep space |
| B. Everything live, as planned | The truest physics | An intercept solver now and a pursuit solver later; every table, test and flag moves with the date |
| C. Rigid for the first playable, with launch windows kept open as a later decision | As A, without closing the door | One more open question |

**Recommended: C**, which is A with the softening its own proposer added in the debate. Every seat that addressed it supported the cut.

**If postponed.** S1.2 and S1.3 are written against figures that are true for about a day.

### OD-06 — How the delay is brought forward

**The problem.** At 1 g, anything one light-hour away is 7.7 days' flight and five light-hours is 17 days. The first delay a player can feel is weeks from home.

| Option | Buys | Costs |
|---|---|---|
| A. Presentation only: old light on screen in the first session; the regions on a ladder of light-time | Free; recognition in ten minutes | Changes no decision |
| B. Layout: a first owned asset three or more light-hours out by weeks three to five, launched in session one | Keeps 1 g and "1.3 seconds to the next moon"; delay then decides for forces and convoys | A four-to-ten-hour round trip still fits inside every siege clock; a newcomer gains a three-week supply line; needs an early propellant source |
| C. Scale: thrust and spacing retuned (for example ten times the distances with 10 g drives) | The only option that changes decisions in month one | "1 g" stops being a figure anyone can feel; a home order takes 27–60 seconds to confirm at ×10; needs a speed ceiling |

**Recommended: decide now only *how to decide*.** Adopt A at once. Make the delay scale a named tuning constant, run the same seeded fortnights at real c, c ÷ 5 and infinite c at the console gate, then three real days at two settings, and choose between B and C on that evidence. The board split on B against C and agreed on the test. Section 8 already records 1 g as "not yet tested in a prototype", so testing it reopens nothing. Do not compress the clock: it shrinks the delays by the same factor.

**If postponed.** The Arden layout is drawn in S1.2 before anyone knows whether its distances carry the game.

---

## Before stages 3 and 4

### OD-11 — Three tiers of knowledge

**The problem.** The plan has the truth and what the seat knows. A local commander judging "outnumbered" may read neither. Raiders read the raid plan, outside the knowledge model, so the rule that an opponent sees only what its seat could see (D19) does not bind the first opponent. Neither a second human, nor a successor seat, nor a fair AI can be put to the code as planned.

| Option | Trade-off |
|---|---|
| A. A view for each place (a region, the seat), indexed by seat; commanders, doctrine, raiders and AI read their own place's view; tracks as records that change | 30–50 hours now, before the first loop |
| B. One seat view, as planned, with commanders reading the truth "for the MVP" | Cheapest now. A rewrite later, and the MVP's opponents cheat in exactly the way section 10 forbids |

**Recommended: A, before S3.4.** This is partly an engineering decision and would be recorded as an ADR; it is here because its design consequences are large.

**If postponed.** The two-seat test, standing relief that knows a besieger's strength, a force's own conduct, and succession all wait on it.

### OD-07 — The operation as the unit of initiative

**The problem.** The game speaks first and the player replies. Direct orders are the single word "Open". The MVP's empire can only shrink.

| Option | Buys | Costs |
|---|---|---|
| A. The thin operation: an aim, a force and thrust, one end condition (answering to engagements, not sightings), computed report-due marks with an overdue state; no screen of its own (PC-12) | The player speaks first; waiting becomes a forecast; the vocabulary a seeded raider or an AI needs | Fields on the composer; a risk of sliding towards scripting unless every field stays a pick from a list |
| B. A reordered desk and "openings" only | Cheapest | The "in motion" list has nothing to hold. Withdrawn as a rival by its own proposer |
| C. Decide after the playtest | Nothing built on a guess | The MVP holds one shape of loop and cannot compare two |

**Recommended: A, conditional on G0.** If the paper sitting with operations is no more engaging than the one without, withdraw it. All six seats that debated it were for it.

**If postponed.** The composer and the scenario are built for a reply-only loop, and the playtest cannot diagnose a dull result.

### OD-08 — Forces at night

**The problem.** D13 protects settlements. A double-strength arrival destroys a standing guard for one point and starts every clock in the region: eight points in one night is sixteen days of Home's output, against D12's week.

| Option | Buys | Costs |
|---|---|---|
| A. The guard inside the walls: a guard that would hold still prevents the siege; one that would not is taken inside, is lost with the settlement, and may sally or leave before | The night cannot cost a fleet; the morning holds a choice; the garrison becomes part of the attacker's prize | One more defensive rule. Its original proposer withdrew it in the debate as a protection too many |
| B. "Withdraw" defined for a guard at its own settlement | No new rule, one sentence | The fleet escapes whole, every clock starts unopposed, and the rule must say where a lone settlement's guard goes |
| C. Slow battles: every engagement lasts 12–24 hours | One rule covers forces everywhere and blunts an attacker commanding live from a flagship | More clocks to watch; an appointment at each expiry |

**Recommended: A, with C held in reserve.** Five reviewers support A as re-worded; the adversarial reviewer dissents and prefers B. The lead's reasons for A: it is the more attacker-friendly of the two (a guard that withdraws escapes whole; a guard inside is prize), and it is D13's own argument applied one step further. **Decide it by test, not by vote:** the same scripted night for a four-visit player, a half-hourly player and a bot, under A and under B.

**If postponed.** S4.2 codes the cliff at double strength, and the playtest's fights measure an artefact.

### OD-09 — Doctrine as a function, and relief as a standing answer

**The problem.** One fixed answer per situation per region is read by one probing ship, and the light delay tells the prober how long it cannot change. Separately, no standing answer sends a force to another settlement, so the single most important act in a siege is the one doctrine cannot perform.

| Option | Buys | Costs |
|---|---|---|
| A. Conditions written into the responses, with the governor's default as the best reply; one accepted-odds value per region, overridable per operation; relief as a standing answer in two forms, *at once* (can be baited) and *when the clock starts* (fights without the bonus); orders that lapse (PC-11) | A probe reads a sample, not the policy; the grid gets smaller ("outnumbered" becomes a number); relief can be delegated | A ratio needs a size, so it depends on "size is visible when burning" and on OD-11 |
| B. The grid as it is, with only the responses repaired | Nothing new to learn | The constant remains a tell; relief stays a plain order |
| C. Postures: one stance fills a row; cells override | Fewest choices for a newcomer | One probe then reads a whole row |

**Recommended: A.** The principle ("a function, not a constant") carried unanimously. The form did not: five were offered. A combines the two that cost nothing on screen. The two-form relief is the lead's synthesis of a disagreement between two reviewers and was not itself debated.

**If postponed.** S4.4 hardens constants into fifteen tests.

### OD-10 — The response budget, D12's unit, and plunder

**The problem.** "Exposed" is computed against an attacker who burns at 1 g from the edge of sensor reach. Against a dark approach it overstates the warning by 77 to 122 times, and it ignores the siege clock. D12's "week of progress" has no unit, and D11's own example breaks it. A besieger who stays can plunder a home every week.

| Option | Trade-off |
|---|---|
| A. A response budget in place of "exposed" (shortest possible warning, siege clock, help time; shown for a visible and a dark attacker). D12 restated as "one attack that could not be answered costs at most about a week of the struck region's output, forces included". A store holds at most two weeks; a siege takes half of what lies above a one-week reserve, as cargo (PC-08, PC-14, PC-16) | D11's promise becomes true; D12 holds by construction. Nearly everything far from help will read "cannot be relieved", which is honest and may discourage extending |
| B. Keep "exposed" and tune sensor reach | A guaranteed night-long warning needs a coasting reach of 4.6 million km, which abolishes hiding inside a neighbourhood. The trade cannot be tuned away |
| C. Define D12 as a price cap: no frontier settlement costs more than a week of home income | Checkable today; makes the frontier cheap, perhaps too cheap to mourn |

**Recommended: A.** Whether a repeat plunder needs a longer clock is left to the model; three reviewers think the reserve makes it unnecessary.

**If postponed.** S4.3 builds the wrong mark, and the display that carries the game's fairness contract is wrong on the first day of the playtest.

### OD-16 — Succession

**The problem.** D6 leaves the length of the gap open. If command passes at once, the player's point of view jumps to the successor faster than light, which D5 set aside "for good"; scuttling the court ship becomes a way to travel. If the gap is long, it is a ban on playing.

| Option | Trade-off |
|---|---|
| A. The gap is the light-time from the place of loss to the successor; giving up the seat deliberately follows the same rule (PC-10) | No number is invented; causality holds; a five-hour gap is invisible at a few visits a day |
| B. A fixed gap (a day, say) | Simple; arbitrary; long enough to matter is long enough to resent |

**Recommended: A.** Two reviewers reached it independently. Decide before S3.7 builds the moving seat, even though D31 keeps seat loss out of the MVP.

**If postponed.** Little, until the seat can be lost.

---

## Before the playtest

### OD-12 — The scenario and the protocol

**The problem.** The Ruler's Desk has nothing to want; nothing sent to the far region arrives in fourteen days; the propellant reserve outlasts the run; the only subject is the author; the protocol prescribes the visit pattern it is meant to measure; one sealed plan is one chance.

| Option | Trade-off |
|---|---|
| A. One aim (a raider base to find and strike) and one founding; a far frontier that can be acted on (a reinforcement already in flight that can be redirected, and a ruler who starts aboard the court ship); values derived from a test; three sealed plans, one adversarial, and a seeded generator; the owner visits when he wants; outsiders by chat; two runs of seven days; a five-day absence at the end | A test able to observe initiative and able to say no. 20–40 hours for the base and the founding. The staging is itself authored |
| B. One six-week run as written | The far region becomes reachable. One data point in six weeks, still one subject |
| C. As written | A valid test for stopping; not for going on |

**Recommended: A.**

**If postponed.** Nothing until stage 5; but the aim and the founding belong in stage 4's order list, so decide with OD-07.

---

## Before anyone else plays a persistent world

### OD-13 — What drains the economy

**The problem.** Nothing in the rules recurs or grows with size. Idle for a fortnight, the scenario gains 74% in materials and 48% in propellant; two years at those rates buys 365 points of strength against a month-3 empire's 14. Holding is free.

| Option | Buys | Costs |
|---|---|---|
| A. Flat upkeep on every point of strength, drawn from the local pool (a force away from its pools lives on what it carried); stores with a limit and a reserve; capture keeps the site and about half of what was built; everything by convoy; two goods, one trophy cargo, no money (PC-14) | A ceiling that follows territory and not age; wars that can end; a brake no federation or second account can step round | A number that falls while you sleep reads as punishment. The drains bound age, not size |
| B. Voluntary sinks only: great works, abdication | Positive and social | "A dominant bloc may simply not abdicate" |
| C. A finite universe as the permanent model | Certain | Set aside in D17, for a reason no reviewer disputed |

**Recommended: A, with values set by a model, not by hand.** Not for the MVP: a fortnight cannot show it. Two things are explicitly *not* recommended: a tax on output by distance from the seat (proposed and withdrawn in review), and any new protection outside the home.

**If postponed.** No cost until a universe persists. After that, every mistake stays in the world.

### OD-14 — Placement, the lone human's world, and the first universe

**The problem.** D17 says newcomers arrive in a fresh neighbourhood; D20's example puts a second human beside a four-month veteran; D26 says conquest frees places. New neighbourhoods open as the population grows, which for one human is never. AI homes fall for good. D16's two protections do not hold: registering together chooses a placement, and a home array sees ten AU.

| Option | Buys | Costs |
|---|---|---|
| A. One open neighbourhood at a time that takes every newcomer; accounts with no milestone lapse after two weeks; four to six empires run by the game per neighbourhood; the world grows on the clock as well as the count; D16 rests on transfers by convoy, lossy capture and honours that grant nothing; the first public universe is a test universe with a stated minimum life (PC-18, PC-19) | Neighbours exist; the lone ruler always has a farther frontier; mistakes in the first universe are not permanent | Gives up the level start at low population |
| B. Newest neighbourhood only, never refilled | A level start at scale | Alone, at hobby arrival rates |
| C. Leave open until there are players | No work now | D17 is decided and already shapes other decisions; and a lone player meets the problem in month two |

**Recommended: A.** The two reviewers who began furthest apart on placement converged in the debate. Five reviewers support announcing the first public universe as a test universe; it uses the clause D17 already contains and reopens nothing.

**If postponed.** Whoever plays alone past the first conquest finds an empty map.

### OD-15 — What an AI empire is

**The problem.** D19 gives an AI a temperament that "picks from the same catalogue of responses". A catalogue of five reactions gives it nothing to start, one probe reads it, and an AI that plans war is the "commanders with character" D7 set aside as the hardest thing to build, at empire scale. One reviewer's estimate is 260–570 hours beyond the scripted raiders.

| Option | Buys | Costs |
|---|---|---|
| A. Three stages: raiders with bases that launch operations by a seeded rule, and traders that cannot be conquered; then settlers on one autopilot shared with governors and absent players; then, only after a solo month has been played, rulers that plan (PC-20) | Neighbours that grow, defend and can be struck, far sooner; one piece of machinery used four ways | AI neighbours do not wage planned war. One autopilot is one policy to solve, so it must be safe by being right, not by being secret |
| B. Full AI empires as D19 has them | Somebody to fear and negotiate with | The cost, and a tax on every later mechanic |
| C. Environment only | Cheapest | Set aside in 7.5: nobody to conquer |

**Recommended: A.** "Same rules, always labelled, never cheats" stand untouched.

**If postponed.** No cost before the MVP, which needs only scripted raiders. Decide before the solo month.

---

## Later

### OD-18 — Honours and absence

**The problem.** "Farthest reach" rewards the sprawl for which D25 itself rejects a ranking; "fastest rise" is the easiest honour for a veteran to take through a fed account; with one human there is no rival. Separately, an absence between a day and six months is unprotected, and a visible "dormant" mark is a target mark.

**Options.** For honours: stock or flow; universe-wide or per neighbourhood as well; granting something or nothing. For absence: the autopilot and standing relief, with news that coarsens with age; or a stance the player sets before leaving, which the adversarial reviewer showed is a shield on demand unless it cannot begin while a contact is inbound.

**Recommended.** Honours on what was done within the age, per neighbourhood as well as per universe, granting nothing. Absence on the autopilot, with dormancy never shown.

**If postponed.** Nothing, until there is a second age or a second player.
