# Vector:Zero: Design Review of 14 December 2026: Consolidated Review

**Status.** A review. Nothing in it is decided: every change is proposed for the owner, and no file outside `Design/Reviews/2026-12-14/` was changed. It is the second review of the design; the first is in `Design/Reviews/2026-12-04/`.

**The record's files.** [ExecutiveSummary.md](ExecutiveSummary.md) is the short form. This file holds the evidence. [ProposedDesignChanges.md](ProposedDesignChanges.md) holds a card for each proposal, P-01 to P-22. [DocumentationReview.md](DocumentationReview.md) answers the question about the documents. [OwnerDecisionBacklog.md](OwnerDecisionBacklog.md) holds the decisions asked of the owner, Q-01 to Q-20. The seats' own files are in [SeatReviews/](SeatReviews/), the challenge in [Challenge/](Challenge/), and the tables, listings and pictures in [Evidence/](Evidence/).

**Labels.** Every claim is **Measured** (someone ran it or counted it, and the record says who), **Documented** (the tree says it, at a path and line), **Judged** (a reviewer's reading), or **Recalled** (from memory of other games, checked by nobody).

## 1. The review's record

**What was reviewed.** `Design/` as it stood at commit `fc2d9ac` on branch `claude/kind-darwin-cs4yvy`, 14 December 2026: seven documents, seventy ADRs, the decision log D1 to D262, the first review of 4 December, the mockups and the playtest records. Between that commit and the last one of this review nothing changed outside `Design/Reviews/2026-12-14/`.

**How it was made.** The owner asked for the review and for every agent to run on the session's own model, the inventory and the fact checks included, which the prompt would have given to a cheaper one. Three phases, by the prompt in `.claude/commands/design-review.md`:

1. *The ground.* The leader ran the pacing model and the screen preview and had four tables built: a ledger of all 262 decisions with each one's state, an inventory of everything the documents mark as not settled, what became of the first review's 29 findings, and the documents' measures. The leader checked a sample of each against its sources (15 ledger rows, 11 inventory rows, 5 closure citations, the measures' headline figures); all agreed.
2. *Eight seats,* each a separate agent that could not see the others: the coverage map, the visit, the player's hand, the picture, the long game, the player on paper, other slow games, the documents. Each was given the same brief and the ground, and returned findings, solutions, what should not change, scores and questions for the owner.
3. *The challenge.* The leader merged the seats into one list of 28 findings and 22 proposals. Two fact checkers tested every finding against the tree, opening each citation and running again what could be run. An advocate for the five statements attacked every proposal. A producer costed every proposal against the code and the plan. The leader played the proposals that change a number through the pacing model, held the motions, ruled, and wrote this record.

**The seats are instances of one model.** "Independent" means a separate context, not a separate mind. Where six seats agree, that is one reading reached six times from different evidence; it is not six opinions. The record therefore gives the evidence for each finding and says what would overturn it.

**What was read.** Every seat lists what it read in full, what in part and what not at all, in section 1 of its file. Between them the seats read `GameDesign.md`, `Overhaul.md`, `MvpPlan.md`, `UIDesignSystem.md` and `UIImprovementReview.md` in full; `Tutorial.md` and `Interface.md` in part, since both are held or retired; the ADRs their findings cite; and the code wherever a finding is about the build.

**What was run.**

- *The pacing model* (`Tools/OverhaulTuning/`): stage A's and stage B's checks, and all twelve visit-by-visit listings ([Evidence/Pacing/](Evidence/Pacing/)). Seat 2 wrote a classifier that puts every visit of the model in one of six classes ([Evidence/Pacing/ClassVisits.py](Evidence/Pacing/ClassVisits.py)); the leader ran it again and it gives the same output line for line. Seats 1 and 5 ran the model on to day 84 and day 56 in copies outside the tree, and the fact check ran both again.
- *The screen preview* (`Tools/ScreenPreview/`): 63 of its 102 standard shots and a series of 22 over a week by the leader ([Evidence/Shots/Index.md](Evidence/Shots/Index.md)); 15 more by Seat 4 and a walk of three players through 81 visits by Seat 6, both on the player's own screen.
- *The documents' measures:* [Evidence/DocumentMeasures.md](Evidence/DocumentMeasures.md), with its script reproduced whole.
- *The proposals with a number:* [Challenge/Figures.md](Challenge/Figures.md).

**What was not available.**

- **Nobody played.** The pacing model plays an expert who buys whatever it can afford; it is not a person. Every statement about what a player would feel is Judged, and says so. G0 has not been played.
- **No GPU, no device, no motion.** Every picture is a still from a software preview, in Inter where the game uses Segoe UI. Whether the game is good to watch in motion cannot be told from this review.
- **No picture past day 23, and none of a held far colony.** The preview has no such scenario.
- **39 of the 102 standard shots were not rendered:** the glide, fade, return and rotation series, each several minutes here.
- **The leader's first series was shot on the wrong screen.** The `base-*` scenarios show a developer's bare base view; a stale line of the tool's README says otherwise. Seat 4 found it and shot the Outpost again. No finding in this record rests on the wrong stills.
- **A shallow clone.** History begins on 7 December, so nothing here rests on who changed what before then.
- **The web.** Seat 7's searches worked and its fetches were refused. What it says of other games is Recalled, and no finding rests on it alone.

## 2. The premises, as ruled

The brief gave five premises to test, not to assume. Each ruling is the leader's, made after the challenge.

**1. The game is dull during and between visits. Supported after the first sitting, during visits; not supported for the first sitting.**
- Measured: the first sitting gives nine hinted orders and an offer in 29 minutes, each with a clock time (Seat 6; fact check A).
- Measured: after it, a newcomer who does only what the hints name meets runs of 20, 10 and 24 visits in a row with nothing but offers. For the model's normal player, 44 to 64% of visits in each of the four weeks are empty or hold offers only.
- Between visits the design does better than its genre on paper: it promises to say when the next news lands (D50). The build keeps that promise for builds and research and breaks it for everything that flies (F2-03).
- What would overturn it: G0's players saying they looked forward to the offers.

**2. More interaction is what it lacks. Partly.**
- Six seats tested this and each rejected it as worded. Their evidence is sound: there is always something to tap. A hint-led player met 267 offer cards over 81 visits and never fewer than two; the model's player takes 1.4 to 4.6 decisions a visit.
- The leader does not adopt "not supported", because what those seats found missing is in part interaction of another kind. From week 2, 71 to 88% of the player's decisions answer a card. No screen drafts an operation; 8 of 23 kinds of order have no screen at all. The game lacks **things the player sets in motion and then hears back from**. It does not lack things to answer.
- So the premise is right that something is missing in the player's hand and wrong about the remedy it implies. More cards would deepen the fault. And the cheapest lack is not interaction at all: it is a date for what was sent and a word on how it ended (F2-03, F2-06). Most of what this review recommends before G0 adds no new thing to press.
- What would overturn it: a debrief in which players name what they were waiting for and still say there was too little to do.

**3. It is not yet interesting enough to look at. Partly: true of the opening screen between visits; not true of the map's stills; motion cannot be told.** See section 6.

**4. It is incomplete in ways that matter now. Supported.** For G0: "next news" leaves out flights, the siege has no card against D163, three hints open on the wrong action, and seven of thirteen research items do nothing. For G1B: the gate is not written whole anywhere. After day 28 no stage is named.

**5. The documents will not carry the rollout as they are kept. Supported as the place to find the current rule; not supported as a record.** See [DocumentationReview.md](DocumentationReview.md).

## 3. The findings

28 findings went to the challenge. The two fact checks ([Challenge/FactCheck-A.md](Challenge/FactCheck-A.md), [Challenge/FactCheck-B.md](Challenge/FactCheck-B.md)) opened every citation and ran what could be run. **None was refuted.** Eight hold as the seats wrote them. Twenty hold in part: a figure, a label or a decision already on record was wrong or missing, and is corrected here. Where the list claimed a gap and a decision turned out to cover it, the finding says so. The wording below is the corrected wording. Each finding gives the seats that raised it, the fact check's verdict, when it bites, and its evidence. **M** measured, **D** documented, **J** judged.

### The visit and the pull to return

**F2-01. D158 is met by cards.** Seats 1, 2, 3, 5, 6, 7. *Holds in part: every figure reproduces; one was mislabelled.* Now.
- M: for the model's normal player, 5 to 14% of visits are empty as D158 counts them; 44 to 64% are empty or hold offers only; 48 to 71% are not worth making by Seat 2's rule (no threat answered, no outcome read, no live choice). The leader ran the classifier again; so did the fact check.
- M: in week 2 of the normal balanced run, 28 of 38 decisions are offers, and 16 of 28 visits hold offers only. From 71 to 88% of week 2's decisions are started by a card, in all six runs.
- D: this is by design. D120 gave the stream the job of filling quiet visits; D141 says the model's empty visits "are not a pass criterion"; D158 is a change of course, not a test of worth; ADR-038 line 110 counts an opportunity "taken or declined" as a decision. No row accepts that most visits may hold offers only.
- D: the game asks "Did you want this visit?" and logs the answer (`GameApp/VisitQuestionsScreen.cpp:92`, `CommonLogic/RunLog.h:31`). `Tools/G0Report/Report.py` does not read it.

**F2-02. The stream fills quiet visits with choices that hold no trade, in a raid's dress.** Seats 1, 2, 3, 6, 7. *Holds.* Now.
- M: 53 of 108 offers hold no trade, in all six runs. A claim does nothing; it is "kept for stage B" on purpose (`GameLogic/OpportunityStream.cpp:278`). An idle seat with no Lab is offered "2 hours off the research under way".
- D: three kinds of four take effect in the instant they are taken. A derelict's 5 materials reach Cradle from Marrow, 0.6 AU away, "in the same millisecond" (ADR-033 lines 96 to 104), against D45, "nothing changes hands except by convoy" (`GameDesign.md:570`). D125 kept D45 for the trader by sending a ship. No row weighs the derelict against D45.
- D: an offer is a decision with an expiry, drawn with the same chip as a raid's deadline (`GameApp/EventRail.cpp:117`, `:450`). D170 decided that in words: "there is no 'Worth a look' section". D24 calls an opportunity optional.
- M: the header read "N NEED YOU" at all 81 of the hint-led player's visits. On day 3 the game's first threat sits below four offers; on a phone it is card 5 of 8.

**F2-03. The screen gives the player nothing dated to wait for.** Seats 2, 3, 4, 6, 7. *Holds in part: two details were wrong and are corrected here.* Now.
- D, M: "next news" is the soonest of builds, research and orders in motion (`GameApp/EventRail.cpp:315-405`; the leader opened it). The only orders in motion it is given are operations (`GameApp/RaidRail.cpp:229`), which no screen sends. A ship sent from the send sheet is not among them. ADR-042, line 127, says next news is "the soonest of builds, flights and research", and D50 asks for it. The rail read "Nothing is due" on day 2 at 19:00 with the survey ship in flight, on day 16 at 18:00 and on day 20 at 08:00 with the settler flying and founding. The settler's landing is never on the rail.
- M: on the phone the next-news card is the rail's last page and has no heading; the folded strip shows a count and nothing else. On a tablet with four offers open it is below the fold. *(The list had said the phone lacks it; it has it, where it is not seen.)*
- M: a flying ship's tag reads "SURVEY SHIP · your ship" where it fits, with no destination and no hour ([Evidence/Shots/p-s4-map-flight.png](Evidence/Shots/p-s4-map-flight.png) shows it where it does not fit). Section 2.19 decided the fuller tag (`Overhaul.md:1392`, `:1403`, `:1430`). *(The list had called the tag unbuilt.)*
- D: "an expected report exists only for an operation the player sent, and no screen sends one since SA.9" (ADR-038, line 133). D40's dated expectations are decided, provisional, and on no screen.
- M: the wait for the colony has no date. In the model's normal rushed run 19 visits in a row are not worth making (day 12 12:30 to day 16 22:30), 8 of them with nothing in flight.

**F2-04. Nothing shows what changed between two visits.** Seats 4, 6, 7. *Holds.* Now.
- M: on the phone's Outpost tab, the screen the game opens on (D91), the world on day 3, on day 5 under siege and on day 7 of an idle run is day 1's: 0 of 440,700 pixels differ by more than 8 levels in 255, and none by more than 3. The light follows the map's camera, not the clock: turning the map 98 degrees changes 33.2% of the body in the same minute (`GameApp/SystemScreen.cpp:146-151`). The leader repeated the measurement.
- D: a card present on the first frame is never NEW, and the memory of what was seen is lost on restart. ADR-047 line 163 accepts that knowingly.
- M: no phone screen draws a level. Research under way has no mark on the world. Between an idle day 3 and day 7 the phone's text differs in the count, the top card, the day and the two stores.
- Dropped from the list: that a finish is dated by the report that revealed it. The fact check found the wrong hour is the preview's stepping; the hosted client was not checked.

**F2-05. The siege has no card after its first hour, against D163; the raid has no words on the map; and the aftermath misleads.** Seats 4, 6. *Holds in part: the card is already decided.* Now.
- D: D163 has "the inbound card gives way to the siege's card, and 'Raid on Cradle: over' appears only when the siege ends". D11: every loss is a risk shown. D172 tunes the siege from G0's logs of besieged players.
- M, the idle run: after "Cradle under siege … hold out at 10:42" on day 5 there is no siege card on day 5 at 10:43, nor on days 6, 9 and 11; the header reads LIVE; the sack is logged on day 12 at 09:42. Afterwards the rates read "−1/day" and "Steady" with no cause, until output returns on day 19 at 09:42.
- M: on the map the raider is a red disc with no text on any size of screen, and Cradle's tag reads "home base · live" ([Evidence/Shots/crop-siege-map.png](Evidence/Shots/crop-siege-map.png)). A Shield lost in the raid reads "Shield · not built". Two days after a raid has ended its contact still reads "could already have reached Cradle".

**F2-06. The outcome of the player's own orders is not told.** Seats 4, 6. *Holds in part: five outcomes, not six.* Now.
- M, to day 20: none of five outcomes has a line that names the result. The survey of Veil gives no line (the map's card holds the facts), nor does Marrow's. Both raids read "Standing orders met it", a fixed text (`GameApp/RaidRail.cpp:103`), whatever the player answered; nothing names what fought or what was lost. The settler's landing gives no line, and the colony's first word comes 2 days 3 h later.
- M: a sixth line reports a raid that did not happen (the defects, below).

**F2-07. The player never chooses when news lands.** Seats 1, 3, 5, 7. *Holds.* Now for the Lab; next for the send sheet.
- D: "every journey is a choice between fast and expensive or slow and cheap" (D22, `GameDesign.md:561`). A ship "is sent … at its kind's thrust" (ADR-032 line 71); the send sheet gives one landing a row and no thrust. Five to ten nights a run fall short of 8 hours (`Overhaul.md:2383`).
- D: the pacing model sends the survey ship "to Veil, then Marrow at 0.1 g" (`Tools/OverhaulTuning/Model.py:733`), a hand the screens do not offer; the build's flies at 1 g. D183 dropped "thrust variety" as a check, knowingly.

### The player's hand

**F2-08. The game offers choices that cost and do nothing.** Seats 1, 2, 3, 5. *Holds in part: a survey's record is read.* Now, before G0's build is cut.
- M: seven of thirteen research items are named only in the tree's own tables (`CommonLogic/ResearchTree.cpp:73-89`): Picket buoy, Survey drone, Low-thrust drive, Hard-burn drive, Running dark, Convoy escort, Relief standing order. They are 300 of the tree's 456 Lab hours. ADR-031 line 50 defers their effects knowingly. No row says the Lab sells them meanwhile.
- M: a governor's temperament changes no outcome in the model's eighteen rows; ADR-059 records it and D247 leaves the presets open to retune.
- Corrected: a survey's record is read in four places (to refuse a second survey, by the first session, by a hint, by the map's card). What is true is that no founding, offer or outcome depends on it.

**F2-09. From week 2 the player answers cards; the screens draft almost nothing of the player's own.** Seats 1, 3. *Holds in part.* Now.
- M: no screen drafts an operation; 8 of 23 kinds of order have no drafting screen. The map holds one order, "Send a ship here".
- D: standing orders are set from a live threat's card or the day-1 hint; nothing holds them at rest. D40 is provisional on a playtest that D183 removed.

**F2-10. Choices are offered with no difference stated, and the day-3 threat card has no live alternative.** Seats 3, 6. *Holds, confirmed on the player's screen.* Now.
- M: on day 3 the threat's sheet reads "Raise the alert · Standing order · Ships stay in port; the guard stays home", "Scout them · One ship flies past and reports back", "Meet them outside · The guard goes out to fight on the way in". Two of the three need a guard ship that nobody owns on day 3. No line names a guard, the cost in output, the Shield, or whether Cradle holds. Raising the alert drops the rates at once.
- M: the day-1 standing-order sheet lists three names and describes none. The three governors at a founding differ by one word.

**F2-11. Nothing reports who started an action, and G2's measures were dropped, not moved.** Seats 1, 2, 3. *Holds in part: the log has half of it.* Now, for G0's report.
- D: `Choices.csv` has an `origin` column, "report" or "player", written for four kinds of order. Builds, sends, research and offers get no row (`GameLogic/HostedRun.cpp:327-414`). `Report.py` reads none of it.
- D: D183 dropped "at least one action in five started by the player" and "at least one expected report landing per visit, on average": "dropped, not moved to another gate" (`Overhaul.md:812-819`).

### The first days

**F2-12. After the first sitting the hints stop for a week, by decision; a newcomer on the hints alone has no reason to return on the second evening.** Seat 6. *Holds in part: the gap is decided and was partly foreseen.* Now: it is G0.
- M: ten orders in the first 29 minutes, three in the next seven days, thirteen in the three days from day 8 22:30. On day 2 at 19:00: two offers, no hint, "Nothing is due", a build queue empty since day 1 19:46, and a survey ship in flight that the rail does not mention. J: that is the visit at which a newcomer stops.
- D: the week without hints is the owner's choice of 11 December: "stage A's week keeps D184's hints alone" (D252). D261 measured a hint-only newcomer to day 28. D262 warned that a first sitting far longer than the visits after it "would make day 2 feel empty".
- J: the gap may be right. What makes it a stopping point is F2-03: nothing on the screen says the ship lands on day 4.

**F2-13. Three hints open on the wrong first action, and the phone's Lab sheet drops a branch.** Seat 6. *Holds: all four reproduce on the player's screen.* Now.
- M: "Your first build: a Shipyard" opens with the Depot chosen, and the button queues Depot 1 ([Evidence/Shots/n1.png](Evidence/Shots/n1.png)); the test asserts only the site (`Tests/GameAppTests/SystemScreenTests.cpp:895`). The Lab's hint opens the Research tab reading "Needs Lab 2.". "Found a colony at Marrow" opens a sheet whose first row is "Found on Veil".
- M, phone: with the settler ship queued the Lab's sheet draws no Guard branch, under a hint that says "Queue the guard ship behind it" (`GameApp/SiteSheet.cpp:455`; the sheet has no scroll).

### Completeness

**F2-14. Nothing is defined after stage B, and the decided game runs out inside it.** Seats 1, 3, 5, 7. *Holds in part: one figure corrected; the ending is by decision.* Now as a document; next as a build.
- D: no stage, gate or aim is named after day 28. The plan's route ends at `MvpPlan.md:141`. `GameDesign.md` names later design (D25, D46, D47) and gives it no stage.
- M, the model run on to days 56 and 84 in copies; the fact check ran both again: the last research item is done on days 21 to 26. On days 21 to 28 of the normal balanced run, 31 of 32 visits show a free queue slot at a home moon and nothing that may be built. Stores rise from 174/82 on day 28 to 843/406 on day 56. In weeks 5 to 8, 20 to 24 visits of 28 hold stream cards only. The last decision that is not a card falls on days 51 to 59.
- A limit of that run: past day 28 the model's player keeps stage B's policy of one colony, so the figures show what the tables offer and not what a player would do.
- D: the last scripted raid launches on day 24 (`CommonLogic/Tuning.h:567-578`) and lands on day 26 (D213).
- D: stage B ends its content on purpose. D109 accepts "A Lab with nothing to do". D120 set aside more to build at home and recurring raiders. D143 keeps one colony, D144 keeps Tessaly "for later", D150 sets aside a base that can be struck, D161 keeps upkeep out, D212 ends B on day 28. None names what follows.
- D: D48's chronicle and D25's milestones are decided and have no screen; which milestones is listed open (`GameDesign.md:817`).

**F2-15. The colony is lost by two days away.** Seats 1, 2. *Holds in part: the loss is decided; that absence causes it is decided nowhere.* Now: it is inside G1B.
- M, a probe over the unchanged model, run by Seat 2, the leader and the fact check ([Challenge/Figures.md](Challenge/Figures.md), section 1): with nobody away no colony is sacked in six runs. Away on day 24 alone: 1 of 6. Away on days 24 and 25: 5 of 6, sacked at 22:39 on day 27. Away on days 24 to 26: 6 of 6.
- D: the loss itself is decided. D150 sizes the raid so that a colony with neither Defences nor an answered request "is besieged and sacked", to test the governor "against a real loss" (`Overhaul.md:499`). D11: "The frontier is at risk; home endures."
- D: the documents also say "The governor digs in by itself: it asks for Defences as its project" (`Overhaul.md:2464`). Both halves are true. The governor asks; the build's governor drafts requests and changes nothing itself (`GameLogic/Governor.cpp:385-425`). So the player who does not answer is, in practice, the player who was away. No decision says that two days' absence should cost the colony, and the yardstick for absence has no figure (`GameDesign.md:630`).
- The sack costs 4 to 14 materials and one or two levels by day 28. Its weight is what it teaches, not what it takes.

**F2-16. Elsewhere nothing is at stake, and extending pays nothing the home can use.** Seats 1, 5, 7. *Holds in part: the overflow is not a loss for absence.* Next.
- D: "a played colony is never sacked", and week 2's raid costs "2 materials and a few hours" (`Overhaul.md:2464`, `:2369`). F2-15 refutes the first for a player who is away.
- M, at 84 days: a player who visits every day, with nothing left to spend on, loses 493 to 616 materials above the home store's limit, all of it after about day 56. Absence itself loses at most 22. *(The list had called the overflow a loss for absence.)*
- M: convoys carry 30 units each way about every four days between two stores that are both full by day 84.

**F2-17. Light delay decides nothing in the game as built.** Seats 1, 4, 5, 6. *Holds in part: the title is narrowed; D144 accepted it.* Next.
- M, from the player's map: Marrow is "0.61 AU · 5 min light". Tessaly Reach is "34.8 AU · 4 h 49 min light" and holds nothing a player can reach in stage B. Flight time, which is also the first statement, does decide: the guard's flight of 2 d 5 h decides F2-15.
- D: D144 kept Tessaly out of B knowingly: "light-hours of delay and a colony founded inside B cannot both be had". D145 has a colony report daily "whatever its distance".
- D: open question 18, how the delay is brought forward (`GameDesign.md:938`), waits on screens that SA.9 retired.
- M: the hint that teaches old light says "hours ago: their light took that long" (`GameApp/ChamberlainRail.cpp:217-220`) of a contact 0.5 AU away, which is four light-minutes. D50 wants the first session to have "seen light that is hours old".

**F2-18. The open list no longer says what blocks.** Seats 1, 8. *Holds in part: two of the four provisional decisions and two of the three splits were misdescribed.* Now.
- D: D40 is provisional "until the playtest" and D55 "until the playtest's adversarial raid plan"; D183 removed both tests. D54 waits on scripted nights that still exist; the step that confirms D54 and D56 (`MvpPlan.md:558`) is superseded.
- D: the act-by rule waits on "the debrief of G0" (`MvpPlan.md:375`), and that debrief's questions (`MvpPlan.md:810-835`) do not ask about it.
- D: six open entries are partly answered and still listed (`GameDesign.md:924` to `:938`).
- D: the overhaul records its own siege and report rules (D135, D145, D167), and `GameDesign.md` sections 5 to 7 do not carry them. D152 against D51, on absence, has no recorded trade.

**F2-19. Valen has no neighbours.** Seats 5, 7. *Holds in part: staged and admitted.* Later.
- D: D46's "four to six empires run by the game" have no place in Valen. D47 builds opponents in three stages and holds the third "Not before the first two have been played alone for a month". Risk 5 says so itself: "The first playable cannot test this; it has scripted raiders only" (`GameDesign.md:895`).
- Recalled, Seat 7, not checked: the nearest slow games hold their players with other people.

### The look

**F2-20. The far colony's picture, and all motion, have been seen by nobody.** Seat 4. *Holds in part.* Now: before G1B.
- D: fading by lateness is decided (D250, ADR-066). No preview scenario starts with a colony (`Tools/ScreenPreview/Driver.cpp:895`). Seat 6 held one by play on day 22; nobody rendered its own picture.
- M: every result cell of `Design/Playtests/SystemMapHardware.md`, H1 to H9, is empty.
- J, Seat 4's arithmetic from the code: at rest a docked ship jumps 240 degrees at each minute's redraw (`GameApp/OutpostCues.cpp:297-304`).

**F2-21. The phone gives the world a third of the screen.** Seat 4. *Holds.* Now.
- M: about 565 of 1,688 rows, and 435 with a job queued, against "The world takes the screen" (`UIDesignSystem.md:266`). No seat proposed a remedy inside the rules; it is Q-18.

### The documents

These seven are set out with their measures in [DocumentationReview.md](DocumentationReview.md), section 3. In one line each, as corrected:

**F2-22. Since D205 the log's row is the only Decided statement.** *Holds in part.* None of the 58 decisions from D205 has a "**Decided (Dn)**" statement in a body; 21 are named by a heading or a statement there and 37 by nothing. Rows of 8 to 11 December have daily medians of 378 to 510 characters; the three of 12 December run from 657 to 2,522.

**F2-23. An amended decision cannot be read in one place.** *Holds; all 14 read by hand.* Of 62 amendments, 10 are marked at both the row and the statement, 23 at the row only, 23 at the statement only, 6 at neither.

**F2-24. No rule says which document wins.** *Holds in part.* `AGENTS.md:13-19` orders the engineering sources and calls `GameDesign.md` the design authority; nothing ranks its log, its body and the other design documents. Nine places disagree today and one statement is incomplete.

**F2-25. The gates about to be played are not written whole.** *Holds in part.* Each gate has a row in `MvpPlan.md` section 2 (`:168`, `:201`), not in section 15 as `MvpPlan.md:91` promises. G1B's players and its founding day are in rows D159, D237 and D258 only, and its four statements disagree on whose logs are read.

**F2-26. The three states have become six.** *Holds in part.* Of 270 statements marked as not settled, 54 are marked stale by the inventory's own inference, five of them only in what they wait for, and 35 are answered in place. D247, D255 and D256 are a leader's reading logged as decided.

**F2-27. The cost of reading is neither bounded nor known.** *Holds in part: the costs are one seat's single reading.* Five plain questions cost 2,400 to 12,400 tokens each with search and met twelve ambiguities. Four of seven documents exceed one read, by bytes.

**F2-28. Containers are shared, sessions collide, words drift, reviews add weight.** *Holds.* 13 merges added rows on both sides. No D number has collided; one ADR number was taken twice. 1,485 lines of code cite a D number. No row after D208 says "Operations".

## 4. The coverage map

What the documents hold for each thing a 4X asks of its player, at six points in a game. From Seat 1.

**B** decided and built. **D** decided, not built in Valen. **P** provisional. **O** listed open. **–** absent. **X** outdated.

| | Build | Explore | Expand | Supply, trade | Fight, defend | Standing word | Other empires | Aim |
|---|---|---|---|---|---|---|---|---|
| First sitting | B, P | B | B | B | B | B | B | B |
| First week | B, P | B | B | B | B | B, P | B | B |
| Weeks 2 to 4 | B, P | – | B, P | B | B | B, P | X | B |
| Months 2 and 3 | – | O | D, – | –, O | D | D, P | D | – |
| First year | – | O | O | O | P, O | O | O | D, O |
| Never resets | – | O | O | O | O | O | O | O |

The first three rows are full and the last three are nearly empty. That is the plan's own choice: build four weeks, test them, then design on. The gap it leaves is the row for months 2 and 3, which a G1B player reaches on the day the gate closes.

## 5. The visits, by class and by week

The pacing model's 28 days, both orders of building together. A visit is put in one class, the highest that applies. **T** a threat answered. **N** an outcome read: something the player set in motion, or was warned of, has landed. **C** a live choice: a decision where another affordable option was left. **U** upkeep: everything affordable was bought. **F** offers only. **E** empty. Seat 2 calls T, N and C "worth making". Shares are rounded one by one.

| Pattern | Week | Visits | T, N or C | U | F, offers only | E, empty | D158's count of empty |
|---|---|---|---|---|---|---|---|
| Keen, 7 a day | 1 | 86 | 37% | 2% | 29% | 31% | 33% |
| | 2 | 98 | 20% | 5% | 41% | 34% | 36% |
| | 3 | 98 | 28% | 10% | 30% | 33% | 34% |
| | 4 | 98 | 19% | 9% | 40% | 32% | 37% |
| Normal, 4 a day | 1 | 50 | 52% | 4% | 36% | 8% | 10% |
| | 2 | 56 | 29% | 7% | 54% | 11% | 14% |
| | 3 | 56 | 45% | 11% | 39% | 5% | 5% |
| | 4 | 56 | 32% | 12% | 48% | 7% | 7% |
| Busy, 2 a day | 1 | 24 | 75% | 4% | 21% | 0% | 0% |
| | 2 | 28 | 46% | 11% | 43% | 0% | 0% |
| | 3 | 28 | 68% | 4% | 29% | 0% | 0% |
| | 4 | 28 | 75% | 7% | 18% | 0% | 0% |

D158's count differs a little from class E because a visit with no decision in it can still be one where an outcome was read.

Three things stand out. The busy player's game is the best of the three: two visits a day are nearly always worth making. The normal player's week 2 is the trough: more than half its visits hold offers and nothing else, and its longest run of visits not worth making is 19 in a row, over 4.4 days (rushed order, day 12 12:30 to day 16 22:30). And the keen player is the one the design serves worst: one visit in five is worth making in weeks 2 and 4. The class of a visit is the classifier's judgment, not a player's; the game already asks the player's ("Did you want this visit?") and no report reads the answer (F2-01).

## 6. The look, at three timescales

`UIImprovementReview.md` reads the look at the glance, the session and the campaign. The brief adds three tests: does the screen differ between one visit and the next; could a picture from day 3 and one from day 20 be told apart; is what is happening visible as happening.

**The glance.** The map's stills are the strongest pictures in the game, and they are held to approved mockups by machine. The phone's Outpost gives the world a third of the screen (F2-21).

**The session: one visit to the next.** The two tabs give opposite answers. On the map, with nobody touching anything, 51 to 77% of the picture differs between visits because the moons move on real orbits ([Evidence/Shots/p-idle-map-d1-1901.png](Evidence/Shots/p-idle-map-d1-1901.png), [p-idle-map-d7-1900.png](Evidence/Shots/p-idle-map-d7-1900.png)). On the Outpost, which is the screen the game opens on until a far colony is held, 0 of 440,700 pixels of the world differ between day 1, day 3, day 5 under siege and day 7 ([p-system-outpost.png](Evidence/Shots/p-system-outpost.png), [p-s4-outpost-idle-d7-1900.png](Evidence/Shots/p-s4-outpost-idle-d7-1900.png)). The leader repeated both measurements.

**The campaign: day 3 against day 20.** A picture from each can be told apart by which sites are filled. On a phone nothing else distinguishes them: no level is drawn (F2-04). No still exists past day 23, and none of a far colony (F2-20).

**Visible as happening.** This test fails on both tabs. A ship in flight is a square whose tag, where there is room to draw it, reads "SURVEY SHIP · your ship", with no destination and no hour; in [p-s4-map-flight.png](Evidence/Shots/p-s4-map-flight.png) there is no room. A siege is a red disc with no words over a tag that still reads "home base · live" ([crop-siege-map.png](Evidence/Shots/crop-siege-map.png)). Research under way has no mark. Orders going out are drawn; news coming home is not.

**Motion** was not seen. The design system's rules bound it tightly, and Seat 4 weighed those rules before proposing anything: they buy truth (a light that moved means something moved), an idle screen, and calm; they cost any hope that animation alone will make the world look alive. Its conclusion, which the leader adopts: *the frame rate that matters here is one frame a visit.* What must change between visits is state that reads as under way, not pixels that loop.

## 7. The motions

Five disagreements would have changed a recommendation. Each side was given the other's case and one reply; the replies are verbatim in [Challenge/Motions.md](Challenge/Motions.md).

**Motion 1. An offer as a place a ship is sent to** (P-04; Seats 3 and 7 against the advocate). The advocate: when one ship is the limit, the player at the screen when it docks sends it again, so presence pays, against D121. Seat 7 conceded: today's stream "is attendance-neutral by construction", and the proposal "removes that and puts nothing in its place". **Ruled: not recommended.** The count of P-04 goes in. A find with a standing answer is recorded for the stage after B. The owner is asked to give D121 a figure (Q-14).

**Motion 2. A time-lapse of the absence on return** (P-05; Seat 7 against Seat 4 and the advocate). Seat 7 withdrew it: it answered a finding about the Outpost with a show on the map, which already changes. **Ruled: not recommended.** P-05 stands in Seat 4's form, with NEW cleared once shown.

**Motion 3. Question 18: close it as layout, or ask it of Valen** (P-16; Seat 1 against Seat 5). Seat 1 conceded: D38 says the delay "is measured", and closing it by argument is not a measure. **Ruled: re-point it.** A headless run with a governed colony at Tessaly, the delay on and off, counting the requests answered differently. Not yet run.

**Motion 4. The colony's loss** (P-10; Seats 1 and 2 against D150 and the advocate). Seat 2 withdrew a wait set by temperament. What survives is a standing answer, not the governor's own judgment: a request for Defences left unanswered for twelve hours is taken and reported as "answered by your governor: keep or change". **Ruled: recommended, and placed after G1B against the seat.** It changes the deterministic core and the save days before the combined test, and as decided the gate's logs will show how many real players were away. The owner may place it earlier (Q-05).

**Motion 5. What stands against the player after day 28** (P-14; Seat 5 against the advocate). Seat 5 withdrew recurring raids: its run "shows the tables run out; it does not show raiders are what should fill them". **Ruled: the page names two candidate aims, the raiders' base and Tessaly Reach, and dates the choice to G1B's close,** on three answers the gate is made to give.

Two disagreements were not made motions, because the evidence to settle them is G0's: whether the return needs stakes (Seats 1, 5, 7) or news (Seat 6), and whether stage B's hints should open early. The record recommends the news first, because it is cheap and adds no rule, and leaves the stakes to the page of P-14.

## 8. What should not change

Each seat was asked what its evidence says to keep. Read together:

1. **Attendance does not pay (D121).** Five seats named it. The model's keen player ends within the margin the document calls "holds, narrowly" (`Overhaul.md:2386`). It is the reason Motion 1 fell.
2. **The home waits.** Night and absence cost the home nothing; the busy player, at two visits a day, has the best game of the three (section 5). The 24-hour siege and the guard behind the Shield (D13, D54) are what make that true.
3. **The clock, and real distances.** 1 g, real orbits (D193, D195), Tessaly 4.8 light-hours out. No proposal here shortens a wait.
4. **Research that unlocks and then ends (D88, D109).** The fault found is seven items that do nothing, not that the tree ends.
5. **The dense first sitting (D261, D262).** Nine hinted orders in 29 minutes, each with a clock time: the best half hour in the game on paper.
6. **A request with a drafted order.** Send, alter or refuse; "No deadline"; a standing order that acts when the player is away; one send sheet behind two doors (D166).
7. **"Next news" as the screen's last line (D50),** and a trader's ship that visibly comes (D125). The finding is that the promise is half kept, not that it is wrong.
8. **Honours that grant nothing (D48).**
9. **The look's rules.** Nothing moves without cause; the screen idles; glance, tap, sheet; the look held to its mockups by machine.
10. **Gates with their criteria written before play, and no streaks.**
11. **In the documents:** the three states; a number for every decision, never reused; the record of who decided; ADRs written in the commit that implements them, with measured figures; `UIDesignSystem.md`'s form; "How it plays".

## 9. Defects met in passing

None is a design finding. Each is cheap and is named so that it is not lost.

- **A raid that never came.** Any order at Cradle makes the governor assess, and a lost contact's widening circle counts as inbound (`GameLogic/Governor.cpp:1303`, `:254`; `CommonLogic/Track.cpp:268-291`). Seat 6 met a threat card reading "Seen 2 days 11 h ago" within a minute of sending the settler, and later "Raid on Cradle: over · Standing orders met it". Fact check A traced it. It is a claim the third statement forbids.
- **The model stops.** `Model.py --stage b --visits` ends with `KeyError: 'plan'` (`Tools/OverhaulTuning/Model.py:888`; `StageB.py:31` fills the table only when imported). The model is what the gates are read against; the producer would mend it first.
- **A stale line.** `Tools/ScreenPreview/README.md:60` says the default launch opens on the `base-*` view; the client opens the system screen (`GameApp/Client.cpp:420-429`). It cost this review a series of stills.
- **Two shots stop.** `p-base-offer-sheet` and `t-base-offer-sheet` tap "A derelict near Marrow"; the scenario now offers "A survey find near Marrow".
- **ADR-027 is not missing.** It is reserved for the held tutorial (`MvpPlan.md:884`), cited ten times and unwritten.

The three hints and the phone's Lab sheet of F2-13 are defects too, and are kept as a finding because they sit in G0's first half hour.

## 10. Scores, by seat

On the first review's scale: 1 fundamentally unresolved; 2 significant design work required; 3 promising but unvalidated; 4 strong and coherent; 5 demonstrated by play. No 5 was available. A blank is a dimension the seat did not study. The leader's column is the record's score; the reasons are in [ExecutiveSummary.md](ExecutiveSummary.md).

| Dimension | S1 | S2 | S3 | S4 | S5 | S6 | S7 | S8 | Leader | 4 Dec |
|---|---|---|---|---|---|---|---|---|---|---|
| The first four weeks, complete | 3 | 3 | 3 | 3 | 3 | 2 | 3 | | 3 | |
| After day 28, complete | 2 | | 1 | | 1 | | 2 | | 1 | |
| The core loop | 3 | 3 | 3 | | 2 | 3 | 3 | | 3 | 2 |
| The player's agency | 2 | 2 | 2 | | 2 | 2 | 2 | | 2 | 2 |
| Onboarding | | | 3 | | | 2 | | | 3 | 2 |
| Long-term progression | 2 | | 2 | | 2 | | 2 | | 2 | 2 |
| Respect for the player's time | 4 | 3 | 4 | 4 | 4 | 4 | 4 | | 4 | 3 |
| The pull to return | 2 | 2 | 2 | 2 | 1 | 2 | 3 | | 2 | |
| Visual interest | | | | 3 | | | 3 | | 3 | |
| The documents' sustainability | 2 | | | 3 | 2 | | | 2 | 2 | |

Seat 4 scored the look's part of the first four weeks and the look's documents. Seat 5 scored the loop, agency and pull from day 29. The first review's other eleven dimensions were not scored again.
