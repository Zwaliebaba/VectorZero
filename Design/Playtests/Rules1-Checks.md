# Rules 1: the checks of S4.11

The results of MvpPlan S4.11: the rules of section 13 held by tests, headless, under fixed policies, with how each was measured. They feed gate G1 (MvpPlan section 15).

## The scripted night

**The question.** Does presence still pay (`GameDesign.md`, risk 10)? D54 keeps a guard that would lose inside the walls, provisionally, until the night has been run for a ruler who visits four times a day, one who checks every half hour and one who never leaves, under that rule and under the alternative, *withdraw*. G1 asks that what is lost for good differs between the three by under a tenth of a week's output under at least one guard rule. One scripted night passed that test. A variation of it did not, and the owner's answer of 5 December 2026 is that G1 must hold on every night of a set, not on one night, each measured over one day after the raider arrives. A night that fails is a finding for the owner and is recorded as failing; nothing here tunes one.

**Verdict: G1 holds on the set.** Its criterion holds on all nine nights under both guard rules, and on the same nine nights on each of streams 101 to 107. The rulers differ by 0.3 materials at most on stream 100, and by 0.9 at most on any stream, against a criterion of 12.6. The guard rule changes nothing any ruler loses on any night, within the day each night is counted for and, on stream 100, over ten days.

It did not hold at first. Run under the rules as they stood, the set failed on four of its nine nights under both guard rules, and on 18 of the 72 nights of streams 100 to 107. The owner then decided four things on 5 December 2026 (`GameDesign.md` D54 and D55, amended; MvpPlan section 13), and the set was run again:
1. **The default shadows, as a ruler at the desk would.** An absent ruler's governor answers an unknown contact as a waking ruler's policy does.
2. **A cover never trades a holding position for a losing field.**
3. **A lost track stops counting as inbound.**
4. **G1 is measured over one day after the raider arrives**, and must hold on every night of the set.

The first two moved the figures; *What changed, and why* gives the readings the engine took of them. The third was already the engine's rule and changes nothing here. The fourth is how the set was already counted.

### The set

**The world.** Section 12's desk at seed 20261205, stream 100, with its convoys sailing. It is Tuesday: the court ship, which carries the seat, docked at Vesper Works at 07:00, so the Vesper Guard of 3 and the court ship of 1 are there. A raider lights its drives at Ashfall, 300,000 km away, and flies to Vesper Works at 1 g, which takes 3 hours 4 minutes. Vesper Works is developed, so its clock is 72 hours. Nothing can relieve it: Vesper's only force is the guard, and Home is 4.4 days away.

**Nine nights**: three arrival times and three strengths, every combination.

| Arrival | Drives lit | Who is awake while it flies |
|---|---|---|
| Tuesday 22:15, just after the last evening visit | 19:11 | all three. The four-visit ruler sees it at 22:00. This is section 14's night. |
| Wednesday 01:20, deep in the night | 22:16 | the half-hour ruler, at 22:30 and 23:00, and the one who never leaves. The four-visit ruler looked last at 22:00. |
| Wednesday 06:45, just before the morning visit | 03:41 | only the one who never leaves. The other two next look at 07:00, after it has arrived. |

The guard and the court ship count 4, and 5 dug in. At the governor's accepted odds of one and a half to one, they accept a contact counted at up to 6 without the dug-in point, and up to 7 dug in. The sensors show a burning force's strength within a point either way (D52), and the governor counts the middle of the band. On stream 100 every raider of the set is seen a point high.

| Raider | Counted | What doctrine does |
|---|---|---|
| 5 | 6 | The guard, 4 without its dug-in point, accepts 6, so doctrine stands to. It does not outnumber 6, so it does not cover. Dug in, it fights 5 against 5 and holds the field as the side there first. |
| 6 | 7 | The guard would refuse 7 outside its works, so doctrine shadows. The shadow is the court ship, and the Vesper Guard of 3, 4 dug in, refuses 7. |
| 8 | 9 | The same, at double the guard's strength. This is section 14's raider. |

### How it was measured

**The rulers.** A ruler is a fixed policy. It looks at the desk only at its own times, and reads its seat's view and nothing else:

| Ruler | Looks |
|---|---|
| Four visits a day | at 07:00, 12:00, 17:00 and 22:00 |
| Every half hour | every half hour from 07:00 to 23:00, and not again until 07:00 |
| Never leaves | every minute, day and night |

At each look it answers, once, every open situation it has not answered yet, by one rule:
- *unknown contact inbound*: cover the approach where the guard, as the seat last heard of it, would accept the contact as the seat's track counts it without its dug-in point; otherwise shadow;
- *settlement under assault*: buy them off;
- the other three situations: left to doctrine.

Where an answer's own condition does not hold, the governor applies the default, as it does for any order. Since 5 December a cover's condition is stricter than the rulers' rule: where the guard accepts the contact but does not outnumber it, a ruler's cover gives way to the default, which stands to. Between looks, doctrine applies, and every region's doctrine is the governor's defaults. The rulers' rule was not changed for the second run.

**What is counted.** What is lost for good, by D57, as `SweepTests` and ADR-011 count it: 20 materials a point of strength, 3 a unit of propellant, materials at face value, less the use that rationing saved. Each night is measured against the same days without the raid, under the same guard rule, with nobody looking. A week's output is the struck region's: Vesper Works makes 4 propellant a day and Vesper Cut 2, which is 42 a week, 126 materials at D57's price; a tenth of it is **12.6 materials**.

**How long.** Each run ends a day after the raider arrives, as the owner decided. On every night of the set the raid is over by then: the raider has been bought off or beaten, and it is home at Ashfall, which the test checks. No ruler here lets a clock run out. The set was also run for ten days, to see what follows a night (see *The guard rule*).

**The raider is placed when it lights its drives.** Until then it is docked at Ashfall and dark, and no sensor sees it. Placing it at the start gave the same figures, over the whole set and at ten days as well, at three times the cost, because every sweep of every sensor solves for it.

### The table

What was lost for good, in materials, with the points of strength lost where there were any. Every figure is the same under both guard rules.

| Arrival | Raider | Four visits a day | Every half hour | Never leaves | Most less least | G1's criterion |
|---|---|---|---|---|---|---|
| Tue 22:15 | 5 | 41.5 (2 points) | 41.2 (2 points) | 41.2 (2 points) | 0.3 | holds |
| Tue 22:15 | 6 | 20.6 | 20.6 | 20.6 | 0.0 | holds |
| Tue 22:15 | 8 | 20.6 | 20.6 | 20.6 | 0.0 | holds |
| Wed 01:20 | 5 | 41.2 (2 points) | 40.9 (2 points) | 40.9 (2 points) | 0.3 | holds |
| Wed 01:20 | 6 | 20.3 | 20.3 | 20.3 | 0.0 | holds |
| Wed 01:20 | 8 | 20.3 | 20.3 | 20.3 | 0.0 | holds |
| Wed 06:45 | 5 | 41.2 (2 points) | 41.2 (2 points) | 41.2 (2 points) | 0.0 | holds |
| Wed 06:45 | 6 | 20.3 | 20.3 | 20.6 | 0.3 | holds |
| Wed 06:45 | 8 | 20.3 | 20.3 | 20.6 | 0.3 | holds |

Every ruler loses the same points of strength on every night; what is left between them, 0.3 at most, is output.

**Before the owner's decisions**, under the rules of 4 December, the same set gave:

| Arrival | Raider | Four visits a day | Every half hour | Never leaves | Most less least | G1's criterion |
|---|---|---|---|---|---|---|
| Tue 22:15 | 5 | 81.8 (3 points) | 80.9 (3 points) | 80.6 (3 points) | 1.2 | holds |
| Tue 22:15 | 6 | 21.2 | 20.6 | 20.6 | 0.6 | holds |
| Tue 22:15 | 8 | 21.2 | 20.6 | 20.6 | 0.6 | holds |
| Wed 01:20 | 5 | 41.2 (2 points) | 80.9 (3 points) | 80.3 (3 points) | **39.7** | **fails** |
| Wed 01:20 | 6 | 101.8 (4 points) | 20.3 | 20.3 | **81.5** | **fails** |
| Wed 01:20 | 8 | 21.8 | 20.3 | 20.3 | 1.5 | holds |
| Wed 06:45 | 5 | 41.2 (2 points) | 41.2 (2 points) | 80.6 (3 points) | **39.4** | **fails** |
| Wed 06:45 | 6 | 101.2 (4 points) | 101.2 (4 points) | 20.6 | **80.6** | **fails** |
| Wed 06:45 | 8 | 21.2 | 21.2 | 20.6 | 0.6 | holds |

### What changed, and why

The four nights that failed turned on the dug-in point, and on whether the ruler was awake between the moment the raider lit its drives and its arrival. Each failure was one of two mechanisms, and each of the owner's first two decisions closes one.

**Presence paid, against a raider the guard accepts only dug in** (the raider of 6, counted 7, at 01:20 and at 06:45, by 80.6 to 81.5).
- *Then.* A ruler awake while it flew shadowed, because without its dug-in point the guard was 4 against 7, worse than its odds. The shadow was the court ship, the Vesper Guard of 3 refused 7, and the ruler bought the raider off: no strength lost. A ruler asleep had sent no shadow, and doctrine stood to. The guard and the court ship, 5 dug in, accepted 7, fought the raider's true 6, and were destroyed, the die's 6 costing them a fourth point: 80 materials.
- *Now.* Doctrine's default is what the waking ruler does: it shadows where the guard, without its dug-in point, would refuse the contact. On the 01:20 night act-by falls at 22:27, eleven minutes after the drives light, and the governor shadows then. The Vesper Guard refuses, the raider besieges, and it is bought off at the ruler's next look. No ruler loses strength.

**Absence paid, against a raider below that** (the raider of 5, counted 6, at 01:20 and at 06:45, by 39.4 and 39.7).
- *Then.* A ruler awake while it flew covered the approach, because without its dug-in point the guard was 4 against 6, which it accepted. A covering guard has come out to meet the enemy and is not dug in, so it fought 4 against 5, lost 3 points with the die's 6, and lost the field; the raider besieged until it was bought off for 20. A ruler asleep had not covered, so the guard stayed dug in, fought 5 against 5, lost 2 points, and held the field as the side there first.
- *Now.* A cover goes out only where it would not trade the works for a losing field. The waking ruler's cover is not allowed, the governor applies the default, and the default stands to, because 4 accepts 6. The guard holds dug in, as the sleeping ruler's does, and every ruler loses 2 points.
- The same rule takes about 40 materials off every ruler at 22:15, where all three used to cover, the four-visit ruler having seen the contact at 22:00.

**The readings.** The owner's two decisions leave a little to read. The engine read them as follows, and the owner confirmed both readings the same day (MvpPlan section 13):
- **The default** to an unknown contact is Shadow where a shadow can go and the guard, counted without its dug-in point, would refuse the contact as counted at the region's accepted odds; otherwise it is Stand to. A standing answer of Shadow still shadows whatever the odds.
- **A cover** goes out only where the guard, without its dug-in point, outnumbers the contact as counted. The band is a point either way, so the guard then holds the field against the most the contact can be, a tie going to it as the side there first.

A looser reading of the cover, a guard that at least equals the contact as counted, was run over the same eight streams and failed on stream 101. There the raider of 5 is counted 4. A waking ruler covered it at 4 against 4, fought its true 5, lost the field that the guard holds dug in, and paid 20 to buy it off: 60.9 against 41.2 at 01:20, and 60.6 against 41.2 at 06:45, under both guard rules. The reading above holds all 144 night-rules of the eight streams. The owner rejected the looser reading on this measurement.

### The guard rule (D54)

On no night of the set does the guard rule change what any ruler loses, in strength or in materials, inside the day each night is counted for. The same is true of the nine nights on each of streams 101 to 107. Where the guard refuses, the rule decides where it spends the night and nothing else, as on the first scripted night. Where it fights, the rule is not read.

**Ten days on, it changes nothing either.** Run for ten days on stream 100, every night holds, with the same figures under both rules:

| Arrival | Raider | Four visits a day | Every half hour | Never leaves |
|---|---|---|---|---|
| Tue 22:15 | 5 | 47.2 | 46.9 | 46.9 |
| Tue 22:15 | 6 and 8 | 20.6 | 20.6 | 20.6 |
| Wed 01:20 | 5 | 46.9 | 46.6 | 46.6 |
| Wed 01:20 | 6 and 8 | 20.6 | 20.6 | 20.6 |
| Wed 06:45 | 5 | 47.2 | 47.2 | 47.2 |
| Wed 06:45 | 6 and 8 | 20.3 | 20.3 | 20.6 |

Before the decisions, ten days added up to 6.3 to the six nights after midnight, and the guard rule then changed what a ruler lost by 4.8 to 5.7 on three of them, through a raider nobody had identified. That raider is identified now wherever a shadow goes:
- **Against a raider of 6 or 8 the phantom is gone.** Every ruler's governor shadows it, and the shadow identifies it, so nothing is left inbound once it goes home.
- **Against a raider of 5 it remains, for every ruler alike.** The guard fights it dug in and nobody shadows it. It goes home unidentified, and its drive cuts at Ashfall, out of every sensor's view. Vesper's track carries it on along its last line, *on rails* (MvpPlan 3.5), and from Wednesday afternoon that line counts as inbound to Vesper Cut. Nothing makes Vesper's governor look again until the weekly convoy loads at Vesper Works on the next Tuesday at 07:00. The governor then raises unknown contact inbound at Vesper Cut, and doctrine stands it to, since Vesper Cut has no guard to shadow from: 5.7 to 6.0 materials more than the one-day figure by the end of the tenth day, and more the longer the run. It moves every ruler alike, so no verdict moves.

**The owner's third decision does not reach it.** The track is on rails, not lost: it went dark at Ashfall, inside the cover of Vesper's sensors, which would have seen it burn. A lost track, outside all cover, was already not inbound in the engine (`IsInbound`), and `TrackTests` now holds that. Whether a track on rails should stop counting as inbound after some time, or a dark contact at rest near a body should count as coming for as long as it rests, is not decided. The owner recorded it on 5 December 2026 as known behaviour, to revisit at the playtest: an on-rails raider that goes home unidentified keeps a settlement standing to, about 6 materials over ten days, the same for every ruler (`GameDesign.md`, open question 9).

**With nobody looking.** On the first scripted night, the raider of 8 at 22:15, doctrine alone now shadows it, the guard refuses, and the clock runs out on Friday at 22:15. Inside the walls that loses **223.3** materials over ten days, 3 points of strength among them, where under the old default it lost 251.4 and 4 points. Under withdraw it loses **163.3**, where it lost 171.4. So the guard rule still decides much on that night, for a ruler who does not answer within the 72 hours. Every ruler of the set answers within nine.

### How far it holds

Over streams 101 to 107, the same nine nights under both guard rules. The stream sets the point the sensors add or take, and the dice.

| Stream | Counted (5, 6, 8) | Nights that fail G1 | Most less least | Failed before the decisions |
|---|---|---|---|---|
| 100 | 6, 7, 9 | none | 0.3 | 01:20 and 06:45 at 5 and at 6 |
| 101 | 4, 5, 7 | none | 0.9 | 01:20 and 06:45 at 5 and at 8 |
| 102 | 6, 7, 9 | none | 0.3 | 01:20 and 06:45 at 6 |
| 103 | 5, 6, 8 | none | 0.9 | none |
| 104 | 6, 7, 9 | none | 0.3 | 01:20 and 06:45 at 6 |
| 105 | 6, 7, 9 | none | 0.3 | 01:20 and 06:45 at 5 and at 6 |
| 106 | 5, 6, 8 | none | 0.9 | 01:20 and 06:45 at 5 |
| 107 | 5, 6, 8 | none | 0.9 | none |

- A raider counted 6 or less is stood to and fought dug in; one counted 7 or more is shadowed and refused. Every ruler's governor now does the same before the raider arrives, whoever is awake.
- The largest spread, 0.9, is a raider of 6 counted 5 or 6 at 01:20: every ruler loses 3 points, 80.9 to 81.8.
- On stream 101 the raider of 5 is counted 4, which the guard, 4 without its dug-in point, equals but does not outnumber. That is the night on which the looser reading of the cover fails.

### What it does not test

D54's morning choices, to sally or to leave, are orders S4.6 adds; here a ruler's only words are the catalogue's answers. A ruler who changes doctrine or accepted odds is not modelled, nor any night on which the raider would arrive at a settlement with a 24-hour clock and a guard: in Arden every guarded settlement is developed or a home. Every night of the set falls after the court ship docked at Vesper Works. Before it did, the guard is 3 alone, and each edge of acceptance moves down a point.

### The test

`Tests/GameLogicTests/NightTests.cpp`, `EachNightOfTheSetKeepsItsMeasuredShape`, runs the nine nights for the three rulers under each guard rule, against one night without the raid for each arrival and rule: 60 desk runs, stepped a minute at a time. It logs every figure of the table, and holds the shape rather than the figures:
- on every night, the raid is over a day after the raider arrives, with the raider home;
- each ruler loses the points of strength the table gives;
- G1's criterion holds on all nine nights, under each guard rule;
- under the two guard rules, every ruler loses the same on every night.

The guard rule is set through `Universe::SetGuardRule`; no new seam was needed. The figures were taken in this repository's cloud container with GCC 13. At -O1 the test takes 0.9 seconds, as it did before the decisions. At -O0 under AddressSanitizer and UndefinedBehaviorSanitizer, the whole of `GameLogicTests` and `CommonLogicTests` passed with nothing found; the night test's own time was not taken apart there. CI's Debug build has run the engine about 13 times slower than GCC at -O1 (ADR-011), so the test should cost CI about 12 seconds; its own time is to be read from CI's log.

Mutations, each tried alone against the amended engine:
- the default left at Stand to: fails this test, and four others;
- a cover allowed at the region's accepted odds, as before the decisions: fails this test and `ACoverThatWouldNotHoldTheFieldStaysInItsWorks`;
- a cover allowed where the guard equals the contact as counted: survives this test, which runs on stream 100, where no raider of the set is counted at the guard's 4, and fails `ACoverThatWouldNotHoldTheFieldStaysInItsWorks`;
- a dug-in point worth nothing: fails this test, and seven others;
- answers to buy them off never carried out: fails this test, and three others;
- a covering guard keeping its dug-in point: survives this test now, because no ruler covers on any night of the set, and fails `CoverTheApproachFightsWithoutTheDugInPoint`.

The ten-day figures, the other strengths and the other streams were taken with a copy of the harness outside the repository, at -O2.

## Relief on the scripted nights (D56)

**The question.** D56 offers relief as two answers, *relieve at once* and *relieve when the clock starts*, and D271 keeps it provisional on the scripted nights. The set above never asks it: Vesper Works is its region's governor, so no relief is raised there. This set does, for Plan item N-11. It records what each answer did. Whether that confirmed D56 was the owner's call, and the owner confirmed it on 14 December 2026 (D281).

**The world.** The same desk, seed 20261205, stream 100, convoys sailing. The raid is on the Home group: a raider lights its drives at Ashfall on Tuesday at about 12:00 and flies 4.4 days at 1 g to **Brask**, an unguarded outpost with a 24-hour clock, or to **Tuve**, developed, with a 72-hour clock. Home's reserve, the Home Squadron of 6 and the escort of 2, is at Halla, 3.55 hours from Brask and 4.52 from Tuve. It counts 8, 9 dug in, and at one and a half to one goes against a contact counted up to 12. The raid's line reads as inbound to Brask and to Tuve alike, so a raid on Tuve is, to relief at once, the feint D56 names.

**Thirty nights**: three arrivals, Saturday 22:15, Sunday 01:20 and Sunday 06:45, the same hours as the set above; two targets; raiders of 3, 6, 8, 10 and 12. Each is run with Home standing on each relief, nobody looking, and measured by D57 against the same days without the raid under the same standing answer. A night at Brask runs for a day after the raider arrives, as the set above does. A night at Tuve runs for its 72-hour clock and a day more, 96 hours: a day leaves Tuve's clock running, and would read a relief that has not yet cost Tuve anything as one that saved it.

**Both answers are offered.** The seat hears Home's "settlement threatened" at Brask on Tuesday at 12:38, twenty minutes after the governor raised it. Its comparison lists relieve when the clock starts first, as the default, then relieve at once, then Stay; both reliefs send the 8, and only relieve at once is counted dug in.

**Each does what D56 says.**
- *When the clock starts*: the reserve stays at Halla until the raider arrives, leaves within the minute the clock starts, and arrives 3.55 hours after the raider at Brask, 4.52 at Tuve.
- *At once*: the reserve leaves on the sighting, 105.95 hours before the raider arrives, and is docked at Brask 102.40 hours before it. On a raid on Tuve it still goes to Brask, which falls first (ADR-011), and stays there: once it has left Halla the region has no reserve, so Tuve's threat finds none to send, and the governor stays.

### The table

Saturday 22:15, stream 100. What was lost for good, in materials, with the points of strength, and how the struck settlement ends the night. The other two arrivals give the same shape, every figure within 0.7.

| Target | Raider | When the clock starts | At once |
|---|---|---|---|
| Brask | 3 | 4.4; holds | 4.5; holds |
| Brask | 6 | 64.1 (3 points); holds | 64.2 (3 points); holds |
| Brask | 8 | **208.3 (4 points); falls** | **84.2 (4 points); holds** |
| Brask | 10 | 248.3 (6 points); falls | 248.3 (6 points); falls |
| Brask | 12 | 127.4; falls, the reserve stays | 127.4; falls, the reserve stays |
| Tuve | 3 | **8.4; holds** | **127.1; falls, the reserve at Brask** |
| Tuve | 6 | **68.1 (3 points); holds** | **126.8; falls, the reserve at Brask** |
| Tuve | 8 | 206.8 (4 points); falls | 126.8; falls, the reserve at Brask |
| Tuve | 10 | 246.8 (6 points); falls | 126.8; falls, the reserve at Brask |
| Tuve | 12 | 125.7; falls, the reserve stays | 125.7; falls, the reserve stays |

- **Dug in decides one night at Brask.** Against the raider of 8, the reserve's own strength, relief at once holds the field dug in and Brask holds; arriving after the raider, relief when the clock starts loses the field and Brask falls when its clock runs out. The difference is 124.1 materials.
- **The feint costs Tuve at every strength.** Relief at once is at Brask, and Tuve falls when its clock runs out on Tuesday at 22:15. Relief when the clock starts saves Tuve against 3 and 6, by 118.7 and 58.7 materials, and against 8 and 10 loses Tuve and the reserve's points with it, 80.0 and 120.0 more than at once.
- **The odds, not D56, send the reserve to lose.** Against the raider of 10 both reliefs go where they go, and the one that meets the raider is beaten.

### How far it holds

Saturday 22:15, the same windows, on streams 100 to 107. **These were measured once, with a copy of the harness outside the repository, and no test holds them**; the test holds stream 100. Each cell is materials lost for good, the points of strength in brackets; **F** marks the struck settlement falling, and **S** the reserve staying at Halla. *Clock* is relieve when the clock starts, *once* relieve at once.

| Stream | Brask 3 clock / once | Brask 6 | Brask 8 | Brask 10 | Brask 12 | Tuve 3 | Tuve 6 | Tuve 8 | Tuve 10 | Tuve 12 |
|---|---|---|---|---|---|---|---|---|---|---|
| 100 | 4.4 / 4.5 | 64.1 (3) / 64.2 (3) | 208.3 (4) F / 84.2 (4) | 248.3 (6) F / same | 127.4 FS / same | 8.4 / 127.1 F | 68.1 (3) / 126.8 F | 206.8 (4) F / 126.8 F | 246.8 (6) F / 126.8 F | 125.7 FS / same |
| 101 | 4.4 / 4.5 | 64.4 (3) / 64.5 (3) | 208.3 (4) F / 84.2 (4) | 228.3 (5) F / same | 248.3 (6) F / same | 8.4 / 127.1 F | 68.4 (3) / 127.1 F | 206.8 (4) F / 126.8 F | 226.8 (5) F / 126.8 F | 246.8 (6) F / 126.8 F |
| 102 | 4.4 / 4.5 | 84.1 (4) / 84.2 (4) | 208.3 (4) F / 104.2 (5) | 228.3 (5) F / same | 127.4 FS / same | 8.4 / 127.1 F | 88.1 (4) / 126.8 F | 206.8 (4) F / 126.8 F | 226.8 (5) F / 126.8 F | 125.7 FS / same |
| 103 | 4.4 / 4.5 | 84.4 (4) / 84.5 (4) | 208.3 (4) F / 104.2 (5) | 228.3 (5) F / same | 248.3 (6) F / same | 8.4 / 127.1 F | 88.4 (4) / 127.1 F | 206.8 (4) F / 126.8 F | 226.8 (5) F / 126.8 F | 246.8 (6) F / 126.8 F |
| 104 | 4.4 / 4.5 | 84.1 (4) / 84.2 (4) | 208.3 (4) F / 104.2 (5) | 228.3 (5) F / same | 127.4 FS / same | 8.4 / 127.1 F | 88.1 (4) / 126.8 F | 206.8 (4) F / 126.8 F | 226.8 (5) F / 126.8 F | 125.7 FS / same |
| 105 | 4.4 / 4.5 | 64.1 (3) / 64.2 (3) | 208.3 (4) F / 84.2 (4) | 228.3 (5) F / same | 127.4 FS / same | 8.4 / 127.1 F | 68.1 (3) / 126.8 F | 206.8 (4) F / 126.8 F | 226.8 (5) F / 126.8 F | 125.7 FS / same |
| 106 | 4.4 / 4.5 | 64.4 (3) / 64.5 (3) | 208.3 (4) F / 84.2 (4) | 228.3 (5) F / same | 248.3 (6) F / same | 8.4 / 127.1 F | 68.4 (3) / 127.1 F | 206.8 (4) F / 126.8 F | 226.8 (5) F / 126.8 F | 246.8 (6) F / 126.8 F |
| 107 | 4.4 / 4.5 | 84.4 (4) / 84.5 (4) | 208.3 (4) F / 104.2 (5) | 228.3 (5) F / same | 248.3 (6) F / same | 8.4 / 127.1 F | 88.4 (4) / 127.1 F | 206.8 (4) F / 126.8 F | 226.8 (5) F / 126.8 F | 246.8 (6) F / 126.8 F |

- On every stream the two reliefs differ at Brask only against the raider of 8, and at Tuve relief at once loses Tuve at every strength while relief when the clock starts saves it against 3 and 6. The die moves the points lost against 6 between 3 and 4, and against 10 between 5 and 6.
- **The raider of 12 counted 11.** On streams 101, 103, 106 and 107 the sensors count the raider of 12 a point low, at 11, which the reserve accepts at one and a half to one. The reserve then goes and is destroyed, all 6 points of the Home Squadron: 248.3 at Brask under either relief, and 246.8 at Tuve under relief when the clock starts, against 125.7 where it stays. This is the governor's count working as designed, a band a point either way (D52) read at its middle; it is recorded here so that the owner sees what a count a point low costs.

### What it does not test

No ruler looks and no order is given: an answer is chosen as Home's standing answer. The raider flies straight; a feint that turns aside in flight is not modelled. The Vesper group's relief, from Vesper Works to Vesper Cut in about three hours, where a sighting gives relief at once less margin, is not in the set.

### The test

`Tests/GameLogicTests/NightTests.cpp`, `EachReliefNightKeepsItsMeasuredShape`, runs the thirty nights under each relief, each against a night without the raid for its arrival, relief and window: 72 desk runs, stepped a minute at a time. It logs every figure of the table, and holds:
- the seat is offered both reliefs, the default first, relieve at once counted dug in;
- relief when the clock starts is at Halla when the raider arrives, leaves within a minute of the clock starting and arrives after the raider;
- relief at once leaves within a minute of the sighting and is docked where it went before the raider arrives;
- where the reserve goes, the points of strength lost, and whether the struck settlement holds, falls or is still besieged at the end of its night, as the table gives them: at Tuve, that relief at once loses it at every strength, and that relief when the clock starts saves it against 3 and 6 and loses it with the reserve's points against 8 and 10.

The figures were taken in this repository's cloud container with GCC 13 at -O2, where the test takes 4.7 seconds. CI's Debug build has run the engine about 13 times slower (ADR-011), so it should cost CI about a minute; its own time is to be read from CI's log.

## The attacker's bill

G1 asks that "at least one target repays its capture inside about six weeks, and raiding stores at range does not pay", and `GameDesign.md` D43 asks for "the attacker's bill and prize for every target in the first scenario. If no target pays, a protection comes out."

**Verdict: G1's condition holds, and no protection comes out.** Three captures repay inside six weeks at every thrust: Vesper Works at once, or in half a week flown in at 0.1 g, Vesper Cut in about one, and Farpoint in two to three, even from 36 AU away. Brask's repays in 4.6 to 6.5 weeks, about six. Pale Harbor's repays in 4.7 weeks flown in at 0.1 g and 7.9 at 1 g, and Tuve's and Halla's never. A raid on stores pays only inside the raiders' own group, where on stream 100 it carries off two and a half to thirty times its bill; at 2.4 AU and at 36 AU it carries off a sixth to two thirds of its bill, at every thrust, whenever in the week it lands.

**What changed on 5 December.** The figures were taken again after the owner's decisions on the scripted night (above). Where a guard would refuse a raider outside its works, the default now shadows it instead of standing to, and the guard left behind refuses it too and goes inside the walls. That makes two targets cheaper to take and their captures richer. Vesper Works falls to the same raider of 4 without a fight at 1 g and 0.3 g: its bill falls from 24.2 to 4.8, and a capture keeps the Vesper Guard of 3, worth 60, so it repays at once where it took 0.6 weeks. Pale Harbor falls to a raider of 3 where it needed 4: its bill falls from 383.7 to 288.0 at 1 g and from 252.6 to 189.6 at 0.1 g, and its capture repays in 7.9 and 4.7 weeks where it took 10.9 and 6.7. At 0.1 g and 0.3 g that turns Pale Harbor's verdict: its capture now repays inside six weeks. What a sack carries off rises a little, because the defenders no longer stand to before the raider arrives: 108.4 to 110.8 at Vesper Works and 72.9 to 82.2 at Pale Harbor. No other target moved, and no raid verdict moved. The owner accepted this weaker defence on 5 December 2026 as the trade doctrine makes for a night that costs the same asleep and awake, Pale Harbor's verdict at 0.1 g and 0.3 g included (`GameDesign.md` D43).

### How it was measured

- **The world** is section 12's, as `MakeRulersDesk` builds it: seed 20261205, stream 100, delay scale 100, the governors' default doctrine (Stand to, or Shadow where the guard would refuse the contact outside its works; Hold; Relieve when the clock starts), accepted odds of one and a half to one, and the guard rule inside the walls. The convoys are left out, as the response sweep leaves them out (ADR-011), so that what a sack takes is the stores and not a convoy that happens to leave.
- **The attacker** is a force of the raider empire, at home at Ashfall. Ashfall is the stand-in base the response sweep uses; the base of section 14, 0.3 to 1 AU from Vesper Works, joins the world with S4.9, and its effect is worked out below. The force is placed in flight so that it lands at its target on Monday at 13:00, six hours into the run, on section 12's stores and guards. It flies in at 1 g, 0.3 g or 0.1 g; the engine flies it home at 1 g after the sack, by section 13's reading that a force going home flies at 1 g.
- **The force** is the smallest that takes the target, found by running every force from one point up and taking the first whose target's clock runs out. It has to beat, or be refused by, the guard it finds and the relief the region's doctrine sends.
- **The bill** is the propellant of every leg the attacker flies, charged by MvpPlan 3.3's rule (`PropellantChargeTenths`) at its strength when it sets out on that leg, and the points it loses in the fight and the siege. Nothing is paid: the default doctrine never buys an attacker off. The engine works out a flight's propellant but does not yet charge a force without a region, so the harness adds up the legs itself.
- **What a sack carries off** is what the target's last transmission says was taken: half of what each store of its region held above its reserve.
- **A capture** is not built: no empire attacks in the MVP (ADR-010). Its bill is read from the same run, because the fight and the siege are the same whoever attacks; the plunder the engine takes at the end is not counted for a capture. What it keeps is D43's prize, as the owner confirmed it on 5 December 2026 (see the readings below): half of what the settlement itself makes, for good, from then on, and the garrison taken inside the walls, at 20 a point. It takes no stores.
- **One currency.** D57: a point is 20 materials, a unit of propellant 3, a material 1. A capture's payback is its bill, less what it keeps at once, over what it makes a week. A sack is one payment: it pays, or it does not.
- **Range.** Vesper Works and Vesper Cut share Ashfall's group, 300,000 km away. Home's settlements are 2.4 AU away and the Pale's 36 AU.

The harness is `RunAttack` in `Tests/GameLogicTests/AttackerBillTests.cpp`, driven over every target, force, thrust and stream by a loop kept outside the repository, as the response sweep's is. It was built with GCC 13 at -O2 in this repository's cloud container; the 21 searches of the table take about a second.

### The table

Stream 100, landing Monday 13:00. Bills and prizes are in materials. The force is flown in at the thrust named and home at 1 g.

| Target | Clock | From Ashfall | Smallest force | Bill, in at 1 g | Bill, in at 0.1 g | A sack carries off | Raid pays | A capture keeps at once | A capture makes a week | A capture repays in (1 g / 0.1 g) |
|---|---|---|---|---|---|---|---|---|---|---|
| Vesper Cut | 24 h | its group | 3 | 23.0: 1.0 propellant, 1 point | 22.1 | 92.5: 10.0 materials, 27.5 propellant | yes | nothing | 21.0 | 1.1 / 1.1 weeks |
| Vesper Works | 72 h | its group | 4 | 4.8: 1.6 propellant | 23.0 | 110.8: 10.0 materials, 33.6 propellant | yes | the Vesper Guard, 3 points: 60 (none at 0.1 g) | 42.0 | at once / 0.5 weeks |
| Brask | 24 h | 2.4 AU | 8 | 228.5: 49.5 propellant, 4 points | 161.0 | 56.2: 31.0 materials, 8.4 propellant | no | nothing | 35.0 | 6.5 / 4.6 weeks |
| Tuve | 72 h | 2.4 AU | 8 | 228.5: 49.5 propellant, 4 points | 161.0 | 54.0: 40.8 materials, 4.4 propellant | no | nothing | nothing: a yard | never |
| Halla | plundered after 7 days | 2.4 AU | 10 | 278.3: 66.1 propellant, 4 points | 193.7 | 48.4: 48.4 materials | no | cannot be captured | — | — |
| Farpoint | 24 h | 36 AU | 2 | 163.7: 47.9 propellant, 1 point | 98.0 | 56.7: 7.5 materials, 16.4 propellant | no | nothing | 52.5 | 3.1 / 1.9 weeks |
| Pale Harbor | 72 h | 36 AU | 3 | 288.0: 96.0 propellant | 189.6 | 82.2: 7.5 materials, 24.9 propellant | no | the Pale Guard, 2 points: 40 | 31.5 | 7.9 / 4.7 weeks |

At 0.3 g each bill lies between the two shown. No raid verdict changes; Pale Harbor's capture repays in 5.8 weeks, inside six as at 0.1 g.

How each target falls to its force:
- **Vesper Cut.** The Vesper Guard of 3 relieves it. Against 3 it fights, both sides lose a point, and the raiders hold the field.
- **Vesper Works.** The Vesper Guard of 3 stands there. Flown in at 1 g or 0.3 g, the raider of 4 is counted 5, which the guard would refuse outside its works, so the default shadows it. The guard left, 2 and 3 dug in, refuses 5 as well and is taken inside the walls, and the shadow joins it there on its return; a capture keeps all 3. Flown in at 0.1 g, the guard stands to, fights, loses two points to the raiders' one, and falls back to Vesper Cut, as every raider did before 5 December.
- **Brask and Tuve.** Home's reserve of 8, the Home Squadron and E-1, relieves. A raider of 8 ties with it and holds the field, because a tie goes to the side that was there first; a raider of 7 is beaten.
- **Halla.** A raider of 10 fights the dug-in Home Squadron and E-1, holds the field, and plunders Halla seven days later. It stays to plunder again; its bill counts the flight home it would take then.
- **Farpoint.** The Pale Guard of 2 relieves. Against 2 it fights, both lose a point, and the raider holds the field. A relief that loses does not restart the clock.
- **Pale Harbor.** The raider of 3 is counted 4, which the Pale Guard of 2 would refuse outside its works, so the default shadows it. The guard left, 1 and 2 dug in, refuses 4 as well and is taken inside the walls, so a capture keeps both points. A raider of 2 does not take it. Before 5 December a raider of 3 did not take it either, and it took a raider of 4, which the guard refused outright.

### How far it holds

- **Over streams 100 to 107** the smallest force is the same everywhere except at Vesper Cut, which falls to 2 on four of the eight streams, and Pale Harbor, which falls to 3 on streams 100, 102, 104 and 105 and needs 4 on the other four. Pale Harbor's bill moves with the band the guard sees and the force it takes: 288 to 384 at 1 g, so its capture repays in 7.9 to 10.9 weeks, and in 4.7 to 6.7 at 0.1 g. On streams 103, 106 and 107, where a raider of 4 is still needed, the guard is now shadowed and taken inside the walls where it used to fight, and the bill rose from 299 to 384 at 1 g. Vesper Works' bill at 1 g is 4.8 on streams 100, 102, 104 and 105, and 24.2, as before, on the other four, where the guard fights. Halla's moves from 278 to 286. No raid verdict changes; Pale Harbor's capture at 0.1 g falls either side of six weeks.
- **Later in the week**, landing on Thursday at 13:00 or on Sunday at 13:00, the stores have grown, and R-1 has doubled the Pale's reserve. Farpoint then needs 4, or 3 flown in at 0.3 g on Thursday on four streams, and Pale Harbor 6, or 4 to 5 flown in at 0.3 g on Thursday; Vesper Cut needs 4 and Vesper Works 6. The raids at range still do not pay: a sack of Farpoint at 0.1 g carries off 94 to 125 against a bill of 197. Farpoint's capture repays in 3.7 to 6.2 weeks and Pale Harbor's in 6.8 to 17. Vesper Works' capture at 1 g and 0.3 g repays at once, keeping its guard.
- **From the base of section 14**, 0.3 to 1 AU from Vesper Works, each leg costs a point 1.5 to 2.7 propellant at 1 g instead of Ashfall's 0.2. This is worked out from 3.3's formula and not run. The raid on Vesper Cut then costs 42 to 60 against 92.5, and the one on Vesper Works 51 to 76 against 108. Both still pay, and their captures repay in 1.2 to 2.9 weeks. Such a base is still about 2.4 AU from Home, give or take its distance from Vesper, and about 36 AU from the Pale, so the raids at range change little. These figures were worked out on the rules of 4 December and not again.

### Readings

The owner confirmed three readings of D43's prize as decided on 5 December 2026, and `GameDesign.md` records them with D43:
- **"Half of what was built" is half of what the settlement makes**, for good, from its capture. No other worth of a site is given, so the site is worth what it makes.
- **The garrison that did not get away** is a guard taken inside the walls, counted at 20 a point as a prize to the captor.
- **A capture takes none of the region's stores.** D43 names the site, the half and the garrison, and a store belongs to the region, not to the settlement.

Where the rules were silent otherwise, the measurement reads them as follows. Each is the engine's until the owner confirms or changes it.
- **An empire captures by the same fight and siege as a raider sacks**, because section 13 gives both one clock and one fight.
- **A capturing force goes home after the capture**, as the engine sends raiders home after a sack, and is charged both legs.
- **What a settlement uses is not part of its prize or its bill.** Tuve and Halla make nothing, so capturing them never repays.
- **"At range"** is any target outside the raiders' own group.

### What it does not measure

- The convoys of section 12, which a raider docked at a settlement would also take as they leave or arrive (ADR-011).
- Plunder raided on the way home (D43), and what the defender loses beyond the prize: output stopped for seven days, the relief's losses, the stand-to.
- The player's own strike on the raiders' base. The base is not in the world until S4.9, and its prize is that raids stop, which D57 does not price.
- Ashfall as a target, which the scenario has not founded at the start, and which these runs use as the raiders' base.
- The guard rule *withdraw*, under which the guards of Pale Harbor and Vesper Works would get away and a capture would keep nothing at once.
- Stores past a week. The MVP has no store limit, so a store grows without end, and a raid late enough would carry off more. D45's limit of about two weeks' output would cap the Pale's propellant near 112 and a sack of Farpoint near 92, still under its cheapest bill of 98.

### The test

`AttackerBillTests` in `GameLogicTests` holds the table's shape at 1 g on stream 100:
- `OnePointLessDoesNotTakeTheTarget`: for every target, a force one point under the table's does not take it.
- `SomeCaptureRepaysAndRaidingStoresAtRangeDoesNot`: every target falls to the table's force; a raid pays inside Ashfall's group and nowhere else, even flown in at 0.1 g; each capture repays inside six weeks, or does not, as the table says, Brask's 6.5 weeks excepted as too close to call; and at least one does.

Its table's force for Pale Harbor is 3 since 5 December. It makes 19 runs and takes 0.4 s under GCC 13 at -O1 in this container. At the factor of about 13 that ADR-011 measured between that build and CI's MSVC Debug, that is about 5 s in CI; its own time is to be read from CI's log.

## A thousand fortnights

**Measured before C-08's mend, and not measured again.** C-08 stopped a contact dark inside hard-burn cover being read as inbound on the nearest point of its growing circle (`CommonLogic/Track.cpp`, `IsInbound`). On five Arden fortnights, streams 8 to 12 of `ScaleTests`' traffic, the mend removes 6 to 12 "unknown contact inbound" situations from each. On three of them two of those were about a raider that did dock there later, and the rest about none; every raider that docked at a settlement was still warned, by its first situation, before it arrived. The figures below were not taken again after it.

**The question.** G1: across a thousand generated fortnights, no response is the best answer in under 10% or over 70% of its situation's occurrences. A response best less often is dominated; one best more often makes the choice a formality.

**Three runs.** The first two are below. The third, the rerun on the owner's decisions of 5 December, is in its own section after them (*The rerun*), and it is the current figure. Each table below gives two figures:
- **Before** is the run on the rules as they stood before the owner's decisions of 5 December. The tree was stage 4 with the raid generator merged in, at the default to an unknown contact of stand to and a cover the guard could make with its dug-in point.
- **After** is the run on main at 937b418: the conditional default (shadow if a shadow can go and the guard, counted without its dug-in point, would refuse the contact at the accepted odds; otherwise stand to), a cover only where the guard without its dug-in point strictly outnumbers the contact as counted, a lost track no longer inbound, the governor's act-by reported to the seat (5b0ca45), and D60's near summaries.

The after run's counterfactuals were run on stage 4's checks at 9258dc0 merged with main. The later changes were checked to change no figure the counterfactuals read:
- every occurrence's act-by, applied answer, end and policy figure is the same row for row in all thousand fortnights at every scale, on 9258dc0, on 5b0ca45 and on b03a38b;
- every counterfactual of the first 20 fortnights, 939 occurrences, is the same on 5b0ca45 and b03a38b;
- the policy of the first 8 fortnights is the same at 937b418.

Only what the desk offers moved, and that reads only in the second check.

**The fortnights.** Section 12's desk, with its convoys sailing (`AddConvoys`), and the raid plan `GenerateRaidPlan` draws from the seed (ADR-014): seeds 20261205 to 20262204, the run's dice on stream 100, the delay at scale 100. An occurrence is a situation that one of the player's three governors raises in the first 14 days.

**The policy.** No order is sent, and every region keeps the doctrine and accepted odds the desk starts with: the governor's defaults and one and a half to one. That run is the one the occurrences are read from.

**What is counted.** What is lost for good, by D57, exactly as `SweepTests` and ADR-011 count it:
- 20 materials a point of strength;
- 3 materials a unit of propellant;
- materials at face value;
- less the use that rationing saved.

It is read ten days after the occurrence opened, as the sweep reads a raid ten days after it arrives. That way a sack is counted in full: a siege clock of up to 72 hours, then 7 days without output.

**The counterfactual.** Each response is tried from where its situation opened, the way the sweep tries it: as the region's standing answer.
- The state is taken at the last step of the ledger before the situation opened. The ledger is read every 10 minutes, on one grid from the start, in every run and branch.
- The region's standing answer to the situation becomes the response tried. Once the situation has been answered, or has ended, the standing answer goes back to what it was, and the run goes on under the policy to the horizon.
- The response the policy applied is not branched: its branch is the policy's run. Before, branching it anyway on two fortnights gave the policy's figure in all 72 branches.
  - After, the inbound default depends on the contact, so standing the applied answer for the region can answer another contact differently from the default. `FortnightCheckTests` holds that the branch is the policy's run wherever it spills onto nothing, and that it does spill in the case it pins: standing Vesper Cut's stand-to also stands to at Vesper Works, which doctrine would have shadowed.
- A response whose own condition did not hold when the governor applied it gives way to the default (section 13). It was **not on offer**, and is no candidate.
- A response that was standing when the situation ended, or reached the horizon unanswered, did nothing to it. Its figure is that branch's, and it stays a candidate.
- An occurrence is **answered** when some response was applied to it. The shares below are of answered occurrences: in the others nothing was done, and every response ties.

**Best.** ADR-011's rule: on offer, and holding no more than a material less than the response that held most. G1 is read two ways, ties counting both ways:
- **best**, ties within a material counting for each response in the tie;
- **best alone**, more than a material ahead of every other response on offer, so that a tie counts for none.

The tables also give **best, exact ties**, where a tie counts only when the figures are equal. An occurrence is **decisive** when the responses on offer are more than a material apart.

**The occurrences.** Before, 54,735; after, 48,393. Five branches in each run did not raise their situation again, and those responses are left out of their occurrences.

In 6,326 occurrences before (11.6%) and 5,772 after (11.9%), a response tried did more than its own occurrence: while it stood, it also answered another situation of the same kind in the region that the policy answered otherwise. Nearly always that is the same contact threatening two settlements of one group. There the branch measures the standing answer, not that occurrence alone.

| Situation | Occurrences, before | after | Answered, before | after | Two or more on offer, before | after | Decisive, before | after |
|---|---|---|---|---|---|---|---|---|
| 1. Unknown contact inbound | 35,724 | 29,842 | 28,932 | 24,123 | 8,686 | 8,400 | 5,299 | 5,379 |
| 2. Settlement under assault | 4,914 | 4,948 | 4,914 | 4,948 | 4,914 | 4,948 | 4,852 | 4,885 |
| 3. A settlement is threatened | 9,414 | 8,924 | 9,414 | 8,924 | 8,862 | 8,412 | 2,514 | 2,551 |
| 4. Convoy threatened | 4,091 | 4,089 | 2,446 | 2,460 | 2,446 | 2,460 | 801 | 814 |
| 5. Supply running low | 592 | 590 | 549 | 549 | 549 | 549 | 549 | 549 |

A lost track is no longer inbound, so 5,882 fewer contacts are raised inbound, and there are 490 fewer threats to a settlement, which a contact raises.

**Results.** Shares of answered occurrences, except the last two pairs of columns, which are of decisive ones.

| Situation | Response | On offer, before | after | **Best**, before | after | Exact ties, before | after | **Best alone**, before | after | Best of decisive, before | after | Alone of decisive, before | after |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| 1. Inbound | *Stand to* | 100.0% | 100.0% | **85.8%** | **83.3%** | 80.1% | 78.1% | **1.9%** | **4.3%** | 22.4% | 25.3% | 10.3% | 19.1% |
| | Shadow | 29.8% | 34.7% | 24.8% | 28.5% | 24.6% | 28.3% | 11.8% | 15.3% | 71.9% | 72.2% | 64.2% | 68.6% |
| | Cover the approach | 16.4% | 10.9% | 10.7% | **6.9%** | 8.4% | 5.4% | **1.1%** | **0.6%** | 25.2% | 12.2% | 6.0% | 2.6% |
| 2. Assault | *Hold* | 100.0% | 100.0% | 12.9% | 12.8% | 11.0% | 10.8% | **0.8%** | **0.9%** | 11.8% | 11.7% | 0.8% | 0.9% |
| | Evacuate and scuttle | 100.0% | 100.0% | 20.7% | 20.7% | 18.9% | 19.1% | **8.4%** | **8.6%** | 19.7% | 19.7% | 8.5% | 8.7% |
| | Buy them off | 98.9% | 98.9% | **79.9%** | **80.0%** | 79.4% | 79.4% | **78.4%** | **78.3%** | 79.7% | 79.8% | 79.4% | 79.3% |
| 3. Threatened | *Relieve when the clock starts* | 91.5% | 90.8% | **79.7%** | **78.4%** | 78.7% | 77.0% | **3.6%** | **3.8%** | 53.3% | 53.7% | 13.5% | 13.4% |
| | Relieve at once | 61.5% | 62.6% | 48.8% | 48.7% | 48.4% | 48.1% | **6.2%** | **6.4%** | 39.3% | 38.5% | 23.2% | 22.5% |
| | Stay | 100.0% | 100.0% | **86.9%** | **86.2%** | 86.2% | 85.3% | **5.3%** | **5.7%** | 50.8% | 51.7% | 19.8% | 20.1% |
| 4. Convoy | *Press on* | 100.0% | 100.0% | **82.1%** | **81.9%** | 80.3% | 79.9% | **9.3%** | **9.1%** | 45.4% | 45.2% | 28.5% | 27.6% |
| | Stand off | 100.0% | 100.0% | **76.2%** | **75.9%** | 72.0% | 71.7% | **3.6%** | **3.5%** | 27.2% | 27.0% | 11.0% | 10.4% |
| | Turn back | 29.3% | 29.7% | 22.6% | 23.1% | 21.3% | 21.8% | 13.9% | 14.3% | 45.3% | 46.3% | 42.6% | 43.4% |
| 5. Supply | *Ration* | 100.0% | 100.0% | 47.4% | 47.0% | 47.2% | 46.8% | 46.6% | 46.4% | 47.4% | 47.0% | 46.6% | 46.4% |
| | Emergency run | 100.0% | 100.0% | **0.5%** | **0.7%** | 0.5% | 0.5% | **0.5%** | **0.4%** | 0.5% | 0.7% | 0.5% | 0.4% |
| | Buy | 70.7% | 70.3% | 52.8% | 53.2% | 52.3% | 52.6% | 52.1% | 52.3% | 52.8% | 53.2% | 52.1% | 52.3% |

The default is in italics. In the best and best-alone columns, a share outside 10% to 70% is in bold. After the change, the default to an unknown contact is stand to or shadow, by the contact.

**G1's criterion fails, before and after, read either way.**
- **Ties counting for each:** seven responses are outside the band before, and eight after. Cover the approach falls from 10.7% to 6.9%. The others are unchanged within two and a half points:
  - Stand to, Relieve when the clock starts, Stay, Press on and Stand off are over 70%;
  - Buy them off is over 70%;
  - Emergency run is under 10%.
- **Ties counting for none:** only Shadow, Turn back, Ration and Buy are inside the band, before and after. Buy them off is over 70%; every other response is under 10%.


**G1's counting rule, as the owner decided it on 5 December 2026.** The band of 10% to 70% is read over **decisive** occurrences only, those where some response on offer loses more than a material more than another. A tie within a material still counts as best for each response in it. Where nothing an answer does changes the outcome, the choice is not a choice, and a response that ties there is neither dominated nor dominating. The table is the two runs above, recomputed from their saved rows; nothing was run again.

| Situation | Decisive, before | after | Response | Best, before | after | G1, after |
|---|---|---|---|---|---|---|
| 1. Inbound | 5,299 | 5,379 | *Stand to* | 22.4% | 25.3% | in |
| | | | Shadow | **71.9%** | **72.2%** | **over** |
| | | | Cover the approach | 25.2% | 12.2% | in |
| 2. Assault | 4,852 | 4,885 | *Hold* | 11.8% | 11.7% | in |
| | | | Evacuate and scuttle | 19.7% | 19.7% | in |
| | | | Buy them off | **79.7%** | **79.8%** | **over** |
| 3. Threatened | 2,514 | 2,551 | *Relieve when the clock starts* | 53.3% | 53.7% | in |
| | | | Relieve at once | 39.3% | 38.5% | in |
| | | | Stay | 50.8% | 51.7% | in |
| 4. Convoy | 801 | 814 | *Press on* | 45.4% | 45.2% | in |
| | | | Stand off | 27.2% | 27.0% | in |
| | | | Turn back | 45.3% | 46.3% | in |
| 5. Supply | 549 | 549 | *Ration* | 47.4% | 47.0% | in |
| | | | Emergency run | **0.5%** | **0.7%** | **under** |
| | | | Buy | 52.8% | 53.2% | in |

**Under that rule G1 still fails, on three responses, before and after:**
- **Buy them off** is best in 79.8% of decisive assaults.
- **Shadow** is best in 72.2% of decisive inbound contacts, 2.2 points over.
- **Emergency run** is best in 0.7% of supply alarms.

The ties that put five defaults over 70% are gone: where a default ties, nothing was decided. Hold, at 11.7%, is inside the band.

**The owner's decisions on what this run left open**, 5 December 2026, and what comes of each:
- **Buy them off's price rises with each payment to the same raider base**, and every buy-off is charged, a second to the same raider included (`GameDesign.md` D61). The rise is a named tuning value; the value used is to be confirmed by the owner.
- **The generator makes some fortnights with no convoy due**, a named share, so that the emergency run meets the state the sweep found it best in. It is measured again before anything about the response itself is judged.
- **Cargo aboard a convoy still to arrive is held**, not lost, at the ten-day read (ADR-011). That removes the second of the two causes of Hold's large wins traced below.
- **A second raid inside the siege clock joins the running siege**, as it does under Hold: intended, and kept (D62).
- **Layout or thrust is decided after the catalogue's rerun**, on its delay comparison, not on the figures here (`GameDesign.md` open item 18).

The thousand fortnights and the delay scales are run again once the first three are in. They were, the same day (*The rerun*, below).

**What changed, and why.**
- **Cover the approach is on offer half as often where it matters.** It is on offer in 10.9% of answered inbound contacts after, against 16.4% before. It is best in 12.2% of decisive ones, against 25.2%.
  - A cover is now made only where the guard without its dug-in point strictly outnumbers the contact as counted. Elsewhere it gives way to the default and is not on offer.
  - Where it is still made, it is best alone in 0.6% of answered contacts, so the rule that keeps a cover from trading the works for a losing field leaves it almost nowhere to win.
- **Stand to and Shadow are told apart.** Stand to is best alone in 4.3% after, against 1.9%, and in 19.1% of decisive contacts, against 10.3%. Shadow is best alone in 15.3%, against 11.8%.
  - Before, standing to was the default, so its branch and the policy were the same run wherever the contact was refused.
  - Now the default shadows where the guard would refuse, so a stand-to is measured against a shadow, and is best alone where the guard dug in would still have won, as ADR-011's sweep found.
- **Fewer contacts.** 5,882 fewer contacts are inbound because a lost track no longer is. The shares hardly move, so the contacts dropped were ones where every response tied.
- **Situations 2 to 5 do not move.** Their shares change by under one and a half points.

**Buy them off dominates assaults, before and after.**
- It is best in 80.0% and best alone in 78.3%.
- Against Hold it held a median of 68 materials more, and more than a material more in 4,012 of 4,895 assaults where both were measured.

**Emergency run is dominated, before and after.** It is best in 0.7% of supply alarms after, 4 of 549.
- Every generated fortnight sails section 12's convoys, and every alarm was Home's, a store with a convoy due, which is where the sweep found Ration best.
- The state where the sweep found the run best, no convoy due, is not one the generator makes.

**Hold.** Counted the ways the owner asked, of answered assaults:

| Hold | Before, of 4,914 | Share | After, of 4,948 | Share |
|---|---|---|---|---|
| Best, ties within a material counting for each | 636 | 12.9% | 634 | 12.8% |
| Best, exact ties counting for each | 539 | 11.0% | 535 | 10.8% |
| Ahead of every other response on offer, by any amount | 92 | 1.9% | 84 | 1.7% |
| Ahead of every other response on offer, by more than a material | 39 | 0.8% | 43 | 0.9% |

Hold clears the 10% floor only by counting ties: as a strict best answer it is all but dominated.

The 43 assaults after where it wins by more than a material are at Vesper Works 12, Vesper Cut 10, Tuve 6, Brask 5, Pale Harbor 5, Halla 3 and Farpoint 2. The largest margins, in materials over the next best, are:
- Tuve on seed 20262154 (162);
- Tuve on 20261547 (73);
- Tuve on 20261343 (67);
- Vesper Works on 20262144 (47);
- Pale Harbor on 20261679, its second assault (36).

**Why Hold wins big where it does.** Six of the largest were traced, branch by branch, with the empire's strength, stores, the settlement's siege and its convoys read every few hours. Two causes account for all six.
- **A second raid inside the siege clock.**
  - At Tuve on 20262154, a raider of 9 arrives 71 hours into the 72-hour siege of a raider of 12.
  - Under Hold it joins the siege, and the one sack serves both. Tuve's guard of 6 is not fought, and holds off a third raider of 4 later.
  - After a buy-off or a scuttle the first siege is over, so the raider of 9 starts its own. It fights the guard, takes 4 of its 6 points, and sacks Tuve. The third raider then finishes the guard.
  - The same happens at Pale Harbor on 20261679 (a raider of 8 arriving as the siege of a raider of 12 ends) and at Farpoint on 20261997.
  - The generator does place a second raid on a settlement within 72 hours of the first, and Hold is then the answer that absorbs it. That is the rules working, not the measurement.
- **Cargo in flight at the horizon.** D57's ledger counts what the stores hold, not what a convoy carries. A convoy that sails before the horizon has 30 units of propellant aboard and reads as 90 materials lost, though it will deliver them. At Tuve on 20261547 and 20261343, and at Vesper Works on 20262144, Vesper Works' convoy to Halla is in flight at the horizon in the scuttle and buy-off branches. In Hold's branch it has not sailed, or was raided in port, and its cargo is still in the store. Hold's margin there, 47 to 73 materials, is mostly that convoy. This is an artifact of the measurement, and it can fall on any response. How often it decides a best answer is not counted here.

**Where each response is best alone**, after, by settlement, or by region for situations 4 and 5:
- Stand to: Vesper Works 356, Halla 340, Pale Harbor 138, Brask 80, Vesper Cut 74, Tuve 31, Farpoint 9.
- Shadow: Vesper Works 1,179, Halla 970, Pale Harbor 691, Vesper Cut 484, Farpoint 156, Brask 142, Tuve 67.
- Cover the approach: Vesper Works 49, Pale Harbor 42, Halla 21, Brask 16, Vesper Cut 10, Farpoint 3, Tuve 1.
- Evacuate and scuttle: Vesper Works 177, Halla 112, Pale Harbor 57, Vesper Cut 52, Farpoint 22, Tuve 2, Brask 2.
- Buy them off: Vesper Works 994, Vesper Cut 840, Brask 461, Farpoint 443, Halla 441, Tuve 362, Pale Harbor 335.
- Relieve when the clock starts: Tuve 230, Brask 87, Vesper Cut 26.
- Relieve at once: Brask 236, Vesper Cut 208, Farpoint 113, Tuve 18.
- Stay: Tuve 221, Brask 134, Farpoint 80, Vesper Cut 77.
- Convoys, all at Home: Press on 225, Stand off 85, Turn back 353.
- Supply, all at Home: Ration 255, Buy 287, Emergency run 2.

**What it does not measure.**
- **Each occurrence alone.** A response is tried once, and later situations are answered by the policy. A region that buys raiders off twice pays 20 and then 40, but in a branch the policy never buys again, so the doubling is never charged. Buy them off's share is the share of a first payment. The rerun measures Buy them off as a habit instead (*The rerun*, below).
- **Standing answers, not orders.** A response stands from the ledger step before the situation opened, as the sweep stands it, so its act-by is the one doctrine would give it.
- **Cargo aboard a convoy.** Propellant in flight at the horizon is counted as lost (above). The owner decided it is to be held (ADR-011); the rerun counts it.
- **Ten days.** What a loss does later, beyond ten days, is not counted (D57's own limit).

**How it was run.**
- A driver outside the repository runs `RunFortnightCheck` (`Tests/GameLogicTests/FortnightCheck.h`) over the seeds and writes one row per occurrence, and a script makes the tables.
- It was built with GCC 13 at -O2 in this repository's cloud container and run as four processes on four cores shared with other work. The counterfactual arm took 8,363 s before and 11,476 s after, about 33 to 46 s a fortnight a process: roughly 8 to 13 CPU-hours.
- **It is not run in CI**, and is not to be: at the factor of about 13 that ADR-011 measured between this build and CI's MSVC Debug, it would take days. It is rerun by hand when doctrine, a value in `Tuning.h`, section 12 or the raid generator changes (ADR-011).
- **`FortnightCheckTests`** holds its shape in CI instead, on the first eight hours of the fortnight of seed 20261205, each occurrence read twelve hours on. `EachResponseIsTriedFromWhereItsSituationOpened` takes about 0.5 s under GCC at -O1 here, and `TheSameFortnightRaisesTheSameSituationsAtEveryDelayScale` 0.11 s: about 8 s together in CI's Debug build at that factor.

### The rerun, after the owner's decisions

**What changed.** The owner's decisions of 5 December 2026 (above, and ADR-011), all implemented, on the same thousand seeds:
- **Cargo in flight is held.** At the read, a convoy still to arrive counts its cargo for the store it will land in.
- **Buy them off's price rises with each payment to the same raider base**, whichever region pays (D61). The rise used is `BUY_OFF_PRICE_RISE_PERCENT` = 100: each payment doubles the price, so 20, 40 and 80 materials. The owner confirmed that value after the rerun.
- **Buy them off is measured as a habit.** In its branch, once it has answered, it stays the region's standing answer to an assault until the read, and pays each later assault by raiders of the same base at the base's risen price. Every other response is still measured once and goes back to the standing answer. The asymmetry has a reason: the cost the owner wants the response to carry exists only when it is repeated (ADR-011).
- **A quarter of the fortnights have no convoy due** (`NO_CONVOY_FORTNIGHT_PERCENT` = 25, confirmed by the owner after the rerun). Of the thousand seeds, 254 sail none of section 12's convoys, and the other 746 draw the same plans they drew before.
- **G1 counts over decisive occurrences**, with ties within a material counting as best for each response in them.

**The occurrences.** 47,521, against 48,393 in the run before. Convoys are threatened less often (3,017 against 4,089), since a quarter of the fortnights have none. Supply alarms rise from 590 to 695, and assaults from 4,948 to 5,113. Four branches did not raise their situation again.

**Check 1 under G1's rule**, best of decisive occurrences, the run before against the rerun:

| Situation | Decisive, before | rerun | Response | Best, before | rerun | G1, rerun | Best alone, rerun |
|---|---|---|---|---|---|---|---|
| 1. Inbound | 5,379 | 5,392 | *Stand to* | 25.3% | 25.8% | in | 19.5% |
| | | | Shadow | **72.2%** | **71.8%** | **over** | 67.9% |
| | | | Cover the approach | 12.2% | 12.4% | in | 2.6% |
| 2. Assault | 4,885 | 5,057 | *Hold* | 11.7% | 10.5% | in | 0.7% |
| | | | Evacuate and scuttle | 19.7% | 17.0% | in | 7.1% |
| | | | Buy them off | **79.8%** | **82.5%** | **over** | 82.2% |
| 3. Threatened | 2,551 | 2,677 | *Relieve when the clock starts* | 53.7% | 51.6% | in | 13.6% |
| | | | Relieve at once | 38.5% | 38.7% | in | 22.5% |
| | | | Stay | 51.7% | 51.8% | in | 21.9% |
| 4. Convoy | 814 | 622 | *Press on* | 45.2% | 47.3% | in | 28.0% |
| | | | Stand off | 27.0% | 30.1% | in | 11.7% |
| | | | Turn back | 46.3% | 43.1% | in | 39.9% |
| 5. Supply | 549 | 660 | *Ration* | 47.0% | 28.9% | in | 28.2% |
| | | | Emergency run | **0.7%** | 30.6% | in | 28.8% |
| | | | Buy | 53.2% | 42.7% | in | 40.8% |

**G1 still fails, on two responses:**
- **Buy them off** is best in 82.5% of decisive assaults as a habit. Measured once, as before, it was 79.8%. That figure needs no rerun, because a first payment's price did not change.
- **Shadow** is best in 71.8% of decisive inbound contacts, 1.8 points over. None of the decisions was about it, and it moved by 0.4 points. The owner accepted it on 5 December 2026 as a known edge, to be revisited after G1's play half (MvpPlan section 15).

**Emergency run is inside the band.** It is best in 30.6% of decisive supply alarms, against 0.7%.

**Buy them off as a habit.** Of 5,046 assaults whose Buy them off branch was measured:
- 4,095 paid once, 582 paid twice and 369 paid three times. So **951 branches, 18.8%, paid a second time or more**, and 369 a third time. No branch paid a fourth time, and none paid a base other than the fortnight's.
- Every first payment was 20 materials. Over all 6,366 payments, the median price paid was **20** and the 90th percentile **40**. Over the 1,320 second and third payments, the median was **40** and the 90th percentile **80**.
- **The rising price does not move check 1.** Of decisive assaults, Buy them off is best in 81.7% of those whose branch paid again (775 of 949) and in 84.0% of those that paid once (3,396 of 4,045). Where it is best alone, Buy them off leads the next best by a median of 97 materials (17 at the 10th percentile, 227 at the 90th), which a second payment of 40 or a third of 80 rarely closes. A habit meets a second raid from the base inside ten days in about one assault in five, so even a much steeper rise would reach only that fifth.

**Supply alarms, by whether convoys were due:**

| Convoys | Fortnights | Alarms | Decisive | Ration best | Emergency run best | Buy best |
|---|---|---|---|---|---|---|
| Due | 746 | 441 | 407 | 156 (38.3%) | 81 (19.9%) | 172 (42.3%) |
| None due | 254 | 254 | 253 | 35 (13.8%) | 121 (47.8%) | 110 (43.5%) |

- **Every fortnight without convoys raised exactly one supply alarm**: Home's propellant, with nothing coming. The emergency run is the best answer to about half of them, as the sweep found it best where no convoy is due.
- **With convoys due, it is best in a fifth**, where it was best in 4 of 549 before. That follows from the cargo held: a run still in flight at the read no longer reads as its cargo lost. This was not traced alarm by alarm.

**Hold**, of 5,113 answered assaults: best with ties within a material 587 (11.5%); with exact ties 471 (9.2%); ahead of every other response by any amount 74 (1.4%); by more than a material 35 (0.7%).
- **The cargo cause is gone.** At Tuve on 20261547 and 20261343, and in Vesper Works' second assault on 20262144, Buy them off is now best. Those were three of the six wins traced above, and Vesper Works' convoy to Halla, in flight at the read, was most of Hold's margin.
- **The siege cause stays, as decided (D62).** Farpoint on 20261997 still goes to Hold, by 22.4 materials. At Tuve on 20262154, Hold ties with the scuttle in the second assault and leads Buy them off by 19.5. Pale Harbor's fortnight, 20261679, now has no convoy due, and its raids are drawn again.
- **Hold's largest wins now are larger, and were not traced.** They are at Farpoint on 20261921, its second assault (96.7 materials over the next best); at Vesper Works on 20261353 and 20261850, both second assaults (62.1 and 61.4); and at Vesper Works on 20261355 (46.8). Hold wins by more than a material in 35 assaults, against 43 before: fewer wins, some by more.

**What comes next, as the owner decided on 5 December 2026:**
- **The next catalogue change is D63: the buy-off price follows the loot.** The first price becomes a share of what the raider could sack at that target, so buying off pays part to save the rest, and D61's doubling for each earlier payment to the same base applies on top. The share is set on a rerun of these thousand fortnights. The rising price alone could not do it: a habit meets a second raid from its base in only a fifth of assaults. Implemented on 6 December 2026, with D75 and D76, and rerun in *The rerun with the buy-off paid from the loot*, below; the share is settled at 50% by D77.
- **The Briefing's comparison must show the price as it is at that moment.** `CommonLogic/AnswerComparison.cpp` shows the catalogue's first price, 20, even where the base has been paid before and the next payment costs 40. That was fixed with D63's implementation.
- **Hold's largest wins are traced in the same round:** Farpoint on 20261921, and Vesper Works on 20261353 and 20261850. They are traced below.

**Where each response is best alone**, in the rerun, by settlement, or by region for situations 4 and 5:
- Stand to: Vesper Works 413, Halla 291, Pale Harbor 154, Vesper Cut 87, Brask 74, Tuve 27, Farpoint 8.
- Shadow: Vesper Works 1,180, Halla 955, Pale Harbor 750, Vesper Cut 419, Farpoint 159, Brask 135, Tuve 63.
- Cover the approach: Vesper Works 49, Pale Harbor 44, Halla 17, Brask 13, Vesper Cut 11, Farpoint 3, Tuve 1.
- Hold: Vesper Works 10, Vesper Cut 9, Brask 8, Pale Harbor 4, Farpoint 3, Tuve 1.
- Evacuate and scuttle: Vesper Works 167, Pale Harbor 66, Vesper Cut 47, Halla 36, Farpoint 31, Brask 9, Tuve 4.
- Buy them off: Vesper Works 967, Vesper Cut 949, Brask 520, Farpoint 471, Halla 458, Tuve 428, Pale Harbor 362.
- Relieve when the clock starts: Tuve 256, Brask 81, Vesper Cut 27.
- Relieve at once: Brask 248, Vesper Cut 214, Farpoint 121, Tuve 19.
- Stay: Tuve 253, Brask 152, Vesper Cut 96, Farpoint 85.
- Convoys, all at Home: Press on 174, Stand off 73, Turn back 248.
- Supply, all at Home: Ration 186, Emergency run 190, Buy 269.

**How it was run.** The same driver and script, on a1e4b8c, with GCC 13 at -O2 on four processes: 631 s for the two policy arms and 6,540 s for the counterfactual arm, about 26 s a fortnight a process. The rerun's summary, and its comparison with the run before, are kept beside this file in `Rules1-Checks/`; the rows are not.

### The rerun with the buy-off paid from the loot

**What changed.** The owner's decisions of 5 and 6 December 2026 on Buy them off, implemented on 6 December (`GameDesign.md` D63, D75 and D76; ADR-011), on the same thousand seeds, and nothing else:
- **The first price is half the loot, and never under 20 materials** (D63, D75). The loot is what a sack of that settlement would take, half of each store above its reserve, with propellant valued at the trader's 4 materials a unit. The share is `BUY_OFF_LOOT_SHARE_PERCENT` = 50, the midpoint of the range, chosen before this rerun and not fitted to it, and settled at 50% by the owner after it (D77). D61's doubling for each earlier payment to the same base applies on top.
- **It is paid in kind** (D76). The raiders take the price from the stores they would have looted, materials first and then propellant, and neither below its reserve. Where the stores above their reserves hold less than the price, the least price or a doubled one, they take all of it and go. That is the reading of the floor ADR-011 records, confirmed by the owner on 6 December 2026 (D77).
- **It is offered wherever there is loot to take**, or wherever the stores above their reserves cover the least price.
- **The Briefing's comparison shows the price of the moment**, the one the governor would pay if told to now.

**The occurrences.** The same 47,521. The change reaches only Buy them off's branch, so every figure for the other four situations, and every policy arm, reads exactly as in the rerun before. Buy them off is on offer in all 5,113 answered assaults, where it was in 98.7% before, and decisive assaults rise from 5,057 to 5,073.

**Check 1 under G1's rule**, best of decisive assaults, the rerun before against this one:

| Response | Best, before | after | Of 5,073, after | G1, after | Best alone, before | after |
|---|---|---|---|---|---|---|
| *Hold* | 10.5% | **10.1%** | 513 | in, by 6 assaults | 0.7% | 0.7% |
| Evacuate and scuttle | 17.0% | **14.0%** | 712 | in | 7.1% | 4.3% |
| Buy them off | **82.5%** | **85.6%** | 4,345 | **over** | 82.2% | 85.3% |

- **G1 still fails on Buy them off, and by more than before.** It is best in 85.6% of decisive assaults, against 82.5%, and best alone in 85.3%. The owner accepted it on 6 December 2026 (D77): buying them off stays the usual right answer to an assault the defence cannot win, the share stays at 50%, and check 1 is recorded as over for Buy them off and accepted, as Shadow's was.
- **Evacuate and scuttle stays inside the band, but it is the response that paid for the change.** It is best in 14.0% of decisive assaults, 3.0 points fewer than before and 4.0 above G1's floor of 10%, and best alone in 4.3%, against 7.1%.
- **Hold stays inside the band by six assaults.** It is best in 513 of 5,073; with 507 it would be under 10%. It lost 0.4 points.
- Shadow is unchanged at 71.8%, over, as the owner accepted on 5 December 2026. No other situation moved.

**Where Hold, the scuttle and Buy them off are best**, of decisive assaults, by settlement:

| Settlement | Region | Decisive, after | Hold, before | after | Scuttle, before | after | Buy them off, before | after |
|---|---|---|---|---|---|---|---|---|
| Halla | Home | 501 | 7 | 22 | 43 | 101 | 458 | 397 |
| Brask | Home | 643 | 112 | 139 | 114 | 143 | 521 | 495 |
| Tuve | Home | 540 | 108 | 159 | 112 | 154 | 431 | 377 |
| Vesper Works | Vesper | 1,180 | 48 | 15 | 206 | 60 | 970 | 1,117 |
| Vesper Cut | Vesper | 1,193 | 188 | 109 | 227 | 147 | 956 | 1,049 |
| Pale Harbor | The Pale | 438 | 7 | 1 | 70 | 27 | 363 | 411 |
| Farpoint | The Pale | 578 | 61 | 68 | 90 | 80 | 472 | 499 |

At Home's three settlements, Buy them off is best less often and the scuttle and Hold more often. At Vesper's and the Pale's it is the other way, and at Vesper Works the scuttle falls from 206 to 60. This was not traced.

**Buy them off as a habit.** Of 5,113 assaults whose Buy them off branch was measured:
- 2,468 paid once, 1,551 twice, 836 three times, 210 four times, 45 five times and 3 six times. So **2,645 branches, 51.7%, paid a second time or more**, against 18.8% before, and 1,094 a third time or more.
- **The first price** has a median of 42 materials, 20 at the 10th percentile and 77 at the 90th. 580 first payments were at the least price, 20 materials to 20.3, the tenths over it being propellant rounded up. 265, 5.2%, were under it, where the stores above their reserves held less than 20.
- Over all 9,161 payments, the median was **55** materials and the 90th percentile **130**; the most was 380. Over the 4,048 second and later payments, the median was **88** and the 90th percentile **172**.
- **Why a habit pays again more often.** Before, every payment came out of the region's materials above their reserve, and a second payment of 40 or a third of 80 was often more than was there: Buy them off was not on offer, and the habit's branch held. Paid in kind, from propellant as well, and capped at what lies above the reserves, a payment is on offer while anything lies above them. So the habit now pays the later raids it used to have to hold against.
- **Where Buy them off is best alone, it leads the next best by a median of 97 materials**, as before; 20 at the 10th percentile, against 17, and 192 at the 90th, against 227. Of decisive assaults, it is best in 81.4% of those whose habit paid again (2,147 of 2,639) and in 90.3% of those that paid once (2,198 of 2,434).
- **So the price did not bring it down.** A first price of about twice the old one costs less than its lead, and the habit now also escapes the second and third sieges it used to sit out.

**Supply alarms** are as in the rerun before, figure for figure.

**Hold's three largest wins, traced.** Each assault was traced branch by branch, each response measured once, on the code of the rerun before and again on this one. The rerun measures Buy them off as a habit, which a trace of one answer does not; where the two differ, it is said.
- **Farpoint, 20261921, its second assault.** A raider of 11 besieges Farpoint at 143.2 h; the outpost's clock runs out at 167.2 h. A second raider of 4, sent by the plan a day later, docks at 166.7 h. Under Hold the siege is still running: the second raider joins it, and both leave with the one sack at 167.2 h. The garrison of 2 is kept. Under the scuttle, carried out at 161.2 h, six hours before the clock runs out, and under Buy them off, paid at 144.2 h, the second raider finds no siege. It meets the garrison of 2, takes it, starts a siege of its own and sacks Farpoint a day later, stopping its output until 358.7 h where Hold's sack stopped it until 335.2 h. The 2 points lost there change who is left for a later fight, and a later fight elsewhere costs 6 points in every branch and one more in the scuttle and Buy them off branches. Before: Hold 762.9 materials held, Buy them off 666.2, the scuttle 654.2.
- **Vesper Works, 20261353, its second assault.** A raider of 11 besieges the Works at 254.1 h; the works' clock of three days runs out at 326.1 h. A raider of 9 docks at 322.6 h, inside Hold's siege and after the scuttle at 320.1 h. Under Hold it joins the siege and leaves with its sack. Under the scuttle and Buy them off it starts a siege of its own, which holds the port when the convoy to Halla is due to sail at 360 h. The convoy's 30 propellant are taken at the dock, and the Works are sacked again. Under Hold the convoy sails, and is in flight at the read, its cargo counted as held. Before, Hold led Buy them off by 62.1 materials; 30 propellant aboard is 90 of them, and the first sack, which Buy them off avoided, gives some of it back.
- **Vesper Works, 20261850, its second assault.** The same shape: a raider of 9 besieges the Works at 106.2 h, its clock runs out at 178.2 h, and a raider of 7 docks at 175.6 h, inside Hold's siege and after the scuttle at 172.2 h. Under the scuttle and Buy them off the second siege holds the port when the convoy to Halla is due out at 192 h, and takes its 30 propellant. Before, Hold led Buy them off by 61.4 materials.
- **On this code, measured once, nothing changes but the price.** Buy them off pays 35 materials' worth in kind at Farpoint and is left with 668.2, and Hold still leads it by 56.9 and 61.6 materials at Vesper Works.
- **Measured as the habit, Buy them off now wins all three.** Before, the habit paid only the first raider: the second payment was not on offer, and its branch held against the second siege as the trace does. Now it pays the second raider too, so there is no second siege, no garrison lost and no convoy taken at the dock. At Farpoint it pays 35.1 and then 56.0 materials' worth and holds 781.3, 18.4 over Hold. At Vesper Works on 20261353 it pays 23.2 and 44.0 and leads Hold by 52.3; on 20261850 it pays 23.2, 46.0 and 48.8 and leads Hold by 38.3.

**What decides them: partly the rules, mostly the measurement.**
- **The rule is working as written.** A raider that docks at a settlement already under siege joins it: the siege's clock does not start again (`World::UpdateSiege`), and every attacker leaves with the sack (`World::Sack`). So a siege that is still running absorbs a second raid, and the response that ends it early, a scuttle six hours before the clock or a buy-off at once, leaves the settlement open to a fresh siege. That is a real property of the rules, and it is worth the owner's look: the second raider takes nothing of its own, and only Hold keeps the siege running long enough to absorb it.
- **The size of the win comes from the plan.** The generator draws a fortnight's raids in advance and sends them whatever happens, so two raids can reach the same settlement a few hours apart. In all three the second raider docks in the hours between the scuttle and the end of Hold's clock: 26 minutes before it at Farpoint, 3.5 and 2.6 hours before it at Vesper Works. A raider base that saw its first raid succeed or be paid would not send a second to arrive in that window, and a player would see it coming. So these wins measure a coincidence of the plan's timing as much as the rules.
- **The read adds to the two at Vesper Works.** The convoy that Hold lets sail is in flight at the read and lands after it, at Halla, so it counts as held without the risk of its arrival. That is the owner's rule for cargo in flight, and it is applied the same way to every response; here it decides which side of the read most of the margin falls.
- **On this rerun the measurement decides them the other way.** Paying the second raider is what the habit does with a plan that sends one whatever happened to the first. Hold's largest wins now are at Vesper Works on 20261749, its second assault (44.5 materials over the next best), where the habit paid three times, 41.2, 72.0 and 160.0 materials' worth; and at Tuve on 20261548 and 20262154 (32.0 and 26.6). Hold wins by more than a material in 33 assaults, against 35. These were not traced.

**How it was run.** The same driver and script, on 563ea2e, with GCC 13 at -O2 on four processes: 743 s for the two policy arms and 7,714 s for the counterfactual arm, about 31 s a fortnight a process. The traces are of the same fortnights on the code of the rerun before, whose figures they reproduce, and on 563ea2e, by a probe that applies each response once and follows the fortnight to the read. The rerun's summary, and its comparison with the rerun before, are kept beside this file in `Rules1-Checks/`, as `BuyOffRerun-Summary.md` and `BuyOffRerun-Compare.md`; the rows are not.

## Delay scales

**Measured before C-08's mend, and not measured again.** C-08 stopped a contact dark inside hard-burn cover being read as inbound on the nearest point of its growing circle (`CommonLogic/Track.cpp`, `IsInbound`). On five Arden fortnights, streams 8 to 12 of `ScaleTests`' traffic, the mend removes 6 to 12 "unknown contact inbound" situations from each. On three of them two of those were about a raider that did dock there later, and the rest about none; every raider that docked at a settlement was still warned, by its first situation, before it arrived. The figures below were not taken again after it.

**The question.** G1: the decisions that differ between delay scales 100, 500 and 0 are counted. At the Pale, if fewer than one in five differs between 100 and 0, the delay is decoration there, and "layout or thrust" (`GameDesign.md` 3.2) is decided on the scale-500 run.

**The arms.** The same thousand fortnights, run under the same policy at scales 0 and 500. An occurrence is matched across arms by:
- its region, its kind, its subject and its contact;
- how many earlier situations of the region had the same subject and contact.

The delay moves when a contact is seen, so a few occurrences are raised in one arm only; each counts as a decision that differs. Before and after are the runs of the first check. After, the desk is read on b03a38b, with the governor's act-by reported to the seat and D60's near summaries. The policy there is the same as at 9258dc0, row for row; only what the desk offers moved.

**The ruler.** Under doctrine alone the delay changes almost nothing: a governor applies the same default at any scale. What it changes is whether the seat can answer in time. So the fixed policy has a ruler who never leaves the desk, and a fixed book of answers:
- For each occurrence, the book holds the answer the first check found best at scale 100: the policy's own answer while that is among the best, and otherwise the response that held most.
- Where the ruler can answer, and the book differs from what doctrine does, the decision is the book's. Otherwise it is doctrine's, or nothing if the situation ended unanswered.
- The book is the same in every arm, so a decision differs only because the delay changed who could answer, or what was raised.

Two readings of "can answer" are counted:
- **The desk's:** the seat's desk offered it as a decision at some 10-minute step. An order sent then lands before act-by, and the window is at least `SHORT_WINDOW_HOURS` (MvpPlan 3.11).
- **Reach:** at some step the seat had heard of it, unanswered, and an order sent then would land before the governor's own act-by, however short the window.

The ruler's answers are not fed back into the run: each arm is the policy's run, and the decisions are read off it. A decision's consequences therefore do not change the later occurrences.

**Who could answer.** Occurrences in each arm, and how many the ruler could answer:

| Region | Scale | Occurrences, before | after | Answered by doctrine, before | after | On the desk, before | after | Reachable by an order, before | after |
|---|---|---|---|---|---|---|---|---|---|
| Home | 100 | 27,762 | 26,807 | 17,645 | 17,121 | 13,298 | 18,284 | 24,327 | 23,899 |
| | 500 | 27,780 | 26,793 | 17,554 | 17,012 | 12,362 | 17,998 | 18,856 | 18,841 |
| | 0 | 27,553 | 26,596 | 17,703 | 17,187 | 13,125 | 18,065 | 25,133 | 24,543 |
| Vesper | 100 | 20,287 | 16,300 | 15,937 | 12,850 | 5,468 | 8,457 | 14,197 | 12,799 |
| | 500 | 20,494 | 16,497 | 16,197 | 13,093 | 5,650 | 8,694 | 14,332 | 12,913 |
| | 0 | 20,213 | 16,221 | 15,848 | 12,705 | 5,393 | 8,376 | 14,154 | 12,757 |
| The Pale | 100 | 6,686 | 5,286 | 5,380 | 4,204 | 1,195 | 2,698 | 3,483 | 3,490 |
| | 500 | 6,671 | 5,318 | 5,365 | 4,188 | 0 | 0 | 1,276 | 1,285 |
| | 0 | 6,691 | 5,276 | 5,385 | 4,206 | 2,166 | 3,164 | 4,986 | 4,683 |

- **The seat's position.** The seat spends the fortnight at Vesper Works, a light-second from Vesper and 20 minutes from Home. There the delay is small at any scale, and the desk's six-hour floor decides more than the light does.
- **Assaults.** Every assault has an hour before doctrine applies, so the desk never offers one, at any scale, though an order could reach most of them.
- **What the act-by fix changed.** It is what moves the desk column after:
  - With the governor's own act-by reported, a settlement's threat is no longer bounded by the contact's arrival alone, and convoys reach the desk.
  - The desk offers 9,736 more occurrences at scale 100 and 228 fewer, out of 48,393. The figures at 0 and 500 move by about as much.
  - At the Pale it offers 2,698 at scale 100 after, against 1,195 before, and still none at 500.
  - Reach reads the governor's own act-by, which did not move, so the reach columns change only with the occurrences.

**Decisions that differ.** A decision is counted when one arm or the other applied a response. It differs when the two applied different ones, or when only one arm raised it.

| Region | Arms | Desk: decisions, before | after | Desk: differ, before | after | **Share, before** | **after** | Reach: decisions, before | after | Reach: differ, before | after | **Share, before** | **after** |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| Home | 100 and 0 | 18,117 | 17,939 | 613 | 615 | 3.4% | 3.4% | 18,469 | 17,958 | 608 | 626 | 3.3% | 3.5% |
| | 100 and 500 | 18,103 | 17,913 | 877 | 817 | 4.8% | 4.6% | 18,456 | 17,932 | 2,116 | 2,122 | 11.5% | 11.8% |
| | 500 and 0 | 18,271 | 18,101 | 1,158 | 1,114 | 6.3% | 6.2% | 18,626 | 18,122 | 2,396 | 2,425 | 12.9% | 13.4% |
| Vesper | 100 and 0 | 16,158 | 13,107 | 517 | 422 | 3.2% | 3.2% | 16,324 | 13,163 | 510 | 412 | 3.1% | 3.1% |
| | 100 and 500 | 16,486 | 13,449 | 832 | 744 | 5.0% | 5.5% | 16,651 | 13,501 | 798 | 715 | 4.8% | 5.3% |
| | 500 and 0 | 16,518 | 13,493 | 971 | 950 | 5.9% | 7.0% | 16,686 | 13,548 | 936 | 913 | 5.6% | 6.7% |
| **The Pale** | **100 and 0** | 5,385 | 4,324 | 423 | 80 | **7.9%** | **1.9%** | 5,489 | 4,325 | 960 | 919 | **17.5%** | **21.2%** |
| | 100 and 500 | 5,388 | 4,350 | 489 | 558 | 9.1% | 12.8% | 5,491 | 4,396 | 885 | 489 | 16.1% | 11.1% |
| | 500 and 0 | 5,388 | 4,382 | 902 | 581 | 16.7% | 13.3% | 5,491 | 4,383 | 1,835 | 1,349 | 33.4% | 30.8% |
| All | 100 and 0 | 39,660 | 35,370 | 1,553 | 1,117 | 3.9% | 3.2% | 40,282 | 35,446 | 2,078 | 1,957 | 5.2% | 5.5% |
| | 100 and 500 | 39,977 | 35,712 | 2,198 | 2,119 | 5.5% | 5.9% | 40,598 | 35,829 | 3,799 | 3,326 | 9.4% | 9.3% |
| | 500 and 0 | 40,177 | 35,976 | 3,031 | 2,645 | 7.5% | 7.4% | 40,803 | 36,053 | 5,167 | 4,687 | 12.7% | 13.0% |

Of the decisions that differ, those raised in one arm only, for the desk's ruler after: Home 155, 207 and 329; Vesper 145, 418 and 499; the Pale 15, 100 and 85, in the table's order. At the Pale nearly every difference is the ruler's answer against doctrine's.

**What the Pale's differences are.** By situation, after, between scale 100 and 0:
- **For the desk's ruler, 80 differ:**
  - 5 of 2,739 inbound contacts;
  - 75 of 640 threats to a settlement;
  - none of 945 assaults.
- **For the reach ruler, 919 differ:**
  - 34 inbound contacts;
  - 859 of 945 assaults;
  - 26 threats.

**Why the desk's figure fell, and what the act-by fix moved.**
- **Before, almost every difference at the Pale was an inbound contact:** 423 of 3,916, where the desk offered the contact with the delay off and not at scale 100, and the book's shadow overruled doctrine's stand-to.
- **After, doctrine shadows such a contact itself.** The book and doctrine agree, so the ruler has nothing to change whether or not the desk offers it: 5 of 2,739 differ.
- **Before the act-by fix,** on the same policy, the desk's ruler differed in 3.6% at the Pale between 100 and 0, in 8.8% between 100 and 500 and in 10.9% between 500 and 0.
- **With the fix,** threats to a settlement reach the desk at scale 100 that were short windows before. That takes 100 and 0 to 1.9%, and raises 100 and 500 to 12.8% and 500 and 0 to 13.3%.
- Elsewhere the fix moves no region's share by more than half a point.

**Why the reach ruler's figure rose.** It reads the same as before for all but the assaults.
- An assault at the Pale has an hour before doctrine holds. An order from Vesper Works, five light-hours away, can meet that hour only with the delay off, and the book buys the raiders off where doctrine holds.
- 850 of the 934 assaults at the Pale therefore differ between 100 and 0 before, and 859 of 945 after. With fewer inbound contacts after, they are a larger share of fewer decisions.

**G1's reading at the Pale.**
- **For a ruler who answers what the desk offers, the delay is decoration at the Pale, before and after.** Fewer than one decision in five differs between scale 100 and 0: 7.9% before, 1.9% after. By G1's rule, "layout or thrust" is decided on the scale-500 run. There 12.8% differ between 100 and 500, and 13.3% between 500 and 0.
- **For a ruler who answers whatever an order can reach, the delay was decoration before (17.5%) and is not after (21.2%).** But it crosses the line only on the assaults the desk never offers. Without them, 60 of 3,380 decisions differ (1.8%).

So the verdict turns on whether the ruler can answer an assault in its hour. The desk says not: it offers no window under six hours.

**Layout or thrust is not decided on these figures.** The owner deferred it to the delay comparison run after the catalogue changes above, which reports the Pale for 100 and 0, 100 and 500, and 500 and 0, for both rulers, with assaults and without (`GameDesign.md` open item 18).

### The rerun at the Pale

The same three arms, on the rerun's fortnights, with the answer book taken from its counterfactuals. Decisions at the Pale that differ, for both rulers, with assaults and without:

| Ruler | Arms | Decisions | Differ | **Share** | Without assaults: decisions | differ | **share** | Before: share | without assaults |
|---|---|---|---|---|---|---|---|---|---|
| The desk's | 100 and 0 | 4,667 | 93 | **2.0%** | 3,651 | 93 | **2.5%** | 1.9% | 2.4% |
| | 100 and 500 | 4,687 | 586 | **12.5%** | 3,671 | 585 | **15.9%** | 12.8% | 16.4% |
| | 500 and 0 | 4,724 | 612 | **13.0%** | 3,708 | 611 | **16.5%** | 13.3% | 16.9% |
| Reach | 100 and 0 | 4,670 | 1,002 | **21.5%** | 3,654 | 70 | **1.9%** | 21.2% | 1.8% |
| | 100 and 500 | 4,740 | 519 | **10.9%** | 3,724 | 518 | **13.9%** | 11.1% | 14.1% |
| | 500 and 0 | 4,727 | 1,452 | **30.7%** | 3,711 | 520 | **14.0%** | 30.8% | 14.3% |

- **Nothing the owner decided moved the Pale.** Every share is within half a point of the run before.
- **By situation, between scale 100 and 0:** for the desk's ruler, 9 of 2,975 inbound contacts, none of 1,016 assaults and 84 of 676 threats differ. For the reach ruler, 41 inbound contacts, 932 of 1,016 assaults and 29 threats differ.
- **The reading is unchanged.** For the desk's ruler the delay is decoration at the Pale between 100 and 0, with assaults or without, and 12.5% to 16.5% of decisions differ against scale 500. For the reach ruler it is not decoration between 100 and 0 (21.5%) only because of the assaults, which an order from Vesper meets inside their hour only with the delay off. Without them, 1.9% differ.

**Layout or thrust stays open** (`GameDesign.md` open item 18, the owner's decision of 5 December 2026). These figures show that neither makes the delay decisive at the desk. The desk's six-hour floor hides the one situation where the delay decides, an assault, so the floor is a candidate alongside layout and thrust. The three are weighed after G1's play half.

**What it does not measure.**
- **A ruler's answers change nothing downstream.** They are read off each arm's policy run, not sent. A decision's consequences do not change the later occurrences, so the counts are of first-order differences.
- **The book is scale 100's.** At scale 0 or 500 the best answer to an occurrence could itself differ; the ruler is fixed so that only the delay varies.
- **One seat, at Vesper.** The court ship docks at Vesper Works on the first Tuesday and stays. A seat at Halla would see Vesper as Home is seen here.

**How it was run.** The same driver, without counterfactuals. Before: 748 s for both arms on four processes. After: 975 s for the arms at 9258dc0, and 1,982 s for all three arms at b03a38b, run alongside the counterfactual arm.

### The rerun at the Pale, with the buy-off paid from the loot

The same three arms, on 563ea2e, with the answer book taken from the counterfactuals of *The rerun with the buy-off paid from the loot*. Decisions at the Pale that differ, for both rulers, with assaults and without:

| Ruler | Arms | Decisions | Differ | **Share** | Without assaults: decisions | differ | **share** | Before: share | without assaults |
|---|---|---|---|---|---|---|---|---|---|
| The desk's | 100 and 0 | 4,667 | 93 | **2.0%** | 3,651 | 93 | **2.5%** | 2.0% | 2.5% |
| | 100 and 500 | 4,687 | 586 | **12.5%** | 3,671 | 585 | **15.9%** | 12.5% | 15.9% |
| | 500 and 0 | 4,724 | 612 | **13.0%** | 3,708 | 611 | **16.5%** | 13.0% | 16.5% |
| Reach | 100 and 0 | 4,670 | 1,017 | **21.8%** | 3,654 | 70 | **1.9%** | 21.5% | 1.9% |
| | 100 and 500 | 4,740 | 519 | **10.9%** | 3,724 | 518 | **13.9%** | 10.9% | 13.9% |
| | 500 and 0 | 4,727 | 1,467 | **31.0%** | 3,711 | 520 | **14.0%** | 30.7% | 14.0% |

- **The policy arms did not move.** Doctrine answers an assault by holding, and the price changed only Buy them off, so every arm's run is the one before, row for row. What moved is the book, at the assaults where Buy them off took the best answer from Hold or the scuttle.
- **For the desk's ruler, nothing differs from the rerun before.** The desk offers no assault, so the book's change never reaches it.
- **For the reach ruler, 15 more assaults differ** between scale 100 and 0, and between 500 and 0: 947 of the 1,016 assaults at the Pale between 100 and 0, against 932. Without assaults, nothing moved. By situation, between scale 100 and 0, 41 inbound contacts and 29 threats differ, as before.
- **The reading is unchanged.** For the desk's ruler the delay is decoration at the Pale between 100 and 0, with assaults or without, and 12.5% to 16.5% of decisions differ against scale 500. For the reach ruler it is not decoration between 100 and 0 (21.8%) only because of the assaults, which an order from Vesper meets inside their hour only with the delay off. Without them, 1.9% differ. Layout or thrust stays open (`GameDesign.md` open item 18).

**How it was run.** The policy arms of the rerun, 743 s on four processes; the reach and the desk read off them, as in *The rerun at the Pale*.

## Question 18 at Tessaly Reach (D272)

**The question.** Open question 18 asks how the delay is brought forward, by layout or by thrust, and the one measure so far, the rerun at the Pale above, found the delay decisive at the desk nowhere but in an assault. D272 asks it again of Valen: a governed colony at Tessaly Reach, with the light delay on and off, counting the requests answered differently. This is Plan item N-09. It records what the run counted. Whether that answered question 18 was the owner's call, and the owner answered it for stage B on 14 December 2026 (D285).

**Two books, and why.** The run was first made with one book, which sends whatever the governor drafted as soon as the seat can send it. **That book cannot answer differently**: every request it can answer it sends, so the delay can change when it answers and nothing else. It found no request answered differently, which is what it could not fail to find. The owner decided on 14 December 2026 that the run be made again with a book whose answers read the seat's view at the moment it looks, before question 18 is answered. Both books are run, and both are kept.

**The world.** Valen, seed 20261211, the home of `RequestTests` at Cradle with a Shipyard 3, the seat and Pale Harbor's sensor reach, and the four items of research that stage B needs. In the first session a settler leaves for Tessaly Reach under a steady governor, and a guard is built behind it. The freighter is ordered as soon as the home's stores pay for it above their reserves, tried each hour: on day 3.5. The settler lands on day 32.8, and the colony is founded on day 34.8, 34.8 AU outside Hollin: its light takes 4.8 hours to Cradle. B's raid on the colony (SB.10), strength 1, is aimed at Tessaly Reach; it leaves the base on day 21.8 and lands on day 38.65, the fourth day of the run. No production change was needed: the raid's target is the test's own raid plan.

**The arms.** The fortnight from the founding, with the delay at the game's scale of 100 and at 0, on streams 5, 6 and 7, under each book.

**The ruler.** It looks at the pacing model's normal pattern, 08:00, 12:30, 18:00 and 22:30, and answers from the seat's view only. Both books refuse leave to found, since stage B holds one colony (D143).

| Request | The book that sends the draft | The book that reads the view |
|---|---|---|
| Project | sends the drafted plan | sends it only if the colony's stores, as the seat last heard them, cover the level's cost above their reserves; otherwise refuses |
| Reinforcements | sends the drafted guard once one is docked at home; until then waits | sends it only if the seat has heard of the raid and a guard is docked at home; otherwise refuses |
| Goods | sends the drafted cargo once a freighter is home and home's stores spare a load; until then waits | the same, but refuses where the first book waits |

The draft is there only while a guard is docked at home, or a freighter is home and home's stores spare a load, so for reinforcements and goods the two books differ only in refusing where the first waits. For a project the second book adds the reading of the colony's stores.

**Matching.** A request is matched to one of the other arm's of the same kind raised within one of the ruler's slots of it, a slot being the time between two of the ruler's looks, the nearest pairs first. A matched pair is alike when it was answered alike and asked the same: the same module and level for a project, the same store for goods. The requests left are then matched within three slots, the nearest first, and count as **moved**, not as raised in one arm only. Beside both, requests are matched by kind and ordinal. The figure against G1's line of one in five is given two ways:
- **by the slot rule:** matched and answered differently, plus raised in one arm only, over every request raised, a matched pair counted once;
- **counting the moved:** the same, with a moved pair counted once, and as differing only if it was answered differently.

### The table

Each stream gives the same figures under each book. The stream sets the dice and the sensors' band, and nothing in this fortnight turns on either.

| Arm | The book that sends the draft | The book that reads the view |
|---|---|---|
| Delay on | project Command 4, day 34.96, sent; Command 5, day 35.68, sent; reinforcements and project Defences 1, on the raid's sighting on day 36.63, both sent; Defences 2, day 37.74, sent | Command 4, day 34.96, refused; reinforcements and Defences 1, day 36.63, sent; Defences 2, day 37.74, refused; Defences 2 again, day 38.94, refused |
| Delay off | the same five, sent: day 34.96; day 35.43; day 36.62 for the two on the sighting; Defences 2 on day 36.79 | the same five, answered the same: day 34.96; day 36.62; Defences 2 on day 36.79 and again on day 39.12 |

| Count, each stream | Sends the draft | Reads the view |
|---|---|---|
| Matched, and answered alike | 4 | 4 |
| Matched, and answered differently | **0** | **0** |
| Raised in one arm only, by the slot rule | 2 | 2 |
| of them moved, answered alike | 1 pair | 1 pair |
| **Differing, by the slot rule** | **2 of 6** | **2 of 6** |
| **Differing, counting the moved** | **0 of 5** | **0 of 5** |
| Differing by kind and ordinal | 0 of 5 | 0 of 5 |
| The ruler's median wait from drafting to its answer | 7.4 h with the delay, 3.0 h without | 9.1 h with the delay, 3.6 h without |

Over the three streams: by the slot rule 6 of 18 under each book; counting the moved, 0 of 15; by kind and ordinal, 0 of 15.

- **No request is answered differently under either book.** The second book refuses Command 4 and both requests for Defences 2, and sends reinforcements and Defences 1, in both arms alike. The colony's stores as the seat hears them, 4.8 hours late or at once, fall on the same side of a level's cost each time.
- **The delay moves one request.** With it, Defences 1 lands later at the colony, so its governor asks for Defences 2 on day 37.74 rather than day 36.79, three of the ruler's slots apart. The slot rule counts it once in each arm, which is the whole of its 2 of 6; counted as moved, it is alike.
- **So the figure depends on the method, and the answers do not.** Above G1's line by the slot rule, a third; at none counting the moved and by kind and ordinal. In every reading the delay moved the timing of one project and changed no answer.

### Goods

**No goods request is raised under either book, in the fortnight or in 21 days.** The freighter was ordered as early as the home's stores allowed, on day 3.5, and the run was tried at 21 days from the founding: the same five requests in each arm, and no more. A colony's governor builds only above its keep, so a store falls below its reserve, which is what a goods request asks about (D114), only when a Depot raises the reserve or a raid takes from the store; in this run neither happens. The test runs 14 days. `RequestTests` gets a goods request by making a Depot the colony's project; that would be a choice of scenario, and was not made here.

### How far it holds

Measured once, with the test changed outside the repository, and **not held by a test**, under the book that sends the draft: on streams 5 to 12, and on stream 5 under each temperament (steady, cautious, bold) with the colony's raid at strength 1, 2, 3 and 5. Every run gave no request answered differently and the same moved request for Defences 2. Against a raid of 2 or more, both arms raise a sixth request, matched and alike: 2 of 7 by the slot rule, the ruler's median wait 9.1 hours against 3.6. The book that reads the view was measured on streams 5 to 7 only, and at 21 days.

### What it does not test

- **Five requests a fortnight is a thin sample.** No goods request and no leave to found is raised; reinforcements are asked once.
- **The reading book's test of a project is strict.** It reads the stores as they stand, without what the colony makes before the order lands, and refuses Command 4 at the founding in both arms. A book that counted the stores' rate as the seat heard it would sit nearer the line, where 4.8 hours could change an answer; it is not run here.
- **The colony's outcome is not counted.** Whether it is besieged or sacked, and what a later or refused Defences level costs, is not compared between the arms.
- **No other layout or thrust.** The run compares the delay on and off at Tessaly's distance; it does not move Tessaly or change a ship's thrust.

### The test

`Tests/GameLogicTests/TessalyTests.cpp`, `TheDelayAtTessalyKeepsItsMeasuredCountWhenTheBookSendsTheDraft` and `…WhenTheBookReadsTheView` (one test until 25 December 2026, split by book in ADR-053's amendment of that day), runs the two arms on each of the three streams under each book, logs every request of each arm and the counts above, and holds the requests raised in each arm and the counts on each stream. It needed no change to the game. The figures were taken in this repository's cloud container with GCC 13 at -O2, where the test takes 5.9 seconds; CI's Debug build has run the engine about 13 times slower (ADR-011), so it should cost CI about 75 seconds; its own time is to be read from CI's log.
