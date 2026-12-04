# Phase 3 rebuttal — Physics and Simulation Architect

Agent 08. Written after reading the other specialists' Phase 1 reviews.

New figures: `/tmp/claude-0/s/155923374679/scratchpad/work/agent08/debate.py`, on the constants and assumptions of my Phase 1 review ("PH").

## 1. Positions on the motions

**M1 — AMEND.**

*Clause one.* The clock and c cost nothing to simulate and are the game; the motion's remedy is my recommendation 1; and dropping "the light-delay game" is right, since by PH table A and CD-1 the delays rank flight, absence, light. Two amendments. (a) "By week three" is the kinematic limit: 2 light-hours is 14.4 AU and 10.9 days at 1 g, so the ship leaves by day 10 and burns 9.8 propellant a point, two and a half times the Vesper price; at 0.3 g it is 19.8 days. CD recommendation 5 and AD recommendation 8 share that arithmetic. Say "weeks three to five", or keep open the faster uncrewed class D2 lists (3 g: 6.3 days). (b) The motion should not forbid a test of alternative (c) (answer 1).

*Clause two.* The frame is not optional: in the star's frame the plan's own iteration fails for 35 of 400 hops (PH-4). Whether hop times are then listed is a choice; MS's launch windows have moved me (section 4).

*Amended motion:* "D1 stands; 1 g stays the warship maximum and an uncrewed class above it stays open. The delay is brought forward by old light in session one and a first owned asset two light-hours out by weeks three to five; a delay-scale constant is tested before thrust is closed. Inside a bound group, flight is computed in the group's frame, with hop times listed in the first playable; forces fight only where they are slow, and identification needs no rendezvous."

**M6 — FOR, with one amendment.** Every early technical risk I named (PH-4, PH-8, PH-9) is headless, so deferring the map costs my seat nothing, and the precision risk is retired more cheaply (answer 4). The two-clock ledger is arithmetic on believed data and so respects the truth/belief boundary, on one condition: each "there" line the seat has not heard is a bound, and a bound must be defined once, in `Simulation`, not on a screen (challenge 2). "Send by" is likewise the seat's estimate of a commander's act-by (PH-8) and should read as one. *Amendment, added to the motion:* "three fixed framings and a camera-relative precision test stay in the first playable; every bound shown is computed by one stated rule."

**M7 — FOR, with two conditions.** Physics sets the design centre independently. MM's estimate of 5 Jupiter-class or 14 Neptune-class orbits between 0.5 and 43 AU checks (spacing ratios 2.5 and 1.39 at ten mutual Hill radii), so one sun holds 100–280 places in bound groups; beyond that, "neighbourhoods" are unbound clusters that drift apart (PH section 4). One to fifty humans is three groups, and console-first suits every experiment I proposed. Conditions. (1) Solo-first moves the cost from the server to catch-up: on table F's assumptions, one human and four autopilots need 49 seconds a fortnight on ten-second sweeps against S5.3's budget of 2, so change-only tracks come before S5.3. (2) The autopilot reads a place's view, never `World`, and raiders "as environment" enter through the sensor model from outside cover. A raider spawned dark inside low-burn reach pays none of D27's price, and it is the only attacker a solo player meets.

## 2. Challenges

**AD, strongest aspect 3, and CD-12: "about 200 days" for a dark approach between neighbourhoods.** That coasts all 4.8 AU. Under D27 and MvpPlan 9 only the last low-burn reach must be coasted; beyond it a low burn is unseen. MS-1's model gives 44.6 days against a Home array, and I get 16.3 against a starter sensor of Pale Harbor's class, for 53 minutes of warning, against 6.3 days in the open. Surprise on a newcomers' neighbourhood costs veterans ten extra days, not two hundred; low-burn reach is the knob that prices it.

**UX wireframe 2 and scenario 12: "from 02:47 they can have reached Farpoint".** 47.6 minutes is a flight from rest, 2·√(d/g). A dark contact first seen at 20,000 km has an unknown speed; the earliest it can arrive and stop is √(2d/g), 33.7 minutes: 02:34 (MS-1 has the same 34). For 13 minutes the ledger would say "cannot have arrived" when it can: the mockup's fault in reverse.

**PX, H6: "turnover is when a braking drive becomes visible to the target".** Brightness does not change at the flip, and on the Pale run the flip is 18 AU out, beyond every reach in MvpPlan 9. The flip fixes the destination for anyone tracking (PH section 5). With that content PX's decision is real: flip and commit, or coast on as a fly-by that can look and cannot fight, the scouting order MS-8 finds missing.

## 3. Answers to challenges

**1. Alternative (c): hold it as a test; do not decide now.** *For:* it alone changes decisions in month one, not their presentation. With flight times untouched, Vesper is 3.3 light-hours (light is half a report's age) and the Pale 50: a 100-hour round trip, past both siege clocks, so "the far region is doctrine's" becomes true. *Against:* `T² = 4·L·c/a` leaves no third way: more delay per day of flight means a lower c or a higher thrust. With c ÷ 10 the tuning table's one checkable constant is false. With 10 g and ten times the distances nothing is false, but "1 g" loses its felt figure and the Earth–Moon yardstick, the home moons are 4–9 million km apart, wider than Jupiter's whole regular system, and the Pale run peaks at 24% of c, so D28 needs a ceiling: "it is simply true" survives only in a system that looks like no real one. And more delay on a loop without operations multiplies helplessness. So: one constant in the console build, three real days at ×5 once operations exist, then decide.

**2. MS-1 against PH-5: I concede the conclusion and hold the mechanism.** Vesper Works (reaches 3 AU, 0.3 AU, 100,000 km), guard 3, attacker of 8 from rest 0.5 AU off. *Open:* 48.5 hours, watched throughout; the guard dies on arrival and the clock ends at hour 120.5. The Home Squadron and escort need 106.4 hours, so they relieve if ordered within 14.1 hours of the sighting (EC-2 has the same sum from 3 AU). *Dark:* low burn outside 0.3 AU, then coast: 15.3 days, the brake seen 75 minutes out; the clock ends at hour 73.3 and relief is 33 hours late. Thirteen extra days win the plant. Stealth decides wherever help lies between the clock and the clock plus the open warning, and it always decides the guard's fight. What I hold: a ship whose last burn was inside low-burn cover is on rails. That covers neighbours within a neighbourhood, whose practical attack is MS-5's open hop at 22:45, and MS's "lurker", whose stopping burn was seen.

**3. The circle: I concede "useless" and agree A3 with the cheap half of A4.** One replacement: (i) times first: the earliest arrive-and-stop at each of the player's places, by one rule; (ii) a course line from the observed thrust, marked "target fixed" after the flip; (iii) the circle in UX's band (3 mm to half the view), then "lost since"; (iv) its acceleration is the largest that would have gone unseen where the track is: zero inside low-burn cover, the low-burn ceiling between the reaches, 1 g outside. That is A4 as one lookup per track: S–M, not M–L.

**4. S2.5: not worth a free-zoom map.** The risk is one subtraction in `double` before the cast to `float`. A test at 36 AU with a 100 km view retires it in an afternoon, and three fixed framings exercise it on screen. What remains is the feel of 27 pinches: a design risk, and UX's to defer.

**5. The cuts: recommendation 2 is affordable, and recommendation 3 keeps the lever.** The pitch line promises a miss the plan already forbids: MvpPlan 2.3 aims every flight "at where the target will be". A fleet arrives at empty space because a ship changed course (D27's own example), never because a body orbited; CD's H8 and MM 3.1 agree that between neighbourhoods the map is frozen for a game's life. Under recommendation 3 a 0.3 g convoy is below 254 km/s for its first and last 24 hours, within 0.073 AU of port: two approaches, a quarter of the Vesper run. Raiding lives there. Sortie becomes a meeting on the attacker's braking leg. Shadow becomes a head-on fly-by: a picket launched at the 1 AU sighting passes the contact after 24.3 hours, a day before it arrives (curing MS-7's "after act-by"), and is away three more days: a price, not a risk. Delay stays a rule.

**6. PR recommendation 8: the same direction; mine is larger by two things.** PR's is many views of one kind. Mine adds the key (a place: the seat is one, a governor's settlement another, and doctrine must read that one or the player's own commanders break D19) and the shape of a track. Smallest version before S3.4: `View(id)`; a view is an observer whose position is a function of time, plus its sensors; one for the seat, one per region; a track is one record, updated when a contact appears, vanishes or changes its burn; triggers and act-by read the region's view.

**7. Row 22: UX's method; I concede.** I returned the result over the order's 19 minutes: 1 d 4 h 38 min. UX returns it from Kestrel, where the escort will then be, at the 29 minutes of the first digest card: 1 d 4 h 48 min. A result returns from where the force ends. The mockup never states Kestrel's delay, so "about 1 d 4 h 40–50 min" is what it supports.

**8. PH-2 against CD-1: the arithmetic agrees; I modify the wording.** At 5 light-hours the delay removes every first response whose window is under ten hours: a dark approach, the assault answer at one hour, outnumbered, a convoy at two hours. CD-1's six-hour row is that. It does not remove the second move on a clock of a day or more: relief or a changed answer inside a siege (14 hours of flight budget if read at once, 5.5 after a night: MS-4), a hard burn seen two days out, supply. Whether that move matters depends on a guard inside the budget, which MS-5 shows is rare.

## 4. Concessions and corrections

- **PH-5:** I withdraw "I expect coasting to be dominated except against convoys" (answer 2). **PH-6:** "exact and useless" becomes UX-5's "useful in a narrow band". **PH-2:** as answer 8. **Row 22:** as answer 7.
- **Section 5, item 3: an error.** "No interception in deep space" holds between equal thrusts only. A 1 g raider can match a 0.3 g convoy anywhere. Recommendation 3 excludes that by rule, to avoid a pursuit solver; physics does not.
- **Recommendation 2.** The group frame is required. Listed hop times are a default for the first playable (PR recommendation 3 agrees), not a verdict: with my assumed moons a contact's act-by window swings between 0.8 and 3.9 hours through the week, and who reaches a moon first swings with it. MS's launch windows are a candidate decision.

## 5. Still unresolved

- **Is more delay early better play, or more helplessness?** The delay-scale constant, ×1 against ×5, three real days each on the console, once an operation exists.
- **Listed hops or launch windows?** One paper evening near home, played both ways, counting the decisions the forecast caused.
- **Will humans buy stealth at 10 to 40 extra days (CD-12 against MS-1)?** A headless Monte Carlo of dark against open raids under doctrine, with plunder priced.
