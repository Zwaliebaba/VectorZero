# Vector:Zero design review — Player Experience Designer

Reviewer: Agent 03 — Player Experience Designer. Reviewed commit abe29a5 (main). Phase 1 independent review, written without sight of any other specialist's findings.

The arithmetic in this review was run in a scratch script outside the repository, on the documents' own numbers. Where a figure is my estimate (reading speed, digest entries per raid) it is marked as one.

## 1. Verdict in brief

Vector:Zero has the rarest thing a slow game can have: an honest reason for being slow, and a handful of rules (the 24-hour siege, the shown risk, the last transmission, the earliest confirmation) that treat the player's sleep and attention as worth protecting. From the player's seat, though, the design describes one good morning in month 3 and very little of the ten weeks it takes to get there. The first ten minutes hold three or four taps and a map on which nothing visibly moves; the first month supplies about one piece of news a day against a target of several visits a day; and the delay that defines the game first changes a decision in week 6 to 8. The loop the MVP will test is reactive by construction, because all five catalogue situations are threats, so the game risks being a well-made inbox that mostly delivers bad news. The promise about the night holds for settlements and for players who visit at least twice a day; it does not yet hold for a day off, for fleets, or for the hands-on home game. Loss is fair at the moment it lands and undesigned in the days after, and the one-week yardstick (D12) is contradicted by the design's own example. None of this needs a bigger game: most of it needs the existing pieces (the timeline, doctrine, opportunities, the chronicle) turned to face the player's own plans, and the first week written with the care month 3 has had. The MVP as planned cannot tell the owner whether that works, because it starts after it.

## 2. Strongest aspects

1. **The earliest confirmation and the timeline** (GameDesign 4.2 point 3; MvpPlan 2.9). Waiting becomes anticipation only when the player knows what they are waiting for and when it resolves. Because flight and light are computable, this game can say "you will know by 19:55 on Thursday". That is its best retention device, and it involves no manipulation at all.
2. **The two fairness rules of D11.** "Every loss was a risk the player was shown" is consent given in advance; "every loss tells its story" is closure. Together they turn the concept's most dangerous moment into its signature.
3. **Doctrine caps what presence is worth** (D7). The sleeper's commander chooses from the same three responses the waking player would, so presence buys fresher detail and not a different set of moves. That is a structural limit on H4, and an expressive direct-order layer near the seat (5.2, open) could erode it.
4. **The 24-hour siege does what it claims** (D13, D14). With the four visits the paper playtest assumed (07:00, 12:30, 19:00, 22:30), or any three spread across a day, every siege is seen with enough clock left to send relief that is 3.5–5.5 hours away. I checked it: 100% in both cases.
5. **Nothing calls the player back artificially.** There is no daily reward, energy or streak; D24 allows "all quiet" to be a good answer; and the MVP ships without notifications, which makes it a clean test of intrinsic pull.
6. **Absence is a harvest.** Where flights take days, a player back from a week away finds arrivals, not ruins. That is the opposite of OGame, where an absent player is farmed, and it is worth protecting.
7. **D23's principle** that distance alone sets the pace, and **D25's milestones**: goals that come from the player's progress and not from the calendar.

## 3. Significant weaknesses

**PX-1 — The first ten minutes are an open question, and the one worked answer is thin.** GameDesign 2.2 (D23), open question 13, D31. *Confirmed gap; that it loses players is a hypothesis.*
D23's "how it plays" gives four actions in twenty minutes: found, build a mine, launch a survey ship, accept an offer. D16 removes the choice of site, and movement between moons costs no propellant (MvpPlan 9), so thrust is not a choice either. The map is "live" and looks frozen: at a view two million km wide on 2,000 pixels, a moon at 1–10 km/s moves one pixel every 2–17 minutes, and a ship at 1 g has travelled 1,766 km, under two pixels, ten minutes after launch. The digest, the first tab (4.2), opens empty. D23 set aside "slow from the first minute" because "a newcomer taps twice, waits and does not return"; the chosen design taps four times. The session that decides whether there is a second one is the least designed part of the game, and D31 means the MVP will not exercise it.

**PX-2 — The supply of news does not support "a few times a day" until month 3, and the documents hold two different month 3s.** D10, D23, D24, D9, MvpPlan 9. *Confirmed from the documents' own counts; estimates marked.*

| Stage | Visit-worthy events the documents name | Derived from MvpPlan tuning (my estimate) | Against 3–4 visits a day |
|---|---|---|---|
| Week 1 | 5 named (mine done, offer, survey report, ship ready, scout) and 2 implied (second settlement founded, the scout's outcome): 1.0 a day | none possible: the outpost stage has no numbers (question 13) | news in a quarter to a third of visits |
| Month 1, days 8–30 | 3 (trader's metals, a probe of the exposed mine, the expedition's report): 0.13 a day | about 1.0–1.2 a day: builds 0.35–0.5, trader 0.33, expedition legs 0.17, raids about 0.2 | news in about a third of visits at best |
| Month 3, MvpPlan scenario | — | 3.0–4.5 a day: 14 Pale summaries, 5 convoy events, about 5 trader calls, about 5 builds, and 4–10 raids at about 3.5 entries each, over 14 days | 0.8–1.1 items a visit |
| Month 3, D9's morning | "about six items" in one visit | 6 a day at the least, about 17 if the morning holds only the night's share | a full visit every time |

D9's month 3 has 30 settlements; MvpPlan's has 7. That is one new settlement every 2.6 days against one every 12.5. The design does not yet know its own growth rate, and all pacing follows from it. For ten weeks a player keeping D10's cadence opens the game two times in three to find nothing new, so D24's opportunities must carry about 15 of the first 21 visits, and what counts as an opportunity is open.

**PX-3 — The defining mechanic changes no decision before week 6.** D1–D3, D7, D11, D23. *Confirmed.*

| Distance | Light | Ship at 1 g | Light as a share of the flight |
|---|---|---|---|
| Moon hop, 400,000 km | 1.3 s | 3.5 h | 0.01% |
| Next neighbourhood, 40 light-minutes (D17) | 40 min | 6.3 days | 0.44% |
| The Pale, 36 AU | 5.0 h | 17.2 days | 1.2% |
| 1,000 AU | 5.8 days | 90 days | 6.4% |

D23 dates "the first taste of the delay" to week 2: a 40-minute-old report about a ship that flew for six days. The first event in which the delay decides who acts is D7's raid in week 6, or D11's outpost in week 8. D3's claim that at 1,000 AU "the news is no longer far ahead of the fleet" does not survive the table: light is still fifteen times faster. What the player feels as "the delay" is therefore three things: time stamps, doctrine acting in their place inside the last hours of an approach, and the earliest-confirmation figure. The strategic picture of a region five light-hours away is, for planning, current. It is travel time that makes it remote. A newcomer who came for light-speed command plays a build-timer game for six weeks.

**PX-4 — The first teaching situation is missed by most players.** D23 ("day 3 … two hours out"), MvpPlan 2.10. *Confirmed by arithmetic.*
Under 2.10 a contact first sighted two hours out has its act-by at once: no order can arrive before it, so the governor's default fires and the digest reports it. On the most generous reading, with the whole two hours to respond, a visit falls inside the window 33% of the time at four visits a day and 25% at three. "The first situation and the first standing answer" reaches a minority; the rest read about a default they never chose. (The documents also place a newcomer's first raid on day 1 in D7, on day 3 in D23 and in week 2 in 7.5.)

**PX-5 — The loop is reactive by construction.** D7, 4.2, MvpPlan 2.9 and 10. *Confirmed for the MVP; the effect on feel is a hypothesis.*
Five of five situations are threats. The digest is ordered situations, reports, opportunities. The mockup has no place where the player's own intent is shown. Section 5.2 (direct orders) is one word, "Open", and section 6 has "exploring, expanding and fighting" still to cover. In the MVP the only external events that are not threats or possible threats are the trader's calls. A screen that mostly brings threats is opened with dread, not curiosity.

**PX-6 — The trough between the two regimes.** D3, D17, D21. *Hypothesis.*
From about week 2 to week 6 an empire is one or two neighbourhoods: everything is 40 light-minutes and six days apart. Information is nearly fresh and hands are six days slow, which is neither hands-on nor the age of sail. D21 makes hauling inside a region automatic, which is right for month 3 and removes the only recurring short-cycle activity a one-region player would have. D3 describes the two ends; the player lives in the middle for a month.

**PX-7 — Waiting has a clock but no content.** D2, D22, 4.2. *Partly confirmed.*
Between "order sent" and "outcome read" nothing changes the odds or asks for a decision. The mockup's own timeline shows four beats in sixteen days for the Kestrel operation: one per twelve visits. A 0.1 g convoy to the Pale takes 54 days, so a mis-tap costs two months.

**PX-8 — D12 is contradicted by D11's own example, and the day after a loss is undesigned.** 7.1. *Confirmed.*
D11's example loses "three weeks of building" in one night; D12 caps a bad night at about a week. Re-reaching a site 36 AU out takes 17 days at 1 g and 31 at freighter thrust; beyond 6.0 AU the flight alone exceeds seven days. On MvpPlan's tuning the Home Squadron is 120 materials, twelve days of Home's income. And "how progress is measured" is open (question 5), so today the yardstick can be neither met nor missed. After the last transmission the same visit offers the player a doctrine edit for a place that no longer exists, no name for the attacker, and a rebuild that starts with a 17-day flight. The MVP leaves founding out, so its playtest will observe loss with no recovery at all.

**PX-9 — The night is protected; a day off is not.** D13, D14, D10. *Confirmed by arithmetic for settlements; a hypothesis for fleets.*
A player with one visit a day sees 15–23% of outpost sieges too late for relief 3.5–5.5 hours away to arrive. After one skipped day (a 32.5-hour gap), any outpost attacked in the first 12–14 hours of the gap falls. No catalogue response sends relief from elsewhere in the region. For fleets, MvpPlan 10 destroys a force met by double its strength, and does not say whether "outnumbered: withdraw" saves a guard that is already at its settlement. If it does not, the siege clock protects walls and not ships, and OGame's bedtime ritual of sending the fleet away returns. It would be free here, since moves between Oro's moons cost no propellant.

**PX-10 — Presence still pays near the seat.** MvpPlan 2.10, D23, D5. *Partly confirmed.*
Act-by windows at Home are one to two hours. Four visits a day catch 17–33% of them; an hourly checker catches 71–75%. D23 says work at the outpost "takes minutes", and no document mentions a build queue: if idle minutes are lost production, the best first week is played every ten minutes. And urgency travels with the seat (D5): the region the ruler moves to stops being night-safe.

**PX-11 — D10's budget is about four real decisions, and two cases exceed it.** D10, D9, 4.2, MvpPlan S5.3. *Estimate; a hypothesis until measured.*
One situation in the mockup is about 140 words (entry 30, three responses 75, draft order 35), a third of them figures to compare. At 150–200 words a minute plus a look at the map and 30–60 seconds of weighing, that is about 1.5–2 minutes.

| Visit | News items | Decisions | Reading | Minutes |
|---|---|---|---|---|
| First session (D23) | 3 | 4 | unknown | 20, as given |
| Week 1 or month 1, typical | 0–1 | 0–2 | under 100 words | 1–3 |
| Month 3, MvpPlan scenario | 1; 2–3 in the morning | 1–2 | 100–300 words | 2–6 |
| Month 3, D9's morning | 6 | 4 and a request | about 650 words | 7–11 |
| Return after 14 days | 35–55 | few still live | 1,050–1,650 words | 5–11 before the first decision |

The mockup carries about 300 words on one desk-sized screen; the handheld sequence is one sentence in MvpPlan 2.9.

**PX-12 — Progress is rewarded with slower feedback and no new verbs.** D22, D23, D25. *Hypothesis.*
Feedback goes from 3.5 hours to 6 days to 17 days to 3 months. Thrust is capped at 1 g, research appears nowhere in the design, and the last new verb on the design's own timelines arrives in month 2 or 3 (first conquest, governors). After that there are honours, whose details are open. The design must show that the ruler's seat is the better seat, or players will learn that the fun is at home and stay small.

**PX-13 — The MVP tests month 3, on its author, paced by a human hand.** D30–D32; MvpPlan 1, 11, 12. *Confirmed.* See H7.

**PX-14 — Section 4.2 describes a deleted mockup.** *Confirmed, minor.* The current image already answers points 2, 3 and 5, adds a "Contingency" tab that no document explains, and still shows the easy case: a 19-minute delay against a threat 14 days away.

## 4. Unvalidated assumptions

- That a player returns three times a day without being called, and that the owner's own return rate predicts anyone else's.
- That a standing answer firing feels authored on the tenth occasion as on the first.
- That consent given by an "exposed" label in week 8 still feels like consent when the loss comes in week 14.
- That reports assembled from templates remain worth reading; the game's whole surface is prose, and nobody has written a hundred of them yet.
- That the home neighbourhood holds enough to do (question 13) and enough sites: D9's ten settlements a region, on the undecided figure of 20 places, is 200 sites in one cluster of moons.
- That labelled AI neighbours (D20) are worth fearing, courting or avenging for a lone player.
- That milestones carry a player "until there are rivals" (D25) when, under D18, there may never be any.

## 5. Unintended consequences

- **Appointment play.** A timeline exact to the minute invites players to be present for arrivals. The attacker chooses the minute, so presence near the target is the attacker's by default.
- **The bedtime fleet-save** (PX-9), if doctrine cannot save ships.
- **Voluntary alarms.** If night alerts can be switched on, some players will switch them on, and the night goal is then kept by the rules and broken by the settings.
- **The protection racket.** For an exposed far outpost, "buy them off" (20 materials) dominates losing the settlement, so the best frontier doctrine against raiders is to pay.
- **Digest dread** (PX-5), **staying small** (PX-12) and **camping the first days** (PX-10).
- **Nobody builds exposed.** The label teaches players to avoid it, so the signature moment happens only to those who did not read it.
- **Fear of the slow option.** After one wasted 54-day order, players stop using low thrust, and D22's central trade loses a branch.

## 6. Hypotheses H1–H9

**H1 — The game becomes an inbox. Partly confirmed; confirmed for the MVP as planned.** Evidence in PX-5. The stronger loop the brief describes does not need a new system. The pieces exist: milestones (objectives), plain orders (planning and allocation), doctrine (delegation), the map of beliefs (delayed intelligence). What is missing is the surface that joins them into the player's plan, and at least one situation that is an opening and not a threat. What would settle it: the choices and visit logs, read for which part of the screen the owner goes to first and whether quiet days still produce a yes to MvpPlan's question 7.

**H2 — The defining mechanic arrives too late. Confirmed.** Evidence in PX-3 and PX-4, from D23's own dates. Detection by brightness can arrive on day 3; delay proper arrives in week 6. It can be brought to minute 20 with existing rules (recommendation 2).

**H4 — Frequent activity remains optimal. Partly confirmed.** Sleep is safe for settlements at two or more visits a day (section 2, item 4). Checking often still pays in four places: act-by windows near the seat (17–33% caught at four visits, 71–75% hourly); home builds if there is no queue (cannot be determined, since no rule is stated); ships and convoys, which are lost on the attacker's clock; and the attacker's presence at the moment of arrival. In a symmetrical raid the cost of sleeping is small. A squadron of 8 against 6 ends 5 against 2 whether it was dug in at 02:40 or relieves at 11:00; the sleeper pays only some hours of reduced output. Against double strength the cost is the whole force, twelve to sixteen days of Home income. What would settle it: MvpPlan's question 2 with a deliberately skipped day (E4), and a written rule for how "withdraw" and "hold" combine.

**H6 — Waiting is not gameplay. Partly confirmed.** The design gives every wait a known end, which is half of anticipation, and nothing in the middle, which is the other half (PX-7). Neptune's Pride and Subterfuge, as I understand them, fill multi-day waits with negotiation between people, and Subterfuge adds scrubbing forward in time to plan. A lone player among AI empires (D18) has neither, and the prompt's "planning as play" survived only as a display. The cheapest content for a wait is already in the physics: the turnover at mid-flight (D2) is the moment a braking drive becomes visible to the target (D27), so "brake and be seen, or coast through and look" is a real decision that falls in the middle of every long flight.

**H7 — The MVP validates the wrong experience. Confirmed from this seat.** It can answer whether the month-3 report loop is fun for its designer for two weeks. It cannot answer:

- **Onboarding.** It starts in month 3, founding is out, and its one player wrote the rules.
- **Progression.** Nothing grows.
- **Recovery.** A lost Farpoint stays lost.
- **Attachment.** The owner did not build what he will lose, so the last transmission is tested without the investment that gives it weight.
- **The supply of situations.** The design partner writes fourteen days of raids by hand. That is a game master, and the real game has none; a fun fortnight may measure the raid plan's author.
- **The pace.** S6.2 instructs "a few visits a day", so the visit log records obedience to the protocol and not appetite.

**H9, D11 against D12 — Confirmed as written.** See PX-8. The deeper fault is that D12 measures the wrong variable. On the frontier a loss is bounded by distance, not by the night. In MvpPlan's own numbers, six raiders reaching the Pale take Farpoint in 24 hours, destroy the Pale Guard (2, dug in 3, against 6: double) and take Pale Harbor in 72 more: the whole region in about four days, with relief 17 days away. Being awake changes none of it.

**H9, D13 against D10 — Partly confirmed.** The two do not contradict; the long siege is what makes three visits enough. The tension is in the open question "what happens during a siege" (question 6). If the answer is "little", a siege is one decision followed by three to twenty-eight visits (seven days for Halla) showing the same countdown. If the answer is "a contest", then near the seat, where delays are seconds and relief is 3.5 hours away, it is a 24-hour live event that rewards hourly checking. Neither fits D10. A siege resolved in a few scheduled steps would (recommendation 10).

**Other pairs, briefly.** D17 against D18: a lone player has no "local ally" to cure lag (D15) and none of the talk that fills waiting in other slow games. D30: the cancelled paper test could have played a first week in an afternoon; nothing planned now can. Further inconsistencies: 30 settlements against 7 in month 3 (PX-2); three dates for the first raid (PX-4); and D10's "a few times a day" against D24's "all quiet is a good answer", where one has to give in the early weeks.

**The question behind H4 and H6.** Can "no reason to return urgently" and "a reason to return at all" both be true? Yes, on one condition: what pulls the player back must be something that waits for them. The test for any mechanic is whether a player who reads it twelve hours late has lost something or only waited. A survey result, a convoy's arrival, a neighbour's reply and a confirmation due at 19:55 all wait; that is intrinsic pull, and the design has plenty once plans are in motion. A two-hour act-by window, a 24-hour clock seen by a once-a-day player, an offer that lapses and a minute-long build with no queue do not wait; they are obligations, however physical the excuse. The honest cost of keeping only the first kind is that quiet weeks will see fewer visits than D10 hopes. The game should accept that, and say so to the player.

## 7. Scenario stress tests

### Scenario 1 — the first ten minutes

| Clock | What the rules give | Decisions |
|---|---|---|
| 19:00 | Outpost founded at an assigned site (D16). Sensors live, delays under 3 s. Digest empty but for opportunities (D24). | 0–1 |
| 19:00–19:10 | First mine builds. Nothing on the map moves visibly (PX-1). | 1 |
| 19:10 | Mine working. Survey ship leaves for the next moon; arrives 22:45 (3.5 hours for 400,000 km at 1 g, which checks). | 1 |

**Knows:** everything nearby, live. **Can decide:** what to build and which moon to survey. **Risks:** nothing. **Enjoyable:** the launch, and a real unknown (what is on that moon) with a known time of answer. **Frustrating:** eight minutes with a timer; no sign yet of the game on the box. **Supported?** No: this is question 13, and it is outside the MVP. **Change:** recommendations 1, 2 and 3.

### Scenario 2 — the first week

| Day | Named in the documents | Implied by the rules |
|---|---|---|
| 1 | 19:20 offer accepted, session ends at 20 minutes; 22:50 survey reports ice; settlement ship ordered | — |
| 2 | Settlement ship ready "by morning" | It flies 3.5–10 hours; second settlement by evening. The 12:30 visit is empty. |
| 3 | Raider scout sighted two hours out | Missed by 67–75% of players (PX-4) |
| 4–7 | Nothing | Build timers; an expedition must leave by day 8 to reach the next neighbourhood "in week 2" (6.3 days) |

**Knows:** the whole neighbourhood, with no fog but detection. **Can decide:** build order, survey targets, one trade, perhaps one response. **Risks:** an exposed mine. **Enjoyable:** day 1 and the first reveal. **Frustrating:** days 4–7; roughly two visits in three are empty. **Supported?** Partly: D23's principle is sound, and its content is open. **Change:** recommendations 1, 4, 5 and 9.

The first month and after, from the design's own dates:

| When | Named in the documents | Delay met | Wait for an order's result |
|---|---|---|---|
| Week 1 | Outpost, survey, second settlement, scout | under 3 s | 3.5–10 hours |
| Week 2 | Trader's metals; a probe of the exposed mine; the expedition reaches the next neighbourhood | 40 minutes, on a report that changes nothing | 6.3 days |
| Weeks 3–5 | Nothing | 40 minutes | 6 days |
| Week 6 | A mine 5 light-hours out is raided at 02:00 (D7); its ship left on day 19–25 at 1 g | 5 hours: doctrine first acts because the player cannot | 17 days |
| Week 8 | An exposed outpost is founded 5 light-hours out (D11) | 5 hours | 17–31 days |
| Month 2 | First conquest: a raider's home, after a three-day siege (7.5) | — | — |
| Month 3 | 30 settlements in 3 regions (D9), or 7 (MvpPlan 9) | seconds, 20 minutes, 5 hours | hours to 54 days |

### Scenario 5 — sleeping during a coordinated attack

Home region as in MvpPlan 9; the player sleeps 23:00–07:00; two neighbours send 6 each at 23:10 from moons 3.5 and 5.3 hours away.

| Clock | Event |
|---|---|
| 23:10 | Drives seen at once. Act-by at 00:40 and 02:30 passes; default "stand to": freighters dock, output down a quarter. |
| 02:40 | First fleet at Brask, an outpost with no guard: siege clock runs, and it cannot fall before 02:40 tomorrow. |
| 04:30 | Second fleet at Tuve: 72-hour clock. |
| 07:00 | The player reads two resolved contacts and two live sieges, with 19 h 40 min and 69 h 30 min left. The Home Squadron and escort (8) are 3.5–5.5 hours from either. |
| 11:00 | Relief reaches Brask: 8 against 6 ends 5 against 2, and the clock resets. Tuve still has 65 hours. |

**Knows:** everything, seconds old. **Can decide:** which siege to break, and whether to hold or evacuate at the other; the five points left after Brask lose to the six at Tuve, so force saves only one. **Risks:** on these numbers, one of the two settlements and three points of strength. **Enjoyable:** this is the design at its best, a morning of decision with time to think. **Frustrating:** if the attackers bring 16 or more, the squadron is gone before the player wakes and the clock only postpones a loss that cannot be answered; then come nineteen hours and three visits of watching a countdown. A lone player (D18) has no ally to call. **Supported?** Yes for settlements; undecided for ships (PX-9). **Change:** recommendations 6 and 10, and night alerts off by default.

### Scenario 6 — returning after two weeks

Fourteen days at MvpPlan's rates produce 35–55 digest entries. Home's propellant never runs low if the convoys arrive (the reserve stays between 14 and 34 days); with no convoys the low-supply situation fires on day 5 and the default, ration, halves output until the player returns. Offers have lapsed, and every flight of up to 14 days has landed.

**Knows:** a fortnight of reports, most past acting on. **Can decide:** only what is still live. **Risks:** an exposed outpost, a convoy or two, some days of halved output; this is bounded, which is good. **Enjoyable:** the harvest of arrivals. **Frustrating:** 5–11 minutes of stale reading before the first decision, and a home that can be plundered after seven days of siege, perhaps twice, with no rule to say. **Supported?** Partly: S5.3 delivers "while you were away" as ordinary digest entries, and D26's first stage is one sentence. **Change:** recommendation 8.

### Scenario 10 — losing an important frontier region

The Pale, 5 light-hours out; raiders (6) arrive coasting.

| Clock | Event at the Pale | What the seat knows |
|---|---|---|
| Tue 02:00 | Raiders brake at Farpoint; the clock starts; act-by is 03:00 | nothing |
| Tue 07:00 | — | "Farpoint under assault since 02:00." An order sent now arrives at 12:05, fourteen hours before the fall: the player can still choose evacuate or pay. |
| Wed 02:00 | Farpoint falls | last transmission at 07:00 |
| Wed, hours later | Pale Guard (3 dug in) against 6: destroyed if it holds; Pale Harbor's 72 hours begin | known five hours later |
| Sat about 06:00 | Pale Harbor falls | 11:00: the region is gone |

**Knows:** everything, five hours late, which hardly matters when relief is 17 days away. **Can decide:** how each settlement falls, and whether to pay (20 materials each against a Pale pool of 30). **Risks:** the region, weeks of building, and the propellant it shipped. **Enjoyable:** the first last transmission; the choice to scuttle. **Frustrating:** four days and about sixteen visits of a foregone result; then nobody to blame, nothing to do, and a return trip of 17–31 days. **Supported?** The moment, yes (D11). The aftermath, no: identification, capture and plunder are open (question 5), and re-founding is outside the MVP. **Change:** recommendation 7.

## 8. Recommendations

1. **Write the first week from the rules, and give the first session a contract.** By the end of session one the player has three things in flight on three horizons (hours, tomorrow, next week) and has set one standing answer as a "night order". *Benefit:* a reason to come back at every scale, and doctrine met on day 1 as a bedtime ritual and not through a raid most players miss. *Cost:* S to design, M to build (founding and a home queue). *Depends on:* questions 1 and 13. *Validate:* E1, E3. *Confidence:* high.
2. **Bring the delay into session one with existing rules.** Place the first trader 20–40 light-minutes away, so the day-1 offer arrives stamped "observed" and "received" and the acceptance shows its earliest confirmation. Let the player launch a long-range probe whose reports grow older as it recedes. *Benefit:* the distinctive mechanic and its best piece of interface are met in minute 20 with nothing at stake. *Cost:* S. *Depends on:* D19's trader. *Validate:* E3. *Confidence:* high.
3. **Make the first situation a slow one,** with at least 24 hours of warning. *Benefit:* every player decides it. *Cost:* none. *Depends on:* nothing. *Validate:* E3. *Confidence:* high.
4. **Turn the digest to face the player's plans.** Order it "in motion" (what I set going and its next beat), "needs you", "openings". Have every outcome quote the order or standing answer that caused it, with its date. Make one catalogue situation in three an opening (an unescorted convoy sighted, a neighbour besieged, a rich survey). *Benefit:* the same reports read as progress on the player's intentions; good news enters the digest; doctrine gains an offensive use. *Cost:* S for the ordering and the quoting, S–M for each new situation. *Depends on:* 5.2. *Validate:* E2. *Confidence:* medium to high.
5. **"Next news", and a morning briefing.** At the end of a visit the game states the earliest time anything the player set in motion can report. If quiet hours (7.2) are adopted, the night's news is composed into one briefing. *Benefit:* the game tells the player when not to come back. *Cost:* S. *Depends on:* the timeline's data. *Validate:* the share of empty visits in the log falls. *Confidence:* high.
6. **A regional standing answer, "relieve",** and a stated rule for how "withdraw" and "hold" combine. *Benefit:* a day off is safe near home; ships can be saved by doctrine; the cost is authored, since relief can be baited. *Cost:* S. *Depends on:* question 6. *Validate:* E4. *Confidence:* medium to high.
7. **Design the day after a loss.** Survivors re-found the same site in a fraction of the time and carry what they saw of the attacker. The last transmission ends with next steps. D12 is restated as recovery time ("about a week of normal play to be back where you were") with its unit defined. Every last transmission enters the chronicle (D25) as the player's own history. *Benefit:* a loss gets a next chapter. *Cost:* S–M. *Depends on:* questions 5 and 12. *Validate:* E5. *Confidence:* medium.
8. **Old news is coarse news.** Summarise by age as D9 summarises by distance, and hold every visit to a budget of about four decisions and 400 words. *Benefit:* the returning player reads a page and not a backlog. *Cost:* S–M, reusing S4.8. *Depends on:* D9's summaries. *Validate:* E6. *Confidence:* high.
9. **A home build queue from minute one, and honest short windows.** A window shorter than a normal waking gap is shown as doctrine's from the start, with a "keep or change" review afterwards and not a missed decision. *Benefit:* removes two rewards for constant checking, and makes the first session about planning. *Cost:* S. *Depends on:* question 13 and MvpPlan 2.10. *Validate:* E1, E2. *Confidence:* medium.
10. **Resolve sieges in watches.** A siege advances in 8-hour steps; each side commits its stance for the next watch before it begins; doctrine fills in for an absent side. *Benefit:* three decisions a siege-day that fit three visits, with nothing gained by checking in between. *Cost:* M. *Depends on:* question 6. *Validate:* one hour on paper. *Confidence:* medium; this is the proposal I most want attacked.
11. **Change what the MVP can prove, not its size.** (a) Play a first week on paper before stage 4. (b) The owner visits when he wants to, and the thresholds for risk 2 are written down before day 1. (c) Week 2's raids come from a seeded rule, not from a hand. (d) Script one early loss and allow one re-founding. (e) Three outsiders play ten minutes of the stage-4 build. *Benefit:* the fortnight answers for a player and not only for its author. *Cost:* S each, M for (d). *Depends on:* the owner's agreement to amend D31. *Validate:* E1–E7 are these tests. *Confidence:* high.

## 9. Alternative solutions

**Problem A — an empty early game and a late delay (PX-1, 2, 3, 6).**

- *A1. Keep D23 and add honest far contacts* (recommendations 1–3). It keeps "one small outpost" and adds no rule. It may not fix the trough of weeks 2–6.
- *A2. The inheritance.* A newcomer starts with a home and one distant dependency 20 light-minutes away, with a governor and a weekly convoy: MvpPlan's scenario without the Pale. The whole loop is present in week 1, and it is the cheapest to build after the MVP. It trades away the concept's single outpost (D8 permits that) and risks overwhelming a first session.
- *A3. Stretch near space,* so that a neighbourhood's bodies are light-minutes apart. This reopens D1 and D17, undoes the arithmetic that makes D13 work, and loses "fast near".

I would choose A1 now, and hold A2 ready if E1 shows the trough is real. A3 costs more than it buys.

**Problem B — a reactive loop and empty waiting (PX-5, 7).**

- *B1. Reframe the digest and add openings* (recommendation 4). Cheap, and testable in the MVP.
- *B2. Operations as first-class objects:* a named plan with stages, a force and a turnover decision at mid-flight, with reports grouped beneath it. This is the full proactive loop of H1. It is M–L, and another screen.
- *B3. Governors' intent:* let the development policy D9 leaves open carry the player's strategy for a region (expand, fortify, trade). It reuses an existing layer, but pushes toward H3.

I would choose B1 now. B2's turnover decision is the one piece worth prototyping early, because it is the only content for a long wait that the physics provides for nothing.

**Problem C — loss without recovery, and D11 against D12 (PX-8).**

- *C1. Survivors and a faster return* (recommendation 7).
- *C2. Occupation in place of destruction* between empires: a taken settlement is held and can be liberated or ransomed. This softens D11 and gives wars an object, but it adds occupation rules.
- *C3. Define D12 as a price cap:* no frontier settlement costs more than a week of home income. It is checkable today, and it makes the frontier cheap, perhaps too cheap to mourn.

I would choose C1, with C3's definition of the unit, and keep C2 for the day empires fight.

## 10. Validation experiments

- **E1 — The first week on paper** (two to three hours). One person plays the universe from D23's rules; log items, decisions and minutes for each visit. *Changes my mind if* 60% of visits at three a day hold a decision the player cared about, with nothing invented beyond the rules.
- **E2 — Thresholds written before day 1 of the playtest.** For example: visits a day in days 10–14 are at least 70% of days 1–4, unprompted; fewer than a third of visits end with no action; at least a third of choices are not the default. *Changes my mind on H1 if* quiet days still earn a yes to question 7.
- **E3 — Ten minutes, three strangers.** Afterwards ask: what are you waiting for, when will you know, when would you come back? *Pass:* two of three answer all three unprompted.
- **E4 — The skipped day.** Twice in the fortnight the owner stays away 36 hours. Compare what was lost with D12, with and without "relieve". *If nothing of value falls,* PX-9 is tuning noise.
- **E5 — The scripted loss.** Farpoint falls in week 1. Compare visits in the 48 hours after with the 48 before, and note the first thing the owner tries to do. If the game has no verb for it, that is the finding.
- **E6 — The reading slope.** Regress visit length on digest entries from `Visits.csv`. D10 holds if six entries cost under ten minutes.
- **E7 — The blind generator.** If the owner cannot tell the hand-written week from the generated one, the supply of situations is a system and not a game master.

## 11. Scorecard

| Dimension | Score | Rationale | Confidence |
|---|---|---|---|
| Onboarding | 2 | The first ten minutes are an open question, the one worked timeline gives four taps in twenty minutes, and the MVP starts after it. | High |
| Core gameplay loop | 3 | The reactive half is specified and promising; the proactive half (5.2, section 6) is not written. | Medium |
| Respect for player time | 3 | The intent is the design's best quality and the siege arithmetic holds; a day off, fleets, the returning player's backlog and 54-day mistakes are unprotected. | Medium |
| Long-term progression | 2 | No new verb after month 3, no growth in capability, and honours undefined; progress currently means slower feedback. | Medium |
| User experience | 3 | Observed, received, source and earliest confirmation are exactly right; the screen is desk-sized, shows the easy case, and has no first-run or handheld design. | Medium |
| Game identity | 4 | Clear, distinctive and honestly argued. | Medium |
| Player agency | 3 | Doctrine makes outcomes traceable to the player; whether they feel authored is the untested question. | Low |
| MVP effectiveness | 2 | It tests a month-3 steady state on its author with hand-written events; it cannot test onboarding, progression, recovery or appetite. | High |

## 12. Disagreements I expect

- **"The report loop is the game; prove it before layering plans on top."** The strongest form: one developer cannot afford a second loop until the first is shown to be fun. I agree on order; recommendation 4 is a reordering and a few situations, not a second loop.
- **"Starting in month 3 is right, because the far frontier is the riskiest part."** True for the order of risk. My claim is narrower: no player ever reaches month 3 except through week 1, and week 1 can be tested for an afternoon's work.
- **"A far trader and a probe on day 1 are contrivances; D23's purity is the identity."** Both use only decided rules. D23 forbids speeding the game up, and it does not forbid a newcomer hearing from far away.
- **"Standing relief and sieges in watches flatten skill."** The strongest form: a present, attentive player ought to beat an absent one, and watches are the artificial rule D13 refused. That is a fair hit on watches. My answer is that the 24-hour minimum is already a rule of this kind, and that skill should live in the plan.
- **"Survivors and fast re-founding cheapen loss."** The stakes are the point of D11. I am arguing for a next step, not a refund; the weeks and the stores still go.
- **"Without daily hooks, retention will be poor."** This may be right, and nothing in the documents can refute it. I would rather the game learn that honestly from a visit log than avoid learning it by adding a streak.
