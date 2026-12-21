#pragma once

#include "Pool.h"
#include "SimTime.h"

#include <cstdint>
#include <string_view>

namespace CommonLogic
{

// The rules of the outpost's modules (D85, D94 to D98; SA.1, ADR-029), worked out from the
// provisional tables of Tuning.h. Both halves read them: the server to queue and finish builds, the
// client to say what a site may build and why not. A level runs from 1 to the kind's highest; level
// 0 is a module not built.

/// The ten kinds of module (D97). The values are saved, so they are never renumbered.
///
/// SA.1 gives what Command, Mine, Ice works, Depot and Habitat do. The Lab, the Shipyard, the
/// Array, Defences and the Dock are built and levelled here, but what their levels give comes with
/// the later tasks of stage A (SA.2, SA.3 and after): until then a level of one of them gives
/// nothing but takes its staff and its site. Research gates Defences 2, Array 3 and Shipyard 3, and
/// the Lab stands at home only (SA.2, ResearchTree.h).
enum class ModuleKind : std::uint8_t
{
  Command = 0,  // build sites, staff, the queue and its crews (D85)
  Mine = 1,     // materials
  IceWorks = 2, // propellant
  Depot = 3,    // the store's limit and its reserve
  Habitat = 4,  // staff (D98)
  Lab = 5,      // research (D89): its level opens the tiers of the tree (SA.2)
  Shipyard = 6, // ships: what it gives comes with SA.3
  Array = 7,    // the sensors' reach: what it gives comes later in stage A
  Defenses = 8, // dug-in strength: what it gives comes later in stage A
  Dock = 9      // berths: what it gives comes later in stage A
};

inline constexpr std::uint8_t MODULE_KIND_COUNT = 10;

/// Why the next level of a module may not be queued. Where several apply, the first in this order
/// is given.
enum class BuildRefusal : std::uint8_t
{
  NoSuchOutpost,      // the order names an outpost that does not exist
  HighestLevel,       // the module stands, or is queued, at its kind's highest level
  NotAllowedYet,      // its kind needs a higher level of Command
  NotResearched,      // the level needs an item of research the empire has not researched (SA.2)
  NotAtHome,          // a Lab, and a second works of a kind, stand only at the empire's home settlement (D89, D392; SA.2)
  TooFarAboveCommand, // the level would stand more than MODULE_LEVELS_ABOVE_COMMAND above Command
  AlreadyQueued,      // a level of this module is already in the queue: one at a time
  QueueFull,          // every slot of the queue is taken
  NoFreeSite,         // a new module needs a site, and every site is built on or queued for (never Defences, D131)
  SiteNeeded,         // a new module goes on the site the player tapped, and none was given (D85); nor one of several works
  SiteOutOfRange,     // the site given is not one of the outpost's
  SiteOccupied,       // a module stands on, or is queued for, the site given
  NotItsSite,         // an upgrade stays on its module's site, and another was given
  StaffShort,         // its staff would pass what Command and Habitat house (D98)
  GoodsShort,         // the region's stores do not hold its cost above their reserves (D45)
  Governed,           // the outpost is a governed colony's: the seat sets its governor's plan, not its builds (D101; SB.3)
  // The ground below the home station (D379, D384; C-58, ADR-086), asked after StaffShort and before GoodsShort.
  NoSuchField,  // the field given is not one of the ground's, or the outpost has no ground
  FieldTaken,   // a works stands on, or is queued for, the field given, or the foot already stands there
  PowerShort,   // the works would draw more power than Command gives the ground (D384)
  NoWorksThere, // a move names a site where no Mine or Ice works stands
  Moving,       // the works, or the foot, is already on the move
  NoSuchRun,    // no run has that length (D378)
  NoLooks,      // the Array holds no look to spend (D379; C-60)
  PartsShort    // the level needs parts the home does not hold (D389; C-66), asked before GoodsShort
};

/// Why a build may not be canceled (D126).
enum class CancelRefusal : std::uint8_t
{
  NoSuchOutpost, // the order names an outpost that does not exist
  NotQueued      // no level of the module is in the queue
};

/// What a build under way gives back when it is canceled, as a percentage of its cost; a build
/// that waits gives back all of it (D126, decided).
inline constexpr std::int64_t UNDER_WAY_REFUND_PERCENT = 50;

/// What a level costs, in tenths, as the pools hold it.
struct ModuleCost
{
  std::int64_t materialsTenths = 0;
  std::int64_t propellantTenths = 0;

  [[nodiscard]] friend constexpr bool operator==(const ModuleCost&, const ModuleCost&) noexcept = default;
};

/// What a kind is called on screen and in the logs.
[[nodiscard]] std::string_view ModuleName(ModuleKind _kind) noexcept;

/// The kind's highest level.
[[nodiscard]] std::int32_t HighestLevel(ModuleKind _kind) noexcept;

/// Whether _kind stands only at the empire's home settlement: the Lab (D89; SA.2). RefusalFor refuses
/// it anywhere else, and a governor's plan does not name it as its project (SB.9).
[[nodiscard]] constexpr bool AtHomeOnly(ModuleKind _kind) noexcept
{
  return _kind == ModuleKind::Lab;
}

/// Whether _kind is a works, a Mine or an Ice works: the kinds an outpost at home may hold more than
/// one of, each on a site of its own (D383, D392). Every other kind stands once at most.
[[nodiscard]] constexpr bool IsWorks(ModuleKind _kind) noexcept
{
  return _kind == ModuleKind::Mine || _kind == ModuleKind::IceWorks;
}

/// How long building _level of _kind takes, on D95's curve; nothing for a level that is not one.
[[nodiscard]] SimDuration BuildDuration(ModuleKind _kind, std::int32_t _level) noexcept;

/// What building _level of _kind costs; nothing for a level that is not one.
[[nodiscard]] ModuleCost BuildCost(ModuleKind _kind, std::int32_t _level) noexcept;

/// What canceling the build of _level of _kind gives back: its whole cost while it waits, and
/// UNDER_WAY_REFUND_PERCENT of it, rounded down to whole tenths of each good, once it is under way
/// (D126).
[[nodiscard]] ModuleCost CancelRefund(ModuleKind _kind, std::int32_t _level, bool _underWay) noexcept;

/// The parts building _level of _kind needs (D389, D393): at the home, from PARTS_FROM_LEVEL up, one
/// and one more for each level after it; none for Defences, and none at a colony.
[[nodiscard]] std::int32_t PartsFor(ModuleKind _kind, std::int32_t _level, bool _atHome) noexcept;

/// The parts a canceled build or batch gives back: all of them while it waits, and
/// UNDER_WAY_REFUND_PERCENT of them, rounded down, once it is under way, as D126 gives back goods.
[[nodiscard]] std::int32_t PartsRefund(std::int32_t _parts, bool _underWay) noexcept;

/// The Command level an outpost needs before it may build the kind's first level.
[[nodiscard]] std::int32_t CommandLevelFor(ModuleKind _kind) noexcept;

/// Whether the kind's levels need staff (D98): every kind but Command and Habitat.
[[nodiscard]] bool IsStaffed(ModuleKind _kind) noexcept;

/// Whether a module of the kind stands on a build site: every kind but Defences, which are the
/// base's walls, levelled like a module but never on a site (D131).
[[nodiscard]] bool TakesSite(ModuleKind _kind) noexcept;

/// The staff a module of _kind at _level needs: none at level 0 or for a kind that is not staffed.
[[nodiscard]] std::int32_t StaffFor(ModuleKind _kind, std::int32_t _level) noexcept;

// ── What each level gives ──────────────────────────────────────────────────────────────────────

/// Command at _commandLevel: the sites of a body the size of Cradle, the staff it houses, the
/// builds its queue holds and how many of them its crews work on at once. Zero below level 1.
[[nodiscard]] std::int32_t CommandSites(std::int32_t _commandLevel) noexcept;
[[nodiscard]] std::int32_t CommandStaff(std::int32_t _commandLevel) noexcept;
[[nodiscard]] std::int32_t CommandQueueSlots(std::int32_t _commandLevel) noexcept;
[[nodiscard]] std::int32_t CommandCrews(std::int32_t _commandLevel) noexcept;

/// The highest level any other module of an outpost with Command at _commandLevel may reach.
[[nodiscard]] std::int32_t HighestLevelBesideCommand(std::int32_t _commandLevel) noexcept;

/// The staff a Habitat at _level houses beyond Command's own.
[[nodiscard]] std::int32_t HabitatStaff(std::int32_t _level) noexcept;

/// What a Mine and an Ice works at _level add to their region's pool each day, in tenths.
[[nodiscard]] std::int64_t MineMaterialsPerDayTenths(std::int32_t _level) noexcept;
[[nodiscard]] std::int64_t IceWorksPropellantPerDayTenths(std::int32_t _level) noexcept;

/// A store's limit and reserve, in tenths.
struct StoreLimits
{
  std::int64_t limitTenths = 0;
  std::int64_t reserveTenths = 0;

  [[nodiscard]] friend constexpr bool operator==(const StoreLimits&, const StoreLimits&) noexcept = default;
};

/// Command's own store of _resource, which a region with an outpost has once.
[[nodiscard]] StoreLimits CommandStore(Resource _resource) noexcept;

/// What a Depot at _level adds to its region's store of _resource; nothing at level 0.
[[nodiscard]] StoreLimits DepotStore(Resource _resource, std::int32_t _level) noexcept;

} // namespace CommonLogic
