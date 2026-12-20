# ADR-064 — A governor replaced by travel

Status: accepted, 11 December 2026. The logic of SB.7 (D113, D156, D157): a new governor sails from home in a ship and takes the colony when the ship lands. The seat's send sheet offers it since SB.7's second part ("Not done here").

## Context

D113 replaces a governor by sending a new one from home, and the old one keeps the colony until the new one arrives. D156 chooses the temperament when the governor is sent. D157 lets any ship from the home Shipyard carry it, the survey ship being the cheapest. A colony's temperament is set once, at its founding, from the charter's (ADR-055), and its preset is applied then (ADR-059's `ApplyTemperament`).

Guard ships fly as the forces they are (ADR-032): they have no `ShipArrives` event of their own, and only they can be lost on the way, since `IsShipLost` is a ship gone or a guard's force destroyed.

## Decision

**A new errand, `ShipErrand::Govern` (5).** Any ship but a trader's may take it. `SendRefusalAt` adds two refusals at the end of `SendRefusal`, both checked straight after the errand's kind:
- `NotFromHome`: the ship's base is not its empire's home outpost, or it is not docked at home.
- `NotAColony`: the target is not the body where a colony of its empire is governed, that is, its colony's own outpost.

The seat's `SendShip` order already carries a temperament for every errand.

**The governor travels as a passage.** `Passage {ship, temperament, body}` is kept by the universe, one per ship, made when the ship is sent and replaced if the same ship is sent again. It is apart from `Charter`, which the founding reads by ship. It is saved last in format 14's trailing section (`PASSAGE_BYTES`, 7). A format-14 save from before it ends at the requests' readings and loads with none. `IsConsistent` holds each passage to a ship that is not gone, one passage to a ship, and a body that exists.

**The governor lands with the ship (`Universe::GovernorLands`).**
- A ship that is not a force lands by its `ShipArrives`.
- A guard ship lands when its force arrives. The dispatcher marks the event a true arrival before `World::Arrive`, as `Arrive` does, and calls `GovernorLands` after the fight that `Arrive` resolves. A flight replaced since leaves the passage alone.

On landing, the passage is dropped whatever happens:
- a ship lost on the way loses its governor with it;
- a ship that is not docked at the passage's body afterwards brings none, as when a guard turns back from odds its commander refuses;
- otherwise the governor takes the colony.

The colony's `temperament` becomes the new one, `ApplyTemperament` sets its preset's odds and doctrine, and the governor assesses again so that acts-by judged at the old odds are judged anew. The plan is the colony's and stays. The ship docks at the colony and is still its home base's.

What these choices are (the leader's, open to the owner):
- The preset replaces the region's doctrine whole, so a standing answer the seat set for the colony goes with the old governor. This reads the plan's "the new temperament's preset replaces the old" literally.
- Two governors may be on their way at once. Each takes the colony as it lands, so the last to land holds it.
- The old governor simply ends.

## Tests

`GovernorTravelTests`:
- `ANewGovernorTakesTheColonyWhenItsShipLands`: a survey ship carries a bold governor to Marrow. At its arrival less a millisecond the colony is steady: temperament, odds and standing answers. A second after it, it is bold. The plan is unchanged, the passage is gone, and the ship is docked at Marrow.
- `ANewGovernorSailsFromHomeToAColony`: Veil and Tessaly Reach are refused as `NotAColony`. A survey ship sent to Veil first is refused as `NotFromHome`.
- `AGovernorLostOnTheWayLeavesTheOldOne`: raiders of five points reach Marrow half an hour before a guard carrying a cautious governor.
  - A guard that fights at any odds is destroyed, and the colony stays steady.
  - One at the home's odds turns back, is not at Marrow an hour after it would have landed, and the colony stays steady.
  - In both, the passage is gone.
- `AGovernorOnItsWayIsSaved`: saved an hour into the flight, the loaded run has the same state hash and passage, and lands the governor.

## What it forecloses

A governor goes only from home and only to a colony's own body. A governor cannot be recalled once sent, except by sending the same ship again before it leaves.

## Not done here

- The seat's send sheet does not offer the errand, and the seat cannot see a colony's temperament: no report carries it. Both come with the send sheet's pull request; the report changes the saved view. *Done since, for the errand: the send sheet offers a new governor of each temperament for each colony the seat has heard from (`GameApp/BaseFeed.cpp`, `ShipErrand::Govern`; `BaseViewTests`, `AShipFromHomeCarriesANewGovernor`).*
- The run log reports the ship's arrival, not the change of governor (SB.12). *Done since: C-42 (ADR-064).* `GovernorLands` tells the run's recorder, which changes nothing in the run, and `Events.log` has a `governor-replaced` line at the colony's body straight after the ship's `ship-arrives`: "a bold governor takes the colony from a steady one, landed by the survey ship". `GovernorTravelTests.TheRunsLogSaysWhenAColonysGovernorIsReplaced` holds it, and the save is the same bytes with the recorder as without. `Tools/G0Report` does not read `Events.log`.
