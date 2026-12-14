# Fact check A: F2-01 to F2-13 and the item to verify

**Read:** the brief, `CandidateList.md`, Seats 1 to 7, Seat 8 for D40 only, `Evidence/`, and every `path:line` below. **Ran:** the pacing model and the seats' scripts on copies; the preview driver on `system-run` (about 70 dumps); PIL over Seat 4's stills; greps. **Could not:** play the hosted game or a GPU build (every screen claim is the preview's), or re-run Seat 6's follower end to end (I parsed its log and replayed parts). My work is in `/tmp/claude-0/s/316927279272/scratchpad/factcheck-a/`; nothing in the tree changed. One slip: I ran the leader's `dump_texts.py` once, and it rewrote `/tmp/claude-0/s/316927279272/scratchpad/shot_rows.json`.

Marks: **M** measured ("re-ran": I ran it; "opened": I read the seat's or the leader's output), **D** documented (I quote the tree), **J** judged.

## Verdicts

| Item | Verdict | What matters most |
|---|---|---|
| F2-01 | holds in part | Every figure reproduces, but "48 to 71%" is Seat 2's "not worth making", which includes upkeep visits; empty or offers only is 44 to 64%. |
| F2-02 | holds | D170 decided that an offer is a decision on the rail, and the claim is "kept for stage B" on purpose: two bullets challenge decisions, they do not find gaps. |
| F2-03 | holds in part | The phone has the next-news card, as the rail's last page without its heading; the ship's tag is built and reads "your ship". |
| F2-04 | holds | 0 of 440,700 holds at Seat 4's stated threshold (more than 8 of 255). |
| F2-05 | holds in part | D163 already decides the siege's card; the build falls short of it. The card shows until 10:42, and output returns at day 19 09:42, not 12:00. |
| F2-06 | holds in part | "Three raids" are two raids and a raid line for a contact that never came. |
| F2-07 | holds | D183 dropped "thrust variety" on purpose; no row accepts a send with no thrust. |
| F2-08 | holds in part | A survey's record is read in four places; what is true is that no outcome depends on it. |
| F2-09 | holds in part | Standing orders also open from the day-1 hint, as Seat 3 itself says. |
| F2-10 | holds | Seat 3's stills are `base-*`; the same sheet and the same cost show on `system-run`. |
| F2-11 | holds in part | `Choices.csv` already has an `origin` column, for four order kinds; the report does not read it. |
| F2-12 | holds in part | The week without hints is the owner's D252, not D115 to D119; D261 and D262 measured this run already. |
| F2-13 | holds | All four reproduce on `system-run`. |
| To verify | traced | Not staged and not a raid: the governor reads a lost contact as inbound whenever an order makes it look. |

## The items

**F2-01. Holds in part.**
- M re-ran: `ClassVisits.py --offers` on a fresh copy of `Tools/OverhaulTuning` gives output identical to `Evidence/Pacing/VisitClasses-Summary.txt`. Normal pattern, both orders: empty by D158 is 10, 14, 5 and 7% by week, so "5 to 14%" holds. 48, 71, 55 and 68% is the share Seat 2 calls not worth making: upkeep, offers only or empty. Empty or offers only alone is 44, 64, 45 and 55%. The list describes the second and gives the first's figures.
- M re-ran, `seat7/count.py`: week 2, normal balanced: 38 decisions, 28 of them offers, 16 visits of 28 offers only, 5 empty. Holds.
- M re-ran, `seat3/classify.py`: 83, 88, 76, 72, 78 and 74%, so "72 to 88%" holds as the script stands. Seat 3 states that the script misses one player-started decision a run; corrected where that falls in week 2, the range is 71 to 88%.
- M re-ran: a copy with `Tables.py:279` set to `B_LAST_DAY = 56` gives listings identical to Seat 5's. Weeks 5 to 8: 20 to 24 of 28 visits stream-only, 2 to 5 empty. Holds. D: D158 names "week 2 or week 3" only, so "still passes" applies it beyond its words.
- D: `GameApp/VisitQuestionsScreen.cpp:92` and `CommonLogic/RunLog.h:31` say what is claimed (the list omits the folder). M re-ran: `Report.py` holds no "want". Absence true: `MvpPlan.md:321` says the answer is logged; nothing says who reads it.
- M opened, Seat 6's `follow-23.txt`, parsed by me: runs of 20, 10 and 24 on the dates given; 73 of 81. Holds.
- Ledger. D120 gave the stream the job of filling quiet visits. D141: the model's empty visits "are checked against SA.10's logs and are not a pass criterion". D158 is a change of course, not a test of worth. ADR-038:110 defines an empty visit by orders sent, an opportunity "taken or declined" included. `Overhaul.md:2480` lists week 2 as open "until it is played". So the measure is a known tripwire. No row accepts that most visits may be offers only.
- Two figures, one name. Seat 2's "offers only" in week 2, normal balanced, is 14 visits with 4 empty; Seat 7's is 16 with 5. Seat 2 classes a visit by the best thing in it, so an offers-only visit at which news landed is an outcome read. The record should carry the count by decisions (16 of 28 offers only, 21 with the empties; rushed 18 and 21), and Seat 2's 48 to 71% under its own name.
- Rewording: "5 to 14% of visits are empty as D158 counts them; 44 to 64% are empty or hold offers only; 48 to 71% are not worth making by Seat 2's rule (no threat answered, no outcome read, no live choice)."

**F2-02. Holds.**
- M re-ran: 53 of 108 offers hold no trade. It is so in all six runs, not only normal rushed.
- D: `GameLogic/OpportunityStream.cpp:278` holds the claim "kept for stage B"; `Overhaul.md:2353` says the same. M re-ran, grep: nothing else reads a claim. The deferral is knowing.
- D: ADR-033 `:96` and `:100-104` say what is claimed; `:100` chose that a taking "lands in the same millisecond". `GameDesign.md:570` holds D45's words. D125 kept D45 for the trader by sending a ship, and set an instant swap aside. Absence true: no row weighs the derelict against D45 (ADR-033 names D45 only at `:106`).
- D: an offer is a decision with `expires` (`GameApp/OpportunityRail.cpp:184-190`) and its deadline is the same chip as a raid's (`GameApp/EventRail.cpp:117`, `:450`). D170 decided this in words: "there is no 'Worth a look' section". D24 at `GameDesign.md:122`, and the pinned seed at ADR-033:92, hold.
- "Does not look at what the player holds": Seat 3's still is `base-*`. M re-ran on `system-run`: an idle seat with no Lab is offered "2 hours off the research under way" on days 5, 6 and 9.
- M opened: "N NEED YOU" at 81 of 81 visits. M re-ran: on day 3 19:00 the threat is below four offers on the tablet, and card 5 of 8 on the phone (idle run). M opened: at day 22 08:00 the request is below four offers on the tablet. The phone that day: not checked.
- Seats 2 and 7 used `base-*` stills here; the `system-run` dumps say the same.

**F2-03. Holds in part.**
- M re-ran: the words "next news" are in 0 of the leader's 38 phone dumps and 48 of 48 tablet and desktop dumps. But the phone draws the card, as the rail's last page with no heading: "Shipyard 1 finished · In 7 min. · 19:09" is card 3 of 3 on day 1, and "Nothing is due" is card 8 of 8 on day 3. On the tablet with four or five offers, "NEXT NEWS" is below the fold until "▼" is tapped (days 3, 4 and 5). So "48 of 48" is true of the leader's stills only.
- M opened: `t-s4-map-flight` (scenario `system-run-ships`, Veil's card open) holds no ship name and reads "Nothing is due". M re-ran: on `system-run` at 20:31 the map draws "SURVEY SHIP · your ship". D: `GameApp/SystemView.cpp:1277`. The tag is built; it gives no destination and no hour. `Overhaul.md:1392`, `:1403` and `:1430` say what is claimed.
- M re-ran: "55 of 109" is "a routine level or ship" in Seat 2's output. It is the model's projection, which counts every landing; the built rail does not. `EventRail.cpp:382` and `:403` hold.
- D: `EventRail.cpp:234-374` holds; the only flight it counts is an order in motion (`GameApp/RaidRail.cpp:229`). ADR-042:127 holds the quote. M: "Nothing is due" at day 2 19:00 (opened), and at day 4 19:00 with the raid 14 h 42 min out, day 16 18:00 and day 20 08:00 (re-ran). The landing is on none of them.
- D: ADR-038:133 is exact. D40 is provisional.
- M re-ran: 19 visits, 8 of them "waiting for: nothing" (my listing is identical to Seat 2's); `SailDate.py` gives 2.4 to 9.3 days.
- Ledger. D208 put next news last. D50 is provisional until played. D188 asks G0's players about "next news". No row accepts a flight missing from it.
- Rewording: "On the phone the next-news card is the rail's last page and has no heading; on the tablet it is below the fold when four offers are open. A flying ship's tag reads 'your ship' where it fits, with no destination or hour."

**F2-04. Holds.**
- M re-ran, PIL with Seat 4's rule (a channel moves more than 8 of 255): 0 of 440,700 pixels at day 3, day 5 10:40 and day 7; 33.2% after the turn; the map against day 1 is 51.0, 77.3 and 76.3%. Compared exactly, 484, 32,268 and 39,455 pixels differ, by at most 3 levels. "Between visits" should read "from day 1".
- D: `GameApp/SystemScreen.cpp:146-151`, ADR-047 lines 98 and 163, `UIImprovementReview.md:90` and D91 say what is claimed. ADR-047:163 accepts the loss knowingly: "which this ADR does not do".
- D: `GameApp/BaseFeed.cpp:149` holds. M opened: `x-played-d1-2101` reads "Depot 1 finished · 20:16". M re-ran: "Mine 2 finished" reads 19:46 when stepped past alone, and 22:59 when one advance spans a later report. It is the stepping; the hosted client is not checked.
- M re-ran: 0 of 53 phone dumps hold "LV". M opened: in `p-s4-system-lab.png` research is a queue row only.
- Seat 7's test on the right screen, M re-ran: Seat 4's `system-run` phone dumps of idle day 3 and day 7 differ only in the count, the top card, the day and the two stores.
- Absence true for the outpost-first screens: the plan's "while you were away" (`MvpPlan.md:542`) was the Desk's, and no code holds it.

**F2-05. Holds in part.**
- M opened: `t-s4-outpost-d5-1040` reads "LIVE" and carries the card "Cradle under siege … hold out at 10:42". M re-ran, idle, 10:40: the map gives the raider no text on phone, tablet or desktop, and Cradle reads "home base · live".
- M opened: Shield "LV 1" in `x-played-d1-2101` is "Shield · not built" in `x-played-d5-1046`, and the raid's log line names no loss.
- The "spent contact" still, `d-idle-map-d7-1900`, is the idle run, in which Cradle is under siege until day 12: that contact is the besieger. M re-ran on a played run (Shield built, raid over day 5 09:42): at day 7 19:00 the map reads the same line. The claim holds, on another still.
- M re-ran, idle, tablet: no siege card at day 5 10:43 and 12:00, nor on days 6, 9 and 11; the header reads "LIVE"; the sack is logged at day 12 09:42. Afterwards the rates read "−1/day" and "Steady" with no cause. Output returns at day 19 09:42 (stopped at 09:30, running at 09:45; `CommonLogic/Tuning.h:70`). 12:00 was Seat 6's visit.
- Ledger. D163 decides it: "the inbound card gives way to the siege's card, and 'Raid on Cradle: over' appears only when the siege ends". D11 and D172 read as cited. D261 records the idle newcomer's siege to day 12 and the stop to day 19 as known.
- Rewording: "the siege has no card after its first hour, against D163".

**F2-06. Holds in part.**
- M re-ran: no log line for Veil at day 1 23:05; the map's card reads "Surveyed Day 1 22:59 · unclaimed". None for Marrow, docked day 4 13:47. Both raids read "Standing orders met it", a fixed text (`GameApp/RaidRail.cpp:103`). No line for the landing at day 20 08:00. M opened: the first word is "Seen 5 h 16 min ago" at day 22 08:00, 2 days 3 h after landing.
- The third "raid", ended day 16 02:01, is the item to verify: no raider came.
- Ledger: D11 and D163 ask for the story. No row accepts silence on a survey or a landing.
- Rewording: "none of five outcomes (two surveys, two raids, one landing) has a line naming the result, and a sixth line reports a raid that did not happen."

**F2-07. Holds.**
- D: `GameDesign.md:561`, ADR-032:71, `GameApp/BaseFeed.cpp:762` and `Overhaul.md:2383` say what is claimed. M re-ran: the `system-run` send sheet gives one landing a row and no thrust.
- D: `Tools/OverhaulTuning/Model.py:733` sends "Veil, then Marrow at 0.1 g", landing day 8 23:02. The build's survey ship flies at 1 g (`CommonLogic/Tuning.h:434`). M re-ran: the sheet gives Marrow in 2 days 5 h. Seat 3 cites `StageA-Checks.txt`, which does not hold the words; `StageA-Visits-*.txt` do.
- Ledger. D183 dropped "thrust variety" knowingly. D88 and D108 keep thrust as research, which F2-08 shows unbuilt. D262 notes that the model plays the old first session.

**F2-08. Holds in part.**
- M re-ran, grep: the seven items are named only in the tables of `CommonLogic/ResearchTree.cpp:73-89`. `ResearchTree.h:38` is Seat 2's citation, not Seat 3's; it reads "stage B for the rest". ADR-031:50: "Those effects are not built here". The deferral is knowing; no row says the Lab sells them meanwhile. M: 300 of 456 hours, computed from `Tuning.h:483` and `:487`.
- `GameLogic/Universe.cpp:1948-1953` and ADR-032:88 hold, but the record is read: `Universe.cpp:1049` (a second survey is refused), `GameLogic/FirstSession.cpp:46`, `CommonLogic/ChamberlainHint.cpp:615` (the onward hint), `GameApp/BodyCard.cpp:98` (the card). Rewording: "no founding, offer or outcome depends on a survey's record".
- M re-ran: `Model.py --stage b` is identical to `StageB-Checks.txt`; lines 59 to 76 are the same across the three temperaments. ADR-059:42 already records it, and D247 leaves the presets "Open to the owner's retune".

**F2-09. Holds in part.**
- M re-ran, grep over `GameApp`: `OrderKind::Operation` is in two name tables only. Six kinds are in those tables alone; `AskForDetail` and `SetAcceptedOdds` appear besides only where orders are read. So 8 of 23 have no drafting screen (J, from the files).
- D: `GameApp/BodyCard.h:60-64` holds. A ship in flight: no order kind recalls one (`CommonLogic/Order.h:32-61`); not tried on screen.
- D: the standing-order sheet also opens from the day-1 hint (`GameApp/ChamberlainRail.cpp:236-239`), the only other maker of that jump (M, grep). Seat 3 says "a live card or the one hint". Rewording: "Standing orders are set from a live threat's card or the day-1 hint; nothing holds them at rest."
- D: D40 and D183 read as cited (`Evidence/DecisionLedger-D001-D130.md:146`).

**F2-10. Holds.**
- Seat 3's stills are `base-*`. M re-ran on `system-run`, idle, day 3 19:00: the sheet reads "Raise the alert · Standing order · Ships stay in port; the guard stays home", "Scout them · One ship flies past and reports back", "Meet them outside · The guard goes out to fight on the way in". No line names a guard, the output, the Shield, or whether Cradle holds. D: `MvpPlan.md:691`, `:764` and `Tuning.h:127` hold.
- M re-ran: the alert sent at 19:00 drops the rates at once to +4.5 and +0.5 a day; unanswered they fall at day 4 18:49. "32 hours" is Seat 3's send at 10:30 (arithmetic; not run).
- M re-ran: the day-1 sheet lists three names and describes none; the three founding rows differ in the governor's word only. The 30 is the sum of Seat 6's table. "Three sheets with a live alternative": not checked.

**F2-11. Holds in part.**
- D: ADR-038:110 holds. But `Choices.csv` has an `origin` column, "report" or "player" (`CommonLogic/RunLog.h:44-49`, `RunLog.cpp:134`), written for answers, standing answers, operations and answered requests (`GameLogic/HostedRun.cpp:327-386`). Builds, sends, research and offers get no row (`:414`). M re-ran: `Report.py` reads no origin.
- D: `Overhaul.md:812-819` holds; D183's "dropped, not moved" is a knowing choice. The check reads "at least one expected report landing per visit, on average", not "on every visit".
- Rewording: "the log tells report from player for four order kinds only, and G0's report does not read it".

**F2-12. Holds in part.**
- M opened and parsed: 10 orders in the first sitting (9 hinted, 1 offer taken), 3 in the next seven days, 13 from day 8 22:30. M: at day 2 19:00, two offers, no hint, "Nothing is due", queue 0 of 2 (opened); at day 1 21:00 nothing is building (re-ran).
- D: `Tutorial.md:95` holds the words, said of the retired drill; applying them to the hints is the seat's judgment.
- Ledger. D252, the owner's choice of 11 December: "stage A's week keeps D184's hints alone". D261 measured a hint-only newcomer to day 28. D262 measured the first sitting and warns that a long one "would make day 2 feel empty". The gap is decided, and partly foreseen.

**F2-13. Holds.**
- M re-ran, phone and tablet: the first hint opens "Build on site 4" with Depot chosen, and the button queues "Depot 1". D: `Tests/GameAppTests/SystemScreenTests.cpp:895` asserts the site only.
- M: the Lab hint opens the Research tab, "Needs Lab 2." (opened; "Needs Lab 3." in my run at day 9 08:04). M re-ran: the founding hint's first row is "Found on Veil".
- M re-ran, phone: with the settler ship queued the sheet draws the queue, Reach, Sight and Drive, and no Guard, under the hint "Queue the guard ship behind it". D: the loop breaks at `GameApp/SiteSheet.cpp:455`; the file has no scroll.

**To verify. Traced.**
- M re-ran: no card at day 15 22:30; one minute after the settler's send, "Unknown ships heading for Cradle · Strength 1 to 3 · Decide by Day 16 07:08 · Seen 2 days 11 h ago". Taking a derelict instead raises the same card. With no order there is no card and no raid line to day 17 08:00. An offer taken at the hours I probed between day 11 22:30 and day 15 18:00 raises none.
- The contact is the week-two raider, which fell back on day 11 09:58 and left view about day 13 11:31.
- D: any order carried at Cradle ends in `Assess` (`GameLogic/Governor.cpp:1303`), which opens the situation for a track that `IsInbound` (`:254`). An unseen contact is placed "as near the settlement as [its circle] allows" and is inbound if it could arrive within 24 hours (`CommonLogic/Track.cpp:268-291`, `Tuning.h:100`). The widening circle met that test on the evening of day 15; nothing looked until an order landed.
- M re-ran: the card goes at about 02:00, and the log reads "Raid on Cradle: over · Standing orders met it. It ended at 02:01 there". Why it closes then: not traced (J: the circle reaches Cradle, `Track.cpp:286`).
- So: the rule is designed (`MvpPlan.md:691`); the minute is an accident of when the governor looks; the "raid over" line reports a raid that did not come.

## For the leader

Figures and words to change:
1. F2-01: "48 to 71% hold nothing, or nothing but a card" is 44 to 64%; 48 to 71% includes upkeep visits.
2. F2-01: "72 to 88%" is 71 to 88% once Seat 3's stated undercount is corrected.
3. F2-01: week 2's decisions, normal balanced, are 38 (re-ran). Seat 3 writes 37, Seat 6 39 (not reproduced).
4. F2-02: "53 of 108" is true of all six runs.
5. F2-03: "0 of 38" counts the words; the phone has the card. "48 of 48" is the leader's stills only.
6. F2-03: "untagged square" is that still; the tag reads "SURVEY SHIP · your ship".
7. F2-03: "55 of 109 … a routine level" is "a routine level or ship", in the model's projection.
8. F2-04: "0 of 440,700" needs Seat 4's threshold; "between visits" is "from day 1".
9. F2-05: output returns at day 19 09:42. `d-idle-map-d7-1900` shows a besieger, not a spent contact.
10. F2-06: "three raids" is two.
11. F2-12: "10 hinted actions" is 9 and one offer.

What the seats' files do not say, or say otherwise:
- F2-08 gives `ResearchTree.h:38` to Seat 3; it is Seat 2's.
- F2-09 drops "or the one hint" from Seat 3's sentence on standing orders.
- F2-11's "on every visit" is "per visit, on average" in `Overhaul.md:817`.
- P-13 and disagreement 7 cite D115 to D119 for the pace of the hints; Seat 6 writes that too, but the row is D252.
- F2-02 and F2-05 do not say that D170 and D163 already decide the point.
- `RunLog.h:31` is `CommonLogic/RunLog.h:31`.
