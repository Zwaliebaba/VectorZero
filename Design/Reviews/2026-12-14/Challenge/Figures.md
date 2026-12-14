# Figures: the proposals that change a number, played through the model

Design review of 14 December 2026, Phase 2. Run by the leader. Every figure here is **Measured** on the pacing model, which is a model of an expert player and not play.

**How it was run.** A fresh copy of `Tools/OverhaulTuning/` as it stands at `fc2d9ac`, outside the tree, with `Evidence/Pacing/ClassVisits.py` beside it. The classifier imports the model as a module and changes none of its files; its options replace single methods of the run for the length of one run. Six runs each time: the keen, normal and busy patterns, each with the rushed and the balanced order of building, days 1 to 28.

```
python3 ClassVisits.py --offers                               # the unchanged run
python3 ClassVisits.py --offers --absent 24,26                # no visits from day 24 00:00 to day 26 00:00
python3 ClassVisits.py --offers --governor-acts 12            # P-10, Seat 2's form
python3 ClassVisits.py --offers --absent 24,26 --governor-acts 12
python3 ClassVisits.py --offers --no-idle-offers              # P-02, the stream's part
```

The unchanged run gives `Evidence/Pacing/VisitClasses-Summary.txt` again, line for line.

## 1. The colony and the player who is away (F2-15, P-10)

The colony's raid is sighted on day 24 and lands at 22:38 on day 26. "Sacked" is the model's own word in its line for the raid.

| Away | As decided: colonies sacked | With `--governor-acts 12`: colonies sacked |
|---|---|---|
| Nobody | 0 of 6 | 0 of 6 |
| Day 24 only (`24,25`) | 1 of 6 (busy, rushed) | not run |
| Days 24 and 25 (`24,26`) | 5 of 6 (all but keen, rushed) | 0 of 6 |
| Days 24 to 26 (`24,27`) | 6 of 6 | 0 of 6 |
| Days 22 to 27 (`22,28`) | not run | 0 of 6 |

With nobody away, `--governor-acts 12` changes nothing: the output is the unchanged run's, line for line (`diff` empty). So Seat 2's figures stand as it gave them.

**What this does and does not show.** It shows that the loss in stage B falls on absence and on nothing else: the player who visits never loses the colony, and the player who misses two days nearly always does. It shows that a governor who takes its own change of project after twelve hours of silence removes that loss in the model. It does not show that players would feel the difference, and it does not show what is then left at stake: with the option on, no run of the six loses anything in 28 days.

## 2. Taking away the offers that do nothing (F2-01, F2-02, P-02)

`--no-idle-offers` withdraws a claim, and a survey find met when no research is under way. Offers decided fall from 108 to between 75 and 79.

Empty visits as D158 counts them, by week, as a share of visits:

| Run | Unchanged | Without the idle offers |
|---|---|---|
| Keen, rushed | 35, 31, 33, 35% | 42, 51, 45, 45% |
| Keen, balanced | 30, 41, 35, 39% | 40, 45, 39, 55% |
| Normal, rushed | 12, 11, 7, 7% | 16, 29, 18, 21% |
| Normal, balanced | 8, 18, 4, 7% | 8, 14, 14, 32% |
| Busy, rushed | 0, 0, 0, 0% | 8, 0, 0, 0% |
| Busy, balanced | 0, 0, 0, 0% | 8, 0, 7, 0% |

Visits worth making, by Seat 2's classes (a threat answered, an outcome read, or a live choice), for the normal pattern, both orders together: 52, 29, 45 and 32% unchanged; 54, 34, 54 and 32% without the idle offers.

**What this shows.** D158's ceiling is one empty visit in five. The normal player passes it in every week as decided, and fails it in three weeks of eight once the offers that do nothing are gone, while the share of visits worth making does not fall in any week. D158 as worded would read a subtraction that costs the player nothing as a regression. That is the case for putting P-01's measures beside D158 before P-02 is judged. The run also founds the colony on other days (for instance the normal rushed run on day 21 instead of day 23), because the stream's draws fall differently; the comparison is of two runs, not of one run with cards hidden.

## 3. What D158 would read if an offer did not count (P-04's smallest form)

Visits that are empty or hold offers only, as a share of visits, by week, in the unchanged run. Seat 2's classes: a visit counts once, by the highest class that applies.

| Run | Week 1 | Week 2 | Week 3 | Week 4 |
|---|---|---|---|---|
| Keen, rushed | 70% | 71% | 61% | 65% |
| Keen, balanced | 51% | 78% | 63% | 78% |
| Normal, rushed | 48% | 64% | 50% | 50% |
| Normal, balanced | 40% | 64% | 39% | 61% |
| Busy, rushed | 25% | 43% | 29% | 7% |
| Busy, balanced | 17% | 43% | 29% | 29% |

**What this shows.** Without the stream only the busy pattern comes under one in five, and in two of its eight weeks. D120 brought the stream in to meet D158, and it does: the ceiling is met by cards. Whether a card that one line settles makes a visit worth the making is the question the model cannot answer and G0's "Did you want this visit?" can.

## 4. Not played

- **P-11, the landing hour.** The model already sends at 0.1 g where it pays (Seat 3, finding 8), so a run with the control differs from the unchanged run only in what the screens offer.
- **P-14, the stage after B.** Seats 1 and 5 ran the model on to days 84 and 56 by changing `B_LAST_DAY` in a copy; the fact check ran one of them again (`FactCheck-B.md`). No opponent, drain or aim exists to be modelled, so nothing was played beyond the unchanged rules.
- **P-03, P-05 to P-09, P-12, P-13.** They change what is shown, not a number in the rules.
