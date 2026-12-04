# Vector:Zero — Proposed Changes to `GameDesign.md`

Review of 4 December 2026, against `GameDesign.md` at commit `abe29a5`.

**Outcome, 4 December 2026.** The owner has since decided most of what is proposed here; `GameDesign.md` now carries it as D33 to D53, in its own words, and [OwnerDecisionBacklog.md](OwnerDecisionBacklog.md) lists which proposals were decided and which stay open. This file is kept as it was written.

**Everything in this file was a proposal when it was written. None of it was decided, and `GameDesign.md` had not been edited.** The design document keeps three states apart (decided, open, set aside) and says that "a proposal that is waiting for an answer is open". Every block of proposed text below is therefore written in the *open* state, so that it can be pasted in as it stands without claiming a decision the owner has not taken. Where a proposal would amend a decided item, the line "Would amend" names the decision; that decision stays in force until the owner changes it.

**How to read an entry.**

- **PC-nn** is the proposal's identifier. **Finding** points to the consolidated review ([ConsolidatedReview.md](ConsolidatedReview.md), section 4). **Decision** points to the entry in [OwnerDecisionBacklog.md](OwnerDecisionBacklog.md) that would settle it.
- *Current* quotes or summarises what the document says now.
- *Proposed text* is offered in the document's own register.
- Part A needs no design decision: it corrects arithmetic and stale references. Parts B to J each need one.

Proposals are in the order of the document's sections. The order in which the owner is asked to decide them is in the backlog.

---

## Part A — Corrections of fact

No decision of design is involved. Each was confirmed by two independent calculations.

| # | Where | Current | Correction |
|---|---|---|---|
| A-1 | 4.3 (D5), "Why" | "A ruler whose war is 5 light-hours from home … After 16 days of travel" | Five light-hours is 36.07 AU, which is 17.2 days at 1 g. "After 17 days of travel". (`MvpPlan.md` section 9 already says 17.) |
| A-2 | 4.1 (D3), second bullet | "At 1,000 AU light needs about 6 days and a 1 g ship about 3 months; the news is no longer far ahead of the fleet" | The news is still 15.6 times faster than the fleet. See PC-07 for replacement wording that says what is true: far out, the delay is long against the clocks that matter, not against the fleet. |
| A-3 | 7.1 (D11), "How it plays" | An outpost "5 light-hours out … help 12 days away" | Twelve days at 1 g is 17.6 AU. From a home five light-hours away help is 17 days away. Either "help 17 days away" or say that help comes from a nearer region. |
| A-4 | 5.1 (D7), "How it plays" | "At 07:00 the player reads: 'Raiders sighted 02:00. Your doctrine applied. Guard lost, freighters safe.'" | A fight cannot be simultaneous with the sighting; with the sensors in `MvpPlan.md` section 9 it follows by at least 34 minutes. The 07:00 report can say "Raiders sighted 02:00. Your doctrine applied."; the outcome arrives from 07:34. Used well, this is the design's own drama: the player reads the first line knowing the second is in flight. |
| A-5 | 7.2, first paragraph | "when the news is five hours old and an order needs five more, being awake changes nothing" | True of anything that resolves inside ten hours. Under D13's own clock it is false for a siege: an order that leaves at once arrives with fourteen hours of a 24-hour clock left. "…being awake changes nothing for a fight or a convoy. A siege, by D13, is still the player's to answer." |
| A-6 | 4.2, first paragraph | Links to `Mockups/MainScreenMockup.png` and describes it as carrying "a different working title" and "set in our Solar System" | That file was removed. The image in the tree is `Mockups/VECTOR_ZERO Command Console.webp`, titled Vector:Zero and set in an invented system. See PC-09. |
| A-7 | 7.3 (D16), second bullet | "A home sees only its near surroundings." | `MvpPlan.md` section 9 gives the Home array 10 AU for a hard burn, twice the distance to the next neighbourhood in D17's own example. One of the two has to change. See PC-21. |
| A-8 | 2.2, 5.1, 7.5 | A newcomer's first raid is on day 3 (2.2), day 1 (5.1) and in week 2 (7.5) | Choose one; PC-04 proposes that the first situation be a slow one, whenever it comes. |
| A-9 | 5.3 (D9) and `MvpPlan.md` 9 | Month 3 has thirty settlements in three regions (D9's example); the MVP's month 3 has seven | A factor of five in growth rate, from which all pacing follows. Until the rate is tuned, D9's example should say "an empire of three regions" without a count. |

For `MvpPlan.md`, which this review also did not edit, the corresponding corrections are listed in ConsolidatedReview F-13: the propellant divisor (910 reproduces all nine cells of the table across the whole ±15-minute band; 940 does not), the upper ends of the moon-hop ranges, "go dark doubles the time", the S2.5 zoom range, and the two wordings of the S1.3 test.

---

## Part B — Section 1: the game in a paragraph, and pillars

### PC-01 — Describe the game by what the player does

*Finding:* F-03, F-14. *Decision:* OD-03, OD-04. *Would amend:* nothing decided; section 1's opening paragraph is the owner's concept statement.

*Current.* "Vector:Zero is a 4X space MMO … The universe obeys real physics, so nothing travels faster than light, and that includes news and orders…"

*Why.* For the first six to eight weeks the speed of light changes almost no decision a player takes; what is true from the first session is that distance is time, that the empire acts on the ruler's standing word, and that everything read has an age. And for the foreseeable life of the project the game will be played by one person, or a few.

*Proposed text.*

> **Open — proposed by the review of 4 December 2026.** Vector:Zero is a 4X strategy game set in one persistent universe: a game of ruling at a distance. The player rules a space empire that begins as one small outpost. Everything in it takes real time to cross real distance: ships take hours or weeks, and news and orders take as long as light does. So the ruler acts ahead of events, through plans and standing orders, and reads afterwards what the empire did in their name. Every report has an age. The further the empire spreads, the older the ruler's knowledge of it becomes, and beyond a certain distance an order cannot arrive in time at all.
>
> The universe is shared and never reset, and it is built to be worth playing alone: one human among empires run by the game is the ordinary case, and neighbours make it better. The game is slow by design, and nothing in it should require a player to act in the middle of the night.

### PC-02 — Pillars, and what the game is not

*Finding:* F-03, CD-4. *Decision:* OD-04. *Would amend:* the "working practice" paragraph, which is open (open question 16). D8 is untouched: these are tests a proposal is held against, not laws.

*Why.* The two working goals say what cannot happen. Neither says what the player does or feels, and a dull game satisfies both. Separately, "an artificial rule in a game built on physics" has been used to set alternatives aside (5.3, 7.2, 2.2), while D11, D13, D16 and D28 are invented rules, and good ones.

*Proposed text.*

> **Open — proposed.** Five statements in place of two.
>
> 1. **Distance is time.** Every ship, report and order takes real time to cross real distance. Light is the fastest thing on the map, not the only thing.
> 2. **Intent before events.** The ruler acts through aims, plans and standing orders made in advance. Every outcome traces to a choice the player made or a risk they were shown.
> 3. **Every fact carries its age and its source.** The screen never claims the present.
> 4. **The game waits for you.** Being at the screen at the right hour buys nothing a standing order could not have bought. A few short visits a day is the best way to play, not the least one can get away with.
> 5. **Few rules, each doing several jobs.** A rule stays only if it can be explained in a sentence, creates a decision for the player, and is cheap for the server to work out for everyone. This is the test proposed for physics in 3.4, applied to every rule.
>
> What players say to each other is free (D15), so among allies the third statement is a promise about the screen and not about what a player can learn.
>
> **What the game is not.** Not a tactics game: no battle is steered. Not a simulator: physics is kept where it makes a decision. Not a contest of attendance. Not a game of elimination. Not a programming game. And not, today, a massively multiplayer game.
>
> **On invented rules.** "It is an artificial rule" is not by itself a reason to set an alternative aside. The home that endures, the 24-hour floor and the assigned start are invented, and they stay. The test is the fifth statement.

---

## Part C — Section 2: the player's experience

### PC-03 — 2.2: what the first session leaves behind

*Finding:* F-17. *Decision:* none blocking; fills open question 13. *Would amend:* nothing; D23 stands.

*Proposed text, to follow "How it plays".*

> **Open — proposed: the first session's contract.** By the end of the first session the player has three things in flight on three horizons (something due within hours, something due tomorrow, something due next week), has set one standing answer as a "night order", and has seen light that is hours old: a first offer or sighting from far away, stamped with when it was observed and when it was received. The outpost has a build queue, so that idle minutes are never lost production.
>
> **Open — proposed: the first situation is a slow one.** The first threat a newcomer meets gives at least a day of warning, so that every player decides it in person.
>
> **Open — proposed: next news.** At the end of a visit the game states the earliest time at which anything the player set in motion can report. The game says when it does not need the player.

### PC-04 — 2.3: opportunities are operations

*Finding:* F-01. *Decision:* OD-07.

> **Open — proposed.** An opportunity arrives as an operation already filled in (5.2), which the player may send, alter or ignore.

---

## Part D — Section 3: the universe

### PC-05 — 3.2: thrust and tier spacing are tuning values; forces fight where they are slow

*Finding:* F-03, F-09. *Decision:* OD-05, OD-06. *Would amend:* D2 is not changed; its figure is recorded as untested, which section 8 already says.

*Proposed text, after "Open: ship classes".*

> **Open — proposed: how much delay a day of flight buys.** Flight time and light time are tied: `T² = 4 × L × c ÷ a`. At 1 g a place one light-hour away is 7.7 days' flight and five light-hours is 17 days, so the first delay a player can feel is weeks from home. Whether that is right is a tuning question and has not been tested. The delay scale is a named tuning value; the layout of the system (3.3) is not fixed until the same play has been compared at more than one setting.
>
> **Open — proposed: forces fight only where they are slow.** A ship under continuous thrust is slow only near where it starts and where it stops. Forces meet at bodies and in the approaches to them, where "the approaches" are the first and last hours of a flight. A convoy is raided in its approaches. There is no interception in mid-flight and no attack without braking. A ship that does not brake passes through and may look; it cannot fight.

*Why.* The flight model cannot match velocity with a ship in flight, yet five catalogue answers assume it can; and the 24-hour floor silently assumes an attacker stops. One sentence says where an escort or a picket belongs, and a pursuit solver is not needed.

### PC-06 — 3.3 and 3.4: bound groups are rigid; one more thing left out

*Finding:* F-09. *Decision:* OD-05. *Would amend:* D28's "left out" list gains two lines. D1 ("everything in a star system orbits, so targets really do move") is narrowed, not reversed: motion between regions is kept.

*Proposed text for 3.4.*

> **Open — proposed, to add under "Left out":**
>
> - **Motion inside a bound group as something the player plans round.** A neighbourhood's bodies still move on the screen. A journey inside one takes a listed time and costs a listed amount, whatever the date. Between groups, bodies drift apart and together over months and years, journeys are computed for the day, and the screen says which way the figure is moving.
> - **Combat at speed.** See 3.2.
>
> **Open — proposed, to replace "Proposed, not decided: a test for adding physics later":** A physical rule is in the game only if it can be explained to a player in a sentence, creates a decision for the player, and is cheap for the server to work out for everyone. The test is applied to what is already in as well as to what might be added.

*Why.* Three moons on circular orbits cannot stay "400,000–900,000 km apart"; on plausible orbits a hop varies between 2.8 and 5.9 hours over two days, an "exposed" mark would flicker with the moons, and the planned solver failed to converge for some low-thrust hops. The motion buys a varying hop time that nobody chose. Whether launch windows should later return as a deliberate decision is left open by the review (ConsolidatedReview 6.9, item 7).

*Proposed addition to 3.3, "Open: what the system looks like".*

> **Open — proposed requirements for the layout.** A region is one gravitationally bound group. Every home has thin ice: enough propellant to run a home and a small guard at low burn. Rich deposits lie inside home settlements, which cannot be captured, and differ from home to home, so that each cohort is born holding what another lacks. The spacing of the tiers is set after the comparison in 3.2.

---

## Part E — Section 4: information

### PC-07 — 4.1: what each kind of fog really is

*Finding:* F-03, F-07, F-08. *Decision:* OD-10. *Would amend:* the wording of D3's two bullets; D27 gains detail it lists as open.

*Proposed replacement for the second bullet of D3.*

> - **Far out, the delay is long against the clocks that matter.** News always outruns a fleet: at 1,000 AU light needs about 6 days and a 1 g ship about 3 months. What changes with distance is what an order can still reach. Anything that resolves in less than the round trip (a fight, a raid on a convoy, the first hour of an assault) is answered by doctrine. A siege, which by D13 lasts a day or more, is still the ruler's to answer until the round trip itself exceeds the clock, at about twelve light-hours for an outpost.

*Proposed additions under D27.*

> **Open — proposed: the price of surprise.** A ship that coasts in dark must light its drive to stop, and the braking burn is seen. The faster it coasts, the longer it brakes: *warning × dark approach time = distance ÷ thrust*. Against a sensor that sees a coasting ship at distance R, the warning cannot be shorter than `√(2R ÷ g)`, about half an hour to two hours for the sensors of the first playable, and the attacker chooses the hour at which it begins. Larger sensors do not lengthen that warning; they lengthen the time an attacker must spend to earn it. The screen shows this trade to both sides.
>
> **Open — proposed: what a sighting tells.** A burning force shows how hard it burns and, within a band, how large it is, because what is seen is strength multiplied by thrust. A coasting force shows neither. A decoy therefore costs its author real strength.
>
> **Open — proposed: four states of a track.** *Held*: burning in view; once it turns round at the midpoint, its destination and hour of arrival are fixed. *On rails*: gone dark inside sensor cover that would have seen it burn; it is on its line, within a narrow corridor. *Bounded*: dark where only a hard burn would have been seen. *Lost*: outside cover; the screen says "lost since" and draws nothing. In every state the first thing shown is a time: the earliest it can arrive at one of the player's own places.

### PC-08 — 4.1 and 7.1: a response budget in place of "exposed"

*Finding:* F-07. *Decision:* OD-10. *Would amend:* the first of D11's two fairness rules keeps its principle and changes its measure; the glossary entry "Exposed".

*Current.* "Each settlement displays its warning time and how long help needs to arrive. When help is slower than the warning, the settlement is marked exposed."

*Proposed text.*

> **Open — proposed.** Each settlement displays three figures: the shortest warning a dark approach could give, its siege clock, and how long help needs to arrive, counting the time for the report to reach the seat and the order to return. They are reduced to one line: "holds without you", "needs you within 11 hours", or "cannot be relieved: help 17 days". The line is shown twice, for an attacker who is seen coming and for one who is not.

### PC-09 — 4.2: the screen

*Finding:* F-12, F-21. *Decision:* OD-17. *Would amend:* nothing decided; 4.2 is open.

*Proposed replacement for the first paragraph and the list of what the mockup shows.*

> **Open.** The owner supplied a mockup of the main screen as visual direction: [Mockups/VECTOR_ZERO Command Console.webp](Mockups/VECTOR_ZERO%20Command%20Console.webp). It replaced an earlier image. **It is direction for the look, not a specification, and not the acceptance target of any build.** Where it differs from this document or from `MvpPlan.md`, they are right. Known differences: it shows one resource bar with no region and no age (against D21); it names a contact "hostile" (against D27); it shows probabilities, a confidence range and a risk percentage that no rule computes; it shows a tab for contingencies that nothing here defines; its figures for the order's execution and earliest confirmation do not follow from its own inputs.
>
> What the screen has to do, in order: say what the player has set in motion and when its next word is due; say what still needs a decision and by when the order must leave; say what doctrine has already handled; and state, for anything far away, both clocks: when it happened there and when it was read here.

*Proposed additions to "Points raised in review".*

> 7. **The far frontier is still not drawn.** Points 2, 3 and half of point 5 were answered by the second mockup; points 1, 4 and 6 were not, and the count of numbers on screen rose from 43 to 81. A report that is hours old, an answer already given by doctrine and news still in flight are the game's own situation, and no picture of it exists.
> 8. **No number the rules do not compute.** A percentage on screen is read as real odds.
> 9. **Narrow first.** A desk layout does not collapse into a sequence; the narrow layout is a different design and is drawn first. Three size classes, a minimum text size beside the minimum touch target, and no text entry anywhere.
> 10. **Lists before the map.** At a framing that shows a far region, the home neighbourhood is a twentieth of a millimetre wide. What a ruler needs from a strategic view is the delay and the flight time to each region; a ladder of regions by light-time shows that with no camera.

### PC-10 — 4.3: succession takes at least the light-time

*Finding:* F-24. *Decision:* OD-16. *Would amend:* D6 gains the detail it lists as open; its decision (succession, not elimination) stands.

*Why.* If command passes at once, the player's point of view jumps to the successor faster than light, carrying what the player saw. D5 set exactly that aside "for good". A ruler who wanted to be home need only scuttle the court ship.

*Proposed text, to replace the first item under "Open".*

> **Open — proposed.** When the seat is lost, command resumes at the named successor after the time light takes to travel from the place of loss to the successor. Until then the empire runs on its standing orders. The successor then holds everything that had reached it, including what the lost seat had reported home. Giving up the seat deliberately follows the same rule.

---

## Part F — Section 5: command

### PC-11 — 5.1: doctrine as a function, and relief as a standing answer

*Finding:* F-04, F-06, F-20. *Decision:* OD-09. *Would amend:* D7 is kept; its open list (scope, thresholds, missions) is partly filled.

*Proposed text, after "Open".*

> **Open — proposed: a standing answer may be a function, not a constant.** A single fixed answer per region is read by one probing ship, and the delay tells the prober how long it cannot change. So:
>
> - The condition is written into the response, and the governor's default is the best reply: hold unless doubled; go out only at an advantage; a picket that breaks off; scuttle only in a clock's last hours.
> - Each region carries one number, the odds its forces will accept (evens, one and a half, two to one, never), and the fighting answers read it. A force on an operation (5.2) may carry its own.
> - A standing answer may depend only on what the local commander itself observes.
> - Answers that keep the guard in look alike from outside.
>
> **Open — proposed: relief is a standing answer.** A region's reserve goes to a settlement of its own region that is threatened. It is offered in two forms with opposite risks. *Relieve at once* leaves on the sighting, arrives first and fights dug in; a feint can draw it off. *Relieve when the clock starts* cannot be baited; it fights without the advantage of being dug in.
>
> **Open — proposed: an order carries its premise.** An order that arrives after the situation it answered is over lapses, and reports that it did. A siege clock restarts when the besieger leaves.
>
> **Open — proposed: a report of applied doctrine says what the other answers would have done,** using only what the report itself observed.

*Proposed addition to "What it costs".*

> The first catalogue has been checked against its own fight rules, and about six of its fifteen responses are live choices. The catalogue is repaired on paper before it is coded, and each response has to be the best answer in a state the designer can name.

### PC-12 — 5.2: direct orders become operations

*Finding:* F-01. *Decision:* OD-07. *Would amend:* nothing; 5.2 currently reads "Open."

*Proposed text for 5.2.*

> **Open — proposed: the operation.** Whatever the ruler sets in motion is an operation: one order, sent once, that the commander can carry through without hearing from the seat again. It has:
>
> - **an aim**, from a short fixed list: reinforce, strike, scout, found, escort, move the seat;
> - **a force and a thrust**, which together set when it arrives, what it burns and from how far it is seen (D22, D27);
> - **one end condition**: stay; return by a date; return after its first engagement. End conditions answer to engagements, not to sightings;
> - **dated expectations**, worked out by the game and not written by the player: when it leaves, turns round, arrives and acts, and when word of each is due at the seat.
>
> The screen marks each expected report and fills the mark when the report arrives. A mark that passes its time unfilled raises "overdue: no word since Tuesday 14:00". Silence is information.
>
> Before it is sent, an operation shows what it costs: the propellant, and what the force's absence leaves without relief until it returns.
>
> Every field is a choice from a list. There is no branching and one end condition; this is not the free scripting set aside under D7.
>
> **Open — proposed: the far ruler's main verb.** Inside about ten light-hours a siege is still decided by an order from the seat or by nothing (4.1). Because that order's loop is hours long, it has to carry its own conduct and its own end. Operations are how the far frontier is commanded; doctrine is how it survives the first hour.

### PC-13 — 5.3: a rule of scale, and what breaks through a summary

*Finding:* F-22, F-06. *Decision:* none blocking. *Would amend:* D9's requirement is kept and made checkable.

> **Open — proposed: a rule of scale.** A step of growth that automates a decision adds one at the next scale up. One outpost: orders. A region: doctrine and operations. Several regions: where the propellant sits, where the seat is, and campaigns, which are operations that share a budget. Allies: joint operations.
>
> **Open — proposed: what a summary never delays.** Anything with a clock is reported at once, whatever the distance: an assault, a supply reserve crossing its threshold, the loss of a force.
>
> **Open — proposed: a governor's request arrives as a drafted operation.**
>
> **Open — proposed: one autopilot.** The governor's development policy, the empire of an absent player (7.7) and an AI settler (7.5) are one piece of machinery. A governor "at least as effective as managing by hand" is then tested once.

---

## Part G — Section 6: the four Xs

### PC-14 — 6.1: two drains

*Finding:* F-15, F-08. *Decision:* OD-13. *Would amend:* D21 and D22 are kept; open question 11 is partly filled.

*Proposed text, after "Open".*

> **Open — proposed: two goods, one trophy cargo, no money.** Materials come from rock and are spent on settlements, strength and sensors. Propellant comes from ice and is spent on industry, on the upkeep of forces and on flight. A third thing, found only far out, is not a stock: it is a named consignment that, delivered by a real convoy, counts towards honours (7.6).
>
> **Open — proposed: every point of strength burns propellant every day,** at one rate, in dock or under way, drawn from the pool of the region it is in. A force away from its own pools lives on what it carried or is sent.
>
> **Open — proposed: a store has a limit and a reserve.** A settlement's store holds at most two weeks of what its region makes. One week of it is a reserve that cannot be plundered (7.1). A region spends or ships what lies above its limit by standing policy.
>
> **Open — proposed: nothing changes hands except by convoy,** a trader's goods included, and a convoy pays for its flight. Captured cargo is kept.
>
> **Open — proposed: a journey is charged on the whole force and is never free.** A hop inside a neighbourhood has a listed cost.
>
> **Set aside — proposed: a cost on distance from the seat.** Output that falls with a region's delay to the seat was proposed and withdrawn in review. It taxes expansion, turns the seat into an accounting variable, and falls on the lone ruler while a federation escapes it.

*Why.* Left alone for fourteen days the first scenario gains 74% in materials and 48% in propellant. Nothing in the rules recurs or grows with size, in a universe that never resets.

### PC-15 — a new 6.2: fighting

*Finding:* F-05, F-19. *Decision:* OD-08, OD-10. *Would amend:* D13's coverage; D12's wording.

> **Open — proposed: what a siege takes.** Raiders sack: they empty what lies above the reserve and stop output for about a week, and they leave. Only an empire captures. A captured settlement keeps its site and about half of what was built. A completed siege also takes the garrison that did not break out. Sites differ in worth, so a bare site is still worth taking.
>
> **Open — proposed: the guard inside the walls.** A guard that would hold the field still prevents the siege. A guard that would not is taken inside instead of being destroyed. It is lost with the settlement or, at a home, when the home is plundered. Before that it may sally, without the advantage of being dug in, or leave.
>
> **Open — proposed: one lever on a siege's length.** The clock of D14 is the only one. No second rule lengthens it.
>
> **Open — proposed: a siege that nothing can reach is one decision,** not a countdown read at every visit.

---

## Part H — Section 7: the MMO

### PC-16 — 7.1: D12 with a unit

*Finding:* F-05. *Decision:* OD-10. *Would amend:* D12's wording. Its intent stands.

*Current.* "Yardstick: one bad night costs at most about a week of progress."

*Proposed text.*

> **Open — proposed restatement of D12.** One attack that could not be answered costs at most about a week of the output of the region it struck, forces included. The rules that hold it true are structural: a guard is taken inside and not destroyed (6.2); a store's reserve cannot be plundered (6.1). A second yardstick, whose figure is to be set, covers absence: "two weeks away costs at most about N weeks".

### PC-17 — 7.2: the night

*Finding:* F-05, F-06. *Decision:* OD-08, OD-09.

*Proposed addition to D13's "What it costs".*

> As decided, the clock protects walls and not forces: a fleet at double strength arriving in the night destroys a standing guard and starts every clock in the region. See 6.2 and 5.1 for the two proposals that close this.

### PC-18 — 7.3: second accounts, allies and treaties

*Finding:* F-26, F-16. *Decision:* OD-14. *Would amend:* D16's two bullets.

> **Open — proposed restatement of D16's design defences.** A newcomer does not choose where they start, but people who register together will start together, and that is welcome. What makes a second account weak is that nothing changes hands except by convoy (6.1), that capture loses half of what was built (6.2), that every point of strength pays its upkeep whoever owns it, and that honours grant nothing (7.6).
>
> **Open — proposed: a treaty is one shared record,** between two empires of one neighbourhood, by which each side's reserve may relieve the other's settlements there. An attack in sight overrides it.

### PC-19 — 7.4: the design centre, placement, and the first universe

*Finding:* F-14, F-16, F-28. *Decision:* OD-03, OD-14. *Would amend:* D17's "How it plays"; D18's reading. Neither decision is reversed.

> **Open — proposed: who the game is designed for.** One to fifty humans in one to three neighbourhoods, alone first. Five hundred is a stretch; five thousand is out of scope. One human among empires run by the game is the ordinary state of every neighbourhood, not only the first.
>
> **Open — proposed: where a newcomer starts.** One neighbourhood is open at a time and takes every newcomer. An account that reaches no milestone lapses after two weeks away. A neighbourhood holds four to six empires run by the game, not one for every empty place.
>
> **Open — proposed: the world grows on the clock as well as the count.** Each age opens the next neighbourhood whether or not humans arrived.
>
> **Open — proposed: the first public universe is a test universe,** as "During development" already allows. It says so, states its minimum life, and carries its chronicle forward.

### PC-20 — 7.5: what an AI empire is

*Finding:* F-23. *Decision:* OD-15. *Would amend:* D19's staging. "Same rules, always labelled, never cheats" stand.

> **Open — proposed: built in three stages, not two.** First, raiders with bases a player can find and strike, and traders that cannot be conquered. They enter through the sensor model from outside cover and launch operations (5.2) by a seeded rule, one at a time, from what their own region can see. Second, settlers that run on the autopilot of 5.3: they grow, defend and offer fixed services. Third, and not before the first two have been played for a month: rulers that plan war.

### PC-21 — 7.3 and 4.1: how far a home sees

*Finding:* F-16 (A-7 above). *Decision:* OD-14.

> **Open — proposed.** Either the largest sensor's reach is held under the distance between neighbourhoods, or the design says plainly that an established empire watches a new neighbourhood, forty minutes late.

### PC-22 — 7.6 and 7.7: honours and absence

*Finding:* F-27, F-18. *Decision:* OD-18.

> **Open — proposed for 7.6.** Honours measure what was done within the age, not what is held. They are awarded per neighbourhood as well as per universe, grant nothing, and record named operations.
>
> **Open — proposed for 7.7.** An absent empire runs on the autopilot of 5.3 and its standing relief. Dormancy is never shown to others. News coarsens with age as it does with distance: a player back from a fortnight reads a page, not a backlog.

---

## Part I — Sections 8, 9 and 10

### PC-23 — 8: tuning values to add

| Value | Setting | Status |
|---|---|---|
| Delay scale (light-time per unit of distance, against the real value) | 1 | Proposed as a named tuning value; to be compared at more than one setting before the layout is fixed |
| Greatest warship thrust | 1 g | Unchanged; "not yet tested" already recorded |
| The odds a force will accept | evens, 1.5, 2, never | Proposed |
| A store's limit and reserve | two weeks and one week of the region's output | Proposed |
| Upkeep per point of strength per day | to be set by model | Proposed |
| Humans the design is centred on | 1 to 50 | Proposed |

### PC-24 — 9: risks to add, and the route

*Finding:* F-02, MM-12. *Decision:* OD-01, OD-02. *Would amend:* D30 and D32 in route, not in destination.

> **Open — proposed additions to the risk list.**
>
> 8. **The loop may be an inbox.** Test: the share of actions a player starts unprompted; under one in five is an inbox.
> 9. **The delay may decide nothing where players are.** Test: the same play with the delay switched off; count the decisions that differ.
> 10. **Presence may still pay.** Test: the same night for a four-visit player, a half-hourly player and a bot; compare what was lost.
> 11. **A universe that is never wiped may not be tunable.** Test: a headless two-year run, a veteran against a newcomer, with and without the drains.
> 12. **One human among empires run by the game may run out of world.** Test: a solo month.
>
> **Open — proposed: the route to the first playable.** Paper first: the sitting written for D29, played twice. Then the simulation, played from a console. Then four list screens. Then the map. The destination of D30 is unchanged.

### PC-25 — 10: consequences for the code

> **Candidates, to add.**
>
> - **From D5, D7 and D19:** there are three tiers of knowledge, not two: the truth; what a place knows (a settlement, a region, a force); what the seat knows. A commander, a doctrine rule, a raider and an AI read the view of their own place and never the truth. Views are indexed by seat.
> - **From D27:** a track is a record that changes when a contact appears, disappears or changes its burn, not a stream of sightings.
> - **From 3.4:** flight inside a bound group is computed in the group's frame.

---

## Part J — Section 11 and the glossary

**Open questions to add.**

> 18. **The delay scale and the spacing of the tiers.** Layout or thrust, after the comparison. (3.2)
> 19. **Listed hop times or launch windows.** (3.4)
> 20. **Whether any attack still pays** once the protections and the drains are both in. (6.1, 6.2)
> 21. **The shape of upkeep.** (6.1)
> 22. **Who hosts, and for how many.** (7.4)

**Glossary entries to add or change.**

> - **Operation** — one order that a commander can carry through without hearing from the seat again: an aim, a force and a thrust, one end condition, and dated expectations.
> - **Accepted odds** — the worst ratio of strength at which a region's or an operation's forces will fight.
> - **The approaches** — the first and last hours of a flight, where a ship is slow and can be fought.
> - **Response budget** — replaces *Exposed*: the shortest possible warning, the siege clock and the time help needs, reduced to whether a settlement holds without the player.
> - **Reserve** — the part of a store that cannot be plundered.
