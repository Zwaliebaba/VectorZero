# Vector:Zero design review — Physics and Simulation Architect

Reviewer: Agent 08 — Physics and Simulation Architect. Reviewed commit abe29a5 (main). Phase 1 independent review, written without sight of any other specialist's findings.

**How the numbers were made.** Every figure below was computed by scripts kept outside the repository: `/tmp/claude-0/s/155923374679/scratchpad/work/agent08/verify.py`, `/tmp/claude-0/s/155923374679/scratchpad/work/agent08/analysis.py` and `/tmp/claude-0/s/155923374679/scratchpad/work/agent08/sweepbench.c`. Constants: c = 299,792.458 km/s, 1 AU = 149,597,870.7 km, g = 9.81 m/s². The documents give neither Arden's mass, nor Oro's orbital radius, nor the moons' orbits. Where I needed them I **assumed** one solar mass, 5 AU, and a Jupiter-mass planet with moons at the Galilean radii; results that rest on this are marked "assumed". Timings are one core of a 2.1 GHz Xeon, `gcc -O2`: an order of magnitude, not a measurement of the tablet.

## 1. Verdict in brief

The arithmetic of the design is mostly sound: of 36 checked items, 24 are correct, 2 are correct as worded with a caveat, 9 are inconsistent and 1 is wrong. The simulation core the plan describes (positions as formulas of time, one square-root law for flight, an event queue, lazy pools) is the right architecture and small enough for one developer. The problem is that the physics which costs the most is not the physics which creates decisions. Light delay, the defining rule, is cheap and correct, but inside two light-hours of the seat it is smaller than the player's own absence and 100 to 10,000 times smaller than flight time, so it decides nothing for the first six to eight weeks; at the MVP's 5 light-hours it is a 10-hour lag on clocks of 24 to 72 hours. Orbital motion, by contrast, makes every quoted distance, delay, journey, propellant figure and "exposed" flag a function of the date and creates no decision at 1 : 1. The knowledge model has two tiers where the rules need three, the sensor reaches as tuned erase stealth inside a neighbourhood, and several rules (meeting a ship in flight, raiding a convoy, "go dark") are board-game rules the flight model cannot draw. None of this is fatal. Keep the 1 : 1 clock, the real speed of light, continuous thrust and brightness; simplify motion, key knowledge to places, and bring the delay to where a player meets it in week one.

## 2. Strongest aspects

- **The 1 : 1 clock and the real c (D1).** They pass all three parts of the 3.4 test: one sentence, free for the server (nothing is stepped), and they place 10–100 AU at 1.4–14 light-hours, which is the length of a human day. That coincidence is the game. It also lets an arrival be shown as "Thursday 14:20" on the player's own clock (MvpPlan 2.2). Protect it.
- **The square-root law of continuous thrust (D2).** `T = 2·√(d/a)` compresses a 13,500-fold range of distance (400,000 km to 36 AU) into a 116-fold range of time (3.5 hours to 17 days). One closed-form expression gives near-is-hours and far-is-weeks (D23) with no invented rule.
- **Positions as formulas, events in a queue, lazy pools (MvpPlan 2.3, 2.6).** Nothing integrates, so catching up is exact, and the cost is per event rather than per second.
- **The truth/belief boundary enforced by the build (MvpPlan 2.5, S3.5), with the player's own ships as beliefs.** This is the one invariant that cannot be retrofitted, and the plan makes it a checker failure, not a convention.
- **Brightness tied to propellant (D22, D27).** It is the one place where physics hands the player a trade with a clean law: when the braking burn gives the attacker away, *warning × approach time = distance ÷ thrust* (3.2, table E).
- **"Earliest confirmation" (GD 4.2 point 3; MvpPlan S3.3).** It is the only number unique to this game, and it is cheap.
- **The proposed test for physics (GD 3.4, open question 14).** It should be adopted and applied backwards to what is already in; section 6 does so.

## 3. Significant weaknesses

### 3.1 Verification of the mathematical examples

GD = `GameDesign.md`, MP = `MvpPlan.md`, lh = light-hours, lm = light-minutes.

| # | Claim | Source | Stated | Computed | Verdict |
|---|---|---|---|---|---|
| 1 | Delay table, eight rows | GD 3.1 | 1.3 s; 8 min; 3–22 min; 43 min; 4.2 h; 14 h; 5.8 d; 12 d | 1.28 s; 8.32 min; 3.3–22.5 min; 43.2 min; 4.16 h; 13.86 h; 5.78 d; 11.55 d | correct within rounding |
| 2 | Journeys at 1 g | GD 3.2 | 3.5 h; 2–5 d; 16 d; 29 d; 3 months | 3.48 h; 1.81–4.70 d; 15.66 d; 28.59 d; 90.4 d | correct within rounding |
| 3 | Coasting to Mars, about eight months | GD 3.2 | 8 months | Hohmann transfer 259 d = 8.5 months | correct |
| 4 | "The Sun's pull is small beside the drive" | GD 3.2 | — | Star: 0.0006 g at 1 AU. Assumed Oro: 0.073 g at its inner moon, 73% of a 0.1 g drive | correct for the star; wrong among a giant's moons at low thrust (D28 cuts gravity regardless) |
| 5 | A tenth of the thrust: three times as long, a third of the Δv | GD 6.1 | ×3; ×⅓ | ×3.16; ×0.316 (0.3 g: ×1.83; ×0.55) | correct |
| 6 | "Propellant falls faster still" | GD 6.1 | — | Rocket equation: 0.31 falling to 0.08 of the 1 g propellant as Δv/vₑ rises from 0.1 to 3 | correct; MP 2.3 then chooses linear |
| 7 | At 1,000 AU "the news is no longer far ahead of the fleet" | GD 4.1 (D3) | 6 d against 3 months | 5.78 d against 90.4 d: the news leads by 84.6 days and is 15.6 times faster | **wrong** as worded (PH-1) |
| 8 | 5 lh: 10 h per order and answer; 16 days of travel | GD 4.3 (D5) | 16 d | 5 lh = 36.07 AU → 17.17 d; 16 d ↔ 31.3 AU = 4.34 lh | **inconsistent**; MP 9 says 17 |
| 9 | Raid of D7: sighted 02:00, read 07:00, no order before 12:00 | GD 5.1 | — | 02:00 + 5 h; + 5 h. But with MP 9's sensors a fight follows a sighting by at least 34 min, so "Guard lost" cannot arrive before 07:34 | times correct; the 07:00 outcome line is **inconsistent** (S4.4 tests it) |
| 10 | D9 morning: 20 lm and 5 lh regions | GD 5.3 | — | Match MP 9 | correct |
| 11 | D11: arrival 02:00, last transmission 07:00, dark ships at 40,000 km | GD 7.1 | — | + 5 h; a dark ship there can still stop only if under 28 km/s (47.6 min of braking) | correct |
| 12 | "Help 12 days away" for an outpost 5 lh out | GD 7.1 | 12 d | 12 d at 1 g ↔ 17.6 AU (2.44 lh); from a home 5 lh away, 17.2 d + 5 h | **inconsistent** unless help sits 17.6 AU off; both figures cannot describe help from home |
| 13 | D13: drives lit 02:00, arrival 05:30, relief before noon | GD 7.2 | — | 400,000 km → 3.55 h → 05:33; 07:00 + 3.55 h = 10:33 | correct |
| 14 | At 5 lh "being awake changes nothing" | GD 7.2 | — | Under a 24 h clock, waking matters whenever 16 h ≤ 2L + F < 24 h (L delay, F relief flight): at 5 lh, relief 6–14 h away | **inconsistent** with D13 (PH-2) |
| 15 | D15: order 02:05 → 07:05; ally 02:05 → 05:35; raiders 02:30 | GD 7.3 | — | + 5 h; 3.5 h ↔ 389,000 km; 30 min of braking from 15,900 km | correct |
| 16 | D17: 40 lm is about 6 days | GD 7.4 | 6 d | 4.81 AU → 6.27 d | correct |
| 17 | D21: 11 days at freighter thrust | GD 6.1 | 11 d | 4.44 AU (37 lm) at 0.3 g | correct |
| 18 | D23: 19:10 → 22:45; delays under 3 s; a 40-minute-old report | GD 2.2 | — | 3 h 35 min ↔ 408,000 km; under 3 s ↔ under 899,000 km | correct |
| 19 | D27: 0.5 AU in 2 days at 1 g; three weeks dark; seen "about an hour out" | GD 4.1 | 2 d; ~1 h | 2.02 d; 41.2 km/s; the brake lights 70 min out, at 86,600 km | correct within rounding. Under MP 9 the Home array sees it coasting 116 min out, Vesper Works 75 min out |
| 20 | 1 g is 35 km/h per second | GD 13 | 35 | 35.3 | correct |
| 21 | Mockup: 19 min is inner-system; a 7-day Moon–Vesta convoy at about 0.3 g | GD 4.2 | — | 2.28 AU; 7 d at 0.3 g ↔ 1.80 AU, inside Earth–Vesta's 1.14–3.57 AU | correct |
| 22 | The current mockup's own order figures | Mockups | "in 1d 4h" at 10:36; "in 2d 10h" | 09:12 + 1 d 4 h = 13:12; delay + execution + delay = 1 d 4 h 38 min. Its five digest ages are right | **inconsistent** (an image, not design) |
| 23 | `float` fails at 1,000 AU; `double` resolves 3 cm | GD 10; MP 2.3 | 3 cm | `float` steps 17,800 km; `double` 3.1 cm (1 mm at 36 AU) | correct |
| 24 | Δv ÷ 940 km/s reproduces nine cells "to within one unit" | MP 2.3 | 4, 2, 1; 16, 9, 5; 0 | 4, 2, 1; **15, 8**, 5; 0 (15.48 and 8.48 before rounding) | correct as worded; S1.3 asks "within rounding", which two cells fail. Any divisor from 882 to 937 gives all nine; 940 is 0.3% outside |
| 25 | Sweep count | MP 2.4 | a few tens of millions | 120,960 × 10 × 20 = 24,192,000 | correct; cost measured in PH-9 |
| 26 | Circle radius ½·g·age² | MP 2.5 | "exactly" | 63,600 km at 1 h; 0.011 AU at 5 h; 0.245 AU at 1 d; 6.12 AU at 5 d; 48.0 AU at 14 d | correct as a bound (PH-6) |
| 27 | S1.2: moons 1–3 s; Vesper 20 ± 2 min; the Pale 5 h ± 15 min | MP 4 | — | 1.33–3.002 s; 19.96 min; 4.99 h | correct within rounding, at the start only (PH-3) |
| 28 | S1.5: Earth–Moon 1.28 s; five iterations | MP 4 | — | 1.281 s; 4 iterations at the Pale run's peak speed, 9 on a 1,000 AU run | correct at MVP scale |
| 29 | S3.1, S3.2, S3.3, S4.8 | MP 6–7 | — | Agree with MP 9; 5 h + 5 h | correct. Light from 10 AU is already 83 min old at the array (PH-6) |
| 30 | S4.1: reserve lasts 15 days; low under 10 | MP 7 | — | 60 ÷ 4 = 15; fires on day 5 | correct |
| 31 | S4.5: going dark doubles the time remaining; pressing on arrives a quarter sooner | MP 7, 10 | ×2; −25% | Coast then brake gives ×1/(4x(1−x)) at fraction x of the trip: ×2 only at 14.6%, ×1 at the midpoint, impossible after it. 0.3 → 0.5 g: −22.5% | "doubles" is **inconsistent** with MP 2.3 (PH-4); "a quarter" within rounding |
| 32 | Journeys between Oro's moons | MP 9 | 3.5–5.5; 6–10; 11–18 h | 3.55–5.32; 6.48–9.72; 11.2–16.8 h for 400,000–900,000 km | lower ends correct; upper ends 3–7% high (**inconsistent**) |
| 33 | Home–Vesper and the Pale journeys | MP 9 | 4.4, 8, 14 d; 17, 31, 54 d | 4.43, 8.09, 14.0 d; 17.17, 31.34, 54.29 d | correct |
| 34 | V-8 leaves Tuesday, due the next Wednesday | MP 9 | 8 d | 8.09 d at 0.3 g | correct |
| 35 | One Pale distance for "5 h ± 15 min", "17 days" and "16 propellant" | MP 4, 9 | — | 34.27–37.87 AU; 33.32–37.48 AU; 36.16 AU or more. Adding 31 d, 54 d and 9 propellant: 36.25–36.35 AU | consistent only in a window 0.10 AU wide (5 h 1.5 min to 5 h 2.3 min); assumed Oro's motion crosses it in 13.7 days |
| 36 | S2.5: zoom out to 10¹³ m | MP 5 | — | 66.8 AU across; an orbit 36 AU from Arden is 72 AU across | **inconsistent** (minor) |

**Peak speed and relativity (D28).** A 1 g ship peaks at 7,276 km/s (2.4% of c) on the Pale run, 12,114 km/s (4.0%) over 100 AU and 38,309 km/s (12.8%) over 1,000 AU. At 12.8% the relativistic flight time is 90.58 days against 90.40, a difference of 4.4 hours (0.2%). **"Relativity does not matter" holds** for 1 g out to 1,000 AU. It stops holding for the faster classes D2 leaves open: 10 g over 1,000 AU is 40% of c, and 100 g exceeds c in Newtonian arithmetic. A faster class needs a speed ceiling.

### 3.2 The analyses

**A. Which delay dominates.** "Light share" is the delay's part of a report's age when read, for a player visiting at 07:00, 12:30, 19:00 and 22:30 (mean reading lag 3.27 h). "Always-on edge" is how much faster the command loop of a player who never leaves is than that player's: (2L + 3.27) ÷ 2L.

| From the seat | One way | Round trip | 1 g flight | Flight ÷ light | Light share | Always-on edge |
|---|---|---|---|---|---|---|
| 400,000 km | 1.3 s | 2.7 s | 3.55 h | 9,600 | 0.01% | unbounded |
| 2.4 AU (Vesper) | 20 min | 40 min | 4.43 d | 320 | 9% | 5.9× |
| 4.81 AU (next neighbourhood) | 40 min | 80 min | 6.27 d | 226 | 17% | 3.5× |
| 14.4 AU | 2 h | 4 h | 10.9 d | 130 | 38% | 1.8× |
| 36 AU (the Pale) | 5 h | 10 h | 17.2 d | 82 | 60% | 1.33× |
| 86.6 AU | 12 h | 24 h | 26.6 d | 53 | 79% | 1.14× |
| 1,000 AU | 5.8 d | 11.6 d | 90.4 d | 16 | 98% | 1.01× |

Light delay first exceeds: (a) flight time, never (they meet at 3.9 light-years); (b) the warning of a sighted hard-burn attacker (2.0–9.0 days from the reaches of MP 9), only when the round trip does, beyond 175–780 AU; the warning of a coasting attacker (34–106 min), beyond 2.0–6.4 AU, but MP 2.10 hands those to doctrine "at once" at any distance; (c) the gap between visits: one way exceeds the mean reading lag beyond 24 AU, 4 h beyond 29 AU and a night beyond 58 AU.

**B. Drift (assumed masses and radii).**

| Pair | Start | After 14 days | After 1 year | After 2 years | Extreme | Cycle |
|---|---|---|---|---|---|---|
| Oro–Vesper, Vesper inside at 2.6 AU | 2.40 AU, 20 lm, 4.43 d | +0.003 AU | 4.04 AU, 34 lm, 5.75 d | 6.29 AU, 52 lm | 7.6 AU, 63 lm, 7.9 d | 6.7 y |
| Oro–Vesper, Vesper at 4.0 AU | 2.40 AU | +0.034 AU | 3.29 AU, 27 lm | 4.17 AU, 35 lm | 9.0 AU, 75 lm, 8.6 d | 28 y |
| Halla–the Pale (36 AU) | 36.07 AU, 5.00 lh, 17.17 d | ±0.10 AU, ±0.8 min | ±2.5 AU, ±21 min, ±15 h | ±4.4 AU | 31–41 AU, 4.3–5.7 lh, 15.9–18.3 d | 11.8 y |
| Oro–second neighbourhood at 9.81 AU | 4.81 AU, 40 lm, 6.27 d | +0.001 AU | 5.42 AU, 45 lm | 6.87 AU, 57 lm, 7.5 d | 14.8 AU, 123 lm, 11.0 d | 17.6 y |

Bodies sharing one orbit keep their distance for good: on a ring of 2.4 AU radius, 60° apart is 2.4 AU (20 lm) and 180° is 4.8 AU (40 lm).

**C. Inside a neighbourhood (assumed moons).** Two moons at 421,700 km and 671,100 km from Oro are 249,000 to 1,093,000 km apart; the separation runs from least to greatest in 1.76 days, the 1 g hop from 2.80 to 5.86 hours, and the light delay from 0.8 to 3.6 s. The moons move at 8–17 km/s and Oro at 13.3 km/s.

**D. Sensor warnings (MP 9).** Hard burn seen at 10, 3 and 1 AU gives 6.4–9.0, 3.5–5.0 and 2.0–2.9 days. A coasting attacker that must stop gives no less than √(2R/a) at coasting reach R: 106, 75, 53 and 34 minutes for 200,000, 100,000, 50,000 and 20,000 km.

**E. The price of surprise.** Coast at v, brake at 1 g: the burn lights v/a before arrival.

| Warning | Coast speed | 0.5 AU (2.0 d at 1 g) | 400,000 km (3.55 h) | 2.4 AU (4.4 d) |
|---|---|---|---|---|
| 10 min | 5.9 km/s | 147 d | 19.8 h | 706 d |
| 30 min | 17.7 km/s | 49 d | 9.0 h | 235 d |
| 70 min (D27) | 41.2 km/s | 21 d | — | 101 d |
| 6 h | 212 km/s | 5.5 d | — | 21 d |

**F. Scale.** Twenty places to a neighbourhood with AI in the empty ones (D18); assumed 10 sensors and 30 ships to an empire; 54 ns for one test with a three-step retarded position (measured); "partitioned" tests a sensor only against ships within three neighbourhoods.

| Humans | Empires | 10 s sweeps: tests per day | CPU per simulated day | Entry/exit events instead | Sightings per day: per sweep / per change |
|---|---|---|---|---|---|
| 1 | 20 | 1.0 × 10⁹ | 56 s | 0.7 s | 10⁸ / 3.6 × 10⁴ |
| 50 | 60 | 9.3 × 10⁹ | 8.4 min | 6.5 s | 9 × 10⁸ / 3.2 × 10⁵ |
| 500 | 500 | 6.5 × 10¹¹; partitioned 7.8 × 10¹⁰ | 9.7 h; 1.2 h | 54 s | 8 × 10⁹ / 2.7 × 10⁶ |
| 5,000 | 5,000 | 6.5 × 10¹³; partitioned 7.8 × 10¹¹ | 40 cores; half a core | 9 min | 8 × 10¹⁰ / 2.7 × 10⁷ |

### 3.3 Findings

**PH-1. Light delay decides nothing inside two light-hours, and little at five.** *GD 2.2, 4.1 (D3), 7.1; D23. Confirmed problem (arithmetic).* Table A: at Vesper the delay is 9% of a report's age and 1/320 of the flight; D23's "first taste of the delay" in week 2, a report 40 minutes old, is six to twelve times smaller than the gap between two visits. D3's reason for the far regime is wrong (row 7): a 1 g ship is never less than 16 times slower than light inside 1,000 AU. And in each of the design's three far-frontier timelines (D7, D11, D15) the event happens at 02:00 while the player sleeps. Set c to infinity and the 07:00 report in D7 and D11 reads the same; in D11 the outpost was lost because help was 12 days away, not because the news was 5 hours old. **Consequence:** for six to eight weeks the player plays an asynchronous naval game with a lag they cannot feel, and the mechanic the game is named for is first causal only where the round trip approaches a clock that matters (PH-2).

**PH-2. The siege clock and the delay are tuned past each other.** *GD 7.2 (D13, D14); MP 2.10, 10. Confirmed problem.* A round trip of 10 hours fits inside every siege clock, so at 5 lh the player still decides every siege: for an outpost with a guard 3 hours away the margin is 24 − 10 − 3 = 11 hours less the reading lag. The frontier only becomes autonomous where the round trip reaches the clock: 12 lh (87 AU, 27 days' flight) for an outpost and 36 lh (260 AU) for a developed settlement. Two side effects. First, row 14: being awake changes the outcome whenever 16 h ≤ 2L + F < 24 h, which at 5 lh means relief 6–14 hours' flight away and at home means relief 16–24 hours away. D13 narrows the critical night to a band; it does not close it. Second, the act-by of "1 hour after the siege clock starts" can be met by an order only inside 30 light-minutes, by a player who is online. **Consequence:** the response to an assault is in practice always the standing one, and the "ungovernable frontier" starts four weeks' flight from home.

**PH-3. Orbital motion turns every stated constant into a function of the date and creates no decision.** *GD 3.1, 3.3; D9's open question; MP 2.3, S1.2, S5.1, section 9. Confirmed problem.* (a) No three moons on circular orbits round one planet can stay "400,000–900,000 km apart": it needs r₃ − r₁ ≥ 800,000 and r₃ + r₂ ≤ 900,000 with r₂ ≥ r₁ + 400,000, so r₃ ≤ 500,000 and r₃ ≥ 800,000. The moon rows of MP 9 are true for about a day (analysis C). (b) The window in which all Pale figures hold is crossed in 13.7 days (row 35); after a year "5 hours" is off by 21 minutes and Vesper's "20 minutes" may be 34 (table B). (c) D17's "40 light-minutes away" becomes 123 at the far side of a 17.6-year cycle, so the distance that protects newcomers is not a constant either. (d) The motion is public and deterministic: an attacker aims ahead and nothing is uncertain. At 1 : 1 the outer bodies move 1.7° a year (too slow to plan around) and the moons change a hop from 2.8 to 5.9 hours with free propellant (too small to plan around). **Consequence:** tables the player learns go stale, the "exposed" mark can flip with the moons every two days, and the tests S1.2 and S5.1 pass only "at the start of the run". A feature only as slow drift between regions over years; a liability everywhere else.

**PH-4. The flight model has no frame and no rendezvous.** *MP 2.3, S1.3, S4.5, section 10. Confirmed problem.* Read literally (one plane, one frame), a hop between moons is flown in the star's frame, where Oro itself moves 170,000 km during a 3.55-hour hop. Measured over ten cycles (assumed moons): the same hop takes 2.80–5.86 h computed in Oro's frame and 3.60–6.03 h in Arden's; at 0.1 g, 8.9–18.5 h against 11.0–27.5 h; and the stated fixed-point iteration fails to converge within 500 steps for 35 of 400 departures at 0.1 g, because the target's speed exceeds the model's peak speed. Second, the model arrives at rest at a point. It cannot match velocity with a ship in flight, yet Shadow, Sortie, Outnumbered ("1 hour before contact"), convoy raiding and D27's coasting raider all need a rule for meeting a moving ship, and a convoy at 0.3 g on the Vesper run peaks at 1,028 km/s. Third, "go dark" (row 31) is impossible in the second half of any flight: a ship that stops braking flies past. Fourth, nothing says why a ship may not strike at 7,000 km/s without braking, which D13's 24-hour floor silently assumes. **Consequence:** the simulation must either draw what the catalogue cannot do, or contradict its own map.

**PH-5. As tuned, sensor reach erases the near-home fog.** *GD 4.1 (D3, D27), 7.3 (D16); MP 9. Confirmed problem for the reaches; hypothesis for the play.* Low-burn reach (0.1–1 AU, or 15–150 million km) is 5 to 50 times the size of a neighbourhood (about 3 million km), and D28 removes occlusion, so every burn of every neighbour is seen by every array. A ship that then goes dark is not hidden: it cannot turn without burning, so `p + v·age` is its exact position. Stealth exists only for a ship whose last burn was outside cover, which against the Home array means coasting in from beyond 1 AU: at least 28 days. The Home array's 10 AU also covers a second neighbourhood 4.8 AU away, against D16's "a home sees only its near surroundings". And table E against D13: 21 days dark instead of 2 buys 70 minutes of warning instead of two days, against a settlement that cannot fall for 24 hours. I expect coasting to be dominated except against convoys and unguarded outposts (hypothesis). What remains near home is a fog of identity and intent, which the track's visible origin then thins further.

**PH-6. The circle of possibility is exact and useless.** *MP 2.5, S3.4, S3.6. Confirmed problem.* Row 26: the circle passes the Home array's coasting reach in 106 minutes, a whole moon gap in 2.5 hours, 1 AU in 2 days, and the whole MVP system in 12 days. For a contact inside burn cover it is also wrong in kind: a burn would have been seen, so the true uncertainty is zero (PH-5). And "age" must run from when the light left the ship, not from when the sensor caught it: at 10 AU those differ by 83 minutes. **Consequence:** the map's main instrument for the game's main idea shows either a dot or a blob.

**PH-7. "Exposed" compares the wrong clocks.** *GD 7.1 (D11); MP S4.3. Confirmed problem.* S4.3 sets relief against the warning of a 1 g attacker. By D13 a settlement survives the warning plus its siege clock, so the comparison should include the clock; without it, every settlement is exposed to a dark attacker (warning under two hours) and none with a 1 AU sensor nearby is exposed to a visible one. Farpoint's "exposed at the start" is also undetermined: if the Pale is light-seconds across, Pale Harbor's sensor covers Farpoint and the Pale Guard is hours away. MP 9 gives no distance inside Vesper or the Pale.

**PH-8. Two tiers of knowledge where the rules need three.** *GD 4.3 (D5, D6), 5.1, 10; MP 2.5, 2.10, 11. Confirmed gap.* There is `World` and `SeatView`. But a local commander deciding "outnumbered" or "contact two hours out" knows neither: it must not read the truth (it would react to undetected ships, the line MP 11 says an AI must not cross) and it knows more than the seat. Forces have no sensors at all in MP 9, yet situations 3 and 5 fire on what a force in space knows. "Doctrine will apply at 07:42" leaks the true position of a contact unless it is the commander's own estimate carried by a message. `Draft` must compute arrival from believed positions. And D6's "resumes with only what the successor seat knew" needs a view for a place that is not the seat, while it cannot remove what the human remembers: the player who dies beside the Pale and resumes at Halla has carried the Pale's picture 5 light-hours in no time, which is the argument D5 used to set aside several seats.

**PH-9. Ten-second sweeps are the dominant cost and the wrong data model.** *MP 2.4, S5.3, 14; GD 9 risk 6. Measured.* The MVP's 24.2 million tests took 1.3 s with a three-step retarded position and 2.7 s with five, against a 2-second budget for the whole catch-up; without the retarded step, 0.27 s. Table F: a continuously running server keeps pace with sweeps even at 5,000 empires if partitioned. The first failure is elsewhere: D18's universe of one human and nineteen AI empires, if it runs on the player's device, needs 13 minutes to catch up two weeks. And "a ship that passes produces a sighting, which travels as a message" is 10⁸ messages a day for one neighbourhood.

**PH-10. The MVP cannot exercise the far seat or a far fleet.** *MP 9, 12; D5, D31. Confirmed.* The court ship needs 17.17 days to reach the Pale in a 14-day test. The Home Squadron at 1 g costs 6 × 16 = 96 propellant against a Home pool of 60; at 0.3 g it costs 54 and takes 31 days. The only seat move that completes is to Vesper, where the delay is 20 minutes. "Where should the ruler be?" is untested at the only distance where it is a question.

**PH-11. Reproducibility: two holes in the stated guarantee.** *MP 2.6, 2.7, S1.7, S6.2. Confirmed, minor.* S6.2 plays one run "on the desktop and on the tablet", while the guarantee covers "one build on one machine" and the save sits in a local folder; nothing says how the run travels. And a lazy pool `value + rate × elapsed` gives a different `double` in 26% of random cases if it is rebased at an intermediate time, so "bit for bit" needs pools rebased only by events, or integers.

**PH-12. The daily summary can expire a situation that light would not.** *GD 5.3 (D9); MP S4.8. Hypothesis (the documents do not say which events break through).* If the start of a siege at Farpoint waits for the Pale's daily summary, a 24-hour clock can run out before the player hears of it; sent at once, the same siege leaves hours of margin (scenario 12).

**PH-13. Figures to correct.** Rows 8, 9, 12, 24, 32, 36 and, in the mockup, 22. Each is one line.

## 4. Unvalidated assumptions

- That a player perceives a 20–40 minute delay at all (table A says no).
- That 1 g is the right thrust. It is the only free physical parameter; it fixes flight time against delay for every distance at once (`T² = 4·L·c/a`).
- That coasting is a live choice (PH-5), and that "low burn" has a threshold: a freighter at 0.3 g is not classed.
- That a region stays light-seconds across. Unbound bodies 0.1 AU apart on neighbouring orbits are 0.43 AU apart after five years (assumed radii).
- Arden's mass and Oro's radius, on which every orbital figure rests.
- That an AI can plan on beliefs alone (D19). It needs the same third tier as a human's commanders (PH-8).
- That catch-up on a client is the model for D18's lone-player universe.
- That messages are broadcasts: "a message that is sent always arrives" (D28) at a recipient whose position the sender only believes.

## 5. Unintended consequences

1. **The turnaround gives the target away.** Under D2 a ship seen burning from rest discloses its origin at once (v²/2a behind it) and its destination and arrival time at the midpoint: a day ahead on a 0.5 AU raid, 8.6 days ahead on the Pale run. The mockup's "target unconfirmed, 45–65%" can be exact physics.
2. **Origin is identity.** A track that began at the Compact's moon is the Compact's, whatever D27 says about anonymous sightings.
3. **No interception in deep space.** With one maximum thrust for all, a ship is catchable only where it is slow: near where it starts and where it stops.
4. **The ruler never leaves home.** A seat at home cannot be lost (D11); a seat aboard a strength-1 ship can (D6), spends nine of seventeen days more than half a light-hour from everything, and gains little at 5 lh (PH-2).
5. **Propellant caps the size of a far fleet** (PH-10).
6. **The always-on edge is largest near home** (table A, last column). Delay is the casual player's protection; the early game has none of it.
7. **A veteran's array watches a newcomers' neighbourhood** forty minutes late (PH-5).
8. **A player who does the arithmetic beats the map** (PH-6): the dark ship the screen shows as lost is exactly on its line.

## 6. Hypotheses H1–H9

**H2 — the defining mechanic arrives too late. Confirmed.** Evidence: table A and PH-1. The design's own first causal example is week 6 (D7) or week 8 (D11), 17 days' flight from home, and the MVP begins in month 3 because nothing earlier shows it. It is confirmed in a stronger form than stated: when the delay arrives at 5 lh it is still the smallest of three delays (flight 17 days, absence up to 8.5 hours, light 5 hours). What dominates the player's experience is flight time, then absence, then light. What would settle it: the c = ∞ comparison in section 10.

**H8 — realism against enjoyment. Partly confirmed.** The 3.4 test, rule by rule:

| Rule | One sentence | A decision | Cheap for the server | Verdict |
|---|---|---|---|---|
| 1 : 1 clock | yes | sets the rhythm; real clock times | free | keep |
| Real c on every deed | yes | only beyond about 2 lh | one root per message | keep; bring it forward |
| A seat that moves | yes | only near 12 lh; risk is one-sided | cheap | keep; expect little early |
| True-scale layout | yes | sets the tiers; 20–40 lm is a dead tier | free | keep; re-space |
| Orbits of planets | yes | none | cheap, but every figure drifts | keep as slow drift; show the trend |
| Orbits of moons | yes | none | forces the intercept solver and the frame question | make cosmetic |
| Continuous thrust | yes | thrust; the flip reveals the target | closed form | keep |
| Rest to rest, straight lines | invisible | — | cheap in the parent's frame | keep |
| Propellant ∝ Δv | yes | between regions; none inside one (rounds to free) | free | keep |
| Brightness | yes | at the frontier; none inside a neighbourhood as tuned | the dominant cost | keep; retune; intervals |
| Retarded positions | half a sentence | none below light-minutes | five times a plain test | keep for long reach only |
| Worst-case circle | yes | none after a day | free | replace |

The alternatives the brief asks about, considered honestly:

| Alternative | What it would buy | What is lost | Judgement |
|---|---|---|---|
| A compressed clock (×k) | shorter flights | the delay shrinks by k as well (the Pale's 5 h is 43 min at ×7); real-clock arrival times | reject: the clock costs nothing to simulate and compression removes the mechanic |
| A smaller system | shorter flights | delay | reject, same reason |
| More delay per day of flight: distances ×10 with 10 g drives (the same game as c ÷ 10) | Vesper at 3.3 lh, the Pale at 50 lh, identical flight times | "1 g" and its feel; 24% of c on the Pale run | do not decide; test (section 10) |
| Distances as a graph of nodes | no geometry, no sweeps | the map of beliefs, placing a sensor or a picket, coasting | reject: the map is the face of the game |
| Rigid bound groups (R3) | no solver, no frame, stable figures | a hop time that varied and nobody chose | adopt |

So: true scale and 1 : 1 are not the problem and are nearly free. The cost sits in motion and detection, and the enjoyment problem is the spacing of the tiers, which an invented system (D4) is free to change.

**H4, comment.** Table A's last column and PH-2's band are the physical side: frequent play pays most where delay is least, and D13 leaves a band of nights that matter.

**H9, further inconsistencies supported by arithmetic:** D16 against the 10 AU array (PH-5); D6 against D5's own reasoning (PH-8); GD 7.2 against D13 (row 14); D3's stated reason (row 7); the catalogue against MP 2.3 (PH-4).

## 7. Scenario stress tests

**Scenario 4 — a fleet several light-hours away.** The Home Squadron cannot be that fleet (PH-10), so it is the Pale Guard (2). Assume Farpoint 300,000 km from Pale Harbor (3.1 h at 1 g); the documents give no figure.

- Tue 21:10: a raider of strength 3, braking at 1 g, crosses Pale Harbor's 1 AU reach, 48.5 h from Farpoint. Arrival Thu 21:40; act-by Thu 19:40.
- Wed 02:18: the sighting reaches Halla. The player sleeps.
- Wed 07:00: read. The news is 9 h 50 min old: 5 h of light, 4 h 50 min of sleep. The player orders Shadow at 07:05; it arrives 12:05.
- Thu 07:00: the identification ("raiders, strength 3"), sent Wed evening, is read. Outnumbered: 2 against 3 loses the field. The player orders "buy them off" as the standing answer; it arrives 12:05, 9.5 h before the raiders.
- Thu 21:40: arrival. 22:40: the standing answer applies. Fri 03:40: the result reaches Halla. Fri 07:00: read.

*Knows:* an anonymous track, hours old, and exactly when it will arrive (it is braking, so its target is fixed). *Decides:* two choices from three in three days, both at a morning visit. *Risks:* 20 materials or an outpost. *Enjoyable:* composing the answer a day ahead and waiting to see whether it held. *Frustrating:* the fleet is not commanded, a menu is; it has no sensors of its own; the circle on the map passed 1 AU within two days. *Supported?* Delay, act-by and the earliest confirmation are decided or planned. Missing: how a picket meets a ship in flight (PH-4), what a force knows (PH-8), and missions (open, GD 5.1). *Change:* R4, R5, R6; and show, for every remote force, its loop time (round trip plus the player's usual gap) as the horizon inside which only doctrine acts.

**Scenario 11 — losing the seat.** Not in the MVP (D31), so this is paper. Month 4: the ruler leaves Halla on the court ship at Monday 07:00, 1 g, 16 propellant. Day 4: 3.9 AU out, 33 lm from home, 4.5 lh from the Pale. Day 8.6: midpoint, 2.5 lh from both, 7,272 km/s. From day 15.1 the braking burn is inside 1 AU of the Pale and visible to any sensor of Pale Harbor's class; its turnaround disclosed the destination on day 8.6. Day 17.2: arrival; a raider waiting in the approach destroys a strength-1 ship. D6: command passes to the successor at Halla, 5 lh away.

*Knows, afterwards:* D6 says only what Halla knew. The human remembers the Pale as of a second ago (PH-8). *Decides:* nothing during the gap, whose length is open. *Risks:* 17 days, 16 propellant, the ship, and whatever the gap costs, set against no risk at all for staying home. *Enjoyable:* the ruler's last transmission, read at Halla five hours later, is the best "old light" moment the design has. *Frustrating:* having the screen forget what the player knows. *Supported?* Decided in principle; the gap, the unnamed successor, capture and exposure are all open (question 2), and the server has no view for a successor. *Change:* R8. Let physics set the gap: the light time from the place of loss to the successor, here 5 hours, after which the successor holds everything the ruler knew up to the loss, because the court ship was always reporting home. No number is invented, nothing has to be forgotten, and causality holds. The cost of the strike is then the blackout, the lost position and the ship.

**Scenario 12 — intelligence that arrives too late.** Three cases by arithmetic.

- *Late by absence, at 20 light-minutes.* Tue 14:00 the Lantern Line tips Vesper Works that a dark contact is near V-8's route. 14:20 it reaches Halla. 17:00 the raid happens. 19:00 the player reads both. Light cost 20 minutes; absence cost 4 h 40 min.
- *Late by rule, at 5 light-hours.* Mon 08:00 raiders reach Farpoint, an hour after the Pale's daily summary. If the siege waits for the next summary (Tue 07:00, at Halla 12:00, read 12:30), Farpoint fell at 08:00 and the last transmission arrives at 13:00. Sent at once, the news is at Halla by Mon 13:00, read by 19:00, the order arrives at midnight, and the Guard is there by 03:10, five hours to spare.
- *Late by light.* Only where the round trip passes the clock: beyond 12 lh for an outpost.

*Knows:* in the first two cases, exactly what was missed and why, if the report states observed and received times. *Decides:* only the doctrine for next time. *Risks:* an outpost or a convoy. *Enjoyable:* the third case is the game's signature and is honest. *Frustrating:* the first two feel like the game withholding news, because physics did not. *Supported?* D11's two rules cover the story; which events break through a summary is open. *Change:* anything with a clock is sent at once and never waits for a summary; every expired report says which of the three delays expired it.

## 8. Recommendations

1. **Put old light on the screen in the first session, and re-space the tiers.** A long-range array that reads hours-old drive plumes from day one (the mockup already draws one: "Δ 5 h 22 m"), far offers that expire, and a first owned asset beyond 2 lh by week two or three, reached by a fast uncrewed class. *Benefit:* the player meets the game's idea in week one, not week six. *Cost:* S for the array (the sensor code exists), M for the layout and class. *Depends on:* open questions 1 and 10. *Validate:* experiment 1. *Confidence:* high on the need, medium on the form.
2. **Bound groups are rigid** (R3 in the tables). A region is one gravitationally bound group; hops inside it take a listed time and are drawn by interpolation between the two moving bodies; flights between groups are straight lines in the star's frame. Show figures between regions as "today", with a trend. *Benefit:* geography that stays learnt, no blinking flags, and D9's open question on membership is answered. *Cost:* S; it removes a solver. *Validate:* S1.2 and S5.1 hold at day 0 and day 14. *Confidence:* high.
3. **Decide the encounter rule: forces fight only where they are slow.** At bodies and in the approaches to them; convoys are raided in their approaches; no fly-by or impact attacks, added to D28's list. *Benefit:* one sentence explains where to put an escort or a picket; "go dark" becomes "delay the braking burn". *Cost:* S–M, against L for a pursuit solver. *Confidence:* medium-high.
4. **Tracks are observed segments, detection is intervals, and knowledge is keyed by place.** A sighting is sent when a contact appears, disappears or changes its burn. Keep a view per region as well as per seat; commanders, doctrine, raiders and AI read the region's view, never `World`. *Benefit:* fair AI by construction, succession for free, and risk 6 retired. *Cost:* M now, in place of a rewrite. *Validate:* experiment 4. *Confidence:* high.
5. **Replace the circle.** Inside burn cover, a dark ship is "on rails" and drawn as certain; outside it, show the earliest possible arrival at each of the player's own places; mark the target as fixed once the turnaround is seen; draw a circle only while it is smaller than the distance to the nearest asset, then "lost since". *Benefit:* uncertainty the player can act on. *Cost:* S–M. *Confidence:* medium-high.
6. **Define "exposed" as relief later than warning plus siege clock**, with two marks, to a visible and to a dark attacker. *Cost:* S. *Confidence:* high.
7. **Retune reach to geometry.** Say what is meant to be hidden inside a neighbourhood, and hold the largest array's reach under the distance between neighbourhoods, or state that veterans watch newcomers. *Cost:* S. *Confidence:* medium.
8. **Succession gap = light time to the successor** (scenario 11). *Cost:* S with recommendation 4. *Confidence:* medium.
9. **Hygiene before S1.** All stored state in integers; state changes only inside events; bisection in place of the fixed-point iteration; snapshots as the only persistence across builds; a line saying how the save moves between desktop and tablet. *Cost:* S. *Confidence:* high.
10. **Correct the figures** of PH-13; take the propellant divisor from 882–937 (910 holds across the whole ± 15 minute band); derive MP 9's tables from the layout in a test. *Cost:* S.
11. **Send clocked events at once** (PH-12), and let a governor relieve a settlement of its own region by default, which removes L from PH-2's band. *Cost:* S.

## 9. Alternative solutions

**The delay arrives late (PH-1).** (a) *Old light first*: an array and far offers on day one. Cheap, keeps every decision; teaches the idea but gives little to decide. (b) *Re-space*: the second tier at 2–6 lh, reached by fast uncrewed ships. Gives real decisions by week three; needs the layout and a class, and a speed ceiling. (c) *Scale the delay*: ten times the distances with 10 g drives. Makes Vesper matter and the Pale truly autonomous; costs the 1 g intuition and part of the "it is simply true" claim. I would do (a) now, design (b) into the layout, and only test (c).

**Motion (PH-3, PH-4).** (a) *Everything orbits, every figure live*, as planned: truest, and every table, test and flag moves. (b) *Rigid bound groups, slow drift between them*: stable where the player lives, alive over years. (c) *A static system*: simplest; loses the drift that could make a persistent universe change over years, and the look. I would choose (b).

**Detection and belief (PH-8, PH-9).** (a) *Sweeps with a message per sighting*: simplest; fails first on a lone player's device. (b) *Sweeps that emit only changes*, into views keyed by place: the right data model on a naive algorithm. (c) *Entry and exit times as events*, each pair re-tested when it could first cross (gap ÷ greatest closing speed): about a hundred times cheaper, more code. I would build (b) in the MVP and move to (c) when S5.3 or a lone-player universe demands it.

## 10. Validation experiments

1. **The c = ∞ comparison.** In `Simulation`, run the same raid plan and the same recorded choices with delay set to zero, and count the digest decisions that differ. It costs a flag and a diff. If fewer than about one decision in five differs at the Pale, the delay is decoration at that distance. If a third or more differ, I am wrong about PH-1 at 5 lh.
2. **A delay-scale constant in `Tuning.h`**, and three days of play at ×5. If the owner reports that Vesper at 20 minutes already feels different from Home, I withdraw alternative (c).
3. **Three tests in stage 1**: a hop's time does not depend on Oro's direction of travel; the flight solver converges at 0.1 g; MP 9's tables are reproduced at day 0 and day 14.
4. **Risk 6, early**: a headless neighbourhood of 20 empires, measured for events, messages and bytes per day, at S3.1 and not at S5.3.
5. **A Monte Carlo over raid plans**, dark against burning, under doctrine and the 24-hour clock. If the dark approach changes the outcome in fewer than one raid in ten, brightness is not yet creating a decision.

## 11. Scorecard

| Dimension | Score | Rationale | Confidence |
|---|---|---|---|
| Technical feasibility | 3 | The core is closed-form and small, and the arithmetic mostly holds; frames, encounters and the third tier of knowledge are unspecified but solvable. | medium |
| Single-developer feasibility | 2 | The simulation is weeks of work; the server, persistence without resets and AI that plans on beliefs are not designed, and each is larger. | medium |
| Originality | 4 | A seat of command under real light delay with doctrine is, as far as I know, unshipped at MMO scale (I am not certain about small titles); the original part first bites in week six. | medium |
| Warfare (the physical side) | 2 | Meeting a moving ship, raiding a convoy and striking without braking have no rule; stealth is inert near home; "exposed" compares the wrong clocks. | medium-high |
| MVP effectiveness (from this seat) | 3 | Well specified and testable, but it cannot move a seat or a fleet to the only region where delay matters. | medium |

## 12. Disagreements I expect

- **"Orbits are the soul of a real-physics game."** The strongest form: a system that visibly moves is what makes the invented place believable (GD 3.3), and slow drift gives a universe that never resets a history. I agree for drift between regions and keep it; I disagree for moons, where the motion buys a varying hop time and costs a solver and stable figures.
- **"Do not optimise before measuring; sweeps are fine."** For CPU on a server, yes (table F). My objection is to the data model, one message per sweep, which the knowledge views and the save format will be built on.
- **"Scaling the delay betrays the pitch."** It may. That is why I recommend a test, not a decision; but the pitch already rests on an invented system in which no player can check a distance.
- **"Combat anywhere on the map is the point of a continuous map."** With one maximum thrust the physics already forbids it; the question is only whether the rules admit it.
- **"A 40-minute delay still teaches."** As theatre, yes. My claim is narrower: it changes no decision, and experiment 1 can show whether I am wrong.
