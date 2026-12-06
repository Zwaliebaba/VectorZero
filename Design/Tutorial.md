# Vector:Zero — The tutorial

A design for the guided tutorial that replaces the drill of `Interface.md` 11 (`GameDesign.md` D66, D67, D68; MvpPlan S4.20). It is a design only. Nothing here is built. What the owner has decided is marked as decided; everything else waits on the open questions at the end (section 17). Like `Interface.md`, it says what the player sees and touches, word for word; `GameDesign.md` says what the game is, and `MvpPlan.md` the order it is built in.

**Where it comes from.** The owner played the drill on 6 December 2026 and was still lost: they did not know **what they were looking at** or **what they were supposed to do**. The owner answered seven questions the same day (the brief), and the conductor added four points to answer (section 3). The owner's answers are taken as fixed here:

- **It replaces the drill.** One guided path, ending where the real run begins.
- **A purpose-built small world, not Arden.** One home settlement, one outpost a few light-minutes away, one governor, one raider. It grows piece by piece, and nothing of Arden appears until the hand-over.
- **It teaches** the visit loop, old light and the two clocks, beliefs against truth, and standing orders.
- **An in-world adviser** speaks, and the fiction explains the rules.
- **One staged failure,** small, explained, and tried again.
- **About 15 minutes, in 4 or 5 chapters,** each ending at a resume point. The player can skip once the first chapter is done, and replay by chapter. The clock pauses while something is explained.

The owner then answered four questions ahead of this design (6 December 2026), recorded as D66 to D68. They are decided, and this design follows them:

- **The aim chapter: yes.** The player sends a scout towards an aim, finding the raider's base, and reads what comes back. They leave having taken the first step of the game, not only having reacted to one (D66).
- **It opens on the map.** First the scene: the ruler, the court ship, home, the outpost and the light between them. Then the Briefing, as the desk where reports about that scene arrive (D66).
- **The adviser is the ruler's chamberlain aboard the court ship.** A named aide who shares the ruler's delay, so never knows more than the ruler, and who stays on as the voice of later hints. The name and the voice are this design's to propose (D67, section 5).
- **The tutorial comes before G1's play half** (D68). D63 and its rerun go ahead in parallel.

D66 adds one rule this design keeps throughout: **the tutorial runs on the game's own rules, and only the raider's plan is scripted.**

**How it was made.** The drill was played through its nine steps on main at 32e0de2, by `Tools/ScreenPreview` and a scratch driver that runs the real `DrillFlow` over a real drill run, at the phone and desktop size classes. Previews of what a newcomer sees are in [`Mockups/Tutorial/drill/`](Mockups/Tutorial/drill/). They are software previews of the draw list, in Inter, not GPU captures. Figures of the tutorial's world are worked out in section 4, with how.

---

## Contents

1. Purpose, and what success means
2. Why the drill did not work
3. The four points of the brief, answered
4. The world and its figures
5. The adviser
6. The chapters
7. The staged failure
8. On each size class
9. Skip, replay and resume
10. The text
11. What happens to the drill's parts
12. Screen problems found
13. How it would be built
14. How we will know it works
15. Where it belongs in the plan
16. The mockups
17. Open questions for the owner

---

## 1. Purpose, and what success means

**Purpose.** A person who has never seen the game finishes the tutorial able to answer two questions in their own words, about their own real run:

1. **What am I looking at?** Where I am. What is mine. That every report is old, and how old. That what I see of other ships is what they show, not all there is.
2. **What am I supposed to do?** What I am working towards this week. What a visit is: read, decide what needs me, set what I can in advance, and go. That I can start things myself, and not only answer.

They have also done the first step of the run's first aim themselves, in their real run, before the clock starts.

**Success** is measured by the first-time test of section 14:

- Two of three new people pass each of its questions.
- The tutorial takes them under 20 minutes.
- None of them asks for help.

**What it is not.** It is not a manual and it is not a glossary walk. A term is named once, at the moment it first matters. It is not the player's own game sped up: D23 still forbids that, and the tutorial respects it as D58 has the drill respect it (section 4, "The clock", and section 17, question 8). It does not explain screens that explain themselves badly. Where an explanation would have to be long because the screen is unclear, the problem is listed in section 12 instead of being talked round.

---

## 2. Why the drill did not work

The drill was played step by step as a newcomer would see it: tapping what the coach mark asked, reading only what is on screen. The table says, for each step, where each of the owner's two gaps opens:

- **Looking:** what am I looking at.
- **Doing:** what am I supposed to do.

| Step | What a newcomer sees | Looking | Doing |
|---|---|---|---|
| Offer | "One raid on Home, played on the real screens." | **Opens.** Home is a name with no place, and the player does not yet know they have a home. | |
| 1 | "This is your Briefing… nothing has reached you yet." The headline "No news yet." The desktop's third pane shows three lit planets named Ashfall, Vesper Works and Vesper Cut, framed on Vesper. | **Widens.** The map is the only picture of the world, and nothing points at it. Nothing says which bodies are the player's, where the player is, or why the map shows Vesper while the drill is about Home. | **Opens.** The aims line, the one statement of purpose on screen, is cut off ("bring the Farpo…"), and the drill never points at it. |
| 2 | "You are aboard the court ship… from Home 17 min, from Vesper 2 min, from the Pale 4 h 59 min." | Three regions named as delays, none located on the map. The court ship is never shown. | |
| 3 | "Open the card." On the desktop the card is already open beside the list. | "Strength 5 to 7" with nothing to compare it to. "Standing orders raise the alert" before standing orders have been explained (step 8). | Asked to open what is open. |
| 4 | "Two clocks." On the phone the delay bar is on a later page: the coach explains a picture that is not on screen ([phone step 4](Mockups/Tutorial/drill/phone-step4.png)). | **Widens on the phone.** | |
| 5 | "Choose how Home meets them." On the phone the answers are not on screen either. On the desktop, "Meet them outside" is chosen and sent: "Sends 3 orders, one each for Tuve, Halla and Brask." | | The answer turns into another without warning. Brask and Tuve have no guard, so their orders become "Raise the alert". The player learns this only later, from Handled for you. |
| 6 | "Your order is on its way." The headline now reads "2 things need you. The first by Wed 04:37": Help for Tuve, Help for Brask ([desktop step 6](Mockups/Tutorial/drill/desktop-step6.png)). | | **Widens.** The player has just answered the raid and is asked twice more. The drill says Next. Nothing says whether these matter, or why they are separate. |
| 7 | "2 days 4 h later: Tuve is under siege… The headline leads with what needs you first: Help for Brask… You weren't asked." The Handled list holds "Your order: Raise the alert at Tuve", "Help for Tuve: over", and "Standing orders: Hold out at Tuve" ([desktop step 7](Mockups/Tutorial/drill/desktop-step7.png)). | The siege card says what rule applied ("Why: your standing order 'Hold out'…") and not what is happening: who is there, how strong, when it can fall, where help is. | **Widest.** Something needs the player (Help for Brask), and the drill says to read something else. The player's own orders are listed among things handled for them. |
| 8 | Standing orders, opened on "Fight limit", with "Draft choices across categories. Only Send issues orders." | | Asked to "change one" with no reason to prefer any. The change is a ritual, not a decision. |
| 9 | "The raid is over." The screen still shows the Regions list, where nothing says a raid happened or ended. | | |
| End | "Your run starts at Monday 07:00." | Arden is never introduced. | **Not closed.** Nothing says what the run is for. The player never started anything; the drill teaches only the reply half of the game. |

**The diagnosis, in three findings:**

1. **The scene was never set.** The drill opens on a list of sentences about places the player has not seen, and its world is the full Ruler's Desk: three regions, eight bodies, six forces and a moving seat, from step 1. "What am I looking at" opens at the offer and is never closed, because the map, the only picture of the world, is never pointed at. A small world that grows is the owner's answer, and it is right. **The tutorial opens on the map** (section 3, point 2).
2. **The drill follows the scenario instead of the lesson.** Its run raises seven situations from one raid. Each is honest, and the newcomer is asked to ignore most of them: "Help for Brask" at step 7 and the two helps at step 6. A newcomer cannot tell what needs them from what the drill wants them to look at. **The tutorial's world is scripted so that each moment raises exactly the one situation the lesson is about** (section 4).
3. **The drill teaches answering, never wanting.** Every step is something done to the player. The aims are on screen and never read, no operation is sent, and the end card hands over a run without saying what it is for. "What am I supposed to do" stays open because the tutorial never gives the player a goal and never lets them act on one. **The tutorial gives its world an aim, has the player send an operation towards it, and ends with the real run's aims read and its first step taken** (section 3, point 1).

Some of what the drill got wrong is the screens' fault, not the drill's. Those findings are in section 12 and are not answered with adviser text.

---

## 3. The four points of the brief, answered

### Point 1. "What am I supposed to do" is the bigger gap

**Agreed, and it is answered in two places.**

- **Chapter 4 gives the exercise world an aim:** find the raiders' base. The player reads it on an aims card, reads it in the tracks (both raids left towards the same rock), and sends their first operation, a scout. The operation's dated expectations fill What's coming, and its report finds the base. The verb the brief asks for, an operation, is learned on a goal the player can see through to its end inside 15 minutes.
- **Chapter 5 hands over** on the real run at Mon 07:00. The run's two aims are read from the aims card (`Interface.md` 10.4), and the player takes the first step towards the first aim in their real run, before its clock starts.

**Where this stress-test is itself wrong, or at least premature.** In the real run at Mon 07:00, **no operation the screens can send advances either aim safely:**

- **Scouting a place** cannot find the base: the base is not a body of Arden, and the composer targets bodies (MvpPlan 14).
- **Sending the Vesper Guard away** leaves Vesper Works without its guard, in a run whose raids come at Vesper.
- **Escorting the Farpoint consignment** is impossible: P-2 left Pale Harbor weeks before the run.
- **Founding Ashfall** cannot be paid until materials are shipped in (MvpPlan 12).

The three ways to find the base are:

1. a Shadow report on a raider seen leaving it;
2. the Home array pointed at Vesper for a day;
3. a tip from the trader.

The first can only be set as a standing order. The second is a plain order the screens cannot send: the composer sends operations only (screen problem P-1, section 12).

So the hand-over's first step is one of these two:

- **Recommended, once P-1 is built:** point the Home array at Vesper for a day. It is safe, it is a direct means to the first aim, and it costs nothing a newcomer can misjudge.
- **Today:** set Vesper's standing order for unknown ships to "Scout them", so that the next raider seen near Vesper is scouted, and its track shows where it came from.

Either way the operation itself is taught in chapter 4. Section 17, question 6 asks the owner to choose.

**What would be cut if 15 minutes is too short.** Nothing of point 1. If time is short, cut chapter 3's own standing-order change and keep only its morning report: the player then reads what standing orders did with the default rather than with an order they set. That costs about 50 seconds, and loses the "you set it, they did it" moment, which chapter 5 repeats on the real run.

### Point 2. "What am I looking at" is the scene before the screens

**Decided (D66): the tutorial opens on the map, then goes to the Briefing,** "the desk where reports about that scene arrive", and teaches from there.

**Why it is right.** The scene is a place before it is a list. The Briefing's every sentence names places ("Raiders are heading for Home"), and a newcomer cannot read a sentence about a place they have not seen. The map is the only screen that shows:

- where the player is;
- what is theirs;
- how far things are, and that the distance is the delay.

The world opens with two bodies, which the map can show at a glance.

**The risk, and how the design keeps it small.** The game opens on the Briefing at every visit: lists before the map (D49), and on a phone the map is a tab. A tutorial that keeps the player on the map would teach a habit the game does not support. So the tutorial uses the map only to set the scene:

- in chapter 1, for its first four steps;
- in chapter 2, for one step (what a contact is);
- in chapter 4, for one step (where the tracks lead);
- in chapter 5, for the new scene: Arden, the court ship and the three regions.

Every decision is made on the Briefing, as in the game. Chapter 1 ends by teaching that every visit starts on the Briefing.

**Every element on screen is named once, when it first matters.** Section 10's table lists each term and element with the step that names it. Nothing is named in a list.

### Point 3. A tutorial must not paper over a confusing screen

**Section 12 lists 14 screen problems**, ranked, each with:

- what it is and where;
- the adviser text it would otherwise cost;
- a proposed fix.

Five of them must be fixed before the tutorial is built, because a chapter depends on them. The tutorial's word budget (40 words a step, section 10) is the test: a step that needs more than 40 words is a screen problem.

### Point 4. The drill's failure, diagnosed

Section 2. The design follows from its three findings:

- a world that grows;
- one situation per lesson;
- an aim the player acts on.

---

## 4. The world and its figures

### The setting

**The exercise.** In the fiction, the tutorial is an exercise that the chamberlain runs with the ruler aboard the court ship, the day before the ruler takes the seat at Arden. It is played on a small holding of its own: a home world, an outpost and a rock, with one raider. The court ship is part of the scene, docked at the home world with the ruler aboard, as D66's scene asks. The holding is not in Arden and nothing in it carries into the run. The fiction leans only on things that already exist: the court ship (the ruler starts the run aboard it, MvpPlan 12) and a member of its household. There is no Admiralty and no new institution (`Interface.md` 18, item 4). Section 17, question 1 asks about the framing.

The home world is called Larch, not Home. "Home" is the name of a region of Arden, and a player who learned "Home" as the tutorial's world would misread every report from Arden's Home after the hand-over.

**It grows piece by piece:**

| Chapter | New on the map |
|---|---|
| 1 | Larch with the court ship docked at it, Skerry, and the light between them |
| 2 | One contact (three ships, one of them dark) |
| 3 | Night, and the same raider coming back |
| 4 | Gall, and the raiders' base on it |
| 5 | The exercise world is put away; Arden is shown |

### The places

| Place | What it is | Its people and forces |
|---|---|---|
| **Larch** | The home: a small world. The court ship is docked here with the ruler aboard, so it is the seat of command for chapters 1 to 4 | The court ship; the Larch Picket, a scout ship of strength 1 |
| **Skerry** | The outpost: a rock, with a governor and a sensor of Pale Harbor's class | Governor Ana Sato; the Skerry Guard, strength 4 |
| **Gall** | A rock beyond Skerry, unnamed and undrawn until chapter 4 | The raiders' base, with a guard of strength 2 to 4 |

**One governor:** Ana Sato, at Skerry. She is named in chapter 3, where standing orders are hers to apply. Larch is where the seat is and has no governor of its own in the exercise.

**One raider:** three ships of strength 1 each, two burning and one running dark, based at Gall. In chapter 3 one of them comes back alone.

### The figures

Light is worked out from the speed of light, 299,792.458 km/s. Flights use the formula of `GameDesign.md` 3.2, travel time = 2 × √(distance ÷ acceleration), with g = 9.80665 m/s². All figures were computed with a short script, reproduced in the implementation notes of section 13.

| Pair | Distance | One-way light | Flight at 1 g | at 0.3 g | at 0.1 g |
|---|---|---|---|---|---|
| Larch–Skerry | **2.0 light-minutes**: 35,975,095 km, about 36 million km, 0.240 AU | **2 min** | 1 day 9 h 39 min | 2 days 13 h 26 min | 4 days 10 h 24 min |
| Skerry–Gall | 1.5 light-minutes: 26,981,321 km, about 27 million km, 0.180 AU | 1 min 30 s | 1 day 5 h 8 min | 2 days 5 h 12 min | 3 days 20 h 9 min |
| Larch–Gall | 2.88 light-minutes: 51,828,242 km, about 52 million km, 0.346 AU | 2 min 53 s | 1 day 16 h 23 min | 3 days 1 h 44 min | 5 days 7 h 43 min |

Gall is placed 70° off the line from Larch to Skerry, beyond Skerry, so that the tracks of chapter 4 point past Skerry rather than at Larch.

**The scout of chapter 4** passes Gall without braking, so it accelerates the whole way: time = √(2 × distance ÷ acceleration). From Larch to Gall:

| Thrust | Passes Gall after | Passes Gall at, leaving Tue 07:00 | Heard at Larch |
|---|---|---|---|
| 1 g | 1 day 4 h 33 min | Wed 11:33 | 11:36 |
| 0.3 g | 2 days 4 h 8 min | Thu 11:08 | 11:11 |
| 0.1 g | 3 days 18 h 18 min | Fri 01:18 | 01:21 |

The engine's own scout profile (ADR-012) sets the figure the screen shows, and the text reads it.

**Why 2 light-minutes.** The owner asked for a delay that can be felt at the tutorial's pace.

- **The one-way delay is felt.** At 2 minutes, an order's one-way trip and its confirmation are played at real speed for 20 seconds once per chapter. Then the rest is skipped and labelled.
- **The round trip is still felt as time.** An order sent at 12:00 is confirmed at 12:04, which is 4 minutes. That is long enough to notice the wait and short enough to fit 15 minutes.
- **A longer delay costs too much time.** At 5 light-minutes the round trip is 10 minutes, too long to show at real speed even once.
- **A shorter delay is too small to matter.** At 1 light-minute the round trip is a figure on the delay bar, not something the player watches.

It is also Arden's own scale: Vesper is 2 light-minutes from the court ship at the start of the run (`Interface.md` 15). The delay the player feels in the exercise is exactly the delay they meet at Vesper on Monday.

**Sensors and warning.** Skerry's sensor is Pale Harbor's class (MvpPlan 12):

- burning hard: seen at 1 AU;
- burning low: seen at 0.1 AU;
- coasting: seen at 50,000 km.

The shortest warning of a dark approach is √(2R ÷ g) = **53 minutes**, as at Pale Harbor. Chapter 3's raider comes in dark, so the warning is 53 minutes, shorter than the 2 hours before arrival at which standing orders act (MvpPlan 3.11). Standing orders therefore act the moment it is seen. Even a ruler awake at the desk would hear 2 minutes later, too late to change what Skerry does.

### The clock

The exercise's clock reads like the run's: "Mon 09:01".

**It is paused** whenever the adviser is speaking.

**It runs at real speed in only one kind of moment:** the first 20 seconds of a signal crossing between Larch and Skerry. The player sees the clock's seconds and the signal's envelope moving on the map. After 20 seconds a quiet "Skip ahead" appears. Untouched, the signal finishes at real speed. Once per chapter is the most.

**Everything else is a jump**, labelled with how long the wait is in the real game: "+2 h 58 min. In the game you would be away until 12:00."

| Chapter | Starts | Ends | Covers | Its jumps |
|---|---|---|---|---|
| 1 | Mon 09:01:40 | Mon 09:02 | 20 s | none |
| 2 | Mon 12:00 | Mon 21:43 | 9 h 43 min | +2 h 58 min (between chapters), +1 min 40 s and +2 min (the order's legs), +9 h 39 min (to the outcome) |
| 3 | Mon 21:45 | Tue 07:00 | 9 h 15 min | +9 h 15 min (overnight) |
| 4 | Tue 07:00 | Wed 11:36 | 1 day 4 h 36 min, at 1 g | to the scout's report, +1 day 4 h 36 min |
| 5 | Mon 07:00 of the real run | — | none | none: the real run is paused until "Take the seat" |

The times in chapters 2 to 4 are what the script is to produce. They are targets, like the drill's stops (ADR-023). The scenario is tuned until the engine gives them, and the adviser's text is filled from the model when it is shown, never written as literals (section 13).

### The raid, as scripted

The raid-plan vocabulary of MvpPlan 14 can say all of this. The raider's moves are written so that whatever the player answers, the next chapter begins from the same state (section 9):

- **Mon 11:58 there.** The raider is seen burning hard about 3 million km out, its course ending at Skerry. Two ships burn, each of strength 1, and a third coasts dark behind them. The sensor shows "strength 1 to 3" (D52: within a point either way). It could arrive from 21:41 there. Standing orders act at 19:41 there, so the decision must be made by 19:39 here. The raider's accepted odds are evens: it refuses a guard that outnumbers it.
- **Arrival, about 21:20 there.** What happens depends on the answer (section 7). In every branch the raider ends the night back at Gall.
- **Tue 00:51 there.** One ship, strength 1, comes in dark and is seen braking 53 minutes out. It refuses the guard of 4 and turns away at 01:44.
- **Tue 07:00.** The two tracks point back towards Gall.
- **Chapter 4.** The base at Gall holds a docked force of strength 2 to 4 as the scout reads it. It does not move while the tutorial runs.

---

## 5. The adviser

**Decided (D67):** the adviser is the ruler's chamberlain aboard the court ship, a named aide who shares the ruler's delay, so never knows more than the ruler does, and who stays on as the voice of later hints. The name and the voice are proposed here.

**Ines Calder, your chamberlain.**

**Why a chamberlain fits.**
- **She shares your delay.** She is aboard the court ship beside you, so everything she knows arrived by the same light that reached you. She never says what she cannot know. When she explains a fight, she explains it from the report, as you would read it.
- **She is there at the hand-over.** Chapter 5 happens aboard the same ship, and she is the one standing beside you when the real clock starts.
- **She stays on.** D67 makes her the voice of the first-encounter hints of the real run (`Interface.md` 10.2) when those are next touched, with the same word budget and the same rule that a card never covers what it names. This design does not change the hints.

**What she is not.** She is not a commander. `GameDesign.md` 5.1 sets aside "commanders with character" as the base of doctrine, because a commander's judgement that fails feels like the game's fault. Calder never decides anything, never applies a standing order, and is never consulted by the rules. She explains, and the player decides.

**Names checked.** "Calder", "Larch", "Skerry", "Gall", "Sato" and "exercise" appear nowhere in `GameDesign.md`, `MvpPlan.md`, `Interface.md` or the glossary. "Kestrel", the first candidate, appears in the 4 December reviews and was dropped.

**Her voice:**

- **Short.** Two sentences and an instruction, at most 40 words (section 10).
- **Second person.** She says "you", never "let's". "We" only for where the ship is, which she shares (5.1).
- **Plain.** No word from the design's vocabulary until the screen has named it, and then the screen's word.
- **Numbers with their clock.** "12:05 at Skerry", "you hear at 12:07". Never a number the rules do not compute.
- **Calm and dry.** A household officer who has served aboard through raids before. No exclamation marks, no jokes about a loss, and never "simply", "just" or "easy".
- **Never more than you know.** She speaks of what has reached the ship. "The report says", "you heard at 21:22". She never names a ship you could not see until the report has told you of it.
- **She says why**, once. "Inside its walls the guard counts one more. Outside, it counts what it is."

Two example lines:

> **Old news.** It left Skerry at 09:00 and reached you at 09:02. Everything you see from Skerry is 2 minutes old. The tag on it says how old.

> **What you couldn't see.** Three ships came, not two. The third had its drive off, so it showed no light. Your guard went out against what it could see, and lost a point.

**How she appears.** A card with:

- a round monogram, "IC", in the accent colour (a mark, not a portrait);
- "Calder, your chamberlain" in bold, then the step's title in bold and the text;
- a "Next" button where the step moves on by Next (primary);
- "2 of 7" in muted text.

It is the coach card of `Interface.md` 12.4, with a speaker line, and it points at its subject the same way. It never covers its subject or a primary button. Where it sits on each size class is in section 8.

---

## 6. The chapters

Five chapters, about 15 minutes in all. Each ends at a resume point (section 9). Times are estimated for a first-time reader at about 180 words a minute who taps everything asked of them. They are checked by the test of section 14.

| # | Title | Teaches | Steps | Time |
|---|---|---|---|---|
| 1 | Where you are | The scene; you and yours; old light; the Briefing; the visit loop | 7 | 3 min |
| 2 | An order takes time | A contact; strength as a range; dark ships show nothing; two clocks; decide by; answering; the staged failure | 8 (+3 on failure) | 4 min 30 s |
| 3 | While you sleep | Standing orders; the default; Handled for you | 6 | 2 min 30 s |
| 4 | Something to aim at | Aims; tracks say where they go; operations; thrust's price; What's coming; silence is news | 8 | 3 min |
| 5 | Take the seat | The court ship; Arden's three regions; the run's aims; the first step | 6 | 2 min |

**How to read the step tables:**

- **On screen** is the subject: what the adviser points at, with the rest dimmed.
- **Calder** is the text, and its word count is in brackets. The budget is 40 words a step.
- **The player** is what they do.
- **Moves on when** is the check, a predicate on the tutorial run's view, the orders sent, and the screen events of ADR-023.
- **Otherwise** says what happens if the player does something else.
- **Clock** is paused, real time, or a jump.

**Two rules hold everywhere and are not repeated in each row:**

- On a step that moves on by Next, touches outside the subject are taken by the veil and do nothing.
- On a step the player acts on, the veil lifts once they touch the subject, as ADR-023 does for the drill. If they then go to another screen, the card shows a quiet "Back to {screen}" and the step waits.

### Chapter 1 — Where you are

Opens on the map (the Map tab on a phone), framed on Larch and Skerry. The band reads "**EXERCISE** · 1 of 5 · clock paused".

| # | On screen | Calder | The player | Moves on when | Otherwise | Clock |
|---|---|---|---|---|---|---|
| 1.1 | The seat mark at Larch, labelled "You · the court ship" | **This is you,** aboard the court ship, docked at Larch, your home. Every report you get arrives here, and every order you give leaves from here. (26) | Next | Next | — | Paused, Mon 09:01:40 |
| 1.2 | Skerry, and the line from Larch to it, labelled "36 million km · 2 min of light" | **Your outpost.** That rock is Skerry. Light takes 2 minutes to cross from it to you, and so does every report and every order. (24) | Next | Next | — | Paused |
| 1.3 | The envelope of Skerry's 09:00 report, crossing the line | **Watch it come in.** Skerry sent its morning report at 09:00. (11) | Watches | The report lands, at 09:02 | "Skip ahead" after 20 s | **Real time**, 20 s |
| 1.4 | The report's time chip "2 min old" on Skerry's label | **Old news.** It left Skerry at 09:00 and reached you at 09:02. Everything you see from Skerry is 2 minutes old. The tag says how old. (26) | Next | Next | — | Paused, 09:02 |
| 1.5 | Skerry's mark | **Tap Skerry** to see what it last told you. (9) | Taps Skerry | Skerry is chosen and its caption shows: "Skerry · your outpost · guard of 4 · 2 min old" | A tap on Larch shows Larch and the card waits | Paused |
| 1.6 | The Briefing tab, then the headline "All quiet. Next news at 12:00." | **Your desk.** Reports about all of this arrive here, on the Briefing. Its first line says what is happening and what you should do. Next news: 12:00. (27) | Taps Briefing, then Next | The Briefing is shown, then Next | Another tab: "Back to the Briefing" | Paused |
| 1.7 | "Done for now" | **That is a visit.** Read, decide what needs you, set what you can, and go. Then the game waits until the next news. Tap Done for now. (27) | Taps Done for now | The visit's end is shown | — | Paused |

**End of chapter.** A card: "**Chapter 1 done.** In the game you would be away until 12:00, 2 h 58 min." Below it, [ Go on ] (primary) and "Leave the exercise" (quiet). From here "Leave the exercise" is a skip (section 9). **Resume point A.**

### Chapter 2 — An order takes time

The band reads "**EXERCISE** · 2 of 5". Before the first step: "**+2 h 58 min.** In the game you would have been away until 12:00." The clock is seen to jump (section 8).

| # | On screen | Calder | The player | Moves on when | Otherwise | Clock |
|---|---|---|---|---|---|---|
| 2.1 | The headline "Unknown ships heading for Skerry. Decide by 19:39." | **News came while you were away.** Ships nobody knows are heading for Skerry. You have until 19:39 to decide what Skerry does. (22) | Next | Next | — | Paused, Mon 12:00 |
| 2.2 | The contact's mark on the map (the Map tab on a phone), "in sight · strength 1 to 3 · 2 min old" | **What you see.** This is where they were 2 minutes ago. A drive's glare shows a ship's size, give or take one. A ship with its drive off shows nothing. (30) | Next | Next | — | Paused |
| 2.3 | The card on the Briefing | **Open the card.** (3) | Opens it | The card is open | Another card: "Back to the card" | Paused |
| 2.4 | The delay bar | **Two clocks.** Top: Skerry's clock, where it happens. Bottom: yours, when you hear. Sent now, an order lands at 12:02 and you know the result at 12:04. (27) | Next | Next | — | Paused |
| 2.5 | The answers, and "Send" beneath them | **Choose.** Each answer says what it does and what it risks. Choose one and send it. (16) | Chooses any answer and taps Send | An `Answer` order to Skerry is submitted with a premise | "Compare outcomes" opens as in the game; the card waits | Paused |
| 2.6 | The order's envelope crossing the map | **It's on its way.** Your order lands at Skerry at 12:02. Word that it arrived gets back to you at 12:04. (21) | Watches | The acknowledgement is heard, at 12:04 | "Skip ahead" after 20 s | **Real time** 20 s, then +1 min 40 s and +2 min |
| 2.7 | The In motion card, "Raise the alert at Skerry · confirmed 12:04" (or the chosen answer) | **Confirmed.** Skerry has your order. In the game you would go now: nothing more can happen before evening. (18) | Next | Next | — | Paused |
| 2.8 | The outcome card in Handled for you | (by branch, below) | Opens it | The card is open | — | **+9 h 39 min** to Mon 21:43, the outcome heard |

**Step 2.8, by the answer chosen.** Every figure is the model's at 21:43.

- **Raise the alert.** "**They turned away.** Inside its walls the guard counts one more, and they would not fight it. Skerry made a quarter less for ten hours." (25) Then a quiet link: "What if the guard had gone out? ›" It opens one card: "**It would have met three ships, not two.** The third showed no light. Out of its walls, the guard would have lost at least a point." (26)
- **Scout them.** "**Your scout saw three ships, not two.** One had its drive off. With one ship away, the guard stayed in, and they turned away." (24)
- **Meet them outside.** The staged failure (section 7).

**End of chapter.** "**Chapter 2 done.** Next: the night." **Resume point B.**

### Chapter 3 — While you sleep

The band reads "**EXERCISE** · 3 of 5". The clock is Mon 21:45.

| # | On screen | Calder | The player | Moves on when | Otherwise | Clock |
|---|---|---|---|---|---|---|
| 3.1 | The headline "All quiet. Next news at 07:00." | **It's late.** In the game you would go to bed. If they come back fast tonight, no order from you can reach Skerry in time. (25) | Next | Next | — | Paused, Mon 21:45 |
| 3.2 | Skerry on Regions, and its "Standing orders" button | **Standing orders** are what Skerry does when you can't reach it in time. Governor Ana Sato applies them. Open Skerry's. (20) | Opens them | The Standing orders page of Skerry is shown | "Back to Regions" | Paused |
| 3.3 | The "Unknown ships" section | **Your choice.** ⛨ marks the default: the safest answer the rules know. Choose what Skerry does about unknown ships, and send it, or keep the default. (26) | Chooses and taps "Send 1 change to Skerry", or "Keep as it is" | A `SetStandingAnswer` to Skerry is submitted, or "Keep as it is" is tapped | — | Paused |
| 3.4 | "Done for now" | **Now go.** A change you send lands at 21:47 and is confirmed at 21:49. Tap Done for now. (18) | Taps Done for now | The visit's end is shown | — | **+9 h 15 min**, overnight, to Tue 07:00 |
| 3.5 | The Handled for you card "Unknown ships at Skerry: turned away" | **While you slept.** One ship came in dark and was seen braking 53 minutes out. No order could reach Skerry in time, so it did what you set. (28) | Opens it | The card is open | — | Paused, Tue 07:00 |
| 3.6 | The card's story: "Seen braking 00:51 there. Your standing order: raise the alert, at 00:51. It turned away at 01:44." | **That is the game.** You set it, they do it, and you read it later, here, under Handled for you. (20) | Next | Next | — | Paused |

The story in 3.6 is the report as screen problem P-2 asks it to be written (section 12). Until P-2 is fixed, step 3.6 cannot be written within its budget.

**End of chapter.** "**Chapter 3 done.** Next: something to aim at." **Resume point C.**

### Chapter 4 — Something to aim at

The band reads "**EXERCISE** · 4 of 5". Gall appears on the map.

| # | On screen | Calder | The player | Moves on when | Otherwise | Clock |
|---|---|---|---|---|---|---|
| 4.1 | The map: both raiders' tracks, leaving towards Gall | **Where they go.** Both times they left the same way, towards Gall, a rock 27 million km beyond Skerry. Where a track goes tells you where it lives. (28) | Next | Next | — | Paused, Tue 07:00 |
| 4.2 | The aims card on the Briefing, opened: "**Your aim:** find the raiders' base." | **What you're working towards.** Raids are things that happen to you. Aims are what you go after. The real game gives you aims too. (24) | Next | Next | — | Paused |
| 4.3 | "Plan an operation" | **Go and look.** An operation is one order a ship carries out without hearing from you again. Plan one. (19) | Taps it | The composer is open | — | Paused |
| 4.4 | The composer's aim, force and target | **Scout Gall.** Choose Scout, the Larch Picket, and Gall. (9) | Chooses the three | All three are chosen | Another target or force: the card says what it would do, and waits | Paused |
| 4.5 | The three thrusts, each with "arrives · propellant · seen from" | **Fast or cheap.** Faster costs more propellant and is seen from further away. Choose one. (15) | Chooses one | A thrust is chosen | — | Paused |
| 4.6 | "Send operation", with "Leaves 07:00 · passes Gall Wed 11:33 there · you hear from 11:36" | **The game works out** when each report is due. Send it. (11) | Taps Send | An `Operation` order is submitted | — | Paused |
| 4.7 | What's coming, with the scout's expected reports | **What's coming** lists what you expect to hear, and when. A report that doesn't come on time turns Overdue. Silence is news too. (23) | Next | Next | — | Jump to the report heard, labelled ("+1 day 4 h 36 min. In the game you would check in a few times meanwhile.") |
| 4.8 | The report: "A raiders' base at Gall · strength 2 to 4" | **Found.** In the real game, finding the raiders' base is half of your first aim. Striking it is the other half. (21) | Next | Next | — | Paused |

Which thrust is chosen changes the jump in 4.7 and the time in 4.6, and nothing else. All three thrusts reach Gall inside the chapter.

**End of chapter.** "**End of the exercise.** Now the real thing." **Resume point D.**

### Chapter 5 — Take the seat

On the **real run**, at its start, Mon 07:00. The run is paused as ADR-023 pauses it for the drill: no time passes in it while Calder speaks. The band reads "**YOUR RUN** · clock not started", in the accent colour, with no stripes, because this is real. Section 17, question 8 asks whether pausing the real run before its first visit is a speed-up; this design reads it as not one.

| # | On screen | Calder | The player | Moves on when | Otherwise | Clock |
|---|---|---|---|---|---|---|
| 5.1 | The map of Arden, framed on Home and Vesper; "You · the court ship" | **This is real.** We are aboard the court ship, a day from Vesper Works. Every delay is measured from here, for both of us. (24) | Next | Next | — | Paused, real run Mon 07:00 |
| 5.2 | The three regions, each labelled with its light: "Home · 17 min", "Vesper · 2 min", "The Pale · 4 h 59 min" | **Three regions.** Home is 17 minutes of light away, Vesper 2, the Pale nearly 5 hours. Each has a governor acting on your standing orders. (25) | Next | Next | — | Paused |
| 5.3 | The aims card, opened (`Interface.md` 10.4) | **Your two aims this week:** find and strike the raiders' base near Vesper, and bring the Farpoint consignment home on Saturday. (21) | Next | Next | — | Paused |
| 5.4 | The first step: Vesper's standing orders, "Unknown ships", "Scout them" (or, with P-1 built, "Point the Home array at Vesper") | **First step.** When raiders are seen near Vesper, a ship that scouts them shows where they came from. Make that Vesper's standing order. (23) | Chooses it and sends | A `SetStandingAnswer` (or `PointArray`) to Vesper is submitted | "Not now" (quiet) moves on and says the step can be taken later | Paused |
| 5.5 | The In motion card, "Arrives at Vesper 07:02 · confirmed 07:04" | **Sent.** It lands at Vesper in 2 minutes, as Skerry's did. (11) | Next | Next | — | Paused |
| 5.6 | "Take the seat" in place of "Done for now" | **The clock starts when you go.** The Briefing will say when the next news is due. That is when to come back. (22) | Taps Take the seat | The real run's clock is anchored at Mon 07:00, now | — | **The real clock starts** |

Figures in chapter 5 are the run's, read when shown: the court ship's light to each governor (`SeatLink`), as the top bar's popover has them.

---

## 7. The staged failure

**Where.** Chapter 2, step 2.8, when the player chose "Meet them outside".

**Why this one.** It is the one cheap failure the catalogue's rules can stage that teaches the owner's third must-teach, beliefs against truth, through the second, the age and source of every fact. It is a wrong answer, not a late one.

**Why not a late one.** A staged lateness would need a decide-by that falls while the player reads, so the clock would have to run while they read. The game's promise is that it waits for you, and a tutorial that punishes reading would teach the opposite. Lateness is taught in chapter 3 without a failure: the night raid could not have been answered in person by anyone.

**The arithmetic, by the rules of MvpPlan 13:**

- **What Skerry counts.** Skerry's commander counts a burning contact within a point either way, and a dark one not at all, until it brakes. The two burning ships read "strength 1 to 3", counted as 2. The dark third ship is not counted.
- **Why the guard goes out.** "Meet them outside" applies only where the guard, without its dug-in point, outnumbers the contact as counted: 4 against 2, so it goes out.
- **What it meets.** In the approach it meets all three ships, strength 3, because everything one side has at a place fights as one force.
- **The fight.** 4 against 3 is not double. Each side loses half the other's strength, rounded down and at least 1: the guard loses 1, the raiders lose 2.
- **Who holds the field.** The guard has 3 left, the raiders 1, so the guard holds the field and the raiders fall back to their base.
- **The die.** The die is the rules' own: D66 scripts only the raider's plan, so the tutorial does not fix it. On 2 to 5 nothing changes. On a 1 the stronger side, the guard, loses one more: it has 2 left against the raiders' 1, and still holds the field. On a 6 the weaker side loses one more: the raiders lose all 3. On every die the guard holds the field and the raiders do not reach Skerry.

**The cost:** one point of strength, 20 materials (D57), or two points, 40, on a die of 1, one time in six. It is small, and it is lost for good. Calder's text says how many points, from the report. Raising the alert, for comparison, costs a quarter of Skerry's output for about ten hours: under 1 material at the exercise's rates.

**What the player sees, three steps:**

| # | On screen | Calder | The player | Moves on when |
|---|---|---|---|---|
| F1 | The outcome card: "**The Skerry Guard met three ships.** It lost a point and holds the field. The raiders fell back." | **What you couldn't see.** Three ships came, not two. The third had its drive off, so it showed no light. Your guard went out against what it could see, and lost {a point}. (33) | Next | Next |
| F2 | The map, replaying the approach: the two marks, then the third appearing where it braked, then the fight | **Why.** Inside its walls the guard counts one more, and they would not have fought it. Outside, it counts what it is, and it fought blind. (26) | Next | Next |
| F3 | Two buttons: [ Try again ] (primary) and "Go on" (quiet) | **Try again?** Back to 12:00. Think about what you can't see. (11) | Taps one | — |

**Try again** returns to the start of step 2.3 at Mon 12:00, with the card closed and nothing sent. A test holds that the run is the same as at the first attempt. Every answer is open again. If the player chooses "Meet them outside" a second time, the same thing happens, and F3 offers only "Go on".

**Go on** keeps the loss. The Skerry Guard is 3 from then on, or 2 after a die of 1. Chapters 3 and 4 hold with either: chapter 3's lone raider of 1 still refuses it.

**Why it is fair.** Every part of it was on screen before the choice:

- step 2.2 said that a ship with its drive off shows nothing;
- the card's band said "strength 1 to 3";
- the answer's Risk line said "The guard fights without its walls".

The failure was a risk the player was shown (D11). Calder's explanation names those three things and adds no rule.

**Why it may not happen at all.** Most players will choose "Raise the alert", the standing order, or "Scout them". They meet the lesson as the "What if…" card of step 2.8, one tap away. A player who never fails has still been shown, in one card, what not seeing costs. Section 17, question 5 asks the owner whether the failure should be made certain instead, by having Calder steer the player to "Meet them outside" ("Try sending the guard out"). This design recommends against it: a failure the adviser causes is the adviser's fault, not the player's lesson.

---

## 8. On each size class

**Where the adviser's card sits.** The card is drawn on the overlay layer (ADR-022). Its rectangle is placed by the rule ADR-024 gives hints, applied in order, and it never covers its subject or a primary button:

1. The first side of the subject (below, above, right, left) with room, clear of the subject and of every primary button drawn in the frame.
2. On two or three panes, failing that: the middle of the pane that does not hold the subject, level with the subject, with the pointer reaching across the gutter.
3. On a phone, failing that: a sheet docked above the tab bar, at most 40% of the screen's height. The subject is then paged or scrolled into the part of the screen above the sheet, rather than the card moving over it.

If the subject is taller than what is left above the sheet, the step is a screen problem (P-3, section 12), not a reason to cover it.

| | Phone (one column) | Tablet (two panes) | Desktop (three panes) |
|---|---|---|---|
| **Usual place of the card** | The sheet above the tab bar | The pane beside the subject | Beside the subject; the Briefing pane when the subject is on the map, and the map pane when it is on the Briefing |
| **The map, when it is the subject** | The Map tab, chosen by the tutorial; the card is the sheet | The map pane as ADR-017 has it, entered by the tutorial and left with "Back" at the step's end | Always beside, framed by the tutorial |
| **The band** | One line: "EXERCISE · 2/5 · paused" and a "Leave" icon at its right; both fit 70 mm (P-12) | As the desktop | "EXERCISE · chapter 2 of 5 · clock paused", "Leave the exercise" at its right |
| **Next** | The card's primary button, at the 9 mm target | As the phone | As the phone, and Enter |
| **The subject's action** | A tap on the subject itself | As the phone | Click, or the key the game already has (1 to 3 for tabs, Esc to go back) |

**Touch, mouse and keys.**

- Everything the tutorial asks for is a tap or a click on the real screen.
- Enter is Next, and Esc asks "Leave the exercise?".
- Number keys work as in the game. Using one to leave the subject's screen brings the card's "Back to …" link.
- Nothing is a drag, a long press or a gesture.
- Pinch and the wheel stay free on the map: zooming does not move the step on, and the subject is re-framed when the step changes.

**How a jump is shown.** At every jump:

- the band's middle shows the jump, "+2 h 58 min", for about two seconds;
- the top bar's clock runs up through the jump at a visible rate, over about 1.5 seconds;
- the map advances with it: signals move, tracks move;
- Calder's next card begins with the jump in words: "In the game you would have been away until 12:00."

Nothing is skipped silently.

**How real time is shown.** In the 20-second stretches of section 4:

- the band reads "clock running";
- the top bar shows seconds, which it shows nowhere else;
- the envelope moves at its true speed;
- after 20 seconds a quiet "Skip ahead" appears under the card.

---

## 9. Skip, replay and resume

**First launch.** A launch with no saved run begins chapter 1 at once, with no offer card. The owner asked that skipping start after the first chapter, so chapter 1 cannot be skipped at the first launch. It is three minutes long. "Leave the exercise" is on the band throughout, as the drill's "Leave the drill" was (ADR-023): closing the game always works, and leaving chapter 1 counts as leaving, not as skipping. The next launch begins chapter 1 again.

**Skip.** From the end of chapter 1 on, "Leave the exercise" ends the tutorial. Chapter 5 is offered at once as "Take the seat", a short version without its first step, so that the real run is never started without the scene being set. The tutorial is then marked skipped.

**Resume.** Each chapter ends at a resume point, A to D, and chapter 5 is the last. Leaving mid-chapter, or closing the game, keeps the last resume point passed. The next launch offers "**Carry on with the exercise** (chapter 3 of 5)" and "Skip it". A chapter always starts from the canonical state of its resume point, not from the player's own choices in earlier chapters:

- in chapter 3 the Skerry Guard is 4, whatever happened in chapter 2;
- chapter 2's choice is not carried.

That is what makes replay by chapter possible, and the loss of section 7 is the chapter's own.

**Replay.** "⋯ › Exercise" opens a list of the five chapters, each with its title and time:

- chapters 1 to 4 can be replayed from their start at any time. They pause the real run as the drill does (ADR-023);
- chapter 5 replayed on a run already under way reads the run as it is: where the seat is, the regions, the aims. It sends nothing and has no step 5.4.

**What is kept, and where.** `TutorialProgress.txt` in the run folder, beside `Hints.txt` and in place of `Drill.txt`, holds:

- the state: unseen, in progress, skipped or done;
- the last resume point passed;
- whether the staged failure was met.

It holds nothing in `Run.sav` or the logs. A run folder with a `Drill.txt` and no `TutorialProgress.txt` is offered the tutorial if `Drill.txt` says the drill was never played to its end, and not offered it otherwise. The menu always has it.

---

## 10. The text

**Reading level.** Plain English at about the level of a good newspaper's front page (CEFR B1; roughly US grade 7). Sentences of 20 words or fewer, one idea each. No passive where the actor matters ("Skerry raised the alert", not "the alert was raised"). No abbreviation the screen does not draw. Numbers as the game writes them (`Interface.md` 2.2).

**Word budgets.** At most 40 words a step: a title of up to 6 words and a body of up to 34. The longest step is F1 (section 7), at 33. The chapter-end cards are 20 words or fewer.

A test holds every step's text, filled from the model, to its budget at all three size classes (section 13). A step that cannot keep to it is a screen problem, not a longer card.

**Nothing before it is named.** Each term or screen element is named once, by the adviser or by the screen beside the adviser, at the step where it first matters. It is not used in adviser text before then.

| Term or element | Named at | How |
|---|---|---|
| You, where you are, the seat mark | 1.1 | "This is you" |
| Your places (home, outpost) | 1.1, 1.2 | Larch, Skerry |
| Light takes time; minutes of light | 1.2 | the line's label |
| Old news; the time chip | 1.4 | "The tag says how old" |
| The Briefing; the headline | 1.6 | "Every visit starts here" |
| The next news | 1.6 | "due at 12:00" |
| A visit; Done for now | 1.7 | "That is a visit" |
| A contact; unknown ships | 2.1 | the headline's words |
| Decide by | 2.1 | "until 19:39 to decide" |
| Strength as a range; in sight; dark ships | 2.2 | "give or take one", "shows nothing" |
| The card | 2.3 | "Open the card" |
| The delay bar; there and here; lands; result | 2.4 | "Two clocks" |
| Answers; Does and Risk | 2.5 | "what it does and what it risks" |
| In motion; confirmed | 2.6, 2.7 | the card's words |
| Handled for you | 2.8 | the card's group |
| The guard's walls; out of the walls | 2.8 or F2 | "Inside its walls the guard counts one more" |
| Standing orders; governor | 3.2 | "what Skerry does when you can't reach it" |
| The default ⛨ | 3.3 | "the safest answer the rules know" |
| An aim; the aims card | 4.2 | "what you're working towards" |
| An operation | 4.3 | "one order a ship carries out" |
| Thrust, propellant, seen from | 4.5 | "Fast or cheap" |
| What's coming; Overdue | 4.7 | "Silence is news too" |
| The court ship | 1.1 | "aboard the court ship" |
| Regions; Home, Vesper, the Pale | 5.1, 5.2 | on Arden's map |

**Not taught, deliberately:**

- **The fight limit.** Named by the Standing orders page and the glossary, and met in the run's first "Now:" line, where the hint of `Interface.md` 10.2 explains it.
- **Convoys.** Named in chapter 5's aims and not taught. The first convoy situation in the run is explained by its card. Teaching a convoy would add a chapter.
- **Sieges, relief and paying raiders off.** The run's first siege brings its own report, which screen problem P-2 asks to read as a story.
- **Compare outcomes.** It is there on every card and works as in the game, but no step points at it.
- **The map's controls.** Local, System, Fit activity, Transit, the Signals and Ships boxes, zoom and 2D. Screen problem P-6.

---

## 11. What happens to the drill's parts

| Part | Fate | What changes |
|---|---|---|
| **`DrillSession`** (GameApp) | **Changed** into `TutorialSession` | A chapter instead of nine fixed steps. A clock that can run at real speed for a stretch as well as jump. The adviser card's texts filled from the model. On step 2.8, a branch by the answer sent. A session over the real run for chapter 5, with its own pause. |
| **`DrillFlow`** (GameApp) | **Changed** into `TutorialFlow` | Kept: the offer state, the pause of the real run's clock (`DrillPause`), "Leave", and the rule that the real run is neither caught up, saved nor visited while the exercise runs. New: chapter 1 at the first launch with no offer card; skip from chapter 1's end; resume points; replay by chapter; chapter 5 on the real run. |
| **`CommonLogic::Drill`** (`DRILL_STEPS`, `DrillAct`, `DrillWait`, `DrillEvents`) | **Changed** into `CommonLogic::Tutorial` | The model of chapters and steps as data, with its checks as predicates on the view, the orders sent and the screen events, as ADR-023 has them. New: the step's clock mode, its word budget, a branch on step 2.8, and a resume point per chapter. |
| **`HostedRun::Raids::Drill`** (GameLogic) | **Retired** | The exercise world replaces the drill's run. The one-raid run (`Raids::OneRaid`) stays, for the tests and for `Interface.md` 17's first-time test. |
| **A second `HostedRun`, begun through `RunHost::beginDrill`** | **Kept**, as `beginTutorial(chapter)` | It begins the exercise world at a chapter's resume point instead of the drill's run. Its host is cut down as `DrillHostOf` cuts it, so nothing reaches the run folder. |
| **Coach marks** (`Ui::CoachMark`, `Interface.md` 12.4) | **Kept**, with two additions | A speaker line for the adviser's card. The phone's docked sheet placement (section 8). The rule that a card never covers its subject or a primary button becomes the coach mark's, not only the hints'. |
| **The band** (`ShowDrillBand`, "DRILL · nothing here is real · clock paused") | **Changed** | "EXERCISE · chapter 2 of 5 · clock paused" on the exercise; "YOUR RUN · clock not started" in chapter 5. One line that fits 70 mm (P-12). Still always on screen and never folded away. "Leave the exercise" replaces "Leave the drill". |
| **`Drill.txt`** | **Retired**, replaced by `TutorialProgress.txt` | See section 9. A `Drill.txt` is read once, to decide whether to offer the tutorial, and is left as it is. |
| **The wording** | **New**: one text table, `TutorialText.txt` | S4.20 asks for "the wording in a data file". Each step's title and text, with named slots for the model's figures ("{decideBy}", "{points}"), one line a step, in the source tree and compiled into the executable as the shaders are (AGENTS.md section 2), so the words are edited in one place and nothing is read from disk at run time. A test reads the table and checks every slot is one the step fills. Section 17, question 10 asks whether this reading of S4.20 is right. |
| **"⋯ › Run the drill again"** | **Changed** to "⋯ › Exercise" | Opens the chapter list (section 9). |
| **The drill's texts** (`DRILL_INVITATION`, `DRILL_END` and the nine coach texts) | **Retired** | Replaced by section 6's texts, in `TutorialText.txt`. |
| **`SeatScreensResult::drillTargets`** and `Ui::Remember` | **Kept** | Reports where the screens drew each subject, as now. New subjects: the map's marks, a signal's envelope, the aims card, the composer's fields, What's coming's marks. |
| **All of the drill's code** | **Retired in the same change** that lands the tutorial (S4.20), so that there are never two guides | The one exception is `Raids::OneRaid`, which is the one-raid scenario and not the drill's. |
| **`Interface.md` 11** | **Replaced** | Section 11 is replaced by a pointer to this document once the owner approves it. 11.3, the hints over the real first day, stands. |

---

## 12. Screen problems found

These came up in the drill, in the review of 5 December (`Design/Playtests/RedesignReview1.md`), and in designing the chapters. Each is a place where the tutorial would otherwise need more words than the screen should need. Ranked by how much adviser text each would cost, and by how many chapters it touches. **"Before"** marks the five the tutorial cannot be built without.

| # | Problem | Where | What it would cost the adviser | Proposed fix | Before |
|---|---|---|---|---|---|
| **P-1** | **The plain orders have no screen.** Point the Home array, send the spare freighter, build a point of strength, build a sensor and ask a governor: the engine has all of them (`OrderKind` 5 to 9) and the composer sends only operations. The safe first step towards either aim at Mon 07:00 cannot be taken. | `GameApp/OrderComposer.cpp`; `Interface.md` 9 and 14 ("every order the stage 4 screens can send…") | A detour in chapter 5 through standing orders to stand in for the array, with a sentence on why. | "New order" with a short list: an operation, then the plain orders, each with its line and price, in the selected-option style. | Yes, or chapter 5 uses its fallback |
| **P-2** | **A report says which rule applied, not what happened.** The siege card reads "Standing orders: Hold out at Tuve. Why: your standing order 'Hold out' for Tuve under siege in Home". Who is there, how strong, since when, when it can fall and where help is are all missing. "Help for Tuve: over. It ended at 08:23 there before anything was needed" does not say what ended. | Briefing, Handled for you; `GameApp/BriefingText.cpp` | A paragraph per report. Step 3.6 cannot be written in 40 words. | Every Handled-for-you report opens on one sentence that tells the story, in time order with its clock: "Seen braking 00:51 there. Skerry raised the alert, your standing order. It turned away at 01:44." Then the Why. | Yes |
| **P-3** | **On the phone, the coach mark's subject is often not on screen.** At drill step 4 the delay bar is on a later page; at step 5 the answers are. The coach explains a picture the player cannot see. | `BriefingScreen.cpp` pager; `DrillFlow` | A sentence asking the player to page down, at every step on a long card. | The tutorial pages the card so that its subject is on screen before the step shows. Better: the phone card puts the question and answers on its first screen (RedesignReview1 finding 2). | Yes |
| **P-4** | **An answer turns into another without saying so, per place.** "Meet them outside", sent for Home's three places, became "Raise the alert" at Brask and Tuve, which have no guard. The card said nothing, and Handled for you later listed orders the player never chose. | Raid card, the "Now" line; `NowLine` in `BriefingText.cpp` | A sentence on every multi-place answer. | Before Send, the card lists what each place will do: "Halla: meet them outside · Brask, Tuve: raise the alert (no guard)". | For chapter 5 only |
| **P-5** | **The relief situations of a raid come back as separate decisions.** At drill step 6, 37 minutes after the raid was answered, "Help for Tuve" and "Help for Brask" lead the headline. `Interface.md` 13.1 folds them into the raid card when they open at the same moment; the drill's opened later. | `CommonLogic::ReadBriefing` grouping | "You can ignore this", which the tutorial must never say. | A help situation for a place under a raid already answered stays under that raid's card, with its own decide-by shown there. | No (the exercise has no region reserve) |
| **P-6** | **The map's controls speak the code's words.** "Local · System · Fit activity · Transit", "Signals 0", "Ships 2", "Symbols enhanced · leaders show positions", "■" and "2D". | `GameApp/MapScreen.cpp`, D64/D65 | Six names the player does not need, if they were explained. | Plain names ("Here · Whole system · Show all activity · Messages"), the two counts as switches with words ("Show orders in flight", "Show ships"), and the enhancement note in the legend only. | No (the tutorial does not point at them) |
| **P-7** | **The map does not say what is yours.** Planets are drawn with names and nothing marks a place as the player's. The seat's mark is a small square. In the drill's first frame the map frames Vesper while the drill speaks of Home. | Map | Chapter 1 step 1.1 needs the map to show "You · Larch" and "your outpost" itself. | Own places carry a small own-colour mark and "yours" in their caption. The seat's mark is labelled "You" at every framing. The map frames the selection (RedesignReview1 finding 7). | Yes |
| **P-8** | **The aims line is cut off,** "bring the Farpo…", in the narrow left pane on the desktop, and folded to one line everywhere after the first visit. | Briefing, `Interface.md` 10.4 | A step to open it. | The aims card wraps rather than ellipsises; it is open at the first visit of a run, as 10.4 specifies. | Yes |
| **P-9** | **Handled for you mixes the player's own orders with what was done for them.** "Your order: Raise the alert at Tuve" stands among standing orders' reports. | Briefing, Handled for you | A sentence on what the group means, and why the player's own order is in it. | The player's own orders, confirmed, go to In motion until their result is heard, then to a "Done" line under it, not to Handled for you. | No |
| **P-10** | **The Standing orders page opens on the fight limit,** whatever the player came for, and says "Draft choices across categories. Only Send issues orders." | `RegionsScreen` (D65's category index) | A step to choose the right category. | Opened from a card, it opens on that card's situation. The explainer reads "Changes are sent only when you tap Send." | Yes, for steps 3.3 and 5.4 |
| **P-11** | **Every region reads "Report 2 days 5 h old"** at Wed 12:07 of the drill, while a siege is reported live. | Regions list | A sentence on what "report" means there. | Say what the age is of: "Stores reported Mon 07:00", and show the age of the newest word from the region beside it. | No |
| **P-12** | **The band does not fit a phone.** "DRILL · nothing here is real · clock paused" is cut off at 70 mm and runs into "Leave the drill". | `ShowDrillBand` | — | The phone's band text of section 8, and a "Leave" icon with its word in the popover. | Yes |
| **P-13** | **Time jumps are said, not shown.** The drill states "skipped ahead 37 min" in the coach's text and nothing else moves. | `DrillSession`, the top bar | A sentence at every jump. | Section 8's jump display. | Built with the tutorial |
| **P-14** | **The phone's top bar does not say where you are.** "Mon 07:00 · aboard…" at 70 mm. | `SeatScreens::ShowTopBar` (RedesignReview1 finding 1) | Chapter 5 step 5.1 has to say it. | The one-line rule of `Interface.md` 3.2, as built, with the seat's short name first: "Mon 07:00 · court ship". | No |

**What the list says, in one line:** the screens explain rules well and events badly. The tutorial can teach the rules in 15 minutes. It cannot make a report tell its story, so P-2 matters more than any chapter.

---

## 13. How it would be built

No code is written by this design. The order of work follows MvpPlan S4.20: (1) this design and the owner's answers, before any code; (2) the screen problems, capped at what the tutorial needs; (3) the world in GameLogic, with ADR-027; (4) the flow in GameApp, with the drill's code retired in the same change; (5) the checks. (3) and (4) can be built in parallel once the step tables of section 6 are fixed. Each item is the size of a pull request:

| # | Work | Lives in | Done when |
|---|---|---|---|
| T1 | S4.20 (2). The screen problems marked "Before", capped at what the tutorial needs: P-1, P-2, P-3, P-7, P-8, P-10, P-12. Anything larger waits until after G1 | GameApp, CommonLogic (P-2's sentence is a model text), NeuronClient (P-12) | Each with its own test and a ScreenPreview shot at three size classes |
| T2 | S4.20 (3). **The exercise world**: bodies, forces, sensors, the governor and the raid script of section 4, as a scenario beside `RulersDesk`, run as a run of its own as the drill's is (held in memory, never saved, never logged), on the real rules; `HostedRun::BeginTutorial(chapter)` builds the canonical state at each resume point. **ADR-027**: the engineering choices | GameLogic | Tests: the light between each pair is as section 4's table; each scripted moment happens at its target time, to the minute; each resume point's state is the same however it is reached |
| T3 | **The tutorial model**: chapters and steps as data (`CommonLogic::Tutorial`, replacing `CommonLogic::Drill`), each with its subject, its act, its check, its clock mode, its text and the model figures it is filled from, and step 2.8's branch | CommonLogic | Tests: each check against hand-built views; every text within its budget for the longest figure each slot can take |
| T4 | **Headless play** of every chapter against the real exercise world, every branch of step 2.8 included | GameLogicTests | Tests below |
| T5 | S4.20 (4). **The client**: `TutorialSession` and `TutorialFlow` (from `DrillSession` and `DrillFlow`), the chamberlain's card, the band, real-time stretches and jumps, the first launch, skip, resume, replay, `TutorialProgress.txt` and `TutorialText.txt`; chapter 5 on the real run under the drill's pause; the drill's code retired in the same change | GameApp | Tests below |
| T6 | **The kit**: the coach card's speaker line; the placement rule of section 8, with the phone's docked sheet | NeuronClient (game-blind: the kit knows a card, a subject and a speaker string, not Calder) | Tests: a card never overlaps its subject or a primary button, at three size classes, over every subject rectangle the tutorial reports |
| T7 | **The executable**, with T5: `RunHost::beginTutorial(chapter)` replaces `beginDrill`; `Raids::Drill` is removed | VectorZero, GameLogic | Builds on x64 and ARM64; the drill's tests are retired with it, and no drill code is left |
| T8 | **Documents**: `Interface.md` 11 points here; ADR-027 says where ADR-023's choices change; MvpPlan S4.20 is already written (D68) | Design | Approved by the owner |

**Where the boundary of ADR-001 runs:**

- **GameLogic holds the truth of the exercise world:** the third ship that runs dark, the fight, the base at Gall.
- **CommonLogic holds the model of the steps.** It reads only the tutorial run's view, the orders sent, and the screen events, as `CommonLogic::Drill` does now. No check reads the truth. Step 2.8's branch is chosen by the answer the player sent, not by what the world did.
- **GameApp draws.** It never references GameLogic (ADR-001); it reaches the exercise world through its own `RunHost`, as the drill does.
- **NeuronClient stays game-blind.**

**The tests:**

- **Every chapter played headless** with scripted inputs, reaching its resume point, at each branch of step 2.8 (raise the alert, scout, meet them outside, then try again with each other answer, then "Go on").
- **The staged failure, on every die:** after "Meet them outside" the Skerry Guard loses 1 point (2 on a die of 1), holds the field, and the raiders fall back to Gall; with any other answer the guard loses nothing. The test runs all six faces of the die. A change to the fight rules that changes this outcome fails it, so the failure is re-staged on purpose, not by accident.
- **"Try again" starts again from the same state:** the run's state is the same, byte for byte, at the first attempt and at the retry.
- **Each resume point is canonical:** reached by playing, by resuming, or by replaying the chapter, the run's state is the same.
- **Chapters 1 to 4 leave the real run untouched:** `Run.sav` and every log are the same, byte for byte, before and after (as S4.18's test).
- **Resume, skip and replay** each reach the chapter they name (S4.20).
- **No drill code is left** (S4.20).
- **Chapter 5 sends exactly one order to the real run,** the first step, or none if "Not now". It writes nothing else, and the real run's clock is anchored at Mon 07:00 when the player takes the seat.
- **Every text is filled from the model:** no adviser text contains a literal time or figure (a test over the step table).
- **Every text keeps its word budget,** filled, at three size classes.
- **The adviser's card never covers its subject or a primary button,** at three size classes, for every step's subject rectangle.
- **ScreenPreview:** a shot of every step at the phone, tablet and desktop size classes (S4.20), made by `Tools/ScreenPreview` with a tutorial mode, so that each chapter can be looked at without a device.

The figures of section 4 were computed with the speed of light and the travel-time formula above. The script is in the commit that adds this document, under "How the figures were made" in its message.

---

## 14. How we will know it works

**A first-time test**, in the manner of `Interface.md` 17. It is run before G1's play and again at S7.2.

**Who.** Three people who have not seen the game, its design or its screens, and are not told what a 4X game is. Not the owner, and none of the three from the drill's test.

**Set-up.** The tutorial build on the tablet, from a first launch with no run folder. Nobody explains anything. The tester plays the tutorial to the end, then has five minutes on the real run at Mon 07:00, may tap anything, and may not send an order.

**Measured, without asking:**

- the time to the end of each chapter;
- whether they met the staged failure, and what they did on F3;
- every "Back to …" the adviser's card had to show;
- every pause longer than 30 seconds with no touch.

**Then six questions,** answered aloud and written down word for word:

1. "**What are you looking at?**"
   - Pass: they say where they are (aboard a ship, the court ship) and that the places on the map are theirs, and they name at least one of Home, Vesper or the Pale.
2. "**What are you trying to do?**"
   - Pass: they name an aim, the raiders' base or the Farpoint consignment, in their own words.
3. "**If you closed the game now, what would happen?**"
   - Pass: standing orders would act for them, and the game says when to come back.
4. "**Why did Skerry's guard lose a point?**" Asked only of those who met the failure. Of the others: "Why did Calder say it would have lost a point?"
   - Pass: there was a ship they could not see, because its drive was off.
5. "**If you sent an order to the Pale now, when would you know it had worked?**"
   - Pass: about ten hours, or twice the light time to the Pale, or a time within half an hour of what the screen would say.
6. "**What did you do in the exercise that you would do again in the real game?**"
   - Pass: any of setting a standing order, scouting, or sending an operation, in their words.

**Pass:** two of three on each of questions 1 to 5, the median time under 18 minutes, none of the three asks for help, and none names a figure the screen does not show.

**Change course:**

- **Two of three fail question 1.** Chapter 5's scene is reworked, and P-7 and P-14 are checked first.
- **Two of three fail question 2.** The aims card and step 5.3 are reworked; if the aims card is read and still not remembered, the run's aims go into the top bar.
- **Questions 3 and 5 fail.** The two clocks are not landing. Step 2.4 and the delay bar are reworked before more text is added.
- **Question 4 fails for those who met the failure.** F1 and F2 are reworked, and the dark ship is drawn on the replay.
- **The median time is over 20 minutes.** The chapter that took longest loses its longest step, and the step it loses is listed as a screen problem.
- **Any of the three leaves before chapter 5.** The tutorial is too long for a first session, and chapters 3 and 4 are merged.

**Then the first-time test of `Interface.md` 17**, at the owner's moment, for comparison with the drill.

---

## 15. Where it belongs in the plan

**Decided (D68):** the tutorial comes before G1's play half, as MvpPlan S4.20, so that G1 measures the game and not the onboarding. D63 and its rerun go ahead in parallel, and G1's headless half does not wait. This design follows that. What it adds is the order inside S4.20, and one observation for G1.

**The order inside S4.20** is section 13's. Within its step (2), the screen problems:

- **P-2 and P-4 come first.** Reports that tell their story, and answers that say what each place will do, also bear on G1's own question, "can say why each outcome happened". A player taught by the tutorial still cannot say why something happened if the report does not tell it.
- **The rest of the "Before" list follows,** capped, as S4.20 says, at what the tutorial needs.
- **The others (P-5, P-6, P-9, P-11, P-14) wait** unless they turn out to be small.

**The first-time test of section 14** runs at the end of S4.20, before G1's play half. G1's "other person" is then someone who has played the tutorial, as a new player would have.

**S5.5 (real height) stays after G1**, as D59 has it. The tutorial's figures are flat-world figures, and are re-read with S5.5's.

---

## 16. The mockups

In [`Mockups/Tutorial/`](Mockups/Tutorial/), made as `Interface.md` 16 made the redesign's:

- HTML and CSS, rendered by Chromium at a device scale factor of 2;
- the sources and the script are in `src/`: `make.py` writes the pages, `render.js` renders them;
- the phone is drawn 70 mm wide (390 CSS pixels) and the desktop at 96 dpi (1,600 × 1,000), so that the 9 mm targets and the 3.5 mm em are physical;
- the colours are the command dashboard's (`Interface.md` 19);
- map positions are a schematic of section 4's layout. The times are section 4's targets, not engine output: the exercise world is not built.

| File | What it shows |
|---|---|
| `ch1-phone.png`, `ch1-desktop.png` | Chapter 1, step 1.1: the map, "This is you" |
| `ch2-phone.png`, `ch2-desktop.png` | Chapter 2, step 2.4: the decision card and its two clocks |
| `failure-phone.png`, `failure-desktop.png` | The staged failure, step F1 |
| `ch3-phone.png`, `ch3-desktop.png` | Chapter 3, step 3.5: the morning's Handled for you |
| `ch4-phone.png`, `ch4-desktop.png` | Chapter 4, step 4.6: the operation to scout Gall |
| `ch5-phone.png`, `ch5-desktop.png` | Chapter 5, step 5.2: Arden, the court ship and the three regions, on the real run |

And, in [`Mockups/Tutorial/drill/`](Mockups/Tutorial/drill/), the previews of section 2: what the drill showed at its steps, by `Tools/ScreenPreview`.

---

## 17. Open questions for the owner

Each with this design's recommendation. What D66 to D68 decided is not reopened: the aim chapter, opening on the map, the chamberlain, and the tutorial before G1's play half.

1. **The framing.** Three options:
   - an exercise the chamberlain runs with the ruler aboard the court ship, on a small holding of its own, with the court ship docked at its home world;
   - a memory of the ruler's first command;
   - a plain "tutorial" with no fiction.

   **Recommended: the exercise.** It keeps D58's rule that the guide is plainly not the game, invents no institution (the Admiralty was declined on 5 December), and leans only on the court ship and its household, which D67 already puts there. A memory would need the holding to have been in Arden, which D66 rules out.
2. **The chamberlain's name and voice** (D67 leaves both to this design). Ines Calder: brief, dry, second person, never more than you know (section 5). The other names are Larch, Skerry, Gall and Governor Ana Sato. **Recommended:** confirm them, or rename them before any text is written, since they are in every step.
3. **The distance.** Skerry is 2 light-minutes from Larch, which makes a 4-minute round trip and is Vesper's distance in the run. **Recommended: 2.** Three to five light-minutes makes the real-time stretches too long to show even once.
4. **Real time.** One 20-second stretch at real speed per chapter, with "Skip ahead". **Recommended: yes.** Without it the delay is only a number, and the owner asked that it be felt.
5. **The staged failure.** A wrong answer, "Meet them outside" against a ship that runs dark, costing the guard one point (two on a die of 1). Only those who choose it meet it; everyone else gets a "What if" card. The alternative is to have Calder steer the player into it so that everyone meets it. **Recommended: met by choice.** A failure the adviser causes teaches distrust of the adviser.
6. **The first step at the hand-over.** D66 has the player send a scout towards an aim, and chapter 4 does that on the exercise world. In the real run at Mon 07:00, no operation the screens can send advances either aim safely (section 3). **Recommended:** build P-1 and make the first real step "Point the Home array at Vesper". Until then, the first real step is Vesper's standing order for unknown ships set to "Scout them". Does the owner accept that the real run's first step is not itself an operation?
7. **Chapter 1 at the first launch.** "Skippable after the first chapter" (D66) reads as chapter 1 being required at the first launch, unlike the drill's "Skip for now". **Recommended:** confirm it, with "Leave the exercise" always on the band so that nobody is trapped.
8. **Chapter 5 on the real run.** It pauses the real run at Mon 07:00 while Calder speaks, and starts the clock at "Take the seat". **Recommended:** confirm that this is not the sped-up tutorial D23 sets aside, since nothing in the run moves faster; it only starts later. It needs a sentence where D58 amends D23.
9. **The screen problems inside S4.20's cap.** **Recommended:** P-1, P-2, P-3, P-4, P-7, P-8, P-10 and P-12, with P-2 and P-4 first (section 15). P-5, P-6, P-9, P-11 and P-14 after G1, unless small.
10. **"The wording in a data file."** S4.20 asks for it "as `Hints.txt` holds the hints", but `Hints.txt` holds which hints were seen, not their words (ADR-024). **Recommended:** a text table, `TutorialText.txt`, in the source tree and compiled into the executable, with named slots for the model's figures (section 11). The alternative, a file read from the run folder at run time, would let the words drift from the build that fills their slots.
