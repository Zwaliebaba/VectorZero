# ADR-099 — The buoy and the drone

Status: accepted for review, 22 December 2026. Built by D432. Amends ADR-006 ("Extended by D432"), ADR-031 (two more items are listed), ADR-032 (two more ships survey), ADR-090 and ADR-091 (a raid source may be surveyed again, and its count may be current).

## Context

The Lab hid Picket buoy and Survey drone, because no rule used them (D266). A survey ship surveys a body once, so the guard it found at the raiders' base grew older with every raid that left or came home, and the strike sheet could only say so.

## Decision

**Two ship kinds, one errand.** `ShipKind::PicketBuoy` and `ShipKind::SurveyDrone` are built, berthed and flown as every ship is, and sent with `ShipErrand::Survey`. `CommonLogic::Surveys` says which kinds carry the errand and `SurveysAgain` which of them may go back to a place raiders fly from. The core and the send sheet ask the same two rules. No order gains a field.

**The drone** is gone once it has counted. **The buoy** passes to `ShipState::Watching`. It holds no berth, and it cannot be sent, struck or recalled. `EventKind::BuoyLooks` fires every 60 minutes until its last hour. Each look makes the survey's report again and tells it only where the guard or the settler differs from the last one this buoy told. The event carries the hour the watch ends, and loading refuses one that disagrees with its ship.

**A report says what made it.** `SurveyReport::by` is a ship, a drone or a buoy. The news of a survey ship lost at the base (ADR-090) is told only of a ship. A report made there by a drone or a buoy replaces the count in the seat's view, as any later report does.

**What the seat may call current.** `WatchedUntil` answers for a body when the newest survey there was made by a buoy and a base's ship list shows one watching it. Only then does the card leave out the count's age and the strike sheet its warning.

**The Shipyard's list.** With six ships it no longer fits a phone's sheet, where the guard ship was already out of reach. It pages by ship as the Lab's tab pages by branch, and the queue stays above.

**The hull.** Both are drawn with the survey ship's model.

## What was measured

- In the first week with a drone and a buoy, the drone sent at 1 g from Cradle lands after 2 days and the buoy at 0.3 g after 3 days 17 hours.
- A watch is 336 events in 14 days, one an hour. One is waiting at a time.
- A survey ship's report keeps its bytes, and so does a drone's or a buoy's: the flags were in a byte already there.

## Tests

- `GameLogicTests/FirstWeekTests.cpp`: a drone counts the raiders a second time and is spent; a buoy lands, holds no berth, tells a change and is spent after its days; a save during the watch loads and does the same.
- `CommonLogicTests/PlaceViewTests.cpp`: a report's maker adds no bytes, and two makers at once are refused.
- `GameAppTests/SystemScreenTests.cpp`: the base's card sends the drone, the news of each, and the card and the strike sheet under a watch.
- `GameAppTests/BaseViewTests.cpp`: on a phone every ship of the Shipyard can be reached.
- `GameAppTests/ResearchViewTests.cpp`: the Lab lists the ten items whose rule exists.
- `Tools/ScreenPreview/Shoot.py`: `t-sight-card`, `p-sight-card`, `t-sight-send`, `t-sight-watching`, `t-sight-yard`, `t-sight-yard-queue`, `p-sight-yard` and `p-sight-yard-more`.

## Not done here

- Hulls of their own.
- Sensor cover from the buoy, and raiders who find it.
- Convoy escort, the Relief standing order and Running dark, which stay hidden.
