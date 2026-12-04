# Vector:Zero design review — Adversarial Game Designer

Reviewer: Agent 09 — Adversarial Game Designer. Reviewed commit abe29a5 (main). Phase 1 independent review, written without sight of any other specialist's findings.

This review reads the rules for what they reward, not for what they intend. Figures from `MvpPlan.md` are playtest values; I attack their shape, not their size, because they are the only fight, siege and catalogue rules the project has and stage 4 is about to build them. Every figure was recomputed with a script kept outside the repository. There is no playtest evidence, so "confirmed" means "follows from the documents by arithmetic or logic", never "observed".

## 1. Verdict in brief

The design's best defences are the ones physics gives it: nothing teleports, the client is never sent the truth, and surprise costs weeks. Its worst exposures are in the rules added on top. The 24-hour siege protects walls and nothing else: under the published fight rule a coordinated attacker destroys a home squadron in one night for the loss of one point and starts every clock in two regions before the owner wakes. Doctrine as written, one fixed answer per situation per region from a public list, is a hand played face up: one free probe reads it, and the light delay guarantees how long it cannot change. Threat is free and response is paid for, so harassment is the cheapest strong move in the game. "Home endures" keeps a victim in the universe, which from the attacker's seat means a farm that can never run away, and it protects the winners' cores as firmly as the losers'. D16 does not hold: arrival in cohorts lets timing choose the placement, and freed places are refilled. Almost none of this needs a new system; it needs the catalogue, the siege and the fight rule reshaped before stage 4 hardens them, and one adversarial raid plan in the MVP.

## 2. Strongest aspects

These survive attack and should be protected.

- **The client is never sent the truth (D5; GameDesign 10; MvpPlan 2.5).** There is no map hack to write. One developer gets the genre's most valuable anti-cheat property from architecture, and a build check enforces it.
- **Travel time limits force projection (D1, D2).** It is 6.3 days between neighbourhoods at 1 g and 17 to the Pale. A large alliance cannot be everywhere, so a regional coalition can hold local superiority. EVE Online had to legislate this years in (jump fatigue, as I recall); here it is free.
- **Surprise has a price that grows with distance (D27).** One hour's warning means coasting at about 40 km/s: three weeks over 0.5 AU, as the document says, and about 200 days over the 4.8 AU between neighbourhoods. Strategic surprise between neighbourhoods is close to impossible.
- **"Withdraw: escapes whole" is automated fleet-saving.** OGame players send fleets away before bed by hand; here a standing answer does it. Recommendation 1 extends the idea.
- **D15 refuses an unenforceable rule, D13 removes "gone by morning" for settlements, and low burn (D22) is a floor under any embargo.**

## 3. Significant weaknesses

### 3.1 The register, ranked by damage × likelihood

"Status" says whether the documents answer the exploit, leave it open, or enable it.

| Rank | ID | Exploit | Likelihood | Damage | Status |
|---|---|---|---|---|---|
| 1 | AD-1 | The garrison destroyed in one night, every clock started at once | high | high | enabled (D13, MvpPlan 10) |
| 2 | AD-2 | Probe the doctrine, then counter it inside a window the delay guarantees | high | high | enabled (D7, MvpPlan 2.10) |
| 3 | AD-3 | Free threat: stand-to, sortie and convoy taxes; digest flooding | very high | medium, without end | enabled (MvpPlan 2.3, 10) |
| 4 | AD-4 | New neighbourhoods become veterans' colonies | medium to high | high | claimed answered (D17) |
| 5 | AD-5 | A besieged home as permanent tribute; blockade starves it | medium | high | open (7.1, 7.2, 6.1) |
| 6 | AD-6 | Second accounts: placed by timing, re-rolled, fed, sacrificed, squatting | high | medium to high | claimed answered (D16) |
| 7 | AD-7 | Constant checking, shared accounts and bots win the near-home game | certain | medium | partly answered (D13) |
| 8 | AD-8 | A propellant monopoly that seals itself | medium | high | open (6.1) |
| 9 | AD-9 | The alliance intelligence net | certain | medium | accepted (D15) |
| 10 | AD-10 | AI and dormant empires as loot | high | medium | enabled (D19, D20, D26) |
| 11 | AD-11 | The fight rule: a cliff at double, and singletons | high | medium | enabled (MvpPlan 10) |
| 12 | AD-12 | Honours gamed, traded and fed | high | low while honours grant nothing | flagged (D25) |

### 3.2 The findings

**AD-1 — The 24 hours protect walls, not fleets (GameDesign 7.2, D13; MvpPlan 10). Confirmed problem.**
Steps: (1) learn the guard's strength; (2) bring double the guard plus its dug-in point: 18 against Halla's squadron and escort, 8 against Vesper, 6 against the Pale; (3) arrive after the victim's last visit; (4) the fight resolves on arrival: a guard that stands is destroyed and the attacker loses one point, and a guard that withdraws (the governor's default) leaves the door open; (5) either way no guard is in the way, and every settlement of the region starts its clock. A guard therefore fights only an attacker who miscounted. For a ruler who trusted nine dug-in points at Home, that is 8 points in one night: 160 materials, 16 days of Home's output and 24 yard-days, against a yardstick of one week (D12). Relief has to start close:

| Clock | A 1 g relief force must start within |
|---|---|
| 24 h | 0.12 AU (1.0 light-minute) |
| 24 h, owner asleep for the first 8 | 0.05 AU |
| 72 h | 1.1 AU |
| 7 days | 6.0 AU |

An outpost can be relieved only from inside its own neighbourhood, and Vesper Works (72 hours) never from Home (4.4 days). D13's example says "the night cost nothing that being awake would have prevented"; the rule beside it says ships can still be lost quickly. Scenario 5 shows which is true. *Mitigation:* recommendations 1 and 2. *Its disadvantages:* defenders turtle in port, quick naval decisions at a settlement disappear, and wars that already end "in exhaustion" (D11) stall further.

**AD-2 — Doctrine is a hand played face up (GameDesign 5.1, D7; MvpPlan 2.10, 10). Confirmed in mechanism; size is a hypothesis.**
Steps: (1) fly one point at a settlement, which inside a neighbourhood costs no propellant (AD-3); (2) read the answer from what is visible: freighters dock (Stand to), one ship comes out (Shadow), the guard comes out (Sortie); (3) the answer holds for every settlement of that region; (4) a doctrine change is an order, so after a probe at the Pale the answer cannot change for 10 hours (MvpPlan S3.3). Strike inside that window. The physics that hides the frontier from its owner tells the attacker how long a probed answer stays good.

| Standing answer | Counter |
|---|---|
| Stand to | Repeat, for a quarter of output at no cost |
| Shadow | Bait with a visible ship, kill the picket with a dark one: 20 materials and 3 days each time |
| Sortie | Draw the guard out (no dug-in point, 2 propellant); a second force starts the clock at the empty settlement |
| Hold | Bring double |
| Evacuate and scuttle | Show one point at each outpost; the region destroys itself |
| Go dark | A coasting convoy flies a straight line (D28), so its position is exactly `p + v·age`; "found only by bad luck" is false for anyone who saw the drive go out |
| Buy them off | Pays raiders only, today. If it ever paid a player, 20 materials a visit at no propellant would be an income; it must never pay a human |

D7 leaves scope and thresholds open. *Mitigation:* recommendation 3. *Disadvantages:* fifteen cells become forty-five on a touch screen, the complexity D7 wanted to avoid.

**AD-3 — Threat is free and response is paid for (MvpPlan 2.3, 10). Confirmed problem.**
The propellant formula rounds every hop between Oro's moons to zero. So one point flies at a neighbour's mine every few hours, and: Stand to costs a quarter of output "while it lasts" (2.5 materials a day at Home, a point of strength every 8 days); Sortie burns 2 propellant per bait, so 30 baits empty Home's 60; and one picket near the Vesper lane raises "convoy threatened" on every run, where Press on turns Home's supply of 4.29 a day into 3.57 against a use of 4, Go dark doubles the remaining time and Turn back delivers nothing. Each contact is also a digest entry, so twenty cheap contacts bury the real one inside a visit meant to last 5 to 10 minutes (D10). A second account does this for ever with nothing at stake. The mockup shows "3–5 contacts" where D27 says a sighting shows only presence and burn; which is true decides how cheap a decoy is. *Mitigation:* recommendation 4. *Disadvantages:* one more upkeep rule; damping repeated alarms invites "lull, then strike", which is honest deception; a cheaper Stand to becomes the obvious answer (risk 3).

**AD-4 — New neighbourhoods become colonies (GameDesign 7.4, D17). Hypothesis, strongly supported; scenario 7 has the clock.**
None of D17's three protections binds from the attacker's seat. *Cannot remove the newcomer:* we want a tenant, not a corpse. *Nothing in under 24 hours:* we stay a month, and no outside relief arrives in under six days. *Rule from 40 minutes away:* D9's example treats a 20-minute region as one "an order can still reach", and D5 lets the ruler ride the flagship. The crossing costs a 20-point fleet 60 to 120 propellant. *Mitigation:* recommendations 6 and 8. *Disadvantages:* newcomers sit further from the rest of the MMO, and lossy conquest cheapens honest conquest too.

**AD-5 — A besieged home pays tribute for ever (GameDesign 7.1, 7.2, D11; MvpPlan 9, 10). Confirmed arithmetic, on rules that are open.**
"After 7 days of siege it is plundered and loses half the Home pool" does not say what happens on day 14. If the besieger stays, the takes run 95, 82, 76 … and settle at 70 materials a week, the whole income. The victim's counter is to spend before the clock; the reply is to take Tuve, the yard, in 72 hours. Blockade is worse: Home uses 4 propellant a day and makes none, and the trader charges 12 materials for those 4 against 10 produced, and calls at Vesper. Cut off, Home runs dry on day 15, or day 25 on rations. "Can always rebuild" (D11) is not secured by the numbers. A dormant empire (D26, weeks 4 to 26) is the ideal victim. One more door: D21 gives a region one pool, so unless plunder is defined a 24-hour outpost may be a cheaper way into the Home pool than 7 days at Halla. *Mitigation:* recommendation 5. *Disadvantages:* a beaten enemy always comes back, so wars become attrition; an escalating clock is an artificial rule.

**AD-6 — Second accounts are not made weak by design (GameDesign 7.3, D16, against D17, D18, D20, D26). Confirmed problem.**
Both legs of D16 fail.

1. *Placement.* Newcomers "arrive in groups", so registering together is choosing the same neighbourhood. Five allies with fifteen accounts own most of twenty places.
2. *Re-rolling by exhaustion.* D18's example, D20 and D26 all refill freed places. To sit beside a rival, conquer an AI home on the next moon, then register until an account lands there; every miss fills a wrong place for six months and so improves the next try.
3. *"A home sees only its near surroundings."* MvpPlan 9 gives the Home array 10 AU for a hard burn, twice the gap between neighbourhoods, and D27 says larger sensors see farther. The alt pays for its own sensors.

The account then serves as a sensor post that cannot be removed, a feeder (by trade, or by letting the main account capture its outposts), a harasser with nothing to lose, or a squatter: twenty abandoned accounts fill an opening neighbourhood for six months. The mirror case is absent from the document: several people on one account across time zones (Travian's sitters, as I recall), which defeats the night protection for whoever does it. *Mitigation:* recommendations 6, 7 and 9. *Disadvantages:* old neighbourhoods thin out; a fast lapse punishes the person who tried once and returned a month later.

**AD-7 — The near-home game is real time, and presence wins it (GameDesign 2.2, D10, D23; MvpPlan 2.10). Confirmed in mechanism.**
Inside a neighbourhood delays are seconds, hops take 3.5 hours and cost nothing, and act-by windows are one to two hours. The chance that a visit falls inside a decision window:

| Window | Four visits a day | Every 30 minutes while awake | Bot |
|---|---|---|---|
| 1 hour, random time | 17% | 71% | 100% |
| 2 hours, random time | 34% | 75% | 100% |
| attacker picks the hour | 0% | 0% at night | 100% |

The four visits are those of the removed paper playtest (07:00, 12:30, 19:00, 22:30). Presence buys a live answer nobody has probed, a fleet moved out of the way for nothing, reach in a relief (starting 8 hours late leaves 44% of the radius) and, for an attacker, live command from the flagship against a defender on doctrine. D23's builds "in minutes", with no queue mentioned, make the first week a checking race for the best bodies. A bot is the scripting D7 set aside, kept for those who cheat. Presence buys nothing in a region hours away; that part of the promise holds. *Mitigation:* recommendations 1, 3 and 12. *Disadvantage:* the more doctrine does, the less an honest player does near home (H3).

**AD-8 — A propellant monopoly seals itself (GameDesign 6.1, D22). Hypothesis; scenario 9.**
A rationed force "may only burn low", and at 0.1 g the 24-hour relief radius falls from 0.12 AU to 0.012 AU: the resource needed to break the monopoly is the one monopolised. The only price ceiling is the AI trader's 3 for 1, and D20 lets a cartel conquer an AI home for good. *Mitigation:* a home trickle (recommendation 5), a cost curve that makes low burn nearly free, and traders that belong to the environment and cannot be conquered. *Disadvantages:* a floor weakens D22's reason to expand outward, and such a trader partly reopens "environment only" (7.5).

**AD-9 — The delay binds only the friendless (GameDesign 7.3, D15). Confirmed in mechanism; whether it is a problem is a judgement.**
One member per neighbourhood, each array seeing hard burns at 10 AU, pasted into a chat channel in seconds, is a live picture of every fast fleet in the system. Track continuity identifies owners (a contact that left moon X is X's), which defeats "not whose it is" (D27) and the unidentified attacker (open, 7.1). At the Pale our local member watches the victim's region live while its owner sees it five hours late, and the alliance's shared map out-performs the map of beliefs. For organised players the delay is on command, not on knowledge; GameDesign 1 holds in full only for the unallied and for a lone human among AI empires (D18). *Mitigation:* none is proportionate. Build no fairness mechanism on the age of information (stale prices as a trading game fall to the same chat channel), and make the cohort a ready-made alliance. *Disadvantage:* a narrower concept than the first design goal states.

**AD-10 — AI and dormant empires are loot (GameDesign 7.5, 7.7, D19, D20, D26). Hypothesis.**
An AI ruler is a preset temperament choosing from the public catalogue: probed once, solved for good. Each guarded AI settlement costs one point and 24 to 72 hours. If capture keeps what was built (open, 7.5), the first human in a cohort to build a stack takes a settlement a day and is the local hegemon within weeks; "fastest rise" goes to the fastest farmer. D26 serves a developed dormant empire to its strongest neighbour, and marks it from week 4; OGame's inactive marker made farming the inactive routine, as I recall. *Mitigation:* lossy capture (recommendation 6), no public dormant mark (7). *Disadvantage:* the "first conquest" milestone pays less.

**AD-11 — The fight rule has a cliff and a hole (MvpPlan 10). Confirmed arithmetic; a playtest value.**
At double strength the winner loses one point whatever the loser's size. So the stronger side never fights below double: a stack of 14 clears Home's squadron (7 with its bonus), Vesper (4) and the Pale (3), eleven points for three. And the weaker side never fights as one body: seven single points take seven off that stack, where one force of seven takes one. Stand against Withdraw is then a sum, so MVP question 1 ("which decisions were obvious?") will report on the rule, not on doctrine. Neptune's Pride teaches the lesson: public, deterministic combat is arithmetic done beforehand. *Mitigation:* recommendation 10. *Disadvantage:* a proportional rule is harder to read at a glance.

**AD-12 — Honours will be gamed (GameDesign 7.6, D25). Hypothesis; D25 flags it.**
*Farthest reach:* one point on a low burn outward for the whole age. *Richest trade:* two accounts pass one cargo back and forth. *Greatest explorer:* allies stand aside by agreement. *Fastest rise:* a fresh account fed by its alliance wins every age, so the honour meant for newcomers is the easiest for veterans to take. The damage is small while honours grant nothing. *Mitigation:* recommendation 9. *Disadvantage:* an honour that grants nothing motivates less.

### 3.3 Mitigations that would cost more than the exploit

- **Policing second accounts** by address, device or identity: impossible for one developer, and beaten by a phone hotspot.
- **Limits on repeated attacks enforced by people**, as OGame's bashing and pushing rules are (as I recall). There is nobody to enforce them.
- **Detecting wash trades**, **a cleverer AI ruler** that resists farming (D18 warns where that leads), and **hardening the client against bots**. Make honours not worth cheating for, capture lossy, and rely on the server-side boundary.

### 3.4 "Exploits" the design should embrace

- **Friends registering together.** D17 wants neighbours who talk.
- **Probing a doctrine.** It is reconnaissance, the game's best verb, once the defender's answer is a function and not a constant.
- **Feints and decoys**, provided a feint costs its author something, and **the ruler on the flagship**, provided a travelling seat is truly at risk (open, 4.3).
- **Dark, coasting stockpiles and fleets sent away for the night:** cheap, slow and discoverable, a fair trade.
- **Convoy raiding.** One convoy is about a week of one plant, which is D12's own yardstick.
- **A propellant cartel that sells**, and **a coalition ganging up on a hegemon**.

## 4. Unvalidated assumptions

1. That one fixed answer per region is a strategy and not a tell (D7).
2. That 24 hours contain useful waking hours. They do only if help is within 0.05 to 0.12 AU.
3. That six days of flight protect a newcomer from a two-year-old empire (D17).
4. That start placement is random, when cohort arrival makes it a matter of timing (D16).
5. That the frontier is "what the player chose to extend" (D11): Brask and Tuve are seconds from home and fall in 24 and 72 hours.
6. That accounts map to people one to one, in either direction.
7. That a raid plan written by a collaborator will find what an opponent would (MvpPlan 11).

## 5. Unintended consequences

- **The best aggressor is a nomad.** Home cannot fall, so the ruler rides the flagship, the Home pool is kept empty and wealth is held as fleet strength, which plunder cannot touch.
- **The siege guarantee can be waived by the defender's own doctrine.** In D11's example the outpost is gone at 02:00, the minute unknown ships are seen; D13's 24 hours never ran.
- **Every clock in D14 is a whole number of days,** so a siege that opens at 02:40 also ends at 02:40: the attacker picks the hour of the fall as well as of the arrival. A clock of 36 or 60 hours puts one of the two in the defender's day.
- **If a home may move (open, 7.1), it is a forward base nobody can take.** A veteran relocates beside a young neighbourhood and stages from it for ever; EVE's unconquerable stations kept whole regions contested in this way, as I recall. An ally's home does the same job honestly. Home should stay where it was founded.
- **A dormant mark is a target mark,** and an abandoned trial account squats a place for six months.
- **The cheapest lasting pressure is presence, not attack:** one ship that never fights (AD-3).

## 6. Hypotheses

**H4 — Frequent activity remains optimal. Verdict: confirmed in mechanism; the size is unmeasured.**
Near home the game is live (AD-7). A player visiting four times a day answers 17 to 34% of near-home decisions in person, and none when the attacker picks the hour; a bot answers all. Overnight play is not *required* to keep settlements, and the far regime is fully protected. It is still *rewarded*: it saves fleets (AD-1), keeps the live answer unprobed (AD-2) and wins the first week's land race. What would settle it: experiment E2. If the difference in loss between visiting patterns is under a tenth of a week's output, I am wrong.

**H5 — Persistence creates permanent winners. Verdict: partly confirmed.**
No decided rule makes holdings cost more as they grow; D9 deliberately removes the delay's brake by requiring a governor "at least as effective as managing by hand"; D11 protects a dominant alliance's homes as it protects a newcomer's; AD-4, AD-8 and AD-10 compound, and nothing resets. Against that, travel time prevents instant concentration and the frontier that holds most veteran wealth can be captured. The economy is too open to call it. What would settle it: a decision on what capture yields and whether distance costs output, then the toy model E5.

**H9, D11 against D12. Verdict: confirmed.**

1. D11's own example loses "three weeks of building" in one night; D12 allows one week.
2. Clocks are per settlement and run in parallel, so every 24-hour outpost in reach of a coalition falls on the same night. A tuning target cannot bound a sum whose number of terms the attacker chooses.
3. A region set to evacuate destroys itself for an attacker who shows one point at each outpost (AD-2).
4. Capture is permanent in a universe that never resets: a body the enemy holds is not progress that can be rebuilt.

The yardstick can be kept only by structure (recommendations 1, 2 and 5) and a definition of "progress" (open question 5).

**Further contradictions the owner has not listed.**

| Pair | The contradiction |
|---|---|
| D17 against D18, D20, D26 | Newcomers start level in a fresh neighbourhood; yet a second human "takes a free place" beside a four-month-old empire, and freed places are refilled. |
| D16 against MvpPlan 9, D27 | A home "sees only its near surroundings"; the Home array sees a hard burn at 10 AU. |
| D11 against MvpPlan 9 | A player "can always rebuild"; Home makes no propellant and cannot afford the trader. |
| D13's rule against its example | Ships "can still be lost quickly"; "the night cost nothing". |
| D25 against itself | A ranking was set aside because a newcomer can never top it; "farthest reach" and "fastest rise" go to veterans and the accounts they feed. |

**On H7, briefly.** Scripted raiders "do only what the raid plan says", so the MVP finds no exploit unless the plan is written to look for one (recommendation 11).

## 7. Scenario stress tests

### 7.1 Scenario 5 — asleep during a coordinated attack (I play the attackers)

The victim is the Ruler's Desk empire of MvpPlan 9. We are allies in voice chat. A lives on another moon of Oro, 400,000 km from Halla. B left a staging point 0.5 AU from Vesper three weeks ago and has coasted since (D27's example). The week before, A flew single points at Brask at different hours, read "Stand to" off the docking freighters, and learned from the live answers when the victim is at the screen. The victim has set the guards to hold and stand, trusting the dug-in point; under the governor's default they would withdraw, which saves the ships and nothing else.

| Time (victim's clock) | What happens |
|---|---|
| Mon 22:40 | The victim's last visit ends. |
| 23:10 | A lights 18 points. The Home array sees it at once; the digest offers "unknown contact" until act-by at 00:45. Nobody is there. |
| Tue 00:45 | Stand to applies: freighters dock, the squadron stays in. |
| 01:40 | B's 8 points light up to brake, one hour from Vesper Works. Act-by is "at once". |
| 02:40–02:45 | Both arrive. Home Squadron and E-1 (8, counted as 9) meet 18; Vesper Guard (3, counted as 4) meets 8. Both are destroyed for one point each. Five clocks start. |
| 07:00 | The victim wakes to eleven points lost and five sieges. Left: the court ship, and the Pale Guard 17 days away. |
| Wed 02:45 | Brask and Vesper Cut fall. |
| Fri 02:45 | Tuve (the yard) and Vesper Works (the propellant plant) fall. |
| Next Tue 02:45 | Halla loses half the Home pool. With no convoys, its propellant runs dry within the following week. |

- **Knows:** everything, promptly and truthfully. Information is not the problem.
- **Can decide:** from 07:00, to scuttle and deny us plunder, and to call friends. "Buy them off" does not work on an empire. Nothing else changes an outcome.
- **Risks:** two of three regions and all eleven points near home, from one night.
- **Enjoyable:** for us, a month of planning that pays off to the minute. For the victim, last transmissions that tell an honest story.
- **Frustrating:** awake at 23:10 the victim could have moved the squadron away for nothing and saved 8 points. With "Withdraw" standing the night costs no ships, and then the day changes nothing either: the promise is kept by making the defender's presence irrelevant, not unnecessary.
- **Supported?** Decided: the clocks. Open: what a siege does, relief, plunder (7.2). Missing: protection for a docked force, and any limit on parallel sieges.
- **Change:** recommendations 1, 2, 3 and 10.

### 7.2 Scenario 7 — a newcomer in a two-year-old universe (I play the veterans)

| Day | What happens |
|---|---|
| 0 | A neighbourhood opens 40 light-minutes (4.8 AU) from ours. The newcomer founds an outpost at 19:00. Three of us register the same afternoon, land in the same cohort (AD-6) and report every position by chat. |
| 0–7 | The newcomer has D23's good first week: a mine, a survey, a settlement ship. |
| 8 | Our 20 points leave at 1 g: 6.3 days, 6 propellant a point, 120 in all, about three weeks of one Vesper-class plant. |
| 12 | A starter sensor (hard burn at 1 AU) shows us braking, two days out. The warning is generous and useless: the cohort's guards are 0 to 2. |
| 14 | We arrive. An outpost costs us 24 hours, and one point if it has a guard. In three groups we take three a day. |
| 14–28 | The ice and every outpost worth a point are ours. A governor rules them from 40 minutes away, or one of us moves the seat there. |
| after | Any outpost a newcomer founds is exposed the day it is built. We take it in 24 hours. |

- **Knows:** a bright contact two days out, not whose; then the last transmissions.
- **Can decide:** hold, evacuate, or band together with nineteen equally weak neighbours.
- **Risks:** everything but home, permanently.
- **Enjoyable:** the first week, genuinely. "Fast near, slow far" works.
- **Frustrating:** a ceiling that never lifts. Home endures, so the newcomer cannot even be knocked out and start elsewhere; D26 offers a fresh place only after six months away.
- **Supported?** D17 claims so; AD-4 shows why not. Missing: any reason for us not to do this, any cost of holding far from the seat, and a restart on request.
- **Change:** recommendations 6, 7 and 8, and a voluntary restart.

### 7.3 Scenario 9 — an alliance monopolising propellant (I play the alliance)

Twelve of us across three neighbourhoods.

1. **Month 1.** We survey and claim every icy body in reach. A rival outpost on ice is a 24-hour siege and one point.
2. **Month 2.** Our arrays and the chat channel see every hard burn within 10 AU. A picket near a non-member's lane raises "convoy threatened" on every run, and all three answers cost its owner (AD-3).
3. **Month 3.** The Lantern Line still sells at 3 for 1, which caps our price. We besiege its home; under D20 it falls for good.
4. **After.** Outsiders ration and "may only burn low": Home to Vesper takes 14 days in place of 4.4, and their relief radius falls to a tenth. Without what we sell they can neither defend what they have nor take ice from us.

- **Knows:** our price, and that we are everywhere.
- **Can decide:** pay, go slow and dark, or join a rival coalition.
- **Risks:** tempo first, then every outpost that needs relief.
- **Enjoyable:** a cartel that sells is good politics: smuggling, undercutting and defection are stories.
- **Frustrating:** a cartel that refuses to sell ends the game for everyone outside it.
- **Supported?** D22 makes propellant strategic and stops; sources, the cost curve and what a hostile fleet does to a flow are open (6.1).
- **Change:** a home trickle and a near-free low burn (recommendation 5), a trader that cannot be conquered, ice in every neighbourhood, and a cost for holding far bodies (6).

## 8. Recommendations

Cost is for one developer: S is days, M is weeks.

| # | Change | Player benefit | Cost | Depends on | Validate by | Confidence |
|---|---|---|---|---|---|---|
| 1 | **Put the garrison inside the siege.** A force docked at its own settlement cannot be destroyed before that settlement's clock runs out; it wears down with the clock and may leave at any time. Ships in space stay at risk. | The night cannot cost a fleet, and waking hours hold a real choice: sally, slip away or wait. | S | Open question 6 | E2 | High |
| 2 | **Siege progress is paid for in strength.** A clock runs at full speed only while the besieger holds a set multiple of the settlement's size there. | One stack cannot start every clock at once; D12 becomes tunable. | S–M | 1, 10 | E2 | Medium |
| 3 | **Doctrine in three bands.** One answer each for a weaker, a comparable and a doubled contact; answers that keep the guard in look alike from outside. | A probe reveals a sample, not the policy; doctrine closes on the live player and the bot. | M | Open question 3 | E1, E3 | Medium to high |
| 4 | **Make threat cost something.** No rounding of propellant to zero; Stand to costs only the threatened settlement; a source that cries wolf repeatedly stops raising it, and the digest groups its contacts. | Harassment and digest flooding stop being free. | S | — | E1 | High |
| 5 | **A home that can rebuild.** Home has its own yard, mine and a propellant trickle enough for low burn; a reserve of about a week's output that plunder cannot touch (Travian's cranny, as I recall); plunder is cargo the besieger must haul; each repeat needs twice the clock. | D11's promise becomes true; farming the poor stops paying. | S–M | Open questions 5, 6, 11 | Spreadsheet | High for the floor |
| 6 | **Conquest is lossy, and distance from the seat costs output.** A captured settlement keeps its site and loses most of what was built; a region's output falls gently with its delay to the seat. | One rule against snowballing, AI farming, feeding by capture and colonising newcomers: the concept's own brake, made real. | M | D9, D21 | E5 | Medium |
| 7 | **Placement.** New accounts go only to the newest neighbourhood; freed places are not refilled by strangers; an account with no milestone lapses after two weeks away; dormancy is never shown. | No re-rolling, squatting or target marks; D17's level start becomes true. | S | Open question 7 | E4 | High |
| 8 | **Open new neighbourhoods farther out,** 20 to 30 AU: 13 to 16 days at 1 g, about 3 to 4 light-hours. | Veterans' logistics are long and their command stale, by physics alone. | S | Open question 1 | E5 | Medium |
| 9 | **Transfers and honours.** Goods pass between empires only as convoys, at ratios inside a band; honours grant nothing and count own production, net of gifts and captures. | Feeding is slow, visible and raidable; honours are not worth cheating for. | S–M | Open questions 7, 12 | Review | Medium |
| 10 | **Replace the cliff at double** with losses in proportion to the other side's strength, before S4.2. | No doomstack and no swarm; Stand against Withdraw becomes a judgement. | S | — | E1 | High |
| 11 | **An adversarial raid plan for the MVP,** and a debrief question: "which losses would being awake have prevented?" | The owner meets the worst case in week two, not year two. | S | S6.1 | E3 | High |
| 12 | **A build queue at the outpost, and no first-come opportunities.** | The first week is not a checking race. | S–M | Open question 13 | Visit log | Medium |

## 9. Alternative solutions

**Problem 1 — forces lost at night (AD-1).**

| Option | For | Against |
|---|---|---|
| A. Garrison inside the siege | One rule; extends D13's own principle | Turtling; fewer decisive battles |
| B. "Withdraw" as the default everywhere | No rule change | Every clock starts unopposed; the day changes nothing |
| C. Quiet hours or defender-chosen windows | Strongest; EVE's defender-set timers work, as I recall | Artificial, set aside (7.2), resented by attackers |

I would choose A, with B as the default for forces in space. I see no compelling reason to reopen C.

**Problem 2 — doctrine that can be read (AD-2).**

| Option | For | Against |
|---|---|---|
| A. Three bands of contact strength | The answer becomes a function, as a live player's is | More cells on a touch screen |
| B. Mixed answers ("hold 70%, sortie 30%") | Game-theoretically exact; tiny to build | Feels like dice, which D7 feared |
| C. Answers that look alike from outside | Cheap; every probe tells less | No help once the attack is committed |

I would choose A with C, and keep B in reserve.

**Problem 3 — permanent winners and colonised newcomers (AD-4, H5).**

| Option | For | Against |
|---|---|---|
| A. Distance alone | A number, not a rule | Buys months, not years; isolates newcomers |
| B. Lossy conquest and a cost for distance | Acts on the cause; answers four exploits | The largest change here; taxes honest success |
| C. A wall around young neighbourhoods | Certain to work | Artificial; D17 chose distance to avoid it |
| D. Seasons | Certain to work | Set aside (D17) for a reason that still holds |

I would choose B with A. D stays set aside.

## 10. Validation experiments

- **E1 — Red-team the catalogue on one page (two hours).** For each of the 15 responses, write the cheapest action that triggers it and the cost to each side. Any ratio worse than one to one for the defender is a griefing tool. I would withdraw AD-2 and AD-3 if none survives recommendations 3 and 4.
- **E2 — The same night, three players (after stage 4, headless).** Script scenario 5 against `Simulation` for a four-visit player, a 30-minute player and a bot. A difference under a tenth of a week's output refutes H4.
- **E3 — An adversarial raid plan (S6.1).** A probe followed by a strike inside the delay, a phantom contact held for three days, and a night arrival at double strength.
- **E4 — Placement by dice (one hour).** Simulate 500 registrations under "refill free places" and "newest only"; count the tries needed to land beside a chosen rival.
- **E5 — A toy economy (a day of Python).** Twenty homes and AI places; capture lossless against lossy, with and without a cost for distance. A largest-empire share that stays flat under today's rules would refute H5.
- **E6 — One evening on paper with a second human.** D30 skipped paper for the loop; for player-against-player rules it is still the cheapest test. Give a friend the catalogue and ask them to be unpleasant.

## 11. Scorecard

| Dimension | Score | Rationale | Confidence |
|---|---|---|---|
| Multiplayer fairness | 2 | D16 and D17 claim protections that fail on reading; nothing limits accumulation or farming. | High |
| Respect for player time | 3 | The far regime and the settlement clock are sound; the near regime rewards presence, and fleets can be lost asleep. | Medium |
| Social gameplay | 3 | D15 gives allies a true purpose; what the game offers them is open, and nothing protects those without them. | Medium |
| Economy | 2 | Two goods and a pool rule; sources, transfers, plunder and prices are open, and each opening is an exploit. | Medium |
| Warfare | 2 | The siege principle is right; the fight rule is degenerate, and blockade, plunder, capture and identification are undefined. | High |
| Long-term progression | 2 | No reset, no cost of size, and honours that veterans can capture. | Medium |
| MVP effectiveness | 2 | A co-operative script cannot test exploitability; one adversarial raid plan would lift this cheaply. | Medium |
| Game identity | 4 | A clear physical premise that produces real protections unaided. | Medium |
| Originality | 4 | Belief computed on the server and a price on surprise are new ground. | Medium |

## 12. Disagreements I expect

- **"These are playtest values; attacking them is unfair."** Strongest form: MvpPlan 10 was written for one human against a script. I attack shapes (a cliff at double, one answer per region, a free trigger with a paid response), and shapes built in stage 4 tend to stay.
- **"The alliance net is the game's social heart."** I agree and propose no restriction. The disagreement is whether the document may keep calling knowledge old for players for whom it is not.
- **"Lossy conquest and a cost for distance punish success."** Strongest form: the fourth X needs a prize, and the brief warns against a brake that makes growing pointless. The cost must be gentle, and E5 should set it.
- **"Distant new neighbourhoods isolate newcomers."** True. I rate two quiet months above being farmed in two weeks.
- **"The garrison rule is artificial."** A dug-in force that takes a day to reduce is no more artificial than a dug-in settlement that does (D13).
- **"None of this matters until the loop is fun."** Correct on the order of work. But recommendations 1, 3, 4, 10 and 11 cost days and land in code the MVP writes anyway, and D11, D16 and D17 are recorded as decided on claims that do not survive a hostile reading.
