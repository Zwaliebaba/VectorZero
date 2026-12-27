# ADR-094 — The missing radio's sites

Status: accepted for review, 22 December 2026. Built by D423, extended by D424, D430 and D436. Amends ADR-006 ("Extended by D423", "by D424", "by D430" and "by D436").

## Context

The story's discoveries had rules (`Game/Story.md`, section 4) and no form in the build. A survey reports a body; nothing could be found at one, nor told to the seat as found. The dark ship of the arrival was drawn in the film and existed nowhere else.

## Decision

**`GameLogic/DiscoverySites` holds what has been found.** Like the raiders' bases (ADR-093) it is state of the universe, changed only inside events, and a scenario opts in: the first week does, the Ruler's Desk does not (D86). It knows two bodies, the wreck's and the rack's, and one site stands at each.

**An inspection is an errand.** `ShipErrand::Inspect` goes through the order every ship is sent with, so its wire layout, its light delay and its log are those of any send. The ship does not fly: it is `Inspecting` at its body for `INSPECTION_MINUTES` (30), and its base's region pays `INSPECTION_PROPELLANT_TENTHS` (2) at the start. A site gets one inspection at a time. A ship lost at its work finds nothing, and the site can be inspected again. Today nothing destroys a docked survey ship, so that rule is held by a test on a doctored save alone.

**A record is a message of its own.** `DiscoveryReport`, message kind 17, leaves the body for every seat of the empire and arrives by light. `PlaceView` keeps the first reading of each record, with when it was received, so the client needs no store beside the save.

**Two sides decide apart.** The server opens the rack when the signal was observed; the client offers it when the signal was heard (`CommonLogic::SiteToInspect`). The client's answer is never the earlier one.

**The signal needs no order.** `DiscoverySites::Reached` is called where a survey ends and where a settlement is founded, and records it the first time. An inspection is no survey, so the hints do not count it.

**An older run gains the sites as it is loaded.** One that has surveyed or settled Veil hears the signal at that moment, since the act that would find it is past.

**The client has the words.** `GameApp/DiscoverySheet` holds the three texts, the site's sheet and the record's. The core knows numbers only.

**A third site stands on Marrow (D424).** `DiscoverySites::KeepPad` adds it to the two: the first survey or founding there sees the pad, and the hull beside it is then a site, as the signal opens the rack. It is a call of its own because runs saved between the two builds keep the first two sites and gain the third as they are loaded, by the same rule as before.

**A fourth stands at Tessaly Reach (D430).** `DiscoverySites::KeepDoor` adds the door in the pad's way, and with it the tallies. The tallies belong to no site: `RaiderBases` calls `BaseFell` as it finds a base fallen, and the first call records them at that base's body. A run whose base fell before this build reads them as it is loaded. A static assertion on the count of records says to whoever adds one that the flags need room.

**The old war's records come with a fifth site (D436, 27 December 2026).** `DiscoverySites::KeepOldWar` adds five records, and the shelter's body where the system has Splint. Three have no site: `FoundAtHome` records them at the home body, called where a research ends, where Defenses are built at the home settlement and where a trade changes hands. The records found are kept in sixteen bits, and the section of the save gains a byte of flags of their own.

**An act that cannot come a first time again is read as the run is taken up.** Research done and Defenses standing at home are; a trade comes again, so its record waits for the next one.

**Every one of the three follows an act of the player's.** A record on a raid's arrival was weighed: it would send a message in a run nobody touches, and a run with the sites would no longer fire the same events as one without.

## What was measured

An idle universe with sites saves 14 bytes more, 16 with the pad, 19 with the door, 22 with the old war's records and the shelter, and 8 for each place. An untouched first week runs the same with the sites as without: `AnUntouchedRunIsTheSameWithTheSites`.

## Tests

- `CommonLogicTests/DiscoveryTests.cpp`: what a seat may inspect, the report's bytes, and the readings' order.
- `GameLogicTests/DiscoveryTests.cpp`: the trail in both orders, each refusal, the charge, a run saved at each moment, the section's checks, and older saves with Veil unknown, surveyed and settled.
- `GameAppTests/SystemScreenTests.cpp`, `TheMissingRadioIsFollowedFromTheDarkShipToMarrow`: the whole trail on phone and tablet.
- `GameLogicTests/DiscoveryTests.cpp`, `TheOldWarIsReadAtHome`, `TheOldWarIsReadOnlyWhereItIsKept`, `TheShelterThenTheNotebook` and `ACarriedSaveGainsTheOldWar`; and a governor's founding on Splint in `RequestTests.cpp`.
- `GameAppTests/SystemScreenTests.cpp`, `TheOldWarIsFollowedFromHomeToTheShelterOnSplint`: the leads on phone and tablet.
- `Tools/ScreenPreview/Shoot.py`: the `radio`, `tally`, `door` and `old-war` shots.
- `GameLogicTests/RaiderBaseTests.cpp`, `TheFirstBaseToFallLeavesItsTallies`: the first base's fall, and not the second's.

## Not done here

- The chronicle (A-04), where the records are read whole.
