# Vector:Zero design review — MMO and Social Systems Designer

Reviewer: Agent 04 — MMO and Social Systems Designer. Reviewed commit abe29a5 (main). Phase 1 independent review, written without sight of any other specialist's findings.

The arithmetic uses the documents' own formulas (`2 × √(d ÷ a)` for flight, D2; `Δv ÷ 940 km/s` for propellant, MvpPlan 2.3). Assumptions of my own, such as a retention curve, are marked as such. There is no player data.

## 1. Verdict in brief

The MMO half of Vector:Zero is good instincts with little machinery: 7.3 to 7.7 decide principles (D15, D17, D18, D25, D26) and leave open nearly every rule that would make them work. The floor is sound: a player cannot be removed (D11), nothing falls in under a day (D13), and the physics keeps military power local. Above the floor there is nothing yet. Distance, which D17 relies on to protect newcomers, is a warning and not a wall, because flight time grows with the square root of distance. The delay, the game's one brake on size, binds a lone ruler and is switched off by an alliance or a second account, so the more of an MMO the game becomes, the less its defining mechanic applies. The social rules assume about ten arrivals a month and hundreds of rulers, D18 and the MVP assume one, and nothing is designed for 2 to 50, where a hobby game will sit for years. My main advice: make one neighbourhood a complete game for one to five humans among AI empires, and answer the alliance question once, for humans and AI alike, with the tool the design already has, doctrine.

## 2. Strongest aspects

- **Words are instant; deeds obey light (D15).** Honest, enforceable, and it gives a small player real value to a large one: only someone who lives there can act there in time. I know of no other 4X MMO that gets its social structure from its physics.
- **A floor that needs no policing (D11, D13).** "Home endures" and the 24-hour clock are one-sentence rules a hobby project can enforce. OGame, as I recall, needs score-ratio protection and moderators for the same job.
- **Power is local by arithmetic.** A relief force at 1 g covers 0.12 AU inside a 24-hour clock and 1.1 AU inside a 72-hour clock (`d = a × (T ÷ 2)²`). An alliance is only as strong as the members who live near the fight, and a hard-burning fleet is watched for days (D27). This is the design's best defence against a system-wide hegemon, and the document does not claim it.
- **The poor fly slow and dark (D22, D27).** The weaker side always has a cheap, unseen option, which is rare in persistent games.
- **Honesty about population (D18–D20).** One human, labelled AI, AI homes that fall. I argue below that this is the steady state and not only the launch state.
- **"Keeps their chronicle and their doctrine" (D26).** The seed of a way for empires to turn over without the universe resetting.

## 3. Significant weaknesses

### 3.1 The universe at five populations

**The geometry.** D17's example puts the second neighbourhood 40 light-minutes away: 4.81 AU, 6.3 days at 1 g, which checks. Take that as the spacing and pack neighbourhoods as tightly as it allows in the flat disc of D28: one in the middle, then rings of 6, 12, 18 and so on.

| Humans, at 20 places each | Neighbourhoods | Rings | Rim, from the middle | Light, middle to rim | Ship at 1 g / 0.3 g | Propellant per point at 1 g |
|---|---|---|---|---|---|---|
| 1 | 1 | 0 | — | — | — | — |
| 10 | 1 | 0 | — | — | — | — |
| 50 | 3 | 1 | 4.8 AU | 40 min | 6.3 / 11.4 days | 5.7 |
| 500 | 25 | 3 | 14.4 AU | 2.0 h | 10.9 / 19.8 days | 9.8 |
| 5,000 | 250 | 9 | 43.3 AU | 6.0 h | 18.8 / 34.3 days | 17.0 |

Four things follow.

1. **The square-root law.** Nine times the distance is three times the flight. The newest of 250 neighbourhoods is under three weeks from the oldest at 1 g. In the lattice every neighbourhood has 6 others (120 places) within 6.5 days and 18 (360 places) within 9 days. No newcomer is isolated.
2. **Where they physically go.** Not around one giant planet each: at the usual stability spacing of about ten mutual Hill radii, roughly 5 Jupiter-class or 14 Neptune-class orbits fit between 0.5 and 43 AU (my estimate, and outside my seat). 250 neighbourhoods means belts of unbound clusters, or the many-suns proposal of 3.3 at 20 to 50 suns, which is a star cluster. D4's own warning about plausibility applies.
3. **Orbits.** Around a Sun-like star, rings 1 and 2 swing between 40 and 120 light-minutes apart on a 16-year cycle; a pair that starts aligned is 58 light-minutes apart after two years. Rings 8 and 9 shift by half a degree in that time. Between neighbourhoods the map is nearly frozen for the life of a game; "everything orbits" (D5) is felt inside a neighbourhood only. The neighbourhoods whose neighbours do change are the innermost, which are the oldest.
4. **Places are used up by registrations, not by players.** If 5,000 means active players and a tenth to a fifth of registrations stay (an assumption), the universe needs 1,250 to 2,750 neighbourhoods: 20 to 30 rings and a rim 96 to 144 AU out, 13 to 20 light-hours, unless places are recycled.

**One human.** One neighbourhood; 19 of 20 places are AI by D18's wording, or 4 AI by D20's example (the documents disagree). The social experience is the trader's offers. Breaks: no second neighbourhood ever opens (MM-10), honours have no rival, D15's "social heart" has no humans. Must exist: AI that offers treaties, a world that grows without arrivals, a personal chronicle.

**Ten.** One neighbourhood, half AI, starts staggered over months. Everyone shares one voice chat, so D16 is moot and D15 is the whole game: Neptune's Pride with no ending. Breaks: the level start (MM-2), honours (more categories than rivals), and the first falling-out, because the loser can be neither eliminated nor freed by a reset. Must exist: a server and accounts (nothing is decided), the absence rule, an age that gives closure.

**Fifty.** Three neighbourhoods by places; with ordinary attrition, five to ten active rulers. First relations across 40 light-minutes, first alliance spanning neighbourhoods, first suspected second account. Must exist: the placement rule, treaties, honours by cohort, and the developer as moderator.

**Five hundred.** Twenty-five neighbourhoods inside 14 AU, two light-hours from middle to rim. The far-frontier game between humans now exists. Breaks: alliances remove the delay brake (MM-4), estates concentrate (MM-5), old neighbourhoods are mostly AI and absentees (MM-3). Must exist: everything in section 8, and a measured answer to risk 6, because every AI seat is one more point of view for the server to compute.

**Five thousand.** 250 neighbourhoods, a rim at 43 AU, and a middle held by two-year veterans who also sit closest to everyone: the mean distance to the rest of the disc is two thirds of its radius from the middle and about 1.1 radii from the rim. A newcomer never meets 95% of the universe. This is a live service for one hobby developer: support, abuse, uptime, and a save format carried through every patch for ever (MvpPlan 2.7 has no migration). I would not design for it.

**Which population is the design optimised for?** D15, D16, D17 and D25 are tuned to hundreds of rulers and about ten arrivals a month (20 places full by month 2). D18 to D20 and the MVP are tuned to one. It should be optimised for 1 to 50.

### 3.2 Findings

**MM-1. Distance is a warning, not a wall (7.4, D17; D2). Confirmed problem (arithmetic).** D17 says distance "protects newcomers with no walls". Its own figures give veterans a 6.3-day flight, and with 250 neighbourhoods the newest is still under three weeks from the oldest. Under the MVP's linear rule propellant grows with the same square root: 5.7 units per point to the nearest neighbourhood, 17 to the farthest. The other deterrent offered, that a veteran "would rule from 40 minutes away", the document dismisses itself: "a 19-minute delay against a threat 14 days away does not matter" (4.2, point 1). Nor need a veteran start from home: a frontier region, or a seat moved aboard a ship (D5), puts them seconds away. What distance buys is six days' notice, enough to build two points of strength at MVP rates. The real protection is D11, D13 and the price of propellant, whose curve is open (open question 11). A newcomer's safety rests on an untuned number, not on the geometry.

**MM-2. The placement rule does not exist, and the examples contradict each other (7.4, 7.5, 7.7). Confirmed problem; an open question that blocks decided ones.** D17 has newcomers arriving in a fresh neighbourhood where "everyone in a group starts level". D20's example puts the second human, in month 4, into the lone player's neighbourhood. D20 and D26 say conquest "clears" and "frees" places for arrivals; whether a freed place beside a two-year veteran goes to a newcomer is not said. Nor is "full" defined: if AI fill empty places (D18), a neighbourhood is always full. Even D17's example has a two-month spread inside one neighbourhood, and by D20's timeline a two-month player has taken a home by siege. At hobby rates it is worse: 20 places fill in 6.7 months at three arrivals a month, 20 months at one.

**MM-3. Neighbourhoods only ever lose humans (7.4, D17, D26). Hypothesis, with illustrative arithmetic.** Cohorts never refill. With two retention curves I invented to bracket the question (10% and 3% still visiting at 24 months), a cohort of 20 holds 4 or 1.6 active humans at six months. A universe of 5,000 registrations over two years holds 450 to 1,000 active rulers, 1.8 to 4 per neighbourhood, with 22 to 24% of places held by absent owners whose homes are still protected and 58 to 67% turned to AI. If the direction is right, one human among AI empires is every veteran's steady state, and D17 reproduces inside one universe the failure it set aside "many separate universes" for: rooms that barely reach each other and slowly die.

**MM-4. Alliances and second accounts switch off the only brake on size (5.3, 7.3; D5, D15, D16). Confirmed problem (logic).** D5 sets aside "several seats to switch between" for good, because a player would carry news faster than light. An alliance in a voice chat is exactly that: many seats, shared instantly, each commanding its own surroundings in seconds. So is one person with three accounts, and D10 makes that cheap, at 15 to 30 minutes a visit for three empires. Random placement (D16) does not help; for this purpose any spread is useful. The delay therefore punishes the lone sprawling ruler and not the federation of compact empires. The dominant strategy is to stay small, federate and never need a governor, which hollows out D9 for exactly the players who engage most.

**MM-5. Nothing limits accumulation, and four rules concentrate it (5.3, 7.1, 7.5, 7.7). Confirmed gap; its size is unknown while the economy is open.** D9 requires a governor to be "at least as effective as managing by hand", so size costs no efficiency. D11 means no war removes a rival, so nothing resets locally either. D20 with D26 hands the estates of those who quit to the neighbours who stayed, if conquest annexes (open question 17). The oldest players hold the middle. EVE's lesson applies: when limits bind the individual and not the group, players aggregate, and large blocs under mutual non-aggression have at times frozen much of its null-sec.

**MM-6. Absence between one day and six months is unprotected, and "dormant" does nothing (7.2, 7.7; D12, D13, D26). Confirmed problem.** The 24-hour clock assumes a visit inside 24 hours. As I read MvpPlan 10, no standing answer sends a force to relieve another settlement ("sortie" concerns a settlement's own guard), so an absent owner's sieges are never relieved. The clocks of the whole Ruler's Desk frontier sum to 288 hours, 12 days. A fleet that beats Halla's guard and stays plunders it on day 7 and, if the clock simply restarts, again on day 14, leaving a quarter of the Home pool. D12 bounds "one bad night", not a fortnight. D26's dormant stage changes nothing ("it keeps running, and its home stays protected", as before); if the mark shows to others it is an advertisement. And after six months the home that "endures" is deleted.

**MM-7. The siege clock makes mutual defence strictly local (7.2, 7.3; D13, D15). Confirmed (arithmetic).** D13 says a lasting siege "pulls allies and relief fleets into the fight". An ally in the next neighbourhood is 6.3 days away: too late for a 24-hour or 72-hour clock, and inside Halla's 7-day clock by 17.5 hours if they leave the minute it starts. Mutual defence exists only among the one to four active humans of a neighbourhood. That is a strength against hegemony and a weakness for social play, and D15's own example works only because the ally is awake and acting at 02:05.

**MM-8. Farming is unbounded (7.1, 7.2, 6.1). Hypothesis.** Nothing limits how often a home is plundered or how long a fleet sits on it; what a hostile fleet does to a region's flow is open. OGame's lesson is that repeated raiding of one weak neighbour, more than a single big loss, drives players out; as I recall its operators limit it by rule and moderator, which this project cannot.

**MM-9. Honours are scoped to the universe and partly to stock (7.6, D25). Confirmed gap.** With one to ten humans there is no rival; with 5,000, a handful of honours pass over 99% of players. "Farthest reach" and "richest trade" read as totals, which favour age: the fault D25 itself gives for setting aside a standing ranking. An age otherwise does nothing.

**MM-10. The lone human runs out of world (7.4, 7.5; D17, D18, D20). Confirmed problem (logic).** New neighbourhoods open "as the population grows", so with one human none opens, yet D23 has a week-2 expedition that "reaches another neighbourhood". AI homes fall for good, and D20's example removes the only raider in month 2. From then until a human arrives the catalogue's hostile situations stop firing, and the player meets the "nobody to fear, negotiate with or conquer" that 7.5 gives as its reason to set aside environment-only AI.

**MM-11. In one sun's disc, the veterans' frontier and the newcomers' nursery are the same place (3.3, 6.1, 7.4). Hypothesis.** Propellant is proposed to come from the icy outer bodies, which draws veterans outward. Fresh neighbourhoods can only open outward too. Either the bodies exist before a neighbourhood "opens", and veterans or AI hold the best of them first, or they appear, which the physics forbids. D15's example already has a player's far region beside an ally's home.

**MM-12. No MMO risk is on the register, and nothing planned can test one (9; MvpPlan 1). Confirmed gap.** The seven risks contain nothing on population, placement, alliances, absence or persistence. The MVP rightly leaves them out, but no server is decided either, so D17, the least reversible decision in the document, meets evidence last.

**MM-13. Friends cannot start together (7.3, D16). Preference.** "A newcomer does not choose where they start" also sends an invited friend to the farthest neighbourhood from the inviter. For a hobby game, friends inviting friends is the likely source of every player after the first.

## 4. Unvalidated assumptions

- About ten arrivals a month, steadily (20 places full by month 2).
- Cohort members stay; attrition is modelled nowhere.
- Veterans will not bother to cross 40 light-minutes. That depends on plunder and propellant numbers that do not exist.
- Allies are where a ruler needs them, and awake when needed.
- A preset temperament picking from the catalogue (D19) is company enough for months. Risk 5 tests it as an opponent, not as a neighbour or ally.
- Honours motivate at any population.
- One person can tune, without ever running one to the end, an economy for a world that is never wiped. "Balance mistakes stay in the world" is listed as a cost and not answered.
- Four weeks and six months are the right absences for a game whose single operations last three months.

## 5. Unintended consequences

- **Night duty returns through the alliance.** The individual may sleep; the group's chat asks who covers 03:00.
- **Night is when a defender is predictable.** Asleep, the standing answer fires (MvpPlan 2.10); one cheap probe reads it, and the real attack is planned against it.
- **Second accounts become invulnerable farms.** D11 protects them, D10 makes them cheap to run, and convoys carry the output. D16 only addresses spying.
- **Absent empires are six months of free plunder** for the neighbours who stayed, which widens the gap to every later cohort.
- **The label "AI" on most of the map** tells a newcomer the universe is nearly empty, whatever the registration count says.

## 6. Hypotheses H1–H9

**H5 — Persistence creates permanent winners. Partly confirmed.** Existence is protected, and I rate that as real (D11, D13, local relief). Relevance is not: no decided rule limits accumulation, four concentrate it (MM-5), alliances escape the brake (MM-4), and ages change recognition, not power (MM-9). The size of the gap cannot be determined while the economy is open. What would settle it: a growth model of a month-24 arrival against a median veteran, held to a yardstick written like D12, for example "a capable newcomer matters to someone within one age".

**H9, D17 against D18 — Partly confirmed.** They do not contradict in logic; they compete for one developer's hours and for the design centre. The collisions: neighbourhoods open by population, which never grows for a lone human (MM-10); the level start fails at low arrival rates (MM-2); D15's social heart and D25's honours need humans. My reading reverses the document's. D18 is not the bootstrap for D17: given attrition, D18 is what D17 becomes (MM-3), so the one-neighbourhood game with AI is the product and the MMO is its sum.

Further inconsistencies: D17's "fresh neighbourhood" against "clears places" (D20) and "frees the place" (D26); D5's ban on several seats against D15; D9's "at least as effective as managing by hand" against the brake on the runaway leader; D11's "home endures" against D26's six months; and D16 against D15, since the local ally a ruler needs cannot choose to live nearby.

**H4 — Frequent activity remains optimal, from the alliance and time-zone angle. Partly confirmed.** Settlements are safe overnight. But near home, where the delay is seconds, an awake player gets a tailored choice and a sleeping one gets the standing answer; D15's own example rewards the ally who was up at 02:05; and because words are instant, the alarm arrives by chat. EVE's lesson is that timed fights turn into recruitment by time zone. An alliance that spans time zones will hold a structural edge over a group of friends in one.

## 7. Scenario stress tests

### Scenario 6 — returning after two weeks

The Ruler's Desk empire (MvpPlan 9), with one active human on another of Oro's moons.

- **Sun 23:00.** Last visit. **Tue 02:00.** The neighbour lights their drives. **05:30.** Siege of Brask, which has no guard. **Wed 05:30.** Brask falls; no order came, and the Home Squadron sat at Halla, 3.5 hours away.
- **Wed 11:00 to Sat 11:00.** Tuve, 72 hours, falls. If the attacker can then beat the squadron dug in at Halla, half the Home pool goes a week later.
- Meanwhile a coasting raider takes Farpoint in 24 hours. Its last transmission arrives five hours later and waits.
- **Mon 07:00, day 15.** Return. At 5.3's own count of about six items a visit, 42 missed visits make some 250 entries.

**Knows:** everything, late, in a heap. **Can decide:** how to rebuild. **Risks:** all but the home, and repeat plunder; at four weeks, a label. **Enjoyable:** the last transmissions, read as the chronicle of a regency. **Frustrating:** the yard and the mine went while a squadron sat idle next door. **Supported?** No. D26 says the empire "runs on its doctrine and its governors" and leaves the details open; D12 does not bound absence. **Change:** recommendations 4 and 3.

### Scenario 7 — a new player in a two-year-old universe

*At 5,000 registrations.* **Day 0, 19:00.** Outpost founded in neighbourhood 250, 43 AU out. At about 200 arrivals a month the cohort fills in three days, so the start is level. **Day 3.** A contact two hours out (D23). Whose is unknown (D27); it may be a picket from a veteran's ice outpost founded here a year ago (MM-11). **Week 2.** The first expedition reaches a neighbourhood that opened days to five months earlier. **Month 2.** Half the cohort has stopped visiting (my kinder assumed curve). **End of the age.** "Fastest rise" is the only honour in reach, against every other newcomer in the universe.

*At 50 registrations.* The newcomer is placed among two or three active rulers who are months ahead and 3.5 hours away. The design does not say otherwise.

**Knows:** the near surroundings (D16), the chronicle, and what chat tells them. **Can decide:** local expansion; which veteran bloc to supply. **Risks:** outposts; farming (MM-8). **Enjoyable:** a level local race, and living where the propellant is, with a seconds-old picture of ground that veterans rule from hours away. **Frustrating:** the politics that matter are six light-hours and two years off. **Supported?** Existence yes, relevance no. **Change:** recommendations 2, 5, 6 and 9.

### Scenario 8 — a lone human among AI empires

**Day 1.** Outpost; a trader, two settlers and a raider (D20). **Day 3.** First situation. **Week 2.** The trader's offer, the raider's probe, and an expedition to "another neighbourhood" that D17 would not have opened. **Month 2.** The raider's home falls after three days. **Months 2 to 4.** Two settlers and a trader: no threat, a digest of opportunities, and the milestone ladder (first region, first expedition, first conquest) already climbed. **First age ends.** Honours against labelled machines.

**Knows:** everything near, live. **Can decide:** whom to conquer next, and each conquest shrinks the world. **Risks:** almost nothing after month 2. **Enjoyable:** the first two months; and this is where the delay game is purest, because no ally can cheat the lag. **Frustrating:** nothing arrives from outside. **Supported?** D18 to D20 decide the frame; planning, treaties, numbers and replenishment are open. **Change:** recommendations 3 and 8.

### Scenario 9 — an alliance monopolising propellant

Month 14, 25 neighbourhoods, a bloc of 12 active rulers in nine of them.

- **Sat 20:00.** Agreed by voice in an hour (D15). **Sun to Tue.** Each member besieges the non-members' ice outposts in their own neighbourhood: 3.5-hour hops, 24-hour clocks. These are fair local fights seen live, and a lone member cannot be reinforced inside the clock (MM-7).
- **Week 2.** Fleets cross 40 light-minutes to neighbourhoods with no member: 6.3 days, 68 propellant in MVP units for a strength-6 round trip, watched all the way by any home array (10 AU for a hard burn, MvpPlan 9). They take outposts, then must garrison them at 40 minutes' delay.
- **Month 15.** The bloc holds rich ice wherever it lives and thin, exposed garrisons elsewhere. The excluded answer with dark raids: weeks of coasting, unseen until an hour out.

**Knows:** the bloc, everything at once; the excluded, their own surroundings. **Can decide:** join, supply, raid or submit. **Risks:** the excluded lose fast travel, not their homes: at 0.1 g a relief force still covers 1.8 million km inside 24 hours, the whole moon system. **Enjoyable:** this is politics, and the physics keeps it from being total. **Frustrating:** a neighbourhood with no ice of its own becomes a client with no way out. **Supported?** By what is decided, better than I expected; by what is open (where propellant lies, treaties, blockade), not at all. **Change:** recommendations 9, 3 and 6.

## 8. Recommendations

1. **Declare the design centre: 1 to 50 humans in one to three neighbourhoods with AI empires; 500 a stretch; 5,000 out of scope.** Benefit: every MMO rule is judged at the population the game will have. Cost: S, a decision. Validate: experiment 1. Confidence: high.
2. **Write the placement rule.** My starting proposal: one open neighbourhood at a time; below about ten arrivals a month it takes every newcomer whatever its age (company over a level start), and above that it closes after a fixed window. Four to six AI empires, not one for every empty place; the other places stay empty as room to expand. Places freed in a closed neighbourhood go to AI. Benefit: neighbours exist. Cost: S. Depends on: recommendation 5. Validate: experiment 1. Confidence: medium.
3. **Make a treaty a pair of standing answers.** Each side adds responses to its own doctrine about the other's assets: relieve their sieges in this region, admit their convoys, sell them propellant. It travels at light speed like any doctrine change, so a renounced treaty is still honoured by far forces until the news reaches them. Offer the same treaties with AI empires, and build no shared sensor picture: players will share screenshots at the speed of words. Benefit: allies act while both sleep (H4); the lone human gets clients and patrons (D18); what a second account would give, an honest player gets from an AI client. Cost: M, two or three catalogue situations and a treaty record. Depends on: how a standing answer is scoped (5.1). Validate: experiments 2 and 4. Confidence: medium-high.
4. **An absence stance.** A standing answer that applies itself after N days without a visit: far regions bank their fires (output stops, emissions fall under D27, stores go to a vault that cannot be plundered). Give "dormant" this content and do not show the mark to others. On return, one regent's summary per region, reusing D9's summaries. Extend D12: "two weeks away costs at most about N weeks". Benefit: a holiday is survivable. Cost: S to M. Depends on: how visible a settlement is (open question 9). Validate: experiment 3. Confidence: high on the need, medium on the form.
5. **A yardstick for raiding down.** Tune so that a raid across neighbourhoods on a younger empire costs more propellant than it can plunder, and let plunder take only what lies above a protected reserve, so a second plunder of the same home yields almost nothing. Benefit: farming stops paying, with no rule about who may attack whom. Cost: S, tuning. Depends on: the propellant curve. Validate: experiment 5. Confidence: medium.
6. **Honours on flows, at two scopes.** Measure what was done within the age; award per neighbourhood cohort as well as per universe; make an age longer than the longest operation; for a lone human, the chronicle's past ages are the rival. Benefit: a finish line at every population. Cost: S. Depends on: open question 12. Validate: compute the honours on experiment 5's output. Confidence: high.
7. **Abdication.** At the end of an age a ruler may hand the empire to AI rule and start again in the open neighbourhood with chronicle and doctrine: D26's last clause, made voluntary. A conquered AI home is cleared and plundered, not annexed. Benefit: empires turn over while the world persists, and old thrones become targets. Cost: S to M. Depends on: recommendation 6 and full AI empires. Validate: experiment 2's debrief. Confidence: medium.
8. **Let the world grow on the clock as well as the count.** Each age opens the next neighbourhood whether or not humans arrived, held by AI. Benefit: the lone human always has a farther frontier with older light. Cost: M, once full AI empires exist. Depends on: D19's later stage. Validate: experiment 4's build. Confidence: medium.
9. **A map rule: thin ice everywhere, rich ice far.** Every neighbourhood has a subsistence source of propellant; rich sources are sparse and outward, where newcomers start. Benefit: a monopoly can win wealth and speed but never lock anyone in, and newcomers are born holding what veterans want. Cost: S. Depends on: open questions 1 and 11. Validate: experiment 5. Confidence: medium-high.
10. **Add the MMO risks to section 9**: placement and density, alliances against the delay, absence, accumulation, each with a test from section 10. Benefit: the least reversible decisions stop being the last examined. Cost: S. Confidence: high.
11. **Let two or three friends arrive together** in the open neighbourhood; it cannot place anyone beside an established rival. Benefit: the likeliest new player is a friend. Cost: S. Depends on: recommendation 2. Preference.

## 9. Alternative solutions

**Permanent winners (MM-5).**

| Option | For | Against |
|---|---|---|
| A. Turnover by choice: abdication, cohort honours, the map rule (recommendations 6, 7, 9) | Keeps D17; almost free | A dominant bloc may simply not abdicate |
| B. Long, finite universes of about a year; the chronicle persists | A clean ending; tuning mistakes expire | Reopens seasons, which D17 set aside |
| C. Structural brakes: upkeep by distance, caps on holdings | Direct | Artificial rules; caps are evaded by informal pacts, as I recall Travian's alliance cap being evaded by "wings" |

I would choose A, and run the first public universe as B, announced as finite. The reason to reopen seasons that narrowly is new: every number is untested, and one person cannot tune a world that is never wiped without first running one to the end.

**Social play at real populations (MM-3, MM-4, MM-10).**

| Option | For | Against |
|---|---|---|
| A. Treaties as doctrine, including AI (recommendation 3) | One mechanism for humans and AI; answers an open question of 7.5 | AI diplomacy can ring hollow |
| B. Keep all humans in one neighbourhood until it holds enough | Free | Gives up the level start |
| C. Defer every social rule until there are players | No work now | D15 is decided and already shapes behaviour |

I would choose A with B.

**Topology at scale (MM-1, MM-11).**

| Option | For | Against |
|---|---|---|
| A. One sun, a growing lattice | As written | Implausible past roughly 15 neighbourhoods; nursery and frontier collide |
| B. Many suns, one opened per age | The document's own proposal; fits great works | 20 to 50 suns, designed for a population that may never come |
| C. Cap a universe at about 25 neighbourhoods and open a second beyond that | Costs nothing today | Reopens "many separate universes" |

I would choose C. D17's objection, that separate universes split a small population, does not apply to the overflow from a universe that already holds 500.

## 10. Validation experiments

1. **A cohort model, one day of Python.** Arrival rate, retention and the candidate placement rules; the output is active humans per neighbourhood by month. If fresh-only cohorts hold five or more active humans at three arrivals a month, MM-2 and MM-3 are wrong and D17 stands as written.
2. **A refereed game by post, two weeks, five or six friends,** on the Ruler's Desk rules with free talk. The paper format D30 cancelled for the core loop is the only cheap test of D15 before a server exists. If players with allies still choose to sprawl, MM-4 is wrong.
3. **Five days away, added to S6.** After day 14 the owner leaves the MVP closed for five days, then records what was lost, whether it felt fair and how long the catch-up took. Nearly free. If the losses feel earned and the digest reads in ten minutes, recommendation 4 shrinks to a summary.
4. **Three treaty offers from the Meridian Compact** in the build after the MVP, with a log of which are taken. If none is, AI clients are not company.
5. **A growth and raid spreadsheet** on candidate economy numbers: a month-24 arrival against a median veteran, and the profit of raiding down. It replaces opinion on H5 with a curve.

## 11. Scorecard

| Dimension | Score | Rationale | Confidence |
|---|---|---|---|
| Social gameplay | 2 | One strong, original idea (the local ally) and no rules: everything in 7.3 is open, and it needs humans the game will not have for years. | High |
| Multiplayer fairness | 2 | The floor is good and cheap to enforce; farming, absence, second accounts and estates are unanswered. | Medium |
| Long-term progression | 2 | Ages and honours are a frame without content; nothing describes month 12, and nothing turns empires over. | Medium |
| Originality | 4 | One observer, doctrine as the player's own answers, and words against deeds are a new combination to my knowledge; I cannot claim to know every game. | Medium |
| Game identity | 4 | Clear and consistently argued; the MMO half is the least sure of what it is. | Medium |
| Respect for player time | 3 | The night is protected for settlements; a weekend away and the alliance's clock are not. | Medium |
| Single-developer feasibility | 2 | From my seat only: AI empires, an undecided server and a never-wiped live world are three large jobs beyond the MVP. | Medium |
| MVP effectiveness | 3 | Right for risks 1 to 5; silent, by design, on everything reviewed here. | Medium |

## 12. Disagreements I expect

- **"The federation is the feature."** D15 says so, and the strongest form is that trust and betrayal are the brake. I agree it is a feature; it also leaves the delay and the governors as content for solo players, which should be chosen and not discovered.
- **"Level cohorts matter more than company."** Mixing newcomers with veterans is what empties OGame-style servers. Right at scale; at three arrivals a month the alternative is being alone.
- **"A steep propellant curve makes distance a wall."** D22 allows one, the real rocket equation is exponential, and my propellant figures use the MVP's linear playtest value. True, but the same curve prices newcomers out of the far-frontier game, so it has to be chosen with both in view.
- **"AI treaties are scope creep."** The AI ruler is already the riskiest system, and D7 warned against commanders with judgement. A treaty is a catalogue entry, not judgement, and 7.5 already lists it as open.
- **"Just use seasons."** I would keep persistence as the goal and a finite first universe as the way there.
- **"5,000 is irrelevant."** I agree, and recommend the design say so.
