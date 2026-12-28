#pragma once

#include "Ids.h"
#include "Module.h"
#include "ResearchTree.h"
#include "SimTime.h"

#include <cstdint>
#include <optional>
#include <string_view>

namespace CommonLogic
{

// The rules of the ships of stage A (Game/Outpost-Modules.md 3.1, D97, D125; SA.3, ADR-032), worked out from
// the provisional tables of Tuning.h. Both halves read them: the server to build, send and land
// ships, the client to say what a Shipyard may build and why not.

/// The kinds of ship. The values are saved, so they are never renumbered: the freighter of stage B
/// takes the next number.
enum class ShipKind : std::uint8_t
{
  Survey = 0,     // flies to a body and reports what it finds
  Settler = 1,    // founds a settlement where it lands, and is spent in doing it
  Guard = 2,      // one point of strength (D123)
  Trader = 3,     // a trader's ship, which calls from outside and is never built here (D125)
  Freighter = 4,  // carries a region's surplus to another region by its supply rule (SB.4, D21, D148)
  PicketBuoy = 5, // surveys a body and stays to watch it for BUOY_WATCH_DAYS (D432)
  SurveyDrone = 6 // surveys a body once, and is spent in doing it (D432)
};

inline constexpr std::uint8_t SHIP_KIND_COUNT = 7;

/// The empire of the trader's ships (D125, D140, ADR-037): hostile to no one, so its ships never fight,
/// and named as a trader by the region a ship calls at from the moment it is called, so that no
/// governor counts one as a threat and the map draws it as a trader. The highest id, so that it is
/// never a scenario's own empire.
inline constexpr EmpireId TRADER_EMPIRE{0xFF};

/// Why a Shipyard may not take an order for a ship. Where several apply, the first in this order
/// is given.
enum class ShipRefusal : std::uint8_t
{
  NoSuchOutpost,  // the order names an outpost that does not exist
  NotBuiltHere,   // the kind is not one a Shipyard builds: a trader's ship
  NotResearched,  // the empire has not researched the item the kind needs (D108)
  ShipyardTooLow, // the outpost's Shipyard stands below the level the kind needs
  QueueFull,      // the Shipyard's queue holds SHIPYARD_QUEUE_SLOTS ships already
  NoFreeBerth,    // the outpost's ships and those ordered fill every berth (D97)
  GoodsShort,     // the region's stores do not hold its cost above their reserves (D45)
  NotAtHome       // a batch of parts is made at the empire's home only (D389; C-66)
};

/// What a ship does where its flight lands. The values are saved, so they are never renumbered.
enum class ShipErrand : std::uint8_t
{
  Move = 0,   // nothing: it docks there
  Survey = 1, // a survey ship, a drone or a buoy surveys the body, and its report leaves for the seats by light
  Found = 2,  // a settler founds a settlement on the body, which takes FOUND_BUILD_DAYS
  Trade = 3,  // a trader's ship calls at its outpost, and the goods change hands (D125)
  Leave = 4,  // a trader's ship that has called goes back where it came from, and is gone
  Govern = 5, // a ship from home carries a new governor to a colony, who takes it on landing (D113, D157)
  Inspect = 6 // a survey ship inspects the site at the body it is docked at, and flies nowhere
};

/// Why a ship may not be sent. Where several apply, the first in this order is given.
enum class SendRefusal : std::uint8_t
{
  NoSuchShip,       // no ship of the player's has that index, or it is gone
  NotDocked,        // it is flying, founding, or has been destroyed
  NoSuchBody,       // the body does not exist
  AlreadyThere,     // it is docked at that body; an inspection is made there, and so is a founding that can begin there
  WrongKind,        // the errand is not one its kind does: a survey is a survey ship's, a founding a settler's
  OutsideHomeGroup, // a founding outside its base's bound group needs the Governor's charter, researched (D90)
  Settled,          // a founding where a settlement already stands, or a survey of a body with one of its empire's
  NoFlight,         // the flight cannot be planned
  GoodsShort,       // its base's region does not hold the flight's propellant above its reserve
  Surveyed,         // a survey of a body its empire has surveyed already (D233), but for SurveysAgain
  NoDestination,    // a cargo to a body with no settlement of its empire, or to one in its base's region (SB.6)
  BadLoad,          // a cargo of nothing, or of more than a freighter holds (SB.6)
  NotFromHome,      // a new governor sails from home: in a ship of the home base, docked there (D113, D157)
  NotAColony,       // a new governor goes to a colony of its empire, where its governor sits (D113)
  NoSite,           // an inspection where its empire has no site to inspect: another body than the ship's, or a site not yet found
  Inspected,        // an inspection of a site its empire has inspected already, or is inspecting
  DriveNeeded,      // a thrust above or below its kind's, whose drive is not researched (D425)
  HostilesThere     // a founding begun where the settler is docked, while an enemy is at the body (D447)
};

/// Why a ship order may not be canceled.
enum class ShipCancelRefusal : std::uint8_t
{
  NoSuchOutpost, // the order names an outpost that does not exist
  NoSuchOrder    // its Shipyard's queue has no ship at that place
};

/// What a ship is called on screen and in the logs.
[[nodiscard]] std::string_view ShipName(ShipKind _kind) noexcept;

/// Whether a Shipyard builds the kind: every kind but the trader's ship.
[[nodiscard]] bool IsBuiltAtShipyard(ShipKind _kind) noexcept;

/// The Shipyard level the kind needs; zero for a kind no Shipyard builds.
[[nodiscard]] std::int32_t ShipyardLevelFor(ShipKind _kind) noexcept;

/// The item of research the kind needs (D108): the Settler ship item for the settler, and the Guard
/// ship item for the guard ship, and so on, each by its name. Nothing for the survey ship and the trader's ship, which need none.
[[nodiscard]] std::optional<ResearchItem> ResearchNeededFor(ShipKind _kind) noexcept;

/// Whether the kind surveys a body it is sent to (ShipErrand::Survey).
[[nodiscard]] bool Surveys(ShipKind _kind) noexcept;

/// Whether the kind may survey a place raiders fly from that is surveyed already (D432): a drone or a
/// buoy, for a count of who is there now.
[[nodiscard]] bool SurveysAgain(ShipKind _kind) noexcept;

/// What building the kind costs, in tenths, and how long it takes; nothing for a kind no Shipyard
/// builds.
[[nodiscard]] ModuleCost ShipCost(ShipKind _kind) noexcept;
[[nodiscard]] SimDuration ShipBuildDuration(ShipKind _kind) noexcept;

/// What a canceled order gives back: all of its cost while it waits, and UNDER_WAY_REFUND_PERCENT of
/// it, rounded down to the tenth, once its build is under way, as a module's build does (D126).
[[nodiscard]] ModuleCost ShipCancelRefund(ShipKind _kind, bool _underWay) noexcept;

/// A batch of parts (D389; C-66), an entry of the Shipyard's queue beside the ships: the parts a
/// batch at _shipyardLevel makes, none without a Shipyard; what a batch of _parts costs, in tenths;
/// how long one takes; and what canceling it gives back, as a ship's order does (D126).
[[nodiscard]] std::int32_t PartsBatchSize(std::int32_t _shipyardLevel) noexcept;
[[nodiscard]] ModuleCost PartsBatchCost(std::int32_t _parts) noexcept;
[[nodiscard]] SimDuration PartsBatchDuration() noexcept;
[[nodiscard]] ModuleCost PartsBatchCancelRefund(std::int32_t _parts, bool _underWay) noexcept;

/// The kind's strength on section 13's scale, and its thrust.
[[nodiscard]] std::int32_t ShipStrengthPoints(ShipKind _kind) noexcept;
[[nodiscard]] std::int32_t ShipThrustMilliG(ShipKind _kind) noexcept;

/// A flight's thrust as an order names it (D425): one of OPERATION_THRUSTS_MILLI_G, or OWN_THRUST for the
/// ship's kind's own.
inline constexpr std::int32_t OWN_THRUST = 0;
[[nodiscard]] bool IsSendThrust(std::int32_t _thrustMilliG) noexcept;

/// The thrust a ship of _kind flies at when an order names _thrustMilliG.
[[nodiscard]] std::int32_t SendThrustMilliG(ShipKind _kind, std::int32_t _thrustMilliG) noexcept;

/// The drive _thrustMilliG needs in a ship of _kind (D22, D108, D425): the Low-thrust drive below the
/// kind's own thrust, the Hard-burn drive above it, and none at it.
[[nodiscard]] std::optional<ResearchItem> DriveNeededFor(ShipKind _kind, std::int32_t _thrustMilliG) noexcept;

/// The berths of a base with Command at _commandLevel and a Dock at _dockLevel (D97): Command's
/// own, and the Dock's beyond them. None without Command.
[[nodiscard]] std::int32_t Berths(std::int32_t _commandLevel, std::int32_t _dockLevel) noexcept;

} // namespace CommonLogic
