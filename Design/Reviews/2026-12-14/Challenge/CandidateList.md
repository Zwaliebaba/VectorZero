# The candidate list

Design review of 14 December 2026, Phase 2. Merged by the leader from the eight seats' files in `../SeatReviews/`. **It is kept as it stood when the challenge began.** The fact checks corrected a number of its figures and words (`FactCheck-A.md`, `FactCheck-B.md`, each under "For the leader"); the corrected wording is in `../ConsolidatedReview.md`, section 3. This is the list the challenge works on: nothing in it is a finding of the review until the challenge has been through it, and nothing in it is a decision.

Each finding gives the seats that raised it, where in their files (`S2 3.1` is Seat 2, section 3, finding 1), the claims it rests on, and when it bites. Each proposal gives the seats, the findings it answers, and what the seats said it costs and reaches. The seats' files hold the full evidence and every `path:line`.

Labels are the brief's: **M** measured, **D** documented, **J** judged.

## The premises, as the seats found them

| Premise | Seats' verdicts | Leader's ruling before the challenge |
|---|---|---|
| 1. Dull during and between visits | S1 holds from a date; S2 supported for weeks 2 and 4, not week 1; S3 supported for weeks 2 and 4; S4 supported for the keen player; S6 true at named visits, false in the first sitting; S7 supported during visits from day 8 | Supported after the first sitting, during visits: from the second evening for a newcomer on the hints, from day 8 for the model's player. Not supported for the first sitting |
| 2. More interaction is what it lacks | S1, S2, S3, S4, S6, S7: not supported as worded | Not supported. What is thin is something dated to expect, a consequence that is drawn, a choice with a live alternative, and a stake |
| 3. Not yet interesting enough to look at | S4 true of the Outpost, not shown for the map's stills; S6 the screen does not show that the world moved; S7 supported on one test of three | Partly: true of the opening screen between visits. Motion cannot be told without hardware |
| 4. Incomplete in ways that matter now | S1 in part; S2 in part; S3 supported; S4 in three places; S6 true for G0, in four places; S8 for "outdated" only | Supported |
| 5. The documents will not carry the rollout | S8 supported with a qualification; S1 for the long game; S4 partly | Supported as the place to find the current rule; not as a record |

## Findings

### The visit and the pull to return

**F2-01. D158 measures the wrong thing, and passes while most visits are not worth making.** Seats 2 (3, finding 1), 3 (finding 2), 5 (finding 2), 6 (premise 1, finding 5), 7 (F1), 1 (the grid). Now.
- M (S2, `Evidence/Pacing/VisitClasses-Summary.txt`): for the normal player 5 to 14% of visits are empty as D158 counts them, and 48 to 71% hold nothing, or nothing but a card that one line settles.
- M (S7): in week 2 of the normal balanced run 28 of 38 decisions are offer cards, and 16 of 28 visits hold cards only. M (S3): 72 to 88% of week 2's decisions are started by a card, in all six runs. M (S5, model run on to day 56): in weeks 5 to 8, 20 to 24 of 28 visits hold stream cards only, and D158 still passes.
- D (S2): the game asks "Did you want this visit?" and logs the answer (`GameApp/VisitQuestionsScreen.cpp:92`, `RunLog.h:31`); `Tools/G0Report/Report.py` does not read it.
- M (S6, a player who does only what the hints name, on the real launch screen): runs of 20, 10 and 24 visits in a row hold nothing but offers (day 3 22:30 to day 8 18:00; day 11 18:00 to day 13 22:30; day 16 08:00 to day 21 22:30). 73 of its 81 visits end with only offers on the rail.

**F2-02. The opportunity stream fills quiet visits with choices that hold no trade, wearing a raid's form.** Seats 2 (finding 5), 3 (finding 2), 6 (finding 5), 7 (F1), 1 (finding 2). Now.
- M (S2): 53 of 108 offers in the normal rushed run hold no trade. D (S1, S2): a claim does nothing (`OpportunityStream.cpp:278`).
- D (S7, S3): three kinds of four take effect in the instant they are taken; the derelict's 5 materials reach Cradle from Marrow, 0.6 AU away, at once (`ADR-033:96`, `:100-104`), against D45, "nothing changes hands except by convoy" (`GameDesign.md:570`), and against the first statement.
- D (S2, S7): an offer is counted in "NEED YOU" and carries an amber "Expires", as a raid does (D170), though D24 calls an opportunity optional. D (S3): the stream is drawn from one pinned seed and does not look at what the player holds.
- M (S6): the header read "N NEED YOU" at all 81 of the hint-led player's visits. On day 3 the first threat sits below four offers, and on the phone it is card 5 of 8; the colony's first request likewise.

**F2-03. The screen gives the player nothing dated to wait for.** Seats 2 (findings 2, 4), 3 (finding 1), 4 (finding 3), 6 (finding 1), 7 (F2). Now.
- M (S7; the leader repeated it on the phone's `system-run` dumps): "next news" is on 0 of 38 phone screens and 48 of 48 tablet and desktop screens. M (S4): 90 minutes into a 3.5-hour flight the rail reads "Nothing is due", and the ship is an untagged square (`t-s4-map-flight`); section 2.19 decided the tags and they are not built (`Overhaul.md:1392`, `:1403`, `:1430`).
- M (S2): "Next news" names the soonest thing of any kind; at 55 of 109 visit ends in the normal rushed run that is a routine level (`EventRail.cpp:382`, `:403`).
- D and M (S6): the card is built from builds, Lab research and raid items only (`EventRail.cpp:234-374`), though ADR-042 says next news is "the soonest of builds, flights and research" and D50 asks for it. The rail read "Nothing is due" at day 2 19:00 with the survey ship in flight, at day 4 19:00 with raiders 14 h 42 min out, and at day 16 18:00 and day 20 08:00 with the settler flying and then founding. The settler's landing, Day 19 23:49, is never on the rail.
- D (S7, S3): "an expected report exists only for an operation the player sent, and no screen sends one since SA.9" (`ADR-038:133`). D40's dated expectations are decided and have no screen.
- M (S2): the wait for the colony has no date. In the normal rushed run 19 visits in a row are not worth making (day 12 12:30 to day 16 22:30), 8 of them with nothing in flight; from charter to the settler's send is 2.4 to 9.3 days.

**F2-04. Nothing shows what changed between two visits.** Seats 4 (findings 1, 4, 5, 9), 7 (F3). Now.
- M (S4): on the phone's Outpost tab, the screen the game opens on (D91), 0 of 440,700 pixels of the world differ between day 1, day 3, day 5 under siege and day 7 of an idle run. The light follows the map's camera, not the clock: turning the map 98 degrees changes 33.2% of it in the same minute (`SystemScreen.cpp:146-151`). The map's stills differ by 51 to 77% between visits, because the moons move.
- D (S4, S7): cards present on the first frame are never NEW, and the memory of what was seen is lost on restart (ADR-047 lines 98, 163; `UIImprovementReview.md:90`). M (S4): a finish is dated by the report that revealed it (`BaseFeed.cpp:149`); the preview shows 20:16 for a 19:22 finish. S4 says this may be the preview's stepping.
- M (S4): the phone draws no level on any mark; research under way has no mark on the world.
- The leader notes: S7's own test of this used the `base-run` stills, which are not the player's screen (`Evidence/Shots/Index.md`, the correction). The finding rests on S4's stills.

**F2-05. The raid has no picture, the siege has no card, and the aftermath misleads.** Seats 4 (finding 2), 6 (finding 3). Now.
- M (S4): at day 5 10:40, under siege, the Outpost's world is day 1's and reads LIVE. On the map the raider is a red disc with no text, and Cradle's tag still reads "home base · live". After the raid a lost Shield reads "Shield · not built". Two days on, the spent contact still reads "could already have reached Cradle" (`d-idle-map-d7-1900`).
- M (S6, the idle run, six visits sampled): after "Cradle under siege … Standing orders hold out at 10:42" on day 5 there is no card until the sack on day 12 09:42, and the header stays "LIVE". After the sack output stops until day 19 12:00 with no word why or until when. D: D163 says a raid is one story with a card until it ends; D11 that every loss is a risk shown; D172 tunes the siege from G0's logs of besieged players.

**F2-06. The outcome of the player's own orders is not told.** Seats 6 (finding 4), 4 (finding 5). Now.
- M (S6, to day 20): none of six outcomes has a log line that names the result: two surveys, three raids, one landing. The survey of Veil gives no line (the map's card holds the facts). The raid's story reads "Standing orders met it" even when the player answered, names nothing that fought, and leaves the lost Shield unremarked. The settler's landing gives no line, and the colony's first word comes 2 days 3 h later.

**F2-07. The player never chooses when news lands.** Seats 7 (F4), 3 (findings 3, 8), 5 (4.4), 1 (finding 9). Now for the Lab; next for the send sheet.
- D: "every journey is a choice between fast and expensive or slow and cheap" (D22, `GameDesign.md:561`). A ship "is sent … at its kind's thrust" (`ADR-032:71`); the send sheet offers no thrust (`BaseFeed.cpp:762`). D (S7): five to ten nights a run fall short of 8 hours (`Overhaul.md:2383`). M (S3): the pacing model sends at 0.1 g, a hand the screens do not offer.

### The player's hand

**F2-08. The game offers choices that cost and do nothing.** Seats 1 (finding 2), 2 (finding 6), 3 (finding 3), 5 (finding 4). Now: before G0's build is fixed.
- D (S3, `ResearchTree.h:38`): 7 of 13 research items unlock nothing in the build: Picket buoy, Survey drone, Low-thrust drive, Hard-burn drive, Running dark, Convoy escort, Relief standing order. M (S5): they are 300 of the tree's 456 Lab hours.
- D (S1): a survey's record is read by nothing (`Universe.cpp:1948-1953`; `ADR-032:88`). M (S1, `Evidence/Pacing/StageB-Checks.txt`): a governor's temperament changes no outcome in the model's 18 rows.

**F2-09. From week 2 the player answers cards; the screens draft almost nothing of the player's own.** Seats 3 (findings 1, 7), 1 (finding 9). Now.
- D (S3): no screen drafts `OrderKind::Operation`; 8 of 23 order kinds have no screen. The map holds one order, "Send a ship here"; a ship in flight takes none. Standing orders can be set only inside a live threat's sheet.
- D (S1, S8): D40 is provisional until a playtest that D183 removed.

**F2-10. Choices are offered with no difference stated, and the day-3 threat card has no live alternative.** Seats 3 (finding 4), 6 (finding 7, premise 2). Now.
- D (S3): two of its answers need a guard ship that nobody owns on day 3. "Raise alert" is a standing order; sending it early costs output 32 hours sooner. The sheet says neither.
- M (S6): the day-1 standing-order sheet describes no option; the threat sheet's three answers are equal with no warship, none raises the Shield, and no line says whether Cradle holds; three governors' temperaments carry no word on what each changes. Of 30 hinted actions to day 15, three sheets show a live alternative, and no action is asked of the player unprompted.

**F2-11. Nothing measures who starts an action, and G2's measures have no successor.** Seats 3 (finding 5), 1 (finding 8), 2 (finding 9). Now, for G0's report.
- D (S3): `actions_taken` counts orders, not whether a card or the player began them. D (S1, S2): G2's dropped checks (an expected report on every visit, one decision in five self-started, catch-up read in under ten minutes) were not replaced.

### The first days

**F2-12. The hints are the newcomer's only plan, and they stop for a week.** Seat 6 (finding 2, the newcomer's table). Now: it is G0.
- M (S6): 10 hinted actions in the first 29 minutes, 3 in the next seven days, 13 in the three days from day 8 22:30. A newcomer on the hints alone has an empty build queue from day 1 19:46 and meets, on the second evening (day 2 19:00), two offers, no hint and "Nothing is due" while the survey ship flies to Marrow. J: that is the visit at which they stop.
- D: `Tutorial.md` 2 names the fault, "teaches answering, never wanting"; D262 packs the first sitting; nothing spreads what follows.
- M (S6): the first sitting itself is strong: ten orders, each with a clock time, in 29 minutes.

**F2-13. Three hints open on the wrong first action, and the phone's Lab sheet drops a branch.** Seat 6 (findings 6, 8). Now.
- M (S6): "Your first build: a Shipyard" opens with Depot preselected, and the primary button queues Depot 1 (the test at `SystemScreenTests.cpp:895` asserts only the site). "Raise the Lab for the charter" opens the Research tab reading "Needs Lab 2.". "Found a colony at Marrow" opens a sheet whose first row is "Found on Veil".
- M (S6, phone): once the settler ship is queued the Lab sheet does not draw the Guard branch, while the hint says to queue the guard ship (`SiteSheet.cpp:455`; the sheet has no scroll). S6 notes the preview's font is wider than the game's.

### Completeness

**F2-14. Nothing is defined after stage B, and the decided game runs out inside it.** Seats 1 (finding 1), 5 (findings 1, 3, 4), 3 (finding 6), 7 (F5). Now as a document; next as a build.
- D (`Evidence/OpenInventory-2.md`, "After stage B"): no stage, gate or aim is named after day 28.
- M (S5, S1; the model run on in a scratch copy): research ends on days 19 to 26. M (S7): on days 21 to 28, 31 of 32 visits of the normal balanced run show a free queue slot and nothing that may be built. M (S5): stores rise from 174/82 on day 28 to 843/406 on day 56. M (S1): the last decision that is not a card falls on days 51 to 59. D (S1): the last scripted raid lands on day 26 (`Tuning.h:567-578`).
- D (S1, S5, S7): D25's milestones and D48's chronicle are decided and have no screen.

**F2-15. The one thing that can be lost is lost by two days away.** Seats 2 (finding 3), 1 (finding 3). Now: it is inside G1B.
- M (S2, a scratch copy of the model with `--absent 24,26`): two days away on days 24 to 26 sack the colony in 5 of 6 runs. The home has a standing answer and a seven-day siege; the colony has neither.
- M (S1): the busy player's guard lands at 01:10 on day 27 or 28, after the raid at 22:38 on day 26. D (S1): `Overhaul.md:2464` says a colony "digs in by itself"; the model changes a governor's project only when a visit answers (`StageB.py:413-416`, `:564-570`).
- J (S2, S1): an unnamed trade against the fourth statement.

**F2-16. Elsewhere nothing is at stake, and extending pays nothing the home can use.** Seats 1 (findings 5, 6), 5 (findings 3, 6), 7 (premise 2). Next.
- D (S7): "a played colony is never sacked", and the week-2 raid costs "2 materials and a few hours" (`Overhaul.md:2464`, `:2369`). M (S1): the home loses 493 to 616 materials above its store's limit between days 8 and 84 (D127), which is the one loss for absence that is live (S7 3.2). M (S1, S5): convoys carry 30 units between two full stores.

**F2-17. The first statement decides nothing in the game as built.** Seats 5 (finding 5), 1 (finding 4), 4 (finding 10), 6 (finding 9). Next.
- M (S5, S4): Marrow is 5 light-minutes from home; Tessaly Reach, 4 h 49 min, holds nothing the player can reach in stage B (D144). D (S1, S5): open question 18, whether light delay changes decisions, waits on a test of screens that were retired.
- M (S6): the hint that teaches old light says "hours ago: their light took that long" of a contact about 0.5 AU away, which is four minutes; D50 wants the first session to have "seen light that is hours old".

**F2-18. The open list no longer says what blocks.** Seats 1 (findings 3, 4, 10), 8 (finding 5). Now.
- D (S1): D40, D54, D55 and D56 are provisional with no test since D183. The act-by rule waits on a G0 debrief question nobody wrote (`MvpPlan.md:375` against `:810`). Six open entries are partly answered and still listed (Q4, Q6, Q8, Q9, Q13, Q18's wait).
- D (S1): the overhaul and `GameDesign.md` 5 to 7 disagree without a recorded trade: absence (D51 against D152), regions (5.3 against D145), and two sets of siege rules (7.2 against D135, D136, D163, D167, D172).

**F2-19. Valen has no neighbours, and the nearest games hold their players with people.** Seats 5 (finding 7), 7 (F6). Later.
- D: D46's four to six game-run empires have no place in Valen. One human among empires run by the game is the ordinary case (D34).

### The look

**F2-20. The far colony's picture, and all motion, have been seen by nobody.** Seat 4 (findings 7, 8). Now: before G1B.
- D (S4): fading by lateness is decided (D250, ADR-066); no preview scenario holds a colony (`Tools/ScreenPreview/Driver.cpp:895`). M: every result cell of `Design/Playtests/SystemMapHardware.md` H1 to H9 is empty. D: at rest a docked ship moves 240 degrees at each minute's redraw (`OutpostCues.cpp:297-304`).

**F2-21. The phone gives the world a third of the screen.** Seat 4 (finding 6). Now.
- M (S4): about 565 of 1,688 rows, and 435 with a job queued, against "The world takes the screen" (`UIDesignSystem.md:266`).

### The documents

**F2-22. Since D205 the log's row is the only statement of a decision.** Seat 8 (finding 1); `Evidence/DocumentMeasures.md`. Now.
- M: 58 of 58 decisions from D205 are in the log only. The median row grew from 108 characters on 3 December to 2,095 on 12 December; D262 is 2,522. At the present rate the log passes one 25,000-token read in about 16 more rows. D: `AGENTS.md:276` sends a decision to the log and names no body.

**F2-23. An amended decision cannot be read in one place.** Seat 8 (finding 2). Now.
- M: of 62 amendments, 10 are marked at both the row and the statement, 23 at the row only, 23 at the statement only, 6 at neither. 14 of 39 "Amends Dx" leave no mark on row Dx.

**F2-24. No rule says which document wins.** Seat 8 (finding 3). Now.
- D: ten disagreements between live documents are listed in S8 3, finding 3; `AGENTS.md:13-19` orders the engineering sources only.

**F2-25. The gates about to be played are not stated in one place.** Seat 8 (finding 4). Now: before G0 and G1B are judged.
- D: `MvpPlan.md:91` promises each gate "written down before it is played (section 15)"; section 15 holds G1 and the superseded G2. G1B is assembled from six rows, and its four statements disagree on day 28 and on which logs.

**F2-26. The three states have become six, and a third of the open marks are not open.** Seats 8 (finding 5), 1 (finding 4). Now.
- M: of 270 statements marked as not settled, 54 are stale and 35 are answered in place. D: D247, D255 and D256 are a leader's reading logged as decided.

**F2-27. The cost of reading is neither bounded nor known.** Seat 8 (finding 6). Now.
- M: five plain questions cost 2,400 to 12,400 tokens each with search and met twelve ambiguities. Four of seven documents exceed one read. 28% of their 193,636 tokens is retired, held, done or superseded. `AGENTS.md` and `CLAUDE.md` never name `Overhaul.md` or `UIDesignSystem.md`.

**F2-28. Decision, specification, plan and history share every container; sessions collide; the words drift; reviews add weight.** Seat 8 (findings 7 to 10). Next.
- M: 13 merges added rows on both sides; one ADR number was taken twice. 1,485 lines of code cite a D number. D208 renamed the rail and no later row uses the new name. The first review is 32% of `Design/`'s Markdown.

### Defects met in passing

- `Tools/OverhaulTuning/Model.py --stage b --visits` stops with `KeyError: 'plan'` (`Model.py:888`); see `Evidence/Pacing/README.md`.
- `Tools/ScreenPreview/README.md:60` says `base-run` is what the default launch opens on; the client opens the system screen (`GameApp/Client.cpp:420-429`).
- Two standard shots, `p-base-offer-sheet` and `t-base-offer-sheet`, stop on a tap that finds no text.
- ADR-027 is cited ten times and has no file.
- To verify (S6, finding 10): the threat card of day 15 appeared within a minute of sending the settler, reading "Seen 2 days 11 h ago", and not at all in the run that did not send it; its raid ended at Day 16 02:01, before its own "Decide by Day 16 07:08". S6 did not trace the cause.

## Proposals

Every proposal is proposed, not decided.

**P-01. Measure what a visit is worth, beside D158.** Seats 2 (P1), 3 (P5), 5 (4.2). Answers F2-01, F2-11.
`Report.py` reads "Did you want this visit?". The model's checks and the gate's report print, beside empty visits: the visits holding a decision that is not a stream card, the share that hold offers only, the longest run of visits not worth making, and the share of actions the player started. Tools and documents; one or two pull requests; one owner's decision (the threshold). Before G0.

**P-02. Offer nothing that does nothing.** Seats 1 (S2), 2 (P5), 3 (P2 A, P3 A), 5 (4.4). Answers F2-08, part of F2-02.
The Lab lists only the six items that work, or shows the seven as "not yet". Claims leave the stream; a find whose research is done is not offered. S1 adds: a survey licenses a founding, so the record is read. S2 orders it after P-01, since empty visits rise. One pull request to the rules; ADR-033's pinned draws move; a save that holds a withheld item needs a stated rule. Before G0's build is fixed.

**P-03. A flight is a forecast, on every size of screen.** Seats 3 (P1), 4 (S3), 6 (solution 1), 7 (S2), 2 (P2, P4). Answers F2-03.
- Smallest, and S6's whole proposal: "next news" takes the soonest of everything dated: builds, research, the player's ships' landings, an inbound raid's arrival, a founding's first report. One pull request (`EventRail.cpp`); no owner's decision, since D50 and ADR-042 already say it.
- A ship's line reads "to Veil · lands 23:06", in the tag order 2.19 decided.
- "Next news" becomes two lines, the next thing due and the next news, and counts ships in flight with the hour their word is due; a word past its hour reads "overdue" (the text exists, `BriefingText.cpp:285`).
- The phone's folded strip reads "3 need you · next news 22:45".
- The expedition has a line: what the charter still lacks and what moves it.
- S7's larger form: Upcoming as a dated line of seven days.
Screens only; two to four pull requests; one owner's decision (is a routine level news).

**P-04. Offers are offers; then an offer is a place, and taking it is a send.** Seats 6 (solution 5), 7 (S1), 3 (P2 B), 2 (question 5). Answers F2-02, F2-01.
Smallest, raised by three seats: offers leave the "NEED YOU" count for a group of their own below it, without amber (amends D170). M (S6): the hint-led player's visits that end under "NEED YOU" with only offers fall from 73 of 81 to none; in the model's week 2, 7 visits of 28 then hold something of the player's own. Recommended by both seats: a derelict or a find is a mark on the map, taken by sending a ship from the one send sheet (D166), as the trader's ship already works (D125); its gain comes home in the hold. At most three stand, and none is stamped with an expiry. Three pull requests (rules and save; map and sheet; the model); amends D120 and D170. D158's count of empty visits rises: with no cards at all 75% of week 2's normal visits are empty (S7).

**P-05. What changed since the last visit.** Seats 4 (S5), 7 (S3), 6 (the returning player). Answers F2-04.
Each log line carries its own hour. The log is headed "Since Wed 19:20", from the visit record the client keeps (`GameApp/VisitTracker.h`). Changed marks hold NEW until tapped, lit once for 1.5 s, and outlive a restart in a record beside the save. S6 adds one line on arrival after days away ("Five days: nothing reached Cradle; stores rose by 43 materials and 16 propellant"). S7 adds at most eight seconds of time-lapse on return, drawn only from what the seat heard; S4 recommends against it. One to three pull requests, screens; one owner's decision (where "seen" is kept).

**P-06. Tell the outcome of every order.** Seat 6 (solution 4). Answers F2-06.
Three log lines from facts the game already holds: the survey ("Veil surveyed: 4 build sites, all free"), the raid ("Shield 1 met a scout and was lost; nothing was taken"), the landing ("Settler landed at Marrow; first report about Day 22"). One or two pull requests, screens; it reaches the report's layout only if the raid's report does not carry what fought.

**P-07. Cradle keeps a day.** Seat 4 (S1). Answers F2-04.
The Outpost's body is lit by the moon's own turn, once in its 6.46-day orbit, not by the map's camera. One pull request; one owner's decision (is Cradle locked to Hollin). S4 names its trade against the fifth statement: a fact that makes no decision.

**P-08. The raid drawn, and the siege carded.** Seats 4 (S2), 6 (solution 3). Answers F2-05.
Words first: the raider's tag, "under siege since Fri 09:42" on Cradle, "lost Fri 09:42" on a lost module, a spent contact's line retired. Then the raider's mark in the Outpost's ring. S6: the siege's card stays for its whole length with the hour of the sack, then a recovery card with the hour output returns; the header reads "BESIEGED". Two or three pull requests, screens; one owner's decision for the mark, since the Outpost "shows its body alone" (D179), and none for the card, which D163 and D11 already ask for.

**P-09. A site's level drawn as a shape on the phone.** Seat 4 (S4). Answers F2-04. One notch a level under each mark. One pull request; one decision.

**P-10. The governor acts for the player who is away.** Seats 2 (P3), 1 (S3). Answers F2-15, part of F2-08.
S2: a governor takes its own unanswered change of project after a wait set by its temperament: cautious at once, steady after 12 hours, bold never. S1: the governor makes Defences its project unasked and reports "keep or change", in D41's form; reinforcements stay a request. M (S2, scratch model, `--governor-acts 12`): the colony holds in all six runs at two, three and six days away, and nothing changes for a player who answers. It reaches the deterministic core; one owner's decision. S2 names the trade against D150's "a real loss".

**P-11. The landing hour is the player's: thrust on the send sheet.** Seats 7 (S4), 3 (P3 B), 5 (4.4). Answers F2-07.
One control, "Land by": the sheet opens at the fastest landing, the player moves it later, the game sets the thrust (D22) and shows the propellant. It reaches the rules and the order's wire layout. D108 makes low thrust an item of research, so either the control waits for it or that item is read again. After G1B.

**P-12. The threat sheet tells the truth, and standing orders have a place at rest.** Seats 3 (P4), 6 (finding 7). Answers F2-10, F2-09.
An answer that needs a guard ship says so; "Raise alert" shows its price; the Shield is named. A line on the base shows the standing orders at rest and opens them. One or two pull requests, screens.

**P-13. A hint for idle hands, and the three hints mended.** Seat 6 (solution 2, findings 6 and 8). Answers F2-12, F2-13.
When nothing is building or researching and stores stand above the reserve, one hint: "Your builders are idle", opening the build sheet with nothing preselected. Larger, and the owner's: stage B's hints open when stage A's are spent, not on day 8; it reaches pacing (D115 to D119). The three hints open on the action they name, and the phone's Lab sheet draws every branch. One or two pull requests, screens. M (S6): hint-led visits with an idle crew and no hint, days 2 to 8: 20 now.

**P-14. Name the stage after B on one page, before G1B opens.** Seats 5 (4.1, 4.3), 1 (S1). Answers F2-14, F2-16.
One page: the aim and the age's length, the gate, and the order of building: the measure, an opponent who can lose, a drain, the rest of the tree, the far place, neighbours. Both seats make the opponent D47's seeded raiders in Valen, whose base can be found, struck by D40's first operation, and falls; upkeep enters with the fleet. It reopens two set-asides, D120's recurring raiders and D150's base that can be struck. Now: one pull request of documents and three owner's decisions. Built: five to eight pull requests and an ADR, reaching the rules, the save and the wire.

**P-15. A chronicle and a ladder that grant nothing.** Seats 1 (S5), 5 (4.1), 7 (S5). Answers F2-14.
D48's chronicle as one page filled from the log; about eight rungs from the events D25 names; the Log shows the next rung. S7 adds three survey sites told in three chapters each, hand-written. One pull request for the page; two more for the sites.

**P-16. Ask question 18 of Valen, or close it.** Seats 5 (4.5), 1 (S4). Answers F2-17.
S5: run D38's comparison headless on Valen, with a governed colony at Tessaly and the delay on and off; if it clears G1's line, make stage C's second colony the far one. S1: close question 18 as answered by layout. The seats disagree.

**P-17. Answer or prune the open list.** Seats 1 (S3, S4), 8 (5). Answers F2-18, F2-26.
Say what ends the provisional state of D40, D54, D55 and D56. Write the act-by question into G0's debrief. Prune the six stale entries. One table sets Valen's rules beside Arden's for absence, regions and sieges. Documents only; owner's decisions.

**P-18. The documents: a README with the order of authority, a checker, and a thin log.** Seat 8 (4, steps 1 to 3). Answers F2-22 to F2-24, F2-26, F2-27.
Step 1: `Design/README.md` with the map, the order of authority and the write path; the ten stale sides corrected. Step 2: `Build/CheckDesign.py` on the Linux job, checking mirrored amendment marks, references and that no head gives a range of D numbers; the 14 marks and 41 paths fixed. Step 3: the log moves to `Design/DecisionLog.md` with State and Home columns; a new row is one sentence. Three pull requests, documents and `Build/`; one owner's decision. Before another decision is logged.

**P-19. A Gates page.** Seat 8 (4, step 4). Answers F2-25. G0 and G1B whole: who plays, what is logged, pass and change of course, the debrief. One pull request. Before either gate is judged.

**P-20. Topic pages that hold the rule as it stands.** Seat 8 (4, steps 5 and 6). Answers F2-22, F2-27, F2-28.
Pages of at most 6,000 tokens; governors and colonies, and economy and supply, before the stage after B is designed; others when next touched. Superseded text moves to git, the log and an archive: the trade S8 names.

**P-21. Let the far colony and the motion be seen.** Seat 4 (findings 7, 8). Answers F2-20.
A preview scenario with a held far colony, and one at day 14. The hardware pass H1 to H9 run and written down. The README's line corrected. Tools and one session on hardware.

**P-22. After G1B, one opt-in notice: "your news is in".** Seats 2 (P8), 7 (question 6). A question for the owner, not for now.

## Where the seats disagree

1. **A replay of the absence.** S7 recommends eight seconds of time-lapse on return; S4 recommends against, as an ambient show outside principle 5.
2. **Question 18.** S1 closes it as layout; S5 would ask it of Valen before the far colony is built.
3. **The colony's loss.** S2 and S1 would have the governor act alone; D150 wanted "a real loss", and S1 and S7 also find that nothing is at stake.
4. **The seven items.** Hide them (S1, S3), or show them as "not yet" (S5's option), which promises.
5. **Offers.** Take away the hollow kinds (P-02) and D158's ceiling is passed at once (S2, S7); make them sends (P-04) and the ceiling still rises; take them out of the count (S6) and week 2 has 7 visits in 28 with something of the player's own.
6. **Stakes or news.** S1, S5 and S7 find too little at stake; S6 finds that "the return needs news, not stakes", and S2 that the one stake there is falls on the player who was away.
7. **The hints.** S6 would open stage B's hints when stage A's are spent; D115 to D119 set the pace by the day.
