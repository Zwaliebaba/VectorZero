# Vector:Zero: Design Review of 14 December 2026: The Documents

**Status.** A review. Nothing here is decided; every change is proposed for the owner. No file outside `Design/Reviews/2026-12-14/` was changed.

This file answers the brief's fifth question: will the way the design is written down carry the rollout? The measures are in [Evidence/DocumentMeasures.md](Evidence/DocumentMeasures.md); the seat's full case is in [SeatReviews/Seat8-TheDocuments.md](SeatReviews/Seat8-TheDocuments.md); the fact check is in [Challenge/FactCheck-B.md](Challenge/FactCheck-B.md). Findings carry the numbers of [ConsolidatedReview.md](ConsolidatedReview.md), section 3. Labels: **Measured**, **Documented**, **Judged**, **Recalled**.

## 1. The verdict

As a record the documents hold. As the place to find the rule as it stands today they have stopped holding, and each decision makes that worse. The cause is the structure and not the care taken: the design is kept twice, by topic in the bodies and by date in the log, and since 9 December only the log is fed.

- **Measured, the record:** 262 decisions numbered D1 to D262 with none missing, repeated or out of order. No decision is cited that is not a row. In 13 merges both sides added rows and no number was given twice ([Evidence/DocumentMeasures.md](Evidence/DocumentMeasures.md), measures 2, 4 and 10).
- **Measured, the current rule:** none of the 58 decisions from D205 to D262 has a "**Decided (…)**" statement in any body; of D78 to D204, 126 of 127 have one (measure 3). A reader who goes to the body for the rule finds the game of 8 December.
- **Judged:** the next stage will be designed as stage B was, in sessions that log twenty decisions a day. On today's structure that session's output is twenty more paragraphs at the foot of one table.

The work to put this right is cheap, reaches documents and one script, and changes no rule of the game. The order matters more than the amount: a checker that only reports, then a stated order of authority, then the gates written whole, then pages.

## 2. What was measured

All figures exclude this review's own folder. Tokens are bytes divided by four. That is a floor: the one file this session's reader counted for itself came out at 1.9 times its estimate (54,550 against 28,760; Seat 8, section 1). The fact check ran the measures' script again and did not count with a tokenizer.

| What | Measure |
|---|---|
| Markdown under `Design/` | 111 files, 2.48 MB, about 620,800 tokens |
| The same without the first review | 86 files, about 422,200 tokens |
| The seven documents at the top of `Design/` | about 193,600 tokens; four are longer than one read of 25,000 tokens (`Overhaul.md` 52,959; `GameDesign.md` 52,864; `MvpPlan.md` 36,225; `Interface.md` 25,841) |
| Of those seven, retired, held, done or superseded | 55,020 tokens, 28% (`Interface.md`, `Tutorial.md`, `MvpPlan.md` sections 4 to 12), parts of which still bind (`Interface.md:13`) |
| The decision log | lines 944 to 1209 of `GameDesign.md`; 22,187 tokens; 42% of the file |
| A row's length | median 258 characters over all 262; 108 for the rows of 3 December; daily medians of 378 to 510 for 8 to 11 December; the three rows of 12 December are 657, 2,095 and 2,522 |
| Decisions with no Decided statement in a body | 70 of 262, among them all 58 from D205; of those 58, 37 are named in no body at all |
| ADRs | 70 files, about 193,200 tokens; ADR-027 is reserved for the held tutorial (`MvpPlan.md:884`), cited ten times and unwritten |
| The first review | 25 files, about 198,600 tokens: 32% of `Design/`'s Markdown |
| Lines of code that cite a D number | 1,485 |

## 3. Findings

Each heading gives the fact check's verdict.

### F2-22. Since D205 the log's row is the only Decided statement. *Holds in part.*

**Measured.** None of the 58 has a Decided statement in a body. "In the log only" would overstate it: 21 are named in a body by a heading or a statement (D219 heads section 2.19 of `Overhaul.md`, and D208 to D210 head sections of `UIDesignSystem.md`), and 37 by nothing. Rows have grown to carry what a body used to: 29 rows are longer than 600 characters, and D262 is 2,522. **Documented.** `AGENTS.md:276` sends a decision about the game to "the decision log" and names no body, so every session does what it is told. **Measured.** At the mean of D240 to D262, 706 characters a row, the log grows by about 180 tokens a decision; by the bytes it passes one read in sixteen more rows, and by the reader's own count it has probably passed it already.

Seat 8 put the growth as "from a median of 108 characters to 2,095". The second figure is the middle of three rows on one day. The fair statement is the one in the table: rows have grown about fourfold, and the latest are specifications.

### F2-23. An amended decision cannot be read in one place. *Holds.*

**Measured** ([Evidence/AmendmentMarks.py](Evidence/AmendmentMarks.py); the fact check ran it again and read all 14 pairs by hand). The ledger finds 65 rows amended, 10 superseded, 11 provisional and 173 standing. Of 62 amendments whose older decision has a statement in a body, 10 are marked at both the row and the statement, 23 at the row only, 23 at the statement only, and 6 at neither. Inside the log, 14 of 39 rows that say "Amends Dx" leave no mark on row Dx; D144, D150, D183, D199 and D215 are among the rows so amended. A reader who opens only the row, or only the statement, misses 29 of the 62.

### F2-24. No rule says which document wins. *Holds in part.*

**Documented.** `AGENTS.md:13-19` orders the engineering sources and calls `GameDesign.md` "the design authority". Nothing ranks its log against its body, a body against an ADR, or `Overhaul.md` against `GameDesign.md`. Seat 8 lists ten places where two live documents part; the fact check opened each and found nine disagreements and one statement that is incomplete (D148's, which lacks what D240, D241, D259 and D260 add). Among the nine:

- gate G1B's four statements, on day 28 and on whose logs are read (`Overhaul.md:409` against `MvpPlan.md:201`);
- stage B's save format: "the next universe format number after 13" on the row, 13 at `Overhaul.md:418`, 14 at `MvpPlan.md:43`;
- what a resting screen may redraw (`UIDesignSystem.md:79` against ADR-043, line 94);
- `Overhaul.md:13`, the old screens' "removal after G0", against `MvpPlan.md:76`, before it (D238);
- `GameDesign.md:100` and `:118`, "the drill stays as it is", against `MvpPlan.md:35`, where it is gone;
- two heads that give two ranges of decisions for the overhaul, D78 to D184 at `Overhaul.md:3` and D78 to D205 at `GameDesign.md:13`, under a log that ends at D262.

**Judged.** In practice the newest row wins and the body is the stalest source, which is the reverse of the order a reader assumes.

### F2-25. The gates about to be played are not written whole. *Holds in part.*

**Documented.** `MvpPlan.md:91` promises each gate's pass and change of course "written down before it is played (section 15)". Section 15's table holds G1 and the superseded G2. Each of the two live gates has its pass and its change of course in a row of section 2 (`MvpPlan.md:168`, `:201`). What those rows lack is who plays and how the founding day is read, which are in rows D159, D237 and D258 alone. The body of `GameDesign.md` never names G0 or G1B. **Measured, one seat's reading.** Answering "what are G1B's pass conditions?" cold cost 12,400 tokens with search and met four ambiguities. This is the finding with a date on it: G0 is the next thing the plan does.

### F2-26. The three states have become six, and a third of the open marks are not open. *Holds in part.*

**Measured** (the two open inventories). Of 270 statements marked as not settled, 54 are marked stale and 35 are answered in place. The 54 are the inventory's own inference, five of them only in what they wait for; the fact check read nine against their sources and all nine stood. **Documented.** "Decided" means "the owner has decided it" (`GameDesign.md:7`); D247, D255 and D256 are a leader's reading, logged as decided. D40 and D55 are provisional until tests that D183 removed, and the step that confirms D54 and D56 is superseded (`MvpPlan.md:558`). "On hold", "parked" and "provisional" stand beside the three states and are defined nowhere.

### F2-27. The cost of reading is neither bounded nor known. *Holds in part: the costs are one reading and were not run again.*

**Measured** (Seat 8, five questions asked cold, going down from `AGENTS.md` as a fresh agent would).

| Question | Tokens, with search | By whole files | Ambiguities met |
|---|---|---|---|
| G1B's pass conditions | 12,400 | 142,048 | 4 |
| What motion a resting screen may show | 2,400 | 12,568 | 3 |
| What an empty visit is, and its ceiling | 4,400 | 146,971 | 2 |
| What home's supply rule sends, and how it is lifted | 3,700 | 169,749 | 1 |
| What a tap on a body on the map does | 3,600 | 105,823 | 2 |

**Documented.** `AGENTS.md` and `CLAUDE.md` never name `Overhaul.md` or `UIDesignSystem.md`. The definition of an empty visit, the measure D158 rests on, is in ADR-038, line 110, and nowhere else. This review met the cost itself: before any seat could read the log, the first phase had to build a ledger of 15,142 tokens, and one stale line of a tool's README sent a week of screen pictures to a screen no player sees ([Evidence/Shots/Index.md](Evidence/Shots/Index.md)).

### F2-28. Four smaller strains, which bite next. *Holds.*

- **Containers are shared.** `MvpPlan.md:7-89` is headed "Paused, 7 December" and is a diary to 12 December. `Overhaul.md` 2.19 is 17,756 tokens of build specification that keeps ninety lines of answered questions.
- **Sessions collide in the log's text.** 13 merges added rows on both sides. No D number has collided in the history that can be read; one ADR number was taken twice and renamed across four files. 32 rows were rewritten after they were logged.
- **The words drift.** D208 renamed the rail the Operations panel; none of the 54 later rows uses the name, and five rows and twenty lines of later ADRs say "rail". The glossary holds none of 22 overhaul terms searched and still defines "Desk".
- **Reviews add weight.** The first review is a third of the folder, and its seats' files are cited by nothing outside it. This one adds as much again unless a rule says what is kept.

## 4. Three structures

**A. Keep the files and prune.** Archive `Interface.md` and `Tutorial.md`; cut the finished stages and the diary from `MvpPlan.md`; rewrite each amended statement in place; write statements for D205 to D262 into `Overhaul.md`; add a checker. About five pull requests. **Judged:** the live documents fall from about 194,000 tokens to about 140,000. A topic stays split between a base document, an overhaul document and the log; two files stay longer than one read; every session still appends to the largest file; and the next stage has nowhere to go but a section "2.20".

**B. One file for each decision, the log generated from them,** as ADRs are kept. Collisions end and rows stop being paragraphs. But the rule on one topic becomes many files (seven for the supply rule), and the ADR folder shows where that leads: 35 of 70 amended in place, 193,000 tokens. It needs a generator and 262 new files. Not recommended.

**C. Topic pages hold the rule as it stands; the log is a thin index. Recommended.** **Recalled, not checked:** other long-lived specifications are kept this way, with a numbered record of decisions apart from a reference that states the present rule. A is C's first steps, so nothing is lost if the owner stops there.

### Structure C

- **`Design/README.md`,** at most 1,500 tokens: the map of pages, the order of authority, how a decision is recorded.
- **`Design/DecisionLog.md`:** one row a decision, `| D | Date | Decision | State | Home |`. The decision is one sentence of at most 300 characters. State is one of: stands; amended by Dn; superseded by Dn; provisional until a named test that can still be run; a reading, until the owner confirms. Home is the page and heading that hold the statement.
- **`Design/Game/<Topic>.md`,** each at most 6,000 tokens: Decided, Open and Set aside in today's form. Each statement gives the rule as it stands, with every number behind it: "**Decided (D148, D216, D217, D260).**" Four such pages fit one read.
- **`Design/Plan.md`:** the live stage, its tasks and their state. **`Design/ADR/`** and **`UIDesignSystem.md`** as today; the second is already such a page, at 4,321 tokens. **`Design/Archive/`:** what is retired, never cited for a rule.

### Where the leader departs from the seat

1. **The order of authority.** Seat 8 proposes "the newest row, then its Home page, then an ADR". With rows held to one sentence the row cannot carry the rule, so that order would send every reader to the page anyway. The leader proposes it plainly: **the page says what the rule is; the log says that it was decided, when, and by which numbers; an ADR says how the build does it.** A row and its page that disagree are a defect the checker reports, and until it is mended the newer of the two is followed.
2. **A checker that only reports comes first.** C keeps two representations, as today's structure does. What stops it decaying the same way is the machine that compares them. The producer would write the checker after the log has moved, because half its rules read columns that do not exist yet; that caution is right for those rules. So the first step takes only the three rules that need no new column, and the rest are switched on as the log and the pages give them something to read.
3. **"Earlier wording stays in git" is weaker than it sounds here.** Cloud sessions work on a shallow clone; this one's history begins on 7 December. What must stay readable goes to `Archive/`; git is the backstop.
4. **The pages are design readings.** Turning 58 rows into statements is interpretation, and `CLAUDE.md` makes that the leader's work, not a worker's. Each new page is read once by the owner before its rows are cut to a sentence. That is the real cost of C and the seat understates it. The State and Home columns are a reading too, and the rows' own words stay until the owner has confirmed them.
5. **The gates do not wait for a page.** The seat's Gates page becomes, for now, two rows and a paragraph in `MvpPlan.md` section 15, where line 91 already promises them. It moves to a page of its own when pages exist.

## 5. The migration, one pull request each

| Step | What | Reaches | Before |
|---|---|---|---|
| 1 | `Build/CheckDesign.py`, reporting only, on the Linux job beside `CheckFormat.py`: rules 1, 4 and 8 below, and once, by hand, the report of [Evidence/AmendmentMarks.py](Evidence/AmendmentMarks.py) | `Build/`, one line of the workflow | anything else |
| 2 | `Design/README.md`: the map, the order of authority, the write path; the same write path in `AGENTS.md` section 6 and `CLAUDE.md`; the nine stale sides of F2-24 corrected and D148's statement completed; the 14 missing amendment marks and 41 dead paths fixed; rules 1, 4 and 8 then fail the build | documents | another decision is logged |
| 3 | The gates whole in `MvpPlan.md` section 15: who plays, what is logged, pass, change of course, the debrief's questions (P-19) | documents | either gate is judged |
| 4 | The log moves to `Design/DecisionLog.md`, its rows' words unchanged, with State and Home filled from this review's ledgers and confirmed by the owner; a new row is one sentence; rule 2 and the rest of rule 1 switched on | documents; 1,485 citing lines of code are untouched, since numbers do not change | the next design session |
| 5 | `Game/Governors-And-Colonies.md` and `Game/Economy-And-Supply.md`, from `Overhaul.md` 2.3 and 2.12 and rows D212 to D217, D240 to D248 and D255 to D260; those rows cut to a sentence; rules 3 and 5 switched on | documents | the stage after B is designed |
| 6 | A page when its topic is next touched: the first session and hints; the map; the outpost and Operations. `GameDesign.md` sections 3 to 7 stay until touched | documents | no date |

Steps 1 to 3 are three pull requests of documents and one script. They are what the two gates need. Steps 4 and 5 are what the next stage needs. Step 6, the archive, the glossary and a rule for reviews can wait.

## 6. What the checker enforces

1. The log's numbers are unique, unbroken and in date order. After step 4: a row is within its length, its State is from the list, and its Home resolves.
2. Mirrors, after step 4: "amends Dx" on row n if and only if row x's State names Dn.
3. Coverage, after step 5: every row not superseded is named in a "**Decided (…)**" at its Home; no statement cites a superseded number alone.
4. References: every D, ADR, section and path cited resolves. Today that reports one section and 41 paths. ADR-027 is reserved and not lost, so the checker carries it as its one allowed name until it is written.
5. Size: a page, and the README, within their limits.
6. Retired words ("Desk", "rail" where Operations is meant, and the rest of the seat's list) appear only under `Archive/`, in the log, or on a line that says so.
7. Every Open or provisional item names a gate, a task or the owner that can still answer it; a wait on a test that was removed fails.
8. No head gives a range of D numbers.

## 7. Rules of upkeep

- **Recording a decision.** The owner rules. The leader changes the statement on the topic's page, so that it gives the rule as it stands, and adds the number to its bracket. If the build changes, the ADR gains its amendment in the commit that changes the code. Last, after merging `main`, the leader takes the next number and adds one sentence to the log, with State and Home, and updates the State of any row it amends. Then the checker.
- **A reading is marked as one.** Where the owner has not ruled and the leader had to read the design to go on, the row's State says "a reading" until the owner confirms it. D247, D255 and D256 start in that state.
- **Provisional has an end.** A provisional decision names the test that ends it, and the test must still exist.
- **Nothing is kept "as the record" in a live page.** Superseded wording goes to `Archive/` and the log.
- **A review keeps its summary, its backlog and its closure table.** Seats' files and evidence go to git once the review is answered, as the mockups did.
- **The words.** A rename (D208) is finished in the commit that makes it, and the checker's sixth rule holds it.

## 8. The cheapest test

Before anything moves: run step 1's checker on `main`, reporting only. It should find the 41 paths, the one section and the heads that give a range of decisions, and the script beside it the 14 marks. If they find far fewer, this review has overstated the case.

After step 5: give a fresh agent the five questions of F2-27 with two reads each and no search. **Pass:** each is answered from the README and one page, in at most 7,500 tokens, with no ambiguity, against 2,400 to 12,400 tokens and twelve ambiguities today. Over the next twenty decisions the mean row is under 300 characters, against 706.

## 9. What should not change

1. **The three states, and Set aside with its reason.** They let every seat of this review tell what is decided from what is proposed.
2. **A number for every decision, never reused.** None dangles, and 1,485 lines of code lead back to a ruling.
3. **That the owner decides and the record says who did.** "The owner gave no reason, so none is written" is an honest line.
4. **ADRs written in the commit that implements them, with measured figures.**
5. **`UIDesignSystem.md`'s form.** One place for each thing, current, with one Open list. It is the model for a page.
6. **"How it plays."** The worked example with its hours is what made the seats' checks possible.

## 10. The trade, and the five statements

No rule of the game changes, so the first, second and fourth statements are untouched. The third, every fact carries its age and its source, is applied to the documents themselves: a statement carries its numbers and a State. The fifth is served: one statement replaces a statement and its notes.

One trade is named. The documents keep superseded text in place "as the record" (`Interface.md:13`, `MvpPlan.md:145`, `Overhaul.md:222`). C moves that record to the log, the archive and git. It buys a current rule that a machine can check.

## 11. For the owner

The decisions this file asks for are in [OwnerDecisionBacklog.md](OwnerDecisionBacklog.md). Q-01: whose logs G1B reads. Q-07: the order of authority, and whether an amended statement may be rewritten to the rule as it stands. Q-08: whether a leader's reading is a state of its own. Q-09: what ends the provisional state of D40, D54, D55 and D56. Q-11: the housekeeping, which is the name Operations, what is kept of a review, and whether `Overhaul.md` remains a document once the overhaul is the game.
