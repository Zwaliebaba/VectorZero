# Rules 1: the checks of S4.11

The results of MvpPlan S4.11, the rules held by tests before anyone plays them, with how each was measured. They feed gate G1 (MvpPlan section 15).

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
