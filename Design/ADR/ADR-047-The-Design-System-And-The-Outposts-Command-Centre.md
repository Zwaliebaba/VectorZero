# ADR-047 — The design system, and the outpost as a command centre

Status: accepted for review, 9 December 2026. This ADR records the engineering half of the owner's UI/UX review brief of 9 December 2026: "Less dashboard. More command centre. The universe is the interface." The design half is in the decision log as D206, D207, D208, D209 and D210. The system they describe is `Design/UIDesignSystem.md`, and the review that led to it is `Design/Archive/UIImprovementReview.md`. This ADR follows ADR-041, which gave the outpost its look, and amends it where noted.

## Context

The Outpost tab worked, but it read as a dashboard laid over a picture:
- An opaque events rail took a fifth of the screen, and repeated every build and research job that the build-queue panel already showed.
- The top bar showed each store's amount and limit, but not whether it was filling or draining, or how soon it would be full.
- Every site mark was the same diamond, whatever the module. On the lit side of the planet, the dark disc inside the diamond read as a hole.
- The night side of the body was 3.5% of its colour, so half the planet vanished into space.

The colours lived in `Ui.h`'s `DEFAULT_THEME`, and every other visual constant lived in the file that used it.

The owner chose, from options put to them on 9 December 2026:
1. All four phases now, pulling D173's art pass ahead of G0.
2. The rail becomes Operations, and the build queue stays.
3. Site marks are shaped by family.
4. CI is dispatched on the branch.

## Decision

### Tokens (`NeuronClient/DesignTokens.h`, `Ui.h`)

**The colours stay the `Theme`'s, and the brief's palette fills it.** These are the new values:

| Theme member | Value | Role |
|---|---|---|
| `background` | `#0C141E` | deep space |
| `panel` | `#182938` | panels |
| `raised` | `#21374A` | raised surfaces |
| `pressed` | `#2D4961` | pressed surfaces |
| `text` | `#DCE5ED` | text |
| `accent` | `#8EB4CC` | the accent |
| `needs` | `#D5B273` | amber |
| `warning` | `#DB7272` (D449; `#D36767` until then) | red |
| `positive` | `#79B5A0` | green |

- **`positive` is new,** for "ALL CLEAR" and a store that fills with room to spare.
- **`raised` and `pressed` are derived from `panel`,** at the same steps as before.

**Every other visual constant that more than one screen needs is in `DesignTokens.h`,** in `namespace NeuronClient`:
- motion: the pulse period, how long a new item is marked, the change flash, the orbit period;
- surface opacities: overlay, card, sheet, hairline;
- measures in millimetres: corner, panel padding, meter height;
- the meter's near-full share.

It lives in the engine because it names no game concept (R9). `OutpostCues.h`'s `PULSE_PERIOD_SECONDS` and `BaseScreen.cpp`'s panel padding now read from it, and `Ui.cpp`'s private corner constant is gone.

**`Ui` gains `Meter` and makes `FillPolygon` public.** A meter is a hairline track with a filled share of it. A filled convex polygon is what the facility marks are drawn with. Neither adds a pipeline or an instance field.

### The resource bar (`GameApp/TopBar.*`)

**A store shows its amount, its limit, its net rate a day and a meter,** and the rate is coloured by its `StoreState`:
- Filling, NearFull, Losing (D127), Draining, or Steady.

The state is worked out from the `GoodReading`'s own fields, so no new figure crosses into the view.

**Staff joins the bar,** from `BaseSnapshot::staffNeeded` and `staffHoused` through a new `TopBarFacts::staff`. It drops first when the bar is short of room.

**`StoreDetail` gains `Rated` ahead of `Full`.** The order in which a store gives up detail stays D201's:
1. the rate;
2. the limit;
3. the word;
4. the sign;
5. never the amount.

**A tap on a store opens a popover:**
- its rate;
- how long until it reaches its limit, or runs dry, at today's rate;
- its reserve.

**A changed amount flashes for `MOTION_CHANGE_FLASH_SECONDS`,** and the screen asks for a redraw only while it does.

### The Operations panel (`GameApp/EventRail.*`)

**`RailCards` now orders and groups as Operations** (D208):
1. Requires attention: decisions, nearest first, then store-full losses.
2. Hint.
3. Active: in flight, then one construction card.
4. Upcoming.
5. Log: news, newest first.
6. Next news.

`OperationsGroup` and `GroupOf(RailHeading)` map the existing headings to these groups, so `RailItem` and the briefing feed are unchanged.

**Builds and research become one Active card,** "Construction · N jobs", that jumps to the queue (`RailJump::Kind::Queue`). Its "Next HH:MM" is the soonest of the jobs. The queue panel stays the one place a build is managed (D180).

**Cards are deduplicated by `RailCard::Key()`,** an FNV-1a hash of heading, title, detail and time.

**The panel folds:**
- to a column one target wide with a glyph and count per group;
- in portrait, to a strip.

`BaseScreen` and `SystemScreen` both lay the body out round the folded width, and keep the fold across the tabs and the map. It opens by itself when the number that requires attention rises.

**A card first seen is marked new for `MOTION_NEW_ITEM_SECONDS`.**
- Cards already there on the first frame are not new.
- The panel remembers what it has seen in a `std::vector<std::pair<std::uint64_t, double>>`, not a hashed map. MSVC's `std::unordered_map` and `std::map` move constructors are not `noexcept`, and as members they made `EventRail`, `BaseScreen` and the system screen's `Pane` throwing-movable. CI's clang-tidy caught it as `bugprone-exception-escape`.

### Facility marks (`GameApp/OutpostCues.*`, `GameApp/BaseArt.*`)

**`FacilityFamily` and `FamilyOf(ModuleKind)` give a mark its shape** (D209):

| Family | Modules | Shape |
|---|---|---|
| Command | Command | hexagon |
| Production | Mine, Ice works | diamond |
| Storage | Depot, Dock | square |
| Shield | Shield | dome |
| Support | Habitat, Lab, Array, Shipyard | circle |

**`FacilityState` and `FacilityStateOf(snapshot, site)` give its state, apart from its shape:**
- Free;
- NotBuilt (the Shield only);
- Planned;
- Building;
- Operational;
- OutputLost: a standing Mine or Ice works whose store is `Losing`;
- Idle: a standing works at home whose run has ended at the snapshot's time (D406), before OutputLost is asked. Its edge is drawn in `needs`, its label's status reads "Run ended · makes nothing", and its work's light is out, as for output lost.

**`FacilityOutline` returns the shape as the corners of a convex polygon,** and `DrawFacilityMark` draws it:
- a dark halo 16% larger, so the edge reads on lit ice;
- a filled body;
- a solid edge, or a dashed one for a planned site, a free site or an unbuilt Shield;
- the module's sign.

The selection ring, the queue's progress ring and D201's "+" stay the caller's. All of this is drawn only when the screen offers the system (the Outpost tab). The developer's base view keeps D201's circles.

**`FacilitySubtitle(snapshot, site)` writes the site sheet's line under its title,** such as "Site 2 · operational · 6 materials a day". Output and staff come from `CommonLogic`'s own per-level functions.

### Rendering (`NeuronClient/Shader/PlanetPS.hlsl`, `GameApp/BaseScreen.cpp`)

**The night side keeps a cool fill.** `NIGHT_FILL` is 0.10 of daylight, tinted `(0.62, 0.70, 0.85)`, and fades out across the same smoothstep terminator. `Tools/ScreenPreview/Render.py` mirrors it.

**Lights mark standing modules in shadow.** A site whose state is Operational or OutputLost gets `SiteLightOffsets(site, level)`:
- two lights a level, at most `SITE_LIGHTS_MOST`;
- laid out from a hash of the site, the same every time;
- placed outside the mark;
- drawn at the strength of `NightShareAt`, which uses the shader's own terminator.

**Ships docked at the outpost's own body ride an orbit at 1.16 body radii.**
- The orbit is placed by `DockedShipAngle(index, count, now)`, which runs on the run's own clock, so the same moment always draws them in the same place.
- The screen does not redraw to animate them.
- A tap on a ship opens its send sheet.

Every light and every ship stands for something in the snapshot. None stands for activity the rules do not have.

### The body clears the stats (`GameApp/BaseScreen.cpp`), added 9 December 2026

The review's own pictures showed the tablet's body running under the stats column at two panes (`Archive/UIImprovementReview.md` 4, item 2). The body's area starts at 60% of the left column's width, so that it can reach under the panels at the lower left, which are drawn over it. The stats are not on a panel, so the body hid their values: on the tablet's 274 mm, "3 / 6" and "2 / 6" were drawn on the lit ice.

- **The rule.** The body's area keeps its left edge where it was, unless what is drawn round the body would come within a spacing of the name and its stats. Then the edge moves right as little as it must, so the body moves right and, once its area is narrower than it is tall, shrinks. What is drawn round the body is measured to the docked ships' orbit, at 1.16 of its radius, the outermost ring.
- **How.** `LeftClearOf` halves the distance 24 times. The clearance only grows as the edge moves right, since the body is centred in its area and never grows as the area narrows.
- **Where it changes nothing.** On a desktop the body is held to 85 mm and stands clear already, so it does not move. On a phone, and in portrait, the stats are one line under the bar, and this rule is not used.
- **What it costs on the tablet.** In the preview at 2560 × 1706 the body's radius falls by about a sixth, and its centre moves right by about 4% of the screen's width (measured on the before and after pictures).
- **Test:** `TheBodyLeavesTheStatsClear`, on the tablet and the desktop. On Linux, under the same stand-in, it fails with the old layout and passes with the new.
- **The picture:** [Mockups/UIReview/outpost-tablet-stats-clear.png](https://github.com/Zwaliebaba/VectorZero/blob/c7a5750be499171e754f780fe4317bb2b46d8039/Design/Mockups/UIReview/outpost-tablet-stats-clear.png).


## What it forecloses

- **The theme is a value, not a skin.** There is still one theme. A second one, such as high contrast, needs the `Theme` passed where `DEFAULT_THEME` is assumed today.
- **The rail's sections remain `RailSection` and `RailHeading`.** Operations is a grouping over them, not a new model. A new kind of card is a heading and a group, in both places.
- **The panel remembers what it has seen only while it lives.** A restart marks nothing new. Persisting it would put view state in the save, which this ADR does not do.
- **The night fill is fixed.** It does not know whether the body has a bright neighbour, such as Cradle under Hollin. A per-body fill needs a parameter the instance record does not have (ADR-041's foreclosure stands).
- **Lights follow level only.** If staffing or power ever gates output, the lights should follow that, and `FacilityStateOf` with them.

## Not done here

- **No Windows build or run here.** The tests ran on Linux under a g++ stand-in for CppUnitTest, 249 run with only the Windows-path test failing, as it must on Linux. The MSVC build, the real test DLLs and clang-tidy ran in CI, dispatched on the branch.
- **The shader change was not compiled here.** It compiles in CI's `FXCompile` step, and the pictures are the numpy mirror's.
- **There was no ARM64 device run.** The lights, the night fill and the orbiting ships are draw-list and shader work, and should be looked at on the device the game ships for.
- **`warning` on `panel` is 4.18:1,** under WCAG AA's 4.5:1 for body text. It is the brief's value, and it is kept until the owner chooses. `#DB7272` reaches 4.71:1 (see `UIDesignSystem.md`). *Decided since: `#DB7272` (D449).*
- **Hover tooltips** are not built: the input model is touch-first and has no hover (ADR-008). Disclosure is by tap, selection and focus.

## Amends

- **ADR-041:** the Outpost tab's sites are no longer all diamonds; the shapes are as above. The night side is no longer 3.5%.
- **ADR-030:** the rail's sections render as Operations groups, and the queue's jobs leave the rail for one Active card.

## Amended, 15 December 2026: the command centre round a station

A base is now drawn as its station in orbit (D296), each module at its family's place on the spire whichever site it stands on, and a collar for each free site (D303, `Game/Station.md` section 3, C-16). The station is drawn by ADR-072's mesh pipeline from the baked table. The diagram this record built is kept, as callouts round it.

**The marks.** Every site keeps its mark, by D209's shapes in the Outpost tab and D201's circles in the developer's base view, drawn by the same code as before (`BaseScreen::DrawSiteMark`, `DrawWallsMark`), at a half-size of 5 mm, never under half a target. They stand in columns beside the station, one side and the other in turn from the top, and each is joined by a hairline to what it names:
- a module's or a collar's section, where its body meets the side of the callout;
- a Mine's or an Ice works' work on the limb below (D296): some 850 km off, so a point of light 1.5 px across in a glow of 5 px, pixels and not millimetres, the same at every size class;
- the Shield's, the keel, where its field will stand (C-21).

`BaseLayout::siteMarks` and `siteLabels` are still by site; `walls` is the Shield's mark; `siteTargets` adds, by site, where each hairline ends, and `station` the box the station stands in. A hairline's end lies on the station's axis, out by its section's body, so turning the station does not move it.

**Labels by size class (D304).** The desktop keeps a column of labels beside the marks, on the side away from the station, as D179's labels stood beside their diamonds. A tablet and a phone draw the marks without labels, so the station is drawn larger: a built module's mark carries its level in a badge, on the Outpost tab's shapes as on the developer's circles, and a mark's label shows beside it while it is selected, toward the station, or above it where there is no room beside it.

**Marks never stand on one another.** Marks are spaced by what is drawn, the shape and its halo, 1.25 times the mark's half-size. A side whose marks do not fit one above the other takes another column outward, up to four, and its labels give way. Where an open sheet leaves a narrow room on a tablet, every mark goes to one side of the station, which may then be as narrow as 3.5 mm. Only where none of that fits do the marks use the whole area, under the panels at the left. `NoTwoMarksStandOnOneAnotherAtAnySize` and `NoTwoMarksStandOnOneAnotherOnTheOutpost` hold it at the three size classes, in both views, at the start and in the first week.

**The phone's room (D309).** The premise is told in the arrival, on every device (C-19, ADR-073), and the first hint shows its title and its instruction alone, so the Operations strip does not grow for it and the station keeps its room. C-16's interim rule, the premise on the first hint on a tablet and a desktop until the arrival was built, and the phone's clamp of the strip that went with it, are gone. This amends ADR-042's paragraph on the strip that grows for the premise; `TheFirstHintHoldsTheBuildAloneOnEveryDevice`, once `ThePhonesStripGrowsForThePremiseUntilTheFirstOrder`, asserts D309's rule. The one line of stats under the bar gives up its last parts whole, the light to the nearest place first, rather than end in a cut word.

**The station stands clear of the stats.** In landscape the station and its callouts stand to the right of the panels at the left; the rule of "The body clears the stats" still places the body's area.

**What it replaces of "Rendering".**
- *The lights of standing modules* on the surface are not drawn with the station: every built module is lit by its lamps instead (C-17 brings what is dark on the base screen; the arrival's dark station is ADR-073's).
- *The docked ships' orbit* is gone. The ships wait beside the Dock's callout, or Command's while there is no Dock, as darts in a row toward the station; a tap opens the send sheet as before. The Ships panel is unchanged. Their hulls at the Dock are C-18.
- `SiteLightOffsets`, `NightShareAt` and `DockedShipAngle` stay, for the body drawn where there is no station, until C-23 removes that path (D308).

**A drag turns the station** about its axis; let go, it holds for 3 s and eases back over 0.6 s (`StationTurn`). Only a drag that starts on the station's region and on no panel turns it; a pinch, the wheel and a tap are as before. While it holds, eases or settles, `BaseScreenResult::redrawAfterMilliseconds` asks for the next frame, and the system screen passes it on; at rest it asks for none.

**Tests.** `BaseStationTests` holds the plan, the camera and the turn; `BaseStationScreenTests` the callouts, the drag, the marks apart and the fallback. The suites that drive the screen whole draw it as a station from a table of the parts' boxes (`Tests/GameAppTests/StationTable.h`). Two tests changed by decision: `TheOutpostHasItsNameItsStatsAndItsSites` reads the labels on the desktop and the selected label on the tablet (D304), and `TheFirstHintHoldsTheBuildAloneOnEveryDevice` asserts D309.

**Previews.** The tablet's shots tap a mark by its site, `site:N` or `site:walls`, since a tablet draws no labels to tap (`Tools/ScreenPreview/README.md`).

## Amended, 15 December 2026: the station's states (C-17)

The states of `Game/Station.md` section 3's table are seen on the station, through light and never through colour alone (D207). `PlanStation` gives each section a `StationState`, and `StationInstances` lights its parts by it:

| State | On the station | In the code |
|---|---|---|
| Free | an empty collar, unlit; its mark a dashed circle with a "+" | `Collar`, lamp 0 |
| Planned, waiting | the collar outlined by the lamps' spill on its struts (a collar has no lamp of its own), and the mark's place pill | `StationState::Planned`, lamp 1 |
| Building, new | the module at its family's place (D303), dark, inside a frame of struts stretched to its height, the frame's work lamps lit (D357); the progress ring on its mark | `StationState::Rising`, lamp 0, and `BuildFrame` at the plan's lamp share |
| Building, an upgrade | the module at the level it stands at, lit, inside the frame | `StationState::Upgrading` |
| Operational | lit, two lights a level, as the parts carry them | lamp 1 |
| Output lost | a work's point of light on the limb goes out, a faint dot in its place; the mark's edge in `warning`, as before (`UIDesignSystem.md`) | `SurfaceWork::lit` |
| Under siege | the raiders standing off; their fire lands on a built Shield's glow | `BaseScreen::ShowSiege` |
| Recovering after a sack | every lamp, the works' too, at a quarter until output returns (D284) | `RECOVERY_LAMP_SHARE` |

**Output lost keeps `warning`.** The mark's edge and its status line, "Store full · output lost", stay in `warning` as the design system gives them (`UIDesignSystem.md`); the station adds the dark works, not a new colour.

**The siege.** `BaseSnapshot` gains `siegeSince` and `recoveringUntil`, which `ReadRaid` fills from what the seat last heard (`RaidHours`, D284), on the system screen and in the preview. While a siege stands:
- **three raiders** (part 25, 50 m) stand **3 km beyond the station** (`RAIDER_STANDOFF_METERS`): past the reach of a station's guns and of its field, near enough to strike it. They are drawn at their true scale (D302), each nose toward the station's axis, where the station's box shows them beside the spire (`SIEGE_RAIDER_PLACES`); the camera's far plane reaches past them. A drag turns the station and not them. The count is the screen's: the report carries no siege's strength to the base view.
- **Their fire is not drawn.** A slug or a beam in vacuum is not seen on its way (D193). Where it lands on a built Shield, `BaseScreen::StrikeShield` brightens the glow (C-21): from each raider in turn, on the side of the capsule it fires from, at a height stepped by the golden ratio along the middle three fifths of the capsule, **once every six seconds at most** (`SIEGE_STRIKE_MILLISECONDS`). A strike is seen at the display's pace for its one second (C-21), so a siege keeps the screen at the drift's fifteen frames a second (D306) for five seconds in six, and no faster. Without a Shield, or without a clock, nothing lands and the raiders stand still: the screen rests.

**Tests.** `BaseStationTests`: a queued module outlines its collar and one under way rises in its frame; an upgrade stays lit in its frame; a work's lights go out while its output is lost; a recovering base's lights stand at a share until output returns. `BaseStationScreenTests`: a siege stands its raiders off and its fire lands on the Shield at the pace above, and they do not turn with a drag; a siege without a Shield strikes nothing and rests; a build under way is framed.

**Previews.** `base-building`, `base-planned`, `base-lost`, `base-siege` (a Shield of level 2, struck at the first frame) and `base-recovering`, at the three size classes as `p-`, `t-` and `d-state-*` in `Shoot.py`; free and operational are `base-start` and `base-week1`.

## Amended, 18 December 2026: the raiders stand 750 m off, dark but for three pale faces (D358)

By the owner's choice of 18 December 2026, on the models review of that day (`Design/Reviews/2026-12-18-Models`, its backlog's H7), which reopens the 3 km this ADR set under C-17. At 3 km a 50 m hull was a fleck: its box 22 pixels across on the phone and 45 on the tablet, and nothing of it could be read. The owner chose 700 to 800 m and pale faces.

**The distance.** `RAIDER_STANDOFF_METERS` is 750. `StationCamera::WorldAt` carries each raider that far beyond the station's axis along the view, so in the three size classes' draw lists they stand 731 to 781 m from the axis, and 1,234 to 1,365 m from the camera where they stood 3,565 to 3,615. A raider's box is now 61 pixels across on the phone, 129 on the tablet and 158 on the desktop. The camera's far plane is as it was, `distance + max(around, RAIDER_STANDOFF_METERS * 1.25)`, and still reaches past them. They stay at their true scale (D302).

**No light of their own.** `BaseScreen::ShowSiege` draws each with its lamps off, a lamp share of 0 where it was 1, so its lamp faces are dark lenses and its glass unlit by D360's rule, and the eight lamp lights of 344 cd are out of `Raider.glb` with the `KHR_lights_punctual` extension that held them: the files hold 77 lights. The star and Hollin light the hull.

**Three pale faces.** The front of each nacelle and the front of the pod are `hull`, the palette's pale material, where they were `panel`: 26 triangles, 24.3 m2, 0.68% of the hull's 3,564 m2. They are what the eye finds first at this size. The 308.3 m2 of `accent` are `panel`, since accent is the seat's own colour (D357), and the two triangles that carried the CAUTION stencil are laid plain. No vertex moved: the file's 3,460 triangles are the same triangles by position. `Tools/StationModels/Edits/Raider.py` is the record of the edit.

**Where they are seen.** `SIEGE_RAIDER_PLACES` is (0.10, 0.08), (0.94, 0.20) and (0.09, 0.90) of the station's box: above the spire to the left, beside Command to the right, and below the keel's arrays to the left. At the old places a hull drawn 2.7 times the size stood against Command's array on the desktop and inside the Shield's coils on every screen.

**A reading, the leader's.** The backlog's sentence makes the raider's lamp and glass faces `panel` in the file. Built, they stay lamp and glass in the file and the game draws them dark, which gives the same picture and leaves the owner the choice of lighting a raider again by one number.

**Tests.** `BaseStationScreenTests`: the siege's raiders stand between 500 and 1,200 m from the axis, where the test held them to more than a kilometre, and each is drawn with a lamp share of 0. `Tools/StationModels/Check.py` reads the edited file clean.

**How it was measured.** The distances and the boxes are read from the preview driver's draw lists of `base-siege` at the three size classes, and the pictures are the software preview's (`Tools/ScreenPreview`), which is not a GPU capture. The C++ tests were not run where the change was made: they run on Windows in CI.

## Amended, 18 December 2026: the free site's part, and its girth (D357)

By the owner's choice of 18 December 2026 on the models review of that day (its backlog's B6): the free site's part was an open ring of struts 16.4 m out from the axis, which read as scaffolding left behind and cost 2,886 vertices a part, three or more of them on every first screen. It is rebuilt (`Tools/StationModels/Edits/Collar.py`) as a length of spine of 6 m radius between two plates of 7 m, with six stub arms 1.2 m square reaching to housings between 11.4 and 12 m from the axis, each holding a lamp strip 0.5 m by 1.5 m. Its `Top` is at 14 m as before, so nothing above it moves. It is 1,056 vertices and 536 triangles, and its accent, one band on the spine, is 2.0% of its surface.

**The girth.** `COLLAR_GIRTH` is {7, 13} where it was {16, 23}: the core is the plates' radius, which is where a callout's hairline ends and what the section's box for the sky's share is taken from, and the reach clears the housings by a metre. A free site always stands between the keel and a module, both wider than it, so its reach sets no frame. The review's sentence was "about {12, 14}"; the core at 12 would end a callout's hairline in the air between two arms, so it is the body's, as the Dock's is. That is the leader's reading.

**The lamps.** A planned site already drew its part with a lamp share of 1 and a free one with 0 (`BaseStation.cpp`), so the six strips light when a site is planned and are dark lenses on a free one (ADR-072, D360), with no change to the code that sets the share.

**Checked.** `Tools/StationModels/Check.py` reads the file clean. In the software preview the first screen's three free sites read as the spire's own, and a planned site shows its strips lit. `Tests/GameAppTests/StationTable.h` keeps a box for this part of 16.4 m, the old ring's: it is a fixture of its own that reads no file, the tests that use it could not be run where the change was made, and it is left as it was.

## Amended, 15 December 2026: the ships at the station (C-18)

`Game/Station.md` section 4 is built. Each ship of the base's that is docked here waits at the station as its own hull from the baked table (the survey ship, the settler, the guard ship and the freighter, `HullOf`), and the trader's while it calls (D125). All of them are at true scale (D302); no hull is enlarged. They replace the docked darts beside the Dock's or Command's callout, which C-16 drew in the meantime.

**Where a ship waits** (`PlaceShips`, `Tools/StationModels/README.md` section 4). With a Dock, a ship's tail is at its arm's berth, 55 m out and 6 m up the arm, and its nose points out along the arm. Each ship has a slot:
- the first slots are one at each arm, the topmost arm first;
- the next two are Command's berths (D97): along the lock's face at the lock's height, to either side of the seat's ship, each nose out to its side;
- the rest are in line beyond the arms' ships, an arm at a time, `SHIP_LINE_PITCH_METERS` (130 m, the longest hull and a gap) apart.

A ship keeps its slot while it waits, so nobody moves when a ship leaves. Without a Dock, every ship waits at Command's berths, each pair further out from the face. Command's berths lie along the face rather than nose up the spire: a 120 m settler standing up beside Command would stretch the Dock's shot over most of the station. They come before the line beyond the arms, whose ships reach 300 m out and would shrink the station at rest.

**The seat's own ship** stands at Command's lock while the seat is docked here (`BaseSnapshot::seatDocked`, from `SeatLocation`). It is not sent from the base and takes no tap.

**The trader's ship** is drawn at the first free slot for one hour of the game's time after it docks (`TRADER_AT_DOCK`), as the seat heard it (`BaseSnapshot::traderDocked`, from `ReadTrader`). The rules trade at the moment it docks and send it home, so the hour is a stated choice of the screen. It calls at the home base alone, and it is never the base's to send.

**The Ships panel opens the Dock.** A tap on the panel's heading opens it, and the camera glides to the Dock; another tap closes it, and the camera glides back. The camera is also at the Dock while the send sheet is open on a ship. The glide is a real camera move (`StationCamera` with a `StationGlide`):
- **The camera goes in and round.** It moves in toward the Dock's shot, its distance closing by the same factor each moment, and round the spire by `DOCK_ORBIT_RADIANS` (−0.4 rad, against the station's turn at rest, so the arms stand about 45 degrees from the screen's plane). It keeps its focal length.
- **What stays fixed.** The stars stay put in the world, the camera's sky being the resting camera's `Sky(orbit)` (C-22). The star stays fixed in the world where `StationStarSeen` puts it from the camera at rest, so the station is lit as before. The ice is lit per pixel through the glided camera's `NearBody` (ADR-073), so its terminator follows the camera's azimuth. Hollin moves with the sky. The limb, 200 km below, does not move for a few hundred metres of the camera.
- **How it moves.** The glide takes 1.2 s (`DOCK_GLIDE_MILLISECONDS`), eased in and out, at the display's pace, and then the view rests (D306).
- **The callouts give way.** The hairlines fade with the glide, and past half of it the marks give way to the ships.
- **What the Dock is seen as.** The arms are seen three quarters on, so each hull shows its nose and a flank. The shot keeps the whole of every ship and the section they wait at in the station's area (`DockShot`).

**At rest the camera frames the station and the ships waiting at it, and no more** (`ShipsReach`, corrected on 15 December 2026 after C-18 shipped). A station with no ship docked is framed exactly as C-19 framed it. As C-18 first shipped, the camera at rest framed the Dock's places: Command's two berths, sized for a 120 m hull, were framed even with no ship and no Dock. That left a Command 1 station small and low in its area, with the limb out of view, on every size class. With ships docked, the frame takes in the drum their hulls sweep round the axis, so a ship never reaches over the callouts or the panels. When a ship comes or goes, the frame eases to its new size over the glide's 1.2 s, at the display's pace, and never jumps. A ship leaving is framed at its berth until it has gone. **The Dock's shot frames the Dock's places** (`FramedBerths`): every arm's first place and Command's two, each sized for the longest hull, empty or not, plus any occupied place beyond them. The view at the Dock stays put as ships come and go. **The camera's pitch is chosen so that the horizon stands on Cradle's start line** (amended by C-20, below): a station framed as above looks down by whatever keeps its limb's strip as Cradle's station at the start has it in the same box.

**How large the ships get is bounded by true scale.** At the Dock a ship is drawn about twice as large as at rest, on a station about 400 m tall framed as on the tablet (`TheGlideToTheDockIsACameraMoveThatFramesItsShipsLarge`). A settler's 120 m out from a 55 m arm sets the width the shot must keep, so the gain is that and no more while the whole ship stays in view. A steeper orbit, at −0.8 rad, gave 2.7 times, but it turned a ship at the first arm nearly nose away from the camera, and its silhouette was lost. It is less on a short station, which is already large at rest, and on a phone, whose width binds. On a phone, ships in line beyond the arms can be smaller than a fingertip there, and their touches overlap. The rule where touches overlap is that the smaller touch is laid last, so it takes the tap. The Ships panel's rows send them all the same. A larger gain would need the shot to crop the long hulls at the edge of the view, which is not built.

**The Ships panel's rows keep a ship's name and where it is apart** (`LayOutNamed`). The name is whole, set down to 70% of its size where a phone's column is narrower than it (`SHIP_NAME_LEAST`). Where it is stands to the right of the name where it fits; on a phone or a tablet it goes under the name where it does not, and it is cut short with "…" only after that. The heading's title and count stand apart the same way on its one line (`AShipsNameAndWhereItIsNeverOverlapInTheShipsPanel`).

**A tap on a ship** opens its send sheet, as its row in the Ships panel does. Each ship of the base's takes a touch round what it covers on the screen, a full target at the least (`BaseLayout::dockShips`). At rest a site's mark beside the station takes a tap over a ship, which is a few pixels there; at the Dock the marks have given way. The send sheet itself is unchanged.

**Leaving and arriving** (`LeavingBerth`, D193):
- **A ship leaving.** A ship the report newly has flying from here backs off its berth on its thrusters at 0.02 g, then its drive takes it out along its nose at its kind's thrust (`ShipThrustMilliG`), each at constant thrust. The screen shows this 12 times faster than it happens (`SHIP_LEAVE_TIME_SCALE`). The back-off is 24 s of the ship's own, which is 56 m, and the drive another 36 s, from 1.9 km at 0.3 g to 6.4 km at 1 g. So the whole of it takes 5 s on the screen, at the display's pace, before the map has the ship.
- **A ship arriving.** A ship newly docked from a flight here does the same backwards.
- **What is not drawn.** No plume or beam is drawn: there is nothing in a vacuum to light one (D193). A faint drive glow was left out as well: nothing in the design says what these drives burn, so nothing could justify a glow's colour or strength.
- **A screen that was away.** A ship's move is followed only from a snapshot within ten minutes of the game's time of the last one the screen drew. A screen that was away replays nothing. A screen at rest draws no frame until something changes, so the game's time is the measure, not the screen's clock.

**Tests.** `BaseStationTests`:
- each kind's hull at the table's size;
- the ships at the arms nose out, and in line beyond by slot;
- without a Dock, at Command beside the seat's ship;
- a leaving ship's back-off and drive at its thrust;
- the glide is a camera move with the orbiting sky (D307) and the ships larger;
- the horizon is kept because the orbit is about the spire's axis along Cradle's local vertical: the ray through the horizon's pixel dips by the horizon's depression from the camera at rest and gone round, which fails if the axis is ever tilted;
- the light stays in the world, so as seen it turns with the orbit and the lit faces move; the ice below is lit through the glided camera's near-body view (ADR-073), so its terminator follows the camera's azimuth.

`BaseStationScreenTests`:
- each ship's hull, the seat's at the lock, the trader's for its hour, and a tap at the Dock opens the ship's own send sheet at every size;
- the Ships panel's heading glides the camera there and back at the display's pace, and the camera stays at the Dock while a ship's send sheet is open;
- a ship sent backs off and leaves while the others keep their berths and the frame never jumps, one arriving comes in, and a screen that was away replays nothing;
- a station with no ship is framed at rest as C-19 framed it, its box and its horizon pinned to C-19's numbers at three sizes on both views (the limb's radius follows the body's area, which C-26 changed, and is not pinned) (`AtRestAStationWithNoShipIsFramedAsBeforeItHadShips`);
- a ship coming or going eases the frame at rest and never steps it, and the frame comes back to the station's own (`AShipComingOrGoingEasesTheFrameAtRestAndNeverJumps`).

**Previews.** All of them have the Ships panel open:
- `base-dock`: a survey ship, a guard ship and a settler at a Dock of 2, with the trader calling;
- `base-dock-survey`, `base-dock-settler`, `base-dock-guard` and `base-dock-freighter`: each hull docked alone;
- `base-depart`: the freighter caught 2 s into leaving, its back-off done and 56 m clear of its arm.

In `Shoot.py` they are `t-dock-rest`, `p-`, `t-` and `d-dock`, `t-dock-survey`, `t-dock-settler`, `t-dock-guard`, `t-dock-freighter` and `t-dock-depart`.

## Amended, 18 December 2026: a ship takes the first berth no hull crosses (D359)

The models review of 18 December 2026 found hulls crossing on a full Dock (`Design/Reviews/2026-12-18-Models/`, item B8 of its backlog). Two arms on one side of the Dock stand two hubs apart, 24 m by the hub's `Top`, and a Settler is 35.4 m through: beside anything but a Freighter it stands in the other hull. The Trader at Command's face was lost against Command's wall. The owner ruled that which berth a ship has is the view's to choose (D359): the simulation holds how many berths there are and how many are used (`BerthsOf`, `BerthsUsed`) and never which ship is at which, so the rule touches no save, no order and no report.

**The rule** is `BerthSlotFor`, which `BaseScreen::ReadBerths` asks for each ship as it comes. `PlaceShips` and its order of slots are as they were, and a ship still keeps its slot while it waits, so nobody moves. A ship that comes takes the first slot free, in that order, that no hull crosses:

- At an arm, or in line beyond one, a place is clear when the two hulls' half-heights together are under the two hubs between them (`HullSizeOf`, the geometry's `dockHubTop`). The ship beside a place is the one on the next arm of its side, two arms up or two down, as far out in line. The arms of the other side are across the spire and cross nothing.
- By the half-heights as built (Freighter 5.5 m, Survey 10.5, Guard 11.5, Trader 12.1, Settler 17.7), a Settler clears a Freighter and nothing else, a Trader clears everything but a Settler and another Trader, and the other three clear each other. A Settler with no clear arm waits in line beyond the arms, where the same test holds.
- A Settler and the Trader take neither of Command's berths while there is a Dock.
- Without a Dock, Command's face is the only berth, and the first slot free is taken, as before.

**The Trader at an arm is a reading.** The backlog's sentence gives the visiting Trader "the first free place on the line that passes the pair test". Built, it takes the first free arm that passes, and the line beyond the arms when none does: a caller standing off beyond an empty arm would read as not docked. It is the leader's reading until the owner rules on it, and it is one condition in `BerthSlotFor` either way.

**Tests.** `BaseStationTests::AShipTakesTheFirstBerthNoHullCrosses`: ten ships come to a Dock of five arms in an order that fills it, each takes the slot the rule gives, every pair that stands beside another clears it, a Settler that comes when a slot has been left takes that slot again, and a station without a Dock gives the first slot free. The rule's arithmetic was run on Linux against the same cases before it was committed. No test of the screen's that docks a Settler or the Trader holds a ship to a place the rule moves: read, not run, as those run on Windows.

**Not done.** The review's own test, its overlap script over a full station and every pair of hulls, edge against triangle, is the review's tool and is not in the build.

## Amended, 15 December 2026: the other bases' framing (C-20)

**The horizon stands on one line in each box** (`StationPitchOnLine`). Until C-20 the camera looked down by the horizon's depression less half its field, so the horizon lay on the foot of the camera's own view. Framing the station in its box then put the horizon wherever the station's shape left it. A shorter spire, or a body with a shallower horizon, could push the limb nearly off the screen: an outpost on Veil drew its horizon 30 px above the foot of a tablet's 1,706.

The rule now is that the line is where Cradle's station at the start puts the horizon, in the same box. Cradle's start here means the keel, three free collars and Command 1, over Cradle, at the old pitch. Each station is framed in the box as before. Its camera's pitch is then found, by bisection between level and the horizon at the top of the view, so that the horizon crosses the station's axis on that line. If no pitch in that range reaches it, the nearest end is used.

The pitch is the camera's choice. The horizon's depression is still the orbit's (D193), so the limb's curve and its light are unchanged. Cradle's start gets the old pitch itself, so C-19's pinned framing does not move. `AtRestAStationWithNoShipIsFramedAsBeforeItHadShips` passes unchanged.

**One line per layout, not one share.** The owner's reading asked for the horizon's share of the body's area at Cradle's start, measured. There is no single share. On the six pinned views it is 0.214, 0.047 and 0.195 on the developer's phone, tablet and desktop, and 0.086, 0.094 and 0.195 on the Outpost tab's. This is because the station's box, and how the station fits it, differ by layout. So the line is measured in each layout's own box, which is the only reading under which Cradle's start keeps its pinned numbers on all six.

**Measured**, in a box of 1,000 × 1,250 px on a 2,560 × 1,706 frame (`StationPitchOnLine`, the preview's build):

| Station | Height | Horizon's depression | Old pitch | Pitch now | Horizon, old → now |
|---|---|---|---|---|---|
| Cradle at the start | 130 m | 26.53° | 16.53° | 16.53° | 1,486.4 → 1,486.4 px |
| Cradle, Command 4, eight collars | 208 m | 26.53° | 16.53° | 16.65° | 1,495.4 → 1,486.4 px |
| Veil, Command 1, one collar | 102 m | 22.19° | 12.19° | 13.93° | 1,624.2 → 1,486.4 px |
| Marrow, Command 1, one collar | 102 m | 31.00° | 21.00° | 22.34° | 1,588.5 → 1,486.4 px |

How far a station moves depends on how its box binds it. In that sample box a grown Cradle moves by 9 px. On the preview's tablet (2,560 × 1,706, the Outpost tab) the same Command 4 Cradle's camera goes from 16.53° to 15.18°, and its horizon at the axis from y 1,447 to y 1,549, 102 px lower: its taller spire had raised the limb above where Cradle's start keeps it. That was measured from the near ground the preview draws (`t-base-command4`). [Design/Mockups/OtherBases/](https://github.com/Zwaliebaba/VectorZero/blob/c7a5750be499171e754f780fe4317bb2b46d8039/Design/Mockups/OtherBases/) has its tablet frame before and after.

**Each base over its own body.** `BaseSnapshot::bodyRadiusMeters` comes from the system's radius on the system screen. `StationPlan` carries it, with its orbit's height, and the camera's horizon, `NearBody` and pitch read them. Every station is drawn 200 km above its body: that is an assumption, not a rule (ADR-050's amendment of this date). The body's palette is `SurfaceFor(place)`: Veil is rust with its air's rim, and Marrow is ash without air. The arrival keeps Cradle's fixed figures.

**Tests.** `BaseStationTests.EachBaseStandsOverItsOwnBodyAndKeepsTheStartsStripOfItsLimb` checks:
- 26.5°, 22.2° and 31.0° below the level over Cradle, Veil and Marrow;
- Cradle's start at the old pitch exactly;
- a grown Cradle, Veil and Marrow each off the line at the old pitch and on it, within half a pixel, at their own.

`AnOutpostsCommandStopsAtFourSoItHasFewerCollars` already holds the shortened spire. The Command cap and the site count are the rules', an outpost's because it is an outpost (D314), and the screen draws what the snapshot gives.

## Amended, 17 December 2026: a tablet with its keyboard, and the limb kept in view (D324)

**What the owner saw.** On a Surface with its keyboard on, the Outpost tab drew Cradle a third as wide as on the same Surface used by touch, low in its area, with the limb under the screen's foot and the Ice works' and the Mine's hairlines running off it. Windows reports such a machine in its mouse mode, so ADR-048 lays it out in three panes, and the station took the desktop's columns of labels (D304). On a 274 mm screen those columns leave the station's box 41 mm wide: the preview's Surface (2,880 × 1,920 at 267 dpi) put the box at 435 px, against 1,036 px by touch. The camera frames the station by the box's width there, and stands back for it; with the start's pitch the horizon then lies far below the station's foot. The line it is held to (C-20, above) is Cradle's start in the same box, which binds the same way, so the line itself was at y 2,030, under the area's foot at 1,844.

**The columns of labels need a desktop's area** (`STATION_LABEL_AREA_MILLIMETERS`, 180 mm). Three panes are still the size class's to choose; the base screen draws its marks without labels, as a tablet does, where its area is narrower than that. The preview's desktop (3,200 × 2,000 at 192 dpi) has an area of 293 mm and keeps its labels; the Surface's is 135 mm, a 13.5-inch laptop's at 150% 144 mm, and the preview's tablet in mouse mode 135 mm. The rule reads the area, not the words, so a status that grows never turns the labels on or off.

**The limb never leaves the view** (`StationPitchOnLine`'s lowest line, `LIMB_LEAST_MILLIMETERS`). The line is taken no lower than 5 mm above the area's foot, so wherever a box binds the station by its width, the camera looks down by more until that much of the limb stands in view. No pinned framing moves: the nearest, the developer's tablet, keeps 8.1 mm of the limb.

**Tests.** `ATabletWithItsKeyboardKeepsTheStationLargeAndTheLimbInView` drives the tablet bench in mouse mode: no labels, the station as wide as by touch (983 px; 366 px before), the horizon in the window (y 1,520 of 1,830; 1,970 before), and the desktop bench keeps its labels with the mouse. `StationPitchOnLine`'s test adds a narrow box on the Surface's frame: Cradle's start at the plain pitch puts its horizon at y 2,030, off the screen, and on a lowest line of 1,800 its own pitch puts it there within half a pixel; a line above the lowest is kept. `AtRestAStationWithNoShipIsFramedAsBeforeItHadShips` passes unchanged. The figures were read from the Linux preview against the game's code and from the test's own fixture; the device run is the owner's.

## System Map review (D325)

The chamberlain builds the survey review from the seat's hint and the existing flight planner. The rail carries readiness explicitly so it never infers an action from words or promotes a settler. One ready survey moves above offers only when there are no decisions or store losses. Its changing arrival time cannot restart the new-item marker. The whole card remains one focus target. Its ship jump opens the existing send sheet with the suggested destination first. The sheet owns submission.

The map reads the original home from the outpost reports because the camera puts the last visited outpost first. Home has its own cyan shape. Champagne strokes decorate the game mark and navigation heading. Steel identifies actions and amber remains available for attention. The shared header equalizes the store columns only after all rates fit at the same width.

## Amended, 18 December 2026: the build frame is four gantries with work lamps (D357)

By the models review of 18 December 2026 (its backlog's B7): the frame was a closed octagonal cage, its faces 31.4 m from the axis, with a ring at the foot, the head and half way up, and arms reaching in to 26.5 m. Stretched as the game stretches it, it passed through its own module at 16 of the 32 levels a family can stand at, by the review's count (`Reviews/2026-12-18-Models/Evidence/Agent4/Challenge.py frame`), and nothing on it said that work was going on.

**The part.** `Tools/StationModels/Edits/BuildFrame.py` keeps the eight post sleeves and the sixteen node blocks as they were and moves each 2.8 m out along its diagonal. The faces that look along X and along Z are open, 30 m wide where the cage's faces were 26 m: a Habitat's and Command's radiators, a Dock's arm and a Lab's booms reach out through them. The four faces that remain are gantries: two posts, a beam between the node blocks at the foot and at the head, and two braces 0.7 m wide that cross in two layers. The mid-height ring, its arms and pads, and the accent bands round the node blocks are gone. The nearest any member comes to the axis is 33.7 m, against the 32.94 m the Shipyard's corner blocks reach; the farthest vertex is 38.2 m, where it was 36.0 m. The file is 1,472 vertices and 1,472 triangles, where it was 2,848 and 3,136, in `panel`, `truss` and `lamp` alone.

**The lamps.** One post of each gantry carries a dark housing between its node blocks, with a strip of `lamp` 1 m wide up its outer face and up its inner face: 86.7 m2 of lit face, 2.6% of the part. They are faces that glow and no light of the scene's, so they cost no shadow map. Every strip runs up its post, so a frame stretched to its section's height, 0.6 to 6.8 times, has longer strips and no other change to them. `StationInstances` draws the frame at the plan's lamp share where it drew it at 0: lit while a build runs, round a rising module that is dark and round a lit one alike, and at a quarter while the station recovers (D284).

**The leader's readings.** Four housings with two lit faces each, where the review's seats asked for four strips, eight, or one on every post: a strip on one face of a post is hidden from half the views. Braces that cross where the old face had two that met at a node half way up: the node went with the ring. And the tiling the review holds back (drawing copies of a 12 m frame, to keep the stretch near 1) is not built: a node block is still 0.6 to 6.8 times its own height.

**Checked.** The review's count on the new file reports no module triangle crossed at any of the 32 levels. `Tools/StationModels/Check.py` reads the file clean, and `Render.py --backfaces` shows no face of it from behind. In the software preview's `base-building` frames, which are not a GPU capture, the strips are 418 pixels on the phone and 2,575 on the tablet at a luminance of 214 of 255, above the 199 that 99.9% of the section's other pixels stay under; of the section's 200 brightest pixels they are 96% on the phone and 93% on the tablet. Round the Shipyard, which is itself a lattice with banded nodes, the frame is still read mostly by its lamps and its dark posts: that module's own look is the review's A1-12 and is not part of this change. `BaseStationTests` asks that the frame of a rising module is drawn with a lamp share of 1; it was not run where the change was made.

## Amended, 18 December 2026: patterned tiles back on the free site and the build frame (D363)

`Collar.py` and `BuildFrame.py` wrote their parts with every new face on the sheet's plain tile, which is one flat colour. The parts they replaced carried patterned tiles: the free site 24 clamps and 6 access panels, 103.3 m2, and the build frame 8 access panels and 4 grilles, 123.9 m2, beside the clamps on its 16 node blocks, 91.8 m2, which it kept. The owner asked on 18 December 2026 whether other textures were missing, was told of these two, and asked for the tiles back.

**What is laid** (`Tools/StationModels/Edits/Decals.py`, without Blender). A tile stands as it stands on the seed's parts: it is the top of a block 0.25 m proud of a wall, with the whole tile across the top from 0.04 to 0.96 of itself, the block's four sides on the plain tile, and no bottom, since that face would lie inside the wall.

- **The free site.** An access panel 2.2 m square, in `hull`, in the middle of each of the six lower faces of the spine that carry no arm. A clamp 1.4 m by 2.0 m, in `panel`, under the arm of each of the other six and on each of the twelve faces above the band. That is 79.4 m2 on a patterned tile where the rebuilt part had none. The file is 1,536 vertices and 776 triangles, where it was 1,056 and 536.
- **The build frame.** Up each of the two side faces of a lamp housing: an access panel, a grille, an access panel and a grille, each 1.8 m by 0.9 m, in `panel`. That is 51.8 m2, which with the clamps makes 143.6 m2 on a patterned tile. The file is 2,088 vertices and 1,616 triangles, where it was 1,448 and 1,296.

**The stretch.** The frame is stretched 0.6 to 6.8 times along the spire, and a tile on an upright face is stretched with it. A block 0.9 m tall is square at a stretch of 2, the middle of that range as a ratio; round a Shipyard, at 2.4, it is 1.8 m by 2.16 m. At the range's ends a tile is drawn 3.3 times too low or 3.4 times too tall, and the grille's line of lettering with it. The old frame's grilles lay flat on its platforms, where the stretch did not reach them; the new frame has no such face.

**The leader's readings.** Where each tile stands, and how large: the owner chose the kinds of tile and the two parts. Less surface is patterned than on the parts replaced, 79.4 m2 for 103.3 m2 on the free site and 143.6 m2 for 215.7 m2 on the frame. The frame's housings would hold more than four tiles a face; four is the leader's choice, so that the housing still reads as a housing. On the frame the tiles are `panel` on a `panel` housing, dark on dark, as the clamps on its node blocks are: the frame has no `hull` since it was rebuilt, and none is added.

**Checked.** The script asserts that every triangle of both parts winds the way its normal looks and that `Lettering.py`'s test finds no lettered tile mirrored, and a second run refuses the files. `Tools/StationModels/Check.py` reads the models clean: 28 parts, 90,089 of 100,000 vertices, 105,071 triangles and 5,946,840 of 6,500,000 bytes as a table, where they were 88,969, 104,511 and 5,881,880. `Edits/Enclosed.py` counts no face of either part to take out, before and after. Over all parts the surface on a patterned tile is 33,647.6 m2, where it was 33,516.4 m2. In the software preview's `base-start` and `base-building` frames on the tablet, which are not a GPU capture, the largest a tile is drawn is 12.9 by 15.4 pixels for the free site's access panel, 9.1 by 12.8 for its clamp, and 13.5 by 15.7 for a tile of the frame's round a Shipyard, of a frame 2,560 by 1,706: they are fine detail at the base view's distance, and the frame's are hard to tell from their housing there. Nothing of it has run on a GPU.

## Amended, 19 December 2026: the seat's ship's hull narrowing forward (D366, D367)

The owner saw today's hull of the seat's ship and the models review's two block-outs in the arrival film's shots and at their small sizes in play. On 19 December 2026 they chose the block-out that narrows forward, its mass aft (D366). Asked what its build left open, they chose the same day to keep the side tanks pale and to stand the ship's four lights along its new roof lamp trough (D367). Nothing of this amendment has run on a GPU. Its pictures are from the software preview and from a flat clay drawing of the file alone.

**What is built** (`Tools/StationModels/Edits/SeatShipHull.py`, without Blender). The edit keeps every shell of `SeatShip.glb` that starts aft of z = 5 m: the bell, its chamber, the radiators and their clamps. It also keeps the two side tanks and the docking collar under the belly, and takes out the rest, 710 triangles. In their place it lays the block-out's stack, each face wound once and mapped to the sheet's plain tile. From the nose aft:

- a sensor head and boom;
- a bow plate;
- a crew drum 3.4 m across and 5 m long, 24 sides, with a dark band round it that carries four windows in `glass`;
- a neck 2.2 m across between two reveals;
- the body, 3.88 m across as the hull was, 12 sides, from z = -5 to 8.75 m;
- a reveal, then a skirt narrowing to the bell's block.

On the roof stand a lamp trough 6 m long, a service trench, and a dorsal port in its `accent` collar. The tanks move 3.5 m aft on two struts each.

**Faces put back.** The old hull had covered faces of the tanks, the collar, the radiators' roots and the bell's block's front, and `Edits/Enclosed.py` (the review's H11) had taken them out. The narrower body shows them again. The edit puts back the 507 triangles that edit took from these shells, from the file of commit d24f8a4, and of the bell only its block's front. Then it takes out the 128 faces the new body covers, by `Enclosed.py`'s own rule. `Enclosed.py` run afterwards finds nothing more to take.

**The leader's readings.** The block-out was a drawing, so four things in the build are the leader's:

- The windows are `glass`, which the game lights as windows, where the block-out drew `lamp`. They are two-sided, since their edges stand off the drum.
- The block-out had a cone of `truss` aft of the body, a stand-in for the thrust frame. In the film's bell shot it read as an open socket over the bell, so a skirt in `hull` closes it.
- The dorsal port's collar reaches down into the roof, where the block-out's stood clear of the roof's sloping faces.
- The lights stand 0.1 m above the trough at a quarter of its lamp apart, at z = -3.6, -2.2, -0.8 and 0.6 m. Their kind, colour and strength are as they were.

**What it does to the ship.** The file goes from 4,927 triangles before the chamber, and 5,055 after it, to 5,316, with 6,857 vertices and 604,500 bytes. Its bounds do not move: 10 by 14.8 by 30 m. The ship's surface goes from 1,049 m2 to 776 m2. Its shares of the materials are now:

| Material | Before | After |
|---|---|---|
| `hull` | 48.0 % | 60.8 % |
| `panel` | 22.5 % | 21.7 % |
| `truss` | 8.7 % | 12.0 % |
| `accent` | 16.0 % | 4.3 % |
| `glass` | 4.3 % | 0.6 % |
| `lamp` | 0.5 % | 0.6 % |

So the ship meets the review's 2 to 5 % of `accent` without moving its bands. The bell and the hot face do not move, so `MakeExhaust.py --check` finds nothing to write.

**In the film.** The software preview's tablet frames were drawn from the same draw lists with the file before and after, without the lamps' lights. The share of the frame that changes by 4 levels or more is:

| Frame | Share changed |
|---|---|
| Shot 2 at 10 s | 1.47 % |
| 72 s, the bell shot | 10.43 % |
| 96 s | 0.20 % |
| The tablet at the dock | 0.01 % |
| The phone at the dock | 0.00 % |

**Checked.** `Check.py` reads the 28 parts clean: 90,458 of 100,000 vertices, 105,460 triangles, and 5,970,696 of 6,500,000 bytes as a table. `TestCheck.py` passes every case. The script asserts that every triangle winds the way its normal looks, and it refuses a second run. Under the Linux stand-in, the suites that read the ship pass: `ArrivalTests` 72, `BaseStationTests` 26, `LightBenchTests` 5 and `BaseViewTests` 119.

## Amended, 27 December 2026: a works tapped opens the ground, and a sheet over the rail where the middle is narrow (D440)

**The tap.** `ShowStation` notes a tapped Mine or Ice works that has a run, which only home's have, and `Show` opens the ground on its field with `OpenGroundAt`. Where the base has no ground, or the works stands on no field, its site's sheet opens as before. `GroundSheetResult::works` asks for the works' own sheet; `BaseScreen` keeps the site it came from, and a close, an order queued or a build canceled there opens the ground again.

**The rail.** `sheetOverRail` was the tablet's alone. It now holds in landscape for the ground's sheet on every size, and for any sheet where the screen less the rail's open column, the left column and the sheet leaves under `STATION_ROOM_BESIDE_SHEET_MILLIMETERS`, 120 mm. It reads the rail's open column whether the rail is open or folded, so folding it never moves a sheet from one place to the other.

**Why it was missed.** The preview's sizes were a phone, a tablet by touch and a 423 mm desktop. A 13-inch 2-in-1 with its keyboard on is 274 mm wide and has three panes (ADR-048), which none of them is. `Tools/ScreenPreview` gains that size as `laptop`.

**Measured** in the software preview, the surface's diameter on each size:

| Size | Before | After |
|---|---|---|
| Laptop, 2880 × 1920, 274 mm | 20 mm | 127 mm |
| Desktop, 3200 × 2000, 423 mm | 147 mm | 236 mm |
| Tablet, 2560 × 1706, 274 mm | 127 mm | 127 mm |

## Amended, 27 December 2026: the ground takes the whole screen (D442)

**The stage.** `BaseScreen::Show` hands everything below the top bar to `ShowGround` while the ground is open, and returns before it lays out the stats, the queue, the rail or a sheet. So the ground no longer counts in `sheetOverRail`, and the paragraph above on the rail holds for the other sheets alone.

**The terrain** is `DrawList::FillSurfaceNear`, the close view of a body that the arrival uses (C-19), looking straight down. No shader changed. The disc the fields lie on spans 0.3 radians of the body's round, from an eye 6 radii from its centre, so that on a wide screen the horizon lies outside the corners; a tall screen's corners lie farther out than its disc, and it spans 0.2.

**The card** is drawn by `GroundSheet::ShowCard`, whose height follows what it holds. It gets the works' next level as the `SiteOffer` its site's sheet would show, and `GroundSheetResult::upgrade` asks for it. `GroundSheetResult::works` now asks for the works' own sheet only while a build is queued on its site.

**Measured** in the software preview: the disc the fields lie on is 157 mm across on the laptop's size, where D440 left it 127 mm.

**As amended by D462 (ADR-102):** the terrain is a pipeline of its own on a slant, and on a wide screen the card stands in a side panel. The stage and the card's orders are as above.

## Amended, 28 December 2026: the leaning view and its tags (D455)

The owner chose, from three pictures made with the game's own models, the station lying across the frame, and that the station itself stays upright on its body. This replaces, on every screen wider than a phone, the upright framing at rest (C-18, C-19), D304's columns of labels and D324's rule for them. A phone keeps all three as they were, as does a room between the stats and the rail under 60 mm either way (`LEAN_LEAST_ROOM_MILLIMETERS`).

**The camera** (`StationLean`, `STATION_LEAN`). Its axis points 0.5 degrees over the body's horizon, it is rolled by 30 degrees about that axis, and its field is 28 degrees. `StationCamera` finds the outline of the station's drums as the rolled camera sees them and fits it to the room, in its middle, so `StationPitchOnLine` and its lowest line have no part in it: the horizon crosses the frame by construction. `HorizonAt` is now closed form, from the camera's own axes, for the upright view as well. The station rests turned by 35 degrees. A drag turns it, the glide to the Dock keeps the roll, the focal length and so the limb, and the approach from the map ends exactly on the rest. The film of the arrival is not touched: it hands over through black.

**The body** is drawn over the whole area, and `BaseLayout::body` is the ground's part of it.

**The tags** (`PlaceStationTags`, `GameApp/StationTags.h`). A tag is a plate one touch target high with the mark, the name and the level. Each takes the best place of a grid over the room: near what it names and no nearer than 7 mm, off the other plates, off the sections and the ships at them where there is room, and with its line across no other where that can be helped. The others stay where they are meanwhile, over four rounds. The same station gives the same places, and they are worked out again only when something they stand by changes. With nine sites at Command 4 a line may still cross the spire.

**The words** at the left and the rail stand on a shade of the background's colour over the ice, which now runs under them. `TheBodyLeavesTheStatsClear` holds the disc off them only where the station is upright.

**Tests.** `BaseStationTests` holds the leaning camera's place, limb and glide, `HandoffTests` the approach onto it, `StationTagsTests` the tags' places, and `BaseViewTests.TheLeaningStationFillsTheRoomTheScreenLeavesItOverItsGround` the whole. Changed by this decision: `AtRestAStationWithNoShipIsFramedAsBeforeItHadShips` holds the phone alone, `EachSitesCalloutStandsBesideTheStationAndJoinsWhatItNames` the callouts beside the station on the phone alone, and `TheOutpostHasItsNameItsStatsAndItsSites` and `ATabletWithItsKeyboardKeepsTheStationLargeAndTheLimbInView` read the tablet's tags.

## Amended, 29 December 2026: the plates and the tighter title (D459)

The owner chose the panels' style and the tighter of two layouts from pictures beside the concept.

**The plate** (`Ui::Plate`) is three shapes: a gradient box that keeps its alpha and loses its colour towards its foot, one stroke, and a bar along its top edge. `Ui::Sheet` draws the same with the alpha it is given, so every sheet changed with it and no caller did. It costs two shapes more a panel, and no pipeline and no texture.

**Tracking.** `TextStyle::trackingEms` is the room after each letter, in ems. `TextSystem` sets it with `IDWriteTextLayout1::SetCharacterSpacing` when it makes the layout, and it is part of the layout's key, so `Measure` counts it and nothing beside a tracked word is overrun. The preview adds the same in its measure and its drawing.

**The figures** (`BaseScreen::ShowFigures`) take the room their words need and share what is left. `BaseLayout::budgets` and `BaseLayout::power` are the two targets, as tall as a touch target.

**The queue.** Off the phone, `ShowQueue` puts a section's name, count and action on one line one target high. `BaseLayout::queueConstruction` and `queueResearch` are the actions as before, and tests tap those, because the word "Queue" now stands twice.

**Tests.** New: `BaseViewTests`' one row of figures, `UiTests`' plate and `TextSystemTests`' tracking. Changed by this decision, for their words and places: `TheOutpostHasItsNameItsStatsAndItsSites`, `QueueConstructionOpensTheFirstFreeSite`, `ANewRunForgetsTheOldRunsLab`, `AFullConstructionSectionSaysSoInPlaceOfItsAction`, `TheResearchIsARowOfTheQueuePanelWithItsProgressAndItsCancel` and `TheQueuesResearchSectionCountsTheLabsSlotsAndOpensItsSheet`.

## Amended, 29 December 2026: the phone's marks in rows (D465)

**The rows** (`BaseScreen::ShowStation`). On one column on the Outpost tab, the callouts are dealt in their own order into rows of as many 9 mm targets as the width holds, seven on a 70 mm phone, at the foot of the body's area. The station's box is what is left above them, less the limb's share. Where less than 7 mm would be left (`MARK_ROWS_LEAST_VIEW_MILLIMETERS`), the columns beside the station come back. The developer's view keeps the columns.

**The mark** is drawn at 9 mm across its halo, where it was 12.5 mm. Its touch target is the full 9 mm.

**The panel.** `QueuePanelHeight` no longer counts a phone's rows: `ShowQueuePanel` draws the first job under its section's name. Its touch target is the heading's line up to the action, 9 mm high.

**Tests.** New: `OnAPhoneTheMarksStandUnderTheStationAndLeaveItClear` and `OnAPhoneAJobStandsInItsSectionsLine`. Changed by this decision: `AtRestAStationWithNoShipIsFramedAsBeforeItHadShips` holds the developer's view alone, and `AFullConstructionSectionSaysSoInPlaceOfItsAction` and `TheQueuesResearchSectionCountsTheLabsSlotsAndOpensItsSheet` take the phone's plus.

## Amended, 29 December 2026: a standing choice is not a primary button (D466)

`Emphasis::Chosen` draws the fill of `Primary` for the one that stands of several and for a switch that is on. `Ui` does not count it as a Primary, and a hint may lie over it. The run set on a works, the works picked to move and the system map's Light use it; as `Primary` they made the debug build warn beside Upgrade's button and beside a card's View base. The test benches of the outpost and of the system screen now refuse a frame with two Primary buttons, and the preview driver prints the warning.

`TopBarResult::shownAgain` says that the tab already on screen was tapped, or its key pressed. `SystemScreen` closes the ground on it, so that the Outpost tab goes back to the station.
