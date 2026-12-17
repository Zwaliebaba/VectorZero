# Vector:Zero: The Design Documents

How the documents under `Design/` are kept: what each holds, which says what the rule is, and how a decision is recorded. The rules of this page are D269, D270 and D273, taken by the owner on 14 December 2026. [`AGENTS.md`](../AGENTS.md) says how the code is written; nothing here relaxes it.

## 1. The map

| Page | What it holds |
|---|---|
| [GameDesign.md](GameDesign.md) | What the game is: its statements, sections 1 to 11 |
| [DecisionLog.md](DecisionLog.md) | The decision log, one file per hundred rows under [Log/](Log/): that a decision was taken, when, and by which numbers. The files hold what stands; `Log/Retired.md` holds the rest |
| [Overhaul.md](Overhaul.md) | The overhaul's decisions, outpost first with a visual 4X interaction, as they stand. It takes no section after 2.19 (D273) |
| [Game/](Game/) | Topic pages: [Story.md](Game/Story.md), [After-Stage-B.md](Game/After-Stage-B.md), and two moved whole from the documents above and kept under their numbers: [Command-Economy-And-The-MMO.md](Game/Command-Economy-And-The-MMO.md), `GameDesign.md` 5 to 7, and [System-Map.md](Game/System-Map.md), `Overhaul.md` 2.19. A page moved whole is held to one read, 25,000 tokens, not the 6,000 of a page written new (D292) |
| [Plan.md](Plan.md) | The one live plan of work: what is done next, in what order, and what waits for which decision (D276) |
| [MvpPlan.md](MvpPlan.md) | The record of the stages built and how they were built, and the gates whole in section 15 |
| [UIDesignSystem.md](UIDesignSystem.md) | What the game looks like and how it is handled: tokens, type, motion, the Outpost |
| [ADR/](ADR/) | How the build does it: one engineering decision a file, with measured figures (`AGENTS.md` section 6) |
| [Playtests/](Playtests/) | The record of runs: the rules' checks, the hardware pass, and C-12's run sheet |
| [Mockups/](Mockups/) | Current Arrival, Outpost and System Map previews, with historical artwork linked in Git |
| [Reviews/](Reviews/) | Each review's record. An answered review keeps its summary, its backlog and its closure table (D273) |
| [3DPlan.md](3DPlan.md) | The base as a station in 3D, built before the cut: in orbit, dark until the player brings it up, with ships at its dock (D296, D297, D298, D299) |
| [Interface.md](Interface.md), [Tutorial.md](Tutorial.md), [UIImprovementReview.md](UIImprovementReview.md) | Records: the Ruler's Desk, retired by SA.9 (D117); the tutorial, on hold (D87); the UI review of 9 December, decided as D206, D207, D208, D209 and D210 |

## 2. Which says what the rule is

**Decided (D269).**

- **A topic page says what the rule is.** Its statement gives the rule as it stands, with every number behind it in its bracket: "**Decided (D148).**" names the first, and the statement cites the rest where they bear.
- **The log says that it was decided,** when, and by which numbers. A row is the record of a ruling, not the place to read the rule.
- **An ADR says how the build does it.**
- **A mismatch between them is a defect,** to be mended where it is found. An amended statement is rewritten to the rule as it stands; the older wording stays in the log and in git.

For the code, `AGENTS.md` comes first, then the ADRs, then the surrounding code (`AGENTS.md`, "What is authoritative"). Where `Plan.md` and `MvpPlan.md` differ on what comes next, `Plan.md` is followed.

## 3. The states

**Decided (D270).** Every statement is in one of four states, and a page keeps them apart:

- **Decided:** the owner has decided it, with the reason in a line or two.
- **A reading:** the leader's reading of what the owner decided, where the owner's answer did not settle it. It stays a reading until the owner confirms it, and is then decided.
- **Open:** not decided yet. A proposal waiting for an answer is open, and is marked **Proposed**.
- **Set aside:** considered and not chosen, with the reason, so that it is not argued again without new evidence.

A decided statement may be **provisional**, and then names the test that can overturn it, which must still exist (D271).

## 4. How a decision is recorded

The owner rules. Then, in one pull request:

1. **The page.** The leader rewrites the statement on the topic's page so that it gives the rule as it stands, and adds the number to it. A new topic of the stages after B gets a page under `Game/` (D273).
2. **The ADR,** if the build changes: it gains its amendment in the commit that changes the code.
3. **The log, last.** After merging `main`, the leader takes the next number and adds a row to the log in `DecisionLog.md`, saying when, by whose decision, and what it amends. A row that amends another says "Amends Dx", and row Dx is rewritten to the rule as it stands and ends "As amended by Dn"; a row left with nothing standing moves to `Log/Retired.md` (D300; `DecisionLog.md` says how).
4. **The plan.** An item the decision answers changes its State in `Plan.md`.
5. **The checker.** `Build/CheckDesign.py` must be clean.

A reading is logged as one: its row says "the leader's reading" until the owner confirms it, and the confirmation is written into that row, with its date (D300).

## 5. The names

- **Operations** is the panel's name in the documents, as it is on screen (D208, D273).
- The working names of Valen's bodies are D107's, as D144, D193 and D248 amend them.
- *Vector:Zero* in prose; `VectorZero` wherever code or a file needs the name (`AGENTS.md`).

## 6. What the checker holds

`Build/CheckDesign.py` runs on every change, on the Linux job, and fails the build when one of these does not hold:

1. The log's numbers are unique and unbroken, and its dates never go backwards.
2. Every D number, ADR, path and section cited resolves. ADR-027 is reserved and allowed; a file a plan item is still to write is allowed while that item is open.
3. No heading, and no line of a document's head, gives a range of D numbers. A head lists the numbers, or names what it covers.

The rest of the review's rules wait for a State and a Home on every row of the log (`Plan.md`, A-11). The log has its own files since D295.
