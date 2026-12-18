# Vector:Zero — Game Design

The design of Vector:Zero, as far as it has been decided. `AGENTS.md` says how the code is written; this document says what is built.

**How to read it.** Every statement is in one of four states, and the document keeps them apart:

- **Decided** — the owner has decided it. The reason is given in a line or two.
- **A reading** — the leader's reading of what the owner decided, where the owner's answer did not settle it. It stays a reading until the owner confirms it, and is then decided (D270).
- **Open** — not decided yet. A proposal that is waiting for an answer is open.
- **Set aside** — considered and not chosen, with the reason, so that it is not argued again without new evidence.

Several sections are still thin. A thin section is an open question, not an oversight.

**The screens** are specified in [UIDesignSystem.md](UIDesignSystem.md) and the overhaul's pages: outpost first with a visual 4X interaction, with its decisions from D78, moved whole from `Archive/Overhaul.md` and kept under its numbers: [Game/Stage-A.md](Game/Stage-A.md), [Game/Stage-B.md](Game/Stage-B.md), [Game/Outpost-Modules.md](Game/Outpost-Modules.md), [Game/Playtest-8-December.md](Game/Playtest-8-December.md), [Game/System-Map-Look.md](Game/System-Map-Look.md) and [Game/System-Map.md](Game/System-Map.md). [Archive/Interface.md](Archive/Interface.md), which D58 approved, is the record of the Ruler's Desk, whose screens SA.9 retired (D117); it specifies no screen that exists.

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

**Amended (D78, [Game/Stage-A.md](Game/Stage-A.md)).** The overhaul designs this first session: the run begins as one small outpost, and the outpost-first early game is designed together with the new interaction.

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

**Status.** The detailed design is in `Archive/Tutorial.md`, with the owner's answers to its questions (D69 to D74, below). The drill it was to replace was retired with the Ruler's Desk by SA.9 (D117).

**Decided (D67). The adviser is the ruler's chamberlain, aboard the court ship.** A named aide who shares the ruler's delay, and so never knows more than the ruler does. The chamberlain speaks in the tutorial and stays on as the voice of later hints. The name and the voice come with the tutorial's design.

The owner answered the tutorial design's questions on 6 December 2026, each as `Archive/Tutorial.md` recommended:

**Decided (D69). The tutorial is an exercise aboard the court ship, on a holding of its own, with its names and its distance.** The chamberlain, Ines Calder, runs it with the ruler aboard the court ship, docked at the holding's home world. The holding is Larch (home), Skerry (the outpost, 2.0 light-minutes away, 35,975,095 km) and Gall (the raiders' base, 1.5 light-minutes beyond Skerry); Skerry's governor is Ana Sato. **Why.** It keeps the guide plainly apart from the game, as D58 had the drill, and invents no institution: it leans only on the court ship and its household. At 2 light-minutes an order's round trip is 4 minutes, short enough to watch and long enough to feel, and it is Vesper's distance in the run. The home world is not called Home, which is a region of Arden.

**Decided (D70). One stretch of real time per chapter.** At most once a chapter, the first 20 seconds of a signal crossing the holding run at real speed, with the clock's seconds shown, and then "Skip ahead" is offered. Every other wait is a jump labelled with its length in the real game. **Why.** Without it the delay is only a number, and the tutorial is to make it felt.

**Decided (D71). The staged failure is met only by choice.** It is "Meet them outside" against ships of which one runs dark and is not counted; the guard loses a point, or two on a die of 1. Only a player who chooses it meets it. Everyone else is offered a "What if" card that says what it would have cost. The chamberlain never steers the player into it. **Why.** A failure the adviser causes teaches distrust of the adviser, not the lesson.

**Decided (D72). The real run's first step is pointing the Home array at Vesper.** It is the first step towards the first aim, finding the raiders' base, and the safe one: no operation the screens can send at Mon 07:00 advances either aim without risk. It needs plain orders in the order composer (`Archive/Tutorial.md` P-1, in scope for MvpPlan S4.20). Until they land, the first step is setting Vesper's standing order for unknown ships to "Scout them". The operation itself is taught on the tutorial's own world, where the player sends a scout to Gall.

**Decided (D73). The tutorial's first chapter is required at the first launch.** A launch with no saved run begins chapter 1, and the rest can be skipped from its end (D66). "Leave the exercise" is always on the band, so nobody is trapped. **Why.** The first chapter sets the scene, which is the gap the drill left open.

**Decided (D74). The tutorial's last chapter pauses the real run at its start.** Chapter 5 is played on the player's own run at Mon 07:00, with its clock paused while the chamberlain speaks, and the clock starts when the player takes the seat. This is not the sped-up tutorial D23 sets aside: nothing in the run moves faster; it only starts later (4.2, where D58 amends D23).

**Amended (D87, [Game/Stage-A.md](Game/Stage-A.md)).** The tutorial of D66 to D74, and G1's play half that waits on it (D68, section 9), are on hold while the overhaul is designed; the tutorial is redesigned for the new interaction once that is decided. The drill is gone since SA.9 (D117).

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

How the screens look and read, word for word, and the drill that teaches them, were specified in [Archive/Interface.md](Archive/Interface.md) (D58, below), the record of the Ruler's Desk; what still binds of it is in [UIDesignSystem.md](UIDesignSystem.md).

**Decided (D49). The mockup is direction for the look; the screen is built from lists and two clocks.** The owner supplied a mockup of the main screen as visual direction: [Mockups/VECTOR_ZERO Command Console.webp](https://github.com/Zwaliebaba/VectorZero/blob/c7a5750be499171e754f780fe4317bb2b46d8039/Design/Mockups/VECTOR_ZERO%20Command%20Console.webp). It replaced an earlier image. It is direction for the look, not a specification, and not the acceptance target of any build. Where it differs from this document or from `MvpPlan.md`, they are right. Known differences: it shows one resource bar with no region and no age (against D21); it names a contact "hostile" (against D27); it shows probabilities, a confidence range and a risk percentage that no rule computes; it shows a tab for contingencies that nothing here defines; and its figures for an order's execution and earliest confirmation do not follow from its own inputs.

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

**Amended (D78, D79, D81, [Game/Stage-A.md](Game/Stage-A.md)).** The overhaul moves the game from lists before the map to a visual interaction that opens on the map and the base, with a far place drawn as last reported and its age stamped on it instead of two written clocks. D49, as amended by D58, stands for today's build until the overhaul lands.

**Retired (D58). The seat screens are redesigned for a reader who has never seen them, and a drill teaches them. The specification is [Archive/Interface.md](Archive/Interface.md).** The owner played the stage 4 build on 5 December 2026 and judged its screens "way too complex and not understandable": no screen said what was happening or what to do, the report of a short window contradicted itself, the two clocks were written out on every row, every control had the same weight, and the design's own words were on screen unexplained. The owner decided four things that day:

- **Plain names.** The screens use plain in-game names for the design's terms ("standing orders" for doctrine, "raise the alert" for stand to), in one table (UIDesignSystem.md 11.1). This document and the code's identifiers keep the design's terms; the glossary gains the in-game names as aliases.
- **Consequences in words.** A decision says in words what each answer does and what it risks. The figures, the ledger's rows among them, are one tap away under "Compare outcomes", and every figure shown is one the rules compute.
- **A drill, now.** A guided war game, framed in the fiction as a drill and clearly not the real game, played on the real screens on the one-raid scenario, with the clock paused while each step is explained. Later, hints over the real first day at its real pace (D50). Once the tutorial of D66 (2.2) lands, it replaces the drill.
- **The order of work.** The redesign starts at once, alongside the engine's other work. The device run of S4.8 is made on the redesigned screens, and the timeline strips of S5.3 become part of one "What's coming" screen instead of standing at the foot of every screen.

**The specification was approved by the owner on 5 December 2026,** with these decisions on what it left open (`Archive/Interface.md` 18):

- The term table is approved as proposed, "scout them" and "meet them outside" included.
- On the phone a decision card is compact: each answer shows its name and one line, Does and Risk open only for the chosen answer, the reason standing orders have it and "what you have there" fold under one link, and the card fits about one and a half screens. No label on the delay bar collides, at any size class.
- A short window still in reach ("yours to change") sends a standing-order change only, never a one-off answer: D41 holds.
- Needs you comes first on the Briefing. The Operations panel that replaced it keeps it first, as Requires attention (D208).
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

**Retired (D58)** with the screens it redesigned, which SA.9 retired on 8 December 2026, and its drill was replaced (`Log/Retired.md`). It was provisional until the first-time test of `Archive/Interface.md` section 17, a test of those screens, which is a record there.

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

Moved to [Game/Command-Economy-And-The-MMO.md](Game/Command-Economy-And-The-MMO.md), 5.

### 5.1 Doctrine

Moved to [Game/Command-Economy-And-The-MMO.md](Game/Command-Economy-And-The-MMO.md), 5.1.

### 5.2 Operations

Moved to [Game/Command-Economy-And-The-MMO.md](Game/Command-Economy-And-The-MMO.md), 5.2.

### 5.3 Regions and governors

Moved to [Game/Command-Economy-And-The-MMO.md](Game/Command-Economy-And-The-MMO.md), 5.3.

## 6. The four Xs under delay

Moved to [Game/Command-Economy-And-The-MMO.md](Game/Command-Economy-And-The-MMO.md), 6.

### 6.1 Resources

Moved to [Game/Command-Economy-And-The-MMO.md](Game/Command-Economy-And-The-MMO.md), 6.1.

### 6.2 Fighting

Moved to [Game/Command-Economy-And-The-MMO.md](Game/Command-Economy-And-The-MMO.md), 6.2.

## 7. The MMO

Moved to [Game/Command-Economy-And-The-MMO.md](Game/Command-Economy-And-The-MMO.md), 7.

### 7.1 What a player can lose

Moved to [Game/Command-Economy-And-The-MMO.md](Game/Command-Economy-And-The-MMO.md), 7.1.

### 7.2 The night

Moved to [Game/Command-Economy-And-The-MMO.md](Game/Command-Economy-And-The-MMO.md), 7.2.

### 7.3 Talk outside the game, and second accounts

Moved to [Game/Command-Economy-And-The-MMO.md](Game/Command-Economy-And-The-MMO.md), 7.3.

### 7.4 Persistence and population

Moved to [Game/Command-Economy-And-The-MMO.md](Game/Command-Economy-And-The-MMO.md), 7.4.

### 7.5 AI empires

Moved to [Game/Command-Economy-And-The-MMO.md](Game/Command-Economy-And-The-MMO.md), 7.5.

### 7.6 Winning

Moved to [Game/Command-Economy-And-The-MMO.md](Game/Command-Economy-And-The-MMO.md), 7.6.

### 7.7 Inactivity

Moved to [Game/Command-Economy-And-The-MMO.md](Game/Command-Economy-And-The-MMO.md), 7.7.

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

**Amended (D86, [Game/Stage-A.md](Game/Stage-A.md)).** A new run begins at an outpost. The Arden month-3 start of D31 stays as a test scenario, for G1's sweeps and as a reference for what an empire grows into.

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

**Amended (D87).** The tutorial and G1's play half are on hold while the overhaul is designed (2.2, [Game/Stage-A.md](Game/Stage-A.md)).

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
13. **First day: details.** What there is to do at the outpost itself, the first building times, and what counts as an opportunity. The first session's contract is settled, provisionally (D50). (2.2, 2.3) *Answered for Valen:* the start (D94), the first session step by step (D184, D262), the stream of opportunities (D120), and the first building times, provisional in `Game/Outpost-Modules.md` 3.1 and tuned on G0.
14. **Exploring and expanding.** What an empire gains from extending itself, and so what draws it outward. (6)
15. **Beyond one system.** Whether and how the universe grows later. (3.1)
16. **Launch windows.** Whether the changing distance between moons returns as a decision. (3.4)
17. **AI empires: details.** Temperaments, how an AI ruler plans at the third stage, and what a settler offers. (7.5)
18. **Layout or thrust.** How the delay is brought forward, chosen on the comparison of D38. The one measure so far is the rerun at the Pale of 5 December 2026 (`Playtests/Rules1-Checks.md`, *The rerun at the Pale*): neither layout nor thrust made the delay decisive at the desk, whose six-hour floor hid the one situation where the delay decides, an assault. The question was asked of Valen by a headless run: a governed colony at Tessaly Reach, with the light delay on and off, counting the requests answered differently (D272). **Answered for stage B (D285):** at Tessaly the delay changes no answer. It moves when a request is answered, by about five hours at the median, so layout and thrust stay as Valen has them. Real players' request rows at G1B can reopen it (`Playtests/Rules1-Checks.md`, *Question 18 at Tessaly Reach*). (3.2)
19. **Whether any attack still pays** once every protection and both drains are in. (6.2)
20. **Who hosts the universe, and for how many.** (7.4)
21. **Treaties.** Whether a treaty is one shared record between two empires of one neighbourhood. Proposed and not decided. (7.3)
22. **The overhaul.** What is still open in the outpost-first, visual 4X design: see section 4 of [Game/Stage-A.md](Game/Stage-A.md), [Game/Stage-B.md](Game/Stage-B.md) and [Game/Outpost-Modules.md](Game/Outpost-Modules.md).

## 12. Decision log

Moved to [DecisionLog.md](DecisionLog.md): one file per hundred rows, under `Log/`.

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
- **Operations panel** — what needs the player and by when, on every screen: cards grouped under Requires attention, Offers, Hint, Active, Upcoming and Log, with the next news last (D208, D290). It was the event rail (D92), and replaced the Ruler's Desk and its Briefing, which SA.9 retired (D117).
- **Desk** — retired with the Ruler's Desk (D117); see Operations panel.
- **Neighbourhood** — a cluster of bodies light-seconds apart, such as the moons of a giant planet, in which a group of players starts. Neighbourhoods lie light-minutes apart.
- **Region** — a group of settlements and forces under one governor.
- **Governor** — the local commander of a region, seated at one of its settlements. Applies the player's doctrine and development policy, and reports to the seat of command.
- **Siege** — an assault on a settlement. It lasts at least 24 hours before the settlement can fall.
- **Seat of command** — the one place where the player is: a settlement or a ship. Reports arrive there, orders leave from there, and every delay is measured from it.
- **One-way delay** — the time a message takes to arrive. Sending an order and seeing its result takes at least twice that.
