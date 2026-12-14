# Seat 7. Other slow games

Design review of 14 December 2026. Nothing here is a decision.

## 1. What was read and run, and what was not

**Read.** `Brief.md` and the seat's paragraph. `GameDesign.md` 1, 2, 5.1 to 5.3, 6.1 and 7. `Overhaul.md` 2.1 to 2.12, 3.1 (research, ships, opportunities, and both "what the model shows") and 4. Both ledgers, `PriorReviewClosure.md`, `Pacing/README.md`, `StageB-Checks.txt` and the six stage-B listings. `UIImprovementReview.md`; `UIDesignSystem.md` 1 and 5.3; ADR-032, ADR-033 and ADR-038 in part; the first review's Agent03, H6. Pictures opened: `p-played-base-d5-1900` and `p-idle-map-d7-1900`. Text dumps read: the phone series and nine standard shots.

**Run.** Two scripts over the stage-B listings, kept in `/tmp/claude-0/s/316927279272/scratchpad/seat7/`: `count.py` and `runs.py`. For each visit they count the decisions that are opportunity cards (survey find, derelict, claim, trader's offer). They find 26 normal visits in days 1 to 7 where the model's summary says 25. `diff` and `grep` over the shots' text dumps and the documents are given where used.

**The web.** Search worked. A fetch of `gamedeveloper.com` was refused, because the host is not allowed in this session, so no page was read in full. A numbered source below is a page the search returned, and any quotation from it is the search's excerpt, not checked against the page. Everything else about another game is from memory. Both are Recalled. A search for Hades' Star found nothing, so it is left out.

**Not done.** `Overhaul.md` 2.13 to 2.19, `Interface.md`, `Tutorial.md` and `MvpPlan.md` were only searched. No picture was rendered and the model was not run again.

**Sources.** [1] mcvuk.com/we-wanted-to-minimise-the-number-of-times-per-day-a-player-has-to-check-in/ and killscreen.com/subterfuge-strategy-game-parents-and-busy-people/ · [2] gamedeveloper.com/business/multiplayer-growing-pains-in-subterfuge · [3] bit-tech.net/reviews/gaming/pc/the-price-of-neptune-s-pride/2/ and electrondance.com/the-aspiration-cometh/ · [4] gameforge.com/en-GB/games/ogame-expeditions.html · [5] support.innogames.com/kb/TribalWars/en_DK/1201 and support.travian.com/en/articles/62-truce · [6] wiki.eveuniversity.org/Skill_training and wiki.eveuniversity.org/Reinforcement · [7] hattrick.org/Help/Rules/Training.aspx and en-us.hattrick.org/Help/BeginnersGuide.aspx · [8] pocketgamer.biz/how-f2p-designers-should-balance-wither-and-daily-rewards · [9] wikipedia.org/wiki/Neko_Atsume and ludusnovus.net/2015/07/30/the-feline-grace-of-neko-atsume · [10] thegamer.com/world-of-warcraft-warlords-draenor-best-worst-expansion/ · [11] forum.paradoxplaza.com/forum/threads/stellaris-dev-diary-145-archaeology.1170190/ · [12] store.steampowered.com/app/893850 · [13] gameboost.com/blog/clash-of-clans-shields-guide

## 2. The premises

1. **Dull during and between visits: supported during visits, for the normal player from day 8.** Measured (`runs.py`): from day 8 to day 28, 61% (balanced) and 62% (rushed) of a normal player's visits hold nothing, or nothing but a take-or-decline card. The longest unbroken runs are 11 visits (d11 08:00 to d13 18:00) and 15 (d13 12:30 to d16 22:30). For the busy player it is 43% and 45%. The model's strict saving rule makes these an upper bound (`Overhaul.md:2465`). Between visits the design does better than its genre: it says when the next news lands (D50).
2. **More interaction is what it lacks: not supported.** The count is there: D158's ceiling holds (Measured, `StageB-Checks.txt`). What is thin is what the premise sets aside.
   - *Stakes.* "a played colony is never sacked", and the week-2 raid costs "2 materials and a few hours" (`Overhaul.md:2464`, `:2369`).
   - *Variety.* The offer cards are 56% to 60% of all decisions from day 8, in all six runs (Measured, `runs.py`).
   - *Something to expect.* Finding 2.
   - Recalled: no game in the survey holds a player by the number of things to press. The slow ones hold by an outcome the player launched, by other people, or by a record that grows.
3. **Not yet interesting to look at: supported on one test of three.** The stills stand beside the references (Judged, from two pictures). The test "does the screen differ between visits" fails: Measured, `diff` of `p-idle-base-d5-1900.json.txt` and `p-idle-base-d7-1900.json.txt` shows the day, two store figures and which offer is on top.
4. **Incomplete in ways that matter now: not from this seat.** What is missing bites next (finding 5).
5. Not tested.

## 3. Findings

### 3.1 The survey

"Here" says how the mechanism stands against the five statements, by their numbers.

| Mechanism, and where | Buys | Costs | Kind | Alone? | Here |
|---|---|---|---|---|---|
| 1. Orders scheduled ahead: Subterfuge's time machine [1]; conditional moves in correspondence chess; Hattrick's match orders [7] | Play fits waking hours; planning is the play | The forecast is wrong under fog [1] | Pull | Yes | It is statement 2. Kept by D7 and D41 |
| 2. A forecast on screen: fleets with arrival times (Neptune's Pride, OGame); a skill queue with end dates (EVE [6]) | The wait has a middle; a quiet visit checks the plan | Must not claim the present | Pull | Yes | Decided as D40's dated expectations; no screen now (finding 2) |
| 3. A trip the player launches, outcome uncertain: OGame's expeditions [4]; Neko Atsume's yard [9] | A reason to return that the player made | Thoughtless launches become a chore: World of Warcraft's mission table [10] | Pull | Yes | Fits 1 and 2 if the range is shown. Missing (finding 1) |
| 4. Offers the world pushes, which lapse: trader visits, leaders for hire, daily deals | Fills quiet visits cheaply | Wallpaper; a clock on a late visit | Pressure, mild | Yes | It is D120. Trades against 4; D121 softens it |
| 5. Timers the player picks to fit an absence: the long upgrade before bed (Clash of Clans); fleet speed (OGame) | A plan due at an hour the player chose | With spoilage, an appointment: FarmVille [8] | Pull, without spoilage | Yes | D22 is this rule; the send sheet does not offer it (finding 4) |
| 6. A rhythm with known hours: Hattrick's week [7]; Animal Crossing's days | News with a known hour; habit without loss | Time zones, among humans | Pull | Yes | D60's daily summary and "next news" |
| 7. A find told in chapters: Stellaris's archaeology sites [11]; The Longing [12] | A known next step; a world with a past | Writing; anomalies become "just another thing to click through" [11] | Pull | Yes | Fits 1. Missing (finding 5) |
| 8. An album that grants nothing: Neko Atsume's cat book and mementos [9]; Animal Crossing's museum | A long aim without power | Collecting for its own sake | Pull | Yes | D25 and D48 decided a chronicle; unbuilt |
| 9. The world visibly moved: Animal Crossing's seasons; an idle game's "while you were away"; Frozen Synapse's replay | The return is a small show | Presentation work | Pull | Yes | Fits 3 if it replays what was heard. Missing (finding 3) |
| 10. Other people: diplomacy, alliances, clan wars (Neptune's Pride, Subterfuge, Travian) | The genre's strongest hold; fills every wait | Needs humans; "exhausting" [3]; first-timers drop out mid-game [2] | Pressure, social | No | D34: alone first (finding 6) |
| 11. Night by decree: truce (Travian [5]), doubled defence (Tribal Wars [5]), owner-set hours (EVE [6]), shields (Clash of Clans [13]) | Sleep | Attackers fight on the defender's clock | A guard, not a return | Matters only with humans | "Chosen windows" is set aside; D13 and D54 do it by one physical rule |
| 12. Loss for absence: wither (FarmVille [8]); full collectors; farming of the offline (OGame, Travian) | Return by fear | Felt as arbitrary and punishing [8]; players up at night [1] | Pressure | Yes | Ruled out |
| 13. Streaks, daily rewards, energy that caps | Habit | Attendance becomes the game | Pressure | Yes | Ruled out |
| 14. Paying or playing to skip a wait | Relief | The wait becomes a defect | Neither | Yes | Ruled out |
| 15. A ladder without end: levels and percentages (base builders; EVE's years of skills) | Years of something due | A treadmill | Pull | Yes | Ruled out |
| 16. A game that ends: a week (Subterfuge), a month (Neptune's Pride), a season (Travian) | An arc and a fresh start | The long expedition never happens | Neither | Yes | Set aside (D17); no new evidence |

**The design's own return mechanisms, classified.** Pull: "next news", the daily summary, anything in flight. Mild pressure: an offer's expiry (row 4). Pressure, bounded by D13, D41 and D50: a raid's decide-by. Pressure: output lost above a full store (D127).

### 3.2 Five common patterns the statements rule out

1. **Loss for absence** (row 12). Statement 4; D11 and D42 bound loss to what the player extended. One instance is live: D127 loses output above a full store. D45's standing policy is the decided cure and comes with B.
2. **Rewards for attendance** (row 13). Statement 4 and D121.
3. **Skipping the wait** (row 14). Statement 1; D23 set the sped-up start aside.
4. **Being online when it lands:** timed strikes, fleet-saving, alarms (rows 10 to 12). Statement 4 and "not a contest of attendance"; D13, D41 and D54.
5. **The ladder without end, and the ranking by size** (row 15). Statement 5, through D88 and D109; D25 set the ranking aside. This exclusion costs the most: the ladder is what holds a base builder's player for years, and finding 5 is the hole it leaves.

### 3.3 Findings, ranked

**F1. Quiet visits are filled by the survey's weakest pattern.** Kind: outdated (D24's text against D120 and D170), and unlisted as a risk. Bites: now. Questions 2 and 4.
- Measured (`count.py`): in week 2 of the normal balanced run, 28 of 38 decisions are offer cards, and 16 of 28 visits hold cards only.
- Documented: the model settles each card by a one-line rule (`Overhaul.md:2359`), and its gain is "kept small" (`:2358`). D24 said an opportunity "arrives as an operation already filled in" (`GameDesign.md:122`). Three kinds of four instead take effect in the millisecond they are taken, and the derelict's 5 materials reach Cradle's stores from Marrow, 0.6 AU away, at once (`ADR-033:96`, `:100` to `:104`). That is against D45, "nothing changes hands except by convoy" (`GameDesign.md:570`), and statement 1. Only the trader keeps both (D125). An offer is counted in "NEED YOU" with an amber "Expires", as a raid is (D170; `p-played-base-d5-1900`), though D24 calls it optional.
- Recalled: rows 3 and 4.
- Judged: a choice that one line settles has no live alternative. The stream passes D158 and fails the brief's lens. G1B's players saying they looked forward to the cards would change it.

**F2. The wait lost its middle when the Ruler's Desk went.** Kind: outdated. Bites: now. Question 4. This audits F-25 of the first review, which D40 and D120 answered "partly".
- Documented: "an expected report exists only for an operation the player sent, and no screen sends one since SA.9" (`ADR-038:133`). The log columns that asked whether a player opened the expected list with nothing to decide went with it. "Next news" is the last of the Operations panel's six groups (`UIDesignSystem.md:178` to `:183`).
- Measured: `grep -il 'next news'` over the text dumps finds 0 of 38 phone screens and 48 of 48 tablet and desktop screens.
- Recalled: row 2.
- Judged: D40's own Why, "a quiet visit has something to check", is the answer, and the game now played does not have it. It would change if the phone is not a device the game is meant for (D83).

**F3. Nothing shows that the world moved between two visits.** Kind: unlisted. Bites: now. Questions 3 and 4.
- Measured: the `diff` of premise 3. Searched `replay`, `time-lapse`, `while you were away`, `since your last visit` and `since the last visit` in the six design documents: the tutorial's replays and one dropped log column.
- Documented: the panel's memory of what was seen is lost on restart (`UIImprovementReview.md:90`).
- Recalled: row 9.
- Judged. A GPU capture in which the moons' motion (D195) reads at a glance would change it.

**F4. The player never chooses when news lands.** Kind: unlisted. Bites: now. Questions 2 and 4.
- Documented: "every journey is a choice between fast and expensive or slow and cheap" (D22, `GameDesign.md:561`). A ship "is sent … at its kind's thrust" (`ADR-032:71`). The night is covered "less often": five to ten nights a run fall short of 8 hours (`Overhaul.md:2383`).
- Measured: `p-base-send.json.txt` lists six sends with one landing time each.
- Recalled: row 5.
- Judged. It would change if Low-thrust drive (D108) is meant to open exactly this, early.

**F5. Once the home moons are full nothing long is awaited, and the genre's long holders are all excluded.** Kind: listed open. Bites: next. Questions 1 and 4.
- Measured: normal balanced, days 21 to 28: 31 of 32 visits show a home moon with a free queue slot and nothing it may build (`awk '/^d2[1-8] /'` on the listing, then `grep -c 'nothing may be built'`). Stores rise from 34/27 to 174/82. `grep -ci chronicle Design/Overhaul.md` gives 0.
- Documented: research ends (D109). Ages, honours and milestones are open (`GameDesign.md:817`). Exploring and expanding are "still to cover" (`:545`).
- Recalled: rows 8, 15 and 16, and 3.2 item 5.
- Judged. An age's length and its honours settled before B ends would change it.

**F6. The two nearest relatives hold their players with people, so their evidence does not carry.** Kind: unlisted. Bites: next. Question 4. The first review said the first half (Agent03, H6). What follows was not drawn: the games to learn returning from are the lone waiting games of rows 3 and 6 to 9. Recalled: [2], [3]. Documented: one human among empires run by the game is the ordinary case (D34). Judged; a second human playing would change it. Solution: name those games beside D79's two references. Documents only; one decision.

## 4. Solutions

S1 to S5 are also the five patterns most worth a test here: rows 3, 2, 9 and 5 of the survey, and rows 7 and 8 together. Each is pull.

### S1, for F1. An offer is a place a ship is sent to

**Options.** *Nothing:* keep D120 and read the take rate off G1B's logs. *Smallest:* offers leave "NEED YOU" for a group of their own, "2 offers", without amber (amends D170; one pull request, screens). *Recommended:* the smallest, and each offer is a mark on the map that is taken by sending a ship from the one send sheet (D166), as D24 worded it and as D125 already does for the trader. Some arise in the home group, hours away, and some at Marrow, days away. At most three stand; a new one replaces the oldest; none is stamped.

**How it plays.** Day 5, 08:00, with a survey ship docked at Cradle: a mark near Veil, "derelict, seen 07:12". The sheet opens filled: "Survey ship · lands about 15:30 · 0.4 propellant · 3 to 8 materials aboard". The player sends it. A second mark stands at Marrow, 2 d 5 h out. The one ship cannot do both, and that is the choice. At 18:00: "Boarded 15:30. 6 materials. Home about 23:00." (Times estimated, not the planner's.)

**Statements.** 1: served; today Marrow's goods cross 0.6 AU at once. 2: the venture is the player's, and its range is shown. 3: the mark carries when it was seen. 4: pull, with one trade named: a lapse without a clock remains when the oldest mark gives way, no larger than D120's. 5: one rule fewer, since taking is sending.

**Cost.** Three pull requests: rules and the save; the map mark and the sheet; the model. Two decisions: amend D120 and D170, and where offers arise. D158's count of empty visits will rise, and the proposal says so: with no cards at all, 75% of week 2's normal visits are empty (Measured, `count.py`).

**Test.** A scratch copy of `Model.py`. Figure: from day 8, at the day's last visit, something the player launched is due within 24 hours on 6 days of 7. In play: at G1B's debrief the player can name what they are waiting for, which is D40's own test.

### S2, for F2. The plan on a line

**Options.** *Nothing.* *Smallest:* the phone's folded Operations strip reads "3 need you · next news 22:45" (one pull request, screens). *Recommended:* that, and Upcoming becomes a dated line of the next seven days. Each thing in flight is a mark at the hour its word is due. A mark fills when the word arrives. A mark past its hour reads "overdue: no word since…", in D40's words.

**How it plays.** Day 13, 22:30: the settler leaves for Marrow, and the line gains "turnover Day 15 23:00" and "lands Day 17 23:30, word 23:35". Day 15, 08:00, nothing to decide: last night's research mark is filled, the trader docks at 12:40, turnover is tonight. Day 17, 23:50: the last mark is empty, and reads "overdue: no word since 23:35".

**Statements.** 1: distance drawn as time. 2: the plan is on screen. 3: a mark is an expectation, filled only by a dated report. 4: it says when the player is not needed. 5: no rule.

**Cost.** Two pull requests, screens only. One decision: what ends D40's provisional state.

**Test.** Restore the dropped log column (`ADR-038:133`). Figure: on visits with no decision, the line is opened in at least half.

### S3, for F3. The return, replayed

**Options.** *Nothing.* *Smallest:* "NEW" marks survive a restart, and the panel is headed "since 22:30: 3 reports" (one pull request, and a record of the last visit kept beside the save). *Recommended:* on opening the map after an hour or more away, at most eight seconds of time-lapse from the last visit to now, drawn only from what the seat heard: the moons on their orbits, the player's ships along their reported flights, and a pip where each report landed. Any touch skips it.

**How it plays.** Tuesday 07:10; the last visit was Monday 22:30. The map runs 8 h 40 in eight seconds. Veil moves on, the survey ship creeps towards Marrow, at 02:14 a pip at the array marks a contact first seen, and at 05:30 Mine 4's site lights. It stops at "07:10 · as heard". Two cards carry NEW.

**Statements.** 3: served, because it replays knowledge with its hours and never the truth. Principles 2 and 5 of `UIDesignSystem.md` hold as long as nothing is drawn that no report gave. 4: watching buys nothing. 1, 2 and 5: untouched.

**Cost.** Two or three pull requests: screens, and a client-side record of the last visit. One decision: where that record lives, since `UIImprovementReview.md:90` warns against view state in the save.

**Test.** D225's log of map use. Figure: the map is opened in at least half of the visits with no decision, and an outsider tells a day-3 opening from a day-20 one.

### S4, for F4. Land by

**Options.** *Nothing.* *Smallest:* each row of the send sheet gains a second, slower landing with its propellant. *Recommended:* one control, "Land by". The sheet opens at the kind's fastest landing, and the player moves it later, to an hour. The game sets the thrust (D22) and shows the propellant.

**How it plays.** Day 1, 19:36: "Survey Veil · fastest 23:06 · 0.2 propellant". The player will be asleep by 23:00 and moves it: "lands 07:00 · 0.1 propellant". The rail says next news 07:00. At 07:05 the survey is the first card.

**Statements.** 1: the same distance, later because slower. 2: intent. 4: the hour comes to the player, and presence still buys nothing. 5: no new rule. Trade: D108 makes low thrust an item of research, so either the control waits for it or that item is read again.

**Cost.** Two pull requests: the send order carries a thrust, which reaches the rules and the order's wire layout; and the sheet. One or two decisions.

**Test.** The run's logs. Figure: the landing is moved in one send of three, and in the model the nights short of 8 hours fall below five a run.

### S5, for F5. The chronicle first, and finds in chapters

**Options.** *Nothing,* until open question 12 is answered. *Smallest:* D48's chronicle as one page filled from the log: foundings, surveys and raids, each with its date (one pull request; the save, if the log is not kept). *Recommended:* that, and three survey sites of three chapters. A chapter is one errand, and returns a paragraph and the place of the next. A site grants nothing (D48) and never lapses.

**How it plays.** Day 16: the survey ship at Marrow reports "worked ice, older than any charter. 1 of 3. Next: Splint." Day 23: the chronicle reads "The Marrow workings: found Day 16, read Day 23".

**Statements.** 1: chapters are a flight apart. 2: the player chooses to dig. 3: every entry is dated and sourced. 4: pull only. 5: an addition, named as one: one rule and nine paragraphs.

**Cost.** One pull request for the page and two for the sites: rules, the save and the writing. Two decisions.

**Test.** Show the three texts at G1B's debrief. Figure: asked "what would you open the game for tomorrow?", half the players name something more than a day off.

## 5. What should not change

1. **The 24-hour siege and the guard behind the shield (D13, D54).** The games of row 11 buy sleep by decree: in EVE the owner sets the hour [6], and 7.2 already names the price, attackers who fight on the defender's clock. This design buys sleep with one rule that also makes relief possible.
2. **Attendance does not pay (D121), and "next news" (D50).** Subterfuge's makers aimed at the same thing [1]. The search's excerpt of [8] gives the reason: an enticed player returns happily and a coerced one does not. Keep both, whatever becomes of the offers.
3. **Research as unlocks that end (D88, D109).** A ladder without end would fill finding 5's hole with the treadmill statement 5 exists to refuse.
4. **The trader's ship that visibly comes (D125).** It is the model for S1.
5. **Honours that grant nothing (D48).** It is what lets row 8 fit.

## 6. Scores

On the 4 December scale. No 5: nothing here rests on play.

| Dimension | Score | Why |
|---|---|---|
| Completeness of the first four weeks | 3 | Designed and modelled; the quiet visits rest on one thin pattern |
| Completeness after day 28 | 2 | The long holder is listed open, and the genre's are excluded |
| The core loop | 3 | Set in motion, wait, read: sound, and its forecast half has no screen |
| The player's agency | 2 | 56% to 60% of decisions from day 8 answer a pushed card; one thrust |
| Long-term progression | 2 | Research ends; chronicle and milestones are unbuilt |
| Respect for the player's time | 4 | Stronger on paper than any game surveyed |
| The pull to return | 3 | "Next news" is real pull; the commonest return is a card with a clock |
| Visual interest | 3 | From stills only; nothing shows change between visits |

Onboarding and the documents' sustainability were not studied.

## 7. Questions that only the owner can answer

1. Is the lapse on an offer wanted, as a nudge to return, or only tolerated?
2. May a ship fly slower than its kind's thrust before Low-thrust drive is researched (D22 against D108)?
3. Is hand-written content, such as nine paragraphs for three sites, work the owner will take on, or must content come from rules alone?
4. May the client keep a record of the last visit beside the save?
5. Is the phone a device the game is played on in short visits, or is it the tablet only (D83)? F2's weight depends on it.
6. Would an opt-in message, "your news is in", ever be wanted? It is the one notification the fourth statement allows, and `MvpPlan.md:124` leaves notifications to a later stage.
