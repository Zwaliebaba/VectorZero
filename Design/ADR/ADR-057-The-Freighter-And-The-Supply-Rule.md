# ADR-057 — The freighter and the supply rule

Status: accepted for review, 11 December 2026. SB.4, the freighter and convoys between groups (D21, D45, D148, D215, D216, D217), with the readings the owner adopted from the stage-B model on 11 December 2026 (D241).

## Context

SB.3 (ADR-055) made the colony and SB.5 (ADR-056) its plan, whose supply rule names where the surplus goes but ships nothing. D148 makes the supply rule one per region, "keep so many days, send the rest to" a region: D45's policy for a full store, which D127 deferred to B. D216 says what the keep counts, D217 where an empty freighter goes, and D215 what a hull of no strength pays for a flight. D108 puts the freighter at Shipyard 3, once Freighter is researched.

Stage A has the parts this acts through. ADR-011's `Convoy` carries one good between two settlements, met only at the ends of its flight, with event kinds 16 to 18. ADR-032 gives the ship kinds, the Shipyard and its berths. ADR-034 gives the order pattern. The stage-B model (`Tools/OverhaulTuning/StageB.py`) runs a freighter as one full load from home to the colony, after which it flies home empty and waits there for the home rule.

## Decision

**The freighter is a ship kind.** `ShipKind::Freighter` is 4 (`SHIP_KIND_COUNT` 5). `FREIGHTER_SHIP` in `Tuning.h` gives Shipyard 3, 20 materials and 5 propellant, eight hours to build, no strength, and the freighter's thrust of 0.3 g (`FREIGHTER_THRUST_MILLI_G`). The cost and the build time are the model's guesses (D241). A `static_assert` ties its Shipyard level to `SHIPYARD_LEVEL_NEEDING_FREIGHTER`, and `ResearchNeededFor` names Freighter. The base view offers it as the fourth ship.

**The supply rule.** `SupplyRule` (`Supply.h`) holds a region, its days and `sendTo`. A colony's rule is its plan's (ADR-056). Any other region's rule is set by `OrderKind::SetSupplyRule` (20; `ORDER_KIND_COUNT` 21), which carries its days and `sendTo` in the plan's fields and borrows the same places on disk as `SetPlan`, so no order's bytes move. `World::Draft` refuses days that are not in `SUPPLY_KEEP_DAYS_CHOICES`. When the order lands, `Governor::Carry` hands it to `Universe::SetSupplyRule`. The order lapses at a colony, whose plan carries its rule, and for a `sendTo` that is not another region of the same empire. `Universe::SupplyRuleOf` answers for both kinds of region.

**The keep is one function.** `Universe::KeepTenths(region, good, days)` is `max(reserve, days × output per day)`. The output is gross, summed over the region's outposts' built Mine and Ice works (D216). The governor's `BuildByPlan` now calls it in place of its own lambda; at a colony, with one outpost, the result is the same.

**A haul.** A freighter docked at its base, under its base region's rule, loads a full cargo of `CONVOY_LOAD_UNITS` (30) of what lies above the keep, materials first and then propellant (`Universe::LoadFreighter`). Its flight is paid at once, from above the propellant's keep, by `ShipFlightChargeTenths`, which charges a hull of no strength as one point. It leaves only if both the full load and the flight are paid. It never leaves while its settlement stands to or has an enemy docked there. Each good it carries is one ADR-011 convoy from its base to `sendTo`'s settlement. Each convoy is added and departed in the same moment, so its cargo is taken before anything else at that time can spend it. A `Haul` records the ship and its first convoy and count (one or two), and the ship's state becomes `ShipState::Hauling` (4).

**Its next step comes from the last landing.** When the last convoy of a haul lands, the haul ends and the freighter docks where the convoys landed. Away from its base it then flies home empty by `SendShip` with the `Move` errand, which its base region pays for. At its base it loads again if the rule finds a full load. A freighter loads only at its base. This follows D217's "returns, empty". The model's freighter instead carries the colony's surplus home when there is a full load of it; D241 lists that difference with the others. Its arrival home with `Move` calls the same step.

**When the rule looks.** A region with a rule is looked at every `GOVERNOR_LOOKS_EVERY_MINUTES` (60), by event kind 29 as a colony is. `SetSupplyRule` schedules the first look for a region that had no rule. Each look calls `BuildByPlan`, which does nothing outside a colony, and then serves the freighters docked there. A rule that lands serves them at once. `Universe::IsConsistent` now requires exactly one pending look for every colony and every region with a rule, and none for any other region.

**What the seat sees.** A hauling freighter is reported to its base as `Flying`, with its first convoy's origin, destination and arrival, so A's ships strip draws it under way.

**The save.** The trailing section of format 14 that SB.3 began now holds four counted lists: colonies, settlers under the charter, supply rules (8 bytes each) and hauls (9 bytes each). It is still written only when one of them holds something. A save written since SB.3 with a colony in it no longer reads. No such save has left the repository, so ADR-006's rule for extending format 14 in place holds. A save without any of the four is unchanged, byte for byte. A loaded haul is checked by `IsConsistent`: its ship is a hauling freighter, its convoys are in range with one still in flight, its empire matches, no ship has two hauls, and every hauling ship has one.

**D215 was already built.** `ShipFlightChargeTenths` has charged `max(1, strength)` points since SA.3 (`git blame` dates the line to 7 December 2026, two days before D215). A settler's and a survey ship's flights between groups already paid as one point. D215's "the game charges it nothing today" and MvpPlan's "free in A" did not describe the code. What SB.4 adds under D215 is the haul's flight.

## Where it differs from the model

`StageB.py`'s freighter is the model this follows, and the code departs from it in five places, all listed in D241 as readings of mine rather than the model's:
- It loads only at its base, by D217, where the model loads the colony's surplus for the return leg.
- Its flight is paid from above the propellant's keep, where the model pays it whatever the keep.
- The empty flight home is paid by the base, where the model charges the colony.
- It is looked at hourly and on events, where the model ticks every minute.
- A freighter whose cargo is raided where it lands survives and flies home. The model has no raid on a convoy.

## Measured

In `SupplyTests`' layout, a haul from Halla to Vesper Works at 0.3 g flew 194 hours, about eight days. This was measured by printing the convoy's arrival in a probe test, since removed, at the moment the rule landed, 257 hours into the run. The time varies with the bodies' places. Over the following week, the home store with no rule reached its limit of 150 materials, while the store under the rule did not.

## Tests

- **`GameLogicTests`' `SupplyTests` (new, 5 tests).**
  - The freighter is refused as not researched until Freighter is, and then as `ShipyardTooLow` below Shipyard 3. At Shipyard 3 it is ordered, paid and built.
  - Home's rule lands as it is sent, since the seat is at home. The docked freighter loads 30 materials, the propellant for its flight is paid at home, and its convoy lands exactly 30 materials in the colony's store at its arrival. Empty, the freighter flies home with `Move`, and on arrival loads again.
  - Two games alike but for the rule: a week on, the one with no rule is full at its limit and its freighter has not moved. The ruled one is not full, and its store plus the cargo under way is more than the full one's.
  - A save mid-haul loads consistent and byte-identical, keeps its rule and its haul, and plays on to the same bytes a day after the landing.
  - A rule sent to a colony, or one sending a region's surplus to itself, lapses. One keeping three days is not sent.
- **Changed:** `GameAppTests`' `BaseViewTests` now expects four ship offers, the fourth a freighter, which that test's outpost cannot build.

## What it forecloses

- A freighter loading anywhere but at its base.
- A partial load. A freighter waits for a full cargo, as the model's does.
- A freighter as one convoy carrying both goods. ADR-011's convoy carries one good, so a mixed load is two convoys.

## Not done here

- **Escort (D149)** is not gated or drawn. Convoy escort is ADR-012's Escort aim behind the Convoy escort research, and Arden's convoys escort today without that research. An empire with no research record escorts freely (D340), so the gate is for an empire that keeps one. *In `Plan.md` as A-17.*
- **No screen sets home's rule.** SB.9's planet screen sets the colony's plan. A control for a home region's rule has no task yet, so until one has, `SetSupplyRule` is reachable only from code. *Done since: see "Amended, 11 December 2026" below.*
- **The system map does not draw hauls.** SB.8 draws ships, freighters and convoys. *Done since: SB.8 (ADR-065).*
- **The return leg's propellant is paid at home** by `SendShip`, as every ship's flight is paid by its base. If home cannot pay it, the freighter waits at the colony, and the colony's next look tries again.

## Amended, 11 December 2026: home's rule from the planet screen

The gap above is closed on the client alone, with no change to the order, the save or the server (D259).

- **What the seat knows.** `PlaceView::SupplyRuleOf(region)` reads home's rule from the seat's own `SetSupplyRule` records, exactly as `PlanOf` reads a colony's plan from its `SetPlan` records: the last one heard taken is in force, a later one not yet heard of is sent, and one that lapsed changes neither. Both now share one walk, `PlaceView::KnownOf`. Unlike a colony, home has no rule until one is taken.
- **What the base view shows.** `BaseFeed` fills `BaseSnapshot::supply` at the home outpost (`OutpostState::atHome`), once the seat has heard of an outpost in another region, the colonies it may send to, each named for its outpost's body. The planet screen inside the system screen draws it as a last row of the ships panel, "Supply rule: none" or "Supply rule: keep 4 d", and only on home's screen. The panel grows by that row.
- **The sheet.** `SupplySheet` steps the days through `SUPPLY_KEEP_DAYS_CHOICES` and the colony through those known, and sends them as one rule through `BaseOrders::SetSupplyRule`, which submits `OrderKind::SetSupplyRule` to home's own region with the plan's other half at its defaults; `IsValidPlan` takes it. A first rule starts at 7 days. With nothing changed, nothing is sent. *The warning that a rule cannot be lifted went with the next amendment.*
- **A lapse is news.** A home rule the server refused is a rail item, "Your supply rule was not taken", once, as a refused plan is.

**Verified.** In the Linux shim, by the leader: `BaseFeedTests::HomesSupplyRuleIsKnownFromItsOrdersAndSentToItsRegion`, `BaseScreenTests::HomesSupplyRuleIsSetFromUnderItsShips` and `OnlyHomeShowsTheSupplyRule`, and `SupplyTests::TheSeatKnowsHomesRuleFromItsOrders`, which sends the rule through the universe and reads it back from the seat's view as sent, then taken, then standing after a lapse. Five mutations were each caught by one of them: the home-only gate in the feed, the home-only row on the screen, the panel's extra row, the view reading plans for rules, and the first rule's 7 days. The screen builds and is tested by its harness; it was not run on a device.

**Not done.** A rule cannot be lifted (D259 left that to the owner, who chose to allow it: see the next amendment). Another base of home's region does not show the rule, though the rule is the region's.

## Amended, 12 December 2026: a rule may be lifted

The owner decided that a supply rule can be lifted (D260). This amends "There is no off" in what the rule is.

- **The encoding.** A lift is a `SetSupplyRule` order whose `keepDays` is `SUPPLY_RULE_LIFTED_DAYS` (0). `IsValidSupplyRule` takes it, and is used wherever a supply-rule order or a rule is checked: `World::Submit`, `Order::Serialize` (writing and reading) and `SupplyRule::Serialize`. `IsValidPlan` still refuses 0, so a `SetPlan` and a colony's plan never take it. No byte moves: the days' field widens its range, as ADR-006's "What comes next" allows in place.
- **The rule stays listed.** `Universe::SetSupplyRule` keeps a lifted rule in `m_supplyRules` with 0 days, rather than removing it. A region's look is pending once for as long as its rule is listed (`IsConsistent`). A rule removed would leave its pending look behind, and a rule set again before that look fired would schedule a second. `Universe::IsLookedAt` says which regions are looked at: a colony's, and any with a rule listed, lifted or not.
- **`SupplyRuleOf` is the fail-safe.** It returns nothing for a lifted rule. `KeepTenths` with 0 days is the store's reserve alone, so a caller that read a lifted rule as a rule would ship *more* than any rule does. The freighters' loading, the only reader of a rule's days, goes through `SupplyRuleOf`.
- **A lift checks nothing but the region.** It is taken whatever region it names to send to, and keeps the one the rule named, so that a rule to a colony since lost can still be lifted. A lift for a region with no rule is taken, and changes nothing.
- **The seat.** `BaseFeed` reads a rule taken with 0 days as none in force, and one sent so as on its way to lift it. Home's line then reads "Supply rule: none · sent". The sheet offers "Lift the rule" while a rule is chosen, in force or on its way.

**Verified.** In the Linux shim, by the leader. The new tests:
- `SupplyTests::ALiftedRuleShipsNothingAndMayBeSetAgain`: lifting none changes nothing. A rule set and lifted at once ships its first load and then none, though its freighter is home and idle over the keep of a two-day rule. It saves and loads byte for byte. Set again, it ships, with one rule listed.
- `SupplyTests::OnlyARuleCarriesTheDaysThatLiftIt`.
- `BaseScreenTests::HomesSupplyRuleIsLifted`, and the lifted case added to `BaseFeedTests::HomesSupplyRuleIsKnownFromItsOrdersAndSentToItsRegion`.
- `HomesSupplyRuleIsSetFromUnderItsShips` no longer expects the warning, by the owner's decision.

Six mutations were each caught: `SupplyRuleOf` without the lifted gate; `SetPlan` taking 0 days at submit, or on writing; a lift that checks where it sends; the look stopping on a lift; and the feed showing a lifted rule as in force.
