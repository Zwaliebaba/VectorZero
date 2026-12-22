# ADR-097 — A raid seen

Status: accepted for review, 22 December 2026. Built by D427 and D428. Amends ADR-006 ("Extended by D427") and ADR-009 (the earliest arrival).

## Context

`SettlementReport` said that a settlement's own had fought, and not what fought or what it cost. The engine knows both sides' points at the moment of the fight and kept neither. Contacts on their way were drawn on the map alone; the Outpost drew raiders only once they besieged it (C-17).

## Decision

**The report carries the fight.** `World::Engage` fills a `SettlementFight` when a settlement's own, its guard or its walls alone, meet an enemy, and the report that already goes out then takes it along. No message is added, and nothing in the simulation reads it. Where more than one fight falls in one engagement, the last is told. Where neither side fought, the raiders' points are those the settlement counted, so the seat learns no more than its governor did (D27).

**The view keeps the last one.** `PlaceView` replaces a settlement's report with each newer one. It carries the last fight over a report that has none, or word of a lifted siege would wipe out the news of the fight before it. The chronicle takes each fight as it is heard, in the entry kind a strike's fight already had; the client tells the two apart by whether the place is a settlement of the seat's.

**The sky is drawn from what the seat holds.** `InboundRaidsAt` reads the open situations about contacts inbound for the settlement, their tracks and the map's names for them. `BaseScreen` draws two at most, in the draw list and not as meshes, so the station's pass and its budget are as they were. How far along one stands is the share of the time between its situation opening and its hour.

**The hour told has a function of its own.** `EarliestLanding` is the bound of ADR-009 reckoned to where the settlement will be at the end of the flight, in four rounds, or ADR-009's own where that is sooner. The game's flights are planned so. `EarliestArrival` stays for the governors: with the new bound there, `ActByTests::TheOpeningReportCarriesTheActBy` finds doctrine's answer already given when the seat hears of the raid.

## What was measured

- A report with a fight is 34 bytes longer in the save. One without keeps every byte.
- The hosted first week's scout lands on day 5 at 09:42:24. Seen half a day before, as it brakes, it was told as from 10:35 and is now told as from 09:42.

## Tests

- `CommonLogicTests/ChronicleTests.cpp`: the view keeps the last fight, the chronicle hears each once, the bytes with and without, and what is refused.
- `GameLogicTests/ShipTests.cpp`: the figures told for a Shield that wins, one that is refused, and a guard with a Shield that wins and loses.
- `GameLogicTests/FirstWeekTests.cpp`: the scout is never there before the hour told, and that hour is within minutes once it is seen to brake.
- `GameAppTests/SystemScreenTests.cpp`: the words of all four outcomes, on the rail and in the chronicle; the star that closes in, its label clear of the sites' marks, and its tap to the map.
- `Tools/ScreenPreview/Shoot.py`: `d-inbound`, `t-inbound`, `p-inbound`, `t-raid-fought` and `p-raid-fought`.

## Not done here

- Who the raiders were, on a raid's own card, when they came and went between two reports (D396).
- The fight itself, drawn at the station.
