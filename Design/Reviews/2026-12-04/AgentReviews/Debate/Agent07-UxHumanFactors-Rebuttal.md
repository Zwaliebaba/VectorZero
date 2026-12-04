# Phase 3 rebuttal — UX/UI and Human Factors Designer

Agent 07. Written after reading the other specialists' Phase 1 reviews.

## 1. Positions on the motions

**M1 — AMEND.** The first clause is right in kind and one number short. PH's table A and CD-1 settle what presentation can do: at Vesper light is 9% of a report's age. Old light through the array is honest presentation; my own pulse is not teaching (point 6). "Two or more light-hours" is too near: a 4-hour round trip still fits inside the 5.5- and 6.5-hour daytime gaps, so by the bands of my UX-9 it stays invisible. The threshold is the mean reading lag, 3.3 light-hours one way (CD-1), which is 13.9 days at 1 g: inside week three only if it leaves in week one. I support PH's scale constant as a test; the ladder and the ledger are scale-free. The second clause I support outright: a hop that varies between 2.8 and 5.9 hours (PH, analysis C) cannot be printed on a button, and an "exposed" mark that flips with the moons is a display defect. *Amended:* as moved, with "three or more light-hours" for "two or more", and adding "a delay-scale constant is tried at the console stage, as a test and not a decision".

**M2 — AMEND.** GD R1's report-due mark that stays hollow ("Overdue: no word since Tuesday 14:00") is a better device for anticipation than anything in my review. I am for the operation as the unit and against "M of interface work" as its price, because PR-1 already makes S4.7 the largest task. It needs no screen. Aim, force and thrust are the composer as planned; conduct and limit are two more rows, one of them the existing answer widget; the due marks are rows of the expected list (wireframe in section 3). That is S to M. One condition: due times come from believed positions (PH-8), so "overdue" needs a stated tolerance or it cries wolf. *Amended:* "The operation becomes the central unit of play. Its first version belongs in the first playable as two added composer rows (conduct, one limit) and report-due marks in the expected list, with no new screen, after GD's one-evening comparison on paper."

**M4 — AMEND.** I am for "a function, not a constant": AD-2's probe and MS's scenario 4 ("no lever existed") are decisive. I am against "exactly one condition per cell (a force-ratio band)": the band exists for two situations of five. Under D27 an unknown contact has no size until identified (MS-11); "supply low" has no opponent; and for "convoy threatened" GD-3 shows the live axis is position along the route. Each *situation* has at most one axis of its own: force ratio for assault and outnumbered, the third of the route for convoys, none for supply. Nor do I accept a larger screen by default. A cell starts as a constant and shows one word; the player may split it once, and only split cells show a triplet. It fits: three answers fill a 70 mm column at 10 pt, so the 13-inch grid keeps its shape. Postures (GD's B2) are useful as buttons that fill a row, not as the model. *Amended:* "A standing answer may be a function: any cell can be split once along the one axis its situation defines, and is a constant until the player splits it. Forces on an operation carry their own row. The doctrine screen grows only where the player splits."

**M6 — FOR, with three amendments I owe to others.** PR recommendation 2 is right that a console reaches the loop sooner (point 1): the four list screens are the first *drawn* build, not the first playable. "Replaced or supplemented" should read "replaced" (PH-5, PH-6; point 2). And the ledger's times are the commander's stated estimates and the seat's own bounds, never the server's knowledge (PH-8; point 5). PR recommendation 9 and PX recommendations 4 and 5 reach the same cuts independently. *Amended:* as moved, with "the first drawn playable, built after the loop has been played from a console"; a ledger "whose times are the commander's stated estimates and the seat's own bounds"; and "the kinematic circle is replaced by four track states, each read first as a time at one of the player's own places".

## 2. Challenges

**PH recommendation 5, "on rails and drawn as certain" — overstated twice.** It holds only inside *low-burn* cover: between the Home array's 1 AU and 10 AU a ship can burn low unseen. And with the plan's 10-second sweeps (MvpPlan 2.4) the sensor cannot know when in the last interval the drive cut. The coasting velocity is uncertain by up to g × 10 s = 98 m/s, which is 8,500 km a day: 234,000 km after the 27.6-day coast MS-1 computes against the Home array, more than that array's 200,000 km coasting reach. The rails are a corridor that widens linearly until PH recommendation 4 makes the cut-off an event. *Instead:* build recommendation 4 before 5, and draw the corridor.

**MS R11, "the road not taken" — it leaks the truth.** "What each other answer would have produced" is computed from `World`. Where a contact turned away or was never identified, "Sortie would have won" tells the seat a strength it never observed, through the boundary of MvpPlan 2.5. *Instead:* the report restates the public rule against strengths the report already carries, and says nothing where none was revealed.

**EC R3, "the player drags the arrival time".** A drag hides the steps that matter: brightness has three classes (D27), so the decision is which side of a threshold to be on. *Instead:* thrust presets at the class boundaries, each labelled with its arrival time first, as EC rightly wants.

## 3. Answers to challenges

**1. Console first, or four list screens: I concede the order and hold the build.** My recommendation 7 took only S2.5 and S3.6 off the critical path; the text pipeline and the kit stayed on it, and PR-1 puts 81% of the effort before S4.7. The console answers dominance and "does the outcome feel mine" sooner. Is a console "no" evidence about my interface? On feel and pace, no, as PR's own section 12 says. On content, yes: the desk groups and the ledger are text, so the console should print them in that form. If console players "cannot say why an outcome happened" (PR's G1 pivot), my report design has failed before a pixel is drawn. Strings cached as textures: agreed for these screens, which change when a number changes and not every frame.

**2. The circle: I concede "honest at every age". My A4 is PH's idea, and it is the main case, not a refinement.** A bound that ignores what the seat has seen is true and misleading (PH section 5: "a player who does the arithmetic beats the map"). One replacement, four states of a track:

- **Held:** burning in view. After the turnaround its target and arrival time are fixed.
- **On rails:** dark inside low-burn cover. A line, with the corridor of section 2.
- **Bounded:** dark inside hard-burn cover only. Radius ½·a_low·age², once "low burn" has a thrust.
- **Lost:** outside cover. "Lost since", and no geometry.

In every state the first thing shown is a time at one of the player's own places. A circle is drawn only while it is smaller than the distance to the nearest own asset: PH's test, and better than my 3 mm band.

**3. Operations and conditions on a 13-inch tablet: yes, at this size and no larger.**

```
+------------------------------------------------------------+
| OPERATION        Reinforce Vesper Works                    |
+------------------------------------------------------------+
| Aim      [Reinforce]  Escort  Scout  Strike  Move seat   > |
| Force    Home Squadron (6), from Halla                   > |
| Thrust   [1 g]       0.3 g        0.1 g                    |
|          4.4 days    8.1 days     14 days                  |
|          24 prop.    12 prop.     6 prop.    of 60 at Home |
|          arrives Fri 22:56; seen from 10 AU                |
| Conduct  as Vesper's doctrine, and for this force:         |
|          Outnumbered   Withdraw   [split at 2 to 1]      > |
| Limit    [Stay]  Return by...  Return after first contact  |
+------------------------------------------------------------+
| Due      o under way 12:40      o turnaround Wed 17:58     |
|          o arrived Fri 23:16    (o = word due here)        |
| Leaves   Brask and Tuve without relief until it returns    |
+------------------------------------------------------------+
| [ Send operation ]                                         |
+------------------------------------------------------------+
```

Conduct and Limit are the only new rows; the "Due" marks become rows of the expected list and fill when the word arrives. A condition is one split cell, here and in the grid. I would not put both into the first drawn build; operations come first.

**4. Dispatches against the ledger: compatible, and each repairs the other.** The dispatch is the body of the report and the ledger is its date line. CD recommendation 9 also answers PH-8: "I make it here Wednesday 22:00, and I stand to at 20:00 unless I hear from you" is the commander's own estimate, carried by a message, in the first person. The ledger then does arithmetic on that sentence. One limit: rows marked UNHEARD are the seat's own deductions and stay in the system's voice, since no governor writes what has not arrived.

**5. PH-8: both elements change.** Send-by becomes "act-by as the commander last stated it, less the delay", shown with the age of that statement, and exact only once a turnaround has been seen. My "TOO LATE" panel overclaimed: if the contacts did not come straight in, the order landing at 12:05 is the first answer after all. The panel should say what the order meets in each case, and the order should lapse if the siege is over when it lands (MS R2). `Draft` gives exact times to settlements, whose orbits are public, and "about" to forces in flight.

**6. Theatre or a real test: I have moved.** The pulse stays only as feedback, so that 1.3 seconds does not read as a slow program. I support the scale test because it tests my own UX-9 prediction: at five to ten times the distance, Vesper enters the band where delay costs whole visits. If it then feels different, I still prefer layout, a region beyond 3.3 light-hours, because that keeps "1.3 seconds to the next moon" true.

**7. 1 d 4 h 38 min: PH's figure.** Mine used 29 minutes for the return leg, taken from the Kestrel report's Δ, whose source is a relay and not Kestrel: an inference, not an input. On the stated inputs it is 19 min + 1 d 4 h + 19 min. Either way the mockup's 2 d 10 h is about 1 d 5 h too long.

## 4. Concessions and corrections

- **UX-3, last row:** 1 d 4 h 38 min, not 48.
- **UX-5, alternatives A3 and A4, recommendation 4:** the ranking is withdrawn and replaced by the four track states above.
- **Recommendation 7:** the console comes first. My four screens are the first drawn build, on a paged list and cached strings.
- **Recommendation 8:** the pulse is feedback, not onboarding.
- **Recommendation 2 and wireframe 1:** "send by 14:10" on a Home contact is the appointment mechanic my own section 5 warned of (MS, H4). I adopt PX recommendation 9: a window shorter than a waking gap is shown as doctrine's from the start, with "keep or change" afterwards.
- **Wireframe 2:** it omitted the one order that matters, relief by the Pale Guard (GD-5, MS-4). The panel needs that order, and the plan needs the distance from Pale Harbor to Farpoint (PH-7).
- **UX-12 and recommendation 9:** cells may split (M4).

## 5. Still unresolved

- **Does a console "yes" survive a tablet?** PR's G1 with the digest printed as desk and ledger, then G3 with three readers.
- **Split cells, constants or postures.** Fill the Ruler's Desk doctrine three ways on paper, count the cells actually split, and run AD's probe against each.
- **Operations in the first playable.** GD's experiment 2, one evening.
- **Layout or scale.** PH's experiment 2, three days at the console.
- **Voice.** One digest in both voices, side by side (CD recommendation 9).
