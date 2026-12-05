# Rules 1: the rerun of the thousand fortnights, summary

What the script wrote for the rerun of 5 December 2026, on a1e4b8c: the thousand fortnights at scale 100 with every counterfactual, and the policy arms at scales 0 and 500 (`Rules1-Checks.md`, *The rerun* and *The rerun at the Pale*). The per-response table reads G1's band over answered occurrences, the rule before 5 December, and over decisive ones, the rule since. Buy them off is measured as a habit (ADR-011). The rows it was made from are not kept.

## A thousand fortnights: 1000 fortnights, 47521 occurrences

Branches that diverged: 4. Occurrences one of whose branches answered another situation of the same kind too: 5418.

| Situation | Occurrences | Answered | With a choice | Decisive |
|---|---|---|---|---|
| 1. Unknown contact inbound | 29599 | 23965 | 8536 | 5392 |
| 2. Settlement under assault | 5113 | 5113 | 5113 | 5057 |
| 3. A settlement is threatened | 9097 | 9097 | 8603 | 2677 |
| 4. Convoy threatened | 3017 | 1831 | 1831 | 622 |
| 5. Supply running low | 695 | 664 | 664 | 660 |

| Situation | Response | On offer | Best | Best, exact ties | Best alone | Best, of decisive | Alone, of decisive |
|---|---|---|---|---|---|---|---|
| 1. Unknown contact inbound | Stand to | 100.0% | 83.3% | 77.6% | 4.4% | 25.8% | 19.5% |
|  | Shadow | 35.5% | 29.2% | 28.9% | 15.3% | 71.8% | 67.9% |
|  | Cover the approach | 11.0% | 7.1% | 5.6% | 0.6% | 12.4% | 2.6% |
| 2. Settlement under assault | Hold | 100.0% | 11.5% | 9.2% | 0.7% | 10.5% | 0.7% |
|  | Evacuate and scuttle | 100.0% | 18.0% | 16.5% | 7.0% | 17.0% | 7.1% |
|  | Buy them off | 98.7% | 82.6% | 82.2% | 81.3% | 82.5% | 82.2% |
| 3. A settlement is threatened | Relieve when the clock starts | 91.0% | 77.8% | 76.5% | 4.0% | 51.6% | 13.6% |
|  | Relieve at once | 62.8% | 48.9% | 48.1% | 6.6% | 38.7% | 22.5% |
|  | Stay | 100.0% | 85.8% | 85.0% | 6.4% | 51.8% | 21.9% |
| 4. Convoy threatened | Press on | 100.0% | 82.1% | 80.1% | 9.5% | 47.3% | 28.0% |
|  | Stand off | 100.0% | 76.2% | 72.7% | 4.0% | 30.1% | 11.7% |
|  | Turn back | 30.0% | 22.4% | 21.2% | 13.5% | 43.1% | 39.9% |
| 5. Supply running low | Ration | 100.0% | 29.4% | 28.3% | 28.0% | 28.9% | 28.2% |
|  | Emergency run | 100.0% | 31.0% | 29.1% | 28.6% | 30.6% | 28.8% |
|  | Buy | 75.2% | 42.6% | 42.6% | 40.5% | 42.7% | 40.8% |

Outside 10%-70% (Best, of answered): Stand to 83.3%, Cover the approach 7.1%, Buy them off 82.6%, Relieve when the clock starts 77.8%, Stay 85.8%, Press on 82.1%, Stand off 76.2%

### Hold

Of 5113 answered assaults: Hold on offer in 5113; best with ties within a material 587 (11.5%); best with exact ties 471 (9.2%); ahead of every other response by any amount 74 (1.4%); by more than a material 35 (0.7%).

- seed 20261209, Brask, opened 3.10 d: held Hold 12599, Scuttle 12580, Buy them off 12240 (tenths)
- seed 20261221, Vesper Cut, opened 10.84 d: held Hold 11256, Scuttle 11253, Buy them off 11222 (tenths)
- seed 20261229, Vesper Cut, opened 4.75 d: held Hold 10905, Scuttle 10708, Buy them off 10896 (tenths)
- seed 20261232, Brask, opened 5.22 d: held Hold 14000, Scuttle 13998, Buy them off 12651 (tenths)
- seed 20261353, Vesper Works, opened 10.59 d: held Hold 16539, Scuttle 15623, Buy them off 15918 (tenths)
- seed 20261355, Vesper Works, opened 9.79 d: held Hold 13772, Scuttle 13202, Buy them off 13304 (tenths)
- seed 20261362, Pale Harbor, opened 0.62 d: held Hold 14079, Scuttle 13788, Buy them off 13479 (tenths)
- seed 20261394, Brask, opened 2.95 d: held Hold 12274, Scuttle 12256, Buy them off 11858 (tenths)
- seed 20261401, Tuve, opened 10.52 d: held Hold 11509, Scuttle 11500, Buy them off 11171 (tenths)
- seed 20261435, Tuve, opened 5.70 d: held Hold 10132, Scuttle 10126, Buy them off 10088 (tenths)
- seed 20261439, Tuve, opened 2.92 d: held Hold 13715, Scuttle 13713, Buy them off 13439 (tenths)
- seed 20261454, Brask, opened 7.38 d: held Hold 12141, Scuttle 12139, Buy them off 11599 (tenths)
- seed 20261464, Vesper Cut, opened 8.69 d: held Hold 11674, Scuttle 11671, Buy them off 11639 (tenths)
- seed 20261483, Vesper Cut, opened 9.19 d: held Hold 14173, Scuttle 14159, Buy them off 14083 (tenths)
- seed 20261483, Vesper Cut, opened 10.29 d: held Hold 14360, Scuttle 14358, Buy them off 14166 (tenths)
- seed 20261535, Vesper Cut, opened 11.69 d: held Hold 12321, Scuttle 12318, Buy them off 12284 (tenths)
- seed 20261539, Vesper Works, opened 11.52 d: held Hold 15797, Scuttle 15767, Buy them off 15030 (tenths)
- seed 20261548, Tuve, opened 2.68 d: held Hold 12460, Scuttle 12140, Buy them off 11547 (tenths)
- seed 20261549, Brask, opened 5.95 d: held Hold 8406, Scuttle 8211, Buy them off 8291 (tenths)
- seed 20261559, Brask, opened 4.60 d: held Hold 9542, Scuttle 9540, Buy them off 9490 (tenths)
- seed 20261561, Vesper Works, opened 7.48 d: held Hold 7317, Scuttle 7314, Buy them off 7192 (tenths)
- seed 20261594, Pale Harbor, opened 6.29 d: held Hold 7674, Scuttle 7181, Buy them off 7523 (tenths)
- seed 20261596, Vesper Works, opened 0.26 d: held Hold 11301, Scuttle 11280, Buy them off 11297 (tenths)
- seed 20261599, Farpoint, opened 9.92 d: held Hold 8455, Scuttle 8452, Buy them off 8373 (tenths)
- seed 20261600, Brask, opened 2.05 d: held Hold 11118, Scuttle 11105, Buy them off 10510 (tenths)
- seed 20261600, Brask, opened 10.87 d: held Hold 13729, Scuttle 13728, Buy them off 13717 (tenths)
- seed 20261612, Brask, opened 7.33 d: held Hold 8060, Scuttle 8057, Buy them off 8014 (tenths)
- seed 20261646, Vesper Cut, opened 3.98 d: held Hold 9972, Scuttle 9968, Buy them off 9840 (tenths)
- seed 20261663, Tuve, opened 2.75 d: held Hold 12541, Scuttle 12533, Buy them off 12419 (tenths)
- seed 20261669, Pale Harbor, opened 7.49 d: held Hold 9815, Scuttle 9528, Buy them off 9636 (tenths)
- seed 20261672, Vesper Works, opened 0.65 d: held Hold 10289, Scuttle 10265, Buy them off 10267 (tenths)
- seed 20261692, Vesper Cut, opened 11.47 d: held Hold 12816, Scuttle 12813, Buy them off 12785 (tenths)
- seed 20261702, Brask, opened 2.61 d: held Hold 13102, Scuttle 13079, Buy them off 12809 (tenths)
- seed 20261704, Brask, opened 4.85 d: held Hold 10446, Scuttle 10438, Buy them off 10168 (tenths)
- seed 20261710, Vesper Cut, opened 1.48 d: held Hold 13414, Scuttle 13339, Buy them off 13395 (tenths)
- seed 20261729, Vesper Works, opened 8.51 d: held Hold 13760, Scuttle 13625, Buy them off 13498 (tenths)
- seed 20261749, Vesper Works, opened 5.85 d: held Hold 10535, Scuttle 10090, Buy them off 10400 (tenths)
- seed 20261753, Vesper Cut, opened 12.13 d: held Hold 13667, Scuttle 13661, Buy them off 13587 (tenths)
- seed 20261773, Brask, opened 2.34 d: held Hold 12219, Scuttle 12197, Buy them off 11850 (tenths)
- seed 20261773, Brask, opened 5.06 d: held Hold 13023, Scuttle 13014, Buy them off 12838 (tenths)
- seed 20261774, Vesper Cut, opened 7.56 d: held Hold 13064, Scuttle 12882, Buy them off 13024 (tenths)
- seed 20261784, Vesper Works, opened 0.61 d: held Hold 10393, Scuttle 10339, Buy them off 10358 (tenths)
- seed 20261800, Vesper Works, opened 5.77 d: held Hold 8530, Scuttle 8524, Buy them off 8435 (tenths)
- seed 20261806, Vesper Works, opened 2.99 d: held Hold 14245, Scuttle 13330, Buy them off 13827 (tenths)
- seed 20261808, Vesper Cut, opened 7.29 d: held Hold 12817, Scuttle 12814, Buy them off 12770 (tenths)
- seed 20261850, Vesper Works, opened 4.43 d: held Hold 14509, Scuttle 13606, Buy them off 13895 (tenths)
- seed 20261853, Brask, opened 6.01 d: held Hold 12097, Scuttle 12093, Buy them off 11841 (tenths)
- seed 20261886, Pale Harbor, opened 10.39 d: held Hold 12895, Scuttle 11673, Buy them off 12653 (tenths)
- seed 20261904, Brask, opened 4.31 d: held Hold 10437, Scuttle 10417, Buy them off 10147 (tenths)
- seed 20261914, Vesper Cut, opened 13.96 d: held Hold 15605, Scuttle 15590, Buy them off 15420 (tenths)
- seed 20261916, Tuve, opened 2.41 d: held Hold 11084, Scuttle 11074, Buy them off 10704 (tenths)
- seed 20261921, Farpoint, opened 5.97 d: held Hold 7629, Scuttle 6542, Buy them off 6662 (tenths)
- seed 20261934, Vesper Works, opened 7.55 d: held Hold 15559, Scuttle 15556, Buy them off 15555 (tenths)
- seed 20261945, Halla, opened 3.82 d: held Hold 8827, Scuttle 8818, Buy them off 8635 (tenths)
- seed 20261991, Vesper Cut, opened 11.18 d: held Hold 13809, Scuttle 13794, Buy them off 13730 (tenths)
- seed 20261997, Farpoint, opened 11.81 d: held Hold 14217, Scuttle 13073, Buy them off 13993 (tenths)
- seed 20262009, Vesper Cut, opened 7.05 d: held Hold 12257, Scuttle 12120, Buy them off 12154 (tenths)
- seed 20262017, Farpoint, opened 7.20 d: held Hold 11032, Scuttle 10805, Buy them off 10967 (tenths)
- seed 20262020, Vesper Cut, opened 8.29 d: held Hold 11346, Scuttle 11343, Buy them off 11308 (tenths)
- seed 20262022, Vesper Works, opened 0.45 d: held Hold 14288, Scuttle 13967, Buy them off 13976 (tenths)
- seed 20262039, Vesper Works, opened 8.54 d: held Hold 8535, Scuttle 8532, Buy them off 8431 (tenths)
- seed 20262046, Farpoint, opened 1.89 d: held Hold 13213, Scuttle 13210, Buy them off 13134 (tenths)
- seed 20262063, Tuve, opened 1.09 d: held Hold 10694, Scuttle 10685, Buy them off 10662 (tenths)
- seed 20262077, Vesper Works, opened 5.57 d: held Hold 12108, Scuttle 12106, Buy them off 12008 (tenths)
- seed 20262077, Vesper Cut, opened 11.87 d: held Hold 13498, Scuttle 13495, Buy them off 13406 (tenths)
- seed 20262078, Vesper Cut, opened 3.45 d: held Hold 13106, Scuttle 13097, Buy them off 12818 (tenths)
- seed 20262093, Vesper Cut, opened 7.27 d: held Hold 12504, Scuttle 12501, Buy them off 12498 (tenths)
- seed 20262104, Vesper Cut, opened 10.33 d: held Hold 12890, Scuttle 12810, Buy them off 12826 (tenths)
- seed 20262110, Brask, opened 3.30 d: held Hold 12402, Scuttle 12382, Buy them off 12358 (tenths)
- seed 20262167, Vesper Cut, opened 9.74 d: held Hold 12731, Scuttle 12728, Buy them off 12714 (tenths)
- seed 20262171, Vesper Cut, opened 11.02 d: held Hold 14665, Scuttle 14662, Buy them off 14483 (tenths)
- seed 20262190, Vesper Cut, opened 7.01 d: held Hold 10561, Scuttle 10381, Buy them off 10404 (tenths)
- seed 20262198, Vesper Cut, opened 3.77 d: held Hold 10725, Scuttle 10422, Buy them off 10685 (tenths)
- seed 20262202, Vesper Cut, opened 10.77 d: held Hold 9049, Scuttle 9046, Buy them off 9005 (tenths)

### Where each response is best alone

- Stand to: Vesper Works 413, Halla 291, Pale Harbor 154, Vesper Cut 87, Brask 74, Tuve 27, Farpoint 8
- Shadow: Vesper Works 1180, Halla 955, Pale Harbor 750, Vesper Cut 419, Farpoint 159, Brask 135, Tuve 63
- Cover the approach: Vesper Works 49, Pale Harbor 44, Halla 17, Brask 13, Vesper Cut 11, Farpoint 3, Tuve 1
- Hold: Vesper Works 10, Vesper Cut 9, Brask 8, Pale Harbor 4, Farpoint 3, Tuve 1
- Evacuate and scuttle: Vesper Works 167, Pale Harbor 66, Vesper Cut 47, Halla 36, Farpoint 31, Brask 9, Tuve 4
- Buy them off: Vesper Works 967, Vesper Cut 949, Brask 520, Farpoint 471, Halla 458, Tuve 428, Pale Harbor 362
- Relieve when the clock starts: Tuve 256, Brask 81, Vesper Cut 27
- Relieve at once: Brask 248, Vesper Cut 214, Farpoint 121, Tuve 19
- Stay: Tuve 253, Brask 152, Vesper Cut 96, Farpoint 85
- Press on: home 174
- Stand off: home 73
- Turn back: home 248
- Ration: home 186
- Emergency run: home 190
- Buy: home 269

## Delay scales

| Region | Scale | Occurrences | Answered by doctrine | On the desk | Reachable by an order |
|---|---|---|---|---|---|
| home | 100 | 25471 | 16420 | 17041 | 22609 |
| home | 500 | 25427 | 16327 | 16731 | 17782 |
| home | 0 | 25242 | 16478 | 16799 | 23320 |
| vesper | 100 | 16373 | 12957 | 8365 | 12789 |
| vesper | 500 | 16576 | 13206 | 8617 | 12908 |
| vesper | 0 | 16292 | 12818 | 8279 | 12741 |
| pale | 100 | 5677 | 4537 | 2907 | 3745 |
| pale | 500 | 5705 | 4518 | 0 | 1370 |
| pale | 0 | 5669 | 4542 | 3385 | 5034 |

### A ruler who answers what the desk offers

| Region | Arms | Decisions | Differ | Share | Of which, raised in one arm only | Decider differs |
|---|---|---|---|---|---|---|
| home | 100 and 0 | 17205 | 632 | 3.7% | 157 | 18 |
| home | 100 and 500 | 17174 | 814 | 4.7% | 195 | 186 |
| home | 500 and 0 | 17355 | 1108 | 6.4% | 320 | 196 |
| vesper | 100 and 0 | 13215 | 426 | 3.2% | 148 | 21 |
| vesper | 100 and 500 | 13567 | 766 | 5.6% | 433 | 62 |
| vesper | 500 and 0 | 13599 | 948 | 7.0% | 506 | 68 |
| pale | 100 and 0 | 4667 | 93 | 2.0% | 19 | 226 |
| pale | 100 and 500 | 4687 | 586 | 12.5% | 108 | 2558 |
| pale | 500 and 0 | 4724 | 612 | 13.0% | 89 | 2787 |
| all | 100 and 0 | 35087 | 1151 | 3.3% | 324 | 265 |
| all | 100 and 500 | 35428 | 2166 | 6.1% | 736 | 2806 |
| all | 500 and 0 | 35678 | 2668 | 7.5% | 915 | 3051 |

### A ruler who answers whatever an order can reach

| Region | Arms | Decisions | Differ | Share | Of which, raised in one arm only | Decider differs |
|---|---|---|---|---|---|---|
| home | 100 and 0 | 17228 | 639 | 3.7% | 157 | 204 |
| home | 100 and 500 | 17197 | 2186 | 12.7% | 195 | 2830 |
| home | 500 and 0 | 17381 | 2489 | 14.3% | 320 | 3023 |
| vesper | 100 and 0 | 13273 | 418 | 3.1% | 148 | 29 |
| vesper | 100 and 500 | 13621 | 736 | 5.4% | 434 | 64 |
| vesper | 500 and 0 | 13659 | 916 | 6.7% | 508 | 77 |
| pale | 100 and 0 | 4670 | 1002 | 21.5% | 19 | 1275 |
| pale | 100 and 500 | 4740 | 519 | 10.9% | 108 | 2367 |
| pale | 500 and 0 | 4727 | 1452 | 30.7% | 89 | 3634 |
| all | 100 and 0 | 35171 | 2059 | 5.9% | 324 | 1508 |
| all | 100 and 500 | 35558 | 3441 | 9.7% | 737 | 5261 |
| all | 500 and 0 | 35767 | 4857 | 13.6% | 917 | 6734 |
