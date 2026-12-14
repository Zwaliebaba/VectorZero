# ADR-047 — The design system, and the outpost as a command centre

Status: accepted for review, 9 December 2026. This ADR records the engineering half of the owner's UI/UX review brief of 9 December 2026: "Less dashboard. More command centre. The universe is the interface." The design half is in the decision log as D206, D207, D208, D209 and D210. The system they describe is `Design/UIDesignSystem.md`, and the review that led to it is `Design/UIImprovementReview.md`. This ADR follows ADR-041, which gave the outpost its look, and amends it where noted.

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
| `warning` | `#D36767` | red |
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
- OutputLost: a standing Mine or Ice works whose store is `Losing`.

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

The review's own pictures showed the tablet's body running under the stats column at two panes (`UIImprovementReview.md` 4, item 2). The body's area starts at 60% of the left column's width, so that it can reach under the panels at the lower left, which are drawn over it. The stats are not on a panel, so the body hid their values: on the tablet's 274 mm, "3 / 6" and "2 / 6" were drawn on the lit ice.

- **The rule.** The body's area keeps its left edge where it was, unless what is drawn round the body would come within a spacing of the name and its stats. Then the edge moves right as little as it must, so the body moves right and, once its area is narrower than it is tall, shrinks. What is drawn round the body is measured to the docked ships' orbit, at 1.16 of its radius, the outermost ring.
- **How.** `LeftClearOf` halves the distance 24 times. The clearance only grows as the edge moves right, since the body is centred in its area and never grows as the area narrows.
- **Where it changes nothing.** On a desktop the body is held to 85 mm and stands clear already, so it does not move. On a phone, and in portrait, the stats are one line under the bar, and this rule is not used.
- **What it costs on the tablet.** In the preview at 2560 × 1706 the body's radius falls by about a sixth, and its centre moves right by about 4% of the screen's width (measured on the before and after pictures).
- **Test:** `TheBodyLeavesTheStatsClear`, on the tablet and the desktop. On Linux, under the same stand-in, it fails with the old layout and passes with the new.
- **The picture:** `Mockups/UIReview/outpost-tablet-stats-clear.png`.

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
- **`warning` on `panel` is 4.18:1,** under WCAG AA's 4.5:1 for body text. It is the brief's value, and it is kept until the owner chooses. `#DB7272` reaches 4.71:1 (see `UIDesignSystem.md`).
- **Hover tooltips** are not built: the input model is touch-first and has no hover (ADR-008). Disclosure is by tap, selection and focus.

## Amends

- **ADR-041:** the Outpost tab's sites are no longer all diamonds; the shapes are as above. The night side is no longer 3.5%.
- **ADR-030:** the rail's sections render as Operations groups, and the queue's jobs leave the rail for one Active card.
