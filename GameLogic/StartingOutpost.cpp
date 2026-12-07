#include "pch.h"

#include "StartingOutpost.h"

#include "Module.h"
#include "Outpost.h"
#include "Pool.h"
#include "ResponseBudget.h"
#include "Tuning.h"
#include "Universe.h"

#include <cstddef>

namespace GameLogic
{

std::optional<StartingOutpost> AddStartingOutpost(Universe& _universe, CommonLogic::EmpireId _empire, CommonLogic::BodyId _body)
{
  if (_body.index >= _universe.System().BodyCount() || _universe.Truth().SettlementAtBody(_body).has_value())
  {
    return std::nullopt;
  }

  StartingOutpost start;
  start.region = _universe.AddRegion(_empire, _body);
  start.materials = _universe.AddPool(CommonLogic::START_MATERIALS * CommonLogic::TENTHS_PER_UNIT, 0, CommonLogic::Resource::Materials);
  start.propellant = _universe.AddPool(CommonLogic::START_PROPELLANT * CommonLogic::TENTHS_PER_UNIT, 0, CommonLogic::Resource::Propellant);
  if (!_universe.AssignPool(start.region, start.materials) || !_universe.AssignPool(start.region, start.propellant))
  {
    return std::nullopt;
  }
  const std::optional<SettlementId> settlement =
    _universe.AddSettlement(_empire, _body, start.region, CommonLogic::SettlementKind::Home, {});
  if (!settlement.has_value())
  {
    return std::nullopt;
  }
  start.settlement = *settlement;

  Outpost::Desc desc;
  desc.settlement = *settlement;
  desc.levels[static_cast<std::size_t>(CommonLogic::ModuleKind::Command)] = CommonLogic::START_COMMAND_LEVEL;
  desc.levels[static_cast<std::size_t>(CommonLogic::ModuleKind::Mine)] = CommonLogic::START_MINE_LEVEL;
  desc.levels[static_cast<std::size_t>(CommonLogic::ModuleKind::IceWorks)] = CommonLogic::START_ICE_WORKS_LEVEL;
  // Command on site 0, the Mine on site 1 and the Ice works on site 2 (D94).
  ModuleSites sites{};
  sites.fill(NO_SITE);
  sites[static_cast<std::size_t>(CommonLogic::ModuleKind::Command)] = 0;
  sites[static_cast<std::size_t>(CommonLogic::ModuleKind::Mine)] = 1;
  sites[static_cast<std::size_t>(CommonLogic::ModuleKind::IceWorks)] = 2;
  desc.sites = sites;
  const std::optional<std::uint32_t> outpost = _universe.AddOutpost(desc);
  if (!outpost.has_value())
  {
    return std::nullopt;
  }
  start.outpost = *outpost;
  return start;
}

} // namespace GameLogic
