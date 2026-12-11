#pragma once

#include "Fight.h"

#include <algorithm>
#include <cstdint>

namespace CommonLogic
{

/// What a colony's governor foresees of a raid it has sighted (SB.6): the stage-B model's reading of
/// the fight rules, without the die (Tools/OverhaulTuning/StageB.py, Resolve and Foresee).
enum class RaidOutlook : std::uint8_t
{
  HoldsWhole = 0, // the raider refuses battle, or is beaten off at no loss
  HoldsAtACost = 1,
  Siege = 2,     // the colony's side gives way, and its settlement is besieged
  NoDefender = 3 // nothing stands in the raider's way
};

/// The outlook of a raid of _raiderPoints, which fights at _raiderOdds, against a colony with
/// _guardPoints of guard ships and _dugInPoints of walls, whose side fights at _colonyOdds.
[[nodiscard]] constexpr RaidOutlook Foresee(std::int32_t _guardPoints, std::int32_t _dugInPoints, std::int32_t _raiderPoints,
                                            AcceptedOdds _colonyOdds, AcceptedOdds _raiderOdds = DEFAULT_ACCEPTED_ODDS) noexcept
{
  const std::int32_t counted = _guardPoints + _dugInPoints;
  if (counted == 0)
  {
    return RaidOutlook::NoDefender;
  }
  if (!Accepts(_raiderOdds, _raiderPoints, counted))
  {
    return RaidOutlook::HoldsWhole;
  }
  if (_guardPoints > 0 && !Accepts(_colonyOdds, counted, _raiderPoints))
  {
    return RaidOutlook::Siege;
  }
  if (counted >= 2 * _raiderPoints)
  {
    return std::min(counted, _raiderPoints / 2) == 0 ? RaidOutlook::HoldsWhole : RaidOutlook::HoldsAtACost;
  }
  if (_raiderPoints >= 2 * counted)
  {
    return RaidOutlook::Siege;
  }
  const std::int32_t lost = std::min(counted, std::max(1, _raiderPoints / 2));
  const std::int32_t raiderLeft = std::max(0, _raiderPoints - std::max(1, counted / 2));
  return counted - lost >= raiderLeft ? RaidOutlook::HoldsAtACost : RaidOutlook::Siege;
}

} // namespace CommonLogic
