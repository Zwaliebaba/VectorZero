# ADR-018 — The timeline strip

Status: accepted, 5 December 2026. Task: MvpPlan S5.3. The owner confirmed the readings below on 5 December 2026.

## Context

MvpPlan 3.10 asks for two linear strips, the next 24 hours and the next 14 days, showing arrivals, completions, act-by moments, orders in flight and reports due. The owner's answers of 5 December 2026, recorded under S5.3 in MvpPlan section 9, settle what each kind is and how it is drawn. The strip is drawn by `GameApp`, which may not read the truth (ADR-001). This ADR records how it is built, and the few readings the answers leave to the code.

## Decision

**The model is in `CommonLogic` (`Timeline.h`).** Like the desk and the ledger (ADR-013), it is worked out from the seat's `PlaceView` and the desk, and nothing is stored.

- `TimelineItem` is a moment, or a span when it has a start. It carries `estimated`, `overdue` and `noWordSince`, and for an order its three marks.
- `PlaceOnStrip` places items on a strip as fractions of its length:
  - a moment between now and the end is on it, both ends included;
  - a span is cut to the strip;
  - an overdue report whose moment has passed is pinned at now;
  - nothing else is placed.
- One function reads each kind:
  - `Arrivals`: own forces by the flight plan last heard of, and contacts against the settlement an open situation names;
  - `Completions`: builds, and each operation in motion at its last expected moment;
  - `ActBys`: from the desk's "decide" group;
  - `OrdersInFlight`;
  - `ReportsDue`: from `OperationsInMotion`, overdue by the desk's rule.

  `ReadTimeline` joins them.

**The strip is in `GameApp` (`TimelineStrip`).** It is drawn with the interface kit. From top to bottom:

- **The moments.** A lane of moments, at the top. A known moment is a filled mark, and an estimated one is a hollow outline. Moments closer than a touch target merge into one mark with a count, and a tap on it opens a chooser listing them. An overdue report is pinned at the left edge with a second ring and "Overdue: no word since HH:MM".
- **The orders.** One bar per order in flight, from sent to result known. The stretch from sent to lands is drawn in the accent, so the delay is seen as a length. The order's marks (lands, acknowledged, done) are filled or hollow by the same rule as the moments.
- **The divisions**, along the bottom, on the run's clock.

**Readings the answers left to the code, decided by the owner on 5 December 2026:**

1. **The day strip's divisions.** The owner settled the fortnight's: days, with 6-hour ticks. The day strip is divided into hours, with every sixth labelled ("12:00").
2. **Merging.** Moments are merged on both strips, by the S5.1 rule. Spans are never merged: each order keeps its own bar, and a bar is a full-height target.
3. **Too many bars.** Bars that do not fit in the area given are not drawn. A strip given more orders than it has room for hides the rest. The screen that places the strip gives it the height it needs.
4. **Which contacts.** A contact is shown against a settlement only for a situation that names both: an unknown contact inbound. An assault or a threat names a settlement but no contact, so it adds no arrival. Its clock is on the ledger.
5. **What is estimated.** These are hollow:
   - an own force's arrival, because it comes from a plan last heard of;
   - a contact's earliest arrival, which is a bound;
   - an operation's expected end;
   - an order's moments, and a build's completion, when the order's moments are marked estimated (ADR-009).

   An acknowledgement that has been heard is a known mark at when it was heard.
6. **The chooser is the strip's own.** It is a paged list of the merged items. The map's chooser, which landed with S5.1, is written inside `MapScreen::Show`; `MarksUnder` only finds the marks under a touch. Sharing one chooser panel means moving the map's panel into a widget both call. That is left as a follow-up.
7. **Convoys.** The seat's view holds nothing about convoys, so a convoy's arrival cannot be shown yet. It is an open item under S5.3, to follow once the seat's view hears convoy reports.

**Placement: withdrawn on 5 December 2026.** The owner first placed both strips along the bottom of every seat screen and beside the map, with a phone showing them at the top of the expected list. That placement was built and then withdrawn the same day, when the owner judged the seat screens too complex and started a redesign. In the redesign the strips move into a merged "What's coming" screen, the expected list with the two strips. Where they go and how large they are come from the redesign (`Design/Archive/Interface.md`, to be written), not from this ADR. `TimelineStrip` draws inside the rectangle it is given and knows nothing of the screen around it.

## What it forecloses

- A timeline that reads the truth, or that stores anything between frames other than which chooser is open.
- Colour as the only difference between known and estimated: the shape carries it (D49).

## Amended by SA.9

SA.9 retired the timeline strip and the "what's coming" screen it sat on (D117), on 8 December 2026. CommonLogic's timeline, and `SeatReading`'s reading of it, stay: they are not drawn by the first week's screens, whose rail gives what is in flight and coming up (ADR-030, ADR-036).
