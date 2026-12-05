# Rules 1: the checks of S4.11

The results of MvpPlan S4.11: the rules of section 13 held by tests, headless, under fixed policies, with how each was measured. They feed gate G1 (MvpPlan section 15).

## The scripted night

**The question.** Does presence still pay (`GameDesign.md`, risk 10)? D54 keeps a guard that would lose inside the walls, provisionally, until the night has been run for a ruler who visits four times a day, one who checks every half hour and one who never leaves, under that rule and under the alternative, *withdraw*. G1 asks that what is lost for good differs between the three by under a tenth of a week's output under at least one guard rule. One scripted night passed that test. A variation of it did not, and the owner's answer of 5 December 2026 is that G1 must hold on every night of a set, not on one night. A night that fails is a finding for the owner and is recorded as failing; nothing here fixes one.

**Verdict: G1 fails on the set.** Its criterion holds on five of the nine nights and fails on four, under both guard rules. Each failure turns on the dug-in point and on whether the ruler was awake between the moment the raider lit its drives and its arrival. On two nights presence pays: a sleeping ruler's guard fights and is destroyed where a waking ruler's shadow would have made it refuse. On the other two, absence pays: a waking ruler's cover takes the guard out of its works, and it loses a fight it would have won dug in. The guard rule changes nothing that is lost on any night of the set within the day each night is counted for. A week later it changes up to 5.7 materials on three nights, through a raider nobody identified, and no verdict.

### The set

**The world.** Section 12's desk at seed 20261205, stream 100, with its convoys sailing. It is Tuesday: the court ship, which carries the seat, docked at Vesper Works at 07:00, so the Vesper Guard of 3 and the court ship of 1 are there. A raider lights its drives at Ashfall, 300,000 km away, and flies to Vesper Works at 1 g, which takes 3 hours 4 minutes. Vesper Works is developed, so its clock is 72 hours. Nothing can relieve it: Vesper's only force is the guard, and Home is 4.4 days away.

**Nine nights**: three arrival times and three strengths, every combination.

| Arrival | Drives lit | Who is awake while it flies |
|---|---|---|
| Tuesday 22:15, just after the last evening visit | 19:11 | all three. The four-visit ruler sees it at 22:00. This is section 14's night. |
| Wednesday 01:20, deep in the night | 22:16 | the half-hour ruler, at 22:30 and 23:00, and the one who never leaves. The four-visit ruler looked last at 22:00. |
| Wednesday 06:45, just before the morning visit | 03:41 | only the one who never leaves. The other two next look at 07:00, after it has arrived. |

The guard and the court ship count 4, and 5 dug in. At the governor's accepted odds of one and a half to one, a guard that counts 5 fights a contact counted at up to 7, and one that counts 4 fights up to 6. The sensors show a burning force's strength within a point either way (D52), and the governor counts the middle of the band. On stream 100 every raider of the set is seen a point high.

| Raider | Counted | Against the guard's acceptance |
|---|---|---|
| 5 | 6 | below it: the guard fights dug in, and fights when it covers |
| 6 | 7 | at it: the guard fights dug in, and refuses once a shadow has taken a point away |
| 8 | 9 | above it, at double the guard's strength: the guard refuses. This is section 14's raider. |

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

Where an answer's own condition does not hold, the governor applies the default, as it does for any order. Between looks, doctrine applies, and every region's doctrine is the governor's defaults.

**What is counted.** What is lost for good, by D57, as `SweepTests` and ADR-011 count it: 20 materials a point of strength, 3 a unit of propellant, materials at face value, less the use that rationing saved. Each night is measured against the same days without the raid, under the same guard rule, with nobody looking. A week's output is the struck region's: Vesper Works makes 4 propellant a day and Vesper Cut 2, which is 42 a week, 126 materials at D57's price; a tenth of it is **12.6 materials**.

**How long.** Each run ends a day after the raider arrives. On every night of the set the raid is over by then: the raider has been bought off or beaten, and it is home at Ashfall, which the test checks. From the end of that day to the following Tuesday, nothing that is counted moves on any night. The first scripted night was run for ten days, so that a sack would be counted in full; no ruler here lets a clock run out. Run for ten days, the set gives the same verdicts, and its figures move only through something that happens the following Tuesday (see *The guard rule*).

**The raider is placed when it lights its drives.** Until then it is docked at Ashfall and dark, and no sensor sees it. Placing it at the start gives the same figures, over the whole set and at ten days as well, at three times the cost, because every sweep of every sensor solves for it.

### The table

What was lost for good, in materials, with the points of strength lost where there were any. Every figure is the same under both guard rules.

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

A raider of 4 and one of 7 were run outside the set as well. A raider of 4 holds on all three nights, every ruler losing 40.3 to 41.5 with 2 points. A raider of 7 gives the figures of a raider of 8 on every night.

### Why four nights fail

**A raider at the guard's acceptance, at 01:20 and at 06:45: presence pays, by 80.6 to 81.5.** This is the failure the owner's variation found, now on two nights.
- *A ruler awake while it flies* answers the unknown contact by its rule. Without its dug-in point the guard is 4 against 7, worse than one and a half to one, so the ruler shadows. The shadow is the court ship, so the Vesper Guard of 3 is left at Vesper Works and counts 4 dug in. Against 7 it refuses, and the guard rule takes it inside the walls or to Vesper Cut. The raider besieges, and the ruler buys it off for 20 at once, or at 07:00 if it is asleep by then. No strength is lost.
- *A ruler asleep while it flies* has sent no shadow, and doctrine stands Vesper Works to. The guard and the court ship count 5 dug in and accept 7. The raider's true strength is 6. Each side loses half the other's strength, 3 and 2, and the die, a 6, adds a fourth point to the weaker side. The guard and the court ship are destroyed, the raider of 4 holds the field and besieges, and the ruler buys it off at 07:00. Four points are 80 materials.
- The guard rule is never read on the sleeping ruler's side, because the guard fights instead of refusing. On the waking side it decides only where the guard spends the night. Without the die's 6 the sleeping ruler loses 3 points, 60 materials, and the night still fails.

**A raider below it, at 01:20 and at 06:45: absence pays, by 39.4 and 39.7.**
- *A ruler awake while it flies* covers the approach. Without its dug-in point the guard is 4 against 6, which it accepts. A covering guard has come out to meet the enemy and is not dug in (section 13), so it fights 4 against the raider's 5. Each side loses 2, and the die, a 6, costs the guard a third point. The raider of 3 holds the field against 1, the guard falls back to Vesper Cut, and the raider besieges until it is bought off for 20.
- *A ruler asleep while it flies* has not covered, so the guard and the court ship stay dug in, count 5 against 6, and fight 5 against 5. Each side loses 2, which leaves them level at 3, and the side that was there first holds the field. The raider goes home: 2 points lost, no siege and no payment.
- The rule the rulers answer by reads the guard without its dug-in point, which is what a cover fights with. Where the guard would have held dug in, a cover throws that point away. Without the die's 6 the covering guard still loses the field, 2 against 3, and the night still fails, by about 20.
- At 22:15 the four-visit ruler sees the contact at 22:00 and covers as well, so all three lose alike.

**A raider above it holds on every night.** Every guard refuses, every ruler buys the raider off, and no strength is lost. A ruler asleep pays from 07:00 rather than at once, and loses up to 1.5 more in output for the hours between.

### The guard rule (D54)

On no night of the set does the guard rule change what any ruler loses, in strength or in materials, inside the day each night is counted for. The same is true of the nine nights on each of streams 101 to 107. Where the guard refuses, the rule decides where it spends the night and nothing else, as on the first scripted night. Where it fights, the rule is not read.

**Ten days on, it does, through the raider nobody identified.** Run for ten days, the verdicts are the same, and the figures of the six nights after midnight move:

| Arrival | Raider | Inside the walls | Withdraw |
|---|---|---|---|
| Wed 01:20 | 5 | 46.9, 81.2, 80.3 | the same |
| Wed 01:20 | 6 | 107.5, 20.6, 20.6 | the same |
| Wed 01:20 | 8 | **27.5**, 20.6, 20.6 | **22.7**, 20.6, 20.6 |
| Wed 06:45 | 5 | 47.2, 47.2, 80.6 | the same |
| Wed 06:45 | 6 | 107.5, 107.5, 20.6 | the same |
| Wed 06:45 | 8 | **27.5, 27.5**, 20.6 | **22.4, 21.8**, 20.6 |

The nights at 22:15 move by 0.3 at most.
- A raider that no ruler shadowed is never identified. It goes home, and its drive cuts at Ashfall, out of every sensor's view. Vesper's track carries it on along its last line, on rails (MvpPlan 3.5), and from Wednesday afternoon that line counts as inbound to Vesper Cut.
- Nothing makes Vesper's governor look again until the weekly convoy loads at Vesper Works on the next Tuesday at 07:00. The governor then raises unknown contact inbound at Vesper Cut, and doctrine stands it to. Run without the convoys, the situation never opens.
- When the guard was taken inside the walls, nothing at Vesper Cut can shadow, so Vesper Cut stands to until the run ends: 5.7 to 6.3 materials over nearly four days, and more the longer the run.
- Under withdraw, the guard that refused on the raider of 8 has been at Vesper Cut since the night. The ruler's shadow is carried out, it identifies the raider within hours, and the stand-to ends. That costs 0.6 to 1.2.
- On the nights the guard fought, it is either destroyed or still at Vesper Works, under either rule, so the two rules move alike.

So the set has three nights and rulers where the guard rule changes what a ruler who answers loses: the four-visit ruler at 01:20, and the two sleeping rulers at 06:45, against a raider of 8. In each case the difference is 4.8 to 5.7 materials and arises a week later, from where the guard happened to be, not from what became of it on the night. No verdict changes. D54 stays provisional.

**With nobody looking.** On the first scripted night, the raider of 8 at 22:15, doctrine alone holds Vesper Works and lets the clock run out on Friday at 22:15. Inside the walls that loses **251.4** materials over ten days: the sack's plunder, 7 days of Vesper Works' output, and the guard and the court ship, 4 points, lost with the settlement. Under withdraw it loses **171.4**, because the guard and the court ship had left whole. So the guard rule decides much on that night only for a ruler who does not answer within the 72 hours. Every ruler of the set answers within nine.

### How far it holds

Over streams 101 to 107, the same nine nights under both guard rules fail as follows. The stream sets the point the sensors add or take, and the dice.

| Stream | Counted (5, 6, 8) | Nights that fail G1 |
|---|---|---|
| 100 | 6, 7, 9 | 01:20 and 06:45 at 5 and at 6 |
| 101 | 4, 5, 7 | 01:20 and 06:45 at 5 and at 8 |
| 102 | 6, 7, 9 | 01:20 and 06:45 at 6 |
| 103 | 5, 6, 8 | none |
| 104 | 6, 7, 9 | 01:20 and 06:45 at 6 |
| 105 | 6, 7, 9 | 01:20 and 06:45 at 5 and at 6 |
| 106 | 5, 6, 8 | 01:20 and 06:45 at 5 |
| 107 | 5, 6, 8 | none |

- Every failure is one of the two mechanisms above, and none falls at 22:15.
- **A raider counted 7** fails at 01:20 and at 06:45 on every stream where it occurs, a raider of 8 on stream 101 included. Its sleeping rulers lose 3 or 4 points, and its waking rulers none.
- **A raider the rulers cover against** fails at 01:20 and at 06:45 unless the die favours the covering guard. A covering guard of 4 against a raider of 5 holds the field only on a 1, which costs the raider a third point. Streams 102, 103, 104 and 107 throw the 1, and the cover then loses only the 2 points the dug-in guard loses.
- A raider of 6 counted 5 or 6 holds: dug in or covering, the guard loses 3 points and the field alike. A raider counted 8 or 9 holds everywhere.

### What it does not test

D54's morning choices, to sally or to leave, are orders S4.6 adds; here a ruler's only words are the catalogue's answers. A ruler who changes doctrine or accepted odds is not modelled, nor any night on which the raider would arrive at a settlement with a 24-hour clock and a guard: in Arden every guarded settlement is developed or a home. Every night of the set falls after the court ship docked at Vesper Works. Before it did, the guard is 3 alone, and each edge of acceptance moves down a point.

### The test

`Tests/GameLogicTests/NightTests.cpp`, `EachNightOfTheSetKeepsItsMeasuredShape`, runs the nine nights for the three rulers under each guard rule, against one night without the raid for each arrival and rule: 60 desk runs, stepped a minute at a time. It logs every figure of the table, and holds the shape rather than the figures:
- on every night, the raid is over a day after the raider arrives, with the raider home;
- each ruler loses the points of strength the table gives;
- G1's criterion holds on the five nights and fails on the four, under each guard rule;
- under the two guard rules, every ruler loses the same on every night.

The guard rule is set through `Universe::SetGuardRule`; no new seam was needed. The figures were taken in this repository's cloud container with GCC 13. At -O1 the test takes 0.9 seconds, and at -O0 under AddressSanitizer and UndefinedBehaviorSanitizer 31 seconds, with nothing found. CI's Debug build has run the engine about 13 times slower than GCC at -O1 (ADR-011), so the test should cost CI about 12 seconds; its own time is to be read from CI's log.

Three mutations were tried, and each failed the test:
- a covering guard keeping its dug-in point;
- a dug-in point worth nothing;
- answers to buy them off never carried out.

The ten-day figures, the other strengths and the other streams were taken with a copy of the harness outside the repository, at -O2.

## The attacker's bill

G1 asks that "at least one target repays its capture inside about six weeks, and raiding stores at range does not pay", and `GameDesign.md` D43 asks for "the attacker's bill and prize for every target in the first scenario. If no target pays, a protection comes out."

**Verdict: G1's condition holds, and no protection comes out.** Three captures repay inside six weeks: Vesper Works in under a week, Vesper Cut in about one, and Farpoint in two to three, even from 36 AU away. Brask's repays in 4.6 to 6.5 weeks, about six, and Pale Harbor's, Tuve's and Halla's do not. A raid on stores pays only inside the raiders' own group, where it carries off two and a half to four and a half times its bill; at 2.4 AU and at 36 AU it carries off a sixth to two thirds of its bill, at every thrust, whenever in the week it lands.

### How it was measured

- **The world** is section 12's, as `MakeRulersDesk` builds it: seed 20261205, stream 100, delay scale 100, the governors' default doctrine (Stand to, Hold, Relieve when the clock starts), accepted odds of one and a half to one, and the guard rule inside the walls. The convoys are left out, as the response sweep leaves them out (ADR-011), so that what a sack takes is the stores and not a convoy that happens to leave.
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
| Vesper Works | 72 h | its group | 4 | 24.2: 1.4 propellant, 1 point | 23.0 | 108.4: 10.0 materials, 32.8 propellant | yes | nothing | 42.0 | 0.6 / 0.5 weeks |
| Brask | 24 h | 2.4 AU | 8 | 228.5: 49.5 propellant, 4 points | 161.0 | 56.2: 31.0 materials, 8.4 propellant | no | nothing | 35.0 | 6.5 / 4.6 weeks |
| Tuve | 72 h | 2.4 AU | 8 | 228.5: 49.5 propellant, 4 points | 161.0 | 54.0: 40.8 materials, 4.4 propellant | no | nothing | nothing: a yard | never |
| Halla | plundered after 7 days | 2.4 AU | 10 | 278.3: 66.1 propellant, 4 points | 193.7 | 48.4: 48.4 materials | no | cannot be captured | — | — |
| Farpoint | 24 h | 36 AU | 2 | 163.7: 47.9 propellant, 1 point | 98.0 | 56.7: 7.5 materials, 16.4 propellant | no | nothing | 52.5 | 3.1 / 1.9 weeks |
| Pale Harbor | 72 h | 36 AU | 4 | 383.7: 127.9 propellant | 252.6 | 72.9: 7.5 materials, 21.8 propellant | no | the Pale Guard, 2 points: 40 | 31.5 | 10.9 / 6.7 weeks |

At 0.3 g each bill lies between the two shown, and no verdict changes.

How each target falls to its force:
- **Vesper Cut.** The Vesper Guard of 3 relieves it. Against 3 it fights, both sides lose a point, and the raiders hold the field.
- **Vesper Works.** The Vesper Guard of 3 stands there, dug in. Against 4 it fights, loses two points to the raiders' one, and falls back to Vesper Cut.
- **Brask and Tuve.** Home's reserve of 8, the Home Squadron and E-1, relieves. A raider of 8 ties with it and holds the field, because a tie goes to the side that was there first; a raider of 7 is beaten.
- **Halla.** A raider of 10 fights the dug-in Home Squadron and E-1, holds the field, and plunders Halla seven days later. It stays to plunder again; its bill counts the flight home it would take then.
- **Farpoint.** The Pale Guard of 2 relieves. Against 2 it fights, both lose a point, and the raider holds the field. A relief that loses does not restart the clock.
- **Pale Harbor.** The Pale Guard refuses a raider of 4 and is taken inside the walls, so a capture keeps it. R-1 arrives on Thursday, refuses the raider in its turn, and withdraws to Farpoint.

### How far it holds

- **Over streams 100 to 107** the smallest force is the same everywhere except at Vesper Cut, which falls to 2 on four of the eight streams. Pale Harbor's bill moves with the band the guard sees and the fight it chooses: 299 to 384 at 1 g, so its capture repays in 9.5 to 10.9 weeks, and in 5.3 to 6.7 at 0.1 g. Halla's moves from 278 to 286. No verdict changes, except that Pale Harbor's capture at 0.1 g falls either side of six weeks.
- **Later in the week**, landing on Thursday at 13:00 or on Sunday at 13:00, the stores have grown, and R-1 has doubled the Pale's reserve. Farpoint then needs 4 and Pale Harbor 6, Vesper Cut 4 and Vesper Works 6. The raids at range still do not pay: a sack of Farpoint at 0.1 g carries off 89 to 125 against a bill of 197. Farpoint's capture repays in 3.7 to 6.2 weeks and Pale Harbor's in 10 to 17.
- **From the base of section 14**, 0.3 to 1 AU from Vesper Works, each leg costs a point 1.5 to 2.7 propellant at 1 g instead of Ashfall's 0.2. This is worked out from 3.3's formula and not run. The raid on Vesper Cut then costs 42 to 60 against 92.5, and the one on Vesper Works 51 to 76 against 108. Both still pay, and their captures repay in 1.2 to 2.9 weeks. Such a base is still about 2.4 AU from Home, give or take its distance from Vesper, and about 36 AU from the Pale, so the raids at range change little.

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
- The guard rule *withdraw*, under which Pale Harbor's guard would get away and a capture would keep nothing at once.
- Stores past a week. The MVP has no store limit, so a store grows without end, and a raid late enough would carry off more. D45's limit of about two weeks' output would cap the Pale's propellant near 112 and a sack of Farpoint near 92, still under its cheapest bill of 98.

### The test

`AttackerBillTests` in `GameLogicTests` holds the table's shape at 1 g on stream 100:
- `OnePointLessDoesNotTakeTheTarget`: for every target, a force one point under the table's does not take it.
- `SomeCaptureRepaysAndRaidingStoresAtRangeDoesNot`: every target falls to the table's force; a raid pays inside Ashfall's group and nowhere else, even flown in at 0.1 g; each capture repays inside six weeks, or does not, as the table says, Brask's 6.5 weeks excepted as too close to call; and at least one does.

It makes 19 runs and takes 0.4 s under GCC 13 at -O1 in this container. At the factor of about 13 that ADR-011 measured between that build and CI's MSVC Debug, that is about 5 s in CI; its own time is to be read from CI's log.
