# ADR-022 — The interface kit's overlay layer

Status: accepted, 5 December 2026. Task: MvpPlan S4.12. Design: `Archive/Interface.md` 12.3 and 12.4, D58.

## Context

The kit of S2.4 (`NeuronClient::Ui`) is immediate mode: a screen draws in order, later things cover earlier ones, and a touch is matched against the targets of the frame before. The redesign asks for things that sit above whatever the screen draws: the popover of 12.3 (the "?" explainers, a time chip's two clocks, the map legend, the caption's details) and the coach marks of 12.4 (the drill). A popover is usually asked for by a widget halfway down a screen, so it is drawn in the middle of the frame and must still come out on top, and what it covers must not take a touch. Coach marks have the opposite need: everything dimmed takes no touch except a hole round the one thing being explained.

`Archive/Interface.md` 12 sets the constraints: no new shader or pipeline; one popover open at a time; a tap outside or Esc closes it; the kit stays game-blind (R9).

## Decision

**A second draw list, appended at the end of the frame.** `Ui` owns an overlay `DrawList`. A popover or a coach mark switches the kit's drawing to it for as long as it draws, so whatever its content draws through the kit (`Ui::Draw()` included) lands there. `Ui::End` appends it to the frame's list (`DrawList::Append`), so it is drawn after everything else. The renderer is not changed: it still sees one list of batches. The cost is a copy of the overlay's shapes and text once a frame, which is nothing when no overlay is open and a few dozen items when one is.

**Targets carry a layer.** `HitTarget` gains a `HitLayer`: `Page`, `OverlayCover` and `OverlayContent`, in that order. `HitTest` keeps its rule (nearest visual, the last drawn on a tie) but applies it only among the targets of the highest layer that has one containing the point. So a target under an overlay takes no touch however near it is, and a button inside a popover keeps its full 9 mm target even where that reaches past the panel's edge.

**Covers.** An overlay registers *covers*: targets on `OverlayCover` whose touch area is exactly their visual, not grown to 9 mm, and that do nothing when touched. A popover covers the whole screen with one cover (the tap that closes it) and its panel with another. A coach mark covers the four rectangles of its veil and its card, and leaves the hole uncovered, so the page's targets in the hole are the only ones a touch reaches. A press, tap or long press that lands on a cover is consumed. A swipe or a wheel turn over a cover does not reach a paged list under it.

**One popover, by id.** The open popover is one `WidgetId`. `OpenPopover(id)` opens it and closes any other; `Popover(id, anchor, contentSize, content)` draws it while it is open. It closes on a tap outside it (consumed: the tap does nothing else), on Escape (consumed: `EscapePressed` stays false, so a screen does not also go back), on `ClosePopover`, or when a frame ends without drawing it, so a popover never outlives its screen. It opens in the frame `OpenPopover` is called, whether that is before or after the call that draws it. The panel goes below its anchor, else above, else right, else left, the first with room inside the screen less the spacing, and is moved along that side to stay on screen. Its size is given by the caller, measured with `Ui::Measure`: the kit cannot measure a callback before it draws.

**The keys under an overlay.** Tab and the arrows move the focus only through targets a finger could reach: those a tap at the middle of their visual would hit. Enter on a focused target that is covered does nothing. With no overlay up, the focus moves as before.

**Coach marks.** `CoachMark(id, target, title, text, step, primary)` draws the veil at 70 % of the background colour, a rounded stroke on the hole in the motion colour, and a card beside the hole placed like a popover, with a Primary button when `primary` is not empty. It holds no state: the screen shows it in each frame it wants it. The rectangle it points at must be known when it is drawn; `Ui::Remember(id, rect)` and `Ui::Remembered(id)` carry a rectangle from one frame to the next for the thing that is drawn later in the frame than the coach mark, or on a screen the drill does not draw.

**One Primary.** The kit counts the Primary buttons drawn on the page in a frame (`PrimaryCount`, read the next frame) and a debug build writes a line to the debugger when there is more than one. A coach mark's own Primary is on the overlay and is not counted: the drill's "Next" sits over a screen that has its own.

**Shapes from what the draw list has.** The kit's shapes (the diamond, shield, arrow and triangle of the four meaning colours, the clock of a time chip, a popover's pointer) are convex polygons filled as one segment per pixel row. A 3.5 mm shape at 10 px/mm is 30 segments.

**Labels.** `PlaceLabels` and `MapLabel` move to `NeuronClient` (`MapLabel.h`), because the delay bar and the map both need them and they know nothing of the game. There is one function, the rule of 12.6: right, left, above, below, in that order; free of every label placed and of every mark given, and inside a bounding rectangle when one is given; and it returns, by index, the labels that had no room, beside the rectangles of those that did. It replaces both the old `PlaceLabels`, which checked labels against labels only, and `PlaceLabelsClear` of ADR-021, which added the marks and the map's edge but tried only right and left. The map and the workbench's framing screen pass every drawn mark, Arden's included, and the map's rectangle. On the map a label with no room is a choice, and its mark keeps its target (UIDesignSystem.md 7); on the delay bar it is a defect its test fails on (5.5). `MapLabel` gains `halfHeightPixels`, so that a label above or below clears its own marks.

## What this forecloses

- **One overlay at a time, and no overlay over an overlay.** A popover cannot open a second popover above itself, and a popover drawn while a coach mark is up shares its layer. Nested overlays need a stack of layers and a stack of open ids; nothing in `Archive/Interface.md` asks for one.
- **Nothing on the page can be drawn above an overlay.** That is the point, and it includes the keyboard focus ring of a covered target.
- **A popover's size is known before it is drawn.** Content that wants to size itself to its text must measure it first.
- **No touch goes through a veil or a panel.** A screen cannot let a coach mark's veil pass a tap to the page; the hole is the only way through.
- **Covers are exact rectangles.** A popover's pointer and its shadow are not covered, so a tap on the pointer's few pixels closes the popover like any tap outside it.
