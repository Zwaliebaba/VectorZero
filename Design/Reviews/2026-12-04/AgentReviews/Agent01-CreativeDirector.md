# Vector:Zero design review — Creative Director

Reviewer: Agent 01 — Creative Director. Reviewed commit abe29a5 (main). Phase 1 independent review, written without sight of any other specialist's findings.

Labels: **confirmed** (demonstrable from the documents or by arithmetic), **hypothesis** (needs a playtest), **preference** (mine). Every input to the arithmetic is a figure from `GameDesign.md` or `MvpPlan.md`, except the four daily visit times, which come from the removed paper playtest and are used as history only.

## 1. Verdict in brief

Vector:Zero has one idea worth a game, and I have not seen a persistent strategy game built around it (I may be missing one): the ruler is in one place, and everything they know and everything they order crosses real distance no faster than light. The design around it is not yet a game worth playing, for three reasons the documents themselves show. First, by the design's own distances and visit times, light delay changes about one decision in a hundred during a player's first month and none in the first week or two; the first month is a conventional slow builder shaped by ship travel time and by the player being away. Second, only the reactive half of the loop has been specified: five situations that happen to the player, and empty sections where the player's own aims belong (5.2, 6). Third, there is no stated fantasy, no audience and no list of what the game is not; the "pillars" are two constraints and a decision that nothing is fixed (D8). The direction I recommend is **rule by letter**: distance is time, the empire acts on your standing word, what you read is already history, and light delay is the far end of that scale, not the headline. Give the ruler aims and operations of their own, and treat one human among AI empires as the product, not the fallback.

## 2. Strongest aspects

1. **The seat of command (4.3, D5, D6).** One observer, who can move, is the most original decision in the document. It keeps the information model honest, and "where should the ruler be?" is a ruler's question. Protect "one player has one point of view" through every trade.
2. **The shown risk and the last transmission (7.1, D11).** These turn the concept's most dangerous moment into its best theatre. The 07:00 dispatch that ends "Transmission ends" is what this game is for.
3. **The burn triangle (6.1 D22, 4.1 D27).** Fast is expensive and bright; slow is cheap and dim. One rule gives three trade-offs, works from the first day and fits in a sentence. By my arithmetic (CD-1, CD-2) this, not light delay, is the real core of the early and middle game.
4. **The stamps, the earliest confirmation and the timeline (4.2; MvpPlan 2.9).** "Observed 08:41, received 09:10, source Relay K-3" is the game's identity in one line of text, and the timeline turns waiting into appointments. Both are cheap.
5. **Words are instant; deeds obey light (7.3, D15).** An honest rule that can be enforced, and it makes a local friend valuable.
6. **One act-by rule for every distance (MvpPlan 2.10).** Near and far are the same rule, and a late order still replaces what doctrine did. The rest of the design should aim for that economy.
7. **The game waits for you (D10, D12, D13),** and **the discipline of the document:** decided, open and set aside are kept apart, costs are stated, and risk 1 is named without flinching (9).

## 3. Significant weaknesses

### CD-1 — Light delay changes almost no decision in the first month (confirmed; 2.2 D23, 3.1 D1, 4.1 D3, 7.4 D17, 2.1 D10)

**What the first month contains, by the design's own timelines.**

| Period | Farthest thing the player owns | Largest one-way delay | Source |
|---|---|---|---|
| Day 1 to somewhere in days 8–14 | the home moons | under 3 seconds | D23 |
| Week 2 to day 30 | one expedition in the next neighbourhood | 40 minutes | D23, D17 |
| Week 6, week 8 | first holding 5 light-hours out | 5 hours | D7, D11 walkthroughs |

For 27–47% of the month no delay in the player's world exceeds three seconds, and the first delay measured in hours arrives in the second month.

**Light against travel.** Light time over 1 g flight time is `√(d·a) ÷ 2c`, so it is small at every distance the document uses.

| Holding | One-way light | 1 g flight | Light as a share of flight | Light as a share of total staleness (light plus the player's own mean wait) |
|---|---|---|---|---|
| Home moons | 1–3 s | 3.5–5.5 h | 0.01% | 0.03% |
| Vesper, 2.4 AU | 20 min | 4.4 d | 0.3% | 9% |
| Next neighbourhood, 4.8 AU | 40 min | 6.3 d | 0.4% | 17% |
| The Pale, 36 AU | 5 h | 17.2 d | 1.2% | 60% |
| 1,000 AU | 5.8 d | 90 d | 6.4% | 98% |

**Light against the player's own absence.** With visits at 07:00, 12:30, 19:00 and 22:30 (D10's "a few times a day"), an event at a random moment waits 3.27 hours on average before anyone reads it. A 40-minute delay sits underneath that. Light exceeds the player's own mean absence only beyond 3.3 light-hours one way (23.6 AU, 13.9 days' flight at 1 g), or 1.6 light-hours as a round trip (11.8 AU, 9.8 days).

**Which cause actually takes a decision away.** A situation reaches the player only if report, wait and order all fit before act-by (MvpPlan 2.10). For each window I split outcomes, in per cent, into: decided by the player in time / lost because of light (would have been in time with instant signals) / lost because the player was away anyway. Figures are rounded, so a cell may sum to 101.

| Window from sighting to act-by | Home, 3 s | 20 light-min | 40 light-min | 5 light-hours |
|---|---|---|---|---|
| Coasting raider seen about an hour out (D27): act-by is "at once" | doctrine by rule at every distance | same | same | same |
| Settlement under assault: 1 h | 17 / 0 / 83 | 6 / 11 / 83 | 0 / 17 / 83 | 0 / 17 / 83 |
| Moon hop of 3.5 h, act-by 2 h out: 1.5 h | 25 / 0 / 75 | 14 / 11 / 75 | 3 / 22 / 75 | 0 / 25 / 75 |
| A 6-hour window | 88 / 0 / 13 | 81 / 6 / 13 | 73 / 15 / 13 | 0 / 88 / 13 |
| 24-hour siege; hard burn seen 2 days out; supply at 5 days | 100 / 0 / 0 | 100 / 0 / 0 | 100 / 0 / 0 | 100 / 0 / 0 |

At home, the player's absence sends 75–83% of short-window situations to doctrine with no help from light. At 40 light-minutes, light takes a further 15–22%. Even at five light-hours a player on D10's schedule would have missed three quarters of them anyway.

**The share.** Take 4 visits a day and six items a visit (the figure in D9's walkthrough) for 30 days: 720 decision points, an upper bound. Give the remote expedition one item in every visit from day 10 (generous): 80 items. Suppose half are time-critical, at the worst window in the table (22% lost to light): 9 of 720, or **1.2%**. With every remote item time-critical from day 8, the ceiling is **2.7%**. The floor is zero. Against that, ship travel time shapes every order that moves anything, from minute ten; detection (D27) decides whether a threat gives two days' warning or one hour; and the player's absence decides most of what doctrine handles.

**It cannot come much sooner under D1 and D2.** The earliest a 1 g ship can put anything one light-hour from the seat is 7.7 days; two light-hours, 10.9 days; three, 13.3 days; five, 17.2 days (at a freighter's 0.3 g: 14, 20, 24 and 31 days).

**The current mockup shows the same thing.** Its featured order has a 19-minute delay and an earliest confirmation of 2 days 10 hours: light is 38 of 3,480 minutes, 1.1% of the wait, against a threat 14 days away. Point 1 of 4.2 raised this against the first mockup; the replacement still shows the easy case.

**What this implies for how the game presents itself.** For the player D10 describes, light delay is not mainly a mechanic they operate. Its function is to make absence fair: at range, checking every half hour gains nothing (on that schedule the share lost to light at 40 light-minutes rises to 50–71%, so the delay is felt in proportion to how much a player wants to break D10). That is valuable, but it is a fairness property, and it is silent in month one. A game introduced as "the light-speed delay game" promises something a newcomer will not meet for six weeks. Three things are true from the first session: distance is time; your empire acts on your standing word while you are away; what you read has an age. The game should describe itself by those, show old light in the first ten minutes through presentation and through messages from far away, and let command lag grow into the far game as the reward it is.

**Consequence for the player.** The people most likely to try this game for its premise will spend their first month in a builder with timers, and most will judge it there.

### CD-2 — At every distance the fog is detection; light supplies command latency, not uncertainty (confirmed; 4.1 D3, D27; MvpPlan 2.5)

D3 says that far out "the fog comes from the delay itself" and "the news is no longer far ahead of the fleet". At 1,000 AU the news takes 5.8 days and the fleet 90: the news is still fifteen times faster. The circle of possibility from light age alone (`½·a·age²`, MvpPlan 2.5) is 28,000 km at 40 light-minutes, 1.6 million km at five light-hours (0.03% of the distance) and 8.2 AU at 1,000 AU (0.8%). A ship that has been dark for three weeks has a circle of 108 AU. The dramatic cone in the mockup ("+14d ±2d") is therefore a product of D27, not of D1. **Consequence:** what the document treats as one defining mechanic is two. Old light gives the stamps and the command lag; brightness gives the surprise and the doubt. Under-tune D27 and the delay has almost nothing to act on; the design should rank D27 beside D1.

### CD-3 — The loop is specified only in its reactive half (structure confirmed, feel a hypothesis; 5.1 D7, 5.2, 6, 9 risk 1; MvpPlan 1, 10)

All five situations in the catalogue are things done to the player: contact sighted, under assault, convoy threatened, supply low, outnumbered. Section 5.2 "Direct orders" is one word, "Open". Section 6 leaves exploring, expanding and fighting uncovered. Risk 1 defines the whole game as "read a report, decide or set a standing answer, wait, read the outcome". The MVP excludes founding settlements, research and full AI empires, so its empire cannot expand and its player has no aim except to lose little. **Consequence:** the player is a duty officer answering an inbox. A ruler has intentions, and the design has no place where one is stated, planned or judged.

### CD-4 — The pillars are constraints, and one veto is used inconsistently (confirmed; 1, D8)

The two working goals say what cannot happen (nothing faster than light; no urgent act at night). Neither says what the player does or feels, for whom, or what the game is not; a dull game satisfies both, and D8 makes both tradeable. Separately, "an artificial rule in a game built on physics" is the reason given for setting aside the attention cap (5.3), chosen windows (7.2) and a sped-up tutorial (2.2, "the first artificial rule in a design that has none"). But the design already has invented rules, rightly: home is never taken (D11), no settlement falls in under 24 hours (D13), newcomers do not choose their start (D16), messages always arrive (D28). **Consequence:** options are rejected by a test the accepted decisions do not pass, and later decisions have nothing positive to be measured against.

### CD-5 — Delegation as specified removes the concept's own brake and thins the ruler's role (confirmed as a logical consequence; 5.3 D9, 2.1 D10, 7.6 D25)

The concept is that a larger empire is harder to know and control. D9 requires a governor to be "at least as effective as managing by hand", and D10 holds the visit at about six items at any size. Together they mean a far region runs as well as a near one, and the grown ruler makes the same kind of decision as in week 2 about a smaller share of the empire: thirty settlements for five is six times the empire on the same number of decisions. The set-aside ranking in 7.6 is rejected because it "rewards exactly the sprawl the delay is meant to punish", while a proposed honour is "farthest reach". **Consequence:** unless growth unlocks decisions of a higher order, growth only reduces the player's part. Those decisions (development policy, alliances, war aims) are all open.

### CD-6 — "MMO" is the first noun, and the plan is a single-player game (confirmed gap; 1, 7.4 D17, D18; AGENTS.md)

One developer, no server decided, the owner as the only MVP player, and a floor of one human (D18). D15's "social heart", D17's protection of newcomers and D25's honours all presuppose a population. **Consequence:** the design's best social ideas are being relied on to carry an experience that, for the foreseeable life of the project, one person will have alone.

### CD-7 — The first ten minutes are undesigned and untested (confirmed; 2.2 D23, open question 13, D31)

D23's own timeline is four decisions in twenty minutes, then nothing until 22:45. The set-aside alternative was rejected because "a newcomer taps twice, waits and does not return"; the difference is one of degree. What the outpost offers is open question 13, and the MVP starts in month 3. Scenario 1 walks it through.

### CD-8 — The screen speaks as an operations console (hypothesis, part preference; 4.2 and the current mockup)

The mockup reads "Operations Digest", "Decision Planning", "+18% interdiction risk", "Confidence 90%". Exact percentages turn a judgement into a sum and imply a simulation the rules do not have (the MVP's fight is a strength comparison and one die), and all five digest items are reactive. **Consequence:** the player reads KPIs like a manager, when the fantasy is a sovereign reading dispatches from people.

### CD-9 — Long-term progression is a sketch (confirmed gap; 7.6 D25, 7.5 D20)

Age length, honour categories, milestones and the chronicle are all open. No research or other growth in kind appears in `GameDesign.md`. 7.6 itself says a lone player will ask "what am I doing here?" soonest.

### CD-10 — The audience is unnamed, and the habit and the platform pull apart (platform confirmed, consequence a hypothesis; AGENTS.md, D10; MvpPlan 1)

No document says who the player is or what they play today. D10's few short visits a day is a habit people have on phones; "mobile" here means Windows on ARM, and notifications are outside the MVP. **Consequence:** nothing yet carries the habit of returning, and the audience most likely to care about the premise plays at a desk. My reading of the audience is in 8.1.

## 4. Unvalidated assumptions

- That a hands-on early game teaches the far game (D23). The skills differ: tapping responses near home is not the same as writing a standing answer you will not be there to correct.
- That players experience losing direct control as a promotion, not a loss.
- That an outcome produced by a standing answer "feels like yours" (D7). The MVP's question 2 tests this for the author of the catalogue only.
- That "all quiet" is a satisfying visit (D24).
- That honours handed out by the game motivate anyone for months.
- That a preset temperament is a believable neighbour (risk 5), and that a human-written raid plan stands in for one.
- That a few short visits a day is a habit people form on a Windows tablet or laptop with no notifications.
- That the owner, who knows every rule, is a fair proxy for a player.
- That one human will accept 1 : 1 real time with nobody else on the clock.

## 5. Unintended consequences

- **CD-11 — Near home rewards attendance most, and month one is spent near home (confirmed arithmetic; D10, D23; MvpPlan 2.10).** At 3 light-seconds a player checking every half hour takes 71–73% of short-window situations by hand, against 17–25% on D10's schedule. The fairness that light provides at range is absent exactly where newcomers live.
- **CD-12 — Surprise is priced out for humans (hypothesis from the document's numbers; D12, D27).** D27 prices a dark approach at three weeks; D12 caps a bad night at about a week of the victim's progress. Unless plunder pays far more than the victim loses, a human will rarely buy that. "The loss nobody saw" would then be written almost entirely by AI raiders.
- **CD-13 — Labelled temperaments identify contacts by elimination (confirmed logic; D19, D20, D27).** A sighting hides "whose it is", but in a neighbourhood with one labelled raider every hard-burning unknown is the raider.
- **CD-14 — "Optional and worth doing" becomes a to-do list (hypothesis; D24).** An opportunity is a choice only if it competes for something scarce.
- **CD-15 — D12 protects nothing in a newcomer's first week (confirmed; 7.1).** If one bad night may cost a week of progress, a player eight days old can lose everything but home.

## 6. Hypotheses H1–H9

**H1 — The game becomes an inbox: partly confirmed.** The structure is confirmed (CD-3): the digest is the first tab, the catalogue is wholly reactive, and the proactive sections are empty. Whether it feels like administration is a hypothesis. It does need a proactive loop above the daily one. What settles it: the paper or MVP run with the question "what were you trying to achieve this week?" and a count of reactive against self-started actions in `Choices.csv`.

**H2 — The defining mechanic arrives too late: confirmed** (CD-1). About 1% of first-month decision points, none before week 2, first delay in hours in week 6–8. Settled by arithmetic; a playtest can only measure how much players mind.

**H3 — Automation removes agency: partly confirmed.** D9 and D10 make it the intended outcome per settlement (CD-5). Whether agency moves up a level is undetermined, because every higher-level decision is open. Distant Worlds, as I understand its automation settings, lets a player keep authorship by choosing what stays in hand; here distance makes that choice, so it has to reappear as where the seat sits and which aims are pursued. What settles it: a month-3 scenario at D9's thirty settlements (the MVP has seven), logging how many of a day's decisions changed anything the player could later point to.

**H6 — Waiting is not gameplay: cannot be determined from the documents, with a structural concern.** The ingredients of anticipation are present: a committed order, an appointment on the timeline, an earliest confirmation. (EVE's timers teach that a known hour turns a wait into an event.) Two things are missing. Stakes the player chose (CD-3): waiting for a result you did not aim at is only waiting. And uncertainty: with public fight rules, an operation against a known force can be worked out in advance, so only hidden information (D27 again) leaves anything to wait for. Neptune's Pride teaches that a multi-day approach grips when it is visible, committed and can be talked over with other people; alone among AI, the third is absent. What settles it: question 7 of the playtest, asked at every visit and not once at the end.

**H8 — Realism conflicts with enjoyment: partly confirmed.** True scale, 1 g and 1 : 1 time together put the signature beyond the first month (CD-1), and at 1 : 1 the planets barely move within a player's month (a body on a twelve-year orbit moves 30 degrees a year; only moons move visibly). But the gradient "near is fast, far is slow" is real and self-teaching, and the honesty of the numbers is an appeal in itself. The conflict lies in the rhetoric, not the physics: D28 already cuts what does not make play, and invented rules are already accepted (CD-4). I see no compelling reason to reopen the compressed clock; it would shrink the delays further.

**Comments on others.** *H4:* CD-11 confirms an attendance advantage near home. *H7:* the MVP cannot test the first month (CD-7), the player has no aim (CD-3), and Home to the Pale is 17.2 days at 1 g against a 14-day run, so nothing sent from Home, the seat included, can reach the Pale inside the test; D5's question is testable only as Home against Vesper, a difference of 20 minutes. *H9, further inconsistencies:* day 1 against day 3 for the first situation (5.1, 2.2); newcomers "arrive in groups in a fresh neighbourhood" (D17) against "a second human joins and takes a free place" beside a four-month veteran (7.5); "no walls and no special rule" (D17) against neighbourhoods that "open"; "a home sees only its near surroundings" (D16) against a home array that sees hard burns at 10 AU (MvpPlan 9) when neighbourhoods are 4.8 AU apart; and 4.2 still describes, and links to, the deleted first mockup.

## 7. Scenario stress tests

### Scenario 1 — the first ten minutes

| Clock (D23) | Event | Distinctive to this game? |
|---|---|---|
| 19:00 | Outpost founded at an assigned place (D16). The neighbourhood is live; delays under 3 s. | No |
| 19:00–19:10 | A mine is ordered and is working by 19:10. | No |
| 19:10 | A survey ship leaves for the next moon, due 22:45. | Mildly: a real distance with a real arrival time |
| 19:20, outside the ten minutes | A trader's offer is accepted. | No |
| 22:45 | The next news. | |

- **Knows:** everything nearby, as it happens.
- **Can decide:** three things: found, build, where to survey.
- **Risks:** nothing. The first threat is on day 3 (or day 1; the documents differ).
- **Enjoyable:** real moons moving in real time, and a ship on a timeline with an honest arrival.
- **Frustrating:** nothing here that another slow builder lacks. No old light, no doctrine, no aim. After the third tap the session is over.
- **Supported?** Decided: the pace (D23), opportunities (D24), a milestone ladder (D25). Open: everything the outpost offers (question 13). Missing: any contact with the game's identity, and any test, since the MVP starts in month 3.
- **Change:** recommendation 2, plus the first milestone shown as an aim with an appointment on the timeline. All of it uses decided mechanics.

### Scenario 7 — a new player in a two-year-old universe

The documents do not say how a neighbourhood "opens", whether veterans may settle it first, or what plunder pays. With those unknown:

| Clock | Event |
|---|---|
| Day 0, 19:00 | The newcomer founds an outpost in a fresh neighbourhood 40 light-minutes (4.8 AU) from a two-year empire (D17). |
| Day 0, 19:40 | A veteran array with the MVP's 10 AU hard-burn reach sees the newcomer's first hard burn, 40 minutes old. The newcomer sees only near surroundings (D16). |
| Day 1 | A veteran who chooses to raid launches at 1 g. |
| Day 7.3 | The raid arrives; a 24-hour clock starts on an outpost (D13). |
| Day 8.3 | The outpost falls. Everything outside home is at most eight days old (CD-15). |
| Any later week | It can be repeated: the home is never removed (D11), so neither is the target. |

- **Knows:** the neighbourhood, the chronicle of two years, and almost nothing of the veterans.
- **Can decide:** the same as any newcomer, plus one thing that matters: whom to talk to (D15).
- **Risks:** everything outside home, repeatedly, if raiding pays. OGame's lesson is that where a strong player profits from a weak one who cannot be removed, the weak one becomes a farm.
- **Enjoyable:** a world with history; abandoned empires that have become conquerable AI (D26), which is good ecology; and being valuable to a distant power precisely for being local.
- **Frustrating:** the far frontier, the distinctive part of the game, is two years occupied; "fastest rise" is the only honour in reach.
- **Supported?** The first week, by distance. Beyond it, no: plunder (question 5), alliance tools (question 7), how neighbourhoods open (question 1) and age length (question 12) are all open, and the lone-player walkthrough contradicts the fresh-neighbourhood rule (H9).
- **Change:** make the newcomer's natural role explicit and attractive: the local friend a distant empire needs. Decide plunder so that raiding a week-old home costs more propellant than it returns. Say what rule opens a neighbourhood, and accept that it is an invented rule.

### Scenario 8 — a lone human among AI empires

| Clock (7.5's own walkthrough) | Event |
|---|---|
| Day 1 | An outpost and four labelled AI empires: a trader, two settlers, a raider. All within 3 light-seconds. |
| Day 3 | A raider scout two hours out; the first standing answer. |
| Week 2 | The trader offers metals; the raider probes the exposed mine; doctrine answers. An expedition reports from 40 light-minutes. |
| Month 2 | The player besieges the raider's home; after three days it falls for good (D20). |
| Month 2 onward | The only hostile temperament is gone. Three peaceful AI empires remain. |
| Month 4 | In the walkthrough a second human arrives. In the realistic case nobody does. |

- **Knows:** who will attack and who never will, from the labels (CD-13).
- **Can decide:** everything a player can, minus everything that needs another person: no ally to cure the lag, nobody to talk to during a long approach, no rival for an honour.
- **Risks:** little after month 2.
- **Enjoyable:** a daily ritual of dispatches; a first conquest; a private chronicle.
- **Frustrating:** opponents learned in a fortnight; an empty neighbourhood after the conquest with no rule for what comes next; a real-time clock with nobody else on it.
- **Supported?** D18 demands it and D19 and D20 sketch it, but temperaments, AI planning and what follows a conquest are open (question 17), and nothing says how a lone player's universe refills.
- **Change:** treat this as the main game (recommendation 6), and give the lone player aims of their own (recommendations 3 and 4), since nobody else will supply them.

## 8. Recommendations

### 8.1 The creative direction I propose (a proposal; only the owner decides)

**The fantasy in one sentence.** You are the sovereign of an empire too wide to see at once: you set its aims, send your word out ahead of events, and judge from old light whether your people did what you would have done.

**What makes it worth playing.** Opening the game at 07:00 to a dispatch from five light-hours away about something that ended at 02:00, decided by a standing order you wrote last week, and then having to work out what is true now. And a strategy game that lets you sleep.

**Proposed pillars.**

1. **Distance is time.** Every ship, report and order takes real time to cross real distance. The map is also a clock, and light is the fastest thing on it, not the only thing.
2. **Intent before events.** The ruler acts through aims, plans and standing orders made in advance. Nothing is steered by hand, and every outcome traces to a choice the player made or a risk they were shown.
3. **The screen shows the past and says so.** Every fact carries its age and its source. The game never shows the present and never lies about what it shows.
4. **The game waits for you.** No outcome is decided by who was awake or who checked most. A few short visits a day is the best way to play, not the least one can get away with.
5. **Few rules, each doing several jobs.** A rule stays only if it can be explained in a sentence, creates a decision and is cheap to compute: the test proposed in 3.4, applied to every rule and not only to physics.

**What the game deliberately is not.** Not a tactics game (no battles to steer). Not a simulator (physics is kept where it makes a decision). Not a contest of attendance. Not a game of elimination. Not a programming game. And not, today, a massively multiplayer game: it is a persistent world that must be worth playing alone and gets better with neighbours.

**The major systems against the fantasy.**

| System | Serves the fantasy? | Note |
|---|---|---|
| True scale, 1 : 1 (D1) | From light-hours outward | Silent in month one (CD-1) |
| Burn: thrust, propellant, brightness (D2, D22, D27) | Yes, from day 1 | The real early core; say so |
| The seat and succession (D5, D6) | Yes, strongly | Rare; make each move an event |
| Doctrine (D7) | Half | Intent for defence only; no doctrine of aims |
| Regions, governors, summaries (D9) | At risk | Without decisions of a higher order it makes an administrator (CD-5) |
| The visit (D10) | Yes | Allow an optional longer planning session that is never required |
| Shown risk and last transmission (D11) | Yes | The signature |
| Slow sieges (D13) | Yes | An invented rule, and a good one |
| Words and deeds (D15) | Yes | Pays off only with other humans |
| Persistent universe and AI empires (D17–D20) | Uncertain | A ruler needs rivals worth outwitting; labels weaken them |
| Pools and convoys (D21) | Yes | A convoy is distance made visible |
| Opportunities (D24) | Neutral | Risks a to-do list |
| Ages and honours (D25) | Weak | Awards received, not aims chosen |

**The audience.** I have no data and offer none; this is reasoning from what the design asks of a player. Four groups are in reach: (a) players of slow multi-day strategy (Neptune's Pride, Subterfuge, online Diplomacy), who come for human negotiation and would find one human among AI thin; (b) hard-science strategy players (Aurora 4X, Terra Invicta, Children of a Dead Earth), who will love the premise but play pausable desktop games in long sittings; (c) relaxed persistent-MMO players (Hades' Star, as far as I know it), who play on phones, which this game does not target; (d) EVE players tired of alarm clocks. The plausible audience is where (a) and (b) meet on Windows: a niche of a niche. My guess, and it is only that, is thousands of interested people and dozens present at once for a hobby project. Two consequences are firm: the game must be good alone, and the desktop is a first-class place to play, because that is where group (b) is.

### 8.2 Numbered recommendations

Cost is for one developer: S, M or L.

1. **Adopt a fantasy, pillars and a "not" list, and retire "artificial rule" as a veto.** *Benefit:* later decisions converge on one experience. *Cost:* S. *Depends on:* the owner's answer to question 16. *Validate:* re-read D1–D32 against the pillars and list what fails two of them. *Confidence:* high.
2. **Describe the game as rule by letter, and put old light in the first session by presentation.** Make D23's first offer come from light-hours away, with both stamps and "your answer arrives at…"; make "point the array at a distant region" (D24) a first-day opportunity that says how old the picture is; have the player set one standing answer before closing. *Benefit:* the newcomer meets the identity in ten minutes, and the first morning reads "your doctrine applied". *Cost:* S. *Depends on:* question 13. *Validate:* experiment 2. *Confidence:* high on the diagnosis, medium on the remedy.
3. **Give the ruler operations.** An operation is an aim with forces, a burn profile (fast and bright, or slow and dark), a propellant budget, contingencies and an appointment on the timeline. The digest opens on the player's operations, then the situations. It reuses the order composer, the catalogue and the timeline. For the MVP, add one aim: the raiders come from somewhere; give them a base near Vesper to find and remove within the fortnight. *Benefit:* the player acts, and waiting becomes anticipation of something they chose. *Cost:* M for the design; S–M for the MVP addition. *Depends on:* 5.2 and question 3. *Validate:* experiment 1. *Confidence:* medium-high.
4. **Turn honours into ambitions.** At the start of an age the ruler declares up to three ambitions from a catalogue; the chronicle records what was declared and what came of it. *Benefit:* a reason to be here that works for one player, and a top to the proactive loop. *Cost:* M. *Depends on:* question 12. *Validate:* paper. *Confidence:* medium.
5. **Lay out the system so the first far prize is 1.5–3 light-hours out,** beside the 40-minute neighbour and not in place of it: 10–13 days at 1 g, with propellant ice (the proposal in 6.1) as the natural prize. *Benefit:* the first holding where light outweighs the player's own absence arrives in weeks 3–5, not 6–8. *Cost:* S, plus tuning, and long early supply lines. *Depends on:* questions 1 and 10. *Validate:* experiment 3. *Confidence:* medium.
6. **Say that solo is the main game.** Rewrite section 1 accordingly; label an empire as AI (D20) but do not print its temperament, so that intent has to be learned; and write the rule that keeps a frontier and an antagonist in a lone player's universe. *Benefit:* the experience people will actually have is the one that gets designed. *Cost:* S for the words, M for the rule. *Depends on:* question 17. *Validate:* scenario 8 replayed on paper to month 6. *Confidence:* medium.
7. **Run the paper playtest anyway, and a paper first day.** This reopens the first step of D29. The compelling reason is the asymmetry: an evening against months of engine work, on the risk the document ranks first, delaying nothing in stages 0 and 1. *Benefit:* the owner learns whether the core is fun before building its engine. *Cost:* S. *Validate:* experiments 1 and 2. *Confidence:* high.
8. **Make the timeline a planning surface.** Positions are formulas of time (MvpPlan 2.3), so showing where everything is predicted to be on a chosen day is cheap. *Benefit:* planning during the wait, which is the lesson of Subterfuge's forecast. *Cost:* S–M. *Depends on:* stage 3. *Validate:* in the MVP, count how often it is opened unprompted. *Confidence:* medium.
9. **Change the voice from console to dispatches.** Named governors who write in the first person (text only, no will of their own, consistent with D7), and trade-offs in words unless the rules really compute the number. Radio Commander, as I understand it, carries its whole fantasy on subordinates reporting what they think they see. *Benefit:* a ruler among people, not a manager among KPIs. *Cost:* S. *Validate:* the same digest in both voices, side by side. *Confidence:* low-medium; partly preference.
10. **Measure the delay in the MVP.** Tag every row of `Choices.csv` with whether an order could have arrived in time, and whether it could have with instant signals. *Benefit:* the owner sees how much of the game the delay really carries, as a measurement. *Cost:* S. *Validate:* experiment 4. *Confidence:* high.

## 9. Alternative solutions

**Problem A — the defining mechanic is absent from the first month (CD-1).**

| Option | What it gives | Cost | Weakness |
|---|---|---|---|
| A1. Presentation only (recommendation 2) | Recognition from minute ten | S | No decision changes |
| A2. Layout (recommendation 5) | Real lag by weeks 3–5 | S plus tuning | Long early supply lines; still not week one |
| A3. The newcomer starts as someone else's far frontier: a founding power light-hours away answers requests and issues charters, which double as the milestone ladder | Incoming delay from the first session, and early aims | M | A new entity; can read as a tutorial in costume |
| A4. Everyone starts with a built empire, as the MVP does | The far game at once | S | Throws away the growth arc of D23 |

I would take A1 now and A2 when the layout is drawn, and hold A3 in reserve in case a first-day test shows the first week lacks purpose. Not A4.

**Problem B — the loop is reactive (CD-3, CD-5).**

| Option | What it gives | Cost | Weakness |
|---|---|---|---|
| B1. Operations (recommendation 3) | A proactive unit where burn, doctrine and delay meet | M | One more composer screen |
| B2. Ambitions only (recommendation 4) | A purpose at the top | M | Day-to-day play stays an inbox |
| B3. A larger catalogue, the document's current plan ("the catalogue is where the depth has to come from") | More varied reactions | M–L, and it is content | Deepens the inbox without changing the posture |

B1, with B2 in its lightest form. B3 should not be the first move.

**Problem C — MMO in name, solo in fact (CD-6).**

| Option | What it gives | Cost | Weakness |
|---|---|---|---|
| C1. Solo-first shared world, said plainly | Honest scope; design effort goes where the player is | S | A smaller promise |
| C2. Build the social game early | The design's best social ideas, tested | L | Not achievable before the core is proven |
| C3. Small private universes for groups of friends | Humans without a mass population | M–L | Set aside under D17 for splitting a small population; I would reopen it only if a population never forms |

C1.

## 10. Validation experiments

1. **The paper Ruler's Desk, one evening** (the removed playtest file, unchanged, plus one question: "what were you trying to achieve?"). *Would change my mind on H1:* the owner wanting the next visit across a dozen visits with nothing but reactive items.
2. **A paper first three days with someone who has not read the design.** After ten minutes, ask what the game is about. *Would change my mind on CD-7 and recommendation 2:* an unprompted answer that mentions old news, standing orders or distance.
3. **The share table on any candidate layout** (my script, extended with the real catalogue). *Would change my mind on recommendation 5:* a layout where the 40-minute neighbour already yields a light-bound share above about 10% of decisions.
4. **The MVP tags of recommendation 10.** *Would change my mind on CD-1's wider claim:* at the Pale, light taking the decision away in a large majority of situations the player would otherwise have caught, and the owner naming those as the best moments.
5. **Three one-paragraph descriptions** (light delay first; rule by letter first; a relaxed 4X first) shown to a handful of people from audiences (a) and (b). *Would change my mind on the framing:* the light-delay paragraph drawing more questions and no disappointment once the first month is described honestly.

## 11. Scorecard

| Dimension | Score | Rationale | Confidence |
|---|---|---|---|
| Game identity | 3 | A distinctive concept that can be said in a sentence, held back by pillars that are constraints, an "MMO" label the plan cannot support and a headline mechanic absent from month one. | Medium |
| Originality | 4 | The seat, words against deeds and the stamped report are new in combination as far as I know; the originality is back-loaded behind a conventional first month. | Medium |
| Core gameplay loop | 2 | Only the reactive half is specified; 5.2 and most of 6 are empty; nothing has been played. | High |
| Player agency | 2 | Fifteen responses and a matrix of standing answers; the decisions that would make a ruler are all open, and delegation is required to match the player. | Medium |
| Long-term progression | 2 | Ages, honours and milestones are named and undefined; no growth in kind; the solo game empties after its first conquest. | Medium |
| Strategic depth | 2 | The burn triangle is real depth; the rest waits on the catalogue and on aims that do not exist yet. | Low |
| Onboarding | 2 | A plausible first-day timeline with its content open and no test planned. | Medium |
| Respect for player time | 3 | The best-defended intent in the document; near-home attendance still pays (CD-11). | Medium |
| MVP effectiveness | 2 | It tests the far game's reactive half on its author, with no first month, no aim and a Pale that nothing from Home can reach in the time. | Medium |

## 12. Disagreements I expect

- **"The gradient is the tutorial; do not rush it."** The strongest form: D23's seconds, then minutes, then hours teaches the central idea with no invented rule, and old light shown on day one by presentation is a costume. My answer: a lesson delivered in week six reaches only those still there.
- **"Light delay is meant to be invisible; fairness is felt as the absence of grievance."** I half agree, and CD-1 says so. Then the game should not be introduced by it.
- **"Digest-first is right for a five-minute visit, and operations add a screen."** True. I would open the digest on the player's own operations, not add a place to go.
- **"An aim in the MVP and a paper test are scope creep against D30."** The strongest form: every addition delays the only real test. My answer: the paper evening delays nothing, and an MVP with no aim tests a game nobody proposes to ship.
- **"Solo-first gives up the social design that has to be built in from the start."** The server boundary and D15 are untouched by the label; only the order of design effort changes.
- **"A first prize two light-hours out gives a newcomer a three-week supply line."** Correct, and it is why I rank the layout change below the change of description.
