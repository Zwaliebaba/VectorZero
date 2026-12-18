---
description: Multi-agent review of the game's look and feel by craft seats - the Arrival, the screens and the play - and of the limits that hold it back
argument-hint: "[optional steer: who the game is for and where they get it, a folder of device captures, a seat to drop, a question to add]"
---

# Look and feel review

You are the leader of this session, as `CLAUDE.md` defines it. Run the review below over the game as it is built and drawn today, and leave its record in `Design/Reviews/<today as YYYY-MM-DD>/`. If that folder exists, add `-2`.

**The owner's opt-in.** I am the owner, and by running this prompt I opt in to a multi-agent run for this one review. Use the Agent tool, with a phase's parallel calls in one message; a Workflow script is allowed where you judge the fan-out needs one. For this review only, the seats of section 5 run on your own model and not on Sonnet, because a seat's work is judgement. Sonnet makes the tables of section 4 and the fact check of section 6.

**The owner's steer for this run:** $ARGUMENTS

If that line is empty or still shows a placeholder, there is no steer.

## 1. The brief

The owner asks four things of the game as a player meets it:

1. **Does the introduction earn its place?** From the launch to the first order: the dark window, the Arrival's film, the one control, the lights, and the hand-over to the first build.
2. **Do the screens look and handle like a game worth playing?** The Outpost, the System map, the sheets, Operations and Settings, on each size class and with each kind of input.
3. **Does the play feel like anything?** What the hand does and what answers it: in the first sitting, in an ordinary visit, and on a return after days away.
4. **Which limits hold it back?** Where a limit the design has taken on costs the game players, the review says which limit, what it buys, what it costs, and what to do about it. The limits taken on so that the game plays on a mobile device are weighed first. They are not the only ones weighed.

Every gap the review reports comes with a solution. A finding without one is unfinished.

**The subject is what a player sees, hears and does. The code is not reviewed.** No finding is about how the code is written. Tools are run to make pictures and figures. An ADR is read for what the build draws and what the device is allowed, never for how it is built. No seat opens a `.h`, `.cpp` or `.hlsl` file.

**The bar.** The seats judge as the heads of craft at a studio that ships at the top of the market would judge a build brought to them for review: by what a player who has played the best of the kind will see, and with nothing excused because one person made it. The bar is for the judgement, not for the remedy. Every finding says which of two kinds it is:

- **Craft,** which a small team can meet as well as a large one: clarity, hierarchy, composition, pacing, consistency, response, the first minute.
- **Content,** which is bought with assets and people: the volume of art, animation, voice, music and written words.

A remedy is costed for one developer (section 2). A review that only lists what a studio of three hundred would add has failed the brief.

**What the words mean here.** Hold every seat to these, so that no answer is a matter of taste.

- **Look** is what a still shows. It is read three ways: the thumbnail, at the size a shop or a shared link shows it, about 460 pixels wide; the glance, two seconds at full size; and the study, thirty seconds. Three tests. Does the picture say what kind of game this is? Could it be told from another space game's picture, and from this game's picture of another day? Does the eye land first on what matters most?
- **Feel** is what answers the hand and the ear, in time. Every verb has four links: the *response*, how soon and how plainly the game shows that it took the input; the *anticipation*, what is now under way and when it lands; the *payoff*, what the game does when it lands; and the *sound* of each. Feel lives in motion and sound, which no seat can see or hear. Section 3 says how it is judged all the same, and what is left for a person at the device.
- **The introduction** is everything from the launch to the first order the player gives. It is judged as an opening. What do the first ten seconds show? What does the film promise? Do the first ten minutes of play keep that promise? What does it cost a player who came to play? What does a player who skips it meet?
- **The screens** are judged on what each says first, on how many taps its common tasks take, on what it gives a finger and what it gives a mouse and a keyboard, and against the owner's line of 9 December: "Less dashboard. More command centre. The universe is the interface."
- **The play** is ruling at a distance (`GameDesign.md` section 1). It is judged on whether a visit feels like that: an order given, a wait that is felt as something on its way, and news that lands. The pacing of visits and the count of decisions were reviewed on 14 December and are not reviewed again. What is judged here is how the play is shown, heard and felt.
- **A limit** is any rule, decided or only assumed, that narrows what the game may show, sound, ask of the player or run on. Its cause is one of six: the mobile device's size and touch; the mobile device's GPU and battery; one developer; a statement of the design; accessibility; or no reason given. A limit is weighed on three things: what it buys, and for whom; what it costs in look, feel or reach; and where the cost is paid, only where its cause is present or on every device.
- **Adoption** is six steps: a player finds the game, can run it, starts it, stays through the first sitting, comes back on day 2 and on day 7, and tells someone. A limit holds adoption back when it closes one of those steps to a kind of player, and a finding says which step and which player. The review does not choose who the game is for or where they get it. Where the documents do not say, it sets out the candidates and judges by each.

**The premises.** The brief assumes five things. They are tested before they are served, and a seat says so when its evidence goes against one.

1. As built, the look and feel would lose a newcomer before the game has shown what it is.
2. The introduction, the screens and the play are where that is decided, and not earlier: at the game's name, its one picture and its one sentence, or at whether the player can run it at all.
3. The limits taken on for the mobile device are paid for on every device.
4. Those limits cost the game more players than the mobile device brings it.
5. The bar of a studio at the top of the market is the right one to hold this game to.

## 2. Fixed points

- **This is a review.** Nothing in it is a decision. Do not edit any existing file under `Design/`, or any code. Do not mint a D number or an ADR number. Everything written goes under the review's folder.
- **It is the third review.** The board of 4 December 2026 left `Design/Reviews/2026-12-04/`. The review of 14 December left `Design/Reviews/2026-12-14/`: its fourth seat judged the look from stills, its sixth walked the first days on paper, and its questions Q-12 to Q-20 wait for the gates (D276). Do not repeat either. Since 14 December the station in 3D, the Arrival as a film, sound, and the timing of presses and panels have all been built, and none of them has been reviewed. Audit what the second review found on the look and the hand against what has been built since, and judge what is new.
- **Nothing is fixed, and trades are named** (D8, D33). This review is asked to weigh limits, so a proposal may loosen or drop a decided rule. It then names the rule by its number, says what the rule bought, and says what the trade buys. D301 closed the pass on art direction: the art direction is the design system of 9 December and the station. A proposal that reopens it says what evidence is new.
- **Set aside stays set aside** unless new evidence is brought, and the proposal says what the evidence is.
- **The clock is counted, not changed.** Real time and real distance are the game (D1, the first statement). A seat may say what the clock costs in reach, and what would make a wait look and feel like something on its way. A faster clock is not a remedy this review offers.
- **One developer, working through pull requests.** Cost is counted in pull requests, in decisions asked of the owner, and in assets: models, textures, sounds, music and written words, each with who would make it. It is also counted by what a change reaches: rules, the save, the wire, screens, art, sound, or documents only. A subtraction is preferred to an addition (the fifth statement). Two looks, one for the tablet and one for the desktop, are two things to keep, and a proposal that asks for both says so.
- **The cut is near.** Band C's code is done, and the build G0 is played on is cut after the owner's day 0 (`Design/Plan.md`, D339). From the newcomer's first day until G1B closes, nothing goes into the build. So every proposal is placed in one of five: documents only; before the cut, which takes only what is small and changes neither the save nor a rule of the first week; the owner's day 0, as something to look or listen for; after G1B; or the stage after B.
- **No agent asks the owner anything,** commits, pushes or opens a pull request. A question for the owner is written down for the owner's backlog.

## 3. Rules of evidence

No reviewer has played the game, seen it move or heard it. Every reviewer is an instance of one model. The name of a craft over a seat gives it a question, not experience: no seat claims a career, a shipped game or a memory of a studio. Agreement between seats is therefore weak evidence, unless they arrive from different facts.

Every claim carries one of five labels:

- **Measured.** A figure from a tool or from arithmetic on the pictures or the documents, with the command or the sum, so that the owner can run it again.
- **Seen.** What a picture shows, cited by its file, with the kind of picture it is. There are three kinds, in rising order of weight: a software preview, which draws the game's own layout and words in another font, with no GPU and nothing moving between frames; a capture of the game's own renderer on the software adapter; and a capture or a recording from a device. A claim that rests on the first kind says so where a GPU could change it.
- **Documented.** What a document says, cited as `path:line`, a section, or a D or ADR number.
- **Recalled.** What another game does, or a figure about a market, from memory or from a cited source. It names the game and what exactly it does. It is never the only support for a finding. A figure about a market with no source and date is given as an order of magnitude and marked so.
- **Judged.** The reviewer's own reading. It says what would change it.

Four more rules follow from what cannot be seen or heard:

- **Motion** is judged from three things only: frames stepped by the screen's own clock; the durations and curves the documents give; and a recording, if the owner supplied one. A claim about motion says which. How a motion feels is always Judged, and says what a person at the device would look for to settle it.
- **Sound** is judged as a plan: what sounds when, what is silent, what enters where, and the levels measured from the files. Nobody hears anything, and the files are placeholders made by a tool until the owner's replace them (`Design/Game/Sound.md`). No claim is made about how the game sounds.
- **Taste is not a finding.** A finding about the look names the read that fails (the thumbnail, the glance or the study), on which size, and where the eye goes instead. A finding that something is dull, ugly or confusing says for whom, on which device, at which moment.
- **Absence is searched for.** A finding that something is missing says what was searched.

What there is to work from:

- **The screen preview,** `Tools/ScreenPreview/`: the real screens drawn on Linux, at a chosen moment and size, stepped by the run's minutes or by the screen's own clock. The Arrival is one of its scenarios.
- **The mockups,** `Design/Mockups/`: eleven stills of the Arrival, the Outpost and the System map, made by the same preview.
- **The motion and sound as written:** `Design/UIDesignSystem.md` section 3, ADR-073, ADR-082 and ADR-083, and the files under `GameData/Audio`.
- **What has been played:** the owner's playtest of 8 December (`Design/Game/Playtest-8-December.md` 2.17) and the first sitting played before D262. Both were before the station, the film and the sound.
- **The second review's ground:** the visit listings and the visit classes under `Design/Reviews/2026-12-14/Evidence/Pacing/`.
- **What the owner supplies.** Captures or a recording from a device, if the steer names them. They outweigh every other picture in the review.

## 4. Phase 0: the ground

Nothing in this phase judges. Its product is the folder `Evidence/`, which every seat reads first. Keep the pictures outside the tree while the review runs (`SCREEN_PREVIEW_OUT`), and give each seat the path. At the end, copy into `Evidence/Shots/` only the contact sheets and the pictures a finding cites, each no larger than it needs to be to be read.

**Run yourself.** Build the screen preview and render its standard shots (`Tools/ScreenPreview/README.md`). A fresh container needs `pip install pillow fonttools numpy` and the Inter and DejaVu fonts. The first build takes minutes, and a desktop shot a minute or two, so render in parallel. Then make five series the standard shots do not hold:

- **The film strip.** `Shoot.py` holds no shot of the film, so drive the `arrival` scenario by hand, with `wait:` and a `dump:` at each stop. On the tablet: the first frame, the middle and the last of each shot in ADR-073's table of shots; the frame at which each line of the premise first stands whole; the control; the climb of the lights at three moments; and the first frame of the base screen with its hint. On the phone and the desktop: one frame a shot, the control, and the first frame after it. Add the frame a player meets who skips at five seconds. Lay each size's frames out as one contact sheet with the film's time under each frame. Beside it write the timeline as the driver gives it: the seconds from the first frame to each cut, to each line, to the control and to the first hint, and where it differs from ADR-073 and from `Design/Playtests/C12-RunSheet.md` section 3.
- **The first sitting strip.** From the lights, on each size: do only what the hints on screen point at, as ADR-042's scripted newcomer does, until D50's first session is reached or the hints run out. Dump a frame before and after every tap. Record the taps and the run's clock at each.
- **The visit strip.** The screen a returning player opens on, and the screen one tap further, on each size: on the morning of day 2; on day 3 with the scout sighted; on day 5 at the assault; on day 7; on day 14; and with a far colony held. The preview's scenarios hold most of these.
- **The response strip.** For two orders, a build queued and a ship sent, on the tablet: frames at the moments `UIDesignSystem.md` section 3's table of timings names, from the press to the caption's end. Add the handoff from the map to the station, which `Shoot.py` already steps.
- **The thumbnails.** Every picture kept, scaled to 460 pixels wide, laid out as one sheet a size.

**The owner's captures.** If the steer names a folder of captures or a recording from a device, take frames from it with `ffmpeg`, one a second and one at each cut, into a folder of their own, and a curve of its loudness against time. If there are none, say so in the record's first paragraph: no picture in this review was drawn by a GPU, nothing was seen to move, and nothing was heard.

**The pacing.** The second review's listings were made at commit `fc2d9ac`. Use them as they stand unless `Tools/OverhaulTuning/` or the first weeks' tuning has changed since in a way that moves a visit; if it has, run the model again (`Tools/OverhaulTuning/README.md`). Say which you used.

**Give to Sonnet,** in parallel. Use `sonnet-worker` where the answer is a long table written to one named file under `Evidence/`, and `sonnet-scout` where the answer is short. Each brief names the files, the columns and the shape of the answer, tells the worker to write that one file and touch nothing else, and tells it to cite only lines it has opened.

- **The limit register,** `Evidence/LimitRegister.md`, by two workers: one over `UIDesignSystem.md`, `GameDesign.md` and the pages under `Design/Game/`; one over `Design/ADR/`, `AGENTS.md`, `MvpPlan.md` and `Design/Playtests/`. One row for each rule that narrows what the game may show, sound, ask of the player or run on:
  - the limit, in at most twenty words;
  - where it is stated, as `path:line`, with its D or ADR number;
  - the reason the document gives, quoted in at most twenty-five words, or "none given";
  - its cause, from section 1's six;
  - where it applies: every device, or which size class, input or device;
  - whether its reason rests on a measure, whether that measure has been taken, and where the figure is.
- **The platform and audience sheet,** `Evidence/PlatformAndAudience.md`: what the documents say about the platforms and devices the game runs on, the oldest device it runs on, input, orientation, where a player would get the game, what it costs, accounts, notices outside the game, languages, and who the game is for. Each line has its `path:line`, or "not found" with the words searched and the count of hits.
- **The screen inventory,** `Evidence/ScreenInventory.md`: every screen, sheet, panel, popover and kind of card the build has, by the title it shows, taken from the shots' `.json.txt` files, with the sizes it is pictured on. With it `Evidence/FirstWords.md`: every string a player reads from the launch to the end of the first sitting, in order, with a count of words a screen.
- **The motion sheet,** `Evidence/MotionSheet.md`: every motion the documents give the build. For each: what moves, for how long, on which curve, what starts it, whether it runs while the screen is at rest and at what rate, and what Windows' reduced motion does to it. From `UIDesignSystem.md` section 3, `Design/Game/Station.md` section 6, `Design/Game/System-Map.md` 2.19, and ADR-043, 049, 050, 072, 073 and 083.
- **The sound sheet,** `Evidence/SoundSheet.md`: every file under `GameData/Audio`, with the event that plays it, whether it is placed in the world or played plain, its length, and its peak and average level from a script that the file reproduces; whether it is a placeholder or the owner's own; and every event the screens draw that has no sound.
- **Since the second review,** `Evidence/SinceTheSecondReview.md`: for each finding and proposal of 14 December that bears on the look, the hand or the first days, and for each line of `Design/Archive/UIImprovementReview.md` that `Plan.md` still cites: the decision or the plan item that answered it, and its state: closed, partly, open, waiting for a gate, or set aside.

Check each table before a seat sees it: ten rows of the register against their sources, five rows of each of the others. A table that fails goes back once; after a second failure, make it yourself.

**Before the seats start.** If a point of the brief or of the steer is still unclear once the ground is in, ask the owner, once and in one message. In the same message, if neither the steer nor the platform and audience sheet says who the game is for and where they would get it, ask that, and offer the candidates the sheet suggests. If the owner leaves it open, the seats judge by the candidates side by side. Do not start seats on a guess about what the owner meant.

## 5. Phase 1: the seats

Six craft seats and the cold player's three, nine fresh agents on your own model, started in one message, none able to see another's work. They are not forks: a fork carries your reading of the game into every seat.

**Each craft seat's brief is:** sections 1 to 3 of this prompt, word for word; the seat's own paragraph below; the common notes; and the return shape. Do not add your own view of what a seat will find, or the notes of section 9. Seat 7's brief is its own paragraph and nothing else of this prompt, for the reason the paragraph gives.

**Common notes.**

- Read `Evidence/` first, and open the pictures. A picture that was not opened is not evidence.
- `Design/Plan.md` is the one live plan of work (D276): what is built, what is next, and what waits for which decision. Read it before proposing anything.
- `Design/UIDesignSystem.md` holds the rules of the look and the handling. `Design/Game/Station.md` holds the station and the Arrival. A rule is read from the page that states it; the log says only that it was decided (`Design/README.md` section 2). No rule is read from `Design/Archive/`.
- Open no code. Read an ADR for what the build draws, for the figures it measured, and for what it says is not yet measured.
- A seat is named for a craft so that its question is plain. It is not a person, and it writes no sentence that begins from a career.
- A proposal about a picture carries one where it can: a marked crop of a shot, or a rough SVG labelled as a sketch.
- Write one file, `SeatReviews/Seat<N>-<Name>.md`, of at most 3,500 words; sketches go beside it. Touch nothing else in the tree. A scratch copy of a tool may be changed outside the tree, and the change is stated.

**Return shape,** the same for every craft seat:

1. What was opened and run, and what was not. For pictures, which kind each was.
2. The premises of section 1 that this seat can test, each with a verdict and its evidence.
3. What works, at least three things that should not change, each with the picture or the rule that shows it.
4. Findings, at most eight, ranked. For each: the moment and the size it is found at; which of the four questions it bears on; craft or content; its evidence by label; and which player is lost at which of adoption's six steps, if any.
5. The limits this seat met that cost something. For each: what it buys, what it costs, where the cost is paid, and a verdict. The verdict is one of five: keep; keep where its cause is present and lift it elsewhere, naming the size class, the input or the device; loosen, saying how far; drop; or cannot be told until the device is measured.
6. Solutions for at least the five highest findings. For each, two or three options, of which one is the smallest change that would help and one is to do nothing. Then the recommendation, with:
   - how it looks or plays: a marked picture, or a worked example with clock times, the way `GameDesign.md` writes "How it plays";
   - the five statements and the eleven principles of `UIDesignSystem.md` section 1, each one it touches checked, and any trade named;
   - the cost in pull requests, in owner's decisions and in assets, and what it reaches;
   - its place among section 2's five;
   - the cheapest test, and the picture or the figure that would show it worked.
7. For the owner's day 0: at most five things from this seat that only a person at the device can settle, each as something to look or listen for, with what either answer would mean.
8. Scores from 1 to 5 on the scale of the 4 December scorecard, where 5 needs evidence from play or from a device, for those of these ten the seat studied: the first ten seconds; the Arrival as a film; the hand-over from the film to play; the look of the Outpost; the look of the System map; the screens in the hand, scored once for each size class; the response to the hand; anticipation and payoff; sound, as planned; and whether the game could be told from another.
9. Questions that only the owner can answer.

**Seat 1. The art director (the picture).** Judge the stills at section 1's three reads and against its three tests, on each size. What is the game's own image: the one picture nobody else has? Judge composition, light, colour, material and type; the station as the picture's hero, against the risk `Station.md` section 9 names itself; the bodies and the sky; and whether the film, the Outpost and the System map look like one game. Weigh D193, which holds everything shown to the right physics, as a limit and as an identity: what it forbids, and what it gives that no other game's picture has. Weigh the interface against the world it floats over: the share of each screen that is world, measured from the pictures, on each size. Start with `UIDesignSystem.md` sections 1 to 7 and 10, `Game/Station.md` sections 3, 4, 6 and 9, `Game/System-Map-Look.md` 2.15 and 2.18, the art checklist in `Game/System-Map.md` 2.19, ADR-040, 041, 043, 052, 072 and 078 to 080, and `Design/Mockups/`.

**Seat 2. The cinematics director (the introduction).** Take the film strip shot by shot against D330's list. For each shot: what it establishes, how long it holds, where the eye is led, and where the cut lands. Judge the first ten seconds, which are black and silent. Judge the three lines of the premise: whether they plant the question `Game/Story.md` section 3 means them to, and whether they can be read in the time they stand. Judge the one control as the game's first verb, and the lights and the music's entry as its first payoff. Then the hand-over: what the first screen asks, and whether a film of ships, a wreck and a burn is answered by a build queue. Say what a player who skips loses and meets, and what a second run shows. Weigh the film's own limits: one true course in real time with no cut that skips time, about two minutes before the first choice, seen once. Judge the film's sound as a plan. Start with `Game/Station.md` section 5, ADR-073 with both its amendments, ADR-081 and ADR-082, `Game/Sound.md`, `Game/Story.md` sections 1, 3 and 6, `Game/Stage-A.md` 2.5, and `Design/Playtests/C12-RunSheet.md` sections 2 and 3, so as not to ask the owner what the sheet already asks.

**Seat 3. The UX director (the screens in the hand).** Take each screen on each size class. What does it say first, and is that the thing a player came for? Count the taps of the ten commonest tasks of the first week, on each size, from the strips. Test the owner's line on each size: where is the screen still a dashboard? Judge the phone's reach at its width, the 9 mm target and the 3.5 mm line of text for what they cost in what fits. Then the desk: list what a player with a mouse and a keyboard expects of a strategy game and does not get, among them hover, the right button, the wheel, keys for the common orders, and typed names, and say for each whether touch-first forbids it or only did not ask for it. Judge the empty, the waiting and the refused states, the words on the controls, the hints, and what is open on contrast and themes. Start with `UIDesignSystem.md` sections 1, 6, 8, 9 and 12, `Game/Words.md` 11.2 and 11.3, the parts of `Game/System-Map.md` 2.19 on zoom, selection and controls, `Game/Stage-A.md` 2.2 at D83, ADR-008, 047, 048 and 083, and `Evidence/ScreenInventory.md`.

**Seat 4. The game director (the play as felt).** List the player's verbs of the first four weeks: build, research, send a ship, answer a threat, take an offer, set a standing order, and what stage B adds. Follow each along section 1's four links, and say for each link what the game shows, moves, says and sounds. Mark where a chain breaks: an order with no answer, a wait with nothing on its way to look at, a landing that is one line of text. Name the peaks of the first weeks, among them the first old light, the scout sighted, the siege and the colony's first report, and say how each is staged against how much it matters. Then the quiet visit and the return after five days: what they look like, and whether the slow clock is felt as weight or as nothing. Take the visits' classes from the second review; do not class them again. Start with `GameDesign.md` sections 1 and 2, `Game/Stage-A.md` 2.5 and 2.8 to 2.11, `Game/Stage-B.md` 2.12, `Game/Playtest-8-December.md` 2.17, `Game/Sound.md`, `UIDesignSystem.md` sections 3 and 6.2, `Design/Reviews/2026-12-14/ConsolidatedReview.md` sections 5 and 6, and the strips.

**Seat 5. The technical art director (what the device costs).** Take the register's rows whose cause is the mobile device's GPU and battery, and the rules of motion at rest. For each: the figure the documents measured for it, or that none is measured yet; what it costs in the picture, shown on a shot; and what a tier for a stronger machine could add with the same assets and the same pipeline, among them four samples a pixel, which is built and switched off, finer shadows, and motion at rest. Cost each for one developer who must then keep two looks. Then work inside the rules: principle 5 allows a motion that says something, so list the state the rules hold that no motion yet shows. Say which limits were set ahead of their measure, and what the owner's day 0 must read off the tablet before any of them is argued. Start with `Evidence/LimitRegister.md` and `Evidence/MotionSheet.md`, ADR-002, 043, 045, 049 to 052, 072, 073 and 076 to 083, `Game/Station.md` sections 6 and 9, `UIDesignSystem.md` section 3, `Design/Playtests/SystemMapHardware.md`, `Design/Playtests/C12-RunSheet.md` sections 4 to 8, and `AGENTS.md` section 3.

**Seat 6. The publishing director (reach).** Take adoption's six steps and find where each kind of player is lost. Start from `Evidence/PlatformAndAudience.md`. If the documents name no audience, set out two to four candidates, such as the player of 4X games at a desk, the player who left mobile strategy for its pressure, and the reader of hard science fiction, and judge by each. For each candidate: where they play, on what, in sittings of what length, and whether they can run this game at all. Weigh the platform as a limit, with sources where the session can search and orders of magnitude where it cannot. Weigh the fit between the visit the design wants, a few short ones a day, and the device the game ships for. Then the shop window, from what the build can show today: one sentence, one picture, five screenshots and thirty seconds of film, chosen from the evidence, with what is missing. Name five to eight shipped games a player would weigh this one against, and what each does at the same three moments: its opening, its main screen, its first sitting. Say what this game has that none of them has, and whether the first ten minutes show it. Set out the platform's options side by side, each with what it would cost one developer; recommend none as decided. Start with `GameDesign.md` sections 1 and 2, the head and section 3 of `AGENTS.md`, `Game/Stage-A.md` 2.1 and 2.2, `Game/Story.md`, `Game/After-Stage-B.md`, and the thumbnails.

**Seat 7. The cold player (three instances, one a size class).** This seat is given no part of this prompt but its paragraph, reads no document, and is told nothing of what the owner hopes, so that it meets the game as nearly as an agent can the way a player does. Its brief says: you are shown a game you have never heard of, as a series of stills in order, each with the seconds or the taps since the one before; open each in turn and do not look ahead. It gets the film strip, the first sitting strip and the visit strip of its own size, and nothing else. For each frame it writes what it takes this to be, what it thinks it can do, what it expects to happen next, and, at the next frame, whether that happened. It lists every word and mark it did not understand. After the film it says in two sentences what the game is and what it will be doing in it; it says so again after the first sitting. It marks the frame at which it would have put the game down, and says what it would tell a friend. It writes `SeatReviews/Seat7-ColdPlayer-<Size>.md`, of at most 1,500 words. The record says what this seat is: a model reading stills, not a newcomer.

A seat that fails twice is yours to do, or is recorded as not run.

## 6. Phase 2: the challenge

**The premises.** Rule on each of section 1's five from the seats' verdicts: supported, partly, not supported, or cannot be told without a device or a player.

**The list.** Merge the seats' files into one numbered list: findings `F3-01` onward, proposals `P3-01` onward and limits `L-01` onward, each with the seats that raised it. Where the cold player's reading goes against a craft seat's, keep both and say so. Then run three challenges in parallel. Each challenger's brief is sections 1 to 3, the list, and its own paragraph below.

- **The fact check,** by Sonnet scouts, about fifteen items each. For every item: do its citations exist, and do they say what is claimed? Does the picture it cites show what is claimed, and is it the kind of picture the item says? Has a decision already answered it, or set the proposal aside, searched by the topic's own words across `Design/`? Is a claim of absence true? Has a figure about a market a source? Each item comes back as holds, holds in part or refuted, with `path:line` or the picture's file.
- **The advocate for the limits,** a fresh agent on your model. For every verdict that loosens, lifts or drops a limit, it makes the limit's case: what the limit protects, who pays if it goes, which statement or principle the change trades against, and whether it reopens a decision or brings back something set aside under another name. It attacks every proposal on three more counts: is it decoration, against principles 2 and 5; does it make presence pay, against the fourth statement; and does it leave one developer with two looks to keep? Each comes back as clean, a named trade, or breaks.
- **The producer,** a fresh agent on your model. It costs every proposal against the tree as it stands (`Plan.md`, and `MvpPlan.md` section 15 for the gates): pull requests, owner's decisions, assets and who makes them, and what it reaches. The save, the deterministic core and the wire are the leader's own ground in `CLAUDE.md`. It gives each proposal its smallest useful form, its cheapest test and its place among section 2's five, and ranks the proposals by what each buys for what it costs. A proposal that needs assets nobody is there to make is said to be so.

**Pictures.** A proposal that changes what a screen shows is drawn before it is recommended: a marked crop, a sketch, or a shot from a scratch copy of the preview outside the tree, set beside the unchanged shot.

**Motions.** Where seats or challengers disagree and the answer changes a recommendation, write a motion: at most five. Give each side the other's case and take one reply of at most 400 words, by continuing the seat where the session allows it and from a fresh agent with the seat's file where it does not. Then rule, and record both cases.

A finding the fact check refuted is dropped, and the record says so. A proposal the advocate found to break a statement or a principle stays only as a named trade, with what it buys.

## 7. Phase 3: the record

You write the record yourself. Write as `GameDesign.md` is written: plain statements, every figure with its source, every picture cited by its file, and every proposal marked "Proposed, not decided". Length is a cost, because the owner reads all of it.

| File | What it holds | At most |
|---|---|---|
| `ExecutiveSummary.md` | The status line, how the review was made and its limits, a verdict in a paragraph on each of the four questions, the premises as ruled, the scorecard, the five gaps that matter most, the five proposals worth most, the limits' verdicts in one table, and what to do in order | 1,500 words |
| `ConsolidatedReview.md` | The review's record (commit, what was opened, what was run, what was unavailable); the findings by moment: the introduction shot by shot, the screens by size, the play by verb and link; what the cold player made of it; the motions; and what should not change | 8,000 words |
| `LimitsAndReach.md` | The limits as ruled, each with what it buys, what it costs, where the cost is paid, its verdict and the advocate's case; the candidates for who the game is for; adoption's six steps for each; and the platform's options side by side with their cost | 4,000 words |
| `ProposedChanges.md` | A card for each proposal in the shape of section 5's sixth item, with its picture, then the text it would add, in the states of `Design/README.md` section 3, naming the document and section it belongs to | 6,000 words |
| `Day0WatchList.md` | What only a person at the device can settle, in the order of `Design/Playtests/C12-RunSheet.md`'s sections and leaving out what the sheet already asks: what to look or listen for, and which finding or proposal either answer moves | 1,500 words |
| `OwnerDecisionBacklog.md` | The questions `Q3-01` onward, in the order the answers depend on each other: the options, the recommendation and its reason, what waits for it, and by when. Who the game is for and where they get it comes first if it is still open | 2,500 words |
| `SeatReviews/`, `Challenge/`, `Evidence/` | The seats' files, the three challenges and the motions, and Phase 0's tables, sheets and cited pictures | as written |

**The scorecard** scores the ten dimensions of section 5's return shape, on the first review's scale. Where the second review scored the same thing, as it did visual interest and onboarding, put its score beside yours and say what moved it.

**The order of work** in the executive summary follows section 2's five places, and adds a sixth: what cannot be placed until the owner has said who the game is for.

## 8. Finishing

- Check that every relative link, every `path:line` and every picture cited in the six top files resolves, by script.
- Markdown is LF. Run `python3 Build/CheckDesign.py --strict` and `python3 Build/CheckFormat.py`: the first does not read `Design/Reviews/`, and the second would find a generated header left in the tree. A change to documents alone reaches no suite.
- Commit the review's folder on the session's branch and push it. Open no pull request unless the owner asks.
- Report to the owner in at most twenty-five lines: the four verdicts, the premises as ruled, the five gaps, the five proposals, the limits ruled against, the decisions wanted now, and the path of the executive summary. Say who verified what: which tables Sonnet made and you checked, what you ran yourself, which kind of picture each verdict rests on, and what nobody could judge without the device, a recording or a player.

## 9. Notes from the survey behind this prompt

For the leader alone. These are first signs seen on 18 December 2026, with main at `34d49ca`. Each is to be checked, and none is to be handed to a seat as a finding.

- **What "mobile" is.** `AGENTS.md:5` says it means Windows on ARM: tablets, handhelds and laptops, on Snapdragon X-class chips and later (`AGENTS.md:260`). The words Android, iOS, iPhone and iPad are in no live document. The interface still has a one-column class, drawn first (`GameDesign.md:298`) and previewed at 70 mm wide, which is the shape of a phone.
- **Who it is for.** No live document names an audience, a shop, a price or a language. A notice outside the game is listed as out (`MvpPlan.md:126`) and waits as plan item S-06.
- **Touch and the desk.** D83 sets aside "touch and mouse on an equal footing" (`Game/Stage-A.md:51`). `UIDesignSystem.md` section 8 says touch first "with a mouse and a keyboard as equals", and that there is no hover. There is no text entry anywhere.
- **Motion.** Nothing animates while the screen is at rest and nothing loops for decoration (`UIDesignSystem.md` section 1, principles 2 and 5, and section 3). The reason ADR-043 gives is the tablet's battery. The Shield's drift at about 15 frames a second is the one exception (D306).
- **Limits ahead of their measure.** Nothing has run on the tablet. One sample a pixel, the lamps' and the star's shadow maps and the textures' budget stand at their present values until the owner's day 0 (D339), and the press and panel timings are "tuning targets" (`UIDesignSystem.md:95`).
- **The film.** About two minutes before the first choice, seen once, and skippable from its first frame. Its first shot is nine seconds of black and then stars (ADR-073's table of shots), and ADR-082 names no sound before the engine's burn, which begins 87.2 s in. `Design/Mockups/Arrival/` holds the docked frame alone: no strip of the film is in the tree, and ADR-073 says nothing of it has run on a GPU. `Design/Mockups/README.md` reaches that frame by waits that sum to 25.5 s, against a control at 120.2 s, so find which clock the driver's `wait:` follows before stepping the strip. D10's visit is five to ten minutes.
- **The sound.** Fifteen files under `GameData/Audio`, each under a name `Tools/Sounds/MakePlaceholderSounds.py` makes, and one background piece that loops. No one has heard the game on a device.
- **The pictures.** In `Design/Mockups/Outpost/phone.png` the world, now the station, still holds under a third of the screen's height, as the second review found before the station was built (F2-21). In `Design/Mockups/SystemMap/desktop.png` Operations reads "ALL CLEAR", "2 offers are open" and "Nothing is due" together.
- **The art direction** was closed by the owner on 15 December (D301), three days before this prompt was written.
