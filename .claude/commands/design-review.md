---
description: Multi-agent review of the design in Design/ - completeness, interaction, look, pacing and return, and whether the documents will scale
argument-hint: "[optional steer: a focus, a seat to drop, a question to add]"
---

# Design review

You are the leader of this session, as `CLAUDE.md` defines it. Run the review below over the game design stored in `Design/`, and leave its record in `Design/Reviews/<today as YYYY-MM-DD>/`. If that folder exists, add `-2`.

**The owner's opt-in.** I am the owner, and by running this prompt I opt in to a multi-agent run for this one review. Use the Agent tool, with a phase's parallel calls in one message; a Workflow script is allowed where you judge the fan-out needs one. For this review only, the seats of section 5 run on your own model and not on Sonnet, because a seat's work is design judgement. Sonnet does the inventory of section 4 and the fact check of section 6.

**The owner's steer for this run:** $ARGUMENTS

If that line is empty or still shows a placeholder, there is no steer.

## 1. The brief

The owner asks five things of the design as it stands in `Design/`:

1. **Is it complete?** What is missing, thin, contradicted or outdated, for a game that is to be built on from here.
2. **Is there enough to do?** How to make it more interactive.
3. **Is it worth looking at?** How to make it visibly more interesting.
4. **Is it worth opening again?** The game is slow by design and stays slow. Slow must not be boring, and a player must have a reason to log in again.
5. **Will the documents hold?** Whether the way the design is written down is sustainable for the rollout ahead: the stages after B, the systems still open, and more sessions and agents working in parallel.

Every gap the review reports comes with a solution. A finding without one is unfinished.

**What the words mean here.** Hold every seat to these, so that no answer is a matter of taste.

- **Complete** is judged along the player's arc (the first sitting, the first week, weeks 2 to 4, months 2 and 3, the first year, a universe that never resets) and across what a player does in a 4X (build, explore, expand, supply and trade, fight and defend, command by standing word, deal with other empires, aim at something). A gap is one of three kinds: *listed open* (the documents already say so), *unlisted* (nothing addresses it), or *outdated* (an earlier text no longer fits a later decision). A gap is ranked by when it bites: now, before G0 and G1B; next, the stage after B; later.
- **Interactive** does not mean more taps. A visit is interactive when the player makes choices that have a live alternative, starts things nobody prompted, and handles the world itself and not only cards about it. Count: the share of decisions with a live alternative, the share of actions the player starts unprompted, the verbs available by day, and what there is to do in a visit where nothing is due.
- **Worth looking at** is read at the three timescales of `Design/Archive/UIImprovementReview.md`: the glance, the session, the campaign. Three tests. Does the screen differ between one visit and the next? Could a picture from day 3 and one from day 20 be told apart at a glance? Is what is happening in the world visible as happening? The owner's line for the look is: "Less dashboard. More command centre. The universe is the interface."
- **Slow but not boring.** The clock is not the defect. Boring is a visit with nothing worth deciding, expecting or seeing, and a wait with nothing to look forward to. The design's own measures are D10 (the visit), D24 (the empty visit), D158 (the ceiling on empty visits), D262 (the dense first sitting) and the gates G0 and G1B. Add one lens the documents do not have: a visit that is *not empty* is not yet a visit *worth making*.
- **Worth opening again** means pull, not pressure. Pull is an outcome the player set in motion and wants to see, a plan coming due, news with a known hour, a world that has visibly moved. Pressure is loss for absence, offers that lapse, streaks, and timers that punish a late visit. Classify every return mechanism, existing or proposed, as one or the other.
- **Sustainable documents.** The owner or an agent can find the current truth on a topic in one place and at a known cost in reading. A new decision touches a bounded number of places. A stale statement can be found by a machine. Two sessions working in parallel do not collide. The structure can take the next 250 decisions without the first 262 becoming harder to use.

**The premises.** The brief assumes five things. They are tested before they are served, and a seat says so when its evidence goes against one.

1. The game as designed risks being dull during and between visits.
2. More interaction is what it lacks, and not stakes, variety or something to expect.
3. It is not yet interesting enough to look at.
4. It is incomplete in ways that matter now.
5. The documents will not carry the rollout as they are kept today.

## 2. Fixed points

- **This is a review.** Nothing in it is a decision. Do not edit any existing file under `Design/`, or any code. Do not mint a D number or an ADR number. Everything written goes under the review's folder.
- **It is the second review.** The board of 4 December 2026 left `Design/Reviews/2026-12-04/`, and D33 to D56 answered it. Do not repeat it. Audit what it found against what has been decided since, and say what is closed, what is open and what the overhaul (D78 onward) has overtaken. Its dimensions outside this brief (physics, fairness between players, the server) are not reviewed again.
- **Nothing is fixed, and trades are named.** D8 lets any starting point be traded. D33 asks that a proposal which trades against one of the five statements says so, and says what the trade buys. A proposal that needs pressure to bring a player back trades against the fourth statement, "The game waits for you". A proposal that needs decoration trades against principles 2 and 5 of `Design/UIDesignSystem.md`. Both may be proposed. Neither may be slipped in.
- **Set aside stays set aside** unless new evidence is brought, and the proposal says what the evidence is.
- **The clock stays.** Real time and real distance are the game (D1, the first statement). Compressing the clock is the last resort, a named trade, and never the first answer to a dull stretch.
- **One developer, working through pull requests.** Cost is counted in pull requests and in decisions asked of the owner, and by what a change reaches: rules, the save, the wire, screens, art, or documents only. A subtraction is preferred to an addition (the fifth statement).
- **No agent asks the owner anything,** commits, pushes or opens a pull request. A question for the owner is written down for the owner's backlog.

## 3. Rules of evidence

No reviewer has played the game, and every reviewer is an instance of one model. Agreement between seats is therefore weak evidence, unless they arrive from different facts.

Every claim carries one of four labels:

- **Measured.** A figure from a tool or from arithmetic on the documents, with the command or the sum, so that the owner can run it again.
- **Documented.** What a document says, cited as `path:line`, a section, or a D or ADR number.
- **Recalled.** What another game does, from memory or from a cited source. It is never the only support for a finding.
- **Judged.** The reviewer's own reading. It says what would change it.

A finding that says something is absent has been searched for, and says what was searched. A finding that a design is dull says for whom, on which day, at which visit.

This review has three kinds of evidence the first one lacked, and uses them:

- **The pacing model,** `Tools/OverhaulTuning/`: a deterministic player on three visit patterns, visit by visit, through day 28. It shows whether the tables hang together; it never shows that the game is fun.
- **The screen preview,** `Tools/ScreenPreview/`: the real screens drawn on Linux, at a chosen moment and size, with the run advanced by minutes. They are software previews and not GPU captures, and nothing moves between frames.
- **What has been played:** the owner's playtest of 8 December (`Design/Game/Playtest-8-December.md` 2.17), the first sitting played before D262, and `Design/Playtests/`.

## 4. Phase 0: the ground

Nothing in this phase judges. Its product is the folder `Evidence/`, which every seat reads first.

**Run yourself:**

- The pacing model: the checks for stage A and for stage B, and the visit listings for all three patterns and both orders (`Tools/OverhaulTuning/README.md`). Save the output under `Evidence/Pacing/`. When this prompt was written, `Model.py --stage b --visits` stopped with `KeyError: 'plan'`. If it still does, take stage B from its summary by week, or patch a copy outside the tree and say so in the record. Do not repair the tool in this review.
- The screen preview: build it and render the standard shots outside the tree (`SCREEN_PREVIEW_OUT`). A fresh container needs `pip install pillow fonttools numpy`. The first build takes minutes, and a desktop shot a minute or two. Then render one series the standard shots do not hold: the same two screens, the base and the system map, on a phone and on a desktop, at the first minute and on days 3, 5 and 7, with the driver's `advance:` action. Copy into `Evidence/Shots/` only the pictures a finding cites.

**Give to Sonnet,** in parallel. Use `sonnet-worker` where the answer is a long table written to one named file under `Evidence/`, and `sonnet-scout` where the answer is short. Each brief names the files, the columns and the shape of the answer, and tells the worker to write that one file and touch nothing else.

- **The decision ledger,** `Evidence/DecisionLedger.md`, by two workers, one from D1 to D130 and one from D131 to the last. One row for each decision in `Design/DecisionLog.md`: its number, its date, an area from a list you fix, its gist in at most twenty words, its state (stands; amended by; superseded by; provisional until which test; the leader's reading), where its prose lives, and the ADRs it names. Also every number missing from the sequence.
- **The open inventory,** `Evidence/OpenInventory.md`: every statement the documents mark as open, proposed and not decided, provisional, thin, still to cover, parked, on hold, deferred or to be tuned, across `Plan.md`, `GameDesign.md`, every page under `Game/` (the overhaul's, `Station.md`, `Sound.md`, `Words.md`, `Story.md` and the rest), `Archive/Tutorial.md`, `MvpPlan.md` and `UIDesignSystem.md`. For each: `path:line`, the question in at most twenty-five words, and what it waits for.
- **The first review's closure,** `Evidence/PriorReviewClosure.md`: for each of F-01 to F-29 in the consolidated review, each of the executive summary's five risks and five recommendations, and each item of the owner's backlog, the decisions that answer it and its state: closed, partly, open, overtaken by the overhaul, or set aside.
- **The documents' measures,** `Evidence/DocumentMeasures.md`, each from a script that the file reproduces:
  - for each file under `Design/`: bytes, lines, an estimate of tokens, and the longest line;
  - the length of the decision log's rows: the median, the longest, and how it has grown by date;
  - references that do not resolve: D numbers cited and not in the log, paths that do not exist, section numbers that do not exist;
  - status paragraphs whose range of decisions disagrees with the log's last row;
  - present-tense text about things a later decision retired;
  - gaps in the ADR numbering;
  - decisions logged per day, and bytes added to `Design/` per day, from `git log`, saying how far back the clone's history reaches;
  - for the last twenty commits that record a D number, how many files under `Design/` each touched;
  - any commit that renumbered a decision or an ADR after two branches took the same number.

Check each table before a seat sees it: fifteen rows of the ledger against the log, five rows of each of the others against their sources. A table that fails goes back once; after a second failure, make it yourself.

**Before the seats start.** If a point of the brief or of the steer is still unclear once the ground is in, ask the owner, once and in one message. Do not start seats on a guess about what the owner meant.

## 5. Phase 1: the seats

Eight fresh agents on your own model, started in one message, none able to see another's work. They are not forks: a fork carries your reading of the design into every seat.

**Each seat's brief is:** sections 1 to 3 of this prompt, word for word; the seat's own paragraph below; the common notes; and the return shape. Do not add your own view of what a seat will find, or the notes of section 9.

**Common notes.**

- Read `Evidence/` first. Take decisions from the ledger and not from the log's table, and open a row of the log only to quote it.
- `Design/Plan.md` is the one live plan of work (D276): what is done, what is next, and what waits for which decision. Read it first.
- `Design/GameDesign.md` is about 18,000 tokens. Read it, and the pages under `Design/Game/`, by section. `Design/Game/System-Map.md` 2.19 alone is about 900 lines and is for the look's seat.
- `Design/Archive/Interface.md` describes the Ruler's Desk, whose screens were retired by SA.9 (D117). What the overhaul kept of it is in `Design/UIDesignSystem.md`; say when a point rests on a retired screen.
- The mockups under `Design/Mockups/` and the shots are pictures: open them.
- Write one file, `SeatReviews/Seat<N>-<Name>.md`, of at most 4,000 words; Seat 4's sketches go beside it. Touch nothing else in the tree. A scratch copy of a tool may be changed outside the tree, and the change is stated.

**Return shape,** the same for every seat:

1. What was read and run, and what was not.
2. The premises of section 1 that this seat can test, each with a verdict and its evidence.
3. Findings, at most ten, ranked. For each: its kind, when it bites, which of the five questions it bears on, and its evidence by label.
4. Solutions for at least the five highest. For each, two or three options, of which one is the smallest change that would help and one is to do nothing. Then the recommendation, with:
   - how it plays, as a worked example with clock times, the way `GameDesign.md` writes "How it plays";
   - the five statements, checked one by one, and any trade named;
   - the cost in pull requests and in owner's decisions, and what it reaches;
   - the cheapest test, and the figure that would show it worked.
5. At least three things that should not change, and why.
6. Scores from 1 to 5 on the scale of the 4 December scorecard, where 5 needs evidence from play, for those of these ten dimensions the seat studied: completeness of the first four weeks; completeness after day 28; the core loop; the player's agency; onboarding; long-term progression; respect for the player's time; the pull to return; visual interest; and the documents' sustainability.
7. Questions that only the owner can answer.

**Seat 1. The coverage map (completeness).** Draw the grid of section 1: the arc down, the player's verbs across. Mark each cell: decided and built, decided, provisional, listed open, absent, or outdated. Find where the overhaul's detailed first four weeks meet the older text of the long game (`GameDesign.md` sections 5 to 7) and whether the two still agree: doctrine against governors' requests, regions, sieges, the seat. Say what the design holds for day 29 and after, and whether a stage after B is defined at all. Of the listed open questions (`GameDesign.md` section 11, and section 4 of `Game/Stage-A.md`, `Game/Stage-B.md` and `Game/Outpost-Modules.md`), say which now block progress and propose an answer to each of those. Start with `GameDesign.md` sections 1 to 11, `Game/Stage-A.md` 1 to 2.11, 2.14, 2.16 and 4, `Game/Stage-B.md` 2.12 and 4, `Game/Outpost-Modules.md` 4, and `MvpPlan.md` "Paused", 1, 2 and 15.

**Seat 2. The visit (pacing and return).** Take the model's listings and class every visit of every pattern from day 1 to day 28: empty; offers only; upkeep of the queue; a choice with a live alternative; an outcome read; a threat answered. At the end of each visit, list what the player is waiting for and when it lands. Find the longest run of visits not worth making, and the days on which a new verb or a new kind of news first arrives. Judge whether D158's count of empty visits measures the right thing, and propose the measure that would. Class every existing return mechanism as pull or pressure, among them stores that lose output at their limit, offers, requests, and reports that fade by lateness. Say what, if anything, tells a player outside the game that news has landed. Start with `GameDesign.md` 2, 7.7, 8 and 9, `Game/Stage-A.md` 2.3, 2.5, 2.8 to 2.11, 2.14, 2.16 and 4, `Game/Stage-B.md` 2.12 and 4, `Game/Playtest-8-December.md` 2.17, `Game/Outpost-Modules.md` 3.1 and 4, `MvpPlan.md` 15, and `Tools/OverhaulTuning/`.

**Seat 3. The player's hand (interaction).** List every verb the player has, by the day it arrives: who starts it, the player or a card; whether it has a live alternative; whether it is done on the world or on a sheet; and how many taps it takes. Say what a player can do in a visit where nothing is due. Check whether the first review's "the game is an inbox" (F-01) is closed in the outpost-first game, and whether operations (`GameDesign.md` 5.2) exist in it. Propose interaction that deepens a visit without paying for presence. Start with `GameDesign.md` 4 to 6, `Game/Stage-A.md` 2.3, 2.4, 2.10 and 2.11, `Game/Stage-B.md` 2.12, `Game/System-Map-Look.md` 2.13, `Game/Outpost-Modules.md` 3, `UIDesignSystem.md` 8, and ADR-012, 029, 031, 032, 034, 037, 055 to 063, 068, 069 and 071.

**Seat 4. The picture (look).** Work from the shots and the mockups, at the three timescales and against the three tests of section 1. List what the rules hold that the screen does not yet draw: things in flight, news in transit, the age of what is seen, work under way, what happened while the player was away. Weigh the motion rules of `UIDesignSystem.md` (principles 2 and 5, and section 3): what they buy, what they cost, and what can be done inside them before anything is traded against them. Name the moments worth staging. A proposal about the look carries a picture where it can: a marked crop of a shot, or a rough SVG labelled as a sketch. Start with `UIDesignSystem.md`, `Archive/UIImprovementReview.md`, `Game/Stage-A.md` 2.4, `Game/System-Map-Look.md` 2.13, 2.15 and 2.18, `Game/Playtest-8-December.md` 2.17, `Game/System-Map.md` 2.19, `Design/Mockups/`, and ADR-040, 041, 043, 045 and 047 to 052.

**Seat 5. The long game (growth, economy and aims).** Judge the design from day 29 to the end of the first year. What does a player want in month 2? When does the last new verb arrive? What drains what has been gathered? What follows the end of research (D109)? When does light delay first decide anything in play? What does a lone human do in a universe of AI empires that are still open (7.5), under ages and honours that are still a frame (7.6)? Say what must be designed before the game can be played past day 28, and in what order. Start with `GameDesign.md` 1 to 3, 5 to 9 and 11, `Game/Stage-A.md` 2.3, 2.16 and 4, `Game/Stage-B.md` 2.12 and 4, `Game/Outpost-Modules.md` 3 and 4, and the closure table's rows for F-15, F-16, F-23 and F-28.

**Seat 6. The player, on paper.** Play three people through the documents, the model's listings and the shots, visit by visit: a newcomer through the first sitting and days 1 to 3, on the hints alone; a player of four visits a day through weeks 2 and 3; and a player who comes back on day 20 after five days away. For each visit: what the screen shows, what there is to do, and whether they would come back and for what. Mark the visit at which each would stop playing, and what would have kept them. This seat locates moments; its solutions may be small. Start with `Game/Stage-A.md` 2.5 and 2.8 to 2.11, `Game/Stage-B.md` 2.12, `Game/Playtest-8-December.md` 2.17, ADR-033, 035, 042 and 070, `Archive/Tutorial.md` 1 to 3, and `GameDesign.md` 2 and 7.7.

**Seat 7. Other slow games.** Survey how shipped games that are played in a few short visits a day hold a player's interest and their eye: slow real-time strategy with travel times, the map-and-planet 4X and the mobile base builder that D79 names as references, and games built round waiting. Choose the set yourself, and search the web if the session allows. For each mechanism: what it buys, what it costs, whether it is pull or pressure, whether it works for a lone player or needs humans, and how it stands against the five statements. Return the five patterns most worth a test here, and the five common ones that the statements rule out, with the reason. Everything here is Recalled unless a source is cited. Start with `GameDesign.md` 1, 2 and 7, and `Game/Stage-A.md` 2.1.

**Seat 8. The documents (sustainability).** Judge the documentation as a system, against the last definition of section 1. Trace five decisions from end to end, among them one that was amended, one that set a gate and one from the last three days: how many places state each, whether those places agree, and what a reader must load to find the current rule. Then answer five plain questions cold, such as what G1B's pass conditions are and what motion a resting screen may show, and record the route taken, the tokens read and where the answer was ambiguous. Judge:

- which document wins when two disagree;
- whether the three states (decided, open, set aside) are kept apart everywhere;
- whether decision, specification, plan and history are kept apart;
- the decision log as a table whose rows have become paragraphs;
- what the corpus costs a session that must read it, and what happens when two branches each take the next number;
- the weight that reviews themselves add.

Compare two or three target structures. One of them keeps today's files and prunes them. For the one recommended, give the migration in steps of one pull request each, what a checker in the manner of `Build/CheckFormat.py` would enforce, and what stays untouched: the three states, a decision's number, and that the owner decides. Say what must be done before the next stage begins, and what can wait. Start with the head and the "How to read" of every document, `AGENTS.md` to its section 1 and its section 6, `CLAUDE.md`, and `Evidence/DocumentMeasures.md`.

A seat that fails twice is yours to do, or is recorded as not run.

## 6. Phase 2: the challenge

**The premises.** Rule on each of section 1's five from the seats' verdicts: supported, partly, not supported, or cannot be told without play.

**The list.** Merge the seats' files into one numbered list: findings `F2-01` onward and proposals `P-01` onward, each with the seats that raised it. Then run three challenges in parallel. Each challenger's brief is sections 1 to 3, the list, and its own paragraph below.

- **The fact check,** by Sonnet scouts, about fifteen items each. For every item: do its citations exist, and do they say what is claimed? Does the ledger hold a decision that already answers it, or that set the proposal aside? Is a claim of absence true, searched by the topic's own words across `Design/`? Each item comes back as holds, holds in part or refuted, with `path:line`.
- **The advocate for the statements,** a fresh agent on your model. It attacks every proposal. Which statement does it trade against? Does it make presence pay? Does it bring a rule that fails the fifth statement's three tests? Does it reopen a decision? Is it something already set aside under another name? Each comes back as clean, a named trade, or breaks.
- **The producer,** a fresh agent on your model. It costs every proposal against the tree as it stands (`Plan.md`, the one live plan (D276), and `MvpPlan.md` sections 2 and 15) and says what each reaches. The save, the deterministic core and the wire are the leader's own ground in `CLAUDE.md`, and D142 fixes A's save format from the build G0 is played on. It gives each proposal its smallest useful form, its cheapest test, and its place before or after G0 and G1B.

**Figures.** A proposal that changes a number is played through a copy of the pacing model outside the tree before it is recommended. Report it against the unchanged run.

**Motions.** Where seats or challengers disagree and the answer changes a recommendation, write a motion: at most five. Give each side the other's case and take one reply of at most 400 words, by continuing the seat where the session allows it and from a fresh agent with the seat's file where it does not. Then rule, and record both cases.

A finding the fact check refuted is dropped, and the record says so. A proposal the advocate found to break a statement stays only as a named trade, with what it buys.

## 7. Phase 3: the record

You write the record yourself. Write as `GameDesign.md` is written: plain statements, every figure with its source, and every proposal marked "Proposed, not decided". Length is a cost, because the owner reads all of it: the first review's record runs to about 800 KB, and this one keeps to the limits below.

| File | What it holds | At most |
|---|---|---|
| `ExecutiveSummary.md` | The status line, how the review was made and its limits, a verdict in a paragraph on each of the five questions, the premises as ruled, the scorecard, the five gaps that matter most, the five proposals worth most, and what to do in order | 1,500 words |
| `ConsolidatedReview.md` | The review's record (commit, what was read, what was run, what was unavailable), the findings, the coverage map, the visits by class and week, the look at its three timescales with the shots cited, the motions, and what should not change | 10,000 words |
| `ProposedDesignChanges.md` | A card for each proposal in the shape of section 5's fourth item, then the text it would add, in the three states, naming the document and section it belongs to | 8,000 words |
| `DocumentationReview.md` | The documents' findings, the structures compared, the one recommended, its migration in steps, the checker's rules, and the rules of upkeep | 5,000 words |
| `OwnerDecisionBacklog.md` | The questions `Q-01` onward, in the order the answers depend on each other: the options, the recommendation and its reason, what waits for it, and by when | 3,000 words |
| `SeatReviews/`, `Challenge/`, `Evidence/` | The seats' files, the three challenges and the motions, and Phase 0's tables, listings and cited shots | as written |

**The scorecard** scores the ten dimensions of section 5's return shape, on the first review's scale. Where the first review scored a dimension, put its score beside yours and say what moved it. Its other dimensions are marked as not scored again.

**The order of work** in the executive summary separates what costs documents only, what can go in before G0 and G1B without touching the save or the first week's rules, and what waits.

## 8. Finishing

- Check that every relative link and every `path:line` in the five top files resolves, by script.
- Markdown is LF. Run `python3 Build/CheckFormat.py`; a change to documents alone reaches no other checker and no suite.
- Commit the review's folder on the session's branch and push it. Open no pull request unless the owner asks.
- Report to the owner in at most twenty-five lines: the five verdicts, the premises as ruled, the five gaps, the five proposals, the decisions wanted now, and the path of the executive summary. Say who verified what: which tables Sonnet made and you checked, what you ran yourself, and what nobody could check without the device or a player.

## 9. Notes from the survey behind this prompt

For the leader alone. These are first signs seen on 14 December 2026, with main at `f2fd6d3`. Each is to be checked, and none is to be handed to a seat as a finding.

- **Pacing.** On the model's normal pattern and balanced order for stage A, days 1 to 14 hold 54 visits. Five are empty, and in 19 more the only decisions are offers taken or declined (a derelict, a survey find, a body worth claiming, a trader's offer). That is about four visits in ten, and D158 counts only the five.
- **The look.** `UIDesignSystem.md` rules out decoration by decision: "Ambient motion never stands for activity", "Nothing loops for decoration", and nothing animates while the screen is at rest.
- **The documents.** The log holds 262 decisions made in ten days, and its latest rows are paragraphs in a table cell. `GameDesign.md` and `Overhaul.md` are each larger than one read of a file. `Overhaul.md` says the log carries D78 to D184, `GameDesign.md` says D78 to D205, and the log ends at D262. `Interface.md` is still introduced as the screens as built, though they are retired. There is no ADR-027.
