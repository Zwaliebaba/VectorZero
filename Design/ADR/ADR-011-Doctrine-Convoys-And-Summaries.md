# ADR-011 — Doctrine: situations, responses, act-by, convoys and summaries

Status: accepted, 5 December 2026. Written with stage 4 of the MVP plan (S4.4, S4.5 and S4.10).

## Context

Section 13 of the MVP plan is the catalogue: five situations, three responses to each, the governor's default, and the act-by rule of 3.11. Section 12 gives the convoys, the trader and the stores they feed. S4.4, S4.5 and S4.10 make these run under the rules the engine already keeps:
- state changes only inside events (ADR-005);
- everything it holds is saved (ADR-006, version 5);
- nothing reaches a place sooner than light could carry it (ADR-009);
- fights, sieges and sacks are ADR-010's.

The catalogue leaves much unsaid. The owner's answers of 5 December 2026, and the engine's readings where nobody has answered yet, are in MvpPlan section 13. This ADR records how the code is shaped around them, and the sweep that holds each response to being the best answer somewhere (D57).

## Decision

### A governor per region

**`GameLogic::Governor`** is the region's governor and its local commanders. The Universe makes one with each region and calls it inside its own events. It is server-side: the client half never sees it, only the reports it sends.

**It raises what its region's view shows, and nothing the view does not.** A contact is assessed as its sensors last reported it; a settlement as the settlement last reported, siege clock included; an identification only once it has been heard. What it reads from the truth is what a governor holds itself: its own stores, its own convoys, and where its own forces are.

**`Assess`** works out the situations that stand, ends the ones that no longer do, opens the new ones, and keeps each act-by up to date. It runs when a message lands in the region's view, when one of its stores changes, when a convoy bound for it leaves or lands, and on its own reassessment.

**A situation** (`CommonLogic::Situation`) is a record with an id given out in order by its region, what it is about, its contact for situation 1, when it opened, its act-by, the response applied and whether by order, and when it ended. It is never removed. It is reported to every seat at once when it opens, when it is answered and when it ends (D51).

### Act-by, and the governor's word

**Act-by** is worked out by 3.11's table, and by the readings and answers of section 13 where the table is silent. Each change of act-by schedules event kind 10 carrying the situation. One that fires for a situation already answered, ended, or whose act-by has since moved changes nothing. That is cheaper than finding and cancelling the old one, and it is what ADR-006 already allows.

**The governor's word travels.** What doctrine or an order decides is scheduled as event kind 11, at the light delay from the governor's body to where the response acts: a settlement's body, or a convoy's position in flight. A standing Turn back is the one case where that delay shapes act-by itself. Act-by there is set so that the word lands one second before the convoy's midpoint, worked out from where the convoy will be when the word is given; the delay is computed twice to converge.

**A steady burn is reported once** (S3.2), so nothing else tells a governor that a contact has come within reach. While a contact threatens the region, the governor schedules event kind 12 to look again at the soonest of three times: when a contact could come within 24 hours of a settlement, when a convoy enters its approach, or 30 minutes from now. Reach is measured from the contact's last report carried on to now by what its track allows.

**Two rules keep that cheap.**
- An inbound act-by only moves earlier. Without it, each look moved act-by on a contact that was not closing, and each move scheduled another event.
- A governor keeps the handle of its pending reassessment and cancels it when a sooner one replaces it.

The stage 3 fortnight of `ScaleTests` fired 87,778 act-bys and 13,849 reassessments before these two rules, and fires 226 and 1,484 with them. The fortnight now counts 607,164 events, of which 604,805 are sweeps, 482 messages and a save of 20,966 bytes, against ADR-010's 605,047, 214 and 11,883; the totals are `ScaleTests`' log line. Both counts were taken in this repository's cloud container with GCC 13, by a counter on `Universe::Fire` in a copy of the source; the figures before the rules were taken the same way during the work.

### Responses

Each response of section 13 is carried out in `Governor::Apply` and the world calls it needs. Three can be taken back: Stand to, Cover the approach and Ration. They are undone when the situation ends or when an order replaces them. The rest have done what they do by the time anything could replace them: a scuttle, a payment, a relief in flight, a convoy turned.

Section 13's readings and the owner's answers settle what each does. The ones that shape code:
- **Relieve at once goes to the settlement that falls first.** `FallsFirst` ranks a region's open "threatened" settlements by whether a force of the empire is docked there, then by siege clock, then by body index.
- **An empty store stops its region.** A pool's flowing rate counts no positive share of a settlement whose region has an empty store. The Universe works the region's rates out again whenever a store's empty flag changes, at the predicted empty time or at a delivery.
- **Rationing ends at the next delivery** into the rationed store, through `Governor::Delivered`, which the Universe calls on every positive delivery and convoy arrival.
- **The trader sells at 4 materials a propellant**, one above D57's value of 3.

### Convoys

**`GameLogic::Convoy`** is freighters carrying one cargo between two settlements: its two stores, what it loaded and what it delivers, its thrust, its departure, its flight's arrival and its arrival, and its state. **`ConvoyRoute`** is a convoy pattern that sails again every so many days. Event kinds 16 to 18 are a departure, an arrival and a route's next sailing.

**A convoy is met only at the ends of its flight** (the owner's answer): a hostile force docked at its origin takes its cargo as it leaves, and one docked at its destination as it arrives. The first hostile force there carries the cargo, as a sack's is carried (ADR-010). Stand off moves the arrival a day later; Turn back flies it home in as long as it has flown, and its cargo goes back to its own store.

**`AddConvoys` is kept apart from `MakeRulersDesk`.** The desk's figures for S4.1, a store with no convoys, are read without them; a test or a run that wants section 12's traffic adds it.

### Summaries

**A region whose news takes longer than an hour to reach a seat** sends that seat one summary a day, at the hour the run started, by event kind 19. Whether a seat is far is worked out when the region sends, so it changes as the seat moves. Anything with a clock breaks through at once (D51): situations, fights, sieges, last transmissions, a shadow's sighting, and answers to orders. A summary carries the tracks changed since the last one and the region's stores.

### The save

Everything above is in version 5 of the save (ADR-006).

## The sweep

S4.4 asks that no response be never the best answer or always the best answer. D57 says how "best" is counted. The sweep runs each state of the world twice:
- once with the threat and the response standing as the region's doctrine;
- once without the threat, under the default doctrine, as the common baseline.

It counts what is lost for good, in materials, against that baseline. That is 20 a point of strength, 3 a unit of propellant, and materials at face value. Use that rationing saved is taken off what the stores hold, because the stores hold it only because the region went without. A response within one material of the least is a best answer.

**The baseline is common.** An earlier harness measured each response against a baseline that ran with the same doctrine. When the threat opened nothing, the response still acted in the baseline and cancelled itself out. A second bug was found and fixed: a run that advanced inside its own setup, to time a raider's stay, dropped the saving that rationing made meanwhile, so every response's loss fell by 6 materials a day of stay.

**Measured**, with the harness outside the repository, GCC 13 at -O2, seed 20261205 and stream 100, the stream the test uses. The full sweep of 906 runs takes 74 seconds. Each row gives, for a value of the swept variable, the responses within a material of the least:

| Situation and state | Swept | What is best |
|---|---|---|
| 1. Inbound, Vesper Works | strength 1–12 | 1: all; 2: Stand to; 3: all; 4: Stand to and Cover; 5–12: Shadow |
| 1. Inbound, Farpoint | strength 1–12 | 1: all; 2: Stand to and Cover; 3: Cover; 4–12: Shadow |
| 2. Assault, Tuve | strength 1–12 | 1–5: Hold and Scuttle; 6–12: Buy them off |
| 2. Assault, Vesper Works with 10 materials | strength 1–12 | 1–3: all; 4–12: Scuttle |
| 2. Assault, Vesper Works | strength 1–12 | 1–3: all; 4–12: Buy them off |
| 2. Assault, Pale Harbor | strength 1–12 | 1–5: all; 6–12: Buy them off |
| 3. Threatened, Brask | strength 1–12 | 1–7: both reliefs; 8–9: Relieve at once; 10–11: Stay; 12: all |
| 3. Threatened, Tuve | strength 1–12 | 1–5: Relieve when the clock starts; 6–11: Relieve at once and Stay; 12: all |
| 3. Threatened, Vesper Cut | strength 1–12 | 1: both reliefs; 2–3: Relieve at once; 4–12: all |
| 4. Convoy to Halla, raider of 12 | stay 0–48 h | 0: Press on; 4–24: Stand off; 28–48: Turn back |
| 5. Home low, no convoys | days left 1–10 | Emergency run at every level |
| 5. Home low, convoys due | days left 1–10 | Ration at every level |
| 5. Home low, Vesper at its reserve | days left 1–10 | 1: Ration and the run; 2–5: Buy; 6: Ration and Buy; 7–10: Ration |

What the sweep found, beyond the table:
- **Hold is never the only best answer.** At Tuve against 1 to 5, Hold and Evacuate and scuttle lose exactly the same, and both lose less than Buy them off. No state was found where Hold beats both, so the test holds it to a tie for best.
- **Situation 4 needs a raider that can stay.** At Brask a raider of 2 is chased off by Home's reserve about six and a half hours after it docks, and a raider strong enough to stay sacks Brask a day after it docks and goes home. Either way it is gone before a convoy standing off arrives, and Turn back is never best. At Halla a raider of 12 beats the Home Squadron and holds the port, and the stay decides.
- **Situation 5 at the old price.** With the trader selling at 3, Buy was the best answer in all three states. At 5 it was best in none. The owner set the price at 4.

**`SweepTests`** in `GameLogicTests` holds, for each situation, three named states from this table. Each response must be best in its own state and must not be best in the next. It passes at streams 100 to 107. Averaged over streams 100 to 103, the sweep keeps the table's shape: situations 4 and 5 are unchanged, and some boundaries of situations 1 and 3 move by a strength. It costs 60 desk runs. That is about 6 seconds under GCC at -O1 and 36 seconds at -O0 in this container. On the fortnight, CI's Debug build ran about 13 times slower than GCC at -O1 here: 15.9 s against 1.24 s. So the test will add roughly a minute and a half to CI, and its own time is to be read from CI's log. The full sweep stays outside CI for that reason.

## How it is held

These were run and passed under GCC 13 in this repository's cloud container, and under AddressSanitizer and UndefinedBehaviorSanitizer.

**`CommonLogicTests`:**
- `InboundTests`: a held burn carried on to now; a braking contact at rest where it stopped; a contact within a kilometre is at the settlement; the 24-hour reach at 0.8 and 1.25 of its distance, at the settlement, moving away and closing.
- `PlaceViewTests`: stage 4's records, and a view holding situations and stores, survive a save.

**`GameLogicTests`:**
- `DoctrineTests`: each response does what section 13 and its readings say; act-by for each situation; orders that land, lapse and change doctrine; relief at once drawn to the settlement that falls first; an empty store stopping its region; rationing ending at the next delivery.
- `ConvoyTests`: section 12's convoys arrive on their times; a convoy is met only at its ends; stand off and turn back; a standing turn back given in time to land before the midpoint; convoys survive a save.
- `SummaryTests`: an assault at the Pale reaches the seat at once; a far region's daily summary carries its stores, and a near region sends none.
- `SweepTests`: the sweep's named states, above.

**Mutations.** Each of these was tried alone, and each failed at least one test:
- an empty store that does not stop its region;
- rationing that does not end at a delivery;
- relief at once sent to any threatened settlement, which `RelieveAtOnceGoesFirstWhereThereIsNoGuard` was written to catch, since the first test of it passed with the mutation;
- a standing Turn back given at the ordinary act-by;
- the governor's word landing at once, which the Turn back test catches only since it was tightened to two seconds before the midpoint;
- the trader selling at 3.

Three survive, and are left so:
- **An inbound act-by allowed to move later**, and **a superseded reassessment left pending**, change how many events fire and not what happens in any test's scenario. The counts above are what hold them; no test does.
- **Cover never spent at the meeting.** After a fight one side always leaves: a raider that falls back ends the situation and its undo clears the cover, and a guard that withdraws clears its own. The clear inside the engagement matters only when a second hostile side meets the guard in the same arrival, and the MVP has one raider empire.

## What it costs

- **A governor looks at every track for every settlement** of its region on each assessment, and every 30 minutes while a contact threatens. That is a handful in the MVP.
- **The sweep test is the slowest test in the repository.**
- **Act-bys are not cancelled.** A stale one fires and does nothing, which is a little of the queue for a simpler rule.

## What it forecloses

- Convoys met in flight. Covering a convoy's route would reopen this.
- A governor that reads the truth of anything it does not hold. Its routine reads its region's view, and a test that the view decides is the only check of that rule; R18 would be the place to make it a rule (GameDesign section 10).
- Re-running the full sweep in CI. It is run by hand, and this ADR is updated, when a response, a value in `Tuning.h` or section 12 changes.
