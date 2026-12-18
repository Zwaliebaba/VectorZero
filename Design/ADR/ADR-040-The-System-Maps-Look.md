# ADR-040 — The system map's look

Status: accepted for review, 7 December 2026. The owner's mockup of the system map, Design/Mockups/Overhaul/system-map-desktop.png (removed on 10 December 2026; in git at `78e941f`), as D175, D176, D177 and D178 decide it (`Game/System-Map-Look.md` 2.15). It amends ADR-037.

## Context

ADR-037's system screen had these parts:
- the map, confined to the home group;
- the zoom onto a body at a tap;
- a body sheet for a body without a base (D164);
- a "System" button on each planet screen's own top bar (D165);
- the Ruler's Desk's map controls, kept in a column at the map's edge.

The owner's mockup asks for more:
- one top bar with two tabs;
- the inner system, with the far places faded;
- a card for the selected body;
- the map's chrome and the rail's cards restyled.

Development is otherwise paused, so the work stays in GameApp's views and changes no model, message or rule.

## Decision

### The top bar and the tabs (D175)

**`GameApp::TopBar` is drawn by the system screen over both tabs.** It holds:
- the game's mark;
- the tabs "Outpost" and "System map";
- the two stores with their limits;
- the day of the run and the time.

Its stores are the stores of the outpost on screen, or the home's on the map. "Briefing" is in the bar where it is offered. In landscape the bar is one row; on a phone or a portrait tablet the stores and the time are a second row.

A tab tapped, or the key 1 or 2, is the same as the glide it starts:
- "System map" glides out;
- "Outpost" glides onto the planet screen last shown, or the home's.

`SystemScreen::Tab()` says which tab is open: the outpost's while a planet screen is on or being glided onto, the map's otherwise.

**A planet screen has no top bar of its own** inside the system screen (`BaseScreen::OfferSystem`). Its "System" button is gone. Its one-line summary in portrait starts with the outpost's name, which the shared bar does not carry. The pinch out past the base's widest still goes to the map.

### The map in the system screen's form (D176, D178)

**`MapScreen::SetHome(group, outposts)` replaces `Confine`.** The home group is drawn live, and every other group's bodies are drawn faded. A far place is inspected as last reported, never acted on in A.

*Amended by D199 (8 December 2026, ADR-043): disc sizes are ordered by true radius. A group drawn as one world is no longer a fixed 4.5 mm (9 mm on the Desk). It is its primary's size by `DiscRadiusMillimeters`, drawn at the primary's centre, as Hollin is. Every body's disc follows the same rule, in place of the 22 and 14 mm sizes, the shrinking to keep clear of neighbours and `PLANET_DISPLAY_SCALE`. A group whose moons are drawn apart draws its primary at its centre. A mark's target is never less than half a target across.*

Every body, far or near, takes a tap. The view widens no further than one and a half times the inner system. The inner system is the star and the home group's orbit, framed with a quarter to spare. *Amended by D185 (8 December 2026): the inner system is the star and the orbits out to the farthest of a group that can be on the map, Marrow's at 9.2 AU, framed with a quarter to spare. A group whose orbit lies beyond the widest view round the home group's orbit, as Tessaly's does, can only be pointed to at the edge. A pointer's leader line is an obstacle for the bodies' labels, as its box already was. On a tablet Marrow's label had no room beside Hollin's.*

*Amended by D193 (8 December 2026, ADR-044): Marrow is a moon of Hollin. Its ring is drawn round Hollin's centre, wherever that is, and every orbit is drawn round what it orbits. The inner system is framed to the farthest any group that can be on the map comes from the star (`FarthestFromStarMeters`), which is still Marrow's 9.2 AU at the start.*

*Amended by D191 (8 December 2026): on the system map, `PlaceLabels` is called with `_stepPastMarks`. A body's label whose four places are all taken then tries above, then below, once more, each moved on past the marks it would cover, and hangs off a leader. On a tablet Marrow's label stands above its mark, clear of Hollin's planet. Other callers keep the four places.*

*Amended by D187 (8 December 2026): on the system map the wheel and a pinch zoom about the middle of the map, as the buttons and keys do, so every zoom keeps the middle fixed. Before, they zoomed about the pointer, and at the widest view each further zoom out slid the view away from it. The Desk's map still zooms about the pointer.*

**A far place off the map keeps a pointer at its edge.** The pointer is a box with the name over the distance and light, drawn by the edge marker that tracks and journeys already had. A tap on it selects the body. `EdgePointers()` lists the places it pointed at, for tests. In Valen today that is Tessaly Reach.

**The labels are boxed.** Each has a bar at its left, the name in capitals, and a line beneath:
- for a base, "Home base · live";
- for a body without a base, whether it is surveyed;
- for a far place, the report's age;
- for the home group drawn as one world, "Home group · live";
- for the star, "System primary";
- for a track, its age.

**D169's badge.** Docked, the seat has no mark of its own. A "YOU" pill sits on the label of its base, or on its group's label while the group is drawn as one.

**The selected body is framed by four amber corners,** not the Desk's ring.

**The Desk's controls, caption line and scale row are not drawn in this form.** The system screen draws its own controls and steers the map through `FrameHome`, `ZoomStep`, `Recenter`, `Select` and `OpenLegend`. It names what it draws over the map with `SetCovered`, so that a touch there is not the map's and no label is placed under it. The map hands back the grid's length for the scale line. Under `--desk` the map is as it was.

### The body card (D177)

**`ReadBodyCard` works the card out without a window.** It returns:
- the name and the kind;
- the age of the newest report the seat holds of the body, from its outpost's, survey's or settlement's own moment;
- "Live" where the seat is docked;
- the distance and light delay from the seat.

**No new data reaches the client for it.** The age comes from reports the seat's view already held. The distance and light come from the client's own system, as `MapCaption` already worked them out (ADR-014).

**The map's selection is what the card shows.** A tap on a body selects it, and the card follows in the same frame. Escape, or a tap on empty map, puts the card away.

"View base" glides onto the base and opens its planet screen. So does a second tap on the selected base. "Send a ship here" opens D166's send sheet over the map. A far place's card has neither in A.

`SystemScreen::ChooseBody` now selects, as a tap does. A rail card of a place still glides onto a base and selects any other body.

**The body sheet and `ReadBodyFacts` are gone,** with D164's sheet:
- The survey and site facts the sheet listed are on the card instead, for a surveyed body of the home group: a compact block under the distance gives its build sites and how many are free, and when it was surveyed and whether anyone has settled it (`BodyCard::sitesLine`, `surveyLine`). A far card and an unsurveyed one have no block.
- The errands a ship can run are the send sheet's, as they were.

### The chrome and the rail (D178)

**Over the map the system screen draws its own chrome:**
- at the upper left, the title: the home group's breadcrumb, the star's name large, and "System map";
- at the upper right, the controls: the framing menu ("Inner system", "Home group"), then zoom in, zoom out and recenter;
- at the lower right, Legend and the grid's length;
- at the lower left, the card;
- along the foot, the footer: what a touch does, and the tabs' keys where there is a keyboard.

The controls are two rows in either orientation: the menu over the zoom buttons. In portrait the menu takes the row. The card is compact, and sits above the footer.

**Amended (D186, 8 December 2026).** The system map is tilted only. The Tilted and Flat switch is gone from the controls, and `MapScreen::SetFlat` and `Flat` with it. The camera's flat mode stays, because the Desk's map still has its own 2D/3D button; it goes when SA.9 retires the Desk's screens.

**`EventRail`'s cards take the mockup's style on both tabs.** Each card is outlined, and a decision is tinted and outlined in amber. Each card carries its kind label: NEEDS YOU, NEWS, IN FLIGHT, COMING UP or NEXT NEWS. The section headings over the column are gone. The header counts "1 DECISION".

**In portrait the map's rail is a sheet.** A bar at the foot reads "EVENTS · 1 DECISION" and opens the strip over the lower map. A card tapped closes it. The planet screen keeps its strip.

### Tests

`SystemScreenTests` and `BodyCardTests` cover the following. The tests of D164's sheet went with it.

- **The tabs:**
  - tapping "System map" glides out;
  - the keys 1 and 2 switch the tabs;
  - "Outpost" goes back to the planet screen last shown.
- **The top bar:**
  - its tabs and stores, and the day;
  - one row in landscape and two in portrait.
- **The card for a live body:**
  - Cradle, live, with "View base", which glides onto it;
  - Veil, with its survey and an age that counts from when the survey was made;
  - "Send a ship here" from the card, and back to the card.
- **The card for a far body:** Marrow, far, 0.60 AU, with no actions.
- **The edge pointer:** Tessaly Reach is one; Marrow, in view, is not.
- **D169:** the "YOU" badge, and "Home group · live".

The previews are `d-`, `t-` and `p-system-outpost`, `-map` and `-marrow`, with `t-system-veil`, `t-system-home`, `t-system-zoom` and `t-system-send` (`Tools/ScreenPreview`).

## What it forecloses

- **The map no longer has a confined form.** Valen's map always draws the inner system with every group, and a test or scenario that relied on a confined map has to say what it means.
- **A tap never zooms.** A shortcut that zooms has to be deliberate: "View base", a second tap on a selected base, or a tab.
- **The rail has one card style on both tabs.** A screen that wants section headings back has to bring them back for both.

## Not done here

- **Not built: the mockup's details that A's content cannot show:**
  - "View colony", which comes with B's colony; *Retired: a far colony's card offers "View base" (SB.8, ADR-067).*
  - the track annotation's "Earliest at …" line, which needs the track's own arrival;
  - the mockup's typeface, whose engine has one family;
  - "CONCEPT PREVIEW".
- **The device run.** Nothing here has been run natively or on the ARM64 tablet. The pictures are the software previews of `Tools/ScreenPreview`.
