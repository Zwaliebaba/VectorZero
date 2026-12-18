# Vector:Zero: The Plan

**Status.** The one live plan of work from 14 December 2026 (D276). It says what is done next, in what order, and what waits for which decision. [MvpPlan.md](MvpPlan.md) stays the record of the stages built and of how they were built; where the two differ on what comes next, this file is followed.

**What it combines.** Four lists that were kept apart:

- the review of 14 December: its proposals P-01 to P-22 ([Reviews/2026-12-14/ProposedDesignChanges.md](Reviews/2026-12-14/ProposedDesignChanges.md)), the documents' migration ([Reviews/2026-12-14/DocumentationReview.md](Reviews/2026-12-14/DocumentationReview.md)) and the defects it met;
- what `MvpPlan.md` still owes before the gates G0 and G1B (`MvpPlan.md:12` to `:19`, `:79`);
- what `Archive/UIImprovementReview.md` leaves, in its sections 4 and 5;
- the story (D274, D275; [Game/Story.md](Game/Story.md)).

**How to read it.** The work is in five bands, in order. An item's letter is its band: **N** now, in documents and tools; **C** before G0's build is cut; **G** at the gates; **A** after G1B; **S** the stage after B. *Reaches* says what an item touches: documents, tools, screens, or the core and the save. *State* is open, in work, or done with its pull request. The pull request that does an item changes its State here. A new item takes the next number in its band; numbers are not reused.

**The one constraint that orders everything.** G0's newcomer plays stages A and B as one run on one build (D237). Once that build is cut, nothing that changes the save or the first week's rules goes in (`MvpPlan.md:15`). So work either goes in before the cut or waits until G1B has closed; there is no place between the two gates.

## 1. Where the tree stands

- **Stage A** is on main, every task of it (`MvpPlan.md:11`).
- **Stage B** is begun in every task and finished in none by the plan's own words: most parts read "Built, not yet run on x64 or the ARM64 tablet" (`MvpPlan.md:41` to `:62`).
- **The continuous system map** is built, with the owner's answers after its fourth pull request (D226 to D232). Its hardware pass, H1 to H9, has no result recorded ([Playtests/SystemMapHardware.md](Playtests/SystemMapHardware.md)).
- **Nobody has played.** No date is set for G0. G1B has a pass row and no debrief questions.

## 2. Decided on 14 December 2026

The owner answered the review's first eleven questions and three more, and later the same day N-03 and N-10. Each is a row of the log. Until item N-01 carries a statement to the home named here, this section is where it is stated.

| Decision | The rule | Its home |
|---|---|---|
| D263 | G1B's empty visits are read from SB.12's logs. | `MvpPlan.md` section 15 |
| D264 | The gates' report prints the player's answers to "Did you want this visit?" and who began each order, beside D158's count. Nothing becomes a pass criterion. | `Game/Stage-B.md` 2.12, at D158 |
| D265 | Offers stay in sight in a group of their own, leave "N need you", and lose the threat's colour. Amends D170. | `Game/Stage-A.md` 2.14, at D170 |
| D266 | The Lab lists an item only once its rule exists. Claims, and finds met with no research under way, leave the stream after G1B. | `Game/Stage-A.md` 2.3, at the research tree, and 2.9, at D120 |
| D267 | The colony's raid stands as decided through G1B, and the gate's logs are read for who was away. A governor taking an unanswered request for Defences after twelve hours is placed after G1B. | `Game/Outpost-Modules.md` 3.1, "What stays open" |
| D268 | A run goes on past day 28. A page names two candidate aims, the raiders' base and Tessaly Reach, and the choice is made when G1B closes. | `Game/After-Stage-B.md` |
| D269 | A topic page says what the rule is; the log says that it was decided, when and by which numbers; an ADR says how the build does it. An amended statement is rewritten to the rule as it stands. | `Design/README.md` |
| D270 | A leader's reading is a state of its own until the owner confirms it. D247, D255 and D256 are in it. | `Design/README.md`; `GameDesign.md`, "How to read it" |
| D271 | D40 is provisional until the stage after B builds its first operation; D55 until a headless run of an adversarial raid plan; D54 and D56 on the scripted nights. | `GameDesign.md`, at each |
| D272 | Open question 18 is asked of Valen by a headless run with a governed colony at Tessaly Reach, the delay on and off. | `GameDesign.md`, open question 18 |
| D273 | "Operations" in the documents; a review keeps three files; `Archive/Overhaul.md` took no section after 2.19. | `Design/README.md` |
| D274 | The story is a mystery that play uncovers. | `Game/Story.md` |
| D275 | Before the cut the story adds a premise, one planted question and a debrief question, as text only. | `Game/Story.md` |
| D276 | This file is the one live plan. Q-12 to Q-20 are answered at the gates. | here |
| D277 | The premise is the wreck: a first expedition died under Valen, and the raiders killed it. | `Game/Story.md` |
| D278 | D247, D255 and D256 are confirmed by the owner. | `GameDesign.md`, at each |
| D281 | D280 and D56 are confirmed by the owner; D56 is no longer provisional. | `GameDesign.md`, at D56; ADR-038 |
| D285 | Open question 18 is answered for stage B: the delay at Tessaly changes no answer, only when. | `GameDesign.md`, open question 18 |

## 3. Band N: now, in documents and tools

Nothing here changes the game. The first three come before the run starts, because they are what a tester is told and what the gates are judged by.

| Item | What | From | Reaches | Needs | State |
|---|---|---|---|---|---|
| N-01 | The decisions of section 2 carried to their homes: the statements at D158, D170, D141, D150's raid and the research tree; the tests named at D40, D54, D55 and D56; open question 18; the fourth state | D263 to D272; P-17 | documents | | done, `claude/plan-n01` |
| N-02 | Both gates whole in `MvpPlan.md` section 15: who plays, the build, what is logged, pass, change of course, what is measured and is not a criterion. G1B's debrief questions written for the first time. G0's debrief gains the act-by question and the story's | P-19; D263, D264, D268, D275 | documents | | done, `claude/plan-n02` |
| N-03 | The story's premise chosen by the owner from the candidates in `Game/Story.md` | D274, D275 | the owner | | done, D277; `claude/story-wreck` |
| N-04 | `Game/After-Stage-B.md`: the run goes on; the two aims; the three answers G1B is made to give; raids that recur stay set aside | P-14; D268 | documents | N-03, since the aims carry the story | done, `claude/plan-n04` |
| N-05 | `Build/CheckDesign.py`, reporting only, on the Linux job: numbers, references, no range of decisions in a head. With it, once, the report of the amendment marks | P-18, step 1 | tools | | done, `claude/plan-n05` |
| N-06 | `Design/README.md`: the map, the order of authority, how a decision is recorded, the states, the names. The same write path in `AGENTS.md` section 6 and `CLAUDE.md`. Nine stale sides corrected, D148's statement completed, 14 marks and 41 dead paths mended. The checker then fails the build | P-18, step 2; D269, D270, D273 | documents | N-05 | done, `claude/plan-n06` |
| N-07 | The open list pruned: six entries marked with what answered them; the overhaul's siege and report rules carried into `GameDesign.md` 5 to 7; D152 against D51 recorded as a trade | P-17 | documents | N-01 | done, `claude/plan-n07` |
| N-08 | The pacing model: the crash at `Model.py:888` mended; the classes of a visit printed beside D158's count | P-01; defect | tools | | done, `claude/plan-n08` |
| N-09 | The headless run at Tessaly Reach | P-16; D272 | tools | N-08 | done, `claude/plan-n09` |
| N-10 | D247, D255 and D256 put to the owner, each with its text | D270 | the owner | | done, D278; `claude/story-wreck` |
| N-11 | A scripted-night test of D56's relief, both answers, so that D271's condition on D56 can be read | D56, D271 | tests | | done, D281; `claude/plan-n11-relief-night` |
| N-12 | `Design/Archive/` for what is obsolete and still cited: the old tutorial's design and the UI review of 9 December moved to it, the System Map's spent redesign prompt removed, and a status for every document in `Design/README.md`'s map | D326 | documents | | done, `claude/amazing-lovelace-t5fukv` |
| N-13 | `Overhaul.md` carried whole to topic pages under `Game/`, kept under its numbers, its log rows and citations re-pointed, and the rest archived | D335; D326 | documents | | done, #249 |
| N-14 | The station's plan carried: its sections 2 to 7 and 9 whole to `Game/Station.md`, its brief and order of work archived | D335; D326 | documents | | done, `claude/3dplan-archive-lead` |

## 4. Band C: before G0's build is cut

None of these changes the save. C-14 to C-27 are the base as a station in 3D, which the owner placed before the cut on 15 December (D299); C-12 and C-13 follow them. The order of the rest is the producer's from the review, and C-01 leads because a week logged without it cannot be split afterwards. C-03 and C-05 change one function and go in one after the other.

| Item | What | From | Reaches | Needs | State |
|---|---|---|---|---|---|
| C-01 | The run's log says for every order whether a card or the player began it; `Tools/G0Report` reads that and the answers to "Did you want this visit?" | P-01; D264; D280 | the run's log, tools | | done, on `claude/c01-order-origin` (ADR-038, "The order rows") |
| C-02 | The preview gains a scenario with a held colony and one at day 14; its README's line 60 is corrected; the two shots that stop are mended | P-21; defects | tools | | done, `claude/plan-c02` |
| C-03 | "Next news" counts ships' landings and a founding's first report. The phone's folded bar reads the count and the next news. A ship's tag gives its destination and hour. The expedition says what it lacks | P-03; D50; D286 | screens | C-02 | done, `claude/plan-c03` |
| C-04 | The three hints open on the action they name; the phone's Lab sheet draws every branch | P-13; D283 | screens | | done, `claude/plan-c04` |
| C-05 | Offers in a group of their own, uncounted | P-04; D265; D290 | screens | C-01, C-03 | done, on `claude/plan-c05` |
| C-06 | The siege's card for its whole length, and one for the recovery; the raid in words on the map | P-08; D163; D284 | screens | | done, on `claude/plan-c06` |
| C-07 | A line for a survey's result and for a settler's landing | P-06; D291 | screens | | done, on `claude/plan-c07` |
| C-08 | The raid that never came: a lost contact is not read as inbound (D55 as amended) | defect | the core | before the cut, or not until G1B has closed | done, `claude/plan-c08` |
| C-09 | The threat's sheet says what each answer needs and costs; standing orders have a place at rest | P-12; D289 | screens | | done, on `claude/plan-c09` |
| C-10 | The Lab lists only the items whose rule exists | P-02; D266; D287 | screens | | done, `claude/plan-c10` |
| C-11 | The story's premise at the first sitting, and its one planted line in the words C-06 gives the first inbound raid (`Game/Story.md`, section 6) | D275; D288 | screens, text only | N-03, C-06 | done, `claude/plan-c11` |
| C-12 | The owner's runs, which only the owner can do: the first week on x64 and on the ARM64 tablet; the review of the 3D view; H1 to H9 written into `Playtests/SystemMapHardware.md`; stage B's parts that read "not yet run"; the look on the device and the red's contrast (D207) | `MvpPlan.md:12`, `:13`, `:17`, `:79`; `Archive/UIImprovementReview.md:85`, `:87`; P-21; run sheet: `Playtests/C12-RunSheet.md`; D299 | the owner, hardware | C-14 to C-27: the runs are made once, on the build with the station | moved into G-01, at G0's day 0 (D339) |
| C-14 | The station's spike: a depth buffer, one lit pipeline for triangles, the baked table's layout, and a dark and a lit spire of plain sections. The owner runs it on x64 and on the tablet, and the ADR is written from the measured frame times | D299; `Archive/3DPlan.md` section 8 | the renderer | | built, on `claude/c14-station-lead` (ADR-072); the Shield's figures on x64 measured (RTX 4070), the rest of x64 and the tablet open |
| C-15 | The Blender scripts and the baker: a section for each module and level, the collar, the trusses, four hulls. Renders for the owner's approval | D297 | tools, the baked table | C-14's layout | done, with C-14 (D302; `Tools/StationModels/`) |
| C-16 | The station in the base screen behind the same layout, with callouts for the sites | D296 | screens | C-14, C-15 | done, `claude/c16-station-screen` (D303, D304, D309; ADR-041, ADR-047 amended) |
| C-17 | The states seen on the station, and the Shield's among them | D296; `Game/Station.md` section 3 | screens | C-16, C-21 | done, `claude/c17-station-states` (ADR-047 amended); the tablet's open sheet decided by D311, built as C-24 |
| C-18 | The four hulls at the Dock; a tap sends; leaving and arriving | D296 | screens | C-16, C-22 | done, `claude/c18-dock-ships` (ADR-047 and ADR-051 amended) |
| C-19 | The arrival and the switch, the premise told in it, and the first hint after it, which no longer holds the premise. The run's first save stays byte for byte today's | D298, D309 | screens | C-16, C-22 | done, `claude/c19-arrival` (ADR-073; ADR-041, ADR-042, ADR-047, ADR-050, ADR-052 and ADR-072 amended) |
| C-20 | The handoff from the map to the station, and the other bases | D296; ADR-050 | screens | C-16 | done, `claude/c20-handoff-bases` (ADR-047 and ADR-050 amended; the founding view; pictures in [Mockups/OtherBases](https://github.com/Zwaliebaba/VectorZero/blob/c7a5750be499171e754f780fe4317bb2b46d8039/Design/Mockups/OtherBases)) |
| C-21 | The Shield as a magnetic field's glow: a pass of added light in the mesh pipeline, a rounded capsule in place of the lattice, a slow drift along the field's lines, brighter where struck, redrawn at about 15 frames a second while it is seen; its cost measured on x64 and on the tablet | D305, D306, D310; `Game/Station.md` section 3 | the renderer, the baked table | C-14 | done, `claude/c21-shield-glow` and `claude/c21-shield-look` (ADR-072 amended); its cost on the tablet waits on the owner's run |
| C-22 | The system map's sky behind the station's views: the base screen, the developer bench and the arrival, the stars fixed to the sky by direction so they move as the camera turns and glides, and dimmed while a lit body or the station fills the view | D307; `Game/Station.md` section 6 | screens, the renderer | C-16 | done, `claude/c22-station-sky` (ADR-052 amended) |
| C-23 | One base screen and no bench: the old base screen and its fallback removed, so a station that cannot be read or drawn stops the launch with a message; the developer bench, `--station` and `--station-msaa` removed; the station's pass time added to `--frame-log`'s line; ADR-072's measure rewritten for the base screen, `--frame-log` and PIX | D308; `Game/Station.md` section 7 | screens, the renderer | C-16 | done, `claude/c23-one-base-screen` (ADR-072 amended; whether 4x ships waits on the tablet) |
| C-24 | On a tablet, an open sheet covers the Operations rail, so the station keeps the middle of the screen at its size | D311; `Game/Station.md` section 3 | screens | C-17, C-18 | done, `claude/c24-tablet-sheet` |
| C-25 | Linear light: the 3D passes (the station, the ships, the bodies, the limb and the Shield's glow, on the base screen, in the arrival and on the system map) lit in linear terms and encoded to sRGB on output, with the interface's colours unchanged | D312; `Game/Station.md` section 6 | the renderer | C-19 | done, `claude/c25-linear-light` (ADR-041 and ADR-072 amended); the far discs follow in C-27 |
| C-27 | The far discs in linear light: the system map's planets and Hollin, whose palettes were tuned in display space, re-authored so the disc shader lights them in linear terms; the map's art checks re-baselined, before and after shown to the owner | D312; `Game/Station.md` section 6 | the renderer | C-25 | done, `claude/c27-far-discs` (ADR-041 amended; before and after in [Mockups/FarDiscs](https://github.com/Zwaliebaba/VectorZero/blob/c7a5750be499171e754f780fe4317bb2b46d8039/Design/Mockups/FarDiscs)) |
| C-26 | The base screen's frame from the owner's review: the queue in Construction and Research sections, one word for a state, times to come, timers out of amber, standing orders as a setting, the Shield's callout on its coil, the desktop's plain labels, the title block, and the small points | D313; `UIDesignSystem.md` sections 6.3 and 10 | screens | C-18 | done, `claude/c26-base-frame` |
| C-28 | The models as files: one OBJ a part in `GameData/Models/`, read at every launch by the game's own loader; the scripts retired after seeding the files | D316; ADR-076 | screens | C-15 | done, `claude/c28-model-files` (ADR-072 amended) |
| C-29 | The models as glTF: one `.glb` a part, the surfaces' colours and the attach points read from the files | D317 | screens | C-28 | done, `claude/c29-gltf-models` (ADR-077; ADR-072 and ADR-076 amended) |
| C-32 | The stack from the files: a `Top` empty on every part that stacks and a named socket for every fixed spot inside a module, with every placement at every level proved equal to today's on the seed | D318 | screens | C-29 | done, `claude/c29-gltf-models` (ADR-077 amended) |
| C-30 | The lamps as lights with shadows: point and spot lights from the files, the inverse square, shadows for every light; its cost measured on the tablet and the desktop first | D319 | screens | C-29 | built, `claude/c30-lamp-lights` (ADR-078; ADR-072 and ADR-077 amended); its cost on the tablet and the desktop, the light limit of 8 a part and the seeds' brightness wait on the owner's measure |
| C-31 | Textures: base colour, emission and normal maps from the files; their memory and time measured on the tablet first, and the budget set from it | D320 | screens | C-29 | built, `claude/c31-textures` (ADR-079; ADR-072, ADR-077 and ADR-078 amended); drawn by the game, the screen preview and the Blender pictures; a material's own images and the byte budget by D322, on `claude/c31-material-textures`, so the owner's models load; the budget waits on the owner's measure |
| C-33 | The star's shadows: one view from the star over the station's bounds, in the station's frame, remade as the star's direction moves in it; its cost added to the owner's measure and its ADR written from those figures | D321 | screens | C-31 | built, `claude/c33-star-shadows` (ADR-080; ADR-078 amended): one 2048² map from the star, PCSS by the 0.062° disc, remade by a drag, a layout change or a moving ship and never at rest or in a glide; drawn by the game, the screen preview and the Blender pictures; its cost and the choice between a 4096² map and two fixed maps wait on the owner's measure |
| C-34 | The wheel zooms the system map out about the cursor as well as in, a notch out to the widest centring the full system, and a view zoomed out keeps following its group | D323 | map | — | done, `claude/c34-wheel-zoom` (ADR-049 amended): a wheel out and back, settled or flicked, returns to the start; a wide view keeps its group |
| C-35 | The start: a dark window from the moment it opens, a timeline of every step to the first Present, and the station loaded on its own thread in parallel, bit for bit as before; a resumed run caught up on a thread of its own beside it | — | client | — | done, `claude/c35-startup` (ADR-081): first Present 9,313 → 2,357 ms in Debug and 1,529 → 458 ms in Release on CI's WARP; a week away 3,742 → 2,494 ms in Debug and 509 → 305 ms in Release |
| C-36 | The braking burn in the arrival: the ship still comes in tail first, on a course its engine and thrusters can fly, and what of its nuclear thermal engine gives light is drawn as physics gives it, the core's face white-hot through the throat, cooling after the cut-off | D327; D193 | screens | C-19 | done, `claude/c36-braking-burn` (ADR-073 amended): from 576.875 m at 105.125 m/s, 10 s at 10 m/s² to 5.125 m/s, then 10 s at 0.5125 m/s² on the thrusters, the turn-over in its first 6 s; the bell never nearer Command than docked; the core's face white through the throat, cooling at 83 K/s from the cut-off; the camera at the station, a crane move from behind it to beside the lock, on a phone to 400 m to the side by the turn-over's middle, turning no faster than 36°/s; the crane move gives way to C-39's cuts |
| C-37 | Sound: XAudio2 and X3DAudio, WAV files from `GameData/Audio`, the background from the launch and the arrival's engine heard from where it burns | D328; D193 | client, screens | — | done, #234 (ADR-082): one engine thread for every XAudio2 call, silent without a device; placeholders until the owner's files; the engine -13.8 dB at the burn's start to whole from 10.5 s; compiled by MSVC on x64 and ARM64 and its tests pass in CI; the first listen and its cost on the devices wait on the owner |
| C-38 | The sounds after the first: interface, report and alert cues played plain; a Settings page, opened by a gear on the top bar, with a music volume, an effects volume and a mute kept between launches; the game quiet when it loses the player's attention | D329, D332, D337; D328 | client, screens | C-37 | done, #247 (ADR-082 amended): `Settings.txt` by the device, never in a run; the buses at (percent / 100)², −12 dB at the middle; the gear 6.2 mm drawn on the preview's phone, its target 1.4 mm over the map tab's, nothing off the bar; all sound out over 500 ms and the engine stopped without the player; six cues, one interface cue and one arrival a frame, one cue for all that arrived while away; the first listen, the cues' cost, Segoe's width and sleep on the tablet wait on the owner's run |
| C-39 | The arrival as a film of about two minutes, in cuts on one true course: Hollin, a dark ship of the first expedition across its face, the station ahead, the core warming close on the bell, the burn, the docking, the ember in the bell, then the lights; the premise as three lines; the wreck in the film alone; the music entering at the lights | D330, D333, D334; D193, D327, D328 | screens, client | C-36, C-37 | done, #245 (ADR-073 and ADR-082 amended): 86 s of coast from 9,617.625 m at 105.125 m/s, then D327's course unchanged, and 13 s at the lock, the control at 120.2 s; eight shots in hard cuts, then the draw-back; the core warming at 83 K/s close on the bell before the burn; the wreck, a dark survey ship, across Hollin in 5.00 s and in no other frame; the music from the run's start |
| C-40 | The arrival's thrusters, vents and docking heard from where they are, on the film's course, and the placed world events | D329; D330 | client, screens | C-38, C-39 | done, #251 (ADR-082 amended): the thrusters from the cut-off to docking, the vents with the core's heat to cold, the clamps at the lock, all placed; a ship leaving and arriving at its berth and the Shield struck, placed on the Outpost tab; seven placeholder files; the level and place of each, and the world events' list, wait on the owner at G0's day 0 (D339) |
| C-41 | An opportunity taken whose outcome is still pending is counted as a thing in flight, so the first session's "three things in flight" (D50) reads it | ADR-038, "Not done"; D50 | the run's log, tools | | done, #253 (ADR-038): a derelict taken whose answer is on its way and a trader's ship flying are things in flight in `Milestones.csv`'s first session |
| C-42 | The run's log says when a colony's governor is replaced, not only that the ship arrived | ADR-064, "Not done here"; SB.12 | the run's log | | done, #253 (ADR-064): `Events.log` writes `governor-replaced` after the ship's arrival; the save unchanged with or without the recorder |
| C-43 | The colony is in the seat's brief: its region has a name in `Choices.csv`, where today only its body names it | ADR-055, "Not done here"; SB.12 | the run's log | | done, #253 (ADR-055): the colony enters the seat's brief once its outpost is heard, named by its body, with the chartered temperament's preset; `Choices.csv`, the cards and the system screen read its name; nothing saved |
| C-44 | The arrival film's polish, on the owner's brief: the film ends on a cut to the whole station in place of the draw-back; the cut behind Command keeps the eye; the station ahead seen past the ship; the wreck larger and alone; the thrusters' two pushes; the core's flow heard as it warms; the station waking in order. With it the owner's words: StarWatch named in the premise's second line, and the charter's line over the one control | D351, D352, D353; D330, D333, D193 | screens, client | C-39, C-40 | done, #255 and #258 (ADR-073 and ADR-082 amended): the last cut at 121.7 s and the control whole at 123.8 s, the camera still from the cut on; a 9° lens at the cut behind Command, 36° before the burn; the chase camera 320 to 460 m behind the ship; the wreck 101 × 87 px on the phone, its line gone 0.65 s before it reaches the disc; `CoreFlow.wav`, a placeholder, from 54.7 s; the waking in 6.5 s; the premise 31 words, its second line broken at its comma (D353, #258), and "Your charter: restore the outpost." on a plate of the control's width; the hints say "the governor's charter"; the readings confirmed by the owner (D351), and the look, the sound and how the charter's line is drawn (D353) wait on G0's day 0 (D339) |
| C-45 | The arrival's camera operated in every shot, on the owner's report of the film on Windows: one authored move a shot, eased from rest to rest, and a late follow where the camera follows the ship; the course, the cuts and the ship's pace kept | D354; D330, D351, D193 | screens, client | C-44 | done, #262 (ADR-073 and ADR-082 amended): a 9° pan on the stars; 330 to 270 m over the nose; the wreck's lens 8.26° to 7°; the chase camera eased, 9.6 m/s at most; the bell's shots 34 to 27 m and 9° to 14° off the axis, and back; the look behind Command 250 ms late, the ship 2.0 to 2.8 % of the frame's height ahead at the most; the side shot 240 to 205 m and 9° round the docking, at rest 0.8 s after it; 66 arrival tests; each move is the leader's reading, for the owner to see on a GPU, and the engine's look is C-46's |
| C-46 | The arrival's engine seen, on the owner's report of the film on Windows: the core's face with a hotter middle, a cooler rim and its fuel assemblies; its light on the inside of the bell; and a faint plume while the engine burns, the second stated exception to D193 | D355; D327, D193, D328 | client, screens, the models' tools | C-45 | done, #263 (ADR-073 amended; ADR-072 and ADR-078 noted): the face's structure seen from 65.2 to 79.6 s and from 104.8 to 119.2 s, white between; one light of six shadow views on the bell from 66.2 to 118.2 s, reaching 6 m, the station 7.39 m off at the nearest; the plume 60 m of grains cooling from 2,700 K, 142, 108 and 64 levels at the bell from the side, seen from the side for 1.7 s; `Plume.glb`, part 27; 70 arrival tests; on CI's WARP the game's pass draws the face within 0.047 levels of the preview's and the plume within 0.315; the coolers, the reach and the plume's amount are the leader's readings; nothing has run on a GPU, and the light's and the plume's cost there is unmeasured |
| C-47 | The models review's first group, on the owner's answers to it: an unlit lamp a dark lens; the lit rooms and the depth drawn first, each behind a developer's switch; a ship's berth chosen so that no hull crosses another; the free site and the build frame rebuilt; the seat's ship's bell turned at 64 sides and its tanks at 32; the raiders at 750 m, dark, with pale faces; `truss` darker and the accent off the Trader and the Raider; the faces inside the parts' own solids taken out of the files; the mirrored lettering turned to read; a Depot's tiers at no turn | D357, D358, D359, D360; `Reviews/2026-12-18-Models` | client, screens, tools | C-45 | done, #268 (ADR-047, ADR-072 and ADR-073 amended): the dark lens as shipped, the lit rooms and the depth first each behind a developer's switch; 14,565 triangles and 5,749 vertices out of 23 files, which leaves 89,025 of the 100,000 vertices; 228 lettered triangles turned in 13 files. Checked in the software preview and by the models' checker. CI built it on Windows on the pull request's head `203d9c0`, all green (run 50357209631), and again on main at `2a5c8a7` (run 50358444309): Debug|x64 with its shaders, 1,266 tests over its three legs, the application's smoke test and clang-tidy, and Debug|ARM64, its first build there; on CI's WARP the lit rooms draw within 0.701 levels of the preview's. Nothing has run on a GPU or a device, and every picture it was judged by is the software preview's. Not in it: the device's measures of the three switches, bloom, and the rest of the review's backlog: the hull's rebuild, the radiators' colour, the stronger accent and the bell's chamber, which wait for the owner's choice on the pictures sent; the bell's dark ribbed wall, which is C-48; the Lab's booms; one socket for the spine; lamps in housings; the hull family; the Shipyard; lit glass on the hulls; the rest of Command's lock face |
| C-48 | The seat's ship's bell's inner wall dark and ribbed, on the owner's word on the picture of the two walls | D362; D357, D355 | the models' tools | C-47 | done, #272 (ADR-073 amended): the wall of `SeatShip.glb` laid again in `panel` on the ribbed tile by `Edits/SeatShipBellWall.py`, 32 ribs, no vertex moved, so `Exhaust.glb` and `Plume.glb` are unchanged; near the throat at 74 s it stands at (99, 59, 29) where the wall in `truss` stood at (253, 156, 83), and it is white under the burn's light but for the grooves toward the lip. Checked by the models' checker and in the software preview at 64, 70, 72 and 74 s. Nothing has run on a GPU. Not in it: the chamber behind the throat |
| C-49 | Patterned tiles back on the free site and the build frame, which their rebuilds had left on the plain tile, by the owner's word | D363; D357 | the models' tools | C-47 | done, #273 (ADR-047 amended): `Edits/Decals.py` laid 6 access panels and 18 clamps on the spine of `Collar.glb` and 16 access panels and 16 grilles up the lamp housings of `BuildFrame.glb`, each the top of a block 0.25 m proud, as the seed's are; 79.4 m2 and 51.8 m2 on a patterned tile, and 90,089 of the 100,000 vertices. Checked by the models' checker and in the software preview's `base-start` and `base-building` frames, where a tile is 13 pixels across on the tablet. Nothing has run on a GPU. Where each tile stands is the leader's reading |
| C-50 | Plating drawn by the shader on `hull` and `panel` faces of the plain tile, at every launch, by the owner's word | D365; D360 | the renderer, the preview | C-47 | done, #274 (ADR-072 amended): `MeshPS.hlsl`'s `Plating` and its mirror in `Render.py`, plates 2.4 m by 1.2 m with a groove and a value each; 0.38% and 1.38% of the frame changed at 20 s and 64 s of the arrival and 0.21% of the base view, in the software preview. Not compiled where it was made, and nothing has run on a GPU. Not in it: a switch, the groove's tilt, the tablet's cost |
| C-13 | The cut: the build G0 is played on is fixed, SB.2's fixture is written by it, and a newcomer is found | `MvpPlan.md:14`, `:15`; D142, D237 | the build | all of band C's code; G0's day 0 and its fixes, then a newcomer found (D339) | open |

**The floor.** If the cut cannot wait for all of band C, five items carry most of what the review found: N-02, C-01, C-03, C-04 and C-05. C-06 comes next, because D172 tunes the siege from the logs of players who were besieged, and they should be reading a labelled screen.

## 5. Band G: the gates

Nothing goes into the build between G0's first day and G1B's close.

**Decided (D339). The owner's runs are made at G0,** by the owner's choice of 18 December 2026: band C's code is finished first, and C-12's runs and measures are taken at G0, on band C's finished build, as part of G-01, not as a step of band C. The figures C-14, C-30, C-31 and C-33 wait on go into the build at their present values until then.

**Decided (D339). The owner's own sitting is G0's day 0,** on x64 and on the tablet, before the newcomer plays, by the owner's confirmation of 18 December 2026 of the leader's reading. What it finds may still go into the build, and a fix that changes the first week's save means SB.2's fixture is written again. The newcomer is found after day 0, and the build is cut, C-13, once day 0's fixes are in and a newcomer is found. G0's first day, from which nothing goes in, is the newcomer's.

| Item | What | Read for | State |
|---|---|---|---|
| G-01 | G0: week 1, the owner and at least one newcomer on the hints alone; the owner's runs of C-12 first, on day 0 (D339) | Its pass and change of course (`MvpPlan.md:168`); the lines of D264; C-12's measures | open |
| G-02 | G0's debrief | Q-12, the hints after the first sitting (D252); whether the tutorial comes next (D174); "what did you want to find out?"; the siege's tuning (D172); SB.1's retune | open |
| G-03 | G1B: the same run to day 28 | Its pass; D158; who was away between day 24 and day 26 (D267); whether the freighter earned its place; the three answers for the aim | open |
| G-04 | G1B's close | The owner answers Q-13 to Q-20 and the story's open points. Bands A and S are then put in order on the answers | open |

## 6. Band A: after G1B

The first build after the gates. Its order is settled at G-04; the dependencies are fixed.

| Item | What | From | Reaches | Needs | State |
|---|---|---|---|---|---|
| A-01 | A governor takes a request for Defences left unanswered for twelve hours, and reports it "answered by your governor: keep or change" | P-10; D267 | the core, the save | G-03's logs | open |
| A-02 | A record the client keeps beside the save, with its ADR | Q-15; `Archive/UIImprovementReview.md:90` | a new file format | Q-15 | open |
| A-03 | What changed since the last visit: an hour on each line, "Since Wed 19:20", one line on arrival, a mark lit once | P-05 | screens | A-02 | open |
| A-04 | The chronicle, as one page | P-15; D48 | screens | A-02 | open |
| A-05 | The story's discoveries: the rule of a discovery, the first set written, leads drawn on the map | D274 | screens; the core if a lead is an order | A-04, N-03 | open |
| A-06 | The offers that do nothing leave the stream, or become the leads of A-05 | P-02; D266 | the core | G-04 | open |
| A-07 | Cradle keeps a day; a level drawn as a shape only if that is not enough. With it, whether the day side shows growth | P-07, P-09; `Archive/UIImprovementReview.md:99` | screens | Q-16; after C-12 | open |
| A-08 | What fought in a raid, told; a contact drawn on the Outpost | P-06, P-08 | the save | Q-17 | open |
| A-09 | The phone's Operations as a sheet behind its bar; the ships panel folded when it says only "NONE" | F2-21; `Archive/UIImprovementReview.md:88` | screens | Q-18; C-03 | open |
| A-10 | The pass on art direction, with mockups for the owner | D173; D301 | screens | | closed by the owner (D301): the art direction is the design system of 9 December and the station |
| A-11 | The log moves to `Design/DecisionLog.md` with a State and a Home for every row | P-18, step 4; D295 | documents | N-06 | done: the move (D295); the State as D300 has it, what stands in the files and the rest in `Log/Retired.md`; a Home for every standing row, which `Build/CheckDesign.py` holds |
| A-12 | The pages for governors and colonies, and for economy and supply | P-20 | documents | A-11 | open |
| A-13 | A warning before a store fills; staffing shown where it binds; the hint folded into the first decision | `Archive/UIImprovementReview.md:97`, `:98`, `:100` | the core for the first; screens | Q-12 for the third | open |
| A-14 | A headless run of an adversarial raid plan | D271 | tools | N-08 | open |
| A-15 | A situation report says why each situation ended: arrived, turned away, identified, lost. A raid whose raider arrived then stays open until its siege or its settlement's report is heard | D293 | the save and the wire, with an ADR | G-04 | open |
| A-16 | The rules `Interface.md` still holds carried to a live page, and the document then archived. `UIDesignSystem.md` points to its principles, its words and term table, and its size classes and frame; D218 and D235 name it as their Home; the code cites its Briefing, its kit and its model besides. Which of those bind is settled with the owner as the page is written | D326 | documents | | done, #252 (D335, D341): the binding rules in `UIDesignSystem.md` and `Game/Words.md`, the rest in `Archive/Interface.md`, and the Desk's dead code removed |
| A-17 | Escort gated on the Convoy escort research, as D149 has it, for an empire that keeps a research record; an empire with none escorts freely (D340) | ADR-057, "Not done here"; D149, D340 | the core | | open |
| A-18 | `--raid-plan <path>` and its parser, so a raid plan written by `FormatRaidPlan` can be run again | ADR-014; ADR-016, "Not done here"; S6.2 | tools | | open |
| A-19 | MapSubject's framing rules (`FramingHolds`, `NarrowestFramingHolding`) checked for what reaches them, and removed if only the workbench's framing screen does, since `Game/System-Map.md` 2.19 has no framings | A-16; D341 | screens | | open |

## 7. Band S: the stage after B

Designed after G-04, on pages under `Design/Game/` (D273), with its gate written before it is built, as G0's and G1B's were. The producer's estimate for a stage of this size is ten to fifteen pull requests.

| Item | What | From | Needs | State |
|---|---|---|---|---|
| S-01 | The aim, and the gate that tests it. The aim pays the story's promise that the raiders come back stronger (`Game/Story-Arc.md`, section 6) | Q-13; D268, D345 | G-04, N-09 | open |
| S-02 | The first operation a player drafts: an aim, a force and thrust, an end, dated expectations | D40, D271 | S-01 | open |
| S-03 | A row on the send sheet for each thrust researched; the Drive branch returns to the Lab with its rule | P-11; Q-19; D266 | S-01 | open |
| S-04 | The story's further rings: the raiders' base and Tessaly Reach, as `Game/Story-Arc.md` section 4 proposes them | D274, D344, D346 | S-01, A-05 | open |
| S-05 | A figure for "attendance does not pay" and for absence, printed by the model | Q-14 | N-08 | open |
| S-06 | Quiet hours, and then whether the game may send one notice | P-22; Q-20 | | open |
| S-07 | What stage B left out by decision, weighed again: several colonies (D143), upkeep (D161), the escort (D149) | F2-14 | S-01 | open |

## 8. The decisions still to come

| When | Question | What waits for it |
|---|---|---|
| G0's debrief | Q-12, the hints; and whether the tutorial comes next (D174) | A-13 |
| G1B's close | Q-13, the aim and its gate | S-01 to S-04, S-07 |
| G1B's close | Q-14, the figures for D121 and for absence | S-05 |
| G1B's close | Q-15, the record beside the save | A-02 to A-05 |
| G1B's close | Q-16, Cradle's day; Q-17, a contact on the Outpost; Q-18, the phone's Outpost | A-07, A-08, A-09 |
| G1B's close | Whether the hollow offers leave the stream or become leads | A-06 |
| G1B's close | The story's open points (`Game/Story.md`, section 9; `Game/Story-Arc.md`, section 10) | A-05, S-04 |
| The stage after B | Q-19, thrust; Q-20, a notice | S-03, S-06 |

The questions are set out, with their options, in [Reviews/2026-12-14/OwnerDecisionBacklog.md](Reviews/2026-12-14/OwnerDecisionBacklog.md).

## 9. What is not in the plan

Set aside after the review's challenge, each with its reason in the review's table of what is not recommended: an offer as a place a ship is sent to for goods, because it pays presence; a time-lapse of the absence; raids that recur on a schedule; a standing hint for idle hands; the seven research items shown as "not yet"; a survey as a licence to found; question 18 closed without a measure.

Left where they are, with no date: the developer's base view (`Archive/UIImprovementReview.md:89`), a second theme (`Archive/UIImprovementReview.md:91`), and the glossary. The archive is made (N-12, D326).
