# Vector:Zero — MVP Validation Plan

Review of 4 December 2026. A proposal that sits beside `MvpPlan.md`; it does not replace it and `MvpPlan.md` has not been edited.

**What this is.** `MvpPlan.md` says how to build the first playable. This file says what the first playable has to find out, in what order, how to tell a yes from a no, and what each answer changes. Its recommendation is to **proceed with modifications**: the destination of D30 (an engine-drawn build of the real game) is kept, and the route, the scenario and the test protocol change.

**Where the numbers come from.** Hours are one reviewer's estimates (Agent 10) under stated assumptions: one experienced developer writing by hand, nothing carried over from the sibling repositories. Thresholds in the pass and failure criteria are the reviewers' judgement and have not been measured against anything. Their value is that they are written down before anything is played. The owner should change any of them he disagrees with, before day one and not after.

## 1. The principle

Three rules, agreed without dissent in the review's debate.

1. **Every stage ends on a gameplay question,** with its pass and pivot criteria written before it is played.
2. **Someone other than the owner plays from the first gate,** and at least once someone plays to break it. A build's author is a valid subject for a *stop* test (if even he does not want the next visit, the loop is in trouble) and not for a *go* test.
3. **Nothing visual is stopped on text evidence alone.** A console "no" on pace or feel is weak evidence; a "yes" is strong; dominance in the rules does not depend on the interface at all.

## 2. Hypotheses to validate

Ordered by how badly each could sink the game. "Risk" is the number in `GameDesign.md` section 9; "H" is the hypothesis in the review brief; "F" the consolidated finding.

| ID | Hypothesis | Source | First gate that can test it |
|---|---|---|---|
| V-01 | Commanding by report and doctrine is fun: read, decide or set a standing answer, wait, read the outcome | Risk 1; F-02 | G0 |
| V-02 | An outcome produced by a standing answer feels like the player's own | D7; risk 1 | G0 |
| V-03 | The catalogue offers real choices; no response is dominated or dominant | Risk 3; F-04 | G0 (desk check), G1 |
| V-04 | With operations the player starts things, and the loop stops being an inbox | H1; F-01 | G0 |
| V-05 | Waiting is anticipation: there is something to check on a quiet visit | H6; F-25 | G1, G2 |
| V-06 | The delay decides things, somewhere a player actually is | H2; F-03 | G1 |
| V-07 | Being at the screen at the right hour buys nothing a standing order could not have bought | H4; F-05, F-06 | G1 |
| V-08 | Someone returns unprompted for a week | Risk 2 | G2 |
| V-09 | A loss tells its story and has a next step | D11; F-05 | G2 |
| V-10 | Supply bites: one lost convoy is a decision, and fast against cheap is a choice | H6; F-11, F-15 | G0 (desk check), G2 |
| V-11 | Old and uncertain information is readable on a handheld by someone who did not build it | Risk 4; F-21 | G3 |
| V-12 | A human neighbour, a 24-hour siege and free talk produce play, and neither player sets an alarm | D13, D15; F-26 | G4 |
| V-13 | One human among autopilot neighbours and seeded raiders is still a game after the first conquest | D18; risk 5; F-23 | Solo month, after G2 |
| V-14 | The first session earns a second | D23; H7; F-17 | G0 (paper), G5 (built) |
| V-15 | An attack still pays once the protections and the drains are in | F-19 | G0 (desk check), G1 |
| V-16 | A universe that is never wiped can be tuned | H5; F-15 | Headless run, any time after G1 |

What the MVP cannot test, whatever its scope: retention beyond a few weeks; anything that needs a population (placement, alliances at scale, honours); a server. It should say so. In particular `MvpPlan.md` section 1 claims risk 5 (a believable AI neighbour), and its own "Out" list removes every AI ruler.

## 3. The gates

### G0 — Paper. This month. No code.

Three things, none of which delays stage 0 or stage 1.

**G0a. The Ruler's Desk, twice.** The sitting written for D29 still exists in the repository's history (`Design/PaperPlaytest.md` at commit `cb7bf77`): about twelve visits, one person as the ruler, one as the universe, a plan sealed beforehand.

- *Sitting 1:* as written.
- *Sitting 2:* the same sealed plan, with three operations authored by the ruler at the start (an aim, a force and thrust, one end condition; the universe reports when each report is due and says "overdue" when one is not). The plan gives the raiders a base near Vesper that can be found and struck.
- *Sitting 3, the attacker's desk:* one person plays only the attacker against the scenario with the public rules, and is told to be unpleasant: a probe followed by a strike inside the delay, a phantom contact held for three days, a night arrival at double strength.
- *Who:* someone other than the owner in the ruler's chair for at least one sitting. The owner watching a ruler is worth more than the owner being one.
- *Every ruling the universe has to make on the spot is a finding.* Three are already known (ConsolidatedReview F-04): "delay" costs one point or half the force; whether the dug-in point counts towards who holds the field; whether "outnumbered" applies to a guard at its own settlement.

**G0b. A first week on paper.** One person plays the universe from D23's rules; the player is someone who has not read the design. Log the items, decisions and minutes of each visit. Must be done before S1.2 fixes the layout of the system, because the first far asset and the growth rate are layout and tuning figures.

**G0c. Desk checks.** Scripts and one-page ledgers, kept out of the repository or under `Tools/`:

- Enumerate every response over strengths 1–12 under the written rules. A response that is never best is a finding.
- The attacker's ledger: the bill and the prize for every target in the scenario under each proposed stack of protections.
- The fortnight ledger: each pool, day by day, with zero, one, two and three convoys lost.
- For each response, the cheapest action that triggers it and what it costs each side.

### G1 — Console, compressed

*Build:* the `Simulation` library with a console driver that prints the desk and the ledger as text and reads a number; two situations first, chosen after the paper repair, then five; the logs and the speed switch (S5.4, S5.5 brought forward); a seeded raid generator beside any authored plan; the delay scale as a named constant.

*Runs.*

- **Dominance:** a thousand generated fortnights under fixed policies.
- **The delay:** the same generated fortnights at real c, at c ÷ 5 and at infinite c, same policy, decisions compared.
- **Presence:** one scripted night (ConsolidatedReview scenario 5.5) for a four-visit player, a half-hourly player and a bot, under each candidate rule set.
- **People:** the owner and two others each play a compressed fortnight in under an hour.
- **Scale:** a headless neighbourhood of twenty empires, measured for events, messages and bytes per day. This is risk 6, moved from S5.3 to here.

### G2 — Text, real time, seven days, twice

*Build:* five situations, convoys, supply, the thin operation, one aim (the raider base), one founding. The console is the postman for outsiders: it writes each player's digest to a chat they already use and reads their orders back.

*Protocol.*

- Two runs of seven days on different seeds, not one of fourteen. Three sealed plans exist before the first; at least one was written adversarially.
- The owner visits when he wants to. No instruction about cadence.
- Two or three people who did not build it play by chat.
- One early loss is scripted (an exposed outpost falls in the first days) and one re-founding is allowed.
- After the last day of the second run, five days away, then a return.
- One arm of three real days at a second delay scale, once operations exist.
- A run folder both devices reach; a three-day shakedown before anything counts.

### G3 — Engine, tablet

*Build:* the engine and four list screens: a desk grouped by what can still be decided, opening on the player's own operations; the composer; a ladder of regions by light-time, with doctrine; an "expected" list. Three fixed map framings; no free zoom.

*Test:* three people who did not build it, ten minutes each, on the tablet. Before the build exists, the same three read the far-frontier wireframe on paper (Agent 07's review, wireframe 2).

### G4 — Two seats, seven days, by file

*Build:* views indexed by seat; the console as referee, reading each seat's orders from a shared folder and writing each seat's digest. Two people, each with a home and one outpost on the moons of one planet; talk on whatever chat they already use (D15). No network code, no accounts, no server.

### G5 — The first hour, built

*Build:* founding, a build queue, surveys. Last, because it needs the most that is outside the MVP and because the paper version (G0b) has already had its say.

### Beside the gates

- **A solo month** on the console after G2: one human, autopilot settlers, raiders with bases launched by a seeded rule.
- **A headless two-year run**, any time after G1: a veteran against a newcomer who joins at month 21, with and without upkeep and store limits.

## 4. Instrumentation

Everything here is a column or a line of text; none of it needs a screen.

**`Visits.csv`** (S5.4): start, end, length, entries shown, actions taken. Add: expected beats that landed during the gap before this visit; whether the "expected" list or timeline was opened on a visit with nothing to decide.

**`Choices.csv`**: every response, chosen or applied. Add one column each for:

| Column | Settles |
|---|---|
| Did this action begin from a report, or from the player? | V-04 |
| Decided in person, or applied by doctrine? | V-07 |
| The window: from sighting to act-by | V-07 |
| Could an order have arrived in time? Could it have with instant signals? | V-06 |
| The thrust chosen, and the alternatives offered | V-10 |
| The situation's standing answer, and whether it was the governor's default | V-03 |

**Per pool, per day:** the lowest reserve reached. **Per day:** doctrine changes; operations started.

**For the scaled-delay arm:** the time from a tap to its confirmation, for orders at home.

**`Events.log` beside `Beliefs.log`**, as planned: the true course of events against what the seat believed when each was received.

**At every visit, not once at the end:** "did you want this visit?" and "do you want the next one?"

**At the debrief,** the plan's seven questions, plus:

- What were you trying to achieve this week?
- For every doctrine-applied event: would you have chosen or ordered differently in person?
- Which losses would being awake have prevented?
- After the scripted loss: what was the first thing you tried to do?

## 5. Success and failure criteria

Written before play. "Pivot" means change the design and repeat the gate; it does not mean stop.

| Gate | Hypothesis | Pass | Fail or pivot |
|---|---|---|---|
| G0a | V-01, V-02 | Of about twelve decisions at least four felt like real choices; every situation had two responses seriously weighed; the ruler asks for another sitting | Fewer than three real choices, or no wish to go on: rework the catalogue or add an aim, and repeat for an evening. After three flat rounds, reopen D7's catalogue model under D8 |
| G0a | V-04 | The sitting with operations earns a clearer "yes" to "did you want the next visit?" than the sitting without | No difference: withdraw the operation from the first playable and keep only the reordered desk |
| G0a, sitting 3 | V-07, V-15 | The attacker is truly unsure of the outcome of at least two strikes before launching them | Every strike can be written down in advance: the fight and siege rules are still solved; repair again before S4.2 |
| G0b | V-14 | At three visits a day, six visits in ten hold a decision the player cared about, with nothing invented beyond the rules. After ten minutes the player can say, unprompted, what they are waiting for, when they will know, and when they would come back | The player cannot: redesign what the outpost offers (open question 13) before the layout is fixed |
| G0c | V-03 | Every response is best in a state the designer can name | A response that is never best, or always best, is changed before it is coded |
| G0c | V-10 | One lost convoy reaches act-by inside the run; a 1 g sortie by the main squadron is affordable and felt | The reserve outlasts the run: retune from the ledger, not from a guess |
| G0c, G1 | V-15 | At least one productive site repays its capture inside about six weeks; raiding stores at range does not pay | No target pays: a protection comes out, the most recently added first |
| G1 | V-03 | Across a thousand fortnights no response is best in under 10% or over 70% of its situation's occurrences | A dominated response: change the catalogue before more tests are written |
| G1 | V-01 | Players can say why an outcome happened; two of three ask for another fortnight | They cannot say why: fix the report before any screen is drawn |
| G1 | V-06 | At the Pale, a third or more of decisions differ between real c and infinite c | Fewer than about one in five differ: at that distance the delay is decoration. Read the c ÷ 5 run and take decision OD-06 |
| G1 | V-07 | The difference in irreversible loss between the three visiting patterns is under a tenth of a week's output | Larger: try the next candidate rule set (ConsolidatedReview 6.6); if none passes, try slow battles on paper |
| G1 | V-05 | On average at least one expected beat lands per visit | Under one: the wait is empty, and no timeline fixes it. Tune the supply of events before the interface |
| G2 | V-08 | Two of three outside players visit twice a day on five days of seven without being asked; visits a day in the last three days are at least 70% of the first three | By day 4, under one visit a day and "nothing to do": pause screen work and design the proactive loop |
| G2 | V-02 | Each player can retell one outcome they put down to their own standing answer. For doctrine-applied events, "I would have chosen differently in person" in under one case in ten | More than that: presence is still buying something; return to V-07 |
| G2 | V-04 | At least one action in five is started by the player | Fewer: it is an inbox in fact |
| G2 | V-10 | Thrust choices are split: no single thrust in more than four moves of five | One thrust always: D22 is not producing a decision; revisit the cost curve |
| G2 | V-09 | In the 48 hours after the scripted loss, visits do not fall, and the first thing the player tries to do is something the game has a verb for | Visits fall, or there is no verb: design the day after a loss before anything else is added |
| G2, absence | — | After five days away the losses feel earned and the catch-up is read in under ten minutes | Either fails: add standing relief and news that coarsens with age |
| G2, scaled arm | V-06 | — (a comparison, not a pass) | If the scaled setting is preferred and home confirmation times are tolerable to someone who is not the owner, reopen thrust and spacing (OD-06) |
| G3 | V-11 | All three readers can say how old a report is, where the contact could be now, and when they would know an order worked. Asked of the far-frontier screen: "can you still do anything, by when, and when will you know?", two of three answer all three | Two of three misread the two clocks: the ledger is too clever; fall back to a single "you hear at" clock. The rules are not in question |
| G3 | — | The owner can follow the far region for three days on lists alone | He cannot: the map moves forward |
| G4 | V-12 | Each player acts on something only the other told them; neither sets an alarm | The more active player simply wins: D13's values and what a siege allows need work before any server |
| Solo month | V-13 | The owner still opens the game unprompted in week four; the seeded rule produced at least one dark approach on a settlement that was marked as unable to hold | Flat after the first conquest: invest in the environment (bases, a neighbourhood opened on the clock) before any AI ruler |
| Two-year run | V-16 | With the drains, a veteran's deployable strength in a newcomer's neighbourhood stays within about three times the locals' | Without the drains it does not, and with them it does: adopt them. If it does not either way: the drains are the wrong tool |
| G5 | V-14 | A newcomer returns the same evening unasked | Redesign the first session |

## 6. Recommended scope of the first playable

Against `MvpPlan.md`, task by task. Hours are estimates.

| Verdict | What | Estimate |
|---|---|---|
| **Build first** | `Simulation`: S1, S3.1–S3.5, S4.1–S4.6, with the changes below | As planned |
| **Add** | A console driver that prints the desk and the ledger and reads a number. It stays on as a test harness | +15–30 h |
| **Add** | Views keyed by place and indexed by seat; tracks as records that change, not streams of sightings (before S3.4) | +30–50 h |
| **Add** | Logs, the speed switch and a seeded raid generator at the console stage | +13–26 h |
| **Add** | The thin operation | +15–30 h, and again on the engine |
| **Add** | A raider base and one founding, which also carries the scripted loss and re-founding | +20–40 h |
| **Add** | Standing relief in place of Sortie | +5–10 h |
| **Change, free if settled on paper before S4.2** | The fight rule; the catalogue; the six missing rules; the response budget in place of "exposed"; propellant charged on the total and never zero; the scenario's values; adversarial plans | +5–15 h |
| **Change, a saving** | Rigid bound groups and "forces fight only where they are slow"; one situation fewer ("outnumbered" becomes a number) | −5 to −10 h |
| **Parallel track, at the owner's pace** | S0.5, S2.1, S2.2: the window, the frame, the text | As planned |
| **Simplify** | S2.3, S2.4: a paged list, tap and pan. Three fixed framings and a camera-relative precision test instead of S2.5's free zoom. The timeline as a list | Saves 60–120 h before the first loop on the engine |
| **Defer until the loop has been played** | S2.5 and S3.6 (the map); the graphical timeline; pinch; S4.8 (summaries) until a far region is in play; S3.7 (moving the seat) unless the scenario stages it | — |
| **Wait** | A force's own conduct row and any threshold, until views are keyed by place; orders with waypoints; upkeep and store limits, which a fortnight cannot show | — |
| **Refused for now** | A fast ship class; AI treaties; sieges in watches; an economy ledger screen | — |
| **Remove from the MVP's claims** | Risk 5; risk 2 for anyone but the owner. State that the mockup is not the acceptance target | — |

**The total.** With the console driver, the additions and the deferrals, the first playable is estimated at about 590–1,100 hours against 530–980 for the plan as written. The additions cost more than the cuts save. What moves is where the first answer falls: the first played loop this month, the first coded loop at 210–400 hours, against 434–794.

**The staged scenario.** To make the far frontier something the player can act on inside a short window, either a reinforcement is already in flight to the Pale and can be redirected, and the ruler starts aboard the court ship a day out from Vesper; or the scaled-delay arm is used. Under the rules as decided nothing sent to the Pale arrives in fourteen days at any thrust.

## 7. Decisions triggered by results

| If | Then | Owner decision |
|---|---|---|
| G0a fails three rounds | The catalogue model itself is in question: consider postures, or fewer and weightier situations | OD-09 |
| G0a: operations make no difference | Drop them from the first playable; keep the reordered desk; the review's central recommendation was wrong, cheaply | OD-07 |
| G0a, sitting 3: every strike is computable | Repair the fight and siege rules again before S4.2 | OD-08 |
| G0b: the first session has no pull | Redesign the outpost's offer before the layout; consider a patron or an inherited dependency as the start | OD-06 |
| G1: the delay changes under one decision in five at real c, and a third or more at c ÷ 5 | Take the layout-or-scale decision with evidence | OD-06 |
| G1: the delay changes a third or more at real c | Keep D2 as it is; fix the layout only | OD-06 |
| G1: presence still pays under every candidate rule set | Slow battles, on paper first | OD-08 |
| G1: no attack pays | Remove a protection | OD-08, OD-13 |
| G1: the neighbourhood of twenty empires does not keep pace | Move to computed entry and exit times before S5 | — (engineering) |
| G2: nobody returns | Stop screen work; the loop needs something to want before it needs a face | OD-07, OD-12 |
| G2: the scaled arm is preferred | Reopen thrust and the spacing of the tiers | OD-06 |
| G3: the ledger is misread | One clock, not two | — |
| G3: lists do not carry the far frontier | Build the map next | OD-02 |
| G4: the more active player wins | Do not start a server; rework what a siege allows | OD-08 |
| Solo month is flat | Environment before AI rulers | OD-15 |
| Two-year run: the drains do not bound the veteran | Reconsider a finite universe as the model, not only for the first one | OD-13, OD-14 |
