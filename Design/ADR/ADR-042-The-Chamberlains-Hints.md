# ADR-042 — The chamberlain's hints

Status: accepted for review, 8 December 2026; amended 14 December 2026 (D283, where a hint lands; and D288, the story's premise). SA.7 (`MvpPlan.md`). It builds D118's hints over D184's first session, as D190 and D192 amend it, in the hint style D182 gave the rail (ADR-041).

## Context

D118 says stage A teaches through the chamberlain's first-encounter hints, as cards on the rail: the first build, research, old light and threat. D184 sets the first session out step by step. D182 gave hints their own style on the rail, kept out of the count of decisions, and moved the one nudge the rail had, what to build on the free sites (D106), into it.

The brief for SA.7 asked for these things:
- Each hint fires once, on its trigger.
- Each leaves the rail when its done condition is met or overtaken.
- The hints survive save and restore.
- Never more than one or two are shown at once.
- A newcomer who does only what the hints point at reaches D50's first session.

Two things in the tree shaped the decision:
- **There was a hint store already:** GameApp's `Hints.h`, removed on 18 December 2026 as dead code (A-16, D341), held `Archive/Interface.md` 10.2's six first-encounter hints for the Ruler's Desk. It remembers the hints seen in `Hints.txt`, in the run folder and not in `Run.sav`. It is the client's, so a test in `GameLogicTests` cannot reach it.
- **The first week had no way to set a standing answer before a threat.** The answer sheet opens only on a situation. D184's standing answer is set on day 1, and the first unknown contact is heard on Tuesday evening.

## Decision

### The hints hold no state of their own

**`CommonLogic::ChamberlainHintsAt(view, system, now)` is the hint engine:** a pure function of the seat's view, the client's own map and the time. It returns the hints shown, at most `MAX_SHOWN_HINTS` (2), in `HintKind`'s order. Each hint carries what it points at (`HintPoint`):
- a module and its site;
- a ship to build, or a docked ship and where to send it;
- the Lab;
- a standing answer;
- a situation;
- a contact.

`PendingHintsAt` gives every hint due before the cut.

**Every trigger and every done condition reads only what never goes back,** so nothing needs to remember a hint:
- an order the seat has sent, which `PlaceView` keeps and the save keeps with it;
- a level the home outpost's report shows standing or queued;
- a situation once heard, or once applied or ended;
- a survey once heard, and an item once researched or queued in the seat's research report.

A hint that has left the rail cannot come back. A run restored from its save shows the same hints. Nothing new is saved: `Run.sav` keeps its frame, the universe keeps its format, and `Hints.txt` is not used.

An order refused or lapsed when it landed does not count, since it was never carried out. At home an order lands as it is sent, so the hint it would have done stays on the rail. Canceling a build does not bring its hint back: the order was sent.

### What is shown, and in what order

| Hint | Shown from | Done when |
|---|---|---|
| Threat (D118) | the first unknown contact inbound is heard | an answer or a standing answer sent since it opened; or its situation applied or ended |
| Old light (D118) | the same situation, when it names its contact | any order sent since it opened; or its situation ended |
| First build (D118, D184, D262) | the first report of the home outpost | a Shipyard sent, or standing or queued |
| Survey ship (D184) | the Shipyard stands | a survey ship sent to survey |
| Array (D184, D262) | the Shipyard is sent | an Array sent, or standing or queued |
| Lab (D184, D262) | the Array is sent and the Shipyard stands | a Lab sent, or standing or queued |
| Mine (D262) | the Lab is sent and the Array stands | Mine 2 sent, or standing or queued |
| Research (D118, D184, D190) | the Lab stands | a research order sent for the settler ship and one for the guard ship, or each queued or researched |
| Standing answer (D184) | the Lab stands | a standing answer sent |
| Survey ship, onward (D192) | the first survey is heard and the survey ship is docked again | a second survey send |

**The first build points at a Shipyard on the first free site** (D262; it pointed at Mine 2 first until then). It is the free-sites nudge of D106 and D182, made one of the chamberlain's: "Your first build: a Shipyard", then the Array's "Next: an Array on a free site". `BaseFeed` no longer makes a free-sites card.

**The survey ship points at the Shipyard until a survey ship stands docked, then at that ship.** It goes to the nearest body the seat has no survey of, measured from where the ship is docked: Veil from Cradle. While the ship builds, the hint says so, and a tap opens the Shipyard. A batch of parts in the queue is not a ship being built. A survey ship moved somewhere before it has surveyed anything is on its way: the hint says where to, waits, and a tap opens that place (27 December 2026; it said until then that the ship was being built). **Onward (D192),** by the same rule from where the ship is docked, Veil, it goes to Marrow. No body is named in the engine: the map's positions choose, so D195's moving moons change nothing here.

**The steps keep D184's order.** With two shown at a time, the next step comes on as one leaves, so the rail walks a newcomer through D184 in the owner's order.

**Old light and the threat come first while they stand,** above every step. They are what is happening now, and the steps can wait a visit. If the scout is heard while a newcomer is still part way through D184, the two of them take the rail's two places and push the steps off it until they leave, which an answer to the threat does for both. That is intended: a threat comes first.

### D184's order and D50's first session

**The `first-session` milestone fires at the first moment a standing answer has been sent and three things are in flight, in either order** (ADR-038, amended). A standing answer sent last, as D184 sets it, counts if three things are still in flight when it is sent.

**Measured: in D184's order, three things are not in flight when the standing answer is set.** This was measured on the hosted first week at 0c3c9b7, whose clock then read from 07:00, built for Linux. A scripted newcomer did what each shown hint pointed at, ten minutes at a time. The research hint was acted on by starting the research on the server directly, standing in for research orders. The steps went like this:
- Mine 2 and the Shipyard at 07:01.
- The survey ship and Array 1 at 07:31.
- The Lab at 07:41.
- The survey ship sent to Veil, and the settler ship's research, at 07:51.
- The standing answer at 08:01.

At 08:01 two things are in flight: the survey ship's flight, until 11:24, and the research, until 19:51. D184's builds take 8 to 21 minutes and one crew builds them one after the other, so every one has landed by then. A newcomer on the hints alone did not reach D50's first session. It was reported to the owner, not reordered.

**The owner's answer is D190:** the research step queues a second item, the guard ship, after the settler ship. The Lab queues two, and a waiting item is in flight (ADR-038), so at the standing-answer step the flight and the two items make three. The research hint asks for both, the settler ship first, and leaves once both are sent.

**Measured again, with research orders and D190,** on main at a251b0c, whose first week starts at 19:00 on Monday. The newcomer reaches the first session at +0d 01:01 (Mon 20:01). The milestone row's detail reads: "3 in flight; a standing answer set; Research: Settler ship, due in 11 h 50 min; Research: Guard ship, waiting; Survey ship flying to Veil, due in 3 h 22 min". `ChamberlainHintTests` logs the row on every run.

**D192's onward survey** comes after the first session, so the row cannot name it. Measured on the same run: the Veil survey is heard and the ship sent on to Marrow about 4 h 30 min in, and it lands about 2 days 5 hours later, early on day 4. That is this week, not next: `Game/Playtest-8-December.md` 2.17 records it under D192, and the owner accepted it. **D192, amended:** the milestone row names the onward survey as conditional, "then: survey ship on to Marrow, after Veil is heard". `GameLogic::OnwardSurvey` writes it while the survey ship flies to its first survey and none is heard, choosing the next body with `CommonLogic::NextSurveyTarget`, the hints' own rule, on the seat's map. The world's map is not used: it has bodies, such as the raiders' base, that the seat does not know.

### Amended, 12 December 2026: the dense first session (D262)

**The problem, as the owner played it.** On D184's order a player queued Mine 2 and a Shipyard at the start, and then had nothing to send for 29 minutes. Command 1 has one crew and two queue slots. Mine 2 takes 21 minutes and stood first, so the Shipyard, 8 minutes, stood only at about 0:30, and this ADR's table held the Array and the Lab until it did.

**The order is now a Shipyard, the Array, the Lab, Mine 2.** No figure of `Game/Outpost-Modules.md` 3.1 moves:
- The first build is a Shipyard alone.
- The Array follows it at once, as the queue's second, and is built when the Shipyard stands.
- The Lab is shown once the Shipyard stands, which frees a slot.
- Mine 2, a new hint kind, `HintKind::Mine`, after the Lab, is shown once the Lab is sent and the Array stands, which frees the next.

The survey ship, the research and the standing answer keep their rules. `PendingHintsAt` pushes the Mine hint after the Lab's and before the research's, and the rail shows them in that order, since `ChamberlainHintsAt` only cuts the list to two. `HintKind::Mine` sits after `Lab` in the enum, to keep it in the same order. The rail reads "Your first build: a Shipyard", "Next: an Array on a free site" ("One crew builds it once the Shipyard stands") and "Raise the Mine to level 2".

**The first opportunity is brought into the first session (ADR-033, amended).** It is not a hint: the rail's opportunity card offers it.

**Measured** on the hosted first week, on this branch from main at 84616eb, built for Linux. A scripted newcomer looks in every minute, does what each shown hint points at, and takes each opportunity the rail offers:

| Time | Sent |
|---|---|
| 19:01 | the Shipyard |
| 19:02 | the Array |
| 19:09 | the survey ship, and the Lab |
| 19:13 | the trader's offer of propellant, heard at 19:12 |
| 19:17 | Mine 2 |
| 19:25, 19:26 | the settler ship's research, then the guard ship's |
| 19:27 | the standing answer: the `first-session` milestone, "4 in flight" |
| 19:29 | the survey ship, to Veil |

The longest wait between two sends is 8 minutes, from 19:17 to 19:25, while the Lab builds. No order is refused or lapses.

**The same newcomer on D184's order and stream, as on main** (measured by putting main's hint rules and the stream's old first slot back on this branch): Mine 2 at 19:01, the Shipyard at 19:02, then nothing until 19:30, when the survey ship and the Array are sent. The Lab follows at 19:31, the research at 19:46 and 19:47, the standing answer at 19:48 and the survey ship at 19:50. The longest wait is 28 minutes. With the old order and only the opportunity brought forward, it is 17 minutes, from 19:13 to 19:30: the opportunity alone does not do it.

The newcomer of the older test, who looks in every ten minutes, logs the first session at 19:41 with Mine 2, the settler ship and the survey ship's flight in flight. The guard ship is sent at its next look. The day-28 run is unchanged: founded at Marrow on day 22 at 20:23, with 9 request rows.

### The research hint and research orders

The seat orders research with `StartResearch` (order kind 17, ADR-031's research orders). The research hint points at the Lab and names the item to queue next: the settler ship, then the guard ship (D190). Each is done by its order sent and not refused, or by the item researched.

### On the rail

**Flight and research times on a hint are the rules', not figures.** A send hint's line, "It flies … and lands …", is `CommonLogic::PlanFlight` from where the ship is docked to its target, now. A research hint's time is `CommonLogic::ResearchDuration`.

**Research is set in motion like a build, so the rail counts it.** `ResearchRailItems` puts each item of the Lab's queue under "coming up", with when it is researched and a jump to the Lab. "Next news" is then the soonest of builds, flights and research, where before it read "Nothing is due" while only research was under way. The system screen adds the home Lab's items to another outpost's rail too.

**`GameApp::ChamberlainRailItems` turns the shown hints into rail items** of `RailSection::Hint`. The system screen adds them with the seat's other items, the raids and the opportunities, so they are the seat's and carry no base's name. Each one's words are `HintRailItem`'s. A tap lands where it points:
- a site opens its sheet on the home base;
- the Shipyard opens its sheet, with its ships;
- `RailJump::Kind::Ship`, new, opens a docked ship's send sheet;
- `RailJump::Kind::Standing`, new, opens the standing answer alone;
- `RailJump::Kind::Answer` opens the threat's answer sheet;
- `RailJump::Kind::Map`, new, takes the system screen out to the map.

**A hint opens on the action it names (D283, C-04).** A hint whose point is a module carries it in `RailJump::module`. On a free site the sheet opens with that module chosen, so the first-build hint opens on the Shipyard and the Lab and Array hints on theirs. On a built Shipyard or Lab it opens on the Upgrade tab. A hint that names a body carries it in `RailJump::to`, and the send sheet lists that body's sends first and keeps the rest in their order (`SendRequest::first`). The charter's founding and both survey hints do this. A research or ship hint, and an event card's site jump, carry neither and open as before. On a phone the Lab's research tab pages by branch. A foot line, "RESEARCH · N MORE ▼" in D205's form, counts the branches below, and "RESEARCH · N ABOVE ▲" goes back. Every row keeps its cost and its refusal.

**The answer sheet has a standing-only mode,** `AnswerSheet::OpenStanding(kind)`, which the standing-answer hint opens. Without it, D184's standing answer could not be set before the first threat: the answer sheet opened only on a situation, and the first is heard on Tuesday evening. The mode:
- It shows the kind of situation and a line on what a standing order is for.
- It shows the region's three answers with the one that stands.
- Its button is "Set it", offered even when the choice is the answer that already stands, since setting it is the decision (D50).
- `BaseOrders::standingOffer` and `setStanding` send the order to the home region.

### Amended, 14 December 2026: the story's premise on the first hint (C-11, D288)

The first hint carries the story's premise (D277; `Game/Story.md` sections 3 and 6) while the seat's record of its orders is empty: in `RailItem::lead`, a block of its own drawn muted above the hint's title, apart from the instruction. The column shows it whole. On the phone the strip grows to hold that card whole, by the owner's ruling of 14 December 2026: `EventRail::Prepare` notes the card that carries a lead, and `EventRail::StripHeight(ui, width)` measures it at the strip's card width, so the planet screen and the system map give up that height until the first order retires the premise, and the strip is then back at its own height. Only where the screen cannot give the room, as when the system map's sheet already reaches the map's top, does the title keep the room and the lead go undrawn. The first order sent, of any kind, retires it. It is read from `PlaceView::Orders`, which is saved, so it adds no state and no flag, and the hint engine is unchanged: `GameApp::HintRailItem` adds the words. `BaseViewTests`' `TheFirstHintCarriesThePremiseUntilAnOrderIsSent` holds it, `SystemScreenTests`' `TheFirstBuildIsAHintNotADecision` that the premise and the instruction are drawn as two blocks, and `ThePhonesStripGrowsForThePremiseUntilTheFirstOrder` that the phone draws both and its strip is back at its own height after the first order.

**Amended by D309 and C-19 (ADR-073).** The premise is told in the arrival, on every device, and the first hint holds the build alone: `HintRailItem` sets no lead. `RailItem::lead` and the strip's growth for a card that carries one stay in `EventRail`, and nothing fills them now. `TheFirstHintCarriesNoPremise` and `TheFirstHintHoldsTheBuildAloneOnEveryDevice` replace the tests above, and `TheFirstBuildIsAHintNotADecision` reads the instruction alone.

### Not changed

- **No hint is about B's firsts.** SB.11 adds those on this engine.

## What it forecloses

- **A hint whose done condition is something the seat did not send or hear,** such as "the player has looked at the map", needs state the view does not hold. Adding one is a change to this ADR: either a fact the view keeps, or a store of hints seen.
- **The order of `HintKind` is the order of the rail.** Reordering it reorders what a newcomer is told first.
- **Old light needs a contact the seat has heard of in a situation.** Array 1 gives nothing yet (`Module.h`), so in the first week the first old light is the raider scout, heard on Tuesday evening, and its hint comes with the threat's.

## Tests

- `GameLogicTests::ChamberlainHintTests`, on the hosted first week:
  - a newcomer who does only what the shown hints point at reaches D50's first session and writes the `first-session` milestone in the first sitting, having been shown D184's steps in D262's order;
  - D262's gate: a newcomer who looks in every minute is done with D184's steps within 30 minutes, never waits more than 8 minutes with nothing to send, takes the first opportunity on the way, which is not a survey find, and sends one survey ship and D190's two research items;
  - the first hint is the Shipyard, then the Array, and canceling does not bring the first back;
  - the hints are the same after a restore;
  - a survey ship on its way is a wait and not a ship being built, a batch of parts is no survey ship, and one landed is sent on from where it is;
  - the first threat brings the threat and old-light hints, and an answer takes both away;
  - once the first survey is heard, the onward hint points the survey ship at Marrow and leaves once it is sent, with the flight logged.
- `GameLogicTests::FirstSessionTests`: the standing answer first, second, and after the third thing has landed (ADR-038, amended).
- `GameAppTests::ChamberlainRailTests`:
  - the first-build hint opens a free site for the Shipyard, then turns to the Array;
  - the standing hint opens the standing answer alone, counts as no decision, sends `SetStandingAnswer` on "Set it" and leaves.
- `GameAppTests::EventRailTests`: the Lab's queue is coming up, and its soonest item is the next news.
