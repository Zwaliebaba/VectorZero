# ADR-055 — The colony

Status: accepted for review, 10 December 2026. SB.3, the charter and the far founding (D90), built past D237's foundations by the owner's decision of the same day (D239).

## Context

D90 lets a settler found outside its empire's home bound group once the Governor's charter is researched, and makes that colony governed. D146 sizes it: Command 1, as Veil, a region of its own, and empty stores but for a cargo the settler carries. D156 has the governor's temperament chosen when the settler is sent, D145 has the colony report as a far region does whatever its distance, and D101 leaves the seat the governor's plan and not the builds.

Stage A already has most of the parts: a region with a `GameLogic::Governor` (ADR-011), pools assigned to it, a settlement, an outpost (ADR-029), the settler's `SendShip` and `FoundingDone` (ADR-032), and the charter as `ResearchItem::GovernorsCharter` (ADR-031). What is new is the record that ties them into a colony, the temperament carried from the send to the founding, the cargo, and the rule that the seat does not build there. Universe format 14 is B's, and B extends it in place (ADR-054).

## Decision

**A colony is a record over parts that exist.** `GameLogic::Colony` holds the colony's region, its outpost, its governor's temperament and when it was founded; `Universe::Colonies` lists them and `Universe::ColonyOf` finds one by region. The region, its two pools, its settlement and its outpost are made by the calls a scenario uses (`AddRegion`, `AddPool`, `AssignPool`, `AddSettlement`, `AddOutpost`), so every rule that reads them reads a colony without knowing it is one. The settlement is of kind `Outpost`, and the outpost is a founded outpost's (D314): `OUTPOST_FEWER_SITES`, `OUTPOST_COMMAND_HIGHEST_LEVEL`, Command 1.

**The temperament travels with the settler.** `CommonLogic::Temperament` is cautious, steady or bold (D156's names). `Universe::SendShip` takes it, and a send that founds outside the home group records a `GameLogic::Charter`: the ship and its temperament, until it founds. Sent again before it founds, the record keeps the ship and takes the new temperament. The seat's `OrderRequest` and `Order` carry it, and on disk it takes the opportunity's `u32`, which `SendShip` never used, as a research order's item does (ADR-031): every earlier order reads unchanged, a `SendShip` written before it reads as steady, and a value past `TEMPERAMENT_COUNT` fails the read. **The temperament has no effect yet.** SB.6 gives it one; until then it is recorded on the colony and in the logs.

**The cargo is paid at the send.** `Universe::SendChargeTenths` is the flight's propellant, and for a founding outside the home group by a settler with no charter record yet, `COLONY_CARGO_MATERIALS` (40) and `COLONY_CARGO_PROPELLANT` (16) units more, from `Tables.py`'s stage-B model. The same figure decides `SendRefusal::GoodsShort`, above the home region's reserves, so a home short of it keeps the settler docked. At the founding the colony's two new pools start with exactly the cargo. A settler under the charter that founds in the home group after all brings the cargo into the home region's stores.

**Governed is derived, not saved.** `World::Govern` marks a region governed, and `World::IsFar` is true for a governed region whatever its distance, which is D145. The set is not saved: `Universe::Serialize` marks each colony's region again after reading, and `FoundColony` marks it before `AddOutpost`, so the outpost's first report already goes by the far rule.

**The seat does not build at a colony.** A Build that lands at a colony's governor is refused with `BuildRefusal::Governed`, a new enumerator after `GoodsShort`; the refusal byte's bound moves with it, and the research refusals' range at 128 is untouched. A CancelBuild there lapses. The client marks a base governed when its region is not the home base's, and offers no build there.

**The save: a trailing section.** After the research readings, format 14 gains the colonies (`COLONY_BYTES`, 15 each) and the charters (`CHARTER_BYTES`, 5 each), as ADR-006's counted lists. It is written only when either list holds something, and read only when bytes are left, so a save with neither ends where it did, byte for byte; a lifted stage-A save is one. A format-13 save with bytes there is refused. `Universe::IsConsistent` checks that each colony's region exists and has its governor, that its outpost is in that region, that it was founded no later than now, and that no region is a colony twice; and that each charter is a settler's that is not gone, listed once.

**The milestone.** `RunRecorder::CheckMilestones` records `colony-founded` once a run, at the colony's founding, with the detail "*body*, under a *temperament* governor" (ADR-038, "Extended: the weeks of B"). The founding's row of `Events.log` says "founded a colony, under a *temperament* governor".

## Tests

- **`GameLogicTests`' `ColonyTests` (7).** Without the charter the settler is refused, and with it it founds on Vesper Works, in another bound group of Arden, after `FOUND_BUILD_DAYS`: a region of its own with its governor, two stores holding the cargo, Command 1, the chosen temperament, the ship gone. The cargo is paid at the send, refused as short when home lacks it, and not charged for a move or a founding at home. The colony's outpost report reaches the seat after its light delay. A Build to it is refused as governed, and a cancel lapses. A colony and a charter in flight survive a save, a run saved in flight reaches the same bytes as one that was not, and a save with neither is as long as before. The send order's temperament reads back from the opportunity's place, and a value that is not one is refused. The founding is a milestone, once.
- **`GameAppTests`' `BaseViewTests` (2).** With the charter researched, the send sheet offers a far founding once for each temperament, with the cargo in its charge, and the send carries the temperament. A governed base refuses every build offer, with its reason.
- **Unchanged and passing:** `ShipTests` (the refusal without the charter still holds), `CarriedSaveTests` (the lifted save is byte-identical), `FirstWeekTests`, `ResearchOrderTests`, `OutpostReportTests`, `RunRecorderTests`, `PlaceViewTests`.

## What it forecloses

- A colony's stores shared with home, or seeded from anything but the settler's cargo.
- Saving the governed set apart from the colonies.
- The seat queuing builds at a governed colony site by site (D101).

## Not done here

- **The temperament does nothing yet.** SB.6's presets read it. *Done since: SB.6 (ADR-059).*
- **The governor's plan** is SB.5's; until it lands the colony's governor builds nothing, and the colony's outpost stands at Command 1. *Landed with ADR-056.*
- **A failed founding at the far body leaves the settler docked there with its cargo.** Sending it again to found where it is is refused as already there, as any founding is; it must move off and come back. SB.3's tests do not cover it.
- **The client charges the cargo for every far founding it offers**, including a settler that already carries it, where the server charges none; the sheet may say short where the server would not. A settler sent under the charter and then sent elsewhere is the only case.
- **The colony is not in the seat's brief.** Its region has no name in `Choices.csv` and the client calls its base "Colony" and names it by its body. *In `Plan.md` as C-43.*
