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
