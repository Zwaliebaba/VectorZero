# Vector:Zero — UI design system

The single place the interface's visual and interaction rules are written: its tokens, its type, its iconography, its components, how it is touched, how it moves and how it reflows. **The owner set the direction on 9 December 2026: "Less dashboard. More command centre. The universe is the interface."** That direction and its decisions are D206, D207, D208, D209 and D210. The engineering record is ADR-047, and the review that led here is `Archive/UIImprovementReview.md`.

**What lives elsewhere.** The rules of the Ruler's Desk's interface document that still bind were carried here on 18 December 2026 (D335): its principles to section 1, its sizes to sections 4 and 9, its buttons and options to 6.6, the Briefing's model to 6.2, its decision card and standing orders to 6.7, and its words to section 11. The rest is the record of the Desk, whose screens SA.9 retired (D117), in `Archive/Interface.md`; no rule is read there. Its 2D map, which went with the Desk, does not bind either: the system map is `Game/System-Map.md` 2.19, one continuous view (D219), built by ADR-049, ADR-050, ADR-051 and ADR-052.

Where another page holds a rule, this document does not repeat it; it points. `GameDesign.md` says what the game is, and this document says what it looks like and how it is handled.

**Why one document and not four.** The brief named a visual-design document, an interaction-model document and an Outpost-screen document beside this one. Their subjects are this document's sections 2 to 7, 8 and 10. Splitting them would put the same token, glyph or rule in two files, which is the drift `AGENTS.md` R11 warns against in code. A reader who wants only one subject reads one section.

---

## 1. Principles

1. **The world is the interface.** The planet, its sites and the ships round it carry the state. Panels float over the world, translucent; they do not frame it.
2. **Nothing is shown that the rules do not have.** A light, a ship, a rate or a meter is drawn from the snapshot, and only from it. Ambient motion never stands for activity.
3. **Colour never stands alone.** Every colour goes with a word or a shape. A red edge comes with "output lost"; an amber count comes with "need you".
4. **Glance, tap, sheet.** The first read is what the world and the bar show. A tap discloses a popover or a group. A sheet is where an order is given.
5. **Every motion says something.** The pulse is something under way, the new mark is something unseen, the flash is a figure that changed. Nothing loops for decoration.
6. **One place per thing.** A build is managed in the queue; Operations points to it. A store lives in the top bar; the site sheet says what a module adds to it.
7. **Say what it does, not what it is called.** Every answer the player can give says, in plain words, what will happen and what it risks. A name is a handle, never the explanation.
8. **One primary action per screen.** It is the only filled, bright button on screen. Everything else is quieter: secondary, quiet or a link (6.6).
9. **Calm when calm.** "All quiet" is good news and is said as loudly as bad news. A screen with nothing to do says so and says when there will be. On the Operations panel that is ALL CLEAR and the next news (6.2).
10. **Every figure is the rules'.** No probability, no risk percentage, no estimate the rules do not compute (D49). A figure that is an earliest bound says "from" or "could". Rounding a computed figure for display is allowed and is stated where it matters ("1.5 million km"). Nothing on screen estimates who would win a fight or what would be lost: the rules decide a fight by dice (MvpPlan 13).
11. **A wider screen shows more at once, never more words per item** (D49, D341).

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
| `warning` | `#DB7272` | loss, danger, output lost | a triangle, and the words "Full" or "output lost" | 5.9:1 | 4.7:1 |
| `positive` | `#79B5A0` | all clear; a store filling with room to spare | the words "ALL CLEAR" or a "+" rate | 7.9:1 | 6.3:1 |
| `motion` | `#99B8CF` | in flight | an arrow | 8.9:1 | 7.2:1 |
| `standing` | `#B1C0CB` | done by standing orders | a shield | — | — |
| `champagne` | `#E7D5B0` | decoration on the game mark and navigation rule | — | — | — |
| `home` | `#79D6E4` | the home outpost on the map | a broken ring and house | — | — |
| `accentText` | `#0C141E` | text on the accent | — | 8.4:1 on `accent` | — |
| `plate` | `#131E2A` | a plate over the world, at its top (D459) | its steel edge | — | — |
| `bar` | `#060A0F` | the top bar's ground (D459) | — | — | — |

**On a `plate`,** `text` reads at 13.2:1, `mutedText` at 7.9:1 and `warning` at 5.3:1. Over a pure white world, which no screen draws, the plate's top still leaves 9.2:1, 5.5:1 and 3.7:1. On the `bar` they read at 15.6:1, 9.3:1 and 6.3:1.

**On the map,** ships not yours stay in `warning` and your forces in `accent`.

**How the ratios were measured:** with the WCAG 2.x relative-luminance formula, from the hex values, by script.

**`warning` on `panel` meets AA (4.5:1) for body text.** The brief's `#D36767` reached only 4.2:1, and the owner lightened it on 28 December 2026 (D449).

---

## 3. Surfaces, measures and motion

These are the tokens that are not colours. They are in `NeuronClient/DesignTokens.h`; a screen reads them from there and never invents a value of its own for one of them.

| Token | Value | Use |
|---|---|---|
| `SURFACE_OVERLAY_ALPHA` | 0.80 | a panel floating over the world |
| `SURFACE_CARD_ALPHA` | 0.55 | a card inside a panel |
| `SURFACE_SHEET_ALPHA` | 0.94 | a sheet that asks for a decision; a standing site's fill |
| `PLATE_ALPHA` | 0.88 | a plate over the world: a panel of the base's screen, a card of Operations |
| `PLATE_BOTTOM_SHARE` | 0.55 | how much of its colour a plate keeps at its foot; it is lit from above, and as opaque there |
| `PLATE_EDGE_ALPHA`, `PLATE_TOP_ALPHA` | 0.30, 0.55 | a plate's edge in `accent`, and its brighter top edge, `PLATE_TOP_MILLIMETERS` (0.14 mm) thick |
| `HEADING_TRACKING_EMS`, `NAME_TRACKING_EMS` | 0.08, 0.22 | the room between a heading's capitals, and between a name's |
| `HAIRLINE_ALPHA` | 0.25 | a rule, an outline that only separates, a meter's track |
| `CORNER_MILLIMETERS` | 0.5 mm | every rounded corner |
| `PANEL_PADDING_MILLIMETERS` | 2.5 mm | inside a panel |
| `METER_HEIGHT_MILLIMETERS` | 0.7 mm | a store's meter |
| `METER_NEAR_FULL_SHARE` | 0.9 | when a filling store's meter and rate turn amber |
| `MOTION_PULSE_PERIOD_SECONDS` | 2.0 s | LIVE, and the head of the job being built (D201) |
| `MOTION_NEW_ITEM_SECONDS` | 12 s | how long an operation not seen before stays marked "NEW" |
| `MOTION_CHANGE_FLASH_SECONDS` | 1.5 s | a figure in the bar that changed is lit, then eases back |

**Decided (D459). A panel is a plate.** `Ui::Plate` draws it: a dark face lit from above, a thin steel edge, and a top edge that catches the light. The panels at the left of the base's screen, the cards of Operations and every sheet are plates, and a marked plate, the one a jump leads to, has its whole edge bright. The owner chose the style from pictures beside the concept of `CinematicSovereignty/`.

**Measures are in millimetres** so that they hold at every density (ADR-008). Targets stay 9 mm.

**Motion is bounded:**
- A repeating pulse takes two seconds. One queued order may draw one outward 360 ms stroke beside its arrow (D331). The stroke signals local queuing only. A refusal keeps its report and reason.
- Windows reduced motion settles controls and travel directly and preserves the player's explicit start action. [System Map](Game/System-Map.md) governs camera travel and cursor zoom. [The arrival plan](Game/Station.md) governs the approach to the station.
- Nothing flashes for good.
- Nothing animates while the screen is at rest: the screen redraws for motion only while it is awake, the 60 s after any input, or while a flash or a new mark is fading. At rest the map is drawn again only when its own clock asks: once a minute, or when something moves half a pixel (ADR-043). The one exception is a built Shield on screen, whose drift redraws the station's view at about 15 frames a second (D306).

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

Segoe UI in two weights, regular and bold (ADR-007). The body em is 3.5 mm (ADR-008), and nothing is smaller than it: a "small" line is the body size in `mutedText`, never a smaller size. A headline is 2.0 em and a card's title 1.35 em, the kit's `Heading`. The display face is the outpost's name. Labels on the world are bold in a pill of `background` at 0.82. Figures in the bar are bold, with their limit after them in regular, muted. The system map's scale readout is on the same backing, at the body em: its distance bold in `text` above the bar, and its light time regular in `mutedText` below it, such as "200,000 km" over "0.67 s light" (`Game/System-Map.md` 2.19, M48).

One exception to "nothing is smaller than the body em" stands, D200's: the system map's tags and point marks are sized in millimetres below it, so that the world, not its labels, fills the view. A tag's name is bold capitals at 2.9 mm in `text`, its line regular at 2.3 mm in `mutedText`, on an `accent` bar, and both stand on a halo of `background` at 0.82, 0.3 mm wide, which takes the place of the pill. A body too small to draw is a point mark 1.2 mm across in `text`, with its ring. These sizes hold on every device (`Game/System-Map.md` 2.19, AC-11, AC-16, ADR-052).

A second exception is D459's: the word over a figure in the base's title, such as "SITES", is bold capitals at 0.72 of the body em in `mutedText`, as the word over a store's figure in the top bar is small, and the figure under it is at the body em.

Capitals are for section and group headings only: "OPERATIONS", "REQUIRES ATTENTION", "BUILD QUEUE". Two more things on the map are headings in this sense, and are in capitals: the names of places on the world, on their tags and edge pointers ("MARROW"), and the crumb that says where the map is ("HOLLIN / NAVIGATION", M49). The two tabs of the top bar, "OUTPOST" and "SYSTEM MAP", and the game's name are in capitals too where the bar has room for the name (D459); a phone's tabs stay in sentence case. A heading's capitals and a tab's stand apart by `HEADING_TRACKING_EMS`, and the base's name and the game's by `NAME_TRACKING_EMS`. Text the player reads as a sentence is in sentence case, the map's footer included.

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
| Planned (queued, waiting) | `background` at 0.7 | dashed `accent` | `mutedText`, with "queued" under its name and no place badge (D313) |
| Building (job under way) | `background` at 0.7 | solid `accent` | `text` at 0.75, with D201's progress ring |
| Operational | `panel` at 0.94 | solid `accent` | `text` |
| Output lost | `panel` at 0.94 | solid `warning` | `text`, and "Store full · output lost" under its label |

**Every mark sits on a dark halo 16% larger than itself,** so its edge reads on lit ice as well as in shadow. The selection is a glow and an outer ring in the accent, drawn by the screen, never by the mark.

### 5.3 Operations groups

| Group | Glyph | Colour |
|---|---|---|
| Requires attention | diamond | `needs` |
| Offers | outlined diamond | `accent` |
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

**Decided (D439). The gear at the bar's end opens the game's menu, of two items: Settings and Quit game.** The game opens full screen with no title bar, so Alt+F4 was the only way out of it, and a tablet has no such key. The owner asked for the way out as a menu item, and for it to stand apart from Settings.
- **Settings** opens the Settings page (`Game/Sound.md`, D332). While the page is open, the gear closes it.
- **Quit game** closes the game as Alt+F4 does: the run is saved first.
- **The menu** is a popover (6.5): two Quiet buttons, each a full target tall. Esc, a tap elsewhere or the gear again closes it, and nothing under it.

**A reading (D439).** Quit game asks for no confirmation, since the run is saved as it closes. The arrival film has no top bar, so there Alt+F4 stays the only way out. **Set aside:** a Quit button on the Settings page, which the owner wanted apart; and a second sign on the bar, for which the phone has no room.

### 6.2 The Operations panel (D208)

**What it is.** A translucent column to the right of the world, or a sheet from the foot on a phone.

**The header:** "OPERATIONS", then "ALL CLEAR" in `positive` or "N NEED YOU" in `needs`, and a fold button. The phone's sheet bar reads the same: "OPERATIONS · ALL CLEAR". Under ALL CLEAR, a muted line counts the open offers, "2 offers are open."; the phone's bar adds " · 2 OFFERS" only when the whole line fits (D290).

**Decided (D325).** On an all-clear panel, feature one ready survey hint above Offers as the suggested action. Show the destination, flight duration and arrival from the current plan. “Review flight” opens the ship sheet with the destination first. The player still gives the order there. With anything requiring attention, keep the survey in Hint. Keep steel for actions and amber for attention. Champagne gold is decorative.

**The groups,** in this order, each with its heading once over its first card:
1. Requires attention: decisions, nearest first; then store losses.
2. Offers: open offers, the soonest to expire first, under an outlined accent diamond, uncounted in "N NEED YOU" (D290).
3. Hint.
4. Active: what is in flight; then one "Construction · N jobs" card that opens the build queue.
5. Upcoming.
6. Log: news, newest first; the same item twice is shown once.
7. Next news.

**A card is a plate (D459),** with the thin steel edge every plate has. A decision or a loss has its own colour's edge, and also a leading bar, as does a card not seen before, which carries a "NEW" chip for 12 s. A card jumps to what it concerns.

**A card's frame** is the same for every card, so a reader learns it once:
- **A tag** at the top left: shape, word and colour, as section 5 draws them.
- **A time chip** at the top right: the one time that matters for the card, with "there" or "here" when it is a far place's clock. "Decide by Wed 02:38", "Change by 09:48", "Expires 18:00", "Due 17:00".
- **A title** in the heading style: one plain sentence or name. "Unknown ships heading for Vesper".
- **One or two lines of body**: what happened, in a sentence.

A card closed on a phone is never more than five lines tall.

**What a card stands for.** These are the Briefing's rules, which the panel reads (ADR-036):
- **One raid is one card.** It holds the open, unanswered "unknown ships" situations of one region raised by one contact, and the "help for {place}" situations of that region about the same places, raised at the same moment. The card lists the situations it stands for.
- **A raid that is over folds into one card:** "**Raid on Home: over**" / "Raiders reached Tuve at Wed 10:46 there. Standing orders held Tuve and sent help. The raiders left at 15:18, strength now 1 to 3. The Home Squadron is down to 3 from 6." Every figure is a report the seat holds.
- **Decide by** is the latest moment an order can leave the seat and arrive before standing orders act, by the light between them. Decisions are ordered by it, the earliest first.
- **Change by.** A situation whose window was too short to wait for the player (D41) is still the player's to change while an order sent now arrives before standing orders act, and is standing orders' after. What the player sends then is a standing-order change (6.7).
- **The next news** is the earliest moment at which anything the player set in motion is due to report (D50), an order in flight is due to be confirmed or its result heard, or a decision falls due. There is none when nothing is due.

**The end of a visit.** "Done for now" ends the visit as "End visit" does (`VisitTracker::EndNow`), and before the two visit questions shows one sheet:

> **Done for now.**
> Next news: **17:00**, when the Pale confirms your standing-order change.
> Nothing needs you before then. Standing orders have the rest.

When something needs the player: "Before you go: **Raiders are heading for Home. Decide by Wed 02:38.** If you don't, standing orders act." When nothing is due: "Nothing you set in motion is due to report. Standing orders have the rest." The two questions of MvpPlan 3.8 follow on the same sheet.

**Folded,** it is a column one target wide, or a strip on a phone, showing each group's glyph and count. A tap opens it. It opens by itself when more requires attention than it last counted; a new offer does not open it (D290).

### 6.3 The site mark and its label

**The mark is 5.1 and 5.2.** On the Outpost tab, the label beside it holds:
- the module's name and level, "Mine  LV 1";
- for a free site, "Build site 04";
- under it, what is happening there: time left, "queued", or "Store full · output lost" in `warning`.

**The label's form (D304, D313, D455).** On a tablet and a desktop a mark and its label stand together on one plate, the tag of D455's leaning view, and the plate is the touch target. On a phone the label is plain text beside its mark, with no pill, while the mark is selected. The mark carries no queue-place badge.

### 6.4 The site sheet

The sheet's heading is the module's sign and its title. Under them, one line says where the site is and what it is doing, written by `FacilitySubtitle`:
- "Site 2 · operational · 6 materials a day · 1 staff"
- "Site 3 · building"
- "Free site"
- "Round the base · on no site"

The rest of the sheet is ADR-029's: costs, time, staff, what the next level gives, and why it may be refused.

**Decided (D464). A sent order shows where it was given until its result is heard.** The outpost's own report is the first word that anything was done, so until a report made after the order landed, the screen says only that it was sent:
- the site's tag says "Depot sent" in `motion`, with an arrow on its mark, and "lands 19:40" or "reply 19:52" after it where the answer is a minute or more away;
- the queue panel lists the build under those in its slots, and its count of slots leaves it out;
- the site's sheet says what was sent and when its result is heard, and offers nothing to send again;
- the Shipyard's sheet and the Lab's name each order sent over their queue, in a line.

**A refusal stands on its site too (D464):** "Shipyard was not built" in `needs` with a triangle on the mark, and its reason at the top of the sheet, over what can be ordered now. It goes when another order is sent for the site, or after a day. The Log keeps it as before.

### 6.5 Meters and popovers

`Ui::Meter(area, share, fill)` draws a hairline track with its share filled from the left. It is at least as wide as it is tall, so that a little is seen. A popover is the kit's, opened by a tap on its anchor and closed by a tap elsewhere or Esc. It is drawn next to its anchor, on the side with room, with a pointer, above everything else drawn in the frame, and the targets inside it block the ones under it. One popover is open at a time.

**A hint never covers a primary button.** A hint takes the first side of its anchor (below, above, right, left) that has room and is clear of the Primary buttons drawn in its frame. Where no side is, it moves up or down the screen to the nearest place clear of both its anchor and those buttons, and failing that sits at the foot of the screen. It never covers its anchor.

### 6.6 Buttons and options

Four emphases, one standing state and one selected state:

| Style | Look | Use |
|---|---|---|
| **Primary** | Filled with the accent, bold text in the dark ink. | The one thing the screen is for: a sheet's own action in its footer, such as the send sheet's Send, or a body card's View base. At most one on screen. |
| **Secondary** | Outlined in the accent, text in the text colour. | Real actions that are not the point: a Shipyard row's Order, a Lab row's Research, the map's + and −. |
| **Quiet** | No fill and no outline until pressed; text in the accent. | Navigation and small tools: the map's Recenter while the view is already on its target. |
| **Danger** | Outlined in the warning colour, with a warning shape before the label. | Only for answers that destroy something of the player's own: "Evacuate and burn the stores". |
| **Chosen** | Filled as Primary is. | The one that stands of several, and a switch that is on: the run set for a works, the map's Light. It asks for nothing, so it does not count as the screen's one Primary (D466). |
| **Option (selected)** | A row with a radio ring; chosen is a filled ring, a bold label, a 1 mm accent bar at the leading edge and a lighter fill. Unchosen is an empty ring. | An answer on the answer sheet; a standing order; a fight limit. |

A list whose rows each carry an action, such as the Shipyard's Order, the Lab's Research or the send sheet's Send, gives each row a Secondary button: none of them is the one thing the screen is for. The sheet's own action in its footer stays Primary, and a Primary already on the screen, such as a body card's View base, steps down to Secondary while a sheet with its own Primary is open beside it (D218).

A control drawn over the world, such as the system map's +, − and Recenter, is Secondary on one panel of the overlay surface: a Quiet button over the star's corona or the nebula has no edge to see. Recenter alone steps down to Quiet while the view is already on its target, so that it lights up when the player drifts away (`Game/System-Map.md` 2.19, M47, ADR-050).

**In the kit,** `Ui::Button` takes the emphasis, `Secondary` by default. A pressed state keeps the heavier outline (colour never alone). The kit warns in a debug build when two `Primary` buttons are drawn in one frame.

**The selected option** is a row: a radio ring, a bold label, up to three wrapped lines of detail, an optional badge (a short text with a shape, for "⛨ Standing order" and "Default"), and, when selected, the filled ring, the 1 mm leading bar and the raised fill. A toggle that makes something standing reads as a switch. A pinned footer is a region of the screen that a list scrolls behind, for the primary button on a phone.

### 6.7 The answer sheet

The rail's answer sheet is where a situation is answered (ADR-036). From top to bottom:

1. **Tag, chip and title,** as a card has them (6.2).
2. **The situation, in a sentence or two.** What was seen, how strong, how far, and where it could arrive.
3. **What you have there.** One line: the guard of the threatened place and the region's reserve, with their strength as last heard and how old that is. Where the window was too short to wait for the player, it follows the sentence that says why standing orders have it.
4. **The question,** in bold: "How should {region} meet them?", "What should {place} do?", "What should convoy {name} do?", "What should {region} do about its {good}?".
5. **The answers,** three options in the selected-option style (6.6). Each shows its name in bold and **one line** from `Game/Words.md` 11.3. Only the chosen answer opens to its **"Does:"** and **"Risk:"** lines, at every size class. The current standing order wears a ⛨ *Standing order* badge. Where the rules say an answer would turn into another one now, its one line says so ("Now it would stay in: odds over your limit.") and, chosen, a "Now:" line spells it out ("3 against 8 to 10 is worse than your limit of up to 3 to 2 against, so the guard would stay in and raise the alert."). Nothing is chosen when the sheet opens, except where the window was too short to wait for the player, where the standing order is.
6. **The primary button**, whose label says what will be sent:
   - Nothing chosen: disabled, "Choose an answer".
   - An answer chosen: "**Send: {answer}**", and below it in muted text, "Arrives there {lands}. You hear the result from {result known}." For a raid it says how many orders that is and when each arrives (the owner's decision of 5 December 2026): "Sends 3 orders, one each for Tuve, Halla and Brask. All arrive at Home at 07:37." Orders to one region go to its governor and arrive together; the line lists a time per place only where they differ.
   - Where the window was too short to wait for the player, the sheet sends a standing-order change only, never a one-off answer (D41). With the standing order chosen: "**Keep standing orders**", with "Keeping sends nothing." under it. With another answer chosen: "**Change standing order to: {answer}**", and below it, "Arrives at {region} {lands}, before standing orders act. It applies to this raid and to every one after it."

**Decided (D235). The answer sheet carries the standing order as one line.** Beside an answer, the answer sheet gives the standing order as one line, "Standing order: Raise the alert", with a Change that opens its choice; one set of answers shows at a time. Alone on the sheet, from the rail's standing hint, the choice is the sheet, as before.

**The choice of a standing order** gives each kind of situation a heading, a sentence that says when it applies, and its options in the selected-option style (6.6), each option with its one line (`Game/Words.md` 11.3). The current choice is selected; the default wears "Default" in muted text.

1. **When to fight** — "How far outnumbered {region}'s forces may be and still fight. Worse than this, they refuse battle and stay behind the shield." Options: Even odds or better · Up to 3 to 2 against (default) · Up to 2 to 1 against · At any odds.
2. **Unknown ships heading for a place** — "Ships nobody has identified could reach one of {region}'s places within a day." Raise the alert (default) · Scout them · Meet them outside.
3. **A place under siege** — "Raiders are at a place and its siege clock is running." Hold out (default) · Evacuate and burn the stores · Pay them to leave.
4. **Help for a threatened place** — "Whether {region}'s reserve goes to a threatened place of its own, and when." Send help once the siege starts (default) · Send help at once · Keep help at home.
5. **A convoy in danger** — "Something is waiting in the approach a convoy bound for {region} is about to enter." Keep going (default) · Wait outside a day · Turn back.
6. **Running low** — "One of {region}'s stores will run dry within 10 days." Ration (default) · Rush a delivery · Buy from the trader.

---

## 7. The world

**The planet** is PlanetPS.hlsl's (ADR-041):
- a palette and seed per body;
- lit from its star (D189);
- a soft terminator.

**The night side keeps a cool fill,** a tenth of daylight, so the limb reads and a mark there stands on ground.

**Lights at night** are the station's since D296: a standing module shows its lamps, and a planned or free site has none (`Game/Station.md`, section 3).

**Ships docked at the outpost** wait at the Dock's arms on the station (`Game/Station.md`, section 4). A tap on one opens its send sheet. The darts on their orbit and the walls' ring went with the planet's sites (D296).

Inside the system screen the giant is not drawn behind the moon (D179); the map shows it.

**No label collides** with another label or with a mark. A label takes the first place round its mark (right, left, above, below) whose rectangle overlaps no label already placed and no mark's visual; priorities come from the order the labels are given in. A label with no room is not drawn, and its mark keeps its target, so a tap still names it.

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
| Tap the gear | opens the game's menu, Settings and Quit game; closes the Settings page while it is open (D439) |
| Tap an Operations card | goes to what it concerns: a site, the queue, the map, a decision |
| Tap the fold, or the folded panel | folds or opens Operations; the world takes the room |
| Tap a docked ship | opens its send sheet |
| Esc | closes the popover, then the sheet, then a zoom |

**Disclosure is in three steps.** The world and the bar answer "is all well?" at a glance. A tap answers "why?". A sheet is where something is changed. A panel never holds an order the sheet does not.

**Decided (D234). Every sheet closes by a small cross** at its top right, on a 9 mm target, as well as by Esc. A sheet's footer holds only its actions: a lone Close goes, and a sheet with nothing to send has no footer.

---

## 9. Responsive behaviour

**There are three size classes,** as MvpPlan 3.9 has them: one column under about 180 mm of width, two panes up to about 290 mm, three above. Targets are 9 mm and the body em 3.5 mm (ADR-008). Which class a screen gets follows its width in millimetres and, since D211, how the machine is used: with a keyboard and a pointer, three panes start at 250 mm, so a 13-inch laptop is laid out as a desktop and a 13-inch tablet as a tablet (ADR-048).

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

By D296 the planet in this screen gave way to the base's station in 3D (`Game/Station.md`), which is built (`Plan.md`, C-16 and C-23). The frame, the panels and the marks' shapes stand, as D313 below amends them.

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

**Decided (D459). The title and the queue panel, tighter.** By the owner's choice of 29 December 2026 from two versions beside the concept: this one, and one that kept the layout.

- **The figures are one row** under the base's name, each a small word over its figure: COMMAND, SITES, STAFF, and POWER where the station stands on its ground. A tap on the sites or the staff opens the board of modules, and a tap on the power the ground. "Light to" and "Standing orders" keep their lines.
- **A section of the queue is one line:** its name, its count and "+ Queue" at the line's end, with its jobs under it. Full, the action reads "Full". "CONSTRUCTION" reads "BUILD" where it does not fit. On a governed colony the plan has a line of its own there.
- **A phone takes the plates,** and since D465 the one-line sections too: the action is its plus alone, and the job that finishes first stands under the section's name in the same line, with its time and its bar, so a busy queue is as tall as an idle one.
- **A ship's place goes under its name** where the two do not fit on one line, on every device.

**Set aside:** one "Work queue" with group labels; the Shield's line kept at the field's middle; the title halved with both lines kept. Built as C-26 (`Plan.md`).

---

## 11. Words

The term table, how the game writes and each answer's words are in [Game/Words.md](Game/Words.md), sections 11.1 to 11.3.

---

## 12. Open

- **A second theme,** such as high contrast or colour-blind safe. The `Theme` is a value, so it is possible, but nothing passes one yet (ADR-047).
- **Whether the night fill should know the body's neighbour,** such as Hollin's light on Cradle. That needs a per-body parameter (ADR-047).
