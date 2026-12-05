# Rules 1: the checks of S4.11

The results of MvpPlan S4.11: the rules of section 13 held by tests, headless, under fixed policies, with how each was measured. They feed gate G1 (MvpPlan section 15).

## The scripted night

**The question.** Does presence still pay (`GameDesign.md`, risk 10)? D54 keeps a guard that would lose inside the walls, provisionally, until the same night has been run for a ruler who visits four times a day, one who checks every half hour and one who never leaves, under that rule and under the alternative, *withdraw*. G1 asks that what is lost for good differs between the three by under a tenth of a week's output under at least one guard rule.

**The night.** Section 12's desk at seed 20261205, stream 100, with its convoys sailing. It is Tuesday: the court ship, which carries the seat, docked at Vesper Works at 07:00, so the Vesper Guard of 3 and the court ship of 1 are there. At 19:11 a raider of 8 lights its drives at Ashfall, 300,000 km away, and arrives at Vesper Works at 1 g at 22:15, just after the last evening visit (section 14's "arrival at double strength timed for just after the ruler's last evening visit"). Eight is double what is docked there. Dug in, the guard counts 5; the sensors count the raider at 9, the middle of its band of 8 to 10; that is worse than one and a half to one, so the guard refuses battle and the guard rule decides what becomes of it. Vesper Works is developed, so its clock is 72 hours. Nothing can relieve it: Vesper's only force is the guard, and Home is 4.4 days away.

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

**What is counted.** What is lost for good, by D57, as `SweepTests` and ADR-011 count it: 20 materials a point of strength, 3 a unit of propellant, materials at face value, less the use that rationing saved. Each night is measured against the same days without the raid, under the same guard rule, with nobody looking. Every run ends ten days after the raider arrives, so that a sack, 72 hours of clock and 7 days without output, would be counted in full. A week's output is the struck region's: Vesper Works makes 4 propellant a day and Vesper Cut 2, which is 42 a week, 126 materials at D57's price; a tenth of it is **12.6 materials**.

**Results.** What was lost for good, in materials:

| Guard rule | Four visits a day | Every half hour | Never leaves | Most less least |
|---|---|---|---|---|
| Inside the walls | 21.2 | 20.6 | 20.6 | 0.6 |
| Withdraw | 21.2 | 20.6 | 20.6 | 0.6 |

**G1's criterion holds under both guard rules:** the three rulers differ by 0.6 materials, against 12.6.

**What happened.** Under both rules, the unknown contact inbound opened at 19:11 at Vesper Works and at Vesper Cut, since until it brakes the raider's course is known only as far as the group. Doctrine stood Vesper Works to at 19:21 and Vesper Cut at 19:46.
- *Never leaves* answered at 19:11 with a shadow from Vesper Works, since the guard of 4 would not accept 9 without its dug-in point; at Vesper Cut, which has no guard, the default applied. The shadow identified the raider at 20:43 and the situations ended. At 22:15 the guard refused battle: inside the walls it was taken inside, and under withdraw it left for Vesper Cut. The assault opened at once, and was answered at once by buying the raiders off for 20 materials. They went home.
- *Every half hour* did the same at 19:30 and 22:30.
- *Four visits a day* saw the contact at 22:00, fifteen minutes out, and shadowed it then. The assault opened at 22:15, doctrine held at 23:15, and the raiders were bought off at the 07:00 visit, 63 hours before the clock would have run out. Its extra 0.6 is the output lost by standing to for longer before the shadow identified the raider.

Every ruler paid the 20 and kept every point of strength. The guard rule changed where the guard spent the night, and nothing that was counted.

**With nobody looking.** Doctrine alone, not one of the six, holds Vesper Works and lets the clock run out on Friday at 22:15. Inside the walls that loses **251.4** materials: the sack's plunder, 7 days of Vesper Works' output, and the guard and the court ship, 4 points, lost with the settlement. Under withdraw it loses **171.4**: the guard and the court ship had left whole. So the guard rule matters on this night only to a ruler who does not answer within the 72 hours; each of the three answers within nine.

**What moves the result.** The same harness, run outside CI on variations of the night:

| Variation | Inside the walls | Withdraw |
|---|---|---|
| As above (the test) | 21.2, 20.6, 20.6 | 21.2, 20.6, 20.6 |
| Streams 101 to 107 | the same | the same |
| The rulers only buy off, and leave the inbound contact to doctrine | 27.8, 26.9, 26.9 | 27.8, 26.9, 26.9 |
| The drives are lit just after 22:00, and the raider arrives at 01:20 | 27.5, 20.6, 20.6 | 22.7, 20.6, 20.6 |
| A raider of 6, arriving at 22:15 | 21.2, 20.6, 20.6 | 21.2, 20.6, 20.6 |
| A raider of 6, lit after 22:00, arriving at 01:20 | **107.5**, 20.6, 20.6 | **107.5**, 20.6, 20.6 |

The last row is the one where presence pays, by 86.9 materials under both rules. The sensors count a raider of 6 at 7, and the guard and the court ship count 5 dug in: that is within one and a half to one, so they fight, by doctrine, and lose 4 points. The guard did not refuse, so neither guard rule was read. The rulers who were awake had shadowed: with one point away the guard counts 4 against 7 and refuses. The four-visit ruler was asleep, and the fight happened at 01:20. Presence paid here through what a shadow does to the guard's count, which the guard rule does not reach. At 22:15 the four-visit ruler saw the same raider at 22:00 and shadowed in time.

**How it was measured.** `Tests/GameLogicTests/NightTests.cpp`, `TheThreeRulersLoseAlikeUnderEachGuardRule`, runs the night above for the three rulers under each guard rule, with one night without the raid under each rule as the base: eight desk runs of eleven and a half days, stepped a minute at a time. It logs the six numbers, and holds the shape rather than the figures: under each guard rule, every ruler keeps every point of strength and pays at least the 20 of a buy-off, the three differ by under a tenth of a week of Vesper's output, and the ruler who never leaves loses no more than the one who visits four times a day. The guard rule is set through `Universe::SetGuardRule`, which `ConflictTests` already uses; no new seam was needed. The figures were taken in this repository's cloud container with GCC 13 at -O1, where the test takes about 0.7 seconds, and about 16 seconds at -O0 under AddressSanitizer and UndefinedBehaviorSanitizer, which found nothing. CI's Debug build has run the engine about 13 times slower than GCC at -O1 (ADR-011), so the test should cost CI about 9 seconds; its own time is to be read from CI's log. The variations were run with a copy of the harness outside the repository, at -O2. Two mutations were tried, and each failed the test: answers to buy them off never carried out, and a developed settlement's clock cut to 6 hours.

**What this does not test.** D54's morning choices, to sally or to leave, are orders S4.6 adds; here a ruler's only words are the catalogue's answers. A ruler who changes doctrine or accepted odds is not modelled, nor any night on which the raider would arrive at a settlement with a 24-hour clock and a guard: in Arden every guarded settlement is developed or a home.

## The attacker's bill

G1 asks that "at least one target repays its capture inside about six weeks, and raiding stores at range does not pay", and `GameDesign.md` D43 asks for "the attacker's bill and prize for every target in the first scenario. If no target pays, a protection comes out."

**Verdict: G1's condition holds, and no protection comes out.** Three captures repay inside six weeks: Vesper Works in under a week, Vesper Cut in about one, and Farpoint in two to three, even from 36 AU away. Brask's repays in 4.6 to 6.5 weeks, about six, and Pale Harbor's, Tuve's and Halla's do not. A raid on stores pays only inside the raiders' own group, where it carries off two and a half to four and a half times its bill; at 2.4 AU and at 36 AU it carries off a sixth to two thirds of its bill, at every thrust, whenever in the week it lands.

### How it was measured

- **The world** is section 12's, as `MakeRulersDesk` builds it: seed 20261205, stream 100, delay scale 100, the governors' default doctrine (Stand to, Hold, Relieve when the clock starts), accepted odds of one and a half to one, and the guard rule inside the walls. The convoys are left out, as the response sweep leaves them out (ADR-011), so that what a sack takes is the stores and not a convoy that happens to leave.
- **The attacker** is a force of the raider empire, at home at Ashfall. Ashfall is the stand-in base the response sweep uses; the base of section 14, 0.3 to 1 AU from Vesper Works, joins the world with S4.9, and its effect is worked out below. The force is placed in flight so that it lands at its target on Monday at 13:00, six hours into the run, on section 12's stores and guards. It flies in at 1 g, 0.3 g or 0.1 g; the engine flies it home at 1 g after the sack, by section 13's reading that a force going home flies at 1 g.
- **The force** is the smallest that takes the target, found by running every force from one point up and taking the first whose target's clock runs out. It has to beat, or be refused by, the guard it finds and the relief the region's doctrine sends.
- **The bill** is the propellant of every leg the attacker flies, charged by MvpPlan 3.3's rule (`PropellantChargeTenths`) at its strength when it sets out on that leg, and the points it loses in the fight and the siege. Nothing is paid: the default doctrine never buys an attacker off. The engine works out a flight's propellant but does not yet charge a force without a region, so the harness adds up the legs itself.
- **What a sack carries off** is what the target's last transmission says was taken: half of what each store of its region held above its reserve.
- **A capture** is not built: no empire attacks in the MVP (ADR-010). Its bill is read from the same run, because the fight and the siege are the same whoever attacks; the plunder the engine takes at the end is not counted for a capture. What it keeps is read from D43, and the readings are listed below: the garrison taken inside the walls, at 20 a point, and half of what the settlement itself makes, for good, from then on.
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

Where the rules were silent, the measurement reads them as follows. Each is the engine's until the owner confirms or changes it.
- **An empire captures by the same fight and siege as a raider sacks**, because section 13 gives both one clock and one fight.
- **"Half of what was built" is half of what the settlement makes**, for good, from its capture. No other worth of a site is given, so the site is worth what it makes.
- **A capture takes none of the region's stores.** D43 names the site, the half and the garrison, and a store belongs to the region, not to the settlement.
- **The garrison that did not get away** is a guard taken inside the walls, counted at 20 a point as a prize to the captor.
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
