# ADR-024 — The Briefing screen, the delay bar's layout and the hints file

Status: accepted, 5 December 2026. Task: MvpPlan S4.14. Design: `Archive/Interface.md` 3, 5 and 10, D58.

## Context

S4.14 replaces `DeskScreen` with the Briefing of `Archive/Interface.md` 5, on the model of S4.13 (`CommonLogic::ReadBriefing`, `DelayBarModel`, `CompareAnswers`), and puts the top bar, the "⋯" menu, the tabs, the explainers, the first-encounter hints and the glossary round it. Most of that is the interface the design specifies word for word. Four things it leaves to the code: how a card taller than the screen is read when the draw list cannot clip; how the delay bar is laid out where its labels do not fit beside their marks; where the hints are remembered; and what the delay bar's code is called.

## Decision

**Pages of whole blocks, not a scrolled view.** The draw list has no clipping (ADR-007, ADR-022), so nothing can be drawn half inside a rectangle. A card, the list, and "Compare outcomes" are each built as a list of blocks: a block is a height and a way to draw itself at that height. The list, the opened card and the comparison each show their blocks from the first shown down, a whole block at a time. A swipe, the wheel, or "More ▾" and "▴ Back up" turn to the next or the previous block. A target is never drawn outside what can be seen, and nothing is drawn under the top bar, the tab bar or the pinned footer. The card's height laid out whole is kept (`BriefingScreen::CardHeightPixels`), which is what S4.14's test of "about one and a half phone screens" reads.

**The delay bar's labels, by rows.** `GameApp::LayOutDelayBar` is a pure function of the model, a rectangle and how wide a line of text is. It places marks and lines of light first, then each label in 5.5's order. A label takes the first free place among its named rows (above the there-lane, below it, the caption row, above the here-lane, the tick row) on either side of its mark, free of every label placed, every mark and every line of light, and inside the bar. Where no row has room right beside the mark, the label slides along its rows to the nearest free place. Tick times come last and are dropped where there is no room.

- **A full bar too narrow for its labels takes the phone's keyed form**, with its labels in a key under it, rather than drop one. On the two runs the tests lay out at 0.55 em a character (the owner's moment and the drill's step 4), every label fits beside its mark from 122.5 mm of bar and not below it, so a two-pane card narrower than that is keyed. A label with no room is never dropped.

**The hints file.** The hints seen are a text file, `Hints.txt`, in the run folder beside `Visits.csv` and the logs: one hint's name a line, CRLF, written whole to a new file and renamed over the old. It is read when the client starts and written when a hint is seen or "Show hints again" is chosen. It is not in `Run.sav` (the owner's decision of 5 December 2026), so a run restored from a save keeps the player's hints, and the file can be deleted by hand to see them again.

**Names.** The delay bar's code is `DelayBarLayout` and `DelayBarView`, not `GameApp::DelayBar` in `DelayBar.h`. `CommonLogic` already has a `DelayBar.h` on GameApp's include path, and a quoted include from GameApp would find GameApp's own file first and hide the model's.

## What this forecloses

- **No smooth scrolling.** A block larger than the visible area is drawn from its top and runs past the bottom of its area. Every block the Briefing makes is a sentence, a list of three answers or the bar, each smaller than a phone's card area at the 9 mm targets and 3.5 mm em of ADR-008.
- **The delay bar's form depends on width, not only on the size class.** A bar is keyed on a phone and also wherever it is too narrow for its labels beside their marks, so a narrow two-pane card shows the phone's key.
- **Hints are per run folder.** Two runs in two folders keep their hints apart; a player who starts a new run sees the hints again.

## Amendment, 5 December 2026: the S4.14 follow-ups

The six follow-ups S4.14 left in `Archive/Interface.md` (5.1, 5.2, 5.4, 7, 10.2) are built. Five engineering choices came with them:

- **The seat's ship is in its brief.** `SeatBrief::aboard` names the force the seat rides with, from the seat's place at the start of the run (`Place::aboard`), as the rest of the brief is. A run in which the seat changes ships would need the brief to change, and nothing in the MVP does that.
- **"Since {last visit}" is the start of the last visit to end**, as `VisitTracker::LastStart` keeps it; the client passes it in `SeatFeed::lastVisit` and forgets it when a new run begins. (Amended by D426, ADR-096: it is the end of that visit, as `VisitTracker::LastAbsence` keeps it, in `SeatFeed::absence`.) Before any visit has ended, the sentence keeps S4.14's "Lately:".
- **A raid's answer for one place is on a decision only.** "Different answer for one place…" is on a raid card that needs you. A raid that is yours to change is answered by a standing-order change, which is the region's, and has no per-place form. A place given its own answer keeps it while the card is open, whatever is chosen above.
- **A popover can be told what not to cover.** `Ui::Popover` takes the rectangles to keep clear of, and `Ui::PrimaryRects` gives the Primary buttons drawn so far in the frame. The seat screens pass them for a hint, which is drawn last, with the hint's own anchor (see the second amendment). Other popovers (the glossary, the delay bar's marks, the time chip) pass nothing and are placed as before: they are opened by a tap, where a hint opens by itself.
- **"Heard here" is worked out in CommonLogic and asked for by the client.** `TimelineItem::heardHere` is set by `CommonLogic::HearHere` from the desk's inputs, for standing orders acting and a contact's arrival, by `SeatLink::Heard` as the ledger uses it. `ReadTimeline` does not set it, so its callers that have no seat are unchanged; `GameApp::ReadSeatTimeline` reads the timeline and hears it.

## Amendment, 5 December 2026: redesign review 1

The review of the assembled screens (Design/Playtests/RedesignReview1.md, removed on 10 December 2026; in git at `4befe1a`) found the paging of a card leaving its answers out of reach on a phone, and four smaller faults this ADR's choices caused. These replace the choices above where they differ.

- **A turn is a page, not a block.** A page is the whole blocks that fit in the paged area, which already ends above the pinned footer, less the pager's row. "More ▾", a swipe up and the wheel bring the first block that did not fit to the top; "▴ Back up" and the reverse bring back as many blocks as fit before the first shown. A block taller than a page is still drawn from its top. On the bench of the owner's moment, every answer is whole on screen within two turns on a phone, one on a tablet and none on a desktop, and `SeatScreensTests` counts them.
- **Each answer is its own block.** The answers were one block, the option group, and on a phone it was taller than the page and was drawn through the pager and under the footer. Each answer is now one `Ui::Option`, with the same widget ids the group gave them. A tap that chooses an answer redraws the others on the next frame, as the kit's `WantsAnotherFrame` asks for.
- **A group's heading travels with its first card**, and a card's question with its first answer: each pair is measured as one block, so a page never ends on either. The folded aims are drawn with `Ui::LabelLine`, one line as 5.6 says, and "Done for now" is as wide as its words; Tools/ScreenPreview's phone showed the first card pushed off the first page without both.
- **One line for the top bar.** `Ui::LabelLine` draws a line that does not fit cut, ending in "…". The top bar uses it at every size, and a phone leaves the arrival to the popover.
- **A hint never covers its anchor.** The anchor joins the Primary buttons among the rectangles a hint keeps clear of. When no side of the anchor is clear, `PlaceBeside` slides along the screen to the nearest clear place, then puts the hint at the foot of the screen.
- **The delay bar's labels slide to the nearest place.** A label with no room beside its mark tries every row at each distance along the bar, nearest first, rather than the whole of its first row first, which had slid a far mark's label back over the marks at "Now". Where that greedy order leaves a label with no room, the layout is made again in the first order before the bar is keyed. Labels keep a margin at their sides but not above and below, since the rows are a line apart already. A tick time keeps a whole gap from every label. With 0.55 em a character, the owner's moment lays out beside its marks from 120 mm of bar and the drill's step 4 from 87.5 mm, which `DelayBarLayoutTests` measured at every 2.5 mm from 80 mm to 220 mm.
- **"What you have there" is said from the forces.** It names each force last reported docked at the threatened place, with its strength and the report's time, then the reserve at the governor when that is elsewhere. A guard that is also the reserve is said once. `CompareAnswers` still counts the two figures apart, so a relief answer at a place that is its own governor counts the guard twice. That is the model's, and it is left as it is here.
- **"Now:" is under "Meet them outside" alone.** The odds line is the one answer that goes out to fight. It counts the guard out of its walls, 3 where "Raise the alert" counts 4.

## Amended by SA.9

SA.9 retired the Briefing screen and the delay bar (D117), on 8 December 2026: `BriefingScreen`, `DelayBarLayout` and `DelayBarView`. Two of its parts stay:
- `BriefingText`, which the rail and its answer sheet read (ADR-036).
- The hints file (`Hints`, `ReadSeenHints`, `WriteSeenHints`). No screen reads it now, and it is left for SA.7's chamberlain's hints (D118) to keep or replace.
