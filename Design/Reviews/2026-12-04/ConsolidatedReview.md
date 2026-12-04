# Vector:Zero — Consolidated Design Review

Review date: 4 December 2026. Lead reviewer's consolidation of ten independent specialist reviews, a scenario stress test, and one round of cross-agent debate.

**Status of everything in this file.** This is a review. Nothing in it is a design decision. Where it proposes a change to the game, the change is a proposal for the owner, who alone decides (`AGENTS.md`; `GameDesign.md` section 1). The proposed text for `GameDesign.md` is in [ProposedDesignChanges.md](ProposedDesignChanges.md); the decisions the owner is asked to take are in [OwnerDecisionBacklog.md](OwnerDecisionBacklog.md).

## Contents

1. [Review record](#1-review-record): what was reviewed, what was unavailable, how the review was run and its limits
2. [Verdict and root causes](#2-verdict-and-root-causes)
3. [The nine hypotheses](#3-the-nine-hypotheses) H1–H9
4. [Consolidated findings](#4-consolidated-findings) F-01 to F-29
5. [Scenario stress tests](#5-scenario-stress-tests), twelve scenarios
6. [Cross-agent debate](#6-cross-agent-debate): seven motions, what was settled, what was not
7. [The three highest-priority problems: solutions compared](#7-the-three-highest-priority-problems-solutions-compared)
8. [Proposed design direction and prioritised recommendations](#8-proposed-design-direction-and-prioritised-recommendations)
9. [The eleven closing questions](#9-the-eleven-closing-questions)

Appendix A: scores by seat. Appendix B: where each deliverable is.

## 1. Review record

### 1.1 What was reviewed

| Item | Value |
|---|---|
| Repository | `Zwaliebaba/VectorZero` |
| Reviewed branch | `main` |
| Reviewed commit | `abe29a56e1fa03eb92b680d4b5a94d4e8996e90a` ("Picture updated", 3 December 2026, 22:12 +0100) |
| Review branch | `claude/vector-zero-design-review-wtzxp6`, created from that commit |
| Review directory | `Design/Reviews/2026-12-04/` |

Read in full by every reviewer: `Design/GameDesign.md` (decisions D1–D32), `Design/MvpPlan.md` (stages S0–S6), `Design/DesignPartnerPrompt.md`, and `Design/Mockups/VECTOR_ZERO Command Console.webp`. Read for constraints: `AGENTS.md`, `.github/pull_request_template.md`, `.github/workflows/build.yml`.

Read as history only, recovered from git and not part of the current tree: `Design/PaperPlaytest.md` (added in `cb7bf77`, removed in `731ad0f`) and `Design/Mockups/MainScreenMockup.png` (the first mockup, removed in `85f0fee`).

`GameDesign.md` and `MvpPlan.md` were not modified. No production code exists and none was written.

### 1.2 Source material that was unavailable

- **There is no code, no prototype, no ADR and no playtest result.** `Design/Playtests/` does not exist. Every decision D1–D32 carries the same date, 3 December 2026. Nothing in the design has yet met a player, including its owner. This review therefore tests the design against arithmetic and against itself, not against play. No evidence or playtest result has been invented; where a claim needs play to settle it, the claim is labelled a hypothesis.
- **`GameDesign.md` section 4.2 links to a file that no longer exists** (`Mockups/MainScreenMockup.png`) and describes that older image ("a different working title … set in our Solar System"). The image now in the tree is a later one that the design document does not describe and to which it gives no status. Both were reviewed; the discrepancy is finding F-12.
- **The sibling repositories** that `AGENTS.md` names as the origin of its rules (`Outpost.Warzone`, `Nomad-Commander`) were outside this review's access. Effort estimates therefore assume nothing is carried over from them, and say so.
- **The design partner's raid plan** (MvpPlan 11, S6.1) does not exist yet, by design.
- **Reference games.** Lessons drawn from EVE Online, OGame, Travian, Neptune's Pride, Subterfuge, Distant Worlds, Aurora 4X, Hades' Star and others come from the reviewers' general knowledge and were not checked against sources. Each specialist hedges such claims where unsure. None of this review's findings rests on one.
- **Orbital parameters.** The documents give neither the star's mass nor any orbital radius. Where the physics review needed them it assumed one solar mass, a giant planet at 5 AU and moons at the Galilean radii, and marks every such figure "assumed".

### 1.3 How the review was executed, and its limits

**Actual independent sub-agents were used; the specialist reviews were not simulated in sequence.** Ten separate agent instances were started in parallel, one per specialist role. Each had its own context, received a common brief and an individual assignment, read the source documents itself, and wrote its review without access to any other specialist's work. The eleventh role, the lead reviewer, is the orchestrating session that wrote this file.

| Phase | What happened |
|---|---|
| 1. Independent reviews | Ten parallel agents, forbidden to open any other file in the review directory. Two reported seeing other reviews' file names in a directory listing; none opened one. Output: `AgentReviews/Agent01…Agent10`. |
| 2. Scenario stress tests | Each of the twelve scenarios was assigned to two to four specialists and walked independently inside Phase 1. The lead consolidated them (section 5). |
| 3. Cross-agent debate | The same ten agent instances were resumed with their Phase 1 context, given all ten reviews, seven motions and a list of the specific points on which another specialist contradicted them. Each wrote one rebuttal. Output: `AgentReviews/Debate/`. One round was run; there was no second exchange, so some replies to challenges stand unanswered and are recorded as such (section 6). |
| 4. Consolidation | The lead read all twenty documents, re-derived the key figures independently before reading the physics review, adjudicated conflicts and wrote the five deliverables. |

Limits that the owner should weigh:

1. **The reviewers are instances of one AI model.** "Independent" here means separate context and no sight of each other's findings. It does not mean independent minds. Blind spots may be shared, and agreement between these reviews is weaker evidence than agreement between ten human specialists would be. Agreement reached by arithmetic from the documents' own numbers is the exception: anyone can check it.
2. **Nobody played anything.** Every statement about feel, fun, retention or motivation is a hypothesis.
3. **Effort figures are one reviewer's estimates** under stated assumptions (Agent 10), not measurements.
4. **Arithmetic was checked by scripts kept outside the repository.** The scripts are not part of the deliverable; every figure is given with its formula so that it can be checked by hand. Where two specialists computed the same quantity they agree to within their stated assumptions (for example, the share of short decision windows a four-visit player catches is 17–19% for a one-hour window in four separate reviews).
5. **Scores are judgements.** The scale's top mark requires evidence from play, and there is none, so 5 was not available for anything.

### 1.4 Finding identifiers

Specialist findings keep their own prefixes: CD (Creative Director), GD (4X), PX (Player Experience), MM (MMO), EC (Economy), MS (Military), UX, PH (Physics), AD (Adversarial), PR (Producer). Consolidated findings are numbered F-01 to F-29. GameDesign sections are cited as "GD 7.2", MvpPlan sections and tasks as "MP 2.10" or "S4.3", decisions as "D13".

## 2. Verdict and root causes

### 2.1 Verdict

Vector:Zero has one idea worth a game, and none of the ten reviewers could name a shipped persistent strategy game built on it: the ruler is in exactly one place, and everything they know and everything they order crosses real distance no faster than light. Round that idea the documents have built a careful model of how a ruler *hears* and *answers*. They have not yet designed what a ruler *wants*, what it costs to hold what they have, or what an attacker does. And the plan tests the one question on which everything rests, whether commanding by report is fun, after four fifths of the build, on the person who wrote the rules.

Nothing found here is fatal, and almost nothing calls for a bigger game. The largest improvements are subtractions, re-pointings and one change of order.

### 2.2 Six root causes

The ten reviews contain about 120 findings. Read together they reduce to six causes. A recommendation that treats a finding without its cause will be undone by the next decision.

**RC-1 — The design specifies how the ruler hears and answers, not what the ruler intends.** All five catalogue situations happen to the player. Direct orders are one word, "Open" (GD 5.2). Three of the four Xs are empty (GD 6). There is no scouting order, no mission, no stated payoff for an attack, and so no offence; an AI that "picks from the same catalogue" (D19) can therefore only react as well. The MVP's empire can only shrink. Honours are received, not chosen. Six specialists reached this independently from six different starting points (CD-3, GD-1, PX-5, UX-8, PR-4, MS-8). *Consequences:* F-01, F-04, F-11, F-19, F-22, F-25.

**RC-2 — The design credits to light what absence and flight time actually do.** At every distance a player reaches in the first two months, light is the smallest of three delays. A report waits 3.3 hours on average for a player who visits four times a day; a 40-minute light delay sits beneath that and changes nothing. Light delay first decides who acts in weeks 6–8, and by one reviewer's count touches about 1% of first-month decisions. Even at five light-hours the ten-hour round trip fits inside every siege clock, so the far region is not autonomous either; that begins near twelve light-hours, 27 days' flight away. What the delay really supplies is *fairness at range* (checking every half hour gains nothing five light-hours out), and that is silent near home, where newcomers live and where presence pays most. Because the design believes light is doing the work, it computes "exposed" against the wrong attacker, tells the far-frontier story with examples in which infinite light speed would change nothing, and describes itself by a mechanic a newcomer will not meet for six weeks. *Consequences:* F-03, F-06, F-07, F-24.

**RC-3 — Every protection was designed for the defender's walls, and for one night.** "Home endures" and the 24-hour clock are good, cheap, enforceable rules. But forces, convoys, an absence of more than a night, repeated plunder, the besieger's costs and the attacker's motive are all undefined. The result is that the night raid survives in a new form (kill the guard and start every clock while the owner sleeps), threat is free while every response costs, a hopeless siege is a three-day countdown, and D12's one-week yardstick is broken by D11's own example. *Consequences:* F-05, F-06, F-08, F-18, F-19.

**RC-4 — A universe that never resets was decided before anything that would make it sustainable.** Nothing drains wealth or strength. No rule says where a newcomer starts, and the design's examples contradict each other on it. A lone human, which at hobby population is the steady state and not the launch state, runs out of world after the first conquest. The delay, the one brake on size, binds a lone sprawling ruler and is switched off by an alliance or a second account. D17 is the least reversible decision in the document and the last one that anything planned can test. *Consequences:* F-15, F-16, F-20, F-23, F-26, F-27.

**RC-5 — The work is ordered by what is satisfying to build, not by what is most likely to be wrong.** GD 9 ranks "commanding by report and doctrine may not be fun" as the risk beside which "nothing else matters", and D30 then moves its test behind 31 of 43 tasks. The fortnight that finally answers it has one subject, the author; a visit pattern prescribed by the protocol; a scenario with nothing to want; and a window shorter than the scenario's own 17-day transit. It is a valid test for *stopping* and not for *going on*. *Consequences:* F-02, F-11, F-17.

**RC-6 — Three documents written in one day have already drifted apart.** The mockup contradicts the design in eleven places and shows percentages no rule can compute. GD 4.2 describes a deleted image. One figure in the design is wrong and nine are inconsistent. The flight model has no reference frame and cannot perform the encounters the catalogue describes. "Decided" is attached to statements that depend on open ones (D12 has no unit; D17 has no placement rule; D16's two protections are contradicted by the plan's own sensor table). *Consequences:* F-09, F-12, F-13.

### 2.3 What should not change

The review's brief was to challenge everything (D8). These survived every challenge, including the adversarial one, and should be protected through any later trade:

1. **One seat of command; one point of view (D5).** The most original decision in the document, and the one that keeps the information model honest.
2. **The truth/belief boundary enforced by the build (MP 2.5, S3.5).** A client that never holds the truth cannot be made to show it. It cannot be retrofitted, and it is the genre's most valuable anti-cheat property for free.
3. **The 1 : 1 clock and the real speed of light (D1).** They cost the server nothing, let an arrival read "Thursday 14:20" on the player's own clock, and put 10–100 AU at 1.4–14 light-hours, the length of a human day. Compressing the clock would shrink the delay with it.
4. **Speed, propellant and brightness as one choice (D22, D27).** One dial sets time, cost and visibility. Stealth has a clean law that needs no tuning to exist: *warning × dark approach time = distance ÷ thrust*.
5. **The 24-hour floor and the home that endures (D11, D13),** as rules; their coverage is what needs work.
6. **The shown risk and the last transmission (D11).** The contract that makes an unseen loss fair, and the game's best theatre.
7. **Earliest confirmation (GD 4.2 point 3; S3.3).** The one number unique to this game, and its best device for anticipation.
8. **Words are instant; deeds obey light (D15).** Honest, enforceable, and it makes a small local ally valuable to a large distant one.
9. **Regional pools with real convoys (D21); a fixed catalogue instead of scripting (D7).**
10. **No daily rewards, streaks or energy.** The game says when it does not need the player. Keep that even if the visit log disappoints.

## 3. The nine hypotheses

Verdicts are the lead's, after weighing the specialists' verdicts against each other. "Confirmed" means it follows from the documents by arithmetic or logic. Nothing here was observed in play.

| | Hypothesis | Verdict |
|---|---|---|
| H1 | The game becomes an inbox | **Confirmed in structure; unproven in feel** |
| H2 | The defining mechanic arrives too late | **Confirmed, in a stronger form than stated** |
| H3 | Automation removes player agency | **Partly confirmed** as a tendency of the rules |
| H4 | Frequent activity remains optimal | **Refuted for settlements; confirmed for forces, near-home decisions, relief and the first week** |
| H5 | Persistence creates permanent winners | **Partly confirmed**; cannot be sized while the economy is open |
| H6 | Waiting is not gameplay | **Partly confirmed**: every wait has an end and no middle |
| H7 | The MVP validates the wrong experience | **Confirmed as to coverage, order and subject** |
| H8 | Realism conflicts with enjoyment | **Partly confirmed, and not where expected** |
| H9 | Existing decisions contradict each other | **Confirmed for two of the five pairs, partly for three; and at least twenty further inconsistencies** |

### H1 — The game becomes an inbox

GD 9, risk 1, defines "the whole game" as "read a report, decide or set a standing answer, wait, read the outcome". The digest is the first tab (GD 4.2); optional play arrives as digest entries too (D24); all five catalogue situations are threats; GD 5.2 is the single word "Open"; GD 6 leaves "exploring, expanding and fighting" uncovered. The tilt grows with scale: D23's first day is all initiative, D9's month-3 morning is six items to answer. The interface repeats it: a count badge, unread dots, category filters, a reading pane and a Send button are the grammar of a mail client, and in both mockups a draft order is the child of a report (UX-8).

**The proactive chain the owner proposes (objectives → planning → allocation → delegated execution → delayed intelligence → adaptation) is the right repair, and most of its links already exist in pieces:** milestones (D25), propellant allocation (D22), doctrine (D7), the seat and the map of beliefs (D5). What is missing is the object that joins them. Three specialists independently designed that object and arrived at nearly the same thing: an *operation* (Agent 02), *mission orders* (Agent 06), *operations and aims* (Agent 01). Section 7 compares the alternatives.

*What would settle the "feel" half:* the share of actions a player starts unprompted. Under about one in five over a fortnight, it is an inbox in fact.

### H2 — The defining mechanic arrives too late

This was the most thoroughly confirmed hypothesis: five specialists computed it separately and the lead's own check agrees.

| Distance from the seat | One-way light | Flight at 1 g | Flight ÷ light | Light as a share of a report's age when read |
|---|---|---|---|---|
| 400,000 km (a moon hop) | 1.3 s | 3.5 h | 9,600 | 0.01% |
| 2.4 AU (Vesper) | 20 min | 4.4 days | 320 | 9% |
| 4.8 AU (D17's next neighbourhood) | 40 min | 6.3 days | 226 | 17% |
| 14.4 AU | 2 h | 10.9 days | 130 | 38% |
| 36 AU (the Pale) | 5 h | 17.2 days | 82 | 60% |
| 87 AU | 12 h | 26.6 days | 53 | 79% |
| 1,000 AU | 5.8 days | 90 days | 16 | 98% |

The last column assumes visits at 07:00, 12:30, 19:00 and 22:30, for which a report waits 3.27 hours on average before anyone reads it.

Four things follow.

1. **In the first month light delay changes about one decision in a hundred**, with a ceiling of 2.7% and a floor of zero (CD-1). D23's "first taste of the delay" in week 2 is a 40-minute-old report about a ship that flew for six days.
2. **The delay cannot arrive much sooner under D1 and D2.** Flight time and light time are tied by `T² = 4·L·c ÷ a`. At 1 g, anything one light-hour away is 7.7 days' flight; two, 10.9 days; five, 17.2 days. Thrust is the only free physical parameter (PH).
3. **When it does arrive, at five light-hours, it still does not make the frontier autonomous.** A ten-hour round trip fits inside a 24-hour siege clock, so the player still decides every siege there (PH-2, and Agent 02 independently). The round trip reaches the clock only at twelve light-hours (87 AU, 27 days out) for an outpost and thirty-six light-hours for a developed settlement. What the delay removes at five light-hours is every decision with a window shorter than about ten hours: contacts, fights, convoys.
4. **The design's own far-frontier stories do not depend on light.** In D7, D11 and D15 the event happens at 02:00 while the player sleeps. With infinite light speed the 07:00 reports of D7 and D11 read the same, and D11's outpost was lost because help was 12 days away, not because the news was five hours old. D3's stated reason for the far regime is also wrong as worded: at 1,000 AU the news (5.8 days) is still 15.6 times faster than the fleet (90 days).

**Lead's conclusion.** What a player experiences from the first session is not light delay. It is three things that are true at every distance: distance is time; the empire acts on the ruler's standing word while the ruler is away; and everything read has an age. Light is the law that makes the second of these fair, and the far end of the first. The game should describe itself that way, show old light in the first ten minutes, and bring the first hours-delayed asset forward from weeks 6–8 to about week 3. Section 7 compares the ways to do it.

### H3 — Automation removes player agency

D10 fixes the length of a visit and D9 its item count ("about six items, the same as in week 2"). D9 requires a governor "at least as effective as managing by hand". Agent 02 checked the catalogue against the plan's own fight rules and found about six of fifteen responses to be live choices; Agent 06 found the same independently. With one best answer in most cells, a competent player fills the doctrine table in week one and rarely returns. No decision says what becomes deeper as the empire grows. The decisions that would (development policy, alliances, war aims) are all open.

Two corrections to the hypothesis as put. First, the far player is less automated than D7 and D9 suggest: inside about eight to twelve light-hours a direct order still arrives within the siege clock, so the far regions need plain orders at least as much as doctrine, and plain orders are the least designed part of the game. Second, weaker governors are not the answer. A ladder is: each scale of empire automates the decisions of the scale below and adds one of its own.

*What would settle it:* doctrine changes per week over a long accelerated run. If they fall to zero after week one and nothing rises in their place, H3 is confirmed.

### H4 — Frequent activity remains optimal

The 24-hour floor does what it claims for settlements, in every time zone, for anyone who visits at least twice a day. That part of the promise holds. Four things remain that reward being at the screen:

| What presence buys | Evidence |
|---|---|
| A decision in person near home | Act-by windows there are one to two hours (MP 2.10). Four visits a day catch 17–36% of them; checking every half hour, 71–76%; a bot, all. When the attacker picks the hour, a four-visit player catches none. |
| The forces themselves | A guard that stands against double its strength is destroyed on arrival for one enemy point. Awake, the owner could have moved it away for no propellant. Eight points is sixteen days of Home's output (AD-1). |
| Relief | No standing answer sends a force to another settlement. At the Pale, whether Farpoint is relieved depends on whether a report happens to land on a visit: 14.0 hours of budget if it does, 5.5 if the owner sleeps on it (MS-4). |
| The first week | D23's builds "in minutes", with no queue mentioned, make the opening a checking race. |

One worked case shows the possible size (MS-3): an attacker of 9 against the scenario's Home forces of 8. With the owner present, the squadron reaches the threatened moon first, fights dug in and holds. With the owner absent, the same squadron arrives as relief without the bonus and loses on five rolls in six. Same forces, opposite results, decided by one hour. The case depends on a reading of the fight rule that the plan leaves unstated (whether the dug-in point counts towards "the side with more left"); on the other reading the two come out alike, and what presence buys is the rest of the table: a fleet moved out of the way and relief started hours sooner.

The "always-on edge", how much shorter the command loop is for a player who never leaves, is 4,400-fold at home, 5.9-fold at Vesper, 1.33-fold at the Pale and 1.01 at 1,000 AU (PH, table A). Delay is the casual player's protection, and the early game has none of it.

**Verdict:** overnight play is not *required* to keep what the walls hold. It is still *rewarded*, in exactly the zone where every newcomer spends their first month.

### H5 — Persistence creates permanent winners

Existence is well protected: a player cannot be removed (D11), nothing falls in under a day (D13), a relief force covers only 0.12 AU inside a 24-hour clock so power is local, and a hard-burning fleet is watched for days. That is a real and cheap defence against a system-wide hegemon, and the document does not claim it.

Relevance is not protected. Left alone for fourteen days the MVP scenario gains 74% in materials and 48% in propellant; at the same rates two years buys 365 points of strength against a month-3 empire's 14 (EC-1). No decided rule makes holdings cost more as they grow, and four concentrate them: governors must be as effective as managing by hand (D9); no war removes a rival (D11); the estates of those who quit pass to the neighbours who stayed (D20 with D26); and the oldest players hold the middle of the map. An alliance in a voice chat is exactly the "several seats" D5 set aside for good, so the delay binds the lone sprawling ruler and not the federation of compact empires (MM-4).

*What would settle it:* a headless two-year run, veteran against a newcomer who joins at month 21, with and without a drain.

### H6 — Waiting is not gameplay

Every wait in this game has a known end: the earliest confirmation, the timeline. That is half of anticipation, and the design has it where most slow games do not. The other half is missing in three ways. Nothing happens in the middle: a force in transit offers no decision for 4 to 54 days, and a recall after t days costs t to stop and 2t to return. Often nothing the player chose is at stake: waiting for the result of something you did not aim at is only waiting. And where the fight rules are public and deterministic, an outcome against a known force can be worked out in advance, so only hidden information leaves anything to wait for. The mockup's own timeline shows four beats in sixteen days, one per twelve visits.

The physics offers one mid-flight decision for nothing. The flip at the midpoint fixes a ship's destination and arrival time for anyone tracking it, so "flip and commit, or coast on as a fly-by that can look and cannot fight" is a real choice in the middle of every long flight. It is also the scouting order the design lacks (Agents 03 and 08, after correcting each other in the debate).

*What would settle it:* expected beats landing per visit, logged; and whether the player opens the timeline on a visit with an empty digest.

### H7 — The MVP validates the wrong experience

Confirmed on three counts.

- **Coverage.** Onboarding, progression, recovery from loss, attachment, any player but the author and every multiplayer assumption are outside the MVP by its own list. It claims risk 5 (a believable AI neighbour) and contains no AI ruler.
- **Order.** The loop of risk 1 is first playable at S4.7, the 32nd of 43 tasks, after an estimated 81% of the effort. No task in the simulation depends on anything in the drawing stage.
- **Validity.** S6.2 instructs "a few visits a day", so the visit log records obedience to the protocol and not appetite. The scenario has no objective, so a dull run cannot say whether the loop is dull or the ruler was given no aim. Nothing sent to the Pale arrives inside fourteen days at any thrust; the seat cannot reach it; Home's propellant reserve is 15 days against a 14-day run, so supply cannot bite. By S6 the owner has already played the loop many times at ×3600 while debugging.

The month-three start is defensible in itself: a day-one start cannot reach the delay inside a fortnight. The fault is that nothing at all tests the first week, which every player must pass through, and which could be played on paper in an afternoon.

### H8 — Realism conflicts with enjoyment

The expected conflict is not there. True scale and the 1 : 1 clock are nearly free to simulate (positions as formulas, one square-root law, an event queue) and they are not what delays the game's defining mechanic. A compressed clock would shrink the delays by the same factor and remove the mechanic; none of the ten reviewers recommends it.

The real conflicts are four.

1. **1 g ties flight time to delay everywhere.** Any place hours away by light is weeks away by ship, so the delay regime is also the regime of slowest feedback. Thrust classes are already open (GD 3.2, question 10), so this can be eased without reopening a decision.
2. **Motion inside a neighbourhood costs a solver and creates no decision.** Three moons on circular orbits cannot stay "400,000–900,000 km apart"; the hop varies between 2.8 and 5.9 hours on assumed orbits; the flight model has no reference frame and its stated iteration fails to converge for some low-thrust hops; nothing in it lets one force meet another in flight.
3. **1 : 1 time makes every design experiment cost a fortnight**, and the designer pays that before any player does.
4. **"No artificial rules" is used as a veto that the accepted decisions do not pass** (CD-4). A home that is never taken, a 24-hour floor, assigned starts and messages that always arrive are all invented rules, and good ones. The attention cap, chosen windows and a sped-up tutorial were set aside by a test the design itself fails.

Rule by rule, against the three-part test proposed in GD 3.4 (one sentence; creates a decision; cheap for the server): keep the clock, real c, continuous thrust, propellant, brightness and slow drift between regions; make moon motion cosmetic; replace the worst-case circle.

### H9 — Existing decisions contradict each other

| Pair | Verdict | Why |
|---|---|---|
| D11 against D12 | **Confirmed** | D11's own example loses "three weeks of building" in one night against D12's one week. D13 exempts ships, and the Home Squadron alone is twelve days of Home's income. Siege clocks run in parallel, so the attacker chooses how many terms the sum has. "Progress" has no unit (question 5), so the yardstick can be neither met nor missed. |
| D13 against D10 | **A tension in content, not in time** | The long siege is what makes three visits a day enough. But a siege is either a countdown (twelve visits with one unchanged line) or, if made a contest near home, a 24-hour live event that rewards hourly checking. Neither fits D10 until open question 6 is answered. |
| D7 against D9 | **They compound rather than contradict** | D7 moves repeated decisions into standing answers; D9 moves the rest to governors. The one true collision: D7's loop of reading what an answer did and revising it needs detail, and D9 coarsens reports to summaries exactly where doctrine does all the work. |
| D17 against D18 | **No logical contradiction; they compete for the design centre and collide three times** | Neighbourhoods open by population, which never grows for a lone human. AI homes fall for good and none arrive to replace them. The level start fails at hobby arrival rates. Given ordinary attrition, D18 is not the bootstrap for D17; it is what D17 becomes. |
| D30 against the primary risk | **Confirmed, as a contradiction of sequence** | The document says so itself (GD 9, "risk noted in review"). |

Further inconsistencies the documents support, each with the review that shows it:

| # | Inconsistency | Source |
|---|---|---|
| 1 | D5: "5 light-hours … after 16 days of travel". Five light-hours is 36.07 AU and 17.2 days at 1 g; MP 9 says 17. | PH row 8; lead's check |
| 2 | D3: at 1,000 AU "the news is no longer far ahead of the fleet". It is 15.6 times faster. | PH row 7 |
| 3 | GD 7.2: at five light-hours "being awake changes nothing"; under D13's own clock it does whenever relief is 6–14 hours away. | PH row 14 |
| 4 | D16: "a home sees only its near surroundings"; MP 9's Home array sees a hard burn at 10 AU, twice the distance to the next neighbourhood. | CD, MS-11, PH-5, AD-6 |
| 5 | D6 against D5: instant succession moves the player's point of view faster than light. | MS-10, PH-8 |
| 6 | D13's rule ("ships and convoys can still be lost quickly") against its example ("the night cost nothing"). | AD |
| 7 | D17 ("newcomers arrive in groups in a fresh neighbourhood") against D20's example (a second human "takes a free place" beside a four-month veteran) and D26 (conquest "frees the place"). | MM-2, AD-6, CD |
| 8 | D17: "no walls and no special rule" against neighbourhoods that "open". | CD |
| 9 | "An artificial rule in a game built on physics" as a veto, against D11, D13, D16 and D28. | CD-4 |
| 10 | D25's "farthest reach" honour against D25's own reason for rejecting a ranking. | GD-10, CD-5 |
| 11 | D11 "can always rebuild" against a Home that makes no propellant and cannot afford the trader. | AD-5 |
| 12 | D11 "home endures" against D26, which removes it after six months. | MM |
| 13 | D9's month 3 has thirty settlements; MP 9's has seven. | PX-2 |
| 14 | A newcomer's first raid is on day 1 (GD 5.1), day 3 (GD 2.2) and in week 2 (GD 7.5). | PX-4 |
| 15 | D15 lists trades among deeds that travel at light speed; "buy" has the trader deliver on the spot; D21 set aside goods that cross space faster than a freighter. | EC-10 |
| 16 | "Delay" costs 1 point in the catalogue and half the force in the fight rule (MP 10). | PR-7, GD-5, MS-6 |
| 17 | MP 2.3 reproduces the propellant table "to within one unit"; S1.3 requires "within rounding", which two Pale cells fail (formula 15 and 8, table 16 and 9). All the Pale's figures agree only for a distance between 36.25 and 36.35 AU. | PH rows 24, 35; EC-4 |
| 18 | "Go dark doubles the remaining time" (MP 10) holds at one point of a flight and is impossible after the midpoint. | PH row 31 |
| 19 | Three moons cannot stay "400,000–900,000 km apart" on circular orbits. | PH-3 |
| 20 | MP 1 claims risks 1 to 5; its "Out" list removes every AI ruler, so risk 5 cannot be tested. | PR-3 |
| 21 | GD 4.2 describes and links to a deleted image; the image in the tree contradicts the documents in eleven places. | UX-1 |
| 22 | D10's "at any empire size" against a home region the examples still run by hand, with nothing that delegates it. | GD |
| 23 | D9 "at least as effective as managing by hand" against the concept's own brake on the runaway leader. | CD-5, MM-5 |

## 4. Consolidated findings

Twenty-nine findings, each traced to the specialist findings beneath it. Every "proposed improvement" is a proposal; none is a decision.

**Classes.** *Defect*: demonstrable from the documents by arithmetic or logic. *Risk*: a credible way the game or the project fails. *Unvalidated hypothesis*: needs play to settle. *Open design decision*: openly undecided, and its openness now blocks or endangers something. *Improvement opportunity*: the design is not wrong, and could be better.

**Priorities.** P0: a fundamental risk to the concept. P1: resolve before substantial further development, which here means before the code that would harden it is written. P2: resolve before anyone but the owner plays. P3: later.

**Complexity** is for one developer: S is days of work, M weeks, L months. "Paper" means design work only.

| ID | Finding | Class | Priority |
|---|---|---|---|
| F-01 | The loop is designed only in its reactive half | Risk | P0 |
| F-02 | The core hypothesis is tested last, once, on its author | Unvalidated hypothesis | P0 |
| F-03 | The defining mechanic is absent for six to eight weeks, and the game describes itself by it | Defect | P0 |
| F-04 | The first catalogue is mostly solved, the fight rule has a dominant policy, and the rules have gaps | Defect | P1 |
| F-05 | Slow sieges protect walls, not forces; D12 is broken by D11's own example and has no unit | Defect | P1 |
| F-06 | Presence still pays near home; relief cannot be delegated; stale orders execute blindly | Defect | P1 |
| F-07 | "Exposed" is computed against the wrong attacker and the wrong clock | Defect | P1 |
| F-08 | Threat is free and every response is paid for | Defect | P1 |
| F-09 | The flight model has no frame and no encounter rule; motion inside a neighbourhood costs a solver and creates no decision | Defect | P1 |
| F-10 | The knowledge model has two tiers where the rules need three, and one seat where they need several | Risk | P1 |
| F-11 | The MVP scenario has nothing to want and cannot contain its own distances | Defect | P1 |
| F-12 | The mockup contradicts the documents and shows numbers no rule computes; GD 4.2 describes a deleted image | Defect | P1 |
| F-13 | Figures to correct | Defect | P1 |
| F-14 | The design centre is undeclared: one human, twenty, or five thousand | Open design decision | P1 |
| F-15 | Nothing drains a universe that never resets | Defect | P2 |
| F-16 | The placement rule does not exist, and a lone human runs out of world | Open design decision | P2 |
| F-17 | The first session and the first week are undesigned and untested | Risk | P2 |
| F-18 | Absence between one day and six months is unprotected | Defect | P2 |
| F-19 | Offence has no model, no motive and no price; a siege is a countdown | Open design decision | P2 |
| F-20 | A standing answer is a constant that one free probe reads | Risk | P2 |
| F-21 | The interface is desk-sized, fails its own touch rule and has no far-frontier state | Risk | P2 |
| F-22 | Growth removes decisions and adds none | Unvalidated hypothesis | P2 |
| F-23 | AI empires as decided cannot take the initiative and cost more than the MVP's whole simulation | Risk | P2 |
| F-24 | The seat is a rare decision, and succession as written moves the player faster than light | Open design decision | P2 |
| F-25 | Waiting has an end and no middle | Unvalidated hypothesis | P2 |
| F-26 | Alliances and second accounts step round the delay; D16's protections do not hold | Risk | P2 |
| F-27 | Honours can be gamed and are scoped to the universe | Improvement opportunity | P3 |
| F-28 | Topology, server and persistence at scale are unscoped | Risk | P3 |
| F-29 | Voice, symbols and colour | Improvement opportunity | P3 |

### P0 — fundamental risks to the concept

Each of the three is compared against its alternatives in section 7.

#### F-01 — The loop is designed only in its reactive half

**Class:** Risk · **Priority:** P0 · **Concerns:** GD 5.1 (D7), 5.2, 5.3 (D9), 6, 7.6 (D25), 9 risk 1; MP 1, 9, 10 · **Sources:** CD-3, GD-1, GD-2, PX-5, UX-8, MS-8, PR-4 · **Confidence:** high that the gap exists; medium that the remedy below is the right size

- *Current design.* The game is "read a report, decide or set a standing answer, wait, read the outcome". Five situations happen to the player; direct orders are "Open"; exploring, expanding and fighting are uncovered.
- *Problem.* The ruler has no object in which to state an intention. The player is a duty officer answering an inbox, and more so as the empire grows.
- *Evidence.* All five catalogue situations are threats. GD 5.2 is one word. The MVP excludes founding and has no target, milestone or end condition. Seven steps an attacker must take were enumerated; three do not exist (MS-8). In both mockups a draft order is the child of a report.
- *Proposed improvement.* Make the **operation** the unit of initiative. First version: an aim from a short fixed list; a force and a thrust; one end condition; and computed report-due marks that turn "overdue" when a report does not arrive. A force's own conduct and its accepted odds come second (they depend on F-10). Opportunities and governors' requests arrive as operations already filled in. The desk opens on what the player set in motion.
- *Alternatives.* Regional aims that governors act on; a reordered digest with "openings"; a larger catalogue; waiting for the playtest. Compared in 7.1.
- *Player benefit.* The player speaks first. Waiting becomes a forecast under test. Silence becomes information. Growth adds scope instead of items.
- *Disadvantages.* More fields on the composer; a risk of sliding towards the scripting D7 set aside unless every field stays a pick from a list with one end condition and no branching.
- *Complexity.* Nothing on paper and in a console; S to M on the engine (two or three added composer rows and rows in an "expected" list; no new screen). The producer's estimate is 15–30 hours, twice.
- *Dependencies.* GD 5.2; open question 3; F-04 (a repaired catalogue); F-10 for the conduct row.
- *Validation.* One evening on paper: the Ruler's Desk played twice on one sealed raid plan, once as written and once with operations. Then, in every later build, log whether each action began from a report or from the player. Under one in five self-started is an inbox.

#### F-02 — The core hypothesis is tested last, once, on its author

**Class:** Unvalidated hypothesis · **Priority:** P0 · **Concerns:** GD 9 (D30, D31, D32, risks 1–5); MP 3–8, 12 · **Sources:** PR-1 to PR-4, PX-13, CD rec 7, GD-6, AD rec 11 · **Confidence:** high on the order and the coverage; the hours are one reviewer's estimates

- *Current design.* D30 skips the paper playtest and the text prototype. The MVP is built in seven stages; one player, the owner, plays fourteen days against a raid plan written by the design partner.
- *Problem.* GD 9 ranks "commanding by report and doctrine may not be fun" first, "if that feels helpless or dull, nothing else matters", and the plan answers it after about four fifths of the work, with one subject who wrote the rules and has already played the loop many times while debugging.
- *Evidence.* The loop is first playable at S4.7, task 32 of 43. Estimated effort: 530–980 hours for the plan, 434–794 before the first loop. Four tasks of 43 retire a gameplay risk. No simulation task depends on any drawing task. S6.2 prescribes the visit pattern that risk 2 is meant to measure. Three rule conflicts were found by reading alone that code would settle silently (PR-7).
- *Proposed improvement.* Keep the destination and change the route: (1) the removed paper sitting now, plus a paper first week; (2) the `Simulation` library first, played from a console that prints the desk and the ledger as text; (3) rendering as the owner's parallel track; (4) four list screens as the first drawn build, the map after; (5) pass and pivot criteria written before each gate; (6) players other than the owner from the first gate.
- *Alternatives.* The plan as written; list screens on the engine without a console; a browser throwaway. Compared in 7.2.
- *Player benefit.* The game that gets built is one somebody has already enjoyed.
- *Disadvantages.* A console is less motivating than a window, and motivation is a hobby's budget. A console "no" on pace or feel is weak evidence. One more project in the solution.
- *Complexity.* The console driver is 15–30 new hours, none thrown away. The paper sittings are evenings.
- *Dependencies.* The owner's willingness to amend D30 and D32 in route only.
- *Validation.* [MvpValidationPlan.md](MvpValidationPlan.md), gates G0 to G5.

#### F-03 — The defining mechanic is absent for six to eight weeks, and the game describes itself by it

**Class:** Defect · **Priority:** P0 · **Concerns:** GD 1, 2.2 (D23), 3.1–3.2 (D1, D2), 4.1 (D3), 7.4 (D17) · **Sources:** CD-1, CD-2, PX-3, UX-9, PH-1, PH-2, PR-2, MS H2 · **Confidence:** high (arithmetic, five independent derivations); medium on which remedy

- *Current design.* True scale, 1 : 1 time, 1 g. "Fast near, slow far": the delay grows by itself as the empire spreads. The first taste is a 40-minute-old report in week 2.
- *Problem.* Section 3, H2. Light is the smallest of three delays wherever a first-month player can be. People who come for the premise spend their first month in a builder with timers.
- *Evidence.* The table under H2. The first event in which delay decides who acts is D7's raid in week 6 or D11's outpost in week 8. In the current mockup's featured order, light is 38 of 3,480 minutes of the wait.
- *Proposed improvement.* Three steps in order of cost. (a) Now, free: describe the game by what is true on day one (distance is time; the empire acts on your standing word; what you read has an age) and put hours-old light on screen in the first session. (b) Make the delay scale a named tuning constant from S1.5 and, at the console gate, run the same seeded fortnights at real c, at c ÷ 5 and at infinite c, and count the decisions that differ. (c) Only then fix the layout of the system: either a first owned asset three or more light-hours out by week three, launched in the first session, or thrust and spacing retuned.
- *Alternatives.* Presentation only; layout only; scaling the delay; a patron or inheritance start; a compressed clock; doing nothing. Compared in 7.3.
- *Player benefit.* The newcomer meets the game's identity in ten minutes and its mechanic in weeks, not months.
- *Disadvantages.* A far asset by week three means a three-week supply line for a newcomer and an early propellant source. Scaling the delay costs "1 g" as a figure anyone can feel and makes a home order take 27–60 seconds to confirm at ×10.
- *Complexity.* (a) S. (b) one constant and hours of headless runs. (c) M either way.
- *Dependencies.* Open questions 1, 10 and 13; F-02 for the console.
- *Validation.* The c = ∞ comparison: if fewer than about one decision in five differs at the Pale, the delay is decoration at that distance. Then three real days at the scaled setting with a player who is not the owner, logging tap-to-confirmation time on home orders.

### P1 — resolve before the code that would harden it is written

#### F-04 — The first catalogue is mostly solved, the fight rule has a dominant policy, and the rules have gaps

**Class:** Defect · **Priority:** P1 (before S4.2 and S4.4) · **Concerns:** GD 5.1 (D7), 9 risk 3; MP 2.10, 10 · **Sources:** GD-3, GD-4, GD-5, MS-6, MS-7, AD-11, PR-7, EC-6, EC-7 · **Confidence:** high

- *Current design.* Five situations, three responses each; a fight is a strength comparison with a dug-in point, a double-strength rule and one die.
- *Problem.* D7 says "the catalogue is where the depth has to come from". Checked against the fight rules, about six of fifteen responses are live. The playtest's first question ("which decisions were obvious?") would report on the rule and not on doctrine.
- *Evidence.* Sortie is the same fight without the dug-in point plus 2 propellant. Withdraw dominates Stand. "Buy them off" at a flat 20 materials is cheaper than any fight against raiders. "Buy" propellant is unavailable where it is needed. An emergency run applied at act-by arrives 1.3 days after the tanks run dry. At double strength the winner loses one point whatever the loser's size, so the stronger side masses to twice the guard plus one and the weaker side splits: ten singletons destroy a fleet of ten. "Delay" costs one point in the catalogue and half the force in the fight rule. Six economic rules needed to compute anything are missing (which pool pays for a move; what happens at zero; what a fallen settlement takes from the pool).
- *Proposed improvement.* Repair on paper before any of it is coded: forces in one place fight as one; at two to one the winner loses half the loser's strength, with no minimum; Relieve replaces Sortie; "outnumbered" leaves the grid (F-20); Evacuate gains a payoff and Buy-off a rising price; the conflicts and the six missing rules are settled in MP 9–10. Land the catalogue in code two situations at a time, chosen after the paper repair.
- *Alternatives.* A proportional fight rule (each side loses the other's strength times the other's share of the total): smooth, with fractions on screen. Postures instead of cells (F-20).
- *Player benefit.* A doctrine screen worth opening, and a fight in which concentration and garrison size are judgements.
- *Disadvantages.* A proportional rule is harder to read at a glance; outcomes stay computable either way, which is defensible but moves all the depth into intelligence.
- *Complexity.* Paper, then S; one situation fewer to code.
- *Dependencies.* None. This is the cheapest high-value item in the review.
- *Validation.* Enumerate every response over all strengths 1–12 with a script: a response that is never best is a finding. Then the paper sitting.

#### F-05 — Slow sieges protect walls, not forces; D12 is broken by D11's own example and has no unit

**Class:** Defect · **Priority:** P1 · **Concerns:** GD 7.1 (D11, D12), 7.2 (D13, D14); MP 10 · **Sources:** AD-1, AD-5, GD-11, PX-8, PX-9, MS-5, CD-15, EC-9 · **Confidence:** high on the defect; medium on the remedy (the debate split on it: section 6, M5)

- *Current design.* No settlement falls in under 24 hours. "Ships and convoys can still be lost quickly." One bad night costs at most about a week of progress.
- *Problem.* A double-strength arrival destroys a standing guard on the spot and starts every clock in the region. Relief inside a 24-hour clock must start within 0.12 AU, so for most of the map the waking hours hold no decision. D12 cannot bound a sum whose number of terms the attacker chooses, and "progress" has no unit.
- *Evidence.* Scenario 5.5. Eight points lost in a night is sixteen days of Home's output. D11's example loses "three weeks of building". Nothing says that a besieger who stays cannot plunder Halla again every seven days. The 24 hours can be waived by the defender's own doctrine: in D11's example the outpost is gone at 02:00.
- *Proposed improvement.* (a) Extend D13 inside the walls: *a guard that would hold the field still prevents the siege; a guard that would not is taken inside instead of being destroyed, is lost with the settlement (or, at a home, when the home is plundered), and may sally without its dug-in point or leave at any time before.* Five specialists support this wording; the adversarial reviewer, who first proposed the idea, withdrew it in the debate as one protection too many and would instead define "withdraw" for a guard at its own settlement. (b) Give D12 a unit and make it true by construction: a store holds at most two weeks of its region's output; a completed siege takes half of what lies above a one-week reserve, as cargo the besieger must haul away. (c) Raiders sack and do not raze; only an empire captures, and a captured settlement keeps its site and about half of what was built. (d) A siege that nothing can reach collapses into one decision in the digest.
- *Alternatives.* "Withdraw" defined for a guard at its own settlement (the fleet escapes whole, every clock starts unopposed, and the rule must say where a lone settlement's guard withdraws to); slow battles of 12–24 hours (more clocks, an appointment at each expiry); sieges in 8-hour watches (withdrawn by its proposer in the debate); defender-chosen windows (set aside in GD 7.2; no reviewer found a reason to reopen it).
- *Player benefit.* The night cannot cost a fleet, and the morning holds a real choice: sally, slip away or wait.
- *Disadvantages.* Defenders may turtle; wars that already end "in exhaustion" slow further. Hence the limit the military reviewer set: only one lever on siege duration. Do not add strength-priced clocks or supply-priced clocks on top.
- *Complexity.* S, in code S4.2 and S4.3 write anyway.
- *Dependencies.* F-04; open questions 5 and 6.
- *Validation.* Script scenario 5.5 for a four-visit player, a 30-minute player and a bot. A difference in loss under a tenth of a week's output means the rule works.

#### F-06 — Presence still pays near home; relief cannot be delegated; stale orders execute blindly

**Class:** Defect · **Priority:** P1 · **Concerns:** GD 2.1 (D10), 5.1 (D7), 5.3 (D9), 7.2; MP 2.10, 9, 10 · **Sources:** MS-3, MS-4, MS-9, AD-7, CD-11, PX-9, PX-10, GD-5, UX H4, PH-2 · **Confidence:** high on the mechanism; the size in play is unmeasured

- *Current design.* An act-by moment for each situation, one to two hours for anything fast. "An order sent later replaces what was done." D9 requires a governor "at least as effective as managing by hand".
- *Problem.* Section 3, H4. The acts that change outcomes (relief, concentration, re-tasking) are plain orders that doctrine cannot give, so D9's own requirement fails for war.
- *Evidence.* None of the fifteen responses sends a force to another settlement. The Pale Guard watches Farpoint fall from hours away unless an order crosses five light-hours. An evacuation ordered on five-hour-old news scuttles a settlement relieved in the meantime.
- *Proposed improvement.* The principle: *being at the screen at the right hour buys nothing a standing order could not have bought.* Concretely: standing relief within a region, offered as two answers with opposite risks, *relieve at once* (arrives first and fights dug in; can be drawn off by a feint) and *relieve when the clock starts* (cannot be baited; fights without the bonus), both reading the region's accepted odds; an order carries its premise and lapses, saying so, when its situation is over, and a clock restarts when a besieger leaves, so that stepping away cannot cancel orders in flight; a window shorter than a waking gap is shown as doctrine's from the start, with "keep or change" afterwards, not as a missed decision; a build queue at home and no first-come opportunities; an applied-doctrine report states what the other answers would have produced, using only strengths the report already carries.
- *Alternatives.* Lengthening act-by windows (does nothing against an attacker who picks the hour); slow battles; watches.
- *Player benefit.* A plan made on Sunday runs all week. Skill lives in the plan, not in the minute of the visit.
- *Disadvantages.* More that doctrine does is less that an honest player does near home. Without F-01 this leaves a game in which presence buys nothing and neither does anything else. The two must land together.
- *Complexity.* S for relief and lapsing orders (5–10 hours each by the producer's estimate); S for the reframing of short windows.
- *Dependencies.* F-01, F-04, F-10 (relief must know a besieger's strength as the region sees it).
- *Validation.* Replay the Brask case present and absent: the results should match. In the playtest, ask of every doctrine-applied event "would you have chosen or ordered differently in person?" Under one in ten, the rule is good enough.

#### F-07 — "Exposed" is computed against the wrong attacker and the wrong clock

**Class:** Defect · **Priority:** P1 (before S4.3) · **Concerns:** GD 4.1 (D27), 7.1 (D11); MP S4.3, 9 · **Sources:** MS-1, MS-2, PH-5, PH-7, GD unintended consequence 5 · **Confidence:** high

- *Current design.* A settlement is exposed when relief would arrive after the warning "a 1 g attacker would give from the edge of sensor reach".
- *Problem.* D11's first fairness rule, "every loss was a risk the player was shown", is carried by a display that would be wrong on the first day of the playtest.
- *Evidence.* Against an attacker who coasts in dark and lights the drive only to brake, the shortest warning is `√(2 × coasting reach ÷ g)`: 106, 75, 53 and 34 minutes for the four sensors of MP 9, at a clock time the attacker picks. S4.3 overstates this by 77 to 122 times. A warning as long as a night's sleep costs the attacker under three extra days against everything but a Home array. S4.3 also compares help with warning, when what decides is help against warning *plus the siege clock*, and it counts one message leg of two. It flags one settlement of seven; four cannot be relieved from outside their region against a dark approach. Building a sensor at Farpoint clears the flag and changes nothing.
- *Proposed improvement.* Replace the mark with a response budget of three figures (shortest possible warning, siege clock, help time including the report leg) reduced to one line: "holds without you", "needs you within 11 h", or "cannot be relieved (help 17 days)". Show two cases, a visible attacker and a dark one. Show the stealth law to both sides: *warning × dark approach time = distance ÷ thrust*.
- *Alternatives.* Raising coasting reach until a night is safe needs 4.6 million km, 23 times the Home array's, which abolishes hiding inside a neighbourhood. The trade cannot be tuned away.
- *Player benefit.* The promise that makes an unseen loss fair becomes true, and each holding shows what it costs in attention.
- *Disadvantages.* Nearly everything far from help will read "cannot be relieved", which is honest and may discourage extending. That is a reason to give extending a reward (F-19), not to hide the figure.
- *Complexity.* S; arithmetic the simulation already has.
- *Dependencies.* The distances inside Vesper and the Pale, which MP 9 does not give.
- *Validation.* Compute both definitions for the seven settlements of the scenario; a test in stage 4.

#### F-08 — Threat is free and every response is paid for

**Class:** Defect · **Priority:** P1 · **Concerns:** MP 2.3, 9, 10; GD 4.1 (D27) · **Sources:** AD-3, EC-8, EC-4, MS unintended consequences, MS-11 · **Confidence:** high on the rule interaction; hypothesis that players exploit it

- *Current design.* Propellant per point is `Δv ÷ 940 km/s`, rounded; a hop between moons rounds to zero. "Stand to" cuts a region's output by a quarter "while it lasts". A sighting shows that something is there, not how much.
- *Problem.* One ship that never fights is the cheapest strong move in the game. It taxes a neighbour's output, empties their propellant through baited sorties, raises "convoy threatened" on every run and floods their digest, at no cost and with nothing at stake.
- *Evidence.* 0.13 propellant per point rounds to 0 for a fleet of any size. Thirty baits at 2 propellant empty Home's 60. A single feint costs its target little through "stand to" (0.1–0.2 materials, corrected in the debate from a first estimate of 2.5 a day); the real taxes are the baited sortie and the convoy alarm. A harassment loop of besiege, withdraw whole when relief comes, return when it leaves, costs nobody anything, and the side with more visits holds the initiative.
- *Proposed improvement.* Charge the total, in tenths, and never zero: a listed hop costs about 0.2 a point at 1 g. Say when a contact situation ends. "Stand to" costs only the threatened settlement. Size is visible when burning (brightness is strength × thrust), so a decoy costs its author real strength. A source that cries wolf is grouped in the digest.
- *Alternatives.* A per-day charge on a force on station (folded into upkeep, F-15).
- *Player benefit.* Feints remain, and cost something. A five-minute visit is not buried by twenty cheap contacts.
- *Disadvantages.* A cheaper "stand to" becomes the obvious answer; damping repeated alarms invites "lull, then strike", which is honest deception and acceptable.
- *Complexity.* S. Do it before S1.3 fixes the rounding in a test.
- *Dependencies.* F-09 (listed hops).
- *Validation.* One page: for each response, the cheapest action that triggers it and the cost to each side. Any ratio worse than one to one for the defender is a griefing tool.

#### F-09 — The flight model has no frame and no encounter rule; motion inside a neighbourhood costs a solver and creates no decision

**Class:** Defect · **Priority:** P1 (before S1.2 and S1.3) · **Concerns:** GD 3.1 (D1), 3.2 (D2), 3.4 (D28); MP 2.3, S1.2, S1.3, S4.5, 9, 10 · **Sources:** PH-3, PH-4, PH-6, PH-11, AD-2 · **Confidence:** high; the orbital figures rest on assumed masses and radii

- *Current design.* Everything orbits on circles in one plane; a flight is a straight line to where the target will be, from rest to rest; arrival against a moving target is found by fixed-point iteration.
- *Problem.* The map will contradict the catalogue. Shadow, Sortie, Outnumbered, Delay and convoy raiding all require one force to meet another in flight, and the model cannot match velocity with a moving ship. Nothing forbids a strike without braking, which the 24-hour floor silently assumes.
- *Evidence.* Three moons cannot stay "400,000–900,000 km apart". On assumed orbits a hop varies from 2.8 to 5.9 hours over 1.8 days, so MP 9's rows are true for about a day. Read literally the hop is flown in the star's frame, in which the planet moves 170,000 km meanwhile, and the stated iteration failed to converge for 35 of 400 low-thrust departures. "Go dark doubles the remaining time" is true at one point of a flight and impossible after the midpoint. A convoy on the Vesper run peaks at 1,028 km/s.
- *Proposed improvement.* (a) Bound groups are rigid: a hop inside one has a listed time and cost and is drawn by interpolation; the moons still move on screen. (b) Flights between groups are straight lines in the star's frame; figures between regions read "today", with a trend, and slow drift is kept as the history of a universe that never resets. (c) *Forces fight only where they are slow*: at bodies and in the approaches, defined as a time (the first and last hours of a flight). "No fly-by" joins D28's list. Sortie, Shadow, Delay and the convoy answers are re-worded to that rule. (d) Bisection in place of the iteration; integer state; state changed only inside events.
- *Alternatives.* Everything live, as planned (truest; every table, test and flag moves, and a pursuit solver is needed). A static system (simplest; loses the drift).
- *Player benefit.* Geography that stays learnt, flags that do not flicker with the moons, and one sentence that says where an escort belongs.
- *Disadvantages.* It removes physics the pitch advertises ("targets really do move"). No interception in deep space; convoy defence becomes settlement defence. The military reviewer lost the "launch windows" he had called a gift, and accepted the trade.
- *Complexity.* A saving: it removes an intercept solver from S1.3 and avoids a pursuit solver.
- *Dependencies.* None. All who addressed it in the debate supported it.
- *Validation.* Three tests in stage 1: a hop's time does not depend on the planet's direction of travel; the solver converges at 0.1 g; MP 9's tables are reproduced on day 0 and on day 14.

#### F-10 — The knowledge model has two tiers where the rules need three, and one seat where they need several

**Class:** Risk · **Priority:** P1 (before S3.4) · **Concerns:** GD 4.3 (D5, D6), 5.1, 7.5 (D19), 10; MP 2.4, 2.5, 2.10, 11 · **Sources:** PH-8, PH-9, PR-8, MS-11, UX rebuttal · **Confidence:** high

- *Current design.* `World` holds the truth; `SeatView` holds what has reached the seat. Sensors sweep every ten seconds and each sighting is a message. `Universe::View()` returns one view.
- *Problem.* A local commander judging "outnumbered" or "two hours out" may read neither: the truth would let it react to undetected ships, and it knows more than the seat. Forces have no sensors, yet two situations fire on what a force in space knows. "Doctrine will apply at 07:42" leaks a contact's true position unless it is the commander's own estimate carried by a message. Raiders read the plan, outside the knowledge model, so D19 does not bind the first opponent. Neither a second human nor a successor seat can be put to this code.
- *Evidence.* The MVP's own 24.2 million sweep tests measured 1.3–2.7 seconds against a 2-second catch-up budget. One human with nineteen AI empires on the player's device needs about 13 minutes to catch up two weeks. A message per passed test is 10⁸ a day for one neighbourhood.
- *Proposed improvement.* Knowledge keyed by place: a view for each region as well as for the seat; commanders, doctrine, raiders and AI read the region's view and never `World`; views indexed by seat. Tracks are observed segments; detection is an interval; a sighting is sent when a contact appears, disappears or changes its burn.
- *Alternatives.* Sweeps with a message per sighting (simplest; fails first on a lone player's device). Entry and exit times as events (about eighty times cheaper, more code; leave it for later).
- *Player benefit.* A fair opponent by construction; succession for free; the two-seat test becomes a scenario file.
- *Disadvantages.* 30–50 hours now by the producer's estimate, before the first loop.
- *Complexity.* M now, in place of a rewrite later.
- *Dependencies.* None; it gates F-01's conduct row, F-06's relief and F-24.
- *Validation.* A headless neighbourhood of twenty empires measured for events, messages and bytes per day at S3.1, not at S5.3.

#### F-11 — The MVP scenario has nothing to want and cannot contain its own distances

**Class:** Defect · **Priority:** P1 · **Concerns:** GD 9 (D31); MP 1, 9, 11, 12 · **Sources:** PR-2, PR-3, PR-4, PR-6, GD-6, EC-3, EC-5, PH-10, MS-8, AD rec 11 · **Confidence:** high (arithmetic)

- *Current design.* The Ruler's Desk: three regions, a seat that can move, a 14-day run, raids from a sealed plan.
- *Problem.* The empire can only shrink; the best result of a fortnight is that nothing was lost. Nothing sent to the Pale arrives at any thrust; the seat cannot reach it; the propellant reserve outlasts the run; the Pale's loss costs the empire nothing it needs. The run cannot move between its two devices, and one sealed plan is one chance.
- *Evidence.* Home to the Pale is 17.2 days at 1 g against 14. The Home Squadron needs 96 propellant from a pool of 60. With one convoy lost the reserve bottoms a day above act-by. After convoy P-2 nothing the Pale makes is consumed. The save is a local file on each machine.
- *Proposed improvement.* Give the scenario one aim (a raider base near Vesper to find and strike) and one founding. Stage the far frontier so it can be acted on: a reinforcement already in flight to the Pale that can be redirected, and a ruler who starts aboard the court ship a day out from Vesper. Derive the scenario's values from a test, so that one lost convoy reaches act-by inside the run. Three sealed plans and a seeded generator, at least one plan written adversarially (a probe followed by a strike, a phantom contact, a night arrival at double strength). The owner visits when he wants to. A run folder both devices reach, and a three-day shakedown.
- *Alternatives.* One six-week run (the Pale becomes reachable; one data point in six weeks, still one subject). Two seven-day runs on different seeds with outsiders by chat.
- *Player benefit.* A test able to observe initiative and able to say no.
- *Disadvantages.* The staging is itself authored. 20–40 hours for the base and the founding.
- *Complexity.* S to M.
- *Dependencies.* F-01, F-04.
- *Validation.* Did the owner launch an offensive unprompted?

#### F-12 — The mockup contradicts the documents and shows numbers no rule computes; GD 4.2 describes a deleted image

**Class:** Defect · **Priority:** P1 (cheap; before S4.7) · **Concerns:** GD 4.2; MP 2.2, 2.5, 2.9 · **Sources:** UX-1, UX-2, UX-3, UX-4, UX-6, UX-7, CD-8, EC-10, MS-11, PR-5 · **Confidence:** high

- *Current design.* GD 4.2 describes and links to `Mockups/MainScreenMockup.png`, removed in `85f0fee`. The image in the tree is a later one with no stated status.
- *Problem.* Whoever builds S4.7 has two sources that disagree, and the mockup shows far more than stage 2 builds.
- *Evidence.* Eleven contradictions (UX-1), among them a single resource bar with a third resource, "Hostile Contact" where D27 gives no owner, a probabilistic cone where MP 2.5 specifies a kinematic circle, and no act-by time. Its own earliest-confirmation arithmetic fails: the inputs give about +1 d 4 h 40 min (38 or 48, depending on which leg the result returns over) and the screen says +2 d 10 h. Its timeline axis is neither linear nor monotonic. Ten of twelve kinds of control are under 9 mm on a 13-inch tablet. "Confidence 45–65%", "≈ 65% corridor" and "+18% interdiction risk" have no rule behind them. Numbers on screen rose from 43 in the first mockup to 81 in the second.
- *Proposed improvement.* State in GD 4.2 that the image is visual direction only and not the acceptance target; describe the image that is in the tree; settle the eleven rows; remove every percentage the rules do not compute.
- *Alternatives.* A third mockup of the far-frontier case that GD 4.2 point 1 asks for. Agent 07's wireframe 2 is that case at low fidelity.
- *Player benefit.* One interface, not two; no invented odds to be blamed on the game when a "98%" fails.
- *Disadvantages.* None.
- *Complexity.* Paper.
- *Dependencies.* None.
- *Validation.* S4.7 can be built from one page.

#### F-13 — Figures to correct

**Class:** Defect · **Priority:** P1 (trivial) · **Concerns:** GD 3.2, 4.1 (D3), 4.3 (D5), 5.1 (D7), 7.1 (D11), 7.2; MP 2.3, S1.2, S1.3, S2.5, 9, 10 · **Sources:** PH 3.1, EC-4; lead's independent check · **Confidence:** high

- *Current design.* The documents carry about three dozen worked figures and tables, and stage 1's tests (S1.2, S1.3, S1.5) are written against them.
- *Problem.* The design's credibility rests on its arithmetic, and tests are about to be written against numbers that do not all agree with each other.
- *Evidence.* Of 36 numerical claims checked, 24 are correct, 2 are correct with a caveat, 9 are inconsistent and 1 is wrong. The full table is in Agent 08's review, section 3.1. The lead's own script, written before that review was read, agrees on every figure the two share.
- *Proposed improvement.* Correct: D5's "16 days" (17.2); D3's reason for the far regime; D11's "help 12 days away" for an outpost five light-hours out (17.2 days from home); D7's outcome line at 07:00 (a fight follows a sighting by at least 34 minutes, so "guard lost" cannot arrive with it); GD 7.2's "being awake changes nothing"; the propellant divisor (any value from 882 to 937 reproduces all nine cells; 910 holds across the whole ±15-minute band; 940 does not); the upper ends of the moon-hop ranges; "go dark doubles the time"; the S2.5 zoom range. Choose one wording for S1.3 ("within one unit" or "within rounding").
- *Alternatives.* None: these are corrections. The only choice is where a figure and a table disagree, which of the two moves.
- *Player benefit.* Figures a player can plan with, and tests that pass for the right reason.
- *Disadvantages.* None.
- *Complexity.* Paper, an hour.
- *Dependencies.* F-09, since rigid groups change which hop figures exist at all.
- *Validation.* Derive MP 9's tables from the layout in a stage-1 test, on day 0 and on day 14.

#### F-14 — The design centre is undeclared: one human, twenty, or five thousand

**Class:** Open design decision · **Priority:** P1 (a decision, not work) · **Concerns:** GD 1, 7.3–7.7 (D15–D20, D25, D26) · **Sources:** MM 3.1, MM rec 1, CD-6, PR-11, PR-9 · **Confidence:** high

- *Current design.* "A 4X space MMO." D15, D16, D17 and D25 are tuned to hundreds of rulers and about ten arrivals a month. D18–D20 and the MVP are tuned to one. Nothing is designed for two to fifty.
- *Problem.* The design's best social ideas are being relied on to carry an experience that, for the foreseeable life of the project, one person will have alone. Design effort is going into rules for a crowd that may not come.
- *Evidence.* One developer, no server decided, a Windows-only client. On illustrative retention curves a cohort of twenty holds between two and four active humans at six months, so one human among absentees and AI is every veteran's steady state. At 5,000 humans the lattice needs 250 neighbourhoods and a live service.
- *Proposed improvement.* Declare the centre: one to fifty humans in one to three neighbourhoods, solo first; 500 a stretch; 5,000 out of scope. The floor for fun stays at one.
- *Alternatives.* Set the floor at a small group (cheapest; the owner cannot play alone, and the game would usually be under its floor). Keep "MMO" as the target and defer.
- *Player benefit.* The experience people will actually have is the one that gets designed.
- *Disadvantages.* A smaller promise.
- *Complexity.* A sentence.
- *Dependencies.* None; F-15, F-16 and F-23 depend on it.
- *Validation.* A cohort model, one day of Python: active humans per neighbourhood by month under candidate arrival and retention rates.

### P2 — resolve before anyone but the owner plays

#### F-15 — Nothing drains a universe that never resets

**Class:** Defect · **Priority:** P2 · **Concerns:** GD 6.1 (D21, D22), 7.1 (D11), 7.4 (D17); MP 9–10 · **Sources:** EC-1, EC-2, EC-5, EC-9, MM-5, AD-5, AD-8 · **Confidence:** high on the defect; low on the values

- *Current design.* Two goods. Every sink is a one-off event. A point of strength costs 20 materials once and nothing afterwards.
- *Problem.* The best policy is never to fight and always to accumulate. "Wars end in exhaustion" has nothing to exhaust. Holding is free, so a cartel can fence every rich body for ever. "Speed costs propellant" is a real decision in one distance band of three.
- *Evidence.* Idle for a fortnight, the scenario gains 74% in materials and 48% in propellant. Two years at those rates buys 365 points of strength against a month-3 empire's 14.
- *Proposed improvement.* The debate converged on a set: every point of strength pays upkeep in propellant every day, whoever owns it; every store has a limit and a protected reserve (F-05); a captured settlement keeps its site and about half of what was built; everything that changes hands moves by convoy; every home has thin ice and can always run, with rich deposits at home settlements, which cannot be captured; the trader is environment and cannot be conquered. Keep two goods, one trophy cargo and no money. **No output tax by distance from the seat**: all three who examined it rejected it, and its proposer withdrew it.
- *Alternatives.* Decay of strength with age (the game takes things away and the player decides nothing). Great works as a voluntary sink (the strong need not disarm). Seasons (set aside; see F-28).
- *Player benefit.* A ceiling on strength that follows territory and not age; wars that can end; a newcomer who can matter.
- *Disadvantages.* A number that falls while you sleep reads as punishment. The first proposal, a small surcharge under way, was taken apart in the debate from three sides: it flattens D22's fast-against-slow ratio from 3.2 to 1.7, it taxes patience (the weak player's defence), and it does not price absence (a 72-hour siege by eight points costs 2.4 more than staying in dock). What survived: one flat rate, docked or under way, drawn from the pool of the region a force is in; a force away from its own pools lives on what it carried or is sent, so a long occupation needs supply convoys that can be raided. The drains also bound age and not size: a store limited to two weeks of throughput is five times larger for an empire with five times the throughput. What bounds size is that a thin holding stays cheap to take, so no new protection should be added outside the home.
- *Complexity.* S each; a rate, a limit, a table. Not for the MVP: a fortnight cannot show it.
- *Dependencies.* Open question 11.
- *Validation.* A headless two-year run, veteran against newcomer, with and without the drain. And the attacker's ledger for every target in the scenario: if no target pays, a protection must come out.

#### F-16 — The placement rule does not exist, and a lone human runs out of world

**Class:** Open design decision · **Priority:** P2 · **Concerns:** GD 7.3 (D16), 7.4 (D17, D18), 7.5 (D20), 7.7 (D26) · **Sources:** MM-1, MM-2, MM-3, MM-10, MM-11, AD-4, AD-6, PR H9, CD · **Confidence:** high that it blocks; medium on the rule

- *Current design.* Newcomers "arrive in groups in a fresh neighbourhood" (D17); a second human "takes a free place" beside a four-month veteran (D20's example); conquest "frees the place" (D26). New neighbourhoods open "as the population grows". AI fills the places humans do not.
- *Problem.* The three statements cannot all hold. With one human nothing ever opens, and AI homes fall for good, so the first conquest removes the only opponent. Distance is a warning and not a wall: the newest of 250 neighbourhoods is under three weeks from the oldest. D16's two protections fail: registering together chooses a placement, and a home array sees 10 AU.
- *Evidence.* At three arrivals a month twenty places take 6.7 months to fill. D17's "40 light-minutes" becomes 123 at the far side of a 17.6-year cycle on assumed orbits.
- *Proposed improvement.* One open neighbourhood at a time; at low arrival rates it takes every newcomer whatever its age (company over a level start). An account with no milestone lapses after two weeks away; dormancy is never shown to others. Four to six autopilot empires, not one for every empty place. The world grows on the clock as well as the count: each age opens the next neighbourhood whether or not humans arrived. D16 rests on what can hold at this population: transfers by convoy only, lossy capture, honours that grant nothing.
- *Alternatives.* Newest-neighbourhood-only with no refill (level starts at scale; alone at hobby rates). New neighbourhoods 20–30 AU out (withdrawn by its proposer: four to six times the distance buys only two to two-and-a-half times the flight, and doubles the newcomer's thinnest weeks).
- *Player benefit.* Neighbours exist; the lone ruler always has a farther frontier.
- *Disadvantages.* Gives up the level start at low population.
- *Complexity.* S for the rule; M for a world that grows on the clock.
- *Dependencies.* F-14 (the design centre), F-15 (drains before rich ice is promised to newcomers), F-23 (the autopilot).
- *Validation.* The cohort model of F-14, extended to count the tries needed to land beside a chosen rival under each rule.

#### F-17 — The first session and the first week are undesigned and untested

**Class:** Risk · **Priority:** P2 for the design; the paper test belongs at the first gate · **Concerns:** GD 2.2 (D23), 2.3 (D24), open question 13; D31 · **Sources:** PX-1, PX-2, PX-4, PX-6, CD-7, UX-13, PR · **Confidence:** high that it is untested

- *Current design, problem and evidence.* Scenarios 5.1 and 5.2. Three or four taps in the first session; about one visit-worthy event a day for the first month against three or four visits; a first teaching situation that most players miss.
- *Proposed improvement.* A contract for session one: three things in flight on three horizons, one standing answer set as a night order, and a far asset launched. A first situation with at least a day of warning. A build queue. "Next news": at the end of a visit the game says the earliest time anything the player set in motion can report.
- *Alternatives.* An "inheritance" start with one distant dependency (the whole loop in week one; trades away the single outpost). A founding power light-hours away that issues charters (incoming delay from the first session; a new entity).
- *Player benefit.* A reason to come back at every scale, and the game telling the player when not to.
- *Disadvantages.* Founding and a queue are M to build and outside the MVP.
- *Complexity.* Paper now; M later.
- *Dependencies.* Must be played on paper **before S1.2 fixes the layout**, because the far asset and the growth rate are layout and tuning figures.
- *Validation.* A first week on paper with someone who has not read the design. After ten minutes: what are you waiting for, when will you know, when would you come back?

#### F-18 — Absence between one day and six months is unprotected

**Class:** Defect · **Priority:** P2 · **Concerns:** GD 7.1 (D12), 7.2 (D13), 7.4, 7.7 (D26) · **Sources:** MM-6, PX-9, AD-5, AD-10 · **Confidence:** high

- *Current design.* An absent empire "runs on its doctrine and its governors. The details are open." Dormant at four weeks, "it keeps running, and its home stays protected". An AI empire at six months.
- *Problem.* The 24-hour clock assumes a visit inside 24 hours, and D12 bounds one night. Nothing bounds a weekend, a holiday or a month.
- *Evidence.* Scenario 5.6. One skipped day loses any outpost attacked in the first half of the gap. No standing answer relieves another settlement. Dormancy changes nothing and, if shown to others, marks a target. After six months the home that "endures" is deleted.
- *Proposed improvement.* The four rules that the two specialists who disagreed on scenario 5.6 both signed in the debate: standing relief within a region; the guard inside the walls (F-05); the plunder rule (F-05); and news that coarsens with age, as D9 coarsens it with distance. A yardstick beside D12, its figure to be set: "two weeks away costs at most about N weeks". The absent empire runs on the same autopilot as a governor (F-23). Dormancy is never shown.
- *Alternatives.* An absence stance the player sets, or that applies itself after some days: output stops and stores go to a vault. The adversarial reviewer showed that a vault entered by not visiting is a shield on demand, since a ruler who sees a fleet two days out simply stays away; it would have to be barred while a contact is tracked inbound.
- *Player benefit.* A holiday is survivable, and the return is a page to read, not a backlog.
- *Disadvantages.* Whatever protects an absent owner also lowers an attacker's reward, in a design that already favours the defender.
- *Complexity.* S, reusing S4.8's summaries.
- *Dependencies.* F-05, F-06, F-23.
- *Validation.* After day 14 of the playtest the owner stays away five days, then records what was lost, whether it felt fair and how long the catch-up took.

#### F-19 — Offence has no model, no motive and no price; a siege is a countdown

**Class:** Open design decision · **Priority:** P2 · **Concerns:** GD 6, 7.1, 7.2 (open questions 5, 6); MP 10 · **Sources:** MS-5, MS-8, GD-2, GD-9, AD-4, EC rebuttal, GD rebuttal · **Confidence:** medium

- *Current design.* The design describes defence almost exclusively. What happens in a siege, what plunder and capture take, and why an attacker bothers are open.
- *Problem.* A cautious player's safe strategy is never to extend, after which nothing happens to them. An unrelievable siege is twelve visits with one unchanged line. Everything decided favours the defender, and the repairs in F-05, F-06 and F-15 add to that.
- *Evidence.* In the scenario nothing outside a region can relieve anything in it against a dark approach. The warfare reviewer's worked case: 1.7 days of patience (a brake lit 24 hours out, from 3.5 AU) turns a relieved Vesper Works into a lost one.
- *Proposed improvement.* A completed siege has a stated prize: the site, about half of what was built, and the garrison that did not break out. Sites differ in worth, so a bare site is still worth taking. Raiders have bases within reach. Long-range plunder is priced out (eight points across 4.8 AU and back cost 103–128 propellant against a capped store of 42); capture and local war remain. Reconnaissance is a standing activity, because the map goes stale.
- *Alternatives.* "Stores against endurance" (a settlement's stock sets its clock; a besieger consumes supply), withdrawn by its proposer as one lever too many. Occupation instead of destruction between empires.
- *Player benefit.* The fourth X exists, with a reason to extend to weigh against D11's risk.
- *Disadvantages.* Any prize large enough to motivate an attacker is a loss large enough to break D12 for the defender. This is the tension the owner must set.
- *Complexity.* Paper, then S to M.
- *Dependencies.* F-01 (an attack is an operation), F-05, F-15; open questions 5 and 6.
- *Validation.* The attacker's ledger for every target in the scenario under the full stack of protections; then two doctrine bots, headless, counting settlements that change hands per simulated month. Zero means a rule comes out.

#### F-20 — A standing answer is a constant that one free probe reads

**Class:** Risk · **Priority:** P2 (P1 for the paper ruling) · **Concerns:** GD 5.1 (D7, open question 3); MP 2.10, 10 · **Sources:** AD-2, MS R3, GD rebuttal, UX-12, PX rebuttal · **Confidence:** high on the mechanism; the form is unresolved

- *Current design.* One standing answer per situation per region, from a public catalogue.
- *Problem.* It is a hand played face up. One ship flown at a settlement reads the answer from what is visible (freighters dock; one ship comes out; the guard comes out); the answer holds for every settlement in the region; and the light delay tells the attacker how long it cannot change, ten hours at the Pale.
- *Evidence.* A counter exists for every response (AD-2's table). The hard-coded "half again" trigger for "outnumbered" is a threshold nobody set: a fleet at 1.43 to 1 stood and was mauled.
- *Proposed improvement.* The principle was accepted by every seat in the debate, including the one that had rejected it: *a standing answer may be a function, not a constant.* The lead's synthesis of the two smallest forms offered: (a) write the condition into the response and make the governor's default the best reply (hold unless doubled; sortie only at an advantage; a picket that breaks off; scuttle only in a clock's last hours), which adds no cell; (b) one accepted-odds value (evens, 1.5, 2, never) per region, overridden per operation, which those responses read, replacing the hard-coded 1.5. "Outnumbered" then leaves the grid, which shrinks to four situations. A standing answer may depend only on what the local commander itself observes. Answers that keep the guard in look alike from outside.
- *Alternatives.* Three bands per cell (45 cells where 15 already fail on a narrow screen; withdrawn by its proposer). A cell that can be split once along its own situation's axis, a constant until the player splits it. Postures as the layer every newcomer uses, with cells beneath; the adversarial reviewer objects that one probe then reads a whole row. Section 6, M4, records who holds which.
- *Player benefit.* A probe reveals a sample and not the policy; scenario 5.4's fleet has a lever.
- *Disadvantages.* A ratio needs a size to compare, so this depends on F-08's "size is visible when burning" and on F-10.
- *Complexity.* S for one value per row; the screen gets smaller.
- *Dependencies.* F-08 (size visible when burning), F-10 (a view for the commander), F-04.
- *Validation.* A second human, told to be unpleasant, probes a paper doctrine each way; count the strikes that follow a probe and succeed.

#### F-21 — The interface is desk-sized, fails its own touch rule and has no far-frontier state

**Class:** Risk · **Priority:** P2 (the size classes are P1: S if decided before S2.4, L after) · **Concerns:** GD 4.2; MP 2.5, 2.8, 2.9, S2, S4.7 · **Sources:** UX-5 to UX-14, PH-6, PR-5, PX-11 · **Confidence:** high on the arithmetic; medium on priority

- *Current design.* Seven screens on a hand-built immediate-mode kit; a free-zoom map over eight decades; a kinematic circle of possibility; one breakpoint at 120 mm.
- *Problem.* Nothing drawn or specified shows the game's signature moment: a report hours old, an answer already given by doctrine, news still in flight.
- *Evidence.* Ten of twelve kinds of control in the mockup are under the plan's own 9 mm on a 13-inch tablet. The one breakpoint at 120 mm classes a 7-inch handheld in landscape as wide. The circle is exact and useless (63,600 km at one hour, 1.6 million km at five, 0.25 AU at a day, 48 AU at fourteen days) and wrong in kind inside sensor cover, where a ship that burned would have been seen. At a framing that shows the Pale's orbit, the whole home neighbourhood is 0.05 mm wide.
- *Proposed improvement.* Build in this order: the console prints the desk and ledger as text; then four list screens (a desk grouped by what can still be decided, opening on the player's own operations; the composer; a ladder of regions by light-time with doctrine; an "expected" list); then the map. A two-clock "there / here" ledger, with four words for the order chain. Four states of a track in place of the circle: *held* (burning in view; after the turnaround its target and hour are fixed), *on rails* (dark inside low-burn cover: a line with a corridor), *bounded* (dark inside hard-burn cover only), *lost* (outside cover: "lost since", no geometry); each read first as a time at one of the player's own places. Three size classes and a minimum text size. Redraw on input and events, not every frame. No text entry anywhere. The game's own reports (applied doctrine, the last transmission) are never folded to one line.
- *Alternatives.* Map first (looks like a strategy game; empty at true scale and the costliest screen). Two linear timeline strips once the loop has earned them.
- *Player benefit.* "What needs me, and by when?" answered at a glance, and the player told when not to look.
- *Disadvantages.* Deferring the map defers the test of risk 4, and the owner may not be able to follow the Pale without it.
- *Complexity.* Deferring the map, the strip and pinch takes an estimated 60–120 hours off the path to the first loop on the engine.
- *Dependencies.* F-02 (the console comes first), F-10 (every bound shown is computed by one stated rule in the simulation), F-12.
- *Validation.* Three readers who have not seen the design, shown the far-frontier wireframe: can you still do anything for Farpoint, by when, and when will you know?

#### F-22 — Growth removes decisions and adds none

**Class:** Unvalidated hypothesis · **Priority:** P2 · **Concerns:** GD 2.1 (D10), 5.1 (D7), 5.3 (D9) · **Sources:** GD-7, CD-5, PX-12, MS H3, EC H3 · **Confidence:** medium

- *Current design.* D10 holds a visit at 5–10 minutes at any size; D9 holds it at about six items and requires a governor "at least as effective as managing by hand".
- *Problem.* Thirty settlements for five is six times the empire on the same number of decisions of the same kind. Players may learn that the fun is at home and stay small.
- *Evidence.* Feedback slows from 3.5 hours to 6 days to 17 days to 3 months. The last new verb on the design's own timelines arrives in month 2 or 3. Thirty settlements are still three pools, so growth adds no economic decision. With one best answer in most doctrine cells, the table is filled once.
- *Proposed improvement.* A rule of scale, stated in GD 5.3: *a step of growth that automates a decision adds one at the next scale up.* Outpost: orders. Region: doctrine and operations. Several regions: where the propellant sits, where the seat is, and campaigns. Alliance: joint operations.
- *Alternatives.* Weaker governors, so that managing by hand pays (rejected by the design itself: "when the tedious way is the best way, players do it and hate it"). A hard cap on attention (set aside in GD 5.3).
- *Player benefit.* A large empire feels different to run, not longer or emptier.
- *Disadvantages.* Each rung is new design, and a rung that is never built leaves the rule as a promise.
- *Complexity.* Paper now; each rung is M later.
- *Dependencies.* F-01.
- *Validation.* Twelve accelerated weeks on the console, counting doctrine changes and self-started operations per week. Doctrine changes falling to zero after week one with nothing rising in their place confirms the hypothesis.

#### F-23 — AI empires as decided cannot take the initiative and cost more than the MVP's whole simulation

**Class:** Risk · **Priority:** P2 · **Concerns:** GD 7.4 (D18), 7.5 (D19, D20), open question 17 · **Sources:** PR-9, GD scenario 8, MM-10, AD-10, CD-13 · **Confidence:** medium; the hours are estimates

- *Current design.* An AI empire has "a preset temperament … that picks from the same catalogue of responses a player uses". Always labelled; its home can fall for good.
- *Problem.* A catalogue of five reactions gives an AI nothing to start. A temperament is read by one probe and solved for good. A planning AI is the "commanders with character" that D7 set aside as the hardest thing here to build, at empire scale and under fog.
- *Evidence.* Estimated 260–570 hours beyond the scripted raiders, against 240–410 for the MVP's whole simulation half.
- *Proposed improvement.* One autopilot used four ways: the governor's development policy (which D9 needs anyway), the absent player's empire, the AI settler, and neighbourhoods opened on a clock. Raiders with bases within reach, as environment, launching the same operation object by a seeded rule from a region's view. AI initiative limited to one operation at a time. Multi-step war planning and the weighing of treaties postponed.
- *Alternatives.* Full AI empires as decided. Environment only with a floor at a small group.
- *Player benefit.* Neighbours that grow, defend and can be struck, far sooner.
- *Disadvantages.* AI neighbours do not wage planned war. Whether a labelled machine is worth outwitting is risk 5, untested.
- *Complexity.* M for the autopilot, which D9 needs in any case; S to M for seeded raiders with bases; L, postponed, for rulers that plan.
- *Dependencies.* F-01 (the operation is the AI's vocabulary), F-10.
- *Validation.* A solo month on the console after the first coded loop. The environment must be able to produce the signature moment, a dark approach on an exposed outpost, from a seeded rule and not from a hand.

#### F-24 — The seat is a rare decision, and succession as written moves the player faster than light

**Class:** Open design decision · **Priority:** P2 (the succession rule is S and should be decided before S3.7) · **Concerns:** GD 4.3 (D5, D6), open question 2; D31 · **Sources:** MS-10, PH-8, PH unintended consequence 4, PR-2 · **Confidence:** high on the contradiction; medium on how live the decision can be made

- *Current design.* The seat can move, at real travel time. If it is lost, "command passes to a successor seat the player named in advance", and the player "resumes with only what the successor seat knew". How long the gap lasts is open.
- *Problem.* If command passes at once, the player's point of view jumps to the successor faster than light, carrying what the player saw. D5 set exactly that aside "for good". Separately, the decision D5 is proud of ("where should the ruler be?") is rarely worth taking.
- *Evidence.* Scenario 5.11. The shortest move between regions (4.4 days) is longer than every siege clock the seat could travel to, so a seat move can never be a reaction, only an anticipation. A seat at home cannot be lost; a seat aboard a strength-1 ship can. In the MVP the move to the Pale cannot finish inside the test.
- *Proposed improvement.* Succession takes the light-time from the place of loss to the successor; giving up the seat deliberately follows the same rule. The seat becomes a live decision when there are operations for a ruler to accompany (F-01).
- *Alternatives.* A fixed gap of a day or so: simple and arbitrary, and any gap long enough to matter to an attacker is a ban on playing.
- *Player benefit.* No lock-out longer than the physics demands, and no faster-than-light jump to exploit.
- *Disadvantages.* A five-hour gap is invisible at a few visits a day, so a strike on the ruler costs its victim a vantage and a ship and little else. That may be right.
- *Complexity.* S.
- *Dependencies.* F-10 (a view for a place that is not the seat).
- *Validation.* On paper: check that no order can leave the new seat before light from the old one arrives. In play: one planned operation of six days or more near Vesper, counting the decisions that existed only because the seat was there.

#### F-25 — Waiting has an end and no middle

**Class:** Unvalidated hypothesis · **Priority:** P2 · **Concerns:** GD 3.2 (D2), 4.2, 6.1 (D22); MP 2.9 · **Sources:** PX-7, GD-8, CD H6, UX H6, EC H6 · **Confidence:** medium

- *Current design.* An order states its earliest confirmation; a timeline shows arrivals and completions over the coming weeks.
- *Problem.* Between "sent" and "outcome read" nothing changes the odds or asks for a decision, and often nothing the player chose is at stake.
- *Evidence.* Section 3, H6. Journeys last 4.4 to 54 days with no event between departure and arrival. The mockup's own timeline shows four beats in sixteen days, one per twelve visits. In the scenario no single lost convoy forces a decision.
- *Proposed improvement.* Report-due marks with an overdue state (F-01). The flip at the midpoint as a computed beat: commit, or coast on as a fly-by that looks and does not fight. "Next news" at the end of every visit. A supply reserve tuned so that one lost convoy matters.
- *Alternatives.* A scrubbing timeline that projects positions forward (withdrawn by its proposer: a linear fortnight is 0.8 mm an hour on the tablet). Filling waits with opportunities (D24), which risks a to-do list.
- *Player benefit.* A quiet visit has a forecast to check, and the game says when not to come back.
- *Disadvantages.* A report due at a stated time is an appointment; the marks must be read as "not before", not "be here at".
- *Complexity.* S on the "expected" list.
- *Dependencies.* F-01; due times come from believed positions, so "overdue" needs a stated tolerance (F-10).
- *Validation.* Log expected beats landing per visit, and whether the "expected" list is opened on a visit with nothing to decide. Under one beat per visit the wait is empty and no timeline fixes it.

#### F-26 — Alliances and second accounts step round the delay; D16's protections do not hold

**Class:** Risk · **Priority:** P2 · **Concerns:** GD 1, 4.3 (D5), 7.3 (D15, D16) · **Sources:** MM-4, MM-7, AD-6, AD-9 · **Confidence:** high in logic; the size depends on population

- *Current design.* Words are instant and deeds obey light (D15). Second accounts are forbidden by rule and "made weak by design": a newcomer does not choose where they start, and a home sees only its near surroundings (D16).
- *Problem.* An alliance in a voice chat is the "several seats" D5 set aside for good. For organised players the delay is on command and not on knowledge. The dominant strategy is to stay small, federate and never need a governor.
- *Evidence.* Registering together is choosing the same neighbourhood. The Home array of MP 9 sees a hard burn at 10 AU, twice the distance to the next neighbourhood. Three accounts cost 15–30 minutes a visit under D10. A home that cannot be taken makes a second account a sensor post and a farm that cannot be removed. Several people on one account defeat the night protection for whoever does it. Allied relief can only arrive inside one neighbourhood (0.12 AU in 24 hours).
- *Proposed improvement.* Accept it, as D15 does, and say so in the design goals. Build no fairness mechanism on the age of information. Rest D16 on what holds at this population: transfers by convoy only, lossy capture, upkeep that binds every point of strength whoever owns it, honours that grant nothing. Offer the honest player what a second account would give: standing relief by agreement for an ally's settlements in the same neighbourhood, as one shared record that an attack in sight overrides.
- *Alternatives.* Fighting it by delaying messages or policing accounts (set aside in D15; impossible for one developer). Treaties as two independent standing answers honoured by far forces until news arrives (shown in the debate to be a sneak attack with a computed window, and withdrawn).
- *Player benefit.* A lone player is not structurally behind a group that shares a chat channel.
- *Disadvantages.* A narrower concept than the first design goal states.
- *Complexity.* S for the restatement; S for treaty relief on top of regional relief.
- *Dependencies.* F-06, F-10, F-15.
- *Validation.* A two-seat week by file: does each player act on something only the other told them, and does a player with an ally stop founding far regions?

### P3 — later

#### F-27 — Honours can be gamed and are scoped to the universe

**Class:** Improvement opportunity · **Priority:** P3 · **Concerns:** GD 7.6 (D25), open question 12 · **Sources:** AD-12, MM-9, GD-10, CD rec 4 · **Confidence:** medium; partly preference

- *Current design.* At the end of each age honours are awarded in categories "such as farthest reach, richest trade, greatest explorer and fastest rise" and entered in a chronicle.
- *Problem.* The categories reward what the design says it does not want, and are awarded at a scale where they motivate nobody.
- *Evidence.* "Farthest reach" rewards the sprawl for which D25 itself rejects a ranking, and is won by one ship on a low burn outward for the whole age. "Fastest rise" goes to a fresh account fed by its alliance. With one human there is no rival; with 5,000, a handful of honours pass over 99% of players.
- *Proposed improvement.* Honours measure what was done within the age, are awarded per neighbourhood cohort as well as per universe, grant nothing, and record named operations with their dates.
- *Alternatives.* Declared ambitions: at the start of an age the ruler names up to three aims and the chronicle records what came of them (works for one player; one more thing to author). Great works as a shared, unbounded sink (D25, "later").
- *Player benefit.* A finish line at every population, and a reason to carry a plan through.
- *Disadvantages.* An honour that grants nothing motivates less.
- *Complexity.* S, later.
- *Dependencies.* F-01 (operations are what the chronicle records).
- *Validation.* Test each category on paper against the turtle and the sprawler; neither should win it by default.

#### F-28 — Topology, server and persistence at scale are unscoped

**Class:** Risk · **Priority:** P3, except one sentence · **Concerns:** GD 3.3 (D4), 7.4 (D17); MP 2.7 · **Sources:** MM 3.1, PR-11, PH analysis F and rebuttal · **Confidence:** medium

- *Current design.* One persistent universe that grows by neighbourhoods; nothing about a server is decided; the save format has no migration.
- *Problem.* D17 is the least reversible decision in the document and the last one anything planned can test.
- *Evidence.* 5,000 humans need 250 neighbourhoods; one sun plausibly holds 100–280 places in bound groups, so the rest are unbound clusters that drift. A universe that never resets needs a migration for every save-format change after it opens, and a host for years. The client runs on Windows only.
- *Proposed improvement.* Decide who hosts, and for how many, before more design goes into D16, D17, D25 and D26. Use the clause D17 already contains: the first public universe is a test universe, says so, and states its minimum life, with the chronicle carried forward.
- *Alternatives.* Finite universes of about a year as the permanent model (reopens "seasons", which D17 set aside for a reason no reviewer disputed). A cap of about 25 neighbourhoods per universe, with a second universe beyond that.
- *Player benefit.* Mistakes in the first universe's tuning are not permanent.
- *Disadvantages.* Players may invest less in a world they know will end.
- *Complexity.* A sentence now; L when a server is built.
- *Dependencies.* F-14.
- *Validation.* None is possible before there are players; that is the reason for the sentence.

#### F-29 — Voice, symbols and colour

**Class:** Improvement opportunity · **Priority:** P3 · **Concerns:** GD 4.2 · **Sources:** CD-8, CD rec 9, UX-15 · **Confidence:** low-medium; partly preference

- *Current design.* The mockup speaks as an operations console: "Operations Digest", "Decision Planning", "+18% interdiction risk".
- *Problem.* The player reads figures like a manager when the fantasy is a sovereign reading dispatches from people. Colour and symbol each carry several meanings.
- *Evidence.* Amber means warning, trade-off, unread and "now"; teal means own forces, selection, the primary action and confirmation; the bracket glyph marks both the seat and a threatened outpost. There is no symbol for *unknown*, though by D27 every track starts unknown.
- *Proposed improvement.* A first-person voice for the three reports that are this game's own (the last transmission, applied doctrine, a governor's request). It also closes a leak (F-10): "I make it here Wednesday 22:00, and I stand to at 20:00 unless I hear from you" is the commander's own estimate, carried by a message. A symbol for unknown; never colour alone.
- *Alternatives.* Keep the console voice everywhere (cheapest; consistent with a desktop audience that likes a command console).
- *Player benefit.* A ruler among people; reports worth reading.
- *Disadvantages.* Templated prose may not survive its tenth reading.
- *Complexity.* S.
- *Dependencies.* None.
- *Validation.* Write thirty reports from templates and read them at one sitting; show one digest in both voices side by side.

## 5. Scenario stress tests

Each scenario was walked independently by two to four specialists in clock time, using the design's own rules and numbers. What follows is the lead's consolidation: where the walks agreed they are merged; where they disagreed the disagreement is stated and resolved or left open. The full walks, with their arithmetic, are in the specialist reviews named in each heading.

### 5.1 A new player during their first ten minutes

*Walked by Agents 01, 03, 07. Rules: GameDesign 2.2 (D23), D16, open question 13.*

19:00 the outpost is founded at an assigned site. 19:00–19:10 the first mine builds. 19:10 a survey ship leaves for the next moon, due 22:45 (408,000 km at 1 g is 3 h 35 min; the figure checks). The trader's offer at 19:20 falls outside the ten minutes.

| Question | Finding |
|---|---|
| What the player knows | Everything nearby, live: every delay is under 3 seconds. |
| What the player can decide | Three taps: found, build, where to survey. The site is assigned (D16) and thrust is not a choice, because a hop between moons costs no propellant (MvpPlan 2.3 rounds 0.13 to 0). |
| What the player risks | Nothing. |
| What is enjoyable | Real moons, a ship with an honest arrival time, and one real unknown (what is on that moon) with a known time of answer. |
| What frustrates | Nothing on screen distinguishes the game from any builder with timers: no old light, no doctrine, no aim. The map is "live" and looks frozen (a moon moves one pixel every 2–17 minutes at a neighbourhood framing). The digest, the first tab, opens empty. A 1.3-second response reads as a slow program, not as physics. |
| Does the design support it? | The principle is decided (D23). The content is open question 13, there is no first-run state for any screen, and the MVP starts in month 3 (D31), so nothing planned tests it. D23 set aside "slow from the first minute" because "a newcomer taps twice, waits and does not return"; the chosen design taps three or four times. |
| What should change | End session one with three things in flight on three horizons (hours, tomorrow, next week) and one standing answer set as a "night order". Put hours-old light on screen by presentation, using decided rules only: a first offer that arrives stamped "observed / received" from light-hours away, and a look through the array at something far off. Give the outpost a build queue. Test it on paper with someone who has not read the design (finding F-17). |

### 5.2 A new player during their first week

*Walked by Agents 02, 03, 05. Rules: D23, D24, D25, MvpPlan 2.10.*

Day 1 as above; 22:50 the survey reports ice. Day 2 the settlement ship is ready and a second settlement exists by evening. Day 3 a raider scout is sighted two hours out. Days 4–7 are not specified anywhere. The expedition that D23 has arriving "in week 2" must leave by about day 8 (6.3 days at 1 g).

| Question | Finding |
|---|---|
| Knows | The whole neighbourhood, live; the only fog is detection. |
| Can decide | Build order, survey targets, one trade, perhaps one response. There is no economic choice yet: one pool, free hops, no thrust decision. |
| Risks | An exposed mine at most. Home endures and every neighbour is as new. |
| Enjoyable | It is the most proactive week in the whole game, with results in hours. |
| Frustrates | Days 4–7 are blank. The documents supply about one visit-worthy event a day against three or four visits (Agent 03, PX-2). Under the act-by rule a contact first seen two hours out goes to doctrine "at once", so D23's "first situation and first standing answer" is decided in person by a quarter to a third of players; the rest read about a default they never chose (PX-4). If builds take minutes and nothing queues, the best first week is played every ten minutes. |
| Supported? | D23, D24 and the milestone ladder of D25 are decided. Open question 13 is, for this scenario, the entire content. Missing: why the expedition goes and what it can find, and any price on local movement. The documents also date a newcomer's first raid three ways: day 1 (5.1), day 3 (2.2), week 2 (7.5). |
| Change | Write the first week as four or five operations of rising distance, so that it teaches the form the rest of the game uses (F-01). Make the first situation a slow one, with at least a day of warning. Charge local hops in tenths so the first tank visibly drains, and make local ice thin so that the first expedition has a reason (F-15). |

### 5.3 A player managing thirty settlements across three regions

*Walked by Agents 02, 05, 07. Rules: GameDesign 5.3 (D9), D10, D21.*

D9's own morning: 07:00, three live Home situations; one situation 20 light-minutes out (the order lands 07:25 and is acknowledged 07:45, after the visit); one summary and one governor's request from 5 light-hours out (an answer lands 12:06 and is acknowledged 17:06). Agent 07 times this at about eight minutes on two-line cards, and at over three minutes of reading alone (about 740 words) in the mockup's card format.

| Question | Finding |
|---|---|
| Knows | Home live, the middle region 20 minutes old, the far region as yesterday's summary. The resource bar shows only the region in view. |
| Can decide | Four answers and one request. The request for reinforcements is the weightiest item of the morning (a force gone about 17 days each way at 16 propellant a point) and it gets two minutes and no planning tool. No decision exists at thirty settlements that did not exist at five, and no economic order scales with the empire. |
| Risks | The far region entirely, and doctrine being wrong for items never opened. |
| Enjoyable | Brevity, and three regions that differ by physics alone. |
| Frustrates | "Output 92%" cannot be opened without a ten-hour round trip. Between visits most Home situations have closed (a one-hour window catches a visit 17–19% of the time at four visits a day). At D9's rate the player answers about eighteen items a day from a fixed catalogue. How many that makes by month 3 was disputed: Agent 02 counted about 1,500 by applying that rate from day one; Agent 03 counted 190–280 from the documents' own early event rates and argued that the danger of the first two months is the opposite one, an empty desk. Both point to the same repair. D7's loop of reading what a standing answer did and revising it is starved by D9's summaries exactly where doctrine does all the work. |
| Supported? | D9, D10 and D21 are decided; nearly every detail of D9 is open. The documents hold two different month 3s: thirty settlements (D9) and seven (MvpPlan 9), a factor of five in growth rate from which all pacing follows. |
| Change | The governor's request arrives as a drafted operation to approve, alter or refuse. One ledger, one policy dial and one supply rule per region. A stated rule of scale: a step of growth that automates a decision adds one at the next scale up (F-22). The desk groups items by what can still be decided, with a send-by time (F-21). |

### 5.4 A player commanding a fleet several light-hours away

*Walked by Agents 06, 07, 08. Rules: D5, D7, MvpPlan 2.10, S3.3.*

The MVP cannot stage this: the Home Squadron needs 96 propellant to reach the Pale at 1 g against a pool of 60, and 17.2 days against a 14-day test (confirmed by five specialists independently). On paper, Agent 06's case: an expedition of 8 besieges an outpost 5 light-hours from the seat from Tuesday 14:00. Enemy relief of 10 lights its drives at Wednesday 01:00. Ten against seven is 1.43, under the "half again" trigger, so "outnumbered" never fires. The fight is at 05:00. At 07:00 the player reads the 01:00 sighting: the battle ended two hours ago and its result arrives at 10:00. An order sent now lands at 12:05.

| Question | Finding |
|---|---|
| Knows | Everything, five hours late, in the right order. |
| Can decide | Only what happens after the order lands, written blind to the result; an intent, not a position (after ten hours an order naming a point in space is aimed at a blur 6.4 million km in radius). |
| Risks | The whole force, on a threshold the player could not set. |
| Enjoyable | 07:00, knowing the battle is over and not how it went. All three specialists independently called this the game's signature beat. |
| Frustrates | No lever existed. There is no threshold, no abort criterion and no order that covers both branches. Ten visits pass between sending an order and reading its outcome, and two or three carry any news of it. "A menu is commanded, not a fleet" (Agent 08). |
| Supported? | The delay arithmetic and earliest confirmation are planned (S3.3). Missing: missions and contingencies (open in 5.1), what a force in space knows (it has no sensors in MvpPlan 9; F-10), and how a force meets a ship in flight at all (F-09). |
| Change | The operation: a force carries its own conduct and one end condition (F-01). The two-clock "there / here" ledger and four words for the order chain (lands, acknowledged, done, result known). |

### 5.5 A player sleeping during a co-ordinated attack

*Walked by Agents 03, 06, 09. Rules: D13, D14, MvpPlan 2.10 and 10.*

Three specialists ran this against the same Ruler's Desk forces and got three different mornings. The spread is the finding.

| Attacker | 07:00, on waking | By the end |
|---|---|---|
| Two prongs of 5 at Brask and Tuve (Agent 06) | Two sieges, neither able to fall today. | Relief of 8 makes each prong "withdraw" in turn. Nobody loses a point, and both attackers can return for free: hops cost no propellant. |
| Two prongs of 6 (Agent 03) | Two live sieges with 19 h 40 min and 69 h 30 min left. | The squadron breaks one (8 against 6 leaves 5 against 2); the five left lose to the six at the other. One settlement is saved. |
| 18 points at Home and 8 coasting in on Vesper, timed for 22:40 (Agent 09) | Eleven points of strength destroyed for two; five clocks running in two regions. | Brask and Vesper Cut fall on Wednesday, Tuve and Vesper Works on Friday, Halla is plundered the following Tuesday. |

| Question | Finding |
|---|---|
| Knows | Everything, promptly and truthfully. No rule says whether the besieger's strength is reported. |
| Can decide | The order of relief; whether to scout first or commit; whether to scuttle; whom to call. |
| Risks | Between nothing and two of three regions, depending on whether the attacker brought double the guard plus one. |
| Enjoyable | Waking to a problem with a day to solve it. When it works, this is the night promise delivered and the design at its best. |
| Frustrates | D13 says "the night cost nothing that being awake would have prevented". That is true of walls and false of forces: awake at 23:10 the victim could have moved the squadron away for no propellant and saved eight points (sixteen days of Home's output, against D12's one week). When overmatched, the clock only postpones the loss and fills nineteen hours with a countdown. When evenly matched, the result is a draw that can be replayed nightly. |
| Supported? | The floor under settlements: yes. Forces: no. Missing: any protection for a docked force, standing relief, a cost for the besieger, and any limit on parallel sieges. Whether "withdraw" saves a guard already at its own settlement is undefined (Agent 10, PR-7), and that one sentence decides which of the three mornings the player gets. |
| Change | F-05 and F-06. The debate split on the form (section 6.6, motion M5), and the split is to be settled by a scripted test, not by argument. |

### 5.6 A player returning after two weeks of absence

*Walked by Agents 03 and 04, who disagreed. Rules: D26, D12, D13, MvpPlan 9.*

Agent 03, using the MVP's scripted rates: 35–55 digest entries, an exposed outpost and a convoy or two lost, some days of halved output; "absence is a harvest". Agent 04, with one active human on a neighbouring moon: Brask falls on Wednesday of week one, Tuve on Saturday, Farpoint to a coasting raider, Halla is plundered on day 7 and, if the clock restarts, again on day 14.

**Resolution, agreed by both in the debate.** Both are right under their assumptions, and the design cannot say which the player gets. Absence is a harvest at range and against an environment, and a rout inside one's own neighbourhood against a person, because no standing answer sends a force to relieve another settlement, the clocks a neighbour can reach inside a fortnight sum to 192 hours plus 4.4 days of flight to Vesper, and D12 bounds one night, not a fortnight. The difference depends on three things: whether an opponent lives inside the 0.12 AU relief radius, whether relief can be delegated, and whether Halla's clock restarts. D26's "dormant" stage changes nothing ("it keeps running, and its home stays protected", as before) and, if visible to others, is an advertisement.

| Question | Finding |
|---|---|
| Knows | A fortnight of reports, most of them past acting on. |
| Can decide | Only what is still live, after 5–11 minutes of stale reading. |
| Risks | Bounded against scripts; everything but home, with repeat plunder, against a person. |
| Enjoyable | The harvest of arrivals; the last transmissions read as the chronicle of a regency. |
| Frustrates | The yard and the mine went while a squadron sat idle 3.5 hours away. |
| Supported? | No. "The details are open" (7.4). |
| Change | Standing relief within a region; an absence stance that applies itself after a set number of days; old news summarised by age as D9 summarises by distance; a yardstick for absence beside D12; a deliberate five-day absence in the playtest (F-18). |

### 5.7 A new player entering a two-year-old universe

*Walked by Agents 01, 04, 09. Rules: D11, D13, D16, D17, D25, D26.*

At 5,000 registrations Agent 04's lattice puts neighbourhood 250 about 43 AU from the middle, which is 6 light-hours and only 18.8 days at 1 g: flight time grows with the square root of distance. Agent 09 plays the veterans: three alts register the same afternoon and land in the same cohort; on day 8 a fleet of 20 leaves at 1 g (6.3 days, about 120 propellant); on day 12 the newcomers' starter sensor shows it braking two days out; from day 14 it takes three outposts a day, and any outpost founded afterwards is exposed the day it is built. At 50 registrations the design does not say otherwise than that the newcomer is placed among two or three active rulers who are months ahead and 3.5 hours away.

| Question | Finding |
|---|---|
| Knows | The near surroundings (D16), the chronicle, and what chat tells them. A veteran's home array, at 10 AU of hard-burn reach, watches the newcomers' neighbourhood from 4.8 AU away, forty minutes late. |
| Can decide | Local expansion, and the one thing that matters: whom to talk to (D15). |
| Risks | Everything outside home, repeatedly. Home endures, so from the attacker's seat the victim is a tenant who cannot leave. D12 protects nothing in the first week: a player eight days old can lose everything but home in "a week of progress". |
| Enjoyable | The first week, genuinely; a world with history; being valuable to a distant power precisely for being local. |
| Frustrates | A ceiling that never lifts. A restart is offered only after six months away (D26). "Fastest rise" is the only honour in reach, and it is the easiest for veterans to take through a fed account. |
| Supported? | Existence: yes (D11, D13). Relevance: no. None of D17's three protections binds from the attacker's seat (AD-4), and the placement rule is contradicted by the design's own examples (F-16). |
| Change | Write the placement rule. Tune so that raiding down costs more propellant than it can plunder. Offer a voluntary restart. Award honours on flows and per cohort. |

### 5.8 A lone human playing among AI empires

*Walked by Agents 01, 02, 04, 10. Rules: D17–D20, D25.*

GameDesign 7.5's own walk: day 1, four labelled AI empires; day 3, a scout; week 2, a trade, a probe, and an expedition to "another neighbourhood" which D17 would not have opened for a population of one; month 2, the raider's home falls for good. After that: two settlers and a trader. The catalogue's hostile situations stop firing. In the walkthrough a second human arrives in month 4; in the realistic case nobody does.

| Question | Finding |
|---|---|
| Knows | Everything near, live; and from the labels, who will attack and who never will. |
| Can decide | Whom to trade with and whom to besiege; each conquest shrinks the world. |
| Risks | Little after month 2. |
| Enjoyable | The first two months, a first conquest, a private chronicle. It is also where the delay game is purest, because no ally can cheat the lag. |
| Frustrates | Nothing arrives from outside. The opponents are learned in a fortnight. It is a 1 : 1 clock with nobody else on it. |
| Supported? | D18–D20 decide the frame and open question 17 leaves the rest. Missing: what opens beyond the neighbourhood for one player; what replaces a conquered AI empire; and where an AI's initiative comes from, since a temperament that "picks from the same catalogue of responses" can only react to five situations. Agent 10 estimates the AI at a further 260–570 hours, more than the MVP's whole simulation half. |
| Change | Treat this as the product and not the fallback (four specialists reached this independently). Let the world grow on the clock as well as the count. What the AI should be was debated under motion M7. |

### 5.9 An alliance attempting to monopolise strategic resources

*Walked by Agents 04, 05, 09. Rules: D15, D20, D21, D22, D27.*

The alliance claims every rich ice body in reach; a rival outpost on ice is a 24-hour siege. A picket near a non-member's lane raises "convoy threatened" on every run, and all three answers cost the owner. The AI trader's fixed 3-for-1 rate is the only price ceiling, and under D20 its home can be conquered for good. Outsiders then ration and "may only burn low", which cuts their relief radius to a tenth.

| Question | Finding |
|---|---|
| Knows | The bloc: everything at once (D15). The excluded: their own surroundings. |
| Can decide | Pay, go slow and dark, join, or raid. |
| Risks | Tempo first, then every outpost that needs relief. A failed attempt on far ice costs over a month against D12's week. |
| Enjoyable | This is politics, and the physics keeps it from being total: power is local (a 1 g relief force covers 0.12 AU inside a 24-hour clock), and a hard-burning fleet is watched for days. A cartel that sells creates smugglers and defectors. |
| Frustrates | Holding costs nothing, so nothing limits the cartel but its members' boredom. The monopolised resource is the one needed to break the monopoly. |
| Supported? | By what is decided, better than expected: slow and dark is always available to the poor (D22, D27). By what is open (sources, blockade, plunder, capture, transfers), not at all. |
| Change | A holding cost: at an illustrative 0.2 propellant a day per point, eight garrisons of four burn 6.4 a day against the 8 a day the whole Pale yields, so the fence costs what it encloses. Thin ice in every neighbourhood and rich ice far out. A supplier of last resort that cannot be conquered. Captured cargo is kept, which makes raiding a livelihood for the weak (F-15). |

### 5.10 A player losing an important frontier region

*Walked by Agents 02, 03, 06. Rules: D11, D12, D13, D27, MvpPlan 9 and 10.*

Six raiders coast in on Pale Harbor: 53 minutes of warning in exchange for 5.5 days of dark coasting. Tuesday 01:07 the brake lights and "stand to" applies at once. 02:00 the guard of 2 (3 dug in) meets 6, which is double: destroyed for one point. The clock runs to Friday 02:00, and a detachment leaves for Farpoint. 07:00 the player reads it. Relief is 17 days away. Farpoint falls on Wednesday; Pale Harbor on Friday.

| Question | Finding |
|---|---|
| Knows | All of it within five hours, which hardly matters when relief is 17 days away. |
| Can decide | How each settlement falls: hold for nothing, scuttle, or pay 20 of the Pale's 30 materials (raiders only). And how to live without the Pale. |
| Risks | It was all risked the day the region was founded with a guard of 2. That is the real lesson of the scenario: the region was saved or lost by the garrison, sensors and reserves placed weeks before. |
| Enjoyable | The first last transmission. Re-planning an empire that is suddenly short of propellant is real strategy. |
| Frustrates | The screen never marked Pale Harbor exposed (F-07). Three to four days and eleven to sixteen visits of a foregone result. Then nobody to blame, nothing to do, and a return trip of 17–31 days. The loss is several times D12's yardstick. |
| Supported? | The moment: yes (D11). A truthful warning beforehand: no. The aftermath: no; identification, capture and plunder are open (question 5) and re-founding is outside the MVP. In the MVP scenario the Pale is also economically superfluous (EC-3), so the loss costs nothing the empire needs. |
| Change | A response budget in place of "exposed". Raiders sack and do not raze. A hopeless siege collapses into one decision, not a dozen countdowns. Design the day after a loss. Restate D12 (F-05). |

### 5.11 A player losing their seat of command

*Walked by Agents 06 and 08. Rules: D5, D6; D31 removes it from the MVP, reasonably.*

The ruler leaves Halla for the Pale at 1 g on a strength-1 court ship: 17.2 days and 16 propellant. At day 8.6 the turnaround discloses the destination; from day 15.1 the braking burn is visible to any sensor of Pale Harbor's class. On arrival a waiting raider destroys the ship. By D6 command passes to the named successor at Halla, 5 light-hours away.

| Question | Finding |
|---|---|
| Knows, afterwards | By D6, "only what the successor seat knew". The human, however, remembers the Pale as of a second ago. If command passes at once, the player's point of view has jumped five light-hours in no time, which is exactly what D5 set aside "for good" when it refused several seats; scuttling the court ship becomes a way to travel. Two specialists found this independently. |
| Can decide | Nothing during a gap whose length is open; then a new successor. |
| Risks | Seventeen days, the propellant, the ship and the gap, against no risk at all for staying home. The rational ruler never leaves. |
| Enjoyable | The ruler's last transmission, read at Halla five hours on, is the best "old light" moment the design has. |
| Frustrates | Any gap long enough to matter to an attacker is a ban on playing, the least respectful penalty a few-visits-a-day game has. |
| Supported? | Decided in outline; every detail open (question 2); the knowledge model has no view for a place that is not the seat (F-10). |
| Change | Both specialists arrived at the same rule: the gap is the light-time from the place of loss to the successor. No number is invented and causality holds. Give the seat a reason to move by giving it operations to accompany (F-24). |

### 5.12 A player receiving intelligence after the opportunity to act has expired

*Walked by Agents 02, 06, 07, 08. Rules: D7, D9, D11, MvpPlan 2.10 and S4.8.*

Farpoint, 5 light-hours out. Tuesday 02:00 there: contacts at 20,000 km with their drives off. Closer than two hours, so act-by is at once: "stand to". From 02:34 they can have arrived and stopped (`√(2d ÷ g)` for a contact of unknown speed; 02:47 only if it started from rest), and an hour after that the governor answers the assault: "hold". The report reaches the seat at 07:00. To be in time for the first answers an order would have had to leave Halla on Monday at 22:47, three hours before anything was seen.

Agent 08 separates three ways of being late, and the design treats them as one. Late by absence: at 20 light-minutes, light costs twenty minutes and the player's absence four hours forty. Late by rule: if an assault report waits for the Pale's daily summary, a 24-hour outpost falls before the first word arrives. Late by light: only where the round trip exceeds the clock, which is beyond 12 light-hours for an outpost.

| Question | Finding |
|---|---|
| Knows | One fact, five hours old, and what follows with certainty from the player's own doctrine. |
| Can decide | Not the first answer. But the siege has not expired: an order sent at 07:05 lands at 12:05, fourteen and a half hours before Farpoint can fall. The one action that matters, sending the Pale Guard to relieve it, is a plain order, the undesigned kind (GameDesign 5.2 is one word). |
| Risks | A second mistake made on a stale picture. "An order sent later replaces what was done": an evacuation ordered on five-hour-old news will scuttle a settlement that was relieved in the meantime. |
| Enjoyable | Reading the past and working out the present is this game's own drama, and it looks forward: where are they now, and where will they be when my order lands? |
| Frustrates | Buttons that cannot matter. A card that says "observed 02:00, received 07:00" and leaves the subtraction to the player. A post-mortem that teaches nothing, because the loss was a force ratio and no answer would have changed it. |
| Supported? | D7 and D11 are decided and the act-by rule is a default. Missing: the three tenses of a distant situation (doctrine will apply; has applied, news in flight; applied and heard), any separation in the digest between what has expired and what is still open, and a rule for which events break through a summary. |
| Change | The "too late / still in reach" ledger of Agent 07's wireframe 2. Clocked events are sent at once. An order lapses, and says so, when its situation is over. A report of applied doctrine states what each other answer would have produced, and an expired report says which of the three delays expired it. |

## 6. Cross-agent debate

After Phase 1 each specialist read the other nine reviews and wrote a rebuttal: a position on three or four of seven motions, challenges to other seats, answers to the points on which another seat contradicted them, and concessions. The motions were drafted by the lead from the conflicts between the Phase 1 reviews, one for each tension the owner asked the board to debate. The rebuttals are in `AgentReviews/Debate/`.

The debate moved positions. Counting only explicit withdrawals and reversals: the adversarial reviewer withdrew four of its own recommendations and half of a fifth; the 4X reviewer reversed two Phase 1 judgements; the player-experience reviewer withdrew one recommendation and reversed one choice; the creative director withdrew two and demoted one; the economy reviewer reversed its position on a finite universe and conceded a recommendation that its own arithmetic then disproved; the physics and UX reviewers each conceded the other's central claim about uncertainty. More than a dozen errors of fact or arithmetic in one seat's review were found by reading another's, and conceded.

One round was run. Challenges raised in a rebuttal against another seat therefore stand unanswered; they are listed in 6.9.

### 6.1 What was not in dispute

Twelve points were reached independently by several seats in Phase 1 and no rebuttal contested any of them. They are the firmest results of the review.

1. Only the reactive half of the loop is designed (six seats).
2. At the cadence D10 asks for, the player's own absence outweighs light delay at every distance the first weeks reach (five seats).
3. The first catalogue is mostly solved and the fight rule has a dominant policy (three seats, each by enumeration).
4. The 24-hour siege protects settlements and not forces; D12 is contradicted by D11's own example (four seats).
5. The real warning against a dark approach is about an hour at a time the attacker chooses, and "exposed" as specified is computed against the wrong attacker (two seats, the same formula).
6. Relief cannot be delegated, and near home presence still pays (five seats).
7. Nothing drains a universe that never resets; threat is free and response is paid for (four seats).
8. The placement rule does not exist; a lone human runs out of world (four seats).
9. The MVP reaches its first gameplay answer late, tests its own author, has nothing to want, and its window is shorter than its scenario's transit (five seats).
10. The mockup contradicts the documents and shows numbers no rule can compute (four seats).
11. The removed paper playtest should be run anyway, before the catalogue is coded (six seats).
12. Several figures in the documents are wrong or inconsistent (two seats, and the lead's own check).

### 6.2 M1 — Realism versus enjoyment

*Motion: D1 and D2 stand unchanged; the late delay is fixed by presentation and layout only, not by changing the clock, the speed of light or thrust; the game stops describing itself as "the light-delay game". Second clause: motion inside a neighbourhood becomes cosmetic, and forces fight only where they are slow.*

| Seat | Position | In one line |
|---|---|---|
| Creative Director | Amend | The clock and c are the identity; 1 g and the spacing are tuning values, to be tested before the layout is fixed. "I answered a silent hook with a new description and never examined thrust." |
| Player Experience | Amend | Layout is the real fix and is within a newcomer's reach: a one-point ship launched at 1 g in session one is two light-hours out on day 11. Test the scaled delay; reopen D2 only on the result. |
| UX | Amend | "Two light-hours" is too near: a four-hour round trip still hides inside the daytime gaps between visits. The threshold is 3.3 light-hours one way. |
| Physics | Amend | D1 stands; 1 g stays the warship maximum; an uncrewed class above it stays open. "By week three" is the kinematic limit, so say weeks three to five. Do not forbid the test. |
| Producer | Amend | Make c a named constant; decide nothing about layout until the runs at real c, c ÷ 5 and infinite c have been read. "Layout only" is M, not S: it needs an early propellant source. |
| Military (second clause) | For, amended | Define "the approaches" as a time; add "no fly-by" to D28; re-word Sortie, Shadow and the convoy answers before S4.4. |

**Settled.** Nobody would compress the clock: it shrinks the delay by the same factor. Everybody would put old light on screen in the first session, drop the "light-delay game" label, make the delay scale a tuning constant, and test before fixing the layout. The second clause carried without dissent, with one softening from its own author: the group's frame of reference is required (the plan's iteration fails without it), while listed hop times are a default for the first playable and not a verdict.

**Not settled: layout or scale.** The case for scaling (ten times the distances with 10 g drives; flight times unchanged, delays ten times longer) is that it alone changes decisions in month one: Vesper becomes 3.3 light-hours and the Pale 50, a hundred-hour round trip past both siege clocks, so "the far region is doctrine's" becomes true. The case against has four parts. It costs "1 g" as a figure anyone can feel. It puts the home moons 13–30 light-seconds apart, so a home order takes 27–60 seconds to confirm and ten of them fill a whole visit. The Pale run peaks at 24% of light speed, so D28 needs a speed ceiling. And "more delay on a loop without operations multiplies helplessness" (Physics). The case for layout is that it keeps "1.3 seconds to the next moon" true; the case against is that a round trip of four to ten hours still fits inside every siege clock, so it bites for forces and convoys and not for settlements, and a fast uncrewed class at 10 g would cut a moon hop to 1.1 hours and shorten the night D13 was built round.

**Lead's adjudication.** The seats disagree about the answer and agree about how to get it, which is the useful result. Treat thrust and the spacing of the tiers as untested tuning values, which is what GD 8 already says of 1 g ("not yet tested in a prototype"). Section 7.3 gives the comparison. No decision is needed, and none should be taken, before the headless runs.

### 6.3 M2 — Automation versus player agency

*Motion: the operation becomes the central unit of play, and a first version belongs in the first playable, even at the price of M of interface work.*

All six seats that took it were for it. All six amended the price. The 4X reviewer, who proposed it, agreed that the version in its own Phase 1 review was "a direction, not a first build".

**Settled: the thin operation.** An aim from a short list; a force and a thrust; one end condition; computed report-due marks with an overdue state. No screen of its own: two or three rows on the composer and rows in the "expected" list. It is played on paper first, then in the console, where it costs fields and no interface. The player-experience reviewer, who had chosen a reordered digest instead in Phase 1, reversed: "I assumed the plain orders gave an 'in motion' list something to hold. They do not." Its reason is worth keeping, because it is the opposite of the one the motion was written on: the danger of the first two months is not an overfull inbox but an empty one, and report-due marks give a quiet visit something to check.

**Not settled: what the first version carries beyond that.** A force's own row of standing answers needs the force to have a picture of its own (F-10), so the producer and the player-experience reviewer would leave conduct out of the first version; the 4X and military reviewers would include one accepted-odds value. The adversarial reviewer attacked the object itself: end conditions with visible signatures are read by one probe, and "return after first contact" turns a seventeen-day expedition round for one picket at four times the time flown. *End conditions must fire on engagements, not sightings.* That correction is adopted in the proposal.

**A condition from two seats.** The motion on presence (M5) should pass only together with this one. Alone, M5 leaves a game in which being there buys nothing, and neither does anything else.

### 6.4 M3 — Persistence versus fairness

*Motion: D17 can stand only if the rules gain a continuous drain and conquest becomes lossy; and the first public universe should be announced as finite. Do the protections together kill the fourth X?*

| Question | Outcome |
|---|---|
| Upkeep on strength, a storage limit, a protected reserve | For: all five seats. |
| Lossy capture | For: all five, with a floor. Capture must keep the site and about half of what was built, or conquest never repays (Economy: three captured plants repay a colony in 16–22 days kept whole, 46–62 at half, never at a quarter). |
| Output that falls with distance from the seat | **Rejected.** Three seats against, for three different reasons: it taxes expansion before expansion has a reward; it turns the seat, the design's best decision, into finding a centroid; and it binds the lone ruler while a federation escapes. Its proposer withdrew it, adding a fourth: a second account with a local seat dodges it. |
| A finite first universe | For: five seats. The economy reviewer reversed its Phase 1 position ("nobody can tune sinks for a world that is never wiped without having run one to its end"). The MMO reviewer, who proposed it, narrowed it to something D17 already contains: the first public universe is a test universe, says so, and states its minimum life. |
| Do the protections kill the fourth X? | "Not by themselves" (Military, Economy, MMO); "yes, inside every relief radius" (Adversarial); "only if three things are left unstated" (4X). |

**The shape of upkeep was taken apart and rebuilt.** The first proposal, 0.2 a point a day in dock and 0.3 under way, was attacked from three sides. The 4X reviewer showed the surcharge flattens D22's fast-against-slow ratio from 3.2 to 1.7. The military reviewer showed the difference of 0.1 prices nothing: a 72-hour siege by eight points costs 2.4 propellant more than staying in dock. The adversarial reviewer showed it taxes patience, the weak player's defence, and that "the fence costs what it encloses" was overstated by a factor of about four. What survived is a flat rate, with a force away from its own pools living on what it carried.

**Plunder.** Three rules were on the table and the MMO reviewer showed each fails alone: a besieger who stays takes the whole income indefinitely. The combined sentence that two seats then wrote independently: *a store holds at most two weeks of throughput; a completed siege takes what lies above a one-week reserve (or half of it), as cargo the besieger must haul.* Whether a repeat needs a longer clock is the one part left open; three seats call the doubling artificial and unnecessary.

**Not settled: whether attack still pays.** The adversarial reviewer found one attack worth making under every rule proposed: eight points taking a propellant plant in the middle distance by a twenty-day dark approach, which repays in about twenty days. "That is too little." Its remedy is to add no protection outside the home and to state the attacker's prize. The 4X reviewer's is three statements: a garrison that outlives the clock is lost with it unless it breaks out; a completed siege has a named prize; sites differ in worth. The military reviewer's is a limit: only one lever on siege duration. **All three are compatible and all three are adopted in F-05, F-15 and F-19.** Every seat that addressed it asked for the same test: the attacker's ledger for every target in the scenario under the full stack. If no target pays, a protection comes out.

### 6.5 M4 — Strategic depth versus accessibility

*Motion: a standing answer must be a function, not a constant; doctrine gains exactly one condition per cell, and forces on an operation carry their own row, accepting a larger doctrine screen.*

The principle carried unanimously, including with the 4X reviewer, who had rejected thresholds in Phase 1 as "a step towards scripting" and conceded: "I judged the catalogue against a script, and against an opponent who probes, a constant is a tell that the delay holds still for ten hours."

The wording failed unanimously. Nobody would accept forty-five cells. Five forms were offered:

| Form | Seat | Screen | Objection raised |
|---|---|---|---|
| The condition written into the response, with the governor's default as the best reply | Adversarial | No change | A default good enough to be safe must be right, not secret |
| One accepted-odds value per row; "outnumbered" leaves the grid | 4X, Military | Smaller | A force ratio fits two or three situations of five |
| A cell splits once along its own situation's axis | UX | Grows only where split | More to learn |
| Postures: one stance fills a row; cells override | Player Experience | Smaller for a newcomer | One probe then reads a whole row |
| Three bands in every cell | (Adversarial, Phase 1) | 45 cells | Withdrawn |

Two conditions were set on all of them. A ratio needs a size, and under D27 a sighting gives none, so every form depends on "size is visible when burning" and on a view for the commander (F-08, F-10). And a standing answer may depend only on what the local commander itself observes; a condition such as "only if relief can arrive" lets an attacker change the answer at one settlement by pinning the reserve at another.

**Lead's adjudication.** The first two forms are compatible, cost nothing on screen and replace a hard-coded threshold nobody set: adopt them together as the proposal (F-20). Splits and postures are answers to scope when regions multiply, and wait for the paper probe test all five seats asked for.

### 6.6 M5 — Military competition versus respect for player time

*Motion: being at the screen at the right hour must buy nothing a standing order could not have bought. The rules adopt: a docked garrison cannot be destroyed before its settlement's clock runs out; standing relief within a region; orders that lapse when their situation is over.*

This is the least settled motion, and the most instructive, because the seat that proposed the garrison rule in Phase 1 withdrew it while three others adopted it.

| Seat | Position |
|---|---|
| Military | For, with the first clause re-worded: "A guard that would hold the field still prevents the siege. A guard that would not is taken inside instead of being destroyed; it is lost only with the settlement, and may sally or leave at any time before." Better than the slow battles it had held in reserve. |
| Player Experience | For; withdrew its own rival, sieges in 8-hour watches ("a siege is empty because it has no variables, not because it has no schedule"). Rider: standing relief must fire on the sighting, not the assault, or it arrives late and fights without the bonus. |
| MMO | For the three rules and against every rival, for a reason only its seat gives: any moment at which somebody must be there can be staffed by a group across time zones and cannot by a lone player. Making standing orders as capable as presence is the only repair that does not scale with headcount. |
| Economy | For; the principle must bind the economy too, so a region spends or ships its surplus by standing policy. |
| 4X (in challenge) | As first worded the garrison rule means nothing dies except by its owner's choice. Leaving must be a breakout, fought without the dug-in point. |
| Adversarial | **Against the wording; withdrew the garrison rule.** "Withdraw" already saves the fleet and needs one sentence, not a new rule. The principle as worded is unreachable short of scripting, because a present player composes; the testable form is "nothing the next visit cannot answer". Standing relief as worded hands the attacker the defender's reserve: a one-point feint at Brask moves eight points off Halla, and the real force meets them arriving without the dug-in point. |

**Settled.** The aim. The rivals are out: longer act-by windows cannot exceed the hop they sit inside; watches were withdrawn by their proposer; slow battles are held in reserve by two seats. Orders lapse, and a clock restarts when a besieger leaves.

**Not settled: the garrison, and when relief leaves.**

**Lead's adjudication.** On the garrison, the lead sides with the amended rule over "withdraw", for three reasons. It is the more *attacker*-friendly of the two: a guard that withdraws escapes whole, while a guard taken inside is part of the prize unless its owner acts. It is D13's own argument applied one step further: it does not protect the guard, it moves the guard's fate into the defender's waking hours. And it needs no answer to "where does a lone settlement's guard withdraw to?" It needs the two clauses the debate added: at a home, the garrison is lost when the home is plundered; and leaving is a breakout.

On relief, both seats are right, and the disagreement is itself a decision the player should be given. *Relieve at once* arrives first and fights dug in, and can be drawn off by a feint. *Relieve when the clock starts* cannot be baited, and fights without the bonus. That is a catalogue entry with a named trade-off of exactly the kind D7 asks for. This synthesis is the lead's; the board did not debate it.

Both are proposals to be played, not conclusions. The adversarial reviewer's experiment decides between them: the same night scripted for a four-visit player, a 30-minute player and a bot, once under each rule set, comparing irreversible loss.

### 6.7 M6 — Information transparency versus interface simplicity

*Motion: the first playable is four list-based screens round a two-clock ledger; the free-zoom map and the graphical timeline are deferred until the loop has been played; no percentage is shown that the rules do not compute; the kinematic circle is replaced or supplemented by times.*

Carried by all four seats, each adding something.

- **Console before screens.** The UX reviewer conceded the order to the producer: "the four list screens are the first *drawn* build, not the first playable". The producer put hours on the three routes to a first played loop with five situations: 434–794 as planned, 370–680 with list screens on the engine, 215–370 with a console. The console prints the desk and the ledger as fixed-width text, which is what the wireframes already are, and the grouping and arithmetic are code the engine screens reuse. A console cannot test touch, size or reading distance; that is a later gate.
- **The circle.** Physics had called it "exact and useless"; UX had called it "honest at every age". Each conceded the other's word. The agreed replacement is four states of a track (held, on rails, bounded, lost), each read first as a time at one of the player's own places, with the bound's acceleration taken as the largest that would have gone unseen where the track is. UX added a correction to "on rails": with ten-second sweeps the moment the drive cut is uncertain, so the line is a corridor that widens by 8,500 km a day.
- **The ledger must not leak.** Every "there" line the seat has not heard is a bound, to be computed by one stated rule in the simulation and not on a screen. "Send by" is the seat's estimate of a commander's act-by and should read as one. A report of "what the other answers would have produced" must use only strengths the report already carries, or it tells the seat something it never observed.
- **The desk opens on the player's own operations,** above "decide"; and the game's own reports (applied doctrine, the last transmission) are never folded to one line (Creative Director).
- **What stays in the first playable from the map:** three fixed framings and a camera-relative precision test. "The risk is one subtraction in `double` before the cast to `float`. A test retires it in an afternoon" (Physics).

**Not settled:** whether a console "yes" survives a tablet, and whether lists carry the far frontier without a map. Both are gates in the validation plan.

### 6.8 M7 — Ambition versus development feasibility

*Motion: the design centre is one to fifty humans, solo first. AI empires that plan war are postponed in favour of one autopilot used three ways, with raiders and traders as environment. The route to the MVP changes (paper, then console, rendering in parallel) and the destination does not.*

Carried by all six seats. Its conditions:

- **The floor stays at one.** Two seats challenged the producer's "set the floor for fun at a small group": a floor above one is a floor the game will usually be under.
- **Raiders need bases within reach** (4X): "a 4X needs something to strike". They launch the same operation object by a seeded rule; weighing operations under fog is the expensive part, and it can wait.
- **Raiders enter through the sensor model from outside cover** (Physics): one spawned dark inside low-burn reach pays none of D27's price, and it is the only attacker a solo player meets.
- **The environment must be able to produce the signature moment**, a dark approach on an exposed outpost, from a seeded rule and not from a hand (Creative Director). "Otherwise the lone ruler has weather, not a frontier."
- **One autopilot is one policy to solve** (Adversarial): whoever has probed the settler next door has read every governor and every absent neighbour's regency. It must be safe by being right and not by being secret, which ties this motion to M4's best-reply defaults.
- **Views indexed by seat from S3.4** (MMO, Producer), so a two-seat week can be played by file before any server work.
- **Solo-first moves the cost from the server to catch-up** (Physics): one human and four autopilots need 49 seconds a fortnight on ten-second sweeps against a budget of 2, so change-only tracks come before S5.3.
- **The paper sitting must seat a hostile player.** A co-operative referee finds no exploits.

The MMO reviewer conceded that its own Phase 1 programme of AI treaties and AI-held neighbourhoods "leaned on AI rulers I had not priced"; it shrinks to autopilot settlers with fixed paid services and a shared treaty record between humans. The producer conceded the reverse: the autopilot alone "yields neighbours who grow and nobody to fear".

**What the additions cost.** The producer ranked every addition the board asked for and re-estimated: the first playable comes to about 590–1,100 hours against 530–980, and the first coded loop moves from 145–250 hours to 210–400. "Each addition is defensible; together they add half again to the distance to the first coded answer, which is the case for paper this month." These are one reviewer's estimates.

### 6.9 Unresolved disagreements and unanswered challenges

Not forced to consensus. Each is listed with the cheapest experiment its own disputants named.

| # | Disagreement | Between | What would settle it |
|---|---|---|---|
| 1 | Layout or scaled delay as the way to bring the mechanic forward | Creative Director and Producer (test scale first) against Player Experience and UX (layout first) | The delay-scale constant: the same fortnights at ×1 and ×5 headless, then three real days each, with one player who is not the owner and home confirmation times logged |
| 2 | A garrison taken inside, or "withdraw" defined at a settlement | Military, Player Experience, MMO, Economy against Adversarial | The scripted night, three visiting patterns, each rule set |
| 3 | Relief on the sighting, or on a started clock | Player Experience against Adversarial | The same script with a feint added; or the lead's two-answer synthesis on paper |
| 4 | One accepted-odds value, split cells, or postures | 4X and Military; UX; Player Experience | A second human probes a paper doctrine each way |
| 5 | Whether any attack still pays under the full stack | Adversarial ("too little") against Military, Economy, MMO ("capture and local war remain") | One page: the attacker's bill and prize for every target in the scenario |
| 6 | Together or level; near or far placement | MMO against Adversarial (largely converged) | A cohort model, one day of Python |
| 7 | Listed hop times, or launch windows as a decision | Physics (default) and Military (who gave them up reluctantly) | One paper evening near home, played both ways |
| 8 | Is going dark a live choice once the new rules are in? | Military and Physics (converged on "only in the middle distance") | A Monte Carlo of dark against open raids, split by relief distance |
| 9 | Do operations cure the inbox, or add a screen? | Everyone for; nobody certain | The paper evening, with and without |
| 10 | Is one human among autopilot settlers and seeded raiders a game after month 2? | Producer against Creative Director and 4X | A solo month on the console |
| 11 | Does the owner's appetite survive a console? | Producer's own doubt | Only the owner can say; the parallel rendering track is the hedge |

Challenges made in a rebuttal that their target had no turn to answer:

- Against standing relief, treaties and operations as worded: the three "breaks" by the adversarial reviewer (a feint steers the reserve; a renounced treaty is a sneak attack with a computed window, and "relieve their sieges" is a remote control; end conditions are read by a probe). The first and third are adopted as amendments above. The second stands against the MMO reviewer's treaty proposal, which that reviewer had independently narrowed to one shared record scoped to one neighbourhood.
- Against "on rails, drawn as certain" (UX to Physics): it holds only inside low-burn cover, and "low burn" has no thrust defined.
- Against the absence stance (Adversarial to MMO): a vault entered by not visiting is a shield on demand; a ruler who sees a fleet two days out stays away. The stance must not begin while a contact is tracked inbound.
- Against rich ice where newcomers start (Adversarial to Economy and MMO): conceded independently by the economy reviewer in the same round; rich deposits belong inside the home, which cannot be captured.
- Against "try 48" for Home's reserve (Producer to Economy): a knife edge that depends on the hour a convoy lands; scenario values should come out of a test.
- Against the "1,500 inbox items" figure (Player Experience to 4X): five to eight times too high.
- Against "strategic surprise between neighbourhoods costs about 200 days" (Military and Physics to Adversarial): 44.6 days against a Home array, about 16 against a starter sensor; conceded in the same round, with the remark that this makes the colonising of newcomers worse.

## 7. The three highest-priority problems: solutions compared

### 7.1 F-01 — The loop is a reply

| Option | What it is | For | Against | Cost |
|---|---|---|---|---|
| **A. The operation, thin** | A move order that also carries an aim, one end condition and computed report-due marks. Opportunities and governors' requests arrive as operations already filled in. The desk opens on what the player set in motion. | The player speaks first. Waiting becomes a forecast under test, and an overdue mark turns silence into information. It reuses orders, doctrine and the timeline. It is the vocabulary an AI or a seeded raider needs to start anything. Growth adds scope. | More fields on the composer. Authoring must fit a 5–10 minute visit. End conditions that fire on sightings can be triggered by a probe, so they must fire on engagements. A force's own conduct waits on the knowledge model (F-10). | Nothing on paper and in a console; S to M on the engine |
| B. Regional aims | The ruler sets a purpose per region (expand, fortify, harvest, raid) and governors generate the actions. | Least authoring; fits D9 and D10. | The game plans for the player. It deepens H3 instead of answering H1. | M |
| C. A reordered digest with "openings" | The desk is ordered "in motion, needs you, openings"; one catalogue situation in three is an opportunity and not a threat. | Cheapest; no new object. | The game still speaks first, and an opportunity is an inbox item. In the MVP the "in motion" list has nothing to hold but convoys the scenario scheduled. Its own proposer withdrew it as a rival and kept it as the display half of A. | S |
| D. A larger catalogue | The document's current plan: "the catalogue is where the depth has to come from". | More varied reactions. | It is content, which one developer cannot afford, and it deepens the inbox without changing the player's posture. | M to L |
| E. Wait for the playtest | Build the MVP as planned and see. | Costs nothing now. | The MVP holds one shape of loop, so it cannot compare two; and a dull run could not say whether the loop is dull or the ruler had no aim. | — |

**Recommended: A, entered through C, tested on paper before any of it is coded.** C is not a rival to A but its display. D should not be the first move. The paper test is one evening: the Ruler's Desk played twice on one sealed raid plan, once as written and once with three operations authored at the start, comparing the answer to "at the end of each visit, did you want the next one?" If the version with operations is no more engaging, A is withdrawn from the first playable, and the review will have been wrong cheaply.

### 7.2 F-02 — The order of validation

| Option | Route to the first played loop | Hours to that loop (one reviewer's estimate) | Retires | Cannot tell you |
|---|---|---|---|---|
| A. The plan as written | S0 → S1 → S2 → S3 → S4.7 | 434–794 | Technical risks early; gameplay risks at the end | Whether the loop is fun, until a year in at ten hours a week |
| B. List screens on the engine, map deferred | S0 → S1 → S2.1–S2.4 → S3 → S4 on four screens | 370–680 | The same, six to twelve weeks sooner | The same |
| **C. Paper, then a console on the headless simulation, then B, then the map** | G0 paper (evenings) → `Simulation` with a text driver → four list screens → map | 215–370 (five situations); about 145–250 for a two-situation loop; 210–400 once the board's additions are counted | Rule gaps and dominated responses in an evening; risks 1 and 3 on real rules and real delays at about a quarter of the effort; outsiders by chat | Touch, legibility at 40 cm, whether drawing turns waiting into anticipation. A console "no" on pace is weak evidence; a "yes" is strong |
| D. A browser throwaway | A link, no install | 30–60, every rule written twice | Reach | Nothing the console and chat do not; and it is work the owner does not enjoy |
| E. A Direct2D-only client | Saves part of stage 2 | 40–80 saved | What the MVP retires | Needs an exception to R12 and removes the part the owner most wants to build |

The owner's side, as the producer put it and as it deserves to be put: motivation is the scarce resource of a hobby, and an evening of pretend is not what brings someone to the keyboard; the interface is part of the hypothesis, because whether commanding by report is fun depends on how a report reads; most of the build survives any design outcome; there is no deadline. Those arguments defend the destination. They do not defend the order, and the order costs nothing to change: no simulation task depends on any drawing task, the console driver is the only new work, and rendering continues as a parallel track at the owner's pace.

**Recommended: C.** With three conditions agreed in the debate: every stage ends on a gameplay question with pass and pivot criteria written beforehand; someone other than the owner plays from the first gate, and at least once a hostile player; and nothing visual is stopped on text evidence alone.

### 7.3 F-03 — The defining mechanic arrives late

The constraint all options work under: flight time and light time are tied by `T² = 4·L·c ÷ a`. More delay per day of flight means a lower c, a higher thrust, or accepting that the first delay worth the name is weeks of flight away.

| Option | What it is | For | Against | Cost |
|---|---|---|---|---|
| **A. Presentation and description** | The game describes itself by what is true on day one. The first offer arrives stamped "observed / received" from light-hours away; the array shows something hours old; the regions are drawn on a ladder of light-time whose empty rungs are a visible horizon. | Free. The newcomer recognises the identity in ten minutes. Nothing decided is reopened. | It changes no decision. "The interface can make a real delay visible; it cannot make a trivial one matter." | S |
| B. Layout | A first owned asset three or more light-hours out by weeks three to five, launched in session one. A one-point ship at 1 g is two light-hours out on day 10.9 for about 10 propellant, three on day 13.3. | Keeps 1 g and "1.3 seconds to the next moon". Delay then decides for forces and convoys (for windows of 3.5 to 6 hours, 54–88% of situations are lost to light at two to three light-hours). | A round trip of four to ten hours still fits inside every siege clock, so nothing changes for settlements. A newcomer gains a three-week supply line and needs an early propellant source. A fast uncrewed class to shorten it would also shorten the night. | M |
| C. Scale the delay | Ten times the distances with 10 g drives (equivalently, a lower c). Flight times unchanged; delays ten times longer. Vesper at 3.3 light-hours, the Pale at 50. | The only option that changes decisions in month one, and the only one that makes "the far region is doctrine's" true. | "1 g" stops being a figure anyone can feel. Home moons 13–30 light-seconds apart: a home order takes 27–60 seconds to confirm. 24% of light speed on the Pale run. More delay on a loop without operations multiplies helplessness. | One constant to test; M to adopt |
| D. A patron or an inheritance | The newcomer starts as someone else's far frontier (a founding power light-hours away answers requests and issues charters), or with one distant dependency already built. | Incoming delay from the first session; early aims. | A new entity, or a first session that overwhelms. Trades away "one small outpost". | M |
| E. A compressed clock | Set aside in D1. | Shorter flights. | The delays shrink by the same factor: the Pale's five hours become 43 minutes at ×7. No reviewer supports it. | — |
| F. Nothing | "The gradient is the tutorial." | D23's seconds, minutes, hours teach the idea with no invented rule. | A lesson delivered in week six reaches only those still there. | — |

**Recommended: A now; then measure before choosing between B and C.** Make the delay scale a named constant from S1.5. At the console gate run the same seeded fortnights under a fixed policy at real c, at c ÷ 5 and at infinite c, and count the decisions that differ. Then three real days at each of two settings, once operations exist, with a player who is not the owner. Only then fix the layout of the Arden system (S1.2). D is held in reserve for the case in which the first-week paper test shows the opening lacks purpose.

Two things make this cheaper than it looks. Thrust classes are already an open question (GD 3.2), and GD 8 already records 1 g as "not yet tested in a prototype", so testing it reopens nothing. And the system is invented (D4): no player can check a distance in it against the sky.

## 8. Proposed design direction and prioritised recommendations

### 8.1 The direction in nine statements

This is the lead's synthesis of where the ten reviews and the debate point. It is one coherent proposal, not ten wish lists; every line removes, re-points or reorders more than it adds. None of it is decided.

1. **Identity: rule by standing word.** Distance is time. The empire acts on what the ruler wrote before events. The screen shows the past and says so. The game waits for the player. Light is the law that makes this fair and the far end of the scale, not the headline. A persistent world that must be worth playing alone and gets better with neighbours; designed for one to fifty humans.
2. **The loop: aim, operation, conduct, dated reports, adaptation.** The player speaks first. The desk opens on what the player set in motion and when its next word is due.
3. **Doctrine that is right by default and delegable.** Conditions live inside the responses; the governor's default is the best reply; one accepted-odds value replaces a threshold nobody set. Relief is a standing answer. Being at the screen at the right hour buys nothing a standing order could not have bought.
4. **War with a floor and a prize.** Forces fight where they are slow. D13's clock covers what is inside the walls. A completed siege has a stated prize; raiders sack and do not raze. One lever on siege duration, and no protection outside the home beyond it. The screen tells the truth about warning.
5. **An economy of two goods with two drains.** Flat upkeep on every point of strength; capped stores with a protected reserve. Everything that changes hands moves by convoy. Every home can always run.
6. **A world that grows on the clock.** One open neighbourhood at a time; one autopilot for governors, absent players, AI settlers and new neighbourhoods; raiders with bases. The first public universe is a test universe with a stated minimum life.
7. **Physics kept where it makes a decision.** Keep the 1 : 1 clock, real c, the thrust law, propellant and brightness. Make bound groups rigid. Give knowledge a third tier. Treat thrust and the spacing of the tiers as tuning values to be measured.
8. **A ruler's desk, not an admiral's bridge.** Lists and a two-clock ledger first; the map of beliefs as four states of a track read as times; no number the rules do not compute.
9. **Paper, console, lists, map.** Every stage ends on a gameplay question with its criteria written beforehand, and someone other than the owner plays from the first one.

### 8.2 Recommendations in order

Ordered by when they must happen, which is also roughly by value per hour. "Cost" is for one developer; the hours are the producer's estimates where given.

**This month, on paper, before any more code is planned**

| # | Recommendation | Answers | Cost |
|---|---|---|---|
| 1 | Run the removed paper sitting of the Ruler's Desk, twice on one sealed plan: as written, and with thin operations. Put a second person in the ruler's chair, and once a hostile one. | F-01, F-02, F-04, F-20 | Two or three evenings |
| 2 | Repair the catalogue and the fight rule on paper. Settle the rule conflicts and the six missing economic rules. Enumerate every response with a script first. | F-04 | Hours |
| 3 | Play a first week on paper with someone who has not read the design. | F-17, F-03 | An afternoon |
| 4 | Correct the figures. Give the mockup a status and bring GD 4.2 up to date. | F-12, F-13 | An hour or two |
| 5 | Take the owner decisions in [OwnerDecisionBacklog.md](OwnerDecisionBacklog.md) marked "now": the design centre, the route to the MVP, the identity statement. | F-14, F-02, F-03 | Decisions |

**Before stage 1 is coded**

| # | Recommendation | Answers | Cost |
|---|---|---|---|
| 6 | Rigid bound groups; the encounter rule ("forces fight only where they are slow"); propellant charged on the total, in tenths, never zero; the delay scale as a named constant; bisection, integer state. | F-09, F-08, F-03 | A saving |
| 7 | Views keyed by place and indexed by seat; tracks as segments; detection as intervals. Before S3.4. | F-10 | M (30–50 h) |

**The first coded loop**

| # | Recommendation | Answers | Cost |
|---|---|---|---|
| 8 | `Simulation` first, with a console driver that prints the desk and the ledger as text; logs, the speed switch and a seeded raid generator at this stage; rendering as the owner's parallel track. | F-02 | 15–30 h new |
| 9 | The thin operation; standing relief in two forms; the garrison rule; orders that lapse; the response budget in place of "exposed"; accepted odds and best-reply defaults. | F-01, F-05, F-06, F-07, F-20 | S each; about 40–80 h together |
| 10 | Give the scenario an aim, a founding and a staged far frontier; three sealed plans, one adversarial; run the same seeded fortnights at real c, c ÷ 5 and infinite c. | F-11, F-03 | S to M (20–40 h) |

**The first drawn build**

| # | Recommendation | Answers | Cost |
|---|---|---|---|
| 11 | Four list screens round a two-clock ledger; four track states; three size classes and a minimum text size; redraw on events. The free-zoom map and the graphical timeline after the loop has been played. | F-21 | Saves 60–120 h before the first loop on the engine |
| 12 | A two-seat week played by file, before any server work. | F-26, F-05 | S, given #7 |

**Before anyone but the owner plays a persistent world**

| # | Recommendation | Answers | Cost |
|---|---|---|---|
| 13 | The drains and the plunder rule; the placement rule; protection for absence; one autopilot used four ways; honours on flows. The first public universe announced as a test universe with a stated minimum life. | F-15, F-16, F-18, F-19, F-23, F-27, F-28 | S to M each; mostly design |

What this costs in total, on the producer's estimate: the first playable comes to about 590–1,100 hours against 530–980 for the plan as written, because the board asked for additions as well as cuts. What it buys is the position of the first answer: the first coded loop at 210–400 hours instead of 434–794, and the first played loop this month instead of next year.

## 9. The eleven closing questions

**1. Why would someone choose to play Vector:Zero?**
To rule at a distance, and to sleep. The moment the game exists for is opening it at 07:00 to a dispatch from five light-hours away about something that ended at 02:00, decided by a standing order written last week, and then having to work out what is true now. It offers a plan made on Sunday that runs all week, a loss that always comes with its story and never with elimination, and a strategy game in which, at range, checking more often buys nothing. The plausible audience is where players of slow multi-day strategy meet players of hard-science strategy, on Windows: a niche of a niche, and one that is poorly served.

**2. Why would someone stop playing it?**
In the order the design's own numbers make likely. The first week: three taps, a timer, about one event a day, and nothing that distinguishes it from any builder. Having nothing to want: an inbox of threats answered from a catalogue solved in a fortnight. Success that is rewarded with slower feedback and no new verbs: 3.5 hours, then 6 days, then 17 days, then 3 months. A loss that could not be answered and has no aftermath: a region gone over three days of countdown and a return trip of weeks. Being alone: after the first conquest a lone human runs out of world. And, where there are other humans, being farmed as a tenant who cannot leave, or finding that the neighbour who checks every half hour wins the near-home game.

**3. What makes the game genuinely distinctive?**
Not the light delay as such, but three things that follow from taking it seriously. One seat of command with one point of view, enforced by a server that never sends the truth. Every fact on screen carrying its age and its source. And earliest confirmation: before committing, the game can say when the player will know whether it worked. A fourth is close behind: stealth as a price paid in time, by a law clean enough to draw as one curve.

**4. Which existing mechanic has the greatest unrealised potential?**
Earliest confirmation, with the timeline behind it. Today it is a line on a draft order. Because flight and light are computable, the game can know when every piece of news is due, mark each expectation, and say "overdue: no word from the Home Squadron since Tuesday 14:00". That turns silence into information, a quiet visit into checking a forecast, and waiting into anticipation, with no manipulation at all. The runner-up is the seat of command, which becomes a live decision the day there are operations for a ruler to accompany.

**5. Which mechanic introduces the most unnecessary complexity?**
Live orbital motion inside a neighbourhood. It forces an intercept solver and a choice of reference frame, makes every quoted hop time true for about a day, lets an "exposed" mark flicker with the moons, and creates no decision the player takes. On the roadmap rather than in the rules, the largest unnecessary cost is AI empires that plan war: an estimated 260–570 hours and a tax on every later mechanic.

**6. Which design assumption presents the greatest risk?**
That commanding by report and doctrine is fun, and beneath it that an outcome produced by a standing answer feels like the player's own. The design names this itself as the risk beside which "nothing else matters", and then tests it last. The second is that players will return a few times a day with no artificial hooks when the documents supply about one event a day; no reviewer could refute it, and the honest course is to learn it from a visit log.

**7. What should be simplified or removed?**
Moon motion as physics (keep it as a picture). Interception in deep space. The "outnumbered" situation, Sortie as written and Delay. The kinematic circle as drawn. Every percentage in the mockup. The free-zoom map and the graphical timeline from the first playable. Ten-second sensor sweeps as a data model. "Exposed" as specified. AI war planning. Design work for five thousand players. "The light-delay game" as the label, and "artificial rule" as a veto. And one thing never to add: a tax on output by distance from the seat.

**8. What should be strengthened?**
The ruler's intent: aims and operations. Plain orders, which GD 5.2 leaves at one word and which the far frontier needs more than doctrine. Offence and its prize. The delegation of relief. The first week. The economy's drains. The protection of an absent player. The lone human's world. The third tier of the knowledge model. And, above all, the test of the core loop.

**9. What should remain unchanged?**
One seat and one point of view. The truth/belief boundary enforced by the build. The 1 : 1 clock and the real speed of light. Speed, propellant and brightness as one choice. The 24-hour floor and the home that endures. The shown risk and the last transmission. Earliest confirmation. Words instant, deeds at light speed. Regional pools with real convoys. A fixed catalogue instead of scripting. No daily rewards.

**10. What is the cheapest way to establish whether the game is genuinely enjoyable?**
One evening on paper. The sitting D30 cancelled still exists in the repository's history: about twelve visits, one person as the ruler and one as the universe working out what the seat could know. Play it twice on one sealed raid plan, once as written and once with three operations authored at the start, with someone other than the owner in the ruler's chair if at all possible. Add an afternoon for a first week on paper with someone who has not read the design. No code, nothing delayed, and both the catalogue and the first week are changed while change is free.

**11. What should the developer do next?**
1. Decide the design centre (one to fifty, solo first) and accept the change of route, not of destination.
2. Run the paper sittings, with a second person and once with a hostile one.
3. Repair the catalogue, the fight rule and the missing rules on paper; correct the figures; give the mockup a status.
4. Before stage 1: rigid groups, the encounter rule, the delay scale as a constant.
5. Build the simulation first with a console driver, logs and a seeded raid generator, and keep the renderer as a parallel track.
6. At the console: the thin operation, standing relief, the garrison rule, the response budget; then the runs at three delay scales, and only then fix the layout of the system.
7. Then four list screens, then a two-seat week by file, then the map.

Each step ends on a question whose pass and pivot criteria are written before it is played. They are in [MvpValidationPlan.md](MvpValidationPlan.md).

## Appendix A — Scores by seat

Each specialist scored the dimensions it had a grounded view on. Blank means no score was given. The scale: 1 fundamentally unresolved; 2 significant design work required; 3 promising but unvalidated; 4 strong and coherent; 5 demonstrated by evidence (not available: there is none). The lead's score is a judgement and not an average; its rationale for each dimension is in [ExecutiveSummary.md](ExecutiveSummary.md).

| Dimension | CD | GD | PX | MM | EC | MS | UX | PH | AD | PR | Lead |
|---|---|---|---|---|---|---|---|---|---|---|---|
| Game identity | 3 | 4 | 4 | 4 | | | 4 | | 4 | 4 | 3 |
| Originality | 4 | 4 | | 4 | | 4 | | 4 | 4 | | 4 |
| Core gameplay loop | 2 | 2 | 3 | | | | 3 | | | 3 | 2 |
| Player agency | 2 | 2 ¹ | 3 | | | 2 | | | | | 2 |
| Strategic depth | 2 | 2 | | | 3 | 2 | | | | | 2 |
| Onboarding | 2 | | 2 | | | | 2 | | | 2 | 2 |
| Long-term progression | 2 | 2 | 2 | 2 | 2 | | | | 2 | | 2 |
| Economy | | 2 | | | 2 | | | | 2 | | 2 |
| Warfare | | 2 | | | | 2 | | 2 | 2 | | 2 |
| Social gameplay | | | | 2 | | | | | 3 | 2 | 2 |
| Multiplayer fairness | | | | 2 | 2 | 2 | | | 2 | | 2 |
| User experience | | | 3 | | | | 2 | | | 3 | 2 |
| Respect for player time | 3 | | 3 | 3 | 4 | 3 | 3 | | 3 | | 3 |
| Technical feasibility | | | | | | | | 3 | | 3 | 3 |
| Single-developer feasibility | | | | 2 | 4 ² | | 2 | 2 | | 2 | 2 |
| MVP effectiveness | 2 | 2 | 2 | 3 | 2 ² | 2 | 2 | 3 | 2 | 2 | 2 |

¹ Lowered from 3 to 2 by the reviewer in the debate. ² Scored for the economy only.

## Appendix B — Where each deliverable is

| File | Contents |
|---|---|
| [ExecutiveSummary.md](ExecutiveSummary.md) | Verdict, scorecard, the five strongest elements, the five largest risks, the five highest-value recommendations, next steps, and the recommendation on the MVP |
| ConsolidatedReview.md | This file |
| [ProposedDesignChanges.md](ProposedDesignChanges.md) | Proposed replacement and additional text for `GameDesign.md`, section by section |
| [MvpValidationPlan.md](MvpValidationPlan.md) | Hypotheses, gates, instrumentation, pass and failure criteria, recommended scope, and the decisions each result triggers |
| [OwnerDecisionBacklog.md](OwnerDecisionBacklog.md) | The decisions that need the owner, with options, trade-offs, a recommendation and the cost of postponing |
| `AgentReviews/Agent01…Agent10` | The ten independent Phase 1 reviews |
| `AgentReviews/Debate/` | The ten Phase 3 rebuttals |
