# The seats' brief

This is the brief every seat of the design review of 14 December 2026 was given, before its own paragraph. Sections 1 to 3, the common notes and the return shape are word for word from the review's prompt, `.claude/commands/design-review.md`. "Where things are" was added by the leader and says only where to find the evidence. Reviewed: the tree at `fc2d9ac`, which is main at `f2fd6d3` plus the prompt.

You are one seat of this review, working alone: you cannot see another seat's work, and the leader has told you nothing about what you are expected to find. Where the text below says "you" to the leader ("hold every seat to these"), read it as the standard you are held to.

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
- **Worth looking at** is read at the three timescales of `Design/UIImprovementReview.md`: the glance, the session, the campaign. Three tests. Does the screen differ between one visit and the next? Could a picture from day 3 and one from day 20 be told apart at a glance? Is what is happening in the world visible as happening? The owner's line for the look is: "Less dashboard. More command centre. The universe is the interface."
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
- **What has been played:** the owner's playtest of 8 December (`Design/Overhaul.md` 2.17), the first sitting played before D262, and `Design/Playtests/`.

## Where things are

- **The repository** is at `/home/user/VectorZero`. The review's folder is `Design/Reviews/2026-12-14/`.
- **`Evidence/`** in that folder, made in Phase 0 and spot-checked by the leader:
  - `DecisionLedger-D001-D130.md` and `DecisionLedger-D131-D262.md`: one row for each decision in the log.
  - `OpenInventory-1.md` (GameDesign, Interface, Tutorial, UIDesignSystem) and `OpenInventory-2.md` (Overhaul, MvpPlan): everything the documents mark as not settled.
  - `PriorReviewClosure.md`: what became of the 4 December review's findings.
  - `DocumentMeasures.md`: the documents measured by script.
  - `Pacing/`: the pacing model's output for stages A and B, with a `README.md` giving each command.
  - `Shots/Index.md`: the list of screen pictures and what each shows.
- **The screen pictures** are outside the tree, in `/tmp/claude-0/s/316927279272/scratchpad/shots/shots/` (the standard shots) and `/tmp/claude-0/s/316927279272/scratchpad/series/` (one run looked at on days 1, 2, 3, 5 and 7). Each `<name>.png` has a `<name>.json.txt` beside it: every text drawn on that screen, one per line. Read the text file first; open the picture when the look matters. Cite a picture by its name, and the leader copies the cited ones into `Evidence/Shots/`.
- **More pictures.** The driver is built at `/tmp/claude-0/s/316927279272/scratchpad/shots/Driver`. `Tools/ScreenPreview/README.md` gives its scenarios, sizes and actions, and `Shots/Index.md` shows working examples. Write your dumps and pictures under `/tmp/claude-0/s/316927279272/scratchpad/seat<N>/`, never in the tree. A phone picture takes about 40 seconds to render and a desktop one a few minutes.
- **A decision's own words.** The log's rows are very long lines. They are laid out for reading in `/tmp/claude-0/s/316927279272/scratchpad/ledger/rows-D001-D130.txt` and `rows-D131-D262.txt`, each headed with its line in `Design/GameDesign.md`.
- **The first review** is in `Design/Reviews/2026-12-04/`.
- Markdown is written with LF line endings. Do not commit or push.

## The common notes and the return shape

**Common notes.**

- Read `Evidence/` first. Take decisions from the ledger and not from the log's table, and open a row of the log only to quote it.
- `Design/GameDesign.md` and `Design/Overhaul.md` are about 53,000 tokens each. Read them by section. `Design/Overhaul.md` 2.19 alone is about 900 lines and is for the look's seat.
- `Design/Interface.md` describes the Ruler's Desk, whose screens were retired by SA.9 (D117). Read it for what the overhaul kept, and say when a point rests on a retired screen.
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
