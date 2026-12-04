# Vector:Zero design review — Senior 4X Game Designer

Reviewer: Agent 02 — Senior 4X Game Designer. Reviewed commit abe29a5 (main). Phase 1 independent review, written without sight of any other specialist's findings.

Cost labels: S = days of work for one developer, M = a few weeks, L = months. Every figure below is recomputed from the documents' own numbers; there is no playtest data.

## 1. Verdict in brief

Vector:Zero has a first-rate model of command and information wrapped around a 4X that has not been designed yet. The documents say in detail how a ruler learns of things and answers them, and almost nothing about what the ruler is trying to do: three of the four Xs are empty (GameDesign 6), direct orders are one word (5.2), and the arc from outpost to empire is unwritten (2). The result is a loop in which the game speaks first and the player replies, and more so as the empire grows, because D7 and D9 turn the player's verbs from "do" into "answer". The first catalogue does not carry the weight D7 puts on it: checked against the fight rules of MvpPlan 10, about six of its fifteen responses are live choices. The deep decisions (where the fleet sits, how hard it burns, where the seat is) are all made before any situation fires, as plain orders, the least designed part of the game. Proactive planning should therefore become the centre of the loop, and one small object can do it: the operation, built from the orders, doctrine and timeline already planned. The MVP as specified cannot tell the owner whether that is right, because in it the empire can only shrink. None of this needs new physics or a bigger game, only the existing parts pointed at a purpose.

## 2. Strongest aspects

- **Distance does the work of rules (D1, D3, D17, D23).** One mechanism paces the game, shelters newcomers and brakes the leader. Protect it from special cases.
- **The seat of command (D5, D6).** "Where should the ruler be?" is the one proactive strategic decision that is fully designed, and no other 4X can offer it.
- **One choice, three consequences (D22, D27).** Thrust sets time, propellant and visibility together: depth without complexity. The MVP numbers make it bite: the Home Squadron needs 24 propellant to reach Vesper at 1 g from a Home pool of 60, and 96 to reach the Pale, which the pool cannot pay (MvpPlan 9).
- **Slow sieges (D13).** Designed for the night, but the larger effect is on agency: with a 24-hour clock a direct order still arrives in time from 8 light-hours away after a full night's sleep (at the Pale, 5 h of report, 8 h of sleep and 5 h of order make 18 h). The rule turns expired intelligence back into a decision.
- **Loss as a shown risk with a story (D11).** "Exposed" and the last transmission are the feedback a planning game needs to be fair.
- **Regional pools with real convoys (D21), and free scripting set aside (D7).** Both are right. My recommendations stay on the catalogue's side of D7's line.

## 3. Significant weaknesses

**GD-1 — The loop is defined as a reply; the initiative half is not designed.** *Confirmed, from the structure of the documents.* GameDesign 9, risk 1, defines "the whole game" as "read a report, decide or set a standing answer, wait, read the outcome". The digest is the first tab (4.2), and optional play arrives as digest entries too (D24). Direct orders are "Open" (5.2); "missions a force carries out on its own initiative" is the last item in a list of open details (5.1). "Planning as play", an idea in DesignPartnerPrompt, did not reach the design, and the current mockup's "Contingency" tab and "Operation Complete" mark are defined nowhere. The tilt grows with scale: D23's first day is all initiative (found, build, survey, settle), while D9's month-3 morning is six items to answer. Consequence: at the design's own figures, six items a visit and three visits a day, a player has worked through about 1,500 inbox items by month 3 (6 × 3 × 7 × 12 = 1,512), drawn from a fixed catalogue.

**GD-2 — Three of the four Xs are empty, and with them the reasons to act.** *Confirmed gap, and its openness now endangers decided things.* GameDesign 6 covers resources only. The cost of extending is decided in detail (D11, "exposed", D12); the reward is one proposed sentence, propellant from icy outer bodies (6.1). With home indestructible and every extension at risk, a cautious player's safe strategy is never to extend, after which nothing happens to them. Exploration is undefined beyond "survey". A human cannot be conquered (D11), so what a war between players is for is unstated.

**GD-3 — The first catalogue has about six live responses out of fifteen.** *Confirmed by arithmetic where MvpPlan 10 states the rule; where a response rests on an unstated rule, the table says so.*

| Situation | Response | Verdict | Reason |
|---|---|---|---|
| 1 | Shadow | Live near the seat, wasted far out | It buys identity and strength. At the Pale the answer arrives 5 h after the event. |
| 1 | Stand to | Near-dominant | A quarter of output for six hours is 0.4–0.6 units at the scenario's rates. |
| 1 | Sortie | Dominated | The same fight without the dug-in point, plus 2 propellant. For guards of 2, 3, 6 and 8 against raiders of 1–12, the dug-in guard never does worse and holds the field in one more pairing each time. A guard at the settlement already prevents the siege. |
| 2 | Hold | Dominant as a standing answer | The only reversible one. Within 8 light-hours an order arrives inside the clock, so a ruler sets Hold and decides awake. |
| 2 | Evacuate and scuttle | No payoff in the rules | It gives up the whole clock at hour 1. There is no crew resource, and scripted raiders do not grow on plunder. |
| 2 | Buy them off | Dominant against raiders while materials last | 20 materials is the price of one point of strength, and every fight costs the winner at least one. "They may come back" has no number. |
| 3 | Press on | Live | Right near the destination or when the reserve is short. A 1 g raider outruns a 0.5 g freighter, so speed alone never escapes. |
| 3 | Go dark | Live | Right in mid-route. "Bad luck" has no number yet. |
| 3 | Turn back | Live | Right near the origin. |
| 4 | Ration | Live | The safe default. |
| 4 | Emergency run | Live, time-critical | 6.3 days from Vesper at 0.5 g. Ordered when the situation fires (10 days of reserve) it arrives 3.7 days early; applied at act-by (5 days) it arrives 1.3 days after the tanks run dry. |
| 4 | Buy | Unavailable where needed | The trader calls at Vesper Works. Only Home consumes propellant. |
| 5 | Withdraw | Dominant | Lose nothing, then fight dug in. |
| 5 | Delay | Rarely right | One point for 12 hours. It pays only when relief is already within 12 hours of beating the clock. |
| 5 | Stand | Dominated | Withdraw, then hold, fights the same enemy with one point more. Against double strength it is annihilation for one enemy point. |

Only "convoy threatened" has three live answers, and its right answer depends on where the convoy is along its route, which one standing answer per region cannot express. "Supply running low" can fire only at Home, the one pool with a daily draw, where the delay is seconds; its cells for Vesper and the Pale are dead in this scenario. With every convoy arriving, Home's reserve never falls below 52. Within the fourteen days the situation fires only if V-7 is lost in its last two days of flight, if both later convoys are lost (and then on day 13), or if the player spends the reserve moving the fleet.

**GD-4 — The fight rule leaves no decision at contact.** *Confirmed.* The larger number always holds the field: over the 72 non-decisive pairings of 1–12 points, a die of 1 or 6 changes who holds in 5 cases of 144. What matters is how many points arrive (at double, the winner loses 1 and not half the enemy's strength), whether they are dug in, and whether to refuse battle. All three are settled days earlier, by allocation. For an MVP that is acceptable, because distance keeps a single great fleet honest, and coverage against concentration under delay is the right strategic problem. But the depth then lives in the "plain orders" (MvpPlan 9), which GameDesign 5.2 has not designed, and not in the catalogue the playtest is built to measure.

**GD-5 — The MVP rules have gaps and conflicts that change the answers above.** *Confirmed from the text. Each is an hour of design, and all bear on S4.2–S4.5.*

- The siege clock runs only when "no guard stands in the way" (MvpPlan 10), and "settlement under assault" is offered an hour after it starts (2.10). At a guarded settlement the guard has therefore fought before "Hold: the guard fights dug in" is chosen.
- Delay "costs 1 point" in the catalogue and "escapes with half" in the fight rule. A force of 6 keeps 5 or 3.
- No response lets a region's guard relieve another settlement of its own region. The Pale Guard watches Farpoint fall from hours away unless an order crosses 5 light-hours.
- A convoy between regions belongs to no region, so which standing answer it obeys is undefined.
- Nothing says what happens at zero propellant, or whether an assault report from a summarised region waits for the daily summary (S4.8). If it waits, a 24-hour outpost falls before the first word arrives.
- MvpPlan fills GameDesign 5.2 by default: eight plain orders, and "an order sent later replaces what was done". D32 flags the act-by default for the owner to confirm, and not this one.

**GD-6 — In the MVP the empire can only shrink, and the seat decision cannot be tested.** *Confirmed.* Founding is out (MvpPlan 1), raiders have no base, the Compact is passive, and no order gains a settlement or a lasting advantage. The best result of fourteen days is that nothing was lost. Materials buy strength, sensors, a bribe or the trader's propellant, so there is no choice between growth and security. The seat can reach Vesper in 4.4 days, but a 20-minute delay already sits inside every one- or two-hour act-by window, so the move changes little. It cannot reach the Pale inside the playtest: 17.2 days at 1 g against 14. A playtest that asks "did you want the next visit?" of a game with nothing to win will under-report the design.

**GD-7 — Doctrine converges, and growth then removes decisions without replacing them.** *Hypothesis, strongly indicated.* With one best answer in most cells (GD-3), a competent player fills the 15 cells in week one and rarely returns. D9 then asks for a governor "at least as effective as managing by hand". Both are right for D10. Together they leave the month-3 ruler a doctrine table that is a settings page and a digest that is a newsreel. They also collide: D7's loop of reading what a standing answer did and revising it needs detail, and D9 coarsens reports to summaries exactly where doctrine does all the work. "Two raids handled" teaches nothing.

**GD-8 — A force in transit offers no decision for days or weeks, and a change of mind is ruinous.** *Confirmed as a rule; its effect on play is a hypothesis.* Journeys last 4.4 to 54 days (MvpPlan 9) with no event between departure and arrival. A recall after t days of acceleration costs t to stop and 2t to return: a force recalled on day 4 is home on day 16. Commitment of that weight is good for strategy, and it puts the whole decision at departure, the moment the design supports least.

**GD-9 — Warfare has constraints but no model and no motive.** *Confirmed gap.* Decided: sieges last a day or more, homes endure, speed is visible. Open: what happens in a siege, capture, plunder, ship classes, and why an attacker bothers (3.2, 7.1, 7.2). Everything decided so far favours the defender.

**GD-10 — Long-term progression is a frame without contents.** *Confirmed gap.* The design takes no position on research or on what an outpost becomes. D25 leaves the length of an age, the categories and the milestones open, and its "farthest reach" honour rewards the sprawl for which D25 itself rejects a ranking. Scenario 8 shows the cliff this leaves for a lone human.

**GD-11 — D12 does not cover fleets.** *Confirmed by arithmetic, at playtest values.* D13 exempts ships, which "can still be lost quickly". The Home Squadron is 120 materials: twelve days of Home's output and 18 yard-days. One night fight under doctrine costs more than the one-week yardstick.

## 4. Unvalidated assumptions

- That picking one of three answers to a recurring situation is still a decision the fiftieth time.
- That enough things are in flight to fill the waiting at every size, including one outpost and one human.
- That players extend themselves without a designed pull, and attack without a designed prize.
- That a temperament picking from a catalogue of reactions (D19) can expand and wage war. D19 itself calls the planning "real work".
- That 5–10 minutes holds a war plan. D10 speaks of "a normal visit" and never says where the unusual one goes.

## 5. Unintended consequences

1. **The turtle is safe and bored** (D11 with GD-2).
2. **Home defence is optional.** Home cannot fall and, at MVP values, is not plundered for seven days, so a fleet can leave for a week at no risk and the classic tension between offence and the home guard is absent. Hypothesis; it depends on open question 6.
3. **Danegeld.** At a flat 20 materials, raiders are cheaper to pay than to fight. Players will keep 20 materials in every pool and call it doctrine.
4. **The siege clock is a public appointment.** A 24-hour timer announces where and when to fight. The lesson of EVE Online's reinforcement timers is that such timers favour whoever assembles the most ships for the hour. Good for alliances, hard on the unaligned.
5. **Surprise matters only in the middle distance.** Coasting changes whether relief arrives only when relief time lies between "the coasting warning plus the clock" and "the burn warning plus the clock". In the scenario that holds for Home's relief of Vesper (107 h, inside 25–108 h for Vesper Cut and 73–156 h for Vesper Works) and for nothing else: in the Home region relief always arrives (4–5 h), and in the Pale it never does (17 days). D27's three-week approach is a tool against convoys and the middle distance, not a general one.
6. **Stale orders are obeyed.** With no commander's judgement (D7) and late orders replacing what was done, a five-hour-old order is carried out against a world it no longer fits. Players will learn not to send orders far, which leaves doctrine cells as their only verb there.

## 6. Hypotheses H1–H9

**H1, the game becomes an inbox — partly confirmed.** Confirmed in structure (GD-1, GD-6): the loop is a reply by definition, and the MVP has no initiative beyond repositioning. Whether it feels like administration cannot be determined without play. The game does need the stronger proactive chain. Most of its links exist in pieces (D25's milestones, D22's allocation, D7's execution, D5's delayed intelligence); the object that joins them is missing (R1). What would settle it: the share of actions a player starts unprompted (R8), and the paper comparison in section 10.

**H3, automation removes agency — partly confirmed.** As a tendency of the rules it is confirmed (GD-3, GD-7). D10 fixes the length of a visit and D9 its item count ("about six items, the same as in week 2"); no decision says what gets deeper. Weaker governors are not the answer. A ladder is: each scale automates the decisions of the scale below and adds one of its own (R6). What would settle it: doctrine changes per week over a long accelerated run. If they fall to zero after week one and nothing rises in their place, H3 is confirmed.

**H6, waiting is not gameplay — partly confirmed.** The rules give a transit no decision points (GD-8). The timeline strip is the right instrument and the map of beliefs makes uncertainty visible, so the materials for anticipation exist. What is missing is an expectation to confirm or break: a plan with dated reports the player is waiting for. Waiting is anticipation when the player holds a forecast and something can still contradict it, which is the lesson of Subterfuge's forward view of time and of Neptune's Pride's committed fleets, as I understand both games. What would settle it: whether the player opens the timeline on visits with an empty digest.

**H9, D7 against D9 — partly confirmed.** The two do not contradict each other in logic; they compound. D7 moves repeated decisions into standing answers, D9 moves the rest to governors and compresses the feedback, and no decision says what the ruler does instead. The one real collision is D7's revision loop against D9's summaries (GD-7).

Further inconsistencies the documents support: D12 against D13's clause on ships (GD-11); D25's "farthest reach" against its own reason for rejecting rankings (GD-10); D10's "at any empire size" against a home region the examples still run by hand (D9's "three live situations" and D23's builds in minutes, with nothing that delegates the home region); and the two rule conflicts in GD-5.

**On H7 and D30, from my seat.** GD-6 partly confirms H7 for strategic depth. GD-3 was found in an afternoon with a script, which is the case for a cheap pass before S4.4 is coded.

## 7. Scenario stress tests

### Scenario 2 — a new player's first week

D23's own timeline, with every delay under three seconds until the last line. Day 1, 19:00–19:20: outpost founded, mine working by 19:10, survey ship sent, a trader's offer accepted. 22:50: the survey reports ice and a settlement ship is ordered. Day 2: the ship is ready by morning and a hop of 3.5–5.5 h gives a second settlement by afternoon. Day 3: a raider scout two hours out, and the first standing answer. Days 4–7: not specified. Week 2: the first expedition arrives in another neighbourhood after 6.3 days of flight, and its report is 40 minutes old.

- **Knows, decides, risks.** The player knows everything, live. They decide what to build, what to survey and whether to launch the six-day expedition, which must leave by about day 8. They risk almost nothing: home endures and every neighbour is as new.
- **Enjoyable, frustrating.** It is the most proactive week in the game, with results in hours. What frustrates is unknown, because days 4–7 are blank. If work at the outpost takes minutes and only distance sets the pace (D23), income is all that stops a player finishing the neighbourhood in one sitting, and there is no income model.
- **Supported?** Decided: D23, D24, D25's milestones. Open: open question 13, which for this scenario is the whole content. Missing: why the expedition goes and what it can find.
- **Change.** Write the first week as four or five operations of rising distance (R1, R4), so that it teaches the form the rest of the game uses and the expedition has an aim.

### Scenario 3 — thirty settlements across three regions

D9's month-3 morning. 07:00–07:10: three Home situations at about a minute each, one from the region 20 light-minutes out, one summary and one request from the region 5 light-hours out. 12:30 and 19:00: the same again. Between visits, Home situations with a one- or two-hour act-by (MvpPlan 2.10) mostly go to doctrine: with four visits a day, a one-hour window catches a visit about 17% of the time and a two-hour window about 33%.

- **Knows, decides, risks.** Home is live, the middle region 20 minutes old, the far one yesterday's summary. The player decides 15 doctrine cells, three development policies whose contents are open, the seat, and the governor's request for reinforcements. That request is the weightiest item of the morning (a force gone for about 16 days each way, at 16 propellant a point by the MVP's table) and it gets two minutes and no planning tool. The far region is wholly at risk.
- **Enjoyable, frustrating.** Three regions feel different by physics alone. Against that stands the 1,500th inbox item, from a catalogue solved long ago.
- **Supported?** Decided: D9, D10, D21. Open: nearly every detail of D9. Missing: any decision that exists at thirty settlements and did not at five.
- **Change.** R1 and R6. The governor's request should arrive as a drafted operation to approve, alter or refuse.

### Scenario 8 — a lone human among AI empires

D19's example. Day 1: one outpost and four labelled AI empires, all within light-seconds. Week 2: the trader offers metals and the raider probes a mine. Month 2: a three-day siege takes the raider's home. Month 4: a second human arrives.

- **Knows, decides, risks.** The player sees the whole neighbourhood live; for months the delay plays no part in dealing with any neighbour. They decide whom to trade with and whom to besiege, and risk frontier mines to one AI raider.
- **Enjoyable, frustrating.** A real conquest (D20). After it, the three remaining neighbours are a trader and two settlers. If the player takes those too the neighbourhood is empty, and new ones open on population (D17), which is one. D25's honours have no rival to be won from.
- **Supported?** Decided: D18–D20. Open: every AI detail (open question 17). Missing: where an AI's initiative comes from. A temperament that "picks from the same catalogue of responses" can only react, because the catalogue is five reactions.
- **Change.** Give AI rulers the player's operations (R1), so that a temperament is a weighting over aims. Where humans do not come, let neighbourhoods of AI empires open on a clock or on the player's reach, so a lone player's frontier has someone on it.

### Scenario 10 — losing an important frontier region

MVP values: the Pale, 5 light-hours out. Pale Harbor has a 72-hour clock and a guard of 2; Farpoint has 24 hours and no guard. Relief from Home takes 17.2 days.

| Clock | Event |
|---|---|
| Tue 02:00 | Six raiders that coasted in light their drives 50,000 km from Pale Harbor: 53 minutes of warning |
| Tue 02:53 | The guard, 2 plus 1 dug in, meets 6. That is double strength: the guard is destroyed and the raiders lose 1. The clock runs to Fri 02:53 |
| Tue 07:00, 07:53 | The sighting, then the assault report, reach the seat |
| Tue 08:00 | An order sent now arrives at 13:00, well inside the clock |
| Fri 02:53 | Pale Harbor is destroyed. Farpoint follows 24 hours after the raiders reach it |

- **Knows, decides, risks.** The player knows everything five hours late, with 67 hours of clock left when the news comes. They can hold, scuttle, or pay 20 of the Pale's 30 materials. Nothing else reaches: relief is 17 days out, and the Home Squadron's 96 propellant exceeds a pool of 60. At risk is a region that took months, and the propellant it supplies (the Pale makes 8 a day; Home makes none).
- **Enjoyable, frustrating.** A clock the ruler can read and not stop, the last transmission, and planning the reply. Against that: three days of watching with one cosmetic choice, no rule for retaking or refounding, and raiders "of unknown origin" who leave nothing to strike back at.
- **Supported?** Decided: D11, D13, D14. Open: capture, plunder, recovery and identification (open questions 5 and 6). Missing: a yardstick for this case. D12 speaks of "one bad night"; the region falls over three days, which keeps the letter of D12 and loses its meaning. What hurts is that nothing could answer the attack, at whatever hour it came.
- **Change.** R7. And accept what the scenario shows: the region was saved or lost by the garrison, sensors and reserves placed weeks before. That is the real game, and it is the proactive one.

### Scenario 12 — intelligence that arrives too late

**Farpoint.** At 02:00 a braking raider is first seen at 20,000 km; at 02:34 it arrives. Both act-by moments pass (at once, and 03:34) and the governor's defaults apply. At 07:00 the report reaches the seat. The catalogue's decisions have expired; the siege has not. An order sent at 07:05 arrives at 12:05, and the Pale Guard could reach Farpoint hours before the clock runs out at 02:34 on Wednesday. But relieving a neighbour is not in the catalogue (GD-5), so the one action that matters is a plain order, the undesigned kind.

**Convoy P-2 in mid-route**, 2.5 light-hours out. Raiders are predicted two hours from it, and the report reaches the seat half an hour after contact. Nothing can be decided.

- **Knows, decides, risks.** The player knows what happened and which answer was applied. What is left to decide is whether the doctrine was right and where the raiders have gone since: after 2.5 hours the circle of possibility has a radius of 397,000 km, and after the 5 hours an answer needs, 1.6 million km. The risk is a second mistake made on the stale picture.
- **Enjoyable, frustrating.** Inference from old light: "where are they now, and where will they be when my order lands?" is the game's signature pleasure, and it looks forward. Reviewing a standing answer pays only if the answer was a real choice and the situation will recur.
- **Supported?** Decided: D7, D11, and the act-by rule as a default. Missing: the digest does not separate what has expired from what is still open, and the map draws the circle for now, not for the moment an order would arrive.
- **Change.** R5.

## 8. Recommendations

**R1 — Make the operation the unit of initiative.** An operation is one order packet with five fields.

| Field | Content | Reuses |
|---|---|---|
| Aim | One verb and a target from a fixed list: reinforce, escort, reconnoitre, strike, found, move the seat | The plain orders (MvpPlan 9, S4.6) |
| Means | Which force, at what thrust | D22 and D27: one choice sets time, propellant and visibility |
| Conduct | The force's own row of standing answers, defaulting to its region's | The catalogue (D7). It answers two open items of 5.1: scope by commander, and missions |
| Limit | One end condition from a fixed list: return by a date, return when only the propellant for home is left, return after first contact, stay | New and small |
| Expectation | Computed, not authored: the times of departure, arrival, action and each report due | `Draft` (S3.3) and the timeline (S4.7) |

- **What it costs the player.** Propellant; the force's absence, shown before sending as changes to the "exposed" marks ("Vesper Cut exposed until the 19th"); and commitment, since a recall costs four times the time flown (GD-8). There are no artificial command points.
- **How it executes under delay.** The packet is one message (MvpPlan 2.4). Once it arrives the commander needs nothing more from the seat: situations met on the way are answered by Conduct under the act-by rule, and the Limit ends it. An amendment is another message, and the composer shows where the force will be when it lands.
- **How it reports back.** One report per phase, at light speed. The timeline row carries a hollow mark for each report due and fills it on arrival. A mark still hollow after its time raises "Overdue: no word from the Home Squadron since Tuesday 14:00". Silence becomes information, and a quiet visit has a purpose: check the plan against the news.
- **What else it carries.** D24's opportunities and D9's governor requests arrive as drafted operations. An AI temperament (D19) is a weighting over the same aims. D25's milestones and chronicle entries are completed operations.
- **Why it is not scripting.** Every field is a pick from a fixed list, with one Limit and no branching. Aurora 4X's standing and conditional orders work this way as far as I recall them: a condition and an action, each from a list, per fleet.

*Player benefit:* the player speaks first, waiting becomes a forecast under test, and growth adds scope. *Cost:* M: more fields in the composer, a doctrine row scoped to a force, an overdue check and one new kind of timeline row. *Depends on:* S3.3, S4.4, S4.6, S4.7. *Validate:* experiments 2 and 3. *Confidence:* medium-high that the loop needs it, medium on the exact fields.

**R2 — Repair the catalogue on paper before S4.4.** The test: every response is the best answer in a state the designer can name. Settle the conflicts of GD-5. Fold "outnumbered" into Conduct, since it is the only situation about a force and not a place. Replace Sortie with Relieve: the region's guard goes to a settlement of its region under assault when it would hold the field. Give Evacuate a payoff (it saves the guard, and plunder funds the raiders' return) and Buy off a rising price. *Benefit:* a doctrine screen worth opening. *Cost:* S, design only, and one situation fewer to code. *Depends on:* nothing. *Validate:* experiment 1. *Confidence:* high.

**R3 — Give the MVP something to win.** The raid plan already places raiders by bearing and distance from a named body. Make that a base which can be found (Shadow, the array, a trader's tip) and besieged, and allow one founding or refounding. *Benefit:* the playtest can observe initiative, a reason to move the fleet and the seat, and whether waiting for one's own operation is anticipation. *Cost:* S–M. *Depends on:* S4.3, S5.2. *Validate:* did the owner launch an offensive unprompted? *Confidence:* high.

**R4 — Write "why go out" before more rules of command.** One rule for GameDesign 6: what an empire needs is sorted by distance, with materials near, propellant in the middle and one rare good far out. The scenario already implies it: Home makes no propellant, and the Pale ships "rare cargo" that has no use. Add the form of exploration this game owns: the map goes stale, so reconnaissance is a standing activity and not a one-off. *Benefit:* expansion has a pull to weigh against D11's risk. *Cost:* S, design only. *Depends on:* open questions 1 and 11. *Validate:* experiment 5. *Confidence:* high that it is needed, low on the particular goods.

**R5 — Show the forecast.** The map draws each track's circle of possibility at the time an order would arrive, and a late report states what is still decidable and until when. *Benefit:* planning as play, from data the simulation already holds. *Cost:* S–M. *Depends on:* S3.6, S4.7. *Validate:* debrief question 5. *Confidence:* medium-high.

**R6 — Adopt a rule of scale.** "A step of growth that automates a decision adds one at the next scale up." Outpost: orders. Region: doctrine and operations. Several regions: where the propellant sits, where the seat is, and campaigns, which are operations sharing a propellant budget. Alliance: joint operations under D15. *Benefit:* answers H3 by rule. *Cost:* design only now; each rung is M later. *Depends on:* R1. *Validate:* experiment 4. *Confidence:* medium.

**R7 — Restate D12** as "one attack that could not be answered costs at most about a week", and count fleets in it. *Benefit:* the yardstick measures what hurts. *Cost:* S, tuning. *Depends on:* open questions 5 and 6. *Validate:* replay scenario 10 on paper against the new wording. *Confidence:* medium.

**R8 — Log initiative.** In `Choices.csv`, mark every action as prompted by a digest entry or started by the player. Count doctrine changes per day, and openings of the timeline on quiet visits. *Benefit:* H1, H3 and H6 get numbers. *Cost:* S. *Depends on:* S5.4. *Validate:* the figures are read at the debrief (S6.3). *Confidence:* high.

**R9 — Tie honours to deeds.** Decide D25's categories early, drop or redefine "farthest reach", and let the chronicle record named operations with their dates. *Benefit:* objectives that reward a plan carried through, not size. *Cost:* S, later. *Depends on:* R1, open question 12. *Validate:* test each honour against the turtle and the sprawler; neither should win it by default. *Confidence:* medium; partly a preference.

## 9. Alternative solutions

**Problem A — the loop is a reply (GD-1).**

| Option | For | Against |
|---|---|---|
| A1. Operations (R1) | Initiative, anticipation and the AI's vocabulary from one object | M of interface work in the heaviest part of the MVP |
| A2. Regional aims only: the ruler sets a purpose per region (expand, fortify, harvest, raid) and governors generate the actions | Least authoring; fits D9 and D10 | Deepens H3: the game plans for the player |
| A3. Richer opportunities (D24) only | Cheapest; no new screen | The game still speaks first; an opportunity is an inbox item |
| A4. Wait for the playtest | Costs nothing now | The MVP holds one shape of loop, so it cannot compare two |

I would choose A1, entered through A3: an opportunity is an operation already filled in.

**Problem B — dominated responses (GD-3).**

| Option | For | Against |
|---|---|---|
| B1. Retune until each response wins somewhere (R2) | Keeps the grid; design only | One answer per region still cannot say "it depends where the convoy is" |
| B2. Postures: the ruler picks one of three or four coherent stances per region (preserve the force, hold the ground, protect the trade); each fills the whole row and cells can be overridden | Fewer and weightier choices; AI temperaments reuse them | Hides the cells that teach the system |
| B3. Thresholds inside answers (open in 5.1) | Most expressive | Most interface, and a step towards the scripting D7 set aside |

I would choose B1 now, and B2 as the answer to scoping once the catalogue outgrows a grid. Not B3.

**Problem C — nothing to win in the MVP (GD-6).** C1 is a raider base to find and besiege (R3): the smallest change that puts an objective in the build, though still no real expansion. C2 starts the MVP at month 0 with growth in: the better test, and of onboarding too, but it reopens D31 and adds founding, building and an economy. C3 keeps the MVP and adds a second scenario later, which leaves the first two weeks of evidence about defence only. I would choose C1. C2 is the better test and the wrong size for now.

## 10. Validation experiments

1. **Enumerate the catalogue** (hours; a scratch script, nothing in the repository). For each situation, each region's relief time and strength ratios from 0.5 to 3, compute every response's outcome under the written rules. A response that is never best is a finding. I would change my mind on GD-3 if, with the unstated rules filled in, every response were best in about a fifth of states.
2. **One evening on paper.** Play a simulated week of the Ruler's Desk twice: once as written, once with three operations authored at the start. Compare the answers to debrief question 7. This reopens a corner of D29, and the reason is specific: the MVP contains one shape of loop and so cannot say whether the other is better, and an evening is cheap against weeks of building. If the version with operations is no more engaging, I withdraw R1 from the MVP.
3. **In the MVP (R8).** If fewer than about a fifth of actions are started by the player, the game is an inbox in fact. If the owner strikes at the raider base unprompted and opens the timeline on quiet visits, H1 and H6 are answered in the design's favour.
4. **Twelve accelerated weeks** on the `--dev` speed switch, counting doctrine changes per week. None after week one, with nothing rising in their place, confirms H3.
5. **A turtle run on paper:** a player who never extends. If no rule forces or tempts them outward, GD-2 is confirmed.

## 11. Scorecard

| Dimension | Score | Rationale | Confidence |
|---|---|---|---|
| Core gameplay loop | 2 | The reply half is specified with care; the initiative half is one word (5.2), and most catalogue choices are dominated. | Medium-high |
| Player agency | 3 | The principles are strong (the seat, shown risk, thrust as a triple choice, authored doctrine). The content that would exercise them is thin, and stale orders are obeyed blindly. | Medium |
| Strategic depth | 2 | Propellant, brightness and the seat form a deep geometry, but three of four Xs are empty and the depth sits in undesigned plain orders. | Medium |
| Long-term progression | 2 | D17, D23 and D25 give a frame; the arc from outpost to empire, any growth model and every detail of D25 are open. | Medium |
| Warfare | 2 | Slow sieges and visible speed are sound constraints; resolution, capture, plunder and the attacker's motive are missing. | Medium |
| Game identity | 4 | Clear, coherent, and stated in one paragraph that every decision can be tested against. | High |
| Originality | 4 | The moving seat and the map of beliefs are new to the genre as far as I know. | Medium |
| Economy | 2 | Two goods, regional pools and convoys are a good skeleton; sinks, sources and the pull outward are open. | Medium |
| MVP effectiveness | 2 | From my seat only: it tests a defensive reply loop and cannot observe initiative, expansion or the seat decision (GD-6). | Medium-high |

## 12. Disagreements I expect

- **Feasibility.** "The MVP is already seven screens; operations add an eighth before the first loop has been played." The strongest form: test the cheap loop first and add initiative only if it fails. My answer is that an MVP of replies fails for a reason it cannot diagnose. If the board must cut, R2 and R3 come before R1.
- **Interface.** An operation composer on a handheld is the density D7 chose a catalogue to avoid. That is fair, and it is why operations should start as filled-in drafts.
- **Respect for the player's time.** "Planning lengthens sessions and rewards the most engaged, against D10." My answer: a plan rewards foresight, not frequency. One made on Sunday runs all week, the opposite of the advantage H4 worries about. The risk is real if authoring takes more than a couple of minutes.
- **Identity.** "Helplessness is the game: reading what your doctrine did is the experience of commanding by report." I agree that it is the signature. A ruler who wrote the operation is more exposed to that drama, not less.
