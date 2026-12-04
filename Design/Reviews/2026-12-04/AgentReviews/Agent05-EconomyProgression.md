# Vector:Zero design review — Economy and Progression Designer

Reviewer: Agent 05 — Economy and Progression Designer. Reviewed commit abe29a5 (main). Phase 1 independent review, written without sight of any other specialist's findings.

Every figure below is worked from MvpPlan 2.3 (`Δv = 2·√(d·a)`, propellant per point of strength `= Δv ÷ 940 km/s`) and MvpPlan 9 and 10, with 1 g = 9.81 m/s² and 1 AU = 1.496 × 10⁸ km. "Day 0" is the scenario's Monday 07:00.

## 1. Verdict in brief

The economy is the least designed part of Vector:Zero: two decisions (D21, D22), one proposal (propellant from ice) and a table of playtest values. The two decisions are good ones. One pool per region with real convoys between regions is the right amount of machinery, and tying speed to propellant and propellant to visibility (D22, D27) is the most promising economic idea in the document. The numbers that exist, however, do not yet produce the decisions the text promises. Under the MVP formula propellant is free inside a neighbourhood, forced by the clock between regions and out of reach to the frontier, so "every journey is a choice" (6.1) holds for about one journey in the scenario. Nothing in either document drains wealth or strength — no upkeep, no storage limit, no decay — in a universe that never resets (D17) and in which home cannot be taken (D11). And the Ruler's Desk cannot run short of anything in fourteen days unless the player moves the main squadron, so the playtest cannot tell whether logistics make waiting meaningful. I recommend a deliberately small economy — two goods, one trophy cargo, no money — with exactly two drains added: upkeep on strength, and a storage limit on every pool.

## 2. Strongest aspects

- **One pool per region, real convoys between regions (D21).** The bookkeeping sits at the level the player rules at (D9), it costs one developer almost nothing (a value and a rate, MvpPlan 2.6), and it yields the economy's best unit: *days of reserve*. "Home supply at risk: reserve 18 days" can be acted on in a five-minute visit.
- **Speed costs propellant, and what a ship burns is what others see (D22, D27).** One dial sets time, cost and visibility together. Under the MVP's linear rule the cost has a form a player can hold in the head: propellant per point = 7.37 × distance in AU ÷ flight time in days (2.4 AU in 4.43 days gives 3.99; 36 AU in 54.2 days gives 4.89). The player pays for average speed, and distance only sets how long the force is gone.
- **Time substitutes for propellant.** A force at 0.1 g needs 32% of the propellant of one at 1 g. A player who is short of propellant is slow and dim, not locked out. That is the design's natural defence against a resource cartel (scenario 9) and it comes free with the physics.
- **Two goods and no money.** There is no currency to inflate and no market to police. The Lantern Line's fixed rate of 3 materials per propellant (MvpPlan 10) is a price ceiling that needs no order book.
- **The supply responses are priced against each other.** Rationing saves 2 propellant a day for 5 materials of lost output (2.5 materials per propellant); buying costs 3; an emergency run burns a third of its cargo. None is free and none dominates on price, which is what a catalogue entry should look like.
- **Honours in several categories, including "fastest rise" (D25):** something a newcomer can win without overtaking a two-year stockpile.

## 3. Significant weaknesses

**EC-1 — Nothing drains a persistent economy.** GameDesign 6.1, 7.1 (D11), 7.4 (D17); MvpPlan 9–10. *Confirmed for the rules as written.* Question 11 is open, but its openness endangers D17 and D11, which are decided. Every sink in the documents is a one-off event: propellant burned by a move, 5 cargo for "press on", a third for an emergency run, 2 for a sortie, combat losses, scuttled stores, 20 materials to buy raiders off, the trader's spread, and half the Home pool after a seven-day siege. None recurs and none grows with size. A point of strength costs 20 materials once and nothing afterwards; Home's −4 propellant a day is a fixed figure, not tied to anything the player owns.

The scenario left alone for 14 days, with no raid:

| Pool | Start (materials / propellant) | Day 14 |
|---|---|---|
| Home | 120 / 60 | 260 / 124 |
| Vesper | 40 / 90 | 40 / 114, with 30 more in flight |
| The Pale | 30 / 50 | 30 / 162 |
| Whole empire, convoys included | 190 / 290 | 330 / 430 |

Materials rise 74% and propellant 48% in a fortnight in which the player did nothing. Carry the same rates for two years with no expansion at all: 7,300 materials is 365 points of strength (243 if Tuve builds one at a time) against the 14 of a month-3 empire, and 7,300 propellant is three and a half times what it costs to send all 365 points to a neighbourhood 40 light-minutes away at 1 g (5.65 per point, 2,063 in all). Consequence for the player: the best policy is never to fight and always to accumulate, a newcomer in year two faces neighbours whose advantage is unbounded and still growing, and "wars end in exhaustion" (7.1) has nothing to exhaust — a fleet sitting on a siege costs its owner nothing per day.

**EC-2 — "Speed costs propellant" is a real decision in one distance band of three.** GameDesign 6.1 (D22); MvpPlan 2.3, 9. *Confirmed by arithmetic.*

| Band | Example | 1 g | 0.3 g | 0.1 g | A decision? |
|---|---|---|---|---|---|
| Neighbourhood | 400,000 km | 3.5 h, 0.13 → 0 | 6.5 h, 0.07 → 0 | 11.2 h, 0.04 → 0 | No. Every thrust is free, so always 1 g |
| Inter-region | 2.4 AU | 4.4 d, 3.99 → 4 | 8.1 d, 2.19 → 2 | 14.0 d, 1.26 → 1 | Only against a deadline |
| Frontier | 36 AU | 17.2 d, 15.5 | 31.3 d, 8.5 | 54.2 d, 4.9 | No. Too slow for any clock, too dear for the main force |

What each move costs (table values), paid, I assume, from the pool the force leaves — the plan does not say:

| Force (strength), pool at start | Home–Vesper: 1 g / 0.3 g / 0.1 g | To or from the Pale: 1 g / 0.3 g / 0.1 g |
|---|---|---|
| Home Squadron (6), Home 60 | 24 / 12 / 6 | **96** / 54 / 30 |
| Escort E-1 (2), Home 60 | 8 / 4 / 2 | 32 / 18 / 10 |
| Court ship (1), Home 60 | 4 / 2 / 1 | 16 / 9 / 5 |
| Vesper Guard (3), Vesper 90 | 12 / 6 / 3 | 48 / 27 / 15 |
| Pale Guard (2), the Pale 50 | — | 32 / 18 / 10 |

Only one cell is flatly unaffordable (96 against 60). But the Home Squadron to the Pale at 0.3 g leaves Home 6 propellant, a day and a half of use; at 0.1 g it leaves 30 and arrives on day 54. Sending it to Vesper at 1 g leaves 36, which is nine days, so "supply running low" fires the moment it departs.

Why the decision collapses. A reactive move has one thrust that works: Vesper Works sees a hard burn at 3 AU, which is at most 4.95 days of warning from a 1 g attacker, plus a 72-hour clock, 7.95 days in all. The Home Squadron at 1 g arrives on day 4.4; at 0.3 g on day 8.1, some three hours after the settlement can fall. An unhurried move has one best thrust too: the slowest the player can bear, because cost × time is constant and waiting costs nothing. At the Pale no thrust is reactive (5.9 days from first sighting to the fall of Pale Harbor against 17.2 days of flight). What remains is a bet under uncertainty — spend 24 of Home's 60 on a contact rated 45–65% — which is a good decision, but it is *whether*, not *how fast*. And no move to or from the Pale can finish inside a 14-day playtest at any thrust; Home to Vesper at 0.1 g lands as the run ends.

**EC-3 — The scenario's economy cannot bite within the playtest.** MvpPlan 9, S4.1, 12. *Confirmed by arithmetic.* Home holds 60 and uses 4 a day: 15 days, one more than the run.

| Convoys lost | Lowest Home reserve | "Supply low" fires | Act-by (5 days) reached | Dry by day 14 |
|---|---|---|---|---|
| none | 52 on day 2 | never | never | no |
| V-7 | 24 on day 9 (6 days) | day 5 | never: V-8 lands first | no |
| V-7 and V-8 | 16 on day 11 | day 5 | day 10; P-2 lands on day 11 | no |
| all three | 4 on day 14 | day 5 | day 10 | no |

With one convoy lost, waiting turns out to be the right answer to the warning, and doctrine never has to act. Only a fleet move changes that: with the Home Squadron sent to Vesper at 1 g on day 0 and V-7 then lost, Home reaches zero on day 9, the day V-8 is due. After P-2, Home runs at +2 a week (30 in, 28 out) and Vesper at +12. The Pale produces 56 a week that nothing consumes and, after P-2, has no stated convoy at all: economically it is superfluous, so losing it costs the empire nothing it needs. Playtest question 4 ("did the Pale feel different?") will be answered about a region whose loss does not matter.

**EC-4 — The propellant table and the formula disagree in two cells, and the rounding hides the cost.** MvpPlan 2.3, 9, S1.3. *Confirmed.* Seven of nine cells match. For 36 AU the formula gives 15.46 → 15 and 8.47 → 8; the table says 16 and 9. They agree only if the Pale lies at 5.03 light-hours or more, and S1.2 allows 4 h 45 to 5 h 15. Plan 2.3 says "within one unit"; S1.3 says "within rounding"; these are different tests. Rounding *per point* before multiplying makes a moon hop cost exactly 0 for a fleet of any size, and understates the Home Squadron at 0.1 g by a fifth (6 against 7.6). Two further costs sit outside the formula: a sortie burns a flat 2 where a move between moons is free, and a normal convoy appears to burn nothing at all, so for freight distance costs only time and risk.

**EC-5 — Materials have no sink that competes with strength.** MvpPlan 9. *Confirmed.* Home earns 10 a day. A strength point is 20 materials and 3 days at Tuve, which absorbs 6.7 a day if builds are serial (the plan does not say): four points in the fortnight and 180 materials left idle. A sensor (30) is worthless at Home, which has the 10 AU array, and propellant can be bought only where the trader calls. So the answer at Home is "build strength without pause", and the yard, not the player, sets the pace. Vesper (40) and the Pale (30) have no materials income at all. The Pale's 30 is the one real materials choice in the scenario: a sensor for exposed Farpoint (30) or a ransom kept in hand (20).

**EC-6 — Rules the economy cannot be computed without are missing.** MvpPlan 9–10; GameDesign 6.1 open list. *Confirmed gaps; they block S4.1, S4.3 and S4.5 as written.* (a) Which pool pays for a move, and where a force refuels to come back. (b) What happens when a pool reaches zero. (c) What the fall of a settlement other than Halla takes from the regional pool and from its daily rate — no settlement has a stated contribution, so D12's "week of progress" cannot be checked. (d) Whether Halla is plundered once or every seven days. (e) How many freighters exist and whether "send a convoy" can create one. (f) What rare cargo is worth.

**EC-7 — One dead response and one trap.** MvpPlan 2.10, 9, 10. *Confirmed.* "Buy" needs a trader in reach, and the Lantern Line calls at Vesper Works, which makes 6 propellant a day and never runs low; at Home, the only consumer, it is unavailable. "Emergency run" from Vesper at 0.5 g takes 6.3 days; applied as a standing answer at act-by (5 days of reserve) it arrives 1.3 days after the tanks are empty. From the Pale it takes 24 days.

**EC-8 — Free harassment.** MvpPlan 9, 10. *Confirmed rule interaction; hypothesis that players exploit it.* Moves between moons cost nothing; the governor's default to an unknown contact is "stand to", which cuts the region's output by a quarter while it lasts. A neighbour who keeps one ship inbound costs the victim a quarter of their income and pays nothing for it, in exactly the zone where D13 is the only protection.

**EC-9 — The frontier's economic role is either nil or forbidden.** GameDesign 6.1 (proposal with D22), 7.1 (D11, D12). *Hypothesis.* "Propellant from the icy outer bodies" makes the frontier a bulk feeder. If home needs that feed, losing a far region costs far more than a week and D11's "can always rebuild" depends on assets that can be taken — in the scenario Home makes no propellant at all. If home does not need it, the frontier is the Pale: a place where things are lost that do not matter. D11's own example already loses "three weeks of building" in a night against D12's one week.

**EC-10 — The mockup and the trade rules describe a different economy.** GameDesign 4.2, 6.1, 7.3 (D15). *Confirmed inconsistency.* The current mockup shows a third bar figure ("Transport Cap."), reserves "at 42%" of a capacity nobody has defined, and a trade in "refined volatiles" for "rare metals". D15 lists trades among the deeds that travel at light speed and "buy" has the trader deliver on the spot, while D21 set aside goods that cross space faster than a freighter.

**EC-11 — "Half the pool" teaches players to hide wealth in flight.** MvpPlan 10; GameDesign 7.1 open. *Hypothesis.* If plunder takes a share of whatever is in the pool, the answer is to keep the pool empty and the goods aboard convoys that have gone dark. As I understand OGame, this is its "fleetsave": players time flights around their own sleep, and the game becomes a schedule. It would bring back the night pressure D13 exists to remove.

## 4. Unvalidated assumptions

- That propellant will be scarce. On the only numbers there are, every pool grows.
- That a player will fly slowly because it is cheap. Patience has no price and no reward shown anywhere.
- That distance protects newcomers. It does only while the veteran's propellant stock is bounded; nothing bounds it.
- That a far region can feed home. At 36 AU a freighter needs 31 days each way.
- That a linear cost is steep enough. D22 itself expects the cost to fall "faster still".

## 5. Unintended consequences

- **The growth curve.** With reinvestment the early weeks compound; within months the reachable bodies are taken and income flattens; after that stock and strength rise in a straight line for ever. The plateau is where a newcomer could catch up, and the straight line is why they never do. Strength that never fights is the best investment in the game.
- **Stealth is free.** Slow is cheap *and* dim (D27), so the three-week coast costs the raider only time, which costs nothing.
- **Monopoly is free.** A garrison costs nothing to keep, so an alliance can fence every rich body for ever (scenario 9).

## 6. Hypotheses H1–H9

**H5 — Persistence creates permanent winners: partly confirmed.** Confirmed for the rules as written (EC-1): accumulation is unbounded and the decided protections (D11, D13, D17) guard a newcomer's existence, not their relevance. Not inevitable: the cost of projecting force is a genuine brake once stocks are bounded. A 14-day storage limit (R2) on the scenario's production caps the empire's propellant at about 196, which sends 35 points 40 light-minutes at 1 g, or 13 points to the Pale at the same thrust, whatever the owner's age. What would settle it: a headless two-year run comparing a veteran's deployable strength in a newcomer's neighbourhood with and without upkeep and limits.

**H6 — Waiting is not gameplay (logistics): partly confirmed.** The ingredients are right — a convoy with a due date, a reserve counted in days, a threat on the route. The numbers defuse them (EC-3): no single loss forces a decision, and the reserve outlasts the playtest. Meaning comes from margin: a reserve that one lost convoy takes below act-by (R5) makes every Wednesday matter. What would settle it: the playtest, with Home's reserve retuned and each pool's lowest reserve logged.

**H8 — Realism against enjoyment (the economy): partly confirmed.** True scale helps between regions: days of flight make reserves, due dates and raiding real with no invented rule, and the square-root law is kind — fifteen times the distance is only 3.9 times the time and cost. It hurts at both ends. Inside a neighbourhood every move is free and every pool is shared, so for a newcomer's first weeks the economy has no geography at all. At the frontier the loop is one decision a month, and bulk haulage is irrational. I would not change the scale for the economy's sake; I would fix the units (R3) and give far regions a purpose other than bulk (9C).

**Others, briefly.** H2: the propellant decision arrives later than the light delay does, because the neighbourhood is free. H3: thirty settlements are still three pools, so growth adds magnitude and no new economic decision. H4: free harassment, fleetsave and any short storage limit all reward frequent checking. H7: the MVP cannot exercise the economy (EC-2, EC-3). H9: add D11's three-week example against D12, and D15's light-speed trades against D21.

## 7. Scenario stress tests

### Scenario 2 — a new player's first week

Using D23's own timeline. Day 1, 19:00: outpost founded. 19:10: the first mine works, and a survey ship leaves for a moon about 410,000 km away, arriving 22:45; propellant 0.13 per point, charged as 0. 19:20: the trader's offer. 22:50: ice. Day 2, morning: a settlement ship. Day 3: a raider scout. Week 2: an expedition to a neighbourhood 40 light-minutes off, 6.3 days and 5.65 per point at 1 g, or 19.8 days and 1.8 at 0.1 g.

- **Knows:** everything, live. There is one pool; the second settlement joins it and hauling is automatic (D21).
- **Can decide:** the order of builds, which body to settle, the trader's offer. No transport, no thrust, no reserve.
- **Risks:** nothing economic.
- **Enjoyable:** quick reinvestment, the chain from survey to ice to settlement.
- **Frustrating:** it is a build queue, familiar from OGame and Travian, with none of this game's own economics. If builds then lengthen to the MVP's three days while everything stays light-seconds apart, the slowdown is not the distance D23 promises.
- **Supported?** D21, D23 and D24 are decided. Goods, first building times and opportunities are open (questions 11 and 13). Missing: any cost on local movement, and any week-one choice between fast and cheap.
- **Change:** charge moon hops in tenths so the first tank visibly drains; make local ice thin, so the first expedition for richer ice is a week-one goal with both prices on the order screen; have the trader's goods arrive by freighter, so the first thing worth protecting is in flight on day one.

### Scenario 3 — thirty settlements in three regions

D9's morning in month 3, 07:00. Home's figures are live. The region at 20 light-minutes shows a pool 20 minutes old; an order to send a convoy arrives at 07:20, the dispatch is confirmed at 07:40, and the cargo lands eight days later. The region at 5 light-hours sends "output 92%" and a request for reinforcements. A build order sent on Monday at 07:05 arrives at 12:05; the point is finished on Thursday at 12:05 and the player hears of it at 17:05. Reinforcement from home is 17 days and 15.5 per point at best.

- **Knows:** six numbers of three different ages; but the bar shows only the region in view (4.2, point 4).
- **Can decide:** responses and builds. No economic order scales with the empire, and there is no way to say "from now on" about allocation, only about threats.
- **Risks:** the far region's stock, unseen for a day at a time.
- **Enjoyable:** the brevity — six items, as D9 intends.
- **Frustrating:** "92%" cannot be opened without a ten-hour round trip, and the governor's request has only bad answers.
- **Supported?** D9, D10 and D21 are decided. The development policy and convoy set-up are open. Missing: what the thirty settlements changed about the player's choices.
- **Change:** a one-screen ledger (region; stock; daily net; days to empty or full; age of the figures; convoys due). One policy dial and one supply rule per region (R7). Let regions differ in what they make and what they burn, so that the *network* — who feeds whom, where the reserve sits, where the fleet is fed — is what grows with the empire.

### Scenario 9 — an alliance monopolising strategic resources

Month 24. Twelve veterans decide in voice chat (instant, D15) to hold the eight richest ice bodies of a cluster 36 AU out. Day 0: members who live nearby post garrisons of four; inside the cluster the moves are free and take hours. Holding cost, as written: nothing, for ever. Day 10: a newcomer's survey, five hours old, shows rich ice. An expedition of strength 2 leaves at 0.3 g: 31 days, 17 propellant. Day 41: it founds an outpost on a lesser body, marked exposed, help 17 days away. Day 42: a 24-hour siege ends it. The newcomer reads the last transmission five hours later and has lost six weeks.

- **Knows:** sightings hours old, and not whose (D27).
- **Can decide:** go slow and dark to a poor body; buy from the cartel; join it.
- **Risks:** more than a month per attempt, against D12's week.
- **Enjoyable:** for the alliance, a project with a result on the map. For the newcomer, a villain and a corsair's role — if raiding pays.
- **Frustrating:** nothing limits the cartel but its members' boredom.
- **Supported?** D11, D13, D21, D22 and D27 are decided. Sources of goods, plunder, capture and transfers between accounts are open. Missing: a holding cost, a guaranteed substitute, a rule for captured cargo, a ceiling price.
- **Change:** with upkeep of 0.2 a day per point (R1), eight garrisons of four burn 6.4 a day, against the 8 a day that the whole of the Pale yields. The fence costs what it encloses, and a thinly held body can be taken in 24 hours by a raider who arrives dark. With thin ice at every home and the trader as supplier of last resort (R8), the cartel can tax a newcomer's speed but not their existence. The lesson from EVE Online, as I recall it, is the technetium cartel of about 2012: a single-source bottleneck was cartelised by the oldest alliances and broken only when the designers added a second, worse route to the same good. Vector:Zero already has its second route — patience — and should guarantee it.

## 8. Recommendations

### 8.1 The economy I would build

**Two goods, one trophy cargo, no money.**

| | Comes from | Spent on |
|---|---|---|
| **Materials** | Mines on rocky bodies, present in every neighbourhood | Settlements and their development, strength, sensors, tankage, ransom, great works |
| **Propellant** | Ice: thin in every neighbourhood (enough to run a home and a small guard), rich on outer bodies | Industry (as the scenario already implies: rationing halves use and output together), upkeep of strength, the Δv of forces and convoys |
| **Trophy cargo** (the MVP's "rare cargo") | Far bodies and surveys only | Not a stock and not on the bar. A named consignment that, delivered by a real convoy, becomes chronicle standing or a contribution to a great work, or is sold to the trader |

**Sinks:** upkeep (grows with power), Δv (with tempo), overflow at the storage limit (with idleness), combat and scuttling (with war), ransom and the trader's spread (with desperation), great works (with ambition; unbounded, and it buys standing, not strength).

**What the player decides each week,** per region and usually by leaving it alone: the policy dial — *grow*, *arm* or *ship* — which says where this week's materials go; the supply rule — "keep N days, send the rest to region X"; and where the fleet is fed. Per operation: when it must arrive, which sets its cost. Per offer: yes or no. That is under ten economic decisions a week for three regions. The lesson from Neptune's Pride, as I recall it, is that a three-way spend on each production cycle is enough economy to carry a game lasting weeks.

**Deliberately left out:** stock per settlement (already set aside); population, food, energy and morale; research goods; ore grades, refining and manufacturing chains; a player market and stale prices, until there are human traders to be stale about; currency and taxes; transport capacity as a bar figure; fuel tanks per ship; depletion of deposits; route editing.

### 8.2 Numbered recommendations

**R1 — Upkeep: every point of strength burns propellant every day, more under way than in dock.** Illustrative values 0.2 and 0.3. The scenario's figures barely move (Home's 9 points draw 1.8 of its 4 a day), but the 10 a day of surplus now supports about 50 more points and no more. *Benefit:* a ceiling on strength that follows territory rather than age (H5); wars that can end in exhaustion (D11); sieges, blockades and escorts that cost something each day; a garrison that eats part of what it guards (scenario 9); a price on the slow dark approach (D27); a weekly question of where the fleet is fed. *Cost:* S — forces become contributors to a pool's rate. *Depends on:* R4, rule (a). *Validate:* experiments 2 and 4. *Confidence:* high on the principle, low on the values.

**R2 — A storage limit on every pool, and plunder is half of what is stored.** A limit of 14 days of throughput makes D12 true by construction: plunder can never exceed a week. *Benefit:* bounds hoards, bounds plunder, keeps D22 binding at every empire size, makes idleness visibly cost something (a D24 opportunity: "Home stores full in two days"), blunts transfers to a main account (D16), and explains the mockup's "42%". Tankage becomes a materials sink that competes with strength (EC-5). *Cost:* S, one constant per pool; overflow could nag, so keep the limit in weeks and let the policy dial spend the surplus. *Depends on:* nothing. *Validate:* experiment 2. *Confidence:* medium-high.

**R3 — Charge the total, in tenths, and show thrust as an arrival time.** Round strength × Δv ÷ 940 once, to a tenth. A moon hop for the Home Squadron then costs 0.8 and not 0. In the order composer the player drags the arrival time and reads the cost. Settle the exponent with a table before S1.3 fixes it in tests (9B). *Benefit:* the game's economic idea appears in week one, and the cost on the screen is the cost charged. *Cost:* S. *Depends on:* nothing; do it before S1.3. *Validate:* experiments 3 and 5. *Confidence:* high.

**R4 — Write the six missing rules (EC-6) into MvpPlan 9–10 before S4.1.** *Benefit:* the player can plan with public rules, and D12 becomes checkable. *Cost:* S, an hour of design. *Depends on:* the owner. *Validate:* S5.1 can then reproduce every figure. *Confidence:* high.

**R5 — Retune the Ruler's Desk so supply bites inside the fortnight.** With Home at 60, a lost V-7 never reaches act-by; that needs a start below 56, and a start of 36 runs dry. Try 48: an on-time V-7 raises no alarm, a lost one fires the warning on day 2 and reaches act-by on day 7, two days before V-8. Give the Pale something Home needs or something worth honour (R6), and state Farpoint's worth. Let the trader reach Home, or drop "buy" there. *Benefit:* a fortnight in which a lost convoy is a decision. *Cost:* S — data. *Depends on:* R4. *Validate:* experiment 1. *Confidence:* high.

**R6 — Adopt 8.1 as the proposal for open question 11.** *Benefit:* an economy the player can hold in the head and one developer can balance. *Cost:* M, mostly design. *Depends on:* the owner; R1, R2. *Validate:* experiments 2 and 4. *Confidence:* medium.

**R7 — The development policy is one dial and one supply rule per region, read from one ledger screen.** *Benefit:* the smallest thing that gives the ruler an economic verb and a way to say "from now on"; it fills the open item in 5.3. *Cost:* M — one screen, two orders. *Depends on:* R6. *Validate:* the second playtest. *Confidence:* medium.

**R8 — Subsistence near, surplus far.** Every home has thin ice and can always run. The trader sells propellant everywhere at a punitive fixed rate. New neighbourhoods open *outward*, on richer ice, so the latest arrivals sit nearest the best propellant and the veterans need them as suppliers. A ten-point raid across 40 light-minutes burns 113 propellant there and back at 1 g, or 36 at 0.1 g with 40 days in flight; unless half of a young home's limited store is worth more than that, buying beats raiding. *Benefit:* nobody can be starved out, and newcomers arrive as wanted trading partners rather than farms. *Cost:* S — layout and one rate. *Depends on:* questions 1 and 7. *Validate:* experiments 2 and 4. *Confidence:* medium.

**R9 — Everything that changes hands moves by convoy, convoys pay their propellant, and captured cargo is kept.** No instant gifts, trades or purchases, the trader's included. *Benefit:* closes EC-10, taxes funnelling physically, and makes raiding a livelihood for the weak. *Cost:* S–M. *Depends on:* R4, rules (a) and (e). *Validate:* experiment 4. *Confidence:* medium-high.

**R10 — Great works and per-age honours measured as flows.** Honour what was delivered or built during the age, not what is held. *Benefit:* an endless sink that buys standing rather than strength, and honours a newcomer can win. *Cost:* M, later. *Depends on:* question 12. *Validate:* not before there are several humans. *Confidence:* medium.

## 9. Alternative solutions

**A. Nothing drains the economy (EC-1).**

| Option | For | Against |
|---|---|---|
| A1 Upkeep on strength | Self-limiting; creates exhaustion and holding costs; one rate | A negative number on the bar; favours the defender further |
| A2 Storage limits | Bounds hoards and plunder; trivial to build | Does not bound strength; can nag |
| A3 Decay of strength with age | Bounds everything | The game takes things away and the player decides nothing |
| A4 Great works as a voluntary sink | Positive, social, endless | Voluntary: the strong need not disarm |
| A5 Seasons or a partial wipe per age | Certain | Set aside with D17, and I see no new reason to reopen it |

I would choose A1 and A2 together now, and A4 later.

**B. Fast against cheap is rarely a decision (EC-2).**

| Option | Home–Vesper per point, 1 g / 0.3 g / 0.1 g | The Pale | Verdict |
|---|---|---|---|
| B1 Linear, with R1 and R3 | 4 / 2.2 / 1.3 | 15.5 / 8.5 / 4.9 | "Propellant = strength × AU ÷ days"; legible; decisions still mostly deadline-driven |
| B2 Quadratic in Δv, scaled to the same 4 | 4 / 1.2 / 0.4 | 60 / 18 / 6 | Distance costs propellant, not only time; 1 g to the frontier is a luxury; steeper to learn |
| B3 The rocket equation | — | — | Truest and what D22 hints at; a wall rather than a slope; hardest to explain |

I would choose B1 for the MVP because the player can predict it, and tabulate B2 beside it before the tests are written.

**C. What the far frontier is for (EC-9).** C1, a bulk feeder (the present proposal): simple, but either home depends on it or it does not matter. C2, a self-sufficient forward base that feeds the fleets stationed there and sends home trophy cargo: a loss costs surplus and standing, never subsistence. C3, a third stocked good needed for advanced builds: familiar, but more machinery and a ready-made cartel target. I would choose C2.

## 10. Validation experiments

1. **The fortnight ledger** (done here in a hundred lines of Python; repeat on every retune). Pass: one lost convoy reaches act-by inside the run, and a 1 g sortie by the main squadron is affordable but felt.
2. **A two-year headless run** on the S4.1 pool code, veteran against a newcomer who joins at month 21, with and without R1 and R2. I would change my mind about upkeep if distance costs alone kept the veteran's deployable strength in the newcomer's neighbourhood under about three times the locals'.
3. **Playtest logging.** Add to `Choices.csv` the thrust chosen, the alternatives offered and each pool's lowest reserve. If more than four moves in five use one thrust, D22 is not producing decisions. If the owner splits them with the pools as they are, EC-2 is wrong in practice.
4. **A paper cartel, one evening.** The design partner fences eight bodies; the owner plays the newcomer; once with no upkeep, once with R1. Count the bodies held at break-even; if upkeep does not shrink the fence, R1 fails at its main job.
5. **Week one on paper, one hour.** List every economic choice in D23's timeline and its alternative. Fewer than three real trade-offs means the first week needs R3 and R8.

## 11. Scorecard

| Dimension | Score | Rationale | Confidence |
|---|---|---|---|
| Economy | 2 | Two sound foundations (D21, D22); goods, sources, sinks and half the rules are undefined, and the only numbers produce no scarcity. | High |
| Long-term progression | 2 | Nothing bounds accumulation in a world without resets; ages and honours are a frame with no content yet. | Medium-high |
| Strategic depth | 3 | The link between speed, propellant and visibility, and reserves in days, promise real depth; today's numbers make most of the choices forced or free. | Low-medium |
| Multiplayer fairness | 2 | A newcomer's survival is protected and their relevance is not; holding, harassing and funnelling are free. | Medium |
| Respect for player time | 4 | Regional pools keep the economy off the desk; fleetsave and overflow are the risks. | Medium |
| Single-developer feasibility (economy only) | 4 | Lazy rates and two goods are cheap; every recommendation here is a rate, a limit or a table. | Medium |
| MVP effectiveness (economy only) | 2 | The scenario cannot run short in 14 days and no frontier move can finish; it will not test H6. | High |

## 12. Disagreements I expect

- **The warfare seat: upkeep freezes the map.** Defence is already favoured (dug in, slow sieges, home endures); charging the attacker by the day may end offensives. This is the strongest objection. D11 already chose exhaustion as the way wars end and the under-way rate is the dial, but it needs the paper cartel test.
- **The onboarding and interface seats: limits and upkeep are negative feedback.** A full store nags like a mobile timer, and a number that falls while you sleep reads as punishment. Fair; hence limits in weeks and a surplus the governor spends.
- **The realism seat: linear Δv is not rocketry.** True, and D22 says so. I value a rule the player can predict over a truer one, until a table shows the linear rule cannot make frontier choices.
- **The social seat: two goods are too few for trade.** A market wants many goods and price news as slow as light. That may be right for year two; the first economy should be one a single developer can balance.
- **The production view: the MVP does not test the economy, so leave its numbers alone.** Risks 1–5 are indeed elsewhere. But R3, R4 and R5 are constants and an hour of rules, and without them the fortnight cannot say whether waiting on a convoy is more than waiting.
