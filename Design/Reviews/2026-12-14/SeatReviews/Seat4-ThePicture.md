# Seat 4: the picture

Design review of 14 December 2026. A review, not a decision. Labels: **Measured**, **Documented**, **Recalled**, **Judged**; nothing here rests on a Recalled claim. Pictures are cited by name; mine are in `/tmp/claude-0/s/316927279272/scratchpad/seat4/`, the leader's in the review's scratch `shots/` and `series/`. Sketches lie beside this file and say "SKETCH" inside.

## 1. What was read and run, and what was not

**Read in full:** `UIDesignSystem.md`, `UIImprovementReview.md`, ADR-047, ADR-066, the brief, `Tools/ScreenPreview/README.md`. **Read in part:** `Overhaul.md` 2.4, 2.13, 2.15 to 2.18, and 2.19 except lines 1442-1638 and 1923-2224; `GameDesign.md:17-51`; both decision ledgers (D80-D109, D131-D144, D170-D262); the pacing model's `StageA-Checks.txt`, `StageB-Checks.txt` and one visit list. **Code read for what is drawn:** `GameApp/SystemScreen.cpp`, `SystemView.cpp`, `MapTransit.*`, `BaseFeed.cpp`, `EventRail.cpp`, `OutpostCues.cpp`, `NeuronClient/DesignTokens.h`.

**Opened:** 17 of the leader's shots and series stills; mockups `D200/1`, `D200/3`, `D200/4` and `Overhaul/far-colony-phone`.

**Run:** the leader's preview driver, unchanged, for 15 further stills and 7 text dumps; pixel differences with PIL (a pixel differs when any channel moves more than 8 of 255).

**One correction for the leader.** The "idle base" and "played base" series were shot on `base-run`. That is the developer's bare base view, not the player's screen. Documented: the client shows `m_systemScreen` (`GameApp/Client.cpp:420-429`); the bare view keeps the old circles (ADR-047 line 127; `UIImprovementReview.md:89`); the README still says `base-run` is what "the default launch opens on" (`Tools/ScreenPreview/README.md:60`). I re-shot the Outpost tab on `system-run`. The leader's map series is the player's screen.

**Not read or run:** ADR-040, 041, 043, 045 and 048 to 052 in full (known through 2.17 to 2.19); `Interface.md`; the `UIReview` mockups; `far-colony-tablet`. No GPU and no device: every picture is a still of a software preview in Inter. **Motion is judged from the documents and the code's tokens, never seen.** No still shows a held far colony (searched `Driver.cpp` and `Shoot.py` for "colony": `Driver.cpp:895`, "The first week has no colony"). A Shipyard building a ship, and a ship's own sheet, were not opened. No stills past day 7.

## 2. The premises

**Premise 3, not yet interesting enough to look at: true of the Outpost, not shown for the map.**
- Measured: on the phone's Outpost tab, idle run, the body's area (box 0,320,780,885) is identical at day 1 19:01, day 3 19:00, day 5 10:40 under siege and day 7 19:00: 0 of 440,700 pixels differ (`p-system-outpost`, `p-s4-outpost-idle-d3-1900`, `-d5-1040`, `-d7-1900`). With one Depot built, day 3 and day 7 are again identical, and differ from an unplayed day 1 by 2.8% (12,417 pixels: the Depot's mark).
- Measured: the map's area (0,520,780,1500) differs from day 1 by 51.0% on day 2 08:00, 77.3% on day 3, 76.3% on day 7 (`p-idle-map-d1-1901`, `p-idle-map-d7-1900`): the moons move.
- Documented: the game opens on the Outpost until a far colony is held (D91, D249). So the screen that fails the first test is the one seen for the first weeks.
- Judged: the map's stills pass tests 1 and 2. Test 3, "visible as happening", fails on both tabs (findings 2, 3). A hardware pass could change the map's verdict either way.

**Premise 1, dull during and between visits: supported from the look's side, for the keen player.** Measured: the model's keen balanced player has 20 empty visits of 49 in week 2 (`Pacing/StageB-Checks.txt:52`). Its empty visits fall, for instance, at day 1 22:00, day 2 12:00 and day 2 22:00 (`Pacing/StageA-Visits-keen-balanced.txt:3`, `:6`, `:10`). Judged: on such a visit the Outpost's world differs from the last one by a build's ring at most; the ship that is out, the research and whatever is coming are not on it (findings 3, 9), and with nothing queued the rail says "Nothing is due". The busy player has no empty visit (`:54`); for them I could not test it.

**Premise 2, more interaction is what it lacks: evidence against.** Measured: a ship two hours from landing, a siege and nine hours of research are all in the rules and none is drawn as happening (findings 2, 3, 9). Judged: what is missing on the screen is consequence and something to expect. More taps would not draw them. A playtest where S1 to S5 exist and players still ask for things to do would change this.

**Premise 4, incomplete in ways that matter now: true in three places.** The far colony's picture exists in no tool (finding 7); 2.19's ship tags are decided and unbuilt (finding 3); every result cell of `Design/Playtests/SystemMapHardware.md` H1 to H9 is empty (finding 8).

**Premise 5, the documents: partly.** Measured: `UIDesignSystem.md` holds; its four motion tokens equal `DesignTokens.h`. But the look is spread over it, `UIImprovementReview.md`, five sections of `Overhaul.md` and about ten ADRs, and one stale README line sent this review's own series to the wrong screen.

## 3. Findings

**What the rules hold and the screen does not draw.**
- *Things in flight:* a ship's destination and landing hour; a trader's errand.
- *News in transit:* an order going out is drawn as a dashed line and a dot at light speed (`SystemView.cpp:2079-2095`); a report coming home is not (`MapTransit.cpp`: the dot waits at the destination).
- *The age of what is seen:* drawn in words on cards ("Seen 8 h 59 min ago", `d-idle-map-d3-1900`) and by fading for a far colony (ADR-066), which no tool shows.
- *Work under way:* a build has a ring on its site; research has none.
- *What happened while away:* nothing on the world.

1. **The opening screen's world is the same picture on every visit.** *Unlisted* as to time; *listed open* as to growth (`UIImprovementReview.md:36`, `:99`). Now. Questions 3, 4. Measured: 0 pixels (section 2). It is the same for any player on any visit since which nothing was built. Documented cause: the body is lit "as the map lights it", "seen through the map's tilt and turn" (`SystemScreen.cpp:146-151`); no turn of Cradle is modelled, and Hollin moves 0.27° round Valen in seven days (7 / 9,204 × 360). So the light answers to the camera, not the clock. Measured: turning the map by 98° and going back changes 33.2% of the body's area in the same minute, and moves the night and its lamps with it (`p-s4-outpost-turned`). Judged: lamps that the camera can put out sit badly with principle 2.
2. **The raid has no picture.** *Unlisted.* Now. Questions 1, 3. Measured: at day 5 10:40 the Outpost's world is day 1's and reads LIVE; the only sign is the card (`t-s4-outpost-d5-1040`). On the map the raider is a red disc over Cradle with no text; Cradle's tag still reads "home base · live" (`p-s4-map-d5-1040`, `crop-siege-map`). Red stands alone there, against principle 3 (`UIDesignSystem.md:22`). After the raid a lost Shield reads "Shield · not built", as if never built (my dump `x-played-d5-1900`; the ring in `p-played-base-d3-1900` against `p-played-base-d5-1900`), and two days on the contact still reads "could already have reached Cradle" (`d-idle-map-d7-1900`).
3. **Things in flight are mute, and the rail says nothing is due.** *Listed open* for the tags (`Overhaul.md:1392`, `:1403`; `:1430` puts "an own ship arriving or in flight" third); *unlisted* for the rail. Now. Questions 3, 4. Measured: 90 minutes into a 3.5-hour flight to Veil the ship is an untagged square; the stills' draw lists, searched as text, hold neither its name nor "23:06"; the rail reads "NEXT NEWS: Nothing is due" (`t-s4-map-flight`, `p-s4-map-flight`). The trader is an untagged disc (`t-system-trader`). Where the tag fits its line is "your ship" (`SystemView.cpp:1277`). On the phone the ships strip overprints itself (`p-s4-outpost-flight`).
4. **On a phone, growth is not drawn.** *Listed open* (`UIImprovementReview.md:99`). Now. Question 3. Measured: the phone's draw lists hold no "LV"; tablet and desktop print "Mine LV 1". Documented: labels leave the phone's world (`UIDesignSystem.md:268`); night lights show level, two a level (`:221`), but the Mine stands in unending day (`p-system-outpost`). Measured in the pacing model: a played seat holds 13 to 19 module levels after 3 days and 46 to 54 after 14 (`Pacing/StageA-Checks.txt:85-94`). Judged: the phone's world shows none of that, so day 3 and day 14 differ only by which sites are filled.
5. **Nothing marks what changed while the player was away.** *Listed open* in part (`UIImprovementReview.md:90`; G2's dropped "catch-up is read in under ten minutes", `Overhaul.md:819`). Now. Questions 3, 4. Documented: cards there on the first frame are not new; the memory dies on restart (ADR-047 lines 98, 163). A finish is dated by the report that revealed it (`BaseFeed.cpp:149`). Measured in the preview: "Depot 1 finished" reads 20:16 for a 19:22 finish, and "Day 5 09:42" two days later (dumps `x-played-d1-2101`, `x-played-d7-1900`). That may be the preview's stepping; the hosted run should be checked.
6. **The phone gives the world a third of the screen.** *Outdated* against "The world takes the screen" (`UIDesignSystem.md:266`). Now. Questions 3, 5. Measured: about 565 of 1,688 rows (33%); 435 (26%) with a job queued (`p-s4-outpost-played-d1-1903`).
7. **The far colony's picture cannot be looked at.** *Unlisted.* Now, since it is before G1B. Questions 1, 3, 5. Documented: fading by lateness is decided (D250, ADR-066) and drawn in a mockup (`far-colony-phone`). No preview scenario holds a colony. The picture that changes the opening screen (D249) has been seen by nobody.
8. **Nobody has seen it move.** *Listed open* (`UIImprovementReview.md:85`; `Overhaul.md:1353-1357`). Now. Questions 3, 5. Measured: H1 to H9 empty. Judged from tokens: the pulse runs at four frames a second for 60 s after input (`SystemScreen.h:28-29`); at rest a docked ship jumps 240° at each minute's redraw (60 / 90 × 360; `OutpostCues.cpp:297-304`).
9. **Research under way is not on the world.** *Unlisted.* Now. Question 3. Measured: nine hours of research is a row in the queue; the Lab's mark has no ring (`p-s4-system-lab`).
10. **News in transit is not drawn; orders are.** *Unlisted.* Next. Questions 1, 3. Measured: Marrow is 5 light-minutes (`p-idle-map-d1-1901`), Tessaly Reach 4 h 49 min (`t-s4-map-flight`). Judged: statement 1 is visible one way only.

## 4. Solutions

**The motion rules weighed first** (principles 2 and 5, section 3; `UIDesignSystem.md:21`, `:24`, `:76-79`).
- *What they buy.* Truth: a light that moved means something moved, which is statement 3 for the eye. An idle screen: one redraw a sim minute at rest (`SystemScreen.cpp:532-537`). Calm: nothing asks for attention the rules do not ask for, which is statement 4. And a still is the whole truth of the screen at rest, so a software preview can hold the look.
- *What they cost.* At rest the game is a still. "Visible as happening" cannot come from animation; it must come from state that reads as under way.
- *Inside them, before any trade:* the world's own clock (S1), state as shape (S2, S4), flights with hours (S3), marks for what changed (S5), one flash a change. **The frame rate that matters here is one frame a visit.** All five proposals stay inside the rules.
- *What would need a named trade:* an ambient loop (principle 5), or a time-lapse of the absence (statement 3, unless labelled as past). I recommend neither now. The docked ships' 90-second turn already is such a loop (question 4).

### S1. Cradle keeps a day (finding 1)

Options: **(a)** do nothing; **(b)** smallest: light the Outpost's body by Cradle's own turn, one turn in its 6.46-day orbit (D195), and no longer by the map's camera; **(c)** (b) plus day-side structures by level, which is art (`UIImprovementReview.md:99`). **Recommended: (b).** Sketch: `Seat4-Sketch-CradlesDay.svg`.

- *How it plays.* Monday 19:01: sun from the left, the Mine in day, the Ice works at dusk with two lamps. Tuesday 08:00: the line has moved 30° (13 h × 2.32°/h) and the lamps are out. Wednesday 19:00: 111°, full day. Friday 19:00: 223°, night over all three sites, each lit by its lamps. Sunday 19:00: 334°. The night lights already built now show every site's level for about half of each 6.46 days.
- *Statements.* 1, 2: untouched. 3: the light is computed from the run's clock, as the moons' places are; a far outpost should be lit for the hour of its report. 4: no deadline; neither pull nor pressure, only visible time. 5: **the trade to name.** It adds a fact that creates no decision. It should enter as a fact of the world, like the orbit, not as a rule. Principle 2: drawn from the clock and the orbit. Principle 5: no loop; 0.04° a minute at rest.
- *Cost.* One PR, one owner's decision (question 1), a log entry and a line in `UIDesignSystem.md` 7. It reaches one screen and the handoff of 2.19, where the Outpost's light equals the map's today. No rules, save, wire or art.
- *Test.* The same pixel difference: today 0 of 440,700; passing is over 10% between visits 13 hours apart, and a reader who puts four stills of an idle week in order.

### S2. The raid, drawn (finding 2)

Options: **(a)** do nothing; **(b)** smallest, words only: the map's red disc gets its tag by 2.19's own order, Cradle's tag reads "under siege since Fri 09:42", a lost module reads "lost Fri 09:42", and a spent contact's line is retired; **(c)** (b) plus the raider's mark, with words, in the Outpost's ring where docked ships ride. **Recommended: (b) first, then (c).** Sketch: `Seat4-Sketch-SiegeOnTheWorld.svg`.

- *How it plays.* Wednesday 10:04 the contact is sighted; its tag reads "in sight · could reach Cradle Day 4 20:45" (this exists, `d-idle-map-d3-1900`). Friday 09:42 it arrives (the hour the played run's log gives). At 10:40 the Outpost shows a triangle in the ring, "CONTACT 1 · AT CRADLE, arrived Fri 09:42", beside the existing card "Change by Day 5 10:42". A player who built Shield 1 and returns at 19:00 sees its site dashed and marked "lost Fri 09:42".
- *Statements.* 1: untouched. 2: the lost mark names an outcome the log traces to standing orders. 3: the mark carries its hour; at a far colony it would carry the report's age. 4: the card's deadline is pressure and exists today; this adds none. 5: no rule. Principles 2, 3, 5: from the report; a shape and a word with the red; still.
- *Cost.* Two PRs; one owner's decision, since the Outpost "shows its body alone (D179)" (`Overhaul.md:1048`); a line in 2.19's M44. No rules, no save. Wire only if the report does not say which level was lost; the raid's card already carries its end (`GameApp/RaidRail.cpp:103`).
- *Test.* The draw lists at day 5 10:40 hold the contact's name and hour on both tabs (today: none on the map). A reader shown `t-s4-outpost-d5-1040` with the card covered says Cradle is under attack.

### S3. Flights that say where and when (findings 3, 10)

Options: **(a)** do nothing; **(b)** smallest: the ship's line becomes "to Veil · lands 23:06", it takes its decided place in the tag order, and its landing feeds the rail's next news; **(c)** (b) plus the destination's line "survey due 23:06", a trader's tag, the phone's strip mended and, at stage B, a report in transit drawn as an order is. **Recommended: (b) now, (c) by stage B.** Sketch: `Seat4-Sketch-FlightsThatSayWhen.svg`.

- *How it plays.* Monday 19:36 the player sends the survey ship. At 21:06 the map shows a square on a course line tagged "SURVEY SHIP, to Veil · lands 23:06", and the rail reads "Survey ship lands at Veil, 23:06, in 2 h". Tuesday 08:00 Veil's tag reads "surveyed Mon 23:06", marked new.
- *Statements.* 1: strengthened; distance reads as an hour. 3: "not yet confirmed" and "not heard since" stay and outrank the landing line. 4: **pull**: an hour to come back for, and nothing lost by missing it. 2, 5: untouched.
- *Cost.* One PR for (b), one for (c). No owner's decision: 2.19 decided it. It reaches the map, the rail and the phone's strip. No rules, save, wire or art.
- *Test.* The draw list of `t-s4-map-flight` holds "SURVEY SHIP" and "23:06" (today neither). 2.19's own question, "Where are my ships going, and when do they land?", is answered by a reader within 30 seconds.

### S4. Level as a shape (finding 4)

Options: **(a)** do nothing; **(b)** smallest: one notch a level under each mark, on every size (drawn in `Seat4-Sketch-CradlesDay.svg`); **(c)** structures by level on the day side. **Recommended: (b).**

- *How it plays.* Monday 19:01: three sites, one notch each. Thursday 19:00, three days in: 13 to 19 notches in the model's runs. Monday of week 3: 46 to 54 across the seat's outposts. Day 3 and day 14 differ at a glance on a phone.
- *Statements.* 1 to 5: none touched; no return mechanism. Principle 2: from level. Principle 3: a shape. "Labels leave the world" holds: a notch is not a label.
- *Cost.* One PR, one small mark of art and a line in `UIDesignSystem.md` 7. One decision (question 5). No rules, save or wire.
- *Test.* A reader sorts a day-3 and a day-14 phone still without reading the rail. A day-14 scenario is needed.

### S5. What changed since the last visit (finding 5)

Options: **(a)** do nothing; **(b)** smallest: date each line by its own hour, and head the log "Since Wed 19:20" from the visit record the client already keeps (`GameApp/VisitTracker.h`); **(c)** (b) plus changed marks on the world that keep NEW until tapped, each lit once for 1.5 s on arrival in the order things happened; **(d)** a labelled time-lapse of the absence. **Recommended: (b), then (c); not (d).**

- *How it plays.* Wednesday 19:20 the visit ends. Friday 19:00 the player opens the game. The light has turned 111° (S1). The Shield's site is lit once, then holds NEW; Operations reads "SINCE WED 19:20 · 2": "Raid on Cradle: over, Fri 09:42", "Shield 1 lost, Fri 09:42". Read in under 30 seconds.
- *Statements.* 1, 2, 5: untouched. 3: strengthened; every line has its own age. 4: strengthened; absence costs no reading. **Pull.** Principle 5: the flash keeps its meaning, "this changed", and moves from the bar's figures to marks. **The trade to name:** NEW outlasting 12 s changes what `MOTION_NEW_ITEM_SECONDS` means. It is a still mark, so "nothing animates at rest" holds.
- *Cost.* (b) one PR, no decision; it reaches the rail. (c) one or two PRs and one decision: where "seen" is kept (question 2), which reaches the save only if the owner puts it there. No rules, wire or art.
- *Test.* Every log hour equals its event's hour (today 20:16 for 19:22). After a scripted two-day absence a reader says what happened in under 30 seconds.

**Moments worth staging**, each with one flash, a NEW mark or a changed shape, never a cutscene: the return after an absence; the first survey landing, when Veil stops reading "not surveyed"; the first sighting; the siege and its aftermath; a build finishing, when a notch and lamps appear; founding the first colony, when the opening screen becomes the map (D249); a far colony brightening as its daily report lands (D250), an hour known in advance, so pull; a contact's presumed place corrected by a newer sighting.

## 5. What should not change

1. **Principle 2.** A fake light would claim a present the seat does not have. Every proposal above draws only what the snapshot holds.
2. **The motion bound and the idle screen.** They are statement 4 for the eye, and they make a still a fair test.
3. **Real orbits moving the map** (D195) and the first-visit composition. Measured: 51 to 77% of the map differs between visits with no animation at all. It is the model for S1.
4. **Glance, tap, sheet, and marks shaped by family.** The phone's Outpost reads without labels; S4 extends that.
5. **The look held by machine to approved mockups** (2.19's criteria). Judged: it is why the map's stills are the strongest pictures in the game.

## 6. Scores

| Dimension | Score | Why |
|---|---|---|
| Visual interest | 3 | The map's stills are strong; the opening screen never changes; motion is unseen. |
| The pull to return | 2 | No hour is drawn to come back for: "Nothing is due" with a ship two hours out. What is drawn is pressure ("Change by", "Expires"). |
| Respect for the player's time | 4 | Idle, calm, no hover. One point lost: the catch-up is unmarked. |
| Completeness of the first four weeks, the look's part | 3 | Decided and unbuilt: ship tags. Unseen: the far colony. |
| Documents' sustainability, the look's documents | 3 | The design system holds; 2.19 and the README drift. |

## 7. Questions only the owner can answer

1. Does Cradle keep one face to Hollin, so that the outpost has a day of 6.46 days? S1 depends on it.
2. May "seen since the last visit" outlive a restart, and where is it kept: the client's own file, or the save (ADR-047 says not the save)?
3. May a contact at the body be drawn on the Outpost, which today shows "its body alone" (D179)?
4. Is the docked ships' 90-second turn an agreed exception to "everything the game shows follows the right physics" (`Overhaul.md:895`), or should it stand still, or take a real period?
5. Should a site's level be drawn on the phone's world as a shape?
6. When the preview and the GPU disagree, which is the reference for the look?
7. Should the phone's Operations be a sheet behind its bar, as `UIDesignSystem.md:266` says, or is today's third of the screen the intended split?
