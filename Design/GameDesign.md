# Vector:Zero — Game Design

The design of Vector:Zero, as far as it has been decided. `AGENTS.md` says how the code is written; this document says what is built.

**How to read it.** Every statement is in one of four states, and the document keeps them apart:

- **Decided** — the owner has decided it. The reason is given in a line or two.
- **A reading** — the leader's reading of what the owner decided, where the owner's answer did not settle it. It stays a reading until the owner confirms it, and is then decided (D270).
- **Open** — not decided yet. A proposal that is waiting for an answer is open.
- **Set aside** — considered and not chosen, with the reason, so that it is not argued again without new evidence.

Several sections are still thin. A thin section is an open question, not an oversight.

**The screens** are specified in [Interface.md](Interface.md) (D58). **The overhaul**, outpost first with a visual 4X interaction, is in [Overhaul.md](Overhaul.md), with its decisions from D78. Interface.md describes the Ruler's Desk, whose screens SA.9 retired (D117), and is kept as their record.

**Reviewed.** On 4 December 2026 an independent review board examined this document and the MVP plan; its record is in [Reviews/2026-12-04/](Reviews/2026-12-04/ExecutiveSummary.md). Twenty decisions, D33 and the 19 after it, follow from that review, and D53, D54, D55 and D56 from the owner's answers to it. The review left three questions that argument could not settle. The owner has since decided two of them, each provisionally and with the test that can overturn it: how a guard is protected at night (D54, 7.2) and the form of a conditional standing answer (D55 and D56, 5.1). The third stays open until its test has been run: how the delay is brought forward (3.2).

## 1. The game in a paragraph

Vector:Zero is a 4X strategy game set in one persistent universe: a game of ruling at a distance (see the glossary for 4X).

The player rules a space empire that begins as one small outpost. Everything in it takes real time to cross real distance: ships take hours or weeks, and news and orders take as long as light does. So the ruler acts ahead of events, through plans and standing orders, and reads afterwards what the empire did in their name. Every report has an age. The further the empire spreads, the older the ruler's knowledge of it becomes, and beyond a certain distance an order cannot arrive in time at all.

The universe is shared and never reset, and it is built to be worth playing alone: one human among empires run by the game is the ordinary case, and neighbours make it better. The game is slow by design, and nothing in it should require a player to act in the middle of the night.

The concept is the owner's, stated on 3 December 2026: a universe that obeys real physics, in which nothing travels faster than light, news and orders included. The description above was restated on 4 December (D33) to say what the player does with it.

### Pillars

**Decided (D8). Nothing is fixed.** The owner holds no statement in the concept as untouchable: every starting point may be traded away if the result is a better game.

**Decided (D33). The game is described by what the player does, and five statements are the tests a proposal is held against.** They are tests, not laws (D8): a proposal may trade against one, and when it does it says so and says what the trade buys.

1. **Distance is time.** Every ship, report and order takes real time to cross real distance. Nothing in the world travels faster than light: orders, reports, doctrine changes, treaties and trades. Light is the fastest thing on the map, not the only thing.
2. **Intent before events.** The ruler acts through aims, plans and standing orders made in advance. Every outcome traces to a choice the player made or a risk they were shown.
3. **Every fact carries its age and its source.** The screen never claims the present.
4. **The game waits for you.** A player never has to act urgently at night, and being at the screen at the right hour buys nothing a standing order could not have bought. A few short visits a day is the best way to play, not the least one can get away with.
5. **Few rules, each doing several jobs.** A rule stays only if it can be explained in a sentence, creates a decision for the player, and is cheap for the server to work out for everyone.

What players say to each other is free (D15), so among allies the third statement is a promise about the screen and not about what a player can learn.

**What the game is not.** Not a tactics game: no battle is steered. Not a simulator: physics is kept where it makes a decision. Not a contest of attendance. Not a game of elimination. Not a programming game. And not, today, a massively multiplayer game (D34).

**On invented rules.** "It is an artificial rule" is not by itself a reason to set an alternative aside. The home that endures (D11), the 24-hour floor (D13) and the assigned start (D16) are invented rules, and they stay. The test is the fifth statement.

**Why.** For a player's first six to eight weeks the speed of light is the smallest of three delays: a ship's flight and the player's own absence between visits are both larger (3.2). What is true from the first session is that distance is time, that the empire acts on the ruler's standing word, and that everything read has an age. The two goals that guided the first decisions said what cannot happen; neither said what the player does, and a dull game satisfies both.

**What it trades away.** A description that leads with the physics is the more striking one. The physics is unchanged; it is no longer the headline.

**Set aside: describing the game as the light-delay game.** A newcomer would be promised a mechanic they do not meet for six weeks.

**Risk noted in review.** With nothing fixed, successive decisions can pull the game in different directions. D1, D3 and D5 lean on the first statement, so trading it away later would reopen them.

## 2. The player's experience

Mostly open. Still to cover: what a visit contains, a day, and the arc from outpost to empire.

### 2.1 The visit

**Decided (D10).** A normal visit takes **5–10 minutes, a few times a day, at any empire size.** This is a target the rest of the design is measured against: growth may change what a visit contains, not how long it takes.

### 2.2 The first day

**Decided (D23). Fast near, slow far.** Nothing is sped up for a newcomer; distance alone sets the pace. Work at the player's own outpost takes minutes, a trip inside the neighbourhood takes hours, and anything beyond takes days.

**Why.** It gives a busy first session with no artificial rule, and it teaches the game's central idea by itself: the further away, the slower. The game slows as the empire grows, and the player turns from a hands-on commander into a distant ruler.

**What it costs.** There has to be enough to do at the outpost itself, and the first building times have to be tuned short.

**How it plays.** At 19:00 the player founds an outpost; the sensors show the neighbourhood live, with every delay under three seconds. By 19:10 the first mine is working and a survey ship leaves for the next moon, to arrive at 22:45. At 19:15 the array shows a drive plume far out, stamped "observed 14:15, received 19:15": the first old light. At 19:20 a trader's offer arrives and is accepted. Before closing, the player queues a second build for tomorrow, sends a ship towards the next neighbourhood, due next week, and sets a night order for the outpost. The game says "next news 22:45". At 22:50 the survey reports ice, and the player orders a settlement ship that is ready by morning. On day 3 a raider scout is sighted burning in, two days out: the first situation, with time to answer it in person. In week 2 the expedition reaches the other neighbourhood, and its report arrives 40 minutes old. That delay changes no decision yet; the delay first decides something when what the player owns is hours away by light (3.2).

**Decided (D50). The first session leaves three things in flight and one standing answer.**

- By the end of the first session the player has something due within hours, something due tomorrow and something due next week; has set one standing answer as a night order; and has seen light that is hours old.
- The outpost has a build queue, so that idle minutes are never lost production.
- The first threat a newcomer meets gives at least a day of warning, so that every player decides it in person.
- At the end of every visit the game states the earliest time at which anything the player set in motion can report: "next news". It counts a ship's landing at the hour its news can be heard, landing plus the light back to the seat, and a new colony's first report at the hour its first summary is heard (D286). A ship's tag on the map keeps the landing hour itself.
- What the player set in motion says how it ended, in the news (D291). A survey's result is a line, dated when its light reached the seat: "Marrow surveyed", with "Unclaimed.", "Settled by another power." or, in the home group, its free build sites. A body the player's own empire holds gets no line. A settler's landing is a line from the hour its news can be heard, landing plus the light, while the colony is being founded (two days): "Settler landed at Marrow", and for a far colony "First report about Day 22 09:00.", at D286's hour.

**Why.** The first session decides whether there is a second. Without a queue the best first week is played every ten minutes. And a game that says when it does not need the player is keeping the promise of its fourth test.

**Provisional** until a first session has been built and played by someone who has not read this document. The first playable starts in month 3 (D31) and does not test it.

**Amended (D78, [Overhaul.md](Overhaul.md)).** The overhaul designs this first session: the run begins as one small outpost, and the outpost-first early game is designed together with the new interaction.

**Set aside: slow from the first minute.** With buildings that take hours and a first ship that takes days, a newcomer taps twice, waits and does not return.

**Set aside: a sped-up tutorial**, with instant builds or free skips. It teaches a pace the game then takes away, and it would be the first artificial rule in a design that has none.

**Amended (D58, 4.2).** A drill is offered beside the game: a war game on a scenario of its own, framed as a drill, that pauses to explain and says how long each wait it skips takes in the real game. It is not the sped-up tutorial set aside here, which would speed up the player's own run; that stays set aside. Once the tutorial of D66 lands, it replaces the drill.

**Decided (D66). A tutorial replaces the drill.** The owner decided on 5 and 6 December 2026, after playing the drill, that a tutorial teaches the game: one guided path of about 15 minutes, in four or five chapters. Each chapter ends at a point the player can resume from. After the first chapter the player can skip the rest, and any chapter can be replayed.

- **A world of its own.** A small world built for the tutorial, not Arden: one home settlement, one outpost a few light-minutes away, one governor and one raider. It grows a piece at a time, and Arden appears only at the hand-over into the real run.
- **It opens on the map.** First the scene: the ruler, the court ship, Home, the outpost, and the light between them. Then the Briefing, as the desk where reports about that scene arrive.
- **What it teaches.** The visit: read, decide what needs you, set what you can, go. Old light and the two clocks: how long an order travels, decide-by and act-by. Beliefs against the truth: tracks, strength as a range, and the age of every fact. Standing orders. And setting something in motion towards an aim: the player sends a scout to find the raider's base and reads what comes back.
- **One staged failure.** A wrong or late answer costs something small, the adviser (D67) says why, and the player tries again.
- **The real rules.** The tutorial runs on the game's own rules; only the raider's plan is scripted.

**Why.** The owner played the drill and was still lost, both on what he was looking at and on what he was supposed to do. The drill never touches the aims, and never has the player set anything in motion.

**Status.** The detailed design is in `Tutorial.md`, with the owner's answers to its questions (D69 to D74, below). The drill it was to replace was retired with the Ruler's Desk by SA.9 (D117).

**Decided (D67). The adviser is the ruler's chamberlain, aboard the court ship.** A named aide who shares the ruler's delay, and so never knows more than the ruler does. The chamberlain speaks in the tutorial and stays on as the voice of later hints. The name and the voice come with the tutorial's design.

The owner answered the tutorial design's questions on 6 December 2026, each as `Tutorial.md` recommended:

**Decided (D69). The tutorial is an exercise aboard the court ship, on a holding of its own, with its names and its distance.** The chamberlain, Ines Calder, runs it with the ruler aboard the court ship, docked at the holding's home world. The holding is Larch (home), Skerry (the outpost, 2.0 light-minutes away, 35,975,095 km) and Gall (the raiders' base, 1.5 light-minutes beyond Skerry); Skerry's governor is Ana Sato. **Why.** It keeps the guide plainly apart from the game, as D58 had the drill, and invents no institution: it leans only on the court ship and its household. At 2 light-minutes an order's round trip is 4 minutes, short enough to watch and long enough to feel, and it is Vesper's distance in the run. The home world is not called Home, which is a region of Arden.

**Decided (D70). One stretch of real time per chapter.** At most once a chapter, the first 20 seconds of a signal crossing the holding run at real speed, with the clock's seconds shown, and then "Skip ahead" is offered. Every other wait is a jump labelled with its length in the real game. **Why.** Without it the delay is only a number, and the tutorial is to make it felt.

**Decided (D71). The staged failure is met only by choice.** It is "Meet them outside" against ships of which one runs dark and is not counted; the guard loses a point, or two on a die of 1. Only a player who chooses it meets it. Everyone else is offered a "What if" card that says what it would have cost. The chamberlain never steers the player into it. **Why.** A failure the adviser causes teaches distrust of the adviser, not the lesson.

**Decided (D72). The real run's first step is pointing the Home array at Vesper.** It is the first step towards the first aim, finding the raiders' base, and the safe one: no operation the screens can send at Mon 07:00 advances either aim without risk. It needs plain orders in the order composer (`Tutorial.md` P-1, in scope for MvpPlan S4.20). Until they land, the first step is setting Vesper's standing order for unknown ships to "Scout them". The operation itself is taught on the tutorial's own world, where the player sends a scout to Gall.

**Decided (D73). The tutorial's first chapter is required at the first launch.** A launch with no saved run begins chapter 1, and the rest can be skipped from its end (D66). "Leave the exercise" is always on the band, so nobody is trapped. **Why.** The first chapter sets the scene, which is the gap the drill left open.

**Decided (D74). The tutorial's last chapter pauses the real run at its start.** Chapter 5 is played on the player's own run at Mon 07:00, with its clock paused while the chamberlain speaks, and the clock starts when the player takes the seat. This is not the sped-up tutorial D23 sets aside: nothing in the run moves faster; it only starts later (4.2, where D58 amends D23).

**Amended (D87, [Overhaul.md](Overhaul.md)).** The tutorial of D66 to D74, and G1's play half that waits on it (D68, section 9), are on hold while the overhaul is designed; the tutorial is redesigned for the new interaction once that is decided. The drill is gone since SA.9 (D117).

### 2.3 The empty visit

**Decided (D24). The digest carries opportunities beside situations.** A situation needs a decision. An opportunity is optional and worth doing: a body to survey, a trade on offer, a distant region to point a telescope at. A visit with no news then takes a minute and still offers something. "All quiet" is allowed to be a good answer in a slow game. An opportunity arrives as an operation already filled in (5.2), which the player may send, alter or ignore.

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

**Why.** "Almost real time" is literally true and needs no invented rule. The delay grows by itself as an empire spreads outward: seconds around the first outpost, hours among the outer planets, days beyond them. And everything in a star system orbits, so targets really do move. (Inside a neighbourhood that motion is drawn and not planned round: D37, 3.4.)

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

**Decided (D37). Forces fight only where they are slow.** A ship under continuous thrust is slow only near where it starts and where it stops. Forces meet at bodies and in the approaches to them, where the approaches are the first and last hours of a flight. A convoy is raided in its approaches. There is no interception in mid-flight and no attack without braking: a ship that does not brake passes through and may look, and it cannot fight.

**Why.** One sentence says where an escort or a picket belongs. The flight model can then stay a single formula, because no force has to match the velocity of another in mid-flight. And the 24-hour floor of 7.2 assumes an attacker that stops; this says so.

**What it costs.** Nothing can be caught in deep space, so defending a convoy means defending the two ends of its route.

**Decided (D38). How much delay a day of flight buys is a tuning value, and it is measured before the system is laid out.** Flight time and light time are tied: `T² = 4 × L × c ÷ a`, where `L` is the one-way delay. At 1 g a place one light-hour away is 7.7 days' flight, two light-hours is 10.9 days and five is 17 days. So the first delay a player can feel is weeks from home: for a player's first six to eight weeks, a ship's flight and the player's own absence between visits are both larger than any light delay in their world.

- The delay scale is a named tuning value. The first playable is played at more than one setting, and with the delay switched off, and the decisions that differ are counted.
- Old light is on screen in the first session whatever the outcome (D50).
- The layout of the system (3.3) is not fixed until that comparison has been read.

**Why.** The comparison costs a constant and some hours of play; choosing a layout without it would be a guess about the one thing this game is built on. A compressed clock is not among the candidates: it would shrink the delays by the same factor as the flights (3.1).

**Open: layout or thrust.** Two ways to bring the delay forward, to be chosen on the comparison:

- **Layout.** A first owned asset three or more light-hours out by weeks three to five, launched in the first session. It keeps 1 g and keeps the next moon 1.3 seconds away. A round trip of six to ten hours still fits inside every siege clock, so it changes what happens to forces and convoys and not to settlements, and it gives a newcomer a three-week supply line.
- **Thrust and spacing.** For example, ten times the distances with drives of 10 g: the same flight times and ten times the delays. It is the only candidate that changes decisions in the first month. It costs "1 g" as a figure anyone can feel, makes a home order take most of a minute to confirm, and needs a ceiling on speed (3.4).

**Known risk, answered.** A moon hop of 3.5 hours fits inside a night's sleep. Slow sieges (7.2) are the answer for settlements: a fleet can arrive overnight, but no settlement can fall in less than 24 hours. The guard behind the shield (D54, 7.2) is the answer for forces.

**Set aside: today's rocketry.** Coasting transfers between planets take months (about eight to Mars), which is too slow even for a slow game. Coasting may return as a deliberate slow mode; see 4.1.

### 3.3 The system: an invented one

**Decided (D4).** The game is set in **an invented star system**, not in our own Solar System. The laws are real; the place is not. Bodies still orbit as real bodies do (D1).

**What it buys.** The layout can be designed for play: where the bodies are, how far apart the regions lie, how much room there is for players. There is no Earth to explain. And the growth beyond one sun that D1 leaves open can be designed in from the start.

**What it costs.** Players lose the distances they already know (that Mars is far and Jupiter farther), so the game has to teach its own geography. The system has to be designed or generated, which is work our own Solar System would have given for free. The risk noted in review: "real physics" is easiest to believe in the real place, so the invented system has to look and behave plausibly.

The Solar System figures in this document remain as a yardstick only, and the Solar System setting of the mockup (4.2) is an illustration.

**Open: what the system looks like.** How many suns, how many bodies and of what kinds, how the regions are spaced, whether it is designed by hand or generated, and whether every universe shares one layout. Four requirements are set. The system is made of neighbourhoods, clusters of bodies light-seconds apart that lie light-minutes and days of flight from each other, and more of them open as the population grows and as the ages pass (D17, D46). A neighbourhood is one gravitationally bound group, and inside it a journey takes a listed time (D37). Every home has thin ice, and what makes one home richer than another lies inside the home settlement (D45). And the spacing of the tiers is set only after the comparison of D38. Proposed and not decided: a multiple-star system whose first sun is the starting region and whose other suns, light-hours to light-days away, are the later growth.

### 3.4 Which physics is kept and which is cut

**Decided (D28).**

Kept:

- Signals at the speed of light (D1).
- Bodies that orbit as real bodies do (D1, D4). Between neighbourhoods their drift is part of play; inside one it is drawn and not planned round (D37).
- Flight under continuous thrust, and its cost in propellant (D2, D22).
- Brightness: what a ship burns is what others see (D27).

Left out:

- **Gravity acting on ships.** No slingshots and no orbits for ships; paths are straight.
- **The third dimension.** The system is flat. *To be amended after G1 (D59):* bodies will orbit on planes inclined 0–7°, and ships fly straight lines in three dimensions; height changes distance, and through it travel time and light delay, and nothing else.
- **Relativity.** The speeds reached are too low for it to matter.
- **Bodies blocking signals.**
- **Lost, jammed or intercepted messages.** A message that is sent always arrives. This may return later as a feature.
- **Motion inside a bound group as something the player plans round** (D37).
- **Combat at speed** (D37, 3.2).

**Decided (D37). Bound groups are rigid.** A neighbourhood's bodies still move on the screen. A journey inside one takes a listed time and costs a listed amount, whatever the date. Between groups, bodies drift apart and together over months and years; journeys there are worked out for the day, and the screen says which way the figure is moving.

**Why.** Motion inside a neighbourhood bought a hop time that varied by a factor of two over two days and that nobody chose. It also made every quoted figure true for about a day, would have let a settlement's warning flicker with the moons, and needed a solver that the square-root law of 3.2 otherwise makes unnecessary. The drift between neighbourhoods is slow, costs nothing, and gives a universe that is never reset a history.

**What it costs.** "Targets really do move" is now true between neighbourhoods and a picture inside one.

**Open: launch windows.** Whether the changing distance between two moons should return as a decision the player takes, with the window drawn on the timeline in advance. Rigid groups are the rule for the first playable.

**Decided (D33). The test for a physical rule.** A physical rule is in the game only if it can be explained to a player in a sentence, creates a decision for the player, and is cheap for the server to work out for everyone. The test is applied to what is already in as well as to what might be added. A faster class of ship (3.2) needs a ceiling on speed for the same reason relativity was left out.

## 4. Information

What can be observed, and from how far, is still thin (4.1). Where the player observes from, who knows what, and how the screen shows knowledge of different ages are in 4.2 to 4.5.

### 4.1 Two kinds of fog

**Decided (D3).** D1 and D2 together make ships far slower than light near the sun and less so far from it, and the owner accepts what follows: the game has two regimes, with no special rule separating them.

- **Near home, the fog comes from detection.** News crosses the inner system in minutes and a fleet needs days, so an attack that is detected is seen long before it arrives. What a player does not know is what they failed to spot. It is a naval war with radio.
- **Far out, the delay is long against the clocks that matter.** News always outruns a fleet: at 1,000 AU light needs about 6 days and a 1 g ship about 3 months. What changes with distance is what an order can still reach. Anything that resolves in less than the round trip (a fight, a raid on a convoy, the first hour of an assault) is answered by doctrine. A siege, which by D13 lasts a day or more, is still the ruler's to answer until the round trip itself exceeds the clock, at about twelve light-hours for an outpost. Beyond that it is the age of sail, and "an outpost destroyed without its owner knowing" is most true there.

**Decided (D27). Brightness: what a ship burns is what others see.**

- A ship burning hard is seen from very far away.
- A ship burning low is seen from a middle distance.
- A ship coasting with its drive off is seen only up close.
- Larger sensors see farther.
- A sighting shows that something is there and how hard it burns, not whose it is.

**Why.** It is true to physics and it fits D22: fast is expensive and visible, slow is cheap and dim. Hiding becomes a choice with a price.

**What it costs.** Three levels of visibility and the reach of sensors have to be tuned.

**How it plays.** A raider is 0.5 AU from a player's mine. Burning at 1 g, the raider arrives in 2 days and is watched the whole way. Burning low far off and then coasting, the raider needs 3 weeks, and the player sees nothing until the raider's drives light to brake, about an hour out. Surprise that complete costs the attacker three weeks; a night's warning costs far less (D52). And if the target was a convoy that left port in the meantime, the coasting raider arrives at an empty approach.

**Set aside: a fixed radius**, inside which everything is seen. It is the simplest to build, but hiding stops being a choice and the link between speed, propellant and stealth is lost.

**Set aside: everything visible**, on the strict view that there is no stealth in space. It would remove the near-home fog of D3 and put every ship in the universe on every map.

**Decided (D52). A burning force shows its size, and the price of surprise is shown to both sides.**

- What a sensor sees of a burning force is its strength multiplied by its thrust, and the track gives the thrust. So a burning force shows how large it is, within a band; a coasting force shows nothing. A decoy costs its author real strength.
- A ship that coasts in dark must light its drive to stop, and the braking burn is seen. The faster it coasts, the longer it brakes: *warning × dark approach time = distance ÷ thrust*. Against a sensor that sees a coasting ship at distance R the warning cannot be shorter than `√(2R ÷ g)`, which is half an hour to two hours for the sensors of the first playable, and the attacker chooses the hour at which it begins. A warning as long as a night's sleep costs an attacker a few extra days, not weeks.
- Larger sensors do not lengthen the shortest warning. They lengthen the time an attacker must spend to earn it.
- The screen shows this trade to both sides: to the attacker composing an approach, and to the defender as the first figure of a settlement's response budget (7.1).

**Why.** A standing answer that depends on odds needs a number to compare (5.1), and a feint has to cost something or every contact gets the same answer. And the warning a settlement can count on has to be the one a patient attacker gives, because that is the attacker who comes.

**What it costs.** Inside sensor cover a force is no longer anonymous in practice: where a track began says whose it is, its brightness says how large, and its turn at the midpoint says where it is going and when. Anonymity is one more thing that only a dark approach buys.

**Open.** The distances for each level; how a sighting becomes an identification; how visible a settlement is; sensors as things a player builds and places; and how far the largest sensor sees against the distance between neighbourhoods (7.3).

### 4.2 The screen

How the screens look and read, word for word, and the drill that teaches them, are specified in [Interface.md](Interface.md) (D58, below).

**Decided (D49). The mockup is direction for the look; the screen is built from lists and two clocks.** The owner supplied a mockup of the main screen as visual direction: [Mockups/VECTOR_ZERO Command Console.webp](Mockups/VECTOR_ZERO%20Command%20Console.webp). It replaced an earlier image. It is direction for the look, not a specification, and not the acceptance target of any build. Where it differs from this document or from `MvpPlan.md`, they are right. Known differences: it shows one resource bar with no region and no age (against D21); it names a contact "hostile" (against D27); it shows probabilities, a confidence range and a risk percentage that no rule computes; it shows a tab for contingencies that nothing here defines; and its figures for an order's execution and earliest confirmation do not follow from its own inputs.

What the screen has to do, in this order:

1. Say what the player has set in motion, and when its next word is due.
2. Say what still needs a decision, and by when the order must leave.
3. Say what doctrine has already handled.
4. For anything far away, state both clocks: when it happened there, and when it was read here.

How it does it:

- **Lists before the map.** The first drawn build is four screens of lists: a desk, which is the digest of D24 grouped as above, the order composer, a ladder of regions by light-time with their doctrine, and a list of what is expected and when. At a framing that shows a far region the home neighbourhood is a twentieth of a millimetre wide, and what a ruler needs from a strategic view is the delay and the flight time to each region. The map of beliefs follows once the loop has been played.
- **Two clocks.** Every report from a distance is read as a ledger of "there" and "here": when a thing happened where it happened, and when word of it arrived or is due. An order's path has four named moments: it *lands*, it is *acknowledged*, it is *done*, and its *result is known*. The last is the earliest confirmation, the one figure unique to this game.
- **Four states of a track.** *Held*: burning in view; once it turns round at the midpoint, its destination and hour of arrival are fixed. *On rails*: gone dark inside sensor cover that would have seen it burn; it is on its line, within a narrow corridor. *Bounded*: dark where only a hard burn would have been seen. *Lost*: outside cover; the screen says "lost since" and draws nothing. In every state the first thing shown is a time: the earliest it can arrive at one of the player's own places.
- **No number the rules do not compute.** A percentage on screen is read as real odds. Every bound shown is worked out by one stated rule, and what the seat has not heard is marked as not heard.
- **Narrow first.** A desk layout does not collapse into a sequence; the narrow layout is a different design and is drawn first. There are three size classes, a smallest text size beside the smallest touch target, and no text entry anywhere.
- **The game's own reports are never folded away.** A report of applied doctrine and a last transmission open in full.

**Why.** The first question on opening the game is "what needs me, and by when?", and a list answers it at a glance on a handheld. A circle of everywhere a ship could be is exact and says nothing after a day; inside sensor cover it is also wrong in kind, because a ship that had burned would have been seen. And the two clocks are the delay made visible, which no picture of the map is.

**What it costs.** The map, which looks like a strategy game, comes later, and the owner may find a far region hard to follow without it; the first drawn build tests exactly that.

**Set aside: a cone of probability and a confidence figure**, as the mockup draws them. Nothing in the rules models an opponent's intent, so the numbers would be invented.

Points raised in the first review, and where they stand:

1. **It shows the easy case.** Still open as a picture: a report that is hours old, an answer already given by doctrine and news still in flight are the game's own situation, and no picture of it exists. The first drawn build draws it, as "too late" and "still in reach".
2. **No time controls.** Answered: the clock is shown as real local time, because the game runs at 1 : 1 (D1).
3. **Earliest confirmation is missing.** Answered by the four named moments above.
4. **The resource bar implies one stockpile, known instantly.** Answered by D21: a pool belongs to a region and is shown on that region's row, with its age.
5. **The player's own position is not on the map.** Answered: the seat is marked, and the ladder of regions is scaled in light-time.
6. **Density.** Answered by "narrow first".

**Amended (D78, D79, D81, [Overhaul.md](Overhaul.md)).** The overhaul moves the game from lists before the map to a visual interaction that opens on the map and the base, with a far place drawn as last reported and its age stamped on it instead of two written clocks. D49, as amended by D58, stands for today's build until the overhaul lands.

**Decided (D58). The seat screens are redesigned for a reader who has never seen them, and a drill teaches them. The specification is [Interface.md](Interface.md).** The owner played the stage 4 build on 5 December 2026 and judged its screens "way too complex and not understandable": no screen said what was happening or what to do, the report of a short window contradicted itself, the two clocks were written out on every row, every control had the same weight, and the design's own words were on screen unexplained. The owner decided four things that day:

- **Plain names.** The screens use plain in-game names for the design's terms ("standing orders" for doctrine, "raise the alert" for stand to), in one table (Interface.md 2.1). This document and the code's identifiers keep the design's terms; the glossary gains the in-game names as aliases.
- **Consequences in words.** A decision says in words what each answer does and what it risks. The figures, the ledger's rows among them, are one tap away under "Compare outcomes", and every figure shown is one the rules compute.
- **A drill, now.** A guided war game, framed in the fiction as a drill and clearly not the real game, played on the real screens on the one-raid scenario, with the clock paused while each step is explained. Later, hints over the real first day at its real pace (D50). Once the tutorial of D66 (2.2) lands, it replaces the drill.
- **The order of work.** The redesign starts at once, alongside the engine's other work. The device run of S4.8 is made on the redesigned screens, and the timeline strips of S5.3 become part of one "What's coming" screen instead of standing at the foot of every screen.

**The specification was approved by the owner on 5 December 2026,** with these decisions on what it left open (Interface.md 18):

- The term table is approved as proposed, "scout them" and "meet them outside" included.
- On the phone a decision card is compact: each answer shows its name and one line, Does and Risk open only for the chosen answer, the reason standing orders have it and "what you have there" fold under one link, and the card fits about one and a half screens. No label on the delay bar collides, at any size class.
- A short window still in reach ("yours to change") sends a standing-order change only, never a one-off answer: D41 holds.
- Needs you comes first on the Briefing.
- One tap on a raid card sends one order per threatened place, and the card says how many and when each arrives.
- The phone has a bottom tab bar with the map as a tab, which amends ADR-017 for one column; the tablet stays as ADR-017 has it.
- The drill is optional and is called the drill: offered at the first launch with "Skip for now", always available from the menu.
- First-encounter hints are remembered per player in the run folder, with "Show hints again" in the menu.

**It amends D49** in four things. Each visit opens on one sentence that says what is happening and what, if anything, the player should do. What needs the player is listed before what is in motion: D49's list put what the player set in motion first while its own Why says the first question is "what needs me, and by when?". The two clocks are drawn once per decision, as a bar with a lane for each, and no longer written on every row. And the ledger is one tap away instead of the first thing an entry shows. Lists before the map, four states of a track, narrow first, and no number the rules do not compute all stand.

**It amends D23,** which set aside "a sped-up tutorial". The drill is not that tutorial. D23 refused to speed up a newcomer's own game, with instant builds or free skips, because it teaches a pace the game then takes away and puts an artificial rule inside the game. The drill is not the player's game: it is a scenario of its own that nothing leaves, it says on every screen that it is a drill, it stops the clock only to explain, and each time it jumps ahead it says how long that wait is in the real game. It names the pace instead of hiding it. Inside the player's own run nothing is sped up, and D23 stands for it. The tutorial that replaces the drill (D66) holds to the same reading, and its last chapter pauses the player's own run at its start while the chamberlain speaks, starting the clock when the player takes the seat (D74): nothing in the run moves faster, it only starts later, and D23 stands for that too.

**Why.** G1 asks that players can say why each outcome happened, and the first reader of the build could not say what was happening. The design asks a lot of a reader (old news, two clocks, answers made in advance); the screen has to carry that, and it carried none of it. The MVP starts in month 3, so without a drill nothing teaches the game before its first raid.

**What it costs.** Work before G1 that is not the simulation: three new figures in the model (a card per raid, the time by which a short window can still be changed, and the next news), a second drawing layer in the interface kit for popovers and coach marks, and a drill that runs a second run in the client. The first time a player sees the game, in the drill, it moves faster than it ever will. And the screens G1 is played on are no longer the plain lists of D49.

**Set aside: explanations added to the stage 4 screens.** The owner's first finding is about what the screen puts first, not about words, and a "?" on every term of a screen with no headline leaves it without one.

**Set aside: renaming the design's terms.** This document is read by people who know its terms, and a rename would break every reference to them. The in-game names become aliases instead.

**Set aside: a manual or a help page alone.** It is read before play, if at all, and not in the minute when a raid is on screen.

**Decided; provisional** only until the first-time test of Interface.md section 17 has been run by people who have never seen the game.

**Decided (D59). The map is drawn tilted, as a system seen from above and to one side; Flat shows it as a plan. After G1 the system gains real height.** The owner judged the map of S5.1 too flat on 5 December 2026: it read as a diagram, not as a place. The owner decided:

- **The view.** An orthographic camera tilted back about 35° from the plane of the system, about the screen's horizontal: north stays up and away, east stays to the right, and nothing turns. A mark is the same size near or far. The map opens tilted. A **Flat** toggle looks straight down, which is the map of S5.1 exactly, for reading a distance. Pinch, the wheel and a drag work in both. There is no free tilt and no rotation.
- **Four cues of depth,** all of them:
  - the sun and the bodies drawn as spheres, lit from the sun;
  - a faint grid on the plane of the system, fading with distance;
  - each ship and contact drawn as a mark over a small shadow on the plane;
  - what lies beyond the middle of the view drawn slightly dimmer.
- **Scale.** Tilted, a scale bar is true in only one direction, so it is shown only in Flat. The grid and the orbits carry the scale when the view is tilted, and the map names a grid square's length and light-time. Every distance and delay written on the screen is unchanged.
- **Touch and labels.** A tap resolves on the projected positions of the marks, and labels are placed clear of them in both settings, as before.
- **After G1, not now: real height.** Bodies orbit on planes inclined 0–7°, as the planets do. Ships fly straight lines in three dimensions, so their height follows from where they go. Height changes the distance in three dimensions, and through it travel time and light delay, and nothing else: no tactical use of height, and no effect on sight. The view is built so that height drops in without a redesign: a point is projected from three dimensions, with z = 0 until then; a shadow sits at (x, y, 0) and its mark at (x, y, z).

**Why.** The map has to stay readable for distance and delay, which is why there is no perspective, no free rotation, and a Flat toggle that is today's map. Real height waits for G1 because the G1 figures are being measured on the flat geometry now: the ledger of the Farpoint example, "in force there 12:05", and the reach of relief. Height would move every one of them, and a gate is run on one set of rules.

**What it costs.** A tilted map is harder to read a distance from, which Flat answers. The bar disappears when tilted. The shapes pipeline gains a lit sphere. After G1, every calibrated figure has to be re-read and every table of journeys re-measured (MvpPlan S5.5).

**It amends D28** after G1, for the third dimension, and nothing in D28 before then.

### 4.3 The seat of command

**Decided (D5).** The player is in exactly one place at a time: the **seat of command**, which is either a settlement or a ship. Every report travels to the seat and every order leaves from it, and every delay is measured from where the seat is at that moment. The seat can move, and moving takes real travel time (3.2). A ruler aboard a ship commands from the ship.

**Why.** "Where should the ruler be?" becomes a decision only this game can offer. A ruler whose war is 5 light-hours from home waits 10 hours for every order and its answer. After 17 days of travel the frontier answers in seconds, and the news from home is 5 hours old. It costs little over a fixed capital, because the delays between regions drift anyway as everything orbits.

**What it costs.** The shortest move between regions is longer than any siege clock, so moving the seat is never a reaction, only an anticipation. A seat at home cannot be lost, and a seat aboard a ship can. The decision is a live one when there is an operation for the ruler to accompany (5.2).

**Set aside, for good: several seats to switch between.** A player who looks through the eyes of a far outpost and then gives orders from home has carried the news faster than light in their own head. One player has one point of view.

**Decided (D6). Losing the seat does not eliminate the player.** Command passes to a successor seat the player named in advance. During the gap the empire runs on its standing orders. The player then resumes with only what the successor seat knew. A strike on the ruler is a real strategy, and it does not end months of play.

**Decided (D44). Succession takes the time light takes.** When the seat is lost, command resumes at the named successor after the time light needs to travel from the place of loss to the successor. Until then the empire runs on its standing orders. The successor then holds everything that had reached it, including what the lost seat had reported home. Giving up the seat deliberately follows the same rule.

**Why.** If command passed at once, the player's point of view would jump to the successor faster than light, carrying what the player had just seen: the thing set aside above for good. And a ruler who wanted to be home would only have to scuttle the ship. No figure is invented: the gap is whatever the distance makes it.

**Open.** What happens when no successor was named, whether a seat can be captured as well as destroyed, and how exposed a travelling seat is.

### 4.4 The decision panel and doctrine

Decided with D7 (5.1): the responses offered in the decision panel and the standing orders of the mockup are one system. Near the seat the player picks a response; far away the local commander applies the response the player made standing.

### 4.5 Who knows what

**Decided (D39). There are three tiers of knowledge.** The truth, which only the world holds. What a place knows: a settlement, a region, a force. And what the seat knows, which is what has reached it from those places.

- A local commander applying doctrine judges by what its own place knows. It does not read the truth, which would let it react to ships nobody has detected, and it knows more than the seat, which hears from it late.
- A force in flight knows what its own sensors and its region have told it.
- A moment such as "doctrine will apply at 07:42" is the commander's own estimate, carried to the seat by a message, never the world's knowledge.
- An opponent run by the game, from the first scripted raider onward, reads the view of its own place by the same path (D19).
- Succession (D44) hands the ruler the view of the place where command resumes.

**Why.** With two tiers, a commander had to read either the truth or the seat's stale picture, and both are wrong. The second tier is also what makes a second seat, a successor and a fair opponent matters of data.

**What it costs.** More views to keep. It is far cheaper to build in than to add.

## 5. Command

### 5.1 Doctrine

**Decided (D7).** Forces that an order cannot reach in time act on **doctrine: the player's own answers, made standing.**

- The game recognises a fixed catalogue of situations (for example: raiders sighted, supply running low, a settlement under assault) and offers a few responses to each, every response with its cost and its trade-off.
- Near the seat, where an order can arrive in time, the situation comes to the player and the player chooses.
- The player can make a choice the standing answer for a region.
- Where an order cannot arrive in time, the local commander applies the standing answer, and the report says which answer was applied.

**Why.** It works on a touch screen, the hands-on early game teaches the options, and every outcome traces back to a choice the player made, so a loss is the player's and not the game's.

**What it costs.** A player can only do what the catalogue contains. The catalogue is where the depth of a reply has to come from, and designing it well is the work. The first catalogue was checked against its own fight rules, and about six of its fifteen responses were live choices; the catalogue in `MvpPlan.md` is rewritten to that finding, and a test holds each response to being the best answer in a state the designer can name.

**Decided (D57). The best answer is the one that loses least for good, counted in materials.** Responses are compared by what is lost for good, priced in materials:
- a point of strength is 20, its price at a yard;
- a unit of propellant is 3. The trader sells it at 4, and the premium of 1 is lost for good by buying;
- stores plundered, scuttled or burned on the way count at those prices;
- so does output a settlement does not make, while it stands to, rations or has been sacked.

A guard taken behind the shield costs nothing until it is lost. Time spent and propellant that comes back do not count.

**Why.** S4.4 and S4.11 have to say whether a response is ever the best answer, and G1 measures presence as "a tenth of a week's output": both need one scale. Materials is the scale the scenario already prices in: a point at a yard, and propellant at what the trader charges, less its premium.

**What it costs.** A loss at the Pale and one at Home weigh the same, though the Pale makes less. And what a loss does later, such as a region left without a guard, is not counted beyond the strength itself.

**How it plays.** In the first session the player sets a night order for the first mine: "pull the freighters in, hold with the guard". On day 3 a raider scout comes in burning, two days out, and the player answers it in person and keeps that answer standing. In week 6 a mine 5 light-hours away sights raiders at 02:00. An order could not arrive before 12:00, so the commander applies the doctrine on the spot. At 07:00 the player reads: "Raiders sighted 02:00. Your doctrine applied." The outcome is still in flight. From 07:34 it arrives: "Guard lost, freighters safe." The player then decides whether the doctrine was right and changes it for next time.

**Decided (D41). A standing answer may be a function, relief is a standing answer, and an order carries its premise.**

- **A function, not a constant.** A single fixed answer per region is read by one probing ship, and the delay tells the prober how long that answer cannot change. So a standing answer may depend on what the local commander itself observes, and only on that.
- **Relief is a standing answer.** A region's reserve goes to a settlement of its own region that is threatened, without an order from the seat.
- **A window too short to be met is doctrine's from the start.** A situation whose window is shorter than the gap between a player's visits is shown as answered by doctrine, with "keep or change" afterwards, and not as a decision that was missed.
- **An order carries its premise.** An order that arrives after the situation it answered is over lapses, and reports that it did. A siege clock restarts when the besieger leaves, so that stepping away cannot cancel orders in flight.
- **A report of applied doctrine says what the other answers would have done,** using only what that report itself observed.

**Why.** Being at the screen at the right hour must buy nothing a standing order could not have bought (section 1). Near home, where delays are seconds, a player who happened to be present could send relief, fit the answer to the odds and correct an order; an absent player could do none of the three, and D9's own requirement, a governor as effective as managing by hand, failed for war.

**What it costs.** The more doctrine can do, the less an attentive player does by hand near home. That is acceptable only together with D40: the player's skill moves into the plan.

**Decided (D55). The condition is inside the response, and each region carries one number.**

- The condition is written into each response, and the governor's default is the best reply: hold unless doubled, go out only at an advantage, scuttle only in a clock's last hours.
- Each region carries one number: the odds its forces will accept (evens, one and a half to one, two to one, or any odds). A force on an operation may carry its own.
- "Outnumbered" is therefore not a situation in the catalogue. It is the number.
- Answers that keep the guard in look alike from outside.

**Why.** It adds nothing to the doctrine screen, and it replaces a threshold nobody had set: the first catalogue fired at "half again", so a fleet facing 1.43 to 1 stood and was mauled. A probing ship now reads one sample of the policy and not the policy. And a default that is the best reply is what lets a governor, an absent player's empire and a settler run by the game share one autopilot (D47): it is safe by being right, not by being secret.

**What it costs.** A ratio needs a size to compare, so this rests on D52 and D39: a commander counts a burning contact within a band and a dark one not at all. And a force ratio says something only for the answers that end in a fight; a convoy's answer turns on where it is along its route, and supply has no opponent.

**Provisional** until a headless run of an adversarial raid plan has probed it (D271).

**Amended (2026-12-05).** The first scripted nights (MvpPlan S4.11) found presence paying both ways: a guard whose ruler was asleep stood to and was destroyed where a waking ruler's shadow would have made it refuse, and a waking ruler's cover took a guard out of works it would have held. The owner decided three things about the first situation of the catalogue, "unknown contact inbound":
- **The default shadows, as a ruler at the desk would.** Where a region has no standing answer to an unknown contact, or its answer's condition does not hold, the governor shadows the contact where the guard, counted without its dug-in point, would refuse it at the region's accepted odds, and stands to otherwise. A standing answer of Shadow still shadows whatever the odds. The owner confirmed this reading on 5 December 2026.
- **A cover never trades a holding position for a losing field.** The guard goes out to cover the approach only where, without its dug-in point, it outnumbers the contact as its commander counts it. It then holds the field even against the point more that the band allows, a tie going to it as the side there first. Otherwise the default applies. This is "go out only at an advantage", read exactly, and the owner confirmed it on 5 December 2026. A looser reading, a guard that at least equals the contact as counted, was measured and rejected: it failed G1 on one stream of the set, where a waking ruler covered a raider it equalled, lost the field the guard holds dug in, and paid to buy the raider off (MvpPlan section 13).
- **A lost track is not inbound.** A contact outside all cover no longer counts as coming, however close its last report put it.

**What it costs, accepted (2026-12-05).** A guard that would refuse a contact outside its works is now shadowed and refuses it at home as well, where before it stood to and fought, so some targets are cheaper to take (D43, 6.2). And a raider that nobody shadowed, because the guard fought it, goes home unidentified, and its track on rails can keep a settlement standing to for days (open question 9).

**Later, not decided: a cell that splits, and postures.** Any answer could be split once along the one thing its situation turns on; or one stance could fill a whole row, with single answers overridden. Both are answers to scope when regions multiply. Postures have a known price: one probe then reads the whole row.

**Decided (D56). Relief is offered as two answers.** *Relieve at once* leaves on the sighting: it arrives first and fights dug in, and a feint can draw it off. *Relieve when the clock starts* cannot be baited, and it fights without the advantage of being dug in. The governor's default is the second. Confirmed by the owner on the scripted nights' measure of 14 December 2026 (D281): neither answer is best on every night, so the choice is real (`Playtests/Rules1-Checks.md`, "Relief on the scripted nights").

**Why.** Each has a named price, and which is right depends on whether the ruler fears a feint or a close fight more. That is a choice of doctrine, which is what the catalogue is for (D7).

**Set aside: free scripting.** Letting players write their own if-then rules is the most expressive option, but it turns the game into programming, is awkward on touch and hard to debug, and ends with players copying the best script from a forum.

**Later, not decided: commanders with character.** Admirals and governors with temperaments of their own could be layered on top of doctrine as flavour. As the base they were not chosen: when a commander's own judgement fails, it feels like the game's fault, and a believable commander is the hardest thing in this design for one developer to build.

**Open.** The catalogue of situations and responses beyond the first; how a standing answer is scoped beyond a region and an operation; and what happens when no doctrine covers a situation. Missions a force carries out on its own initiative are operations (5.2).

### 5.2 Operations

**Decided (D40). Whatever the ruler sets in motion is an operation.** An operation is one order, sent once, that the commander can carry through without hearing from the seat again. It has:

- **an aim**, from a short fixed list: reinforce, strike, scout, found, escort, move the seat;
- **a force and a thrust**, which together set when it arrives, what it burns and from how far it is seen (D22, D27);
- **one end condition**: stay; return by a date; return after its first engagement. An end condition answers to engagements, never to sightings, so that a single picket cannot turn an expedition round;
- **dated expectations**, worked out by the game and not written by the player: when it leaves, turns round, arrives and acts, and when word of each is due at the seat.

The screen marks each expected report and fills the mark when the report arrives. A mark that passes its time unfilled raises "overdue: no word since Tuesday 14:00". Silence is information.

Before it is sent, an operation shows what it costs: the propellant, and what the force's absence leaves without relief until it returns.

Every field is a choice from a list. There is one end condition and no branching; this is not the free scripting set aside under D7.

**Why.** Without it the game speaks first and the player only replies: every situation in the catalogue is something done to the player, and the larger the empire, the more of the play is answering. With it the player speaks first, waiting is a forecast under test, and a quiet visit has something to check. It is also the vocabulary an opponent run by the game needs in order to start anything (7.5), and the far ruler's main verb: inside about ten light-hours a siege is still decided by an order from the seat or by nothing (4.1), and an order whose loop is hours long has to carry its own end.

**What it costs.** More fields on the order composer, and a composer that must still fit a visit of 5–10 minutes. Opportunities (2.3) and governors' requests (5.3) therefore arrive as operations already filled in.

**How it plays.** On Sunday evening the player sends the Home Squadron to strike a raider base near the far cluster: 1 g, return after its first engagement. The composer says: arrives Friday morning; about 25 propellant, half of what home holds; two outposts without relief until it returns. The list of what is expected gains four marks: under way, turned round on Wednesday, arrived, engaged. On Wednesday the second mark fills. On Saturday morning the fourth is still empty: "overdue: no word of the engagement since Friday noon". The news, when it comes, is that the base had moved.

**Provisional** until the stage after B builds its first operation (D271). If players then start fewer than one action in five themselves, or cannot say at the end of a week what they were trying to achieve, this decision is reopened.

**Set aside: aims by region**, in which the ruler names a purpose for each region and governors generate the actions. It asks least of the player, and it has the game plan for them.

**Set aside: a reordered digest alone**, with what is "in motion" listed first. It is the display half of this decision; without an order that carries an aim, the list has nothing in it but convoys.

**Open.** The list of aims; whether a force on an operation carries its own standing answers, which waits on what a force can know (D39); and campaigns, which are operations that share a budget.

### 5.3 Regions and governors

**Decided (D9).** A large empire is ruled through **regions**. A region is a group of settlements and forces under a **governor**, who sits at one of those settlements. The governor applies the player's doctrine (5.1) and a development policy the player sets for the region.

What the player hears depends on distance. A near region reports every event. A far region sends a summary, and detail costs a round trip. Distant knowledge is therefore not only older but coarser. Every region, near or far, also sends its stores once a day in that summary (D60), so a near region's stores are never unknown for want of an event.

**Decided (D60). Every region reports its stores daily, and a threat nobody has heard arrive is watched.** The owner decided two things on 5 December 2026, on what the stage 4 build showed, and settled both readings of them the same day:
- **The daily summary goes to every seat.** A near region sends the same summary a far one does, at the same hour, so its stores reach the seat once a day with their age. The summary a near seat gets carries the stores only, not the tracks: a near region has already passed its tracks on as they changed, and sending them again would mark them heard at the summary's arrival rather than when they were.
- **"Watch: no siege heard."** A threat whose clock waits on a siege, whose contact could have arrived by now, and whose siege nobody has heard begin is not "too late": nothing is known to have begun, and standing orders hold. It is shown in its own state, "Watch: no siege heard", among what standing orders handle, and its ledger reads the same. It goes by when news could arrive here: the state shows only once the earliest arrival plus the light from the region to the seat has passed, because until then a siege that had begun could not yet have been heard. Before that the threat reads as any other moment past and unheard: it could already have arrived, and the news is on its way ("not yet heard").

**Why.** Before the first, the regions within a light-hour of the seat, which are the home and the regions around it, never reported their stores at all: the seat read "no figures yet" for both all week while the far region's were a day old. Before the second, a threat whose earliest arrival had passed unheard read as a lost chance, when the only thing known is that nothing has been heard.

**What it costs.** One message a day from each near region to each seat. A near store between summaries is up to a day old, as a far one is; a supply reserve crossing its threshold still breaks through at once (D51).

**Why.** The player rules a handful of regions, not dozens of settlements, and the summaries keep the reading short however large the empire grows.

**What it costs.** It is another layer to design. And it sets a requirement: a governor has to be at least as effective as managing by hand, or players will manage by hand anyway. For war that means relief has to be a standing answer (D41).

**How it plays.** A morning in month 3, with an empire of three regions. The desk opens on two operations in motion and when their next word is due. The home region shows three live situations the player decides. A region 20 light-minutes away shows one situation an order can still reach, offered with responses; doctrine handled the rest. A region 5 light-hours away sends one summary ("yesterday: two raids handled, one mine sacked, output 92%") and one request from its governor for reinforcements, which arrives as an operation already drafted. That is about six items, the same as in week 2.

**Decided (D51). Growth changes what the ruler decides, not how much.**

- **A rule of scale.** A step of growth that automates a decision adds one at the next scale up. One outpost: orders. A region: doctrine and operations. Several regions: where the propellant sits, where the seat is, and campaigns. Allies: joint operations.
- **Anything with a clock is reported at once,** whatever the distance: an assault, a supply reserve crossing its threshold, the loss of a force. A summary never delays it.
- **A governor's request arrives as a drafted operation,** to send, alter or refuse.
- **One autopilot.** The governor's development policy, the empire of an absent player (7.7) and a settler empire run by the game (7.5) are one piece of machinery.

**Why.** Without the rule of scale an empire six times the size is the same handful of decisions about a smaller share of it, and the ruler's part only shrinks. Without the second point a 24-hour outpost in a region that reports once a day can fall before the first word arrives.

**Set aside: a hard cap on attention**, such as a fixed number of orders a day. It is an artificial rule in a game built on physics, and players resent being told they may not act.

**Set aside: no structure**, leaving the delay alone to discourage distant management. The best way to play would become queueing dozens of delayed orders a day, and when the tedious way is the best way, players do it and hate it.

**Open.** How regions are formed and changed (a region is one bound group, D37; whether it may span more is open); what a development policy contains (proposed and not decided: one dial, grow, arm or ship, and one supply rule, "keep so many days and send the rest to region X"); at what distance reports turn into summaries, and what a summary holds beyond the stores, which every region sends daily (D60); what a governor may ask of the player; and whether a governor's settlement serves as the successor seat (4.3).

**Amended (D110, D112, [Overhaul.md](Overhaul.md)).** For the overhaul, a governor's plan is a dial of grow or arm, a supply rule that alone says what leaves the colony, and one named project the governor works towards.

**At Valen (D114, D145, D152; `Overhaul.md` 2.12).** What the player hears depends on governance, not distance: a governed colony reports as a far region does, whatever its distance, with the daily summary and anything that has a clock at once (D145). A governor may ask for reinforcements, goods, a change of project, or leave to found inside its own group, each as a drafted operation; its temperament shapes how readily (D114). The home group is not governed: its settlements stay hand-run after the charter (D152).

## 6. The four Xs under delay

Exploring and expanding are still to cover, and with them the reason to extend at all: what an empire gains from what it risks (7.1). Fighting has its first decisions in 6.2.

### 6.1 Resources

**Decided (D21). One pool per region, real convoys between regions.** The settlements of a region are light-seconds apart, so they share one stock, and hauling inside the region is automatic. Between regions, goods travel in real freighters that take days, show on the map and can be raided.

**Why.** The logistics that matter stay physical, and the bookkeeping stays at the level the player already rules at (D9). It also settles what the mockup's resource bar shows (4.2): the pool of the region in view.

**What it costs.** A single mine cannot be starved by itself, and the design has to say what a hostile fleet inside a region does to its flow.

**How it plays.** A far region ships propellant home once a week, 11 days in flight at freighter thrust. If raiders take a convoy, the digest shows "home supply at risk: reserve 18 days".

**Set aside: a stock in every settlement**, with all goods moved by freighter. It is the most physical option, but thirty stockpiles and dozens of routes are the tedium that regions were chosen to remove.

**Set aside: one stockpile for the whole empire.** Goods would cross light-hours instantly in a game where even news cannot, and convoys, supply lines and raiding would disappear.

**Decided (D22). Speed costs propellant.** 1 g is the most a warship can do, not what it must do (this refines D2). A ship can fly at lower thrust and burn far less, so every journey is a choice between fast and expensive or slow and cheap. Propellant is the strategic resource.

**The physics behind it.** A ship that accelerates to the midpoint and brakes changes its speed by `2 × √(distance × acceleration)` in total. At a tenth of the thrust the journey takes about three times as long and needs about a third of that change in speed, and the propellant a rocket needs falls faster still. How steep the cost curve is in the game is a tuning matter.

**Decided (D45). Two goods, one trophy cargo, no money, and two drains.**

- **Materials** come from rock and are spent on settlements, strength and sensors. **Propellant** comes from ice and is spent on industry, on the upkeep of forces and on flight. A third thing, found only far out, is not a stock: it is a named consignment that, delivered by a real convoy, counts towards honours (7.6).
- **Every point of strength burns propellant every day,** at one rate, in dock or under way, drawn from the pool of the region it is in. A force away from its own pools lives on what it carried or is sent.
- **A store has a limit and a reserve.** A settlement's store holds at most about two weeks of what its region makes. About one week of it is a reserve that cannot be plundered (7.1). A region spends or ships what lies above its limit by standing policy, so that a full store never needs the owner's hand.
- **Nothing changes hands except by convoy,** a trader's goods included, and a convoy pays for its flight. Captured cargo is kept.
- **No journey is free.** Propellant is charged on the whole force, and a journey inside a neighbourhood has a listed cost.
- **Every home can always run.** Every home has thin ice: enough for the home and a small guard at low burn. What makes one home richer than another lies inside the home settlement, which cannot be taken (D11). A far region feeds the forces stationed there and sends home what earns honours; a home never depends on it.

**Why.** Nothing in the first rules recurred or grew with size: left alone for a fortnight, the first scenario gained three quarters again in materials and half again in propellant, and holding anything cost nothing. In a universe that is never reset (D17) that makes never fighting the best policy, and a newcomer's neighbours richer for ever. Upkeep is the one brake that binds every point of strength whoever owns it, so neither an alliance nor a second account steps round it. A flat rate keeps the choice of D22 intact: fast still costs about three times what slow does.

**What it costs.** A number that falls while the player sleeps. And the drains bound age and not size: a larger empire's stores are larger. What bounds size is that a thin holding stays cheap to take, so no protection is added outside the home beyond those of 7.1 and 7.2.

**Not in the first playable.** A fortnight cannot show a drain. The first playable carries only "no journey is free" and the reserve.

**Set aside: a cost on distance from the seat.** Output that falls with a region's delay to the seat taxes expansion before expansion has a reward, turns the seat into an accounting variable, and falls on the lone ruler while a federation, or a second account with a local seat, escapes it.

**Set aside: rich ice on bodies that can be captured beside a new neighbourhood.** It draws established empires to exactly where newcomers start.

**Proposed with D22, not separately decided.** A ship that burns briefly and then coasts would be the cheapest and the darkest way to travel (4.1).

**Open.** The rate of upkeep and the limits, which are to come out of a model and not out of a head; what a hostile fleet does to a region's flow; how convoys are set up without becoming a chore; the propellant cost curve; and what draws an empire outward.

### 6.2 Fighting

Where forces can meet is decided in 3.2 (D37); what a siege's clock is, in 7.2 (D13).

**Decided (D43). What a siege takes.**

- **Raiders sack; empires capture.** Raiders empty what lies above the reserve (6.1), stop the settlement's output for about a week, and leave. Only an empire captures. A captured settlement keeps its site and about half of what was built.
- **A completed siege has a stated prize:** the site, the half, and any garrison that did not get away. Sites differ in worth, so a bare site is still worth taking.
- **The prize, as read and confirmed (2026-12-05).** The half is half of what the settlement itself makes, kept for good from the capture. The garrison that did not get away is a guard taken behind the shield, worth 20 materials a point (D57). A capture takes none of the region's stores: a store belongs to the region, not to the settlement. The attacker's bill for every target of the first scenario is measured on these readings in `Playtests/Rules1-Checks.md`.
- **The trade doctrine makes, accepted (2026-12-05).** Since the default shadows a contact the guard would refuse outside its works (D55, amended), such a guard refuses it at home as well and is taken behind the shield, where before it stood to and fought. Measured on the first scenario, Pale Harbor falls to a raider of 3 where it needed 4, and its capture repays in 4.7 weeks flown in at 0.1 g and 5.8 at 0.3 g, inside six, where it took 6.7 and 8.2; at 1 g it takes 7.9 weeks, where it took 10.9. A capture of Vesper Works keeps its guard of 3 and repays at once. The owner accepted this as the trade doctrine makes for a night that costs the same asleep and awake.
- **Plunder is cargo.** What is taken has to be carried home, and can be raided on the way.
- **One lever on a siege's length.** The clock of D14 is the only one; no second rule lengthens it.
- **A siege that nothing can reach is one decision,** not a countdown read at every visit.

**Why.** Every rule so far protected a defender, and none said what an attacker gains. Without a prize the safe strategy is never to extend and never to attack, and nothing then happens to anybody. Capture has to keep about half or conquest never repays its propellant; it must not keep everything, or the estates of those who stop playing pass whole to the neighbours who stayed.

**What it costs.** Any prize large enough to draw an attacker is a loss to the defender, and the yardstick of 7.1 has to hold against it.

**Open.** What happens during a siege and what each side can do; and whether any attack still pays once every protection and both drains are in. The test is one page: the attacker's bill and prize for every target in the first scenario. If no target pays, a protection comes out.

## 7. The MMO

What is decided about loss, the night, other players, persistence, opponents run by the game, winning and absence. The details of play between humans are mostly open. The section keeps its name; the game is designed for one to fifty humans (D34).

### 7.1 What a player can lose

**Decided (D11). The frontier is at risk; home endures.** Outposts and whole regions can be raided, captured or destroyed. A player's home settlement can be besieged and plundered, but it is never taken from them. A player risks exactly what they chose to extend, and can always rebuild.

**What it costs.** An enemy can never be removed for good, so wars end in exhaustion or in peace, not in victory. That bears on what winning means (open question 12).

Two rules, decided with D11, make a loss the player did not see feel fair:

- **Every loss was a risk the player was shown.** Each settlement displays its response budget (D42) before anything happens: whether it holds without the player, needs the player within so many hours, or cannot be relieved.
- **Every loss tells its story.** The last transmission always reaches the player: what was seen, which doctrine was applied, and what it saved.

**How it plays.** In week 8 the player founds an outpost 5 light-hours out. The screen says "cannot be relieved: help 17 days away", and the player accepts that. On a Tuesday at 02:00 ships arrive with their drives off, and the siege clock starts. At 07:00 the player reads: "Unknown ships at 40,000 km, no drive signature. Doctrine applied: holding." An order can still reach the outpost with fourteen hours of its clock left; nothing the player owns can reach it in seventeen days. If they are raiders, the next report is the sack: the stores above the reserve are gone and the outpost is dark for a week. If they are an empire's, the player chooses how it ends, and on Wednesday reads the last transmission: "Stores destroyed. Crew away in the tender. Transmission ends." The crew is saved, home is untouched, and the player may never learn who did it.

**Decided (D42). The response budget; D12 with a unit; and what plunder takes.**

- **The response budget.** Each settlement displays three figures: the shortest warning a dark approach could give (D52), its siege clock (D14), and how long help needs to arrive, counting the time for the report to reach the seat and the order to return. They are reduced to one line: "holds without you", "needs you within 11 hours", or "cannot be relieved: help 17 days". The line is shown for an attacker who is seen coming and for one who is not.
- **D12, restated.** One attack that could not be answered costs at most about a week of the output of the region it struck, forces included. It is still a tuning target and not a rule of the game, and it is held by structure where it can be.
- **Plunder.** A completed siege takes half of what the store holds above its reserve (6.1), as cargo (6.2).
- **A second yardstick, for absence,** whose figure is to be set: two weeks away costs at most about so many weeks.

**Why.** The first measure compared help with the warning that an attacker burning in at 1 g would give. A patient attacker gives about an hour, not days (D52), and a settlement is saved or lost by help against the warning *and* the clock. The display that carries the first fairness rule would have been wrong on the first day. And "a week of progress" had no unit, so the yardstick could be neither met nor missed; with a store that is capped and a reserve that cannot be taken, a completed siege cannot take more than about half a week of a region's output from its stores.

**What it costs.** Nearly every holding far from help will read "cannot be relieved". That is honest, and it is a reason to give extending a reward (6), not to hide the figure.

**Forces.** A squadron lost in one night is worth more than a week of its region's output. The guard behind the shield (D54, 7.2) is what brings forces under the yardstick: a guard that would lose is not destroyed in the night, and its owner decides its fate in the morning.

**Decided (D12), as first worded on 3 December: one bad night costs at most about a week of progress.** Restated above by D42.

**Set aside: everything can be lost.** It gives the highest stakes, but the strong eat the weak and casual players leave after their first bad night.

**Set aside: nothing permanent.** Nobody would quit over a loss, but "outposts can be destroyed" would leave the concept and the fourth X with it.

**Open.** What "home" is exactly and whether it can move, and how it relates to the seat of command (4.3), which travels; whether a repeated plunder of the same settlement needs a longer clock; the figure of the yardstick for absence; and how far an attacker can stay unidentified (inside sensor cover, hardly: D52).

### 7.2 The night

The goal is that a player never has to act urgently at night (1). Far from the seat the delay achieves part of it unaided: when the news is five hours old and an order needs five more, being awake changes nothing for a fight or a convoy. A siege is still the player's to answer there, because by D13 it outlasts the round trip. Near home the delay achieves nothing, because a neighbour 400,000 km away arrives in 3.5 hours (3.2).

**Decided (D13). Slow sieges.** No settlement can fall in less than 24 hours of assault, and larger ones take days. Ships and convoys can still be lost quickly, and doctrine decides their fate.

**Why.** Every assault lasts a full day, so it always includes the defender's waking hours, whatever their time zone. It is an invented rule that is easy to believe, because a dug-in settlement is hard to take. And a siege that lasts pulls allies and relief fleets into the fight.

**What it costs.** There are no lightning strikes on settlements, and an attacker has to hold position for a day or more, exposed to relief forces. Relief at 1 g covers 0.12 AU inside a 24-hour clock and 1.1 AU inside 72 hours, so an outpost can be relieved only from its own neighbourhood; that keeps power local, and it means that for most of the map the waking hours hold no way to save a settlement. And the clock protects walls, not forces: a fleet at double strength arriving in the night would destroy a standing guard and start every clock in the region; D54, below, answers that.

**How it plays.** The player goes to sleep at 23:00. At 02:00 a neighbour lights their drives, and the player's sensors see it at once. At 05:30 the fleet arrives; doctrine holds the guard and docks the freighters, and the siege clock starts. At 07:00 the player wakes to "Outpost under assault since 05:30. It cannot fall before 05:30 tomorrow." The home squadron is 3.5 hours away, so relief can arrive before noon. For the outpost, the night cost nothing that being awake would have prevented.

**Decided (D14). Starting values.** 24 hours for the smallest outpost; several days for a developed settlement. Both are provisional until a prototype has tested them.

**Decided (D54). The guard behind the shield.** A guard that would hold the field still prevents the siege. A guard that would not is taken inside instead of being destroyed. It is lost with the settlement or, at a home, when the home is plundered. Before that it may sally, without the advantage of being dug in, or leave.

**Why.** Awake at the moment a neighbour's drives light, a player could move a guard out of the way for almost nothing; asleep, a guard that stood against double its strength was gone by morning, and it is worth more than the week of D12. This is D13's own argument taken one step further: it does not make the guard safe, it moves the guard's fate into the defender's waking hours. And of the two candidates it is the kinder to the attacker: a guard that withdraws escapes whole, while a guard inside is part of the prize unless its owner acts.

**What it costs.** One more rule on the defender's side, in a design where the rules already favour the defender, and defenders may sit in port. Hence the limits of 6.2: one lever on a siege's length, and no further protection outside the home.

**How it plays.** The player goes to sleep at 23:00. At 23:10 a neighbour lights the drives of a fleet twice the size of the home squadron. At 02:40 it arrives; the squadron is taken inside, and the siege clock starts. At 07:00 the player reads: "Home squadron behind the shield since 02:40. Outpost cannot fall before 02:40 tomorrow." The morning holds three choices: sally and fight outside the shield, slip the squadron away to fight another day, or wait for an ally. Nothing was lost in the night; what is lost by tomorrow is the player's doing.

**Provisional** on the scripted nights of MvpPlan S4.11, which run under this rule and under the alternative, kept behind one tuning value (`Tests/GameLogicTests/NightTests.cpp`; D271). If, on any night of the set, what is lost for good over the day after the raider arrives differs by more than a tenth of a week's output between a ruler who visits four times a day and one who never leaves, the decision is reopened.

**Set aside: withdraw.** A guard that would not hold the field leaves whole for the region's nearest other settlement. It needs no new rule, but every clock then starts unopposed, the fleet is never at stake, and a lone settlement's guard has nowhere to go.

Held in reserve: slow battles, in which every engagement lasts half a day or a day. It is one rule for forces everywhere, and it adds clocks to watch.

**Proposed, not decided: quiet hours.** The game holds its alerts until the player's morning.

**Set aside: chosen windows**, in which a defender sets the hours when their settlements can be finished off. It is the strongest protection, but it is an artificial rule in a game built on physics, and attackers resent fighting on the defender's clock.

**Set aside: no extra rule.** Doctrine and bounded loss alone would leave the night raid as the best raid, and players would set alarms.

**At Valen's bases (D135, D136, D163, D167, D172; `Overhaul.md` 2.11).** These hold for the overhaul's bases, and not for Arden's settlements above. A base's Defences defend it with their dug-in points even when no ship stands there; with no guard the walls are the defender, and with a guard the two add up (D135). Each dug-in point the walls lose takes a level of Defences with it, rebuilt at its normal cost and time, and with a guard and the walls together the losses fall on the ships first (D136). A raid is one story: its inbound card gives way to the siege's, and the raid is over only when the siege ends, beaten off, sacked or paid off (D163). After a sack the raiders leave with their plunder, and the siege ends with it: one sack (D167). A home's siege clock is 7 days, and is tuned from G0's logs (D172).

**Open.** What happens during a siege and what each side can do; how its length grows with the size of the settlement; after how long a home is plundered; and quiet hours. A siege clock restarts when the besieger leaves or is driven off (D41).

### 7.3 Talk outside the game, and second accounts

Two allies in a voice chat are a faster-than-light radio, and a second account placed beside a rival is a free spy post. Neither can be prevented, so the design takes a position on both.

**Decided (D15). Words are instant; deeds obey light.** Players talk freely, in the game and outside it. The server guarantees that everything in the world still travels at light speed: orders, reports from a player's own forces, doctrine changes, treaties and trades.

**Why.** It is an honest rule that can actually be enforced. And it makes a local ally the natural cure for lag, which gives the MMO its social heart: a large empire needs friends who live where it cannot reach in time.

**What it trades away.** This trades against the first test of section 1 as it was first written: between humans, news is instant. Only forces stay bound, and the test is worded to say so (1). For allied players the delay therefore binds command and not knowledge: a group that shares a channel sees a live picture where a lone ruler sees an old one, and an alliance of compact empires never needs a governor. That is accepted, and nothing that is meant to be fair is built on the age of information.

**How it plays.** An ally lives near the player's far region, 5 light-hours from the player's seat. At 02:00 the ally sees raiders heading for the player's mine and sends a message at once. Even if the player is awake, an order sent at 02:05 arrives at 07:05; the raiders arrive at 02:30, and doctrine has already acted. The early news bought nothing. What changes the outcome is the ally sending their own squadron at 02:05, which arrives at 05:35.

**Set aside: fighting it**, by delaying in-game messages and forbidding sharing. It cannot be enforced, and honest players would get slower messages while everyone else used a chat program.

**Set aside: ignoring it.** Players would find the holes, and the rules would stop meaning what they say.

**Decided (D16). Second accounts are forbidden by rule and made weak by design.** The rule is one account per person per universe. A hobby project cannot police that, so the design carries the weight:

- A newcomer does not choose where they start (D46). People who register together start together, and that is welcome.
- Nothing changes hands except by convoy (D45), so feeding one account from another is slow, visible and open to raiding.
- A captor keeps half of what a captured settlement makes, for good, and any garrison taken behind the shield (D43), so losing one's outposts to a friend on purpose is a poor trade.
- Every point of strength pays its upkeep whoever owns it (D45), and honours grant nothing (D48).

This matters because "home endures" (D11) would otherwise turn a second account into a post that can never be removed. It is still a sensor post: how far a home sees is open.

**Proposed, not decided: a treaty is one shared record** between two empires of one neighbourhood, by which each side's reserve may relieve the other's settlements there (D41). An attack in sight overrides it. It gives an honest player what a second account would. It is not decided because one objection from the review stands unanswered: any promise that distant forces go on honouring until the news reaches them is a window for a betrayal timed to the minute.

**Open.** What else the game offers allies, and at what speed; the form of in-game chat; how treaties and trades travel; and how far a home sees: either the largest sensor's reach is held under the distance between neighbourhoods, or an established empire watches a new neighbourhood, forty minutes late.

### 7.4 Persistence and population

**Decided (D17). One persistent universe that grows.** The universe never resets. Newcomers arrive in groups in a fresh **neighbourhood**: a cluster of bodies light-seconds apart, such as the moons of a giant planet. Neighbourhoods lie light-minutes apart and days of flight from each other.

**Why.** Distance gives a new neighbourhood days of warning and makes it dear to hold from afar, and newcomers start among neighbours to talk to. The slow far-frontier game, which takes months to reach, can actually happen. Only this game can do it, because here distance is real.

**What distance does not do.** It is a warning and not a wall: flight time grows with the square root of distance, so a neighbourhood four times as far is only twice as long a flight, and the newest of hundreds would still be under three weeks from the oldest. What protects a newcomer is what can be taken from them (7.1), not where they are.

**What it costs.** There is no clean ending, so winning needs another meaning (open question 12). Balance mistakes stay in the world. Inactive empires need a rule.

**How it plays.** In month 0 the universe opens with one neighbourhood: the first human, and four to six empires run by the game. While it is the open neighbourhood, every newcomer starts there. At the end of the first age a second opens 40 light-minutes away, about 6 days by ship, whether or not anyone has arrived, and becomes the open one. An established empire can reach it after a week's flight. It cannot remove a newcomer (D11), cannot take anything in under 24 hours (D13), cannot plunder a store's reserve (D42), and pays more propellant for the crossing than a young home's store returns.

**Absence.** An empire whose owner is away runs on its doctrine and its governors (5.1, 5.3). The details are open.

**During development** test universes are wiped as needed. Persistence is the target for the finished game.

**Set aside: seasons**, in which a universe ends after some months with a ranking and restarts. They give a clear winner and a level start, but the months-long expeditions that make this game different would barely begin before the reset, and players who fall behind leave, so every season ends half empty.

**Set aside: many separate universes**, opened one after another. They split a small population into rooms that cannot reach each other, and old universes slowly die.

**Decided (D18). The universe works with a single human player and scales up from there.** The floor first proposed was 20 players; the owner set it lower, because at the beginning there may be one. **AI-run empires fill the places that humans do not.**

**What follows.** The game has to be fun for one human among AI empires. That is also good news for building it: the first playable needs no other humans. The cost is that the AI ruler becomes real work and carries the early experience. D7 set aside commanders who act on their own judgement as the hardest thing here to build, and AI empires must not bring that back through another door; D47 (7.5) stages them accordingly.

**Decided (D34). The game is designed for one to fifty humans, alone first.** One to three neighbourhoods; five hundred humans is a stretch and five thousand is out of scope. The fewest the game must be fun for is one. One human among empires run by the game is the ordinary state of every neighbourhood, not only the first: the people who start together do not all stay, so D18 is not the way into D17 but what D17 becomes.

**Why.** There is one developer, no server is decided, and the first decisions about other players (D15, D16, D17, D25) were tuned to hundreds of rulers and about ten arrivals a month, while D18 and the first playable are tuned to one. Nothing was designed for two to fifty, where the game will be for a long time. Every rule about other players is now judged at the population the game will have.

**What it costs.** A smaller promise than "MMO". The word stays in the glossary and leaves the first line.

**Decided (D46). Where a newcomer starts, how the world grows, and what the first universe is.**

- **One neighbourhood is open at a time, and it takes every newcomer.** Company comes before a level start: at a few arrivals a month a neighbourhood kept for those who arrive together would hold one person.
- **An account that reaches no milestone lapses after two weeks away,** and its place is freed.
- **A neighbourhood holds four to six empires run by the game,** not one for every empty place; the rest is room to expand.
- **The world grows on the clock as well as the count.** Each age (7.6) opens the next neighbourhood whether or not humans arrived, so a lone ruler always has a farther frontier.
- **The first public universe is a test universe.** It says so, states the least time it will run, and carries its chronicle forward. "During development" below already allows it; nothing about D17 is reopened.

**Why.** The first examples disagreed about where a newcomer starts: in a fresh neighbourhood (D17), beside a four-month veteran (7.5), or in a place freed by conquest (7.7). With one human, a rule that opens neighbourhoods by population opens none. And nobody can tune a world that is never wiped without having run one to its end.

**What it costs.** The level start, at low population. And a universe that players know will end may hold them less.

**Set aside: only the newest neighbourhood, never refilled.** It gives a level start at scale and an empty one at the rate people will actually arrive.

**Set aside: new neighbourhoods far out,** at 20 to 30 AU, to shelter newcomers. Four to six times the distance buys only two to two-and-a-half times the flight, and it doubles a newcomer's thinnest weeks.

**Open.** How many places a neighbourhood has (20 is the figure used so far, not decided); who hosts the universe, and for how many; and what happens to an empire whose owner never returns.

### 7.5 AI empires

**Decided (D19). AI empires play by the same rules as players.** An AI empire has a home, a seat of command, governors and doctrine, and it obeys the light delay. Its ruler is simple: a preset temperament, such as trader, settler or raider, that picks from the same catalogue of responses a player uses.

**Why.** It is a fair opponent that the same fog can fool. It needs little new machinery, and it exercises every system the human game needs.

**What it costs.** The AI ruler still has to plan expansion and war, which is real work.

**Built in stages (D47).** See below.

**Decided (D20). Two rules for AI empires.**

- **Always labelled.** An AI empire is never passed off as a human.
- **AI homes can fall.** Unlike a human home (D11), an AI home can be conquered for good. That gives players real victories, and it clears places as humans arrive. A trader is not an empire and has no home to conquer (D47).

**Decided (D47). Opponents run by the game are built in three stages, on one autopilot.**

1. **Raiders with bases, and traders.** A raider base can be found and struck, and another is seeded farther out when it falls. Raiders enter through the sensor model from outside cover, and launch operations (5.2) by a seeded rule, one at a time, from what their own base can see. Traders belong to the world and cannot be conquered: they are the supplier of last resort, and the ceiling on any price.
2. **Settlers.** They run on the autopilot of 5.3, the same machinery as a governor and an absent player's empire. They grow, defend, and offer fixed services.
3. **Rulers that plan war.** Not before the first two have been played alone for a month.

"Same rules, always labelled, never cheats" (D19, D20) stand at every stage: a raider reads the view of its own base and never the truth (D39).

**Why.** A temperament that picks from a catalogue of reactions can only react, so it has nothing to start; and one probing ship reads it for good. A ruler that plans war under fog is the commander with judgement that D7 set aside, at the scale of an empire. One autopilot used three ways is built once and tested once, and D9 needs it in any case.

**What it costs.** For now the game-run neighbours do not wage planned war. And one autopilot is one policy to learn: it has to be safe by being right, not by being secret, which is why its defaults are the best replies (5.1).

**How it plays, for a lone player.** On day 1 the neighbourhood holds the player's outpost and labelled neighbours: a trader, settler empires, and raiders whose base is somewhere out of sight. In week 2 the trader offers metals, and raiders probe a mine that cannot be relieved, where doctrine answers. In month 2 the player finds the raiders' base and sends an operation against it; after three days of siege it falls, the first conquest, and a new base is seeded farther out. At the end of the age a second neighbourhood opens, held by settlers. In month 4 a second human joins the open neighbourhood.

**Set aside: environment only**, with raiders and traders spawned by the game and no rival empires. It is cheap, but it gives a lone player nobody to fear, negotiate with or conquer.

**Set aside, for good: an AI that cheats** by seeing everything and acting instantly. An opponent that the delay does not bind breaks the one rule the game is built on.

**Open.** The temperaments; how an AI ruler plans expansion and war, at the third stage; and what fixed services a settler offers. A conquered AI empire's settlements are captured like any other (D43).

### 7.6 Winning

A persistent universe (D17) in which home endures (D11) has no classic 4X ending. Something has to stand in its place, or a player asks "what am I doing here?" after a few weeks, and a lone player among AI empires asks it sooner.

**Decided (D25). Ages and honours, and a ladder of personal milestones.** The universe is never wiped, but time is divided into **ages**. At the end of each age, honours are awarded in several different categories, such as richest trade, greatest explorer and fastest rise, and they are entered in a permanent **chronicle**. For the first weeks a ladder of personal milestones (first region, first expedition, first conquest) carries a player until there are rivals to compete with.

**Why.** It gives a regular finish line with no reset, and several ways to win, so a newcomer or a trader can take an honour.

**What it costs.** The categories have to be designed with care, because players will chase whatever is honoured.

**Set aside: no winning**, a pure sandbox. It suits a crowded universe with player politics and suits one human among AI empires badly.

**Set aside: a standing ranking** by size, wealth or power. It rewards exactly the sprawl the delay is meant to punish, and a newcomer can never reach the top.

**Decided (D48). Honours measure what was done, and grant nothing.**

- An honour counts what was done within the age, never what is held. "Farthest reach", one of the first examples, rewarded exactly the sprawl a standing ranking was set aside for, and could be won by one ship on a low burn outward for the whole age.
- Honours are awarded in each neighbourhood as well as across the universe, so that there is a finish line at any population. For a lone ruler the chronicle's past ages are the rival.
- An honour grants nothing. It is then not worth feeding a second account to win.
- The chronicle records named operations (5.2) with their dates, and every last transmission.

**Later, not decided: great works.** For example, the first alliance to launch a colony ship to a second sun opens that sun for everyone, so that winning grows the universe (3.1).

**Open.** How long an age lasts (longer than the longest operation); the honour categories; the milestones; and whether a ruler declares ambitions at the start of an age.

### 7.7 Inactivity

**Decided (D26).** An empire whose owner is away passes through three stages:

- **A short absence.** The empire runs on its doctrine and its governors: the autopilot of 5.3, standing relief (D41), a guard that cannot simply be destroyed in the night (D54), and a reserve that cannot be plundered (D42).
- **After 4 weeks away** it is marked dormant, to its owner only (D48). It keeps running, and its home stays protected.
- **After 6 months away** it becomes an AI empire (7.5). It loses the protection of its home and can be conquered, which frees the place. A returning player starts again in a fresh place and keeps their chronicle and their doctrine.

Both periods are starting values. An account that never reached a milestone lapses much sooner (D46).

**Decided (D282). At Valen, D152 trades against D51 on absence.** D51 makes an absent player's empire one autopilot with a governor's development policy. D152 keeps the home group hand-run after the charter, so at Valen the home has no autopilot: while the player is away nothing there chooses what to build next. Its doctrine and its walls answer a threat (D135), and a supply rule set at home runs on (D148). The governed colony keeps D51's autopilot. What is traded is a home that builds for an absent player, for a home that stays in the player's own hands.

**Decided (D48). Dormancy is never shown to others, and news coarsens with age.** A mark that others can see is a target mark. And a player back from a fortnight reads a page and not a backlog: old news is summarised by age as D9 summarises it by distance.

**Set aside: an absence stance that a player enters by not visiting,** in which output stops and stores go to a vault. A ruler who saw a fleet two days out would simply stay away.

## 8. Tuning values

| Value | Setting | Status |
|---|---|---|
| Game time against real time | 1 : 1 | Decided (D1) |
| Speed of light | the real one, 299,792 km/s | Decided (D1) |
| Greatest warship thrust | 1 g (9.81 m/s²) | Decided (D2, D22); not yet tested in a prototype, and compared against other settings before the layout is fixed (D38) |
| Delay scale (light-time per unit of distance, against the real value) | 1 | Decided (D38) as a named tuning value; the first playable is also played at other settings and with the delay off |
| Length of a normal visit | 5–10 minutes, a few times a day | Decided (D10) as a design target |
| The most one unanswerable attack may cost | about a week of the struck region's output, forces included | Decided (D12, restated by D42) as a yardstick; forces come under it through D54 |
| The most two weeks away may cost | to be set | Open (D42) |
| A store's limit and its reserve | about two weeks and one week of the region's output | Decided (D45) as starting values |
| Plunder at the end of a siege | half of what lies above the reserve | Decided (D42) as a starting value |
| What a captured settlement keeps | half of the settlement's own output for good, and any garrison taken behind the shield at 20 a point; no stores | Decided (D43, amended 2026-12-05) as a starting value |
| Upkeep per point of strength per day | to come out of a model | Open (D45) |
| The odds a force will accept | evens, 1.5 to 1, 2 to 1 or any odds, per region | Decided (D55) as starting values |
| Shortest siege, smallest outpost | 24 hours | Decided (D14) as a starting value |
| Siege of a developed settlement | several days | Decided (D14) as a starting value |
| Smallest population the game must work with | one human, with AI empires | Decided (D18) |
| Population the game is designed for | 1 to 50 humans | Decided (D34) |
| Places in a neighbourhood | about 20 | Used in examples; not decided |
| Empires run by the game in a neighbourhood | 4 to 6 | Decided (D46) as a starting value |
| Absence before an account with no milestone lapses | 2 weeks | Decided (D46) as a starting value |
| Absence before an empire is dormant | 4 weeks | Decided (D26) as a starting value |
| Absence before an empire becomes an AI empire | 6 months | Decided (D26) as a starting value |

## 9. Risks and the first playable

**Decided (D30). The first playable is an MVP; the paper playtest and the text-only prototype are skipped.** This replaces D29. The MVP is the smallest build of the real game, drawn and playable by touch, that one person can play for two weeks in real time. Five choices for it were decided by the owner (D31): the game starts in month 3 with the empire built; the seat can move but cannot be lost; text is drawn from a DirectWrite atlas; the owner is the only player; and touch is tested on a Snapdragon X-class tablet.

**Amended (D86, [Overhaul.md](Overhaul.md)).** A new run begins at an outpost. The Arden month-3 start of D31 stays as a test scenario, for G1's sweeps and as a reference for what an empire grows into.

**Decided (D32). The MVP is built to [MvpPlan.md](MvpPlan.md)**, an implementation plan in stages, revised on 4 December 2026 under D36 and D53. It carries over the scenario and the first catalogue of five situations, which were written for the paper playtest. It also fills one gap in 5.1 with a default the playtest is to confirm: when a situation comes to the player and when the local commander applies doctrine (the "act-by" rule, MvpPlan 3.11).

**Decided (D53). The first playable is built directly as the MVP application; there is no paper stage and no console stage.** This replaces the first two steps of D35, which had put a paper sitting and a console version of the loop ahead of anything drawn. The owner wants the first thing played to be the game itself, drawn and under the finger, because how it looks and feels is part of what is being tested.

What stands from D35:

- **Lists before the map, inside the MVP** (D49). The loop is first played on four screens of lists; the map of beliefs and the timeline are built next, and before the playtest, so that the playtest judges the whole look.
- **Every stage that ends in play has its question and its criteria written beforehand:** what counts as a pass, and what as a reason to change course.
- **The rules are held by tests before they are played.** Every response has to be the best answer somewhere; the same generated fortnights are run at several delay scales and the decisions that differ are counted (D38); the same night is run for rulers who visit rarely, often and always, under each candidate rule for the guard (7.2).

**Why.** A report that reads well as text on a console says little about whether it reads well on a tablet, and the look of the thing is a reason to build it at all.

**Risk noted in review.** The question of whether the loop is fun (risk 1) is again answered only after an engine draws text and lists, as under D30. The review had recommended an evening on paper first, because it costs nothing and finds the rules that conflict while they are cheap to change; the catalogue now goes into code unplayed, written to the review's arithmetic and not to anyone's experience of it. Two things that depended on the console go with it: players who take part by chat without installing anything, and a week with two seats played by file. And the first session (D50) cannot be tested by a build that starts in month 3.

**Decided (D36). The playtest's choices, amended.** D31 stands except in two things. The owner is not the only player: at least one other person plays the build, and people who did not build it read its screens; a build's author is a fair test of when to stop and not of whether to go on. And the scenario gains something to want and something far away to act on: an aim (a raider base to find and strike), one founding, a reinforcement already in flight to the far region, a ruler who starts aboard the court ship, and raid plans of which at least one is written to break the rules. The owner visits when he wants to, not to a schedule.

**Set aside (D30, and again by D53): paper, then text first, then map first** (D29). The owner chose to go straight to the MVP. D35 reinstated a paper sitting and a text-first stage for a day; D53 set them aside again.

**Decided (D68). The tutorial comes before G1's play half.** G1 asks whether new players can say why outcomes happened, and testing that on a start the owner found impenetrable would measure the onboarding, not the game. D63 and its rerun go ahead in parallel.

**What it costs.** G1's play, and with it real height (MvpPlan S5.5) and the choice of layout or thrust (open question 18), move back by one stage of work.

**Amended (D87).** The tutorial and G1's play half are on hold while the overhaul is designed (2.2, [Overhaul.md](Overhaul.md)).

Risks, the most dangerous first, each with the cheapest test that would retire it. The list is the design partner's:

1. **Commanding by report and doctrine may not be fun.** The game's reply half is the loop "read a report, decide or set a standing answer, wait, read the outcome". If that feels helpless or dull, nothing else matters. Test: the loop on the MVP's list screens, first with time sped up and then in real time.
2. **The pace may not hold a player.** Nobody knows yet whether a player returns a few times a day for weeks. Test: a week in real time, twice, on the MVP, by the owner and at least one person who did not build it, with a log of every visit and no instruction about how often to come.
3. **The catalogue of situations and responses may be shallow.** Test: every response worked through against the fight rules by a test; a thousand generated fortnights, logging which responses are best and which never are; then the playtest's own log of what was chosen.
4. **Old and uncertain information may be unreadable on a touch screen.** Test: three people who did not build it read the far-frontier screen and the map of beliefs on an ARM64 tablet.
5. **Opponents run by the game may not be believable neighbours.** Test: a month alone among seeded raiders and autopilot settlers. The first playable cannot test this; it has scripted raiders only.
6. **Working out what every place knows may be too slow.** Test: a headless neighbourhood of twenty empires, measured, as soon as sensors exist.
7. **The whole may be too much for one developer.** Answer: build in stages, each one ending on a question about play.
8. **The game may be an inbox.** Test: the share of actions a player starts unprompted. Under one in five, it is.
9. **The delay may decide nothing where players are.** Test: the same play with the delay switched off, and at a larger scale; count the decisions that differ (D38).
10. **Presence may still pay.** Test: the same night for a ruler who visits four times a day, one who checks every half hour and one who never leaves; compare what was lost for good.
11. **A universe that is never wiped may not be tunable.** Test: a headless run of two years, a veteran against a newcomer, with and without the drains of D45.
12. **One human among empires run by the game may run out of world.** Test: the month alone of risk 5.

## 10. Consequences for the code

Candidates only, for the owner to act on. Nothing here is a rule until it is written into `AGENTS.md`.

- **From D1:** the world spans from metres around a station to more than 10^14 metres at 1,000 AU. A 32-bit `float` holds about seven significant digits and cannot store a position at that scale; world positions need a wider type, and which one is an engineering decision.
- **From D5:** a player has exactly one point of observation. Everything a client is sent has to be worked out on the server from what could have reached that point by that time; the client is never sent the true state of anything else, because a client that holds the truth can be made to show it.
- **From D15:** every deed (an order, a report, a doctrine change, a treaty, a trade) is delivered by the server at light speed. Chat between players is the one channel that is not.
- **From D19:** an AI ruler is given exactly the knowledge a client at its seat would be given, by the same path. It has no access to the true state.
- **From D39:** there are three tiers of knowledge, not two: the truth; what a place knows (a settlement, a region, a force); and what the seat knows. A commander, a doctrine rule, a raider and an AI read the view of their own place and never the truth. Views are indexed by seat, so that a second seat is a matter of data.
- **From D27 and D49:** a track is a record that changes when a contact appears, disappears or changes its burn, not a stream of sightings; and every bound a screen shows is worked out by one stated rule on the simulation's side of the boundary.
- **From D37:** flight inside a bound group is worked out in that group's frame.
- **From D38:** the delay scale is one named value that every delay passes through.

## 11. Open questions

In the order the decisions depend on each other.

1. **The system's layout.** What the invented system looks like, built from neighbourhoods that are bound groups (D17, D37), with thin ice at every home (D45). Question 18 is answered for stage B (D285), so it waits no longer on that. (3.3)
2. **The seat: details.** The case of no named successor, capture, and the exposure of a travelling seat. The length of the gap is settled (D44). (4.3)
3. **Doctrine: details.** The catalogue beyond the first, how a standing answer is scoped beyond a region and an operation, and the default when no doctrine applies. The form of a conditional answer is settled, provisionally (D55), and when relief leaves is settled (D56, D281). (5.1)
4. **Regions: details.** Whether a region may span more than one bound group, development policies, where summaries begin, and what a governor may ask. (5.3) *Answered for Valen:* the policy is the governor's plan (D110, D112), a governed colony sends summaries whatever its distance (D145), and what a governor may ask is D114's list. Open: whether a region spans more than one bound group.
5. **Loss: details.** What "home" is and whether it can move, whether a repeated plunder needs a longer clock, the yardstick for absence, and how far an attacker can stay unidentified. What plunder and capture take is settled (D42, D43). (7.1)
6. **Sieges: details.** What happens during a siege, how its length grows with size, plunder of a home, and quiet hours. The guard at night is settled, provisionally (D54). (7.2) *Answered for Valen's bases:* a home is sacked once and the siege ends with it (D167), and its 7-day clock is tuned from G0's logs (D172).
7. **Alliances and talk: details.** What the game offers allies, the form of in-game chat, how treaties and trades travel, and how far a home sees. Where a newcomer starts is settled (D46). (7.3)
8. **The map of beliefs.** How the map, when it comes, draws the four states of a track (D49), near home and on the far frontier. (4.2) *Answered for Valen:* the map is the 3D system view (D200), one continuous view (D219), and draws a contact in the four states, each by one rule (D105).
9. **Detection: details.** The distance for each level of brightness, identification, the visibility of settlements, and sensors as things a player builds. And how long a track on rails counts as inbound: a raider on rails that goes home unidentified keeps a settlement standing to, about 6 materials over ten days and the same for every ruler. That is known behaviour, recorded in `Playtests/Rules1-Checks.md`. (4.1) *The playtest that was to revisit it is not owed (D183),* so no test now asks it; it stays open.
10. **Ship classes.** How thrust varies around the 1 g standard; a faster class needs a ceiling on speed. (3.2)
11. **Economy: details.** The rate of upkeep and the limits, what a hostile fleet does to a region's flow, how convoys are set up, and the propellant cost curve. The goods and the drains are settled (D45). (6.1)
12. **Ages and honours: details.** The length of an age, the honour categories, the milestones, and declared ambitions. (7.6)
13. **First day: details.** What there is to do at the outpost itself, the first building times, and what counts as an opportunity. The first session's contract is settled, provisionally (D50). (2.2, 2.3) *Answered for Valen:* the start (D94), the first session step by step (D184, D262), the stream of opportunities (D120), and the first building times, provisional in `Overhaul.md` 3.1 and tuned on G0.
14. **Exploring and expanding.** What an empire gains from extending itself, and so what draws it outward. (6)
15. **Beyond one system.** Whether and how the universe grows later. (3.1)
16. **Launch windows.** Whether the changing distance between moons returns as a decision. (3.4)
17. **AI empires: details.** Temperaments, how an AI ruler plans at the third stage, and what a settler offers. (7.5)
18. **Layout or thrust.** How the delay is brought forward, chosen on the comparison of D38. The one measure so far is the rerun at the Pale of 5 December 2026 (`Playtests/Rules1-Checks.md`, *The rerun at the Pale*): neither layout nor thrust made the delay decisive at the desk, whose six-hour floor hid the one situation where the delay decides, an assault. The question was asked of Valen by a headless run: a governed colony at Tessaly Reach, with the light delay on and off, counting the requests answered differently (D272). **Answered for stage B (D285):** at Tessaly the delay changes no answer. It moves when a request is answered, by about five hours at the median, so layout and thrust stay as Valen has them. Real players' request rows at G1B can reopen it (`Playtests/Rules1-Checks.md`, *Question 18 at Tessaly Reach*). (3.2)
19. **Whether any attack still pays** once every protection and both drains are in. (6.2)
20. **Who hosts the universe, and for how many.** (7.4)
21. **Treaties.** Whether a treaty is one shared record between two empires of one neighbourhood. Proposed and not decided. (7.3)
22. **The overhaul.** What is still open in the outpost-first, visual 4X design: see the Open list of [Overhaul.md](Overhaul.md), section 4.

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
| D12 | 2026-12-03 | Yardstick: one bad night costs at most about a week of progress. Restated by D42. |
| D13 | 2026-12-03 | Slow sieges: no settlement falls in less than 24 hours of assault. |
| D14 | 2026-12-03 | Siege starting values: 24 hours for the smallest outpost, several days for a developed settlement. |
| D15 | 2026-12-03 | Words are instant; deeds obey light. Players talk freely; everything in the world travels at light speed. |
| D16 | 2026-12-03 | Second accounts are forbidden by rule and made weak by design. The design defences are restated with D46. |
| D17 | 2026-12-03 | One persistent universe that grows; newcomers arrive in groups in fresh neighbourhoods. |
| D18 | 2026-12-03 | The universe works with a single human player; AI-run empires fill the remaining places. |
| D19 | 2026-12-03 | AI empires play by the same rules as players, built in stages: raiders and traders first. The stages are set by D47. |
| D20 | 2026-12-03 | AI empires are always labelled, and an AI home can be conquered for good. |
| D21 | 2026-12-03 | One resource pool per region; real convoys between regions. |
| D22 | 2026-12-03 | Speed costs propellant; 1 g is the most a warship can do. |
| D23 | 2026-12-03 | Fast near, slow far: nothing is sped up for newcomers; distance sets the pace. Amended by D58: a drill, framed as one, beside the game. D74 confirms that the tutorial's pause of the run's start is not a speed-up. |
| D24 | 2026-12-03 | The digest lists optional opportunities beside the situations that need a decision. |
| D25 | 2026-12-03 | Winning is ages with honours in several categories, a permanent chronicle, and personal milestones. |
| D26 | 2026-12-03 | Inactivity: dormant after 4 weeks, an AI empire after 6 months. |
| D27 | 2026-12-03 | Detection by brightness: hard burn seen from far, low burn from a middle distance, coasting only up close. |
| D28 | 2026-12-03 | Physics left out: gravity on ships, the third dimension, relativity, bodies blocking signals, lost messages. Amended by D59. |
| D29 | 2026-12-03 | Three playables in order: paper, text first, map first. Replaced by D30. |
| D30 | 2026-12-03 | Skip the paper playtest and the text-only prototype; the first playable is an MVP. Amended by D35, and confirmed by D53. Replaces D29. |
| D31 | 2026-12-03 | MVP choices: start in month 3, a seat that moves but cannot be lost, DirectWrite atlas text, the owner as the only player, touch tested on a Snapdragon X tablet. Amended by D36. A new run begins at an outpost by D86; the month-3 start stays as a test scenario. |
| D32 | 2026-12-03 | The MVP is built to the implementation plan in `MvpPlan.md`. The plan was revised on 2026-12-04 under D36 and D53. |
| D33 | 2026-12-04 | The game is described by what the player does (ruling at a distance); five statements are the tests a proposal is held against; "artificial" is not by itself a reason to set a rule aside. |
| D34 | 2026-12-04 | The game is designed for one to fifty humans, alone first; the fewest it must be fun for is one. |
| D35 | 2026-12-04 | The route to the first playable: paper, then the simulation played from a console, then four list screens, then the map; every stage ends on a question about play with its criteria written beforehand. The paper and console steps are replaced by D53; the rest stands. Amends D30. |
| D36 | 2026-12-04 | Playtest choices amended: others play the build besides the owner; the scenario has an aim, a founding and a far frontier that can be acted on; at least one raid plan is adversarial. Amends D31. |
| D37 | 2026-12-04 | Bound groups are rigid (listed journey times inside a neighbourhood, drift between them), and forces fight only where they are slow. |
| D38 | 2026-12-04 | The delay scale is a tuning value, measured before the system is laid out; old light is on screen in the first session. |
| D39 | 2026-12-04 | Three tiers of knowledge: the truth, what a place knows, and what the seat knows. |
| D40 | 2026-12-04 | Whatever the ruler sets in motion is an operation: an aim, a force and thrust, one end condition, and dated expectations. Provisional until the playtest. Amended by D271. |
| D41 | 2026-12-04 | A standing answer may be a function, not a constant; relief is a standing answer; an order carries its premise and lapses. |
| D42 | 2026-12-04 | A response budget replaces "exposed"; D12 restated with a unit; a completed siege takes half of what a store holds above its reserve. Restates D12. |
| D43 | 2026-12-04 | Raiders sack and empires capture; a completed siege has a stated prize; one lever on a siege's length; a siege nothing can reach is one decision. Amended 2026-12-05: a capture keeps half of the settlement's own output for good, plus any garrison taken inside the walls at 20 a point, and takes no stores. |
| D44 | 2026-12-04 | Succession takes the time light needs from the place of loss to the successor. |
| D45 | 2026-12-04 | Two goods, one trophy cargo, no money; flat upkeep on strength and capped stores with a reserve; nothing changes hands except by convoy; no journey is free; every home can always run. No cost on distance from the seat. |
| D46 | 2026-12-04 | One open neighbourhood takes every newcomer; the world grows on the clock as well as the count; the first public universe is a test universe. Restates D16. |
| D47 | 2026-12-04 | Opponents run by the game are built in three stages on one autopilot: raiders with bases and traders; settlers; rulers that plan. |
| D48 | 2026-12-04 | Honours measure what was done within the age and grant nothing; dormancy is never shown to others, and news coarsens with age. |
| D49 | 2026-12-04 | The mockup is direction for the look only; the screen is built from lists and two clocks, with four states of a track and no number the rules do not compute. Amended by D58. The overhaul (D78, D79, D81) replaces lists before the map once it lands. |
| D50 | 2026-12-04 | The first session leaves three things in flight and one standing answer; a build queue; a slow first situation; "next news". Provisional until a first session is built and played. |
| D51 | 2026-12-04 | A rule of scale; anything with a clock is reported at once; a governor's request arrives as a drafted operation; one autopilot. |
| D52 | 2026-12-04 | A burning force shows its size within a band; the price of surprise is shown to both sides. |
| D53 | 2026-12-04 | The first playable is built directly as the MVP application: no paper stage and no console stage. Lists before the map, gates with criteria and rules held by tests stand from D35. Replaces D35. |
| D54 | 2026-12-04 | The guard inside the walls: a guard that would lose is taken inside, not destroyed, and is lost only with its settlement. Provisional until the scripted night has been run. Amended 2026-12-05: the test is every night of a set, each measured over one day after the raider arrives. Amended by D271. |
| D55 | 2026-12-04 | A conditional standing answer is a condition inside the response plus one accepted-odds value per region. Provisional until the playtest. Amended 2026-12-05: the default to an unknown contact shadows where the guard, without its dug-in point, would refuse it; a cover goes out only where the guard, without its dug-in point, outnumbers the contact as counted; a lost track is not inbound. Both readings confirmed the same day, and the weaker defence they make accepted. Amended by D271. |
| D56 | 2026-12-04 | Relief is offered as two answers: at once, and when the clock starts. |
| D57 | 2026-12-04 | The best answer is the one that loses least for good, counted in materials: a point of strength 20, a unit of propellant 3. Amended 2026-12-05: the trader sells propellant at 4. |
| D58 | 2026-12-05 | The seat screens are redesigned to `Interface.md`: approved by the owner: one sentence first, plain names for the design's terms (aliases in the glossary), answers that say what they do and risk with the figures under "Compare outcomes", the two clocks drawn, and a guided drill on the one-raid scenario. Amends D49 and D23. Provisional until the first-time test. Its drill is replaced by D66's tutorial once the tutorial lands. |
| D59 | 2026-12-05 | The map is drawn tilted about 35° (orthographic, about the screen's horizontal, no rotation), with lit spheres, a fading grid, shadows and far-side dimming; Flat is today's map with its scale bar. After G1, bodies orbit on planes inclined 0–7° and ships fly in three dimensions, which changes distance, travel time and light delay, and nothing else. Amends D28 after G1. |
| D60 | 2026-12-05 | Every region's daily summary of its stores goes to every seat, near or far (a near seat gets the stores only, having heard the tracks at once). A threat whose contact could have arrived, whose news could have reached the seat, and whose siege nobody has heard begin reads "Watch: no siege heard" among what standing orders handle, not "too late". |
| D61 | 2026-12-05 | The price of buying raiders off rises with each buy-off paid to the same raider base, whichever region pays, and every buy-off is charged, a second one to the same raider included. The rise is a named tuning value: doubling for each earlier payment to that base, confirmed by the owner on 5 December 2026 after G1's rerun. |
| D62 | 2026-12-05 | A second raid that reaches a settlement inside the 72-hour siege clock of a raid it holds against joins the running siege, and one sack serves both. Confirmed as intended (G1's thousand fortnights, `Playtests/Rules1-Checks.md`). |
| D63 | 2026-12-05 | The price of buying raiders off follows the loot: the first price is a share of what the raider could sack at that target, so buying them off is paying part to save the rest. D61's rise for each earlier payment to the same base applies on top. The share is a named tuning value, set on a rerun of G1's thousand fortnights. The Briefing's comparison shows the price as it stands at that moment. Decided after G1's rerun, which found Buy them off best in 82.5% of decisive assaults with the rising price alone. Refined by D75 and D76, and implemented with them on 6 December 2026. The share is settled at 50% by D77. |
| D64 | 2026-12-06 | The owner approved the brighter steel-blue military dashboard, spherical ocean/rock/ice planetary art, and default-visible outgoing command signals and moving ships on the map. Messages are faint projected envelopes, ships are stronger physical marks, and estimates never reveal hidden truth. See Interface.md 19 and ADR-025. This is presentation, not a change to distances, light propagation, resources or combat. |
| D65 | 2026-12-06 | After reviewing the first native implementation, the owner requested completion of all remaining redesign items: readable planets in the main map, local/system framing, tactical route selection and disambiguation, consistent dashboard materials and icons, compact Regions summaries, category-based standing orders, and native visual validation. The fixed tilted camera, truthful coordinates, belief model, physical target sizes and explicit send semantics remain. See Interface.md 20 and ADR-026. |
| D66 | 2026-12-06 | A tutorial replaces the drill: one guided path of about 15 minutes in four or five chapters, each ending at a resume point, skippable after the first and replayable by chapter. It runs on a small world of its own (one home, one outpost a few light-minutes away, one governor, one raider), not Arden, on the real rules, with only the raider's plan scripted. It opens on the map, then the Briefing; it teaches the visit, old light and the two clocks, beliefs against the truth, standing orders and setting something in motion towards an aim; and it stages one failure. The detailed design is in progress, in `Tutorial.md`; the drill stays as it is until the tutorial lands. On hold by D87. Replaces D58. |
| D67 | 2026-12-06 | The adviser is the ruler's chamberlain aboard the court ship: a named aide who shares the ruler's delay and so never knows more than the ruler, and who stays on as the voice of later hints. The name and the voice come with the tutorial's design. |
| D68 | 2026-12-06 | The tutorial comes before G1's play half, so that G1 measures the game and not the onboarding. D63 and its rerun go ahead in parallel. G1's play, and with it S5.5 and the choice of layout or thrust (open question 18), move back by one stage of work. On hold by D87. |
| D69 | 2026-12-06 | The tutorial is an exercise the chamberlain, Ines Calder, runs with the ruler aboard the court ship, on a holding of its own: Larch (home, the court ship docked there), Skerry (the outpost, 2.0 light-minutes away; governor Ana Sato) and Gall (the raiders' base). |
| D70 | 2026-12-06 | One stretch of real time per tutorial chapter: the first 20 seconds of a signal crossing at real speed, then "Skip ahead"; every other wait is a labelled jump. |
| D71 | 2026-12-06 | The tutorial's staged failure is met only by choice: "Meet them outside" against a ship running dark costs the guard a point, or two on a die of 1. Others get a "What if" card; the chamberlain never steers. |
| D72 | 2026-12-06 | The real run's first step is pointing the Home array at Vesper, which needs plain orders in the composer (in scope for S4.20); until then, Vesper's standing order for unknown ships set to "Scout them". |
| D73 | 2026-12-06 | The tutorial's first chapter is required at the first launch, with "Leave the exercise" always on the band; the rest can be skipped from its end. |
| D74 | 2026-12-06 | The tutorial's last chapter pauses the real run at Mon 07:00 while the chamberlain speaks and starts its clock when the player takes the seat. Not D23's speed-up: nothing moves faster, it only starts later. |
| D75 | 2026-12-06 | Refines D63: the first price of buying raiders off is the larger of the least price, 20 materials, and the share of the loot, and D61's doubling for each earlier payment to the same base applies on top. The loot is what a sack would take at that moment, half of each store above its reserve, with propellant valued at the trader's 4 materials a unit. The share starts at 50%, chosen before the rerun and not fitted to it. Refined by D76; the share is settled at 50% by D77. |
| D76 | 2026-12-06 | Refines D63 and D75: a buy-off is paid in kind. The raider takes the price from the stores it would have looted, materials first and then propellant at the trader's 4 materials a unit, and never takes a store below its reserve, so paying part to save the rest stays literally true. Buy them off is offered wherever there is loot to take, or wherever the stores can cover the least price of 20. Where the stores above their reserves hold less than the price, the least price or a price D61 has doubled, the raider takes all that lies above them and goes. That reading is confirmed by D77. |
| D77 | 2026-12-06 | After G1's rerun with the buy-off priced from the loot and paid in kind, which found Buy them off best in 85.6% of decisive assaults: accepted. Buying them off stays the usual right answer to an assault the defence cannot win. The loot share stays at 50%, and G1's check 1 is recorded as over for Buy them off and accepted, as Shadow's 71.8% was. D76's reading of the floor is confirmed: where the stores above their reserves hold less than the price, the raiders take everything above the reserves and leave, and never take a store below its reserve. |
| D78 | 2026-12-07 | The overhaul covers both the start and the interaction: the run begins as one small outpost and grows (D23, D50), and the interaction is redesigned around it, the outpost-first early game designed together with it. See `Overhaul.md`. |
| D79 | 2026-12-07 | The visual interaction follows two traditional 4X references together: a galaxy or system map with a screen per planet or colony, and a base builder with build queues and upgrade timers. A free-layout outpost is set aside. See `Overhaul.md`. |
| D80 | 2026-12-07 | Short visits (D10) are the one commitment held as hard; the age of every fact, standing orders leading and touch-first were left open for trade, and D81 and D83 then decided two of them. A change in how the tests of D33 are held, not in D33. See `Overhaul.md`. |
| D81 | 2026-12-07 | Light delay stays a rule and is shown visually: a near place is live and fully drawn, a far one drawn as last reported, with an age stamp, fading as the report ages, instead of text cards and two clocks. See `Overhaul.md`. |
| D82 | 2026-12-07 | The home base and near colonies are run by hand; a far colony is handed to a governor with a build plan and priorities, and the player looks in when they choose. D9 and D51 given a face. See `Overhaul.md`. |
| D83 | 2026-12-07 | Touch-first stays: Windows-on-ARM tablets first; the base view and maps are designed for fingers and work with a mouse. See `Overhaul.md`. |
| D84 | 2026-12-07 | Progression is module levels plus a short research list of about 10 to 20 items, with one research queue beside the build queue; its contents are open. See `Overhaul.md`. |
| D85 | 2026-12-07 | The home body is drawn with a fixed set of build sites, more unlocking as the command module grows; the player taps a site to build or upgrade. See `Overhaul.md`. |
| D86 | 2026-12-07 | The new game starts at an outpost; the Arden month-3 scenario stays, for testing the rules (G1's sweeps) and as a reference for what an empire grows into. See `Overhaul.md`. |
| D87 | 2026-12-07 | The tutorial build (MvpPlan S4.20, `Tutorial.md`) and G1's play half are on hold; nothing new is built on today's screens until the new interaction is decided, and the tutorial is redesigned for it. See `Overhaul.md`. |
| D88 | 2026-12-07 | Every item of research is an unlock the player then decides with (a module, a ship type, a thrust option, a governor's charter); no percentage items. See `Overhaul.md`. |
| D89 | 2026-12-07 | Research happens at home, in a lab module, live, with its queue set by hand there. See `Overhaul.md`. |
| D90 | 2026-12-07 | The step from near to far is the bound group, by charter: the home bound group is run by hand, and founding in another group needs a governor's charter, an item of research, and that colony is governed. Builds on D37. See `Overhaul.md`. |
| D91 | 2026-12-07 | The game opens on the home base view while the empire is one bound group, and on the system map once the player holds a far colony, following D23's arc from commander to sovereign. See `Overhaul.md`. |
| D92 | 2026-12-07 | An event rail, a compact strip of cards along the edge of whichever view is open (decisions, then news, then what is due), replaces the Briefing's "what needs me, and by when?"; a card jumps to the place it concerns. See `Overhaul.md`. Amended by D208. |
| D93 | 2026-12-07 | A far base is drawn exactly as last reported, with an age stamp, losing colour as the report ages; what the report did not cover is an outline marked "not heard since". See `Overhaul.md`. |
| D94 | 2026-12-07 | The run begins on a moon inside the home bound group, at Command level 1 with six build sites, three built: Command, Mine 1 and Ice works 1. See `Overhaul.md`. |
| D95 | 2026-12-07 | Build times grow slowly and steeply: level 1 takes minutes, so D23 and D50 hold, and the top levels take days; the cost is a slower game in which the queue carries more of the growth. See `Overhaul.md`. |
| D96 | 2026-12-07 | The governor's charter (D90) can be researched by the end of week 1, so the near game hands over to the governed far game before the near moons run out of things to do. See `Overhaul.md`. |
| D97 | 2026-12-07 | The outpost has ten kinds of module: Command, Mine, Ice works, Depot, Shipyard, Array, Lab, Defences, Dock and Habitat. The proposed list becomes decided, with Defences, Dock and Habitat added by the owner; levels and build times stay open under D95. See `Overhaul.md`. |
| D98 | 2026-12-07 | Habitat is a staffing cap, not a good: each level staffs a number of modules, and population is never stockpiled, spent, shipped or lost in a raid, so D45's two goods stand. See `Overhaul.md`. |
| D99 | 2026-12-07 | The universe stays one star system: the strategic view is the system map (D59), and the bound groups play the part a 4X galaxy gives to stars. D79's reference is read this way. See `Overhaul.md`. |
| D100 | 2026-12-07 | Tapping a body on the system map zooms into its planet screen, which is D85's base view for that body; back zooms out. See `Overhaul.md`. Amended by D177. |
| D101 | 2026-12-07 | On a governed far colony's planet screen the player sets the governor's build plan and priorities only, as an order at light speed; no building site by site, and the screen is drawn as last reported (D93). See `Overhaul.md`. |
| D102 | 2026-12-07 | The planet screen draws the body large in the middle, with its build sites around its rim and on its surface; the player taps a site to build or upgrade; it works in portrait and landscape. See `Overhaul.md`. |
| D103 | 2026-12-07 | The event rail is a column of cards on the right edge on a tablet or desktop in landscape, and a strip along the bottom on a phone or a portrait tablet. See `Overhaul.md`. |
| D104 | 2026-12-07 | The overhaul's mockups (`Design/Mockups/Overhaul/`) set the direction for look and structure: the base with sites around the body, the site sheet, the tilted system map, the far colony's planet screen with the governor's plan, and the rail. Still illustrative, not a specification (D49's rule stands); their figures, costs, queue slots, Habitat caps and plan controls are placeholders. See `Overhaul.md`. |
| D105 | 2026-12-07 | Contacts on the overhaul's map are drawn in the four states of a track (held, on rails, bounded, lost), each by one rule, as today; D49's set-aside of a cone of probability stands, and the mockups' "may be now" cone is being replaced. See `Overhaul.md`. |
| D106 | 2026-12-07 | There is no research until a Lab stands: the first decision on the rail is what to build on the three free sites, the Lab among them, and the first research choice appears once a Lab is built. See `Overhaul.md`. |
| D107 | 2026-12-07 | Working names: the star Valen; the home group Hollin, a gas giant, with Cradle the start moon and Veil the near moon; the far group Tessaly, with the colony Tessaly Reach; Marrow, an unclaimed group. They can change later; Arden's names are unchanged (D86). See `Overhaul.md`. Amended by D185: Marrow has an orbit of its own. Amended by D193: Hollin is a super-Jupiter of 8 Jupiter masses, and Marrow its distant moon. Amended by D195: Cradle and Veil are real moons of Hollin. Amended by D144. |
| D108 | 2026-12-07 | The research tree has four short branches and about 14 unlocks, in an order the player chooses: Reach (settler ship, freighter, governor's charter), Sight (deep array, picket buoy, survey drone), Drive (low-thrust drive, hard-burn drive, running dark) and Guard (guard ship, dug-in defences, convoy escort, relief standing order). Research costs Lab time and goods; Lab levels and item costs stay open. See `Overhaul.md`. |
| D109 | 2026-12-07 | Research ends: once the tree is done the Lab can be torn down to free its site, and the decisions have moved up to regions, propellant and campaigns (D51). The cost is a Lab with nothing to do and no endless research. See `Overhaul.md`. |
| D110 | 2026-12-07 | The governor's plan has three parts: a dial (grow, arm or ship), a supply rule, and one named project. It settles 5.3's proposed development policy for the overhaul, and adds the project. Refined by D112: the dial is grow or arm. See `Overhaul.md`. |
| D111 | 2026-12-07 | A governor has a temperament, cautious, steady or bold, chosen at the charter: a preset of the colony's starting doctrine defaults, such as accepted odds and what the governor asks for. See `Overhaul.md`. |
| D112 | 2026-12-07 | Refines D110: the dial is grow or arm, what the governor builds; the supply rule alone says what leaves the colony; there is no "ship" setting. See `Overhaul.md`. |
| D113 | 2026-12-07 | A governor is replaced by sending a new one from home by ship; until they arrive the old one keeps the colony, so changing one's mind costs real time. See `Overhaul.md`. |
| D114 | 2026-12-07 | A governor may ask, as a drafted operation on the rail (D51), for reinforcements, goods, a change of project, or permission to found a settlement inside its own group; its temperament (D111) shapes how readily. See `Overhaul.md`. |
| D115 | 2026-12-07 | The overhaul's first playable comes in two stages, each with its own gate: A, "the first week", seven days in real time in the home group only, with no governors or far colonies; then B, "through the charter", two to three weeks with one governed far colony, convoys and the system map. B's gate is open. See `Overhaul.md`. |
| D116 | 2026-12-07 | Gate G0 for A: each player returns on at least 5 of 7 days unasked, with visits a day steady from the first three days to the last three, and a newcomer finishes the first session with only the in-game hints. A median visit over 10 minutes by day 4 sends the queue and the rail back for revision; visit length is measured, not a pass criterion. See `Overhaul.md`. |
| D117 | 2026-12-07 | The list screens, the drill and the native dashboard capture stay until A's base view and rail are playable, then are retired in one change, with the CI smoke moved onto the new screens; Arden's headless G1 sweeps are unaffected. See `Overhaul.md`. |
| D118 | 2026-12-07 | A teaches through the chamberlain's (D67) first-encounter hints as cards on the rail: the first build, research, old light and threat. The real tutorial reuses them later. See `Overhaul.md`. |
| D119 | 2026-12-07 | G0 is played by the owner and at least one newcomer who has not read the design; the unaided first session is judged on the newcomer. See `Overhaul.md`. |
| D120 | 2026-12-07 | A stream of opportunities fills the quiet visits, giving D24 a supply: survey finds, a trader's offer, a derelict, a body worth claiming; each optional, quick to decide and expiring. See `Overhaul.md`. Amended by D262: the first arises inside the first session. |
| D121 | 2026-12-07 | Attendance does not pay, and that is accepted: two visits a day is enough, and extra visits are for pleasure, not advantage. D10's "a few visits a day" is the comfortable rhythm, not the optimum. See `Overhaul.md`. |
| D122 | 2026-12-07 | The day-3 contact is a scout weaker than one guard ship, which a player who answers in person with the day of warning always beats; the first raid that can really hurt comes in week 2. See `Overhaul.md`. |
| D123 | 2026-12-07 | Scale is retuned in B, not now: A's figures stand, and the price of strength or the Mine curve is set when B is planned, against Arden's fight rules. See `Overhaul.md`. |
| D124 | 2026-12-07 | Stage A's plan is adopted: the tasks SA.1 to SA.10 of `MvpPlan.md` 2.1, then gate G0. See `Overhaul.md`. |
| D125 | 2026-12-07 | A trader's offer in stage A works by a trader's ship calling: accepting brings a trader's ship to Cradle, visible on the map, and the goods change hands when it docks, hours later. It keeps D45: nothing changes hands except by convoy, a trader's goods included. An instant swap in A, and no traders in A, are set aside. See `Overhaul.md`. |
| D126 | 2026-12-07 | A build is paid when it is ordered, so the queue never stalls overnight for want of goods, and it can be cancelled: a waiting build for a full refund, one under way for half its cost, rounded down to whole tenths of each good. Cancelling frees its site, its staff and its queue slot. Paying at order with no cancel, and paying when a crew starts, are set aside. See `Overhaul.md`. |
| D127 | 2026-12-07 | In stage A, output above a store's limit is lost, and the rail warns when a store is full. D45's spending or shipping of what lies above the limit comes with convoys in B. Pausing production when a store is full is set aside. See `Overhaul.md`. |
| D128 | 2026-12-07 | The start's stores sit below Command's limit: 100 materials and 40 propellant against Command 1's 150 and 60, about two-thirds, so nothing is lost in the first hour and the first screen shows no warning that a store is full. With D127, starting at the limit warned of both stores and lost Mine 1's output from the first minute. Raising Command's limit, and keeping the stores full as a nudge, are set aside. See `Overhaul.md`. |
| D129 | 2026-12-07 | Fix the model first: the model's in-person answer to a sighting uses D126's cancels to fund defence, the guard ship first and then Defences, and the game is retuned only if the scout still wins after that. See `Overhaul.md`. |
| D130 | 2026-12-07 | The guard ship costs materials only: 30 materials and no propellant, a guess the model supports. Propellant stays the good for moving and for industry. See `Overhaul.md`. |
| D131 | 2026-12-07 | Defences take no build site: they are the base's walls, levelled like a module but never on a site, so every base can always dig in and site planning stays about the economy. See `Overhaul.md`. |
| D132 | 2026-12-07 | The charter's timing (D108) is decided after the rerun: research costs are retuned only if a rushed charter still lands after day 8. See `Overhaul.md`. |
| D133 | 2026-12-07 | Defences 1 needs no research and only Command 1, so every base can build it at any time, from the start; the Dug-in defences research unlocks level 2 and up, which also need whatever Command level the tables set. The Dock keeps Command 2. See `Overhaul.md`. |
| D134 | 2026-12-07 | The day-3 scout has one point of strength, not half: points stay whole, as GameLogic holds them. The model's fight follows GameLogic's, in which one guard ship dug in at Cradle makes the scout refuse battle at 3:2 and go home. See `Overhaul.md`. |
| D135 | 2026-12-07 | A base's Defences defend it with their dug-in points even when no ship stands there: with no guard the walls are the defender, dug in and there first, and the raider decides first at 3:2; with a guard, its points and the dug-in points add up. Dug-in points come only from Defences' levels, none at level 0. Bases only, not Arden's settlements. See `Overhaul.md`. |
| D136 | 2026-12-07 | A fight at the walls costs the base Defences levels: each dug-in point the walls lose takes the Defences level down, so that the level's dug-in points equal what is left, and the levels are rebuilt at their normal cost and time. Losses follow `CommonLogic::Fight`, and with a guard and the walls together they fall on the ships first, then on the walls. A 1-point scout against Defences 1 is destroyed, the walls hold, and Defences drop to 0. See `Overhaul.md`. |
| D137 | 2026-12-07 | One lost Defences level is enough harm for stage A: the week-2 raid, which costs a rushed player one Defences level and a balanced player nothing, is accepted as it is, and nothing is retuned now. Stage A tests whether the player digs in; how hard a raid hurts belongs to B's retune of scale (D123). See `Overhaul.md`. Amended by D261: the chamberlain now hints Shield 1 at the first threat, so a player who follows the hints digs in because it is told to. |
| D138 | 2026-12-07 | The first week is the default launch now: a plain launch starts or restores it in `%LOCALAPPDATA%\VectorZero\FirstWeek`, on the base view and its rail, and the Ruler's Desk moves behind `--desk`, with its folder, its screens and the drill. `--base` is still accepted and changes nothing; `--dev` still reaches the old screens. Why: to play the new game by default now, though the raid cards and ship orders are still to come. It brings D117's switch of the default forward; SA.9 still retires the old screens and the drill. Amended by SA.9 (8 December 2026): they are retired, with `--desk` and `--dev`'s way to them. See `Overhaul.md`. |
| D139 | 2026-12-07 | The trader's ship starts near Hollin, in the home group, so that it docks at Cradle within hours, as D125 says: from Veil, 3 h 33 at 1 g. The offer still arises at Marrow. Why: from Marrow the ship took more than two days to dock. See `Overhaul.md` and ADR-033. Amended by D195: the leg depends on the date, 3 h 38 to 11 h 58 at 1 g over three weeks, still hours. |
| D140 | 2026-12-07 | The trader's ship becomes visible on the map with SA.8's map work, not before. Until then a trade shows on the rail as news when the ship docks. ADR-032 holds the plan: a neutral trader empire or a new kind of contact, with the Governor changed so that a trader is no threat. Why: making the ship a contact touches the sensors, the tracks and the Governor, more than stage A's hooks should carry. See `Overhaul.md`. |
| D141 | 2026-12-07 | B's gate: returns hold into week 3. Each player returns on at least 5 of 7 days unasked through week 2 and through week 3, as G0 asks of week 1, and founds a governed colony. The model's empty visits, about 1 in 10 in week 2, are checked against SA.10's logs and are not a pass criterion. It settles the open item on B's gate; the gate is `MvpPlan.md`'s G1B. See `Overhaul.md`. Extended by D158. Amended by D263. |
| D142 | 2026-12-07 | B starts from the player's own stage-A save, charter and all: the 2 to 3 weeks are one run. Universe format 12 is extended in place through stage A, and B moves to format 13 with a stated rule for loading A's saves. A fresh run for B, and a scripted start at the charter, are set aside. See `Overhaul.md`. Amended by D193: B takes the next universe format number after 13. |
| D143 | 2026-12-07 | B's scope is D115's list with one far colony: one charter; one governed colony in one other bound group; freighters and convoys between groups; the governor's plan, temperament, replacement by travel and requests (D110 to D114); and the system map with faded far places (D93, D101). Several colonies are set aside for B. See `Overhaul.md`. |
| D144 | 2026-12-07 | B's colony is founded at Marrow, 0.6 AU and 5 light-minutes out, which a settler reaches in about 4 days; Tessaly, 16 to 31 days away, stays the further group for later. The colony feels far through governance and summaries, not light-hours. Amends D107 and the mockups, which name Tessaly Reach as the governed colony. See `Overhaul.md`. Amended by D212. |
| D145 | 2026-12-07 | A governed colony reports as a far region does, whatever its distance: the daily summary, with anything that has a clock at once (D9, D51, D60). See `Overhaul.md`. |
| D146 | 2026-12-07 | A new colony starts as a founding in A does: Command 1, sized as Veil (a guess), its own region, and empty stores but for a cargo the settler carries, sized in the model. See `Overhaul.md`. |
| D147 | 2026-12-07 | The governor builds its project first when the stores above the keep can pay; then, on grow, the cheapest useful economy level, and on arm, Defences and then guard ships. See `Overhaul.md`. |
| D148 | 2026-12-07 | The supply rule is one per region, "keep so many days, send the rest to" a named region, and it is D45's policy for a full store, deferred by D127. At home the surplus is still lost, with A's warning, until the player sets the rule there. See `Overhaul.md`. |
| D149 | 2026-12-07 | Convoy escort is ADR-012's Escort aim, unlocked by the Convoy escort research; a convoy is met only at the ends of its flight, and B scripts no raid on a convoy. See `Overhaul.md`. |
| D150 | 2026-12-07 | B's raids: A's day-9 raid stays, and one week-3 raid falls on the colony, sized so that a colony neither dug in nor reinforced is besieged and sacked, and one that is holds. See `Overhaul.md`. Amended by D213. |
| D151 | 2026-12-07 | A far colony's timers run on the same curve as every base (D95). See `Overhaul.md`. |
| D152 | 2026-12-07 | The home group's settlements stay hand-run after the charter; only the opening screen changes (D91). See `Overhaul.md`. |
| D153 | 2026-12-07 | D123's retune of scale lowers the Mine curve's upper levels, and a point of strength stays at Arden's 20 materials; set on the extended model's run, after G0. See `Overhaul.md`. |
| D154 | 2026-12-07 | B runs to day 21, weeks 2 and 3 of the run. See `Overhaul.md`. Amended by D212. |
| D155 | 2026-12-07 | Loading an A save into B's build moves the clock anchor so that the run resumes where it was saved; the pause is logged and does not count against returns. See `Overhaul.md`. |
| D156 | 2026-12-07 | A governor's temperament is chosen when the settler is sent, and again for each replacement; it reads D111's "at the charter". See `Overhaul.md`. |
| D157 | 2026-12-07 | A new governor travels as an errand of any ship from the home Shipyard; the survey ship is the cheapest. See `Overhaul.md`. |
| D158 | 2026-12-07 | B goes back for change if more than about 1 visit in 5 is empty in week 2 or week 3: the opportunity stream and the governor's requests are revisited first. Adds a change of course to D141. See `Overhaul.md`. |
| D159 | 2026-12-07 | G1B is played by G0's players on their own saves; a player who missed G0 starts at day 1 on B's build. See `Overhaul.md`. |
| D160 | 2026-12-07 | The colony's group gains a second small body, so that all four of D114's requests can arise. See `Overhaul.md`. |
| D161 | 2026-12-07 | Upkeep stays out of B unless the extended model shows it changes something a player sees. See `Overhaul.md`. |
| D162 | 2026-12-07 | The opportunity stream goes on through weeks 2 and 3 at A's rate, at Cradle; the colony gets none in B. See `Overhaul.md`. |
| D163 | 2026-12-07 | A raid is one story. When raiders arrive and lay siege, the inbound card gives way to the siege's card, and "Raid on Cradle: over" appears only when the siege ends (beaten off, sacked or paid off), never at the arrival. A raid that arrives into a standing siege is carried on by it, and raids one siege carried close together as one card. Why: at the day-5 scout's arrival, the rail called the raid over while Cradle was under siege. See `Overhaul.md` 2.11. |
| D164 | 2026-12-07 | Tapping a body without a base of the player's zooms onto it and opens a body sheet: what the survey has found, its sites once surveyed, and "Send a ship here" with the errands that fit (survey, found, move). There is no planet screen until there is a base. See `Overhaul.md`. |
| D165 | 2026-12-07 | In A, the way out from the base view to the map is a "System" button and a pinch out past the base's widest zoom, a discrete step rather than D100's continuous pinch. The game still opens on the base (D91). See `Overhaul.md`. Amended by D175. |
| D166 | 2026-12-07 | There is one send-ship sheet: the base view's ships strip opens it with a destination chosen from a list, and a body sheet's "Send a ship here" opens it with the destination filled in. See `Overhaul.md`. |
| D167 | 2026-12-07 | After a sack at home, the raiders leave with their plunder, and the raid closes as "sacked": one sack, and the siege ends with it. For the overhaul's bases only, as D135. Why: a home's siege clock is 7 days, so under the old rule the scout's siege, sacked on day 12, would run on to a second sack past stage A. The 7-day siege's length is left to G0's tuning (noted, not decided). See `Overhaul.md` 2.11. |
| D168 | 2026-12-07 | D116's "the median visit is longer than 10 minutes by day 4" means the median of the visits on day 4 itself. Why: by day 4 the novelty is gone, so the question is whether visits are still long; days 1 to 3 are long anyway from learning. See `Overhaul.md` 2.14. |
| D169 | 2026-12-07 | While the seat is docked, "You" shows as a small badge on its base's mark on the system map, not as a mark that can be tapped; undocked, the seat keeps its own mark. Built after the pause. See `Overhaul.md` 2.14. |
| D170 | 2026-12-07 | An open offer stays on the rail as a decision whose decide-by is its expiry, as ADR-033 chose; there is no "Worth a look" section. See `Overhaul.md` 2.14. Amended by D265. |
| D171 | 2026-12-07 | "Standing orders lead" stays tradable, as D80 left it. See `Overhaul.md` 2.14. |
| D172 | 2026-12-07 | The length of a home's 7-day siege is tuned from G0's data, with no change before G0; G0's logs show whether besieged players stop returning. See `Overhaul.md` 2.14. |
| D173 | 2026-12-07 | The art direction under procedural drawing is decided after G0, in a pass between G0 and stage B, with mockups for the owner. See `Overhaul.md` 2.14. Its timing is superseded by D206. |
| D174 | 2026-12-07 | The new tutorial stays parked until after G0; if SA.7's hints do not carry newcomers through the first session (D50), it comes next, shaped by G0. See `Overhaul.md` 2.14. |
| D175 | 2026-12-07 | A top bar with two tabs, "Outpost" and "System map", is the main way to switch, with the keys 1 and 2; the pinch out and a second tap on a selected base stay as shortcuts, and the "System" button goes. Amends D165. See `Overhaul.md` 2.15. |
| D176 | 2026-12-07 | In A the map shows the inner system: Valen and the home group live, the far places faded and labelled with distance, light delay and the last report's age, inspected but not acted on; Tessaly a pointer at the edge. Brings B's faded far places forward. See `Overhaul.md` 2.15. Amended by D219: the map is one continuous view with no framing. Amended by D224: a far place's card offers survey and move. Amended by D199. |
| D177 | 2026-12-07 | Tapping any body selects it and shows its card: name, kind, report age, distance, light delay, and "View base" and "Send a ship here"; the zoom is on "View", not on the tap. Amends D100 and replaces D164's body sheet. See `Overhaul.md` 2.15. Amended by D224: a far place's card gives its flight time at 1 g. |
| D178 | 2026-12-07 | The system map's chrome is the owner's mockup's: the shared top bar, the map's controls, title, labels and footer, and the rail's cards with their kind labels. See `Overhaul.md` 2.15. Amended by D186: the Tilted and Flat switch is removed. Amended by D219: the framing menu leaves the chrome. Amended by D223: tag bars are accent. |
| D179 | 2026-12-07 | The outpost screen's frame is the owner's mockup's: the shared top bar, the breadcrumb, the large name with "Home outpost" and LIVE, a stats column (Command, sites, staff, light to the nearest place), the planet large with diamond sites labelled by name and level, the rail on the right, and "Select a site to manage construction". See `Overhaul.md` 2.15. Amended by D209. |
| D180 | 2026-12-07 | The build queue is a panel at the lower left: slots, each build's icon, name, level, state, countdown and progress, and "+ Queue construction" to the first free site or a picker of upgrades; a Ships panel stacked with it, collapsed to a count with no ships, whose ships open the send sheet (D166). See `Overhaul.md` 2.15. |
| D181 | 2026-12-07 | The planet is drawn procedurally by a pixel shader, with land, ocean and cloud from noise, terminator and rim light, and a palette and seed per body; no image assets; a placeholder until D173's art pass. See `Overhaul.md` 2.15. Amended by D194: no body of Valen has ocean or cloud. |
| D182 | 2026-12-07 | A nudge with no clock, such as "Choose your next module", is a hint, not a decision: a style of its own on the rail, and not counted with the decisions. Its content comes with SA.7; the free-sites nudge of D106 moves into it. See `Overhaul.md` 2.15. |
| D183 | 2026-12-08 | G0 and G1B replace G2: stage 7, the playtest, and its gate G2 are superseded by stage A with G0 and stage B with G1B, and are not owed after B. Dropped, not moved: three readers who did not build it; retelling an outcome from one's own standing answer; one action in five started by the player; one expected report per visit; thrust variety; after five days away, what was lost feels earned and the catch-up is read in under ten minutes. See `Overhaul.md` 2.16. Amended by D237. |
| D184 | 2026-12-08 | The first session, step by step, is decided as `Overhaul.md` 2.5 proposed it, at 3.1's times: Mine 2 (21 min) and Shipyard 1 (8 min) queued at the start; a survey ship (20 min) sent to Veil, 3 h 33 out; Array 1 (8 min) and the first old light; a Lab (8 min) researching the settler ship, 12 h; a standing answer for unknown ships and next news on the rail; and on day 3 the raider scout sighted two days out. See `Overhaul.md` 2.5. Amended by D195: the survey ship flies 3 h 29 on day 1. Amended by D261: once the scout is heard, Shield 1. Amended by D262: Shipyard 1 and Array 1 at the start, the Lab once the Shipyard stands, and Mine 2 last. |
| D185 | 2026-12-08 | Two planets never share an orbit. Marrow moves to a circular orbit of its own, 0.6 AU outside Hollin's (9.2 AU), in line with Hollin at the start of the run, as Tessaly already is. B's figures stand: Hollin–Marrow stays 0.6 AU to within 0.03% to day 21 (measured). The raiders' base moves to 90° from Hollin, along its orbit, still 0.5 AU from Hollin, so that B's colony does not sit 0.1 AU (50 light-seconds) from it: it is 0.78 AU from Marrow at the start and 0.79 AU on day 21 (measured). Amends D107's layout and 3.1's. See `Overhaul.md` 2.17. Superseded by D193 for Marrow and the raiders' base. |
| D186 | 2026-12-08 | The system map is tilted only: the Tilted and Flat switch is removed from its controls. Amends D178. See `Overhaul.md` 2.17. |
| D187 | 2026-12-08 | Every zoom on the system map keeps the middle of the map fixed, in and out: the buttons, the keys, the wheel and a pinch. See `Overhaul.md` 2.17. Amended by D219: a pinch zooms about the fingers; the buttons, keys and wheel keep the middle. Amended by D220: the wheel zooms in about the cursor. |
| D188 | 2026-12-08 | G0's debrief is set: G2's eleven questions adapted to the first week, with "next news", the System map tab and expired opportunities folded in, and four new ones (the hints, old light, a visit with nothing to decide, a siege). Two are asked only of the newcomer. See `MvpPlan.md` section 15. Amended by D195: a sixteenth question, new, on the week-2 raid's knife-edge margin. |
| D189 | 2026-12-08 | The star looks natural and powerful, and the planets are lit from it. It is drawn procedurally by a pixel shader: a limb-darkened, granulated surface that reddens toward its edge, boils slowly and carries a few faint spots, in an additive corona with streamers. Labels near it stay legible. Each planet's terminator faces it on the map, and the outpost's planet is lit from it exactly as the map lights it, half lit when in line with the star (D193's principle). No image assets; a placeholder until D173's art pass, as D181's planets are. See `Overhaul.md` 2.17. Amended by D197. |
| D190 | 2026-12-08 | D184's research step queues a second item: the settler ship, then the guard ship. The Lab queues two and a waiting item is in flight, so the standing-answer step finds three things in flight (D50). D184's order otherwise stands. See `Overhaul.md` 2.17. |
| D191 | 2026-12-08 | On a tablet, Marrow is labelled on the system map's inner system. Where its label has no room beside Hollin's, it moves above or below its mark, past Hollin's. See `Overhaul.md` 2.17. |
| D192 | 2026-12-08 | After the survey at Veil, a first-session step sends the survey ship on to Marrow, for D50's "something next week". It does not hold up the first session. Measured on D193's layout, it lands on day 4, which the owner accepted; the first session's milestone row names it as conditional: "then: survey ship on to Marrow, after Veil is heard". See `Overhaul.md` 2.17. |
| D193 | 2026-12-08 | Everything the game shows follows the right physics: the owner's principle, decided. Hollin is a super-Jupiter of 8 Jupiter masses, with a Hill radius of 1.17 AU. Marrow, at 0.6 AU, and the raiders' base, at 0.5 AU from 90°, are its distant moons on retrograde orbits, inside the stability limit of about 0.7 Hill radii (Hamilton and Burns 1991). Every distance-derived figure stands: over three weeks the moons turn 4° and 5° round Hollin, and flights move by minutes (measured). Supersedes D185 for Marrow and the base. See `Overhaul.md` 2.17 and ADR-044. Amends D107 and D142. |
| D194 | 2026-12-08 | Cradle is an ice moon. At 8.6 AU from Valen its equilibrium temperature is about 95 K, so it has no open ocean: like Europa, it is a shell of water ice over an ocean kept liquid by Hollin's tides, and the colony lives under domes. It is drawn with a palette of its own: bright ice, reddish-brown lineae and chaos terrain, no clouds and no air. No body of Valen is drawn with liquid water or water clouds: Veil keeps a faint ochre haze, Tessaly Reach (about 42 K) loses its clouds, and Marrow has no air. The star and every distance stay. Amends D181. See `Overhaul.md` 2.17. |
| D195 | 2026-12-08 | Cradle and Veil are real moons of Hollin: prograde circles of 2.0 and 2.4 million km round its centre (6.46 and 8.49 days), in conjunction at the start 400,000 km apart and never closer, 4.4 million km at opposition every 27 days. Flights between them depend on the date (3 h 29 to 12 h at 1 g). The stated physics model is written into the design. Closes the physics audit's item 1. See `Overhaul.md` 2.17 and ADR-044. Amends D107, D139, D184 and D188. |
| D196 | 2026-12-08 | Hollin is drawn as a banded super-Jupiter: a palette of its own with latitude bands of cream, tan and brown whose edges are torn by turbulence and sheared along the bands, a few storm ovals, a strong limb darkening and no surface. The home group's mark on the system map, when the group is drawn as one world, is Hollin, where it drew Cradle as an Earth-like sphere. See `Overhaul.md` 2.17. |
| D197 | 2026-12-08 | The sun on the system map scales with the zoom, clamped: its radius follows the map's scale, 9 mm at the home framing (the inner system), smaller zoomed out to a floor of 2 mm, and larger zoomed in to a cap of 18 mm. Its corona scales with it. Planet marks stay fixed. Amends D189. See `Overhaul.md` 2.17. Amended by D199: the sun's size follows its true radius, by the rule every disc follows. Amended by D219: the home framing it measured from is gone; the sun follows the size rule at the scale shown (2.18). |
| D198 | 2026-12-08 | The defence module is called the Shield, on every screen: "Shield" before it is built, "Shield 1", "Shield 2" and up once it is, described as "A shield round the base, which fights on its own". The research that opens Shield 2 and up, Dug-in defences, is called Hardened shield. D54's phrase "inside the walls" becomes "behind the shield", in what the player reads and in the design's prose; D54's rule is unchanged. Only text changes: `ModuleKind::Defenses`, the `walls` fields, the save and the logs' column names keep their names, and the decision log's earlier rows keep "Defences" as they were written. See `Overhaul.md` 2.17. |
| D199 | 2026-12-08 | Map disc sizes are ordered by true radius. Every body and the star has a true radius in the model (Valen 696,000 km, Hollin 78,600 km, Veil 2,500, Cradle 1,700, Tessaly Reach 1,250, Marrow 1,200). Every disc on the map is drawn from it by one rule, a compressed, strictly increasing curve (the radius to the power 0.3) times the map's zoom, with the zoom held to its range and a soft cap. So a larger body is always drawn larger, at every zoom: Valen, then Hollin, then the moons. At the home framing the sun is 9 mm, Hollin 5 mm and the moons about 1.5 mm. A group drawn as one world is its primary's size, at the primary's centre; a group drawn apart shows its primary at its centre. Discs that meet keep their sizes. Taps keep a target of at least half of 9 mm. On a phone the zoom is held to 2, with more room round the home group, so Hollin's group fits with its labels and clear of the edge pointers. Amends D176 and D197. See `Overhaul.md` 2.17. Superseded by D200. |
| D200 | 2026-12-08 | The system map becomes a 3D system view, as `Overhaul.md` 2.18 has it and the owner approved its mockups. It uses true distances, with a perspective camera that tilts between 20° and 75° and turns. Bodies are drawn as lit spheres by a size rule with no cap, (R/R☉)^0.42 times the cube root of the map's scale, so each moon is a quarter to a sixth of its primary and the star is the largest. The star is always findable. The backdrop is a procedural nebula and starfield, and tags are compact. Only what the seat knows is shown. Night sides keep a faint ambient term as a stated convenience. Built in slices; the map in use stays until the new view replaces it, and G0 waits for it. Supersedes D199's size curve for the system map. See `Overhaul.md` 2.18 and ADR-045. |
| D201 | 2026-12-08 | The outpost screen's cues, chosen by the owner from options put to them. LIVE's dot is yellow and pulses slowly, its opacity easing between 35% and 100% on a 2-second sine; the word and the border are unchanged. The Shield's sign is an energy dome: an arc over a short base line, with a faint arc inside it. The job being built has a ring twice as heavy over a dim full track, its head a bright dot in a soft glow that pulses as LIVE does, and the time it has left under its label; a job that waits shows its place in the queue and no ring. A module that is not built is a ghost: a dashed circle, its sign at 35% opacity, a small "+" and its label muted, "Shield · not built"; a tap still opens its sheet. And a store never leaves the top bar: where both do not fit, as on a phone at 103.3 materials, each loses its limit, then its word, then its sign, and never its amount. See `Overhaul.md` 2.17 and ADR-041. |
| D202 | 2026-12-08 | Arrows pan when the map holds the focus; Esc or a click on the map gives it back. On the 3D system view the arrow keys pan while no control holds the keyboard focus. Tab moves the focus into the controls as before, and the arrows then move it. Esc, or a click or tap on the map, gives the focus back to the map. See `Overhaul.md` 2.18 and ADR-045. |
| D203 | 2026-12-09 | The Home group view opens with Cradle and Veil apart. The moons start at one phase, on one line, and the view used to look along it, so on a phone they overlapped. When the player or the opening view chooses the Home group framing, or presses Home, the view is turned to see the line of the group's two bodies farthest apart, as they stand then, either side-on across the screen or up it, whichever draws them farther apart for their size. Across, the star is kept on the viewer's side, or on the left when it lies on the line; up it, the star is below. The framing fits the discs where they are, clear of what the screen draws over the map. A player's own twist stays theirs until they choose a framing again or press Home. Presentation only: no phase, tuning or physics changes. See `Overhaul.md` 2.18 and ADR-045. Amended by D219: there are no framings, and Home no longer turns the view; this composition is where the first visit of a session glides out to. |
| D204 | 2026-12-09 | Compact edge pointers. A pointer at the edge of the 3D system view to a far place or a contact off it, whose full tag has no clear place, takes a compact form before it is left off: its chevron and the name alone, with no distance or light line. The compact one may stand anywhere along any edge, or a few rows in from one where the edge is drawn over, nearest the true place first, and its chevron still points the true way. A tap on it opens the card with the full distance. It applies on every size, and on the phone's Home group it keeps the pointers to Marrow and Tessaly Reach. See `Overhaul.md` 2.18 and ADR-045. |
| D205 | 2026-12-09 | When the base view's queue lists fewer rows than there are jobs, as on a phone, which lists one (ADR-030), its heading says how many are left out: "BUILD QUEUE · 2 OF 2 SLOTS · 1 MORE". When every job is listed the heading is as it was. The layout is unchanged. It closes D201's open point, where the heading counted two jobs over a list of one (ADR-041). |
| D206 | 2026-12-09 | The art pass is pulled ahead of G0. The owner's UI/UX review brief of 9 December asks for all four of its phases now (design system, contextual panels and marks, the planet and its orbit, and validation), and the owner chose that over waiting for G0. This supersedes D173's timing; D173's intent, mockups and a pass before stage B, is met by this pass. The rules, durations and balance are untouched. See ADR-047 and `UIImprovementReview.md`. Supersedes D173. |
| D207 | 2026-12-09 | The interface's palette is the brief's: deep space `#0C141E`, slate `#182938`, off-white `#DCE5ED`, steel blue `#8EB4CC`, amber `#D5B273`, green `#79B5A0` and red `#D36767`, with a green for "all clear" and a store that fills. A colour still never stands alone: it goes with a word or a shape. The tokens, motion, surfaces and measures are named once, in `UIDesignSystem.md`, which `Interface.md` 4 now points to. Red on a panel is 4.18:1, under AA for body text; whether to lighten it to `#DB7272` (4.71:1) is open. |
| D208 | 2026-12-09 | The event rail of D92 becomes the Operations panel: its cards grouped under Requires attention, Hint, Active, Upcoming and Log, with the next news last. Builds and research leave it, and one Active card, "Construction · N jobs", jumps to the build queue, which stays the one place a build is managed (D180). Duplicate news is shown once. It is translucent over the world, folds to a column or a strip with counts per group, opens by itself when more requires attention, and marks a card the player has not seen for a few seconds. A hint is still not a decision (D182): "N need you" counts only what requires attention, and "All clear" stands when nothing does. Amends D92. |
| D209 | 2026-12-09 | A site's mark on the Outpost tab is shaped by its module's family: Command a hexagon; production (Mine, Ice works) a diamond; storage and logistics (Depot, Dock) a square; the Shield its dome; support (Habitat, Lab, Array, Shipyard) a circle; a free site a faint dashed circle with a "+". The state is drawn apart from the shape: filled and solid while it stands, dashed while planned or not built, its edge red while a full store loses its output (D127). D201's cues stand: the active job's ring, the queue's place, and the "+" of a Shield not built. Amends D179's diamond sites. |
| D210 | 2026-12-09 | The top bar's stores show their amount against their limit, their net rate a day in a colour for whether they fill, near full, lose, drain or hold, a meter, and staff housed against staff needed; a tap opens a store's rate, time to its limit and reserve, and a changed amount is lit for a moment. D201's rule stands: where room is short, a store gives up its rate, then its limit, its word and its sign, never its amount; staff leaves before any of them. |
| D211 | 2026-12-09 | The layout follows how the machine is used, as Windows says it, not only how wide it is. Used with a keyboard and a pointer, three panes start at 250 mm instead of above 290 mm, so a 12- to 13.5-inch laptop gets the desktop's layout; held and touched as a tablet, the widths stand. A machine with no touch screen is always used with a pointer; one with a touch screen follows Windows' interaction mode, and a 2-in-1 changes layout as its keyboard is folded back. The owner first proposed deciding by whether there is a touch screen; that would have kept every touch laptop, most Windows-on-ARM machines among them, on the tablet's layout. See ADR-048. |
| D212 | 2026-12-09 | B runs to the end of day 28, D154's set-aside: weeks 2 and 3 are judged as D141 says, week 4 is measured and not judged, and G1B's governed colony is founded by day 28. On SB.1's run the settler waits days after the charter for propellant, and the founding falls between day 19 and day 23, not D144's worked day 14 or 17; run to day 21, two runs of six founded nothing and none was governed for more than 2 days. Amends D154 and D144's timing. See `Overhaul.md` 3.1. |
| D213 | 2026-12-09 | B's raid on the colony has strength 1 and is launched from the raiders' base at 10:00 on day 24, landing at 22:38 on day 26, on a colony at least 3 days old in every run of SB.1's model. Strength 1 is the one that meets D150: against nothing it besieges and sacks, against Defences 1 or one guard it holds. It falls in week 4, not week 3. Amends D150. See `Overhaul.md` 3.1. |
| D214 | 2026-12-09 | D153's curve is the flatter one: Mine 1 to 8 make 6, 8, 9, 10, 11, 12, 13 and 14 materials a day, from B's build. On SB.1's run it gives home 24 and 26 a day by day 28 (rushed, balanced), against A's curve's 28 and 32. See `Overhaul.md` 3.1. |
| D215 | 2026-12-09 | A hull of no strength, a settler, a freighter or a survey ship, pays for a flight between groups as one point of strength: delta-v over 910,000 m/s, 1.1 propellant to Marrow at 0.3 g. The game charges it nothing today, which D45's "no journey is free" contradicts. SB.4 builds it. See `Overhaul.md` 3.1. Corrected by D241. |
| D216 | 2026-12-09 | D148's "keep so many days" counts days of the region's own output of each good, and never keeps less than the store's reserve. See `Overhaul.md` 3.1. |
| D217 | 2026-12-09 | A freighter that has unloaded returns, empty, to the region it was sent from. See `Overhaul.md` 3.1. |
| D218 | 2026-12-09 | A list whose rows each carry an action, the Shipyard's Order, the Lab's Research or the send sheet's Send, gives each row a Secondary button, so the screen keeps at most one Primary (`Interface.md` 3.3). A sheet's footer action stays Primary, and a body card's View base steps down to Secondary while the send sheet is open beside it. |
| D219 | 2026-12-09 | The system map is one continuous view. The framing menu and its three framings, Full system, Inner system and Home group, are removed with every menu, key and preview route to them; the map zooms, pans, turns and tilts. The first visit of a session glides out from the active Outpost to D203's composition, or frames the seat's place when there is no outpost; later visits restore the last pose, kept in memory for the session only, never in settings or the save. A pinch zooms about the fingers; the buttons, keys and wheel keep the middle fixed. A tap or click selects any body, Hollin included, and opens its card at the current scale; View base or a second tap enters an owned outpost. Recenter and Home glide to centre the selection, else the active Outpost, else the seat's place, at the current scale, turn and tilt, and Home no longer levels the view. From the Outpost, the System map tab, the 75% closing pinch, or an outward wheel notch once the base is at its widest zoom return to the map. The art pass is held to a named checklist the owner approves first. The work lands as sequential pull requests before G0; native GPU, pacing, recording and ARM64 touch runs are the owner's. Amends D176, D178, D187, D197, D203 and `Overhaul.md` 2.18. The design that implements it is `Overhaul.md` 2.19, approved on 10 December 2026. Amended by D220: the wheel zooms in about the cursor. |
| D220 | 2026-12-10 | The mouse wheel zooms the system map in about the cursor and out about the middle; the buttons, keys and pinch keep decided item 3's anchors. One notch in about the middle pushes what the player aims at off the map: on day 3 at 10:10 it takes the scout past the map's edge. Accepts the RTS designer's dissent. Amends D219 and D187. See `Overhaul.md` 2.19, M10. |
| D221 | 2026-12-10 | The system map's design in `Overhaul.md` 2.19 is approved as written, M1 to M53, with: a press of + or − zooms 2× and a held one zooms smoothly; a second Home, already on the selection, centres the active Outpost; Recenter follows a contact or ship as well as a body; a Level control appears when the turn or tilt is off its default and returns them to D203's turn and 55°; the session's pose is cleared at exit and when a new run starts; the base's wheel-out counts within one wheel gesture, reset after 300 ms of quiet, and the base gains no zoom range in this work; a jump from the rail selects its subject and recenters on it. |
| D222 | 2026-12-10 | A moon folded into its primary on the system map stays as a pip on the primary's limb at its true bearing, and carries "YOU" and the selection's brackets. Amends 2.18's grouping. See `Overhaul.md` 2.19, M38. |
| D223 | 2026-12-10 | The system map's art pass is held to `Overhaul.md` 2.19's checklist, AC-1 to AC-20, against the approved mockups `Design/Mockups/D200/1-full-system-desktop.png` to `4-hollin-group-phone.png`, not the slice-4 captures. Tag bars are `accent` and orbit rings `mutedText`, so amber keeps meaning "requires attention" (D207). Veil keeps the mockup's rust, with a warm limb. The starfield is as dense per millimetre of screen on every device. Amends D178's amber tag bars. Amended by D226: the sky is held to the mockups, and AC-1, AC-4 and AC-6 are tightened to match. |
| D224 | 2026-12-10 | A far place's card offers "Send a ship here" for survey and move, as the rules and D192 already allow, and gives its flight time at 1 g. Founding stays within the home group in A. Amends D176's "inspected but not acted on" and D177's list. See `Overhaul.md` 2.19. Amends D177. |
| D225 | 2026-12-10 | G0's build logs how the system map is used, per visit: the time on its tab and the cards opened, in a file of its own so that `Visits.csv`'s pinned header stays. It is the evidence for G0's debrief question 4. See `Overhaul.md` 2.19. |
| D226 | 2026-12-10 | The system map's sky is held to the approved mockups: the nebula's clouds at half their former strength, and the stars sized in millimetres and scattered nearly at random in sparse 2.5 mm cells, so that the desktop seen at 96 dpi holds as many stars as mockup 1. Its brightest stars stay under AC-1's cap, which the mockup's pass. AC-4's bands narrow to the mockups' coverage; AC-6 caps the clouds' luminance and chroma; AC-1 sets a floor on the desktop's count. Amends D223's checklist. See `Overhaul.md` 2.19 and ADR-052. |
| D227 | 2026-12-10 | A moon folds into its primary over a band of q from 1.0 to 1.51, not 1.5, so that every moon, Marrow included, keeps M36's 0.25 a step. Amends `Overhaul.md` 2.19, M37. |
| D228 | 2026-12-10 | A tag on the system map that finds or loses its room beside its body, while the body stays drawn, fades in or out over 0.2 s on the monotonic clock, where it stood and holding no room, rather than switching. Amends `Overhaul.md` 2.19, M35 and M36. |
| D229 | 2026-12-10 | On a phone turned to landscape, where the map is too short for the body card below the title and the cluster, the card is a sheet up from the map's foot beside the cluster, and the title and Legend stand aside while it is open. Amends `Overhaul.md` 2.19, M53, and answers ADR-050's open question. |
| D230 | 2026-12-10 | The system map's tags set their parts apart with " · ", one space either side, and the star's edge tag reads "VALEN · 8.59 AU", in the card's words. Amends `Overhaul.md` 2.19, M42. |
| D231 | 2026-12-10 | The readings taken while building `Overhaul.md` 2.19 stand: M40's folded count follows M17; a folded moon's fading disc takes a tap as its pip would; the scale readout keeps one decimal; "Live · not surveyed" assumes a seat in the home group until SB; the closest zoom reads "20,000 km"; the widest is ADR-050's measured fit, replacing "about 11%". |
| D232 | 2026-12-10 | The art pass's readings stand: tag bars stay `accent`; contacts, ships and traders are `warning`, `accent` and `standing` on both maps; a moon's own tag fades with its weight through the fold; the rings' 0.42 peak and their cut, which ignores depth, wait for AC-7 and AC-8 on hardware; AC-3 is read on a star's brightness and AC-11 without the halo. See ADR-052. |
| D233 | 2026-12-10 | A survey ship surveys only what its empire does not know. A survey of a body with a settlement of the ship's empire is refused as settled, and one of a body that empire has surveyed already as surveyed; the send sheet does not offer Survey there. "Go to" stays for every body but the one the ship is at, and the ships list says where each ship is docked. From the owner's playtest of main. |
| D234 | 2026-12-10 | Every sheet closes by a small cross at its top right, on a 9 mm target, as well as by Escape. A sheet's footer holds only its actions: a lone Close goes, and a sheet with nothing to send has no footer. From the owner's playtest of main. |
| D235 | 2026-12-10 | Beside an answer, the answer sheet gives the standing order as one line, "Standing order: Raise the alert", with a Change that opens its choice; one set of answers shows at a time. Alone on the sheet, from the rail's standing hint, the choice is the sheet, as before. From the owner's playtest of main. |
| D236 | 2026-12-10 | The system map draws every moon at every zoom, where it is, at the size rule's size: nothing folds into its primary, and there are no pips and no "· 3 moons" count. Zoomed out, a moon sits on or beside its primary and a finger cannot pick it out: a moon drawn inside its primary's 9 mm target means the primary to a tap, and the primary's card lists it as a chip; the crumb names the group only while none of its moons is inside that target. A tag that first finds its room fades in from nothing, and the tag fade is eased. Replaces `Overhaul.md` 2.19's M37 and M38 and the fold in M17, M19, M40 and M41, retires AC-18 and D227, and amends D222, D231 and D232. From the owner's playtest of main. |
| D237 | 2026-12-10 | B's foundations are built before G0's newcomer plays. From a playtest of main, the owner judged the first week too thin to hold a player for long: the day-3 scout turns back from a dug-in guard and nothing follows it in week 1, and the ship errands are the only thing to do between opportunities. G0's device runs (the first week on the ARM64 tablet, the hardware runs H1 to H9) and the owner's review of the 3D view still come first, and the build they leave fixes A's save format for SB.2's fixture; amended the same day: the owner fixed A's format at main's format 13 now, and the fixture is written again if a device fix changes it (ADR-054). G0's second pass condition, a newcomer on the hints alone, is held and played with G1B in one test through day 28, judged against both gates. SB.1's retune reads the owner's own runs' logs until that test's are in. **Why.** B is what gives the run something past day 7; a newcomer who plays A alone would be measured on content the owner already expects to be too thin. **Risk accepted.** If week 1 fails in the combined test, B has been built on it. Amends D183's order of G0 and B. Amended by D239. |
| D238 | 2026-12-10 | SA.9's leftovers are removed before G0, not after it: the Briefing button that was never drawn, the reading code only the Ruler's Desk used, the 2D map screen nothing constructs, and the four `Visits.csv` columns nothing fills. A `Visits.csv` begun under the older header is set aside as `Visits-old.csv` and a new one begun, and G0's report reads both. **Why.** None of it is reachable, and G0's logs are better read without columns that are always empty. Replaces the owner's decision of 8 December 2026 recorded in `MvpPlan.md`. See ADR-038. |
| D239 | 2026-12-10 | SB.3, the charter and the far founding, is built now, past D237's foundations: the owner chose on 10 December 2026 to start it once SB.2 and SB.12 were in, ahead of G0's newcomer, after checking that no other work had begun it. The readings taken while building it stand: the colony's cargo is 40 materials and 16 propellant, from the stage-B model, paid from home's stores above their reserves when the settler is sent and carried until it founds; a settler sent under the charter that founds in the home group after all brings its cargo home; the governor's temperament is recorded on the colony and in the logs and does nothing until SB.6; the seat's cancel of a build at a colony lapses, as its build is refused; and the colony reports by the far rule from its founding. See ADR-055. Amends D237. |
| D240 | 2026-12-11 | SB.5, the governor's plan, takes the stage-B model's figures as readings, by the owner's choice of 11 December 2026. **Every colony starts on the model's plan:** grow, with Mine 3 as its project, keeping two days and sending the rest home. The seat changes the plan with an order that lands after the light delay; the send sheet keeps only the temperament. **The supply rule's days are 2, 4 or 7**, a guess. **The governor looks every hour**, a guess, and also at the founding and when a plan lands. **It builds the project's next level first** when what lies above the keep pays for it. Otherwise, on grow, it takes the cheapest allowed level of Command, Depot, Habitat, Ice works and Mine, by cost and then time, with ties broken in that order as the model breaks them. It builds a Habitat above level 1 only once Mine can go no higher, and a Depot only when a store is within a day and a half of its limit. On arm, it builds Defences while another level is allowed, then guard ships to the berths once the Shipyard can build them. A dial choice it cannot pay waits for the next look. **The keep counts from SB.5**, not from SB.4: D216's days of the colony's own output, gross, and never less than the reserve. Where the surplus goes is recorded with the plan, and SB.4 ships it. **Why.** These are the figures the model played B with, and taking them whole keeps the retune's logs comparable with it. See ADR-056. |
| D241 | 2026-12-11 | SB.4, the freighter and the supply rule, takes the stage-B model's figures as readings, by the owner's choice of 11 December 2026. **From the model:** the freighter is built at Shipyard 3 for 20 materials and 5 propellant in eight hours, which are the model's own guesses. It leaves only with a full load of 30 units of what lies above the keep, materials first. **Where the code differs from the model, and these are mine, not the model's:** (1) **A freighter loads only at its base.** The model's freighter, at the colony, carries the colony's surplus home if there is a full load of it. The code follows D217's "returns, empty" instead. It reads "the region it was sent from" as the freighter's base, so a colony's plan ships only by the colony's own freighters. (2) **The flight is paid from above the propellant's keep.** The model pays it from home's store whatever the keep. (3) **The empty flight home is paid by the base**, as every ship's flight is; the model charges the colony. (4) **Home's rule is looked at every hour**, when the rule lands and when a freighter docks; the model looks every minute. (5) **A freighter whose cargo is raided where it lands survives** and flies home; the model has no raid on a convoy, as D149 says. **A correction to D215:** a hull of no strength has paid as one point of strength on every flight since SA.3. D215's "charges it nothing today" was wrong when it was written, and what SB.4 adds under it is the haul's flight. **Escort (D149) is not gated yet:** Arden's convoys escort without the research, and the gate waits for a decision on what an empire with no research record may escort. **Why.** The figures are those the model played B with, which keeps the retune's logs comparable with it; each difference is listed so the owner can overrule it. See ADR-057. |
| D242 | 2026-12-11 | D214's flatter Mine curve applies to the whole game, not from day 8 as the stage-B model switches it: this tree is B's build, and D153 already says the curve changes A's figures. A keen first week's Mine 5 makes 11 materials a day, not 12. The owner's choice of 11 December 2026. **Built with it, from the model and D213:** B's raid on the colony targets Marrow, as the model's does, and waits at the raiders' base from the start of the run like the other scripted raids; a stage-A save carried into B gains it when the run host lifts it. A sacked colony's governor builds nothing while its output is stopped, as the model's waits. See ADR-058. |
| D243 | 2026-12-11 | To alter a governor's request (D114) opens the order it drafted in the editor the seat already has: the send sheet for reinforcements, the load split for goods, the plan's project and level for a project. Permission to found is only granted or refused. The owner's choice of 11 December 2026. See ADR-059. |
| D244 | 2026-12-11 | A refused request is answered by an order that travels to the governor at light speed; the governor marks the request answered when it lands, and asks again only once the request's condition has cleared. Every answer travels so, a request sent included, so the governor learns of each the same way. The owner's choice of 11 December 2026. See ADR-059. |
| D245 | 2026-12-11 | Permission to found, granted, lets the governor build a settler at its own Shipyard and found on D160's second body, in its own group; the new settlement joins the colony's region, so B still holds one colony (D143). The second body is drafted for the owner's review with SB.6's founding request. The owner's choice of 11 December 2026. |
| D246 | 2026-12-11 | A founded colony has a lookout from its first moment: a sensor of the home's reach at its settlement, reporting to its region, so that its governor sights a raid at its launch as the stage-B model has it, and its doctrine sees it too. Without one, only the home's sensor sees, and its tracks reach no other region. The owner's choice of 11 December 2026. See ADR-059. |
| D247 | 2026-12-11 | The temperaments' presets are the leader's values, not the model's, which has none: steady is the governor's default, at three to two with no standing answer; cautious fights at two to one and turns a threatened convoy back; bold fights at evens and relieves a threatened settlement at once. How readily each asks for reinforcements is the model's rule: cautious unless the colony holds whole, steady on a siege or no defender, bold only with no defender. Open to the owner's retune. See ADR-059. Confirmed by D278. |
| D248 | 2026-12-11 | D160's second body, Splint, is in new runs only, and only from stage B. A new run is made with it, but the seat is told of stage A's Valen until stage B starts, so Splint is on no map in A's week and no colony asks to found on it before B. That stage B starts at D252's week, day 8 at 19:00, is the leader's reading of the owner's "Splint only from B": the charter and the founding were the other moments offered, and the owner named neither. A stage-A save carried into B keeps stage A's Valen, without it, so its colony never asks to found; SB.2's "D160's second body is added as a new run would have it" no longer holds for it. The owner's choices of 11 December 2026, the moment as read above. See ADR-063. |
| D249 | 2026-12-11 | Once a far colony is held, the game opens on the system map at band N, Hollin's neighbourhood: Marrow and its approaches legible, the home group folded. Answers Overhaul Q17's first question. See `Overhaul.md`. |
| D250 | 2026-12-11 | A governed colony fades by how late its report is: full colour while its daily report is on time, fading once the next is overdue. The age stamp still gives the report's age. Answers Overhaul Q17's second question; reads D93 for a colony that reports daily (D145). |
| D251 | 2026-12-11 | The seat's survey ships, settlers and freighters are drawn on the system map from their bases' reports, which carry when each ship left; a convoy is seen through its freighter, with no convoy report of its own. See ADR-065. |
| D252 | 2026-12-11 | The chamberlain's charter and first-request hints wait a week into the run, taken as where stage B starts, since nothing else in a run marks it; stage A's week keeps D184's hints alone. The hints' texts stand as drafted. The owner's choice of 11 December 2026, for the hints; D248 reuses the moment for Splint. See ADR-070. Amended by D261: A's week also hints Shield 1 against the first threat. |
| D253 | 2026-12-11 | The first far report's hint leaves when the seat sets the colony's plan, or two daily summaries after the founding if it never does. The model's figure, taken by the owner on 11 December 2026. See ADR-070. |
| D254 | 2026-12-11 | Convoys the governors run themselves under the supply rule (D148) are not hinted: they leave the seat no order to anchor a first on. The owner's choice of 11 December 2026. See ADR-070. |
| D255 | 2026-12-11 | The seat may still build, cancel and send ships at a governed colony: D101's "builds by plan" covers modules, not the Shipyard's ships, which SB.6's reinforcements rely on. The leader's reading of the owner's "all recommended" of 11 December 2026: the question carried no marked recommendation, and leaving the ships ungated was the leader's stated lean. See ADR-068. Confirmed by D278. |
| D256 | 2026-12-11 | Send on a governor's project request builds on the plan the seat last sent, or else the last it heard taken, with only the project and level from the request, as Alter does; it no longer undoes a plan sent since. The leader's reading of the owner's "all recommended" of 11 December 2026: the question carried no marked recommendation. See ADR-071. Confirmed by D278. |
| D257 | 2026-12-11 | A late colony report fades over one summary interval, 24 hours, after the next report is overdue (D250's ramp). The leader's figure, taken by the owner on 11 December 2026. See ADR-066. |
| D258 | 2026-12-11 | SB.12's request rows and G1B's founding day are read as follows. A request answered with Send is logged `sent` when the order sent with it is what the request drafted just before that order went, and `altered` otherwise, so an Alter that sends the draft unchanged counts as sent: the log says what went, not which button was pressed. Leave to found granted is logged and counted apart from sent, as `granted`. A moment outside the visits, as the colony's founding often is, takes the day the player's calendar gave it: local time read on from the start of the last visit begun before it, in that visit's zone, with the pause between builds left out as for a visit (D155). That decides whether a founding in the night after day 28's last visit meets G1B (D212). These were the leader's readings; the owner confirmed them on 12 December 2026. See ADR-038, "The request rows". |
| D259 | 2026-12-11 | Home's supply rule is set from home's planet screen, read as follows. The control is a line at the foot of home's ships panel, since its freighters carry what the rule sends, shown once the seat has heard of a colony; no other base of home's region shows it. Its sheet sets the days kept, from 2, 4 and 7, and the colony the rest goes to, from the colonies the seat has heard of, each named for its outpost's body. Home has no rule until one is taken, and the sheet says so. A first rule starts the sheet at 7 days, the least it sends. A rule that lapses is news on the rail and leaves the rule in force standing. The owner confirmed these readings on 12 December 2026. The sheet's warning that a rule could not be lifted is gone: D260 lets a rule be lifted. See ADR-057, "Amended, 11 December 2026". |
| D260 | 2026-12-12 | A supply rule can be lifted, by the owner's decision of 12 December 2026: a player who set one could otherwise not stop home's stock above the keep leaving for the colony. A lift is a supply-rule order whose days are `SUPPLY_RULE_LIFTED_DAYS` (0), sent from home's sheet with "Lift the rule". Lifted, the region keeps all it makes, as one with no rule does, and a later rule may be set again. A lift is taken wherever the order says to send, so a rule to a colony since lost can still be lifted, and lifting a region with no rule changes nothing. A colony's plan never takes the lifted days. See ADR-057, "Amended, 12 December 2026". |
| D261 | 2026-12-12 | The chamberlain hints the walls and the propellant a newcomer needs to found by day 28, by the owner's decisions of 12 December 2026. A day-28 run of a newcomer who does only what the hints say founded nothing: stage A's hints never raised the Shield, so the day-5 scout besieged Cradle until day 12, and its output stopped until day 19. Four changes follow. (1) **Shield:** from the first threat heard, Shield 1, which needs no research, until its build is sent. Its tap opens the walls. It comes after the threat and its old light, which hold the rail's two places, so that building it never retires old light unseen. It is on the rail at once for a player who answers the threat, and once doctrine applies for one who does not, hours before the scout lands. It comes in A's week, so D137's test of whether a player digs in unprompted no longer holds for a player who follows the hints. (2) **Hardened shield:** from stage B, Shield 1 if it is down, then the Guard branch's research to Hardened shield, then Shield 2. Shield 2 alone holds a raid of two points, there first, whatever the die. A guard ship in front of it would take the losses first and be lost, so none is hinted. The hint leaves once Shield 2 stands with the research, or once the second threat heard at home has ended. (3) **The charter:** each level it asks for goes through the client's rules of the queue. Where Lab 3 wants staff, it asks for a Habitat, or for Command where no site is free. While the charter waits, the hint raises the Ice Works to 4. (4) **The first request** stays hinted until the seat answers any request. A later request no longer retires it, since several can come between two visits. Measured on the day-28 run: Shield 1 stands on day 4, and the scout is destroyed at it. Shield 2 stands on day 10, and the raid of day 11 fights it and goes home. The settler is built on day 14, and the colony founded at Marrow on day 22, and it holds B's raid. With Ice Works 2 or 3 the run founds on day 25, and the colony is besieged on day 26. See ADR-070, "Amended, 12 December 2026". Amends D137, D184 and D252. |
| D262 | 2026-12-12 | The first session is dense, by the owner's decisions of 12 December 2026, after playing it. On D184's order a player queued Mine 2 and a Shipyard, which Command 1's one crew builds one after the other, and then had nothing to do for about half an hour: the Shipyard stood only after Mine 2, at about 0:30, the hints held the Array and the Lab until it did, and Command 1's queue holds two. The aim is a first sitting of about 30 minutes in which the player is never left more than 8 minutes with nothing to send. It is not an hour of play: D10's visit stays the measure, and a first sitting far longer than the visits after it would make day 2 feel empty. Two changes follow, and no figure of 3.1 moves. (1) **D184's builds are reordered:** a Shipyard first and Array 1 behind it, as the queue's two; the Lab once the Shipyard stands; and Mine 2 last, once the Array stands. Each takes the slot the build before it frees. Mine 2 stands 46 minutes in rather than 21, which costs a fraction of a unit of materials. (2) **The first opportunity arises inside the first session:** 7 minutes after the start, with no jitter, and is offered at Cradle when Marrow's light is in, about 5 minutes later. The 7 minutes are chosen, so that its card comes between the Shipyard standing and the Array. The rest of the stream keeps its slots, the second taking the first slot after the first session; a fortnight offers 56 (measured). Its kind is the stream's own draw, a trader's offer of propellant, whose ship docks at Cradle hours later. A survey find would not do as the first: taken before the Lab stands, its hours are lost, and the test checks that it is not one. A stream started before D262 keeps the slots it had, so a carried save goes on as it was. **Measured,** on the hosted first week, with a newcomer who looks every minute and does what the hints point at and takes what the rail offers: the Shipyard at 19:01, the Array at 19:02, the survey ship and the Lab at 19:09, the trader's offer taken at 19:13, Mine 2 at 19:17, the two research items at 19:25 and 19:26, the standing answer at 19:27, which logs the first session, and the survey ship sent to Veil at 19:29. The longest wait is 8 minutes; on D184's order and stream, as on main, the same newcomer waited 28 minutes, from 19:02 to 19:30, and was done at 19:50 (measured). `Model.py` still plays D184's old order and stream; its figures in 3.1 are of that order. Amends D184 and D120. See ADR-042 and ADR-033, "Amended, 12 December 2026". |
| D263 | 2026-12-14 | G1B's empty visits are read from SB.12's logs, which count them by week through day 28; D141's "SA.10's logs" is corrected. Amends D141. From the review of 14 December, Q-01. See `Plan.md`. |
| D264 | 2026-12-14 | The gates' report prints, beside D158's count, the player's answers to "Did you want this visit?" and whether a card or the player began each order. None is a pass criterion. Adds to D158. Q-02. See `Plan.md`. |
| D265 | 2026-12-14 | Offers stay in sight in a group of their own under what needs the player, leave the count "N need you" and lose the threat's colour. Amends D170. Q-03. See `Plan.md`. |
| D266 | 2026-12-14 | The Lab lists an item of research only once its rule exists; the seven without one are hidden before G0's build is cut. Claims, and finds met with no research under way, leave the stream after G1B. Q-04. See `Plan.md`. |
| D267 | 2026-12-14 | The colony's raid stands as D150 and D213 have it through G1B, whose logs are read for who was away. A governor taking an unanswered request for Defences after twelve hours is placed after G1B. Q-05. See `Plan.md`. |
| D268 | 2026-12-14 | A run goes on past day 28. A page written before the run starts names two candidate aims for the stage after B, the raiders' base and Tessaly Reach; the choice is made when G1B closes. Q-06. See `Plan.md`. |
| D269 | 2026-12-14 | A topic page says what the rule is; the log says that it was decided, when and by which numbers; an ADR says how the build does it. A mismatch is a defect. An amended statement is rewritten to the rule as it stands. Q-07. See `Plan.md`. |
| D270 | 2026-12-14 | A leader's reading is a state of its own: "a reading, until the owner confirms". D247, D255 and D256 are in it until each is put to the owner. Q-08. See `Plan.md`. |
| D271 | 2026-12-14 | A provisional decision names a test that still exists: D40 until the stage after B builds its first operation, D55 until a headless run of an adversarial raid plan, D54 and D56 on the scripted nights. Amends D40, D54, D55. Q-09. See `Plan.md`. |
| D272 | 2026-12-14 | Open question 18 is asked of Valen by a headless run: a governed colony at Tessaly Reach, the light delay on and off, counting the requests answered differently. Q-10. See `Plan.md`. |
| D273 | 2026-12-14 | The panel is called Operations in the documents (D208). An answered review keeps its summary, its backlog and its closure table. `Overhaul.md` takes no section after 2.19; the next stage is written on pages under `Design/Game/`. Q-11. See `Plan.md`. |
| D274 | 2026-12-14 | The game's story is a mystery that play uncovers: a short premise and a fixed set of written discoveries, delivered by what the game already has and kept by the chronicle (D48). Set aside: a written campaign; characters with voices. See `Game/Story.md`. |
| D275 | 2026-12-14 | Before G0's build is cut the story adds a premise at the first sitting, one planted question and a question at the debrief, as text only. The discoveries and the chronicle are designed after G1B with the stage's aim. See `Game/Story.md`. |
| D276 | 2026-12-14 | `Plan.md` is the one live plan of work from 14 December 2026; `MvpPlan.md` stays the record of the stages built and points to it. The review's Q-12 to Q-20 are answered at G0's debrief and when G1B closes. See `Plan.md`. |
| D277 | 2026-12-14 | The story's premise is the wreck, by the owner's choice of 14 December 2026 (N-03). A first expedition died under Valen, the derelicts are its ships, and the question planted at the first sitting is what killed it. The answer play uncovers later is that the raiders killed it: they found the expedition and stripped it, and they still live off its wrecks. It adds no danger and no rule; the danger is the raiders already built. The mystery left open is who the raiders are and why they stay. Set aside: the due, which was the leader's recommendation, and the silence. See `Game/Story.md`. |
| D278 | 2026-12-14 | D247, D255 and D256 are confirmed by the owner as they stand, on 14 December 2026. They leave the state of a reading (D270) and are decided. This completes N-10. See `Plan.md`. |
| D279 | 2026-12-14 | The tester's brief says that the run goes on past day 28, that nothing after day 28 is judged, and that the stage after this one takes the player somewhere. It names neither aim, so that the answer to "What will you do next week?" at G1B's debrief is unprompted. The owner's decision on N-04's page. See `Game/After-Stage-B.md`. |
| D280 | 2026-12-14 | D264's orders are read as follows. A card began an order when it was sent from an opportunity's card, from a governor's request's card (both the order the card sends and its answer), or from a situation's card, the raid's among them. Every other order the player began. A request for detail is not counted, as D158's count does not count it. A chamberlain's hint began an order sent from a sheet it opened (a site's, a ship's send or the standing answer) while that sheet stays open on what it named. A hint also began a plan sent from the planet screen it glided to, before the player leaves that screen, and a ship sent to a body it selected on the map, while that body stays selected. The report counts a hint's orders with the cards', since a hint that opens the action is a prompt. A hint that opens a card's sheet leaves its orders the card's, and an event card's jump is the base's own status, so its orders are the player's. A reading, until the owner confirms (D270). See ADR-038, "The order rows". |
| D281 | 2026-12-14 | D280 and D56 are confirmed by the owner as they stand, on 14 December 2026. D280 leaves the state of a reading (D270) and is decided. D56 is no longer provisional: the scripted nights of N-11 measured both answers, and neither is best on every night (at Brask relief at once is best only against a raider of 8; at Tuve relief when the clock starts saves it against 3 and 6, and relief at once keeps the reserve against 8 and 10). This meets D271's condition on D56. See `Playtests/Rules1-Checks.md`, "Relief on the scripted nights". |
| D282 | 2026-12-14 | At Valen, D152 trades against D51 on absence, by the owner's decision of 14 December 2026. The home group stays hand-run after the charter, so an absent player's home has no autopilot; its doctrine and its walls answer a threat, and a supply rule set at home runs on, while the governed colony keeps D51's autopilot. See `GameDesign.md` 7.7. |
| D283 | 2026-12-14 | A chamberlain's hint opens on the action it names, by the owner's choices of 14 December 2026 on C-04. A hint that names a module opens a free site with it chosen, or a built one on its Upgrade tab. A hint that names a body lists that body's sends first and keeps every other send, rather than offering that body alone. On a phone the Lab's research tab pages, with a line counting the branches below in D205's form, rather than dropping the refusal lines to fit. P-13. See ADR-042, "A hint opens on the action it names". |
| D284 | 2026-12-14 | A siege and its recovery are told for their whole length, by the owner's choices of 14 December 2026 on C-06. The siege's card stands in Next news, uncounted, until the sack, and names the sack's hour and the price of paying them off. The recovery's card stands there until output returns. On the map a raided contact is named RAIDERS: "inbound for" the place, with its hour, then "besieging" it. A raid that is over draws no course. The home base's line tells the siege and the recovery. P-08. See `Overhaul.md` 2.11, at D163, and ADR-051. |
| D285 | 2026-12-14 | Open question 18 is answered for stage B, by the owner's decision of 14 December 2026 on N-09's run: at Tessaly Reach the light delay changes no answer to a governor's request and moves only when it is answered, so layout and thrust stay as Valen has them. G1B's request rows can reopen it. See `Playtests/Rules1-Checks.md`, "Question 18 at Tessaly Reach". |
| D286 | 2026-12-14 | Next news counts what the player set flying, by the owner's choices of 14 December 2026 on C-03. A ship's landing is counted at the hour its news can be heard, which is the landing plus the light back to the seat, not the landing itself. A new colony's first report is counted at the hour its first summary is heard. A ship's tag on the map gives its destination and the landing hour. The phone's folded bar reads the count and the next news, "1 NEEDS YOU · NEXT NEWS 22:45", with the count alone when nothing is due. While the charter's settler waits for goods, an Upcoming card names what it is short, with no date (D49). P-03. See D50. |
| D287 | 2026-12-14 | The Lab lists six items, the ones whose rule exists (D266, C-10), and says that research has ended once those six are researched, by the owner's confirmation of 14 December 2026 of the leader's reading of P-02. The seven without a rule stay in the core's tree, unlisted, and the core's own count of a done tree is unchanged. See `Overhaul.md`, at D109. |
| D288 | 2026-12-14 | The story is placed before the cut as `Game/Story.md` section 6 proposed, by the owner's choices of 14 December 2026 on C-11. The premise is shown on the first hint, on a line of its own above the build, until the first order. On a phone the rail's strip grows to hold it. The planted line stands on the day-3 scout's card for the raid's whole life. No saved state is added. See `Game/Story.md` section 6, ADR-042 and ADR-051. |
| D289 | 2026-12-14 | The threat's sheet says what each answer needs and costs, by the owner's choices of 14 December 2026 on C-09. Its first line says what the struck place has, the Shield and the guard, from the last reports. Raise the alert says what it takes from output; Pay them to leave says what the raiders take, at the siege card's price. An answer that needs a guard where none is reported says it would only raise the alert. The home base carries a line that opens the standing orders. The guard's clause, "guard strength n", is the leader's wording for a case the owner's answer did not show. P-12. See `Overhaul.md` 2.11, at D163. |
| D290 | 2026-12-14 | The offers' group is headed "OFFERS" under Requires attention, the soonest to expire first, by the owner's choices of 14 December 2026 on C-05. Its mark is an outlined diamond in the accent colour, and the expiry is muted. Folded, the panel counts it after Attention; a new offer does not open the panel. Under "ALL CLEAR" a muted line says how many offers are open; the phone's bar adds them only when the line fits, which is the leader's reading. Carries out D265. P-04. See `Overhaul.md` 2.14, at D170, and `UIDesignSystem.md` 6.2. |
| D291 | 2026-12-14 | A survey's result and a settler's landing are lines in the news, by the owner's choices of 14 December 2026 on C-07. A survey reads "Marrow surveyed": unclaimed, settled by another power, or in the home group its free sites; a body the player's empire holds gets none. A landing is news from landing plus the light, for the two days of the founding, and a far colony's says when its first report comes, "about" D286's hour. The landing's hour and its two days are the leader's rulings. P-06. See 2.2. |
## 13. Glossary

- **4X** — a strategy genre named for its four activities: explore, expand, exploit, exterminate. The player grows an empire from a single settlement.
- **MMO** — massively multiplayer online game: many players share one persistent universe. Vector:Zero has the persistent universe and is designed for one to fifty humans in it (D34).
- **Age** — a fixed stretch of time in the persistent universe. At its end honours are awarded and entered in the chronicle; nothing is wiped.
- **AI empire** — an empire run by the game, not by a person. It is always labelled, obeys the same rules as a player, and can be conquered for good.
- **AU** — astronomical unit, the distance from the Sun to the Earth, about 150 million km.
- **g** — the acceleration of gravity at the Earth's surface, 9.81 m/s². A ship thrusting at 1 g gains about 35 km/h of speed every second.
- **Light-minute, light-hour, light-day** — the distance light travels in that time. A station four light-hours away hears a message four hours after it was sent.
- **Doctrine** — the player's standing answers to the situations the game recognises. A commander too far away to be given an order in time applies them, and so does every commander while the player is away.
- **Home** — the player's home settlement, which can be besieged and plundered but never taken from them.
- **Response budget** — what the screen shows for every settlement before anything happens: the shortest warning a dark approach could give, the siege clock, and how long help needs. It is reduced to one line: "holds without you", "needs you within so many hours" or "cannot be relieved". It replaces the earlier mark "exposed".
- **Operation** — one order that a commander can carry through without hearing from the seat again: an aim, a force and a thrust, one end condition, and dated expectations.
- **Accepted odds** — the worst ratio of strength at which a region's forces, or a force on an operation, will fight.
- **The approaches** — the first and last hours of a flight, where a ship is slow and can be fought.
- **Reserve** — the part of a settlement's store that cannot be plundered.
- **Sack** — what raiders do when a siege clock runs out: empty the store above its reserve, stop output for about a week, and leave. An empire captures instead.
- **Autopilot** — the one piece of machinery that runs a governor's development policy, an absent player's empire and a settler empire run by the game.
- **Track** — what the seat knows of a contact. It is held, on rails, bounded or lost.
- **Desk** — the seat's first page: the digest, grouped as what the player set in motion, what still needs a decision, what doctrine handled, and what is optional.
- **Neighbourhood** — a cluster of bodies light-seconds apart, such as the moons of a giant planet, in which a group of players starts. Neighbourhoods lie light-minutes apart.
- **Region** — a group of settlements and forces under one governor.
- **Governor** — the local commander of a region, seated at one of its settlements. Applies the player's doctrine and development policy, and reports to the seat of command.
- **Siege** — an assault on a settlement. It lasts at least 24 hours before the settlement can fall.
- **Seat of command** — the one place where the player is: a settlement or a ship. Reports arrive there, orders leave from there, and every delay is measured from it.
- **One-way delay** — the time a message takes to arrive. Sending an order and seeing its result takes at least twice that.
