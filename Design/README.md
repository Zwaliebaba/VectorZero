# Vector:Zero: The Design Documents

How the documents under `Design/` are kept: what each holds and where it stands, which says what the rule is, and how a decision is recorded. The rules of this page are D269, D270 and D273, taken by the owner on 14 December 2026, and D326, of 17 December 2026, which made the archive. [`AGENTS.md`](../AGENTS.md) says how the code is written; nothing here relaxes it.

## 1. The map

Every document has a status, given here as it stood on 20 December 2026. A status is the document's; a statement inside a document has a state of its own (section 3).

- **Live:** kept current. A rule, the plan, or a record that is still being filled in is read here.
- **Record:** what was done or found. It is not rewritten, and it stays in place because a live page, the plan, the log or the code still reads from it.
- **Proposed:** written for the owner's ruling. Nothing in it is decided.
- **Archived:** obsolete, and kept under `Archive/` because something still cites it (section 7). No rule is read from it.

### The design

| Page | What it holds | Status |
|---|---|---|
| [GameDesign.md](GameDesign.md) | What the game is: its statements, sections 1 to 11, and the glossary | Live. Its sections 5 to 7 are on a page under `Game/` (D292) and its log is in files of its own (D295); a pointer stands at each old heading |
| [Game/](Game/) | Topic pages: [Story.md](Game/Story.md), [Story-Arc.md](Game/Story-Arc.md), the story worked out (D343, D344, D345, D346, D347, D348, D349, D350), [After-Stage-B.md](Game/After-Stage-B.md), [Station-Work.md](Game/Station-Work.md), work at the home station (D374, D375, D376, D377, D378, D379, D380, D382, D383, D384, D385, D386, D387, D388, D389, D391, D392, D393), [Sound.md](Game/Sound.md), [Words.md](Game/Words.md), the game's words, section 11 of `UIDesignSystem.md` (D341), and pages moved whole from the documents above and kept under their numbers: [Command-Economy-And-The-MMO.md](Game/Command-Economy-And-The-MMO.md), `GameDesign.md` 5 to 7; and the overhaul's decisions, outpost first with a visual 4X interaction, moved whole from `Archive/Overhaul.md` (D335): [Stage-A.md](Game/Stage-A.md), its sections 1, 2.1 to 2.11, 2.14 and 2.16; [Stage-B.md](Game/Stage-B.md), 2.12; [System-Map-Look.md](Game/System-Map-Look.md), 2.13, 2.15 and 2.18; [Playtest-8-December.md](Game/Playtest-8-December.md), 2.17; [System-Map.md](Game/System-Map.md), 2.19; and [Outpost-Modules.md](Game/Outpost-Modules.md), section 3. The open items of its section 4 that still stand are on the pages they concern. A page moved whole is held to one read, 25,000 tokens, not the 6,000 of a page written new (D292) | Live. A new topic of the stages after B gets its page here (D273). More rows of the log name `Stage-A.md` as their Home than any other page |
| [UIDesignSystem.md](UIDesignSystem.md) | What the game looks like and how it is handled: tokens, type, motion, the Outpost | Live |
| [Game/Station.md](Game/Station.md) | The base as a station in 3D, and the arrival as a film: in orbit, dark until the player brings it up, with ships at its dock (D296, D297, D298, D299, D330). Sections 2 to 7 and 9 of the station's plan, moved whole under their numbers (D335) | Live. Its decisions stand. Its build is the plan's items from C-14 on, each done or built; the owner's measures on the devices are still to come, at G0's day 0 (D339) |

### The decisions and the plan

| Page | What it holds | Status |
|---|---|---|
| [DecisionLog.md](DecisionLog.md) | The decision log, one file per hundred rows under [Log/](Log/): that a decision was taken, when, and by which numbers | Live. A row is added with every decision. The files hold what stands; `Log/Retired.md` holds the rest (D300) |
| [Plan.md](Plan.md) | The one live plan of work: what is done next, in what order, and what waits for which decision (D276) | Live. Band N is done. Band C's code was done until the owner placed station work before the cut on 20 December 2026 (D377): C-55 to C-67 are done, and what is left of the band is the owner's runs, C-12, made at G0's day 0 (D339), and the cut, C-13. The gates are open, and so is nearly all of the two bands after them |
| [MvpPlan.md](MvpPlan.md) | The record of the stages built and how they were built, and the gates whole in section 15 | Record, with section 15 live: G0 and G1B are judged by it. `Plan.md` is followed for what comes next (D276) |

### The build, the runs, the pictures and the reviews

| Page | What it holds | Status |
|---|---|---|
| [ADR/](ADR/) | How the build does it: one engineering decision a file, with measured figures (`AGENTS.md` section 6) | Live. ADR-001 to ADR-102, with ADR-027 reserved for the tutorial. By their own Status lines 56 are accepted, 39 accepted for review, 3 accepted for their design with cost figures open until the owner's measure (ADR-078, ADR-079, ADR-080), and 3 draft until the owner's measures on the devices (ADR-072, ADR-073, ADR-089) |
| [Playtests/C12-RunSheet.md](Playtests/C12-RunSheet.md) | The owner's sitting on G0's day 0, step by step | Live. Open: it is the plan's C-12, made within G-01, before the cut (D339) |
| [Playtests/C12-Logs/2026-12-29/README.md](Playtests/C12-Logs/2026-12-29/README.md) | The tablet's frame logs for the run sheet's sections 3 and 4 | A record, measured on 29 December 2026 |
| [Playtests/SystemMapHardware.md](Playtests/SystemMapHardware.md) | The system map's hardware pass, H1 to H9 | Live. No result is recorded yet |
| [Playtests/Rules1-Checks.md](Playtests/Rules1-Checks.md) | The rules' headless checks and how each was measured | Live. The Home of D56 and D285, and the tests cite its figures. The four files under `Playtests/Rules1-Checks/` are what the reruns of 5 and 6 December wrote: a record |
| [Mockups/](Mockups/) | Previews of the Arrival, the Outpost and the System Map, as the game draws them | Live. Eleven pictures, dated in `Mockups/README.md`. A picture is replaced when its screen changes; older artwork is in git (`Mockups/README.md`) |
| [Reviews/2026-12-04/](Reviews/2026-12-04/) | The review board of 4 December | Record, answered (D33 to D56). It keeps its summary, its backlog and its closure table (D273, D292) |
| [Reviews/2026-12-14/](Reviews/2026-12-14/) | The review of 14 December: its summary, its proposals, its backlog, the review of the documents, the seats, the challenge and the evidence | Record, not yet answered: Q-12 to Q-20 wait for the gates (D276), and the plan, the checker and a tool still cite its files. It is kept whole until it is answered, and then keeps three files (D273) |
| [Reviews/2026-12-18-Models/](Reviews/2026-12-18-Models/README.md) | The review of the 27 models of 18 December: six deliverables, the seats' reports, the challenge and the evidence | Record, answered in part: D357, D358, D359 and D360 took its first group, and D362, D363, D365, D366, D367, D368 and D369 the owner's choices on its pictures, built as the plan's C-47 to C-54; the rest of its backlog waits for the owner. A tool and two ADRs cite its evidence. Its pictures that its main reports do not name were removed on 20 December 2026 (D371) |
| [Reviews/2026-12-20-Exploration/](Reviews/2026-12-20-Exploration/README.md) | The expert review of the game's design of 20 December, and its companion design for exploration and discovery | Proposed. Nothing in it is decided, and nothing cites it; it asks that the gates stay as they are |

### The archive

| Page | What it holds | Status |
|---|---|---|
| [Archive/Tutorial.md](Archive/Tutorial.md) | The tutorial designed for the Ruler's Desk | Archived. It was retired with those screens (D87). A new tutorial is parked until after G0 (D174), and ADR-027 is reserved for it |
| [Archive/UIImprovementReview.md](Archive/UIImprovementReview.md) | The UI review of 9 December | Archived. It was decided as D206, D207, D208, D209 and D210. Its rules are in `UIDesignSystem.md`, and what it left is in `Plan.md`, which cites it by line |
| [Archive/3DPlan.md](Archive/3DPlan.md) | The plan for the station in 3D of 15 December: its brief, what stood in the way, and the order of work | Archived (D335). Its rules are in `Game/Station.md` under their numbers; the build's states are in `Plan.md` |
| [Archive/UIdesign.md](Archive/UIdesign.md) | The interaction and motion brief of 17 December | Archived after implementation in PR #237. The current rules are in `UIDesignSystem.md` and `Game/System-Map.md` (D331, ADR-083). Device timing checks remain open. |
| [Archive/Overhaul.md](Archive/Overhaul.md) | The overhaul's document, outpost first with a visual 4X interaction | Archived on 18 December 2026 (D335). Its sections are on pages under `Game/`, under their numbers, and it keeps a table of where each went, its reading guide and status, and its closed open items. The reviews' records cite it by section and by line |
| [Archive/Interface.md](Archive/Interface.md) | The Ruler's Desk, whose screens SA.9 retired (D117) | Archived on 18 December 2026 (D335). Its rules that still bind are in `UIDesignSystem.md`: its principles, words and answers, sizes, buttons and options, the Briefing's model and card, and the answer sheet. What it said of the map is `Game/System-Map.md` 2.19's. The log, the ADRs and the code cite it as the record |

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

1. The log's numbers are unique and unbroken, and its dates never go backwards. A row that stands sits in the file whose range covers its number and names its Home; a retired row says why it was retired (D300).
2. Every D number, ADR, path and section cited resolves. ADR-027 is reserved and allowed; a file a plan item is still to write is allowed while that item is open.
3. No heading, and no line of a document's head, gives a range of D numbers. A head lists the numbers, or names what it covers.

It reads `AGENTS.md`, `CLAUDE.md` and every page under `Design/`, the archive among them, but for `Reviews/`, which is a record and is not kept current. The review's other rules are held by no checker: the mirror of an amendment, coverage, sizes, retired words, and what every open item waits for.

## 7. The archive, and what is removed

**Decided (D326).**

- **An obsolete document that something still cites moves whole to `Archive/`.** The log, a page, an ADR or the code may be what cites it. From then on it is cited by its place there, as `Archive/Tutorial.md` is. It is not rewritten; one line at its head says that it is archived, and why.
- **No rule is read from the archive.** A rule that an obsolete document still holds is carried to a live page first. `Interface.md` waited for that, and was archived on 18 December 2026 (D335).
- **An obsolete document that nothing needs is removed,** and stays in git. `SystemMapRedesignPrompt.md`, the prompt the System Map's redesign was built from on 17 December 2026, went that way.

Two kinds of record do not go to the archive. A review's record stays under `Reviews/`, and is cut to three files once it is answered (D273). Before that, a review's pictures that its main reports do not name are removed, and stay in git (D371, below).

**Decided (D371), with a reading. A review's pictures that its main reports do not name are removed.** The owner's instruction of 20 December 2026 was to remove the review prints that no longer add value, and the owner chose the line the same day: a picture under `Reviews/` stays only while one of the review's main reports names it. The main reports are the review's `README.md` and the deliverables it lists. A picture named only by a seat's report, a challenge, a brief or an evidence file goes, with those that no document names, whether or not the review is answered; those documents then name pictures that are gone, and the review's `README.md` says what went and the commit that holds it. One case is the leader's reading: a drawing a seat made as its proposal is part of its report and no print. The models review of 18 December lost 900 of its 1,104 pictures by it, 186 MB of 282 MB; the review of 14 December lost none, since its consolidated review names each of its seven prints and its three other pictures are a seat's sketches. An ADR stays under `ADR/` whatever becomes of what it records, because the checker holds every ADR number cited to a file there.
