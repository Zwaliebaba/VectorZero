# The missing radio

## Exploration and discovery in Vector:Zero

**Proposed for the owner · 20 December 2026 · Based on `757bfea4`**

Companion to the [expert review](README.md). This is a design for a small, playable experiment after G1B. The names, records, prices, durations, screens and implementation choices below are proposals. They carry no decision numbers. The existing gate build stays unchanged.

**The question for the player is simple. If a ship is still here, how can its voice be somewhere else?**

The player sends a survey ship to the wreck seen on arrival. Its radio is missing. A survey of Veil picks up the ship's call sign. A close inspection reveals that someone salvaged radios from several expedition ships and marked the crate for Marrow. On day 3, an incoming scout answers in the name of an expedition ship. What sounded like a survivor may be someone else entirely.

The investigation should leave the player wanting to send a ship somewhere. A player who ignores it can still restore Cradle, found Marrow and defend both.

## 1. What to build first

Build two local inspections, one extra result on the existing Veil survey, a map mark and a small permanent record of what the ruler has heard. Reuse the current survey hull, Shipyard, ship list, Operations, reports, map and travel between bodies. Use the same inspection action twice.

| Existing design | Proposed addition |
|---|---|
| The arrival shows a dark ship near Cradle. [Station §5, D333](../../Game/Station.md) reserves it for the first discovery. | Make that specific ship inspectable. Keep the film and the station camera unchanged. |
| [Stage A §2.5](../../Game/Stage-A.md) sends the first survey ship to Veil. D192 then points it at Marrow. | The wreck is the first investigation offered. Veil remains the first ordinary survey. The player chooses which to do first. |
| D233 rejects surveying a known or owned body. [ShipKind.h](../../../CommonLogic/ShipKind.h) also rejects sending a ship to its present body. | Inspect a particular site from local orbit. A site has its own identity. A body survey never has to be repeated. |
| A survey result arrives by light. D286 and D291 put expected news and outcomes on screen. | Attach evidence to the same incoming report where possible. Show the next lead once the seat has heard enough. |
| [Story §§3–6](../../Game/Story.md) sets the wreck premise and proposes persistent, short, dated discoveries. | Three hand-written records in the first ring. No expiry, stat bonuses, salvage, extra raid or new currency. |
| [Story-Arc §§4–5](../../Game/Story-Arc.md) reserves the expedition's fate for Marrow and Splint, the enemy's identity for later. | Answer how the ships were stripped. Leave open who took the radios, whether anyone survived and why the names matter. |

**Scope boundary.** Do not add another celestial body, a freely steerable ship, a scanner minigame, a mission board, voice acting or a new fleet type. The prototype needs no interior scene. A local detail view can reuse the dark hull from the film. The fixture at Veil can be described in its report.

## 2. How a player explores

1. **Notice something.** A place already known to the seat acquires a small hollow mark. Select it to see why it merits a closer look and which report gave the clue.
2. **Choose what to postpone.** The order sheet says which hull would be committed, how much propellant it will take, when the report could arrive and when the ship should be free. At Veil the player can also preview the ordinary flight to Marrow.
3. **Leave a ship to work.** The ship finishes the authorized trip by itself. The player can close the game. Nothing requires an answer during the trip.
4. **Read the result.** Operations gives a one-line finding. Opening it reveals the evidence, its source and age, and a way to locate the next place. The player may leave without opening it.
5. **Change the plan.** Follow the lead, send a different ship, keep the original schedule or return later. No expiry or reward for reading quickly. The chronicle can bring the player back to the same evidence weeks later.

### Routes through the first three records

```text
Arrival at Cradle                          Ordinary survey of Veil
        |                                           |
Inspect the dark ship                       Survey report by light
        |                                           |
1  Four clean bolts  ---- points to ---->  2  A voice above Veil
        |                                           |
        |                              +------------+-------------+
        |                              |                          |
        |                     Inspect the rack             Go on to Marrow
        |                              |                   Leave the lead
        |                              |                   for a later ship
        |                              v
        +---- evidence read together --3  Six empty sockets
                                       |
                               Show Marrow on the map
```

The numbers are for this document only. Records 1 and 2 are independent. Record 2 locates the site for 3. The player can do 2 and 3 first, then go back for 1. Any two pieces of evidence already received can be compared regardless of the order in which the player opens them.

## 3. The first three discoveries

All quoted report bodies below are proposed in-game copy. Each stands on its own and contains fewer than 50 words. The UI supplies the place, observation time, reception time and ship separately. *Lark* is a proposed call sign for one expedition ship. No current ship, body or faction is renamed.

### 1. Four clean bolts

**Place and trigger.** Cradle orbit, the dark hull seen on approach. Once the station is brought up, its approach record makes the location available in Cradle's map detail. A survey ship docked at Cradle can inspect it. Only the completed inspection, received at the seat, yields the following record.

> Four bolts lie in a neat row beside an empty radio mount. The ship's log gives her call sign as Lark. Her last maintenance entry says the radio was due for a test above Veil.

**Before sending.** The site is called *Dark ship*. Its description reads “We passed this ship on approach. No lights. No answer.” The player knows neither the name nor the state of the equipment. Offer *Inspect ship* and *Show Veil*. With no hull, show *Survey ship needed* and a route to the Shipyard. Never place this ahead of urgent defence.

**Choice.** Spend the first available ship's time here, launch directly to Veil, or build a second hull later. The player who skips the wreck can return. At Cradle the hull is already at the departure body, so the new action must be available directly beside the ordinary Veil send. The site remains even if the opening film was skipped.

**Payoff.** Somebody removed a specific piece of equipment carefully. Maintenance remains plausible. The next lead reads *Where is Lark's radio?* and opens Veil. If a survey is already on its way show that ship and its expected news. If the relevant report is already held, open record 2.

**Presentation.** Reuse the wreck on a detail sheet. The report carries the readable evidence. Do not model four tiny bolts that would be invisible on a handheld display.

### 2. A voice above Veil

**Place and trigger.** The first successful ordinary survey of Veil. Add this observation to the same received survey as the free sites and settlement information. No roll, additional fuel, additional scan button or dependence on record 1. A routine survey earns its own surprise.

> A signal repeats above Veil. “Lark, radio test, one, two.” The pause after “two” is exactly eleven seconds, every time. The signal comes from a service rack in orbit. No ship is alongside.

**Choice.** The survey ship is now beside the first genuine detour. The player can inspect the rack, start the long flight to Marrow immediately, or allocate another ship. Make the cost of both orders visible on the same sheet. A lead never queues either order on the player's behalf.

**Payoff.** The repeated timing suggests a recording. The player who knows about the bolts can connect it to the empty mount. Someone who came straight here knows only that the recording is odd. Its next lead is *Inspect the service rack*. If the first ship has left, the lead shows *Survey ship needed at Veil* and offers a route back.

**Handling a previously settled Veil.** A first successful founding report at Veil can carry the same orbital observation if no survey has delivered it. Use the actual founding report as source. On upgraded saves with neither historical observation, use the recovery rule in §7. Never require a prohibited repeat survey.

### 3. Six empty sockets

**Place and trigger.** A local inspection of the service rack at Veil after its location is known. This is the same action as the first inspection, with a longer job. The ship reads a stored service log and the rack's loading camera.

> The rack plays a test it recorded weeks ago. All six radio sockets are empty. The loading camera shows six StarWatch radios going into one crate. The last line on the dispatch slip reads “Marrow”.

**Choice.** Send the ship on to Marrow, use another ship already travelling there, or leave the clue in the chronicle. The dispatch slip is historical evidence. It says nothing about Marrow's current occupants. It cannot substitute for a survey, reveal a hidden base or grant the Governor's Charter.

**Payoff.** The missing radio was part of a much larger removal. The crate casts doubt on the innocent explanation of a routine repair. A ruler who has seen the scout now has reason to doubt a familiar call sign. The player has a question to take to the next colony.

**Boundary of the prototype.** *Show Marrow* opens the existing body card and normal survey action when legal. If Marrow is already surveyed, show the existing report and the open question *Who took delivery?* If settled, open the colony's latest report. There is no promise of a fourth record in this build. Stop here until the first three have earned an extension.

### What connects them

Use links between dated reports, never a narrator who knows the answer. These are short, fixed captions in the evidence view, separate from the three records.

| What the seat has heard | Cross-reference offered |
|---|---|
| 1 and 2 | *Lark's missing radio* links the log to the recorded test. |
| 2 and 3 | *The recording* links the repeated call to the empty rack. |
| 1 and 3 | *From Cradle to Marrow* puts the empty mount beside the dispatch slip. |
| Any radio record and a received scout report bearing D288's line | *An expedition call sign* opens that line with its original source and date. |

Preserve the scout's existing wording exactly. It says the ship uses **a** call sign of the first expedition. It does not identify Lark. Never label the caller Lark or infer that the people who shipped the crate killed anyone. A player may reasonably suspect a rescue, a theft or a cover-up. Link the scout only when that specific evidence has actually been received and retained. A contact vanishing must not erase a received observation.

## 4. The decision at Veil

### How much should an inspection cost?

The following are **starting values for a trial**. They have not been simulated, timed on hardware or approved. They include local travel, work and return. Use listed local charges consistent with [D45, §6.1](../../Game/Command-Economy-And-The-MMO.md). Display the full charge before commitment.

| Site | Go out | Examine | Return | Total ship time | Propellant for both legs |
|---|---:|---:|---:|---:|---:|
| Dark ship at Cradle | 5 min | 10 min | 5 min | 20 min | 0.1 |
| Service rack at Veil | 15 min | 90 min | 15 min | 2 h | 0.2 |

Use fixed local manoeuvre allowances for the first prototype. Keep both sites bound to their parent body and represent them in the local view. They have no independent interplanetary orbit or strategic sensor range. Check the allowances against the authored positions and ship limits before implementation. If implausible, revise the timings and keep the expected report tied to the real schedule. All body-to-body flights still use the existing flight planner and motion of the moons.

**A worked visit.** Suppose a survey ship at Veil begins the job at 08:00 local game time. At 08:15 it reaches the rack. At 09:45 it sends its findings. At 10:00 it is back. The seat hears each fact after its own light delay. The next player visit could be at 19:00. Starting an inspection may cost that player a whole visit interval before departure, even though the job lasted two hours.

That is the key risk. The most interesting choice should be where the ship goes, not whether the player can be online at 10:00. In the first paper test, offer a second version of the sheet with *Inspect, then survey Marrow*. If players only choose the detour when that option exists, treat a **single authorized onward flight** as a requirement for the playable version or shorten the job by folding the inspection into the departure. Do not add a general order queue to find out.

If the onward option is adopted, show both charges and expected times before confirmation. Authorize one specified ship and destination, with a stated maximum outward charge. Check the normal survey, flight, ownership, reserve and cost rules again at departure. Never reserve unconfirmed goods, substitute a target or retry automatically. If it cannot leave, the ship stays at Veil and sends the exact reason. A player can withdraw the onward leg until the withdrawal reaches the ship before departure.

### Three defensible plans

| Plan | What the player gains | What the player gives up |
|---|---|---|
| Inspect first | Evidence before the next major commitment. | The earliest possible Marrow report and local fuel. |
| Fly onward now | Earlier knowledge of Marrow and propellant saved for now. | A ship will have to come back or another must be sent. |
| Commission a second survey ship | Parallel work and a useful local hull. | Shipyard time, four materials and one propellant for the hull, plus travel. |

The third line uses the current [ship table, §3.1](../../Game/Outpost-Modules.md). Do not promise that surveying Marrow earlier brings the founding forward. The charter, cargo, propellant and settler still govern that. Watch for a free detour if an early survey has no value, and for a compulsory detour if every interesting result sits behind it.

## 5. What the player sees

Follow the [UI design system](../../UIDesignSystem.md), [system map rules](../../Game/System-Map.md) and [game vocabulary](../../Game/Words.md). The following is a narrow layout sketch. Runtime times and amounts come from the player's reports and the order preview.

```text
VEIL                                      Survey ship
A voice above Veil
Survey ship · observed 07:56 · heard 07:56
4 minutes old

A signal repeats above Veil. “Lark, radio
test, one, two.” The pause after “two” is
exactly eleven seconds, every time. The
signal comes from a service rack in orbit.
No ship is alongside.

[ Show the rack ]          [ Earlier evidence ]

WHAT TO DO WITH THIS SHIP
Inspect the rack                  0.2 propellant
News about 09:45             Back about 10:00
[ Review inspection ]

Survey Marrow                [flight cost]
News about [date and time]
[ Review flight ]

[ Leave for later ]
```

Show *Earlier evidence* only when related records exist. The sketch rounds to minutes. Use the game's normal clock precision and day labels across midnight. The two review actions open their own confirmation sheets. Closing a sheet has no effect. The alternative to spending the fuel must always be visible without a confirmation.

| Surface | Behaviour |
|---|---|
| Arrival and Outpost | Keep the film as it stands. Under Cradle's detail show *Dark ship nearby* with a way to locate it. No permanent extra station control. |
| System map | Hang a labelled hollow mark off the known parent body. At wide scale collapse it into that body's card. At local scale separate the targets with a short leader. Let *Show on map* centre the parent and open the site even if the label would overlap. |
| Ship list | A report may show *Inspecting the rack*, *Returning to Veil* or *Docked at Veil*. Mark issued orders as pending until confirmed. Do not assert the ship's current state from a forecast. |
| Operations | Expected results use *Next news* at reception time. A heard result joins its parent report or appears once in ordinary news. It never increases *Needs you*, opens the panel, acquires a threat colour or expires like an offer. |
| Chronicle | Order by receipt, with a stable tie-break. Show the original observation time, receipt time, source and place. Link related evidence both ways. An unread mark is local to this reader. Opening an item clears only its mark. |
| Phone and tablet | Keep a single scrollable sheet, normal touch sizes and text scaling. Use a shape plus words. Put critical defence above discovery. No blinking, timer badge, completion bar or forced interruption. |

*Leave for later* closes the sheet. The site remains reachable from the map and chronicle. A completed site opens its record. No count advertises missing records. A player who missed the film or dismissed a prompt always has another route in.

## 6. Order, report and failure rules

A **lead** is a link from evidence to a known place. It is free to inspect the information. It never sends a ship. **Inspect site** is the only new ship action proposed for the basic slice. Use the ordinary order pipeline with a site reference. Do not create a new kind of strategic operation for every clue.

1. The seat previews from known facts. Select a survey hull last reported docked at the correct body. Otherwise offer the ordinary trip there. A hull elsewhere can use *Go to* even if the body has already been surveyed. A different hull may finish a deferred lead.
2. When the order reaches its executor, validate ownership, hull kind, actual location, site availability, previous completion, any inspection in progress, ordinary dispatch restrictions and the home region's spendable fuel. Check authority over the lead using heard evidence. On refusal send the normal reason. No charge and no automatic substitution.
3. On acceptance debit the full local trip once, occupy the ship and schedule the outbound, observation and return events. The hull cannot also survey, move, carry a replacement governor or accept another inspection. The local trip gives no combat strength or immunity. Reuse ship loss and base restrictions where they apply.
4. On completing the examination, create one observation at its source. Route it by the existing light-time mechanism to the entitled seat. The site is now complete for that empire. On return, dock and report independently. Receiving a finding cannot release a ship.
5. Keep the normal cancellation policy up to dispatch. After dispatch the local trip completes automatically if the hull survives. An aborted trip before observation yields no finding. Release the site for retry, retain spent fuel and report the loss by normal means. Loss after transmission cannot recall evidence in flight.
6. Two attempts arriving together resolve in the simulation's deterministic order. The first valid one wins. Decline the other without a second charge. If a result is already in transit, do not send its contents early through the refusal. The original report remains authoritative.

| Situation | Expected result |
|---|---|
| No ship, fuel below reserve or ship already committed | Explain the specific obstacle and retain the lead. Show the cost before any player commits. |
| Veil surveyed before the wreck | Receive 2 immediately with the survey. Later 1 links to it without resending anything. |
| Rack inspected before the wreck | Receive 3. Its words still stand alone. Later 1 joins the evidence. |
| Player already at Marrow when 3 arrives | Link to the latest eligible report, never another compulsory flight. |
| A trader offers a derelict | Resolve the existing offer separately. Never consume a story site, promise salvage or require taking an expiring offer. |
| Day 3, the scout or a siege overlaps the investigation | Keep threats first and the scout's planted line intact. Never require a raid, a victory or an interception for these three discoveries. |
| Player away for several days | Simulate every event to the current time. Deliver each report once and preserve the original clocks. Past discoveries remain in the chronicle. |
| A save has no Splint | All three records work. Never expose Splint early or require it. [D248 and ADR-063](../../ADR/ADR-063-Leave-To-Found-And-Splint.md) still apply. |

## 7. Persistent evidence and implementation boundaries

### Which facts live where

| Owner | Minimum information | Reason |
|---|---|---|
| Authored content | Stable record and site keys, content version, parent body role, source, fixed text, allowed links and inspection values | Renaming a body or translating words must leave references intact. |
| Simulation | Empire, site and ship, accepted order, charge, phase, due events, observed record key and observation time | Prevent double spending and rebuild an active trip exactly after loading. |
| Report and seat view | Stable occurrence key, source, observer, observation and reception times, received evidence | A seat can know less than the simulation. Derive map links solely from received facts. |
| Chronicle and local preferences | Received occurrences, read marks, selected view and visit history | Losing the client record must never refund a trip or hide a previously earned finding forever. |

Suggested internal keys are `cradle.wreck`, `veil.rack`, `valen.radio.mount`, `valen.radio.test` and `valen.radio.crate`. Preserve keys across copy edits. Keep a single occurrence per empire and record in this solo slice. Deduplicate at each recipient and retain a durable received record even after newer survey or colony reports replace the latest screen view. If the client history disappears, rebuild the three entries from that seat's received evidence. Read marks may reset. Never rebuild from unseen global state.

**Recovery on existing saves.** Support only a declared post-gate migration. Restore the opening location for an eligible Valen run. Where a pre-feature seat already knows Veil through a survey or holding, allow a local *Check Veil's signal* action by a survey ship at Veil. Use the short inspection template and obtain record 2 by a fresh observation at the actual time. Explain the charge and duration. A first-time player who lawfully completed a survey on the new build never pays this extra cost. No invented historical news, forced resurvey, added celestial body or change to the frozen gate saves. A migration fixture must cover each path before enabling it.

**Separation of knowledge.** The seat receives the signal through its own reports. Reading the chronicle does not change the simulated world or let a remote colony know the ruler's new intent. A cross-reference is a local comparison of evidence already held. A command still takes time to travel. Opening a record is never a prerequisite for another record to arrive.

### Where this fits into the existing work

| Work area | Starting point | Required change or guardrail |
|---|---|---|
| Local trip | [Ship errands and refusals](../../../CommonLogic/ShipKind.h), [ADR-032](../../ADR/ADR-032-Ships-Surveys-And-Founding.md) | Add a distinct site operation if approved. Preserve numeric values and normal survey refusals. Do not treat the film prop as a new moon. |
| Survey and report delivery | ADR-032's survey record, light-time report and per-seat view | Record what the ship observed once. Gate presentation on what each seat has heard. Avoid using a first-seat callback as global knowledge. |
| Guidance | [ChamberlainHint.cpp](../../../CommonLogic/ChamberlainHint.cpp), D184, D192, D262 | An inspection never increments the survey count. While busy, show the pending trip in place of an impossible send hint. Restore the Veil or onward hint when the ship is available. |
| First sitting | [MvpPlan §15](../../MvpPlan.md) and the three things in flight | Preserve the baseline path. On a later trial, measure separately whether a short inspection displaces the ordinary survey or leaves fewer than three commitments. Never count the same ship twice. |
| News and map | [SystemScreen.cpp](../../../GameApp/SystemScreen.cpp), C-03, C-07 and [System map §2.19](../../Game/System-Map.md) | Reuse the existing survey news and ship selection. Predicted news times include return of the light. Keep pending, observed and confirmed states distinct. |
| Record and history | [Plan §6](../../Plan.md), A-02, A-03, A-04, A-05 | Put read state with the client record and the evidence in the durable received history. Make *Show on map* work from an old record. Implement the minimal chronicle before making the story depend on it. |
| Offers and further work | A-06, S-01, S-02 and S-04 | Keep the experiment independent of offer timing. Wait for evidence before writing further rings or turning a lead into a fleet operation. |

The implementation will need a reviewed save and report migration, an ADR in the implementing change and tests for cross-platform deterministic catch-up. The proposed design does not assign a save version, an ADR number or a new owner decision. If adopted, write the live rule on its topic page, record the decision and update the plan following [Design/README §4](../../README.md).

## 8. Prove that curiosity earns the extra trip

### First test, before production work

Use the owner's paper copy or a separate post-gate tester. Keep anyone reserved for G0 or G1B unspoiled. Prepare the three report cards in §3, the two orders at Veil and a blank timeline. Give the player the arrival premise, a survey ship and the ordinary goal of establishing a colony. Do not tell them how many records exist.

1. Present the dark ship and the normal Veil option. Accept either choice. Deliver only the evidence their orders produce. Let them skip it.
2. If Veil has already been surveyed, use the received signal. At Veil show both projected commitments and ask the player to choose. Record the reason spontaneously offered. If the player leaves the rack behind, allow a later voluntary return.
3. Advance to the next visit they would normally make. Give that player the report or ship state their choice produced. If they went straight to Marrow, do not hand them the crate record.
4. Introduce the scout at its ordinary point in the run. Keep its one line unchanged. Record whether the player draws a connection or revises a plan without prompting.
5. Ask **“What do you think happened here?”** and **“What, if anything, would you send a ship to do next?”** Ask about missed evidence only after recording both answers.
6. Test an alternate sheet with the one onward order separately. Check whether the player values the investigation or simply wants to avoid an extra login. If practical, alternate which version different testers see first.

### What to measure in a playable slice

Keep the existing order-origin classification under D264 and D280. Add a separate link from an accepted order to the lead that opened its preview. Record when a lead was first available, when it was actually shown, when the record was opened, when an order was attempted, accepted or refused, and when news reached the seat. A route opened by a hint remains hint-originated. A later independent map order is evidence for review, never automatic proof that a clue motivated it.

Compare with an unchanged run. Read individual timelines before aggregating a small sample. Check first survey departure, time to Marrow's report and founding, reserve refusals, desired visits, orders during a detour, later returns to a lead and successful retellings. Count a skipped optional clue separately from a clue the player could not find.

| Observed pattern | Proposed decision |
|---|---|
| Players voluntarily spend ship time, can explain the radio discrepancy and name a next destination without prompting. | Keep the loop. Draft the first Marrow consequence before expanding the catalogue. |
| Players understand the mystery but reject the extra visit. | Try the single onward commitment. If it solves the problem, cost and test that version before shipping. |
| Players follow every marker because it looks compulsory. | Remove the suggested sequence, reduce prominence and test again with the same copy. |
| Everyone investigates because the alternative has no value. | Rework the competing choice or make the finding an ordinary survey result. Increasing the delay alone will not create a dilemma. |
| Players want to know more but cannot explain the source. | Revise wording and evidence links. Keep the identity of the attacker uncertain. |
| Even with clear controls and affordable travel, players neither choose a detour nor remember the evidence. | Drop the separate inspection action. Retain useful survey flavour and reconsider the premise before writing more. |

These are proposed decisions for a later trial. G0 and G1B retain their existing measures. At G0 keep the opening story question unprompted. If the premise fails there, revisit it before building A-05, as [Story §7](../../Game/Story.md) requires.

### Acceptance checks for the first implementation

- [ ] Complete all three records in the ordinary order, with Veil first and with the wreck last. The text stays true in every reachable order.
- [ ] Finish the first week and found Marrow while ignoring every investigation. Confirm normal survey and hint behaviour.
- [ ] Confirm the charge exactly once, refuse a duplicate or unaffordable order and verify that no trip uses the same hull twice.
- [ ] Save and load while outbound, examining, returning, awaiting the signal and after reading. Compare continuous play with catch-up across several days.
- [ ] Destroy a hull before and after observation. Verify that only a sent report survives and that unfinished sites can be retried.
- [ ] Test a seat that hears reports late, a previously surveyed or settled Veil, an old run without Splint and a lost local chronicle. Reveal no future location or action.
- [ ] Check phone-width, tablet and desktop layouts with an urgent threat, long place names, a midnight crossing and no free ship. Every lead remains reachable without colour or animation.
- [ ] If the onward leg ships, test withdrawal, changed reserves, a second ship beating it to the survey, an invalid target and a reload between legs.

## 9. Recommended sequence for the owner

For now, keep this proposal with the review and preserve the newcomer test. **After G1B**, compare the evidence with the baseline and run the paper trial to decide whether the local inspection and the optional onward leg are worth their cost. Then implement the smallest durable record and the Cradle inspection end to end. Verify light delay, save recovery and the ordinary Veil path before adding the Veil signal and rack.

The first successful version ends with a ruler looking at Marrow for a personal reason. Only then decide whether the next record should be found by a survey, a colony report or an investigation at the next site.
