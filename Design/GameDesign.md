# Vector:Zero — Game Design

The design of Vector:Zero, as far as it has been decided. `AGENTS.md` says how the code is written; this document says what is built.

**How to read it.** Every statement is in one of three states, and the document keeps them apart:

- **Decided** — the owner has decided it. The reason is given in a line or two.
- **Open** — not decided yet. A proposal that is waiting for an answer is open.
- **Set aside** — considered and not chosen, with the reason, so that it is not argued again without new evidence.

Most sections are still empty. An empty section is an open question, not an oversight.

## 1. The game in a paragraph

Vector:Zero is a 4X space MMO: a strategy game in which many players share one universe and each grows an empire from a single settlement (see the glossary for both terms).

The player rules a space empire that begins as one small outpost. The universe obeys real physics, so nothing travels faster than light, and that includes news and orders: a message to a distant station takes as long as light takes to get there, and the answer takes as long to come back. The further an empire spreads, the older its ruler's knowledge of it becomes. A distant outpost can be lost before its owner hears of it, and a fleet can arrive where its target used to be. The game is slow by design, and nothing in it should require a player to act in the middle of the night.

This is the concept as the owner stated it on 3 December 2026.

### Pillars

**Decided (D8). Nothing is fixed.** The owner holds no statement in the concept as untouchable: every starting point may be traded away if the result is a better game.

**Open — working practice: two design goals in place of pillars.** Two statements have guided the decisions so far, and they stay in use as the tests a proposal is held against. They are goals, not laws: a proposal may trade against one, and when it does it says so and says what the trade buys.

1. Nothing in the world travels faster than light: orders, reports, doctrine changes, treaties and trades. What players say to each other is free (D15).
2. A player never has to act urgently at night.

**Risk noted in review.** With nothing fixed, successive decisions can pull the game in different directions. D1, D3 and D5 already lean on the first goal, so trading it away later would reopen them.

## 2. The player's experience

Mostly open. Still to cover: what a visit contains, a day, and the arc from outpost to empire.

### 2.1 The visit

**Decided (D10).** A normal visit takes **5–10 minutes, a few times a day, at any empire size.** This is a target the rest of the design is measured against: growth may change what a visit contains, not how long it takes.

### 2.2 The first day

**Decided (D23). Fast near, slow far.** Nothing is sped up for a newcomer; distance alone sets the pace. Work at the player's own outpost takes minutes, a trip inside the neighbourhood takes hours, and anything beyond takes days.

**Why.** It gives a busy first session with no artificial rule, and it teaches the game's central idea by itself: the further away, the slower. The game slows as the empire grows, and the player turns from a hands-on commander into a distant ruler.

**What it costs.** There has to be enough to do at the outpost itself, and the first building times have to be tuned short.

**How it plays.** At 19:00 the player founds an outpost; the sensors show the neighbourhood live, with every delay under three seconds. By 19:10 the first mine is working and a survey ship leaves for the next moon, to arrive at 22:45. At 19:20 an AI trader's offer arrives and is accepted, and the player closes the game after 20 minutes with two things in flight. At 22:50 the survey reports ice, and the player orders a settlement ship that is ready by morning. On day 3 a raider scout is sighted two hours out: the first situation and the first standing answer. In week 2 the first expedition reaches another neighbourhood, and its report arrives 40 minutes old: the first taste of the delay.

**Set aside: slow from the first minute.** With buildings that take hours and a first ship that takes days, a newcomer taps twice, waits and does not return.

**Set aside: a sped-up tutorial**, with instant builds or free skips. It teaches a pace the game then takes away, and it would be the first artificial rule in a design that has none.

### 2.3 The empty visit

**Decided (D24). The digest carries opportunities beside situations.** A situation needs a decision. An opportunity is optional and worth doing: a body to survey, a trade on offer, a distant region to point a telescope at. A visit with no news then takes a minute and still offers something. "All quiet" is allowed to be a good answer in a slow game.

## 3. The universe

### 3.1 Scale and clock

**Decided (D1).** The game takes place in **one star system, at true scale, in real time**. Distances are real distances, light takes exactly as long to cross them as it really does, and one second of game time is one second of real time. Nothing is compressed.

What that means for the delay on a message, one way. The figures are those of our own Solar System, used here as a yardstick; the game itself is set in an invented system (3.3). An AU, or astronomical unit, is the distance from the Sun to the Earth, about 150 million km.

| Distance | Example | One-way delay |
|---|---|---|
| 384,000 km | Earth to Moon | 1.3 seconds |
| 1 AU | Sun to Earth | 8 minutes |
| 0.4–2.7 AU | Earth to Mars, nearest to farthest | 3–22 minutes |
| 5.2 AU | Sun to Jupiter | 43 minutes |
| 30 AU | Sun to Neptune | 4.2 hours |
| 100 AU | the scattered bodies beyond the Kuiper belt | 14 hours |
| 1,000 AU | the most distant known minor planets | 5.8 days |
| 2,000 AU and up | the inner edge of the Oort cloud | 12 days and up |

**Why.** "Almost real time" is literally true and needs no invented rule. The delay grows by itself as an empire spreads outward: seconds around the first outpost, hours among the outer planets, days beyond them. And everything in a star system orbits, so targets really do move.

**What it costs.** The universe is one sun's realm, not a galaxy. And at these distances ships are far slower than light; what that does to the game is worked out under ship movement (3.2).

**"To start with."** The owner chose this as the starting scale. Whether and how the universe later grows beyond one system is open. One candidate that keeps every rule intact is a multiple-star system whose suns are light-hours to light-days apart.

**Set aside: many stars on a compressed clock** (for example, one light-year per real hour). Inside a star system everything would become instant, nothing would orbit in a way that matters, and "real physics" would shrink to a delay rule between stars.

### 3.2 Ship movement

**Decided (D2).** Ships thrust for the whole journey: they accelerate to the midpoint, turn round and brake to arrive. The drive that makes this possible is fictional, but the motion obeys real physics. **The standard thrust of a warship is 1 g**, the acceleration of gravity on Earth. D22 (6.1) makes that the maximum: a ship may fly at lower thrust to save propellant.

Travel time is `2 × √(distance ÷ acceleration)`, so it grows with the square root of the distance: near journeys take hours and far ones take weeks, not years. At these thrusts the Sun's pull is small beside the drive, so a flight path is close to a straight line aimed at where the target will be on arrival.

| Journey at 1 g | Ship | Light, for comparison |
|---|---|---|
| Earth to Moon | 3.5 hours | 1.3 seconds |
| Earth to Mars, nearest to farthest | 2–5 days | 3–22 minutes |
| Sun to Neptune (30 AU) | 16 days | 4.2 hours |
| 100 AU | 29 days | 14 hours |
| 1,000 AU | 3 months | 5.8 days |

**Why 1 g.** It is a figure anyone can feel (the crew stands as on Earth), and planet to planet in days suits a game that is checked a few times a day: an expedition is this week's project.

**Open: ship classes.** Proposed and not yet decided: classes spread around the standard, with freighters slower (around 0.1–0.3 g, so that trade routes take a week or more and matter) and couriers and drones faster.

**Known risk, answered.** A moon hop of 3.5 hours fits inside a night's sleep. Slow sieges (7.2) are the answer: a fleet can arrive overnight, but no settlement can fall in less than 24 hours.

**Set aside: today's rocketry.** Coasting transfers between planets take months (about eight to Mars), which is too slow even for a slow game. Coasting may return as a deliberate slow mode; see 4.1.

### 3.3 The system: an invented one

**Decided (D4).** The game is set in **an invented star system**, not in our own Solar System. The laws are real; the place is not. Bodies still orbit as real bodies do (D1).

**What it buys.** The layout can be designed for play: where the bodies are, how far apart the regions lie, how much room there is for players. There is no Earth to explain. And the growth beyond one sun that D1 leaves open can be designed in from the start.

**What it costs.** Players lose the distances they already know (that Mars is far and Jupiter farther), so the game has to teach its own geography. The system has to be designed or generated, which is work our own Solar System would have given for free. The risk noted in review: "real physics" is easiest to believe in the real place, so the invented system has to look and behave plausibly.

The Solar System figures in this document remain as a yardstick only, and the Solar System setting of the mockup (4.2) is an illustration.

**Open: what the system looks like.** How many suns, how many bodies and of what kinds, how the regions are spaced, whether it is designed by hand or generated, and whether every universe shares one layout. D17 now sets one requirement: the system is made of neighbourhoods, clusters of bodies light-seconds apart that lie light-minutes and days of flight from each other, and more of them open as the population grows. Proposed and not decided: a multiple-star system whose first sun is the starting region and whose other suns, light-hours to light-days away, are the later growth.

### 3.4 Which physics is kept and which is cut

**Decided (D28).**

Kept:

- Signals at the speed of light (D1).
- Bodies that orbit as real bodies do (D1, D4).
- Flight under continuous thrust, and its cost in propellant (D2, D22).
- Brightness: what a ship burns is what others see (D27).

Left out:

- **Gravity acting on ships.** No slingshots and no orbits for ships; paths are straight.
- **The third dimension.** The system is flat.
- **Relativity.** The speeds reached are too low for it to matter.
- **Bodies blocking signals.**
- **Lost, jammed or intercepted messages.** A message that is sent always arrives. This may return later as a feature.

**Proposed, not decided: a test for adding physics later.** A physical rule is added only if it can be explained to a player in a sentence, creates a decision for the player, and is cheap for the server to work out for everyone.

## 4. Information

Mostly open. Still to cover: where the player observes from, what can be observed, how messages travel, and how the screen shows knowledge of different ages.

### 4.1 Two kinds of fog

**Decided (D3).** D1 and D2 together make ships far slower than light near the sun and less so far from it, and the owner accepts what follows: the game has two regimes, with no special rule separating them.

- **Near home, the fog comes from detection.** News crosses the inner system in minutes and a fleet needs days, so an attack that is detected is seen long before it arrives. What a player does not know is what they failed to spot. It is a naval war with radio.
- **Far out, the fog comes from the delay itself.** At 1,000 AU light needs about 6 days and a 1 g ship about 3 months; the news is no longer far ahead of the fleet, and a ruler's picture of the frontier is days old. It is the age of sail. "An outpost destroyed without its owner knowing" is most true here.

**Decided (D27). Brightness: what a ship burns is what others see.**

- A ship burning hard is seen from very far away.
- A ship burning low is seen from a middle distance.
- A ship coasting with its drive off is seen only up close.
- Larger sensors see farther.
- A sighting shows that something is there and how hard it burns, not whose it is.

**Why.** It is true to physics and it fits D22: fast is expensive and visible, slow is cheap and dim. Hiding becomes a choice with a price.

**What it costs.** Three levels of visibility and the reach of sensors have to be tuned.

**How it plays.** A raider is 0.5 AU from a player's mine. Burning at 1 g, the raider arrives in 2 days and is watched the whole way. Burning low far off and then coasting, the raider needs 3 weeks, and the player sees nothing until the raider's drives light to brake, about an hour out. Surprise costs the attacker three weeks. And if the target was a convoy that changed course in the meantime, the coasting raider arrives at empty space.

**Set aside: a fixed radius**, inside which everything is seen. It is the simplest to build, but hiding stops being a choice and the link between speed, propellant and stealth is lost.

**Set aside: everything visible**, on the strict view that there is no stealth in space. It would remove the near-home fog of D3 and put every ship in the universe on every map.

**Open.** The distances for each level; how a sighting becomes an identification; how visible a settlement is; and sensors as things a player builds and places.

### 4.2 The screen

**Open.** The owner supplied a mockup of the main screen on 3 December 2026 as the intended direction: [Mockups/MainScreenMockup.png](Mockups/MainScreenMockup.png). It carries a different working title and is set in our Solar System; neither is part of the design. It is not decided in detail. What it shows:

- A **digest of reports** is the first tab, ahead of the map, sorted by priority.
- Each report states **when the event was observed, when the report was received, and its source**.
- **Uncertainty is shown as such**: a range of contacts ("3–5"), a probability on the identification, "target unconfirmed", and on the map an observed contact, a separate predicted position and a cone of uncertainty.
- A **decision panel** offers a few responses, each with its cost, its duration and its trade-off, beside tabs for a draft order and for standing orders.
- A **draft order states its communication delay** before it is sent.
- A **timeline** along the bottom shows arrivals, completions, predicted encounters and pending orders over the coming weeks.

The mockup's figures fit D1 and D2: a 19-minute delay is an inner-system distance, and a 7-day convoy from the Moon to Vesta fits a freighter at about 0.3 g.

Points raised in review, all open:

1. **It shows the easy case.** A 19-minute delay against a threat 14 days away does not matter. The same layout has to work when the report is days old and an order would arrive after the event. A second mockup of a far-frontier situation is the test.
2. **No time controls.** The mockup's "Normal Time" suggests pausing or speeding up, which a shared real-time universe cannot have (D1). How the clock is shown (real time, fictional calendar, or both) is open.
3. **Earliest confirmation is missing.** An order needs the delay to arrive, time to be carried out, and the delay again before the player knows it worked. That last figure is the one unique to this game.
4. **The resource bar implies one stockpile, known instantly.** Answered by D21 (6.1): there is one pool per region, and the bar shows the pool of the region in view. How it shows the age of a far region's figures is still open.
5. **The player's own position is not on the map.** Delays are measured from the seat of command (4.3). Proposed: mark it, and scale the map in light-time as well as in AU.
6. **Density.** The layout is desk-sized. On a handheld it has to collapse into a sequence: report, map, decision.

### 4.3 The seat of command

**Decided (D5).** The player is in exactly one place at a time: the **seat of command**, which is either a settlement or a ship. Every report travels to the seat and every order leaves from it, and every delay is measured from where the seat is at that moment. The seat can move, and moving takes real travel time (3.2). A ruler aboard a ship commands from the ship.

**Why.** "Where should the ruler be?" becomes a decision only this game can offer. A ruler whose war is 5 light-hours from home waits 10 hours for every order and its answer. After 16 days of travel the frontier answers in seconds, and the news from home is 5 hours old. It costs little over a fixed capital, because the delays change all the time anyway as everything orbits.

**Set aside, for good: several seats to switch between.** A player who looks through the eyes of a far outpost and then gives orders from home has carried the news faster than light in their own head. One player has one point of view.

**Decided (D6). Losing the seat does not eliminate the player.** Command passes to a successor seat the player named in advance. During the gap the empire runs on its standing orders. The player then resumes with only what the successor seat knew. A strike on the ruler is a real strategy, and it does not end months of play.

**Open.** How long the gap lasts, what happens when no successor was named, whether a seat can be captured as well as destroyed, and how exposed a travelling seat is.

### 4.4 The decision panel and doctrine

Decided with D7 (5.1): the responses offered in the decision panel and the standing orders of the mockup are one system. Near the seat the player picks a response; far away the local commander applies the response the player made standing.

## 5. Command

### 5.1 Doctrine

**Decided (D7).** Forces that an order cannot reach in time act on **doctrine: the player's own answers, made standing.**

- The game recognises a fixed catalogue of situations (for example: raiders sighted, supply running low, outnumbered) and offers a few responses to each, every response with its cost and its trade-off.
- Near the seat, where an order can arrive in time, the situation comes to the player and the player chooses.
- The player can make a choice the standing answer for a region.
- Where an order cannot arrive in time, the local commander applies the standing answer, and the report says which answer was applied.

**Why.** It works on a touch screen, the hands-on early game teaches the options, and every outcome traces back to a choice the player made, so a loss is the player's and not the game's.

**What it costs.** A player can only do what the catalogue contains. The catalogue is where the depth has to come from, and designing it well is the work.

**How it plays.** On day 1, raiders approach the first mine, close to the seat. The player chooses "pull the freighters out, hold with the guard" and makes it standing. In week 6 a mine 5 light-hours away sights raiders at 02:00. An order could not arrive before 12:00, so the commander applies the doctrine on the spot. At 07:00 the player reads: "Raiders sighted 02:00. Your doctrine applied. Guard lost, freighters safe." The player then decides whether the doctrine was right and changes it for next time.

**Set aside: free scripting.** Letting players write their own if-then rules is the most expressive option, but it turns the game into programming, is awkward on touch and hard to debug, and ends with players copying the best script from a forum.

**Later, not decided: commanders with character.** Admirals and governors with temperaments of their own could be layered on top of doctrine as flavour. As the base they were not chosen: when a commander's own judgement fails, it feels like the game's fault, and a believable commander is the hardest thing in this design for one developer to build.

**Open.** The catalogue of situations and responses; how a standing answer is scoped (a region, a commander, the whole empire); thresholds inside an answer ("withdraw when outnumbered two to one"); what happens when no doctrine covers a situation; and missions a force carries out on its own initiative, such as patrol, escort or raid.

### 5.2 Direct orders

Open.

### 5.3 Regions and governors

**Decided (D9).** A large empire is ruled through **regions**. A region is a group of settlements and forces under a **governor**, who sits at one of those settlements. The governor applies the player's doctrine (5.1) and a development policy the player sets for the region.

What the player hears depends on distance. A near region reports every event. A far region sends a summary, and detail costs a round trip. Distant knowledge is therefore not only older but coarser.

**Why.** The player rules a handful of regions, not dozens of settlements, and the summaries keep the reading short however large the empire grows.

**What it costs.** It is another layer to design. And it sets a requirement: a governor has to be at least as effective as managing by hand, or players will manage by hand anyway.

**How it plays.** A morning in month 3, with 30 settlements in 3 regions. The home region shows three live situations the player decides. A region 20 light-minutes away shows one situation an order can still reach, offered with responses; doctrine handled the rest. A region 5 light-hours away sends one summary ("yesterday: two raids handled, one mine lost, output 92%") and one request from its governor for reinforcements. That is about six items, the same as in week 2 with five settlements.

**Set aside: a hard cap on attention**, such as a fixed number of orders a day. It is an artificial rule in a game built on physics, and players resent being told they may not act.

**Set aside: no structure**, leaving the delay alone to discourage distant management. The best way to play would become queueing dozens of delayed orders a day, and when the tedious way is the best way, players do it and hate it.

**Open.** How regions are formed and changed, given that bodies orbit and drift apart; what a development policy contains; at what distance reports turn into summaries and what a summary holds; what a governor may ask of the player; and whether a governor's settlement serves as the successor seat (4.3).

## 6. The four Xs under delay

Mostly open. Still to cover: exploring, expanding and fighting.

### 6.1 Resources

**Decided (D21). One pool per region, real convoys between regions.** The settlements of a region are light-seconds apart, so they share one stock, and hauling inside the region is automatic. Between regions, goods travel in real freighters that take days, show on the map and can be raided.

**Why.** The logistics that matter stay physical, and the bookkeeping stays at the level the player already rules at (D9). It also settles what the mockup's resource bar shows (4.2): the pool of the region in view.

**What it costs.** A single mine cannot be starved by itself, and the design has to say what a hostile fleet inside a region does to its flow.

**How it plays.** A far region ships propellant home once a week, 11 days in flight at freighter thrust. If raiders take a convoy, the digest shows "home supply at risk: reserve 18 days".

**Set aside: a stock in every settlement**, with all goods moved by freighter. It is the most physical option, but thirty stockpiles and dozens of routes are the tedium that regions were chosen to remove.

**Set aside: one stockpile for the whole empire.** Goods would cross light-hours instantly in a game where even news cannot, and convoys, supply lines and raiding would disappear.

**Decided (D22). Speed costs propellant.** 1 g is the most a warship can do, not what it must do (this refines D2). A ship can fly at lower thrust and burn far less, so every journey is a choice between fast and expensive or slow and cheap. Propellant is the strategic resource.

**The physics behind it.** A ship that accelerates to the midpoint and brakes changes its speed by `2 × √(distance × acceleration)` in total. At a tenth of the thrust the journey takes about three times as long and needs about a third of that change in speed, and the propellant a rocket needs falls faster still. How steep the cost curve is in the game is a tuning matter.

**Proposed with D22, not separately decided.** Propellant comes from the icy outer bodies, which gives a real reason to expand outward into the delay. A ship that burns briefly and then coasts would be the cheapest and the darkest way to travel (4.1).

**Open.** Which goods exist besides materials and propellant; where each comes from; what a hostile fleet does to a region's flow; how convoys are set up without becoming a chore; and the propellant cost curve.

## 7. The MMO

Mostly open. Still to cover: persistence, other players, newcomers and absence.

### 7.1 What a player can lose

**Decided (D11). The frontier is at risk; home endures.** Outposts and whole regions can be raided, captured or destroyed. A player's home settlement can be besieged and plundered, but it is never taken from them. A player risks exactly what they chose to extend, and can always rebuild.

**What it costs.** An enemy can never be removed for good, so wars end in exhaustion or in peace, not in victory. That bears on what winning means (open question 12).

Two rules, decided with D11, make a loss the player did not see feel fair:

- **Every loss was a risk the player was shown.** Each settlement displays its warning time and how long help needs to arrive. When help is slower than the warning, the settlement is marked **exposed** before anything happens.
- **Every loss tells its story.** The last transmission always reaches the player: what was seen, which doctrine was applied, and what it saved.

**How it plays.** In week 8 the player founds an outpost 5 light-hours out. The screen marks it "exposed: no sensor cover, help 12 days away", and the player accepts that. On a Tuesday at 02:00 raiders arrive with their drives off. At 07:00 the player reads the last transmission: "Unknown ships at 40,000 km, no drive signature. Doctrine applied. Crew away in the tender. Transmission ends." Three weeks of building are lost. The crew is saved, home is untouched, and the player does not know who did it.

**Decided (D12). Yardstick: one bad night costs at most about a week of progress.** This is a tuning target, not a rule of the game: the numbers behind raids, sieges and plunder are set so that it holds.

**Set aside: everything can be lost.** It gives the highest stakes, but the strong eat the weak and casual players leave after their first bad night.

**Set aside: nothing permanent.** Nobody would quit over a loss, but "outposts can be destroyed" would leave the concept and the fourth X with it.

**Open.** What "home" is exactly and whether it can move, and how it relates to the seat of command (4.3), which travels; what plunder and capture take; how progress is measured against the one-week yardstick; and whether an attacker can stay unidentified, as in the example.

### 7.2 The night

The goal is that a player never has to act urgently at night (1). Far from the seat the delay achieves it unaided: when the news is five hours old and an order needs five more, being awake changes nothing. Near home it does not, because a neighbour 400,000 km away arrives in 3.5 hours (3.2).

**Decided (D13). Slow sieges.** No settlement can fall in less than 24 hours of assault, and larger ones take days. Ships and convoys can still be lost quickly, and doctrine decides their fate.

**Why.** Every assault lasts a full day, so it always includes the defender's waking hours, whatever their time zone. It needs no artificial rule, because a dug-in settlement is hard to take. And a siege that lasts pulls allies and relief fleets into the fight.

**What it costs.** There are no lightning strikes on settlements, and an attacker has to hold position for a day or more, exposed to relief forces.

**How it plays.** The player goes to sleep at 23:00. At 02:00 a neighbour lights their drives, and the player's sensors see it at once. At 05:30 the fleet arrives; doctrine holds the guard and docks the freighters, and the siege clock starts. At 07:00 the player wakes to "Outpost under assault since 05:30. It cannot fall before 05:30 tomorrow." The home squadron is 3.5 hours away, so relief can arrive before noon. The night cost nothing that being awake would have prevented.

**Decided (D14). Starting values.** 24 hours for the smallest outpost; several days for a developed settlement. Both are provisional until a prototype has tested them.

**Proposed, not decided: quiet hours.** The game holds its alerts until the player's morning.

**Set aside: chosen windows**, in which a defender sets the hours when their settlements can be finished off. It is the strongest protection, but it is an artificial rule in a game built on physics, and attackers resent fighting on the defender's clock.

**Set aside: no extra rule.** Doctrine and bounded loss alone would leave the night raid as the best raid, and players would set alarms.

**Open.** What happens during a siege and what each side can do; how its length grows with the size of the settlement; after how long a home is plundered; what relief does to the siege clock; and quiet hours.

### 7.3 Talk outside the game, and second accounts

Two allies in a voice chat are a faster-than-light radio, and a second account placed beside a rival is a free spy post. Neither can be prevented, so the design takes a position on both.

**Decided (D15). Words are instant; deeds obey light.** Players talk freely, in the game and outside it. The server guarantees that everything in the world still travels at light speed: orders, reports from a player's own forces, doctrine changes, treaties and trades.

**Why.** It is an honest rule that can actually be enforced. And it makes a local ally the natural cure for lag, which gives the MMO its social heart: a large empire needs friends who live where it cannot reach in time.

**What it trades away.** This trades against the first design goal as it was first written: between humans, news is instant. Only forces stay bound, and the goal is restated to say so (1).

**How it plays.** An ally lives near the player's far region, 5 light-hours from the player's seat. At 02:00 the ally sees raiders heading for the player's mine and sends a message at once. Even if the player is awake, an order sent at 02:05 arrives at 07:05; the raiders arrive at 02:30, and doctrine has already acted. The early news bought nothing. What changes the outcome is the ally sending their own squadron at 02:05, which arrives at 05:35.

**Set aside: fighting it**, by delaying in-game messages and forbidding sharing. It cannot be enforced, and honest players would get slower messages while everyone else used a chat program.

**Set aside: ignoring it.** Players would find the holes, and the rules would stop meaning what they say.

**Decided (D16). Second accounts are forbidden by rule and made weak by design.** The rule is one account per person per universe. A hobby project cannot police that, so the design carries the weight:

- A newcomer does not choose where they start, so nobody can place an account beside a rival.
- A home sees only its near surroundings.

This matters because "home endures" (D11) would otherwise turn a second account into a spy post that can never be removed.

**Open.** What the game offers allies, such as shared sensor pictures, and at what speed; the form of in-game chat; how treaties and trades travel; how far a home sees; how start locations are assigned; and transfers of goods between accounts (with resources, open question 11).

### 7.4 Persistence and population

**Decided (D17). One persistent universe that grows.** The universe never resets. Newcomers arrive in groups in a fresh **neighbourhood**: a cluster of bodies light-seconds apart, such as the moons of a giant planet. Neighbourhoods lie light-minutes apart and days of flight from each other.

**Why.** Distance protects newcomers with no walls and no special rule, and everyone in a group starts level, with neighbours to talk to. The slow far-frontier game, which takes months to reach, can actually happen. Only this game can do it, because here distance really isolates.

**What it costs.** There is no clean ending, so winning needs another meaning (open question 12). Balance mistakes stay in the world. Inactive empires need a rule.

**How it plays.** In month 0 the universe opens with one neighbourhood. In month 2 it is full, and a second opens 40 light-minutes away, about 6 days by ship. A newcomer there in month 3 has neighbours who all started within weeks. The veterans can raid after a week's flight, but they cannot remove the newcomer (D11), cannot take anything in under 24 hours (D13), and would rule from 40 minutes away.

**Absence.** An empire whose owner is away runs on its doctrine and its governors (5.1, 5.3). The details are open.

**During development** test universes are wiped as needed. Persistence is the target for the finished game.

**Set aside: seasons**, in which a universe ends after some months with a ranking and restarts. They give a clear winner and a level start, but the months-long expeditions that make this game different would barely begin before the reset, and players who fall behind leave, so every season ends half empty.

**Set aside: many separate universes**, opened one after another. They split a small population into rooms that cannot reach each other, and old universes slowly die.

**Decided (D18). The universe works with a single human player and scales up from there.** The floor first proposed was 20 players; the owner set it lower, because at the beginning there may be one. **AI-run empires fill the places that humans do not.**

**What follows.** The game has to be fun for one human among AI empires. That is also good news for building it: the first playable needs no other humans. The cost is that the AI ruler becomes real work and carries the early experience. D7 set aside commanders who act on their own judgement as the hardest thing here to build, and AI empires must not bring that back through another door.

**Open.** How many places a neighbourhood has (20 is the figure used so far, not decided), and what happens to an empire whose owner never returns.

### 7.5 AI empires

**Decided (D19). AI empires play by the same rules as players.** An AI empire has a home, a seat of command, governors and doctrine, and it obeys the light delay. Its ruler is simple: a preset temperament, such as trader, settler or raider, that picks from the same catalogue of responses a player uses.

**Why.** It is a fair opponent that the same fog can fool. It needs little new machinery, and it exercises every system the human game needs.

**What it costs.** The AI ruler still has to plan expansion and war, which is real work.

**Built in stages.** Raiders and traders come first, because they are all the first playable needs. Full AI empires come after.

**Decided (D20). Two rules for AI empires.**

- **Always labelled.** An AI empire is never passed off as a human.
- **AI homes can fall.** Unlike a human home (D11), an AI home can be conquered for good. That gives players real victories, and it clears places as humans arrive.

**How it plays, for a lone player.** On day 1 the neighbourhood holds the player's outpost and four labelled AI empires: a trader, two settlers and a raider. In week 2 the trader offers metals, and the raider probes the player's exposed mine, where doctrine answers. In month 2 the player besieges the raider's home; after three days it falls, the first conquest. In month 4 a second human joins and takes a free place in the neighbourhood.

**Set aside: environment only**, with raiders and traders spawned by the game and no rival empires. It is cheap, but it gives a lone player nobody to fear, negotiate with or conquer.

**Set aside, for good: an AI that cheats** by seeing everything and acting instantly. An opponent that the delay does not bind breaks the one rule the game is built on.

**Open.** The temperaments and how many AI empires share a neighbourhood; how an AI ruler plans expansion and war; what treaties and trades an AI offers; and what becomes of a conquered AI empire's settlements.

### 7.6 Winning

A persistent universe (D17) in which home endures (D11) has no classic 4X ending. Something has to stand in its place, or a player asks "what am I doing here?" after a few weeks, and a lone player among AI empires asks it sooner.

**Decided (D25). Ages and honours, and a ladder of personal milestones.** The universe is never wiped, but time is divided into **ages**. At the end of each age, honours are awarded in several different categories, such as farthest reach, richest trade, greatest explorer and fastest rise, and they are entered in a permanent **chronicle**. For the first weeks a ladder of personal milestones (first region, first expedition, first conquest) carries a player until there are rivals to compete with.

**Why.** It gives a regular finish line with no reset, and several ways to win, so a newcomer or a trader can take an honour.

**What it costs.** The categories have to be designed with care, because players will chase whatever is honoured.

**Set aside: no winning**, a pure sandbox. It suits a crowded universe with player politics and suits one human among AI empires badly.

**Set aside: a standing ranking** by size, wealth or power. It rewards exactly the sprawl the delay is meant to punish, and a newcomer can never reach the top.

**Later, not decided: great works.** For example, the first alliance to launch a colony ship to a second sun opens that sun for everyone, so that winning grows the universe (3.1).

**Open.** How long an age lasts; the honour categories; the milestones; and what the chronicle records.

### 7.7 Inactivity

**Decided (D26).** An empire whose owner is away passes through three stages:

- **A short absence.** The empire runs on its doctrine and its governors.
- **After 4 weeks away** it is marked dormant. It keeps running, and its home stays protected.
- **After 6 months away** it becomes an AI empire (7.5). It loses the protection of its home and can be conquered, which frees the place. A returning player starts again in a fresh place and keeps their chronicle and their doctrine.

Both periods are starting values.

## 8. Tuning values

| Value | Setting | Status |
|---|---|---|
| Game time against real time | 1 : 1 | Decided (D1) |
| Speed of light | the real one, 299,792 km/s | Decided (D1) |
| Greatest warship thrust | 1 g (9.81 m/s²) | Decided (D2, D22); not yet tested in a prototype |
| Length of a normal visit | 5–10 minutes, a few times a day | Decided (D10) as a design target |
| The most one bad night may cost | about a week of progress | Decided (D12) as a yardstick |
| Shortest siege, smallest outpost | 24 hours | Decided (D14) as a starting value |
| Siege of a developed settlement | several days | Decided (D14) as a starting value |
| Smallest population the game must work with | one human, with AI empires | Decided (D18) |
| Places in a neighbourhood | about 20 | Used in examples; not decided |
| Absence before an empire is dormant | 4 weeks | Decided (D26) as a starting value |
| Absence before an empire becomes an AI empire | 6 months | Decided (D26) as a starting value |

## 9. Risks and the first playable

**Decided (D30). The first playable is an MVP; the paper playtest and the text-only prototype are skipped.** This replaces D29. The MVP is the smallest build of the real game, drawn and playable by touch, that one person can play for two weeks in real time. Five choices for it were decided by the owner (D31): the game starts in month 3 with the empire built; the seat can move but cannot be lost; text is drawn from a DirectWrite atlas; the owner is the only player; and touch is tested on a Snapdragon X-class tablet.

**Decided (D32). The MVP is built to [MvpPlan.md](MvpPlan.md)**, an implementation plan in seven stages. It carries over the scenario and the first catalogue of five situations, which were written for the paper playtest. It also fills one gap in 5.1 with a default the playtest is to confirm: when a situation comes to the player and when the local commander applies doctrine (the "act-by" rule, MvpPlan 2.10).

**Set aside (D30): paper, then text first, then map first** (D29). The owner chose to go straight to the MVP.

**Risk noted in review.** The question of whether the loop is fun (risk 1) is now answered only after an engine draws a map, text and panels, not after a few hours on paper. If the answer is no, more has been built by then. The MVP's build order puts the playable loop ahead of a polished map to shorten that wait.

Risks, the most dangerous first, each with the cheapest test that would retire it. The list is the design partner's:

1. **Commanding by report and doctrine may not be fun.** The whole game is the loop "read a report, decide or set a standing answer, wait, read the outcome". If that feels helpless or dull, nothing else matters. Test: play the loop in the MVP.
2. **The pace may not hold a player.** Nobody knows yet whether a player returns three times a day for weeks. Test: play the MVP in real time for two weeks, with a speed-up switch that exists for testing only, and a log of every visit.
3. **The catalogue of situations and responses may be shallow.** Test: five situations with three responses each in the MVP, with a log of which responses are chosen and which never are.
4. **Old and uncertain information may be unreadable on a touch screen.** Test: the MVP's map of beliefs, played on an ARM64 tablet; the far region of its scenario is the far-frontier case of 4.2.
5. **A simple AI ruler may not be a believable neighbour.** Test: scripted raiders and one trader in the MVP, before any full AI empire.
6. **Working out what every seat knows may be too slow on the server.** Test: a simulation with many ships and many seats, measured.
7. **The whole may be too much for one developer.** Answer: build in stages, each one playable.

## 10. Consequences for the code

Candidates only, for the owner to act on. Nothing here is a rule until it is written into `AGENTS.md`.

- **From D1:** the world spans from metres around a station to more than 10^14 metres at 1,000 AU. A 32-bit `float` holds about seven significant digits and cannot store a position at that scale; world positions need a wider type, and which one is an engineering decision.
- **From D5:** a player has exactly one point of observation. Everything a client is sent has to be worked out on the server from what could have reached that point by that time; the client is never sent the true state of anything else, because a client that holds the truth can be made to show it.
- **From D15:** every deed (an order, a report, a doctrine change, a treaty, a trade) is delivered by the server at light speed. Chat between players is the one channel that is not.
- **From D19:** an AI ruler is given exactly the knowledge a client at its seat would be given, by the same path. It has no access to the true state.

## 11. Open questions

In the order the decisions depend on each other.

1. **The system's layout.** What the invented system looks like, built from neighbourhoods (D17). (3.3)
2. **The seat: details.** The length of the succession gap, the case of no named successor, capture, and the exposure of a travelling seat. (4.3)
3. **Doctrine: details.** The catalogue of situations and responses, how a standing answer is scoped, thresholds, the default when no doctrine applies, and missions a force carries out on its own. (5.1)
4. **Regions: details.** How regions form and change, development policies, where summaries begin, and what a governor may ask. (5.3)
5. **Loss: details.** What "home" is and whether it can move, what plunder and capture take, how progress is measured against the one-week yardstick, and whether an attacker can stay unidentified. (7.1)
6. **Sieges: details.** What happens during a siege, how its length grows with size, plunder of a home, relief, and quiet hours. (7.2)
7. **Alliances and talk: details.** What the game offers allies, the form of in-game chat, how treaties and trades travel, how far a home sees, and how start locations are assigned. (7.3)
8. **The map of beliefs.** How the screen shows what is known, how old it is and how uncertain, near home and on the far frontier. (4.2)
9. **Detection: details.** The distance for each level of brightness, identification, the visibility of settlements, and sensors as things a player builds. (4.1)
10. **Ship classes.** How thrust varies around the 1 g standard. (3.2)
11. **Economy: details.** Which goods exist and where each comes from, what a hostile fleet does to a region's flow, how convoys are set up, and the propellant cost curve. (6.1)
12. **Ages and honours: details.** The length of an age, the honour categories, the milestones, and what the chronicle records. (7.6)
13. **First day: details.** What there is to do at the outpost itself, the first building times, and what counts as an opportunity. (2.2, 2.3)
14. **A test for adding physics later.** Proposed and not decided. (3.4)
15. **Beyond one system.** Whether and how the universe grows later. (3.1)
16. **Design goals.** Whether the two goals stay the tests for later decisions, now that nothing is fixed. (1)
17. **AI empires: details.** Temperaments, numbers, how an AI ruler plans, what it offers, and what becomes of a conquered one. (7.5)

## 12. Decision log

| # | Date | Decision |
|---|---|---|
| D1 | 2026-12-03 | One star system at true scale in real time, as the starting scale. |
| D2 | 2026-12-03 | Ships thrust continuously; the standard warship thrust is 1 g. |
| D3 | 2026-12-03 | Two kinds of fog are accepted: detection near home, delay far out. |
| D4 | 2026-12-03 | The game is set in an invented star system, not our Solar System. |
| D5 | 2026-12-03 | The player has one seat of command, a settlement or a ship, and it can travel. |
| D6 | 2026-12-03 | Losing the seat leads to succession, not elimination. |
| D7 | 2026-12-03 | Distant forces act on doctrine: the player's own answers, made standing. |
| D8 | 2026-12-03 | Nothing in the concept is untouchable; every starting point may be traded for a better game. |
| D9 | 2026-12-03 | A large empire is ruled through regions with governors; far regions report in summaries. |
| D10 | 2026-12-03 | A normal visit takes 5–10 minutes, a few times a day, at any empire size. |
| D11 | 2026-12-03 | The frontier is at risk and home endures; every loss was a shown risk and tells its story. |
| D12 | 2026-12-03 | Yardstick: one bad night costs at most about a week of progress. |
| D13 | 2026-12-03 | Slow sieges: no settlement falls in less than 24 hours of assault. |
| D14 | 2026-12-03 | Siege starting values: 24 hours for the smallest outpost, several days for a developed settlement. |
| D15 | 2026-12-03 | Words are instant; deeds obey light. Players talk freely; everything in the world travels at light speed. |
| D16 | 2026-12-03 | Second accounts are forbidden by rule and made weak by design. |
| D17 | 2026-12-03 | One persistent universe that grows; newcomers arrive in groups in fresh neighbourhoods. |
| D18 | 2026-12-03 | The universe works with a single human player; AI-run empires fill the remaining places. |
| D19 | 2026-12-03 | AI empires play by the same rules as players, built in stages: raiders and traders first. |
| D20 | 2026-12-03 | AI empires are always labelled, and an AI home can be conquered for good. |
| D21 | 2026-12-03 | One resource pool per region; real convoys between regions. |
| D22 | 2026-12-03 | Speed costs propellant; 1 g is the most a warship can do. |
| D23 | 2026-12-03 | Fast near, slow far: nothing is sped up for newcomers; distance sets the pace. |
| D24 | 2026-12-03 | The digest lists optional opportunities beside the situations that need a decision. |
| D25 | 2026-12-03 | Winning is ages with honours in several categories, a permanent chronicle, and personal milestones. |
| D26 | 2026-12-03 | Inactivity: dormant after 4 weeks, an AI empire after 6 months. |
| D27 | 2026-12-03 | Detection by brightness: hard burn seen from far, low burn from a middle distance, coasting only up close. |
| D28 | 2026-12-03 | Physics left out: gravity on ships, the third dimension, relativity, bodies blocking signals, lost messages. |
| D29 | 2026-12-03 | Three playables in order: paper, text first, map first. Replaced by D30. |
| D30 | 2026-12-03 | Skip the paper playtest and the text-only prototype; the first playable is an MVP. |
| D31 | 2026-12-03 | MVP choices: start in month 3, a seat that moves but cannot be lost, DirectWrite atlas text, the owner as the only player, touch tested on a Snapdragon X tablet. |
| D32 | 2026-12-03 | The MVP is built to the implementation plan in `MvpPlan.md`. |

## 13. Glossary

- **4X** — a strategy genre named for its four activities: explore, expand, exploit, exterminate. The player grows an empire from a single settlement.
- **MMO** — massively multiplayer online game: many players share one persistent universe.
- **Age** — a fixed stretch of time in the persistent universe. At its end honours are awarded and entered in the chronicle; nothing is wiped.
- **AI empire** — an empire run by the game, not by a person. It is always labelled, obeys the same rules as a player, and can be conquered for good.
- **AU** — astronomical unit, the distance from the Sun to the Earth, about 150 million km.
- **g** — the acceleration of gravity at the Earth's surface, 9.81 m/s². A ship thrusting at 1 g gains about 35 km/h of speed every second.
- **Light-minute, light-hour, light-day** — the distance light travels in that time. A station four light-hours away hears a message four hours after it was sent.
- **Doctrine** — the player's standing answers to the situations the game recognises. A commander too far away to be given an order in time applies them.
- **Home** — the player's home settlement, which can be besieged and plundered but never taken from them.
- **Exposed** — said of a settlement whose help would arrive later than its warning. The screen marks it before anything happens.
- **Neighbourhood** — a cluster of bodies light-seconds apart, such as the moons of a giant planet, in which a group of players starts. Neighbourhoods lie light-minutes apart.
- **Region** — a group of settlements and forces under one governor.
- **Governor** — the local commander of a region, seated at one of its settlements. Applies the player's doctrine and development policy, and reports to the seat of command.
- **Siege** — an assault on a settlement. It lasts at least 24 hours before the settlement can fall.
- **Seat of command** — the one place where the player is: a settlement or a ship. Reports arrive there, orders leave from there, and every delay is measured from it.
- **One-way delay** — the time a message takes to arrive. Sending an order and seeing its result takes at least twice that.
