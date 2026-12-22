# ADR-010 — The conflict engine

Status: accepted, 4 December 2026. Written with stage 4 of the MVP plan (S4.1 to S4.3).

## Context

Section 13 of the MVP plan gives the rules of a fight, a siege and a sack. Section 12 gives the settlements, their shares of their regions' stores, and the shortest warning of each sensor. S4.1 to S4.3 make these the truth of the world, under the rules the engine already keeps:
- state changes only inside events (ADR-005);
- everything it holds is saved (ADR-006);
- nothing reaches a place sooner than light could carry it (ADR-009).

The doctrine that chooses responses (S4.4) and the operations that move forces on the ruler's word (S4.6) build on this. They are not part of it.

## Decision

### Settlements and shares

**A settlement** is truth in `World`. It holds:
- its body, its empire and its region;
- its kind: outpost, developed or home, which sets its clock;
- its shares of the region's stores;
- the time its output is stopped until;
- the start of its siege clock.

**A pool's rate** is its base rate plus every share that is flowing. A share that makes something stops while its settlement's output is stopped. A share that uses something never stops: the owner's answer of 4 December 2026.
- The Universe works the rate out again when a settlement is added, when a sack stops output, when output resumes, and when the base rate changes.
- The rate is rebased only when it actually changes.
- Section 12's net rates are now the sums of the shares. The Ruler's Desk gives every pool a base of zero.

### Arrivals, sides and hostility

**A force arrives by an event.** Any force given a flight schedules event kind 7 at its arrival:
- a force added in flight;
- a force that withdraws, falls back or goes home;
- a force `Dispatch` sends.

The event's value is the arrival time. A flight replaced before it began does not arrive.

**Docked is a matter of time.** A force is docked at its start until it departs, and at its end from the moment it arrives. In between it is in flight. Nothing is fought in flight (D37). A force with no strength left is docked nowhere and takes no further part.

**Hostility is a list of pairs.** The Ruler's Desk declares the player and the raiders hostile. The scale loads of S3.8 declare nothing, so their forces still only look at one another.

**When a force arrives**, everything docked at that body is grouped into sides, one side per empire. Forces taken behind the shield are not counted. The arriving force's side then meets each hostile side in turn, by section 13:
- **The side there first** holds the field on a tie. A side is there from when its first force came.
- **Dug in.** A guard at its own settlement that was there first is dug in. Relief that arrives after the attacker is not, as responses 3 of section 13 already say.
- **The newcomer decides first.** It counts the enemy as its band shows, never under 1 a force, plus the dug-in point. If the odds are worse than it accepts, it withdraws whole.
- **Then the incumbent decides.** If it refuses and it is not dug in, it withdraws. If it refuses and it is dug in, the guard rule applies:
  - behind the shield (`GuardRule::InsideTheWalls`; D54's phrase since D198): it is taken inside;
  - withdraw: it leaves for the region's nearest other settlement.
- **If both accept, they fight.** The die is thrown from the run's generator for every fight, decisive or not, so the generator's stream does not depend on the result. Losses fall on a side's forces in the order of their ids. The side that does not hold falls back.

**Withdrawing** means going home, for a force that has a home. Otherwise it means going to the nearest other settlement of its empire, at 1 g. A force with nowhere to go is taken inside if it is at a settlement of its own, and otherwise stays. *Amended by D419 (ADR-091):* a side none of whose forces has anywhere to go, and that is not at its own settlement, is cornered: it fights at any odds, and is destroyed if it loses the field.

### Sieges and the sack

**A siege** runs while a hostile force stands at a settlement and none of its own does.
- Its start is saved, and event kind 8 is scheduled at the start plus the clock: 24 hours, 72 hours, or 7 days for a home.
- Any change at the body brings the siege up to date: an arrival, a departure, or a fight.
- If the attacker is driven off or leaves, the clock is cleared and those inside come out.
- An end scheduled for a clock that has since been cleared changes nothing when it fires.

**The sack**, when the clock runs out:
- The Universe takes half of what each of the region's stores holds above its reserve, rounded down to the tenth.
- The world does the rest:
  - the first raider carries what was taken;
  - the garrison inside is lost;
  - output stops for 7 days, ended by event kind 9;
  - the settlement sends its last transmission to its region, which relays it to every seat of the empire.
- At a home the raiders stay and the clock restarts. Anywhere else they go home.
- No empire attacks in the MVP, so capture is not built.

### Where the rules were silent

These readings are in MvpPlan section 13, under "Where the rules were silent", and the owner confirmed each on 5 December 2026:
- a side fights by the most cautious accepted odds among its forces;
- a side's losses fall in id order;
- a tie in arrival time goes first to the settlement's own side, then to the lower-numbered empire;
- a sack, and a plunder at a home, send a last transmission, as section 13 now says;
- the cargo rides on one raider.

### The leg before

A force keeps the leg it flew before its present flight. A sensor far enough away still sees light that left the force on that leg. Without it, a force that arrived and left at once would appear docked at its old start for as long as that light is on its way.

One leg is enough while no sensor sees further than light travels in the shortest leg:
- The shortest leg in Arden is 300,000 km at 1 g, which takes 3.1 hours. Light covers about 22 AU in that time.
- The farthest any sensor sees is the Home array's 10 AU, which is 83 minutes of light.

A leg shorter than 83 minutes, about 61,000 km at 1 g, would break this, and Arden has none. The sweep's docked-body shortcut is still used for a force waiting to leave, but only if its earlier leg ended before the earliest moment the solve looked at.

### The response budget

`CommonLogic::AssessResponse` works out the budget from what the reader knows:
- the settlement, its kind, and its governor's body;
- the reader's sensors;
- where its seat is;
- where each of its docked forces is docked.

The parts are:
- **Shortest warning.** For each sensor, the time a contact coasting in from the edge of the sensor's coasting reach needs to brake to the settlement at 1 g: the square root of 2(r − d) over g. A sensor whose reach does not cover the settlement gives none. The longest of these is the shortest warning.
- **Help.** The soonest any force not at the settlement could arrive at 1 g, counting:
  - the report's light time to the seat;
  - the order's light time from the seat to that force;
  - the flight itself.
- **The line:**
  - "holds without you" when a force in the settlement's group, on its governor's word, arrives within the clock;
  - "in reach" when help is no longer than the warning and the clock together;
  - "cannot be relieved" otherwise.

`World::ResponseBudgetOf` feeds it from the truth for now. The desk of S4.7 feeds the same function from the seat's view.

## How it is held

These were run and passed, under GCC 13 in this repository's cloud container, and again under AddressSanitizer and UndefinedBehaviorSanitizer.

**`CommonLogicTests`:**
- `FightTests` covers each case of section 13:
  - double strength;
  - even strength;
  - the dug-in point counted only in comparisons;
  - a die of 1 and of 6;
  - no effect of the die on a tie;
  - the four accepted odds;
  - every face of the die.
- `ResponseBudgetTests` covers the warning from several sensors, a sensor out of reach, and each of the three lines.

**`GameLogicTests`' `ConflictTests`:**
- *Regions:*
  - Home's propellant lasts 12.5 days without convoys.
  - The alarm fires after two and a half days.
  - A sacked Farpoint's share stops for 7 days and resumes, the Pale's stores lose half of what they hold above their reserves, and the raider carries it home.
  - A sacked Tuve goes on using its propellant.
- *Engagements:*
  - Forces in one place fight as one, with the die worked out from the seed.
  - A newcomer at worse than its odds withdraws whole, and would have fought without the dug-in point.
  - A guard that refuses under each guard rule.
  - A guard with nowhere to withdraw to.
  - A force that leaves again is seen on the leg it flew.
- *Sieges:*
  - Clocks of 24 hours, 72 hours and 7 days, with Halla plundered and its clock restarted.
  - The clock restarting when the besieger leaves, and a later besieger's clock being its own.
  - The clock restarting on relief.
  - The last transmission reaching the Pale at once and the seat about five hours later.
  - The shortest warnings of section 12's table: 106, 75, 53 and 34 minutes.
  - At the start, Pale Harbor reads "cannot be relieved" with help of 17 days, and Farpoint and Brask read "holds without you".
  - With the Pale Guard sent away, Farpoint reads "cannot be relieved".
  - A sensor built at Farpoint changes its warning from 34 to 53 minutes and not its line.
  - A run saved in mid-siege, loaded and caught up has the hash of one that was not.

**Mutations.** Six were each tried alone, and each failed at least one of these tests:
- the dug-in point removed;
- the siege not updated when a force leaves;
- the leg before ignored;
- a stale siege end allowed to fire;
- a stopped settlement's use stopped as well;
- raiders leaving a home they plundered.

**The S3.8 stand-in fortnight** now declares the raiders hostile, through the Ruler's Desk. It counts 605,047 events (32 more, one for each arrival), 214 messages and a save of 11,883 bytes, against ADR-009's 605,015, 208 and 10,272. The figures come from `ScaleTests`' log line in this container. The time has not been measured again on x64 Release; ADR-009 measures it again when the raid generator lands.

## What it costs

- **Every arrival is an event**, whether or not anything waits at the other end.
- **An engagement looks at every force** to find those docked at the body, and so does a siege update. That is a handful in the MVP and 600 in the neighbourhood, once per arrival rather than once per sweep.
- **A pool's rate is worked out from every settlement** each time it changes. There are seven in the MVP.
- **The budget is worked out from the truth** until S4.7 feeds it from the view. Until then it must not reach the client half, and nothing there reads it.

## What it forecloses

- Fights in flight or in the approaches. Covering the approach (situation 1) is a fight at the body the approach leads to, without the dug-in point, when S4.4 adds it.
- More than one leg of history. A sensor that sees further than light travels in the shortest leg reopens this ADR.
- Capture of a settlement by an empire, until an empire attacks.
