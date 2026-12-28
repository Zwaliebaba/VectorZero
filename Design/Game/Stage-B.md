# Vector:Zero: Stage B

**Status.** Section 2.12, with "B's questions, answered", of `Overhaul.md`, moved here whole on 18 December 2026 and kept under its number (D335), so that a section of `Overhaul.md` cited in the log, an ADR or a review and the same number here name the same text. `Overhaul.md` is archived as [Archive/Overhaul.md](../Archive/Overhaul.md), with a table of where each of its sections went, and no rule is read there. Where this text cites a section on another page, it names the page.

**How to read it.** Every statement is in one of the states of `Design/README.md` section 3. Where the owner gave a reason, it is written as **Why.** Where the owner chose without giving one, none is written; where the option chosen was the one recommended to the owner, the reason it was recommended is given as such, and it is not the owner's.

## 2.12 Stage B's shape

The owner decided these on 7 December 2026, when stage B was planned: its gate, start and scope (D141 to D143), then the questions its plan raised (D144 to D162). The tasks for B are in `MvpPlan.md` 2.2. Each **Why** in this section is the Why, as adopted by the owner from the conductor's draft.

**Decided (D141). B's gate: returns hold into week 3.** Each player keeps returning on at least 5 of 7 days, without being asked, through week 2 and through week 3, as G0 asks of week 1 (D116); and each player founds a governed colony by day 28 (D90, D212). The model's measure of empty visits, about 1 visit in 10 in week 2 (`Outpost-Modules.md` 3.1), is checked against SB.12's logs, which count the empty visits by week through day 28 (D263), and it is not a pass criterion. The gate is `MvpPlan.md`'s G1B. This settles the open item on B's gate.

**Why.** D115 put the week-2 risk on B, and says that a good first week says nothing about week 3. A gate on returns through weeks 2 and 3 asks the same question G0 asked of week 1, at the weeks the risk lives in (section 4, item 6).

**Set aside:**

- The share of empty visits as a pass criterion. It is the model's figure, and the model plays no real player (`Outpost-Modules.md` 3.1).
- Returns alone, with no colony founded: a run that never takes the charter has not been through it.

**Decided (D142). B starts from the player's own stage-A save.** B continues the run each player began in A, charter and all: the 2 to 3 weeks are one run. A's save format must therefore carry forward into B. A's format is extended in place through stage A, as SA.1 to SA.5 did with format 12 (ADR-006); D193's moons took format 13, which is what the build G0 is played on writes. B moves to the next format number, 14, with a stated rule for loading a save of A's (D193, ADR-054).

**What it costs.** For the first time a save is converted rather than refused. ADR-006 and `MvpPlan.md` 3.7 have refused every format but the one that wrote the save; B's build loads 13 and 14, and refuses the rest, format 12 included. A's format is fixed from the build G0 is played on: a change to format 13 after that strands the testers' runs.

**Why.** It follows from D115's two stages: B tests the weeks after the first, and a run that began again at day 1 would spend B's first week replaying A's.

**Set aside:**

- A fresh run for B that starts at day 1 on B's build.
- A scripted start at the charter, around day 8, which would skip the week the player built.

**Decided (D143). B's scope: `Stage-A.md` 2.8's list, with one far colony.** B builds:

- one charter (D90, D108);
- one governed colony, in one bound group other than Hollin;
- freighters, and convoys between the two groups (D21, D45);
- the governor's plan (D110, D112), the temperament (D111), replacement by travel (D113) and the governor's requests (D114);
- the system map, with its far places faded and drawn as last reported (D93, D101).

Several colonies are set aside for B. The colony is founded at Marrow (D144).

**Set aside:** more than one governed colony in B.

### B's questions, answered

The owner answered the questions B's plan left open on 7 December 2026, adopting the conductor's recommendation on each, with Marrow named for the colony (D144). The options set aside are the draft's alternatives.

**Decided (D144). The colony is founded at Marrow, and Tessaly stays the further group for later.** Marrow is 0.6 AU and 5 light-minutes from Hollin. A settler at its 0.3 g reaches it in 4 d 1 h (`Outpost-Modules.md` 3.1's flights, measured). A colony at Tessaly meets no raids for now (D450). On SB.1's run the settler waits days for propellant after the charter, and the founding falls between day 19 and day 23 (D212, `Outpost-Modules.md` 3.1). The colony feels far through governance and summaries (D145), not through light-hours. This amends D107 and the mockups (D104), which name Tessaly Reach as the governed colony; their text is not rewritten.

**Why.** Tessaly, at 34.8 AU and 4 h 49 of light, takes a settler 30 d 19 h at 0.3 g, and even a 1 g ship 16 d 20 h (measured), so no colony could be founded there inside B and D141 could not be passed. And any group a 0.3 g settler reaches inside a week lies within about 1.8 AU, 15 light-minutes (worked by `Outpost-Modules.md` 3.1's rule of `2√(d/a)`): light-hours of delay and a colony founded inside B cannot both be had.

**Set aside:**

- Tessaly as laid out, unreachable inside B.
- Tessaly moved in, which brings its delay down to minutes as well.

**Decided (D145). A governed colony reports as a far region does, whatever its distance.** It sends the daily summary (D9, D60), and anything that has a clock breaks through at once (D51). Its screen is drawn from those reports, and ages through the day (D93).

**Why.** "Governed" is the charter's line (D90). At Marrow's 5 light-minutes a colony that reported every change, as Cradle's outpost does (ADR-034), would be drawn almost live, and D93's fading would barely show.

**Set aside:**

- Every change, as at home, with its 5-minute stamp.
- By light-time, at ADR-011's hour, under which Marrow counts as near.

**Decided (D146). A new colony starts as a founding in A does.** Command 1 (ADR-032), with Marrow sized as Veil is, two sites fewer and Command 4 at most (a guess); its own region, with empty stores but for a cargo the settler carries from home, sized in SB.1's model.

**Decided (D447). A founding that an enemy prevented is begun again where the settler is docked.** A settler that lands among enemies stays docked with its cargo aboard. Once they have left, it founds there on the seat's word, flying nowhere and paying nothing more; while they are there the order is refused, and the refusal says so. The colony's own governor does the same at Splint, without being asked. In another bound group only a settler that carries a colony's cargo can do it: one moved there is still refused.

**Decided (D448). The chamberlain's charter hint names Marrow,** whatever is nearer or surveyed, until the seat holds a base there or knows that raiders fly from it.

**Why.** It reuses the founding A already built, and leaves the governor something to build from the first day.

**Set aside:**

- Cradle's start (D94): Command, Mine and Ice works at level 1.
- Empty stores, with the first goods arriving by convoy only.

**Decided (D147). What the governor builds with the dial.** The project first, whenever the stores above the supply rule's keep can pay for its next level. Then, on grow, the cheapest useful level of Mine, Ice works, Depot, Habitat or Command, as the model's greedy player chooses; on arm, Defences, then guard ships once its Shipyard can build them.

**Why.** The project is what lets a player say the colony did what they told it (D110), and one rule for the rest is the rule the model already plays.

**Set aside:**

- A fixed build list for each setting of the dial.
- A mix weighted by the temperament (D111).

**Decided (D148). The supply rule, and D45's policy for what lies above a store's limit.** One rule per region: "keep so many days of each good, and send the rest to" a named region. The days are 2, 4 or 7 (D240), counted in days of the region's own output of that good, and never keep less than the store's reserve (D216). A freighter loads only at its base, and leaves only with a full load of 30 units of what lies above the keep, materials first; its flight is paid from what lies above the propellant's keep (D241). Once it has unloaded it returns, empty, to the region it was sent from (D217). At the colony it is the governor's rule (D110), set by the colony's plan, which starts by keeping two days and sending the rest home (D240). At home, what lies above the limit is still lost, with A's warning (D127), until the player sets the same rule there, from a line at the foot of home's ships panel shown once the seat has heard of a colony (D259). A rule can be lifted, and a lifted region keeps all it makes, as one with no rule does (D260). This is the policy D127 deferred to B.

**Why.** One rule serves both regions, and nothing at home changes behind the player's back.

**Set aside:**

- At home, shipping the surplus to the colony by default.
- Spending the surplus on the next build in the queue.

**Decided (D149). Convoy escort is ADR-012's Escort aim, unlocked by research.** The Convoy escort item (D108) unlocks the Escort aim for a guard ship. A convoy is met only at the ends of its flight (ADR-011). B scripts no raid on a convoy.

**Amended (D433).** The item also gives home a standing order: guards fly with each loaded freighter without being asked (`Stage-A.md` 2.2). B still scripts no raid on a convoy.

**Why.** It reuses the escort already built, and B's threat is the raid on the colony (D150).

**Set aside:**

- A scripted raid on a convoy at the colony's dock in week 3.
- Convoy escort left out of B.

**Decided (D340). An empire with no research record escorts freely,** by the owner's choice of 18 December 2026 on what D149 left open. The research gates the Escort aim only for an empire that keeps a research record; the raiders, and any other empire with none, escort as they do today.

**Why.** As recommended to the owner: today's escorts for the raiders and the colonies stay as they are. **Set aside:** an empire with no research record never escorting, which would change how raids and colony convoys play; and deciding after G1B's results.

**Decided (D150). B's raids.** A's raid on day 9 stays. One scripted raid falls on the colony in week 4: strength 1, launched at 10:00 on day 24 from the raiders' base and landing at 22:38 on day 26 (D213, `Outpost-Modules.md` 3.1). It is sized so that a colony with neither Defences nor a request for reinforcements answered is besieged and sacked, Arden's half of what lies above the reserve (`Outpost-Modules.md` 3.1), and a colony that digs in or is reinforced holds. That is the harm D137 deferred to B, inside D12's week. The raid stands so through G1B, whose logs are read for who was away when it fell (D267).

**Amended (D431).** A colony's request for Defences left unanswered for twelve hours is taken by its governor (`Stage-A.md` 2.3), so the sack falls on a player who refused it and not on one who was away.

**Amended (D433).** With the Relief standing order researched and given, home answers a colony's request for reinforcements by itself (`Stage-A.md` 2.2).

**Why.** It tests the governor's temperament and its request for reinforcements (D111, D114) against a real loss.

**Set aside:**

- Raids on the home group only.
- A raiders' base that can be found and struck, as Arden's is.

**Decided (D151). A far colony's timers run as fast as any base's.** One curve (D95) for every base.

**Why.** A governed colony is slow because it is far, not because its timers differ.

**Set aside:**

- A step faster at the colony, so that it grows inside B.
- A colony that starts at higher levels.

**Decided (D152). The home group's settlements stay hand-run after the charter.** Cradle and Veil are run by hand as before (D82, D90). Only the screen the game opens on changes (D91).

**Why.** D90 draws the line between hand and governor at the bound group, and the charter does not move it.

**Set aside:**

- Veil handed to a governor too.
- The home group as a governed region, governed from the seat.

**Decided (D214). The retune of scale lowers the Mine curve's upper levels.** A point of strength stays at Arden's 20 materials. The curve is the flatter one, for the whole game (D242): Mine 1 to 8 make 6, 8, 9, 10, 11, 12, 13 and 14 materials a day. On A's curve the model had measured 26 to 28 materials a day by day 14, against Arden Home's 10 (`Outpost-Modules.md` 3.1).

**Why.** `Outpost-Modules.md` 3.1's units are Arden's, so that a raid, a sack and a guard mean the same in both; the Mine curve is a chosen guess, and the price of strength is not.

**Set aside:**

- Raising the price of strength.
- Both, by smaller steps.

**Decided (D212). B runs to the end of day 28.** Weeks 2 and 3 are judged, as D141 states its gate, and week 4 is measured and not judged. On SB.1's run the colony is founded only between day 19 and day 23 (`Outpost-Modules.md` 3.1).

**Why.** Run to day 21, the span the gate was first stated over, two runs of six founded nothing and none was governed for more than 2 days.

**Set aside:** running to day 21.

**Decided (D155). Loading an A save resumes the run where it was saved.** A run's clock is the wall clock (ADR-015), so a G0 save opened weeks later in B's build would catch up those weeks. Loading it into B's build moves the run's clock anchor so that the run resumes at the moment it was saved. The pause is logged, and its days do not count against returns.

**Why.** D142 makes A and B one run, and a run that caught up a pause between builds would begin B with weeks nobody played.

**Set aside:**

- B's build ready before G0 ends, so that the run never pauses.
- Catching up the pause, as any absence is.

**Decided (D156). The temperament is chosen when the settler is sent,** since the governor sails with it, and again for each replacement (D113). It is D111's rule as it stands (`Stage-A.md` 2.3).

**Why.** A temperament belongs to a governor, and the charter is one item of research for the empire.

**Set aside:** choosing it once, when the charter's research is done.

**Decided (D157). A new governor travels as an errand of any ship from the home Shipyard.** The survey ship is the cheapest, and reaches Marrow in 2 d 5 h at 1 g (measured).

**Why.** It needs no new kind of ship, and D113's real time is the flight.

**Set aside:**

- A ship kind of its own.
- Only in a settler.

**Decided (D141, D264). What sends B back for change.** If more than about 1 visit in 5 is empty in week 2 or in week 3, the ceiling `Outpost-Modules.md` 3.1 checks D120 against, the stream of opportunities and the governor's requests are revisited before more is built. It adds a change of course to D141, which set none. Beside the count, the gates' report prints the player's answer to "Did you want this visit?" for each visit, and whether a card or the player began each order (D264). None of them is a pass criterion.

**Why.** It is the ceiling the model already holds the stream to, so the gate and the model read the same measure.

**Set aside:** no change of course, as D141 alone gave.

**Decided (D159). G1B is played by G0's players, on their own saves** (D142). A player who missed G0 starts at day 1 on B's build. With D372 the gates' one player is the owner.

**Why.** D142 makes B the continuation of A's run.

**Set aside:** fresh runs for everyone.

**Decided (D160). The colony's group gains a second small body,** so that all four of D114's requests can arise, permission to found among them. Marrow and Tessaly each hold one body (ADR-033).

**Why.** Without it the fourth request can never be made.

**Set aside:** leaving the fourth request out of B.

**Decided (D161). Upkeep stays out of B,** since SB.1's run showed it changes no check (`Outpost-Modules.md` 3.1). It was kept out of A to wait for B's fleets.

**Why.** In A the model found it changed nothing a player sees (`Outpost-Modules.md` 3.1); a rule with no visible effect is a rule to explain for nothing.

**Set aside:** upkeep from B, at a rate SB.1 measures.

**Decided (D162). The stream of opportunities goes on through weeks 2 and 3** at A's rate, at Cradle (D120). The colony gets none in B.

**Why.** It keeps what the model measured for week 2, and the colony's visits are filled by its governor's requests.

**Set aside:** opportunities that arise at the colony and reach the seat at light speed.

## 4. Open

Item 6 of the overhaul's open list, `Archive/Overhaul.md` section 4, moved here under its number.

6. **The week-2 risk.** Once Hollin's moons are settled, the game must not become waiting for timers. This is why the governor's charter can be researched by the end of week 1 (D96), and what fills a quiet visit is now partly answered: governors' requests (D114), research picks, base builds, and the stream of opportunities (D120), which brings the model's empty normal visits in week 2 down to about 1 in 10 (`Outpost-Modules.md` 3.1). Whether that is enough is open until it is played; G1B plays it, through week 3 (D141).
