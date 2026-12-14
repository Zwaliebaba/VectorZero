# Seat 6: the player, on paper

Review of 14 December 2026. Nothing here is a decision. I am not a player: what a screen showed is **Measured**, what a document says is **Documented**, and what a person would feel is **Judged**.

## 1. What was read and run, and what was not

**Read.** The brief; `Overhaul.md` 2.5, 2.8 to 2.12, 2.16, 2.17; ADR-033, 035, 042, 070; `Tutorial.md` 1 to 3; `GameDesign.md` 1, 2 and 7; `Evidence/Pacing/` (README, both normal-balanced listings in full, the stage B checks); the text of every phone shot and of the tablet shots cited below; `GameApp/ChamberlainRail.cpp`, `EventRail.cpp`, `RaidRail.cpp`, and parts of `SiteSheet.cpp` and `BaseModel.h`.

**Run.** The preview driver on the real launch screen (`Driver system-run`, which is what `GameApp/Client.cpp:429` draws), phone and tablet, from day 1 19:01. Three runs, all under `/tmp/claude-0/s/316927279272/scratchpad/seat6/`:

- the first sitting and days 2 to 5, tap by tap (`tab.py`, `steps.py` hold the action lists);
- `follow.py 23`: a scripted player who does what the rail's hints name, answers threats, takes no offer, four visits a day (08:00, 12:30, 18:00, 22:30), to day 23 (`follow-23.txt`);
- `follow.py 20 15,16,17,18,19`: the same player, away from day 14 22:30 to day 20 08:00 (`follow-return.txt`);
- an idle run (`advance:` only) to day 20.

Counts over the model's listings were made by a script splitting each visit's items on ";".

**Pictures.** The leader's `p-system-outpost`, `t-base-cancel`, `series/p-idle-base-d1-1901`; mine, in the folder above: `n1.png`, `lab-after-settler.png`, `t-newcomer-d2-0800.png`, `t-return-d20-0800.png`.

**Not read or run.** `Interface.md`, `UIDesignSystem.md`, `MvpPlan.md` (grep hits only), the decision ledgers, `DocumentMeasures.md`, the 4 December review; `Overhaul.md` 2.13 to 2.15, 2.18, 2.19 and sections 3 and 4. The open inventories and `PriorReviewClosure.md` were searched for each finding's key words, not read. No desktop render, no GPU capture, nothing after day 23 on screen. The follower is a script: it shows what the screen offers a hint-led player, not what a person does.

**A caution about `series/`.** The leader's "idle base" and "played base" series use `base-run`, which shows "Nothing is due" at day 1 19:01 (`series/p-idle-base-d1-1901`) where the real launch shows the hint "Your first build: a Shipyard" (`p-system-outpost`). Measured by running both.

## 2. The premises

**1. Dull during and between visits: true at named visits, false in the first sitting.** Measured: the first sitting gives ten orders in 29 minutes, each with a clock time. After it the hint-led player meets 20 consecutive visits (day 3 22:30 to day 8 18:00) with no hint and nothing but offers, then 10 (day 11 18:00 to day 13 22:30), then 24 (day 16 08:00 to day 21 22:30). The model's expert player, normal-balanced, has 21 of 28 visits in week 2 empty or offers-only, and 32 of 56 in weeks 2 and 3.

**2. It lacks interaction, more than stakes, variety or something to expect: not supported as put.** At every dull visit there was something to tap: Measured, 267 offer cards over the follower's 81 visits, never fewer than two. What those visits lacked was a dated thing to expect and the outcome of what was ordered (findings 1 and 4). By the brief's measures (Measured from the sheets, classed by me): of 30 hinted actions to day 15, three sheets show a live alternative (the Lab's four branches at one price, the send sheet's destinations, the governor's temperament) and the hint names the choice at two of them; unprompted actions asked of the player: none; verbs by day: seven on day 1, two on days 2 and 3, one (take or leave an offer) on days 4 to 8, four on days 8 to 11, one on days 12 and 13, three on days 14 and 15, one on days 16 to 21, and a new one on day 22 (answer a governor). So interaction is thin, but the cheaper lack is expectation. Judged; a G0 debrief in which newcomers name what they waited for and still report boredom would overturn it.

**3. Not interesting enough to look at: tested only as "does the screen show that the world moved".** It does not. Measured: on the map at day 20 the player's ships have no label (searched the dump for "Survey" and "Settler"); a contact still reads "in sight · could already have reached Cradle" four days after the last raid ended. The look itself I did not judge.

**4. Incomplete in ways that matter now: true, for G0.** Four gaps sit on the path of a newcomer on hints alone (findings 1 to 4).

**5. The documents will not carry the rollout: one data point.** ADR-042 says next news is "the soonest of builds, flights and research"; the build's rail counts no flight (finding 1). A hint still says the Marrow survey is "next week's news" when it lands on day 4. Not otherwise tested.

**Return mechanisms, classed.** Pull: a build or research done at a stated hour (works); a ship's landing (not surfaced); the colony's requests, "No deadline" (works, from day 22). Pressure: offers with "Expires" stamps (mild, D121 keeps the expiry long, but each is counted as "NEED YOU"); a threat's "Decide by" (by design, D11 and D42, with the standing order beneath it); the siege and sack (unshown, finding 3).

## 3. The three players, then the findings

Rows are Measured with the runs named in section 1, tablet unless said. The last column is Judged.

### The newcomer, on the hints alone

| Visit | The screen shows | To do | Comes back for |
|---|---|---|---|
| Day 1 19:01 to 19:31 | One hint at a time: Shipyard, Array, survey ship, Lab, a trader's offer, Mine 2, research, a standing order, send the survey ship | 10 orders in 29 min | The survey's landing at Veil, 22:59; but NEXT NEWS names "Settler ship researched · Day 2 07:25" |
| Day 2 08:00 (`t-newcomer-d2-0800`) | "1 NEEDS YOU": a free survey find. Hint: send the survey ship on to Marrow | One send (lands Day 4 13:47), one free yes | A landing two days off |
| **Day 2 19:00** | "2 NEED YOU": two offers, one of which would do nothing (no research under way). No hint. NEXT NEWS: "Nothing is due". Build queue empty since day 1 19:46, Lab since 17:25 | Nothing the game names | **Nothing named. Stops here** |
| Day 3 19:00 | "5 NEED YOU": four offers, then "Unknown ships heading for Cradle … Decide by Day 4 18:49". On the phone the threat is card 5 of 8 | Answer; then the hint "Raise the Shield" (2 materials, 54 min) | The scout's arrival, Day 5 09:42, which the rail does not carry |
| Day 3 22:30 to day 8 18:00, 20 visits | Two to five offers; no hint. Day 4 19:00: "Survey ship · Docked at Marrow", no word of what it found. Day 5 12:30: "Raid on Cradle: over — Standing orders met it"; the Shield reads "not built" again, unexplained. Materials climb from 100 to 126 of 150 | Take or leave offers | Nothing |
| Day 8 22:30 | Three hints at once: Shield, Lab for the hardened shield, Lab for the charter | Stage B begins | |

**Stops: day 2, 19:00**, the second visit after the first sitting. Kept by: a rail that says "Survey ship lands at Marrow · Day 4 13:47", and one hint for the idle builders.

### Four visits a day, weeks 2 and 3

| Span | Visits | The screen shows | To do |
|---|---|---|---|
| Day 8 22:30 to day 11 12:30 | 11 | Hints for the Shield (twice), Lab 2 and 3, hardened shield, freighter, Command 2, Ice works 2 to 4, Habitat, the charter; one threat | 12 orders and one answer in 6 visits: the fullest days after the first sitting |
| **Day 11 18:00 to day 13 22:30** | 10 | One waiting hint, "The governor's charter is being researched" (done Day 14 08:00); two to four offers | Nothing. The model's expert has the same run: 11 visits, day 11 08:00 to day 13 18:00 |
| Day 14 08:00 to day 15 22:30 | 8 | Shipyard 2; the settler; "The settler waits for goods"; the send sheet | 4 orders in 3 visits. The send is a real choice: three governors; Marrow lands Day 19 23:49 for 17.1 propellant and 40 materials |
| Day 16 08:00 to day 21 22:30 | 24 | No hint; two to five offers; "Nothing is due" (read at day 16 18:00, day 20 08:00 and 12:30). Day 20 08:00: ships strip "Settler · Founding on Marrow"; no log line for the landing | Nothing |
| Day 22 08:00 | | Four offers, then "Marrow asks for a new project · No deadline · Seen 5 h 16 min ago" | Marrow's own screen: Mine 3, Ice works 2, Habitat 1, "Plan: Grow"; "Its governor would build Mine 4 next"; Send, Alter, Refuse; "Your answer reaches its governor 08:05" |

**Stops: about day 12, 18:00**, the fifth visit of the charter's three-day wait. One who persists stops in the 24-visit flight. Kept by: the same dated line ("Charter researched · Day 14 08:00" is on the rail; "Settler lands · Day 19 23:49" is not), and by the landing told as news. Day 22 is the best visit of the three weeks, and the player has to cross six empty days to reach it.

### Back on day 20 after five days away

| Visit | The screen shows | To do | Comes back for |
|---|---|---|---|
| Day 14 22:30, the last before leaving | Settler built, "waits for goods to found at Marrow"; materials 77.2, propellant 29.2 | | |
| Away (sampled at day 15 22:30, day 16 03:31 and 08:00, day 17 08:00) | Offers come and lapse; the hint turns to "Found a colony at Marrow"; no threat, no raid | | |
| Day 20 08:00 (`t-return-d20-0800`) | "2 NEED YOU": a derelict, a claim on Marrow. Hint: "Found a colony at Marrow … lands Day 24 09:39". The newest log line is Day 14 10:20, from before they left. Materials 120.4, propellant 45.3 | Send the settler | The landing, Day 24 09:39 |
| **Day 20 12:30**, 18:00, 22:30 | Two to four offers; no hint; "Nothing is due" | Nothing | **Nothing named. Stops here** |

The three stopping points are Judged; G0 logs showing newcomers back on day 3 with no dated thing on the rail would change them.

Statement 4 holds exactly for this player: nothing was lost. But nothing says so, and nothing moved: the return shows a fuller store and one hint. Kept by: one line on arrival ("Five days: nothing reached Cradle; stores rose by 43 materials and 16 propellant") and the landing's date on the rail.

### Findings, ranked

1. **"Next news" leaves out everything that flies.** *Outdated* (ADR-042 and D50 say flights count; `OpenInventory-1` row 6 lists D50's contract as provisional). Now. Bears on return and on dullness between visits. Measured: `EventRail.cpp:234-374` builds the card from builds, Lab research and raid items only; the rail read "Nothing is due — Queue a build or research" at day 2 19:00 (survey ship in flight), day 4 19:00 (raiders 14 h 42 min out, after the player's own answer), day 16 18:00 and day 20 08:00 (settler in flight, then founding).
2. **The hints are the newcomer's only plan, and they stop for a week.** *Unlisted* (inventories searched for "hint"). Now. Bears on interaction and onboarding. Measured: 10 hinted actions in 29 minutes, 3 in the next seven days, 13 in the three days from day 8 22:30. Documented: `Tutorial.md` 2 names the fault, "teaches answering, never wanting"; D262 packs the first sitting; nothing spreads what follows.
3. **A siege at home has no card and no clock after its first hour.** *Unlisted* (the inventories' siege rows concern lengths, not the screen). Now. Bears on completeness. Measured in the idle run: after "Cradle under siege … Standing orders hold out at 10:42" on day 5, no card from day 5 10:42 to the sack on day 12 09:42 (six visits sampled); the header stays "LIVE"; after the sack output is stopped to day 19 12:00 with no word why or until when. Documented: D163 says a raid is one story with a card until it ends; D11 that every loss is a risk shown; D172 tunes the siege from G0's logs of besieged players.
4. **Outcomes are not told.** *Unlisted.* Now. Bears on return and on the look of a moving world. Measured: no log line for the survey of Veil (the map card holds the facts; the fixture `t-base-cancel` shows the line intended) nor of Marrow; the raid's story reads "Standing orders met it" even when the player answered, names nothing that fought, and the lost Shield goes unremarked; the settler's landing gives no line, and the colony's first word comes 2 days 3 h later.
5. **Offers crowd the rail and are counted as needs.** *Unlisted*, a consequence of D170. Now and next. Bears on interaction. Measured: the header read "N NEED YOU" at all 81 follower visits; the first threat sits below four offers, the colony's first request likewise; in the model's week 2, 28 of 39 items are offers.
6. **Three hints open on the wrong first action.** *Unlisted.* Now. Onboarding. Measured: "Your first build: a Shipyard" opens with Depot preselected, and the primary button queues Depot 1 (`n1.png`; the test at `SystemScreenTests.cpp:895` asserts only the site); "Raise the Lab for the charter" opens the Research tab reading "Needs Lab 2."; "Found a colony at Marrow" opens a sheet whose first row is "Found on Veil". My own script fell into the third.
7. **Choices are offered with no difference stated.** Partly *listed* (`PriorReviewClosure` F-20). Now. Bears on interaction. Measured: the day-1 standing-order sheet describes no option; the threat sheet's three answers are equal with no warship, none raises the Shield, and no line says whether Cradle holds; three governors' temperaments carry no word on what each changes.
8. **Phone only.** *Unlisted.* Now. Measured: once the settler ship is queued the Lab sheet does not draw the Guard branch (`lab-after-settler.png`; `SiteSheet.cpp:455` breaks when a branch does not fit, and the sheet has no scroll) while the hint says to queue the guard ship; from 19:10 to 19:29 the first card is a waiting hint and the one to act on is behind "›". The preview's font is wider than the game's; the gap may be smaller on a device.
9. **Old light is taught on a four-minute contact.** *Outdated* against D50. Next. Measured: the hint says "hours ago: their light took that long" of a contact about 0.5 AU away; Array 1 shows nothing.
10. **To verify.** Measured: the threat card of day 15 appeared within a minute of sending the settler ("Seen 2 days 11 h ago") and not at all in the run that did not send it; its raid ended at Day 16 02:01, before its own "Decide by Day 16 07:08". Cause not traced; it may be staging.

## 4. Solutions

### For 1: name the next dated thing, whatever it is

- **Smallest:** the card takes the soonest of builds, research, the player's ships' landings, an inbound raid's arrival, a founding's first report.
- **More:** a "coming" list of up to three.
- **Do nothing:** G0's newcomer reads "Nothing is due" on the second evening.

**Recommended: the smallest.** Day 2 19:00: "Survey ship lands at Marrow · in 1 day 18 h · Day 4 13:47". Day 4 19:00: "Raiders reach Cradle · about Day 5 09:42 · from a sighting 1 day old". Day 16 08:00: "Settler lands at Marrow · Day 19 23:49". Statements: 1 served, distance shown as a date; 2 served, an order's result has an hour; 3 kept if the raid's line carries its age; 4 kept, a pull, nothing lost by coming late; 5 kept, no rule. Cost: one pull request (`EventRail.cpp` and its tests); no owner's decision, D50 already says it; reaches screens only. Test: rerun `follow.py 23`; visits reading "Nothing is due" while something of the player's is in flight, inbound or founding: 5 of 5 sampled now (day 2 19:00, day 4 19:00, day 16 18:00, day 20 08:00 and 12:30), 0 after. At G0: at least 4 newcomers in 5 name a dated thing when asked what they were waiting for.

### For 2: one hint for idle hands

- **Smallest:** when nothing is building or researching and stores stand above the reserve, one hint: "Your builders are idle", opening the build sheet with nothing preselected.
- **More:** open stage B's hints when stage A's are spent, not on day 8.
- **Do nothing.**

**Recommended: the smallest now; the second is the owner's (question 1).** Day 2 19:00: "Nothing is building and the Lab is idle. Choose what Cradle builds next." The player picks; the rail then says when it is done. Statements: 2 served, the first order the player wants and was not told; 4 kept, no penalty for ignoring it; 5 kept; 1 and 3 untouched. Cost: one pull request (`ChamberlainRail.cpp`); no decision for the first, one for the second, which reaches pacing (D115 to D119). Test: follower visits with an idle crew and no hint, days 2 to 8: 20 now, 0 after. At G0: fewer than 1 newcomer in 5 with a build queue empty for a whole day in days 2 to 7.

### For 3: the siege keeps its card

- **Smallest:** the card stays for the siege's length with the sack's hour, then a recovery card with the hour output returns; the header reads "BESIEGED".
- **More:** also on next news.
- **Do nothing:** D172's reading of G0 would measure an unlabelled screen.

**Recommended: the smallest.** Day 6 08:00, idle newcomer: "Cradle under siege · raiders take the stores on Day 12 09:42 · what breaks it", as the rules have it. Day 13: "Cradle recovering · output returns Day 19 12:00". Statements: 3 served; 4: the siege is pressure already, by rule; the card adds none and shows a loss already scheduled, which D11 asks for; 5 kept. Cost: one pull request (`RaidRail.cpp`, the header); none of the owner's; screens only. Test: idle run, visits between day 5 10:42 and day 12 09:42 with a siege card: 0 of 6 now, 6 of 6. At G0: every besieged newcomer can say when the sack falls.

### For 4: three lines of news

- **Smallest:** log lines from facts the game already holds: the survey ("Veil surveyed: 4 build sites, all free"), the raid ("Shield 1 met a scout and was lost; nothing was taken"), the landing ("Settler landed at Marrow; first report about Day 22").
- **More:** a result sheet for each.
- **Do nothing.**

**Recommended: the smallest.** Day 1 23:05, day 5 12:30 and day 20 08:00 each open on a line that answers an order given earlier. Statements: 2 and 3 served; 5 kept; 1 and 4 untouched. Cost: one or two pull requests; none of the owner's; screens, unless the raid's report does not carry what fought, in which case it reaches the report's layout and is the leader's to check. Test: outcomes of the player's orders with a line naming the result, to day 20: 0 of 6 now (two surveys, three raids, one landing), 6 of 6.

### For 5: offers are offers

- **Smallest:** offers get their own rail section below "REQUIRES ATTENTION" and leave the "NEED YOU" count.
- **More:** thin the stream when something of the player's own falls due.
- **Do nothing.**

**Recommended: the smallest.** Day 3 19:00: one card needs the player, the threat; on the phone it is card 1, not card 5. On a quiet day the header reads "ALL CLEAR" above four offers. Statements: 4 served, a subtraction of pressure; 5 kept; the rest untouched. It has a cost in honesty: with offers out of the count the model's week 2 has 7 visits in 28 with something of the player's own, and D158's ceiling is then not met. Cost: one pull request (`EventRail.cpp`); one owner's decision (question 2). Test: follower visits that end with only offers on the rail under a "NEED YOU" header: 73 of 81 now, 0 after.

## 5. What should not change

1. **The first sitting.** Ten orders, each with a clock time, in 29 minutes (Measured; D262). The fault is what follows it.
2. **The send sheet.** Every destination with its landing day and cost: "Survey Marrow · lands Day 4 01:13 · 2.1 propellant" beside "Tessaly Reach · Day 18". The best decision surface in the build.
3. **Nothing lost at home for absence.** Five days away cost nothing (Measured). D121 and statement 4 are what make a return possible; the return needs news, not stakes.
4. **The clock.** A four-day flight is right. Every fix above names a date; none shortens one.
5. **Offers' long expiry** (D121). Shortening them to fill visits would be pressure.
6. **The colony's request sheet.** "Why", "Drafted", when the answer arrives, three verbs, no deadline.

## 6. Scores

| | Score | Basis |
|---|---|---|
| Completeness of the first four weeks | 2 | Three weeks walked on screen; findings 1 to 4 |
| Completeness after day 28 | not studied | |
| The core loop | 3 | Order and dated wait are there; the result is not told |
| The player's agency | 2 | 3 sheets of 30 with a live alternative; nothing started unprompted |
| Onboarding | 2 | A strong half hour, then a week with no word, and three hints that open on the wrong action |
| Long-term progression | not studied | |
| Respect for the player's time | 4 | No loss for absence and nothing asks for a long visit; but most visits show no reason to have come |
| The pull to return | 2 | Only builds and research carry a date |
| Visual interest | not scored | Dumps and four pictures only |
| The documents' sustainability | not scored | One data point |

## 7. Questions only the owner can answer

1. A hint-led newcomer has done everything stage A's hints name by day 3 19:55. Should stage B's hints wait for day 8?
2. Does D170 mean an offer counts as something that needs the player, or only that it is drawn as a decision?
3. D50 wants the first session to have "seen light that is hours old". Array 1 shows nothing and the first contact is light-minutes away. Keep the clause, or move it to the first far contact?
4. Is "Found on Veil" (a day's flight, 0.1 propellant) a first founding the game means to offer above Marrow, under a hint that says Marrow?
5. Should the player know the hour of a home's sack?
6. Is a raid that appears as the settler leaves designed, or an accident of the run (finding 10)?
