# The motions

Design review of 14 December 2026, Phase 2. Five motions, held by the leader where a seat and a challenger disagreed and the answer changes a recommendation. In each, the challenger had the seat's case when it wrote its own ([Advocate.md](Advocate.md)); the seat was then given the challenger's case and one reply of at most 400 words. The seats' replies are given whole, as they came back. The ruling is the leader's. Nothing here is decided.

Two of the list's seven disagreements needed no motion. On the seven items of research, Seat 5 had offered "not yet" only as an option, and the advocate's reason for hiding them stands unopposed. On the hints, Seat 6 had put the question to the owner, and the fact check found that the week without hints is the owner's own choice of 11 December (D252).

## Motion 1. An offer is a place a ship is sent to (P-04, the larger form)

**For:** Seats 7 and 3. **Against:** the advocate, who ruled it "breaks (Judged)": when one ship is the limit, the player at the screen when it docks sends it again and the player who comes twice a day does not, so presence buys what no standing order could; D121 set aside "tuning so that three or four visits a day beat two by a small margin"; and "none is stamped" while "a new one replaces the oldest" is a lapse the player is not shown.

**Seat 7's reply.**

> The presence-pays objection is right against S1 as I wrote it. I concede three things.
> - Throughput. With one ship as the limit, the ventures worked in a week scale with how soon the player re-sends after docking. Today's D120 is attendance-neutral by construction (every expiry outlasts the 12-hour gap, Overhaul.md:2357); my form removes that and puts nothing in its place.
> - D121. I named the lapse as a trade and did not name D121's set-aside. Seat 2's figure (37 home levels without offers, 63 with) makes the throughput material, so this is a set-aside returned by side effect, without evidence.
> - The unshown lapse. "None is stamped" while the oldest gives way is a loss the player was not shown, against the second statement. The mark must say when it gives way, or keep D120's stated expiry.
>
> A form exists that a twice-a-day player gets full value from. A find becomes a situation in the doctrine catalogue (D7) with a standing answer for the region, such as "work finds nearest first", "home group only" or "leave them to me"; an idle survey ship applies it when it docks or when a mark's light arrives, and the report says which answer was applied (D41). The rule it adds is one situation with two or three responses, carried out by the one autopilot (D51), with the default set to the best reply (D55) so that choosing by hand buys nothing.
>
> That form has a cost I should state: it moves the decision from each offer to a policy, so offers stop filling visits at all and D158's count of empty visits rises further. What remains is the return of things in flight.
>
> What I still hold:
> - The derelict's goods cross 0.6 AU at once, against D45 and the first statement (ADR-033:100 to :104). The advocate grants this.
> - The finding stands whatever the remedy: offer cards are 56 to 60% of decisions from day 8 in all six runs.
> - The smallest form (offers leave the "NEED YOU" count) stands, as the advocate agrees.
>
> What would settle it:
> - A scratch Model.py in three variants: today's stream, S1 with sends by hand, and the standing answer. It passes if finds worked are equal across keen, normal and busy within one, and keen's lead in module levels is no larger than today's.
> - D121's margin needs a figure from the owner first. The log calls keen's 6% and 11% lead "holds, narrowly" (Overhaul.md:2386) and a 9 to 11% lead "breaks D121" (:2400), so no run can be judged against it as written.

**Ruling.** The send by hand is not recommended. The seat conceded the objection and the leader agrees with it: today's stream is neutral to attendance by construction, and the proposal as written was not.

What stands from the proposal is three things. The count (offers leave "NEED YOU") is recommended before G0. The derelict's goods crossing 0.6 AU in an instant, against D45 and the first statement, stays a finding (F2-02) whatever the remedy. And the seat's new form, a find as a situation with a standing answer, is recorded as an option for the stage after B. It is not recommended now for the reason the seat gives itself: it moves the decision from each offer to a policy, and offers then fill no visit at all.

The reply raised one thing the owner must settle before any such form can be judged. The log calls the keen player's lead of 6% and 11% in module levels "holds, narrowly" (`Overhaul.md:2386`) and a lead of 9% to 11% "breaks D121" (`Overhaul.md:2400`). The leader read both lines. No run can be judged against a margin stated that way.

## Motion 2. A time-lapse of the absence (P-05, the larger form)

**For:** Seat 7. **Against:** Seat 4 and the advocate: it answers a finding about the Outpost on the map, which already changes; it shows a two-day flight in seconds on every return, where the design says "It teaches a pace the game then takes away" (`GameDesign.md:86`); and it is a show with a skip, where the design system has "Every motion says something".

**Seat 7's reply.**

> The time-lapse does not earn its trade. The smallest form carries the finding, and I withdraw the recommended form.
>
> What I concede:
> - My Measured test was on the wrong screen. The p-idle-base-* diff was of the developer's base view, not the player's Outpost tab. That evidence is withdrawn; Seat 4's figure (0 of 440,700 pixels changed over a week) replaces it.
> - The remedy answered the wrong place. The corrected finding is about the Outpost body. My remedy was on the map, which Seat 4 measured as differing by 51 to 77% between visits. F3 should read "nothing on the Outpost shows the world moved, and nothing anywhere says what changed since the last visit".
> - I claimed no trade, and there is one. A two-day flight shown in seconds on every return, inside the player's own run, meets D23's reason as a matter of what the player learns, even though no clock in the rules moves (GameDesign.md:86, :336). The drill was allowed that only because it was not the player's run and labelled each jump with its real length.
> - Cost. GameApp/VisitTracker.h already keeps the visit record, so my owner's question 4 is largely moot for the smallest form.
> - NEW. It should clear once shown, not wait to be tapped; D48 wants a page, not a backlog.
>
> What I still hold:
> - The gap is real apart from any still. The panel's memory of what was seen is lost on restart (UIImprovementReview.md:90), and my search of six documents found no recap of an absence.
> - Labelled "as heard", a replay would meet the third statement and the letter of principle 5. That is not enough to outweigh the points above while a form inside the motion rules exists.
> - Seat 4's (b), then (c) with the advocate's amendment, is the better proposal than mine: lines dated by their own hour under "Since Wed 19:20", and changed marks lit once.
>
> What would settle whether a time-lapse is ever worth returning to:
> - After the dated log ships, read D225's log: is the map opened on at least half of the visits with no decision, and can players at debrief say what happened while they were away?
> - If not, show a labelled eight-second replay to some players at debrief and the dated log to others, then ask each how long a flight to Marrow takes. If the replay group answers shorter, D23's reason is measured and the replay stays out.

**Ruling.** Not recommended; withdrawn by its seat. P-05 goes forward in Seat 4's form with the advocate's amendment: each line its own hour, a heading that says since when, one line for an absence, and a changed mark lit once and cleared once shown.

One point of the reply is not adopted. The seat says the visit record the client keeps makes the question of where "seen" lives largely moot. The producer opened the code: the last visit's start and the NEW marks are held in memory and do not survive a restart (`GameApp/VisitTracker.h:100-105`; ADR-047 line 163). P-05 needs one small record beside the save, and P-15's chronicle needs the same one.

The reply's own test is kept for later: if, once the dated log exists, players still cannot say what happened while they were away, show a labelled replay to some and the log to others, and ask each how long a flight to Marrow takes.

## Motion 3. Open question 18, closed as "layout" (P-16)

**For closing:** Seat 1. **Against:** Seat 5 and the advocate: D38 says the delay "is measured" and "the decisions that differ are counted", and the one measure on record found "that neither layout nor thrust makes the delay decisive at the desk" (`GameDesign.md:938`).

**Seat 1's reply.**

> Conceded. "Closed as layout" does not survive D38. D38 makes the choice a count of decisions that differ (GameDesign.md:175, :177); I offered arithmetic (a 9 h 38 round trip at Tessaly), not a count. The only measure (:938) says neither layout nor thrust decides at the desk, and names a third candidate, the six-hour floor, which I dismissed without evidence. The same entry records the owner's decision of 5 December to choose after play. Seat 5 is right that nothing reachable in B is farther than 5 light-minutes (D144). And my own S3 cuts against my S4: each thing a governor does unasked removes a request the delay could decide.
>
> Held, with evidence.
> 1. The wait is dead, so the entry must be re-pointed, not left: G1's play half is on hold (D87) on screens retired by SA.9 (D117), and G2 is not owed (D183).
> 2. The Pale's measure is Arden's desk, where doctrine answers everything. In Valen a governor must ask (D114) and the seat answers at a visit. So :938 neither supports nor refutes layout in Valen.
> 3. Measured at Marrow: the busy player's guard lands 2 h 32 after the raid because visits are 12 hours apart, not because of 5 minutes of light. That shows where layout cannot decide, not that it does elsewhere.
> 4. Question 1 is overtaken either way: Valen was laid out (D107, D193, D195) while the entry still waits on 18.
>
> The re-pointing. Seat 5's question is the right one. A cheaper first step exists: Tools/OverhaulTuning/StageB.py already delivers requests after the light delay and answers them at a visit (lines 9, 272), and already carries Tessaly beside Marrow. In a scratch copy, found at Tessaly, run each pattern with the delay at 4 h 49 and at zero, and count the requests (7 to 9 a run, Overhaul.md:2463) whose answer changes an outcome. Minutes, not a build. Limits: a greedy player; B's raid must be re-timed.
>
> What settles it. That count, delay on and off, with the six-hour floor (Tuning.h:179) as a third arm: one decision in five differing, Seat 5's line, for layout to stand; otherwise the lever is what a governor must ask. Not checked: whether the engine's delay scale or the floor reaches Valen's request path.
>
> Read S4's first row and section 7's question 3 as "re-point", not "close".

**Ruling.** Question 18 is re-pointed, not closed. Both seats now agree on the question: with a governed colony at Tessaly, how many of a governor's requests are answered differently with the delay at 4 h 49 min and at zero, against G1's line of one in five; with the six-hour floor as a third arm.

The leader did not run it. The seat calls it minutes; the producer found that the model "plays no far colony". Both are right about the file: the model holds Tessaly's distance and delivers a request after its light delay (`Tools/OverhaulTuning/StageB.py:26`, `:273`), and it founds only at Marrow, printing for Tessaly a landing "past day 28" (`:649-653`). A run needs the founding moved, the span lengthened past day 60 and the raid re-timed: one pull request to the tool, as the producer costed it.

The seat's second point is the one to keep in view: the earlier measure was made at Arden's desk, where doctrine answered everything. In Valen a governor must ask. That is why the question can be asked again, and also why P-10 matters to it: every request a governor is allowed to answer for itself is one the delay can no longer decide.

## Motion 4. The colony's loss (P-10)

**The proposal:** a governor takes its own unanswered request to change its project after a wait. **Beside it:** the advocate, for whom the fourth statement favours it and D150's "real loss" is what it trades, so that "nothing is then at stake in B"; Seats 1, 5 and 7, who find too little at stake; Seat 6, who finds "the return needs news, not stakes".

**Seat 2's reply.**

> Conceded.
> - "Bold never" is a trap; I withdraw it. Measured (Stake.py): cautious, steady and bold play identically in three runs, present or away. Bold would carry a cost and buy nothing.
> - My change repairs fairness, not stakes. The sack then falls only on a player who reads the request and refuses. An absent player loses one Defences level; a present one chooses between that level and a guard sent within 7 h 30. Seats 1, 5 and 7 are right that this is thin.
>
> Held.
> - Today the loss falls on absence alone, which D7 forbids (GameDesign.md:437). The documents believe otherwise: "the governor digs in by itself" (Overhaul.md:2464, :2472). It does so only when answered.
> - The loss is real, but G1B cannot see it. Measured (Stake35.py, the model run on to day 35, past its tuned span): away d24 to d27, the sack takes 4 to 14 materials and 5 to 10 propellant; the colony is 1 to 2 levels behind on day 28 and 6 to 10 behind on day 35. The sack lands 25 hours before B ends.
>
> (2) Before G1B, as one wait for every temperament, reported as "answered by your governor: keep or change". The case: it conforms to D7; G1B's bar of 5 days in 7 lets a player pass the gate and lose the colony for it; a present player's raid is unchanged, so "threat or formality" is still measured. Strongest point against: it changes the deterministic core days before the combined test, and leaves B with no loss anyone suffers unchosen. If G1B then says "formality", this change helped.
>
> (3) Another form. Not the dial: "arm" holds unanswered but ends at 9 colony levels, below a sacked "grow" colony's 20 to 24 on day 35. Nor "dig in or hold": Defences cost 2 materials (Overhaul.md:2464). Judged: put the stake on a garrison, a guard stationed before any sighting. It is the player's own act, costs a ship and its upkeep, and matters only if the raid outgrows digging in; SB.1 found strength 3 besieges a dug-in colony.
>
> What would settle it. G1B's logs: gaps in Visits.csv across d24 10:04 to d26 22:38 against the request's row in Choices.csv, read on to day 35. In the model: strengths 2 and 3, garrisoned or not, with the governor acting.

**Ruling.** Recommended, in D41's form and for every temperament alike: a request to make Defences the project, left unanswered for twelve hours, is taken by the governor and reported as "answered by your governor: keep or change". "Bold never" is dropped; its seat withdrew it as a trap. The leader read the built governor: on a sighted raid it drafts a request and changes nothing itself (`GameLogic/Governor.cpp:410-424`), so this finding is about the game and not only about the model.

**Placed after G1B, against the seat.** The seat would put it in before the gate. The leader weighs it the other way, for three reasons. It changes the deterministic core and adds a value to the save days before the combined test, on a build the plan says nothing of that kind enters once cut. The loss it removes is one the gate can barely see: 4 to 14 materials, one or two levels by day 28, landing 25 hours before stage B ends. And left as decided, the gate's own logs will say how many real players were away between day 24 and day 26, and the debrief can ask what they expected to lose, which no model can. The strongest point against this ruling is the seat's: a player can pass G1B's bar of five days in seven and lose the colony for the two they missed, and the fourth statement is the one the design holds hardest. It is the owner's to decide (Q-11).

Two things are recommended before G1B whichever way that goes. D150 decided that a colony with no request answered is sacked, and the model's table says "a played colony is never sacked" because "the governor digs in by itself: it asks for Defences as its project" (`Overhaul.md:499`, `:2464`, `:2472`). Both are true, and neither says what follows from them together: the player who is away for the two days between sighting and landing is the one who does not answer, and so the loss falls on absence. That sentence should be added to 3.1's "what stays open". And the gate's logs should be read for it: the gaps in `Visits.csv` between the sighting on day 24 and the landing on day 26, against the request's row in `Choices.csv`.

**What is then at stake.** The advocate is right that after this change nothing in stage B is lost by anyone who did not choose it, and the seat agrees that its change "repairs fairness, not stakes". The leader does not count that against it. A stake that only absence can trigger is the one kind the design forbids. Where stakes should come from is Motion 5's subject, and the seat's own suggestion belongs there: a garrison, stationed before any sighting, which is the player's own act and costs a ship.

## Motion 5. Naming the opponent of the stage after B (P-14)

**For naming it now:** Seats 5 and 1, who would make it D47's seeded raiders, with a base that can be found and struck. **Against:** the advocate: that something is needed after day 28 is new evidence; that raiders are it rests on a model whose player "is greedy and has no aims"; recurring raids are "a threat on a schedule"; and G1B has not yet said whether the one raid there is is felt.

**Seat 5's reply.**

> Conceded. My day-56 run shows the tables run out; it does not show raiders are what should fill them. That half of 4.3 rests on documents (D47's first stage, D25's rung "first conquest", GameDesign.md:786) and on code that exists, not on play. The recurring raids are the lesser half and are pressure on a schedule. If the leader's rerun holds (B's one loss falls on absence alone), more raids multiply a defect. I withdraw seeded raids from stage C's opening, so D120's set-aside need not be reopened.
>
> Held. The base found and struck is pull. The player goes to it and nothing comes to them. What is risked is the force they chose to send (D11), and its cost is shown before sending (D40). It is also news, not stakes: an operation's dated expectations (leaves, arrives, acts, word due) are what Seat 6 asks for. Only D150's set-aside is reopened, and that can wait for G1B.
>
> (1) The page. Not empty without an opponent, but "aim, length, gate" is too thin. It must say: the run goes on past day 28, and what a tester is told; the gate counts visits with a non-stream decision, not only empty ones; the aim is something the player goes to, with candidates named (the base; Tessaly) and the choice dated to the week G1B closes. It can leave open the choice between them, any raids, upkeep's rate and the age's exact length.
>
> (2) What G1B must answer.
> - Threat or formality? Log whether each player changed anything at the colony between the launch (day 24, 10:00) and the landing (day 26, 22:38). Ask: "What did you expect to lose?"
> - What do they want next? Ask at close, unprompted: "What will you do next week?" Count answers naming somewhere to go (the base, Tessaly, a second colony) against "more of the same" and "nothing".
> - Is the model's ceiling a person's? From logs: week 4's visits with a non-stream decision, and day-28 stores, beside the model's 9 to 15 of 28 and 90 to 189 materials.
>
> (3) Pull, not a schedule. Yes: the base, leading; and Tessaly, a month's flight the player chooses. The drain is then also chosen: hulls at 30 materials, flight propellant, and upkeep only while a fleet exists.
>
> What would settle it. If players ask to hit back, or name the base, conquest leads. If they call the raid a formality and name a place, reach leads. If they name nothing, neither is the pull, and my proposal fails with it. One doubt I cannot resolve: a base that never raids again may be a target nobody has a reason to strike.

**Ruling.** The page is recommended before G1B, without an opponent. Recurring raids are withdrawn by their seat and D120's set-aside stands. The page names two candidates for the aim, both of them somewhere the player goes: the base, and Tessaly Reach. The choice is dated to the week G1B closes, and G1B is made to answer the seat's three questions: did the player change anything at the colony between the sighting and the landing; what do they say, unprompted, they will do next week; and how do their week 4's visits and day-28 stores compare with the model's.

The seat's last doubt is recorded because it is the right one: "a base that never raids again may be a target nobody has a reason to strike". That is a reason to let G1B's players say what they want before the stage is designed, and not a reason to bring the raids back.
