# Redesign review 1 — the assembled screens against Interface.md and the mockups

Reviewed on 5 December 2026, at `main` f1c31c4, before the owner's device run (MvpPlan S4.19). The review looked at the Briefing, Regions, What's coming and the map, and at the drill's run. It left out the drill's coach marks, which are still being wired. No code was changed.

## How this was looked at, and what it cannot show

There is no GPU here, so the screens were not seen on a device. They were seen as software previews of the draw list, the same approach as `Design/Mockups/Previews/README.md`:

1. Every `.cpp` of NeuronCore, NeuronClient, CommonLogic, GameLogic and GameApp was compiled on Linux, with stub `windows.h`, `d3d12.h`, `dxgi1_6.h` and `wrl/client.h`.
2. A driver ran the real `SeatScreens` over a real `HostedRun` at a chosen moment and size class, replayed a few taps, and dumped the frame's draw list to JSON.
3. Pillow rasterised the JSON.

The driver measures text with Inter's advance widths, and the pictures draw it in Inter, so the wrapping is close to the real thing but not identical. Segoe UI is slightly narrower than Inter. Line height is approximated at 1.33 em. Spheres and segments are drawn flat. **None of these pictures is a GPU capture**, and every one says so in a strip at its foot. A finding that rests on a few pixels of overlap is marked as such. The findings rest on the code first and the picture second.

The three size classes used these sizes and densities (`Tools/ScreenPreview`):

| Class | Pixels | Density |
|---|---|---|
| Phone | 780 × 1688 | 70 px/mm |
| Tablet | 2560 × 1706 | 274 mm wide, 9.3 px/mm |
| Desktop | 3200 × 2000 | 192 dpi |

The scenarios used:

- **moment**: the fortnight of `HOSTED_RUN_SEED` at Mon 07:03. The raid on Vesper needs you, with the seat on the court ship.
- **quiet**: the one-raid run at Thu 07:00, with a Pale standing-order change in flight. Nothing needs you.
- **drill**: the one-raid run at Mon 07:20. Three things need you: two convoys and a contact.

The driver and the renderer are in [`Tools/ScreenPreview/`](../../Tools/ScreenPreview/README.md), and re-run at any commit.

The previews are in [`RedesignReview1/`](RedesignReview1/):

| File | What it shows |
|---|---|
| `s-phone.png` | Phone Briefing, Regions, What's coming and the map |
| `p-card-strip.png`, `p-card-strip2.png` | The phone's opened Vesper card, page by page, through More ▾ |
| `p-region.png` | A phone region opened |
| `p-coming.png` | Phone What's coming |
| `t-brief.png`, `s-tab1.png` | Tablet Briefing and map |
| `d-brief.png`, `s-desk.png` | Desktop Briefing, then Regions and What's coming |
| `s-q.png` | Quiet, on the tablet and the desktop |
| `d-drill.png` | The drill's run, on the desktop |

## The list, ranked

Rank is by how much the difference costs a first-time player on the device run: first whether they can play at all, then whether they are misled, then whether they are slowed. Each entry gives what it is, where it is, whether a first-time player is affected, and a suggested fix.

### 1. Phone: the top bar's clock line wraps to five lines and runs over the headline

- **What.** On the phone in the moment scenario, the top bar's line reads "Mon 07:03 · on the way to Vesper Works, arriving Tue 07:00". That wording is the accepted as-built form (Interface.md 3.2, S4.14, ADR-024). At phone width beside "Done for now" and "⋯", though, it wraps to about five lines. The bar reserves no height for them, so they are drawn over the Briefing headline and the first card. Interface.md 3.2 begins "One line, the same on every tab". (`s-phone.png`, first panel.)
- **Where.**
  - `GameApp/SeatScreens.cpp:268–277` builds the line and labels it into `whereRect`, with no wrapping limit and no ellipsis.
  - `GameApp/BriefingText.cpp:225` supplies the long wording.
- **First-time player?** Yes. It is the first thing on the first screen, and the headline under it, "1 thing needs you…", is what the Briefing exists to say.
- **Fix.**
  - On one column, drop ", arriving Tue 07:00" from the line. The 3.2 popover already carries the arrival.
  - Draw the line clipped to one line with an ellipsis at every size.
  - The kit could give `Label` a one-line, ellipsised mode, so that no top-bar text can ever wrap.

### 2. Phone and tablet: the opened card's answers are out of reach, and on the phone they run under the footer

- **What.** In the moment scenario, open Vesper on the phone (`p-card-strip.png`, `p-card-strip2.png`).
  - The question and its three answers appear only after about six More ▾ taps.
  - When they do appear, the answer group is taller than the page. It is drawn through the "▴ Back up / More ▾" bar and under the pinned "Keep standing orders" footer, so "Meet them outside" cannot be seen or tapped.
  - On the tablet, the answers are not on the card's first page either (`t-brief.png`).
  
  Interface.md 5.4 keeps the phone card to "about one and a half screens at most" by folding "What you have there" under a link. Paging a whole block at a time is the accepted as-built form (5.12, ADR-024). Drawing a block past the page bar and the footer is not.
- **Where.**
  - `GameApp/BriefingScreen.cpp:262–318`, the pager. It steps one block per More ▾. A block taller than the page is still drawn whole when it is first, and nothing clips it to `bottom`.
  - `GameApp/BriefingScreen.cpp:660` takes the footer out of `area`, but the pager's page rectangle does not shrink with it on one column.
  - The card's blocks before the answers (`GameApp/BriefingScreen.cpp:850–900`) are long enough on the phone that six turns pass before the question appears.
- **First-time player?** Yes, and this is the most likely thing to stop the device run. The only decision in the drill cannot be made without paging blind.
- **Fix.**
  - Split the answer group into one block per option, so that no block is taller than a page and the pager never draws past `bottom`.
  - Check that the phone folds "What you have there" under its link as 5.4 says, and count the turns to the answers in a test.
  - Lay the page out in the area above the pinned footer.

### 3. Phone: the Briefing's first page shows no card

- **What.** The phone's first Briefing page in the moment scenario holds the headline, the aims, and the "Needs you ?" group heading. The Vesper card, the one thing that needs you, is deferred to the next page because it does not fit whole in what is left (`s-phone.png`). The phone mockup shows the first card under the heading.
- **Where.** `GameApp/BriefingScreen.cpp:290–300`. A block that does not fit is deferred unless it is the page's first. Together with finding 1, the space left above the More bar is too short for one card.
- **First-time player?** Yes. They see a heading with nothing under it and must find More ▾ to see what needs them.
- **Fix.**
  - Fixing finding 1 gives back most of the room.
  - Keep the group heading with its first card: measure them as one block, or let the heading page with the card.
  - On one column, consider the mockup's short aims line, which is one line rather than a box.

### 4. The "Now:" line sits under the wrong answers, and gives a wrong strength

- **What.** In the opened Vesper card:
  - The chosen "Raise the alert" shows "Now: 4 against 8 to 10 is worse than your limit…".
  - "Scout them" shows the short "Now it would stay in: odds over your limit."

  Interface.md 5.9's table puts the odds "Now" line on "Meet them outside" only, and the no-guard line on "Scout them" only. 5.4's worked example draws it under "Meet them outside". Raise the alert never fights, so "it would stay in" is meaningless for it. The figure is also wrong. 5.4 spells it "3 against 8 to 10". The line says 4. The likely cause is the dug-in strength, which a guard that goes out does not have. That diagnosis is not confirmed.
- **Where.**
  - `GameApp/BriefingText.cpp:158–177` (`NowLine`) fires for any comparison with `wouldFight == false` and odds present. It does not check that the answer is one that would fight.
  - `GameApp/BriefingScreen.cpp:914` calls it for every answer.
  - The 4 comes from `_answer.ownPoints`. Either `CompareAnswers` reports the dug-in figure for StandTo and Shadow, or it reports it for CoverTheApproach as well. Check which against 5.4's 3.
- **First-time player?** Yes. It is the one sentence that teaches the fight limit, and here it is attached to the answer that has nothing to do with it, with a number that disagrees with the rules.
- **Fix.**
  - Gate the odds branch of `NowLine` on `CoverTheApproach`, and on whichever relief answers the limit governs.
  - Gate the no-guard branch on `Shadow`, as it already is.
  - Add tests in `GameAppTests` that pin the "Now" line to the right answer and the 3.

### 5. Convoys are named by an index: "Convoy 0 in danger"

- **What.** The drill's run shows three cards: "Convoy 0 in danger", "What should convoy 0 do?", and "There · convoy 0" (`d-drill.png`). Interface.md 2.1 and 5.4 write "Convoy {name} in danger" and "What should convoy {name} do?". The code fills `{name}` with the convoy's index.
- **Where.**
  - `GameApp/SeatText.cpp:356`: `std::format(L"convoy {}", _subject.subject)`.
  - The same index appears in the composer: `GameApp/OrderComposer.cpp:204`, "With convoy {}".
- **First-time player?** Yes. It reads as debug output, and "convoy 0" and "convoy 1" cannot be told apart or tied to the aims line.
- **Fix.** Give convoys a name: by what they carry and where to, as the aims line's "the Farpoint consignment" does, or a short call sign. Where the name comes from is a design answer that Interface.md does not give, so ask the owner. Then add it to the brief, and use it everywhere `SeatText` speaks of a convoy subject.

### 6. "What you have there" counts the same force twice and does not name it

- **What.** Vesper's card reads "What you have there: a guard of strength 3 at Vesper Works; a reserve of strength 3 at Vesper Works". Both are the Vesper Guard. Interface.md 5.4 (its "Why is this yours to change?" example) has "the Vesper Guard, strength 3, at Vesper Works (as of 07:00)". The drill's run has a related problem: "no guard reported at convoy 0; a reserve of strength 8 at Halla" (`d-drill.png`).
- **Where.** `GameApp/BriefingScreen.cpp:864–870`. It formats `inputs.guardPoints` and `inputs.reservePoints` separately, without checking whether the guard and the reserve are one force, and it names neither.
- **First-time player?** Yes. They will think they have 6 there and choose on that basis.
- **Fix.**
  - Build the sentence from the forces, not from the two numbers.
  - When the guard and the reserve are the same force, say it once, by name, with the report's age.
  - For a convoy, say what escorts it rather than "no guard reported at convoy 0".

### 7. The map does not follow the selection

- **What.** At every size, with Vesper's card open, the map stays on the Home framing ("Mon 07:03 · Home · moving with Home"). Interface.md 8.1 frames the selected card's region and picks contact 8. The quiet scenario has the same problem: the seat is at Vesper Works, but the map follows Home (`s-q.png`, `s-desk.png`, `d-drill.png`).
- **Where.** `GameApp/MapScreen.cpp:533, 589, 733` frame only from `m_pendingFraming`, and nothing in `GameApp/SeatScreens.cpp` sets it from the Briefing's selection. The caption at `GameApp/MapScreen.cpp:1068–1070` faithfully reports the wrong framing.
- **First-time player?** Yes, on tablet and desktop, where the map sits beside the card. Contact 8 and Vesper are what the card is about, and they are off screen. It matters less on the phone, where the map is a tab of its own.
- **Fix.**
  - When the Briefing's selection changes, hand the map a framing for that card's place and contact, as 8.1 lays out.
  - Without a selection, frame the seat's region rather than Home.

### 8. First-encounter hints cover what they explain

- **What.** Each hint appears over the content it explains:
  - The old-news hint covers the "why" paragraph.
  - The fight-limit hint covers the answers on the phone.
  - The standing-orders hint covers the "Handled for you" cards it is about (`s-q.png`).
  - The you-can-go hint covers the quiet headline on the phone.
  - The legend hint covers the map's middle (`s-desk.png`).
  - The drill's "Two clocks" hint covers "Compare outcomes" and the toggle (`d-drill.png`).

  Interface.md 12.3 puts a popover next to its anchor "on the side with room". 10.2 adds that a hint never covers a primary button.
- **Where.** `GameApp/SeatScreens.cpp:461–510` (`ShowHint`). It anchors the popover below the anchor's rectangle and does not try the other sides or avoid the rectangle.
- **First-time player?** Yes, though mildly. Hints are first-time-only by definition, and "Got it" clears each one. They cost a tap each and hide the very thing they name.
- **Fix.**
  - Let `Popover` choose the side with room: below, above, then beside.
  - Never overlap the anchor.
  - On the phone, place the hint in the pinned-footer band instead.

### 9. Regions has two "New operation" buttons, and on the phone the extra one overlaps the clock

- **What.** The Regions tab shows a secondary "New operation" at its top, and S4.15's primary one in the pinned footer (`s-desk.png`). On the phone, the top one sits against the top bar's wrapped clock line.
- **Where.** `GameApp/SeatScreens.cpp:407–418`. It is the interim button, and its comment says it lasts "until its own redesign (S4.15) places it". S4.15 placed it at `GameApp/RegionsScreen.cpp:429`, but the interim button was never removed. This is my own S4.15 change, missed.
- **First-time player?** A little. Two buttons with the same name invite the question of how they differ.
- **Fix.**
  - Delete the interim button.
  - Route `RegionsResult::newOperation`, which RegionsScreen already raises, to `m_composer.Open`.

### 10. Regions, phone: a region's status tag overlaps the "Places" heading

- **What.** In an opened region on one column, "Raiders heading for it" is drawn into the "Places" heading line below it (`p-region.png`).
- **Where.** `GameApp/RegionsScreen.cpp:457` measures the blocks at `area.Width()`, but `:581` draws them through `ShowPaged(_ui, area.Inflated(-spacing), …)`. Text measured wide is drawn narrow, wraps one more line, and runs into the next block. This is my own S4.15 code.
- **First-time player?** A little. It is legible, but it looks broken.
- **Fix.** Measure at `area.Inflated(-spacing).Width()`. Apply the same check to `ShowStandingOrders`.

### 11. What's coming, phone: the strip toggle overlaps the top bar, and the bubbles merge

- **What.**
  - On the phone, the "24 h | 14 days" toggle (Interface.md 7) is drawn into the top bar's band.
  - In the day strip, close events merge into a count bubble ("3", "2", `p-coming.png`). On the phone, the count bubbles sit over each other's numbers. Section 7 asks for each mark as a 9 mm target, and it does not describe merging.
- **Where.**
  - `GameApp/ComingScreen.cpp:290` places the choice at `top` of `_area` without the bar inset the other tabs get.
  - The bubble merge is in the strip layout that `ComingScreen.cpp:303–304` calls.
- **First-time player?** Little. What's coming is not on the drill's path.
- **Fix.**
  - Inset the choice like the other tabs' first row.
  - Merge bubbles by measured width at the current class, not by a fixed time gap.

### 12. Delay bar: "Now" touches the next tick, and the drill's labels crowd at the left

- **What.**
  - In the moment scenario, "Now 07:03" touches the "08:00" tick label. Interface.md 5.5 says that no label collides (the owner's decision), that a tick time with no room is dropped, and it names "Now 07:03 over the 09:00 tick" as a case the rule fixes.
  - In the drill's run, "arrives 07:37" and "result 07:56" stack at the left end with their light lines nearly vertical (`d-drill.png`). This is legible, but it is the busiest corner of the card.
- **Where.** `GameApp/DelayBarLayout.cpp:374–400`. The tick pass checks each tick against the tick row's placed labels. The "Now" label, though, sits in the Ticks row (`:77`) and is not among the rectangles a tick must clear, or is measured narrower than drawn. The overlap is a few pixels in Inter, so confirm it on the device.
- **First-time player?** Little.
- **Fix.**
  - Add the Now label's rectangle, with a gap, to what a tick must clear.
  - Drop the tick that fails, as the comment at `:374` already promises.

### 13. Minor items

- **Headline subline colour.** The headline's subline ("Standing orders act if you don't.") is drawn muted. The decision mockups draw it in the needs colour when something needs you; compare `Mockups/Redesign/briefing-decision-phone.png`. It does not matter to a first-time player.
- **Group heading "?".** The "?" of the group headings ("Yours to change ?") sits a long way from the word on wide panes. The mockup puts it next to the heading. It does not matter.
- **Map controls.** The map's controls read +, −, ■ and 2D (`GameApp/MapScreen.cpp:635, 638`). Interface.md 8.5 has +, −, a framing button with its name in the caption, and ⌖ shown only while something is chosen. ■ says nothing to a newcomer. 2D is the Flat toggle of 8.7, which needs its word, "Flat". This matters a little on the tablet and desktop, where the map is always visible.
- **Phone Regions.** Phone Regions shows one card per page, because the ladder pages whole cards and each card is tall. The mockup shows two and a half. This slows a newcomer a little. Shorten the phone card to status, places and forces on one line each.
- **Desktop Regions.** The desktop Regions pane is empty until a region is chosen, and says only "Choose a region." (`GameApp/RegionsScreen.cpp:324`). Interface.md 6.3 does not say what shows with nothing chosen. Compare `Mockups/Redesign/regions-desktop.png`, and if it shows a region open, open the nearest by default. This does not matter on the drill's path.

## Settled since

The two screens the first pass could not reach were taken again with `Tools/ScreenPreview`. Both had failed for the same reason: a first-encounter hint takes the next tap anywhere on the screen, as it does in the game. The first pass's driver tapped through the hint without closing it, so the tap was spent on the hint.

- **Tablet map tab.** "Map" opens the map, with "Back" beside the tabs. The tap gives the same frame as the 4 key, which `SeatScreensTests` also checks. It is not a defect.
- **Desktop Standing orders.** The page opens from the region beside the ladder, and it matches Interface.md 6.2: the fight limit and the five situations two abreast, the defaults marked, and the footer's "Choose an option to change it."
- **The Briefing's findings, after.** Findings 1–6, 8 and 12, as `claude/stage4-briefing2` settled them (PR #28, PR #33), and the phone's "Done" label, are pictured in [`RedesignReview1/after-briefing/`](RedesignReview1/after-briefing/): the phone Briefing with its first card on the first page, the phone's opened card at no turn, one turn and two turns, and the tablet's and desktop's card. A convoy is named by the bodies at its two ends (the owner's decision of 5 December 2026), and the phone's top bar reads "Done", which leaves where the seat is in view.
- **What the previews cannot show.** Nothing here says how the screens read on the ARM64 device's panel, at its real text rendering, or under touch. Those are the device run's to say.

## Follow-up (5 December 2026)

The conductor split the list:

- Findings 1–4, 6, 8 and 12 went to the Briefing session.
- Finding 7 went to the map session.
- Finding 5 went to the Briefing session, with the owner's decision that a convoy is named by its route, for example "the Farpoint–Home convoy", with its departure when two convoys share a route.
- Findings 9, 10, 11 and 13 were fixed on `claude/stage4-review`, with the tool.

Pictures of the fixes are in [`RedesignReview1/`](RedesignReview1/), named `after-*.png`.

| Finding | Outcome |
|---|---|
| 9. Two "New operation" buttons | **Fixed.** The interim button in `SeatScreens` is gone. The Regions tab's own pinned "New operation" opens the composer through `RegionsResult::newOperation`, as it already could. |
| 10. Status tag over "Places" | **Fixed.** `ShowRegion` measures its blocks at the width they are drawn at (`after-p-region.png`). |
| 11. What's coming on the phone | **Partly withdrawn, and fixed where real.** The "24 h \| 14 days" toggle sits at the content's top like every other tab's first row. It looked as if it overlapped the top bar only because finding 1's wrapped clock line runs down over it, so it goes with finding 1. The count bubbles did not overlap when taken again. The real defect was the 14-day strip's day names running into one another on the phone ("TuWeThuFri…"). They are now thinned evenly, to every third day on the phone; the desktop keeps all 14 (`after-p-coming14.png`). |
| 13. Headline subline colour | **Withdrawn.** Interface.md 5.2 asks for the line below the headline to be muted. |
| 13. Group heading "?" | **Fixed.** The "?" sits just after its heading, and its 9 mm target reaches back over the heading's end. |
| 13. Map controls | **Withdrawn.** "2D" and "3D" are Interface.md 8.7's words for that button. The framing button's glyph (■) is the kit's, where `map-desktop.png` draws ⤢. That difference is left to the map session, which owns `MapScreen`. |
| 13. Phone Regions, one card per page | **Not fixed; for the owner.** At 70 mm wide, the second card does not fit whole in what the first leaves of the page, so the ladder pages a card at a time. Fixing finding 1 does not give that room back, because the clock line is drawn over the content rather than pushing it down. The mockup fits two and a half cards because its type is smaller relative to the screen. Smaller type on the phone is a decision for Interface.md 4, not a fix. |
| 13. Desktop Regions empty | **Fixed.** From two panes up, the nearest region stands open beside the ladder when nothing is chosen, as `regions-desktop.png` draws it (`after-d-regions.png`). |
| New: phone Standing orders | **Fixed.** Found while settling the desktop page. On the phone, the page read "Page 1 of 7" and its first page held the heading alone, because each section was one block and none fitted under the heading. On one column, a section now turns the page an option at a time, with the ids `OptionGroup` gives them, so each page is filled as far as whole options allow (`after-p-standing.png`). It is still 7 pages on a 70 mm phone: the page is short between the top bar, the pinned footer with its two rows and the page bar. Whether the phone should scroll here rather than page is the same question as ADR-024's for the Briefing. |
| Phone list density: Regions one card per page; Standing orders 7 pages | **Deferred to the owner's device run** (the owner's decision, 5 December 2026). Both stay as they are until the device run shows how the lists read at the phone's real type size. |
