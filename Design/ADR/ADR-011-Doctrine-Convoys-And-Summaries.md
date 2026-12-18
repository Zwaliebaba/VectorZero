# ADR-011 — Doctrine: situations, responses, act-by, convoys and summaries

Status: accepted, 5 December 2026. Written with stage 4 of the MVP plan (S4.4, S4.5 and S4.10). Amended the same day for the owner's decisions on the scripted nights (S4.11; `GameDesign.md` D55, amended): the default to an unknown contact, and when a cover goes out. Amended again the same day for the owner's decision that a situation's act-by is reported when it opens and whenever it moves (MvpPlan section 13), and for the decision that a region's daily summary goes to every seat of its empire, near or far (`GameDesign.md` D60).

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

**A situation** (`CommonLogic::Situation`) is a record with an id given out in order by its region, what it is about, its contact for situation 1, when it opened, its act-by, the response applied and whether by order, and when it ended. It is never removed. It is reported to every seat at once when it opens, with its act-by; whenever its act-by moves before it is answered; when it is answered; and when it ends (D51).

### Act-by, and the governor's word

**Act-by** is worked out by 3.11's table, and by the readings and answers of section 13 where the table is silent. Each change of act-by schedules event kind 10 carrying the situation. One that fires for a situation already answered, ended, or whose act-by has since moved changes nothing. That is cheaper than finding and cancelling the old one, and it is what ADR-006 already allows.

**Each move of act-by is reported** (the owner's decision of 5 December 2026). `Governor::UpdateActBy` works act-by out again and schedules it. `Open` calls it before the opening report goes, so the situation is never reported once without its act-by and again with it at the same moment. `Assess` calls it for every open, unanswered situation and sends the situation again when it moved. The seat therefore holds the governor's own estimate, as MvpPlan 3.5 says it should. Before this, the opening report carried no act-by and a move was not reported, so the seat usually first heard an act-by in the report that doctrine had applied, and until then the desk and the ledger stood the arrival in for it (ADR-013).

It costs messages, not bytes. The stage 3 fortnight of `ScaleTests` sends 634 messages where it sent 491, and fires 607,319 events where it fired 607,176: one delivery for each message more. Its save stays at 25,637 bytes. Without the act-by in the opening report it would send 717. Those are `ScaleTests`' log line under GCC 13 at -O1 in this container, before and after the change and with the opening report's act-by taken out.

**Re-measured** after main's generated raid plan (ADR-014) was merged in, the same way: main at 968fe3a sends 595 messages, fires 607,863 events and saves 29,742 bytes; with act-by reported it sends 789, fires 608,053 and saves 29,432. Why the save is 310 bytes smaller was not traced.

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

### The default to an unknown contact, and the cover

The first scripted nights (`Design/Playtests/Rules1-Checks.md`) found that a ruler's presence decided what a raid cost, both ways, and the owner decided that the default should shadow as a waking ruler would and that a cover should never trade works it would hold for a field it would lose. The engine reads both as follows, and the owner confirmed both readings the same day (MvpPlan section 13):
- **`Governor::DefaultFor`** is the default wherever doctrine has nothing to apply: no standing answer, or one whose condition does not hold. For "unknown contact inbound" it is Shadow where a shadow can go and the guard at the settlement, counted without its dug-in point, would refuse the contact as the region's view counts it at the region's accepted odds; otherwise Stand to. For every other situation it is the catalogue's default. `CommonLogic::DefaultResponse` stays Stand to: it is the catalogue's word, and the governor's reading of the odds is not the catalogue's to make.
- **Cover the approach** is allowed only where the guard, without its dug-in point, outnumbers the contact as counted, the middle of its band. The band is a point either way (D52), so a guard that goes out then holds the field against the most the contact can be, by a tie at worst, which goes to it as the side there first. Every accepted odds allows such a fight, so the region's odds are not read.
- **A standing Shadow is unconditional**, as before: a ruler who wants every contact looked at keeps that answer.

Two readings of the cover were run over the set of nights on streams 100 to 107. A guard that at least equals the contact as counted failed G1 on stream 101, where a raider of 5 is counted 4: a waking ruler covered, lost the field the guard holds dug in, and paid 20 to buy the raider off. A guard that outnumbers it holds G1 on all 144 night-rules of the eight streams. The owner decided on the second and rejected the first on that measurement.

The owner also accepted what the default costs a defender: a guard it shadows refuses at home as well, so Pale Harbor falls to a raider of 3 and a capture of Vesper Works keeps its guard (`Design/Playtests/Rules1-Checks.md`, *The attacker's bill*).

A lost track was already not inbound (`IsInbound` returns false for `TrackState::Lost`); `TrackTests` now holds that.

The amendment moves the stage 3 fortnight of `ScaleTests` a little, because the default now shadows some of its contacts: 607,176 events against 607,164, 491 messages against 482, and a save of 25,637 bytes against 25,447. Those are `ScaleTests`' log line under GCC 13 at -O1 in this container, before and after.

### Convoys

**`GameLogic::Convoy`** is freighters carrying one cargo between two settlements: its two stores, what it loaded and what it delivers, its thrust, its departure, its flight's arrival and its arrival, and its state. **`ConvoyRoute`** is a convoy pattern that sails again every so many days. Event kinds 16 to 18 are a departure, an arrival and a route's next sailing.

**A convoy is met only at the ends of its flight** (the owner's answer): a hostile force docked at its origin takes its cargo as it leaves, and one docked at its destination as it arrives. The first hostile force there carries the cargo, as a sack's is carried (ADR-010). Stand off moves the arrival a day later; Turn back flies it home in as long as it has flown, and its cargo goes back to its own store.

**`AddConvoys` is kept apart from `MakeRulersDesk`.** The desk's figures for S4.1, a store with no convoys, are read without them; a test or a run that wants section 12's traffic adds it.

### Summaries

**Every region sends each seat of its empire one summary a day,** at the hour the run started, by event kind 19. Anything with a clock breaks through at once (D51): situations, fights, sieges, last transmissions, a shadow's sighting, and answers to orders. A summary carries the region's stores, and to a seat whose news from the region takes longer than an hour, the tracks changed since the last one as well. Whether a seat is far is worked out when the region sends, so it changes as the seat moves.

The first version sent summaries to far seats only, so a seat never heard the stores of a region near it: over the one-raid week the Regions tab said "no report yet" for Home and Vesper (Archive/Interface.md, section 15). The owner decided on 5 December 2026 that the near seats get the same summary (D60). A near seat is sent the stores and not the tracks, because a near region relays each change of a track at once; sent again, a reading the seat already holds would be heard a second time, later, and `PlaceView` would take the later hearing as the reading's. That the near seat gets the stores only was first read from the engine; the owner confirmed it the same day (D60).

It costs a message a day for each near seat and region. The stage 3 fortnight of `ScaleTests` sends 817 messages where it sent 789, fires 608,080 events where it fired 608,053, and saves 29,715 bytes where it saved 29,432. Those are `ScaleTests`' log line under GCC 13 at -O1 in this container, before and after the change.

### The save

Everything above is in version 5 of the save (ADR-006).

## The sweep

S4.4 asks that no response be never the best answer or always the best answer. D57 says how "best" is counted. The sweep runs each state of the world twice:
- once with the threat and the response standing as the region's doctrine;
- once without the threat, under the default doctrine, as the common baseline.

It counts what is lost for good, in materials, against that baseline. That is 20 a point of strength, 3 a unit of propellant, and materials at face value. Use that rationing saved is taken off what the stores hold, because the stores hold it only because the region went without. A response within one material of the least is a best answer.

**The baseline is common.** An earlier harness measured each response against a baseline that ran with the same doctrine. When the threat opened nothing, the response still acted in the baseline and cancelled itself out. A second bug was found and fixed: a run that advanced inside its own setup, to time a raider's stay, dropped the saving that rationing made meanwhile, so every response's loss fell by 6 materials a day of stay.

**Measured**, with the harness outside the repository, GCC 13 at -O2, seed 20261205 and stream 100, the stream the test uses. The full sweep of 906 runs takes 81 seconds. Each row gives, for a value of the swept variable, the responses within a material of the least:

| Situation and state | Swept | What is best |
|---|---|---|
| 1. Inbound, Vesper Works | strength 1–12 | 1: all; 2: Stand to and Cover; 3: all; 4: Stand to; 5–12: Shadow and Cover |
| 1. Inbound, Farpoint | strength 1–12 | 1: all; 2: Stand to and Cover; 3: Cover; 4–5: Shadow; 6–12: Shadow and Cover |
| 2. Assault, Tuve | strength 1–12 | 1–5: Hold and Scuttle; 6–12: Buy them off |
| 2. Assault, Vesper Works with 10 materials | strength 1–12 | 1–3: all; 4–12: Scuttle |
| 2. Assault, Vesper Works | strength 1–12 | 1–3: all; 4–12: Buy them off |
| 2. Assault, Pale Harbor | strength 1–12 | 1–5: all; 6–12: Buy them off |
| 3. Threatened, Brask | strength 1–12 | 1–7: both reliefs; 8–9: Relieve at once and Stay; 10–11: Stay; 12: all |
| 3. Threatened, Tuve | strength 1–12 | 1–5: Relieve when the clock starts; 6–11: Relieve at once and Stay; 12: all |
| 3. Threatened, Vesper Cut | strength 1–12 | 1: both reliefs; 2–3: Relieve at once; 4–12: all |
| 4. Convoy to Halla, raider of 12 | stay 0–48 h | 0: Press on; 4–24: Stand off; 28–48: Turn back |
| 5. Home low, no convoys | days left 1–10 | Emergency run at every level |
| 5. Home low, convoys due | days left 1–10 | Ration at every level |
| 5. Home low, Vesper and the Pale at their reserves | days left 1–10 | 1: Ration and the run; 2–4: Buy; 5–7: Emergency run; 8: Ration and the run; 9–10: Ration |

Before the amendment of 5 December the two rows of situation 1 read: at Vesper Works 1: all; 2: Stand to; 3: all; 4: Stand to and Cover; 5–12: Shadow; at Farpoint 1: all; 2: Stand to and Cover; 3: Cover; 4–12: Shadow; and Brask's 8–9 was Relieve at once alone. No other row's verdict moved. Its figures did, wherever a guard now shadows and refuses a raider it used to stand to and fight: against the raider of 12 at Halla, Press on now loses 2.7 where it lost 149.6, because the Home Squadron no longer fights it and loses 7 points; at Vesper Works and Pale Harbor under assault, Buy them off loses 20.3 and 20.9 where it lost 21.2 to 81.2 and 21.8 to 101.8.

What the sweep found, beyond the table:
- **A cover the guard may not make is the default.** Where Cover's condition fails, the governor applies the default, so Cover ties for best wherever the default is best and is best alone only where the guard outnumbers the contact.
- **Hold is never the only best answer.** At Tuve against 1 to 5, Hold and Evacuate and scuttle lose exactly the same, and both lose less than Buy them off. No state was found where Hold beats both, so the test holds it to a tie for best.
- **Situation 4 needs a raider that can stay.** At Brask a raider of 2 is chased off by Home's reserve about six and a half hours after it docks, and a raider strong enough to stay sacks Brask a day after it docks and goes home. Either way it is gone before a convoy standing off arrives, and Turn back is never best. At Halla a raider of 12 holds the port, and the stay decides. Before the amendment of 5 December it beat the Home Squadron there; now the default shadows it, and the Home Squadron refuses it.
- **Situation 5 at the old price.** With the trader selling at 3, Buy was the best answer in all three states. At 5 it was best in none. The owner set the price at 4.

**`SweepTests`** in `GameLogicTests` holds, for each situation, three named states from this table. Each response must be best in its own state and must not be best in the next. Stand to's state is a raider of 4 at Vesper Works; it was 2 before the amendment, where Cover now ties with it. Situations 2 to 5 pass at streams 100 to 107. Situation 1 passes at streams 100, 102, 104 and 105, and fails at 101, 103, 106 and 107: at 101 the sensors count the raider of 4 low enough for the guard to accept it, so the default is Stand to, a cover the guard may not make falls back to it, and Cover ties with Stand to; at 103, 106 and 107 Shadow is best against it. Stand to is best alone where the default shadows and the guard dug in would still have won, and the band moves that strength from stream to stream: 4 at streams 100, 102, 104 and 105, 2 at 101, and 5 at 103, 106 and 107. No one strength holds it on all eight. Averaged over streams 100 to 103 before the amendment, the sweep kept the table's shape: situations 4 and 5 unchanged, and some boundaries of situations 1 and 3 moved by a strength; that average has not been run again. It costs 60 desk runs. That is about 6.3 seconds under GCC at -O1 and 36 seconds at -O0 in this container. On the fortnight, CI's Debug build ran about 13 times slower than GCC at -O1 here: 15.9 s against 1.24 s. So the test will add roughly a minute and a half to CI, and its own time is to be read from CI's log. The full sweep stays outside CI for that reason.

**The thousand fortnights.** MvpPlan S4.11 carries the sweep's measurement from states the designer names to fortnights the raid generator draws (ADR-014): each response to each situation that opens in a thousand generated fortnights, tried from the last ledger step before it opened, and read ten days after (`Tests/GameLogicTests/FortnightCheck.h`, results in `Design/Playtests/Rules1-Checks.md`). The full run is 8 to 13 CPU-hours under GCC 13 at -O2, two and a half to three and a quarter hours on four processes, and it stays outside CI for the same reason as the sweep: a driver outside the repository runs it, by hand, when doctrine, a value in `Tuning.h` or the generator changes. **`FortnightCheckTests`** holds its shape on the first eight hours of one fortnight, read twelve hours on: about 0.6 s under GCC at -O1, so roughly 8 s in CI at the factor of 13 above.

**Decided on 5 December 2026, and implemented the same day.** The owner settled what G1's first run left open (`Design/Playtests/Rules1-Checks.md`, which has the rerun's figures):
- **Cargo in flight is held.** What is lost for good is read from the stores and from the cargo aboard every convoy of the empire's that is still to arrive. A convoy that sails before the horizon no longer reads as its whole cargo lost. Its cargo is counted at the same rates as the stores. A convoy whose cargo was taken has none to count. The first run found three of Hold's six largest wins were that convoy and nothing else. The change applies to the sweep and to the thousand fortnights alike.
  - `CargoAboardOf` in `FortnightCheck.h` counts a convoy in flight for the store it will land in, or, turned back, for the store it left, at what it then carries; `SweepTests` counts the same.
  - It moved one state of the sweep. With Vesper alone at its reserve, an emergency run from the Pale, still in flight at the read, is no longer a loss: the run was best on days 2 to 9 and Buy on none. The table's last row and the test's state now draw the Pale to its reserve too. Before, with Vesper alone at its reserve, that row read: 1: Ration and the run; 2–5: Buy; 6: Ration and Buy; 7–10: Ration. The other two supply rows and the convoy row were swept again and did not move; the other rows' named states still pass, and were not swept again.
- **Buy them off's price rises with each payment to the same raider base** (`GameDesign.md` D61). The universe counts the buy-offs paid to each payee, an empire and its base, whichever region pays (universe format 9, ADR-006). The payee is the empire and base of the first raider paid. The price is `BUY_OFF_FIRST_PRICE_MATERIALS` raised by `BUY_OFF_PRICE_RISE_PERCENT` for each earlier payment: 100, doubling, so 20, 40 and 80, confirmed by the owner after the rerun. D63 and D75 then made the first price follow the loot, implemented on 6 December 2026 (below). A region still counts its own buy-offs, and they no longer set the price.
- **Buy them off is measured as a habit, and it alone.** In its branch, once it has answered the occurrence, it stays the region's standing answer to an assault until the read. So it answers that region's later assaults by raiders of the same base, at the price that base has risen to by then, wherever the earlier payments were made. Every other response is measured once and then goes back to the region's standing answer.
  - **The reason is the cost.** The owner wants the rising price to be what buying raiders off costs, and that cost only exists when the payment is repeated. Measured once, a buy-off is always a first payment at the first price, and the decision could not show.
  - **The one-shot figure is not run again.** A first payment's price is unchanged, so Buy them off measured once stays at 79.8% of decisive assaults. Rules1-Checks.md gives it beside the habit's figure, with how many branches paid a second time and what they paid.
  - A generated fortnight has one raider base, so the habit answers every later assault of its region. Only that region's assaults are answered by it; payments to the base by any region raise its price.
- **Some fortnights have no convoy due.** The raid generator makes a named share of its fortnights with none of section 12's convoys due, so that a supply alarm can meet the state where the sweep found the emergency run best. Every alarm of the first run had a convoy due, and the run was best in 0.7% of them.
  - `ConvoysDue` draws it from the run's seed on a stream of its own (`CONVOY_DRAW_STREAM`, 15): in `NO_CONVOY_FORTNIGHT_PERCENT` of seeds, 25, no convoy sails. It is drawn before the plan, which reads the convoys already sailed, so a fortnight with its convoys draws the plan it drew before. The hosted fortnight and the thousand fortnights both use it; a run of one raid and the drill keep their convoys as they were.
  - **How 25 was chosen.** It was set before the rerun and not fitted to its result. A quarter makes the fortnights with no convoy due a sample of their own, 254 of the thousand seeds 20261205 to 20262204, and leaves section 12's convoys the usual fortnight, as the design describes it. Nothing in the design says how often a fortnight has no convoy. The owner confirmed 25 after the rerun, on 5 December 2026.
- **G1 counts over decisive occurrences.** The band of 10% to 70% is read over the occurrences where some response on offer loses more than a material more than another. A tie within a material still counts as best for each response in it (MvpPlan section 15).

**The rerun**, with all of the above, on the same thousand seeds (`Design/Playtests/Rules1-Checks.md`, *The rerun*): G1 fails on two responses. Buy them off is best in 82.5% of decisive assaults as a habit, against 79.8% measured once; Shadow in 71.8% of decisive inbound contacts. Emergency run is best in 30.6% of decisive supply alarms, against 0.7%, and every other response is inside the band. Of 5,046 Buy them off branches, 951 paid a second time or more, at a median of 40 materials and a 90th percentile of 80; Buy them off is best in 81.7% of decisive assaults whose branch paid again and in 84.0% of those that paid once. The counterfactual arm took 6,540 s on four processes.

**Decided on 5 and 6 December 2026, and implemented on 6 December** (`GameDesign.md` D63, refined by D75 and D76, and settled by D77):
- **The buy-off price follows the loot.** The first price to a raider base is the larger of `BUY_OFF_FIRST_PRICE_MATERIALS`, 20, and `BUY_OFF_LOOT_SHARE_PERCENT` of what the raiders could sack at that moment, counted in whole materials and rounded down. D61's doubling for each earlier payment to the same base applies on top of it, as before. The floor is the owner's, D75: a raid on a region with little to take still costs the raiders' least price.
  - **The loot is what a sack would take now**: half of what each store of the governor's region holds above its reserve, as a siege that falls takes it (`Universe::SackLootOf`, which `TakeHalfAboveReserve` shares). Materials count as they are; propellant is valued at the trader's `TRADER_MATERIALS_PER_PROPELLANT`, 4 materials a unit, which is what the region would pay to buy it back. The price is read when the governor decides and again when it pays, so a store that changed between the two moves it.
  - **Why the share starts at 50%.** It was chosen before the rerun and not fitted to it. A buy-off is paying part to save the rest (D63), and half is the middle of that range: it commits to neither end, a price near nothing, which is where the 20-material price left Buy them off best in 82.5% of decisive assaults, or the whole loot, at which paying saves nothing and the answer is never worth giving. The rerun says which way to move it. After it, the owner settled the share at 50% (D77).
- **A buy-off is paid in kind** (D76). The raiders take the price from the stores they would have looted, the region's own: its materials first, down to their reserve, and then its propellant, down to its reserve.
  - **How a payment in kind is valued.** A unit of propellant is taken for every `TRADER_MATERIALS_PER_PROPELLANT`, 4, materials of the price still owed, the same rate at which the loot was valued, rounded up to the tenth of a unit, so the raiders are never paid less than they asked, and over by at most three tenths of a material. What a region has paid is kept at that value: a materials tenth for a materials tenth, four for a propellant tenth.
  - **Where it is offered.** Wherever there is loot to take, any store above its reserve, or wherever the stores above their reserves cover the least price of 20. Where there is neither, the default applies.
  - **How the floor reads when the stores cannot cover it.** The raiders never take a store below its reserve, so the price is capped at what lies above the reserves: where that is less than the least price of 20, or than a price D61 has doubled, they take all of it and go. A first price of half the loot is never capped, since the loot is half of what lies above the reserves and the price half of that. The other reading, that a price the stores cannot cover is not on offer, would contradict "offered wherever there is loot to take". The owner confirmed this reading on 6 December 2026 (D77).
  - **What it changes at once.** Buy them off no longer waits on the materials store alone. `FortnightCheckTests`' fortnight shows it: at Vesper Works the raiders are paid 54 materials' worth, the region's materials above their reserve and then propellant, where D63 alone left it not on offer. The sweep's scuttle state moved with it: Vesper Works with 10 materials, under their reserve of 20, still had propellant above its reserve to pay in kind, so `SweepTests` now also draws Vesper's propellant to 20, under its reserve of 42, and Buy them off is not on offer there. That state was checked at the test's stream; the full sweep was not run again.
- **The seat is told the price of the moment.** Every report of a settlement under assault by raiders carries what buying them off costs as the governor last priced it (`Situation::buyOffPriceTenths`, universe format 11, ADR-006): on opening, on each move of its act-by and on the decision, and not after it ends. The Briefing's comparison shows that price, rounded up to a whole material, where it showed the catalogue's 20 before, and shows none where the governor reported none. It is the governor's figure, carried by light like the act-by, because the seat knows neither the stores' reserves nor what other regions have paid. The governor does not report again only because the price moved: a store changes every minute, and a report for each change would fill the seat's desk.
- **The habit's prices are what was spent.** Each governor keeps what its buy-offs cost, valued as above (format 11), and the habit's branch reads it across the ledger step a payment falls in, where before it worked out the price from the count.

**The rerun**, with D63, D75 and D76 and the share at 50%, on the same thousand seeds (`Design/Playtests/Rules1-Checks.md`, *The rerun with the buy-off paid from the loot*): G1 still fails on Buy them off, best in 85.6% of decisive assaults as a habit, against 82.5% before. Evacuate and scuttle falls from 17.0% to 14.0% and Hold from 10.5% to 10.1%, six assaults above G1's floor; both stay inside the band. Nothing outside the assault moved. The first price has a median of 42 materials; 265 of 5,113 first payments, 5.2%, were capped under the least price by the stores. Of the habit's branches, 51.7% paid a second time or more, against 18.8% before: paid in kind and capped at what lies above the reserves, a later payment is on offer where a second payment of 40 from the materials store alone was not. Hold's three largest wins of the rerun before now go to Buy them off as a habit, which pays the second raider as well. The owner accepted the result on 6 December 2026 (D77): buying them off stays the usual right answer to an assault the defence cannot win, the share stays at 50%, and check 1 is recorded as over for Buy them off and accepted, as Shadow's was. The counterfactual arm took 7,714 s on four processes.

## How it is held

These were run and passed under GCC 13 in this repository's cloud container, and under AddressSanitizer and UndefinedBehaviorSanitizer.

**`CommonLogicTests`:**
- `InboundTests`: a held burn carried on to now; a braking contact at rest where it stopped; a contact within a kilometre is at the settlement; the 24-hour reach at 0.8 and 1.25 of its distance, at the settlement, moving away and closing.
- `PlaceViewTests`: stage 4's records, and a view holding situations and stores, survive a save.
- `TrackTests`: `ALostContactIsNotInbound`, a dark contact outside all cover whose last report put it inbound, against a held one and a bounded one.

**`GameLogicTests`:**
- `DoctrineTests`: each response does what section 13 and its readings say; act-by for each situation; orders that land, lapse and change doctrine; relief at once drawn to the settlement that falls first; an empty store stopping its region; rationing ending at the next delivery; a cover that would not hold the field staying in its works (`ACoverThatWouldNotHoldTheFieldStaysInItsWorks`, a raider counted at the guard's own strength); and the default shadowing a contact the guard would refuse outside its works and standing to against one it would accept (`TheDefaultShadowsAContactTheGuardWouldRefuseOutsideItsWorks`); a buy-off's price rising with what its raider base has been paid by any region, kept by a save (`BuyOffPriceRisesWithTheBaseWhereverPaid`); the price as half the loot, never under 20 and doubling on top (`TheBuyOffPriceIsHalfTheLootAndNeverUnderTwenty`, `BuyThemOffPaysHalfTheLootThenTwiceIt`); payment in kind, materials then propellant and no store below its reserve (`BuyThemOffPaysInKindAboveTheReserves`), all above the reserves taken where they are short of the floor (`BuyThemOffShortOfTheFloorTakesAllAboveTheReserves`), and nothing on offer where nothing lies above them (`BuyThemOffWithNothingAboveTheReservesGivesWayToHold`); and the seat's comparison showing the price the governor reported (`TheSeatHearsTheBuyOffPriceOfTheMoment`).
- `ConvoyTests`: section 12's convoys arrive on their times; a convoy is met only at its ends; stand off and turn back; a standing turn back given in time to land before the midpoint; convoys survive a save.
- `SummaryTests`: an assault at the Pale reaches the seat at once; a far region's daily summary carries its stores; a near region's carries its stores and not its tracks, which keep the moment they were first heard (`ANearRegionsSummaryCarriesItsStoresAndNotItsTracks`).
- `SweepTests`: the sweep's named states, above.

**Mutations.** Each of these was tried alone, and each failed at least one test:
- an empty store that does not stop its region;
- rationing that does not end at a delivery;
- relief at once sent to any threatened settlement, which `RelieveAtOnceGoesFirstWhereThereIsNoGuard` was written to catch, since the first test of it passed with the mutation;
- a standing Turn back given at the ordinary act-by;
- the governor's word landing at once, which the Turn back test catches only since it was tightened to two seconds before the midpoint;
- the trader selling at 3;
- the default to an unknown contact left at Stand to;
- a cover allowed at the region's accepted odds, the reading before the amendment;
- a cover allowed where the guard equals the contact as counted, which only `ACoverThatWouldNotHoldTheFieldStaysInItsWorks` catches;
- a lost track counted as inbound, which only `ALostContactIsNotInbound` catches;
- a near region's summary not sent at all, as before D60, and a near seat sent the tracks with the stores: each fails `ANearRegionsSummaryCarriesItsStoresAndNotItsTracks`.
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
- Measuring another response as a habit, as Buy them off is, without a reason of the same kind: a cost the response carries only when it is repeated.
- Re-running the full sweep, or S4.11's thousand fortnights, in CI. Each is run by hand, and this ADR or Rules1-Checks.md is updated, when a response, a value in `Tuning.h`, section 12 or the raid generator changes.
