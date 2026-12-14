#include "pch.h"

#include "ResearchTree.h"

#include "Pool.h"
#include "Tuning.h"

#include <algorithm>
#include <array>
#include <cstddef>

namespace CommonLogic
{

namespace
{

/// Where an item sits in the tree.
struct Place
{
  ResearchBranch branch;
  std::int32_t tier;
};

/// The tree in the order of ResearchItem (Overhaul.md 3.1).
constexpr std::array<Place, RESEARCH_ITEM_COUNT> TREE = {{
  {ResearchBranch::Reach, 1},
  {ResearchBranch::Reach, 2},
  {ResearchBranch::Reach, 3},
  {ResearchBranch::Sight, 1},
  {ResearchBranch::Sight, 2},
  {ResearchBranch::Sight, 3},
  {ResearchBranch::Drive, 1},
  {ResearchBranch::Drive, 2},
  {ResearchBranch::Drive, 3},
  {ResearchBranch::Guard, 1},
  {ResearchBranch::Guard, 2},
  {ResearchBranch::Guard, 3},
  {ResearchBranch::Guard, 4},
}};

[[nodiscard]] constexpr std::size_t IndexOf(ResearchItem _item) noexcept
{
  return static_cast<std::size_t>(_item);
}

/// The tuning of _item: its tier's, or the charter's own.
[[nodiscard]] ResearchTierTuning TuningOf(ResearchItem _item) noexcept
{
  if (_item == ResearchItem::GovernorsCharter)
  {
    return CHARTER_RESEARCH;
  }
  const std::int32_t tier = TierOf(_item);
  return tier >= 1 && static_cast<std::size_t>(tier) <= RESEARCH_TIERS.size() ? RESEARCH_TIERS[static_cast<std::size_t>(tier - 1)]
                                                                              : ResearchTierTuning{0, 0, 0, 0};
}

} // namespace

std::string_view ResearchName(ResearchItem _item) noexcept
{
  switch (_item)
  {
  case ResearchItem::SettlerShip:
    return "Settler ship";
  case ResearchItem::Freighter:
    return "Freighter";
  case ResearchItem::GovernorsCharter:
    return "Governor's charter";
  case ResearchItem::DeepArray:
    return "Deep array";
  case ResearchItem::PicketBuoy:
    return "Picket buoy";
  case ResearchItem::SurveyDrone:
    return "Survey drone";
  case ResearchItem::LowThrustDrive:
    return "Low-thrust drive";
  case ResearchItem::HardBurnDrive:
    return "Hard-burn drive";
  case ResearchItem::RunningDark:
    return "Running dark";
  case ResearchItem::GuardShip:
    return "Guard ship";
  case ResearchItem::DugInDefenses:
    return "Hardened shield"; // its name on screen (D198); the identifier keeps the old name in the SDK's spelling (R11)
  case ResearchItem::ConvoyEscort:
    return "Convoy escort";
  case ResearchItem::ReliefStandingOrder:
    return "Relief standing order";
  }
  return "?";
}

ResearchBranch BranchOf(ResearchItem _item) noexcept
{
  return IndexOf(_item) < TREE.size() ? TREE[IndexOf(_item)].branch : ResearchBranch::Reach;
}

std::int32_t TierOf(ResearchItem _item) noexcept
{
  return IndexOf(_item) < TREE.size() ? TREE[IndexOf(_item)].tier : 0;
}

std::optional<ResearchItem> EarlierItem(ResearchItem _item) noexcept
{
  // The items of a branch are numbered one after another, so the one before is the number before.
  if (TierOf(_item) <= 1)
  {
    return std::nullopt;
  }
  return static_cast<ResearchItem>(static_cast<std::uint8_t>(_item) - 1);
}

bool HasRule(ResearchItem _item) noexcept
{
  switch (_item)
  {
  case ResearchItem::SettlerShip:      // the settler (SA.3)
  case ResearchItem::Freighter:        // the freighter, and Shipyard 3
  case ResearchItem::GovernorsCharter: // founding outside the home group (D90)
  case ResearchItem::DeepArray:        // Array 3 and 4
  case ResearchItem::GuardShip:        // the guard ship (SA.3)
  case ResearchItem::DugInDefenses:    // Defences 2 and up (D133)
    return true;
  case ResearchItem::PicketBuoy:
  case ResearchItem::SurveyDrone:
  case ResearchItem::LowThrustDrive:
  case ResearchItem::HardBurnDrive:
  case ResearchItem::RunningDark:
  case ResearchItem::ConvoyEscort:
  case ResearchItem::ReliefStandingOrder:
    break;
  }
  return false;
}

std::int32_t LabLevelFor(ResearchItem _item) noexcept
{
  return TuningOf(_item).labLevel;
}

ModuleCost ResearchCost(ResearchItem _item) noexcept
{
  const ResearchTierTuning tuning = TuningOf(_item);
  return {tuning.costMaterials * TENTHS_PER_UNIT, tuning.costPropellant * TENTHS_PER_UNIT};
}

SimDuration ResearchDuration(ResearchItem _item) noexcept
{
  return SimDuration::Hours(TuningOf(_item).hours);
}

ModuleCost ResearchRefund(ResearchItem _item, bool _underWay) noexcept
{
  constexpr std::int64_t PERCENT = 100;
  const ModuleCost cost = ResearchCost(_item);
  if (!_underWay)
  {
    return cost;
  }
  return {cost.materialsTenths * UNDER_WAY_REFUND_PERCENT / PERCENT, cost.propellantTenths * UNDER_WAY_REFUND_PERCENT / PERCENT};
}

std::optional<ResearchItem> ResearchNeededFor(ModuleKind _kind, std::int32_t _level) noexcept
{
  if (_level < 1)
  {
    return std::nullopt;
  }
  switch (_kind)
  {
  case ModuleKind::Defenses:
    return _level >= DEFENSES_LEVEL_NEEDING_DUG_IN_DEFENSES ? std::optional{ResearchItem::DugInDefenses} : std::nullopt;
  case ModuleKind::Array:
    return _level >= ARRAY_LEVEL_NEEDING_DEEP_ARRAY ? std::optional{ResearchItem::DeepArray} : std::nullopt;
  case ModuleKind::Shipyard:
    return _level >= SHIPYARD_LEVEL_NEEDING_FREIGHTER ? std::optional{ResearchItem::Freighter} : std::nullopt;
  case ModuleKind::Command:
  case ModuleKind::Mine:
  case ModuleKind::IceWorks:
  case ModuleKind::Depot:
  case ModuleKind::Habitat:
  case ModuleKind::Lab:
  case ModuleKind::Dock:
    break;
  }
  return std::nullopt;
}

bool ResearchState::IsResearched(ResearchItem _item) const noexcept
{
  const auto index = static_cast<std::size_t>(_item);
  return index < RESEARCH_ITEM_COUNT && researched[index];
}

bool ResearchState::IsQueued(ResearchItem _item) const noexcept
{
  return std::ranges::find(queued, _item) != queued.end();
}

bool ResearchState::IsTreeDone() const noexcept
{
  return std::ranges::count(researched, true) == RESEARCH_ITEM_COUNT;
}

std::optional<ResearchRefusal> ResearchRefusalFor(const ResearchState& _state, ResearchItem _item, std::int32_t _labLevel) noexcept
{
  if (_labLevel < 1)
  {
    return ResearchRefusal::NoLab;
  }
  if (_state.IsTreeDone())
  {
    return ResearchRefusal::TreeDone;
  }
  if (static_cast<std::size_t>(_item) >= RESEARCH_ITEM_COUNT || _state.IsResearched(_item))
  {
    return ResearchRefusal::Researched;
  }
  if (_state.IsQueued(_item))
  {
    return ResearchRefusal::AlreadyQueued;
  }
  if (const std::optional<ResearchItem> earlier = EarlierItem(_item);
      earlier.has_value() && !_state.IsResearched(*earlier) && !_state.IsQueued(*earlier))
  {
    return ResearchRefusal::EarlierNeeded;
  }
  if (_labLevel < LabLevelFor(_item))
  {
    return ResearchRefusal::LabTooLow;
  }
  if (static_cast<std::int32_t>(_state.queued.size()) >= RESEARCH_QUEUE_SLOTS)
  {
    return ResearchRefusal::QueueFull;
  }
  return std::nullopt;
}

std::optional<ResearchCancelRefusal> ResearchCancelRefusalFor(const ResearchState& _state, ResearchItem _item) noexcept
{
  if (!_state.IsQueued(_item))
  {
    return ResearchCancelRefusal::NotQueued;
  }
  if (std::ranges::any_of(_state.queued, [&](ResearchItem _queued) { return EarlierItem(_queued) == _item; }))
  {
    return ResearchCancelRefusal::NeededByQueued;
  }
  return std::nullopt;
}

} // namespace CommonLogic
