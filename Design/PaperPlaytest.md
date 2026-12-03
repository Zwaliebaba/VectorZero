# Vector:Zero — Paper Playtest 1: The Ruler's Desk

A playtest without code. One person plays the ruler of an empire; the other plays the universe and works out by hand what happens and when the ruler hears of it. It is the first of the three playables decided in `GameDesign.md` (section 9, D29).

Everything in this file is a playtest value. None of the numbers here is a design decision, and none belongs in the tuning table of `GameDesign.md` until a playtest has earned it a place there.

## 1. What this tests

- **Risk 1: is commanding by report and doctrine fun?** The loop is "read a report, decide or set a standing answer, wait, read the outcome". The playtest runs that loop a dozen times.
- **Risk 3: is the catalogue deep enough?** Five situations with three responses each. A response nobody ever picks, or one everybody always picks, is a finding.

It cannot test the real-time pace (risk 2), because paper time is free. That waits for the text prototype.

## 2. Roles

- **The ruler** is the owner. The ruler knows only what this file says and what the universe reports.
- **The universe** is the design partner. It knows the true state of everything, plays the raiders, the trader and the neighbouring AI empire, and tells the ruler only what the ruler's seat could know at that moment.

## 3. How a session runs

**Before play, the universe commits.** It writes its plan (who is out there, what they intend, and when) to a file in the session's scratch folder, outside the repository, before the first visit. The ruler does not open it. The plan is revealed at the end. This keeps the universe honest: it cannot invent trouble to fit the ruler's choices.

**Before play, the ruler sets doctrine.** One standing answer for each of the five situations (section 6), separately for Home at night, for Vesper and for the Pale.

**Then play proceeds in visits.** The clock starts on Monday at 07:00.

1. The universe gives the digest: every report that has reached the seat since the last visit, and one or two opportunities when things are quiet.
2. The ruler decides: picks responses, gives orders, changes doctrine, or does nothing.
3. The universe answers each order with two times: when it arrives, and the earliest moment the ruler can know whether it worked.
4. The ruler says when the next visit is. The usual times are 07:00, 12:30, 19:00 and 22:30. The ruler sleeps from 23:00 to 07:00 and there are no visits then. When nothing would reach the seat for a while, the universe offers to jump ahead.

A session is about twelve visits and covers one to three weeks of game time. It is played in one sitting. If it has to stop, the universe saves its plan and the true state at the bottom of the log, under a heading the ruler does not read past.

**Rules the universe keeps.**

- Every report states when the event was observed, when the report was received, and its source.
- A report from the Pale is a summary. Detail costs a question and a ten-hour round trip.
- A sighting says that something is there and how hard it burns, not whose it is.
- A doctrine change is an order like any other: it takes the delay to arrive, and until then the old doctrine applies.
- Dice are rolled with a real random source and written into the plan file as they are rolled.
- The universe never softens an outcome and never adds one. If the rules give an unfair or dull result, that result is the finding.

## 4. What the ruler knows at the start

It is month 3. The empire has three regions around the star Arden.

| Region | Where | Settlements | Delay to the seat, one way |
|---|---|---|---|
| **Home** | the moons of the giant planet Oro | Halla (home and seat), Brask (mine), Tuve (yard) | 1–3 seconds |
| **Vesper** | a cluster of icy rocks | Vesper Works (governor, propellant plant), Vesper Cut (mine) | 20 minutes |
| **The Pale** | a cluster of dwarf worlds, far out | Pale Harbor (governor), Farpoint (rich, and marked exposed: no guard, no sensor cover) | 5 hours |

Distances are treated as fixed for the length of the playtest.

**Journeys.**

| Journey | 1 g | 0.3 g | 0.1 g |
|---|---|---|---|
| Between Oro's moons | 3.5–5.5 hours | 6–10 hours | 11–18 hours |
| Home to Vesper | 4.4 days | 8 days | 14 days |
| Home or Vesper to the Pale | 17 days | 31 days | 54 days |

Warships can burn up to 1 g. Freighters normally fly at 0.3 g and can reach 0.5 g.

**Propellant for a journey**, per point of strength.

| Journey | 1 g | 0.3 g | 0.1 g |
|---|---|---|---|
| Between Oro's moons | free | free | free |
| Home to Vesper | 4 | 2 | 1 |
| Home or Vesper to the Pale | 16 | 9 | 5 |

**Forces.** A force has a strength, a single number.

| Force | Strength | Where |
|---|---|---|
| Home Squadron | 6 | Halla |
| Escort E-1 | 2 | Halla |
| The court ship, which carries the seat if the ruler travels | 1 | Halla |
| Vesper Guard | 3 | Vesper Works |
| Pale Guard | 2 | Pale Harbor |

**Pools**, as last reported.

| Region | Materials | Propellant | Each day | Age of these figures |
|---|---|---|---|---|
| Home | 120 | 60 | +10 materials, −4 propellant | now |
| Vesper | 40 | 90 | +6 propellant | 20 minutes |
| The Pale | 30 | 50 | +8 propellant | 5 hours; one summary a day |

Home makes no propellant. At 4 a day its reserve lasts 15 days.

**Convoys in flight.**

| Convoy | Route | Cargo | Due |
|---|---|---|---|
| V-7 | Vesper to Halla | 30 propellant | Wednesday |
| V-8 | Vesper to Halla, leaves Tuesday | 30 propellant | Wednesday of next week |
| P-2 | Pale Harbor to Halla | 60 propellant and rare cargo | Friday of next week |

**Sensors.** What a sensor sees is as old as the light that reached it, plus the delay from the sensor to the seat.

| Sensor | Hard burn | Low burn | Coasting |
|---|---|---|---|
| Home array | 10 AU | 1 AU | 200,000 km |
| Vesper Works | 3 AU | 0.3 AU | 100,000 km |
| Pale Harbor | 1 AU | 0.1 AU | 50,000 km |
| Farpoint | none | none | 20,000 km |

**Neighbours.**

- **The Meridian Compact**, an AI empire of settlers, holds two other moons of Oro. Peaceful so far. Its strength is estimated at 4 to 6.
- **The Lantern Line**, an AI trader, has a base somewhere near Vesper. Its freighters call at Vesper Works.
- **Raiders** of unknown origin have hit shipping near Vesper twice this month.

## 5. What the ruler can order

Besides the responses of the catalogue, the ruler may give any plain order. Examples:

- Move a force, naming the destination and the thrust.
- Send, hold or reroute a convoy.
- Move the seat aboard the court ship.
- Build at a yard (Tuve or Vesper Works): one point of strength costs 20 materials and takes 3 days.
- Build a sensor at a settlement: 30 materials, 2 days.
- Point the Home array at one region for a day, which doubles its reach in that direction.
- Ask a governor a question.
- Answer an offer from the trader or the Compact.

If the ruler wants to do something that neither the catalogue nor this list allows, the ruler says so. The universe notes it as a finding and rules on the spot.

## 6. The catalogue

Five situations, three responses each. A standing answer is one response per situation, chosen per region.

**1. Unknown contact sighted** — something is burning towards one of your settlements and you do not know whose it is.

| Response | What happens | What it costs |
|---|---|---|
| Shadow | One point of the guard goes out to identify the contact. You learn who and how strong. | The picket is at risk if the contact is hostile. |
| Stand to | Freighters dock and the guard stays in. Nothing of yours is caught in space. | The region's output falls by a quarter while it lasts. |
| Sortie | The guard goes out to meet the contact hours away. If you win, the settlement is never besieged. | You fight without the advantage of being dug in, and you burn 2 propellant even if the contact was harmless. |

**2. Settlement under assault** — an attacker has arrived and the siege clock is running.

| Response | What happens | What it costs |
|---|---|---|
| Hold | The guard fights dug in and waits for relief. | The guard is lost if the settlement falls. |
| Evacuate and scuttle | The crew leaves in the tender and is saved. The stores are destroyed, so the attacker gains nothing. | The settlement is lost. |
| Buy them off | The region pays 20 materials and raiders leave. An empire does not accept. | The materials, and they may come back. |

**3. Convoy threatened** — raiders are reported near a convoy's route.

| Response | What happens | What it costs |
|---|---|---|
| Press on | The convoy goes to its greatest thrust and arrives about a quarter sooner. | It burns 5 of its cargo and is seen from far away. |
| Go dark | The convoy cuts its drives and coasts. It is found only by bad luck. | It arrives late: the remaining time doubles. |
| Turn back | The convoy returns to where it came from. | The delivery does not happen. |

**4. Supply running low** — a region's propellant reserve is under 10 days.

| Response | What happens | What it costs |
|---|---|---|
| Ration | Use is halved, so the reserve lasts twice as long. | Output is halved, and local forces may only burn low. |
| Emergency run | The nearest region with stock sends a convoy at its greatest thrust. | A third of that cargo is burned on the way. |
| Buy | The trader delivers propellant. | 3 materials for each propellant, and only where a trader is in reach. |

**5. Outnumbered** — one of your forces is about to meet one at least half again as strong.

| Response | What happens | What it costs |
|---|---|---|
| Withdraw | The force falls back to your nearest settlement without a fight. | The enemy arrives there unhindered. |
| Delay | The force skirmishes and falls back. The enemy arrives 12 hours later and may be weakened. | One point of strength. |
| Stand | The force fights where it is. | Whatever the fight costs. |

Where a region has no standing answer for a situation, its governor stands to, holds, presses on, rations and withdraws.

## 7. How things are resolved

These rules are public. The ruler may plan with them.

**A fight.** Compare the two strengths when the forces meet. A guard at its own settlement counts one point more, because it is dug in.

- If one side has at least double, it wins and loses 1. The other side is destroyed, unless it was withdrawing (it escapes whole) or delaying (it escapes with half).
- Otherwise each side loses half the other's strength, rounded down and at least 1. The side with more left holds the field, and the other falls back. A tie goes to the defender. One die adds luck: on a 1 the stronger side loses one more, on a 6 the weaker side does.

**A siege.** The clock starts when an attacker is at a settlement and no guard stands in the way. It runs while the attacker stays. If a relief force drives the attacker off, the clock resets.

| Settlement | Clock |
|---|---|
| Outposts: Farpoint, Vesper Cut, Brask | 24 hours |
| Developed settlements: Vesper Works, Pale Harbor, Tuve | 72 hours |
| Home: Halla | It cannot fall. After 7 days of siege it is plundered and loses half of the Home pool. |

When the clock runs out, raiders plunder and destroy the settlement, and an empire captures it.

**The last transmission.** A settlement that falls always sends one: what it saw, which standing answer applied, and what was saved. It reaches the seat after the usual delay.

## 8. What we want to learn

After the last visit the universe reveals its plan and the true course of events beside what the ruler believed at each visit. Then the ruler answers:

1. Which decisions felt like real choices, and which were obvious?
2. When a standing answer fired, did the outcome feel like yours?
3. Was there a moment of helplessness? Was it drama or annoyance?
4. Did the Pale feel different from Vesper, and Vesper from Home?
5. What did a report fail to tell you that you needed?
6. Which responses did you never choose? What did you want to do that the catalogue did not allow?
7. At the end of each visit, did you want the next one?

## 9. After play

The universe writes the log of the session, with the revealed plan, to `Design/Playtests/Playtest1-Log.md`. The findings go into `GameDesign.md`: section 9 for what they say about the risks, the open questions for what they change, and the catalogue above is revised for the next run.
