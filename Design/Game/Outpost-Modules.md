# Vector:Zero: The Outpost's Modules

**Status.** Section 3, with 3.1, of `Overhaul.md`, moved here whole on 18 December 2026 and kept under their numbers (D335), so that a section of `Overhaul.md` cited in the log, an ADR or a review and the same number here name the same text. `Overhaul.md` is archived as [Archive/Overhaul.md](../Archive/Overhaul.md), with a table of where each of its sections went, and no rule is read there. Where this text cites a section on another page, it names the page.

**How to read it.** Every statement is in one of the states of `Design/README.md` section 3. Where the owner gave a reason, it is written as **Why.** Where the owner chose without giving one, none is written; where the option chosen was the one recommended to the owner, the reason it was recommended is given as such, and it is not the owner's.

## 3. The outpost's modules

**Decided (D97). There are ten kinds of module.** The conductor's first proposal, on the two goods of D45, is decided, and the owner added Defences, Dock and Habitat to it:

- **Command:** more build sites (D85), and later governors.
- **Mine:** materials.
- **Ice works:** propellant.
- **Depot:** the store's limit and its reserve.
- **Shipyard:** survey, freighter, settler and guard ships.
- **Array:** the reach of the sensors, and so how far the player sees live.
- **Lab:** research (D89).
- **Defences (now the Shield, D198):** dug-in strength for the base; today's dug-in point. They are the base's walls, levelled like a module but on no build site (D131). Level 1 needs only Command 1 and no research; the Dug-in defences research (now Hardened shield, D198) unlocks level 2 and up (D133).
- **Dock:** berths for ships, and the hub for convoys and traders. It limits how many ships a base supports.
- **Habitat:** staffing (D98).

Each module's levels and build times are provisional in 3.1, under D95's curve, and tuned on G0. **Decided (D383). A station may hold several Mines and several Ice works,** each on a build site and on a field of the ground, by the owner's choice of 20 December 2026 (`Game/Station-Work.md`, section 1). Of every other kind it holds one, as built. Nothing of it is built yet: it is the plan's C-57.

**Decided (D98). Habitat is a staffing cap, not a good.** Each level of Habitat staffs a number of modules. Population is never stockpiled, spent, shipped or lost in a raid, so D45's two goods stand.

**Set aside:** population as a third good that grows, is shipped and can be lost, which would amend D45; and dropping Habitat, so that Command alone limits growth.

**Build times** start in minutes and grow with level: D23's fast near, and D50's build queue. The curve is decided by D95: minutes at level 1, days at the top.

**The first new settlements** are on bodies light-seconds away, share the home pool (D21) and are opened by hand. A settlement further out becomes a region with a governor, seen as last reported (D81, D82). Where "further out" begins is decided by D90: another bound group, by charter.

### 3.1 Provisional levels, costs and times

**Provisional, for the owner's review; tuned on G0. None of this is a decision.** Every figure is either chosen or measured:

- **Chosen** means picked by hand to fit a constraint named beside it. Each chosen figure is a guess until G0.
- **Measured** means printed by `Tools/OverhaulTuning/Model.py`, a deterministic model of the first 14 days, and reproducible with that command.

The tables live in `Tools/OverhaulTuning/Tables.py`. `Model.py --tables` prints them, and its README says how the model plays. Nothing here changes `Tuning.h` or the game.

**The scale is Arden's.** These units are the same as Arden's:

- A point of strength costs 20 materials and three days.
- A founding costs 40 materials and two days.
- The buy-off is 20.
- A sack takes half of what lies above the reserve.
- One dug-in point is Defences 1.

A raid, a sack and a guard therefore mean the same here as in Arden.

**The curve (D95), chosen.** Every build sits on one of eight steps. Each step is 2.6 times as long as the one before it, from 8 minutes at step 1 to four and a half days at step 8. Cost grows only 1.55 times a step, so the top levels are slow but not dear. A module's cost is the step's cost units times the module's share.

| Step | 1 | 2 | 3 | 4 | 5 | 6 | 7 | 8 |
|---|---|---|---|---|---|---|---|---|
| Build time | 8 min | 21 min | 54 min | 2 h 20 | 6 h 05 | 15 h 50 | 1 d 17 h | 4 d 11 h |
| Cost units | 1 | 1 | 1 | 1 | 1 | 2 | 3 | 5 |

**The modules (D97), chosen.** Costs are given as materials/propellant. Only Command, the Lab and the Shipyard cost propellant. That keeps propellant for ships and flight (D45), and the model starved without it (measured).

| Module | Max | Steps by level | Cost by level | What each level gives |
|---|---|---|---|---|
| Command | 5 | 4, 6, 7, 7, 8 | 3/0, 6/1, 9/2, 9/2, 15/2 | Sites on Cradle 6, 7, 8, 9, 10 (an outpost a settler founds has 2 fewer, and Command 4 at most, D314). Staff 6, 7, 8, 9, 10. Queue slots 2, 3, 4, 4, 5. Crews building at once 1, 1, 2, 2, 2. Other modules may stand at most 3 levels above Command. Command 1 allows every kind of module except the Dock, which needs Command 2; Defences 1 needs only Command 1 (D133). |
| Mine | 8 | 1–8 | 2/0 at levels 1–5, then 3, 4, 8 | Materials a day 6, 8, 9, 10, 11, 12, 13, 14, by D214 for the whole game (D242); A's table read 12, 14, 16, 18 from level 5 |
| Ice works | 8 | 1–8 | as Mine | Propellant a day 2, 3, 3, 4, 4, 5, 6, 7 |
| Depot | 6 | 2–7 | 2/0 at levels 1–4, then 4, 6 | Store limit/reserve, materials: 80/40, 120/60, 170/85, 230/115, 300/150, 380/190. Propellant is about half. This adds to Command's own 150/30 and 60/15. |
| Habitat | 6 | 2–7 | 2/0 at levels 1–4, then 3, 4 | Staff housed beyond Command's 4, 8, 13, 19, 26, 34 |
| Lab | 3 | 1, 3, 6 | 2/0, 2/0, 4/1 | Lab 1 opens tier 1, Lab 2 tier 2, and Lab 3 tiers 3 and 4. Cradle only (D89). |
| Shipyard | 3 | 1, 4, 7 | 2/0, 2/0, 6/2 | Shipyard 1 builds the survey ship and the survey drone. Shipyard 2 builds the settler, the guard ship and the picket buoy. Shipyard 3 builds the freighter (stage B). |
| Array | 4 | 1, 3, 5, 7 | 2/0 at levels 1–3, then 4/0 | Hard-burn, low-burn and coasting reach: 40 AU/0.3 AU/100,000 km; 40/1/200,000; 100/3/300,000; 100/10/400,000. Levels 3 and 4 need Deep array. Command's own sensor is 1 AU/0.1 AU/50,000 km, Pale Harbor's class. |
| Defences (now the Shield, D198) | 5 | 3–7 | 2/0 at levels 1–3, then 4, 6 | Dug-in points 1, 2, 3, 4, 5. Takes no site (D131). Level 1 needs only Command 1 and no research; levels 2 and up need Dug-in defences (now Hardened shield, D198) (D133). |
| Dock | 5 | 3–7 | 2/0 at levels 1–3, then 3, 4 | Berths beyond Command's 2: 2, 4, 6, 8, 10 |

**Decided (D314). An outpost has fewer sites because it is an outpost, not because its body is small.** An outpost a settler founds, the colony's among them, has 2 sites fewer than Cradle at every Command level and its Command stops at 4. The reason is that it is a younger base fed from home, not the seat of the realm, whatever the size of its body. Until now the reason given was a smaller body than Cradle, which Veil no longer is: D194 made it Titan-class, 2,500 km in radius against Cradle's 1,700, so that it holds its air. The rules and the balance are unchanged; the constants are renamed `OUTPOST_FEWER_SITES` and `OUTPOST_COMMAND_HIGHEST_LEVEL`. **Set aside:** sites and the Command cap by the body's radius, which changes the balance and every save with an outpost; and leaving the reason as it was.

**Staffing (D98), chosen.** A staffed module needs one staff at levels 1 and 2, two at levels 3 and 4, and so on. Command and Habitat need none.

**The queue, chosen.** One level of a module may be in the queue at a time. An urgent build goes ahead of what is waiting, but not ahead of what is already being built.

**Research (D108), chosen.** Costs are materials/propellant. There are 13 items; D108 says about 14.

| Branch | Tier 1 (Lab 1) | Tier 2 (Lab 2) | Tier 3 (Lab 3) | Tier 4 (Lab 3) |
|---|---|---|---|---|
| Reach | Settler ship | Freighter | Governor's charter | — |
| Sight | Deep array | Picket buoy | Survey drone | — |
| Drive | Low-thrust drive | Hard-burn drive | Running dark | — |
| Guard | Guard ship | Dug-in defences (now Hardened shield, D198) | Convoy escort | Relief standing order |

Each tier has one cost and one time, except the charter:

| Tier | Cost | Time |
|---|---|---|
| 1 | 3/2 | 12 h |
| 2 | 6/3 | 24 h |
| 3 and 4 | 10/5 | 60 h |
| The charter | 16/8 | 72 h |

The Lab researches one item at a time and queues two. A player rushing the charter needs 12 + 24 + 72 hours of Lab time. That is 4.5 days after the Lab stands, and on the measured rerun a rushed charter is ready in the first hours of day 8 (the checks below).

**Ships for stage A, chosen.**

| Ship | Shipyard | Research | Cost | Build | Strength | Thrust | Cradle→Veil |
|---|---|---|---|---|---|---|---|
| Survey ship | 1 | — | 4/1 | 20 min | 0 | 1 g | 3 h 33 |
| Settler | 2 | Settler ship | 40/10 | 6 h | 0 | 0.3 g | 6 h 29 |
| Guard ship | 2 | Guard ship | 30/0 | 12 h | 1 | 1 g | 3 h 33 |
| Picket buoy (D432) | 2 | Picket buoy | 12/2 | 4 h | 0 | 0.3 g | 6 h 29 |
| Survey drone (D432) | 1 | Survey drone | 6/1 | 1 h | 0 | 1 g | 3 h 33 |

- **The settler.** Its 40 materials and two-day founding are Arden's founding.
- **The guard ship.** It is one point of strength. It costs 30 materials and no propellant (D130), above Arden's 20 for a point, and builds in 12 hours rather than three days, because a first week cannot wait three days for its only guard. Both are guesses, and both depart from Arden.
- **The buoy and the drone.** The buoy watches where it lands for 14 days and looks once an hour; the drone counts once. Neither comes back. Their costs, the 14 days and the hour are guesses, and to be tuned in play.

**The layout (D107), chosen.** The layout was not fixed, so these distances are proposed:

| Leg | Distance | Flight time | Light time |
|---|---|---|---|
| Cradle–Veil | 400,000 km, Halla to Brask in Arden; with D195 the closest the two moons come, at the start, and 4.4 million km at opposition | 3 h 33 at 1 g, 11 h 13 at 0.1 g; with D195 3 h 29 to 12 h 04 at 1 g, 5 h 59 to 23 h 14 at 0.3 g, 9 h 11 to 1 d 21 h at 0.1 g over their 27-day cycle (measured) | 1.3 s; up to 14.7 s |
| Hollin–Marrow, where the survey ship goes on to | 0.6 AU | 2 d 5 h at 1 g, 7 d at 0.1 g | 5 min |
| The raider's base–Hollin | 0.5 AU, D27's raider | 2 d at 1 g | — |
| Tessaly | 34.8 AU, 4.8 light-hours, as the system-map mockup draws it | — | — |

Flight times are 2√(d/a) (MvpPlan 3.3).

Marrow and the raiders' base are distant moons of Hollin, a super-Jupiter of 8 Jupiter masses, on retrograde circles of 0.6 and 0.5 AU round it (D193). Marrow starts straight out from Valen, and the base along Hollin's orbit, ahead of it. Tessaly is on an orbit of its own round Valen, in line with Hollin at the start. Hollin is 8.6 AU from Valen. Over three weeks Hollin–Marrow stays 0.6 AU exactly, and every flight moves by minutes (`Playtest-8-December.md` 2.17).

**The start (D94), chosen.** Command 1, Mine 1 and Ice works 1 on Cradle, with six sites. The stores hold 100 materials and 40 propellant, about two-thirds of Command's store of 150 and 60 (D128). Each settlement's industry uses 1 propellant a day.

**The scripted raids (D122), chosen.** Each raid launches 0.5 AU out, at 1 g. Command's own 1 AU hard-burn reach sees it at launch, so each gives two days of warning.

- **The raider scout** launches at 10:00 on day 3, with one point of strength (D134): Arden's smallest raid, and as strong as one guard ship. Points stay whole, as GameLogic holds them. One guard dug in at Cradle counts two, and so do Defences 2 alone (D135): either makes the scout refuse battle at 3:2 and go home. Against Defences 1 alone it fights: it is destroyed, the walls hold, and they lose their point and drop to Defences 0 (D136).
- **The first raid that can hurt** launches at 10:00 on day 9, with strength 2. One guard alone cannot beat it.

**Opportunities (D120), chosen.** One opportunity arrives about every 6 hours, which is about 4 a day. It comes day and night, starting from the end of the first session, and each arrival time is shifted by up to 90 minutes either way. A pinned generator with seed 120 draws both the times and the kinds, so every run sees the same stream. Each opportunity is decided in two taps, take or decline, and the model counts either as a decision. Costs and gains are materials/propellant.

| Kind | Share | Expires after | Cost | Gives |
|---|---|---|---|---|
| Survey find | 3 in 10 | 24 h | — | Knowledge: 2 hours off the research under way |
| Trader's offer, propellant | 2 in 10 | 14 h | 6/0 | 0/4 |
| Trader's offer, materials | 1 in 10 | 14 h | 0/4 | 6/0 |
| Derelict | 2 in 10 | 16 h | 0/1 | 5/0 |
| Body worth claiming | 2 in 10 | 24 h | 1/0 | Knowledge: a claimed body, kept for stage B |

- **The trader's ship.** The model swaps a trader's goods the moment the offer is taken. In the game a trader's ship calls at Cradle and the goods change hands when it docks, hours later (D125); the model's instant swap stands in for that.
- **The first arises inside the first session (D262).** It arises 7 minutes after the start, with no jitter, so that its card comes while the first builds run; the rest keep the slots above. The model still starts the stream at the end of the first session.
- **Every expiry outlasts a busy player's longest gap.** The shortest expiry is 14 hours, and the longest gap between a busy player's visits is 12 hours. So no pattern misses an opportunity (D121).
- **The gains are kept small.** Over the 14 days the stream's net gain is about 1 to 3.3 materials a day (14 to 46 over the fortnight), with a few units of propellant spent or gained (measured). That is against Mine output of 6 to 30 a day. The rate and gains were tried at one every 4 and 5 hours, and with dearer costs; those runs are in "what the model shows".
- **The greedy player's rule.** It takes an opportunity when it can pay for it above the reserve and the opportunity does it some good. A survey find counts only while research is under way. A trade counts only when the good given is the fuller of the two, against its limit.

**Upkeep (D45): not in stage A, recommended.**

- D45 already keeps upkeep out of the first playable: a fortnight cannot show a drain.
- The model was run with and without upkeep, at 0.2 propellant a day for each point of strength. The difference was 0.2 propellant a day and no module levels in any of the six runs (measured), because stage A has a single point of strength.
- Upkeep would be a rule to explain that has no visible effect, so it was left for stage B's fleets, and D161 keeps it out of B too.

#### What the model shows

The model plays six runs: three visit patterns (keen, normal and busy) and two research orders (rushed and balanced). The runs include D120's opportunities and D122's answer in person. All figures below are measured, except where marked, from the start of D128 (100 materials and 40 propellant), with D129's answer, D130's guard at 30 materials, Defences on no site (D131) Defences 1 at Command 1 without research (D133), the scout at one point under GameLogic's fight (D134), the walls defending alone (D135), and a fight at the walls costing Defences levels (D136). **The day-3 scout and the week-2 raid are still held in every run. The scout now costs four runs of six their one Defences level, rebuilt 12 to 22 hours later. The week-2 raid costs each rushed run one Defences level and a balanced run nothing: real harm, but small, at 2 materials and a few hours of building, with no siege and no stores lost. The rushed charter still lands on day 8.** These are reported, not tuned (D132).

| Check | Result |
|---|---|
| D50's first session, from 19:00 | Holds. The session takes 11 decisions and about 32 taps, and ends with the standing answer set and Defences 1 ordered. It leaves something due within hours (Shipyard 2 at 22:05, Defences 1 at 22:59, the survey ship at Veil at 23:00), something due tomorrow (the settler ship researched at 07:16, the guard ship at 19:16) and something due next week (the survey ship at Marrow on day 8). |
| The day-3 scout: warning | Holds. It is seen at 10:04 on day 3 and arrives at 10:31 on day 5, which is 2 days of warning. The first visit after the sighting comes 1 d 14 h (busy) to 1 d 22 h (keen and normal) before it arrives. |
| The day-3 scout: the answer holds (D122) | **Holds in all six runs, on the walls alone (D135), at the cost of Defences 1 in four (D136).** No guard stands when it arrives; Defences 1 stands in all six. In normal and busy balanced, which had Dug-in defences, Defences 2 stood (finished at 14:50 and 22:20 on day 4) and the scout refused battle and went home: nothing lost. In the three rushed runs and keen balanced one dug-in point met it: the scout fought and was destroyed, the walls held, and they lost their point, from Defences 1 to 0. Defences 1 stood again at 22:54 on day 5 (keen, 12 h 23 after the fight) or 08:54 on day 6 (normal and busy, 22 h 23 after), at 2 materials and 54 minutes of building. Defences 1 had first finished at 22:59 on day 1 (keen and normal balanced), at 21:48 on day 2 (busy balanced), or between 07:33 on day 3 and 08:54 on day 4 (rushed). At the first visit after the sighting the guard, at 30 materials, could be paid for in no run (2 to 15 spendable). |
| The answer's cost | The scout's answer is 1 decision and 2 taps; it canceled nothing in any run, because the guard could not be funded even by canceling every build that may go, and Defences 1 already stood or waited only on staff. The week-2 answer canceled nothing in any run. Over the fortnight, D136 adds 0 to 2 decisions and 0 to 7 taps to a run (rushed 133, 131 and 125 decisions against 132, 129 and 125 under D135; balanced 129, 128 and 120 against 127, 128 and 120; keen, normal, busy): the rebuilt levels. |
| The week-2 raid | **Held in every run: no siege, nothing plundered. It separates rushed from balanced by one Defences level (D136), except in normal balanced since D195 (below).** It has strength 2, launches on day 9 and arrives on day 11, with 2 days of warning. The scout's lost level was rebuilt before it in every run. Keen and busy balanced turn it away and lose nothing: a guard and 4 dug-in points in keen balanced, the walls alone with 4 in busy balanced. *Since D195, measured:* normal balanced, whose Veil is founded about 2 hours later with the moons on their orbits, has built Defences 2, not 4, by then; it meets the raid with a guard and 2 dug-in points, and the raider loses a point and falls back while the run loses its guard. The owner accepted this as measured, with no retune (8 December 2026); G0's debrief asks about it (`MvpPlan.md` section 15, question 16). Every rushed run meets it with the walls alone: 3, 2 and 3 dug-in points (keen, normal, busy). The raider fights, loses a point and falls back, and the walls lose one: Defences 3 to 2 (keen, busy) or 2 to 1 (normal). They stood at their old level again at 11:50 on day 11 (busy, 1 h 19 after: the next level was already under way), 12:25 on day 12 (normal, 1 d 2 h) and 15:35 on day 12 (keen, 1 d 5 h). The level lost costs 2 materials and 2 h 20 (Defences 2) or 6 h 05 (Defences 3) to rebuild. There is no siege and nothing is plundered: the stores at arrival hold 34 to 51 materials. Over the fortnight the rushed runs spend 4 to 6 materials more on Defences than under D135 (36, 36 and 32 against 32, 32 and 26). A guard is first ordered between 22:00 on day 10 and 08:00 on day 11; busy rushed orders none by day 15. |
| The charter rushed, by the end of week 1 | **Not by the end of week 1, but not after day 8 (D132):** 00:00 to 02:00 on day 8 (normal, keen, busy), the same as under D135. Under D128 alone it was 06:30 on day 9 to 14:00 on day 10. |
| The charter in normal play, in week 2 | Holds: 18:30 on day 10 to 14:00 on day 11. Veil is founded on the night of day 4. |
| Normal pattern: zero-decision visits, at most about 1 in 5 (D120) | Holds. Week 1 has 1 and 2 of 25 visits with no decision (rushed, then balanced). Week 2 has 3 and 3 of 31. Before the stream, week 2 had 13 to 17 of 31. |
| Normal pattern: 1 to 3 decisions a visit | Not always. The mean is 2.1 to 2.4 in week 1 and 2.0 to 2.1 in week 2. In week 1, 4 or 5 of 25 visits have more than 3 decisions, with at most 7. |
| Any visit under about 10 minutes | Holds. The longest normal visit is about 5.0 minutes and 7 decisions. The longest busy visit is about 6.7 minutes and 10 decisions. |
| The night covered | Less often. Each run falls short of 8 hours on five to ten nights, and on several of them, from day 3 to day 11, the queue is empty at the day's last visit. |
| Week-2 zero-decision visits | Keen: 16 and 17 of 54. Normal: 3 and 3 of 31. Busy: 0 and 0 of 15. (Rushed, then balanced.) |
| Opportunities missed | None, in any pattern. A busy player sees an opportunity 5 h 09 after it arrives on average, and at most 11 h 43, against an expiry of at least 14 hours. Every pattern takes 39 to 42 of the 56 and declines the rest; the 1 to 3 still open at the end are not missed. |
| Keen ahead of busy by day 14 (D121) | Holds, narrowly. Keen has 6% (rushed) and 11% (balanced) more module levels, and the same research. Keen has 29% (rushed) and 53% (balanced) more building finished, measured in minutes of builds. At day 14 the module levels are 54, 52 and 51 rushed (55, 52 and 51 under D135) and 51, 52 and 46 balanced (48, 52 and 46), keen, normal, busy. Keen balanced gains three levels under D136 because the rebuild shifts its later builds and orders, not because a fight pays; it still ends one level short of normal balanced, with its builder idle 17 d 14 h of crew time. |
| Without upkeep | The scout, the raid, the levels lost and the charter come out the same in all six runs, and so do the module levels at day 14. |

**Taps and minutes are a guess (chosen).**

- 3 taps for a build, research, ship or standing answer.
- 2 taps for sending a ship, answering a threat, or taking or declining an opportunity.
- 1 more tap to switch to Veil.
- A visit is 60 s of reading, 30 s a decision, and 1.5 s a tap.

**The rate was chosen by trying others.** One opportunity every 4 or 5 hours, with a survey find costing 1 propellant and a claim costing 3 materials, did these things:

- It brought the normal pattern's zero-decision visits to 0 or 1 a week, but left busy visits with up to 12 decisions.
- It drained goods: the net was about −10 to −20 materials and −15 to −27 propellant over the fortnight.
- That drain put keen 9% to 11% ahead of busy on module levels, which breaks D121.

The cheaper mix at one every 6 hours is the rate that meets both D120's target and D121's.

#### What does not hold, and the guesses

- **The walls carry the defence, and the guard comes late.** At 30 materials the stores never hold a guard's price above the reserve in time, so the scout meets Defences alone in all six runs and the week-2 raid in four. The walls hold every time.
- **The week-2 raid hurts a rushed player, but only a little (D136).** It costs one Defences level, worth 2 materials and at most about 6 hours of a crew, back within 1 h 19 to 1 d 5 h; there is no siege and no plunder, and a rushed run's module levels at day 14 move by at most one. It is accepted for stage A (D137); how hard a raid hurts is retuned with scale in B (D123).
- **How the model plays D136 where the rules are silent (a guess):** the die is not thrown, as before; and a Defences build under way when the walls lose a level carries on and raises them one level from where they now stand (normal and busy rushed, at the week-2 raid).
- **How the game plays it (ADR-032):** a Defences build under way when the walls lose a level is canceled with D126's refund, so the queue's next build is always the next level of what stands. The model's figures for that case, normal and busy rushed at the week-2 raid, are off by that level's rebuild time.
- **The rushed charter lands on day 8, not in week 1.** It is no later than day 8, so D132 does not retune research costs.
- **Busy visits are long.** A busy player meets 3.8 to 4.5 decisions a visit on average, and up to 10. That is still under 10 minutes, but more than 3 decisions a visit. It is the price of a stream that outlasts the busy player's gaps (D121).
- **Keen visits are still often empty.** In week 2, 16 and 17 of 54 keen visits have no decision (rushed, balanced). That is accepted by D121: extra visits are for pleasure.
- **Materials are nearly three times Arden's.** The rate is 26 to 28 a day by day 14, against Arden Home's 10. It is not retuned now (D123).
- **The reserve is short of D45's week in week 1.**
  - Command's store holds 25 days of starting output.
  - Its reserve of 30 is only 5 days at 6 a day, and 3 days once Mine 4 stands.
  - The model builds a Depot only when the store is nearly full.
  - With Depot 6 on both moons, the reserve is about 13 days of day-14 output.
- **The guesses** (every chosen figure is a guess; these are the ones the results lean on):
  - the curve's two ratios;
  - Mine and Ice works output;
  - the 12-hour, 30-material guard ship (D130);
  - Command's crews and queue slots;
  - the three-above-Command level rule;
  - the research times;
  - the opportunities' rate, mix, expiries, costs and gains;
  - the scout's one point (D134) and the week-2 raid's two points;
  - the taps per decision and seconds per visit;
  - the layout's distances;
  - the greedy player itself, which takes every opportunity it can use and does not plan ahead.

#### Stage B's figures and what the model shows (SB.1)

**Set by the owner on 9 December 2026 on this run (D212 to D217); the rest provisional. Nothing here changes `Tuning.h` or the game.** `Model.py --stage b` plays A's six runs on to the end of day 28 (D212) with B's rules, from `Tools/OverhaulTuning/StageB.py`; stage A's output is unchanged. Its README says how the colony, the governor and the player are played, and which rules are guesses. Every figure below is measured by that command unless it is marked chosen or set.

**Set by the owner:**

| Decision | Value | On what SB.1 measured |
|---|---|---|
| D212: B's span | to the end of day 28; weeks 2 and 3 judged by D141, week 4 measured and not judged; G1B's colony founded by day 28 | Run to day 21, the founding fell between day 19 and day 21 in four runs of six and not at all in two, so the colony was governed for at most 2 days. To day 28, all six found by 09:03 on day 23. |
| D213: B's raid on the colony (D150) | strength 1, launched at 10:00 on day 24 from the raiders' base, landing at 22:38 on day 26 | Strength 1 is the only one that meets D150 as written: against nothing, siege and sack; against Defences 1 or one guard, it holds. At strength 2 a guard alone is besieged. Launched on day 24 it meets a colony at least 3 days old in every run. |
| D214: the Mine curve (D153) | flatter: 6, 8, 9, 10, 11, 12, 13, 14 materials a day for Mine 1 to 8, from B's build | A's curve gave 28 and 32 a day at home by day 28 (rushed, balanced); this gives 24 and 26; the flat option 18 and 20. Arden Home's is 10. |
| D215: a flight between groups for a hull of no strength | charged as one point: strength × delta-v ÷ 910,000 m/s, 1.1 propellant a freighter or settler to Marrow at 0.3 g, 2.1 a guard at 1 g | D45's "no journey is free". The game has charged it so on every flight since SA.3; what SB.4 added is the haul's flight (ADR-057, D241). |
| D216: what the supply rule keeps (D148) | days of the region's own output of each good, never under the store's reserve | A colony that uses no materials would keep none of them by its use. |
| D217: where an empty freighter waits | it returns to the region it was sent from | — |

**Chosen (each a guess):**

| Figure | Value | Why |
|---|---|---|
| Freighter | Shipyard 3 and Freighter; 20/5, 8 h; 30 units of cargo at 0.3 g | Cargo and thrust are Arden's convoy's (`CONVOY_LOAD_UNITS`, `FREIGHTER_THRUST_MILLI_G`). Cheaper than a guard ship, since it fights nothing. 4 d 1 h to Marrow. |
| The colony's start (D146) | Command 1; a cargo of 40/16 from home, paid when the settler is sent | It must clear the colony's reserve of 30/15, or the governor can build nothing: 30/16 never builds a Mine in the rushed run (measured). 40/16 founds earlier than 40/20 or 50/25, because the founding waits on propellant (below). |
| The plan | grow; project Mine 3; keep 2 days, send the rest home; the governor looks every hour | — |
| The home's rule | keep 4 days, send the rest to the colony, set once a colony and a freighter exist | — |

**What the model shows, with the owner's settings:**

| Check | Result |
|---|---|
| The founding at Marrow (D144) | **Between 23:03 on day 19 and 09:03 on day 23 in every run**, not D144's worked "around day 14 rushed, day 17 normally", which assumed the settler leaves at the charter. It leaves 2 d 8 h to 9 d 8 h after it, waiting on propellant: the settler costs 10 and its send 17.1, and home holds 1 to 15 above its reserve through week 2 (normal pattern). The rushed charter, on day 8, founds no earlier than the balanced one, on day 11: at the charter its home has Ice works 2 and 1 against 4 and 3, and makes 3 propellant a day against 5. The flight and founding are then 6 d 1 h. |
| How long the colony is governed inside B | 5 d 15 h (normal rushed) to 9 d 1 h (keen balanced), to the end of day 28. By day 28 a colony has 17 to 23 module levels and makes 10 to 12 materials and 4 to 5 propellant a day. |
| Convoys (SB.4) | **One lands inside B, in one run of six** (keen balanced, home to Marrow, landing at 19:54 on day 28). The freighter is built between 06:00 on day 16 and 16:00 on day 19, and a flight is 4 d 1 h. Home never fills a store after day 8, so the home's rule ships almost nothing; the colony's governor spends what lies above the keep as it comes, so the colony ships nothing. Convoys are built in B and barely played in it. |
| The governor's requests (D114) | 7 to 9 a run: project changes, a refused second founding, and reinforcements, asked in every run. A guard lands before the raid in the four keen and normal runs; in the two busy runs, whose visits are 12 hours apart, after it. |
| B's raid on the colony (D150, D213) | **Every colony holds.** Five refuse battle, against Defences 1 to 4 with a guard or without; busy rushed's holds on Defences 1 and loses it. The governor digs in by itself: it asks for Defences as its project on sighting the raid, and Defences levels cost 2 materials. At strength 2 the normal colonies still hold, the balanced one losing its guard; strength 3 besieges the normal balanced colony. So a played colony is never sacked: the sack D150 describes is what happens to one neither dug in nor reinforced, which the governor does not leave it. A sack would take little, about 0.6 materials and 1.3 propellant (measured with an early launch, which lands before some foundings), since a colony's stores sit near its reserve; its harm is the week without output. |
| What the colony costs at home | **The player's saving rule, strict in the model, freezes home from the charter to the send.** Home's module levels on day 14 are 23 (rushed) and 31 (balanced) on the normal pattern, against A's 52 and 52, and 55 and 63 on day 28. Busy rushed, building the settler ahead from day 5, has no walls left for the week-2 raid and is besieged on day 11. A real player would spread its spending; the figures are an upper bound on the cost. |
| Empty visits, D141's measure and D158's ceiling of 1 in 5 | **Within it.** Normal: weeks 2, 3 and 4, 3, 2 and 2 of 28 (rushed) and 5, 1 and 2 of 28 (balanced). Keen: 15 to 20 of 49 (D121 accepts these). Busy: none. |
| Decisions a visit, and the longest (D10) | Normal weeks 3 and 4: a mean of 1.5 to 2.1, at most 7. The longest visit of any run is about 5.6 minutes, 8 decisions (busy rushed, week 3): under 10. |
| Upkeep (D161) | Changes no check; only the keen balanced convoy's load moves, by a unit. D161 stands: upkeep stays out of B. |
| Tessaly beside it (D144) | The same settler, sent when the first Marrow send was, founds on day 47. Past B, as D144 said. |
| D154 as it stood, for comparison | Run to day 21 with the raid launched on day 19, normal rushed and busy balanced found nothing by day 21, and no colony is governed for more than 2 days. |

**What stays open.** The sack D150 describes does not happen to a played colony, since its governor digs in by itself; G1B shows whether players see the raid as a threat or a formality, and its logs are read for who was away between day 24 and day 26 (D267). Until G1B closes the raid stands as D150 and D213 have it. A governor that takes a request for Defences left unanswered for twelve hours was placed after G1B (D267); the owner took it up before, on 22 December 2026, and it is built (D431, `Stage-A.md` 2.3). And B builds convoys that one run of six lands: whether the freighter, its research and the supply rules earn their place in B, rather than after it, is worth reading off G1B's logs.

## 4. Open

Item 1 of the overhaul's open list, `Archive/Overhaul.md` section 4, moved here under its number.

1. **Levels, costs and times: tuned on G0.** Provisional tables, and a model's check of them, are in 3.1. What stays open is their tuning on G0, and the findings 3.1 lists as not holding. Scale against Arden is retuned in B (D123) by lowering the Mine curve's upper levels (D153), and how hard a raid hurts by B's raid on the colony (D150, after D136 and D137); both were set on SB.1's run (D213, D214).
