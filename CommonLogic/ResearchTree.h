#pragma once

#include "Module.h"
#include "SimTime.h"

#include <array>
#include <cstdint>
#include <optional>
#include <span>
#include <string_view>

namespace CommonLogic
{

// The research tree (D88, D89, D106, D108, D109; SA.2, ADR-031), worked out from the provisional
// tables of Tuning.h. Both halves read it: the server to queue and finish research, the client to
// say what the Lab may research next and why not.

/// The four branches of the tree (D108). The values are saved, so they are never renumbered.
enum class ResearchBranch : std::uint8_t
{
  Reach = 0, // where to found, what to ship between groups, when to step outside the home group
  Sight = 1, // how far out the player sees live, and what it looks at
  Drive = 2, // fast and dear against slow and cheap (D22), and whether to be seen
  Guard = 3  // what to defend, and with what
};

inline constexpr std::uint8_t RESEARCH_BRANCH_COUNT = 4;

/// The thirteen items of the tree, branch by branch and each branch in its order (Overhaul.md 3.1).
/// Every item is an unlock and never a percentage (D88): what it unlocks is the thing it names. The
/// values are saved, so they are never renumbered.
///
/// Three items also open module levels, which the build queue enforces (ResearchNeededFor): Deep
/// array opens Array 3 and 4, Dug-in defences opens Defences 2 and up (D133), and Freighter opens Shipyard 3. What
/// the others unlock, a ship type, a drive, an ability, a standing order or the charter, is asked
/// of the empire's research by whoever gives it its effect: SA.3 for the settler and the guard
/// ship, stage B for the rest.
enum class ResearchItem : std::uint8_t
{
  SettlerShip = 0,          // Reach 1: the settler (SA.3)
  Freighter = 1,            // Reach 2: the freighter, and Shipyard 3 (stage B)
  GovernorsCharter = 2,     // Reach 3: founding in another bound group, under a governor (D90; stage B)
  DeepArray = 3,            // Sight 1: Array 3 and 4
  PicketBuoy = 4,           // Sight 2
  SurveyDrone = 5,          // Sight 3
  LowThrustDrive = 6,       // Drive 1: slow and cheap (D22)
  HardBurnDrive = 7,        // Drive 2
  RunningDark = 8,          // Drive 3
  GuardShip = 9,            // Guard 1: the guard ship (SA.3)
  DugInDefenses = 10,       // Guard 2: Defences 2 and up; Defences 1 needs no research (D133)
  ConvoyEscort = 11,        // Guard 3
  ReliefStandingOrder = 12, // Guard 4
};

inline constexpr std::uint8_t RESEARCH_ITEM_COUNT = 13;

/// Which items an empire has researched, one flag for each in the order of ResearchItem.
using ResearchedItems = std::array<bool, RESEARCH_ITEM_COUNT>;

/// Why an item may not be queued. Where several apply, the first in this order is given.
enum class ResearchRefusal : std::uint8_t
{
  NoLab,         // no Lab stands at the empire's home (D89, D106)
  TreeDone,      // every item is researched: research has ended (D109)
  Researched,    // the item is researched already
  AlreadyQueued, // the item is in the queue already
  EarlierNeeded, // the item before it in its branch is neither researched nor queued
  LabTooLow,     // the Lab does not stand at the level that opens the item's tier (D108)
  QueueFull,     // the queue holds RESEARCH_QUEUE_SLOTS items
  GoodsShort     // the home region's stores do not hold its cost above their reserves (D45)
};

/// Why an item may not be taken out of the queue.
enum class ResearchCancelRefusal : std::uint8_t
{
  NotQueued,     // the item is not in the queue
  NeededByQueued // a later item of its branch waits in the queue on it: that one is cancelled first
};

/// What the rules of the queue read of one empire's research (ADR-031): what it has researched, and
/// what its Lab's queue holds, the item under way first. The server builds it from its Research, the
/// client from the seat's research report, so both ask ResearchRefusalFor the same question.
struct ResearchState
{
  ResearchedItems researched{};
  std::span<const ResearchItem> queued; // the item under way first, then those that wait

  [[nodiscard]] bool IsResearched(ResearchItem _item) const noexcept;
  [[nodiscard]] bool IsQueued(ResearchItem _item) const noexcept;
  /// Whether every item is researched: research has ended (D109).
  [[nodiscard]] bool IsTreeDone() const noexcept;
};

/// Why _item may not be queued with the Lab at _labLevel, leaving its cost aside: ResearchRefusal's
/// reasons in their order, up to QueueFull. Whether the stores hold its cost (GoodsShort) is asked
/// of the stores after it.
[[nodiscard]] std::optional<ResearchRefusal> ResearchRefusalFor(const ResearchState& _state, ResearchItem _item,
                                                                std::int32_t _labLevel) noexcept;

/// Why _item may not be taken out of the queue; nothing when it may.
[[nodiscard]] std::optional<ResearchCancelRefusal> ResearchCancelRefusalFor(const ResearchState& _state, ResearchItem _item) noexcept;

/// What an item is called on screen and in the logs.
[[nodiscard]] std::string_view ResearchName(ResearchItem _item) noexcept;

/// The branch an item is in, and its tier there, counted from 1.
[[nodiscard]] ResearchBranch BranchOf(ResearchItem _item) noexcept;
[[nodiscard]] std::int32_t TierOf(ResearchItem _item) noexcept;

/// The item before _item in its branch, which is researched or queued first; nothing for a tier 1.
[[nodiscard]] std::optional<ResearchItem> EarlierItem(ResearchItem _item) noexcept;

/// Whether the build gives _item its effect, so that the Lab lists it (D266). The seven without one,
/// Picket buoy, Survey drone, the Drive branch, Convoy escort and the Relief standing order, are not
/// listed until their rules exist, and each returns to the Lab with its rule. It is the screen's
/// question alone: the server's tree, its refusals and the save keep all thirteen.
[[nodiscard]] bool HasRule(ResearchItem _item) noexcept;

/// The Lab level that opens _item's tier (D108): Lab 1 tier 1, Lab 2 tier 2, Lab 3 tiers 3 and 4.
[[nodiscard]] std::int32_t LabLevelFor(ResearchItem _item) noexcept;

/// What researching _item costs, in tenths, as the pools hold it; paid when it is queued.
[[nodiscard]] ModuleCost ResearchCost(ResearchItem _item) noexcept;

/// How long the Lab takes over _item.
[[nodiscard]] SimDuration ResearchDuration(ResearchItem _item) noexcept;

/// What taking _item out of the queue gives back: its whole cost while it waits, and
/// UNDER_WAY_REFUND_PERCENT of it, rounded down to whole tenths of each good, once the Lab
/// works on it (as a build does, D126).
[[nodiscard]] ModuleCost ResearchRefund(ResearchItem _item, bool _underWay) noexcept;

/// The item that must be researched before _level of _kind may be built, if one must: Dug-in
/// defences for Defences 2 and above (Defences 1 needs none, D133), Deep array for Array 3 and above, and Freighter for
/// Shipyard 3 and above (Overhaul.md 3.1).
[[nodiscard]] std::optional<ResearchItem> ResearchNeededFor(ModuleKind _kind, std::int32_t _level) noexcept;

} // namespace CommonLogic
