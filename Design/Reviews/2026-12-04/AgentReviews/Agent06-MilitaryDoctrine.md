# Vector:Zero design review — Military Strategy and Doctrine

Reviewer: Agent 06 — Military Strategy and Doctrine Designer. Reviewed commit abe29a5 (main). Phase 1 independent review, written without sight of any other specialist's findings.

Figures were computed with scratch Python kept outside the repository, from the formulas and tables in `GameDesign.md` and `MvpPlan.md`; each is given with its formula so that it can be checked by hand. Where a rule had to be interpreted, the reading is stated.

## 1. Verdict in brief

War in Vector:Zero has the right skeleton and almost no muscle yet. The skeleton is worth protecting: a 24-hour floor under every settlement, stealth priced in time by physics, a fleet that withdraws by default when its owner is asleep, and a relief radius that falls out of `g` and the siege clock with no invented rule. But the design describes only the defender, and it computes the defender's safety against an attacker who behaves irrationally: the best dark approach gives 0.6 to 1.8 hours of warning, not days, at a clock time the attacker chooses, and the "exposed" mark (MvpPlan S4.3) overstates the warning by about a hundred times. Under the playtest rules a siege is decided before it starts, the fight rules have a dominant policy, and at least three of the fifteen responses are almost never correct. A player who visits four times a day decides in person 19–36% of fast situations near home and none that an attacker has timed, while the acts that change outcomes (relief, concentration, re-tasking) are plain orders that doctrine cannot give, so being online still pays. There is no offence at all: no target intelligence, no mission orders, no stated payoff. Military play today offers safety without attention, and a little depth with it; it does not yet offer depth without attention. The repair is mostly subtraction and re-pointing: tell the truth about warning, let standing orders do everything a present player could do, and move the player's own decisions out of the reaction window and into the plan.

## 2. Strongest aspects

1. **The 24-hour floor (D13).** It is robust to every time zone because it does not depend on anyone's clock, and it lets the *defender* choose when relief arrives. That is an appointment set by the defender with no "chosen window" rule. It also gives room for a three-visit sequence no fast game has: read, scout, then commit.
2. **Stealth priced by physics (D27, D22).** The trade is a clean law (MS-1): warning × dark coasting time = distance ÷ g. It can be told to a player in a sentence and drawn as one curve. It is the best military mechanic in the document and should be shown on the screen, to both sides.
3. **Withdraw as the default (MvpPlan 10).** OGame's lesson is that when ships die fast and bases do not, players invent a bedtime ritual to hide the fleet. Here the default standing answer *is* that ritual, with no ritual. Protect it.
4. **The relief radius is geometry, not a rule.** A force at 1 g covers `g·T²/4` inside a clock of length `T`: 0.12 AU in 24 hours, 1.1 AU in 72 hours. That gives three kinds of holding without a line of special-casing: home (never lost), the neighbourhood (relievable), the frontier (garrison only).
5. **D11's two fairness rules.** "Every loss was a shown risk" and "every loss tells its story" are the right contract for a game of unseen losses. The implementation of the first is wrong (MS-2); the principle is not.
6. **Doctrine as the player's own answer (D7), and earliest confirmation (MvpPlan S3.3).** The first gives ownership of the outcome; the second turns stale command into a number to plan with.

## 3. Significant weaknesses

### MS-1. The real warning is about an hour, at an hour the attacker picks (D27, MvpPlan 9 sensor table, S3.1) — confirmed problem (arithmetic)

**Model.** The attacker hides wherever the sensor table allows: any thrust beyond hard-burn reach, low burn (taken as 0.1 g) between hard-burn and low-burn reach, coasting inside low-burn reach, and a 1 g burn only to brake. With coasting speed `v`, braking takes `v/g` and is seen at once; a coaster is also seen inside the coasting reach `R_c`. So the warning is `v/g` when `v ≥ √(2·g·R_c)` and `R_c/v + v/2g` below that, with a minimum of **`W_min = √(2·R_c/g)`**. The dark coast over distance `R_d` takes `T = R_d/v`, so **`W × T = R_d / g`**.

| Sensor (MvpPlan 9) | Shortest warning | Coasting speed for it | Dark coast at shortest warning | Dark coast for 3.5 h warning | Dark coast for 8.5 h warning | Warning assumed by S4.3 |
|---|---|---|---|---|---|---|
| Home array | 1.77 h | 63 km/s | 27.6 days | 13.9 days | 5.6 days | 9.0 days |
| Vesper Works | 1.25 h | 44 km/s | 11.7 days | 4.1 days | 1.6 days | 5.0 days |
| Pale Harbor, and every sensor a player builds | 53 min | 31 km/s | 5.5 days | 1.3 days | 0.4 days | 2.9 days |
| Farpoint (no burn detection) | 34 min | none needed | 0: burn at 1 g all the way | — | — | 48 min |

The last column is S4.3's model: a 1 g flight from rest at the edge of hard-burn reach (of coasting reach for Farpoint), `2·√(R/g)`. Whole approaches from rest, against an open 1 g flight:

| From | Open, watched | Shortest warning | 3.5 h warning | 8.5 h warning |
|---|---|---|---|---|
| 0.5 AU from Vesper Works | 2.0 days | 15.3 days | 7.4 days | 4.8 days |
| 3 AU from a Pale Harbor-class sensor | 5.0 days | 14.8 days | 9.8 days | 7.7 days |
| 4.8 AU (D17's next neighbourhood) from a Home array | 6.3 days | 44.6 days | 30.4 days | 20.7 days |

What follows:

- D27's example (0.5 AU, three weeks, "about an hour out") is right for the one point it picks: 0.5 AU in 21 days is 41 km/s, which brakes in 70 minutes. But surprise does not cost three weeks. It costs a point on a curve, and a warning as long as a night's sleep costs under three extra days against everything except a Home array.
- **The attacker chooses the clock time.** Flight is deterministic (MvpPlan 2.3). Leaving an hour later lights the brake an hour later. The warning will begin just after the defender's last evening visit.
- **No tuning of the table makes the night safe through warning.** `W_min` depends only on the coasting reach. A guaranteed 8.5-hour warning needs `R_c = g·W²/2` = 4.6 million km: 23 times the Home array's, and five times the widest gap between Oro's moons, at which point "coasting is seen only up close" is false and D27's choice has gone. A picket ring does not close the gap either: a ring at 0.1 AU needs about 940 sensors of Pale Harbor's class.
- Hard-burn and low-burn reach do not buy the defender warning; they raise the *attacker's time cost*. That is a good trade, but it is not what the sensor table suggests to a player.

**Consequence for the player.** Near home the true warning is shorter than the 3.5–5.5-hour moon hop, so the guard fights alone and every such contact goes to doctrine ("at once", MvpPlan 2.10). Only the siege clock protects the night; warning does not.

### MS-2. "Exposed" is computed against the wrong attacker and the wrong clock (D11, MvpPlan S4.3) — confirmed problem

- S4.3 assumes "a 1 g attacker from the edge of sensor reach". Against the best approach that overstates warning by 122× (Home), 95× (Vesper Works) and 77× (Pale Harbor).
- It counts one message leg. Relief by order needs the report inbound, the player's absence, the order outbound and the flight.
- It compares help with *warning*. What decides whether a settlement falls is help against *warning plus siege clock*, and whether the help is strong enough.
- At the scenario's start S4.3, as I read it, flags one settlement of seven (Farpoint). On "can help arrive before the clock ends", Vesper Works and Pale Harbor cannot be relieved from outside their region at all (106 hours and 412 hours of flight against 72), and Vesper Cut and Farpoint depend on a local guard that no standing answer sends (MS-4).
- Building a 30-material sensor at Farpoint clears the flag on S4.3's arithmetic (2.9 days of "warning"), and changes nothing: the real warning is 53 minutes and help is still 17 days or a 2-point guard.

D11's first rule is the promise that makes an unseen loss fair. The display that carries it would be wrong on the first day of the playtest.

### MS-3. The act-by rule: presence decides little by count and a lot by outcome (MvpPlan 2.10) — arithmetic confirmed; size of the effect in play is a hypothesis

A situation comes to the player only if a visit falls inside the window `L = lead − 2 × delay`. With 8-minute visits at the paper playtest's usual times (07:00, 12:30, 19:00, 22:30) and situations starting at a random hour:

| Window `L` | 3 visits a day | 4 visits a day | Hourly, 07:00–23:00 |
|---|---|---|---|
| 20 min | 6% | 8% | 33% |
| 1 h | 14% | 19% | 71% |
| 1.5 h | 20% | 27% | 73% |
| 2 h | 27% | 36% | 76% |
| 3.5 h | 45% | 60% | 82% |
| 8.5 h | 92% | 100% | 100% |

| Situation | Home (2 s) | Vesper (20 min) | The Pale (5 h) |
|---|---|---|---|
| Under assault (1 h after the clock starts) | 19% | 8% | 0 |
| Contact on a 3.5-hour moon hop (act-by 2 h out) | 27% | 16% | 0 |
| Dark approach, warning under 2 h ("at once") | 0 | 0 | 0 |
| Anything begun at 22:40 with a window under 8.3 h | 0 | 0 | 0 |

So near home a four-visit player decides a fifth to a third of fast situations against a random opponent and none against a competent one. A player who checks hourly decides two to four times as many.

The design's answer is that this should not matter, because doctrine applies the player's own answer. It matters to the extent that presence can do what doctrine cannot: fit the response to the particulars, and give plain orders. A worked case with the scenario's forces: an attacker of 9 leaves a moon 650,000 km from Brask (4.5 hours); the Home Squadron and escort (8) are 3.5 hours away at Halla.

- **Player present.** The squadron reaches Brask first and, on the reading that a force at its own settlement is that settlement's guard, fights dug in: 9 against 8+1. Each side loses 4, the tie goes to the defender, and no siege starts.
- **Player absent.** Brask is besieged when the attacker lands. The squadron arrives as relief with no bonus: 8 against 9, each loses 4, and the besieger holds on five rolls in six. Brask falls and the squadron is halved.

Same forces, opposite results, decided by whether the player looked during one hour. Far away the windows are all zero and presence is worth nothing, as the design intends, with one exception (MS-4).

### MS-4. Relief cannot be delegated (D7, D9, MvpPlan 9–10) — confirmed by reading the rules

None of the fifteen responses sends a force to another settlement. Relief exists only as the plain order "move a force". The flight must fit inside `clock − 2 × delay − the player's absence`:

| Delay to the seat | 24 h clock, player online at once | 24 h clock, player asleep 8.5 h | 72 h clock, asleep |
|---|---|---|---|
| Seconds | 24.0 h | 15.5 h | 63.5 h |
| 5 light-hours | 14.0 h | 5.5 h | 53.5 h |
| 12 light-hours | 0 | none | 39.5 h |

At the Pale, whether Farpoint is relieved by the Pale Guard depends on whether a report that arrives five hours after the event happens to land on a visit. Beyond 12 light-hours no outpost can ever be relieved by an order. The single most important act in a siege game is the one doctrine cannot perform, and D9's own requirement ("a governor has to be at least as effective as managing by hand") fails for war.

### MS-5. A siege is decided before it starts (D13, D14, MvpPlan 10) — confirmed (arithmetic), with one honest exception

**Geometry.** Relief radius `g·T²/4`: 24 hours gives 0.12 AU (18 million km), 72 hours gives 1.1 AU, Halla's 7 days gives 6.0 AU. Neighbourhoods lie light-minutes apart (4.8 AU in D17's example). So an outpost can be relieved only from its own neighbourhood, a developed settlement only from within 1.1 AU, and in the MVP scenario nothing outside a region can relieve anything in it except Halla (Vesper to Halla, 106 hours against 168).

**A 24-hour siege, defender on UTC, attacker nine hours ahead.** All times are the defender's.

| Time | Attacker | Defender |
|---|---|---|
| Mon 22:45 | Launches on their morning visit, just after the defender's last | Seen at Halla at once; asleep |
| Tue 01:16 | | Act-by passes: *Stand to* |
| Tue 03:16 | Arrives at Brask (no guard). Clock runs to Wed 03:16 | |
| Tue 03:30 | Midday visit: nothing to do | |
| Tue 04:16 | | Act-by passes: *Hold* |
| Tue 07:00 | | Wakes. No rule says whether the report states the besieger's strength. Sends the squadron (8) at 07:05, or one point to *Shadow* first |
| Tue 09:35 | If 5 or fewer: "Outnumbered" fires 25 minutes before their next visit; default *Withdraw*, whole | Clock resets. Nobody has lost anything |
| Tue 10:35 | If 9: 8 against 9, each loses 4, besieger holds | Nothing else is in range |
| Tue 12:30 to Wed 03:16 | Holds position; three empty visits | Three visits of an unchanged countdown; Brask falls |

**A 72-hour siege: Vesper Works, 20 light-minutes, guard 3.** The attacker brings 8 (twice the guard plus one) on the shortest-warning approach.

| Time | Attacker | Defender |
|---|---|---|
| Tue 22:50 | Brake lit, 75 minutes out | The seat hears at 23:10; the player left at 22:40. Act-by is "at once": *Stand to* |
| Wed 00:05 | Guard destroyed for 1 point. Clock runs to Sat 00:05 | |
| Wed 07:00 | | Reads all of it. Relief from Home needs 106 h and would arrive 41 hours late. Choices: *Evacuate and scuttle*, *Buy them off* (20 of Vesper's 40 materials, raiders only), or *Hold* for nothing |
| Wed 12:30 to Fri 22:30 | Eleven visits on station, at no risk and no cost | Eleven visits with the same line |
| Sat 00:05 | Plunders | Loses 43% of the empire's propellant output |

There are three cases. Unrelievable: decided at arrival by guard against attacker. Overmatched besieger: it withdraws whole and nothing happens. Strengths within a factor of two and hidden: one fight in the first hours. In none of them does anything happen in the remaining hours of the clock. D13's price on the attacker ("exposed to relief") is zero wherever no relief is in range, which in the MVP scenario is every settlement outside the Home region.

**The exception.** If the besieger's strength is hidden until shadowed, the slow clock gives the defender a real sequence over three visits: scout, read, commit. That is worth keeping, and it needs a rule on what a besieged settlement reports.

**A defender with nothing in range** can scuttle, pay, or watch.

### MS-6. The fight rules have a dominant policy (MvpPlan 10) — confirmed (enumeration), on the reading that forces can be divided

Reading: the +1 raises the guard's strength for the comparison and for the attacker's losses; losses come off real points.

- **The stronger side masses to twice the guard plus one.** Then every guarded settlement costs exactly 1 point, whatever its guard: 8 against a guard of 3 loses 1; 7 loses 2.2 on average.
- **Garrison points after the first are nearly worthless.** A 1-point guard costs any attacker of 2 or more 1.0–1.2 points. A guard of 2 costs the same; a guard of 3 costs 1.0 against 8 or more. The best disposition is a one-point tripwire everywhere and the rest in one stack. The scenario's guards of 2 and 3 are the worst sizes available.
- **The weaker side should split into singletons.** "At least 1" and "the winner loses 1" make every meeting cost a point. Ten against five concentrated: loses 1. Ten against five singletons met in turn: loses 5. Ten singletons destroy a fleet of ten.
- **Delay does not scale.** One point buys 12 hours against a fleet of any size; two singletons hold any fleet off for 24 hours for 40 materials.
- **Dug in is worth at most one attacker point** (for odd guards of 3 or more) and two points on the doubling threshold. It is a thin expression of "a dug-in settlement is hard to take" (D13).
- **Luck is ±1 on one roll in three, only inside the factor-of-two band.** Outcomes are computable. That is defensible (Neptune's Pride, as I recall it, resolves combat deterministically with a defender's bonus, and its depth is in timing and diplomacy), but it moves all the depth into intelligence, and intelligence is the thinnest part of this design (MS-11).

Three ambiguities to settle before S4.2: *Delay* costs "1 point" in the catalogue and "half" in the fight rule; "a tie goes to the defender" does not say who defends when relief attacks a besieger; and the siege "runs while no guard stands in the way" while *Hold* says the guard "is lost if the settlement falls".

### MS-7. Several responses are dominated (MvpPlan 10; risk 3) — hypothesis, strongly indicated by the rules

- ***Sortie*** gives up +1 and 2 propellant for a result that winning dug in also gives. Never correct against a hostile contact.
- ***Stand to*** begins at act-by, two hours out, so it costs about 2% of a day's output. Nearly free, so always chosen.
- ***Shadow*** returns its identification after act-by, and one standing answer per region cannot condition on it.
- ***Stand*** at two to one or worse loses everything to inflict 1; *Delay* loses 1 and gains 12 hours.
- ***Buy them off***: 20 materials (one strength point) to save a settlement. Always right against raiders, which makes raiders a protection racket.

Situation 2 reduces to a lookup: relief possible, *Hold*; raiders, pay; otherwise scuttle.

### MS-8. There is no offence (D7 open list, D19, MvpPlan 9–11) — confirmed by omission

Step by step, an attacker must: (1) find a target and learn its guard and its relief: there is no scouting order, and settlement visibility and identification are open (4.1); (2) size the force: computable (MS-6); (3) choose the approach: the trade of MS-1, which no screen shows; (4) choose the arrival hour: free; (5) instruct the fleet: only the five defensive situations exist, with no "on arrival", no abort criterion, no threshold; (6) hold for 24–72 hours: empty; (7) collect: what plunder and capture take is open (7.1). Steps 1, 5 and 7 do not exist. D19 says AI empires use the same catalogue, so they cannot attack either; the MVP covers this with a hand-written raid plan.

In the MVP the player is a pure defender. A far expedition is not even affordable: the Home Squadron to the Pale at 1 g needs 6 × 16 = 96 propellant against a pool of 60, and 17 days against a 14-day playtest.

### MS-9. Stale orders execute blindly (MvpPlan 2.10) — confirmed by reading the rule

"An order sent later replaces what was done, from the moment it arrives." An *Evacuate and scuttle* sent on five-hour-old news will scuttle a settlement that was relieved in the meantime. The game's defining mechanic makes this the ordinary case, not the odd one.

### MS-10. The seat is a rare decision and, at present, a weightless one (D5, D6, D31, MvpPlan S3.7) — arithmetic confirmed; the judgement is a hypothesis

- The shortest move between regions (4.4 days) is longer than every siege clock the seat could travel to (72 hours at most). **A seat move can never be a reaction, only an anticipation.**
- What it buys under the act-by rule is small: for fast situations the share decided in person in the new theatre rises from 0–16% to 19–27%, and falls by as much at home. The solid gain is the loop on plain orders: 10 hours saved per order and confirmation at the Pale.
- In the MVP the court ship costs 4 propellant to Vesper and cannot be lost. A move to the Pale (17 days) cannot finish inside the playtest. The playtest can say nothing about "where should the ruler be?".
- **D6 as written is a faster-than-light jump.** If command passes at once, the ruler's point of view moves five light-hours in an instant, carrying what the player saw. D5 set exactly that aside "for good", and a ruler who wants to be home need only scuttle the court ship. If instead the gap is long, losing the seat is a lock-out, the least respectful penalty a few-visits-a-day game has.

It becomes a live decision only when there are operations to accompany (MS-8). "Does the ruler go with the fleet?" is a fine question. Today there is no fleet to go with.

### MS-11. Intelligence is too thin for the decisions asked of it (D27, 4.1 open, 4.2) — hypothesis; one confirmed inconsistency

A sighting gives presence and thrust level, not size or owner. One point burning hard is indistinguishable from twenty, so feints are free and every contact must get the same answer. The current mockup shows "3–5 contacts, confidence 45–65%", "+18% interdiction risk" and a "Contingency" tab; no rule in either document produces a count, a confidence or a contingency. And D16 says "a home sees only its near surroundings" while the Home array sees hard burns at 10 AU, twice the distance to the next neighbourhood.

## 4. Unvalidated assumptions

1. That an attacker burns at 1 g from the edge of sensor reach (S4.3).
2. That being awake during a siege means being able to do something about it.
3. That one unconditional answer per situation per region produces outcomes the player feels they wrote.
4. That forces stay whole. The rules reward dividing them (MS-6).
5. That attacking pays. The payoff is undefined, so either nobody attacks or veterans farm.
6. That raiders and AI empires can attack with a defensive catalogue (D19).
7. That a region's guard can reach its outpost in time. The plan gives no distances inside Vesper or the Pale.
8. That a strike on the ruler is "a real strategy" (D6) before anyone has said what it gains.

## 5. Unintended consequences

Already described above: tripwire garrisons and singleton fleets (MS-6), protection money (MS-7), a sensor that clears the warning flag without changing the risk (MS-2), and scuttling the court ship as a way to travel (MS-10). Beyond those:

- **The night attack survives.** It moves from "take the outpost" to "kill the guard and start the clock while the owner sleeps".
- **A harassment loop with no cost.** Moon hops are free (0.17 propellant rounds to 0), *Withdraw* escapes whole, and the clock resets. Besiege, withdraw when relief comes, return when it leaves. Nobody loses anything, and the side with more visits holds the initiative.
- **Free feints.** One ship burning at a settlement puts a region on *Stand to*.
- **Lurkers.** A dark fleet parked just outside coasting reach shows only the brief burn that stopped it. After that it is unseen for as long as it likes, 1.3 to 2.6 hours from its target, and no situation in the catalogue covers "contact lost nearby".
- **Alliances recruit by time zone**, because allied relief needs someone awake (EVE's lesson), while D16 prevents friends from starting inside each other's 0.12 AU relief radius.
- **Launch windows.** Oro's moons range from 400,000 to 900,000 km apart, so a neighbour's hop varies from 3.5 to 5.3 hours with the orbits. This one is a gift: danger that can be drawn on the timeline in advance.

## 6. Hypotheses H1–H9

**H2 — the defining mechanic arrives too late: partly confirmed.** A ship is 9,000 times slower than light over a moon hop, 495 times at 1 AU and 82 times at 36 AU, so news of a visible fleet is always far ahead of it; in war the delay acts only through the command loop. That loop is untouched at home (seconds), bites at 20–40 light-minutes (a 90-minute window shrinks to 50 or 10), and is total at 5 light-hours, which D7 and D11 place in weeks 6–8. The band in which a player must judge "will my order arrive in time?" is narrow and is crossed in one step from "no delay" to "all doctrine". The war a newcomer first meets is detection and timing under a 24-hour shield, which is not the distinctive game. What would settle it: a playtest from day 1. The MVP starts in month 3 and cannot.

**H3 — automation removes agency: partly confirmed, and confirmed for the far regions by construction.** At 5 light-hours every fast situation is doctrine; near home 64–81% are. The standing answers have dominant settings (MS-7), so doctrine is set once. As the empire grows, the share of war the player touches falls towards zero and nothing replaces it. Growth should unlock *operations*: which theatre gets the reserve, the propellant and the ruler, and under what instructions. What would settle it: in `Choices.csv`, the share decided in person, and how often a doctrine cell changes after the first week. Less than one change a week means doctrine is solved.

**H4 — frequent activity remains optimal: partly confirmed.** Not for settlements: the 24-hour floor holds in every time zone. Confirmed for guards, forces in space, fights within a factor of two (the Brask case, MS-3), relief of far outposts (14.0 against 5.5 hours of budget, MS-4), re-tasking a relief force between two sieges, and the harassment loop. The visible countdown "Doctrine will apply at 07:42" is itself an invitation to hover. What would settle it: at the debrief, for every doctrine-applied event, "would you have chosen differently in person?".

**H9, D11 against D12: partly confirmed.** D11's own example loses "three weeks of building" at 02:00 on a Tuesday; D12 allows about a week. On the MVP's numbers a 3-point guard alone is 60 materials, six days of Home's income, and Vesper Works is 43% of propellant output. D12 holds only if "a night" is read as eight hours and the 72 hours of watching that follow are not counted, which defeats its purpose. The measure is open (7.1); it needs deciding before raid and plunder values are tuned.

**H9, D13 against D10: not a contradiction in time; a tension in content.** A siege visit is short, so D10 holds. But a 72-hour siege is twelve visits with one unchanged line (H6), and D13's stated benefit, pulling allies and relief into the fight, exists only inside 0.12 to 1.1 AU.

**Further inconsistencies.** S4.3 against D27 (MS-2). D16 against the sensor table (MS-11). D6 against the alternative D5 set aside (MS-10). *Delay* in the catalogue against the fight rule (MS-6). D5 says 16 days to a war five light-hours away; five light-hours is 36 AU and 17.2 days, as MvpPlan 9 has it.

## 7. Scenario stress tests

### Scenario 4 — a fleet several light-hours away

An expedition of 8 besieges an enemy outpost five light-hours from the seat. (The MVP cannot stage this: MS-8.)

| Seat time | Event |
|---|---|
| Tue 14:00 | Fleet arrives, destroys a guard of 2, loses 1. Clock to Wed 14:00 |
| Tue 19:00 | Report arrives on the evening visit. Nothing to decide |
| Wed 01:00 | Enemy relief of 10 lights its drives four hours out. 10 against 7 is 1.43, under the "half again" trigger, so "Outnumbered" never fires |
| Wed 05:00 | Fight: fleet loses 5, relief loses 3. Two points fall back; the clock resets |
| Wed 07:00 | The player reads the 01:00 sighting. The battle was two hours ago; its result arrives at 10:00. An order sent now arrives at 12:05 |
| Wed 12:30 | Reads the result |

- **Knows:** everything, five hours late, in the right order.
- **Can decide:** only what happens after 12:05, written blind to the result.
- **Risks:** 8 points, 16 days of Home's materials income, on a threshold the player could not set.
- **Enjoyable:** 07:00, knowing the battle is over and not how it went, is the game's signature beat. Keep it.
- **Frustrating:** no lever existed. Thresholds are open (5.1); there is no abort criterion and no order for both branches.
- **Supported?** The delay arithmetic and earliest confirmation are planned (S3.3). Missions and contingencies are missing.
- **Change:** R3, R6.

### Scenario 5 — asleep during a co-ordinated attack

Two neighbours send 5 points each at Brask and Tuve at 22:45.

| Time | Event |
|---|---|
| 22:45 | Both launches seen at once. Player asleep |
| 01:16, 02:04 | Act-by: *Stand to* twice |
| 03:16, 04:04 | Clocks start. 04:16, 05:04: *Hold* |
| 07:00 | Wakes to two sieges, neither able to fall before tomorrow. Sends the squadron (8) to Brask |
| 09:35 | 8 against 5 is 1.6: the attacker's *Withdraw* fires. Brask's clock resets |
| 12:30 | Re-tasks the squadron to Tuve. 15:30: the second prong withdraws |
| 19:00 | Both relieved. Nobody lost a point; both attackers can return for free |

- **Knows:** on waking, both clocks; not the strengths.
- **Can decide:** the order of relief; scout first or commit.
- **Risks:** against prongs of 5, nothing. Against prongs of 9, half the squadron and both outposts (MS-3).
- **Enjoyable:** waking to a problem with a day to solve it is the night promise delivered.
- **Frustrating:** the 12:30 re-tasking is an appointment, and the result is a draw that can be replayed every night.
- **Supported?** The floor, yes. Order queues, standing relief and a cost for the besieger are missing.
- **Change:** R2, R4, R10.

### Scenario 10 — losing an important frontier region

Six points coast in on Pale Harbor: 53 minutes of warning for 5.5 days of coasting.

| Seat time | Event |
|---|---|
| Tue 01:07 | Brake lit. *Stand to* at once |
| Tue 02:00 | Guard of 2 destroyed for 1 point. Clock to Fri 02:00. A detachment leaves for Farpoint, which has no guard |
| Tue 07:00 | The player reads it. Relief is 17 days away |
| Wed, early | Farpoint falls |
| Until Thu 22:30 | Eleven visits of countdown in all |
| Fri 02:00 | Pale Harbor falls: 57% of propellant output, the guard, and weeks of building |

- **Knows:** all of it within five hours.
- **Can decide:** scuttle, pay if they are raiders, or hold for nothing; and how to live without the Pale.
- **Risks:** it was all risked the day the region was founded with a guard of 2.
- **Enjoyable:** the last transmission; the re-planning of an empire that is suddenly short of propellant is real strategy.
- **Frustrating:** the screen never marked Pale Harbor exposed; three days of watching; a loss several times D12's yardstick.
- **Supported?** The story of the loss, yes. A truthful warning beforehand, no.
- **Change:** R1, R5.

### Scenario 11 — losing the seat

The ruler rides with the fleet of scenario 4 and the court ship dies at Wed 05:00, five light-hours from Halla, the named successor.

- **If command passes at once (D6 as written):** the player commands from Halla at 05:00, knowing a battle whose light arrives at 10:00.
- **If the gap is the light-time:** Halla learns at 10:00 and command resumes then. A five-hour gap is invisible to a player who visits four times a day.
- **Knows afterwards:** home fresh, the frontier five hours old.
- **Can decide:** a new successor, and what to do with a war now five light-hours away.
- **Risks:** the court ship and escort. A shift of vantage is the natural penalty; a lock-out is not.
- **Enjoyable:** the succession dispatch; the empire seen from another chair.
- **Frustrating:** any gap long enough to matter to the attacker is a ban on playing.
- **Supported?** Decided in outline (D6); every detail open (4.3); removed from the MVP (D31), which is reasonable.
- **Change:** R8.

### Scenario 12 — intelligence after the opportunity has gone

The Vesper Works timeline of MS-5, read at Wed 07:00.

- **Knows:** contact 22:50, doctrine applied, guard lost 00:05, clock to Saturday; all 20 minutes old on arrival and eight hours old when read.
- **Can decide:** a late order, which arrives at 07:25 and replaces *Hold*; a doctrine change for next time.
- **Risks:** acting on a picture that has moved (MS-9).
- **Enjoyable:** the post-mortem, if it teaches something.
- **Frustrating:** it teaches nothing. The loss was a force ratio; none of the three answers would have saved the guard; the lesson "be twice as strong everywhere" is not a doctrine choice.
- **Supported?** The report format (observed, received, source) is right and planned.
- **Change:** R11, with R1 and R2.

## 8. Recommendations

**R1. Replace "exposed" with a response budget.** Show three figures for each settlement: shortest possible warning (dark approach), siege clock, and help time including the report leg. Reduce them to one line: "holds without you", "needs you within 11 h", or "cannot be relieved (help 17 days)". *Benefit:* D11's promise becomes true, and each holding shows its cost in the player's own attention. *Cost:* S; arithmetic the simulation already has. *Depends on:* S4.3. *Validate:* compute both definitions for the seven settlements. *Confidence:* high.

**R2. Let standing orders do what a present player can.** Add a regional behaviour, "the reserve goes to the threatened settlement", allow an order to carry waypoints, and make an order lapse and say so when the situation it answered is over. *Benefit:* removes most of the reward for hovering (MS-3, MS-4), the re-tasking appointment and blind stale orders. *Cost:* S–M. *Depends on:* S4.4, S4.6. *Validate:* replay the Brask case present and absent; the results should match. *Confidence:* high.

**R3. One condition per standing answer, and no more.** A force-ratio step (stand up to 1.5 or 2 to 1, or never) and "only if relief can arrive inside the clock". This is not scripting: one stepper per cell. *Benefit:* the outcome is authored, and scenario 4's fleet has a lever. *Cost:* M; it widens the doctrine screen. *Depends on:* S4.4, and R7 for a size to compare. *Validate:* `Choices.csv`, share of applied answers the owner would have changed. *Confidence:* medium.

**R4. Repair the fight rule before S4.2.** See section 9. *Benefit:* concentration and garrison size become real choices; the singleton, tripwire and free-delay exploits go. *Cost:* S. *Depends on:* nothing. *Validate:* experiment 1. *Confidence:* high that it needs repair; medium on which repair.

**R5. Sack, do not raze; and collapse a hopeless siege.** Raiders empty the stores and stop output for about a week; only an empire captures, and what is captured can be retaken. When nothing can arrive inside the clock, show one digest item with the three choices, not twelve countdowns. *Benefit:* D12 holds by construction; three days of watching become one decision. *Cost:* S. *Depends on:* S4.3. *Validate:* replay scenario 10 against D12. *Confidence:* medium-high.

**R6. Give war a plan: mission orders.** One object: objective, force, approach (showing the warning it will give), arrival time, and two or three contingencies drawn from the existing catalogue (abort if the guard exceeds N; if outnumbered, withdraw; afterwards, hold or return). For the MVP, give the raiders one base near Vesper that the player can find and attack. *Benefit:* the proactive loop of H1; depth that needs no presence; a reason for the seat to move; and the script an AI ruler needs (D19). *Cost:* M, the largest item here. *Depends on:* R3. *Validate:* does the owner plan the strike across several visits, and is the wait anticipation? *Confidence:* medium.

**R7. Size is visible when burning; identity is not.** Brightness is strength × thrust, and a track gives the thrust, so a burning force shows its size within a band while a coasting one shows nothing. *Benefit:* feints cost something, thresholds have an input, and stealth hides size as well as approach. *Cost:* S–M. *Depends on:* S3.1. *Validate:* the mockup's "3–5 contacts" becomes a number a rule produces. *Confidence:* medium.

**R8. Succession takes at least the light-time to the successor.** Scuttling the court ship is abdication under the same rule. Decide it now, because S3.7 builds the moving seat. *Benefit:* no jump faster than light, and no lock-out longer than the physics demands. *Cost:* S. *Depends on:* S3.7. *Validate:* check on paper that no order can leave the new seat before light from the old one arrives. *Confidence:* high.

**R9. Write the raid plan (S6.1) around the worst cases.** A dark approach timed for 22:40, a feint, an overmatched siege of Vesper Works, and a fight within a factor of two near home; which of them, where and when stays the design partner's secret. Log each situation's window and whether it was decided in person. *Benefit:* the playtest measures the real worst cases, not the kind ones. *Cost:* S. *Depends on:* S5.4, S6.1. *Validate:* experiment 4. *Confidence:* high.

**R10. Give the besieger a cost.** Do not round a moon hop to zero propellant, and charge a force on station per day. *Benefit:* ends the free harassment loop and prepares the logistics siege of section 9. *Cost:* S. *Depends on:* the propellant rounding in MvpPlan 2.3. *Validate:* replay scenario 5. *Confidence:* medium.

**R11. Put the road not taken in the report.** When doctrine has applied, state what each other answer would have produced. *Benefit:* a loss read hours late becomes a lesson, and "the game did this to me" becomes "I chose this". *Cost:* S; fights are close to deterministic, so the server can compute it. *Depends on:* S4.2, S4.4. *Validate:* debrief question 2. *Confidence:* medium-high.

## 9. Alternative solutions

**Problem A: presence pays (MS-3, MS-4).**

| Option | For | Against |
|---|---|---|
| 1. Doctrine as capable as presence (R2, R3) | Removes the edge without removing the player; keeps D7 | More doctrine to set; more automation, so H3 worsens unless R6 comes with it |
| 2. Slow battles: an engagement in space lasts 12–24 hours, as a siege does | One rule; every fight includes both sides' waking hours | More clocks to watch; may create appointments at their expiry |
| 3. Windows chosen by the defender (set aside in 7.2) | Strongest protection | Artificial; I see no new reason to reopen it |

I would choose option 1 together with R6, and hold option 2 in reserve if the playtest shows guards dying overnight is what hurts.

**Problem B: the siege is a countdown (MS-5).**

| Option | For | Against |
|---|---|---|
| 1. Collapse and sack (R5) | Cheap; fixes D12 and the empty visits | The siege still holds no decisions |
| 2. Stores against endurance: a settlement's stock sets its clock (never under 24 hours); a besieger consumes supply each day and stays only as long as it brought or is convoyed | Preparation becomes the defender's agency; distance defends; the besieger's supply line can be raided from anywhere, so a defender with nothing in range still has a lever; uses D21 and D22 as they stand | M; needs a supply figure per force and an economy that is still open |
| 3. Leave it, and rely on allies (D15) | No work | Fails a lone player among AI empires (D18) |

I would choose option 1 now and option 2 as the direction, tested on paper first.

**Problem C: the fight rule (MS-6).**

| Option | For | Against |
|---|---|---|
| 1. Integer patch: forces in one place fight as one; at two to one the winner loses half the loser's strength rounded down, with no minimum; *Delay* needs a third of the enemy's strength | Three sentences; removes singletons, tripwires and free delay | A step remains at two to one |
| 2. Proportional: each side loses the other's strength times the other's share of the total, held in hundredths | Smooth; ten against one loses 0.09; splitting is always worse for the splitter | Fractions on the screen |

I would choose option 1 for the MVP and option 2 if the playtest shows the step.

## 10. Validation experiments

1. **Enumerate before building (an hour).** Run the fight and siege rules over all strengths from 1 to 12 with a best-response search. I have done the fights; the dominant policy is in MS-6. If the repaired rule still has one, change it again before S4.2. *Would change my mind:* no policy that wins from every disposition.
2. **The attacker's desk (one evening, on paper).** One person plays only the attacker against the Ruler's Desk scenario with the public rules. Can the outcome of every strike be written down before launch? *Would change my mind:* two or more cases in which the attacker is truly unsure.
3. **Two doctrine bots, headless (a day, after S4.2).** Attacker policies against defender dispositions; also the seed of the AI ruler.
4. **Presence audit in the MVP (free with R9).** For every doctrine-applied event: the window, and "would you have chosen or ordered differently?". *Would change my mind:* under 10% yes, in which case the act-by rule is good enough as it stands.
5. **Both exposure definitions for the seven settlements (minutes).** Done here: one flagged, against four that cannot be relieved from outside their region.
6. **A seat worth moving.** A planned operation at Vesper lasting six days or more (R6), with a count of decisions that existed only because the seat was there. *Would change my mind:* the owner never wants to go.

## 11. Scorecard

| Dimension | Score | Rationale | Confidence |
|---|---|---|---|
| Warfare | 2 | A sound floor and a fine stealth law, but a defender-only design, a foregone siege, a solvable fight rule and no offence. | High |
| Strategic depth | 2 | Depth today lives in disposition and one hidden-strength gamble; the rest is lookup. The materials for more (MS-1's curve, the relief radius) are present. | Medium |
| Player agency | 2 | The far player decides nothing in war, the near player a fifth to a third, and the answers available are mostly dominated. | Medium |
| Respect for player time | 3 | Settlements are truly safe overnight and Withdraw protects fleets; guards, close fights and far relief still reward hovering, and sieges produce empty visits. | Medium |
| Multiplayer fairness | 2 | Fair across time zones for settlements. Undefined where it matters: what attack pays, what veterans can do with a dark approach, and time-zone coverage in alliances. | Low to medium |
| MVP effectiveness (from this seat) | 2 | It tests defence by doctrine against a script. It cannot test offence, the seat, or the presence advantage unless the raid plan is written for it. | Medium |
| Originality | 4 | Stealth as a time price and command under light delay are distinctive and coherent. | Medium |

## 12. Disagreements I expect

- **"The stealth result is only tuning; raise the coasting reach."** The strongest form: every sensor figure is a playtest value. My answer is the law itself: a sleep-length warning needs a coasting reach of 4.6 million km, which abolishes hiding inside a neighbourhood. The number can move; the trade cannot be tuned away.
- **"Thresholds and mission orders are scope and interface the project cannot afford."** The strongest form: three buttons are what a tablet shows well, each stepper is a balance surface, and every added system delays the answer to risk 1. It is a fair objection. My answer is that R1, R2, R4, R5, R8, R9 and R11 are small, and that without R6 the MVP tests only half of command.
- **"Foregone sieges are fine; allies are the answer."** The strongest form: D15 makes the local ally the cure by design. That fails at D18's floor of one human, and inside the 0.12 AU radius D16 will not let friends share.
- **"Deterministic combat is correct for a game of reports."** I largely agree. My objection is to the two exploits and to the missing intelligence that deterministic combat depends on, not to the absence of dice.
- **"Presence should pay a little; a game that plays the same whether or not you look is not a game."** The strongest form of H3. I agree that the player must matter. I want that to be through the plan written on a visit, not through the minute at which the visit happens.
