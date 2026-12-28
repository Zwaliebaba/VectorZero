# ADR-070 — The chamberlain's hints for stage B's firsts

Status: accepted, 11 December 2026: the owner took the drafts and the model's figures as they stand (D252, D253 and D254). SB.11 (D118): the charter, the first far report, the first request and the first convoy.

## Context

SA.7 (ADR-042) gave the chamberlain's hints: `CommonLogic::PendingHintsAt` reads them from the seat's view and its client's star system, holds no state of its own, and shows at most `MAX_SHOWN_HINTS` in `HintKind`'s order. Its rule is that every done condition reads only what never goes back, so a hint that has left the rail never returns, and a restored run shows the same hints.

Stage B's firsts break the obvious triggers of that rule:

- **A colony's outpost reading keeps only its latest report.** It has no first-heard time.
- **A fleet's ship reports describe the ships as they fly now.** Once the first freighter lands, the next one in flight would look like "the first".
- **Nothing in a run marks where stage B starts.** B continues A's run, whose sim time 0 is day 1 at 19:00.

## Decision

**Four kinds, after D184's**, in this order: FirstRequest, Charter, FirstFarReport, FirstConvoy. Two new points:
- `Request`: a request's sheet.
- `Outpost`: the planet screen of a base.

`ChamberlainHint` gains:
- the send's `errand`;
- `waiting`, where nothing is to be done but wait;
- the `request`;
- a landing time `at`;
- the goods a founding takes, or a cargo carries.

**"First" is anchored on the seat's own order records, which the view never erases.**
- **The far founding** is the seat's first SendShip with errand Found to a body in another group, not refused or lapsed.
- **The first cargo** is its first SendCargo.

**The charter and the first request wait `STAGE_B_FROM_DAYS` (7) into the run.** Stage A's week then keeps D184's hints alone. The newcomer test now asserts that no B kind is seen in A's first session.

**Charter (D90, D108).** Shown from the gate until the far founding is sent or a base in another group is heard of. Its steps use the client's own rules, so the hint never points at an order the run would refuse:
1. Reach's items in order (`REACH_RESEARCH`: settler, freighter, charter), skipping any researched, queued or sent. Each is checked with `ResearchRefusalFor`: below the Lab level its tier needs, the hint asks for the Lab; while that level is queued, or the item is refused for another reason, it waits.
2. While the charter is researched, a wait.
3. The Shipyard level a settler needs.
4. The settler:
   - built: Ship, then ShipQueue while it is in the queue;
   - docked: sent to found at the nearest body in another group with no base of the seat's, surveyed if any such is.
   
   While the home stores do not hold the founding's goods above their reserves (the flight's propellant and `COLONY_CARGO`), the Send waits. While they do not hold the settler's own cost (`ShipCost`), the Ship step waits too (amended 11 December 2026, below). No body is named in the engine or in fixed text. *Since D448 the engine names Marrow, below.*

**FirstFarReport (D93, D101).** Shown once the far founding's colony has reported. It goes when either happens first:
- the seat sends a SetPlan to the colony's region;
- `FIRST_FAR_REPORT_HINT_SUMMARIES` (2) daily summaries pass after the founding. The founding time is the settler's flight, planned from when the order landed, plus `FOUND_BUILD_DAYS`.

It points at the colony's planet screen, where SB.9's plan stands.

**FirstRequest (D114, D243).** The earliest request heard, until it is answered or a later one is heard. Its text does not depend on the request's kind. A tap lands where the request's rail item does (`RequestJump`, ADR-069): a project on its colony's screen.

**FirstConvoy (SB.6, D148).** Shown from the seat's first SendCargo until it lands. The landing is the freighter's flight, planned from its base to the cargo's body from when the order landed. It points at the planet screen of the base it lands at.

## What it forecloses

- **Convoys the governors run themselves under the supply rule leave the seat no record, and are not hinted.**
- **The gate is a time, not an event.** `STAGE_B_FROM_DAYS` is where stage B starts in a run; if the owner ever marks stage B's start in the run itself, the gate should read that instead.
- **The first far report's hint does not come back** if the colony is lost: the colony's reading stays in the view.

## The owner's answers

The owner's choices of 11 December 2026:
- **The gate** is a week after the start (D252). Splint comes only from stage B (D248), so its found request never falls in A's week.
- **The far report's hint** leaves two summaries after the founding if the plan is never set (D253).
- **Convoys the governors run themselves** are not hinted (D254).
- **The texts** in `GameApp/ChamberlainRail.cpp` stand as drafted.

## Amended, 11 December 2026: the settler's build waits for its goods, read to now

The day-28 run of a newcomer on the hints found two places where the charter pointed at an order the run refused, against its own rule:

- **The Ship step had no wait for goods.** It pointed at building a settler whenever none was queued or docked, so a home short of the settler's 10 propellant above its reserve had its build refused as `GoodsShort` at every visit, from day 13 to day 27 of that run. The step now waits while home's stores do not hold `ShipCost(Settler)` above their reserves.
- **The Send step read the stores as reported.** A base at home reports when something changes there, not every day, and in that run the home report stood unchanged for up to nine days while its stores rose. Both waits now read each store carried from its report to now at its rate, never past its limit, as the base view does (`BaseFeed::StoreAt`), in `HomeHolds`.

**Tests.** `StageBHintTests`' `TheCharterWaitsForGoodsCarriedToNow`: with 5 propellant above the reserve, rising 3 a day, the settler's build waits and is due two days on; docked, its send waits, and ten days on it is due. Two mutations fail it: the Ship step's wait removed, and the stores read as reported.

These change only what the hint shows. The run's outcome in that run did not change: the newcomer still founded nothing by day 28, for want of propellant and after a sack on day 11, which is the owner's to weigh.

## Amended, 12 December 2026: the Shield, the hardened shield, the Ice Works, and the first request

The day-28 run of a newcomer on the hints (`ANewcomerOnTheHintsFoundsAColonyByDayTwentyEight`) still founded nothing. The amendment above put the failure down to a sack on day 11, and that was wrong. The log shows Cradle "besieged since" the day-3 scout's arrival, on day 5 at 09:42. The siege ended exactly seven days later, on day 12, and the base made nothing until day 19. Stage A's hints had never raised the Shield, and B's hints could not reach a siege begun in A's week. The owner decided four changes on 12 December 2026 (D261).

**Shield (new kind, after OldLight).** Pending from the first threat heard, until the seat sends a Shield build or the level stands or is queued:
- It points at Shield 1, which needs no research (D133).
- It takes no site (D131): `SiteFor` gives `NO_SITE` for a module that takes none, and the rail jumps to the walls' sheet (`WALLS`), as a tap on the walls does.
- The done condition reads the order, so a fight that takes the level down (D136) does not bring it back.

The owner's reading is that it comes after Threat and OldLight, which hold the rail's two places. Placed ahead of OldLight, a Shield build would retire OldLight unseen, since OldLight leaves on any order the seat sends. So it is on the rail:
- at once for a seat that answers the threat, which takes both away;
- for a seat that does not answer, once doctrine applies at the act-by, about 15 h before the scout lands in the run.

**DugIn (new kind, before FirstRequest), from stage B.** It hardens the Shield for the raid after the scout. Its steps, in order:
1. Shield 1, while none stands or is queued.
2. The Guard branch's research in order (`DUG_IN_RESEARCH`: guard ship, then Hardened shield), by the client's rules, as the charter walks Reach. The research goes on while Shield 1 rises.
3. Shield up to `DUG_IN_DEFENSES_LEVEL` (2).

Why Shield 2 and no guard ship (`CommonLogic::Fight`, D135, D136):
- A raid of two points against Shield 2 alone is two against two. Each side loses a point, and the walls, there first, hold the tie whatever the die.
- A guard with Shield 1 also counts two. The raider fights at 3:2, the guard's one point takes the loss, and with no ship left its dug-in point counts nothing.

When it leaves, and why it never comes back:
- It leaves once Hardened shield is researched and Shield 2 *stands*, or once the second threat heard at home has *ended*.
- The standing level is read, not the queued one, because a CancelBuild can take back a queued level but not a standing one.
- A threat ends when the raid fights or turns away. At home no light is crossed, so the base's report of a level lost in that fight is heard at the same moment; in the run both came at day 11, 09:58:10.876.
- A threat that is answered is not yet met: doctrine applies at the act-by, about 15 h before the raid lands in the run.

**The charter's levels go through the rules of the queue.** `NextLevel` asks `RefusalFor` what a level needs first:
- Command, where Command's level gates it, or where no site is free for what it needs;
- a Habitat on a free site, where its staff do not fit;
- each of these is a wait while its own level is queued.

The run had found the charter pointing at Lab 3 at every visit from day 13, each order refused on landing as `StaffShort`. The dug-in and Shield hints use the same step.

**The charter raises the Ice Works while it waits.** Whenever its step is a wait (research under way, a level rising, the stores short of the settler or its send), and the Ice Works stand below `CHARTER_ICE_WORKS_LEVEL` (4), it points at their next level instead, unless that level is itself rising. Each level costs 2 materials, and home's materials stood idle near their limit through week 2.

**FirstRequest leaves once the seat answers any request.** A later request no longer retires it. In the run, three requests were heard between two visits, and the first was retired before any visit saw it.

**Measured** on the day-28 run in the shim, at main's code with this change. The bench does only what the shown hints point at, and never answers a threat:

| Event | Before this change | With it |
|---|---|---|
| Shield 1 | never built before the scout | stands on day 4 at 20:54 |
| The scout, day 5 at 09:42 | besieges Cradle until day 12; output resumes on day 19 | destroyed at the Shield, which drops to 0 |
| Shield 1 again, Hardened shield, Shield 2 | none | day 8 at 20:54; day 10 at 08:00; day 10 at 10:20 |
| The raid, day 11 at 09:58 | none to meet (already besieged) | fights the Shield, goes home with 1 of its 2 points |
| Charter researched; settler built | none | day 14 at 08:00; day 14 at 19:00 |
| The colony at Marrow | not founded | founded on day 22 at 20:23; nine request answers logged |

With the Shield hint removed and the rest kept, no colony is founded by day 28.

Ice Works targets compared:
- **4:** founds on day 22 at 20:23, and the colony holds B's raid on day 26.
- **2 and 3:** both found on day 25 at 13:55, with five request answers logged; the colony is besieged on day 26 at 21:59.

The gate's assertions pass at all three. The owner's 4 buys three days and a colony that holds.

**Tests.**
- `StageBHintTests`:
  - `TheFirstThreatBringsTheShieldUntilItsBuildIsSent`;
  - `TheShieldFollowsTheThreatAndItsOldLightOnTheRail`;
  - `TheShieldIsHardenedForTheRaidAfterTheScout`;
  - `TheRaidMetEndsTheHardenedShield`;
  - `TheCharterRaisesTheIceWorksWhileItWaits`;
  - `TheCharterRaisesWhatTheLabNeedsFirst`;
  - `TheFirstRequestLeavesOnceARequestIsAnswered` (which replaces `...AnsweredOrOvertaken`).
- `BaseViewTests`:
  - `TheShieldHintsSayWhatEachStepIsFor`;
  - `AShieldHintsJumpOpensTheWallsSheet`.
- The hand-built bench now starts every module on no site, as a real state does, with the Ice Works at the charter's level.

Mutations, each failing at least one test:
- the Shield hint removed (the day-28 gate fails too);
- the raid met on its answer as well as its end;
- the Ice Works step removed (the gate fails too);
- the rules-of-the-queue step removed (the gate fails too);
- the old "overtaken" rule restored;
- a site given to the Shield;
- the Shield's done read from the level alone;
- the Shield's jump sent to the queue.

Lowering the Ice Works target to 2 fails nothing, as measured above.

## Amended, 28 December 2026: the charter hint names Marrow (D448)

From stage B, Splint and Marrow took turns as the nearest body by Splint's phase round Marrow (ADR-063), so the hint could send the player's first colony to the smaller of the two. By the owner's choice `FoundTarget` returns Marrow while it lies outside the home's group, the seat has no base there and the seat does not know it as a raid source. Otherwise the old rule stands: the nearest, surveyed first. The Send's goods follow ADR-055's amendment: no cargo when it is aboard, and no flight for a settler docked at the site. `StageBHintTests`' `TheCharterNamesMarrowAndNotSplint` holds it over 28 days in steps of 6 hours, with Splint alone surveyed.
