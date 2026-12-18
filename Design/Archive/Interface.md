# Vector:Zero — Interface

**Archived on 18 December 2026 (D335).** The rules of this page that still bind are in `UIDesignSystem.md`: its principles in section 1, its sizes in sections 4 and 9, its popovers and hints in 6.5, its buttons and options in 6.6, the Briefing's model and card frame in 6.2, its decision card and standing orders in 6.7, its rule for labels in section 7, and its words and answers in section 11. What it said of the map is `Game/System-Map.md` 2.19's. The rest is the record of the Ruler's Desk, whose screens SA.9 retired (D117). No rule is read from this page.

**7 December 2026 (D78, D79, D92):** this document describes today's screens, which the overhaul (`Game/Stage-A.md`) replaces once it lands.

**7 December 2026, at the pause (`MvpPlan.md`, "Paused"):** stage A's screens have landed beside these, and the first week is the default launch (D138). Where they supersede this document:
- **The Briefing (section 5)** gives way to the base view's event rail (D92, D103; ADR-030, ADR-036). Its decision card and answers (5.4, 5.9) live on in the rail's answer sheet, which reads the Briefing.
- **The regions and their standing orders (section 6)** are reached in the first week only through the answer sheet's standing-order row.
- **What's coming (section 7)** gives way to the rail's "in flight", "coming up" and "next news".
- **The map (section 8)** is, in the first week, the system screen's map of the home group, reached from the base view and zoomed into a body's planet screen or body sheet (D100, D164, D165; ADR-037). Its toolbar, inspector and fixed framings were the Ruler's Desk's only, and are not drawn there.
- **The order composer (section 9)** has no counterpart: the base view's site sheet, Shipyard tab, ships strip and send sheet give the first week's orders.
- **The first-encounter hints (10.2)** are replaced by the chamberlain's hints on the rail (D118, SA.7, ADR-042).

**8 December 2026, SA.9 (D117):** the screens this document describes are retired: the Briefing, the regions and their standing orders, what's coming with its timeline strip, the order composer, the drill, and the seat screens' first-encounter hints. `--desk`, which launched the Ruler's Desk with them, is gone, and a launch runs the first week only. This document is not rewritten. It stands as the record of the screens stage A replaced, and of the rules the new screens keep: plain wording, physical sizes, the two clocks and the knowledge boundary.

**6 December 2026 amendment (D64):** the owner approved the brighter steel-blue military command-dashboard concepts and asked for implementation. Section 19 and Mockups/CommandDashboard/ (removed on 10 December 2026; in git at `78e941f`, see [Design/Mockups/README.md](https://github.com/Zwaliebaba/VectorZero/blob/c7a5750be499171e754f780fe4317bb2b46d8039/Design/Mockups/README.md)) supersede the earlier colour/material treatment. Physical sizing, plain wording, the knowledge boundary and the two-clock rules remain authoritative.

How the seat screens look, read and behave: the Briefing, the regions and their standing orders, what is coming, the map, the explanations and the drill. `GameDesign.md` says what the game is and `MvpPlan.md` the order it is built in; this document says what the player sees and touches, word for word. Every figure it shows is one the rules compute (D49).

**Status.** Approved by the owner on 5 December 2026 (D58), with the phone fixes now written into 5.4 and 5.5; the owner's decisions on the open questions are in section 18. It is built by MvpPlan S4.12 to S4.19. Its first-time test (17) can still change it. Mockups of every screen were in Mockups/Redesign/, with their HTML sources (removed on 10 December 2026; in git at `78e941f`, see [Design/Mockups/README.md](https://github.com/Zwaliebaba/VectorZero/blob/c7a5750be499171e754f780fe4317bb2b46d8039/Design/Mockups/README.md)).

**Why it exists.** The owner played the stage 4 build on the desktop, three panes, on the generated fortnight at Monday 07:02, with raiders inbound at Vesper, and judged the screens "way too complex and not understandable". The findings, worst first:

1. No screen answers "what is happening, and what should I do?". The desk opens on "Handled by doctrine · Vesper: 3 reports"; the good news, "Nothing known needs you.", is small grey text at the bottom left.
2. The text contradicts itself. "Unknown contact inbound at Vesper Works: too short a window: doctrine's, keep or change" stands above "An order sent now lands — still in reach: 4 h 45 min before doctrine answers it".
3. The two clocks are raw text on every line: "from 11:50 there · from 11:51 here — Doctrine answers", seven rows to a report.
4. Everything has the same weight. Tabs, global actions, map framings, zoom, answers and settings are all the same dark rectangle. There is no primary action.
5. Jargon nobody explains: doctrine, standing answer, stand to, shadow, cover the approach, accepted odds 3:2, held, act-by. No answer says what it does or what it costs.
6. Regions is a settings form: a ten-line block per region, and nineteen identical buttons with the current choice marked by a small ‣.
7. Expected shows one line on half a screen.
8. The map is not tied to what is chosen, its labels collide, it has no legend, its caption is dense, and six large buttons repeat what gestures do.
9. Nothing says what the goal is, what a visit is, or why everything is old.

---

## 1. Principles

Each is a test a screen is held against, as section 1 of `GameDesign.md` holds the design.

1. **One sentence first.** Every visit opens on one sentence in large type that says what is happening and what, if anything, the player should do, and by when. Everything else on the screen supports that sentence.
2. **Say what it does, not what it is called.** Every answer the player can give says, in plain words, what will happen and what it risks. A name is a handle, never the explanation.
3. **The two clocks are drawn, not written.** "There" and "here" are shown once per decision, as the delay bar (5.5), not repeated as text on every line. Text carries a time only where a time is the point.
4. **One primary action per screen.** It is the only filled, bright button on screen. Everything else is quieter: secondary, quiet or a link.
5. **Calm when calm.** "All quiet" is good news and is said as loudly as bad news. A screen with nothing to do says so and says when there will be.
6. **Every figure is the rules'.** No probability, no risk percentage, no estimate the rules do not compute (D49). A figure that is an earliest bound says "from" or "could". Rounding a computed figure for display is allowed and is stated where it matters ("1.5 million km").
7. **Colour never alone.** Every state has a word and a shape as well as a colour (MvpPlan 3.10).
8. **Narrow first.** The phone layout is designed first and the others grow from it; a wider screen shows more at once, never more words per item (D49).
9. **The game's own reports are never folded away.** A report of what standing orders did, and a last transmission, open in full (D49). What is folded away is the arithmetic behind a decision, which is one tap away under "Compare outcomes".
10. **Plain words, the design's names one tap away.** The screen says "standing orders"; the "?" beside it says what they are, and the glossary page lists the design's own term beside it.

---

## 2. Words

### 2.1 The term table

The owner's decision of 5 December 2026: plain in-game names for the design's terms, in one table. **The owner approved the table as proposed on 5 December 2026**, "scout them" and "meet them outside" included. The glossary of `GameDesign.md` keeps the design's names and gains the in-game names as aliases. The code's identifiers keep the design's names in any case (`Response::StandTo`); only the strings drawn change.

| Design term | Proposed in-game name | One-line explainer (the "?" text) | Where it appears |
|---|---|---|---|
| doctrine | **standing orders** | What your commanders do when no order from you can reach them in time. You set them in advance, one per kind of situation, for each region. | Briefing, Regions, Standing orders page, reports |
| standing answer | **standing order** | One of a region's standing orders: what it does in one kind of situation. | Standing orders page, decision cards |
| the governor's default | **the default** | What a region does if you never set a standing order. It is the safest answer the rules know. | Standing orders page |
| desk | **Briefing** | Your first page: what needs you, what is moving, and what was handled for you. | Tab |
| Decide (desk group) | **Needs you** | A situation an order from you can still reach, with time to think. | Briefing |
| (short window still in reach) | **Yours to change** | Standing orders will handle this, because it came up too fast to wait for you; a change you send now still arrives in time. | Briefing |
| In motion | **In motion** | Operations and orders you sent that have not yet reported back. | Briefing |
| Handled by doctrine | **Handled for you** | What standing orders did, and what you could no longer reach in time. | Briefing |
| Optional (opportunities) | **Worth a look** | Something you may do, already filled in. | Briefing |
| Expected, and the timeline | **What's coming** | Everything you expect to hear, and everything due to happen, in time order. | Tab |
| End visit | **Done for now** ("Done" on a phone) | Ends this visit and tells you when the next news is due. | Top bar |
| act-by | **standing orders act** | The moment the commander there stops waiting for you and does what the standing order says. | Delay bar, cards |
| leave-by | **change by** / **decide by** | The last moment an order can leave you and still arrive before standing orders act. | Cards, headline |
| lands | **arrives there** | When your order reaches the place it is for. | Delay bar |
| acknowledged | **confirmed** | When word that your order arrived reaches you. | What's coming |
| result known | **you hear the result** | The earliest you can know what your order did. | Delay bar |
| there / here | **there** / **here** | "There" is the clock where it happens; "here" is when the news reaches you. | Delay bar, time chips |
| old light | **old news** | Everything you see is as old as the light that carried it. The further away, the older. | First-encounter hint, glossary |
| seat of command | **where you are** | You are in one place, a settlement or a ship. Every delay is measured from there. | Top bar ("aboard the court ship"), map |
| accepted odds | **fight only at …** | How far outnumbered a region's forces may be and still fight. Worse than this, they refuse battle. | Standing orders page, cards |
| evens | **even odds or better** | Fight only if not outnumbered. | Standing orders page |
| 3:2 | **up to 3 to 2 against** | Fight when outnumbered by up to half again. | Standing orders page |
| 2:1 | **up to 2 to 1 against** | Fight when outnumbered by up to twice. | Standing orders page |
| any | **at any odds** | Always fight. | Standing orders page |
| unknown contact inbound | **Unknown ships heading for {place}** | Ships nobody has identified could reach one of your places within a day. | Cards |
| settlement under assault | **{Place} under siege** | Raiders are at the place and its clock is running. | Cards |
| settlement threatened | **Help for {place}** | Whether the region's reserve goes to a threatened place, and when. | Cards, Standing orders page |
| convoy threatened | **{Convoy} in danger** | Something is waiting in the approach your convoy is about to enter. | Cards |
| convoy | **the {from}–{to} convoy** | A convoy is named by its route, from where it loaded to where it is bound; where two share a route, by when it left as well: "the Pale Harbor–Halla convoy of Tue 07:00". Its two ends are the bodies it loads at and is bound for, not their regions (the owner's decision of 5 December 2026). | Cards, the order composer |
| supply low | **{Region} running low on {good}** | A store will run dry within 10 days. | Cards |
| stand to | **raise the alert** | Freighters stay in port and the guard stays home; the place makes a quarter less until it is over. | Answers |
| shadow | **scout them** | One ship flies past them without stopping and reports who they are and how strong. | Answers |
| cover the approach | **meet them outside** | The guard goes out and fights them on their way in, if the odds allow. | Answers |
| hold | **hold out** | The place waits for help. | Answers |
| evacuate and scuttle | **evacuate and burn the stores** | In the siege's last six hours, everyone leaves and the stores are destroyed. | Answers |
| buy them off | **pay them to leave** | Raiders only. They take the payment and go. | Answers |
| relieve when the clock starts | **send help once the siege starts** | The reserve leaves when a siege begins, so a feint cannot draw it off. | Answers |
| relieve at once | **send help at once** | The reserve leaves as soon as the ships are seen. | Answers |
| stay (relief) | **keep help at home** | The reserve moves only on your order. | Answers |
| press on | **keep going** | The convoy arrives as planned. | Answers |
| stand off | **wait outside a day** | The convoy holds back and arrives up to a day late. | Answers |
| turn back | **turn back** | The convoy flies home with its cargo. | Answers |
| ration | **ration** | Use and output are halved until the next delivery. | Answers |
| emergency run | **rush a delivery** | The nearest region with stock sends its spare freighter fast. | Answers |
| buy (supply) | **buy from the trader** | The trader sells propellant for materials, delivered at its next call. | Answers |
| Held | **in sight** | Seen now, burning; its course is known. | Map, cards |
| On rails | **dark, course known** | Its drive is off where a sensor would have seen it burn, so it is still on its line. | Map |
| Bounded | **dark, area known** | Its drive is off; it is somewhere inside the circle drawn. | Map |
| Lost | **lost** | Out of all sensor cover since the time shown. | Map |
| presumed | **not yet confirmed** | An order to it should have arrived, and you have not heard that it did. | Map, Regions |
| holds without you | **holds without you** | It can hold out until help arrives without an order from you. | Regions |
| in reach: help {t} | **help can reach it: {t}** | Help needs this long, counting the news reaching you and your order going back. | Regions |
| cannot be relieved: help {t} | **on its own: help {t} away** | Help cannot arrive before it could fall. | Regions |
| contact | **ships** / **contact {n}** | Something seen that is not yours. | Cards, map |
| strength {a} to {b} | **strength {a} to {b}** | What is seen of a burning force is its size times its thrust, so its strength is known within a point either way. | Cards, map |

Kept as they are, because they are already plain: operation, region, governor, convoy, raid, siege, guard, reserve, strength, propellant, materials, store, trader.

**Where this departs from the first direction** (approved by the owner). Two of the first examples were not taken:

- *Shadow → "follow it".* The ship does not follow: it flies past without braking, looks, and comes back (MvpPlan 13). "Follow" promises a ship that stays with the contact and keeps reporting, which nothing does. **"Scout them"** says what happens.
- *Cover the approach → "intercept".* D37 says there is no interception in mid-flight, and a player who reads "intercept" will expect one. The guard fights near its own settlement, in the last hours of the raiders' flight. **"Meet them outside"** says that, and contrasts with the shield the guard leaves behind (D198).

### 2.2 How the game writes

- **Sentences, not records.** "Raiders could reach Vesper Works from 11:50", not "from 11:50 there · from 11:51 here — They can have arrived".
- **One clock per sentence.** A sentence about a place far away uses that place's clock ("there") and says so once, in a time chip (5.6). The delay bar carries both.
- **Times** stay as the owner decided (ADR-016): to the minute, rounded down, with the day left out on the same day. "From" marks an earliest bound and nothing else.
- **Durations** as the game writes them: "4 h 44 min", "2 days 22 h".
- **Distances** in a sentence are rounded to two significant figures with their unit ("1.5 million km"); the exact figure is under "Compare outcomes" and on the map.
- **Names** are capitalised as names ("the Home Squadron", "Vesper Works") and never shortened to ids. A contact with no name is "contact 8" in the map's caption and "unknown ships" in a sentence.
- **No shouting.** "OVERDUE" becomes the word *Overdue* on a tag with its own shape (5.3).

---

## 3. Size classes and the frame

The three size classes stand as MvpPlan 3.9 has them: one column under about 180 mm of width, two panes up to about 290 mm, three above. The targets stay 9 mm and the body em 3.5 mm (ADR-008). The headline is 2.0 em, a card title 1.35 em (the kit's `Heading`), and nothing is smaller than the body em: a "small" line is the body size in the muted colour, never a smaller size. Used with a keyboard and a pointer, as Windows says a machine is, three panes start at 250 mm instead, so a 13-inch laptop gets the desktop's layout and the same width held as a tablet keeps two (D211, ADR-048).

### 3.1 Navigation

| | Phone (one column) | Tablet (two panes) | Desktop (three panes) |
|---|---|---|---|
| Tabs | A bar of four along the **bottom**, under the thumb: Briefing, Regions, Coming, Map. Each tab is an icon shape and a word; "What's coming" is shortened to "Coming" for room. | Three tabs along the top, and a quiet "Map" button at their right. | Three tabs along the top; the map is always the third pane and has no tab. |
| A card or region, opened | Replaces the list; "‹ Briefing" at the top goes back, as does Esc. | Opens in the right pane beside its list. | Opens in the middle pane; the map follows it in the third. |
| The map | A tab. Opening a card's "Show on map" goes to it with the thing chosen. | As ADR-017 has it: in sequence after the list and its card, reached by "Map" or the 4 key and left by "Back". | Always beside, and follows the selection (8.1). |
| Keys | 1 to 4 choose the tabs; Esc goes back; Enter on the focus. | 1 to 3 choose the tabs, 4 goes to the map and back. | 1 to 3 choose the tabs; Esc closes the opened card. |

The owner decided on 5 December 2026: on the phone the map is a tab of the bottom bar, which amends ADR-017's placement for one column (a note in ADR-017 says so); on the tablet it stays as ADR-017 has it.

### 3.2 The top bar

One line, the same on every tab:

- **Left: where and when.** "Mon 07:03 · aboard the court ship" in the body size, the time in bold. Tapping it opens a popover: "You are aboard the court ship, bound for Vesper Works, arriving Tue 07:00. News from Vesper takes 2 min to reach you, from Home 17 min, from the Pale 4 h 59 min." The figures are the light from the seat to each governor (`SeatLink`), as the Regions tab shows them.
  *As built (ADR-024):* docked, the popover reads "You are aboard the court ship at Halla." A seat that rides with no force reads "at Halla", or "on the way to …". The line is one line at every size: on a phone it leaves the arrival to the popover, and what still does not fit ends in "…".
- **Right: "Done for now".** A secondary button (12.1), never the primary. Under it, or beside it from two panes up, the next news (5.8): "Next news 17:00". On a phone it reads **"Done"**, so that where the seat is stays visible beside it (the owner's decision of 5 December 2026); it does the same.
- **Right: "⋯".** A quiet button that opens a menu: *Full screen* / *Window* (ADR-002's toggle, moved here), *Glossary*, *Run the drill again*, *Show hints again*, *Developer* (under `--dev` only), *About this build*.

"New operation" leaves the top bar. It is the primary action of the Regions tab when nothing else is (6.1), a button on every force (6.2), and an entry on the Briefing when the Briefing is quiet (5.7). The developer page keeps the 9 key (MvpPlan 3.8).

### 3.3 Buttons

Four emphases and one selected state (12.1):

| Style | Look | Use |
|---|---|---|
| **Primary** | Filled with the accent, bold text in the dark ink. | The one thing the screen is for: "Send order", "Keep standing orders", "Next" in the drill. At most one on screen. |
| **Secondary** | Outlined in the accent, text in the text colour. | Real actions that are not the point: "Done for now", "Compare outcomes", "Change standing orders". |
| **Quiet** | No fill and no outline until pressed; text in the accent. | Navigation and small tools: "‹ Briefing", "⋯". |
| **Danger** | Outlined in the warning colour, with a warning shape before the label. | Only for answers that destroy something of the player's own: "Evacuate and burn the stores". |
| **Option (selected)** | A row with a radio ring; chosen is a filled ring, a bold label, a 1 mm accent bar at the leading edge and a lighter fill. Unchosen is an empty ring. | An answer on a card; a standing order; a fight limit; the thrust of an operation. |

A list whose rows each carry an action, such as the Shipyard's Order, the Lab's Research or the send sheet's Send, gives each row a Secondary button: none of them is the one thing the screen is for. The sheet's own action in its footer stays Primary, and a Primary already on the screen, such as a body card's View base, steps down to Secondary while a sheet with its own Primary is open beside it (D218).

A control drawn over the world, such as the system map's +, − and Recenter, is Secondary on one panel of the overlay surface: a Quiet button over the star's corona or the nebula has no edge to see. Recenter alone steps down to Quiet while the view is already on its target, so that it lights up when the player drifts away (`Game/System-Map.md` 2.19, M47, ADR-050).

---

## 4. Colour and type

Colour still means something, always with a word and a shape beside it. The tokens, their values, their measured contrast and what each is paired with are in `UIDesignSystem.md` 2, since D207 replaced the palette this section used to list. The roles are unchanged: `needs` (amber) for what needs the ruler, `standing` for what standing orders did, `motion` for what is in flight, `warning` for loss and danger, the accent for the primary and the selected; `positive` (green) is new, for "all clear". On the map, ships not yours stay in the warning colour and your forces in the accent.

Text is Segoe UI, as the build has it (ADR-007). Two weights only: regular and bold.

---

## 5. Briefing

Replaces the desk. It is the model of MvpPlan 3.5 (`CommonLogic::ReadDesk`, `ReadLedger`), regrouped and reworded, with three additions to the model: the raid card, "Yours to change" and the next news (13).

### 5.1 Order of the page

1. **The headline** (5.2).
2. **Needs you** — decision cards (5.4), by when to decide, the earliest first.
3. **Yours to change** — decision cards whose window is too short to wait for the player but which an order sent now still reaches (5.4), by the change-by time.
4. **In motion** — operations and orders in flight (5.6).
5. **Handled for you** — what standing orders did, and what the player could no longer reach (5.7).
6. **Worth a look** — opportunities, when anything produces one.

**Where this differs from D49.** D49 lists "what the player has set in motion" first and "what still needs a decision" second, while its own Why says the first question is "what needs me, and by when?". The Briefing puts what needs the player first, and D58 records the change.

### 5.2 The headline

One sentence, 2.0 em, bold, at the top of the Briefing, under the top bar. Below it one line in the body size, muted. The first rule that applies is the one shown:

| # | When | Headline | Line below |
|---|---|---|---|
| 1 | One card needs you | "**Raiders are heading for {region}. Decide by {decide-by}.**" for a raid card; otherwise "**{Card title}. Decide by {decide-by}.**" | "Standing orders act if you don't. {N other things} handled for you." |
| 2 | Several cards need you | "**{N} things need you. The first by {decide-by}.**" | as rule 1 |
| 3 | A siege nothing can reach | "**{Place} is under siege, and nothing can reach it in time.**" | "It can fall from {time there}. Its last word will reach you." (D43: one entry, not a countdown) |
| 4 | Cards are yours to change, none needs you | "**Raiders are heading for {region}. Standing orders will meet them.**" | "You can change that until {change-by}." |
| 5 | An operation is overdue | "**No word from {operation} since {time}.**" | "It was due {due}. Silence can be news." |
| 6 | All quiet, something is due | "**All quiet. Next news at {next news}.**" | "Nothing needs you. Since {last visit}: {the first Handled for you card's title, as a sentence}." |
| 7 | All quiet, nothing is due | "**All quiet.**" | "Nothing needs you, and nothing you set in motion is due to report. Standing orders have the rest." |
| 8 | Nothing has reached you yet | "**No news yet.**" | "Reports take time to reach you: {region} {light}, …" |

`{N other things}` counts the cards of groups 4 and 5 that the player has not opened, and the clause is left out at zero. `{last visit}` is the start of the last visit, from `VisitTracker`. `{change-by}` and `{decide-by}` are the latest an order can leave the seat and arrive before standing orders act (13.2).

*As built (ADR-024):* `{last visit}` is a time as the Briefing writes one ("Since 07:00", "Since Mon 22:40"). Before any visit of the run has ended there is no last visit, and the sentence reads "Lately: {the first Handled for you card's title}."

Examples, from the engine (section 15):

- The owner's moment, the fortnight at Mon 07:03: "**Raiders are heading for Vesper. Standing orders will meet them.**" / "You can change that until 09:48."
- The one-raid drill at Mon 07:20: "**Raiders are heading for Home. Decide by Wed 02:38.**" / "Standing orders act if you don't."
- The one-raid run at Thu 07:01, after a standing-order change to the Pale: "**All quiet. Next news at 17:00.**" / "Nothing needs you. Since Wed 07:00: the raid on Home is over."

### 5.3 Card anatomy

Every card on the Briefing has the same frame, so a reader learns it once:

- **A tag** at the top left: shape, word and colour. ◆ *Needs you* (amber); ◆ *Yours to change* (amber, outlined diamond); ➤ *In motion* (violet); ⛨ *Handled for you* (teal); ▲ *Overdue* (warning); ▲ *Last transmission* (warning).
- **A time chip** at the top right: the one time that matters for the card, with "there" or "here" when it is a far place's clock. "Decide by Wed 02:38", "Change by 09:48", "Due 17:00", "Heard Wed 15:38".
- **A title** in the heading style: one plain sentence or name. "Unknown ships heading for Vesper".
- **One or two lines of body**: what happened, in a sentence.
- Closed, that is all. Opened (a tap anywhere on the card), the card grows the parts of its kind below.

A card on the list is never more than five lines tall closed on a phone. The ten-line rows of today become a title and a sentence.

### 5.4 The decision card

The card of "Needs you" and "Yours to change". Opened, from top to bottom:

1. **Tag, chip and title** (5.3).
2. **The situation, in a sentence or two.** What was seen, how strong, how far, and where it could arrive. The light-age chip (5.6) sits after the first time.
3. **What you have there.** One line: the guard of the threatened place and the region's reserve, with their strength as last heard and how old that is. On a "Yours to change" card it follows the sentence that says why standing orders have it.

   **On the phone** both fold under one link, so the card fits about one and a half screens at most: "**Why is this yours to change? ›**" on a "Yours to change" card, "**What you have there ›**" on a "Needs you" card. A tap opens them in place.
4. **The question,** in bold: "How should {region} meet them?", "What should {place} do?", "What should convoy {name} do?", "What should {region} do about its {good}?".
5. **The answers,** three options in the selected-option style (12.2). Each shows its name in bold and **one line** from 5.9. Only the chosen answer opens to its **"Does:"** and **"Risk:"** lines, at every size class. The current standing order wears a teal ⛨ *Standing order* badge. Where the rules say an answer would turn into another one now, its one line says so ("Now it would stay in: odds over your limit.") and, chosen, a "Now:" line spells it out ("3 against 8 to 10 is worse than your limit of up to 3 to 2 against, so the guard would stay in and raise the alert."). Nothing is chosen when the card opens, except on a "Yours to change" card, where the standing order is.
6. **"If you do nothing:"** one sentence from 5.10.
7. **The delay bar** (5.5).
8. **Make it standing.** A toggle, "Also make this {region}'s standing order", under the answers on a "Needs you" card (today's "Make standing for this region"). A "Yours to change" card has none: what it sends is a standing-order change (below).
9. **The primary button**, whose label says what will be sent:
   - "Needs you", nothing chosen: disabled, "Choose an answer".
   - "Needs you", an answer chosen: "**Send: {answer}**", and below it in muted text, "Arrives there {lands}. You hear the result from {result known}." On a raid card it says how many orders that is and when each arrives (the owner's decision of 5 December 2026): "Sends 3 orders, one each for Tuve, Halla and Brask. All arrive at Home at 07:37." Orders to one region go to its governor and arrive together; the line lists a time per place only where they differ.
   - "Yours to change", the standing order chosen: "**Keep standing orders**", with "Keeping sends nothing." under it. It marks the card read and moves it to "Handled for you".
   - "Yours to change", another answer chosen: "**Change standing order to: {answer}**", and below it, "Arrives at {region} {lands}, before standing orders act. It applies to this raid and to every one after it."
10. **Secondary: "Compare outcomes"** opens the comparison (5.11). **Quiet: "Show on map"** chooses the contact on the map.

After sending, the card collapses to a line in "In motion": "{Answer} sent to {region}. Arrives there {lands}; you hear the result from {result known}." This replaces today's status line under the buttons.

**Why "Yours to change" sends a standing-order change and not a one-off answer.** D41 makes a window too short to be met doctrine's from the start, with "keep or change" afterwards, and the engine's buttons on such a report send a standing-order change today (ADR-016, answer 7). A change that lands before standing orders act does decide this raid, because standing orders are read at the moment they act (MvpPlan 13, "Orders"). The card says so in words instead of contradicting itself. **The owner decided on 5 December 2026 that it sends a standing-order change only**, with no one-off answer: D41 holds.

**The raid card.** One raid raises several situations: the fortnight's contact 8 raised three at Vesper, and the one-raid scenario's contact 7 raised five at Home, plus two for convoys. Today each is its own line. The Briefing shows **one card per raid**: the open "unknown ships" situations of one region raised by one contact, with the "help for {place}" situations raised at the same moment for the same places (13.1). Its sentence names each place and when it could be reached; its answers are the answers to "unknown ships"; choosing one sends one order per threatened place, each with its own premise, so that each still lapses on its own (D41), and the card says how many and when each arrives (the owner's decision of 5 December 2026). "Different answer for one place…" is a quiet link under the answers that opens the per-place list. The "help" situations show as one line under "What you have there": "Help: standing orders send the {reserve} once a siege starts. Change…".

*As built (ADR-024):* "Different answer for one place…" is on a raid card that needs you, with two places or more. A raid that is yours to change changes the region's standing order, which has no per-place form, so its card has no link. The list is one row per place: its name, and its answers side by side. A place follows the answer chosen above, and says "(as above)", until it is given one of its own. The send note lists a time per place where the times differ: "They arrive at Tuve at 07:37 and Brask at 07:38."

**Worked example: the owner's moment.** The generated fortnight of `HOSTED_RUN_SEED`, Mon 07:03, the seat aboard the court ship 2 min from Vesper (section 15). As drawn on the phone in briefing-decision-phone.png:

> ◇ Yours to change · Change by 09:48
> **Unknown ships heading for Vesper**
> Strength 8 to 10, burning hard, seen 06:59 there 🕑 2 min old. Could reach Vesper Works from 11:50 and Vesper Cut from 12:17.
> Why is this yours to change? ›
> **How should Vesper meet them?**
> ◉ **Raise the alert** ⛨ Standing order — Does: ships stay in port and the guard stays home; Vesper makes a quarter less until it is over. Risk: you learn nothing more about them.
> ○ **Scout them** — One ship flies past and reports back.
> ○ **Meet them outside** — Now it would stay in: odds over your limit.
> If you do nothing: standing orders raise the alert at Vesper Works at 09:50 and at Vesper Cut at 10:17.
> [delay bar, and its key]
> [ Compare outcomes ]   Map
> **[ Keep standing orders ]** — Keeping sends nothing.

"Why is this yours to change?" opens: "This came up with less than 6 hours' warning, which is shorter than the time between visits, so Vesper's standing order handles it. You can still change that order until 09:48." and "What you have there: the Vesper Guard, strength 3, at Vesper Works (as of 07:00). Help: standing orders send it once a siege starts. Change…". From two panes up both are shown open, and the answers are the same: one line each, the chosen one open.

The contradiction of finding 2 is gone: the card says once, in words, that standing orders have it and why, and that a change still arrives in time; "2 h 45 min" moves to the delay bar and "Compare outcomes".

### 5.5 The delay bar

The two clocks of D49, drawn. It is a small space-time diagram: two lanes, one for "there" and one for "here", and light drawn as a slanted line between them.

- **The axis** runs left to right in real time, from now to a horizon that holds the card's last moment that is not off scale (at least 1 hour, at most 3 days). Ticks are labelled in the seat's clock. A moment beyond the horizon is an arrow at the right edge with its time.
- **The lanes.** The top lane is "**There** · {place}", the bottom "**Here** · {where you are}".
- **Marks:**
  - *Now* — a vertical line through both lanes, labelled "Now 07:03".
  - *Your order* — a violet line from now on the here-lane up to a ◆ on the there-lane at **arrives there** (`lands`), and back down to a ● on the here-lane at **you hear the result** (`resultKnown`). The slant of each leg is the light delay: near vertical for Vesper's 2 min, five hours wide for the Pale.
  - *Standing orders act* — a teal ⛨ on the there-lane at act-by, with a dashed slant down to its "heard here" tick. From it, the there-lane is hatched teal to the right: after this, it is standing orders' doing.
  - *They could arrive* — an amber ▸ on the there-lane at the earliest arrival, labelled "could arrive from 11:50".
  - *Decide by* — on a "Needs you" card, an amber bracket on the here-lane from now to decide-by, labelled "decide by Wed 02:38"; on a "Yours to change" card, "change by 09:48".
  - *Earliest it can fall* — the earliest fall, usually off scale: "can fall from Thu 11:50 ›".
- **Each mark is a target** (9 mm): tapping it opens a popover with the moment in both clocks, "There 09:50 · heard here 09:51", and its explainer (10.1).
- **No mark is drawn that the ledger does not compute.** The bar is the ledger of MvpPlan 3.5 drawn; "Compare outcomes" keeps its rows as text.

**No label collides** (the owner's decision of 5 December 2026), with another label, a mark or a line of light. Labels are placed by the rule of 12.6, in this order: "Now"; the order's two labels; standing orders act; could arrive; change-by or decide-by; the off-scale arrow's label; the tick times last. Each takes the first free place among a few named rows (above the there-lane, below it, the caption row, above the here-lane, and the tick row), on either side of its mark. Every mark, and the slanted line from standing orders acting there to their being heard here, is placed first as an obstacle. A tick time with no room is dropped; any other label with no room is a defect of the layout, and the bar's test fails on it (12.5). The owner found "could arrive from 11:50" running into "falls Thu 11:50", and "Now 07:03" over the 09:00 tick; under this rule the first goes to another row and the tick is dropped.

On the phone the bar is the full card width and about 26 mm tall, and carries its marks and a few tick times only: every label moves into a key of one line per mark directly under the bar, led by the mark's shape ("⛨ standing orders 09:50", "▲ could arrive from 11:50", "▬ change by 09:48", "◆ arrives 07:05 · ● result 07:07", "▶ falls Thu 11:50", "◆ your order arrives 07:05 there · ● result 07:07 here"). From two panes up it is about 30 mm tall and the labels sit beside their marks, placed by the rule of 12.6.

*As built (S4.14, ADR-024):* a full bar too narrow for every label beside its mark takes the phone's keyed form, so no label is ever dropped; on the two runs the tests lay out, labels fit beside their marks from 120 mm of bar (the owner's moment) and 87.5 mm (the drill's step 4). A label slides to the nearest free place in any of its rows, so a far mark's label stays near it rather than crowding the marks at "Now"; where that leaves a label with no room, the rows are tried one at a time before the bar is keyed. A tick time keeps a whole gap from every label, "Now" included.

Worked example, the Vesper Works row of the owner's moment: now 07:03; order arrives there 07:05; result heard here 07:07; standing orders act there at 09:50, heard 09:51; could arrive from 11:50; change by 09:48; can fall from Thu 11:50, off scale. At 2 min of light the legs are close to vertical, which is the point: Vesper is near, and the bar shows it.

### 5.6 Light-age chips, and the card for things in motion

**The light-age chip** replaces "from 11:50 there · from 11:51 here" on a line. It follows the first time of a sentence about a far place: a small rounded tag, "🕑 2 min old" or "🕑 4 h 59 min old", whose figure is the light from that place to the seat when the word left. Tapping it opens "Seen there at 06:59. Heard here at 07:01. News from Vesper takes 2 min to reach you." It is drawn only where the light is at least a minute: inside a neighbourhood the delay is seconds and the chip would be noise.

**In motion cards.** Closed: "➤ In motion · Due {time}" / "**{Force}: {aim} {target}**" / "Next word: {it arrives} — due here {time}." Opened: the operation's marks as a vertical list, each a ring that fills when heard ("● It left — heard 08:05", "○ It arrives — due here Wed 16:05"), and "Overdue: no word since {time}" with the ▲ shape when a mark is past due. An order that is not an operation ("Standing-order change for the Pale") shows "Arrives there {lands} · confirmed here {acknowledged}".

### 5.7 Handled for you

One card per raid or situation, closed to a title and a sentence of outcome; never "Vesper: 3 reports". Titles, by what became of the report (`RegionReportKind`):

| Kind | Closed card |
|---|---|
| DoctrineApplied | ⛨ "**Standing orders: {answer} at {place}**" / "{Situation sentence}. Applied {time there}, heard {time here}." |
| AnsweredByOrder | ⛨ "**Your order: {answer} at {place}**" / "Carried out {time there}." |
| AnswerSent | ➤ moves to In motion |
| ShortWindow, still in reach | ◆ moves to Yours to change (5.4) |
| ShortWindow or TooLate, out of reach | ⛨ "**{Situation title}: standing orders have it**" / "No order from you could arrive before {act-by there}." |
| NoSiegeHeard | ⛨ "**{Situation title}: watch — no siege heard**" / "The raiders could have arrived from {arrival there}. No siege has been heard; standing orders hold." |
| EndedUnanswered | ⛨ "**{Situation title}: over**" / "It ended at {time there} before anything was needed." |
| LastTransmission | ▲ "**{Place}: last transmission**" / "{Place} {fell / was plundered / was scuttled} at {time there}." Opens in full. |

Opened, a report shows: the sentence; "**Why:** your standing order '{answer}' for {situation} in {region}" (G1 asks players to say why each outcome happened: the card says it); what the other answers would have done, when the model computes it (D41; not built, ADR-016); the delay bar, read-only; "Change standing orders" (secondary), which opens the Standing orders page at that situation.

A raid that is over folds into one card: "**Raid on Home: over**" / "Raiders reached Tuve at Wed 10:46 there. Standing orders held Tuve and sent help. The raiders left at 15:18, strength now 1 to 3. The Home Squadron is down to 3 from 6." Every figure is a report the seat holds (section 15).

**"Watch: no siege heard"** (D60) is its own state, not "too late". It is a threat whose contact could have arrived by now, with no siege heard and no act-by reported: the contact may be there, nothing says it is, and standing orders hold. It goes by when news could arrive here: the card takes this state only once the arrival plus the light from the region to the seat has passed (the owner's decision of 5 December 2026). Before that it is filed by its window, and its ledger row reads "not yet heard": it could already have arrived, and the news is on its way. At Farpoint the raiders could arrive from 02:33 there; a siege begun then could not be heard at Halla before 07:33, so the threat is watched from then and not at 07:05. The desk files it under Handled for you (`RegionReportKind::NoSiegeHeard`), and its ledger row and the verdict on an order sent now read the same words (`LedgerMark::NoSiegeHeard`). When a siege is heard, the situation it opens takes the card's place.

**When the Briefing is quiet,** under the headline and before "Handled for you", two quiet suggestions in place of an empty page: "Plan an operation" (secondary, opens the composer) and "Look at your regions" (quiet). D24's "all quiet is allowed to be a good answer" stands; the suggestions are offered, not pressed.

### 5.8 Done for now, and the next news

"Done for now" ends the visit as "End visit" does (`VisitTracker::EndNow`), and before the two visit questions shows one sheet:

> **Done for now.**
> Next news: **17:00**, when the Pale confirms your standing-order change.
> Nothing needs you before then. Standing orders have the rest.

When something needs the player: "Before you go: **Raiders are heading for Home. Decide by Wed 02:38.** If you don't, standing orders act." When nothing is due: "Nothing you set in motion is due to report. Standing orders have the rest." The two questions of MvpPlan 3.8 follow on the same sheet.

**The next news** is a new model figure (13.3): the earliest moment at which anything the player set in motion is due to report (D50), or a decision falls due. Today's "Nothing known needs you before 19:40" is folded into it and leaves the screen.

### 5.9 What each answer does and risks

The words of each answer, as the card draws them: the one line always, Does and Risk when the answer is chosen. Where the rules say an answer would now act as another, its one line is replaced by a short "Now" line ("Now it would stay in: odds over your limit."). `{place}` and `{region}` are filled in; a bracket is drawn only when it applies.

| Answer | One line | Does (chosen) | Risk (chosen) |
|---|---|---|---|
| Raise the alert | Ships stay in port; the guard stays home. | Freighters stay in port and the guard stays home. {Place} makes a quarter less until the ships arrive, turn away or are identified. | You learn nothing more about them, and the output is lost for good. |
| Scout them | One ship flies past and reports back. | One ship of {guard} flies past them without stopping and reports who they are and how strong. | That ship is away for the round trip, and the guard is one smaller meanwhile. [With no guard at {place}: "Now: {place} has no guard, so this would act as Raise the alert."] |
| Meet them outside | The guard goes out to fight on the way in. | The guard goes out and fights them on their way in, if the odds are within your limit. Ships coming in behind it are protected. | The guard fights outside the shield. [Now: "{own} against {low} to {high} is worse than your limit of {limit}, so the guard would stay in and raise the alert."] |
| Hold out | Keep everyone in and wait for help. | {Place} keeps its people and stores and waits for help. | If no help comes before the siege can end, raiders take half the store above the reserve, and {place} makes nothing for a week. |
| Evacuate and burn the stores | Leave in the last six hours; burn the stores. | In the siege's last six hours, the crew and any garrison leave and the stores are destroyed. The raiders get the bare site. | You lose the stores yourself, and {place} makes nothing for a week. |
| Pay them to leave | Raiders take a payment and go. | Raiders only. {Region} pays {price} materials and they leave at once. The siege ends. | The price doubles every time in this region, and it can come out of the reserve. |
| Send help once the siege starts | The reserve leaves when a siege begins. | The reserve leaves when a siege begins, if the odds on arrival are within your limit. | A feint cannot draw it away, but it arrives after the raiders and fights without being dug in. |
| Send help at once | The reserve leaves as soon as they are seen. | The reserve leaves as soon as the ships are seen, for whichever place would fall first. | If it gets there first it fights dug in, but a feint at one place can draw it away from the real target. |
| Keep help at home | The reserve moves only on your order. | The reserve stays where it is unless you order it out. | {Place} gets no help unless you send it yourself. |
| Keep going | The convoy arrives as planned. | The convoy arrives as planned. | If raiders are waiting at {destination}, they meet it there. |
| Wait outside a day | Arrive up to a day late, once it is clear. | The convoy holds its braking burn and arrives up to a day late, once the approach is clear. | Its cargo is late; if the raiders stay longer than a day, it still meets them. |
| Turn back | Fly home with the cargo. | [Only before the halfway point.] The convoy flies home and its cargo goes back into store. | Nothing is delivered. |
| Ration | Halve use and output until the next delivery. | Use and output in {region} are halved, and its forces fly only at low thrust, until the next delivery lands. | Half of {region}'s output is lost for as long as it lasts. |
| Rush a delivery | Another region sends its spare freighter fast. | The nearest region with stock sends its spare freighter fast. 20 of its 30 arrive; the rest burns on the way. | That region's spare freighter is away for the trip. |
| Buy from the trader | 30 propellant for 120 materials. | [Only where the trader calls.] 30 propellant for 120 materials, paid now, delivered at the trader's next call. | It is dear: a quarter of what you pay is lost for good. |

The figures in this table are the catalogue's own (MvpPlan 13): a quarter, six hours, half, a week, 20, 30, 120. `{price}` is drawn only when the model computes it for the region (13.4); until then the line reads "20 materials the first time in a region, and double each time after", which is the rule itself.

### 5.10 "If you do nothing"

| Card | Sentence |
|---|---|
| Needs you | "If you don't decide by {decide-by}, standing orders will {standing answer, as a verb phrase} at {place} at {act-by there}." |
| Yours to change | "If you do nothing: standing orders {standing answer} at {place} at {act-by there}." For a raid card, one clause per place. |
| A siege nothing can reach | "If nothing changes: {place} can fall from {time there}. Its last transmission will reach you." |

The verb phrases: "raise the alert", "send a ship to scout them", "send the guard out to meet them", "hold out", "evacuate and burn the stores", "pay them to leave", "send help once the siege starts", "send help at once", "keep help at home", "keep the convoy going", "hold the convoy outside for a day", "turn the convoy back", "ration", "rush a delivery", "buy from the trader".

### 5.11 Compare outcomes

The owner's decision of 5 December 2026: the figures sit one tap away, under "Compare outcomes", not on the card. It opens as a sheet over the card on the phone and in place of the card from two panes up, with "‹ Back to the card". It has two parts:

1. **The clocks,** as today's ledger rows (MvpPlan 3.5), one table: *There*, *Here*, *What*, and *Known* or *Not yet heard*. This is where the Farpoint example of MvpPlan 3.5 is read row for row, and where S4.8's test of it now looks.
2. **The answers side by side,** one column each, with the rows the rules compute and nothing else:
   - **What leaves:** the points that go and for how long, where the response names them (scout: one point, for its round trip as the model works it out).
   - **The odds now:** own strength (with the dug-in point where it counts) against the contact's band, and the region's limit; "would fight" or "would refuse".
   - **What it costs:** the catalogue's price where it has one (pay them to leave, buy from the trader, rush a delivery), and "a quarter of {place}'s output until it ends" for raising the alert.
   - **What it cannot change:** the earliest arrival and the earliest fall.

No row estimates who would win a fight or what would be lost: the rules decide a fight by dice (MvpPlan 13) and nothing on screen predicts one. What each row reads is in 13.4.

### 5.12 Briefing, per size class

- **Phone.** One column: top bar, headline, then the cards. A decision card opened fills the screen under "‹ Briefing"; the primary button is pinned to the bottom above the tab bar, so it is always under the thumb. briefing-decision-phone.png, briefing-quiet-phone.png.
- *As built (S4.14, ADR-024), every size class:* the list, an opened card and "Compare outcomes" are shown a page at a time, by a swipe, the wheel, or "More ▾" and "▴ Back up", because the kit cannot clip a block cut by the edge. A page is the whole blocks that fit above the pager and the pinned footer (a sentence, one answer, the bar); a turn brings the first block that did not fit to the top. Each answer is a block of its own; a group's heading is one block with its first card, and a card's question one block with its first answer, so a page never ends on a heading or a question. The folded aims are one line, cut with "…" where narrow. There is no smooth scrolling.
- **Tablet.** The headline spans both panes. Left pane: the card list. Right pane: the opened card, with the primary button at its foot. With nothing opened, the right pane shows the first card of the highest group opened. briefing-decision-tablet.png, briefing-quiet-tablet.png.
- **Desktop.** Headline over the first two panes. Left: the list. Middle: the opened card. Right: the map, showing the opened card's contact and places (8.1). briefing-decision-desktop.png, briefing-quiet-desktop.png.

---

## 6. Regions and standing orders

### 6.1 The Regions tab

A list of region cards, ordered by the light from the seat to the governor, nearest first, as today. The primary action of the tab is "**New operation**", at the foot.

A region card, closed:

> **Vesper** · `2 min` light badge
> ◆ Raiders heading for it (a status line, from the Briefing's cards, with the card's shape)
> Vesper Works — on its own: help 4 days 10 h away
> Vesper Cut — holds without you
> Forces: the Vesper Guard 3 · the court ship 1, arriving Tue 07:00
> Stores: no report yet

- **The status line** is one of: "◆ Needs you: {card title}", "◆ Raiders heading for it", "⛨ Quiet", "▲ Under siege: {place}", "▲ Overdue: {operation}". It uses the Briefing's tag shapes.
- **The light badge** is a pill with the delay, "2 min", "17 min", "4 h 59 min", drawn longer for a longer delay (its width grows with the logarithm of the delay, from 1 s to 1 day), so the ladder reads as a ladder.
- **Each settlement** on its own line with its response line (D42), led by a shape: ● holds without you, ◐ help can reach it, ○ on its own.
- **Forces** in one line, each "name strength", "not yet confirmed" where presumed.
- **Stores**: "Materials 120 · propellant 50 · as of Tue 07:00" with the light-age chip, or "no report yet". Every region, near or far, sends its stores in its daily summary at 07:00 (D60), so "no report yet" shows only before the first one is heard: at the owner's moment, Mon 07:03, for all three.

Opened, the region shows each of those with room, and three actions: "**Standing orders**" (secondary), "New operation for {force}" on each force (secondary), and "Show on map" (quiet).

### 6.2 The Standing orders page

Reached from a region card, from a decision card's "Change standing orders", and from a report's "Why". One page per region, with the region's name and light badge at the top and a one-line explainer under it:

> **Vesper's standing orders**
> What Vesper's commanders do when no order from you can arrive in time. A change reaches Vesper in 2 min and is confirmed here 2 min after that.

Then six sections, each a heading, a sentence that says when it applies, and its options in the selected-option style, each option with its one-line "does" (5.9). The current choice is selected; the default wears "Default" in muted text.

1. **When to fight** — "How far outnumbered Vesper's forces may be and still fight. Worse than this, they refuse battle and stay behind the shield." Options: Even odds or better · Up to 3 to 2 against (default) · Up to 2 to 1 against · At any odds.
2. **Unknown ships heading for a place** — "Ships nobody has identified could reach one of Vesper's places within a day." Raise the alert (default) · Scout them · Meet them outside.
3. **A place under siege** — "Raiders are at a place and its siege clock is running." Hold out (default) · Evacuate and burn the stores · Pay them to leave.
4. **Help for a threatened place** — "Whether Vesper's reserve goes to a threatened place of its own, and when." Send help once the siege starts (default) · Send help at once · Keep help at home.
5. **A convoy in danger** — "Something is waiting in the approach a convoy bound for Vesper is about to enter." Keep going (default) · Wait outside a day · Turn back.
6. **Running low** — "One of Vesper's stores will run dry within 10 days." Ration (default) · Rush a delivery · Buy from the trader.

Changing an option does not send at once. The page collects the changes and its one primary button, pinned at the foot, reads "**Send {N} change(s) to Vesper**", with "Arrives there 07:05 · confirmed here 07:07" under it. Sent, each changed section shows "➤ Changing to {answer} · in force there {lands}, confirmed here {acknowledged}" until it is confirmed: the in-flight state ADR-016 describes, now in the section it concerns. "Undo changes" is a quiet link while anything is unsent.

Fourteen of today's nineteen buttons become options in a list with one selected state; "accepted odds 3:2" becomes "Up to 3 to 2 against" with a sentence.

**Decided (D235). The answer sheet carries the standing order as one line.** Beside an answer, the answer sheet gives the standing order as one line, "Standing order: Raise the alert", with a Change that opens its choice; one set of answers shows at a time. Alone on the sheet, from the rail's standing hint, the choice is the sheet, as before.

### 6.3 Per size class

- **Phone.** The region list; a region opens full screen; its standing orders are a further page with "‹ Vesper". regions-phone.png, standing-orders-phone.png.
- **Tablet.** List left, the region or its standing orders right.
- **Desktop.** List left, the region or its standing orders in the middle, the map right, framed on the region. regions-desktop.png, standing-orders-desktop.png.

---

## 7. What's coming

The owner's decision of 5 December 2026: the Expected screen and the two timeline strips of S5.3 (`CommonLogic::Timeline`, `GameApp::TimelineStrip`, branch `claude/stage5-timeline`) merge into one screen, and the strips leave the bottom of every other screen.

**The page,** top to bottom:

1. **The two strips** of S5.3, the next 24 hours and the next 14 days, each one lane wide with "now" at the left, carrying the five kinds of `TimelineKind` as marks with their shapes: ▸ arrival (amber for a contact, blue for your own), ⛨ standing orders act, ➤ order in flight as a bar from sent to result, ● report due, ✓ completion. A "there" moment carries a short tail to its "heard here" tick, as on the delay bar. Each mark is a 9 mm target; a tap scrolls the list below to it and selects it.
   *As built (ADR-024):* the tails are on standing orders acting and on a contact's arrival, the two moments the timeline knows a region for; each runs from its mark to a tick on the axis at when the ledger would hear it. A tail whose tick is past the strip's end runs to the edge with no tick. A completion, the seat's own arrivals, reports due and orders in flight have none.
2. **The list,** in time order, under day headings "Today", "Tomorrow", "Wednesday 10 December", each row: a time ("11:50" in bold, "there" or "here" after it where it is a far place's clock), its shape, and one sentence. Examples from the owner's moment, Mon 07:03:
   - **09:48** ◆ Last moment to change Vesper's standing orders for this raid.
   - **09:50** there ⛨ Standing orders act at Vesper Works: raise the alert.
   - **10:17** there ⛨ Standing orders act at Vesper Cut.
   - **11:50** there ▸ Raiders could reach Vesper Works, at the earliest.
   - **12:17** there ▸ Raiders could reach Vesper Cut, at the earliest.
   - Tomorrow **07:00** ▸ You arrive at Vesper Works aboard the court ship.
   - Thursday **07:00** ▸ R-1 arrives at Pale Harbor.
3. **Overdue** rows stay at the top with ▲ until heard: "**Overdue** · No word that the Home Squadron arrived. It was due Wed 16:05; last word Tue 09:12."

Each row opens the card it belongs to on the Briefing, or the region.

**What's new in the model:** the "change by" and "decide by" moments of 5.4 join the act-by items, which S5.3 limits to the "decide" group; a "Yours to change" card's act-by is shown as well (13.2).

**Per size class.** Phone: the 24-hour strip, then the list; the 14-day strip is a toggle on the strip ("24 h | 14 days"). Tablet and desktop: both strips stacked over the list, across two panes; the desktop's third pane is the map. coming-phone.png, coming-desktop.png.

**What it removes:** the strips along the bottom of every seat screen (ADR-017 left room for them, and that room is given back), and the Expected screen's single grouped list.

---

## 8. The map

### 8.1 It follows the selection

- **Choosing** a card, a region, a force or a row of What's coming chooses its subject on the map: the contact of a raid card, the region's group for a region, the force, the place of a row. The map frames it, keeping the current width if the subject is in view and changing to the narrowest of the three framings that holds it if not.
- **Choosing on the map** works the other way: a contact chosen on the map opens its card on the Briefing (desktop: middle pane; phone and tablet: a sheet over the map with "Open the card").
- **The chosen mark** has a ring and its label in bold; everything else stays as it is drawn.

### 8.2 The legend

A "Legend" quiet button at the top right of the map opens it as a popover; on first opening the map, a hint points at it (10.2). Its rows, each a drawn sample and its words:

| Sample | Words |
|---|---|
| ■ filled blue square | Your force, where it was last heard |
| □ hollow blue square | Your force, not yet confirmed where an order sent it |
| ▣ square with a dot | You (where you are) |
| ● filled red disc | Ships in sight |
| ◯ red ring with its line | Dark, course known: on its line, inside the wedge |
| ◎ red ring with a dot and a circle | Dark, area known: somewhere in the circle |
| ✕ red cross | Lost since the time shown, last seen here |
| ━ solid line | A course in sight, or your force's plan |
| ┅ dashed line | A dark contact's line |
| ○ grey disc | A body |
| scale bar | Distance, and how long light takes to cross it |

Today's long lines are the courses of contacts and the plans of your forces; the legend names them, and the plans gain the force's colour.

### 8.3 Labels that do not collide

Labels are placed by the rule of 12.6: each candidate position round a mark (right, left, above, below), the first that collides with no label and **no mark** already placed. Today's `PlaceLabels` checks only labels against labels, which is how "the court ship" came to be drawn through by a mark. The chosen mark's label is placed first, then contacts, then your forces, then bodies; a label with no room is dropped and its mark keeps its target, so a tap still names it in the chooser.

### 8.4 The caption

One line above the map names the chosen thing in words, and "Details" opens the rest:

- **Short:** "**Contact 8** · in sight · strength 8 to 10 · seen 06:59 there 🕑 2 min old".
- **Details** (a popover): "Coming to a stop at 13:21 on its present course. It could reach Vesper Works from 11:50 at the earliest. Seen burning hard. Its light left it at 06:59 and reached you at 07:02." and "Open its card" (secondary).
- **On a phone** the line is too narrow for the age chip and two buttons of 9 mm, so the caption takes two rows: the name and summary on top, and the age chip, "Details" and "Legend" beneath, so that the age of the report stays on screen. It keeps both rows with nothing chosen, so choosing does not move the map (the owner's decision of 5 December 2026).
- **Never wrapped:** on every screen the line is cut with "…" where it does not fit; Details holds the whole of it.

### 8.5 Compact controls

*As built on the system map (`Game/System-Map.md` 2.19, M47, M48, M52, ADR-050):* there are no framings, so there is no framing button and F no longer cycles anything. The cluster at the map's upper right is **+**, **−** and **⌖ Recenter** ("⌖" alone on the phone): three 9 mm targets 1.5 mm apart, Secondary on one overlay panel. **Level** appears below Recenter while the view is turned or tilted away from its default. Above the cluster, where the framing menu was, is the scale readout: a bar of the largest 1-2-5 distance that fits in 24 mm, the distance above it in bold and its light time below. The keys: + and − zoom by a factor of 2 a press, and held, they zoom on continuously. Q and E turn, R and F tilt, and Home recenters. A second Home, already on the selection, enters its Outpost. The arrows pan while no control holds the keyboard focus. The paragraph below is the flat map's design.

The six large buttons become a small cluster at the map's right edge, each at the 9 mm target with a 6 mm visual: **+**, **−**, and a framing button that cycles Home · Home and Vesper · Whole system, with its current name in the caption line. "Centre on it" becomes a ⌖, shown only while something is chosen: at the foot of the cluster, as the mockups draw it. The keys stay (ADR-017): + and − zoom, F cycles the framings. They remain because a mouse with no wheel and the keyboard must reach every width (ADR-017).

### 8.7 The tilted view and Flat

*Superseded on the system map by the 3D view (D200, ADR-045) and the continuous map (`Game/System-Map.md` 2.19, ADR-050).* The view turns freely, and tilts between 20° and 75° off straight down, with Level to return to the default. There is no Flat and no 2D/3D button. The scale bar is always shown, because it is measured level and at the middle of the view, which makes it true at any turn and tilt. The text below is the flat map's design, kept for its history.

The map opens tilted (D59, ADR-021): the system seen from above and to one side, tilted back about 35° with north up and away, every mark the same size near or far. The compact cluster of 8.5 gains one button that names what it does: **2D** looks straight down, and the map is then the plan of S5.1 exactly, scale bar included; **3D** goes back. (As built in S4.17: "Flat" and "Tilt" are wider than the cluster's 6 mm buttons.) There is no free tilt and no rotation; pinch, the wheel, a drag and + and − work the same in both.

- **What tilting adds.** The sun and the bodies are lit spheres, lit from the sun. A faint grid lies on the plane of the system, fading towards the far edge. Each force and each contact stands over a small shadow on the plane. What lies beyond the middle of the view is drawn a little dimmer. Labels are never dimmed.
- **The scale.** Tilted, a bar would be true in one direction only, so there is none: the caption line's foot says what one grid square is, "Grid squares: 1 AU · 8.32 light-minutes", and the orbits carry the rest. Every distance and delay in a label, the caption and Details is unchanged.
- **The legend** (8.2) gains three rows, shown only while the map is tilted: "● lit grey sphere: a body", "▬ dark shadow under a mark: where it is on the plane", and "grid: one square is the length shown". The scale bar's row is shown only in Flat.
- **A group has no mark of its own.** Its bodies are drawn, and never its centre, at either setting (the owner's answer of 5 December 2026).
- **Touch and labels** work on where the marks are drawn, in both settings: a tap goes to the mark drawn under it, and labels are placed clear of the drawn marks (8.3).

### 8.6 Per size class

Phone and tablet: the Map tab, full screen under the top bar, the caption as a sheet at the bottom. Desktop: the third pane, caption on top. map-phone.png, map-desktop.png.

---

## 9. The order composer

Kept as S4.6 and ADR-016 built it, restyled to the kit additions; its content is not part of the owner's findings and changes little.

- Its title reads "**New operation**", with a one-line explainer: "One order a force carries out without hearing from you again."
- The aim, force, target and end are option lists in the selected-option style, not steppers, wherever there are no more than six choices; the target, which has more, keeps its stepper.
- The three thrusts are options, each with its two lines as today: "Arrives Wed 16:05 · 12.0 propellant · seen from 0.1 AU".
- "Its absence leaves without relief: Brask, Tuve" keeps its words, with the ○ shape.
- One primary button, "**Send operation**", with "Arrives there {lands} · you hear it left {acknowledged}" under it; "Cancel" is quiet.

---

## 10. Explanations

### 10.1 The "?" explainer

Every term in the table of 2.1 that appears on screen is drawn with a dotted underline and a small "?" after it the first three times in a visit, and with the dotted underline only after that. A tap on the term opens a popover (12.3) with:

*As built (S4.14, ADR-024):* the kit draws a run of text in one style, so the explainer is a quiet "?" beside a term where it stands as a heading (the Briefing's groups), not a dotted underline inside a sentence.

- the in-game name in bold;
- the one-line explainer of 2.1;
- one line, in muted text: "In the design: {design term}";
- "Glossary ›" (quiet).

The texts are those of 2.1, word for word. The glossary of `GameDesign.md` is their source and the owner's approval makes them aliases there.

### 10.2 First-encounter hints

A hint is a small card with a pointer, anchored to what it explains, with "Got it" (quiet). Each is shown once per player, remembered in the run folder beside the run's logs and not in `Run.sav` (the owner's decision of 5 December 2026), and at most one is on screen at a time; a hint never covers a primary button. "⋯ › Show hints again" resets them.

*As built (ADR-024):* a hint takes the first side of its anchor (below, above, right, left) that has room and is clear of the Primary buttons drawn in its frame. Where no side is, it moves up or down the screen to the nearest place clear of both its anchor and those buttons, and failing that sits at the foot of the screen. It never covers its anchor.

| Hint | When it first shows | Text |
|---|---|---|
| Old news | The first time a time chip or a light badge is drawn | "**Everything here is old news.** Reports travel at the speed of light. News from Vesper is 2 min old when it reaches you; news from the Pale, 4 h 59 min." |
| The delay bar | The first decision card opened | "**Two clocks.** The top lane is what happens there; the bottom is when you hear of it. The slanted lines are light, crossing the distance." |
| Standing orders | The first "Yours to change" or "Handled for you" card | "**Standing orders act when you can't.** If no order from you can arrive in time, the commander there does what you set in advance. Change them on the Standing orders page." |
| Done for now | The first time the Briefing is quiet | "**You can go.** Nothing needs you. The game tells you when the next news is due." |
| The map legend | The first time the map is shown | "**What the shapes mean** is under Legend." |
| When to fight | The first time a "Now:" line says an answer would not fight | "**Your fight limit** decides whether forces go out. Change it under When to fight." |

### 10.3 The glossary page

Reached from "⋯ › Glossary" and from "Glossary ›" in a popover. One list, alphabetical by the in-game name, each entry: the name in bold, its explainer, and "In the design: {term}". It holds every row of 2.1, and "4X", "AU", "light-minute", "g" and "propellant" from the glossary of `GameDesign.md`.

### 10.4 The goal, said once

The MVP starts in month 3 and states two aims on the desk from the first visit (MvpPlan 12). Today nothing says them. The Briefing carries a **Your aims** card under the headline at the first visit of a run and folded to one line after it ("Aims: find and strike the raiders' base · bring the Farpoint consignment home"), opening to:

> **Your aims this week**
> 1. **Find and strike the raiders' base.** Raiders have hit shipping near Vesper twice this month. Their base is within 1 AU of Vesper Works.
> 2. **Bring the Farpoint consignment home.** Convoy P-2 carries it, due at Halla Saturday 18:00.
> You may also found an outpost at Ashfall, a surveyed rock near Vesper.
> *A visit is a few minutes, a few times a day. Read the Briefing, decide what needs you, set what you can in advance, and go.*

---

## 11. The drill

**To be replaced by the tutorial** (`GameDesign.md` D66, `Archive/Tutorial.md`). This section stays in force until the tutorial lands.

### 11.1 What it is

The owner's decisions of 5 December 2026: a guided drill, called **the drill**, now, on the real screens, framed in the fiction as a drill and clearly not the real game. It plays the existing one-raid scenario: a developer's new run without a seed, the first raid of `HOSTED_RUN_SEED`'s fortnight (ADR-016, answer 3), which sends raiders at Home while the ruler is aboard the court ship, 17 min of light away. The drill's run has that raid and no convoys (the owner's decision of 5 December 2026), so the raid leads the Briefing at the drill's start; the rule that Needs you is ordered by decide-by holds everywhere. Time pauses while each step is explained; between steps the drill jumps ahead, and says how long that wait is in the real game. D58 records why this is not the sped-up tutorial D23 set aside.

**Framing.** It is called the drill and nothing else. Every drill screen carries a band across the top in the `motion` violet with a striped edge: "**DRILL** · nothing here is real · clock paused" (or "clock running" while the player acts). Its first card:

> **The drill**
> Before you take the seat, try a drill: one raid on Home, played on the real screens. The clock stops whenever there is something to explain, and jumps ahead when you would only be waiting. Nothing you do here carries into your run.
> **[ Begin the drill ]**   Skip for now

**How it is built** (13.6): the drill is a run of its own, started by the client's run host as a new run with `Raids::Drill` (the one-raid run's raid, without its convoys), held in memory, never written to `Run.sav` or the logs, and never counted. Its visit writes nothing to the real run's logs: no row in `Visits.csv` or any other (amended 5 December 2026, ADR-023; it was once to be a drill-marked row). The real run is paused and untouched while it runs, and resumes when it ends. It is optional (the owner's decision of 5 December 2026): offered at the first launch with "Skip for now", and always available from "⋯ › Run the drill again". Whether it was offered, skipped or played to its end is the drill's own state, kept beside the hints in the run folder (`Drill.txt`), and in neither `Run.sav` nor the logs. It needs no `--dev`.

**Coach marks** (12.4) dim the screen except the thing being explained, with a card beside it: the text, "Next" as the primary button, and "Step {n} of 9" in muted text. Where the step asks the player to act, "Next" is replaced by the action itself on the real screen, and the drill moves on when its check passes.

### 11.2 The steps

Figures in the texts are filled from the model when the step is shown; those quoted are what the drill's run gives at those moments. The clock stops at the first whole minute at which what a step waits for has been heard (ADR-023), so the stops are Mon 07:18, 07:55, Wed 12:07 and 15:39; section 15 quotes the one-raid run at its own moments.

| # | Clock | Coach mark: on what, and its text | The player | The drill checks before moving on |
|---|---|---|---|---|
| 1 | Mon 07:00, paused | The headline. "**This is your Briefing.** It opens on one sentence: what is happening and what you should do. Right now: nothing has reached you yet." | Taps Next. | — |
| 2 | Mon 07:00, paused | The top bar's "aboard the court ship". "**You are aboard the court ship.** Every report reaches you at the speed of light. From Home that takes 17 min, from Vesper 2 min, from the Pale 4 h 59 min. Everything you see is old news." | Taps Next. Then the drill runs the clock until the first report of Home is heard: "The drill skips ahead 18 min to 07:18. In the game, you would have waited." | The view holds an open "unknown ships" situation of Home. |
| 3 | Mon 07:18, paused | The raid card. "**Raiders are heading for Home.** Ships of strength 5 to 7 were seen burning hard 135 million km out. They could reach Tuve from Wed 04:57 there. Because they are far, you have time: decide by Wed 02:38." | Opens the card. | The card is opened. |
| 4 | paused | The delay bar. "**Two clocks.** Top: what happens at Home. Bottom: when you hear of it. Your order would arrive 07:35 and you would hear the result from 07:54. Standing orders act if you don't decide." | Taps Next. | — |
| 5 | paused | The answers. "**Choose how Home meets them.** Each answer says what it does and what it risks. The ⛨ one is Home's standing order: what happens if you do nothing." | Chooses an answer and taps "Send". | An `Answer` order to Home has been submitted, with a premise. |
| 6 | runs to Mon 07:55 | The In motion card. "**Your order is on its way.** It arrives at Home at 07:35; word that it did reaches you at 07:54. The drill skips ahead 37 min." | Taps Next when the confirmation is heard. | The order's acknowledgement is heard. |
| 7 | runs to Wed 12:07 | The Handled for you card of Tuve, below the headline. "**2 days 4 h later: Tuve is under siege.** The headline leads with what needs you first: “Help for Brask. Decide by 12:59.” The siege at Tuve is handled for you below. The raiders arrived at 10:46 there. You weren't asked: standing orders held Tuve and sent help when the siege started. In the game this was 2 days 4 h of waiting. Open it to see why." | Opens the card and reads "Why". | The card is opened. The headline's sentence is the Briefing's own, read when the step is shown, and is left out when nothing needs the player (the owner's decision of 5 December 2026). |
| 8 | paused | The "Change standing orders" button, then the Standing orders page of Home. "**Standing orders are yours.** Here is what Home does when you can't reach it in time. Change one, and send it." | Changes any option and taps "Send changes". | A `SetStandingAnswer` or `SetAcceptedOdds` order to Home has been submitted. |
| 9 | runs to Wed 15:39 | The headline. "**The raid is over.** The raiders left Tuve at 15:18 there; you heard at 15:39. That is a visit: read, decide what needs you, set what you can, and go. When you tap Done for now, the game tells you when the next news is due." | Taps "Done for now". | The visit's end sheet is shown. Then the drill's last card. |

The last card:

> **End of the drill**
> You read a raid, answered it in person, saw standing orders act while you were away, and changed them. In the real game, the waits you skipped are real: hours near home, days at the edge. Your run starts at Monday 07:00.
> **[ Take the seat ]**   Run the drill again

If the player's answer at step 5 changes the run so that a later step's event does not happen by its time (for example, a raid that turns away), the drill skips that step and says so: "This time the raiders turned away, so there is no siege to read." No step depends on one answer being chosen.

### 11.3 Later: hints over the real first day

When a first session is built (D50; not in the MVP, which starts in month 3), the same hints are laid over the real first day at its real pace: no pause, no jump. In outline:

- The six hints of 10.2, each tied to its first real occurrence.
- Three first-day hints of D50: "**Leave something in flight.** Before you go, give the outpost something to do tomorrow and send a ship somewhere." when the queue is empty at the first "Done for now"; "**Set a night order.**" when no standing order has been changed by the end of the first session; "**This is old light.**" on the first old track, stamped with its two times.
- Each is dismissed by doing the thing, not by a button.

This is outline only. It is specified when D50's first session is.

---

## 12. Kit additions

Each against the immediate-mode kit of `NeuronClient::Ui` (MvpPlan 3.10, S2.4), with what it costs. "Cost" is the work and what it adds to every frame; the kit stays game-blind (R9). The draw list already has rounded rectangles, circles, rings, lines and text with alpha, which every addition below is drawn from: no new shader, no new pipeline.

### 12.1 Button emphasis

`Ui::Button` gains an emphasis argument with a default of `Secondary`: `Primary`, `Secondary`, `Quiet`, `Danger`. Four new theme colours (`needs`, `standing`, `motion`, `warning`) join `Theme`. A pressed state keeps today's heavier outline (colour never alone). The kit warns in a debug build when two `Primary` buttons are drawn in one frame.
**Cost:** small. One enum, a switch on fill and stroke. Every existing call keeps compiling with the default; the seat screens are changed call by call.

### 12.2 The selected option

`Ui::Option(id, visual, label, detail, selected)` draws a row: a radio ring, a bold label, up to three wrapped lines of detail, an optional badge (a short text with a shape, for "⛨ Standing order" and "Default"), and, when selected, the filled ring, the 1 mm leading bar and the raised fill. `Ui::OptionGroup` wraps a span of them and returns the index chosen.
**Cost:** moderate. The row's height depends on its wrapped detail, measured as `PagedList` already measures rows; the group must lay out before it draws, which the kit does elsewhere. `Choice` stays for the short segmented controls (the 24 h / 14 days toggle).

### 12.3 The popover

`Ui::Popover(id, anchor, content)` draws a panel next to an anchor rectangle, on the side with room, with a pointer, above everything else drawn in the frame; a tap outside or Esc closes it. Content is a callback that draws with the kit into the popover's area.
**Cost:** the largest of the six. An immediate-mode kit draws in order, so a popover needs a **second layer**: the draw list gets an overlay segment that is drawn after the rest, and hit targets registered inside a popover take precedence, and block the targets under it, for the next frame. `HitTest` gains a layer number. One popover is open at a time, which keeps the state to one id and one anchor. Every other overlay below (coach marks, the legend, the chooser of ADR-017) reuses this layer.

### 12.4 Coach marks

`Ui::CoachMark(target, text, primaryLabel)` draws a full-screen veil at 70% of the background colour with a cut-out round the target rectangle (four rectangles about the hole, and a rounded stroke on its edge), and a popover beside the hole. While it is up, only the cut-out and the coach card take touches.
**Cost:** small, once the popover exists. The target rectangle must be known when the coach mark is drawn, so screens report the rectangles of the things the drill points at (a `Ui::Remember(id, rect)` that the drill reads the next frame). The drill's own logic (13.6) is game code in `GameApp`, not kit.

### 12.5 The delay bar

Not a kit widget: it draws game concepts. `GameApp::DelayBarView` draws it (built as `DelayBarLayout` and `DelayBarView`, since `CommonLogic` already has a `DelayBar.h`; ADR-024) from a small model (13.5) with the kit's primitives: two lanes, slanted lines, shapes and text, and a target on each mark that opens a popover.
**Cost:** moderate. The layout of labels on a 60 mm phone bar needs the collision rule of 12.6 in one dimension. It is a pure function from the model and a width to marks and label rectangles, so it is tested without a window, as `MapLabels` is.

### 12.6 Label collision avoidance

`NeuronClient::PlaceLabels(marks, labels, sizes, gap)`, generalising `GameApp::PlaceLabels`: candidate positions round each mark in order (right, left, above, below), the first whose rectangle overlaps no placed label **and no mark's visual**; unplaced labels are reported, not drawn. Priorities come from the order given.
**Cost:** small to moderate. Quadratic in labels, which is tens on the map and a handful on the bar; a grid is not needed at this count. It moves from `GameApp` to `NeuronClient` because the delay bar and the map both need it and it knows nothing of the game. `MapLabelsTests` move with it and gain the mark-overlap case.

### 12.7 Smaller pieces

- **A tag** (shape, word, colour), and **a time chip** (a rounded label). Drawing only; small.
- **A bottom tab bar** for the phone: `Tabs` drawn at the bottom with an icon shape above each word. Small.
- **A pinned footer:** a region of the screen that a list scrolls behind, for the primary button on a phone. Small: the list's area is reduced by the footer's height.
- **A toggle that reads as a switch** for "Also make this standing". Small: a second look for `Toggle`.

---

## 13. What the model needs

The screens draw what `CommonLogic` works out, as today (MvpPlan 3.5, ADR-013). The redesign needs these, each a pure function of the seat's view, tested without a window.

1. **Briefing cards** (`ReadBriefing`): the desk regrouped into the five groups of 5.1, with the raid card's grouping. A raid card groups the open, unanswered "unknown contact inbound" situations of one region with one contact, and the "settlement threatened" situations of that region about the same settlements opened at the same moment. Each card lists the situations it stands for.
2. **Change by, and decide by,** for every card an order can still reach: the latest moment an order can leave the seat and land before act-by, by `SeatLink`, as `DecisionLine::leaveBy` is worked out today, extended to short-window situations still in reach (13.1's "Yours to change"). A short-window situation is "Yours to change" while an order sent now lands before its act-by, and "Handled for you" after.
3. **The next news** (`NextNews`): the earliest of every report due of an operation in motion, every acknowledgement or result due of an order in flight, and every decide-by of a "Needs you" card. None when there is none.
4. **Compare outcomes** (`CompareAnswers`): for each answer of a card, what the catalogue's rules say from the region's view as the seat holds it: the force that would leave and for how long; own strength (with the dug-in point where it counts) against the contact's band, and whether that is within the region's limit; the catalogue's price where there is one, and the current price of paying raiders off in that region where the seat knows it. Nothing that needs a die.
5. **The delay bar** (`DelayBarModel`): from a ledger, the moments of 5.5 with their lane, kind and both clocks.
6. **The drill** (`GameApp::Drill`): the steps of 11.2 as data, each with the rectangle it points at (12.4), its text with the model figures it is filled from, its check as a predicate on the seat's view and the orders sent, and how far the clock runs before it.

---

## 14. What is removed

- The desk's line texts "Decide · …", "Handled by doctrine · {region}: {n} reports, {m} to read in full", "In motion · …", "Optional · …": cards replace them.
- The footer "Nothing known needs you before …": the headline and the next news replace it.
- The ledger as the first thing in an opened entry: it moves under "Compare outcomes".
- The status line "Sent: … lands there …, and its result can be known here …": the In motion card replaces it.
- The row of six buttons above the tabs: "New operation" moves to Regions and to quiet Briefings; "End visit" becomes "Done for now"; "Map"/"Back" becomes a tab; "Developer" and "Full screen"/"Window" move to "⋯".
- "Window" as a button on every screen.
- The ‣ marker on the current standing answer and the nineteen identical buttons of the region pane.
- The region row's ten-line block.
- The timeline strips along the bottom of every screen (ADR-017's reserved room).
- The map's "Zoom in", "Zoom out", three framing buttons and "Centre on it" as large buttons.
- "OVERDUE" in capitals.
- The clock line "Mon 07:03 at the seat · delay scale …": the top bar replaces it; a delay scale other than 100 shows as a tag "Delay ×5" on the top bar, since a comparison arm must be marked (MvpPlan 3.2).

Nothing is removed from what the screens can do. Every order the stage 4 screens can send, the redesigned screens can send.

---

## 15. Figures, and where they come from

Every figure in this document and in the mockups was read from the engine on origin/main of 5 December 2026, built headless on Linux from `CommonLogic`, `GameLogic` and `GameApp`'s `SeatText` and `SeatReading`, and printed with the functions the screens call (`ReadSeatDesk`, `ReadLedger`, `LedgerText`, `BudgetOf`, `KnownDoctrineOf`, `ExpectedItems`, `PlaceView::Assess`). The delay scale is 100 throughout.

**The owner's moment: the fortnight of `HOSTED_RUN_SEED` (20261205), Mon 07:03.** The seat aboard the court ship, Halla to Vesper Works, arriving Tue 07:00; light to Vesper 2 min, to Home 17 min, to the Pale 4 h 59 min. Contact 8: strength 8 to 10, burning hard and braking; seen 06:59 there, heard 07:01 (the ledger) and 07:02 (the track); 1,486,091 km from Vesper Works; coming to a stop at 13:21. Vesper Works: could arrive from 11:50 (heard from 11:51); standing orders act at 09:50 (heard 09:51); an order sent at 07:03 arrives 07:05 and its result is known from 07:07, 2 h 45 min before standing orders act, so the change-by is 09:48; earliest fall Thu 11:50. Vesper Cut: could arrive from 12:17 (heard 12:19); standing orders act at 10:17 (heard 10:19); earliest fall Tue 12:17. All three of Vesper's reports are short-window. Response lines: Vesper Works on its own, help 4 days 10 h; Vesper Cut holds without you; Halla help 4 days 10 h; Brask and Tuve hold without you; Pale Harbor on its own, help 17 days 9 h; Farpoint holds without you. Forces as of 07:00: the Home Squadron 6 and the escort 2 at Halla; the court ship 1; the Vesper Guard 3 at Vesper Works; the Pale Guard 2 at Pale Harbor; R-1 2 bound for Pale Harbor, arriving Thu 07:00. Every region's standing orders are the defaults, with "up to 3 to 2 against". No store has reported. Contact 7 is also held: strength 5 to 7, its light left at 06:47, heard 07:02, stopping Wed 10:46.

**The drill: the one-raid run of `HOSTED_RUN_SEED`.** Mon 07:20: contact 7, strength 5 to 7, seen 06:52 there and heard 07:10, 135,244,084 km from Halla; standing orders act at Wed 02:58 (Tuve), 03:00 (Halla), 03:04 (Brask), so decide by Wed 02:38, 02:41 and 02:44; could arrive at Tuve from Wed 04:57, Halla from 04:59, Brask from 05:04; an order sent at 07:20 arrives 07:37, result known from 07:56. Wed 12:06: Tuve under siege since 10:46 there (heard 11:06); standing orders held it (applied 11:46, heard 12:06) and sent help when the siege began (10:46); it can fall from Sat 10:46. Wed 15:38: the raiders seen leaving at 15:18, strength 1 to 3; the Home Squadron reported at 3. Thu 07:00, after a standing-order change to the Pale sent at 07:00: it arrives at the Pale at 12:00 and is confirmed here at 17:00.

**What the figures showed that the redesign does not fix.** Taking these figures turned up three things the screens drew faithfully and that looked wrong in the model. All three are now settled in the engine (commit 5b0ca45 and D60); this document's figures are unchanged by them:

1. **The desk's act-by was two hours late; the act-by times here are the corrected ones.** For an inbound contact, MvpPlan 3.11's act-by is when the contact is predicted to be 2 hours from the settlement. The desk bounded a situation without an act-by by the contact's earliest arrival (ADR-013), with no two hours taken off: on main of 5 December the ledger says standing orders act at Vesper Works "from 11:50", margin 4 h 44 min, while the governor acted at 09:50. The investigation of the owner's screenshot confirmed this as an engine bug, and a fix is in progress. The figures in this document and the mockups are the corrected ones: the act-by the governor actually applied (Vesper Works 09:50, Vesper Cut 10:17; Tuve Wed 02:58, Halla 03:00, Brask 03:04), with no "from", the margin 2 h 45 min, and change-by and decide-by worked out from them with the same light delays the desk uses (2 min to Vesper; 19 to 20 min to Home). Checked against the fixed engine (5b0ca45): at Mon 07:02 the ledger reads "Mon 09:50" there and "Mon 09:51" here with a margin of 2 h 45 min (pinned by `ActByTests`' `TheOwnersMomentReadsTheGovernorsActBy`), and the drill's act-bys are Tuve Wed 02:58, Halla 03:00, Brask 03:04, as here.
2. **Two convoy situations sit in "decide" with no decide-by, and their ledgers say "too late".** In the one-raid run at Mon 07:20, "convoy threatened" for convoys 0 and 1 are in the desk's second group with no leave-by, while their ledger rows read "An order sent now lands — too late". The raid card of 13.1 does not group them, and the Briefing would show them as two "Needs you" cards that cannot be answered in time. **Fixed in 5b0ca45:** the governor's act-by was never reported to the seat, so the desk had no decide-by to file them by. Governors now report the act-by when a situation opens and on each move; in the one-raid run convoy 0's act-by is Tue 10:00 (decide by 09:40) and convoy 1's Fri 16:00 (decide by 15:40), and both sit in Needs you with a decide-by they can be answered by.
3. **No near region reports its stores.** Over the whole one-raid week the seat hears the Pale's stores in its daily summary and nothing of Home's or Vesper's, so the Regions tab says "no report yet" for both all week. **Decided (D60):** every region's daily summary goes to every seat of its empire, near or far, so Home's and Vesper's stores now report daily.

---

## 16. The mockups

Rendered from HTML and CSS by Chromium at a device scale factor of 2, in Mockups/Redesign/ (removed on 10 December 2026; in git at `78e941f`, see [Design/Mockups/README.md](https://github.com/Zwaliebaba/VectorZero/blob/c7a5750be499171e754f780fe4317bb2b46d8039/Design/Mockups/README.md)); the sources and the script that writes them are in `src/` (`make.py` writes the pages, `render.js` renders them). The phone is drawn 70 mm wide (390 CSS pixels), the tablet 274 mm (1,280), the desktop at Windows' 96 dpi (1,600 × 1,000), so that the 9 mm targets and the 3.5 mm em are physical, as ADR-008 has them. Text is Segoe UI where installed and Inter otherwise. Map positions are a schematic of the Home and Vesper framing; every word and time on them is the engine's.

| File | What it shows |
|---|---|
| `briefing-phone.png` | The owner's moment: the Briefing list on a phone |
| `briefing-decision-phone.png`, `-tablet.png`, `-desktop.png` | The same, with the Vesper raid card open |
| `briefing-quiet-phone.png`, `-tablet.png`, `-desktop.png` | All quiet, Thu 07:01 of the one-raid run, with a report open from two panes up |
| `regions-phone.png`, `regions-desktop.png` | Regions at Mon 07:03 |
| `standing-orders-phone.png`, `standing-orders-desktop.png` | Vesper's standing orders, with one change not yet sent |
| `coming-phone.png`, `coming-desktop.png` | What's coming at Mon 07:03 |
| `map-phone.png` | The map with contact 8 chosen and its details open |
| `map-desktop.png` | The map beside the Briefing, following the open card, with its legend |
| `drill-step4-phone.png`, `drill-step4-desktop.png` | Drill step 4: the delay bar |
| `drill-step7-phone.png`, `drill-step7-desktop.png` | Drill step 7: Tuve under siege, two days later |

## 17. The first-time test

A test of the redesign by people who have never seen the game, run before G1's play and again at S7.2. It stands beside G1, which already asks that players "can say why each outcome happened" (MvpPlan 15): this test asks whether they can say what is happening and what they would do, and G1 then asks whether they can say why.

**Who.** Three people who have not seen the game, its design or its screens, and are not told what a 4X game is. The owner is not one of them.

**Set-up.** The redesigned build on the tablet, in the generated fortnight of `HOSTED_RUN_SEED` caught up to Mon 07:03 (the owner's moment), with first-encounter hints on and the drill **not** run. No one explains anything. The tester may tap anything and may not send an order.

**Five minutes,** then three questions, answered aloud and written down word for word:

1. "What is happening?"
2. "What would you do now, and by when?"
3. "If you did nothing, what would happen?"

**Pass:** two of three say, in their own words, that ships are heading for Vesper (or a place in it); that the game will deal with it by itself unless they change something; and a time before which they could change it, within half an hour of the change-by the screen shows. And none of them names a figure the screen does not show.

**Change course:** if two of three cannot say what is happening, the headline and the raid card are reworked before anything else is built. If they can say what is happening and not what would happen if they did nothing, the "If you do nothing" sentence and the delay bar are reworked. If any names a figure the screen does not show (a chance, a strength not on screen), the wording that suggested it is found and changed.

**Then the drill.** The same three run the drill, and the five minutes and three questions are asked again at Wed 12:06 of the one-raid run, with a fourth: "Why is Tuve under siege, and why did you not decide it?". Pass: two of three say the raiders came and their standing orders answered.

---

## 18. The owner's decisions, and what is still open

The owner decided on 5 December 2026:

1. **The redesign is approved**, with phone fixes: on the phone each answer shows its name and one line, Does and Risk open only for the chosen answer, the paragraph on why standing orders have it and "What you have there" fold under one link, and a decision card fits about one and a half phone screens at most (5.4). No label on the delay bar collides, by the same rule at every size class (5.5).
2. **The term table is approved as proposed** (2.1), "scout them" and "meet them outside" included.
3. **"Yours to change" sends a standing-order change only**, as specified; there is no one-off answer (D41 holds).
4. **The drill is optional and is called "the drill":** offered at the first launch with "Skip for now", always available from "⋯". There is no Admiralty (11.1).
5. **Needs you comes first** on the Briefing (5.1); D58 amends D49.
6. **The raid card:** one tap sends one order per threatened place, and the card says how many and when each arrives (5.4).
7. **The phone has a bottom tab bar, with the map as a tab** (3.1). ADR-017's placement for one column is amended in a note there; the tablet stays as ADR-017 has it.
8. **Hints** are remembered per player in the run folder, with "Show hints again" in "⋯" (10.2).
9. **The aims card** stands as written (10.4).

Still open:

- ~~**The convoy situations in "decide" with no decide-by** (15, finding 2)~~. **Closed:** an engine bug, fixed in 5b0ca45. The governor's act-by now reaches the seat, the convoys carry a decide-by (Tue 09:40, Fri 15:40 in the one-raid run) and are on the Briefing as Needs you cards of their own, sorted by decide-by: at Mon 07:20 convoy 0's card comes before the raid card, whose decide-by is Wed 02:38, and convoy 1's after it (`BriefingTests`). The raid card does not fold them in: it holds the "unknown ships" situations of one contact and their help, and a convoy in danger is neither.

Nothing else is open.


## 19. Approved command dashboard (6 December 2026, D64)

Use the concepts in Mockups/CommandDashboard/ (removed on 10 December 2026; in git at `78e941f`) as visual direction. The owner selected the brighter steel-blue military treatment: dark space, layered navy-gunmetal panels, small corners, fine edge lighting, raised selected records and one clear primary action. Ocean/cloud, rust-rock and pale-ice material families make body icons read as spherical planets. Artwork does not change scenario physics or create resources.

The canvas is #0B1119; panels shade from #1B2C3D to #111B26; selected surfaces are #243B50; accent #79B7E2; own ships #94C3E4; text #E4EBF3; support #ACBCCB. Amber #D8AE65 is reserved for actual deadlines/cautions, neutral steel for standing orders, and muted oxide/coral for hostile/danger states. Pink, violet and green decorative accents are superseded.

Commands and ships are visible by default. Signals are hollow projected envelopes and thin broken blue-grey paths, alpha about 0.30; their labels remain opaque. Each sent order shows its sender, intended recipient, calculated travel point, arrival and separate expected/actual confirmation. Store the transmission origin when sent. A predicted arrival is not proof of receipt. Ships show their own courses and direction, calculated with the last heard flight plan; reported and estimated positions remain distinct. All active items remain in a paged transit list when routes overlap, are offscreen or too short to resolve. A selected short signal has a local-link detail view, not a fictitious longer route.

A desktop gives more width to the decision than to the compact list, with the contextual map beside it. Touch layouts keep their 9 mm targets and 3.5 mm body-text em, two panes where they fit and the dedicated map. Help must not obscure the choices: the first-encounter explanation opens only on request, and the glossary remains reachable. Selection never sends an order. The existing primary labels, fallback wording, light-age information and two-clock semantics remain unchanged.

Map expands the desktop chart as well as the tablet chart; the 4 key toggles it. System frames the entire outer orbit. Section 20 supersedes the earlier magnified region cards: the main scene shows readable local worlds, and collapsed distant regions use world symbols with counts and leaders. Selecting a planet focuses that region. The main chart keeps real coordinates and its scale.

## 20. Complete the native redesign (6 December 2026, D65)

The first implementation did not complete visual acceptance. The owner requested all open items after inspecting a native screenshot. Prominent spherical worlds belong in the map itself. Local framing fits the selected region's actual bodies; distant subjects remain reachable through explicit edge indicators, overview and Fit activity. Main-scene planet materials, subdued stars, solar light and restrained atmospheric edges follow the approved concepts. True positions, straight flight/signal paths and the fixed 35-degree orthographic camera remain. Enhanced body sizes and displaced tactical markers are explicitly indicated; leaders return marker positions to their true anchors.

In the subsequent native review the owner found planets too large and overlapping text. Reduce enhanced planet radii to 75% of the first implementation, giving the routes and labels more space. Label placement reserves the entire atmospheric glow plus 1 mm of clearance, including offscreen endpoint labels, signal-count badges and local-link details. Displaced signal counts have a leader to their envelopes and remain separately pickable. The same visible extent is used when proposing a body's own label and checking other labels against it. These are display sizes; physical touch targets retain their minimum size.

Routes and transit rows select the same stable record. The selected route is highlighted, an inspector keeps its report age, destination, arrival, remaining travel and confirmation state readable, overlapping signals expose every underlying record, and offscreen endpoints have labelled direction indicators. Selection and category navigation send no commands. Reduced decoration never stops data-derived progress.

The dashboard uses consistent navy surfaces, short contact shadows, fine edge lighting, small corners, a visible identity and navigational icons. The Regions list summarizes status and communication delay; complete places, forces, stores and report ages stay in the detail pane. Standing orders present a category index and one category at a time. Draft changes survive category switches and use the existing explicit Send changes/Undo actions, one transmitted order per changed setting.

Native text must not disappear, split short status words or move out of its assigned row. Single-line controls use non-wrapping text and safe width quantization. Validate native DirectWrite and Direct3D output, separately from software previews, across desktop/tablet sizes and Windows text scales. The owner has offered an ARM64 device for the final GPU, touch and pen check; that validation is recorded separately from CI and WARP captures.

The owner deferred the ARM64 device check and requested x64 first. The x64 acceptance run includes the actual Windows executable, swap chain, window message loop and keyboard navigation on an explicitly selected WARP adapter, as well as native rendering captures. WARP remains a software-adapter result.
