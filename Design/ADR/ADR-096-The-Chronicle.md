# ADR-096 — The chronicle

Status: accepted for review, 22 December 2026. Built by D426. Amends ADR-006 ("Extended by D426") and ADR-024 (what "Since {last visit}" counts from).

## Context

Nothing the player was told outlived a restart: a finished build was a line of news made in memory by comparing two reports. Q-15 asked where a record of it should be kept, and recommended a file of the client's own beside the save. A client's file cannot hold what this needs. The client compares the last report it saw with the newest one, so of three days caught up at a launch it sees one step and no time for anything in between.

## Decision

**The seat's view keeps it.** `PlaceView` writes a `Chronicle` as each report reaches it, which during a catch-up is in the order and at the moments of the run. An entry is what happened, in numbers: a kind, what it was of, an amount, the body, when it happened there and when word came. The client puts it into words, so no text is saved. Twelve kinds are kept: a level finished, a ship built, an item researched, a body surveyed, a settlement founded, a raid's source traced, a record of the story found, raiders arrived, a siege begun and ended, a strike's fight and a settlement's fall.

**It is in the save.** ADR-047 kept view state out of the save, such as which cards are new, and that stands: what the seat heard is not view state. It is the last section of a universe that keeps the missing radio's sites, 21 bytes an entry.

**It tells no more than the seat was told** (D27), and nothing reads it to decide anything. An entry about a place that is not on the seat's map yet, such as a raid's source before the raiders' week (D418), is kept and not shown.

**A save from before it gains one,** begun with what the view still holds the time of: surveys, raid sources, records, strikes' fights and falls. Levels, ships and research from before are not in it, since nothing says when they were done.

**"Since" is an absence,** from the end of one visit to the start of the next (`VisitTracker::LastAbsence`). At a launch it starts where the run was saved, which is the end of the visit before. That the page was opened is held in memory alone, and the next visit has an absence of its own.

## What was measured

The first week's run with nobody at the desk holds 1 entry on day 4, 4 on day 12 and 5 on day 26, which with the count and the places' flags is 116 of the save's 11,546 bytes.

## Tests

- `CommonLogicTests/ChronicleTests.cpp`: each kind, each kept once, a siege that ends as its settlement falls, one begun late, the bytes, and every value that is refused.
- `GameLogicTests/DiscoveryTests.cpp`: a run caught up at once holds what a run saved and restored each day holds; a save from before gains one and saves the same again; the untouched run is otherwise the same.
- `GameAppTests`: the headline, the page and its turning, a row's jump, and the absence across a launch.
- `Tools/ScreenPreview/Shoot.py`: `t-chronicle-away`, `p-chronicle-away`, `t-chronicle`, `t-chronicle-older` and `p-chronicle`.

## Not done here

- A client left open and unattended, then closed, is saved at its close. What came between the last visit and that close is in the chronicle and not under "Since".
- D48's named operations and honours, which do not exist yet.
- The chronicle is never cut. At a hundred entries a month a year is 25 kB.
