# Seat 8: the documents

Reviewed: the tree at `fc2d9ac`, with `Evidence/` as of `2a2add3`. Labels: **M** measured, **D** documented, **R** recalled, **J** judged. Tokens are bytes / 4.

## 1. What was read and run, and what was not

**Read.** `Brief.md` and my paragraph; `CLAUDE.md`; `AGENTS.md` head, section 1 and section 6; `Evidence/DocumentMeasures.md`, measures 1 to 11; both ledgers with their notes; `OpenInventory-1.md`, and `OpenInventory-2.md` from line 170; `PriorReviewClosure.md`; the head of each of the seven documents in `Design/`; `GameDesign.md` 1, 2 and 6.1, and parts of 11 and 13; `Overhaul.md` 2.4, 2.5, 2.13, 4, and parts of 2.12 and 2.15; `MvpPlan.md` head, the gates of 2, and 15; `UIDesignSystem.md` 1, 3, 6.2, 7, 8 and 11; about 40 rows of the log; passages of ADR-033, 038, 041, 042, 043 and 045 found by search.

**Run.** `grep`, named where used; section sizes by script; and one new script outside the tree, `/tmp/claude-0/s/316927279272/scratchpad/seat8/amend.py`. It reads only. It pairs every "Amended by", "Amends", "Supersedes" and "Replaces" in the log's rows and in the blocks under each "**Decided (...)**", and counts which side carries the mark; its expressions are loose, so its counts are good to about two. Three of the measures' figures were counted again and agree: 262 rows, 126 and 69 statements, 88,748 bytes of log.

**Not.** `measures.py` was not run again. `Overhaul.md` 2.17 to 2.19 and 3.1, `Interface.md` and `Tutorial.md` below their heads, and ADR-057 were not read through. No code was read beyond counting citations. No pictures and no pacing output: they are not this seat's subject. No tokenizer was run. The harness counted `DocumentMeasures.md` at 54,550 tokens where bytes / 4 gives 28,760, so every token figure here is a floor.

## 2. The premises

**Premise 5, the documents will not carry the rollout as they are kept today: supported, with a qualification.**

- **As a record they hold.** M: 262 numbers with no gap and none repeated; no D number cited that is not a row; every ADR file cited (measures 2 and 4). M: in 13 merges both parents added rows, and no number was given twice (measure 10).
- **As the place to find the current rule they have stopped holding.** M: since D205 no decision has a "**Decided (...)**" statement, 58 of 58 (measure 3), and the median row grew from 108 characters on 3 December to 2,095 on 12 December (measure 2). M: five plain questions cost 2,400 to 12,400 tokens each with search, 12,568 to 169,749 by whole files, and met twelve ambiguities (finding 6). M: a reader who opens only the row, or only the statement, of an amended decision misses 29 of 62 amendments (finding 2).
- J: the cause is structure and not care. The design is kept twice, by topic in the bodies and by date in the log, and the instructions an agent loads feed only the log (D: `AGENTS.md:276`, `CLAUDE.md:9`). A fresh agent answering the five questions from one place each, on today's tree, would change this verdict.

**Premise 4, incomplete in ways that matter now: supported for the kind "outdated" only.** M: of 270 statements the two inventories found marked as not settled (113 and 157 rows), 54 read "stale?" and 35 are answered in place. D: the gates played next are absent from the plan's section on gates (finding 4). Premises 1 to 3 are not tested here.

## 3. Findings

**Five decisions, end to end** (M: by search for the number and for the rule's words).

| Decision | Stated at | Do the places agree? | To hold the current rule, load |
|---|---|---|---|
| D10, the visit; the control, never amended | `GameDesign.md:59`, `:841`, `:957`; `Overhaul.md:43` | Yes | one paragraph |
| D141, gate G1B | `GameDesign.md:1088`; `Overhaul.md:409`, `:2479`; `MvpPlan.md:201` | No. "By day 28" (D212) is in two of the four. `Overhaul.md:409` checks empty visits against "SA.10's logs", `MvpPlan.md:201` against "SB.12's". Neither row D141 nor its statement names D158, D212 or D237 | `MvpPlan.md:201` and rows D159, D237, D258 |
| D142, B's save; amended | `GameDesign.md:1089`; `Overhaul.md:418` to `:420`; `MvpPlan.md:43`, `:181`, `:193` | No. The row says "the next universe format number after 13". `Overhaul.md:418` still says 13, and `:420` "loads 12 and 13". `MvpPlan.md:181` has "formats 11 and 14 are refused", put right by a note twelve lines below | `MvpPlan.md:43`, or ADR-054, which was not opened |
| D148, the supply rule; amended | `GameDesign.md:1095`; `Overhaul.md:481`; `MvpPlan.md:47`; ADR-057 | In part. The row carries no mark. The statement names D216 and D217. The days kept, the full load, where the rule is set and its lift are in rows D240, D241, D259 and D260, in `MvpPlan.md:47` and in the ADR, and the statement has none of them | `Overhaul.md:481`, six rows, ADR-057 |
| D262, the dense first session; 12 December | nine places in five files: `GameDesign.md:1067`, `:1131`, `:1209`; `Overhaul.md:214`, `:2356`; `MvpPlan.md:33`, `:899`; ADR-042; ADR-033 | Yes on D262 itself. The first session as it stands is D184's list in its old order (`Overhaul.md:201` to `:206`) with one note inside it and three under it; D261's Shield step is noted on row D184 and not in 2.5 | `Overhaul.md` 2.5 and rows D184, D261, D262; or ADR-042, lines 50 to 54 |

**Five questions, cold,** going down from `AGENTS.md` as a fresh agent would.

| Question | Route | Tokens, with search / by whole files | Where it was ambiguous |
|---|---|---|---|
| 1. G1B's pass conditions | `AGENTS.md` head; `MvpPlan.md` head, which sends gates to section 15; section 15, which holds G1 and the superseded G2 only; search; `MvpPlan.md:201`; `Overhaul.md:409`, `:565`; six rows | 12,400 / 142,048 | Four: section 15 lacks G0 and G1B; day 28; which logs; who plays, D159's players or D237's combined test |
| 2. What motion a resting screen may show | `UIDesignSystem.md` 1 to 80; search for "awake"; ADR-043:88 to 96; ADR-041:166; `Overhaul.md:948` | 2,400 / 12,568 | Three: `UIDesignSystem.md:79` redraws for motion "only while it is awake", and ADR-043:94 draws the resting map "once a minute, or when something moves half a pixel"; "awake" (60 s after any input) is defined only in the two ADRs; ADR-045:138 calls four frames a second "resting" |
| 3. What an empty visit is, and its ceiling | `GameDesign.md` head and 2, of whose 71 lines 31 concern the drill and the held tutorial; search; `Overhaul.md:565`; `MvpPlan.md:201`; ADR-038:108 to 110 | 4,400 / 146,971 | Two: the definition, "the seat sent no decision", is in ADR-038 only; 2.3 holds D24 alone and names neither D120 nor D158 |
| 4. What home's supply rule sends, and how it is lifted | `GameDesign.md` 6.1; search; `Overhaul.md:481`; nine rows | 3,700 / 169,749 | One: `GameDesign.md:586` and `:931` still list "how convoys are set up" as open |
| 5. What a tap on a body on the map does | `Overhaul.md` 2.4, 2.13, 2.15; 2.19 by search; eight rows | 3,600 / 105,823 | Two: `Overhaul.md:701` still says far places are "not acted on", which D224 changed on the row only; the phone's sheet (D229) is in the log and ADR-050 only |

**The findings, ranked.** Each gives its kind, when it bites and the question it bears on.

1. **Since D205 the row is the statement, and the bodies no longer hold the design.** Unlisted; now; question 5. M: 58 of 58 decisions from D205 are in the log only; 29 rows exceed 600 characters; D262 is 2,522. D: `AGENTS.md:276` sends a decision about the game to "the decision log", and names no body. M: at the mean row of D240 to D262, 706 characters, the log passes one 25,000-token read in 16 more rows, and 250 more rows add 35,000 to 44,000 tokens.
2. **An amended decision cannot be read in one place.** Outdated; now; questions 1 and 5. M (ledger): 65 rows amended, 10 superseded, 11 provisional, 3 uncertain, 173 standing. M (`amend.py`): of 62 amendments whose older decision has a statement, 10 are marked at both the row and the statement, 23 at the row only, 23 at the statement only, 6 at neither. Inside the log, 14 of 39 "Amends Dx" have no mark on row Dx: D144, D150, D183, D199 and D215 among them.
3. **No rule says which document wins.** Unlisted; now; questions 1 and 5. D: `AGENTS.md:13` to `:19` orders the engineering sources and calls one design document "the design authority". Searched for "authorit", "wins", "precedence" and "is right": only mockups are ranked (`Overhaul.md:17`). D, ten disagreements: the three of the first table; question 2's; `GameDesign.md:13` ("describes the screens as built") against `Interface.md:13` (retired); `UIDesignSystem.md:5` to `:10`, which names `Interface.md` "the authority" for the Briefing and Regions, both retired the day before; `Overhaul.md:13` ("removal after G0") against `MvpPlan.md:76` (D238, before); `GameDesign.md:100` and `:118` ("the drill stays as it is") against `MvpPlan.md:35` (gone); `Overhaul.md:3` (D78 to D184) against `GameDesign.md:13` (to D205) and a log that ends at D262; and question 5's. J: in practice the newest row wins and the body is the stalest source, the reverse of the stated order.
4. **The gates about to be played are not stated in one place.** Outdated; now, before G0 and G1B; questions 1 and 5. D: `MvpPlan.md:91` promises pass and change of course "written down before it is played (section 15)"; section 15's table has G1 and G2. D: the body of `GameDesign.md` never names G0 or G1B (`OpenInventory-1.md:199`). M: G1B is assembled from six rows.
5. **The three states have become at least six, and a third of the open marks are not open.** Outdated; now; questions 1 and 5. M: 54 stale and 35 answered of 270. D: D40 and D55 are provisional until a playtest that D183 removed (ledger notes). D: D247, D255 and D256 are a "leader's reading", though "Decided" means "the owner has decided it" (`GameDesign.md:7`). "On hold", "parked" and "provisional" stand beside the three.
6. **The reading cost is neither bounded nor known.** Unlisted; now; question 5. M: the second table. M: this session's file reader returns at most 25,000 tokens a call (its own notice), and four of the seven documents exceed that (52,959, 52,864, 36,225 and 25,841). M: 55,020 of their 193,636 tokens, 28%, are `Interface.md`, `Tutorial.md` and `MvpPlan.md` 4 to 12: retired, held, done or superseded. M: `AGENTS.md` and `CLAUDE.md` never name `Overhaul.md` or `UIDesignSystem.md` (grep: no line).
7. **Decision, specification, plan and history share every container.** Unlisted; next; question 5. D: `MvpPlan.md:7` to `:89` is headed "Paused, 7 December" and is a diary to 12 December. D: the plan records owner's rulings by date (`:489`, `:521`, `:745`, `:807`), and D238 "Replaces" one that never had a number. M: `Overhaul.md` 2.19 is 17,756 tokens of build specification that keeps 90 lines of answered questions and a draft of ADR-049. D: what an empty visit is (ADR-038:110) and how long a screen stays awake (ADR-043:93) are stated only in an ADR, and the first session's steps stand as one list only in ADR-042.
8. **Parallel sessions collide in the log by construction.** Unlisted; next; question 5. M: 13 merges had rows added on both sides, and eight merge messages list a conflict in `GameDesign.md`, a floor. M: one ADR number was taken twice and renamed across four files (`52ced38`). M: 1,485 lines of `.cpp`, `.h` and `.py` cite a D number; a renumbering that misses one leaves a citation that resolves to the wrong decision, which no checker can see. M: 32 rows were rewritten after they were logged (measure 8).
9. **The words drift.** Outdated; next; questions 1 and 3. M: D208 renamed the rail the Operations panel; none of the 54 later rows and no line of ADR-055 to 071 says "Operations", and 5 rows and 20 ADR lines say "rail". M: the glossary holds none of 22 overhaul terms searched, and still defines "Desk".
10. **Reviews add weight with no rule for keeping them.** Unlisted; later; question 5. M: the first review is 198,586 tokens, 32% of `Design/`'s Markdown; its `AgentReviews/`, 128,306 tokens, is cited by nothing outside the review. M: this review had to build a ledger of 15,142 tokens before it could read the log. That ledger is the index the corpus lacks, and it is stale at the next decision.

## 4. Solutions

**Options for findings 1 to 6.**

| Finding | Do nothing | Smallest change that helps | Recommended |
|---|---|---|---|
| 1 | The next stage's session lands as rows | One sentence in `AGENTS.md` section 6: a row is one sentence, and the statement goes in the body | Topic pages and a thin log |
| 2 | 29 of 62 stay half-marked | Add the 14 missing marks, and check the mirror | A State column, and pages that state the rule as it stands |
| 3 | The newest row wins, unwritten | Three lines of order in `GameDesign.md`'s head, and the ten stale sides fixed | `Design/README.md` |
| 4 | G0 and G1B are judged from an assembled rule | Put G0 and G1B in section 15, whole, with pointers from 2.1 and 2.2 | A Gates page |
| 5 | Dead waits accumulate | Name the extra states in "How to read"; give D40 and D55 a live test | The State column, checked |
| 6 | Cost grows with every decision | Archive two documents; name the others in `AGENTS.md` | Pages of at most 6,000 tokens |

**Three structures.**

- **A. Keep the files and prune.** Archive `Interface.md` and `Tutorial.md`; cut the finished stages and the diary from `MvpPlan.md`; rewrite each amended statement in place; write statements for D205 to D262 into `Overhaul.md`; add the checker. Five pull requests. J: the live documents fall from about 194,000 tokens to about 140,000. It leaves a topic split between a base document, an overhaul document and the log, two files over one read, every session appending to the largest file, and nowhere for the next stage but "2.20".
- **B. One file for each decision,** as ADRs are kept, with the log generated. Collisions in text end, and rows stop being paragraphs. But the rule on a topic becomes many files, seven for the supply rule, and the ADR folder shows where that leads: M, 35 of 70 amended in place and 193,172 tokens. It needs a generator and 262 new files. Not recommended.
- **C. Topic pages hold the rule as it stands; the log is a thin index. Recommended.** R: Rust keeps its numbered RFCs apart from its Reference, and a PEP's header carries its status and what supersedes it. Structure A is C's first two steps, so nothing is lost if the owner stops there.

**Structure C.**

- `Design/README.md`, at most 1,500 tokens: the map of pages, the order of authority, how a decision is recorded.
- `Design/DecisionLog.md`: `| D | Date | Decision | State | Home |`. The decision is one sentence of at most 300 characters. State is one of: stands; amended by Dn; superseded by Dn; provisional until a named live test; reading, until the owner confirms. Home is the page and heading that hold the statement.
- `Design/Game/<Topic>.md`, each at most 6,000 tokens: Decided, Open and Set aside in today's form, each statement giving the rule as it stands with every number behind it, as "**Decided (D148, D216, D217, D260).**". Earlier wording stays in git.
- `Design/Plan.md`: the live stage, its tasks and their state. `Design/ADR/` as today. `UIDesignSystem.md` as today: it is already such a page. `Design/Archive/`: what is retired, never cited for a rule.
- **Order, for what the game is:** the newest row, then its Home page, then an ADR. A row and its page that disagree are a defect.
- **The number** is taken last, after merging main, by the leader.

**What `Build/CheckDesign.py` enforces,** on the Linux job beside `CheckFormat.py`, which a documents-only change already runs:

1. The log's numbers are unique, unbroken and in date order; a row is within its length; its State is from the list; its Home resolves.
2. Mirrors: "amends Dx" on row n if and only if row x's State names Dn.
3. Coverage: every row not superseded is named in a "**Decided (...)**" at its Home; no statement cites a superseded number alone.
4. References: every D, ADR, section and path cited resolves. Today that fails on ADR-027, one section and 41 path citations (measure 4).
5. Size: a page, and the README, within their limits.
6. Retired words appear only under `Archive/`, in the log, or on a line that says so; `RETIRED` and `GONE` in `measures.py` are the start.
7. Every Open or provisional item names a live gate, task or the owner; a wait on stage 7, S5.5 or G1's play half fails.
8. No head gives a range of D numbers.

**Migration, one pull request each.**

1. `README.md`, the order, and the write path in `AGENTS.md` section 6 and `CLAUDE.md`; the ten stale sides of finding 3 corrected. Documents only.
2. `CheckDesign.py` with rules 2, 4 and 8 and rule 1 without the length; the 14 marks and the 41 paths fixed in the same change.
3. The log moves to `DecisionLog.md`, its rows' words unchanged, with State and Home filled from this review's ledger and checked by the leader; new rows are one sentence. Optionally `merge=union` on that file, so that two appended rows merge and the checker, not a hand, catches a number taken twice.
4. `Game/Gates.md`: G0, G1B, who plays, what is logged, the debrief. `Plan.md` replaces the diary.
5. `Game/Governors-And-Colonies.md` and `Game/Economy-And-Supply.md`, from `Overhaul.md` 2.3 and 2.12 and the rows D212 to D217, D240 to D248 and D255 to D260; those rows cut to a sentence; rules 3, 5 and the length switched on.
6. Onward, a page when its topic is next touched: the first session and hints; the map; the outpost and Operations. `GameDesign.md` 3 to 7 stay where they are until touched.

**Before the next stage begins:** steps 1 to 3 before another decision is logged, step 4 before G0 and G1B are judged, and step 5 before the stage after B is designed, since the last design session logged 105 decisions in a day. **What can wait:** step 6, the archive, the glossary, and a rule for keeping reviews (the summary and the closure table stay; the seats go to git, as the mockups did at `78e941f`).

**Untouched:** the three states and their words; every D and ADR number, with D1 to D262's rows as written; that the owner decides, the leader records, and a reading is marked as one; Set aside with its reason; "How it plays"; an ADR's measured figures.

**How it works: a decision recorded.** The ruling is invented for the example. On a Tuesday at 10:00 the owner rules that home's supply rule may name two colonies. At 10:05 the leader edits "The supply rule" in `Game/Economy-And-Supply.md`: one sentence changes and its bracket gains a number. At 10:10 ADR-057 gains its "Amended" section, with the code. At 14:30 the leader merges main, which has gained two rows from another session, takes the next number, written Dn here, and adds `| Dn | 2026-12-15 | Home's supply rule may send to two colonies. | stands; amends D259 | Economy-And-Supply, The supply rule |`; D259's State becomes "amended by D260, Dn". At 14:32 `python3 Build/CheckDesign.py` passes. Places touched in `Design/`: three, and one State cell.

**How it works: a question answered.** At 09:00 a fresh worker is asked what home's supply rule sends and how it is lifted. It reads `README.md`, 1,500 tokens, then one section of one page, about 700. At 09:02 it has one statement with its numbers and nothing to assemble. Today the same question took 3,700 tokens over two files and nine rows, with search, and the ADR still unopened.

**The five statements.** No rule of the game changes. 1, distance is time: untouched. 2, intent before events: untouched. 3, every fact carries its age and its source: untouched in the game, and applied to the documents, where every statement carries its numbers and a State. 4, the game waits for you: untouched. 5, few rules, each doing several jobs: served, since one statement replaces a statement and its notes. **One trade is named.** The documents have a habit of keeping superseded text in place "as the record" (`Interface.md:13`, `MvpPlan.md:145`, `Overhaul.md:222`). C moves that record to git, the log and `Archive/`. It buys a current rule a machine can check.

**Cost.** Five pull requests before the next stage: four of documents only, and one with a script and one line of the workflow. One owner's decision, the order and the thin log together; the owner reads each new page once and is asked nothing. It reaches documents, `Build/` and CI: no rules, save, wire, screens or art. Step 6 is about six more, each when its topic is touched.

**The cheapest test.** Before anything moves, run step 2's checker on main, reporting only: it should find the 14 marks, 41 paths, one ADR and one section of today. After step 5, give a fresh agent the five questions with two reads each and no search. **Pass:** each answered from the README and one page, in at most 7,500 tokens, with no ambiguity, against 2,400 to 12,400 and twelve today; the checker at zero; and over the next 20 decisions a mean row under 300 characters, against 706.

## 5. What should not change

1. **The three states, and Set aside with its reason.** They let every seat tell what is decided from what is proposed.
2. **A number for every decision, never reused.** M: none dangles, and 1,485 lines of code lead back to a ruling.
3. **That the owner decides and the record says who did.** "The owner gave no reason, so none is written" and "the leader's reading" are honest lines; keep them, as a marked state.
4. **ADRs written in the commit that implements them, with measured figures.**
5. **`UIDesignSystem.md`'s form:** one place for each thing, current, with one Open list, in 4,321 tokens. It is the model for a page.
6. **Mockups are illustrative** (D49, D104), and a superseded picture goes to git with a note.

## 6. Scores

- **The documents' sustainability: 2.** As a record it would score 4. As the place to find the current rule, and for the next 250 decisions, significant work is required. The work is cheap and reaches documents only.
- No other dimension was studied.

## 7. Questions only the owner can answer

1. When a row and a page disagree, which wins? Proposed: the newest row.
2. May an amended statement be rewritten to the rule as it stands, its old wording left to git and the log, against the habit of keeping text "as the record"?
3. Is a leader's reading a fourth state until confirmed? Do D247, D255, D256, D248's moment and D241's five differences stand confirmed?
4. D40 and D55 are provisional until a playtest that D183 removed. What ends that now: G1B, or do they stand?
5. Is the rail called Operations in the documents too (D208), or does "rail" stay their word?
6. Is the number always taken by the leader, last, after merging main?
7. What is kept of a review once it is answered?
8. Does `Overhaul.md` remain a document once the overhaul is the game?
