# Fact check B: F2-14 to F2-28, and four defects

**Read and ran.** Read `CandidateList.md`, Seats 1, 2, 4, 5, 7 and 8 whole, the cited findings of Seats 3 and 6, both ledgers and the cited lines of the tree. Ran, on copies in scratch: the model at 28, 56 and 84 days; `ClassVisits.py` with four `--absent` settings; `AmendmentMarks.py`; the script inside `DocumentMeasures.md`; three preview shots. Not checked: Recalled claims about other games, token counts by a tokenizer, the phone with Operations folded, and motion itself. Paths that begin `series/`, `shots/`, `seat4/`, `seat6/` or `run_shots.log` are in the session's scratch directory.

Each statement is marked **M** (Measured: I ran or opened it), **D** (Documented) or **J** (Judged). "Re-ran", "sampled" and "seat's" say where a figure comes from.

## Verdicts

| Item | Verdict | What matters most |
|---|---|---|
| F2-14 | holds in part | Research ends on days 21 to 26; nine decisions that end B's content on purpose go unnamed |
| F2-15 | holds in part | 5 of 6 reproduces; the loss itself is decided (D150, D213, D11) |
| F2-16 | holds in part | The 493 to 616 is lost by a player who visits daily, all of it after about day 56 |
| F2-17 | holds in part | Light delay decides nothing; flight time, also the first statement, decides F2-15 |
| F2-18 | holds in part | D54 and D56 do not fit; D135, D145 and D167 record two of the three splits |
| F2-19 | holds in part | D47 and risk 5 stage it and admit it; the title's second half is Recalled |
| F2-20 | holds in part | Seat 6 reached a held colony by play; nobody drew the far colony |
| F2-21 | holds | 565 and 435 rows agree with the draw lists |
| F2-22 | holds in part | None of the 58 has a Decided statement; 21 are named by a body heading or statement |
| F2-23 | holds | Re-ran exactly; all 14 read by hand |
| F2-24 | holds in part | `AGENTS.md:19` names a design authority; nine of the ten are disagreements |
| F2-25 | holds in part | Each gate has its pass row, in section 2, not section 15 |
| F2-26 | holds in part | "Stale" is the inventory's own inference; five of the 54 are still open questions |
| F2-27 | holds in part | The costs are one seat's reading; "four of seven" is by bytes / 4 |
| F2-28 | holds | Every figure reproduces; no D number has collided |
| Crash | holds | Re-ran |
| README | holds | Both lines say it |
| Two shots | holds | Re-ran one; the developer's base view only |
| ADR-027 | holds in part | Reserved on record, not lost |

## The items

**F2-14.** M: Seat 1's and Seat 5's copies differ from `Tools/OverhaulTuning/` in one line, `Tables.py:279` (`B_LAST_DAY` 28 to 84, and to 56). The extension is fair: days 1 to 28 of my 56-day listings equal the 28-day listings line for line in all six runs, and `Model.py:866-882` draws a longer run from the same generator. J: past day 28 the model's player keeps B's policy (one colony; the founding request "refused, one colony for now", `StageB.py:589`), so the figures show what the tables offer. Both seats say so; the list does not. M, re-ran: `--stage b` at 28 and 84 days and the six listings at 28 and 56 days equal the seats' outputs. The last research item is done on days 21 to 26 (Seat 1's figure); "19" is Seat 5's and does not reproduce. 31 of 32 holds, re-ran by Seat 7's `grep`, of "a home moon"; both moons together, 27 of 32. Stores 174/82 to 843/406 and days 51 to 59 hold (re-ran). D: `CommonLogic/Tuning.h:567-578` gives launches on days 3, 9 and 24; the landing at 22:38 on day 26 is D213's row (`GameDesign.md:1160`). Absence: holds for `Overhaul.md` and `MvpPlan.md` (the route ends at `MvpPlan.md:141`); `GameDesign.md` names later design, with no stage (D25, D46, D47). `Overhaul.md` never says "chronicle"; the code has only `Milestones.csv` rows (`CommonLogic/RunLog.h:98-106`); which milestones is Open (`GameDesign.md:817`). Ledger, D:
- D109 (`Overhaul.md:104`) accepts "A Lab with nothing to do".
- D115 (`:238`): two stages; "A good first week says nothing about week 3".
- D120 (`:272-274`) sets aside "More to build at home" and "Recurring raider pressure": "Cradle has nothing left to build from about day 12".
- D143 (`:429`): several colonies set aside for B; no reason.
- D144 (`:445-447`): Tessaly "for later"; a settler takes 30 d 19 h.
- D150 (`:499`) sets aside a raiders' base that can be struck; no reason.
- D154, amended by D212 (`GameDesign.md:1159`): B ends at day 28, "week 4 is measured and not judged".
- D161 (`:583`): upkeep out of B.
- D183 (`:810`): "not owed after B. The owner gave no reason".

Rewording: "research ends on days 21 to 26"; "at a home moon"; "the last scripted raid launches on day 24 (`Tuning.h:567-578`) and lands on day 26 (D213)"; add "D109, D115, D120, D143, D144, D150, D161, D183 and D212 end B's content here on purpose; none names what follows".

**F2-15.** M: Seat 2's model copy equals the tree's; `--absent` is an override in its probe, `Evidence/Pacing/ClassVisits.py`, which drops the visits inside the window. Re-ran: `--absent 24,26` sacks the colony at 22:39 on day 27 in 5 of 6 runs (keen rushed holds); `24,25` in 1 of 6; `24,27` in 6 of 6; with `--governor-acts 12` it holds in all six. The busy guard lands at 01:10 on day 28 (rushed) and day 27 (balanced); with nobody absent both busy colonies still hold. `StageB.py:413-416` and `:564-570` say what is claimed, and the build agrees: `GameLogic/Governor.cpp:360-425` drafts requests and does not change the project. D: `Overhaul.md:2464` reads "The governor digs in by itself: it asks for Defences as its project". J: "the colony has neither" is loose. It has a 24-hour siege (`Overhaul.md:388`) and its temperament's preset (D247); it lacks an answer the player set, and the seven days. "The one thing that can be lost" forgets the home, sacked on day 12 of the idle run (the list's own F2-05). Ledger, D: D150 (`Overhaul.md:499`) sizes the raid so that a colony with neither Defences nor an answered request "is besieged and sacked", to test the governor "against a real loss" (`:501`); D213: "against nothing it besieges and sacks"; D11 (`GameDesign.md:614`): "The frontier is at risk; home endures". The loss is decided. What no decision covers is that two days away are enough, against `Overhaul.md:2464` and `:2472`, and the yardstick for absence has no figure (`GameDesign.md:630`). Rewording: "M (S2, a probe over the unchanged model)"; the J line: "the loss is decided (D150, D213, D11); that two days' absence causes it is decided nowhere and contradicts `Overhaul.md:2464`".

**F2-16.** D: both quotes stand at `Overhaul.md:2464` and `:2369`. M, re-ran at 84 days: home loses 493 to 616 materials and 214 to 275 propellant above its limit. It loses nothing by day 28 and at most 6 by day 56; the rest falls once the home store fills, in a run with a visit every day. It is not a loss for absence. Seat 2's figure for absence is 0/0 in all six runs, and up to 22/0 after five days away. Convoys of 30 each way about every four days, and both stores full at day 84, hold (re-ran). J: "never sacked" is the document's claim, and F2-15 refutes it. Rewording: "M (S1): visiting daily with nothing to spend on, the home loses 493 to 616 materials above its limit by day 84, all after about day 56. M (S2): absence itself loses at most 22."

**F2-17.** M, from the player's map (`series/p-idle-map-d1-1901.json.txt`; `seat4/t-s4-map-flight.json.txt`): Marrow "0.61 AU · 5 min light", Tessaly Reach "34.8 AU · 4 h 49 min light". The hint's text is at `GameApp/ChamberlainRail.cpp:217-220`; the raiders' base is 0.5 AU from Hollin (`CommonLogic/Tuning.h:526`), 4.2 light-minutes; D50's words are at `GameDesign.md:73`. D: question 18 (`GameDesign.md:938`) is "Layout or thrust. How the delay is brought forward"; "whether light delay changes decisions" is risk 9's test (`:899`). It does wait on screens SA.9 retired. Ledger: D144 (`Overhaul.md:445-447`) kept Tessaly out of B knowingly: "light-hours of delay and a colony founded inside B cannot both be had". D145 (`:454`) has a colony report daily "whatever its distance". J: the title overstates. The first statement (`GameDesign.md:33`) is "Distance is time. Every ship, report and order takes real time", and the guard's flight of 2 d 5 h decides F2-15. Seat 5's own title says "Light delay". Rewording: title "Light delay decides nothing in the game as built"; "open question 18, how the delay is brought forward"; add "D144 accepted this for B, with its reason".

**F2-18.** D: D40 is provisional "until the playtest" (`GameDesign.md:498`) and D55 "until the playtest's adversarial raid plan" (`:456`); D183 removed both tests. D54 is provisional "until the scripted nights of MvpPlan S4.11 have been run" (`:668`), which D183 did not remove; only its confirming step S7.4 (`MvpPlan.md:558`) is superseded. D56's row and statement (`:467`) carry no provisional mark; `:923` and `MvpPlan.md:558` call it provisional. Act-by holds: `MvpPlan.md:375` waits on "the debrief of G0", and that debrief (`:810-835`) asks nothing about it. The six entries stand (`:924` to `:938`). "Without a recorded trade" is wrong for two of three. D135 ("bases only, not … Arden's settlements", `Overhaul.md:362`) and D167 (`:394`, "Arden's homes keep their siege") record the two sets of siege rules; D145 (`:454`) sets aside "By light-time, at ADR-011's hour". What is true: `GameDesign.md` 5.3 names only D110 and D112 (`:541`), 7.2 names none of D135 to D172, and D152 (`Overhaul.md:517`) does not cite D51. Rewording: "D40 and D55 are provisional on tests D183 removed; the step that confirms D54 and D56 is superseded"; "the overhaul records its siege and report rules (D135, D145, D167) and `GameDesign.md` 5 to 7 do not carry them; D152 against D51 has no recorded trade".

**F2-19.** D: D46's "four to six empires run by the game" is at `GameDesign.md:741-747`; D34 (`:735`) says "ordinary state", not "case". `Overhaul.md` holds no D34, D46, D47 or "AI empire" (searched). Ledger: D47 (`:774`) builds opponents in three stages, raiders, then settlers, then rulers "Not before the first two have been played alone for a month"; risk 5 (`:895`) says "The first playable cannot test this; it has scripted raiders only". The absence is staged and admitted. "The nearest games hold their players with people" is Seat 7's Recalled claim: not checked. Rewording: name D47 and risk 5; mark the title's second half Recalled.

**F2-20.** D: D250 (`GameDesign.md:1197`) and ADR-066 exist. `Tools/ScreenPreview/Driver.cpp:895` reads "The first week has no colony: the home region stands in for one", and no scenario at `:619-621` starts with one. M: Seat 6's played run on `system-run` holds a founded colony (`seat6/f-d22-0800.json.txt`: "Marrow asks for a new project"), so a colony is reached by play; no seat drew the far colony's own picture. H1 to H9 are all empty (`Design/Playtests/SystemMapHardware.md:9-17`). `GameApp/OutpostCues.cpp:297-304` is as cited. The 240 degrees is arithmetic from `NeuronClient/DesignTokens.h:16` (90 s a turn) and the minute's redraw (`GameApp/SystemScreen.cpp:532-537`); Seat 4 marks it Judged, the list D. Rewording: "no preview scenario starts with a colony; one is reached only by playing to about day 22 (S6), and nobody rendered it"; mark the 240 degrees J.

**F2-21.** M, from the player's screen (`shots/shots/p-system-outpost.json`; `seat4/p-s4-outpost-played-d1-1903.json`; 780 by 1,688): the title ends at row 308 and the queue panel's text starts at 917, or at 785 with a job. Seat 4's 565 (33%) and 435 (26%) are consistent. `UIDesignSystem.md:266` is as quoted. Not checked: Operations folded; my `tap:›` did not move the rows.

**F2-22.** M, re-ran measure 3 and my own search of 86 files: none of D205 to D262 has a "**Decided (Dn)**" statement. "In the log only" overstates. D236 has "**Decided on 10 December 2026 (D236).**" (`Overhaul.md:2216`); D219 has a heading (`:1359`), and 2.19 is built on the rows to D236; D208 to D210 head `UIDesignSystem.md:171`, `:97` and `:146`. By my count 21 of the 58 are named by a body heading or statement and 37 by none. Median 108 holds (32 rows). 2,095 is the middle of 12 December's three rows (657, 2,095, 2,522); the medians of 8 to 11 December are 510, 478, 378 and 383. D262 is 2,522. The log is 22,187 tokens by bytes / 4; at 706 characters a row, 15.9 rows reach 25,000. Not checked with a tokenizer: Seat 8 calls bytes / 4 a floor, so the log may already be past one read. `AGENTS.md:276` is as cited; `:19` also has a design answer "written into" the design document. Ledger: no decision says how a decision is recorded. Rewording: "none of the 58 has a Decided statement, and 37 are named in no body"; "rows of 8 to 11 December have daily medians of 378 to 510 characters; the three of 12 December run from 657 to 2,522".

**F2-23.** M: `AmendmentMarks.py` re-ran: 74 pairs, 62 whose older decision has a statement; 10, 23, 23 and 6; 14 of 39. Seat 8's `amend.py` prints the same. By hand, all 14: each later row says "Amends", "Supersedes", "Adds to" or "A correction to" Dx, and row Dx does not name it (pairs 28/59, 100/177, 107/144, 141/158, 144/212, 150/213, 154/212, 165/175, 176/199, 183/237, 189/197, 199/200, 215/241, 237/239). Two of the six "neither" were read too (`Overhaul.md:409`, `:810`).

**F2-24.** D: `AGENTS.md:13-19` orders three engineering sources, and `:19` adds "The design document is the design authority", meaning `GameDesign.md`. Seat 8 says so; the list's "only" drops it. Absence: searched the seven documents, `CLAUDE.md` and the mockups' README for "authorit", "wins", "precedence", "overrid", "prevails" and "source of truth". Nothing ranks the log against a body, or the design documents against each other; only `UIDesignSystem.md:5` and `Overhaul.md:17` rank anything. The ten, each opened:
- G1B: holds; see F2-25.
- D142: holds. The row says "the next universe format number after 13"; `Overhaul.md:418` says 13; `MvpPlan.md:43` says 14.
- D148: the places do not contradict. The statement (`Overhaul.md:481`) lacks what D240, D241, D259 and D260 add. Seat 8's own table says "In part".
- Six hold as cited: `UIDesignSystem.md:79` against ADR-043, line 94; `GameDesign.md:13` against `Interface.md:13`; `UIDesignSystem.md:5-10`; `Overhaul.md:13` against `MvpPlan.md:76`; `GameDesign.md:100` and `:118` against `MvpPlan.md:35`; D184 against D205 against D262.
- `Overhaul.md:701` carries no mark of D224: holds. But `:2171` records the answer, and D229 is stated at `Overhaul.md:1878`, not "in the log and ADR-050 only".

Rewording: "nine disagreements and one incomplete statement"; "`AGENTS.md:13-19` orders the engineering sources and calls `GameDesign.md` the design authority; nothing ranks its log, its body and the other design documents".

**F2-25.** D: `MvpPlan.md:91` is as quoted. Section 15's table (`:807-808`) holds G1 and G2, and section 15 also holds G0's debrief (`:810`). Both gates are written, with Pass and Change course, in section 2: G0 at `MvpPlan.md:168`, G1B at `:201`. What `:201` lacks is who plays (D159; D237's combined test, `MvpPlan.md:19`) and how the founding day is read (D258). Six rows name G1B (D141, D159, D183, D212, D237, D258); D158 is a seventh that bears on it. The four statements, opened: row D141 (`GameDesign.md:1088`) and `Overhaul.md:409` have no "by day 28" and say "SA.10's logs"; `Overhaul.md:2479` has "by day 28 (D212)" and names no logs; `MvpPlan.md:201` has "by day 28" and "SB.12's logs". The body of `GameDesign.md` names neither gate (searched lines 1 to 943). Rewording: "each gate has a row in `MvpPlan.md` section 2 (`:168`, `:201`), not in section 15 as `:91` says; G1B's players and founding day are in rows D159, D237 and D258 only".

**F2-26.** M, re-counted from the two inventories' tables: 113 + 157 = 270 rows; 32 + 22 = 54 marked "stale?"; 5 + 30 = 35 "answered"; 89 of 270 is 33%. D: the inventory's head says "`stale?` is always an inference of this inventory". Five of the 54 are marked "the wait", where "the question itself still looks open", and 13 of part 2's 22 say "inferred". Sampled nine by hand against the lines the inventory names; all sustained: `GameDesign.md:13`, `:218`, `:456`, `:498`; `Overhaul.md:13`, `:376`, `:1303`; `MvpPlan.md:158` with `:160`; `UIDesignSystem.md:301`. D255 and D256 say "The leader's reading of the owner's 'all recommended'"; D247 says "the leader's values … Open to the owner's retune"; D248 holds a reading too, and D258's were confirmed by the owner. `GameDesign.md:7` is as quoted. "Six" is Seat 8's "at least six". Rewording: "54 are marked stale by the inventory's own inference, five of them only in what they wait for, and 35 are answered in place".

**F2-27.** The costs of 2,400 to 12,400 and the twelve ambiguities are Seat 8's table: taken from the seat, not re-run. M, re-ran measure 1: four of seven exceed 25,000 by bytes / 4 (52,959, 52,864, 36,225, 25,841). Not checked with a tokenizer; `Interface.md` passes by 841. The 28% holds: 25,841 + 19,368 + `MvpPlan.md` 4 to 12, which I measure at 9,815, is 55,024 of 193,636. J: it counts all of `Interface.md` as retired, though `Interface.md:13` keeps its rules and `UIDesignSystem.md:5` names it the authority for words, size classes and the map. `AGENTS.md` and `CLAUDE.md` name neither file (`grep`, no line). Rewording: "28% is `Interface.md`, `Tutorial.md` and `MvpPlan.md` 4 to 12, parts of which still bind"; say the costs are one seat's single reading.

**F2-28.** M: measure 10 re-ran. 13 merges have rows added on both sides; in none did two rows take one number; 8 merge messages list a conflict in `GameDesign.md`, a floor. `52ced38` renames ADR-053 to ADR-054 across four files (`git show --stat`). 1,485 re-ran: tracked `.cpp`, `.h` and `.py` outside `Design/Reviews/`, pattern `\bD[0-9]{1,3}\b`. D208 re-ran: none of the 54 later rows and no line of ADR-055 to ADR-071 says "Operations"; five rows (D221, D235, D259, D261, D262) and 20 ADR lines say "rail". 198,586 of 620,783 is 32.0% (bytes / 4, this review left out). 32 rows rewritten holds (measure 8). The clone is shallow, from 7 December. J: "sessions collide" means text conflicts and one ADR number; no D number has collided in the history that can be read.

**The crash.** Holds. M: `Model.py --stage b --visits` on a copy stops with `KeyError: 'plan'` at `Model.py:888`; `StageB.py:31` fills the table only when imported.

**The README.** Holds. D: `Tools/ScreenPreview/README.md:60` ("as the default launch opens on it") against `GameApp/Client.cpp:421-429`, where the launch shows the system screen.

**The two shots.** Holds. M: `run_shots.log:19` and `:47` say "(a tap found no text)"; my run of the phone shot ended `no text "A derelict near Marrow" on screen`, exit 1; the scenario offers "A survey find near Marrow". These are `base-*` shots: the developer's view, not the player's screen.

**ADR-027.** Holds in part. M: ten citations on nine lines, and no file among 70. D: the number is reserved on record: `MvpPlan.md:884`, "Reserved for the tutorial's engineering choices, and not yet written", on hold by D87; also ADR-030, line 5. Rewording: "ADR-027 is reserved for the held tutorial, cited ten times and unwritten".

## For the leader

**Figures that are wrong, and their right values.**
- F2-14: research ends on days **21 to 26**, not 19 to 26.
- F2-14: `Tuning.h:567-578` gives launch days 3, 9 and 24. "Lands on day 26" is D213's.
- F2-16: the 493 to 616 is not a loss for absence. It is 0 at day 28 and at most 6 at day 56. Absence loses 0 to 22 (Seat 2).
- F2-22: 2,095 is the middle of three rows. 37 of the 58, not 58, are named in no body.
- F2-24: nine disagreements and one incomplete statement, not ten.
- F2-26: 54 is a count of inferences, five of them still open questions. "Six" is "at least six".
- F2-19: D34 says "ordinary state".
- F2-20: the 240 degrees is Seat 4's J, listed as D.

**What the seats' files do not say.**
- F2-15, "a scratch copy of the model with `--absent`": Seat 2's model copy is unchanged; the flag is its probe's.
- F2-14, 31 of 32: Seat 7 says "a home moon".
- F2-17, the title: no seat says the first statement decides nothing; Seat 5 says light delay. Question 18 is not "whether light delay changes decisions".
- F2-24, "orders the engineering sources only": Seat 8 adds the design authority.
- F2-16: Seat 1 measured no absence; the list joins its figure to Seat 7's "loss for absence".
- F2-14 and F2-16 drop Seats 1 and 5's caveat that the extended model keeps B's player.

**Decisions the list must name.**
- F2-14: D109, D115, D120, D143, D144, D150, D161, D183, D212.
- F2-15: D150, D213, D11, D12.
- F2-17: D144, D145.
- F2-18: D135, D145, D167.
- F2-19: D47, and risk 5.

**Not checked.** Claims about other games; token counts by a tokenizer (the log's one read; "four of seven"); the five questions' costs; the phone with Operations folded; motion on a device; the sack in the build, which was read in `Governor.cpp` and measured in the model only.
