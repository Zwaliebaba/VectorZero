# Vector:Zero: The Owner's Playtest of 8 December

**Status.** Section 2.17 of `Overhaul.md`, moved here whole on 18 December 2026 and kept under its number (D335), so that a section of `Overhaul.md` cited in the log, an ADR or a review and the same number here name the same text. `Overhaul.md` is archived as [Archive/Overhaul.md](../Archive/Overhaul.md), with a table of where each of its sections went, and no rule is read there. Where this text cites a section on another page, it names the page.

**How to read it.** Every statement is in one of the states of `Design/README.md` section 3. Where the owner gave a reason, it is written as **Why.** Where the owner chose without giving one, none is written; where the option chosen was the one recommended to the owner, the reason it was recommended is given as such, and it is not the owner's.

## 2.17 The owner's playtest, 8 December

The owner decided these while playtesting the first week on 8 December 2026.

**Decided (D185). Two planets never share an orbit, and Marrow gets its own.** *Superseded by D193, below, for Marrow and the raiders' base.* In the owner's words: "The two planets can never be in the same orbit. Planets have different orbits around a sun." Marrow moves to a circular orbit of its own, 0.6 AU outside Hollin's: 9.2 AU from Valen, in line with Hollin at the start of the run, as Tessaly already is. Until now it shared Hollin's orbit at 8.6 AU, 0.6 AU behind it, and the map drew the two on one orbit line. This amends D107's layout, as `Outpost-Modules.md` 3.1 and ADR-033 laid it out.

**B's figures stand.** Measured with the game's `MakeValen`:

| | Start | Day 7 | Day 21 |
|---|---|---|---|
| Hollin–Marrow | 0.600000 AU | 0.600014 AU | 0.600125 AU |
| Change | — | +2,100 km, +0.002% | +18,700 km, +0.021% |
| Light time | 4.990 min | 4.990 min | 4.991 min |

Hollin's period is 25.2 years and Marrow's 27.9, so their synodic period is 262 years.

**What moved:**

- **Flights to Marrow in the game,** measured with `PlanFlight` from Cradle on day 0, 7 and 14. They now match `Outpost-Modules.md` 3.1's still-target figures:

  | Thrust | Before | Now | `Outpost-Modules.md` 3.1 |
  |---|---|---|---|
  | 1 g | 2 d 4 h 34 | 2 d 5 h 08 | 2 d 5 h |
  | 0.3 g | 3 d 23 h 07 | 4 d 1 h 02 to 4 d 1 h 03 | 4 d 1 h |
  | 0.1 g | 6 d 18 h 23 | 7 d 0 h 09 to 7 d 0 h 13 | 7 d 0 h |

  Before, Marrow trailed Hollin and so came towards a ship sent from home. Now it moves across the line between them.
- **The way back from Marrow** at 1 g is 2 d 5 h 08, where it was 2 d 5 h 43.
- **The map.** Marrow has its own orbit line. The inner system is now framed out to the farthest orbit of a group that can be on the map, Marrow's 9.2 AU, with the same quarter to spare (ADR-040). A group whose orbit lies beyond the widest view round Hollin's orbit can only be pointed to at the edge, as Tessaly is. The Tessaly pointer's leader line is an obstacle that no body's label may cross. On a desktop Marrow is labelled. On a tablet its label had no room beside Hollin's; D191, below, decides it.

**Decided with D185: the raiders' base moves along Hollin's orbit.** Straight out from Valen, at 0.5 AU from Hollin, the base would sit 0.1 AU, or 50 light-seconds, from Marrow, where B's colony is founded. `Outpost-Modules.md` 3.1 fixes the base's distance and not its bearing, so it moves to 90°, ahead of Hollin along its orbit. That side is off the lines from Cradle to Marrow and to Veil, and of the two sides its raid flight is the closer to `Outpost-Modules.md` 3.1's 2 days. Measured with `BaseOrbit` and `PlanFlight`:

| | Start | Day 21 |
|---|---|---|
| Base–Hollin | 0.500000 AU | 0.499689 AU |
| Base–Cradle | 0.500002 AU | 0.499671 AU |
| Base–Marrow | 0.781025 AU | 0.788979 AU |

- A raid's flight to Cradle at 1 g is 1 d 23 h 56. The scout lands at 09:56 on day 5 and the raid of week 2 at 09:56 on day 11, 35 minutes earlier than at 0°. Both are seen at launch, two days ahead, by Command's 1 AU hard-burn reach, as before.
- Behind Hollin, at −90°, the flight would be 2 d 1 h 05.
- The base's own orbit is 8.6145 AU, 0.0145 AU outside Hollin's. The base is not a planet, and its orbit is not drawn.
- A save from before the change keeps the base where it was, because a lone group stores its orbit. That matters only once B begins, and B's lift of A's saves (SB.2) can re-place it. The format does not change for it now.

**What did not move:**

- `Outpost-Modules.md` 3.1's tables and `Tools/OverhaulTuning`: `Model.py` and `Model.py --tables` print the same output as before, because they use the straight-line 0.6 AU.
- D144's figures, which are `Outpost-Modules.md` 3.1's.
- The trader's dock times (D139), because the trader leaves from Veil.
- The scripted raids' strengths, launch times and warning (D122).

**Saves.** The save holds the system's kind, not its groups, and the loader rebuilds Valen with `MakeValen`. A first week already under way therefore takes Marrow's new orbit when it is loaded, and the format does not change.

**Decided (D186). The system map is tilted only.** The Tilted and Flat switch is removed from the system map's controls, which keep the framing menu, zoom and recenter. This amends D178. The owner gave no reason, so none is written.

**Decided (D187). Every zoom on the system map keeps the middle of the map fixed, in and out.** This covers the + and − buttons, the keys, the wheel and a pinch. The owner's report: zooming in kept what was in the middle, but zooming out did not, and the sun drifted towards the lower right.

**The cause.** The buttons and the keys already zoomed about the middle. The wheel and a pinch zoomed about the pointer, as the Desk's map does (S5.2). Zooming out about a pointer at the lower right draws everything towards it. Once the view reached D176's widest, one and a half times the inner system, each further notch still moved the centre as if the view had widened, and the screen then held the width about the moved centre. The view therefore slid on with nothing zooming: measured at 838, 1,611 and 2,385 pixels after successive notches on the tablet.

On the system map the wheel and a pinch now zoom about the middle. A pinch's two-finger drag still pans. At the widest the view stops, and the centre does not move. The Desk's map is unchanged.

**Decided (D190). D184's research step queues a second item.** It becomes: research the settler ship, and queue a second item, the guard ship. The Lab queues two (`Outpost-Modules.md` 3.1, research), and a waiting item counts as in flight (ADR-038). So at the standing-answer step, the survey ship's flight and the two items make three things in flight, as D50 asks. Without the second item, SA.7's scripted newcomer had two: every 8 to 21 minute build of the steps before had landed (ADR-042, measured). D184's order otherwise stands.

The guard ship is the second item because a newcomer at Lab 1 can afford any tier 1 item and none else, and every tier 1 item costs 3 materials and 2 propellant and takes 12 hours, so the furthest-out choice is a tie. The guard ship breaks it: it is what meets the day-3 scout (D130). It lands 24 hours after the Lab starts, on day 2: due tomorrow, not next week.

**Decided (D191). On a tablet, Marrow is labelled on the system map's inner system.** The owner asked that the room be made in this order, stopping at the first that works:

1. more places for the label;
2. Hollin's label yielding;
3. a smaller margin, derived.

The first works. On the system map, a body's label whose four places (right, left, above, below) are all taken now tries above, then below, once more, each moved on past the marks it would cover. On the tablet Marrow's label stands above its mark, clear of Hollin's planet and of the Tessaly pointer's box and leader line. The margin stays at a quarter. The Desk's map and the other users of the placer are unchanged. The phone stays as it was: on its narrow map Marrow's label is left off and its mark keeps its target.

**Decided: everything the game shows follows the right physics.** This is the owner's principle, given with D193, and a decision in its own right. **Amended (D328):** sound is an exception. The arrival's engine is heard from where it is, though in vacuum nothing would carry it (`Game/Sound.md`). **Amended (D355):** the arrival's burn is seen as a plume, the second exception (`Game/Station.md` section 5).

**Decided (D192). The survey ship goes on to Marrow.** After the survey at Veil, the next step sends the survey ship on from Veil to Marrow, for D50's "something next week", as `Outpost-Modules.md` 3.1's model has it. It does not hold up the first session: the standing answer and the three things in flight come before the Veil survey is heard.

Measured on main at a251b0c, after D193 made Marrow a distant moon of Hollin, with SA.7's scripted newcomer on the hosted first week:
- The Veil survey is heard, and the ship sent on, about 4 h 30 min into the run.
- The flight planner gives a flight of about 2 days 5 hours. The ship lands early on day 4, at 04:38 on Thursday with the run's 19:00 Monday start.

That is not next week. In D193's layout, Marrow is half the week out, not day 8 as in `Outpost-Modules.md` 3.1's model, which flew to an orbit of its own. And the first session's milestone row cannot name it, since the milestone is reached about an hour in, before the Veil survey is heard. The times are the planner's and move with the bodies (D195).

**Amended (D192, 8 December 2026). The first session's row names what follows the first survey.** The owner accepted Marrow on day 4. The `first-session` milestone row names the onward survey as conditional on the first: "then: survey ship on to Marrow, after Veil is heard". The next body is chosen by the hints' rule, the nearest body the seat has no survey of, so no body is named in the code. The milestone's timing is unchanged, about an hour in (ADR-038, ADR-042).

**Decided (D193). Hollin is a super-Jupiter, and Marrow and the raiders' base are its distant moons.** It supersedes D185 for both.

The problem it answers. The game moves groups on fixed circles with no gravity between them. Nothing goes wrong inside a run, and Hollin would catch the base only after about 92 years, but the physics is still wrong. A Saturn-mass Hollin at 8.6 AU has a Hill radius of 0.39 AU. The base, 0.5 AU from it, sits at 1.3 Hill radii, and Marrow, at 0.6 AU, sits at 1.5. Neither would stay.

- **Hollin's mass is 8 Jupiter masses.** That gives a Hill radius of 1.174 AU at 8.6 AU, well under the deuterium-burning limit of about 13 Jupiter masses.
- **Both moons are retrograde.** Distant moons stay bound to about 0.5 Hill radii prograde and about 0.7 retrograde (Hamilton and Burns 1991). Marrow sits at 0.511 Hill radii, 73% of the retrograde limit, and the base at 0.426, 61% of it.
- **The periods.** Marrow's period round Hollin is 5.32 years at 3.36 km/s, the base's 4.05 years at 3.68 km/s, and Hollin's round Valen 25.2 years.
- **The phases.** Marrow starts straight out from Valen, at 0°, and the base along Hollin's orbit, ahead of it, at 90°. The base stays well off the lines from Cradle to Marrow and to Veil, which both lie along 0°: over three weeks Marrow turns to −3.9° and the base to 84.9°.

Measured with the game's own system and flight planner:

| | Day 0 | Day 7 | Day 21 |
|---|---|---|---|
| Hollin–Marrow | 0.600000 AU | 0.600000 AU | 0.600000 AU |
| Cradle–Marrow | 0.601337 AU | 0.601337 AU | 0.601334 AU |
| Cradle–base | 0.500002 AU | 0.500042 AU | 0.500121 AU |
| Base–Marrow | 0.781025 AU | 0.778285 AU | 0.772776 AU |
| Survey ship to Marrow, 1 g | 2 d 5 h 08 | 2 d 5 h 07 | 2 d 5 h 05 |
| Settler to Marrow, 0.3 g (D144) | 4 d 1 h 01 | 4 d 0 h 58 | 4 d 0 h 52 |
| A raid to Cradle, 1 g | 1 d 23 h 56 | 1 d 23 h 56 | 1 d 23 h 56 |
| The trader, Veil to Cradle, 1 g (D139) | 3 h 32 | 3 h 32 | 3 h 32 |

- The scout leaves at 10:00 on day 3 and lands at 09:56 on day 5. The raid of week 2 leaves at 10:00 on day 9 and lands at 09:56 on day 11. Both are seen at launch, two days ahead, as before.
- Every distance-derived figure stands. Over three weeks the base–Marrow distance falls by 1.1%, and nothing else moves by more than 0.03%, or by more than 9 minutes of flight.
- **The model.** A moon is a group on a circle round another group's centre. ADR-044 records how, and amends ADR-004.
- **The map.** It draws Marrow's ring round Hollin. D186, D187 and D191 hold, and Marrow keeps its label on the tablet.
- **The save.** It names a lone group's parent: universe format 13. A format-12 save still loads; its raiders' base stays round Valen, where it was saved, until B's save lift (SB.2) re-places it.

**Decided (D189). The star looks natural and powerful, and the planets are lit from it.** In the owner's words: the planets look really nice, but the sun still looks like a kind of flat disk; make it look really natural and powerful.

The star on the system map is drawn by a pixel shader of its own, from noise, with no image:
- **Its surface** darkens toward the limb, as a real star's does, and reddens from white-yellow at the centre to deep orange at the edge.
- **Fine cells of granulation** boil slowly over it. Faint spots turn with it, and bright faculae show near the limb.
- **A corona** is added round it: a steep glow from the limb, and softer streamers that drift.
- **The star and its corona are the same size at every framing,** so the star still reads as the system's light zoomed out past Tessaly.
- **Labels near it sit on all but opaque plates,** so the corona never washes out their text.

**The planets are lit from it.**
- **On the map,** each planet's terminator faces the star where the star is drawn.
- **The outpost's planet** is lit from the star exactly as the map lights it, with no key light of its own: everything shown follows the right physics (D193). With Cradle in line with Valen it is half lit, its terminator across the middle of the disc. The star is never on the outpost's screen.

**The surface boils four times a second while the star is on the map, for a minute after the last touch, and then stands still,** so that the map can idle on a tablet's battery.

Like D181's planets, it is a placeholder until D173's art pass after G0. ADR-043 holds the engineering.

**Why.** The planets had a look the owner liked, and the star beside them did not. A lit sphere with fixed noise reads as a flat disc. A star reads as one by what a real one shows: its limb, its granulation, its corona.

**Set aside:**

- An image of the Sun, which R14's licensing would gate, and which D173 leaves to the art pass.
- A star that boils for as long as it is shown, which would keep the map from ever idling.

**Decided (D194). Cradle is an ice moon.** At 8.6 AU from a star of the Sun's mass, Cradle's equilibrium temperature is about 95 K, so open oceans are impossible. Cradle becomes an ice-shelled moon, like Europa: an ocean under the ice is kept liquid by Hollin's tides, and the colony lives under domes. The star and every distance stay as they are.

**How Cradle is drawn.** It has a palette of its own, the ice shell, distinct from Tessaly Reach's ice:
- bright water ice;
- long reddish-brown lineae that arc across the globe and cross one another;
- patches of chaos terrain, broken blocks of ice in darker refrozen brine;
- no clouds, and no air to glow at its limb or halo it.

**Every other body, checked against its temperature.** Each change follows the owner's principle (D193) that what is shown follows the right physics:

| Body | Palette | Temperature | Was drawn with | Now |
|---|---|---|---|---|
| Veil | Rust | about 95 K | white cloud over a third of it | a faint ochre haze; its rim of air stays |
| Marrow | Ash | about 95 K | a rim and a halo of air | no air: no rim, no halo |
| Tessaly Reach | Ice | about 42 K | white cloud | no cloud; a faint rim and halo of thin nitrogen haze |

A body named nowhere above takes one of the four cold palettes. Before, it could have taken the temperate one. The temperate palette is gone: no body of Valen could have it.

This amends D181's "land, ocean and cloud". ADR-041 holds the engineering.

**Amended (D296).** A base is a station in orbit round its body. Of Cradle's works, the Mine and the Ice works stand on the ice, and nothing else of the colony does (`Game/Station.md`).

**Why.** The owner asked that what is shown follow physics. An Earth-like moon at 8.6 AU breaks that more plainly than anything else on screen.

**Set aside:** a temperate Cradle warmed by Hollin, which no tide warms that much at the surface.

**Decided (D195). Cradle and Veil are real moons of Hollin.** The physics audit for the owner found that the fixed 400,000 km pair was the least physical thing in the game once Hollin was a super-Jupiter. At 200,000 km from its centre a real moon would circle it in 4.9 hours at 71 km/s, under 2.6 g, and inside the fluid Roche limit (audit item 1). That item is closed.

- **The orbits.** Cradle is on a prograde circle of 2.0 million km round Hollin's centre, with a period of 6.46 days at 22.5 km/s. Veil's circle is 2.4 million km, with a period of 8.49 days at 20.5 km/s.
- **The start.** Both start in conjunction on Hollin's sunward side, 400,000 km apart, as `Outpost-Modules.md` 3.1's pair was, and they are never closer. Every 27.0 days they are 4.4 million km apart on opposite sides.
- **They are well placed.**
  - Hollin's pull is 0.025 g at Cradle and 0.018 g at Veil, well under a ship's 1 g.
  - Both lie far outside Hollin's Roche limit. For an icy moon, such as D194 makes Cradle, the fluid limit is about 303,000 km and the rigid limit about 156,000 km. That takes Hollin's radius as about 1.1 Jupiter radii, typical for 8 Jupiter masses; the design gives it none.
  - Both lie deep in Hollin's stable zone, at about 0.011 and 0.014 of its Hill radius of 1.17 AU.
- **Hollin's own light.** At 8 Jupiter masses Hollin glows with its own heat: a few hundred kelvin, depending on its age, against the 95 K that Valen's light alone gives at 8.6 AU. It warms its moons a little, nowhere near liquid water at the surface, so D194's ice moon with an ocean under the ice stands.
- **Old saves.** A run saved before D195 keeps its Cradle and Veil fixed (ADR-044): the save names the system, and the earlier Valen keeps its own value.

**What moved, measured with the game's flight planner.** Before is D193's fixed pair; after is D195's moons.

| | Before, any day | After, day 0 | Day 7 | Day 21 |
|---|---|---|---|---|
| Cradle–Veil | 400,000 km | 400,000 km | 3,211,963 km | 2,845,586 km |
| Survey ship, Cradle→Veil, 1 g | 3 h 32 | 3 h 29 | 10 h 24 | 9 h 22 |
| Trader, Veil→Cradle, 1 g (D139) | 3 h 32 | 3 h 38 | 10 h 27 | 9 h 17 |
| Settler, Cradle→Veil, 0.3 g | 6 h 28 | 6 h 08 | 19 h 45 | 17 h 40 |
| Cradle→Veil, 0.1 g | 11 h 13 | 9 h 45 | 1 d 11 h 57 | 1 d 12 h 37 |
| Cradle–Marrow | 0.6013 AU | 0.6134 AU | 0.6115 AU | 0.5992 AU |
| Survey ship, Cradle→Marrow, 1 g | 2 d 5 h 08 to 2 d 5 h 05 | 2 d 5 h 43 | 2 d 5 h 38 | 2 d 5 h 04 |
| Settler, Cradle→Marrow, 0.3 g (D144) | 4 d 1 h 01 to 4 d 0 h 52 | 4 d 2 h 06 | 4 d 1 h 54 | 4 d 0 h 50 |
| Cradle–the raiders' base | 0.5000 to 0.5001 AU | 0.5002 AU | 0.5072 AU | 0.5133 AU |
| A raid, base→Cradle, 1 g | 1 d 23 h 56 | 2 d 0 h 32 | 2 d 0 h 19 | 1 d 23 h 39 |

- **Over the first three weeks:**
  - the trader's leg runs from 3 h 38, at the start, to 11 h 58 on day 12.9;
  - the settler's leg to Veil runs from 6 h 08 to 23 h 13;
  - a raid's flight runs from 1 d 23 h 17 to 2 d 0 h 35.
- **The scripted raids.** The scout leaves at 10:00 on day 3 and lands at 09:42 on day 5, with Cradle 0.5134 AU from the base at launch. The raid of week 2 leaves at 10:00 on day 9 and lands at 09:58 on day 11. Command's 1 AU hard-burn reach sees each at launch, with 4 minutes of light, so the two days of warning stand.
- **D184's first session barely moves.** The survey ship reaches Veil 3 minutes sooner, and the model's first session is otherwise unchanged.
- **D139's "within hours" holds:** 3 h 38 to 11 h 58.

**What the model shows, re-run.** `Model.py` flies Cradle and Veil as the game does (`Tables.py`'s `MoonFlightMinutes`), and `Outpost-Modules.md` 3.1's table changes as follows:

- Veil is founded early on day 5, at 01:33 to 04:56, where it was the night of day 4.
- The normal-balanced charter is researched at 04:00 on day 11, 9 h 30 later than before.
- **The normal-balanced run builds Defences 2, not 4, by the week-2 raid.** The later founding moves its builds. It meets the raid with a guard and 2 dug-in points: the raider loses a point and falls back, and the run loses its guard.
- Every other run's raids come out as before.

**The ships keep the velocity of the moon they leave** (ADR-044). A flight inside Hollin's group burns from rest to rest relative to that moon, not to Hollin, so the hop between two moons moving together is short. What it ignores is the velocity left to match on arrival: about 2 km/s near conjunction, and up to about 43 km/s at opposition, against peak speeds of 60 to 200 km/s at 1 g. That is within the stated idealisation below. Flights between groups still start at rest in Valen's frame.

**The stated physics model** (decided with D193's principle; audit items 3 to 7 and 11). These are the idealisations the game states openly. Everything else it shows follows the physics.

- **Flights are brachistochrones.** A ship burns to the midpoint, turns, and brakes, from rest to rest, on a straight line to where its target will be (D2). It ignores the gravity of Valen and Hollin on the way. That is about 1,200 to 15,000 km over a leg, under 0.01%, and Hollin's pull at Cradle and Veil is now 2% of a ship's thrust. It ignores the rocket equation: propellant is charged as strength times delta-v. It ignores the velocity left to match at arrival.
- **Light delay is exact for flat, slow space.** It is the retarded time to a moving receiver, iterated and rounded up to the millisecond. Nothing in the game moves faster than 0.3% of light.
- **A far place is drawn where its known orbit puts it now,** with what is on it as last reported. Its light would show it up to 78,000 km behind (Tessaly, 4.8 light-hours), which is invisible at the map's scale.
- **Orbits are circles.** Distant moons' real paths loop under the solar tide, by about 28,000 km over three weeks at Marrow (ADR-044).
- **Groups do not pull on one another.** Hollin would perturb Tessaly over centuries.
- **Map sizes are a convention ordered by true radius (D199).** Every disc is drawn from its body's true radius by one compressed, strictly increasing curve, so a larger body is always drawn larger, but not in true proportion: at true scale every moon would be invisible. Marks of ships and contacts are symbols. Labels sit where they fit. Nothing is computed from any of these sizes.
- **The system is flat for now.** Inclinations of 0 to 7° come after G1 (D59; GameDesign 3.4).

Audit item 9, Hollin's picture, is closed by D196.

**Decided (D196). Hollin is drawn as a banded super-Jupiter.** The audit under D194 found one more body drawn against its physics. When the system map draws the home group as one world, that world's mark drew the group's first body: Cradle, which until D194 was drawn as an Earth-like sphere. Hollin is a gas giant of about eight Jupiter masses (D193), and the mark now draws Hollin.

Hollin has a palette of its own:
- latitude bands of cream, tan and brown;
- band edges torn by turbulence and sheared along the bands;
- a few storm ovals, one large and reddish, the others small and pale;
- a strong limb darkening;
- no surface;
- a faint cream halo of its upper haze.

The developer's base view outside the system screen draws Hollin behind the moon the same way. Inside the system screen the outpost shows its body alone (D179), so Hollin is not drawn there.

ADR-041 holds the engineering.

**Why.** The group's mark stands for the group, and a group seen as one world from afar is seen as its giant.

**Decided (D197). The sun scales with the zoom, clamped.** In the owner's words, a sun of one size at every framing is "not nice": it should get smaller as the map zooms out. D189 had drawn it at a fixed 9 mm.

- **Its radius follows the map's scale.** It is 9 mm at the home framing, the inner system the map opens on. It halves when the view is twice as wide, and doubles when the view is half as wide.
- **It is clamped,** to a floor of 2 mm and a cap of 18 mm.
  - The cap was picked from the previews. One step of + from the inner system reaches it. At 24 mm the sun swamped a phone's map and crowded the tablet's labels.
  - In the system screen the map widens to at most 1.5 times the inner system (D176), so the sun is never smaller than 6 mm there. The floor binds only on the Desk's map, which zooms out further.
- **Its corona scales with it,** so the glow never dwarfs a small sun.
- **Everything that keeps clear of the sun uses the same size:** labels, marks and the room left round it.
- **Planet marks stay fixed in size.** That was not part of the request. *Superseded by D199, below: every disc is sized by true radius.*
- **The surface still boils** at four frames a second, as D189 has it.

ADR-043 holds the engineering.

**Why.** On a map whose scale changes, an object that keeps its size reads as part of the chrome, not the system. Clamping keeps the sun visible far out, and keeps it from crowding the map close in.

**Set aside:**

- Unclamped scaling, which loses the sun far out and floods the map close in.
- Scaling the planets too, which the owner did not ask for.

**Decided (D198). The defence module is called the Shield.** One name on every screen: "Shield" where none is built, "Shield 1", "Shield 2" and up once it is, and "A shield round the base, which fights on its own" as its description. The research that opens Shield 2 and up, Dug-in defences, is called Hardened shield. D54's "inside the walls" becomes "behind the shield", in what the player reads and in the design's prose; the rule is unchanged. Only text changes: the code keeps `ModuleKind::Defenses` and its `walls` fields, and the save and the logs' column names are as they were. The overhaul's decisions before D198 (D131 to D137, and `Outpost-Modules.md` section 3's measurements) keep "Defences", "the walls" and "Dug-in defences" as they were written; they mean the Shield and Hardened shield.

**Decided (D199). Map disc sizes are ordered by true radius.** The owner spotted the problem at the home framing. The map drew Marrow, a moon, about four times larger than Hollin, its primary of 8 Jupiter masses:
- Hollin was a group mark at a fixed 4.5 or 9 mm (D176).
- Marrow was a body disc of up to 22 mm, shrunk only to keep clear of its neighbours.
- D197's floor had the same flaw: a 2 mm sun would have been smaller than Hollin's 9 mm mark.

**Every body and the star has a true radius in the model.** These are proposed for the owner's review:

| Body | Radius | Why |
|---|---|---|
| Valen | 696,000 km | the Sun's, 1 solar radius |
| Hollin | 78,600 km | 1.1 Jupiter radii, typical of 8 Jupiter masses (D193, as D195's audit took it) |
| Veil | 2,500 km | Titan-class, large enough to hold the thin cold air that gives its haze (D194; Titan is 2,575 km) |
| Cradle | 1,700 km | a Europa-class ice shell over an ocean (D194; Europa is 1,561 km) |
| Tessaly Reach | 1,250 km | a Pluto-like dwarf at 42 K with a thin haze (Pluto is 1,188 km) |
| Marrow | 1,200 km | an airless captured moon on a distant retrograde orbit (D193; Triton, the largest such moon, is 1,353 km) |

The raiders' base, a small captured moon, would be about 250 km. It is not in the client's map of the system, so its radius is not modelled yet. Arden's bodies have none, and are drawn at a stand-in of 1,000 km.

**One rule sizes every disc,** the star's and every body's:
- It is a compressed, strictly increasing curve of the true radius: the radius to the power 0.3.
- That is multiplied by the map's zoom: the home framing's width over the view's, as D197 defined it.
- The result is softly capped at 18 mm.

Why 0.3. Valen is 8.9 times Hollin's radius and Hollin 46 times Cradle's. To the power 0.3 those become 1.9 and 3.2. So the sun reads clearly larger than the giant, and the giant clearly larger than its moons, and the moons are still seen. At the power 1, true proportion, a moon would be a hundredth of a millimetre.

**Sizes in millimetres at each zoom.** The zoom is 1 at the home framing. It is 0.67 at the system screen's widest, and 2 after one step of +. It is held between 0.2 and 6, and 6 is also where it sits for the home group's framing and closer.

| | far out (0.2) | widest (0.67) | home (1) | one step in (2) | close in (6) |
|---|---|---|---|---|---|
| Valen | 2.0 | 6.3 | 9.0 | 14.4 | 18.0 |
| Hollin | 1.0 | 3.4 | 5.0 | 9.3 | 16.9 |
| Veil | 0.4 | 1.2 | 1.8 | 3.6 | 9.8 |
| Cradle | 0.3 | 1.1 | 1.6 | 3.2 | 8.9 |
| Tessaly Reach | 0.3 | 1.0 | 1.5 | 2.9 | 8.2 |
| Marrow | 0.3 | 1.0 | 1.5 | 2.9 | 8.2 |

**The order always holds.**
- The floor is the zoom being held, not a floor on each disc. Far out every disc shrinks by the same factor, so no primary and moon are flattened to one size.
- The cap is a hyperbolic tangent, so two discs near it keep their order.

**This replaces the old size rules:**
- D176's fixed size for a group drawn as one world;
- D197's fixed planet marks;
- the shrinking of each body to keep clear of its neighbours.

**What the new rules do:**
- **A group with a modelled primary,** as Hollin, is drawn as one world only when all its moons are within a target of its centre. It is drawn there, at the primary's size.
- **Otherwise the primary is drawn at its centre,** and the moons apart round it.
- **Discs that meet keep their sizes.** On a phone, Cradle and Veil meet each other and Hollin's disc in the home group's framing. One factor applied to everything was set aside: Marrow sits close beside Hollin at the home framing, so it would have shrunk the sun there too.
- **Taps keep a target of at least half of 9 mm** whatever a disc's drawn size.
- **Labels and obstacles use the drawn sizes.**
- **On a phone the zoom is held to 2, not 6.** This is the owner's answer to the crowded Hollin group.
  - The phone's home-group framing also has half again as much room round the moons' rings.
  - Hollin, its moons and their labels then fit on the narrow map.
  - The far places' pointers at the edge keep clear of Hollin's disc, as they keep clear of the sun.
  - At the phone's held zoom Hollin is 9.3 mm, and Veil and Cradle are 3.6 and 3.2 mm.
  - Everywhere else the same rule applies.

ADR-043 and ADR-040 hold the engineering.

**Why.** A moon drawn larger than its giant reads as the giant. Sizes ordered by true radius keep what the map shows physically ordered, though not to scale.

**Set aside:**

- True scale, at which every moon is invisible.
- A floor on each disc, which flattens a giant and its moons to one size far out.
- Shrinking one body alone to make room.

**Decided (D201). The outpost screen's cues.** The owner chose these from options put to them on 8 December 2026:
- **LIVE** has a yellow dot that pulses slowly, from 35% to full on a 2-second sine; the word and the border are as they were.
- **The Shield's sign** is an energy dome, an arc over a short base line with a faint arc inside, in place of the battlements left from the walls.
- **The job being built** is plain to see: a ring twice as heavy over a dim track, its head a bright dot in a soft glow that pulses with LIVE, and the time it has left under its label ("Shipyard 2 · 1 h 7 min left"). A job that waits has no ring, only its place in the queue ("2nd").
- **A module that is not built**, the Shield on a fresh base, is a ghost: a dashed circle, its sign faint, a small "+" and its label muted, "Shield · not built". A tap opens the same sheet, with the build.
- **A store never leaves the top bar.** On a phone, 103.3 of 150 materials pushed the materials off it, leaving the propellant and the clock. Where both do not fit, each store loses its limit first, or else its word, then both, then its sign; its amount always stays.

ADR-041 holds the engineering.
