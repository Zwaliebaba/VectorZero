# The documents' measures

Measured on 14 December 2026 at commit `5cc6416` (`git rev-parse --short HEAD`); between `fc2d9ac`, where the review began, and that commit nothing changed outside `Design/Reviews/2026-12-14/`, which every measure leaves out.

How to read this file:
- Every table, and every sentence that begins with a count, is printed by `measures.py`, which is reproduced whole under Scripts. The tables are its output, unchanged.
- A passage headed **Reading** is mine, from reading lines the script listed. It is not measured.
- Tokens are bytes divided by 4. No tokenizer was run.
- No figure here says what it means for the design, and nothing here proposes a change.

## 1. Size

| File or folder | Files | Bytes | Lines | Tokens (bytes / 4) | Longest line (chars) |
|---|---|---|---|---|---|
| Design/GameDesign.md | 1 | 211458 | 1235 | 52864 | 2522 |
| Design/Interface.md | 1 | 103363 | 839 | 25841 | 1452 |
| Design/Mockups/Overhaul/README.md | 1 | 6332 | 77 | 1583 | 500 |
| Design/Mockups/README.md | 1 | 1964 | 24 | 491 | 206 |
| Design/Mockups/UIReview/README.md | 1 | 1173 | 15 | 293 | 384 |
| Design/MvpPlan.md | 1 | 144899 | 943 | 36225 | 2405 |
| Design/Overhaul.md | 1 | 211837 | 2483 | 52959 | 1706 |
| Design/Playtests/Rules1-Checks.md | 1 | 86925 | 725 | 21731 | 1295 |
| Design/Playtests/Rules1-Checks/BuyOffRerun-Compare.md | 1 | 6786 | 90 | 1696 | 465 |
| Design/Playtests/Rules1-Checks/BuyOffRerun-Summary.md | 1 | 14529 | 191 | 3632 | 538 |
| Design/Playtests/Rules1-Checks/Rerun-Compare.md | 1 | 6708 | 90 | 1677 | 465 |
| Design/Playtests/Rules1-Checks/Rerun-Summary.md | 1 | 13537 | 180 | 3384 | 455 |
| Design/Playtests/SystemMapHardware.md | 1 | 3597 | 30 | 899 | 419 |
| Design/Tutorial.md | 1 | 77470 | 788 | 19368 | 729 |
| Design/UIDesignSystem.md | 1 | 17284 | 301 | 4321 | 560 |
| Design/UIImprovementReview.md | 1 | 8235 | 100 | 2059 | 353 |
| Design/ADR/ (folder) | 70 | 772690 | 7512 | 193172 | 1556 |
| Design/Reviews/2026-12-04/ (folder) | 25 | 794345 | 6129 | 198586 | 1526 |

| Total | Files | Bytes | Lines | Tokens (bytes / 4) | Longest line (chars) |
|---|---|---|---|---|---|
| Design/ Markdown, with Reviews/2026-12-04/ | 111 | 2483132 | 21752 | 620783 | 2522 |
| Design/ Markdown, without Reviews/ | 86 | 1688787 | 15623 | 422197 | 2522 |
| the seven documents at the top of Design/ | 7 | 774546 | 6689 | 193636 | 2522 |

| Ten largest files | Bytes | Lines | Tokens (bytes / 4) | Longest line (chars) |
|---|---|---|---|---|
| Design/Overhaul.md | 211837 | 2483 | 52959 | 1706 |
| Design/GameDesign.md | 211458 | 1235 | 52864 | 2522 |
| Design/Reviews/2026-12-04/ConsolidatedReview.md | 180522 | 1315 | 45130 | 1134 |
| Design/MvpPlan.md | 144899 | 943 | 36225 | 2405 |
| Design/Interface.md | 103363 | 839 | 25841 | 1452 |
| Design/Playtests/Rules1-Checks.md | 86925 | 725 | 21731 | 1295 |
| Design/Tutorial.md | 77470 | 788 | 19368 | 729 |
| Design/Reviews/2026-12-04/AgentReviews/Agent07-UxHumanFactors.md | 54137 | 522 | 13534 | 1404 |
| Design/ADR/ADR-006-The-Save-Format.md | 50708 | 466 | 12677 | 961 |
| Design/Reviews/2026-12-04/AgentReviews/Agent06-MilitaryDoctrine.md | 43245 | 391 | 10811 | 1526 |

Files under Design/ that are not Markdown (not sized above): 22, 11017740 bytes.

**Measured by:** `python3 measures.py 1` (function `m1`). Bytes are the file's size; lines are counted without their line ends; a line's length is in characters, not bytes; tokens are bytes divided by 4 and rounded.

**Not measured:** tokens by a tokenizer (bytes / 4 is an estimate). The 22 files under `Design/` that are not Markdown (pictures, the mockup's sources) are counted in bytes only. `Design/Reviews/2026-12-14/`, the review in progress, is left out of every measure in this file.

## 2. The decision log's rows

| Measure | Whole row (chars) | Decision cell only (chars) |
|---|---|---|
| rows | 262 | 262 |
| median | 258 | 234.5 |
| mean | 337.4 | 313.8 |
| 90th percentile (nearest rank) | 624 | 600 |
| longest | 2522 | 2498 |
| rows over 600 | 29 | 26 |
| rows over 1,500 | 3 | 3 |
| all rows together | 88399 | 82219 |

Numbers run D1 to D262; missing from the sequence: none; repeated: none; out of order: none.

Section 12 is lines 944 to 1209 of GameDesign.md: 88748 bytes, 22187 tokens (bytes / 4), 42.0% of the file's bytes.

| Date | Rows | First | Last | Median row (chars) | Longest row (chars) | Sum (chars) |
|---|---|---|---|---|---|---|
| 2026-12-03 | 32 | D1 | D32 | 108 | 283 | 3704 |
| 2026-12-04 | 25 | D33 | D57 | 164 | 492 | 4859 |
| 2026-12-05 | 6 | D58 | D63 | 381 | 637 | 2446 |
| 2026-12-06 | 14 | D64 | D77 | 286.5 | 710 | 5219 |
| 2026-12-07 | 105 | D78 | D182 | 236 | 660 | 27600 |
| 2026-12-08 | 20 | D183 | D202 | 510 | 976 | 10397 |
| 2026-12-09 | 17 | D203 | D219 | 478 | 1412 | 9013 |
| 2026-12-10 | 20 | D220 | D239 | 378 | 1154 | 8916 |
| 2026-12-11 | 20 | D240 | D259 | 383 | 1836 | 10971 |
| 2026-12-12 | 3 | D260 | D262 | 2095 | 2522 | 5274 |

| Ten longest rows | Date | Chars | GameDesign.md line |
|---|---|---|---|
| D262 | 2026-12-12 | 2522 | 1209 |
| D261 | 2026-12-12 | 2095 | 1208 |
| D241 | 2026-12-11 | 1836 | 1188 |
| D240 | 2026-12-11 | 1440 | 1187 |
| D219 | 2026-12-09 | 1412 | 1166 |
| D237 | 2026-12-10 | 1154 | 1184 |
| D203 | 2026-12-09 | 985 | 1150 |
| D199 | 2026-12-08 | 976 | 1146 |
| D201 | 2026-12-08 | 934 | 1148 |
| D258 | 2026-12-11 | 897 | 1205 |

**Measured by:** `python3 measures.py 2` (function `m2`). A row is a line of `Design/GameDesign.md` of the form `| D<n> | YYYY-MM-DD | text |`. "Whole row" is the line's length in characters; "decision cell only" is the third cell. The date is the row's own date cell, not a commit's.

## 3. Where a decision is stated

| File | "**Decided (...)" statements | Decisions they name |
|---|---|---|
| Design/GameDesign.md | 69 | 66 |
| Design/Interface.md | 1 | 1 |
| Design/MvpPlan.md | 1 | 1 |
| Design/Overhaul.md | 126 | 126 |
| Design/Tutorial.md | 6 | 6 |

| Band | Decisions | With a "**Decided (...)" statement outside the log | In the log only | Log only, share |
|---|---|---|---|---|
| D1 to D262 | 262 | 192 | 70 | 27% |
| D1 to D77 | 77 | 66 | 11 | 14% |
| D78 to D204 | 127 | 126 | 1 | 1% |
| D205 to D262 | 58 | 0 | 58 | 100% |

| Stated in | Decisions |
|---|---|
| Overhaul.md | 125 |
| GameDesign.md | 59 |
| GameDesign.md, Tutorial.md | 6 |
| GameDesign.md, Interface.md | 1 |
| MvpPlan.md, Overhaul.md | 1 |

Decisions with a statement in more than one file: 8 (D60, D66, D67, D68, D69, D71, D72, D124).

Statements naming a number that is not a row of the log: none.

Of the 70 in the log only: 2 are named by a looser form (`**Decided with D<n>`, `**Decided on <date> (D<n>)`, `**Decided for it (D<n>, ...)`): D31, D236; a further 6 are named by an `**Amended ...` or `**Superseded ...` marker: D219, D220, D227, D228, D230, D262.

Of the 70 in the log only, 25 are named in a heading outside the log, ranges expanded (as "### 2.19 ... (D219 to D236)"): D64, D65, D208, D209, D210, D219, D220, D221, D222, D223, D224, D225, D226, D227, D228, D229, D230, D231, D232, D233, D234, D235, D236, D238, D262.

Cited nowhere under Design/ outside the log (Reviews/ left out): 0 (none). Cited only as the inside of a range such as "D78 to D184", never by their own number: 2 (D234, D235).

Of the 70 decisions with no "**Decided (...)" statement, 42 are cited by number in a tracked file outside Design/ (code, tests, tools, AGENTS.md).

The decisions in the log only. After each, in brackets, the lines outside the log that cite it by number (Design/ without Reviews/):

- D1 to D77 (11): D29 [2], D31 [9], D35 [3], D61 [9], D62 [2], D63 [16], D64 [7], D65 [5], D75 [10], D76 [8], D77 [9].
- D78 to D204 (1): D188 [4].
- D205 to D262 (58): D205 [2], D206 [7], D207 [5], D208 [2], D209 [2], D210 [8], D211 [4], D212 [9], D213 [7], D214 [9], D215 [6], D216 [8], D217 [10], D218 [1], D219 [20], D220 [10], D221 [9], D222 [2], D223 [9], D224 [3], D225 [12], D226 [10], D227 [3], D228 [5], D229 [3], D230 [3], D231 [6], D232 [6], D233 [1], D234 [0], D235 [0], D236 [17], D237 [6], D238 [2], D239 [3], D240 [3], D241 [5], D242 [5], D243 [13], D244 [5], D245 [3], D246 [3], D247 [4], D248 [6], D249 [4], D250 [5], D251 [4], D252 [4], D253 [1], D254 [3], D255 [2], D256 [3], D257 [1], D258 [1], D259 [3], D260 [3], D261 [2], D262 [13].

| In the log only and cited on at most one line outside it | Citing lines | Where |
|---|---|---|
| D218 | 1 | Interface.md |
| D233 | 1 | Overhaul.md |
| D234 | 0 | inside a range only |
| D235 | 0 | inside a range only |
| D253 | 1 | ADR-070 |
| D257 | 1 | ADR-066 |
| D258 | 1 | ADR-038 |

| Of the 70 in the log only, cited by number in | Decisions |
|---|---|
| an ADR | 58 |
| GameDesign.md, outside the log | 6 |
| Overhaul.md | 29 |
| MvpPlan.md | 37 |
| Interface.md | 5 |
| an ADR and no other file | 6 |
| none of the seven documents at the top of Design/ | 11 |

**Measured by:** `python3 measures.py 3` (function `m3`). A statement is the text `**Decided (` and the bracket that follows it; every D number in the bracket counts, and a range is expanded. "Outside the log" is every `.md` file under `Design/` except `Reviews/`, and `GameDesign.md` without the lines of section 12. A citing line is a line that holds the decision's own number (`D<n>` not preceded by `#` or a letter or digit, so that `#D36767` and `D3D12` do not count).

**Not measured:** whether a decision is stated in the prose in some other form. The script looks for three other forms only (a looser "Decided", an "Amended" or "Superseded" marker, a heading that names the number) and reports them above; a decision given as an item of a list under a heading such as "Decided by the owner (D219)", or cited in brackets after a rule, is counted as cited and not as stated. Whether a statement's words agree with its row in the log was not compared.

## 4. References that do not resolve

**(a) D numbers.** Distinct D numbers cited under Design/ (Reviews/ left out), in AGENTS.md and in CLAUDE.md, ranges expanded: 262. Rows in the log: 262. Cited and not a row of the log: 0.

**(b) Paths.**

| Tier | Strings taken for paths | Citations not found in the tree | Distinct paths not found | Found only if letter case is ignored |
|---|---|---|---|---|
| 1 | 274 | 41 | 32 | 0 |
| 2 | 757 | 120 | 68 | 0 |

| Tier 1, not found, once in the clone's history | Citations | Tracked files outside Design/ that hold the string | A file of that name elsewhere in the tree | Cited at |
|---|---|---|---|---|
| `D200/slice4/` | 1 | 0 | - | Design/Mockups/README.md:23 |
| `Design/Mockups/Overhaul/outpost-desktop.png` | 2 | 0 | - | Design/ADR/ADR-041-The-Outposts-Look-And-The-Planet-Shader.md:3; Design/Overhaul.md:750 |
| `Design/Mockups/Overhaul/system-map-desktop.png` | 2 | 0 | - | Design/ADR/ADR-040-The-System-Maps-Look.md:3; Design/Overhaul.md:690 |
| `Design/Playtests/RedesignReview1.md` | 2 | 0 | - | Design/ADR/ADR-024-The-Briefing-Screen.md:39; Design/Tutorial.md:623 |
| `GameApp/MapScreen.cpp` | 1 | 0 | - | Design/Tutorial.md:632 |
| `GameApp/OrderComposer.cpp` | 1 | 0 | - | Design/Tutorial.md:627 |
| `Mockups/CommandDashboard/` | 2 | 0 | - | Design/Interface.md:15, 817 |
| `Mockups/Redesign/` | 2 | 0 | - | Design/Interface.md:19, 757 |
| `Mockups/Redesign/briefing-decision-desktop.png` | 1 | 0 | - | Design/Interface.md:404 |
| `Mockups/Redesign/briefing-decision-phone.png` | 2 | 0 | - | Design/Interface.md:268, 401 |
| `Mockups/Redesign/briefing-decision-tablet.png` | 1 | 0 | - | Design/Interface.md:403 |
| `Mockups/Redesign/briefing-quiet-desktop.png` | 1 | 0 | - | Design/Interface.md:404 |
| `Mockups/Redesign/briefing-quiet-phone.png` | 1 | 0 | - | Design/Interface.md:401 |
| `Mockups/Redesign/briefing-quiet-tablet.png` | 1 | 0 | - | Design/Interface.md:403 |
| `Mockups/Redesign/coming-desktop.png` | 1 | 0 | - | Design/Interface.md:481 |
| `Mockups/Redesign/coming-phone.png` | 1 | 0 | - | Design/Interface.md:481 |
| `Mockups/Redesign/map-desktop.png` | 1 | 0 | - | Design/Interface.md:548 |
| `Mockups/Redesign/map-phone.png` | 1 | 0 | - | Design/Interface.md:548 |
| `Mockups/Redesign/regions-desktop.png` | 1 | 0 | - | Design/Interface.md:455 |
| `Mockups/Redesign/regions-phone.png` | 1 | 0 | - | Design/Interface.md:453 |
| `Mockups/Redesign/standing-orders-desktop.png` | 1 | 0 | - | Design/Interface.md:455 |
| `Mockups/Redesign/standing-orders-phone.png` | 1 | 0 | - | Design/Interface.md:453 |
| `Mockups/Tutorial/` | 1 | 0 | - | Design/Tutorial.md:750 |
| `Mockups/Tutorial/drill/` | 2 | 0 | - | Design/Tutorial.md:25, 767 |
| `Mockups/Tutorial/drill/desktop-step6.png` | 1 | 0 | - | Design/Tutorial.md:85 |
| `Mockups/Tutorial/drill/desktop-step7.png` | 1 | 0 | - | Design/Tutorial.md:86 |
| `Mockups/Tutorial/drill/phone-step4.png` | 1 | 0 | - | Design/Tutorial.md:83 |

Tier 1, not found, once in the clone's history: 27 distinct paths, 34 citations; 0 of the paths are held as a string by some tracked file outside Design/.

| Tier 1, not found, never in the clone's history | Citations | Tracked files outside Design/ that hold the string | A file of that name elsewhere in the tree | Cited at |
|---|---|---|---|---|
| `Design/Mockups/D200/1` | 1 | 0 | - | Design/ADR/ADR-052-The-Maps-Art-Pass.md:3 |
| `Design/Mockups/D200/1.png` | 2 | 0 | - | Design/GameDesign.md:1170; Design/Overhaul.md:1893 |
| `Design/Playtests/FirstTime1-Log.md` | 1 | 0 | - | Design/MvpPlan.md:479 |
| `Design/Playtests/Playtest1-Log.md` | 1 | 0 | - | Design/MvpPlan.md:557 |
| `Tools/ScreenPreview/BuildNative.ps1` | 2 | 0 | - | Design/ADR/ADR-039-Ci-Runs-What-A-Change-Needs.md:106, 127 |

Tier 1, not found, never in the clone's history: 5 distinct paths, 7 citations; 0 of the paths are held as a string by some tracked file outside Design/.

| Tier 2, not found, once in the clone's history | Citations | Tracked files outside Design/ that hold the string | A file of that name elsewhere in the tree | Cited at |
|---|---|---|---|---|
| `briefing-decision-phone.png` | 1 | 0 | - | Design/Interface.md:762 |
| `briefing-phone.png` | 1 | 0 | - | Design/Interface.md:761 |
| `briefing-quiet-phone.png` | 1 | 0 | - | Design/Interface.md:763 |
| `BriefingScreen.cpp` | 1 | 0 | - | Design/Tutorial.md:629 |
| `ch1-desktop.png` | 1 | 0 | - | Design/Tutorial.md:760 |
| `ch1-phone.png` | 1 | 0 | - | Design/Tutorial.md:760 |
| `ch2-desktop.png` | 1 | 0 | - | Design/Tutorial.md:761 |
| `ch2-phone.png` | 1 | 0 | - | Design/Tutorial.md:761 |
| `ch3-desktop.png` | 1 | 0 | - | Design/Tutorial.md:763 |
| `ch3-phone.png` | 1 | 0 | - | Design/Tutorial.md:763 |
| `ch4-desktop.png` | 1 | 0 | - | Design/Tutorial.md:764 |
| `ch4-phone.png` | 1 | 0 | - | Design/Tutorial.md:764 |
| `ch5-desktop.png` | 1 | 0 | - | Design/Tutorial.md:765 |
| `ch5-phone.png` | 1 | 0 | - | Design/Tutorial.md:765 |
| `coming-desktop.png` | 1 | 0 | - | Design/Interface.md:766 |
| `coming-phone.png` | 1 | 0 | - | Design/Interface.md:766 |
| `CommandDashboard/` | 1 | 0 | - | Design/Mockups/README.md:21 |
| `D201/` | 1 | 11 | - | Design/Mockups/README.md:22 |
| `drill-step4-desktop.png` | 1 | 0 | - | Design/Interface.md:769 |
| `drill-step4-phone.png` | 1 | 0 | - | Design/Interface.md:769 |
| `drill-step7-desktop.png` | 1 | 0 | - | Design/Interface.md:770 |
| `drill-step7-phone.png` | 1 | 0 | - | Design/Interface.md:770 |
| `failure-desktop.png` | 1 | 0 | - | Design/Tutorial.md:762 |
| `failure-phone.png` | 1 | 0 | - | Design/Tutorial.md:762 |
| `map-desktop.png` | 1 | 0 | - | Design/Interface.md:768 |
| `map-phone.png` | 1 | 0 | - | Design/Interface.md:767 |
| `MapScreen.cpp` | 2 | 0 | - | Design/ADR/ADR-017-The-Map-View.md:119; Design/ADR/ADR-021-The-Tilted-Map.md:101 |
| `MapScreen.h` | 2 | 0 | - | Design/ADR/ADR-043-The-Star-And-Its-Light.md:151, 174 |
| `Previews/` | 1 | 0 | - | Design/Mockups/README.md:20 |
| `Redesign/` | 1 | 0 | - | Design/Mockups/README.md:18 |
| `regions-desktop.png` | 1 | 0 | - | Design/Interface.md:764 |
| `regions-phone.png` | 1 | 0 | - | Design/Interface.md:764 |
| `slice4/` | 2 | 0 | - | Design/Overhaul.md:1893, 2165 |
| `standing-orders-desktop.png` | 1 | 0 | - | Design/Interface.md:765 |
| `standing-orders-phone.png` | 1 | 0 | - | Design/Interface.md:765 |

Tier 2, not found, once in the clone's history: 35 distinct paths, 38 citations; 1 of the paths are held as a string by some tracked file outside Design/.

| Tier 2, not found, never in the clone's history | Citations | Tracked files outside Design/ that hold the string | A file of that name elsewhere in the tree | Cited at |
|---|---|---|---|---|
| `4.png` | 3 | 0 | - | Design/GameDesign.md:1170; Design/Overhaul.md:1893, 2164 |
| `ARM64/` | 1 | 24 | - | AGENTS.md:172 |
| `Choices.csv` | 13 | 12 | - | Design/ADR/ADR-006-The-Save-Format.md:446; Design/ADR/ADR-014-Raid-Plans-And-Run-Logs.md:129, 159; Design/ADR/ADR-016-Seat-Screens-And-The-Run-Host.md:143; Design/ADR/ADR-019-Restoring-Runs-And-Filling-The-Logs.md:10, 34, 43; Design/ADR/ADR-038-The-Logs-G0-Reads.md:123; Design/ADR/ADR-055-The-Colony.md:45; Design/MvpPlan.md:44, 321, 462, 801 |
| `CompiledShader/` | 1 | 7 | - | Design/MvpPlan.md:389 |
| `CompiledShader/PlanetPS.h` | 1 | 1 | - | Design/ADR/ADR-041-The-Outposts-Look-And-The-Planet-Shader.md:33 |
| `CompiledShader/StarPS.h` | 1 | 1 | - | Design/ADR/ADR-043-The-Star-And-Its-Light.md:25 |
| `D200/1.png` | 1 | 0 | - | Design/Overhaul.md:2164 |
| `d3d12.h` | 1 | 9 | - | AGENTS.md:252 |
| `d3dx12.h` | 1 | 1 | - | AGENTS.md:252 |
| `DirectXMath.h` | 1 | 0 | - | AGENTS.md:252 |
| `Drill.txt` | 10 | 0 | - | Design/ADR/ADR-023-The-Drills-Own-Run.md:25, 27, 41; Design/Interface.md:624; Design/MvpPlan.md:489; Design/Tutorial.md:543, 549 (x2), 611 (x2) |
| `dxgi1_6.h` | 1 | 5 | - | AGENTS.md:252 |
| `Engine/Shader/ShapeVS.hlsl` | 1 | 0 | `NeuronClient/Shader/ShapeVS.hlsl` | Design/MvpPlan.md:327 |
| `Engine/Shader/TextVS.hlsl` | 1 | 0 | `NeuronClient/Shader/TextVS.hlsl` | Design/MvpPlan.md:328 |
| `framework.h` | 1 | 1 | - | AGENTS.md:68 |
| `Hints.txt` | 4 | 1 | - | Design/ADR/ADR-024-The-Briefing-Screen.md:17; Design/ADR/ADR-042-The-Chamberlains-Hints.md:17, 40; Design/Tutorial.md:543 |
| `include/` | 1 | 421 | - | AGENTS.md:157 |
| `MapUse.csv` | 3 | 5 | - | Design/ADR/ADR-051-Detail-By-Approach.md:55; Design/MvpPlan.md:814; Design/Overhaul.md:2040 |
| `packages/` | 1 | 46 | - | AGENTS.md:170 |
| `PascalCase.cpp` | 1 | 0 | - | AGENTS.md:40 |
| `pix3.h` | 12 | 2 | - | Design/ADR/ADR-046-WinPixEventRuntime.md:44 (x2), 47, 48 (x2), 54 (x3), 66, 71, 78, 84 |
| `Resource.h` | 1 | 2 | - | AGENTS.md:68 |
| `Simulation/Tuning.h` | 1 | 0 | `CommonLogic/Tuning.h` | Design/MvpPlan.md:379 |
| `SkScalerContext_win_dw.cpp` | 1 | 0 | - | Design/ADR/ADR-007-Text-Through-DirectWrite-And-A-Glyph-Atlas.md:29 |
| `SwapChainTarget.cpp` | 1 | 0 | - | AGENTS.md:40 |
| `targetver.h` | 1 | 1 | - | AGENTS.md:68 |
| `TutorialProgress.txt` | 4 | 0 | - | Design/Tutorial.md:543, 549, 611, 656 |
| `TutorialText.txt` | 3 | 0 | - | Design/Tutorial.md:612, 614, 656 |
| `Visits-old-2.csv` | 1 | 3 | - | Design/ADR/ADR-038-The-Logs-G0-Reads.md:135 |
| `Visits-old.csv` | 4 | 5 | - | Design/ADR/ADR-038-The-Logs-G0-Reads.md:135, 137; Design/GameDesign.md:1185; Design/MvpPlan.md:76 |
| `winrt/` | 3 | 2 | - | Design/ADR/ADR-028-CppWinRT.md:23, 39; Design/ADR/ADR-048-The-Layout-Follows-How-The-Machine-Is-Used.md:39 |
| `wrl/client.h` | 1 | 8 | - | AGENTS.md:252 |
| `x64/` | 1 | 28 | - | AGENTS.md:172 |

Tier 2, not found, never in the clone's history: 33 distinct paths, 82 citations; 21 of the paths are held as a string by some tracked file outside Design/.

| Citing file | Tier 1 not found | Tier 2 not found |
|---|---|---|
| Design/Interface.md | 19 | 16 |
| Design/Tutorial.md | 9 | 26 |
| Design/Overhaul.md | 3 | 6 |
| Design/MvpPlan.md | 2 | 11 |
| Design/ADR/ADR-039-Ci-Runs-What-A-Change-Needs.md | 2 | 0 |
| Design/Mockups/README.md | 1 | 4 |
| Design/GameDesign.md | 1 | 2 |
| Design/ADR/ADR-024-The-Briefing-Screen.md | 1 | 1 |
| Design/ADR/ADR-041-The-Outposts-Look-And-The-Planet-Shader.md | 1 | 1 |
| Design/ADR/ADR-040-The-System-Maps-Look.md | 1 | 0 |
| Design/ADR/ADR-052-The-Maps-Art-Pass.md | 1 | 0 |
| AGENTS.md | 0 | 14 |
| Design/ADR/ADR-046-WinPixEventRuntime.md | 0 | 12 |
| Design/ADR/ADR-038-The-Logs-G0-Reads.md | 0 | 4 |
| Design/ADR/ADR-019-Restoring-Runs-And-Filling-The-Logs.md | 0 | 3 |
| Design/ADR/ADR-023-The-Drills-Own-Run.md | 0 | 3 |
| Design/ADR/ADR-043-The-Star-And-Its-Light.md | 0 | 3 |
| Design/ADR/ADR-014-Raid-Plans-And-Run-Logs.md | 0 | 2 |
| Design/ADR/ADR-028-CppWinRT.md | 0 | 2 |
| Design/ADR/ADR-042-The-Chamberlains-Hints.md | 0 | 2 |
| Design/ADR/ADR-006-The-Save-Format.md | 0 | 1 |
| Design/ADR/ADR-007-Text-Through-DirectWrite-And-A-Glyph-Atlas.md | 0 | 1 |
| Design/ADR/ADR-016-Seat-Screens-And-The-Run-Host.md | 0 | 1 |
| Design/ADR/ADR-017-The-Map-View.md | 0 | 1 |
| Design/ADR/ADR-021-The-Tilted-Map.md | 0 | 1 |
| Design/ADR/ADR-048-The-Layout-Follows-How-The-Machine-Is-Used.md | 0 | 1 |
| Design/ADR/ADR-051-Detail-By-Approach.md | 0 | 1 |
| Design/ADR/ADR-055-The-Colony.md | 0 | 1 |

**(c) ADR numbers.** ADR files: 70. Distinct ADR numbers cited (ranges expanded): 71. Cited with no file: 1.

| ADR | Citations | Citing lines that say "reserve" | Cited at |
|---|---|---|---|
| ADR-027 | 10 | 3 | Design/ADR/ADR-028-CppWinRT.md:5; Design/ADR/ADR-030-The-Base-View-And-The-Rail.md:5; Design/MvpPlan.md:489 (x2), 884; Design/Tutorial.md:612, 648, 653, 659, 786 |

ADR files whose number is cited in none of those documents: none.

**(d) Section numbers cited with their file** (not asked for; as "`Overhaul.md` 2.19", "Interface.md 16", "MvpPlan 15"). Citations: 285. With no heading of that number in that file: 1.

| Cited at | As written |
|---|---|
| Design/Tutorial.md:631 | `Interface.md` 13.1 |

**How a string was taken for a path.** The script reads `AGENTS.md`, `CLAUDE.md` and every `.md` under `Design/` except `Reviews/`, outside fenced code blocks.
- **Tier 1** is a Markdown link whose target has no scheme and is not only an anchor, or a backticked string that holds a slash and whose first folder is a top-level folder of the repository, or a folder beside the citing file, or a folder in `Design/`.
- **Tier 2** is any other backticked string that ends in a file extension some tracked file has, or a single folder name with a closing slash.
- A string with a space, a wildcard, a placeholder (`<`, `{`), an operator, `::` or `...` is not taken for a path. A trailing `:<line>` is dropped.
- A path **resolves** if it exists from the repository root, from the citing file's folder or from `Design/`; or if it has no extension and a file of that name with any extension exists (`GameLogic/ScaleLoads`); or if it is one name that some tracked file or folder bears; or if it is the tail of a tracked path. Letter case counts.
- "Once in the clone's history" means `git log --all --full-history` finds the path, or a path that ends with it, in some commit of this clone.

**Reading (mine, not the script's), of the tier 2 paths never in the clone's history.** Tier 2 is where the false positives are. By what the citing lines say:
- files the game writes at run time, not files of the tree: `Choices.csv`, `Drill.txt`, `Hints.txt`, `MapUse.csv`, `TutorialProgress.txt`, `TutorialText.txt`, `Visits-old.csv`, `Visits-old-2.csv`;
- headers of the Windows SDK or of a package: `d3d12.h`, `d3dx12.h`, `DirectXMath.h`, `dxgi1_6.h`, `pix3.h`, `wrl/client.h`, `winrt/`;
- folders that `AGENTS.md` names in order to say they are not committed or not used: `ARM64/`, `x64/`, `packages/`, `include/`; and the build's output folder `CompiledShader/` with two files in it;
- names given as examples or as allowed exceptions in `AGENTS.md`: `PascalCase.cpp`, `SwapChainTarget.cpp`, `framework.h`, `targetver.h`, `Resource.h`;
- a file of another project: `SkScalerContext_win_dw.cpp`;
- a short form of a file that has a longer name: `4.png`, `D200/1.png` (and, in tier 1, `Design/Mockups/D200/1.png` and `Design/Mockups/D200/1`), where the folder holds `1-full-system-desktop.png` to `4-hollin-group-phone.png`;
- a path under a folder name the tree does not have, where a file of that name stands elsewhere: `Engine/Shader/ShapeVS.hlsl`, `Engine/Shader/TextVS.hlsl`, `Simulation/Tuning.h`.

Of the five tier 1 paths never in the clone's history, `Design/Playtests/FirstTime1-Log.md` and `Design/Playtests/Playtest1-Log.md` are named by `MvpPlan.md` as files a task is to write, and `Tools/ScreenPreview/BuildNative.ps1` is named by ADR-039, which says at line 127 that the owner decided to remove it.

**Reading, of (d).** `Interface.md` has a section 13 with a numbered list and no heading 13.1.

**Measured by:** `python3 measures.py 4` (functions `m4`, `m4d`, `as_path`, `resolve`, `in_history`).

**Not measured:** paths inside fenced code blocks; paths that hold a space, a wildcard or a placeholder; a section number cited without its file's name (as "(2.19)" or "section 4"); whether a D number, an ADR or a section that does resolve is the right one for what the sentence says.

## 5. Status paragraphs against the log

The log's last row is D262, dated 2026-12-12 (GameDesign.md:1209).

| Where | Range | Log's last row minus the range's end | Sentence (cut at 230 chars) |
|---|---|---|---|
| Design/ADR/ADR-037-The-System-Screen-And-The-Traders-Contact.md:3 | D175 to D178 | 84 | Amended by ADR-040: the map's confinement, the body sheet and the "System" button gave way to D175 to D178. |
| Design/ADR/ADR-040-The-System-Maps-Look.md:3 | D175 to D178 | 84 | The owner's mockup of the system map, `Design/Mockups/Overhaul/system-map-desktop.png`, as D175 to D178 decide it (`Overhaul.md` 2.15). |
| Design/ADR/ADR-041-The-Outposts-Look-And-The-Planet-Shader.md:3 | D179 to D182 | 80 | The owner's mockup of the Outpost tab, `Design/Mockups/Overhaul/outpost-desktop.png`, as D179 to D182 decide it (`Overhaul.md` 2.15). |
| Design/ADR/ADR-047-The-Design-System-And-The-Outposts-Command-Centre.md:3 | D206 to D210 | 52 | The universe is the interface." The design half is in the decision log as D206 to D210. |
| Design/ADR/ADR-049-The-Maps-Camera.md:3 | D219 to D221 | 41 | The owner's decisions D219 to D221. |
| Design/ADR/ADR-050-The-Continuous-Map-And-The-Handoff.md:3 | D219 to D225 | 37 | The owner's decisions D219 to D225. |
| Design/ADR/ADR-059-The-Governors-Requests.md:3 | D243 to D246 | 16 | The first part of SB.6, the temperament and the requests (D111, D114, D51), with the owner's rulings of 11 December 2026 (D243 to D246) and the leader's presets (D247). |
| Design/ADR/ADR-063-Leave-To-Found-And-Splint.md:3 | D243 to D245 | 17 | The last of SB.6's requests (D114, D160, D243 to D245): a colony's governor asks for leave to found on its group's second body, and on a grant founds there. |
| Design/ADR/ADR-070-Stage-B-Hints.md:3 | D252 to D254 | 8 | Status: accepted, 11 December 2026: the owner took the drafts and the model's figures as they stand (D252 to D254). |
| Design/GameDesign.md:13 | D78 to D205 | 57 | **The overhaul**, outpost first with a visual 4X interaction, is in [Overhaul.md](Overhaul.md) (D78 to D205); until it lands, Interface.md describes the screens as built. |
| Design/GameDesign.md:15 | D33 to D52 | 210 | Decisions D33 to D52 follow from that review, and D53 to D56 from the owner's answers to it. |
| Design/GameDesign.md:15 | D53 to D56 | 206 | Decisions D33 to D52 follow from that review, and D53 to D56 from the owner's answers to it. |
| Design/Mockups/README.md:8 | D206 to D210 | 52 | / D206 to D210, ADR-047 / |
| Design/Mockups/UIReview/README.md:3 | D206 to D210 | 52 | The Outpost tab before and after the UI review (`Design/UIImprovementReview.md`, ADR-047, D206 to D210). |
| Design/MvpPlan.md:3 | D30 to D32 | 230 | It turns the MVP proposal into work: `GameDesign.md` section 9 has the decisions behind it (D30 to D32, D36, D53), and `AGENTS.md` governs how every line of it is written. |
| Design/MvpPlan.md:11 | D206 to D210 | 52 | Since the pause, three pieces of presentation have landed, each ahead of G0 by the owner's decision: the 3D system view (D200, ADR-045, all five slices with D203 and D204), the UI review's design system and outpost (D206 to D21... |
| Design/MvpPlan.md:17 | D219 to D225 | 37 | **The continuous system map lands before G0** (D219 to D225, approved 10 December 2026). |
| Design/MvpPlan.md:38 | D175 to D178 | 84 | And, built after the pause began: the system map's look, #75 (D175 to D178, ADR-040), and the outpost's look, #76 (D179 to D182, ADR-041). |
| Design/MvpPlan.md:38 | D179 to D182 | 80 | And, built after the pause began: the system map's look, #75 (D175 to D178, ADR-040), and the outpost's look, #76 (D179 to D182, ADR-041). |
| Design/MvpPlan.md:41 | D212 to D217 | 45 | The owner set its open questions on its run on 9 December 2026 (D212 to D217): B runs to day 28, since the settler waits days for propellant and the colony is founded only between day 19 and day 23; the colony's raid is strengt... |
| Design/MvpPlan.md:49 | D243 to D247 | 15 | - SB.6, first part, the temperament and the requests (ADR-059, D243 to D247): a colony takes its governor's preset and a lookout at founding. |
| Design/MvpPlan.md:62 | D252 to D254 | 8 | - SB.11, accepted by the owner (ADR-070, D252 to D254): the chamberlain's hints for B's firsts. |
| Design/MvpPlan.md:71 | D168 to D174 | 88 | **The owner's readings**, which the work could not settle, were answered on 7 December 2026 as D168 to D174 (`Overhaul.md` 2.14), and the Whys of D164 to D166 were confirmed. |
| Design/MvpPlan.md:71 | D164 to D166 | 96 | **The owner's readings**, which the work could not settle, were answered on 7 December 2026 as D168 to D174 (`Overhaul.md` 2.14), and the Whys of D164 to D166 were confirmed. |
| Design/MvpPlan.md:74 | D175 to D178 | 84 | - **"You" on the system map (D169).** Built with the system map's look (D175 to D178, ADR-040): docked, a "You" badge on the base's label, or its group's when the group is drawn as one; undocked, its own mark. |
| Design/Overhaul.md:3 | D78 to D184 | 78 | `GameDesign.md` says what the game is, and its decision log carries every decision recorded here (D78 to D184); `Interface.md` says how today's screens look and read; `MvpPlan.md` says the order the build is made in. |
| Design/Overhaul.md:13 | D78 to D167 | 95 | **Status.** The owner started the design session on 7 December 2026 and answered its questions the same day (D78 to D167), the readings stage A left on the day it paused (D168 to D174), the look of the system map and the outpos... |
| Design/Overhaul.md:13 | D168 to D174 | 88 | **Status.** The owner started the design session on 7 December 2026 and answered its questions the same day (D78 to D167), the readings stage A left on the day it paused (D168 to D174), the look of the system map and the outpos... |
| Design/Overhaul.md:13 | D175 to D182 | 80 | **Status.** The owner started the design session on 7 December 2026 and answered its questions the same day (D78 to D167), the readings stage A left on the day it paused (D168 to D174), the look of the system map and the outpos... |
| Design/Overhaul.md:13 | D220 to D225 | 37 | On 9 December the owner made the system map one continuous view (D219), and on 10 December approved the design that implements it, 2.19 (D220 to D225), and answered what its build left open (D226 to D232); from a playtest of ma... |
| Design/Overhaul.md:13 | D226 to D232 | 30 | On 9 December the owner made the system map one continuous view (D219), and on 10 December approved the design that implements it, 2.19 (D220 to D225), and answered what its build left open (D226 to D232); from a playtest of ma... |
| Design/Overhaul.md:13 | D233 to D236 | 26 | On 9 December the owner made the system map one continuous view (D219), and on 10 December approved the design that implements it, 2.19 (D220 to D225), and answered what its build left open (D226 to D232); from a playtest of ma... |
| Design/Overhaul.md:15 | D168 to D174 | 88 | The owner's readings it listed are answered by D168 to D174 (2.14). |
| Design/Tutorial.md:5 | D66 to D74 | 188 | A design for the guided tutorial that replaces the drill of `Interface.md` 11 (`GameDesign.md` D66 to D74; MvpPlan S4.20). |
| Design/Tutorial.md:5 | D66 to D68 | 194 | The owner decided its direction (D66 to D68) and then answered all ten of its open questions, each as recommended (D69 to D74, and two engineering calls recorded in MvpPlan S4.20). |
| Design/Tutorial.md:5 | D69 to D74 | 188 | The owner decided its direction (D66 to D68) and then answered all ten of its open questions, each as recommended (D69 to D74, and two engineering calls recorded in MvpPlan S4.20). |
| Design/Tutorial.md:16 | D66 to D68 | 194 | The owner then answered four questions ahead of this design (6 December 2026), recorded as D66 to D68. |
| Design/UIDesignSystem.md:3 | D206 to D210 | 52 | The universe is the interface."** That direction and its decisions are D206 to D210. |
| Design/UIImprovementReview.md:13 | D206 to D210 | 52 | - the owner's decisions: D206 to D210; |

| Document | Head ends at line | Highest D in a range in its head | Highest D in a "**Decided (...)" statement in it | Highest D cited anywhere in it | Distinct D numbers it cites above the head's highest | Log's last row minus the head's highest |
|---|---|---|---|---|---|---|
| Design/ADR/ADR-037-The-System-Screen-And-The-Traders-Contact.md | 4 | D178 | - | D178 | 0 | 84 |
| Design/ADR/ADR-040-The-System-Maps-Look.md | 4 | D178 | - | D199 | 6 | 84 |
| Design/ADR/ADR-041-The-Outposts-Look-And-The-Planet-Shader.md | 4 | D182 | - | D205 | 6 | 80 |
| Design/ADR/ADR-047-The-Design-System-And-The-Outposts-Command-Centre.md | 4 | D210 | - | D210 | 0 | 52 |
| Design/ADR/ADR-049-The-Maps-Camera.md | 4 | D221 | - | D221 | 0 | 41 |
| Design/ADR/ADR-050-The-Continuous-Map-And-The-Handoff.md | 4 | D225 | - | D231 | 2 | 37 |
| Design/ADR/ADR-059-The-Governors-Requests.md | 4 | D246 | - | D247 | 1 | 16 |
| Design/ADR/ADR-063-Leave-To-Found-And-Splint.md | 4 | D245 | - | D252 | 2 | 17 |
| Design/ADR/ADR-070-Stage-B-Hints.md | 4 | D254 | - | D261 | 1 | 8 |
| Design/GameDesign.md | 16 | D205 | D74 | D205 | 0 | 57 |
| Design/Mockups/README.md | 11 | D210 | - | D223 | 2 | 52 |
| Design/Mockups/UIReview/README.md | 15 | D210 | - | D210 | 0 | 52 |
| Design/MvpPlan.md | 96 | D254 | D124 | D262 | 5 | 8 |
| Design/Overhaul.md | 18 | D236 | D204 | D262 | 4 | 26 |
| Design/Tutorial.md | 28 | D74 | D72 | D198 | 2 | 188 |
| Design/UIDesignSystem.md | 17 | D210 | - | D211 | 1 | 52 |
| Design/UIImprovementReview.md | 19 | D210 | - | D210 | 0 | 52 |

**Reading (mine, not the script's): which of those sentences say what a document covers.** The script lists every range of D numbers in a head; a "head" is what stands before the first `## ` heading, and `MvpPlan.md`'s `## Paused` section counts as head. Of its 39 rows I read these as saying which decisions a document holds or follows:

| Where | What the sentence gives | Range's end | Log's last row |
|---|---|---|---|
| Design/GameDesign.md:13 | the decisions in `Overhaul.md` | D205 | D262 |
| Design/Overhaul.md:3 | "every decision recorded here" | D184 | D262 |
| Design/Overhaul.md:13 | the Status paragraph's account of the sessions, by range, to "D233 to D236" | D236 | D262 |
| Design/Tutorial.md:5 | the decisions behind the tutorial | D74 | D262 |
| Design/MvpPlan.md:3 | "the decisions behind it" | D32 (then D36, D53 singly) | D262 |
| Design/UIDesignSystem.md:3 | "That direction and its decisions" | D210 | D262 |
| Design/UIImprovementReview.md:13 | "the owner's decisions" | D210 | D262 |

The nine rows from ADR heads say which decisions an ADR implements, and the rows from `MvpPlan.md` lines 11 to 74 say which decisions a task or an event carries; I did not read those as coverage of a document. `GameDesign.md:15` ties two ranges to the review of 4 December.

**Measured by:** `python3 measures.py 5` (function `m5`).

**Not measured:** whether each sentence is true of its document. The second table gives three figures to set beside it (the highest D number in a "**Decided (...)**" statement in the document, the highest cited anywhere in it, and how many distinct numbers above the head's highest it cites) and no more.

## 6. Text about retired things

Lines that mention each thing, by file. Each cell holds three counts: lines that mention it; those with no word on the same line that says it is gone, held or past; and those of the second count with no notice earlier in the same section either.

| Thing | GameDesign.md, outside the log | GameDesign.md, the log | Interface.md | Mockups/Overhaul/README.md | Mockups/README.md | MvpPlan.md | Overhaul.md | Playtests/Rules1-Checks.md | Tutorial.md | UIDesignSystem.md | All files |
|---|---|---|---|---|---|---|---|---|---|---|---|
| The Ruler's Desk | - | 2 / 0 / 0 | 2 / 0 / 0 | - | 4 / 0 / 0 | 8 / 4 / 3 | 7 / 2 / 0 | - | 1 / 0 / 0 | - | 24 / 6 / 3 |
| Briefing (capital B) | 2 / 2 / 2 | 4 / 1 / 1 | 40 / 32 / 29 | - | 2 / 0 / 0 | 6 / 4 / 3 | 5 / 0 / 0 | 2 / 1 / 1 | 16 / 14 / 12 | 1 / 1 / 1 | 78 / 55 / 49 |
| Regions (capital R) | 2 / 2 / 2 | 1 / 1 / 1 | 15 / 15 / 12 | - | 1 / 0 / 0 | 3 / 3 / 3 | - | - | 4 / 4 / 3 | 1 / 1 / 1 | 27 / 26 / 22 |
| Standing orders (capital S) | 1 / 1 / 1 | 1 / 1 / 1 | 29 / 28 / 28 | - | 1 / 0 / 0 | 2 / 2 / 2 | 1 / 1 / 0 | - | 11 / 10 / 9 | - | 46 / 43 / 41 |
| Coming up, What's coming (capitals) | 1 / 1 / 1 | - | 7 / 6 / 5 | 1 / 1 / 1 | 1 / 0 / 0 | 4 / 2 / 2 | - | - | 5 / 5 / 4 | - | 19 / 15 / 13 |
| The drill | 14 / 5 / 5 | 5 / 1 / 1 | 31 / 25 / 22 | - | 2 / 0 / 0 | 7 / 2 / 2 | 3 / 0 / 0 | - | 53 / 33 / 22 | - | 115 / 66 / 52 |
| The tutorial | 19 / 11 / 11 | 13 / 9 / 9 | 2 / 0 / 0 | - | 1 / 0 / 0 | 6 / 1 / 1 | 6 / 3 / 0 | - | 65 / 48 / 36 | - | 112 / 72 / 57 |
| Stage 7 | - | 1 / 0 / 0 | 1 / 1 / 1 | - | - | 12 / 7 / 4 | 1 / 0 / 0 | - | 1 / 1 / 1 | - | 16 / 9 / 6 |
| Gate G2 | - | 2 / 1 / 1 | - | - | - | 12 / 3 / 0 | 3 / 0 / 0 | - | - | - | 17 / 4 / 1 |
| Framing, framings | 1 / 1 / 1 | 7 / 2 / 2 | 8 / 5 / 3 | - | 1 / 0 / 0 | 6 / 5 / 5 | 21 / 15 / 5 | - | 2 / 2 / 1 | - | 46 / 30 / 17 |
| Full system, Inner system, Home group (capitals) | - | 3 / 1 / 1 | - | - | - | - | 6 / 3 / 2 | - | - | - | 9 / 4 / 3 |
| The flat 2D map | 5 / 5 / 5 | 4 / 1 / 1 | 5 / 3 / 1 | 2 / 1 / 1 | 1 / 0 / 0 | 1 / 1 / 1 | 7 / 3 / 3 | - | 2 / 1 / 1 | - | 27 / 15 / 13 |
| Removed mockup folders | - | - | 12 / 9 / 9 | - | 6 / 0 / 0 | - | 4 / 4 / 3 | - | 6 / 3 / 3 | - | 28 / 16 / 15 |

| Document whose head carries a notice (the words of NOTICE) | Lines of the head |
|---|---|
| Interface.md | 5, 13, 15, 19 |
| Mockups/Overhaul/README.md | 11 |
| MvpPlan.md | 11, 17, 35, 76, 88 |
| Overhaul.md | 13, 17 |
| Tutorial.md | 3, 25 |

The counts are the script's. The expressions are in `RETIRED`, `GONE` and `NOTICE` in Scripts. A "section" runs from one heading of any level to the next. For rows of the log the third count equals the second, since the log is one section. `Design/ADR/` and `Design/Reviews/` are left out, as asked.

**Reading (mine, not the script's): examples that speak of the thing in the present tense, as if current.** I chose them by reading the lines of the second count (no word on the line that says the thing is gone, held or past). A star marks a line whose section carries a notice somewhere above it; a line without a star has none above it in its section. Whether a document's head carries a notice is in the table above: `Interface.md` (lines 5, 13, 15, 19) and `Tutorial.md` (lines 3, 25) do, and their bodies are written in the present tense throughout, so their examples are five of many.

| Thing | Lines read as present tense, as if current (path:lines) |
|---|---|
| The Ruler's Desk | Design/MvpPlan.md:104, 564* |
| The Ruler's Desk | Design/Overhaul.md:879*, 1059* |
| Briefing (capital B) | Design/GameDesign.md:93, 328 |
| Briefing (capital B) | Design/MvpPlan.md:354, 473 |
| Briefing (capital B) | Design/UIDesignSystem.md:8 |
| Briefing (capital B) | Design/Playtests/Rules1-Checks.md:534 |
| Briefing (capital B) | Design/Interface.md:143, 159, 204, 229, 477 |
| Briefing (capital B) | Design/Tutorial.md:136, 146, 153, 357 |
| Regions (capital R) | Design/MvpPlan.md:354, 475 |
| Regions (capital R) | Design/UIDesignSystem.md:9 |
| Regions (capital R) | Design/Interface.md:143, 159, 410 |
| Regions (capital R) | Design/Tutorial.md:392 |
| Standing orders (capital S) | Design/MvpPlan.md:354, 475 |
| Standing orders (capital S) | Design/Interface.md:61, 62, 429, 431 |
| Standing orders (capital S) | Design/Tutorial.md:392, 592 |
| Coming up, What's coming (capitals) | Design/GameDesign.md:321 |
| Coming up, What's coming (capitals) | Design/MvpPlan.md:354, 507 |
| Coming up, What's coming (capitals) | Design/Interface.md:69, 74, 143, 491 |
| Coming up, What's coming (capitals) | Design/Tutorial.md:414 |
| The drill | Design/GameDesign.md:100, 279, 331 |
| The drill | Design/MvpPlan.md:478 |
| The drill | Design/Interface.md:157, 618, 621, 630 |
| The drill | Design/Tutorial.md:94, 95 |
| The tutorial | Design/GameDesign.md:96, 100, 114, 116, 883 |
| The tutorial | Design/Tutorial.md:53, 63, 136, 146 |
| Stage 7 | Design/MvpPlan.md:555*, 556*, 557* |
| Stage 7 | Design/Interface.md:774 |
| Stage 7 | Design/Tutorial.md:689 |
| Gate G2 | Design/MvpPlan.md:556*, 560* |
| Framing, framings | Design/Overhaul.md:726, 1056*, 1096*, 1101*, 1299 |
| Full system, Inner system, Home group (capitals) | Design/Overhaul.md:726 |
| The flat 2D map | Design/GameDesign.md:350, 352, 358, 362, 364 |
| The flat 2D map | Design/MvpPlan.md:508 |
| The flat 2D map | Design/Overhaul.md:724 |
| The flat 2D map | Design/Interface.md:534 |
| The flat 2D map | Design/Tutorial.md:596 |
| Removed mockup folders | Design/Overhaul.md:690, 1893, 2165 |
| Removed mockup folders | Design/Interface.md:268, 401, 403, 404, 453 |
| Removed mockup folders | Design/Tutorial.md:83, 85, 86 |

**Reading: where the word names something else.** The counts include these, which I read as another sense of the word and did not take as examples:
- "Regions" as the game's regions and not the screen: `Design/GameDesign.md:506`, `Design/GameDesign.md:924`, `Design/MvpPlan.md:118`;
- "Standing orders" as the rule or as the name of a trade-off, not the page: `Design/GameDesign.md:94`, `Design/GameDesign.md:1118`, `Design/Overhaul.md:655`;
- "Coming up" as a section of the overhaul's rail: `Design/Mockups/Overhaul/README.md:51`;
- "framing" as the three fixed framings of `MapScreen`, the Desk's map, and not the system screen's framing menu of D219: `Design/MvpPlan.md:351`, `Design/MvpPlan.md:424`, `Design/MvpPlan.md:505`, `Design/MvpPlan.md:929`, `Design/Interface.md:532`; and "framing" as how a thing is presented: `Design/Interface.md:618`, `Design/Tutorial.md:777`;
- "the Briefing" as the model the rail still reads: `Design/MvpPlan.md:893`.

**Measured by:** `python3 measures.py 6` (function `m6`); `python3 measures.py 6 list` also prints every line of the third count.

**Not measured:** tense, which is read and not scripted; a notice that stands below a line in its section, or only in the document's head; whether each of the counted lines names the retired thing or a living thing of the same name, beyond the lines listed above.

## 7. ADR numbering

| Measure | Value |
|---|---|
| ADR files | 70 |
| numbers | ADR-001 to ADR-071 |
| gaps in the sequence | ADR-027 |
| numbers used by two files | none |
| files not named `ADR-<nnn>-<slug>.md` | none |

| Measure | Value |
|---|---|
| ADRs with a heading or paragraph that begins Extended, Amended or Superseded | 29 |
| such headings (also Extends, Amends, Amendment) | 34 |
| such paragraphs | 13 |
| other headings that hold "extend", "amend" or "supersed" (as "Universe format 12, extended: ...") | 10 |
| Status lines that say Amended, Superseded or Extended | 6 |
| ADRs with any of the four | 35 |
| ADRs with none | 35 |

| ADR (the ten with most) | Headings | Paragraphs | Other headings | Status line | All |
|---|---|---|---|---|---|
| ADR-006 | 0 | 4 | 7 | 0 | 11 |
| ADR-040 | 0 | 5 | 0 | 0 | 5 |
| ADR-024 | 3 | 0 | 0 | 0 | 3 |
| ADR-033 | 1 | 0 | 1 | 1 | 3 |
| ADR-038 | 3 | 0 | 0 | 0 | 3 |
| ADR-039 | 3 | 0 | 0 | 0 | 3 |
| ADR-020 | 2 | 0 | 0 | 0 | 2 |
| ADR-031 | 1 | 0 | 1 | 0 | 2 |
| ADR-035 | 1 | 1 | 0 | 0 | 2 |
| ADR-043 | 2 | 0 | 0 | 0 | 2 |

| Five largest ADRs | Bytes | Lines | Tokens (bytes / 4) | Headings of level 2 |
|---|---|---|---|---|
| ADR-006-The-Save-Format.md | 50708 | 466 | 12677 | 28 |
| ADR-011-Doctrine-Convoys-And-Summaries.md | 36499 | 204 | 9125 | 6 |
| ADR-045-The-3D-System-View.md | 29720 | 434 | 7430 | 5 |
| ADR-033-The-First-Weeks-Scenario.md | 26121 | 248 | 6530 | 6 |
| ADR-032-Ships-Surveys-And-Founding.md | 21375 | 190 | 5344 | 3 |

ADR sizes in bytes: median 9787, mean 11038, smallest 1714, largest 50708.

**Measured by:** `python3 measures.py 7` (function `m7`). A heading counts if its title begins Extended, Extends, Amended, Amendment, Amends or Superseded; a paragraph counts if it begins Extended, Amended or Superseded, with or without emphasis marks.

## 8. Growth

| Measure | Value |
|---|---|
| commit measured | 5cc6416 |
| is the clone shallow | true |
| commits reachable from HEAD | 294 |
| of them merges | 120 |
| commits at the clone's edge (parents missing) | 5 |
| earliest commit date | 2026-12-07 |
| latest commit date | 2026-12-14 |
| first date in the decision log | 2026-12-03 |

| Date | Decisions logged | Commits (all) | Commits touching Design/ | Design/ + | Design/ - | GameDesign.md +/- | Overhaul.md +/- | MvpPlan.md +/- | Interface.md +/- |
|---|---|---|---|---|---|---|---|---|---|
| 2026-12-03 | 32 | 0 | 0 | 0 | 0 | 0 / 0 | 0 / 0 | 0 / 0 | 0 / 0 |
| 2026-12-04 | 25 | 0 | 0 | 0 | 0 | 0 / 0 | 0 / 0 | 0 / 0 | 0 / 0 |
| 2026-12-05 | 6 | 0 | 0 | 0 | 0 | 0 / 0 | 0 / 0 | 0 / 0 | 0 / 0 |
| 2026-12-06 | 14 | 0 | 0 | 0 | 0 | 0 / 0 | 0 / 0 | 0 / 0 | 0 / 0 |
| 2026-12-07 | 105 | 4 | 0 | 0 | 0 | 0 / 0 | 0 / 0 | 0 / 0 | 0 / 0 |
| 2026-12-08 | 20 | 112 | 47 | 1921 | 219 | 65 / 45 | 584 / 60 | 60 / 28 | 7 / 7 |
| 2026-12-09 | 17 | 46 | 16 | 1773 | 111 | 27 / 10 | 941 / 38 | 23 / 11 | 4 / 16 |
| 2026-12-10 | 20 | 43 | 24 | 999 | 5076 | 28 / 9 | 106 / 57 | 15 / 6 | 18 / 12 |
| 2026-12-11 | 20 | 70 | 28 | 887 | 48 | 23 / 3 | 2 / 1 | 23 / 6 | 0 / 0 |
| 2026-12-12 | 3 | 11 | 3 | 166 | 20 | 10 / 7 | 3 / 0 | 4 / 4 | 0 / 0 |
| 2026-12-14 | 0 | 8 | 0 | 0 | 0 | 0 / 0 | 0 / 0 | 0 / 0 | 0 / 0 |
| All | 262 | 294 | 118 | 5746 | 5474 | 153 / 74 | 1636 / 156 | 125 / 55 | 29 / 35 |

| State at | Date | GameDesign.md lines | Overhaul.md lines | MvpPlan.md lines | Interface.md lines | Rows in the log |
|---|---|---|---|---|---|---|
| f58d94c | 2026-12-07 | 1152 | 945 | 873 | 845 | 178 |
| fac27da | 2026-12-07 | 1156 | 1003 | 873 | 845 | 182 |
| 38159c7 | 2026-12-07 | 1148 | 881 | 873 | 845 | 174 |
| 9a21021 | 2026-12-08 | 1156 | 1003 | 873 | 845 | 182 |
| 0a33c40 | 2026-12-08 | 1156 | 1003 | 873 | 845 | 182 |
| HEAD | 2026-12-14 | 1235 | 2483 | 943 | 839 | 262 |

Commits in the clone (merges and the edge left out) that rewrite a row already in the log: 26; distinct rows rewritten: 32; rows rewritten in three or more commits: D107 (3), D178 (3), D184 (3).

**Measured by:** `python3 measures.py 8` (function `m8`): the log's own dates, and `git log --no-merges --full-history --numstat --date=short -- Design/ ':(exclude)Design/Reviews/2026-12-14/'`. A commit's date is its author date. The five commits at the clone's edge are left out of the line counts, since git shows each as adding the whole tree. "Commits (all)" counts every commit reachable from HEAD, the review's own commits of 14 December among them.

**Not measured:** anything before the clone's edge. The clone is shallow: its history begins on 7 December 2026, where the log already held 174 to 182 rows, so the lines added on 3 to 7 December cannot be dated by commit, and the 105 rows dated 7 December have no commits here to set beside them. Changes made inside merge commits are not counted. Growth in bytes per date was not measured, only lines.

## 9. What one decision touches

| Commit | Date | Subject | Files under Design/ | Which | Files outside Design/ |
|---|---|---|---|---|---|
| 5ad74ad | 2026-12-12 | Keep the first session dense: reorder its builds and bring the first opportunity into it (D262) | 5 | ADR-033, ADR-042, GameDesign.md, MvpPlan.md, Overhaul.md | 10 |
| bf4e6d4 | 2026-12-12 | Hint the Shield and the Ice Works a newcomer needs to found by day 28 (D261) | 3 | ADR-070, GameDesign.md, MvpPlan.md | 5 |
| c11de44 | 2026-12-12 | Let a supply rule be lifted (D260, ADR-057) | 4 | ADR-006, ADR-057, GameDesign.md, MvpPlan.md | 13 |
| c522f42 | 2026-12-11 | SB.12: test the goods and found rows, and log D258 | 2 | ADR-038, GameDesign.md | 1 |
| 21cfe8a | 2026-12-11 | Test Splint joining a live map, and name the day-8 reading (D248) | 2 | ADR-063, GameDesign.md | 2 |
| 207d129 | 2026-12-11 | Draft a project's Send on the seat's latest plan (D255 to D257) | 6 | ADR-066, ADR-068, ADR-069, ADR-071, GameDesign.md, MvpPlan.md | 3 |
| 67a2189 | 2026-12-11 | Tell the seat of Splint only from stage B (D248) | 3 | ADR-063, GameDesign.md, MvpPlan.md | 7 |
| 1ffb28f | 2026-12-11 | Take the owner's answers on stage B's hints (D252 to D254) | 3 | ADR-070, GameDesign.md, MvpPlan.md | 3 |
| a97c781 | 2026-12-11 | Give stage B's runs Marrow's second body, Splint (D160) | 0 | - | 13 |
| c763ce5 | 2026-12-11 | Note D242's Mine curve in Overhaul.md's module table | 1 | Overhaul.md | 0 |
| 839d322 | 2026-12-11 | Add B's raid on the colony and D214's Mine curve (SB.10) | 6 | ADR-033, ADR-054, ADR-056, ADR-058, GameDesign.md, MvpPlan.md | 13 |
| 4e9c56a | 2026-12-10 | Record D237: build B's foundations before G0's newcomer plays | 2 | GameDesign.md, MvpPlan.md | 0 |
| dec6a16 | 2026-12-10 | Act on the owner's playtest of main (D233-D236) | 3 | ADR-051, GameDesign.md, Overhaul.md | 29 |
| 78e941f | 2026-12-10 | Record the owner's answers on the system map (D220-D225) | 3 | GameDesign.md, MvpPlan.md, Overhaul.md | 0 |
| 33f39d9 | 2026-12-09 | Propose the continuous system map's design (D219, Overhaul 2.19) | 2 | GameDesign.md, Overhaul.md | 0 |
| 9e50d89 | 2026-12-09 | Take the Home group shots again for D203 and D204 | 10 | Mockups/D200/slice4/2-mid-hollin-desktop.png, Mockups/D200/slice4/2-mid-hollin-phone.png, Mockups/D200/slice4/2-mid-hollin-tablet.png, Mockups/D200/slice4/3-hollin-group-desktop.png, Mockups/D200/slice4/3-hollin-group-phone.png, Mockups/D200/slice4/3-hollin-group-tablet.png, Mockups/D200/slice4/4-hollin-group-turned-desktop.png, Mockups/D200/slice4/4-hollin-group-turned-phone.png, Mockups/D200/slice4/4-hollin-group-turned-tablet.png, Mockups/D200/slice4/README.md | 1 |
| 073d111 | 2026-12-09 | Keep edge pointers on the phone in a compact form (D204) | 3 | ADR-045, GameDesign.md, Overhaul.md | 2 |
| ffd39e4 | 2026-12-09 | Open the Home group with its moons apart (D203) | 2 | ADR-045, GameDesign.md | 3 |
| bb0d6bf | 2026-12-09 | Say how many jobs the queue heading leaves out (D205) | 3 | ADR-041, GameDesign.md, Mockups/D201/base-run-phone.png | 4 |
| b99a471 | 2026-12-08 | Name the leader's search circle apart from the ring builder (D200) | 0 | - | 1 |

| Over the 20 commits | Median | Largest | Smallest |
|---|---|---|---|
| files under Design/ | 3 | 10 | 0 |
| files outside Design/ | 3 | 29 | 0 |
| files in all | 6.5 | 32 | 1 |

| File under Design/ | Of the 20 commits, how many changed it |
|---|---|
| GameDesign.md | 16 |
| MvpPlan.md | 9 |
| Overhaul.md | 6 |
| ADR-033 | 2 |
| ADR-070 | 2 |
| ADR-063 | 2 |
| ADR-045 | 2 |
| ADR-042 | 1 |

**Measured by:** `python3 measures.py 9` (function `m9`): `git log --no-merges` from HEAD, the first twenty subjects that match `\bD[0-9]+\b` (the word boundary keeps `D3D12` out), and `git show --name-only` of each. A commit that changes only files of the review in progress (`Design/Reviews/2026-12-14/`) is passed over.

**Not measured:** commits that carry a decision and do not name a D number in the subject; whether each file a commit changed was changed for the decision.

## 10. Number collisions

| Search | Found |
|---|---|
| commits whose subject or body says renumber, `was D<n>`, `moved to D<n>`, `formerly D<n>` or the same of an ADR | 1 |
| commits whose diff under Design/, AGENTS.md or CLAUDE.md adds or removes a line with those words | 1 |
| commits whose diff of the log takes a row out under one number and puts the same text (first 60 chars, same date) in under another | 0 |
| commits that rename an ADR file to another number | 1 |

| Subjects and bodies |
|---|
| 52ced38 2026-12-10 Renumber SB.2's ADR to 054: 053 is CI legs on main |

| Diff lines with the words | File, side of the diff, words |
|---|---|
| 07a168e 2026-12-08 Draw the star with a shader of its own, and light the planets from it (D189) | ADR-043 + "renumber" |

| ADR files renamed to another number | From | To |
|---|---|---|
| 52ced38 2026-12-10 Renumber SB.2's ADR to 054: 053 is CI legs on main | Design/ADR/ADR-053-The-Save-Carried-Into-B.md | Design/ADR/ADR-054-The-Save-Carried-Into-B.md |

| Merges | Count |
|---|---|
| merge commits in the clone (all refs) | 120 |
| merges whose merge base or log could not be read (the clone's edge) | 4 |
| merges where both parents changed a row of the log since the base | 16 |
| merges where both parents added rows to the log since the base | 13 |
| of those, merges where the two parents gave one number to two different rows | 0 |
| of those, merges whose result carries a parent's new row under another number | 0 |

| Merge (the ten latest) | Date | Subject | First parent added | Second parent added | Same number, different row |
|---|---|---|---|---|---|
| 804e715 | 2026-12-11 | Merge remote-tracking branch 'origin/claude/sb11-hints-1796991230' int | D248 | D252, D253, D254 | none |
| 562ee91 | 2026-12-11 | Merge remote-tracking branch 'origin/main' into claude/sb6-found-17969 | D248 | D249, D250, D251 | none |
| 8edb1a5 | 2026-12-10 | Merge remote-tracking branch 'origin/main' into claude/sb3-colony-1796 | D239 | D238 | none |
| 0c6dcbf | 2026-12-09 | Merge branch 'main' into claude/stage-a-3d-polish | D203, D204 | D205 | none |
| 246dd93 | 2026-12-08 | Merge branch 'claude/stage-a-3d-view' into claude/stage-a-3d-touch | D202 | D201 | none |
| ad9f74d | 2026-12-08 | Merge main into the Shield branch | D198 | D197, D199 | none |
| a774454 | 2026-12-08 | Merge main into claude/stage-a-real-moons | D195 | D190, D192 | none |
| df7ae8a | 2026-12-08 | Merge main into claude/stage-a-real-moons | D195 | D194, D196 | none |
| 0cc5bb1 | 2026-12-08 | Merge branch 'main' into claude/stage-a-hints | D190, D192 | D194, D196 | none |
| 5690c3c | 2026-12-08 | Merge origin/main into claude/stage-a-hints | D190 | D185, D186, D187, D188, D189, D191, D193 | none |

Merge commits whose message lists conflicted files: 14. Files under Design/ in those lists: GameDesign.md in 8, MvpPlan.md in 5, Overhaul.md in 2.

| Merges that list a conflict in GameDesign.md |
|---|
| 562ee91 2026-12-11 Merge remote-tracking branch 'origin/main' into claude/sb6-found-1796979420 |
| 8edb1a5 2026-12-10 Merge remote-tracking branch 'origin/main' into claude/sb3-colony-1796935406 |
| 0c6dcbf 2026-12-09 Merge branch 'main' into claude/stage-a-3d-polish |
| 246dd93 2026-12-08 Merge branch 'claude/stage-a-3d-view' into claude/stage-a-3d-touch |
| df7ae8a 2026-12-08 Merge main into claude/stage-a-real-moons |
| 7faa5f9 2026-12-08 Merge remote-tracking branch 'origin/main' into claude/stage-a-ice-moon |
| 136e5df 2026-12-08 Merge main into claude/stage-a-playtest-map |
| 32b65a0 2026-12-08 Merge remote-tracking branch 'origin/main' into claude/stage-a-sun |

| Lines in the tree with those words, or "reserved" | Words matched |
|---|---|
| Design/ADR/ADR-006-The-Save-Format.md:199 | renumber |
| Design/ADR/ADR-006-The-Save-Format.md:344 | renumber |
| Design/ADR/ADR-019-Restoring-Runs-And-Filling-The-Logs.md:17 | renumber |
| Design/ADR/ADR-028-CppWinRT.md:5 | number is 028, not 027 |
| Design/ADR/ADR-030-The-Base-View-And-The-Rail.md:5 | ADR-027 is reserved |
| Design/ADR/ADR-032-Ships-Surveys-And-Founding.md:119 | renumber |
| Design/ADR/ADR-043-The-Star-And-Its-Light.md:130 | renumber |
| AGENTS.md:268 | renumber |

**What was searched.** Every commit of the clone, all refs (`git log --all`): (i) subjects and bodies for the words, the review's own commits passed over; (ii) added and removed lines under `Design/` (without `Reviews/`), `AGENTS.md` and `CLAUDE.md` for the words; (iii) each diff of the log for a row taken out under one number and put in under another, matched by date and the first 60 characters; (iv) renames under `Design/ADR/` that change the number; (v) each merge commit with two parents, comparing the log at the merge base, at each parent and at the result; (vi) merge messages that list conflicted files; (vii) the tree's own text.

**Measured by:** `python3 measures.py 10` (function `m10`).

**Not measured:** history before the clone's edge; a renumbering that also rewrote the first 60 characters of the row; the 4 merges whose base lies beyond the edge; a number taken and given up without a commit. Merge messages list conflicts only where the message kept git's list, so the count of conflicted merges is a floor.

## 11. What a reader must load

A paragraph, a list item and a table row are each one line in these documents: of 11197 non-blank lines under Design/ (Reviews/ left out), 34 carry on a paragraph from the line above. So "the matching lines" below are the matching paragraphs.

**(a) gate G1B's pass conditions**

| Pattern (its expression is in TOPICS) | Files | Matching lines | Sections they sit in | Of the lines, rows of the log | Tokens, the files whole | Tokens, the matching lines only |
|---|---|---|---|---|---|---|
| G1B | 4 | 29 | 17 | 6 | 146971 | 3150 |
| G1B on a line that also says pass, fail, judge, gate or condition | 3 | 14 | 8 | 4 | 142048 | 1385 |
| wider: G1B, "B's gate", "sends B back", D141, D158 | 4 | 41 | 18 | 8 | 146971 | 4187 |

| Files for the first pattern | Matching lines | Tokens, the file whole |
|---|---|---|
| MvpPlan.md | 11 | 36225 |
| Overhaul.md | 8 | 52959 |
| GameDesign.md | 6 | 52864 |
| ADR-038 | 4 | 4923 |

**(b) the supply rule**

| Pattern (its expression is in TOPICS) | Files | Matching lines | Sections they sit in | Of the lines, rows of the log | Tokens, the files whole | Tokens, the matching lines only |
|---|---|---|---|---|---|---|
| supply rule, supply-rule, SUPPLY_RULE | 11 | 57 | 25 | 8 | 169749 | 6395 |
| wider: also "keep N days", "the keep" | 11 | 69 | 26 | 9 | 169749 | 7401 |

| Files for the first pattern | Matching lines | Tokens, the file whole |
|---|---|---|
| ADR-057 | 19 | 3608 |
| GameDesign.md | 10 | 52864 |
| Overhaul.md | 8 | 52959 |
| MvpPlan.md | 7 | 36225 |
| ADR-056 | 3 | 2212 |
| ADR-006 | 2 | 12677 |
| ADR-060 | 2 | 1341 |
| ADR-068 | 2 | 1030 |
| Mockups/Overhaul/README.md | 2 | 1583 |
| ADR-059 | 1 | 2077 |
| ADR-070 | 1 | 3172 |

**(c) motion or animation on the screen**

| Pattern (its expression is in TOPICS) | Files | Matching lines | Sections they sit in | Of the lines, rows of the log | Tokens, the files whole | Tokens, the matching lines only |
|---|---|---|---|---|---|---|
| animat..., motion | 24 | 83 | 64 | 3 | 244495 | 4898 |
| animat..., and motion where "in" does not stand before it | 17 | 41 | 32 | 1 | 206088 | 2082 |
| wider: also transition, fade, pulse, glide, ease, drift, blink, flash, flicker, shimmer | 40 | 316 | 152 | 17 | 297288 | 17688 |

| Files for the first pattern | Matching lines | Tokens, the file whole |
|---|---|---|
| Interface.md | 18 | 25841 |
| GameDesign.md | 16 | 52864 |
| Overhaul.md | 9 | 52959 |
| UIDesignSystem.md | 7 | 4321 |
| MvpPlan.md | 4 | 36225 |
| Tutorial.md | 4 | 19368 |
| ADR-004 | 2 | 2126 |
| ADR-013 | 2 | 5008 |
| ADR-033 | 2 | 6530 |
| ADR-036 | 2 | 1101 |
| ADR-043 | 2 | 4476 |
| ADR-047 | 2 | 2906 |
| Playtests/SystemMapHardware.md | 2 | 899 |
| ADR-002 | 1 | 832 |
| ADR-014 | 1 | 4124 |
| ADR-018 | 1 | 1329 |
| ADR-022 | 1 | 1690 |
| ADR-023 | 1 | 2831 |
| ADR-031 | 1 | 4860 |
| ADR-041 | 1 | 3771 |
| ADR-042 | 1 | 3911 |
| ADR-044 | 1 | 2580 |
| ADR-049 | 1 | 1884 |
| UIImprovementReview.md | 1 | 2059 |

**(d) the governor's requests**

| Pattern (its expression is in TOPICS) | Files | Matching lines | Sections they sit in | Of the lines, rows of the log | Tokens, the files whole | Tokens, the matching lines only |
|---|---|---|---|---|---|---|
| governor and request on one line | 12 | 52 | 33 | 7 | 154091 | 4349 |
| wider: request, requests, requested | 28 | 204 | 88 | 13 | 242971 | 13996 |

| Files for the first pattern | Matching lines | Tokens, the file whole |
|---|---|---|
| GameDesign.md | 10 | 52864 |
| Overhaul.md | 8 | 52959 |
| ADR-059 | 6 | 2077 |
| ADR-063 | 6 | 2281 |
| MvpPlan.md | 6 | 36225 |
| ADR-061 | 4 | 1188 |
| ADR-060 | 3 | 1341 |
| ADR-069 | 3 | 632 |
| ADR-064 | 2 | 1188 |
| ADR-071 | 2 | 428 |
| ADR-058 | 1 | 1504 |
| ADR-062 | 1 | 1404 |

**(e) the empty visit and its ceiling**

| Pattern (its expression is in TOPICS) | Files | Matching lines | Sections they sit in | Of the lines, rows of the log | Tokens, the files whole | Tokens, the matching lines only |
|---|---|---|---|---|---|---|
| "empty visit" | 4 | 12 | 7 | 1 | 146971 | 1294 |
| visit and empty on one line | 5 | 21 | 12 | 4 | 151095 | 2582 |
| visit and empty on one line with ceiling, "in 5" or "1 in 10" | 3 | 6 | 5 | 2 | 142048 | 561 |
| wider: visit and empty, "nothing to decide", "decided nothing", "nothing to do", "All quiet" | 8 | 37 | 21 | 6 | 199350 | 3766 |

| Files for the first pattern | Matching lines | Tokens, the file whole |
|---|---|---|
| MvpPlan.md | 4 | 36225 |
| ADR-038 | 3 | 4923 |
| Overhaul.md | 3 | 52959 |
| GameDesign.md | 2 | 52864 |

For each question the first table gives, for each pattern: the files that hold a matching line, the matching lines, the sections (from one heading to the next) they sit in, how many of the lines are rows of the decision log, the tokens of those files read whole, and the tokens of the matching lines alone. The second table lists the files for the first pattern. Scope: every `.md` under `Design/` except `Reviews/`. The expressions are in `TOPICS` in Scripts, matched without regard to case.

**Measured by:** `python3 measures.py 11` (function `m11`).

**Not measured:** whether a matching line states the rule or only mentions it; statements that use none of a pattern's words; the code and the tests, which lie outside `Design/`. This is a count of where each topic is written, and not an answer to any of the five questions.

## Scripts

One script, `measures.py`, with a function for each measure. It uses the Python 3 standard library and read-only git commands, and it writes nothing. To run it again from the repository root, take it out of this file and run it:

```sh
awk '/^````python$/{f=1;next} /^````$/{f=0} f' Design/Reviews/2026-12-14/Evidence/DocumentMeasures.md > /tmp/measures.py
python3 /tmp/measures.py          # every measure, as Markdown
python3 /tmp/measures.py 3 7      # measures 3 and 7 only
python3 /tmp/measures.py 6 list   # measure 6, with the lines behind its third count
```

The git measures (8, 9, 10, and the history columns of 4) read the clone as it stands, so a deeper clone or a later HEAD gives other figures for them.

````python
#!/usr/bin/env python3
"""Measures of the design documents. Run from the repository root:

    python3 measures.py            # every measure
    python3 measures.py 3 7        # only measures 3 and 7

Standard library and read-only git commands only. Prints Markdown.
The review in progress (Design/Reviews/2026-12-14/) is left out of every
measure, so that this file and its neighbours do not measure themselves.
"""
import glob
import os
import re
import statistics
import subprocess
import sys
import urllib.parse
from collections import Counter, defaultdict

LIVE = 'Design/Reviews/2026-12-14/'
GD = 'Design/GameDesign.md'
TOP4 = ['Design/GameDesign.md', 'Design/Overhaul.md', 'Design/MvpPlan.md', 'Design/Interface.md']


# ---------------------------------------------------------------- helpers
def git(*args):
    return subprocess.run(('git',) + args, capture_output=True, text=True,
                          encoding='utf-8', errors='replace').stdout


def md_files(under='Design', reviews=True, adr=True):
    out = []
    for base, _, names in os.walk(under):
        for n in names:
            p = os.path.join(base, n).replace(os.sep, '/')
            if not p.endswith('.md') or p.startswith(LIVE):
                continue
            if not reviews and p.startswith('Design/Reviews/'):
                continue
            if not adr and p.startswith('Design/ADR/'):
                continue
            out.append(p)
    return sorted(out)


def read(path):
    with open(path, encoding='utf-8', newline='') as f:
        return f.read()


def lines_of(path):
    """Lines without their line ends; list index + 1 is the line number."""
    t = read(path)
    ls = t.split('\n')
    if ls and ls[-1] == '':
        ls.pop()
    return [l.rstrip('\r') for l in ls]


def table(head, rows):
    print('| ' + ' | '.join(head) + ' |')
    print('|' + '|'.join('---' for _ in head) + '|')
    for r in rows:
        print('| ' + ' | '.join(str(c).replace('|', '/') for c in r) + ' |')
    print()


def short(path):
    """A path without Design/, and an ADR by its number alone."""
    m = re.match(r'Design/ADR/(ADR-\d+)', path)
    return m.group(1) if m else re.sub(r'^Design/', '', path)


def num(x):
    """A number without a needless .0"""
    return int(x) if float(x).is_integer() else round(x, 1)


def tok(nbytes):
    return round(nbytes / 4)


def pct(values, p):
    """Nearest-rank percentile."""
    s = sorted(values)
    k = max(1, -(-len(s) * p // 100))
    return s[int(k) - 1]


ROW = re.compile(r'^\| D(\d+) \| (\d{4}-\d\d-\d\d) \| (.*) \|\s*$')


def log_rows(lines=None):
    """(line number, D number, date, whole row) for each row of section 12."""
    lines = lines_of(GD) if lines is None else lines
    out = []
    for i, l in enumerate(lines, 1):
        m = ROW.match(l)
        if m:
            out.append((i, int(m.group(1)), m.group(2), l))
    return out


def log_span():
    """First and last line number of section 12 of GameDesign.md."""
    ls = lines_of(GD)
    start = next(i for i, l in enumerate(ls, 1) if re.match(r'## 12\. Decision log', l))
    end = next(i for i, l in enumerate(ls, 1) if i > start and l.startswith('## ')) - 1
    return start, end


# A D number: not part of a hex colour (#D36767) or an identifier (D3D12).
DCITE = re.compile(r'(?<![#\w])D(\d{1,3})\b(?:\s*(?:to|through|–|—)\s*D(\d{1,3})\b)?')


def d_cites(text):
    """(explicit numbers, numbers reached only by expanding a range)."""
    explicit, ranged = set(), set()
    for m in DCITE.finditer(text):
        a = int(m.group(1))
        explicit.add(a)
        if m.group(2):
            b = int(m.group(2))
            explicit.add(b)
            if a < b:
                ranged.update(range(a + 1, b))
    return explicit, ranged - explicit


def outside_log_lines(reviews=False):
    """(path, line number, line) of every line under Design/ that is not in the log."""
    s, e = log_span()
    for p in md_files(reviews=reviews):
        for i, l in enumerate(lines_of(p), 1):
            if p == GD and s <= i <= e:
                continue
            yield p, i, l


# ---------------------------------------------------------------- 1. size
def size_of(paths):
    b = n = longest = 0
    for p in paths:
        raw = open(p, 'rb').read()
        b += len(raw)
        ls = lines_of(p)
        n += len(ls)
        longest = max([longest] + [len(l) for l in ls])
    return b, n, tok(b), longest


def m1():
    print('## 1. Size\n')
    allmd = md_files()
    adr = [p for p in allmd if p.startswith('Design/ADR/')]
    rev = [p for p in allmd if p.startswith('Design/Reviews/2026-12-04/')]
    rest = [p for p in allmd if p not in adr and p not in rev]
    rows = [(p, 1) + size_of([p]) for p in rest]
    rows.append(('Design/ADR/ (folder)', len(adr)) + size_of(adr))
    rows.append(('Design/Reviews/2026-12-04/ (folder)', len(rev)) + size_of(rev))
    table(['File or folder', 'Files', 'Bytes', 'Lines', 'Tokens (bytes / 4)', 'Longest line (chars)'], rows)
    norev = [p for p in allmd if not p.startswith('Design/Reviews/')]
    table(['Total', 'Files', 'Bytes', 'Lines', 'Tokens (bytes / 4)', 'Longest line (chars)'], [
        ('Design/ Markdown, with Reviews/2026-12-04/', len(allmd)) + size_of(allmd),
        ('Design/ Markdown, without Reviews/', len(norev)) + size_of(norev),
        ('the seven documents at the top of Design/', 7) + size_of([p for p in rest if p.count('/') == 1]),
    ])
    big = sorted(allmd, key=lambda p: -os.path.getsize(p))[:10]
    table(['Ten largest files', 'Bytes', 'Lines', 'Tokens (bytes / 4)', 'Longest line (chars)'],
          [(p,) + size_of([p]) for p in big])
    non_md = [os.path.join(b, n).replace(os.sep, '/') for b, _, ns in os.walk('Design') for n in ns
              if not n.endswith('.md') and not os.path.join(b, n).replace(os.sep, '/').startswith(LIVE)]
    print('Files under Design/ that are not Markdown (not sized above): %d, %d bytes.\n'
          % (len(non_md), sum(os.path.getsize(p) for p in non_md)))


# ---------------------------------------------------------------- 2. the log's rows
def m2():
    print('## 2. The decision log\'s rows\n')
    rows = log_rows()
    lens = [len(r[3]) for r in rows]
    cell = [len(ROW.match(r[3]).group(3)) for r in rows]
    nums = [r[1] for r in rows]
    table(['Measure', 'Whole row (chars)', 'Decision cell only (chars)'], [
        ('rows', len(rows), len(rows)),
        ('median', num(statistics.median(lens)), num(statistics.median(cell))),
        ('mean', round(statistics.mean(lens), 1), round(statistics.mean(cell), 1)),
        ('90th percentile (nearest rank)', pct(lens, 90), pct(cell, 90)),
        ('longest', max(lens), max(cell)),
        ('rows over 600', sum(l > 600 for l in lens), sum(l > 600 for l in cell)),
        ('rows over 1,500', sum(l > 1500 for l in lens), sum(l > 1500 for l in cell)),
        ('all rows together', sum(lens), sum(cell)),
    ])
    print('Numbers run D%d to D%d; missing from the sequence: %s; repeated: %s; out of order: %s.\n' % (
        min(nums), max(nums),
        sorted(set(range(min(nums), max(nums) + 1)) - set(nums)) or 'none',
        sorted(n for n, c in Counter(nums).items() if c > 1) or 'none',
        [b for a, b in zip(nums, nums[1:]) if b != a + 1] or 'none'))
    s, e = log_span()
    sec = sum(len(l.encode('utf-8')) + 1 for l in lines_of(GD)[s - 1:e])
    print('Section 12 is lines %d to %d of GameDesign.md: %d bytes, %d tokens (bytes / 4), %.1f%% of the file\'s bytes.\n'
          % (s, e, sec, tok(sec), 100.0 * sec / os.path.getsize(GD)))
    by = defaultdict(list)
    for _, n, d, l in rows:
        by[d].append((n, len(l)))
    table(['Date', 'Rows', 'First', 'Last', 'Median row (chars)', 'Longest row (chars)', 'Sum (chars)'],
          [(d, len(v), 'D%d' % min(n for n, _ in v), 'D%d' % max(n for n, _ in v),
            num(statistics.median([x for _, x in v])), max(x for _, x in v), sum(x for _, x in v))
           for d, v in sorted(by.items())])
    top = sorted(rows, key=lambda r: -len(r[3]))[:10]
    table(['Ten longest rows', 'Date', 'Chars', 'GameDesign.md line'],
          [('D%d' % n, d, len(l), i) for i, n, d, l in top])


# ---------------------------------------------------------------- 3. where a decision is stated
STRICT = re.compile(r'\*\*Decided \(([^)]*)\)')
LOOSE = re.compile(r'\*\*Decided\b[^(*\n]{0,60}(?:\(([^)]*)\)|(D\d{1,3})\b)')
OTHER = re.compile(r'\*\*(Amended|Superseded)\b[^(*\n]{0,60}(?:\(([^)]*)\)|(D\d{1,3})\b)')
BANDS = [(1, 77), (78, 204), (205, 262)]


def m3():
    print('## 3. Where a decision is stated\n')
    nums = [r[1] for r in log_rows()]
    strict, loose, other, headed = defaultdict(set), defaultdict(set), defaultdict(set), set()
    nstrict = Counter()
    cite_lines = defaultdict(lambda: defaultdict(int))
    explicit_all, ranged_all = set(), set()
    for p, i, l in outside_log_lines():
        for m in STRICT.finditer(l):
            ex, rg = d_cites(m.group(1))
            nstrict[p] += 1
            for n in ex | rg:
                strict[n].add(p)
        for m in LOOSE.finditer(l):
            ex, rg = d_cites(m.group(1) or m.group(2))
            for n in ex | rg:
                loose[n].add(p)
        for m in OTHER.finditer(l):
            ex, rg = d_cites(m.group(2) or m.group(3))
            for n in ex | rg:
                other[n].add(p)
        ex, rg = d_cites(l)
        explicit_all |= ex
        ranged_all |= rg
        if l.startswith('#'):
            headed |= ex | rg
        for n in ex:
            cite_lines[n][p] += 1
    table(['File', '"**Decided (...)" statements', 'Decisions they name'],
          [(p, c, len([n for n in strict if p in strict[n]])) for p, c in sorted(nstrict.items())])
    stated = [n for n in nums if n in strict]
    only = [n for n in nums if n not in strict]
    rows = [('D%d to D%d' % (min(nums), max(nums)), len(nums), len(stated), len(only),
             '%.0f%%' % (100.0 * len(only) / len(nums)))]
    for a, b in BANDS:
        band = [n for n in nums if a <= n <= b]
        lo = [n for n in band if n not in strict]
        rows.append(('D%d to D%d' % (a, b), len(band), len(band) - len(lo), len(lo),
                     '%.0f%%' % (100.0 * len(lo) / len(band))))
    table(['Band', 'Decisions', 'With a "**Decided (...)" statement outside the log', 'In the log only', 'Log only, share'], rows)
    where = Counter(', '.join(sorted(short(p) for p in strict[n])) for n in stated)
    table(['Stated in', 'Decisions'], sorted(where.items(), key=lambda kv: -kv[1]))
    twice = [n for n in stated if len(strict[n]) > 1]
    print('Decisions with a statement in more than one file: %d (%s).\n' % (len(twice), ', '.join('D%d' % n for n in twice) or 'none'))
    print('Statements naming a number that is not a row of the log: %s.\n'
          % (', '.join('D%d' % n for n in sorted(set(strict) - set(nums))) or 'none'))
    looser = [n for n in only if n in loose]
    marked = [n for n in only if n not in loose and n in other]
    print('Of the %d in the log only: %d are named by a looser form (`**Decided with D<n>`, `**Decided on <date> (D<n>)`, '
          '`**Decided for it (D<n>, ...)`): %s; a further %d are named by an `**Amended ...` or `**Superseded ...` marker: %s.\n'
          % (len(only), len(looser), ', '.join('D%d' % n for n in looser) or 'none',
             len(marked), ', '.join('D%d' % n for n in marked) or 'none'))
    print('Of the %d in the log only, %d are named in a heading outside the log, ranges expanded (as "### 2.19 ... (D219 to D236)"): %s.\n'
          % (len(only), len([n for n in only if n in headed]), ', '.join('D%d' % n for n in only if n in headed) or 'none'))
    uncited = [n for n in nums if n not in explicit_all and n not in ranged_all]
    range_only = [n for n in nums if n not in explicit_all and n in ranged_all]
    print('Cited nowhere under Design/ outside the log (Reviews/ left out): %d (%s). '
          'Cited only as the inside of a range such as "D78 to D184", never by their own number: %d (%s).\n'
          % (len(uncited), ', '.join('D%d' % n for n in uncited) or 'none',
             len(range_only), ', '.join('D%d' % n for n in range_only) or 'none'))
    tree = set()
    for p in git('ls-files').splitlines():
        if p.startswith('Design/') or p.startswith('.claude/') or not os.path.isfile(p):
            continue
        try:
            ex, _ = d_cites(read(p))
        except UnicodeDecodeError:
            continue
        tree |= ex
    print('Of the %d decisions with no "**Decided (...)" statement, %d are cited by number in a tracked file outside Design/ '
          '(code, tests, tools, AGENTS.md).\n' % (len(only), len([n for n in only if n in tree])))
    print('The decisions in the log only. After each, in brackets, the lines outside the log that cite it by number (Design/ without Reviews/):\n')
    for a, b in BANDS:
        lo = [n for n in only if a <= n <= b]
        print('- D%d to D%d (%d): %s.' % (a, b, len(lo), ', '.join('D%d [%d]' % (n, sum(cite_lines.get(n, {}).values())) for n in lo)))
    print()
    few = [n for n in only if sum(cite_lines.get(n, {}).values()) <= 1]
    table(['In the log only and cited on at most one line outside it', 'Citing lines', 'Where'],
          [('D%d' % n, sum(cite_lines.get(n, {}).values()),
            ', '.join(short(p) for p in cite_lines.get(n, {})) or ('inside a range only' if n in ranged_all else '-')) for n in few])
    kinds = Counter()
    for n in only:
        files = set(cite_lines.get(n, {}))
        adr = any(f.startswith('Design/ADR/') for f in files)
        top = {f for f in files if f.count('/') == 1}
        kinds['an ADR'] += adr
        for t in TOP4:
            kinds[short(t) + (', outside the log' if t == GD else '')] += t in files
        kinds['an ADR and no other file'] += adr and all(f.startswith('Design/ADR/') for f in files)
        kinds['none of the seven documents at the top of Design/'] += not top
    table(['Of the %d in the log only, cited by number in' % len(only), 'Decisions'], list(kinds.items()))


# ---------------------------------------------------------------- 4. references that do not resolve
TRACKED = TOPDIRS = EXTS = NAMES = LOWER = LOWNAMES = None


def tree_index():
    global TRACKED, TOPDIRS, EXTS, NAMES, LOWER, LOWNAMES
    if TRACKED is not None:
        return
    TRACKED = [p for p in git('-c', 'core.quotepath=off', 'ls-files').splitlines() if p and not p.startswith(LIVE)]
    TOPDIRS = {p.split('/')[0] for p in TRACKED if '/' in p}
    EXTS = {os.path.splitext(p)[1].lower() for p in TRACKED} - {''}
    NAMES, LOWER = set(), set()
    for p in TRACKED:
        parts = p.split('/')
        NAMES.update(parts)                       # every file and folder name in the tree
        for k in range(1, len(parts) + 1):
            LOWER.add('/'.join(parts[:k]).lower())
    LOWNAMES = {n.lower() for n in NAMES}


LINK = re.compile(r'\[[^\]\n]*\]\(([^)\s]+)(?:\s+"[^"]*")?\)')
TICK = re.compile(r'`([^`\n]+)`')
NOT_PATH = re.compile(r'[\s<>{}()\[\]=;,"\'|&$\\*?]|\.\.\.|::|^[a-z]+://|^[A-Za-z]:')


def as_path(s, link, citing):
    """(path, tier) if the string is taken for a path, else None.
    Tier 1: a link, or a backticked string with a slash whose first folder is a
            top-level folder of the repository or stands beside the citing file or in Design/.
    Tier 2: any other backticked string that ends in a file extension the tree
            uses, or a single folder name with a closing slash."""
    tree_index()
    if link:
        if re.match(r'[a-z]+:', s) or s.startswith('#'):
            return None
        s = urllib.parse.unquote(s.split('#')[0])
        return (s, 1) if s else None
    s = re.sub(r':\d+(-\d+)?$', '', s)            # `File.cpp:120`
    if NOT_PATH.search(s) or not re.match(r'[A-Za-z0-9.]', s) or s in ('.', '..'):
        return None
    ext = os.path.splitext(s.rstrip('/'))[1].lower()
    if '/' in s.rstrip('/'):
        first = s.split('/')[0]
        beside = os.path.isdir(os.path.join(os.path.dirname(citing), first)) or os.path.isdir(os.path.join('Design', first))
        if first in TOPDIRS or first in ('.', '..') or beside:
            return s, 1
        return (s, 2) if ext in EXTS and '.' not in first else None
    if s.startswith('.'):
        return None                               # `.vcxproj.filters`, `.md`: an extension, not a file
    if ext in EXTS or (s.endswith('/') and re.match(r'[\w-]+/$', s)):
        return s, 2
    return None


def resolve(s, citing):
    """'yes', 'case' (found only if letter case is ignored) or 'no'."""
    s2 = s.rstrip('/')
    cands = []
    for base in ('', os.path.dirname(citing), 'Design'):
        c = os.path.normpath(os.path.join(base, s2)).replace(os.sep, '/')
        if c.startswith('..'):
            continue
        cands.append(c)
        if os.path.exists(c):
            return 'yes'
        if not os.path.splitext(s2)[1] and glob.glob(glob.escape(c) + '.*'):
            return 'yes'                          # `GameLogic/ScaleLoads` for ScaleLoads.h and ScaleLoads.cpp
    if '/' not in s2 and s2 in NAMES:
        return 'yes'                              # a file or folder named alone, anywhere in the tree
    if any(p.endswith('/' + s2) or ('/' + s2 + '/') in ('/' + p) for p in TRACKED):
        return 'yes'                              # the tail of a longer path
    if any(c.lower() in LOWER for c in cands) or ('/' not in s2 and s2.lower() in LOWNAMES):
        return 'case'
    return 'no'


def places(cites):
    """['a.md:3', 'a.md:9', 'b.md:1'] as 'a.md:3, 9; b.md:1'."""
    by = defaultdict(list)
    for c in cites:
        path, line = c.rsplit(':', 1)
        by[path].append(line)
    return '; '.join('%s:%s' % (path, ', '.join('%s (x%d)' % (n, k) if k > 1 else n for n, k in Counter(ls).items()))
                     for path, ls in by.items())


def elsewhere(s):
    """Where a file of the cited path's last name stands in the tree, if anywhere."""
    name = s.rstrip('/').split('/')[-1]
    if '/' not in s.rstrip('/') or '.' not in name:
        return '-'
    hits = [p for p in TRACKED if p.split('/')[-1] == name]
    return ', '.join('`%s`' % h for h in hits[:2]) or '-'


def in_history(s):
    s2 = s.rstrip('/')
    specs = [s2, 'Design/' + s2, ':(glob)**/' + s2, ':(glob)**/' + s2 + '/**']
    return 'yes' if git('log', '--all', '--full-history', '--format=', '--name-only', '--', *specs).strip() else 'no'


def m4():
    print('## 4. References that do not resolve\n')
    tree_index()
    nums = {r[1] for r in log_rows()}
    docs = md_files(reviews=False) + ['AGENTS.md', 'CLAUDE.md']
    # (a) D numbers
    bad, cited = defaultdict(list), set()
    for p in docs:
        for i, l in enumerate(lines_of(p), 1):
            ex, rg = d_cites(l)
            cited |= ex | rg
            for n in sorted((ex | rg) - nums):
                bad[n].append('%s:%d' % (p, i))
    print('**(a) D numbers.** Distinct D numbers cited under Design/ (Reviews/ left out), in AGENTS.md and in CLAUDE.md, ranges expanded: %d. '
          'Rows in the log: %d. Cited and not a row of the log: %d.\n' % (len(cited), len(nums), len(bad)))
    if bad:
        table(['D number', 'Cited at'], [('D%d' % n, places(v)) for n, v in sorted(bad.items())])
    # (b) paths
    seen, unresolved, caseonly = Counter(), [], []
    for p in docs:
        fence = False
        for i, l in enumerate(lines_of(p), 1):
            if l.lstrip().startswith('```'):
                fence = not fence
                continue
            if fence:
                continue
            found = [(m.group(1), True) for m in LINK.finditer(l)] + [(m.group(1), False) for m in TICK.finditer(l)]
            for raw, link in found:
                got = as_path(raw, link, p)
                if got is None:
                    continue
                s, tier = got
                seen[tier] += 1
                r = resolve(s, p)
                if r == 'no':
                    unresolved.append((s, p, i, tier))
                elif r == 'case':
                    caseonly.append((s, p, i, tier))
    rows = []
    for tier in (1, 2):
        u = [x for x in unresolved if x[3] == tier]
        rows.append((tier, seen[tier], len(u), len({x[0] for x in u}), len([x for x in caseonly if x[3] == tier])))
    print('**(b) Paths.**\n')
    table(['Tier', 'Strings taken for paths', 'Citations not found in the tree', 'Distinct paths not found', 'Found only if letter case is ignored'], rows)
    hist = {s: in_history(s) for s in {x[0] for x in unresolved}}
    code = {s: len(git('grep', '-l', '-F', '-e', s.rstrip('/'), '--', '.', ':(exclude)Design/', ':(exclude)AGENTS.md',
                       ':(exclude)CLAUDE.md', ':(exclude).claude/').split()) for s in hist}
    for tier, was, title in ((1, 'yes', 'Tier 1, not found, once in the clone\'s history'),
                             (1, 'no', 'Tier 1, not found, never in the clone\'s history'),
                             (2, 'yes', 'Tier 2, not found, once in the clone\'s history'),
                             (2, 'no', 'Tier 2, not found, never in the clone\'s history')):
        group = defaultdict(list)
        for s, p, i, t in unresolved:
            if t == tier and hist[s] == was:
                group[s].append('%s:%d' % (p, i))
        table([title, 'Citations', 'Tracked files outside Design/ that hold the string', 'A file of that name elsewhere in the tree', 'Cited at'],
              [('`%s`' % s, len(v), code[s], elsewhere(s), places(v)) for s, v in sorted(group.items(), key=lambda kv: kv[0].lower())])
        print('%s: %d distinct paths, %d citations; %d of the paths are held as a string by some tracked file outside Design/.\n'
              % (title, len(group), sum(len(v) for v in group.values()), sum(code[s] > 0 for s in group)))
    if caseonly:
        table(['Found only if case is ignored', 'Cited at'], [('`%s`' % s, '%s:%d' % (p, i)) for s, p, i, _ in caseonly])
    byfile = defaultdict(Counter)
    for s, p, i, t in unresolved:
        byfile[p][t] += 1
    table(['Citing file', 'Tier 1 not found', 'Tier 2 not found'],
          [(p, c[1], c[2]) for p, c in sorted(byfile.items(), key=lambda kv: (-kv[1][1], -kv[1][2]))])
    # (c) ADR numbers
    have = Counter(int(m.group(1)) for p in glob.glob('Design/ADR/ADR-*.md') for m in [re.search(r'ADR-(\d{3})-', p)] if m)
    adrbad, adrcited = defaultdict(list), set()
    for p in docs:
        for i, l in enumerate(lines_of(p), 1):
            for m in ADRCITE.finditer(l):
                a = int(m.group(1))
                for n in (range(a, int(m.group(2)) + 1) if m.group(2) else [a]):
                    adrcited.add(n)
                    if n not in have:
                        adrbad[n].append(('%s:%d' % (p, i), l))
    print('**(c) ADR numbers.** ADR files: %d. Distinct ADR numbers cited (ranges expanded): %d. Cited with no file: %d.\n'
          % (sum(have.values()), len(adrcited), len(adrbad)))
    if adrbad:
        table(['ADR', 'Citations', 'Citing lines that say "reserve"', 'Cited at'],
              [('ADR-%03d' % n, len(v), len({w for w, l in v if re.search('reserve', l, re.I)}), places([w for w, _ in v]))
               for n, v in sorted(adrbad.items())])
    print('ADR files whose number is cited in none of those documents: %s.\n'
          % (', '.join('ADR-%03d' % n for n in sorted(set(have) - adrcited)) or 'none'))
    m4d(docs)


SECDOCS = ['GameDesign', 'Overhaul', 'MvpPlan', 'Interface', 'Tutorial', 'UIDesignSystem']
SECCITE = re.compile(r'`?\b(%s)(?:\.md)?`?(?:\]\([^)]*\))?,? (?:sections? )?(\d+(?:\.\d+)?)\b'
                     r'(?![.:]\d|\s*(December|days?|hours?|min|mm|px|%%|AU))' % '|'.join(SECDOCS))


def m4d(docs):
    heads = {}
    for d in SECDOCS:
        heads[d] = {m.group(1) for l in lines_of('Design/%s.md' % d) for m in [re.match(r'#{2,6} (\d+(?:\.\d+)*)[. ]', l)] if m}
    seen, bad = 0, []
    for p in docs:
        for i, l in enumerate(lines_of(p), 1):
            for m in SECCITE.finditer(l):
                seen += 1
                if m.group(2) not in heads[m.group(1)]:
                    bad.append(('%s:%d' % (p, i), m.group(0)))
    print('**(d) Section numbers cited with their file** (not asked for; as "`Overhaul.md` 2.19", "Interface.md 16", "MvpPlan 15"). '
          'Citations: %d. With no heading of that number in that file: %d.\n' % (seen, len(bad)))
    if bad:
        table(['Cited at', 'As written'], bad)


ADRCITE = re.compile(r'\bADR-(\d{1,3})\b(?:\s*(?:to|through|–|—)\s*ADR-(\d{1,3})\b)?')


# ---------------------------------------------------------------- 5. status paragraphs against the log
RANGE = re.compile(r'(?<![#\w])D(\d{1,3})\s*(?:to|through|–|—)\s*D(\d{1,3})\b')


def head_end(lines):
    """Number of the last line of a document's head: all that precedes the first
    '## ' heading, where a heading that begins Paused or Status still counts as head."""
    for i, l in enumerate(lines, 1):
        if l.startswith('## ') and not re.match(r'## (Paused|Status)', l):
            return i - 1
    return len(lines)


def m5():
    print('## 5. Status paragraphs against the log\n')
    rows = log_rows()
    last = rows[-1]
    print('The log\'s last row is D%d, dated %s (GameDesign.md:%d).\n' % (last[1], last[2], last[0]))
    out = []
    summary = []
    s, e = log_span()
    for p in md_files(reviews=False):
        ls = lines_of(p)
        he = head_end(ls)
        body = '\n'.join(l for i, l in enumerate(ls, 1) if not (p == GD and s <= i <= e))
        ex, rg = d_cites(body)
        top = max(ex | rg) if ex | rg else 0
        hi_head = 0
        for i, l in enumerate(ls[:he], 1):
            for m in RANGE.finditer(l):
                a, b = int(m.group(1)), int(m.group(2))
                hi_head = max(hi_head, b)
                cut = l.rfind('. ', 0, m.start())
                sent = l[cut + 2 if cut >= 0 else 0:]
                stop = sent.find('. ', m.end() - (len(l) - len(sent)))
                sent = sent if stop < 0 else sent[:stop + 1]
                sent = sent if len(sent) <= 230 else sent[:227] + '...'
                out.append(('%s:%d' % (p, i), 'D%d to D%d' % (a, b), last[1] - b, sent))
        if hi_head:
            said = set()
            for m in STRICT.finditer(body):
                said |= set().union(*d_cites(m.group(1)))
            summary.append((p, he, 'D%d' % hi_head, 'D%d' % max(said) if said else '-', 'D%d' % top,
                            len([n for n in ex if n > hi_head]), last[1] - hi_head))
    table(['Where', 'Range', 'Log\'s last row minus the range\'s end', 'Sentence (cut at 230 chars)'], out)
    table(['Document', 'Head ends at line', 'Highest D in a range in its head', 'Highest D in a "**Decided (...)" statement in it',
           'Highest D cited anywhere in it',
           'Distinct D numbers it cites above the head\'s highest', 'Log\'s last row minus the head\'s highest'], summary)


# ---------------------------------------------------------------- 6. text about retired things
RETIRED = [
    ("The Ruler's Desk", r"Ruler[’']s Desk|\bthe Desk\b|--desk"),
    ('Briefing (capital B)', r'\bBriefing\b'),
    ('Regions (capital R)', r'\bRegions\b'),
    ('Standing orders (capital S)', r'\bStanding orders\b'),
    ("Coming up, What's coming (capitals)", r"\bComing up\b|\bWhat[’']s coming\b"),
    ('The drill', r'\b[Dd]rills?\b'),
    ('The tutorial', r'[Tt]utorial'),
    ('Stage 7', r'\b[Ss]tage 7\b|\bS7\.\d'),
    ('Gate G2', r'\bG2\b'),
    ('Framing, framings', r'\bframings?\b'),
    ('Full system, Inner system, Home group (capitals)', r'\bFull system\b|\bInner system\b|\bHome group\b'),
    ('The flat 2D map', r'(?<![-\w])Flat\b(?!-)|\bflat (2D |system )?map\b|\b2D\b(?! shapes)'),
    ('Removed mockup folders', r'Mockups/(Redesign|Tutorial|Previews|CommandDashboard|D201)\b|D200/slice4|\bslice4/'
                               r'|Mockups/Overhaul/(?!README|far-colony|src)[\w-]+\.png|(?<![\w/])(Redesign|Previews|CommandDashboard|D201)/|`Tutorial/`'),
]
# A word on the same line that says the thing is gone, held or past.
GONE = re.compile(r'retire|remov|\bgone\b|\bwent\b|replac|supersed|on hold|no longer|g[ia]ves? way|not built|\bwas\b|\bwere\b'
                  r'|\bstood\b|delet|dropped|set aside|\bD117\b|SA\.9|\bD183\b|\bD219\b|\bD87\b|\bD186\b', re.I)
# A notice earlier in the same section (from the nearest heading above, of any level).
NOTICE = re.compile(r'retire|supersed|on hold|\bremoved\b|\b(is|are) gone\b|not rewritten|\bD117\b|SA\.9|\bD183\b|\bD219\b|\bD87\b|\bD186\b', re.I)
LISTING = False


def m6():
    print('## 6. Text about retired things\n')
    s, e = log_span()
    counts = defaultdict(lambda: defaultdict(lambda: [0, 0, 0]))
    listing = defaultdict(list)
    for p in md_files(reviews=False, adr=False):
        noticed = False
        for i, l in enumerate(lines_of(p), 1):
            if l.startswith('#'):
                noticed = False
            where, in_log = short(p), p == GD and s <= i <= e
            if p == GD:
                where = 'GameDesign.md, the log' if in_log else 'GameDesign.md, outside the log'
            for name, pat in RETIRED:
                if re.search(pat, l):
                    c = counts[name][where]
                    c[0] += 1
                    if not GONE.search(l):
                        c[1] += 1
                        if in_log or not noticed:
                            c[2] += 1
                            listing[name].append('%s:%d: %s' % (p, i, l[:300]))
            if NOTICE.search(l):
                noticed = True
    files = sorted({w for v in counts.values() for w in v})
    print('Lines that mention each thing, by file. Each cell holds three counts: lines that mention it; those with no word on the '
          'same line that says it is gone, held or past; and those of the second count with no notice earlier in the same section either.\n')
    table(['Thing'] + files + ['All files'],
          [[name] + ['%d / %d / %d' % tuple(counts[name][f]) if f in counts[name] else '-' for f in files]
           + ['%d / %d / %d' % tuple(sum(c[k] for c in counts[name].values()) for k in range(3))]
           for name, _ in RETIRED])
    heads = []
    for p in md_files(reviews=False, adr=False):
        ls = lines_of(p)
        at = [str(i) for i, l in enumerate(ls[:head_end(ls)], 1) if NOTICE.search(l)]
        if at:
            heads.append((short(p), ', '.join(at)))
    table(['Document whose head carries a notice (the words of NOTICE)', 'Lines of the head'], heads)
    if LISTING:
        for name, _ in RETIRED:
            print('#### ' + name + '\n')
            for x in listing[name]:
                print(x)
            print()


# ---------------------------------------------------------------- 7. ADR numbering
AMEND_HEAD = re.compile(r'^#{2,6} (Extended|Extends|Amended|Amendment|Amends|Superseded)\b', re.I)
AMEND_PARA = re.compile(r'^(\*\*|\*|- \*\*|- )?(Extended|Amended|Superseded)\b')
AMEND_LOOSE = re.compile(r'^#{2,6} .*\b(extend|amend|supersed)', re.I)


def m7():
    print('## 7. ADR numbering\n')
    files = sorted(glob.glob('Design/ADR/*.md'))
    nums = Counter()
    odd = []
    for p in files:
        m = re.match(r'ADR-(\d{3})-', os.path.basename(p))
        if m:
            nums[int(m.group(1))] += 1
        else:
            odd.append(p)
    lo, hi = min(nums), max(nums)
    table(['Measure', 'Value'], [
        ('ADR files', len(files)),
        ('numbers', 'ADR-%03d to ADR-%03d' % (lo, hi)),
        ('gaps in the sequence', ', '.join('ADR-%03d' % n for n in range(lo, hi + 1) if n not in nums) or 'none'),
        ('numbers used by two files', ', '.join('ADR-%03d' % n for n, c in nums.items() if c > 1) or 'none'),
        ('files not named `ADR-<nnn>-<slug>.md`', ', '.join(odd) or 'none'),
    ])
    rows, tot = [], Counter()
    for p in files:
        ls = lines_of(p)
        h = sum(bool(AMEND_HEAD.match(l)) for l in ls)
        q = sum(bool(AMEND_PARA.match(l)) for l in ls)
        loose = sum(bool(AMEND_LOOSE.match(l)) and not AMEND_HEAD.match(l) for l in ls)
        status = sum(bool(re.match(r'Status:.*\b(Amended|Superseded|Extended)\b', l)) for l in ls[:8])
        if h or q or loose or status:
            rows.append((short(p), h, q, loose, status, h + q + loose + status))
        tot.update(heads=h, paras=q, loose=loose, status=status,
                   adr_strict=bool(h or q), adr_any=bool(h or q or loose or status))
    table(['Measure', 'Value'], [
        ('ADRs with a heading or paragraph that begins Extended, Amended or Superseded', tot['adr_strict']),
        ('such headings (also Extends, Amends, Amendment)', tot['heads']),
        ('such paragraphs', tot['paras']),
        ('other headings that hold "extend", "amend" or "supersed" (as "Universe format 12, extended: ...")', tot['loose']),
        ('Status lines that say Amended, Superseded or Extended', tot['status']),
        ('ADRs with any of the four', tot['adr_any']),
        ('ADRs with none', len(files) - tot['adr_any']),
    ])
    rows.sort(key=lambda r: -r[5])
    table(['ADR (the ten with most)', 'Headings', 'Paragraphs', 'Other headings', 'Status line', 'All'], rows[:10])
    big = sorted(files, key=lambda p: -os.path.getsize(p))[:5]
    table(['Five largest ADRs', 'Bytes', 'Lines', 'Tokens (bytes / 4)', 'Headings of level 2'],
          [(os.path.basename(p), os.path.getsize(p), len(lines_of(p)), tok(os.path.getsize(p)),
            sum(l.startswith('## ') for l in lines_of(p))) for p in big])
    sizes = [os.path.getsize(p) for p in files]
    print('ADR sizes in bytes: median %d, mean %d, smallest %d, largest %d.\n'
          % (statistics.median(sizes), statistics.mean(sizes), min(sizes), max(sizes)))


# ---------------------------------------------------------------- 8. growth
def boundary():
    """The commits at the clone's edge. Their parents are not here, so git shows each as adding the whole tree."""
    try:
        with open(os.path.join(git('rev-parse', '--git-dir').strip(), 'shallow')) as f:
            return set(f.read().split())
    except OSError:
        return set()


def m8():
    print('## 8. Growth\n')
    rows = log_rows()
    by = Counter(d for _, _, d, _ in rows)
    edge = boundary()
    dates = git('log', '--format=%ad', '--date=short').split()
    table(['Measure', 'Value'], [
        ('commit measured', git('rev-parse', '--short', 'HEAD').strip()),
        ('is the clone shallow', git('rev-parse', '--is-shallow-repository').strip()),
        ('commits reachable from HEAD', len(dates)),
        ('of them merges', len(git('log', '--merges', '--format=%h').split())),
        ('commits at the clone\'s edge (parents missing)', len(edge)),
        ('earliest commit date', min(dates)),
        ('latest commit date', max(dates)),
        ('first date in the decision log', min(by)),
    ])
    add, rem, commits = defaultdict(Counter), defaultdict(Counter), defaultdict(set)
    out = git('log', '--no-merges', '--full-history', '--numstat', '--date=short', '--format=@%H %ad', '--', 'Design/',
              ':(exclude)' + LIVE)
    sha = date = None
    for l in out.splitlines():
        if l.startswith('@'):
            sha, date = l[1:].split()
            continue
        parts = l.split('\t')
        if len(parts) != 3 or sha in edge or parts[0] == '-':      # '-' marks a binary file
            continue
        a, r, path = int(parts[0]), int(parts[1]), parts[2]
        commits[date].add(sha)
        for key in ['Design/'] + [t for t in TOP4 if path == t]:
            add[date][key] += a
            rem[date][key] += r
    allc = Counter(dates)
    days = sorted(set(by) | set(allc))
    table(['Date', 'Decisions logged', 'Commits (all)', 'Commits touching Design/', 'Design/ +', 'Design/ -']
          + ['%s +/-' % short(t) for t in TOP4],
          [[d, by.get(d, 0), allc.get(d, 0), len(commits[d]), add[d]['Design/'], rem[d]['Design/']]
           + ['%d / %d' % (add[d][t], rem[d][t]) for t in TOP4] for d in days]
          + [['All', sum(by.values()), len(dates), sum(len(v) for v in commits.values()),
              sum(add[d]['Design/'] for d in days), sum(rem[d]['Design/'] for d in days)]
             + ['%d / %d' % (sum(add[d][t] for d in days), sum(rem[d][t] for d in days)) for t in TOP4]])
    rows2 = []
    for c in sorted(edge, key=lambda c: git('show', '-s', '--format=%ad', '--date=iso-strict', c)):
        cells = [c[:7], git('show', '-s', '--format=%ad', '--date=short', c).strip()]
        for t in TOP4:
            blob = git('show', '%s:%s' % (c, t))
            cells.append(blob.count('\n') if blob else '-')
        blob = git('show', '%s:%s' % (c, GD))
        cells.append(len(log_rows(blob.split('\n'))) if blob else '-')
        rows2.append(cells)
    rows2.append(['HEAD', max(dates)] + [len(lines_of(t)) for t in TOP4] + [len(rows)])
    table(['State at', 'Date'] + ['%s lines' % short(t) for t in TOP4] + ['Rows in the log'], rows2)
    # rows of the log changed in place after they were logged
    out = git('log', '--no-merges', '--full-history', '-p', '-U0', '--format=%x01%H', '--', GD)
    rewrote, sha, gone, came = defaultdict(set), None, set(), set()
    for l in out.splitlines() + ['\x01end']:
        if l.startswith('\x01'):
            if sha and sha not in edge and gone & came:
                rewrote[sha] = gone & came
            sha, gone, came = l[1:], set(), set()
        elif l[:1] in '+-' and ROW.match(l[1:]):
            (came if l[0] == '+' else gone).add(int(ROW.match(l[1:]).group(1)))
    touched = Counter(n for v in rewrote.values() for n in v)
    print('Commits in the clone (merges and the edge left out) that rewrite a row already in the log: %d; distinct rows rewritten: %d; '
          'rows rewritten in three or more commits: %s.\n'
          % (len(rewrote), len(touched), ', '.join('D%d (%d)' % (n, c) for n, c in sorted(touched.items()) if c >= 3) or 'none'))


# ---------------------------------------------------------------- 9. what one decision touches
def review_only(commit):
    """True for a commit that changes nothing outside the review in progress."""
    names = [n for n in git('show', '--format=', '--name-only', commit).splitlines() if n]
    return bool(names) and all(n.startswith(LIVE) for n in names)


def m9():
    print('## 9. What one decision touches\n')
    subj = re.compile(r'\bD[0-9]+\b')
    picked = []
    for l in git('log', '--no-merges', '--format=%h\t%ad\t%s', '--date=short').splitlines():
        h, d, s = l.split('\t', 2)
        if subj.search(s) and not review_only(h):
            picked.append((h, d, s))
        if len(picked) == 20:
            break
    rows, nd, no, nt = [], [], [], []
    for h, d, s in picked:
        names = [n for n in git('show', '--format=', '--name-only', h).splitlines() if n]
        des = [n for n in names if n.startswith('Design/')]
        nd.append(len(des))
        no.append(len(names) - len(des))
        nt.append(len(names))
        rows.append((h, d, s, len(des), ', '.join(short(n) for n in des) or '-', len(names) - len(des)))
    table(['Commit', 'Date', 'Subject', 'Files under Design/', 'Which', 'Files outside Design/'], rows)
    table(['Over the %d commits' % len(picked), 'Median', 'Largest', 'Smallest'], [
        ('files under Design/', num(statistics.median(nd)), max(nd), min(nd)),
        ('files outside Design/', num(statistics.median(no)), max(no), min(no)),
        ('files in all', num(statistics.median(nt)), max(nt), min(nt)),
    ])
    often = Counter(short(n) for h, _, _ in picked for n in git('show', '--format=', '--name-only', h).splitlines()
                    if n.startswith('Design/'))
    table(['File under Design/', 'Of the %d commits, how many changed it' % len(picked)], often.most_common(8))


# ---------------------------------------------------------------- 10. number collisions
WORDS = re.compile(r'renumber|\bwas D\d+\b|\bmoved to D\d+\b|\b(was|formerly|moved to) ADR-\d+\b(?![’\'])|\bformerly D\d+\b', re.I)


def rows_at(commit):
    blob = git('show', '%s:%s' % (commit, GD))
    return {n: ROW.match(l).group(3) for _, n, _, l in log_rows(blob.split('\n'))} if blob else None


def m10():
    print('## 10. Number collisions\n')
    edge = boundary()
    # (i) the words, in subjects and bodies
    said = [l for l in git('log', '--all', '--format=%h %ad %s%n%b%x00', '--date=short').split('\x00')
            if WORDS.search(l) and not review_only(l.split()[0])]
    # (ii) the words, in added or removed lines under Design/, AGENTS.md and CLAUDE.md
    hits, sha, full = defaultdict(list), None, None
    out = git('log', '--all', '--no-merges', '--full-history', '-p', '-U0', '--date=short', '--format=%x01%H %ad %s',
              '--', 'Design/', 'AGENTS.md', 'CLAUDE.md', ':(exclude)Design/Reviews/')
    renum = defaultdict(list)
    gone, came, infile = {}, {}, None

    def flush():
        for (date, key), n in gone.items():
            m = came.get((date, key))
            if m is not None and m != n:
                renum[sha].append('D%d to D%d' % (n, m))
        gone.clear()
        came.clear()

    for l in out.splitlines():
        if l.startswith('\x01'):
            flush()
            full, sha = l[1:41], l[1:8] + l[41:]
        elif l.startswith('+++ ') or l.startswith('--- '):
            infile = l[6:] if l.startswith('+++ b/') else infile
        elif sha and full not in edge and l[:1] in '+-':
            if WORDS.search(l):
                hits[sha].append((infile, l[:1], WORDS.search(l).group(0)))
            m = ROW.match(l[1:])
            if m and infile == GD:
                (came if l[0] == '+' else gone)[(m.group(2), m.group(3)[:60])] = int(m.group(1))
    flush()
    # (iii) ADR files renamed to another number
    moved = []
    for l in git('log', '--all', '--full-history', '-M', '--diff-filter=R', '--name-status', '--format=%x01%h %ad %s',
                 '--date=short', '--', 'Design/ADR/').splitlines():
        if l.startswith('\x01'):
            sha = l[1:]
        elif l.startswith('R'):
            _, a, b = l.split('\t')
            na, nb = re.search(r'ADR-(\d+)', a), re.search(r'ADR-(\d+)', b)
            if na and nb and na.group(1) != nb.group(1):
                moved.append((sha, a, b))
    table(['Search', 'Found'], [
        ('commits whose subject or body says renumber, `was D<n>`, `moved to D<n>`, `formerly D<n>` or the same of an ADR', len(said)),
        ('commits whose diff under Design/, AGENTS.md or CLAUDE.md adds or removes a line with those words', len(hits)),
        ('commits whose diff of the log takes a row out under one number and puts the same text (first 60 chars, same date) in under another', len(renum)),
        ('commits that rename an ADR file to another number', len(moved)),
    ])
    for head, items in ((['Subjects and bodies'], [(x.strip().split('\n')[0],) for x in said]),
                        (['Diff lines with the words', 'File, side of the diff, words'],
                         [(k, '; '.join(sorted({'%s %s "%s"' % (short(f or ''), s, w) for f, s, w in v}))[:300]) for k, v in hits.items()]),
                        (['Rows renumbered in a diff', 'From and to'], [(k, ', '.join(v)) for k, v in renum.items()]),
                        (['ADR files renamed to another number', 'From', 'To'], moved)):
        if items:
            table(head, items[:12])
    # (iv) merges whose two parents both added rows to the log
    merges = [l.split() for l in git('log', '--all', '--merges', '--format=%h %ad %p', '--date=short').splitlines()]
    both_added, both_changed, nobase, clash, renumbered = [], 0, 0, [], []
    for h, d, *ps in merges:
        if len(ps) != 2:
            continue
        base = git('merge-base', ps[0], ps[1]).strip()
        if not base:
            nobase += 1
            continue
        b, r1, r2, res = rows_at(base), rows_at(ps[0]), rows_at(ps[1]), rows_at(h)
        if b is None or r1 is None or r2 is None or res is None:
            nobase += 1
            continue
        a1, a2 = set(r1) - set(b), set(r2) - set(b)
        c1 = {n for n in r1 if r1[n] != b.get(n)}
        c2 = {n for n in r2 if r2[n] != b.get(n)}
        if c1 and c2:
            both_changed += 1
        if a1 and a2:
            same = sorted(n for n in a1 & a2 if r1[n][:60] != r2[n][:60])
            lost = sorted(n for side, add in ((r1, a1), (r2, a2)) for n in add
                          if res.get(n, '')[:60] != side[n][:60] and side[n][:60] in {t[:60] for t in res.values()})
            both_added.append((h, d, git('show', '-s', '--format=%s', h).strip()[:70],
                               ', '.join('D%d' % n for n in sorted(a1)), ', '.join('D%d' % n for n in sorted(a2)),
                               ', '.join('D%d' % n for n in same) or 'none'))
            if same:
                clash.append(h)
            if lost:
                renumbered.append((h, lost))
    table(['Merges', 'Count'], [
        ('merge commits in the clone (all refs)', len(merges)),
        ('merges whose merge base or log could not be read (the clone\'s edge)', nobase),
        ('merges where both parents changed a row of the log since the base', both_changed),
        ('merges where both parents added rows to the log since the base', len(both_added)),
        ('of those, merges where the two parents gave one number to two different rows', len(clash)),
        ('of those, merges whose result carries a parent\'s new row under another number', len(renumbered)),
    ])
    if both_added:
        table(['Merge (the ten latest)', 'Date', 'Subject', 'First parent added', 'Second parent added', 'Same number, different row'], both_added[:10])
    # (v) merges whose message lists the files that conflicted
    listed = Counter()
    named = []
    for rec in git('log', '--all', '--merges', '--format=%h %ad %s%n%b%x00', '--date=short').split('\x00'):
        files = re.findall(r'^#?\s+(\S+)$', rec.split('Conflicts:', 1)[1], re.M) if 'Conflicts:' in rec else []
        if files:
            listed['merges'] += 1
            for f in files:
                listed[f] += 1
            if GD in files:
                named.append(rec.strip().split('\n')[0][:110])
    design = sorted(((f, c) for f, c in listed.items() if f.startswith('Design/')), key=lambda kv: -kv[1])
    print('Merge commits whose message lists conflicted files: %d. Files under Design/ in those lists: %s.\n'
          % (listed['merges'], ', '.join('%s in %d' % (short(f), c) for f, c in design) or 'none'))
    if named:
        table(['Merges that list a conflict in GameDesign.md'], [(n,) for n in named])
    # (vi) what the tree itself says
    found = []
    for p in md_files(reviews=False) + ['AGENTS.md', 'CLAUDE.md']:
        for i, l in enumerate(lines_of(p), 1):
            m = WORDS.search(l) or re.search(r'\bnumber is \d+, not \d+|ADR-\d+ (is|are|was) reserved|\breserves? ADR-\d+', l)
            if m:
                found.append(('%s:%d' % (p, i), m.group(0)))
    table(['Lines in the tree with those words, or "reserved"', 'Words matched'], found)


# ---------------------------------------------------------------- 11. what a reader must load
TOPICS = [
    ("(a) gate G1B's pass conditions", [
        ('G1B', r'\bG1B\b'),
        ('G1B on a line that also says pass, fail, judge, gate or condition', r'(?=.*\bG1B\b)(?=.*(pass|fail|judg|\bgate|condition))'),
        ('wider: G1B, "B\'s gate", "sends B back", D141, D158', r'\bG1B\b|B[’\']s gate|sends B back|\bD141\b|\bD158\b')]),
    ('(b) the supply rule', [
        ('supply rule, supply-rule, SUPPLY_RULE', r'supply[ -]?rule|SUPPLY_RULE'),
        ('wider: also "keep N days", "the keep"', r'supply[ -]?rule|SUPPLY_RULE|\bkeeps? \d+ days|\bthe keep\b')]),
    ('(c) motion or animation on the screen', [
        ('animat..., motion', r'animat|\bmotion\b'),
        ('animat..., and motion where "in" does not stand before it', r'animat|(?<!in )(?<!In )\bmotion\b'),
        ('wider: also transition, fade, pulse, glide, ease, drift, blink, flash, flicker, shimmer',
         r'animat|\bmotion\b|\btransition|\bfad(e|es|ed|ing)\b|\bpuls|\bglid|\beas(e|es|ed|ing)\b|\bdrift|\bblink|\bflash|\bflicker|\bshimmer')]),
    ("(d) the governor's requests", [
        ('governor and request on one line', r'(?=.*governor)(?=.*\brequest)'),
        ('wider: request, requests, requested', r'\brequest(s|ed)?\b')]),
    ('(e) the empty visit and its ceiling', [
        ('"empty visit"', r'empty visit'),
        ('visit and empty on one line', r'(?=.*\bvisits?\b)(?=.*\bempty\b)'),
        ('visit and empty on one line with ceiling, "in 5" or "1 in 10"', r'(?=.*\bvisits?\b)(?=.*\bempty\b)(?=.*(ceiling|\bin 5\b|1 in 10))'),
        ('wider: visit and empty, "nothing to decide", "decided nothing", "nothing to do", "All quiet"',
         r'(?=.*\bvisits?\b)(?=.*\bempty\b)|nothing to decide|decided nothing|nothing to do\b|all quiet')]),
]


def m11():
    print('## 11. What a reader must load\n')
    s, e = log_span()
    docs = md_files(reviews=False)
    nonblank = wrapped = 0
    for p in docs:
        ls = lines_of(p)
        for prev, l in zip(ls, ls[1:]):
            nonblank += bool(l.strip())
            wrapped += bool(l.strip() and prev.strip() and not re.match(r'\s*([-*+] |\d+\. |\||#|>|```)', l)
                            and not re.match(r'\s*(\||#|```)', prev))
    print('A paragraph, a list item and a table row are each one line in these documents: of %d non-blank lines under Design/ '
          '(Reviews/ left out), %d carry on a paragraph from the line above. So "the matching lines" below are the matching paragraphs.\n'
          % (nonblank, wrapped))
    for title, pats in TOPICS:
        rows, detail = [], None
        for name, pat in pats:
            rx = re.compile(pat, re.I)
            per, sections, logrows, mbytes = Counter(), set(), 0, 0
            for p in docs:
                head = ''
                for i, l in enumerate(lines_of(p), 1):
                    if l.startswith('#'):
                        head = l
                    if rx.search(l):
                        per[p] += 1
                        sections.add((p, head))
                        mbytes += len(l.encode('utf-8')) + 1
                        logrows += p == GD and s <= i <= e
            whole = sum(os.path.getsize(p) for p in per)
            rows.append((name, len(per), sum(per.values()), len(sections), logrows, tok(whole), tok(mbytes)))
            if detail is None:
                detail = per
        print('**%s**\n' % title)
        table(['Pattern (its expression is in TOPICS)', 'Files', 'Matching lines', 'Sections they sit in', 'Of the lines, rows of the log',
               'Tokens, the files whole', 'Tokens, the matching lines only'], rows)
        table(['Files for the first pattern', 'Matching lines', 'Tokens, the file whole'],
              [(short(p), c, tok(os.path.getsize(p))) for p, c in sorted(detail.items(), key=lambda kv: (-kv[1], kv[0]))])


MEASURES = {}

if __name__ == '__main__':
    MEASURES.update({k: v for k, v in globals().items() if re.match(r'm\d+$', k)})
    LISTING = 'list' in sys.argv
    want = [a for a in sys.argv[1:] if a != 'list'] or sorted((k[1:] for k in MEASURES), key=int)
    for w in want:
        MEASURES['m' + w]()
````
