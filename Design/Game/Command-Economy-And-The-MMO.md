# Vector:Zero: Command, the four Xs and the MMO

**Status.** Sections 5, 6 and 7 of [GameDesign.md](../GameDesign.md), moved here whole on 14 December 2026 and kept under their numbers, so that `GameDesign.md` 5.3 and 5.3 here name the same text. Where this text cites a section that stayed in `GameDesign.md`, it says so. The decision log is in `DecisionLog.md`.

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

**Why.** Being at the screen at the right hour must buy nothing a standing order could not have bought (`GameDesign.md` section 1). Near home, where delays are seconds, a player who happened to be present could send relief, fit the answer to the odds and correct an order; an absent player could do none of the three, and D9's own requirement, a governor as effective as managing by hand, failed for war.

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
- **A lost track is not inbound.** A contact outside all cover no longer counts as coming, however close its last report put it. Nor does one that no sensor has seen for 42 days, the longest flight a raid makes dark: whatever it was flying to, it has landed there by then (D444).

**What it costs, accepted (2026-12-05).** A guard that would refuse a contact outside its works is now shadowed and refuses it at home as well, where before it stood to and fought, so some targets are cheaper to take (D43, 6.2). And a raider that nobody shadowed, because the guard fought it, goes home unidentified, and its track on rails can keep a settlement standing to for days (open question 9).

**Later, not decided: a cell that splits, and postures.** Any answer could be split once along the one thing its situation turns on; or one stance could fill a whole row, with single answers overridden. Both are answers to scope when regions multiply. Postures have a known price: one probe then reads the whole row.

**Decided (D56). Relief is offered as two answers.** *Relieve at once* leaves on the sighting: it arrives first and fights dug in, and a feint can draw it off. *Relieve when the clock starts* cannot be baited, and it fights without the advantage of being dug in. The governor's default is the second. Confirmed by the owner on the scripted nights' measure of 14 December 2026: neither answer is best on every night, so the choice is real (`Playtests/Rules1-Checks.md`, "Relief on the scripted nights").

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

**Why.** Without it the game speaks first and the player only replies: every situation in the catalogue is something done to the player, and the larger the empire, the more of the play is answering. With it the player speaks first, waiting is a forecast under test, and a quiet visit has something to check. It is also the vocabulary an opponent run by the game needs in order to start anything (7.5), and the far ruler's main verb: inside about ten light-hours a siege is still decided by an order from the seat or by nothing (`GameDesign.md` 4.1), and an order whose loop is hours long has to carry its own end.

**What it costs.** More fields on the order composer, and a composer that must still fit a visit of 5–10 minutes (about 15 since D376). Opportunities (`GameDesign.md` 2.3) and governors' requests (5.3) therefore arrive as operations already filled in.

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

**How it plays.** A morning in month 3, with an empire of three regions. The Operations panel opens on two operations in motion and when their next word is due. The home region shows three live situations the player decides. A region 20 light-minutes away shows one situation an order can still reach, offered with responses; doctrine handled the rest. A region 5 light-hours away sends one summary ("yesterday: two raids handled, one mine sacked, output 92%") and one request from its governor for reinforcements, which arrives as an operation already drafted. That is about six items, the same as in week 2.

**Decided (D51). Growth changes what the ruler decides, not how much.**

- **A rule of scale.** A step of growth that automates a decision adds one at the next scale up. One outpost: orders. A region: doctrine and operations. Several regions: where the propellant sits, where the seat is, and campaigns. Allies: joint operations.
- **Anything with a clock is reported at once,** whatever the distance: an assault, a supply reserve crossing its threshold, the loss of a force. A summary never delays it.
- **A governor's request arrives as a drafted operation,** to send, alter or refuse.
- **One autopilot.** The governor's development policy, the empire of an absent player (7.7) and a settler empire run by the game (7.5) are one piece of machinery.

**Why.** Without the rule of scale an empire six times the size is the same handful of decisions about a smaller share of it, and the ruler's part only shrinks. Without the second point a 24-hour outpost in a region that reports once a day can fall before the first word arrives.

**Set aside: a hard cap on attention**, such as a fixed number of orders a day. It is an artificial rule in a game built on physics, and players resent being told they may not act.

**Set aside: no structure**, leaving the delay alone to discourage distant management. The best way to play would become queueing dozens of delayed orders a day, and when the tedious way is the best way, players do it and hate it.

**Open.** How regions are formed and changed (a region is one bound group, D37; whether it may span more is open); at what distance reports turn into summaries, and what a summary holds beyond the stores, which every region sends daily (D60); and whether a governor's settlement serves as the successor seat (`GameDesign.md` 4.3). Answered for Valen: what a development policy contains (D110, below) and what a governor may ask of the player (D114, below).

**Amended (D110, [Stage-A.md](Stage-A.md)).** For the overhaul, a governor's plan is a dial of grow or arm, a supply rule that alone says what leaves the colony, and one named project the governor works towards.

**At Valen (D114, D145, D152; `Stage-B.md` 2.12).** What the player hears depends on governance, not distance: a governed colony reports as a far region does, whatever its distance, with the daily summary and anything that has a clock at once (D145). A governor may ask for reinforcements, goods, a change of project, or leave to found inside its own group, each as a drafted operation; its temperament shapes how readily (D114). The home group is not governed: its settlements stay hand-run after the charter (D152).

## 6. The four Xs under delay

Exploring and expanding are still to cover, and with them the reason to extend at all: what an empire gains from what it risks (7.1). Fighting has its first decisions in 6.2.

### 6.1 Resources

**Decided (D21). One pool per region, real convoys between regions.** The settlements of a region are light-seconds apart, so they share one stock, and hauling inside the region is automatic. Between regions, goods travel in real freighters that take days, show on the map and can be raided.

**Why.** The logistics that matter stay physical, and the bookkeeping stays at the level the player already rules at (D9). It also settles what the mockup's resource bar shows (`GameDesign.md` 4.2): the pool of the region in view.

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

**Proposed with D22, not separately decided.** A ship that burns briefly and then coasts would be the cheapest and the darkest way to travel (`GameDesign.md` 4.1).

**Open.** The rate of upkeep and the limits, which are to come out of a model and not out of a head; what a hostile fleet does to a region's flow; how convoys are set up without becoming a chore; the propellant cost curve; and what draws an empire outward.

### 6.2 Fighting

Where forces can meet is decided in `GameDesign.md` 3.2 (D37); what a siege's clock is, in 7.2 (D13).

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

**Decided (D42). The response budget; the yardstick with a unit; and what plunder takes.**

- **The response budget.** Each settlement displays three figures: the shortest warning a dark approach could give (D52), its siege clock (D14), and how long help needs to arrive, counting the time for the report to reach the seat and the order to return. They are reduced to one line: "holds without you", "needs you within 11 hours", or "cannot be relieved: help 17 days". The line is shown for an attacker who is seen coming and for one who is not.
- **The yardstick.** One attack that could not be answered costs at most about a week of the output of the region it struck, forces included. It is still a tuning target and not a rule of the game, and it is held by structure where it can be.
- **Plunder.** A completed siege takes half of what the store holds above its reserve (6.1), as cargo (6.2).
- **A second yardstick, for absence,** whose figure is to be set: two weeks away costs at most about so many weeks.

**Why.** The first measure compared help with the warning that an attacker burning in at 1 g would give. A patient attacker gives about an hour, not days (D52), and a settlement is saved or lost by help against the warning *and* the clock. The display that carries the first fairness rule would have been wrong on the first day. And "a week of progress" had no unit, so the yardstick could be neither met nor missed; with a store that is capped and a reserve that cannot be taken, a completed siege cannot take more than about half a week of a region's output from its stores.

**What it costs.** Nearly every holding far from help will read "cannot be relieved". That is honest, and it is a reason to give extending a reward (6), not to hide the figure.

**Forces.** A squadron lost in one night is worth more than a week of its region's output. The guard behind the shield (D54, 7.2) is what brings forces under the yardstick: a guard that would lose is not destroyed in the night, and its owner decides its fate in the morning.

**Set aside: everything can be lost.** It gives the highest stakes, but the strong eat the weak and casual players leave after their first bad night.

**Set aside: nothing permanent.** Nobody would quit over a loss, but "outposts can be destroyed" would leave the concept and the fourth X with it.

**Open.** What "home" is exactly and whether it can move, and how it relates to the seat of command (`GameDesign.md` 4.3), which travels; whether a repeated plunder of the same settlement needs a longer clock; the figure of the yardstick for absence; and how far an attacker can stay unidentified (inside sensor cover, hardly: D52).

### 7.2 The night

The goal is that a player never has to act urgently at night (`GameDesign.md` 1). Far from the seat the delay achieves part of it unaided: when the news is five hours old and an order needs five more, being awake changes nothing for a fight or a convoy. A siege is still the player's to answer there, because by D13 it outlasts the round trip. Near home the delay achieves nothing, because a neighbour 400,000 km away arrives in 3.5 hours (`GameDesign.md` 3.2).

**Decided (D13). Slow sieges.** No settlement can fall in less than 24 hours of assault, and larger ones take days. Ships and convoys can still be lost quickly, and doctrine decides their fate.

**Why.** Every assault lasts a full day, so it always includes the defender's waking hours, whatever their time zone. It is an invented rule that is easy to believe, because a dug-in settlement is hard to take. And a siege that lasts pulls allies and relief fleets into the fight.

**What it costs.** There are no lightning strikes on settlements, and an attacker has to hold position for a day or more, exposed to relief forces. Relief at 1 g covers 0.12 AU inside a 24-hour clock and 1.1 AU inside 72 hours, so an outpost can be relieved only from its own neighbourhood; that keeps power local, and it means that for most of the map the waking hours hold no way to save a settlement. And the clock protects walls, not forces: a fleet at double strength arriving in the night would destroy a standing guard and start every clock in the region; D54, below, answers that.

**How it plays.** The player goes to sleep at 23:00. At 02:00 a neighbour lights their drives, and the player's sensors see it at once. At 05:30 the fleet arrives; doctrine holds the guard and docks the freighters, and the siege clock starts. At 07:00 the player wakes to "Outpost under assault since 05:30. It cannot fall before 05:30 tomorrow." The home squadron is 3.5 hours away, so relief can arrive before noon. For the outpost, the night cost nothing that being awake would have prevented.

**Decided (D14). Starting values.** 24 hours for the smallest outpost; several days for a developed settlement. Both are provisional until a prototype has tested them.

**Decided (D62). A second raid joins the siege that is running.** A second raid that reaches a settlement inside the siege clock of a raid it already holds against joins that siege, and one sack serves both. G1's thousand fortnights confirmed it as intended (`Playtests/Rules1-Checks.md`).

**Decided (D54). The guard behind the shield.** A guard that would hold the field still prevents the siege. A guard that would not is taken inside instead of being destroyed. It is lost with the settlement or, at a home, when the home is plundered. Before that it may sally, without the advantage of being dug in, or leave.

**Why.** Awake at the moment a neighbour's drives light, a player could move a guard out of the way for almost nothing; asleep, a guard that stood against double its strength was gone by morning, and it is worth more than the week of D42. This is D13's own argument taken one step further: it does not make the guard safe, it moves the guard's fate into the defender's waking hours. And of the two candidates it is the kinder to the attacker: a guard that withdraws escapes whole, while a guard inside is part of the prize unless its owner acts.

**What it costs.** One more rule on the defender's side, in a design where the rules already favour the defender, and defenders may sit in port. Hence the limits of 6.2: one lever on a siege's length, and no further protection outside the home.

**How it plays.** The player goes to sleep at 23:00. At 23:10 a neighbour lights the drives of a fleet twice the size of the home squadron. At 02:40 it arrives; the squadron is taken inside, and the siege clock starts. At 07:00 the player reads: "Home squadron behind the shield since 02:40. Outpost cannot fall before 02:40 tomorrow." The morning holds three choices: sally and fight outside the shield, slip the squadron away to fight another day, or wait for an ally. Nothing was lost in the night; what is lost by tomorrow is the player's doing.

**Provisional** on the scripted nights of MvpPlan S4.11, which run under this rule and under the alternative, kept behind one tuning value (`Tests/GameLogicTests/NightTests.cpp`; D271). If, on any night of the set, what is lost for good over the day after the raider arrives differs by more than a tenth of a week's output between a ruler who visits four times a day and one who never leaves, the decision is reopened.

**Set aside: withdraw.** A guard that would not hold the field leaves whole for the region's nearest other settlement. It needs no new rule, but every clock then starts unopposed, the fleet is never at stake, and a lone settlement's guard has nowhere to go.

Held in reserve: slow battles, in which every engagement lasts half a day or a day. It is one rule for forces everywhere, and it adds clocks to watch.

**Proposed, not decided: quiet hours.** The game holds its alerts until the player's morning.

**Set aside: chosen windows**, in which a defender sets the hours when their settlements can be finished off. It is the strongest protection, but it is an artificial rule in a game built on physics, and attackers resent fighting on the defender's clock.

**Set aside: no extra rule.** Doctrine and bounded loss alone would leave the night raid as the best raid, and players would set alarms.

**At Valen's bases (D135, D136, D443, D163, D167, D172; `Stage-A.md` 2.11).** These hold for the overhaul's bases, and not for Arden's settlements above. A base's Defences defend it with their dug-in points even when no ship stands there; with no guard the walls are the defender, and with a guard the two add up (D135). Each dug-in point the walls lose takes a level of Defences with it, rebuilt at its normal cost and time, and with a guard and the walls together the losses fall on the ships first (D136); the walls fight on when the last ship is lost (D443). A raid is one story: its inbound card gives way to the siege's, and the raid is over only when the siege ends, beaten off, sacked or paid off (D163). After a sack the raiders leave with their plunder, and the siege ends with it: one sack (D167). A home's siege clock is 7 days, and is tuned from G0's logs (D172).

**Open.** What happens during a siege and what each side can do; how its length grows with the size of the settlement; and quiet hours. After how long a home is plundered is answered for Valen's bases, above (D167, D172). A siege clock restarts when the besieger leaves or is driven off (D41).

### 7.3 Talk outside the game, and second accounts

Two allies in a voice chat are a faster-than-light radio, and a second account placed beside a rival is a free spy post. Neither can be prevented, so the design takes a position on both.

**Decided (D15). Words are instant; deeds obey light.** Players talk freely, in the game and outside it. The server guarantees that everything in the world still travels at light speed: orders, reports from a player's own forces, doctrine changes, treaties and trades.

**Why.** It is an honest rule that can actually be enforced. And it makes a local ally the natural cure for lag, which gives the MMO its social heart: a large empire needs friends who live where it cannot reach in time.

**What it trades away.** This trades against the first test of `GameDesign.md` section 1 as it was first written: between humans, news is instant. Only forces stay bound, and the test is worded to say so (`GameDesign.md` 1). For allied players the delay therefore binds command and not knowledge: a group that shares a channel sees a live picture where a lone ruler sees an old one, and an alliance of compact empires never needs a governor. That is accepted, and nothing that is meant to be fair is built on the age of information.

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

**Later, not decided: great works.** For example, the first alliance to launch a colony ship to a second sun opens that sun for everyone, so that winning grows the universe (`GameDesign.md` 3.1).

**Decided (D349). In the story, an age is the time between ships from Earth.** The ship that ends an age brings the roll where its honours are read, and the next company. See `Game/Story-Arc.md`, section 6.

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
