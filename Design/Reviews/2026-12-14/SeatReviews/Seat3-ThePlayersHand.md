# Seat 3: the player's hand

Design review of 14 December 2026. This is a review. Nothing in it is a decision.

Labels: **M** measured (the command or sum is given), **D** documented, **J** judged (with what would change it). Nothing here rests on recall. `S3/` is `/tmp/claude-0/s/316927279272/scratchpad/seat3/`.

## 1. What was read and run, and what was not

**Read.** `Brief.md`; every text file under `Evidence/`; `GameDesign.md` 1 to 2.3, 4 to 6.2 and the glossary; `Overhaul.md` 2.1 to 2.17, 3, 3.1 and 4; `UIDesignSystem.md`, whole; ADR-012, 032, 034, 037, 056, 059, 062, 068, 069 and 071 in full; ADR-029, 031, 033, 038 and 042 in the parts cited; F-01 in the 4 December `ConsolidatedReview.md`, and its `ExecutiveSummary.md`; `CommonLogic/Order.h`, `ShipKind.h`, `Catalogue.h`; `GameApp/BaseModel.h`, `BodyCard.h`. ADR-055, 057, 058, 060, 061 and 063 were skimmed only.

**Run.**

- `python3 S3/classify.py StageB`, my own script. It sorts every decision in the six `Evidence/Pacing/StageB-Visits-*.txt` listings into card-started (offer, request, threat) or player-started (build, research, ship order, send, standing order), by week. It undercounts player-started decisions by one in each run, at the charter settler's send.
- `grep "OrderKind::<kind>"` over `GameApp/`, to find which of the 23 order kinds a screen can draft.
- `grep -rln "ResearchItem::<item>" CommonLogic GameLogic GameApp NeuronClient NeuronServer`, for each of the 13 items.
- The preview driver, unchanged, for dumps of my own in `S3/`: `offer-sheet`, `so-change`, `siege-change`, `sent`.
- About forty screen text dumps (`<name>.json.txt`) of the shots and the played and idle series.

**Not done.** I opened no picture, only each screen's words, so premise 3 is not tested here. No scenario shows a colony's plan sheet, the home supply rule or the charter settler's send; those tap counts are from ADR-068 and D259, not seen. Tap counts on a phone through the Operations sheet are unverified. No person has played; every "visit" below is the model's greedy player.

## 2. The premises

### 2.1 The verbs, by the day they arrive

Days are the model's normal pattern (**M**, the listings). Taps are counted from the dumps (**M**) unless marked.

| Verb | Arrives | Started by | Live alternative | Where | Taps |
|---|---|---|---|---|---|
| Build a module | Day 1 | player | At home, order only: one site for each kind (ADR-029:28). At Veil, one kind is left out | world: the site on the planet | 3 |
| Upgrade | Day 1 | player | yes: which first, two slots | world | 2 |
| Cancel a build, ship or research | Day 1 | player | yes: all of it back while it waits (D126) | sheet | 2 |
| Order a ship | Day 1; settler and guard day 2; freighter day 16 to 19 | player | yes | sheet | 2 |
| Send a ship: Survey, Go, Found | Day 1; Found day 4 to 5 | player | where: yes, three bodies. How fast, and whether it returns: no | world: the ship's row, or a body on the map | 2; 3 from the map |
| Research | Day 1 | player | four branches, but 7 of 13 items unlock nothing (finding 3) | sheet | 2 |
| Set a standing order | Day 1, by a one-off hint; afterwards only inside a live threat | player once, then a card | day 3: no (finding 4) | sheet | 3 |
| Take or decline an offer | Day 1, 7 minutes in | card | rarely (finding 2) | sheet | 2 |
| Answer a threat | Day 3 | card | day 3: no. With a guard: yes | sheet | 3 |
| Charter send: temperament and plan | Day 13 to 17 | player | yes | sheet | not seen |
| Answer a request: Send, Alter, Refuse | Day 19 to 23 | card | Refuse alone when no freighter is docked (`t-base-request-refuse`) | sheet | 2 |
| Change a colony's plan; home supply rule | Day 19 to 23 | player | yes | sheet | 3 or more (**D**) |
| Read a body, a contact, a store, the log | Day 1 | player | none needed | world | 1 |

**What never arrives (M, the `OrderKind` grep).** Fifteen of 23 order kinds are drafted by an outpost-first screen. The other eight are not: `Operation`, `AskForDetail`, `SetAcceptedOdds`, `HoldConvoy`, `SendFreighter`, `BuildStrength`, `BuildSensor`, `PointArray`. No kind recalls a ship in flight or reorders a queue. `MoveTheSeat` appears only in `SeatText.cpp:277`.

### 2.2 A visit where nothing is due

`d-played-base-d7-1900` is that visit (**M**): "3 NEED YOU" over three offers, then "NEXT NEWS: Nothing is due."

The player can: take or decline the offers; queue a build if a slot and materials are free; pick research until it ends (day 16 to 23); send a docked ship to one of three bodies, the third 17 days away (`t-base-send`); read a body's card; from day 19 to 23, change a colony's plan.

The player cannot: check a forecast (after the survey ship is sent the rail still says "Nothing is due", dump `sent`); set a standing order (no threat is open); look closer at anything; act on a ship in flight.

In the normal balanced run, 21 of week 2's 28 visits hold nothing, or only a Take or Decline. In week 4, 24 of 28 hold nothing the player started (**M**, `classify.py`: 5 empty and 16 offer-only; 2 empty and 22 card-only).

**Return mechanisms, classified (J).** Build, research and ship timers: pull. A flight's landing: pull, but not on the rail. An offer's "Expires" under "NEED YOU": mild pressure, softened by D121's long windows. A threat's deadline: neither, the standing order acts (statement 4). A request: pull; I did not check whether one lapses.

### 2.3 F-01 and operations

Card-started share of all decisions, by week (**M**, `classify.py`):

| Run | Week 1 | Week 2 | Week 3 | Week 4 |
|---|---|---|---|---|
| Normal, balanced | 40% of 62 | 78% of 37 | 51% of 59 | 79% of 43 |
| Normal, rushed | 49% | 74% | 54% | 63% |
| Keen, balanced | 38% | 76% | 51% | 81% |
| Keen, rushed | 48% | 72% | 48% | 74% |
| Busy, balanced | 39% | 83% | 55% | 68% |
| Busy, rushed | 49% | 88% | 56% | 55% |

**F-01 is closed in week 1 and open again from week 2.** In week 1 about half the decisions are the player's own, made on the world. In week 2 the self-started share is between one in eight and just over one in four. The first review's mark for an inbox was under one in five (`ConsolidatedReview.md:307-320`).

**Operations do not exist in the outpost-first game.** No screen drafts `OrderKind::Operation` (**M**). `Overhaul.md` uses the word once, at `:130`, for governors' requests (**M**, `grep -n -i operation`). D24's opportunity that "arrives as an operation already filled in" (`GameDesign.md:122`) became a Take or Decline card (D120). D40's test went with G2, "dropped, not moved to another gate" (D183, `Overhaul.md:810-819`). The panel named Operations (D208) is the card list. What is left of 5.2 is a plain send: a destination and an errand, with no thrust, no end condition, and no expectation on the rail.

### 2.4 Verdicts

1. **Dull during and between visits: supported for weeks 2 and 4, not for week 1.** For a player who visits every six hours, three visits in four in week 2 are a two-tap answer to a generated card. Between visits the only forecasts are timers.
2. **More interaction is what it lacks: not supported as worded.** Decisions a visit already run 1.4 to 2.1 for normal and 2.4 to 4.6 for busy (**D**, `Evidence/Pacing`), over D120's "1 to 3". What is short is action the player starts, with something to expect from it. More cards would make this worse. A playtest in which week-2 players call the offers the best part would change this.
3. **Not interesting to look at: not tested.**
4. **Incomplete in ways that matter now: supported for the hand** (findings 3, 4 and 5).
5. **The documents will not carry the rollout: three instances only** (findings 5, 8 and 9).

## 3. Findings

**1. The inbox returns in week 2, and operations are gone.** Kind: listed open (F-01 "partly" in `PriorReviewClosure.md`); the figures are new. Bites: now, since G1B plays to day 28. Bears on: interaction, dullness. Evidence: 2.3 (**M**). `Overhaul.md:137` and section 4 item 6 say governors' requests fill a quiet week-2 visit; no run has a request in week 2, because the colony founds on day 19 to 23 (**M**: "request 0" in week 2 of all six runs). Week 2's own decisions number 4 to 11 (**M**).

**2. "Not empty" is met by offers that are not worth a visit.** Kind: unlisted. Bites: now. Bears on: dullness, interaction. Four offers a day arrive from a stream pinned to one seed, the same in every run, stage A's all at Marrow (**D**, ADR-033:86-106). They come whatever the player did: `d-idle-base-d7-1900` offers "A survey find near Marrow" to a player who never built a ship (**M**). Gains "are kept small" (`Overhaul.md:2358`). Survey finds are always taken while research runs and never after; a claim is read by nothing (**M**, `grep -i claim`: only `OpportunityStream.cpp:278`). In week 4 the normal balanced player declines 16 of 28 (**M**). A derelict's 5 materials arrive at once across 0.61 AU with no ship, against D45 (`GameDesign.md:570`). The rail files all this under "Requires attention" and "3 NEED YOU".

**3. Seven of thirteen research items unlock nothing.** Kind: unlisted; only escort's gate is listed (`MvpPlan.md:47`). I searched `Overhaul.md`, `MvpPlan.md`, `GameDesign.md`, `Tutorial.md` and the ADRs for each item's name. Bites: now, at G0. Bears on: completeness. Picket buoy, Survey drone, Low-thrust drive, Hard-burn drive, Running dark, Convoy escort and Relief standing order occur only in `ResearchTree.cpp`'s tables (**M**). The whole Drive branch is among them, though D108 says Drive "decides fast and expensive against slow and cheap" (`Overhaul.md:93-98`). `t-base-lab` offers "Low-thrust drive · 3 materials, 2 propellant · 12 h" in the first sitting, and `MvpPlan.md:154` lists it among what stage A needs. The send sheet has no thrust: `BaseFeed.cpp:762` passes the kind's own.

**4. The first threat card has no live alternative, and answering it early costs output.** Kind: unlisted. Bites: now, day 3 of G0. Bears on: interaction. `t-base-scout-answer` offers Raise the alert, Scout them, and Meet them outside. The last two need a guard (`MvpPlan.md:691`, `:764`), and nobody has one on day 3. The first is the standing order, applied anyway at Day 4 18:49. Sending it at 10:30 cuts output to 75% some 32 hours sooner: `t-base-scout-sent` shows +4.5 and +0.5 a day against +6 and +1 (**M**; `Tuning.h:127`). The real answer, the Shield, is on the world and in the hint (D261). Outside a threat, standing orders have no place: the sheet opens from a live card or the one hint (`ChamberlainRail.cpp:236`; ADR-042:18).

**5. Nothing measures who starts an action.** Kind: outdated. D40 is provisional against a test D183 dropped (the ledger's row for D40 says nothing now ends it). Bites: now, while G0's report is being fixed. Bears on: documents, interaction. `actions_taken` counts orders, not their origin (ADR-038:110), yet `PlaceView::Orders` keeps each order's kind, which is enough to tell.

**6. The hand empties in weeks 3 and 4, and nothing is named after day 28.** Kind: listed open in part (`OpenInventory-2.md`: no stage after B); the dates are new. Bites: next. Bears on: completeness, dullness. The last research pick falls on day 16 to 23. "Cradle: nothing may be built" first appears on day 19 to 24, and Veil's on day 18 to 24 (**M**, the listings). Send is used 0 or 1 times a week after week 1 (**M**). D120's reason, "Cradle has nothing left to build from about day 12" (`Overhaul.md:274`), recurs a week later.

**7. The map holds one order.** Kind: unlisted. Bites: next. Bears on: interaction. A body's card offers "Send a ship here", and a contact's card jumps to its open threat (`BodyCard.h:60-64`). Ships in flight, the trader and other contacts take no order. Principle 1, "The world is the interface" (`UIDesignSystem.md:20`), holds on the planet and stops at the map.

**8. The model plays a hand the screens do not offer.** Kind: unlisted. Bites: now, since G0's thresholds were read from it. Bears on: documents. Its player sends the "Survey ship: Veil, then Marrow at 0.1 g" (`StageA-Checks.txt`); no screen offers a thrust. Its "answer" to a scout is to cancel builds for defences (D129), not the card's answer.

**9. "Operations" now names the card list.** Kind: unlisted. Bites: later. Bears on: documents. D208's panel and the glossary's Operation (D40) are different things with one name.

## 4. Solutions

### 4.1 For finding 1: a send is a forecast

- **A, smallest.** The rail's Active and Next news count ships in flight, with the time the word arrives, and "Overdue: no word since..." after it (the text exists, `BriefingText.cpp:285`).
- **B.** A, and one end condition on the send sheet: "then come home" or "then wait there".
- **C, nothing.** The player's one unprompted act on the world leaves no trace on the panel that brings them back.

**Recommended: A.** B waits on question 1.

**How it plays.** Day 1, 19:36: you send the survey ship to Veil. Next news reads "Survey ship reaches Veil · 23:06" where it now says "Nothing is due". Day 2, 08:00: you send it on to Marrow, and Active reads "Survey ship · Marrow · word by Day 4 14:05". Day 4, 19:00: the log has "Marrow is surveyed. Seen 4 h 55 min ago."

**Statements.** 1: gains, the wait is shown as distance. 2: gains, an order shows its expectation. 3: gains, word is landing plus light. 4: kept, a forecast is a pull and nothing is lost by missing it. 5: gains, an existing group and existing marks do one more job. No trade.

**Cost.** One pull request, no owner's decision. Reach: screens, documents.

**Test.** The driver: `Driver base-run-ships tablet line:"Survey ship" tap:Send advance:30` must dump a Next news that names the flight. Figure: no dump with a ship in flight reads "Nothing is due".

### 4.2 For finding 2: an offer is a place, and taking it is a send

- **A, smallest, a subtraction.** Stop offering what cannot matter: survey finds when no research is under way, claims until something reads one. Reach: rules.
- **B.** A, and a derelict or a find is taken by a ship. The card opens D166's send sheet at the body, and the gain comes home in the hold (D45).
- **C, nothing.** G1B passes "not empty" on visits not worth making.

**Recommended: B, after A.** A alone lifts empty visits over D158's ceiling of 1 in 5. That is the true reading, and the owner should see it before B hides it again.

**How it plays.** Day 9, 12:30: the rail shows "Derelict near Marrow · drifts out of reach Day 13 12:30". You tap it and the map centres on Marrow, 5 minutes of light away. "Send a ship here" lists the survey ship, idle since day 4: "Salvage · lands Day 11 18:30 · 2.1 propellant". You send. Day 11, 20:00: "Derelict boarded 18:30. 5 materials aboard. Home Day 14 00:30." Day 14, 07:30: the stores show the unloading. A busy player who first sees the card on day 10 can still go.

**Statements.** 1: gains; today the goods cross 0.61 AU at once. 2: gains; a card becomes an order with a date. 3: gains; the boarding report carries its age. 4: **traded, mildly**; a drifting window is the pressure an offer's "Expires" already is, and it must stay longer than the busy gap (D121). 5: gains; instant delivery stops being a special case, and the idle ship gets a job.

**Cost.** A: one pull request. B: two more (rules, screens) and one owner's decision (question 2). Reach: rules, screens, documents; the wire only if Salvage becomes a new `ShipErrand`, where the smallest version reuses Go and takes on landing. I did not verify that a ship may wait at a body with no base (**J**).

**Test.** The model first: make the take need a ship, then rerun `classify.py`. Figure: week 2's offer-only visits fall from 16 of 28 to under 9, and sends rise from 0 or 1 a week to 3 or more.

### 4.3 For finding 3: the Drive branch does its job, or leaves the Lab

- **A, smallest, a subtraction.** The Lab does not offer an item until something reads it. Seven rows go; the saved enum stays.
- **B.** A for five items, and the two drives add rows to the send sheet, one for each thrust researched.
- **C, nothing.** A G0 player's first pick can buy nothing, and will say so in the interview.

**Recommended: A before G0; B as the first use of the freed branch.** A ends research about a week sooner, which sharpens finding 6 but is honest.

**How it plays (B).** Day 1, 19:20: you queue Low-thrust drive, done Day 2 07:20. Day 2, 08:00: the survey ship sits at Veil. Its sheet reads "Survey Marrow · 1 g · lands Day 4 14:00 · 2.1 propellant" and "Survey Marrow · 0.1 g · lands Day 9 12:00 · 0.7 propellant". Propellant comes in at 1 a day. You take the slow row, and the rail holds a forecast for a week. (The 0.7 is **J**, from the square-root law that the two landing times obey.)

**Statements.** 1: gains, the length of a trip becomes a choice. 2: gains. 3: untouched. 4: kept, there is no deadline. 5: gains, D22 and two idle items do a job.

**Cost.** A: one pull request, no decision. B: two more and one decision (question 4). B reaches rules, screens, documents, and the wire and save if `SendShip` must carry a thrust, so it is the leader's.

**Test.** G0's order log. Figure: at least one send in four takes a row that is not the default. Under that the choice is dominated, and the branch should be cut for good.

### 4.4 For finding 4: the threat sheet tells the truth

- **A, smallest.** The sheet marks an answer that cannot be carried out ("needs a guard ship"), prices the alert ("output falls by a quarter while raised"), and names the Shield.
- **B.** A, and a "Standing orders" line on the base, like home's supply-rule line, opening the same sheet with no threat open.
- **C, nothing.** The first threat teaches that a card's choices are for show and that promptness costs.

**Recommended: A before G0, then B.**

**How it plays.** Day 3, 12:30: "Unknown ships · could reach Cradle Day 5 10:31". The sheet reads "Raise the alert · standing order · output falls by a quarter · raised for you at Day 4 18:49", "Scout them · needs a guard ship", "Meet them outside · needs a guard ship", and "Shield: not built. Defences 1 takes 4 h." You close it, tap the Shield, and queue Defences 1 for 16:30. Day 5, 12:30: "Raid on Cradle: over. Standing orders met it." Day 12, nothing due: you open Standing orders and set unknown ships to "Scout them", because you now own a guard.

**Statements.** 1: untouched. 2: gains, intent is set before the event. 3: untouched. 4: gains, since today the early answer is the dearer one. 5: no new rule, one more door to an existing sheet.

**Cost.** A: one pull request, no decision. B: one more, and one decision (question 6). Reach: screens, documents.

**Test.** G0's logs, day 3. Figure: two players in three who open the sheet queue Defences in that visit, and none sends "Raise the alert" a day early.

### 4.5 For finding 5: count who starts

- **A, smallest.** G0's report splits `actions_taken` into card-started and self-started, from the kinds `PlaceView::Orders` already keeps.
- **B.** A, and a figure to read at G1B.
- **C, nothing.** F-01 can be neither closed nor reopened by any log.

**Recommended: A now.** B is question 5.

**How it plays.** Nothing changes for the player. For the normal balanced run the report would read: week 1, 62 decisions, 37 self-started; week 2, 37 and 8; week 3, 59 and 29; week 4, 43 and 9.

**Statements.** None touched. **Cost.** One pull request (the tool, and ADR-038's wording by the leader), no decision. Reach: documents and the report tool. **Test.** It is the test. Figure to watch: the self-started share in weeks 2 to 4, with one in five as the floor and one in three as the mark I would propose.

## 5. What should not change

1. **Attendance does not pay, and windows outlast the busy gap (D121).** Every proposal above leans on it.
2. **Building on the world.** Tap a site on the planet, pay at the order, all of it back while it waits (D126). It is the most-used verb of week 1 and has a live alternative.
3. **One send sheet from two doors (D166), with landing time and propellant shown before Send.** It is the natural host for errands and thrust.
4. **A request arrives with its order drafted, and Send, Alter, Refuse (D243, ADR-062).** It is the one card whose Alter is real.
5. **The standing order acts when the player is away, and hints are not decisions (D182).**

## 6. Scores

On the 4 December scale.

| Dimension | Score | Why |
|---|---|---|
| Completeness of the first four weeks | 3 | Week 1 is whole; weeks 2 to 4 are built and modelled, but the hand thins |
| Completeness after day 28 | 1 | No stage is named, and the verbs run out before it |
| The core loop | 3 | Build, send and found is promising in week 1; from week 2 the loop is the stream |
| The player's agency | 2 | It was 2. Week 1 has earned more; operations, thrust and the day-3 card hold it down |
| Onboarding | 3 | Eleven decisions in the first sitting, on hints; the day-3 card misteaches |
| Long-term progression | 2 | Research ends by day 23 with seven items inert |
| Respect for the player's time | 4 | D121, refunds and standing orders; unplayed |
| The pull to return | 2 | Timers and generated cards; the player's own sends forecast nothing on the rail |

Visual interest and the documents' sustainability were not studied.

## 7. Questions only the owner can answer

1. Does D40 still stand in the outpost-first game? If it does, what ends its provisional state now that G2 is gone? If not, should the glossary and the panel's name say so?
2. May an opportunity need a ship, so that the stream depends on what the player has set in motion, or must D120's stream stay independent of play?
3. Should the Lab at G0 offer items that do nothing yet?
4. Is D22's thrust choice wanted on the send sheet, given that it reaches the wire?
5. Is the self-started share wanted as a figure read at G1B, and at what mark?
6. Is a place for standing orders at rest wanted, now that the Regions screen is retired?
7. What is the hand's next verb after day 28?
