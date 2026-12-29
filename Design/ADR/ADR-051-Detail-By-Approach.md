# ADR-051 — Detail by approach

Status: accepted, 10 December 2026, with PR 3 of `Design/Game/System-Map.md` 2.19; amended 14 December 2026 for a raid's tag (D284), and for the story's planted line on a contact's card (D288). It builds on ADR-049's camera and ADR-050's continuous map. It replaces 2.18's fold by a 3 px gap on the screen.

**Superseded in part, 10 December 2026, by D236.** The owner ended the fold after a playtest of main: every moon is drawn at every zoom, where it is. The fold, its weight, its latch and the pips below are gone, and `AFoldSwitchesOnceUnderAWobble`, `FoldIsTurnInvariant`, `NoMoonsWeightJumpsInAStep` and `PipsStandApartOrMerge` with them. The tag corner and room latches, the ring and sphere fades and the star's hand-off stand. A moon drawn inside its primary's 9 mm target now means the primary to a tap (`SystemScene::Huddled`), and `APickChangesOnceInAOneWayPinch` holds the one change through that test instead. See `Design/Game/System-Map.md` 2.19, "After the playtest of main".

## Context

ADR-050 left the map one continuous view, but its detail still switched by the frame. A moon folded into its primary when the two discs came within 3 px on the screen, so a turn of the view refolded it at a fixed scale, and a zoom across the fold point made the moon, its tag and its ring pop in and out at once. Nothing carried from one frame to the next, so a view held still at a threshold could flicker. `Game/System-Map.md` 2.19 set out how detail should follow the approach instead (M35 to M44), and the owner adopted it with D219 to D225.

## Decision

**Detail is a function of the pose drawn, and the only state carried between frames is a set of latches** (M35).
- `BuildSystemScene` takes the last frame's `SceneMemory` and returns this frame's, so the scene stays a pure function of its inputs. The memory holds, keyed by what a thing is and not by where it falls in the list, whether each moon was drawn as its own and which corner each tag took.
- `SystemView` owns the memory. It updates it on every drawn frame, saves it with the pose a glide in leaves from, and restores it when the glide out lands back on that pose, so the tags land where they stood (M27).

**Moons fold by a ratio on the plane** (M37).
- q is the moon's distance from its primary over the two drawn radii plus 0.3 mm, all in millimetres on the plane. No turn or tilt of the view changes it.
- The moon's disc, tag and ring carry w = smoothstep(1.0, 1.5, q). The disc is drawn at w, folded or not, down to w = 0.01. At w = 0 it stands clear of its primary by the 0.3 mm gap, so the two never overlap.
- The fold itself is a latch (M17, M40): a moon is its own from w ≥ 0.5 and folds again only below 0.35. A folded moon has no tag of its own and is counted in its primary's.

**A moon not wholly its own keeps a pip on its primary's limb** (M38).
- The pip stands on the primary's drawn rim, toward the moon's place on the screen, at opacity 1 − w.
- Pips stand at least 1 mm apart. Where two would crowd, the first kept stays and the other is only counted. The order is the seat's moon, then the selection, then the nearer.
- A folded moon is selected through its pip while its primary is drawn at least 2 mm in radius. A folded, selected moon keeps its brackets on its pip.

**A body's sphere and its point mark cross-fade** over 0.5 to 0.7 mm of drawn radius, at weights that add up to one (M39). Its tap target is the same throughout.

**Rings fade by their size in millimetres and are drawn once** (M41).
- A ring's size is its analytic diameter at its centre's depth, in millimetres. Its opacity is smoothstep(1.3, 4.3 mm) × (1 − smoothstep(12, 40 view widths)), times its moon's w.
- It is sampled finely enough that no chord strays more than a quarter pixel from the curve: max(32, π / acos(1 − 0.25 / R)) samples, up to 4,096.
- It is drawn as a hairline polyline, 0.12 mm wide and at least 1 px, in `mutedText`, with chords of at least 4 px.
- **A new shape kind carries it.** `ShapeKind::Chord`, 18, is a line with flat ends whose length is half-open: it owns the pixels whose foot falls in [from, to). `DrawList::Polyline` emits a ring's chords end to end, so two chords that meet do not both cover the joint. A translucent ring is as bright at its joints as between them. Before this, a ring was 360 round-capped segments whose caps overlapped at every joint.

**The star hands off between its corona and the edge** (M42).
- e is the distance of the star's centre outside the view, in units of its glow's reach, 6 radii and 6 mm. Behind the camera it is as large as can be.
- The edge light has strength smoothstep(0.3, 1.0, e), and is drawn under the rings and the bodies.
- The tag "VALEN n AU" moves to the edge beyond e = 0.5. Within the view the star is tagged where it stands, so it is never tagged twice.

**A latch for Recenter too.** Recenter lights beyond 2 mm off its target and goes dark again only within 1 mm (M40). Level already switched at 5° and 3°.

**One priority order places the tags, the pointers and the key cycle** (2.19, "one priority order"; M44, M50).
- The order is `ScenePriority`: the selection, a contact with a decision open, an own ship in flight, the seat's place, the player's other places, the home group, far places, and the star.
- The plane's marks, the ships and contacts and the seat aboard a ship, go into `BuildSystemScene` with the discs as `SceneMarkTag`s. Their tags are placed in the same greedy pass, by the same order, at the same four corners, and keep their corner from frame to frame as a disc's tag does. Before this, every mark was tagged after every disc and tried only right and left.
- The screen says what a disc's tag reads through `SceneInput::describe`, from the functions its card uses. Where it says nothing, the scene's own words stand.
- **A cluster's tag** carries "· YOU" while the seat is inside it, and "· 1 contact" for each contact with a decision open inside it. The names are tried longest first, and the last keeps the decision over "· YOU".
- **A far place's line** is distance · light · the age of its newest report, with "· offer open" and "· your ship bound" where they apply. Where that has no room, the age and the extras alone.
- **A body of the home group with no survey, no base and no seat** reads "Live · not surveyed".
- **A contact's line** is `MapCaption::tagLine`: "in sight · could reach Cradle Thu 20:45", "course known · dark 3 h", "area known · dark 40 min", "lost · dark 2 d". A raided contact's name and line come from `RaidWords` (`RaidRail.h`, D284): UNKNOWN SHIPS, or RAIDERS once `ContactNamed` or a siege names it (D399), "inbound for Cradle · " with the hour `CouldReachAt` gives the decision's card, then "besieging Cradle". A spent raid's course and corridor are not drawn. `RaidWords` also gives the story's one planted line (C-11, `Game/Story.md` section 6), "It answers with the call sign of a ship of the first expedition.", to the contact of the first inbound raid the seat heard of, the situation of unknown ships that opened first, and to no other. It is not on the tag, which stays two short lines: the contact's card shows it, wrapped, under the card's kind.
- **The pointers at the edge** are laid out in the order: the selection, the home base, the contacts with a decision open, the far places, then the other contacts. Each thing is pointed at once.
- **PageDown and PageUp** step the selection through the contacts with a decision open, the own ships in flight, the seat's place, then every body by distance from the seat. Both wrap. From no selection, PageDown takes the first and PageUp the last. A step opens the card and, as the rail's jump does, recenters on what is off the view (M25).

**A far place's card sends a ship there** (D224). "Send a ship here" is on every body's card, and opens D166's send sheet on it. The sheet already offered survey and move to any body, and refuses a founding outside the home group with its reason, as the rules do. A far place's card adds its flight time at 1 g, planned by `PlanFlight` from the seat's place, or from the home base while the seat is aboard a ship. On the bench's day 2, docked at Cradle, Marrow's reads "Flight at 1 g: 2 days 5 h" and Tessaly Reach's "Flight at 1 g: 16 days 20 h". Before this, a far card had no actions and said "You can look, not act, until stage B."

**The map's use is logged per visit, in `MapUse.csv`** (D225). The client feeds a `MapUseTracker` each frame it draws: whether the System map tab is on screen, and whether a card opened on it, which is a card shown where none was or one of another subject. When a visit ends, the tracker hands over what fell within the visit's wall times, and the row is written beside `Visits.csv`, under the same condition: a run that is saved. Its columns are `visit,start,map_seconds,cards_opened`. The visit is numbered by the file's own rows, as `Visits.csv` numbers its own, and `start` is written as `Visits.csv` writes it, so the two join on either. `Visits.csv` and its pinned header are untouched.

**The three figures come from one function** (2.19). `SceneDistanceText(meters, delay scale)` is `DistanceText` and `DurationText(LightDelay(...))`, the card's own functions, measured from the seat. A tag, a pointer and a card give the same distance and the same light delay at any delay scale. Before this, the tags used the true speed of light measured from home, and agreed with the cards only at a scale of 100.

## Readings

Where the design left a choice, this is what was built:

- **M40 says a moon "joins the count at w = 0.5 and leaves it at 0.35".** Read literally, that is the wrong way round: a moon would join the count as it grew apart. M17 settles it, and was followed. A moon is its own from w ≥ 0.5 and folds below 0.35, so it joins the count at 0.35 on the way out and leaves it at 0.5 on the way in.
- **A folded moon's fading disc answers a tap.** M17 sends a tap on a folded moon to its primary, and M38 lets the pip take it while the primary is 2 mm or more in radius. Taken literally, the two leave a dead zone. A finger held on Cradle while the view pinches out about it picked Cradle, then nothing, then Cradle again by its pip as the pip swung under the finger, then Hollin. That is three changes where M17 allows one. So the disc, while any of it is drawn (w ≥ 0.01), means what the pip means: the moon while its pip takes a tap, and otherwise the primary. The finger now finds Cradle and then Hollin, once. That is `APickChangesOnceInAOneWayPinch`, run out to the widest.
- **"Saved with the session's pose" is the pose a glide in leaves from.** That is the only pose ADR-050 saves. Like that pose, the latches last as long as the `SystemView`, which is the process.
- **The crumb and Hollin's count read the latch.** Both read a moon's `foldedInto`, which is now the latch's output, so they move with it, as ADR-050 deferred to here.
- **The pip's look** is a dot 0.35 mm in radius, in the point marks' colour. The art pass is PR 4's.
- **A ring at full is not opaque.** M41 names the colour, `mutedText`, and gives the fade, but not the opacity at full. The ring's 0.42 from before was kept as its peak, so a fully faded-in ring is `mutedText` at 0.42. The art pass, AC-7 and AC-8, settles it.
- **M42's distance on the edge tag** is from the seat, in the card's words, so "VALEN  8.6 AU" now reads "VALEN  8.59 AU": the card gives two places below 10 AU.
- **"The active Outpost" of M50 is the home base**, the first of the outposts the seat has heard of. It is the one Recenter and View base already mean.
- **Contacts with no decision open** are not named in the order. They are tagged with the home group, and pointed at after the far places, where they were before.
- **The seat is inside a cluster** when it is docked at a moon folded into the primary, or, aboard a ship, when the ship lies within the primary's tap target, the same target M18's member list uses. "· YOU" and "· N contacts" keep the tags' two spaces before the dot, so the string is "HOLLIN  · 3 moons  · YOU".
- **"Live · not surveyed" assumes the seat is in the home group,** which in stage A it always is. A seat far from home would see a stale view, and the line would have to become an age. That is for stage B.
- **The scale readout keeps its own words.** It uses the same light delay at the same scale, `ScaledLightSeconds`, but formats it to one decimal, as M48's table wants: "0.67 s light", "4.2 min light". `DurationText` would give "4 min", and the readout is a length to read off, not a place to compare with a card.
- **The cycle holds bodies, not primaries or the star.** M50 lists "the bodies by light from the seat". A primary and the star are still selected by a tap.
- **The flight time on a far card is from the seat's place,** the same place its distance is from. A survey ship may stand elsewhere; the send sheet gives each ship's own flight.
- **A tab on screen counts while nothing is drawn.** The client draws on demand, so the time on the map runs from the frame that showed it to the frame that left it, clipped to the visit. The questions and the developer page each end it.
- **`EdgePointers()` now lists every body pointed at**, in order, not only the far places. `EdgeMarks()` lists marks and bodies together.
- **The corona's reach moved to the scene**, as `SCENE_CORONA_REACH_SHARE` and `SCENE_CORONA_REACH_MILLIMETERS`, because e is the scene's to compute. The values are unchanged.

## How it was measured

None of this was measured on hardware. The suites ran on the Linux stand-in (g++ 13, `-std=c++23`), not under MSVC.

**The fold points** come from a sweep of 1.001× steps about Hollin on the desktop, at 3.78 px/mm, through `BuildSystemScene`. A fold point does not depend on the device, because q is in millimetres:

| Moon | Whole below (w = 1) | Folds on the way out (w = 0.35) | Unfolds on the way in (w = 0.5) | Gone above (w = 0) |
|---|---|---|---|---|
| Cradle | 7.44 × 10^7 m/mm | 1.04 × 10^8 | 9.75 × 10^7 | 1.36 × 10^8 |
| Veil | 9.35 × 10^7 | 1.30 × 10^8 | 1.23 × 10^8 | 1.71 × 10^8 |
| Marrow | 2.02 × 10^10 | 2.78 × 10^10 | 2.62 × 10^10 | beyond the widest |

Cradle's and Veil's "gone above" points match M37's "folded above" figures: q = 1 does not move with the band. M37 estimated Cradle's "whole below" at about 7.4 × 10^7, which the sweep confirms. Marrow's disc has not quite faded at the desktop's widest, 3.5 × 10^10 m/mm without the system's reach set, so its last trace is held there.

**The steepest change in w per 1.10× step** comes from the same sweep, comparing each scale with the one 1.1× away:

| Moon | Steepest change | M36's limit |
|---|---|---|
| Cradle | 0.242 | 0.25 |
| Veil | 0.242 | 0.25 |
| Marrow | 0.253 | 0.25 |

The suites:

| Suite | Passed |
|---|---|
| SystemSceneTests | 15 of 15 |
| SystemScreenTests | 76 of 76 |
| SystemCameraTests | 20 of 20 |
| MapScreenTests | 17 of 17 |
| BaseViewTests | 41 of 41 |
| MapIntentTests | 6 of 6 |
| MapUseTests | 3 of 3 |
| DrawListTests | 11 of 11 |
| MapCameraTests, MapLabelsTests, MapMarksTests, MapTransitTests, FramingTests, OutpostCuesTests, VisitTrackerTests, GestureRecognizerTests | all |

Mutations each failed the test meant to catch them:
- dropping the fold latch fails `AFoldSwitchesOnceUnderAWobble`;
- dropping the fading disc's pick fails `APickChangesOnceInAOneWayPinch`;
- dropping Recenter's second threshold fails `RecenterLightsBeyondTwoMillimetresAndDimsWithinOne`;
- not restoring the latches with the pose fails `TheLatchesComeBackWithThePose`;
- measuring a ring's diameter in a fixed pixel density fails `RingsFadeInMillimetres`;
- tagging the star at the edge from e = 0.3 fails `TheStarHandsOff`;
- dropping "· YOU" from a cluster's tag fails `TheClusterTagCarriesTheSeat`;
- giving a contact with a decision open no priority fails `TheScoutIsTaggedFirst` and `PageDownStepsThroughTheOrder`;
- placing the marks' tags last fails `TheScoutIsTaggedFirst`;
- not pointing at the selection first fails `TheSelectionAndTheHomeBaseArePointedAtFirst`;
- the true speed of light on a far place's tag fails `TheFiguresAgree`;
- dropping "Live · not surveyed" fails `AnUnsurveyedHomeBodyIsLive`;
- keeping a far card's send off fails `AFarPlacesCardSendsAShipThere` and `AFarPlaceIsShownAsLastReported`.

**`Client.cpp` and `Main.cpp` were not compiled here.** They need DirectWrite and the Windows headers; the map-use log's wiring in them was reviewed, and its tracker and file are tested on their own.

**`ShapePS.hlsl` was not compiled here.** There is no shader compiler on the Linux stand-in, so the chord's pixel shader was reviewed but not built. CI's shader step compiles it. The preview renderer draws a chord as a capless line, so the captures show its shape but not its blending.

## Answered after the build

**M37's band broke M36 for Marrow, by 0.003.** M37 derived its band of 1.0 to 1.5 as 0.24 a step at the steepest, taking q to go as S^(−2/3). The 0.3 mm gap in q's denominator is a constant, though, and where the drawn radii are small beside it, as Marrow's are near its fold, q falls faster than that. Marrow's weight moves 0.253 in its steepest 1.10× step. A band of 1.0 to 1.51 brings it to 0.249, measured the same way. The band was left at 1.5, as adopted, and `NoMoonsWeightJumpsInAStep` holds Marrow to 0.255. The owner moved the band to 1.0 to 1.51 (D227), and `NoMoonsWeightJumpsInAStep` now holds every moon to 0.25. The readings above, M40's count, the fading disc's tap, the readout's words and "Live · not surveyed", were accepted as they stand (D231). The star's edge tag now reads "VALEN · 8.59 AU" (D230).

## What it forecloses

- **A fold read from the screen.** No turn or tilt can refold a moon.
- **A clock-driven fade.** Every opacity is computed from the pose drawn, so a settled pose draws the same at any frame rate and needs no frames of its own.
- **Latches recomputed on return.** The map the player comes back to is the one they left, including what was folded.
- **A second placement pass for marks.** The tags of the discs and of the marks compete in one pass and one order, so a contact that needs the player is never left untagged because a far body's tag came first.
- **A tag's own light arithmetic.** Anything that states a distance or a light delay goes through the card's functions.

## Amended, 15 December 2026: the Dock (C-18)

Detail by approach goes one step past the station. Opening the base screen's Ships panel glides the station's camera to the Dock, where the ships wait as their own hulls at true scale (D302). The glide is a camera move, as the map's are: the camera goes in and round the spire and keeps its focal length. The sky, Hollin and the light keep their places in the world, and the view rests once the glide has ended (D306). Nothing is enlarged on the way. ADR-047's amendment of the same day has the figures and the tests.

## Amended, 29 December 2026: trails, frames and the light layer (D460, D461)

**A ring knows what goes round on it.** `SceneRing` carries the key of its mover, where on the ring that is, and which way round it came from, by the sign of the orbit's period. `trailAlpha` is the ring's own opacity times a fade by the ring's size, from 1.5 to 4.5 view widths across. `SystemView` draws the arc and decides nothing (M46).

**A tag that gains or loses its frame fades out and then in.** Zooming out, the home body is huddled into Hollin at some step, and its tag's plate would go in one frame. `SceneMemory::TagRoom` now holds whether the tag was framed, and whether it was the selection's. Where the frame differs and the selection does not, the tag is treated as one that lost its room: it fades out as it was, and the next fades in, 0.4 s in all. A tap changes both, and is drawn at once. `NothingPopsOnTheDrawList` follows framed tags too: it first failed on the home tag, 0 to 1 in a frame, and passes with the fade.

**The light layer's rings are plain data.** `SceneLightRings` gives the round times that show on a view so many metres across, with a radius and an opacity each. The fades run over the logarithm of the size, so a step of the zoom moves one alike anywhere, and `TheLightRingsStandAtRoundTimesAndNoStepOfTheZoomPopsOne` sweeps views from 10^8 to 10^14 m across at 1.10x: no opacity moves by more than 0.25, and at most six rings show. A radius is the inverse of `ScaledLightSeconds`, so a ring and a tag never disagree. Where light takes no time there are no rings.

**Set aside:** the choice of the layer kept in the settings. It would be a change to the settings file for a button one tap away.
