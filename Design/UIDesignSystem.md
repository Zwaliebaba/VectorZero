# Vector:Zero — UI design system

The single place the interface's visual and interaction rules are written: its tokens, its type, its iconography, its components, how it is touched, how it moves and how it reflows. **The owner set the direction on 9 December 2026: "Less dashboard. More command centre. The universe is the interface."** That direction and its decisions are D206, D207, D208, D209 and D210. The engineering record is ADR-047, and the review that led here is `Archive/UIImprovementReview.md`.

**What lives elsewhere, and stays there.** `Interface.md` remains the authority for:
- words and the term table (2);
- size classes, navigation and the top bar's frame (3).

Its Briefing (5) and Regions (6) were retired with the Ruler's Desk by SA.9 (D117), and no longer bind. Nor does its map (8), the 2D map that went with the Desk: the system map is `Game/System-Map.md` 2.19, one continuous view (D219), built by ADR-049, ADR-050, ADR-051 and ADR-052.

This document does not repeat them; it points. `GameDesign.md` says what the game is, and this document says what it looks like and how it is handled.

**Why one document and not four.** The brief named a visual-design document, an interaction-model document and an Outpost-screen document beside this one. Their subjects are this document's sections 2 to 7, 8 and 10. Splitting them would put the same token, glyph or rule in two files, which is the drift `AGENTS.md` R11 warns against in code. A reader who wants only one subject reads one section.

---

## 1. Principles

1. **The world is the interface.** The planet, its sites and the ships round it carry the state. Panels float over the world, translucent; they do not frame it.
2. **Nothing is shown that the rules do not have.** A light, a ship, a rate or a meter is drawn from the snapshot, and only from it. Ambient motion never stands for activity.
3. **Colour never stands alone.** Every colour goes with a word or a shape (Interface.md 1). A red edge comes with "output lost"; an amber count comes with "need you".
4. **Glance, tap, sheet.** The first read is what the world and the bar show. A tap discloses a popover or a group. A sheet is where an order is given.
5. **Every motion says something.** The pulse is something under way, the new mark is something unseen, the flash is a figure that changed. Nothing loops for decoration.
6. **One place per thing.** A build is managed in the queue; Operations points to it. A store lives in the top bar; the site sheet says what a module adds to it.

---

## 2. Colour

The `Theme` in `NeuronClient/Ui.h` holds every colour. A screen never writes a literal colour where a theme member says the same thing. The exceptions are the world's own light, such as the warm lamps of a site at night, shader palettes, and the station's and the ships' six materials, whose colours their model files give and not the theme (ADR-077).

| Token | Value | Role | Paired with | On `background` | On `panel` |
|---|---|---|---|---|---|
| `background` | `#0C141E` | deep space, the page | — | — | — |
| `panel` | `#182938` | panels, cards, a standing mark's fill | — | — | — |
| `raised` | `#21374A` | an opened card, the selected option | the leading bar | — | — |
| `pressed` | `#2D4961` | a pressed control | — | — | — |
| `text` | `#DCE5ED` | body text, signs | — | 14.5:1 | 11.7:1 |
| `mutedText` | `#A3B4C3` | secondary lines, the Upcoming count | — | 8.7:1 | 7.0:1 |
| `accent` | `#8EB4CC` | primary buttons, a site's edge, links, a store's meter | a bold label or a ring | 8.4:1 | 6.8:1 |
| `needs` | `#D5B273` | requires attention; a store near full | a diamond, and the words "need you" or "near full" | 9.2:1 | 7.4:1 |
| `warning` | `#D36767` | loss, danger, output lost | a triangle, and the words "Full" or "output lost" | 5.2:1 | **4.2:1** |
| `positive` | `#79B5A0` | all clear; a store filling with room to spare | the words "ALL CLEAR" or a "+" rate | 7.9:1 | 6.3:1 |
| `motion` | `#99B8CF` | in flight | an arrow | 8.9:1 | 7.2:1 |
| `standing` | `#B1C0CB` | done by standing orders | a shield | — | — |
| `champagne` | `#E7D5B0` | decoration on the game mark and navigation rule | — | — | — |
| `home` | `#79D6E4` | the home outpost on the map | a broken ring and house | — | — |
| `accentText` | `#0C141E` | text on the accent | — | 8.4:1 on `accent` | — |

**How the ratios were measured:** with the WCAG 2.x relative-luminance formula, from the hex values, by script.

**`warning` on `panel` is under AA (4.5:1) for body text.** It passes as large or bold text (3:1), and the bar and the panel set it bold. It is the brief's value. `#DB7272` would reach 4.7:1, and the choice is open (D207).

---

## 3. Surfaces, measures and motion

These are the tokens that are not colours. They are in `NeuronClient/DesignTokens.h`; a screen reads them from there and never invents a value of its own for one of them.

| Token | Value | Use |
|---|---|---|
| `SURFACE_OVERLAY_ALPHA` | 0.80 | a panel floating over the world |
| `SURFACE_CARD_ALPHA` | 0.55 | a card inside a panel |
| `SURFACE_SHEET_ALPHA` | 0.94 | a sheet that asks for a decision; a standing site's fill |
| `HAIRLINE_ALPHA` | 0.25 | a rule, an outline that only separates, a meter's track |
| `CORNER_MILLIMETERS` | 0.5 mm | every rounded corner |
| `PANEL_PADDING_MILLIMETERS` | 2.5 mm | inside a panel |
| `METER_HEIGHT_MILLIMETERS` | 0.7 mm | a store's meter |
| `METER_NEAR_FULL_SHARE` | 0.9 | when a filling store's meter and rate turn amber |
| `MOTION_PULSE_PERIOD_SECONDS` | 2.0 s | LIVE, and the head of the job being built (D201) |
| `MOTION_NEW_ITEM_SECONDS` | 12 s | how long an operation not seen before stays marked "NEW" |
| `MOTION_CHANGE_FLASH_SECONDS` | 1.5 s | a figure in the bar that changed is lit, then eases back |

**Measures are in millimetres** so that they hold at every density (ADR-008). Targets stay 9 mm.

**Motion is bounded:**
- A repeating pulse takes two seconds. One queued order may draw one outward 360 ms stroke beside its arrow (D331). The stroke signals local queuing only. A refusal keeps its report and reason.
- Windows reduced motion settles controls and travel directly and preserves the player's explicit start action. [System Map](Game/System-Map.md) governs camera travel and cursor zoom. [The arrival plan](Game/Station.md) governs the approach to the station.
- Nothing flashes for good.
- Nothing animates while the screen is at rest: the screen redraws for motion only while it is awake, the 60 s after any input, or while a flash or a new mark is fading. At rest the map is drawn again only when its own clock asks: once a minute, or when something moves half a pixel (ADR-043).

**Interaction timing (D331, ADR-083).** Sample one monotonic clock per frame. For elapsed fraction `u` clamped to [0, 1], Respond uses `1 − (1 − u)³`, Settle uses `3u² − 2u³` and Fade uses `u`. Commands, focus, labels and hit targets change immediately. Retarget from the displayed value. Reverse a fold over the elapsed part of its 200 ms duration.

| Feedback | Timing |
|---|---|
| Press, release and cancellation | Show the inset outline immediately. Use Respond for the fill over 55 ms, release over 90 ms or cancellation over 65 ms. Cancel if the subject changes. |
| Selection and controls | Settle tab underlines in 160 ms and switch thumbs in 120 ms. Use Respond for the option bar over 100 ms and the selection accent over 180 ms. |
| Panels | Settle Operations in 200 ms. Use Respond for popovers over 110 ms, sheets over 170 ms and coach marks over 140 ms. Fade empty popovers in 80 ms and empty sheets in 120 ms. Keep their areas protected until clear. |
| Live updates | Reveal a new row's leading rule over 160 ms with Respond. Keep NEW for 12 s and the changed-figure highlight for 1.5 s. Emphasise increased urgency for 800 ms. |
| Order feedback | Keep the caption for 2.4 s. During the single stroke, expand the 0.25 mm outline by 1.2 mm × Respond and use opacity `0.65 × (1 − u)²`. Hold a validation error's edge for 200 ms and fade it over 600 ms. |

The timings are tuning targets. Frame pacing, input latency and native ARM64 touch still need device checks. The [archived interaction brief](Archive/UIdesign.md) records the adopted design and the device review sequence.

---

## 4. Type

Segoe UI in two weights, regular and bold (ADR-007). The sizes are Interface.md 3's: the body em is 3.5 mm, and nothing is smaller than it. The display face is the outpost's name. Labels on the world are bold in a pill of `background` at 0.82. Figures in the bar are bold, with their limit after them in regular, muted. The system map's scale readout is on the same backing, at the body em: its distance bold in `text` above the bar, and its light time regular in `mutedText` below it, such as "200,000 km" over "0.67 s light" (`Game/System-Map.md` 2.19, M48).

One exception to "nothing is smaller than the body em" stands, D200's: the system map's tags and point marks are sized in millimetres below it, so that the world, not its labels, fills the view. A tag's name is bold capitals at 2.9 mm in `text`, its line regular at 2.3 mm in `mutedText`, on an `accent` bar, and both stand on a halo of `background` at 0.82, 0.3 mm wide, which takes the place of the pill. A body too small to draw is a point mark 1.2 mm across in `text`, with its ring. These sizes hold on every device (`Game/System-Map.md` 2.19, AC-11, AC-16, ADR-052).

Capitals are for section and group headings only: "OPERATIONS", "REQUIRES ATTENTION", "BUILD QUEUE". Two more things on the map are headings in this sense, and are in capitals: the names of places on the world, on their tags and edge pointers ("MARROW"), and the crumb that says where the map is ("HOLLIN / NAVIGATION", M49). Text the player reads as a sentence is in sentence case, the map's footer included.

---

## 5. Iconography

**A shape says what a thing is; its fill, edge and colour say what state it is in.** Neither is read from the other.

### 5.1 Facility families (D209)

| Family | Modules | Shape |
|---|---|---|
| Command | Command | hexagon, a point up |
| Production | Mine, Ice works | diamond |
| Storage and logistics | Depot, Dock | square |
| Shield | Shield | dome: a half ellipse on a flat base |
| Support | Habitat, Lab, Array, Shipyard | circle |
| — | a free site | circle, faint and dashed, with a "+" |

Inside the shape is the module's sign (`DrawModuleSign`), as D201 and ADR-041 drew it.

### 5.2 Facility states

| State | Fill | Edge | Sign |
|---|---|---|---|
| Free | `background` at 0.45 | dashed, `accent` at 0.6 | a "+" |
| Not built (the Shield) | `background` at 0.45 | dashed, `accent` at 0.6 | at 35% (D201), with D201's small "+" |
| Planned (queued, waiting) | `background` at 0.7 | dashed `accent` | `mutedText`, with its place in the queue (D201) |
| Building (job under way) | `background` at 0.7 | solid `accent` | `text` at 0.75, with D201's progress ring |
| Operational | `panel` at 0.94 | solid `accent` | `text` |
| Output lost | `panel` at 0.94 | solid `warning` | `text`, and "Store full · output lost" under its label |

**Every mark sits on a dark halo 16% larger than itself,** so its edge reads on lit ice as well as in shadow. The selection is a glow and an outer ring in the accent, drawn by the screen, never by the mark.

### 5.3 Operations groups

| Group | Glyph | Colour |
|---|---|---|
| Requires attention | diamond | `needs` |
| Hint | ring | `accent` |
| Active | arrow | `motion` |
| Upcoming | clock | `mutedText` |
| Log | ring | `accent` |
| A loss | triangle | `warning` |

### 5.4 Stores

| Store | Sign |
|---|---|
| Materials | a box |
| Propellant | a drop |
| Staff | a figure |

---

## 6. Components

### 6.1 The resource bar (D210)

Each store is a block in the top bar:
- **its word**, such as MATERIALS;
- **its rate a day,** in its state's colour, after the word: "+6/day", "−1.5/day", "Full", "Steady";
- **its amount,** bold, then "/ limit", muted;
- **a meter under it,** filled to its share of the limit, in `accent`. The meter is `needs` once it is at or above 90% and still filling, and `warning` while it is full and losing (D127).

**Staff follows the stores** as housed against needed, with "N free", "None free" or "N short".

**Room.** Where room is short, each store gives up detail in D201's order:
1. its rate;
2. its limit;
3. its word;
4. its sign.

It never gives up its amount. Staff leaves the bar first.

**A tap on a block opens a popover:**
- its rate;
- the time until it reaches its limit, or runs dry, at today's rate;
- its reserve.

A changed amount is lit with a fading highlight for 1.5 s.

### 6.2 The Operations panel (D208)

**What it is.** A translucent column to the right of the world, or a sheet from the foot on a phone.

**The header:** "OPERATIONS", then "ALL CLEAR" in `positive` or "N NEED YOU" in `needs`, and a fold button. The phone's sheet bar reads the same: "OPERATIONS · ALL CLEAR". Under ALL CLEAR, a muted line counts the open offers, "2 offers are open."; the phone's bar adds " · 2 OFFERS" only when the whole line fits (D290).

**Decided (D325).** On an all-clear panel, feature one ready survey hint above Offers as the suggested action. Show the destination, flight duration and arrival from the current plan. “Review flight” opens the ship sheet with the destination first. The player still gives the order there. With anything requiring attention, keep the survey in Hint. Keep steel for actions and amber for attention. Champagne gold is decorative.

**The groups,** in this order, each with its heading once over its first card:
1. Requires attention: decisions, nearest first; then store losses.
2. Offers: open offers, the soonest to expire first, under an outlined accent diamond, uncounted in "N NEED YOU" (D265, D290).
3. Hint.
4. Active: what is in flight; then one "Construction · N jobs" card that opens the build queue.
5. Upcoming.
6. Log: news, newest first; the same item twice is shown once.
7. Next news.

**A card is borderless on a card surface.** A decision, a hint or a loss has an outline. A decision or a loss also has a leading bar, as does a card not seen before, which carries a "NEW" chip for 12 s. A card jumps to what it concerns.

**Folded,** it is a column one target wide, or a strip on a phone, showing each group's glyph and count. A tap opens it. It opens by itself when more requires attention than it last counted; a new offer does not open it (D290).

### 6.3 The site mark and its label

**The mark is 5.1 and 5.2.** On the Outpost tab, the label beside it is a pill holding:
- the module's name and level, "Mine  LV 1";
- for a free site, "Build site 04";
- under it, what is happening there: time left, the queue's place, or "Store full · output lost" in `warning`.

**Amended (D313).** On a desktop the label is plain text beside its mark, with no pill, and the mark takes the tablet's size; D304's columns of labels stand. A module waiting its turn reads "queued" under its name, and the mark carries no queue-place badge.

### 6.4 The site sheet

The sheet's heading is the module's sign and its title. Under them, one line says where the site is and what it is doing, written by `FacilitySubtitle`:
- "Site 2 · operational · 6 materials a day · 1 staff"
- "Site 3 · building"
- "Free site"
- "Round the base · on no site"

The rest of the sheet is ADR-029's: costs, time, staff, what the next level gives, and why it may be refused.

### 6.5 Meters and popovers

`Ui::Meter(area, share, fill)` draws a hairline track with its share filled from the left. It is at least as wide as it is tall, so that a little is seen. A popover is the kit's, opened by a tap on its anchor and closed by a tap elsewhere or Esc.

---

## 7. The world

**The planet** is PlanetPS.hlsl's (ADR-041):
- a palette and seed per body;
- lit from its star (D189);
- a soft terminator.

**The night side keeps a cool fill,** a tenth of daylight, so the limb reads and a mark there stands on ground.

**Lights at night.** A standing module whose ground is in night shows warm lights round its mark: two a level, up to ten, fading in across the same terminator. A planned or free site has none.

**Ships docked at the outpost's body ride an orbit** just outside the walls' ring, as small darts along their path, placed by the run's clock. A tap on one opens its send sheet.

Inside the system screen the giant is not drawn behind the moon (D179); the map shows it.

---

## 8. Interaction model

**The game is played by touch first** (ADR-008), with a mouse and a keyboard as equals. **There is no hover.** Anything a desktop game would put in a hover tooltip is a tap here:
- a store's popover;
- a site's sheet;
- a card's jump.

Keyboard focus is drawn in `focus`, and Esc closes the top-most thing.

| Gesture | Does |
|---|---|
| Tap a site's mark or label | selects it and opens its sheet |
| Tap a store in the bar | opens its popover |
| Tap an Operations card | goes to what it concerns: a site, the queue, the map, a decision |
| Tap the fold, or the folded panel | folds or opens Operations; the world takes the room |
| Tap a docked ship | opens its send sheet |
| Esc | closes the popover, then the sheet, then a zoom |

**Disclosure is in three steps.** The world and the bar answer "is all well?" at a glance. A tap answers "why?". A sheet is where something is changed. A panel never holds an order the sheet does not.

**Decided (D234). Every sheet closes by a small cross** at its top right, on a 9 mm target, as well as by Esc. A sheet's footer holds only its actions: a lone Close goes, and a sheet with nothing to send has no footer.

---

## 9. Responsive behaviour

The size classes and their navigation are Interface.md 3's. Which class a screen gets follows its width in millimetres and, since D211, how the machine is used: with a keyboard and a pointer, three panes start at 250 mm, so a 13-inch laptop is laid out as a desktop and a 13-inch tablet as a tablet (ADR-048).

**Desktop (three panes):**
- The stats column is on the left, the world in the middle, Operations on the right.
- The queue and the ships stack at the lower left.
- The bar shows every store with its rate, its limit and staff.

**Tablet (two panes):**
- The same frame, with Operations narrower.
- The bar shows rates while they fit.
- A sheet opens over the right of the world.

**Phone (one column):**
- The world takes the screen, and Operations is a sheet from the foot behind its bar.
- The bar drops staff, then each store's rate and limit.
- Labels leave the world (MvpPlan 3.9): the mark's shape, sign and ring say what it is, and its sheet names it.

**Folded Operations** gives its width back to the world on every class. The fold is kept across the Outpost tab, the map and the panes.

---

## 10. The Outpost screen

By D296 the planet in this screen gives way to the base's station in 3D (`Game/Station.md`). The frame, the panels and the marks' shapes stand. This section describes the build until the station replaces the planet.

```
┌ VECTOR:ZERO  Outpost  System map ─────────── MATERIALS +6/day  PROPELLANT +1/day  STAFF 4 free  DAY 1 19:01 ┐
│ ━ HOLLIN / HOME GROUP                                                        │ OPERATIONS   ALL CLEAR  › │
│ CRADLE                                                                       │ ○ HINT                    │
│ Home outpost  ● LIVE                     ⌂ Shield · not built                │  Your first build: …      │
│ Command level        1               ◇ Mine LV1        ◇ Ice works LV1       │ ◷ NEXT NEWS               │
│ Build sites      3 / 6                                                       │  Nothing is due           │
│ Staff assigned   2 / 6       ○ Build site 04   ⬡ Command LV1   ○ Build site 05│                           │
│ Light to Veil   1.33 s                                                       │                           │
│                                              ○ Build site 06                 │                           │
│ SHIPS          NONE                                                          │                           │
│ BUILD QUEUE   0 / 2 SLOTS                                                    │                           │
│ + Queue construction                                                         │                           │
└──────────────────────────────────────────────────────────────────────────────┴───────────────────────────┘
```

Current screen previews are indexed in [Mockups](Mockups/README.md). The earlier UI review comparisons remain in Git history.

**Decided (D313). The base screen's frame, from the owner's review of 15 December 2026.** From a desktop screenshot of the station's base screen, the owner had the leader's review applied:

- **The queue in two sections.** One panel holds Construction and Research, each with its own slot count and its own action. A research row no longer stands under construction's count, and an action whose slots are full says so in its place.
- **One word for a state.** An item waiting its turn is "queued" on its callout and on its queue row, where it read "Waiting", and the mark's "2nd" badge goes.
- **A time to come reads as one.** A row says "ends Day 2 14:13", not "done". The Active card says "4 jobs · next ends 22:23" and never gives a finished verb for what has not happened.
- **Running timers out of amber.** A timer is in `text` or `accent`; `needs` stays for what needs the player and a store near full (section 2), as its words say.
- **Standing orders read as a setting.** The row's value, the answer the base gives when raiders come ("Raise the alert"), is drawn in `text` with its chevron, not as a link, so it does not read as an action.
- **The Shield's callout** ends on the rim of its nearest coil, the structure the player can see.
- **The desktop's callouts** as section 6.3 is amended.
- **The title block.** One line above the base's name carries the group and the kind, "HOLLIN · HOME GROUP · HOME OUTPOST"; the name is about half today's size with the LIVE chip beside it; the separate kind line goes.
- **Small points.** The top bar shows stores in whole units, rounded down. No panel shows a focus edge when nothing is focused. "Light to Veil" explains itself in a popover when tapped, since there is no hover (section 8). The bottom bar's key hints are secondary to its hint.

**Set aside:** one "Work queue" with group labels; the Shield's line kept at the field's middle; the title halved with both lines kept. Built as C-26 (`Plan.md`).

---

## 11. Open

- **The red's contrast on a panel** (2, D207).
- **A second theme,** such as high contrast or colour-blind safe. The `Theme` is a value, so it is possible, but nothing passes one yet (ADR-047).
- **Whether the night fill should know the body's neighbour,** such as Hollin's light on Cradle. That needs a per-body parameter (ADR-047).
