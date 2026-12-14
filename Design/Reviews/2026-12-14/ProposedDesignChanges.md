# Vector:Zero: Design Review of 14 December 2026: Proposed Design Changes

**Status.** Everything in this file is **proposed, not decided**. Nothing in `Design/` outside this review's folder was changed. Where a card gives text for a document, that text is a draft for the owner to accept, change or refuse.

**How to read it.** The proposals keep the numbers of [Challenge/CandidateList.md](Challenge/CandidateList.md), P-01 to P-22, so that each can be followed back to the seats that raised it, to the advocate's case against it ([Challenge/Advocate.md](Challenge/Advocate.md)) and to the producer's costing ([Challenge/Producer.md](Challenge/Producer.md)). They are ordered here by when they could go in, not by number. The findings they answer, F2-01 to F2-28, are in [ConsolidatedReview.md](ConsolidatedReview.md), section 3. The owner's decisions they need, Q-01 to Q-20, are in [OwnerDecisionBacklog.md](OwnerDecisionBacklog.md).

**The places.** D237 has G0's newcomer play stages A and B as one run on one build, and once that build is cut nothing that changes the save or the first week's rules goes in (`MvpPlan.md:15`, `:19`). So there are four places and not five: *now* (documents only); *before G0's build is cut*; *after G1B*; and *the stage after B*. Nothing is placed between the two gates, because that would change the screen under the measure.

**Three facts of the build that set most costs** (the producer's, each opened by it and the first two checked by the leader):

1. A report's layout is the save's layout. A proposal that needs the seat to be told a new fact reaches the save, and D142.
2. The log of what happened is not kept. A finished build is a line the client makes in memory by comparing one report with the next; after a restart it is gone (`BaseFeed.cpp:132-153`).
3. The run's logs hold a count of orders, not their kinds (`RunLog.cpp:128`).

## The proposals at a glance

| | Proposal | The leader's ruling | Place | Cost | Owner |
|---|---|---|---|---|---|
| P-19 | The gates written whole | Recommended, as section 15 of `MvpPlan.md` | now | 1 PR, documents | Q-01 |
| P-18 | An order of authority, a checker, a thin log | Recommended, in the order of [DocumentationReview.md](DocumentationReview.md) | now | 3 PRs | Q-07, Q-08, Q-11 |
| P-17 | Answer or prune the open list | Recommended | now | 1 PR, documents | Q-09 |
| P-14 | The stage after B on one page | Recommended as a page with the opponent left open | now | 1 PR, documents | Q-06; Q-13 at G1B's close |
| P-16 | Question 18 asked of Valen | Recommended in Seat 5's form | now | 1 PR, tools | Q-10 |
| P-01 | Measure what a visit is worth | Recommended; printed, never a criterion | before G0 | 2 PRs | Q-02 |
| P-03 | A flight is a forecast | Recommended in its small forms; the seven-day line is not | before G0 | 3 PRs, screens | none |
| P-04 | Offers are offers | The count: recommended. The place: see its card | before G0; the stage after B | 1 PR; 4 to 5 | Q-03; Q-14 |
| P-13 | The hints mended | The three hints and the phone's sheet: recommended. The idle hint and the pacing: after G0's newcomer | before G0 | 1 to 2 PRs | Q-12, at G0's debrief |
| P-02 | Offer nothing that does nothing | Hide the seven items: recommended. The stream: after G1B. The survey rule: not recommended | before G0 | 2 PRs | Q-04 |
| P-08 | The siege carded, the raid in words | Recommended. The mark on the Outpost: after G1B | before G0 | 2 PRs, screens | none; Q-17 for the mark |
| P-06 | Tell the outcome of an order | The survey's and the landing's lines: recommended. The raid's line reaches the save | before G0 | 1 PR, screens | none |
| P-12 | The threat sheet tells the truth | Recommended | before G0 | 1 PR, screens | none |
| P-21 | Let the far colony be seen | Recommended, with the tool's three small defects | before G0 | 1 PR, tools | none |
| P-10 | The colony's loss follows a choice | See its card | after G1B | 2 PRs, the core and the save | Q-05 |
| P-05 | What changed since the last visit | Hours, a heading, a line on arrival: recommended. The time-lapse: not | after G1B | 2 PRs and an ADR | Q-15 |
| P-07 | Cradle keeps a day | Recommended | after G1B | 1 PR | Q-16 |
| P-15 | A chronicle and a ladder that grant nothing | The page: recommended, on P-05's record. The written sites: not now | after G1B | 2 PRs | Q-15 |
| P-09 | A level drawn as a shape | Only if P-07 does not carry it | after G1B | 1 PR | with Q-16 |
| P-11 | The landing hour is the player's | Recommended as a row for each thrust researched | the stage after B | 3 PRs and an ADR | Q-19 |
| P-20 | Topic pages | Recommended, two pages before the stage after B is designed | after P-18 | 2 PRs, then as touched | with Q-07, Q-11 |
| P-22 | One notice, opt-in | A question for the owner; not recommended before quiet hours are decided | after G1B | 2 PRs and an ADR | Q-20 |

Pull requests are the producer's estimate and are **Judged**: each assumes one change with its tests and its ADR's amendment.

## Now: documents only

### P-19. The gates, written whole

**Answers** F2-25. **Seats:** 8. **Challenge:** clean; the producer found one decision the seat missed.

*Options.* Do nothing: G0 and G1B are judged from a rule assembled out of six rows. Smallest, and recommended: put both gates whole into `MvpPlan.md` section 15, where line 91 already promises them, and point to it from the two rows of section 2 that hold them today (`MvpPlan.md:168`, `:201`). Larger: a Gates page of its own, when P-20's pages exist.

*How it works.* The week G0 closes, the owner opens section 15 and reads one table: who plays, on what build, what is logged, what passes, what changes course, and the debrief's questions. Today the pass and the change of course are in section 2, and who plays and how the founding day is read are in rows D159, D237 and D258 alone; one seat's reading of it cost 12,400 tokens and met four ambiguities (Seat 8, section 3).

*Statements.* No rule of the game changes. It must carry the set-asides the gates already have: the share of empty visits is not a pass criterion (D141), and neither is "every visit ends with something in motion" (D116).

*Cost.* One pull request, documents. One owner's decision (Q-01): G1B's statements disagree on whose logs check week 2's empty visits, SA.10's (`GameDesign.md:1088`, `Overhaul.md:409`) or SB.12's (`MvpPlan.md:201`).

*Test.* A fresh agent answers "what are G1B's pass conditions?" from section 15 alone.

*Text it would add,* `MvpPlan.md` section 15, two rows in today's table and a paragraph under it. Proposed, not decided:

> **G0.** As 2.1 has it, whole. **G1B.** *Who:* G0's newcomer and the owner, on the run G0 began, on the same build (D237). *Pass:* each returns on at least 5 of 7 days without being asked, through week 2 and through week 3; each founds a governed colony by day 28 (D141, D212). *Change of course:* more than about 1 visit in 5 empty in week 2 or in week 3 sends the stream and the governor's requests back for revision (D158). *Measured, and not a criterion:* the answers to "Did you want this visit?"; the visits that hold a decision other than a stream card; the share of orders the player began (P-01). *Asked at the close:* the debrief's questions, with "by when did you think an answer was needed?" for the act-by rule (`MvpPlan.md:375`), "what did you expect to lose at Marrow?" and "what will you do next week?".

### P-18. An order of authority, a checker and a thin log

**Answers** F2-22 to F2-24, F2-26, F2-27. **Seats:** 8. **Challenge:** clean, with two cautions: the State and Home columns are a reviewer's reading and the rows' words stay; and the producer would write the checker after the log has moved.

The card is [DocumentationReview.md](DocumentationReview.md), sections 4 to 8, which gives the structure, the migration in steps, the checker's rules and the rules of upkeep. In short: the page says what the rule is, the log says that it was decided and when, an ADR says how the build does it; a checker on the Linux job holds the three together; the log moves to its own file with a State and a Home for every row.

*Cost.* Three pull requests before the next design session: documents, and one script with one line of the workflow. One owner's decision for the order (Q-07); one for the States, which the owner confirms once, as D258's were (Q-08); and the housekeeping of Q-11.

### P-20. Topic pages that hold the rule as it stands

**Answers** F2-22, F2-27, F2-28. **Seats:** 8. **Challenge:** a named trade, which the seat named: the documents keep superseded wording in place "as the record", and a page gives the rule as it stands and moves the old wording to the log, an archive and git.

*Recommended, after P-18's three steps.* Two pages before the stage after B is designed: governors and colonies, and economy and supply. Each is at most 6,000 tokens. The others are written when their topic is next touched. The card is [DocumentationReview.md](DocumentationReview.md), sections 4 and 5.

*Cost.* Two pull requests, and they are design readings: turning rows into statements is the leader's work, and each page is read once by the owner before its rows are cut to a sentence. Q-07 and Q-11.

### P-17. Answer or prune the open list

**Answers** F2-18, F2-26. **Seats:** 1, 8. **Challenge:** clean, with one caution: a provisional decision cannot be declared ended; each was decided "with the test that can overturn it" (`GameDesign.md:15`) and needs a test that can still be run.

*Recommended.* One pull request that does four things. For D40 and D55, whose tests D183 removed, it names a test that still exists or says that the decision stands; for D54 and D56 it names what replaces their superseded confirming step (`MvpPlan.md:558`). It adds the act-by question to G0's debrief. It marks the six open entries that are partly answered (questions 4, 6, 8, 9 and 13, and question 18's wait) with what answered them. And it carries the overhaul's siege and report rules (D135, D145, D167) into `GameDesign.md` sections 5 to 7, which do not have them, and records the trade of D152 against D51 on absence, which no row does.

*Cost.* One pull request, documents. About six owner's decisions as the seats wrote it, which the producer warns against asking at once; the backlog asks one, Q-09, and leaves the rest to the pull request's review.

### P-14. The stage after B, on one page

**Answers** F2-14, F2-16. **Seats:** 5, 1. **Challenge:** the page is clean. The opponent is a named trade that the advocate would fight: recurring raiders are "a threat on a schedule", chosen on the evidence of a model with no aims. The producer puts the build at ten to fifteen pull requests, not the seats' five to eight: stage B was twelve tasks built as twenty-two parts.

**The motion** (Motion 5, [Challenge/Motions.md](Challenge/Motions.md)). Seat 5 conceded the raids and withdrew them from the stage's opening: its run to day 56 "shows the tables run out; it does not show raiders are what should fill them". It held the other half: a base that is found and struck is something the player goes to, risks only what they chose to send (D11), and is news with dated expectations (D40).

*Options.* Do nothing: G1B closes on day 28 and its players' universes run on into weeks where, in a model whose player keeps stage B's one colony, 20 to 24 visits of 28 hold stream cards only. Smallest, and recommended: one page before G1B opens. Largest: build month 2 before G1B, which delays the gate that is next.

*What the page says, and what it leaves open.* It says that the run goes on past day 28 and what a tester is told. It says that the next stage's aim is somewhere the player goes, and names the two candidates: the base the raids came from, and Tessaly Reach, a month's flight away. It says that the choice is made the week G1B closes, on three answers G1B is made to give (below). It leaves open the choice between them, whether anything raids again, the rate of upkeep and the age's length.

*How it plays.* Day 28, 22:30, the last visit G1B measures. The colony's summary ends: "The run goes on. Ahead: the base that raided Marrow, and Tessaly Reach." At the debrief the player is asked what they will do next week.

*Statements.* 1, 3, 5: untouched. 2: served; an aim is intent. 4: the page adds no deadline. No trade while the opponent is open.

*Cost.* One pull request, documents. Three owner's decisions, of which only the first is needed before G1B: does the run go on (Q-06); which aim, and what gate (Q-13).

*Test.* At G1B's close: do players, asked unprompted, name somewhere to go? If they name the base, conquest leads. If they call the raid a formality and name a place, reach leads. If they name nothing, neither is the pull and the page is wrong.

*Text it would add,* a new section 2.20 of `Overhaul.md` (or the first page under P-20). Proposed, not decided:

> **Open. The stage after B.** A run does not end on day 28. The stage after B gives the player somewhere to go: the base the raids of weeks 1 to 4 came from, which can be found and struck (D47's first stage, D40's first operation; this would reopen D150's set-aside), or Tessaly Reach (D144), or both in an order. The choice is made when G1B closes, from: whether its players changed anything at the colony between the raid's sighting and its landing; what they answer to "what will you do next week?"; and their week 4's visits with a decision that is not a stream card, beside the model's 9 to 15 of 28. **Set aside for this stage's opening:** raids that recur on a schedule (D120's set-aside stands). The one loss stage B has falls on absence (review of 14 December, F2-15); more raids would multiply it.

### P-16. Question 18, asked of Valen

**Answers** F2-17, F2-18. **Seats:** 5, against 1. **Challenge:** Seat 5's run is clean. Seat 1's close "as layout" trades against D38, which says the delay "is measured", and against the one measure on record, which found "that neither layout nor thrust makes the delay decisive at the desk" (`GameDesign.md:938`).

*Recommended:* Seat 5's form. Move question 18's wait from the retired screens to a headless run on Valen: a governed colony at Tessaly, with the delay on and off, counting the decisions that differ, against G1's own line of one in five. The producer notes the model plays no far colony today (`StageB.py:649-653`), so this is one pull request to the tool. It is Q-10; Seat 1 conceded the point in Motion 3.

*The risk the seat names itself.* It may fail as the Pale did, because a governor answers everything. That would be a finding and not a failure of the test: the lever is then what a governor must ask (D114), a request that takes 9 h 38 min there and back.

## Before G0's build is cut

None of these changes the save or a rule of the first week. The producer's order, which the leader adopts, is the order below; P-03 and P-04 touch one function and go in one after the other, never side by side.

### P-01. Measure what a visit is worth

**Answers** F2-01, F2-11. **Seats:** 2, 3, 5. **Challenge:** printed beside D158 it is clean. As a pass criterion it is not: D141 set aside the share of empty visits as a criterion, D116 set aside "every visit ends with something in motion", and D183 dropped the check on actions the player starts, "not moved to another gate".

*Options.* Do nothing: D158 goes on being met by cards, and G0's logs cannot be split afterwards. Smallest: `Tools/G0Report/Report.py` reads the answers the game already logs to "Did you want this visit?". Recommended: that, and the log says for every order whether a card or the player began it. `Choices.csv` already has that column, `origin`, for four kinds of order; builds, sends, research and offers get no row (`GameLogic/HostedRun.cpp:327-414`), and the report reads none of it. The report then prints four lines beside D158's.

*How it plays.* The week G0 closes, the report reads: "Week 2: 28 visits; 3 empty (D158: 1 in 9); 16 offers only; wanted, by the player's own answer: 11; orders the player began: 6 of 38."

*Statements.* 3: served; the report stops calling a visit full because a card was tapped. The rest untouched.

*Why before G0, and not later.* **A week logged without the kinds cannot be split afterwards.** This is the one proposal whose cost of delay is the evidence itself.

*Cost.* Two pull requests: the run's log with the report; the model printing the classes, with the crash at `Model.py:888` mended in it. One light decision, Q-02: the text below goes under D158's statement, and nothing becomes a criterion.

*Test.* `Evidence/Pacing/ClassVisits.py --offers`, today, gives the model's side of every line.

*Text it would add,* under D158's statement at `Overhaul.md:565`. Proposed, not decided:

> **Measured beside it, and not a criterion** (D141's and D116's set-asides stand): the player's answers to "Did you want this visit?"; the visits holding a decision that is not a stream card; the share of orders the player began; the longest run of visits with offers only.

### P-03. A flight is a forecast

**Answers** F2-03. **Seats:** 2, 3, 4, 6, 7. **Challenge:** the small forms are clean, with one exception the advocate found and the leader accepts: an inbound raid's hour is not "anything the player set in motion" (D50), and as the screen's last line it becomes an appointment. It stays on the raid's own card. The expedition's line may say what is lacking, and may not give a date the rules do not compute (D49). The seven-day line is the timeline strip that D117 retired.

*Recommended, four small forms.*

1. "Next news" takes the soonest of everything the player set in motion: builds, research, **ships' landings and a founding's first report**. One function, `EventRail.cpp:315-405`.
2. The phone's folded strip reads "1 needs you · next news 22:45". Today the phone shows the card as the rail's last page with no heading, behind every offer; on a tablet with four offers open it is below the fold (fact check A).
3. A ship's tag on the map, which today reads "SURVEY SHIP · your ship", reads "to Veil · lands 23:06", as section 2.19 decided.
4. The expedition has a line: what the charter's settler still lacks.

*How it plays.* Day 2, 19:00, the newcomer's second evening. Today: two offers, no hint, "Nothing is due". With form 1: "Survey ship lands at Marrow · Day 4 13:47". Day 16, 08:00: "Settler lands at Marrow · Day 19 23:49".

*Statements.* 1: served; distance is read as an hour. 2: an order's result has a date. 3: an expectation, never a claim about the present. 4: pull. Nothing is lost by coming a day late; the ship waits. 5: no rule.

*Cost.* Three pull requests, screens only; the producer confirmed that the seat is already told a ship's landing (`OutpostReport.h:91`). No owner's decision: D50 and ADR-042 already say that flights count.

*Test.* The preview's text dump at Seat 6's five moments (day 2 19:00, day 4 19:00, day 16 18:00, day 20 08:00 and 12:30): "Nothing is due" while something of the player's is in flight, 5 of 5 today, none after.

### P-04. Offers are offers; and, later, an offer is a place

**Answers** F2-02, F2-01. **Seats:** 6, 7, 2 for the count; 3, 7 for the place.

**The count. Recommended.** Offers leave "NEED YOU" for a group of their own below it, without amber. It reopens D170's set-aside of a "Worth a look" section, and the advocate finds the evidence new and the log's own words on its side: an opportunity "is optional" (D24), and "N need you" counts only what requires attention (D208). Offers stay in sight, since "an offer must be seen while it is open".

*How it plays.* Day 3, 19:00. Today the header reads "5 NEED YOU": four offers, then the first threat of the game, which on a phone is card 5 of 8. After: "1 NEEDS YOU", the threat, and below it "4 offers". On a quiet day the header reads "ALL CLEAR" above the offers.

*What it must say aloud.* With offers out of the count, 40 to 64% of the normal player's visits hold nothing that needs them ([Challenge/Figures.md](Challenge/Figures.md), section 3). That is not a regression; it is what D158 was hiding. P-01 goes in first so that the gate reads the player's own answer.

*Cost.* One pull request, screens. One owner's decision, Q-03: it amends D170.

*Text it would change,* `Overhaul.md` 2.14, at D170's statement (`Overhaul.md:649` to `:653`). Proposed, not decided:

> **Decided (D170, amended).** An open offer stays in the Operations panel until it expires, in a group of its own under what needs the player. It is not counted in "N need you", and its expiry is drawn without the colour of a threat's deadline. **Set aside:** hiding offers behind a tap; an offer must be seen while it is open.

**The place. Not recommended.** The advocate ruled that it breaks the fourth statement: when one ship is the limit, the player at the screen when it docks sends it again, and no standing order buys that send for the player who comes twice a day. Seat 7 conceded it in Motion 1: today's stream "is attendance-neutral by construction", and the proposal "removes that and puts nothing in its place". The producer found the cost understated too: a send that names an offer is a new packing of the order, and the first sitting takes an offer seven minutes in, before any ship exists, so D262 is amended as well.

What stays is the finding the proposal answered: the derelict's goods cross 0.6 AU in an instant, against D45 and the first statement. Seat 7's reply offers a form that would mend it without paying presence, a find as a situation with a standing answer ("work finds nearest first"), and names its price: offers then fill no visit. It is recorded for the stage after B and not recommended now. Any such form needs what D121 lacks, a figure for how much attendance may pay (Q-14).

### P-13. The hints, mended

**Answers** F2-12, F2-13. **Seats:** 6. **Challenge:** mending the three hints is clean. A hint that returns whenever the crew is idle is not D118's first-encounter hint, and would stand most evenings and call rest a fault. Opening stage B's hints early reopens D252, the owner's choice of 11 December; the fact check found that D261 and D262 had already measured a newcomer on the hints alone and foreseen that "a first sitting far longer than the visits after it would make day 2 feel empty".

*Recommended now.* The three hints open on the action they name: "Your first build: a Shipyard" with the Shipyard selected and not the Depot; "Raise the Lab for the charter" on the Lab; "Found a colony at Marrow" with Marrow first. The phone's Lab sheet draws every branch. These are defects, not design.

*Left for G0's newcomer to settle.* Whether one hint for idle hands is wanted, once, at first encounter; and whether stage B's hints should wait for day 8. Seat 6's evidence is a script that does only what hints say. A newcomer is due at G0, and the debrief's question 12 already asks. It is Q-12.

*Cost.* One or two pull requests, screens; the scripted newcomer in `ChamberlainHintTests.cpp` is the test.

### P-02. Offer nothing that does nothing

**Answers** F2-08, part of F2-02. **Seats:** 1, 2, 3, 5. **Challenge:** a named trade. Hiding is the honest form; "not yet" lists items no rule backs, where D88 gives an item no meaning but what it unlocks. It must say what follows: the tree then ends with the charter.

*Recommended before G0:* the Lab lists the six items that do something. The producer found this is the screen's work alone (`BaseFeed.cpp:308-354`); no rule and no save moves, which the seats did not know.

*After G1B, or in the build before G0 and not between:* claims, and finds met when no research is under way, leave the stream. That is the core's, drawn from a pinned generator; and it makes D158 fire (Figures, section 2), so P-01 comes first.

*Not recommended:* "a survey licenses a founding". The fact check found the survey's record is read in four places already, though no outcome depends on it; the advocate finds a new prerequisite that makes no decision; and the producer counts 23 foundings in eight test files that would move.

*Cost.* Two pull requests for the hide: the screen, and the model's research orders rerun. One owner's decision, Q-04.

### P-08. The siege carded, and the raid in words

**Answers** F2-05. **Seats:** 4, 6. **Challenge:** the words and the card are clean, and the card is already decided: D163 has "the inbound card gives way to the siege's card, and 'Raid on Cradle: over' appears only when the siege ends". The build falls short of it, so this is a defect to mend and no decision is needed. "BESIEGED" adds to LIVE and does not replace it. A mark for the raider on the Outpost itself touches D179, which shows "its body alone"; that is Q-17 and waits. The card must not become "a countdown read at every visit" (D43).

*Recommended.* The siege's card stays for its whole length and gives the hour of the sack and what breaks it; afterwards a card gives the hour output returns. The raider's mark on the map carries its tag; Cradle's tag reads "under siege since Fri 09:42"; a spent contact's line is retired.

*How it plays.* Day 6, 08:00, an idle newcomer: "Cradle under siege · raiders take the stores on Day 12 09:42 · what breaks it". Day 13: "Cradle recovering · output returns Day 19 09:42". Today there is no card from day 5 10:42 to the sack, the header reads LIVE throughout, and afterwards the rates read "−1/day" with no cause given.

*Cost.* Two pull requests, screens. The producer confirmed that the sack's hour and the hour output returns follow from constants the client shares. One thing does not: "lost Fri 09:42" on a lost module after a restart needs a fact no report carries.

*Why before G0.* D172 tunes the siege from G0's logs of besieged players. Those players should be reading a labelled screen.

### P-06, P-12, P-21. Three small ones

**P-06, the outcome of an order.** A log line for a survey ("Veil surveyed: 4 build sites, all free") and for a landing ("Settler landed at Marrow; first report about Day 22"). One pull request, screens. The raid's line ("Shield 1 met a scout and was lost") waits: what fought is in no report, so it reaches the save. With it goes one defect the fact check traced: a threat card, and later the line "Raid on Cradle: over · Standing orders met it", for a raid that never came ([ConsolidatedReview.md](ConsolidatedReview.md), section 9).

**P-12, the threat sheet tells the truth.** An answer that needs a guard ship says so; "Raise alert" shows its price; the Shield is named; a line on the base opens the standing orders at rest. One pull request each, screens.

**P-21, let the far colony be seen.** A preview scenario with a held colony, and one at day 14; the README's line 60 corrected; the two shots that stop mended. One pull request, tools. With it, and only the owner can do it: the hardware pass H1 to H9 run and its nine empty cells filled (`Design/Playtests/SystemMapHardware.md`), since motion has been seen by nobody. It gives the text dumps by which P-03, P-04 and P-08 are tested, so the producer puts it second.

## After G1B

### P-10. The colony's loss follows a choice, not an absence

**Answers** F2-15, part of F2-08. **Seats:** 2, 1. **Challenge:** a named trade. The loss is decided (D150, D213, D11); that two days away should cause it is decided nowhere. The fourth statement is for the change: a window shorter than the gap between visits "is shown as answered by doctrine, with 'keep or change' afterwards" (D41). What it trades is D150, which tests the governor "against a real loss". Seat 1's form, the governor acting "unasked", is the governor's own judgment, which D7 did not choose.

*Options.* Do nothing: the one loss in stage B falls on the player who was away, and on nobody else. Recommended: a governor's request to make Defences its project, left unanswered for twelve hours, is taken by the governor and reported as "answered by your governor: keep or change"; the same wait for every temperament. Not recommended: a wait set by temperament with "bold never". Seat 2 withdrew it in Motion 4: the three temperaments play identically today, so "bold" would carry a cost and buy nothing.

*How it plays.* Day 24, 10:04: raiders are sighted, bound for Marrow. The player is away for the weekend. At 22:04 the governor, unanswered, makes Defences its project. Day 26, 22:38: the raid lands on Defences 1 and is held. Monday 08:00, the first card: "Marrow: raid held. Answered by your governor, who put Defences first when no answer came. Keep or change." For a player who visits, nothing differs.

*What the model shows* ([Challenge/Figures.md](Challenge/Figures.md), run by the leader; the fact check ran it again). As decided: with nobody away, no colony is sacked; with days 24 and 25 away, 5 of 6. With the change: 0 of 6 at two, three and six days away, and with nobody away the run is the unchanged run line for line. What it removes is small in goods, 4 to 14 materials and one or two levels by day 28. The model measures the sack; in the build it was read in the code and not played.

*Statements.* 2: served; the answer is a standing one and is reported as such. 4: served; it removes a loss that only absence could trigger. 1, 3, 5: untouched. **The trade, named:** after it nothing in stage B is lost by anyone who did not choose it. The leader does not count that against the change. Where a stake should come from is P-14's subject; Seat 2's own suggestion is a garrison stationed before any sighting, which is the player's act and costs a ship.

*Cost.* Two pull requests: the core (`GameLogic/Governor.cpp:391-470`), one value added to the save so that the seat hears of a request its governor closed, the card, and the model. One owner's decision, Q-05.

*Place: after G1B,* against its seat, who would put it in before. The leader's reasons are in Motion 4: it changes the deterministic core and the save days before the combined test; the loss it removes is 4 to 14 materials landing 25 hours before stage B ends; and left as decided, the gate's logs will say how many real players were away and what they expected to lose. The case for the other side is real: a player can pass G1B's five days in seven and lose the colony for the two they missed. It is Q-05, and it must be answered before G0's build is cut, because "before" is only possible then.

*Before G1B either way:* one sentence added to `Overhaul.md` 3.1, "What stays open" (`Overhaul.md:2472`), and the gate's logs read for it. Proposed, not decided:

> **Open.** A colony's governor asks for Defences and waits for an answer (D114). The player who is away between the sighting on day 24 and the landing on day 26 is the one who does not answer: in the model two days away sack the colony in 5 runs of 6. G1B's logs are read for how many players were away, and its debrief asks what they expected to lose.

*And if the owner takes the change,* at D150's statement (`Overhaul.md:499`). Proposed, not decided:

> **Decided (D150, amended).** A governor's request to make Defences its project, unanswered for twelve hours, is taken by the governor and reported as "answered by your governor: keep or change" (D41's form). A colony whose player refused the request, or changed it back, is besieged and sacked as before. **Set aside:** a wait that differs by temperament; a governor that reinforces without asking.

### P-05. What changed since the last visit

**Answers** F2-04, F2-06. **Seats:** 4, 7, 6. **Challenge:** hours, a heading and a line on arrival are clean. NEW that waits to be tapped makes every changed mark a thing to clear, against D48's "a page and not a backlog"; it survives as cleared once shown. The time-lapse is a named trade on three counts.

*Recommended.* Each log line carries its own hour. The log is headed "Since Wed 19:20". After days away one line says what the absence held: "Five days: nothing reached Cradle; stores rose by 43 materials and 16 propellant." A changed mark is lit once, and cleared once shown.

*The cost the seats missed.* By the producer's second fact none of this survives a restart today. It needs one record the client keeps beside the save, and a file format is an ADR. P-15's chronicle needs the same record: build it once, for both. Where it is kept is Q-15.

*Not recommended: the time-lapse.* Seat 7 withdrew it in Motion 2. It answered a finding about the Outpost on the map, which already changes; and a two-day flight shown in seconds on every return "teaches a pace the game then takes away".

### P-07. Cradle keeps a day; and P-09, a level drawn as a shape

**Answers** F2-04. **Seats:** 4. **Challenge:** P-07 is a named trade that the seat named itself: a fact that makes no decision, where "physics is kept where it makes a decision". It is bought with D193, "everything shown follows the right physics". The advocate adds what it must say: the opening screen then shows its sites in night for about half of each 6.46 days. P-09 is clean, but the two draw the same thing twice.

*Recommended: P-07 first.* Light the Outpost's body by the moon's own turn, once in its 6.46-day orbit, and not by the map's camera. It is the only proposal that makes the opening screen differ between two visits when the player has done nothing, and it makes the night lights, which already show a site's level at two a level, visible for half of every week. P-09's notches are wanted only if a phone still cannot tell day 3 from day 14 afterwards.

*How it plays.* Monday 19:01: sun from the left, the Mine in day. Tuesday 08:00: the line has moved 30 degrees. Friday 19:00: night over all three sites, each lit by its lamps.

*Cost.* One pull request, and it changes what the owner's hardware pass sees, so it goes in after that pass or is added to it. One owner's decision, Q-16: is Cradle locked to Hollin.

*Test.* The pixel difference that is 0 of 440,700 today is over 10% between visits thirteen hours apart.

### P-15. A chronicle and a ladder that grant nothing

**Answers** F2-14. **Seats:** 1, 5, 7. **Challenge:** clean on three conditions. No rung without a verb in Valen, since "players will chase whatever is honoured". The rungs are not D46's milestones, or the ladder grants something. And "the next rung" is one more voice saying what next.

*Recommended after G1B:* D48's chronicle as one page, on P-05's record. *Not now:* three hand-written sites; the log has twice refused content for its cost, and there is one developer.

### P-22. One notice, opt-in

**Answers** part of F2-03. **Seats:** 2, 7, both as a question for the owner. **Challenge:** a named trade the advocate would fight. A notice changes who starts a visit: today the player does, always.

*Options.* Do nothing: the game never speaks first. Smallest: one notice, off until the player turns it on, for one thing the player named ("tell me when the settler lands"). Larger: a daily line, "your news is in".

*The leader's ruling: not recommended now.* P-03 puts the hour on the screen, and whether that is enough is what G0 and G1B will show. Quiet hours are "proposed, not decided" (`GameDesign.md:674`), and a notice before them can wake a player. It is Q-20, asked after G1B.

## The stage after B

### P-11. The landing hour is the player's

**Answers** F2-07. **Seats:** 7, 3, 5. **Challenge:** a named trade. A free "Land by" control gives away the Drive branch (D88, D108) and is a free value where D40 has "every field is a choice from a list". It survives as **one row on the send sheet for each thrust researched**.

*How it plays.* Day 62: a relief for Tessaly. With Low-thrust drive the send sheet has three rows: 1 g, 16 d 21 h, 63 propellant; 0.3 g, 30 d 19 h, 34; 0.1 g, 53 d, 20. That is D22, decided once and lived with for weeks.

*Cost.* Three pull requests, an ADR, and Q-19: what the rows are before Low-thrust drive is researched (D22 against D108), and what Hard-burn does. The producer found the reach is wider than the seats said: the map, the send sheet and the hints each plan a flight again at its kind's thrust, so the ship's report must carry the thrust, and that is the save.

## Not recommended, and why

| Proposal or form | Why not |
|---|---|
| P-02, items shown as "not yet" | It promises what no rule has (D88) |
| P-02, a survey licenses a founding | A prerequisite that makes no decision; the record is already read |
| P-03, a dated line of seven days | D117 retired "what's coming". It survives only as D40's marks for what the player sent, inside Upcoming |
| P-03, an inbound raid's hour as next news | Not "set in motion" by the player (D50); as the last line it is an appointment |
| P-05, NEW until tapped | A backlog to clear (D48) |
| P-10, the governor's own judgment "unasked" | D7 did not choose it: "when a commander's own judgement fails, it feels like the game's fault" |
| P-13, a standing hint for idle hands | Not a first-encounter hint (D118); "All quiet" is allowed to be a good answer (D24) |
| P-14, raids that recur | Withdrawn by its seat in Motion 5 |
| P-15, hand-written sites | Content the log has twice refused for its cost |
| P-16, question 18 closed as layout | Against D38's "measured" |
| P-22, a notice | It changes who starts a visit. Not before quiet hours are decided (`GameDesign.md:674`) |

## What the set does together

The advocate read all 22 as one screen on one evening and found a list of chores and, in one place, pressure: an hour that is shown, chosen, announced and paid for is an appointment. That reading is right about the whole list and is the reason the list above is shorter.

What is recommended before G0 adds **one voice and removes one**. It adds a date to things the player already sent (P-03). It takes the offers out of the count of what needs the player (P-04). The header can then read "ALL CLEAR" on a quiet day; the scripted newcomer's read "N NEED YOU" at 81 visits of 81. Nothing recommended before G1B adds a rule, a timer or a reward.

Three pairs on the full list pull against each other, and the order above is how they are settled. P-02 thins the offers and P-04 uncounts them: the count first, because the log's own words favour it; the thinning after the measure. P-10 removes the last loss while P-14 asks for something at stake: P-10 turns the loss into a choice, and P-14's stake is one the player goes to. P-02 hides the Drive branch and P-11 needs it: hidden for G0, returned with its rule.
