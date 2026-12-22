#include "pch.h"

#include "ShipKind.h"

#include "Pool.h"
#include "Tuning.h"

#include <algorithm>
#include <cstddef>

namespace CommonLogic
{

namespace
{

constexpr std::int64_t PERCENT = 100;

/// The tuning of a kind the Shipyard builds, or nothing.
[[nodiscard]] const ShipTuning* TuningOf(ShipKind _kind) noexcept
{
  switch (_kind)
  {
  case ShipKind::Survey:
    return &SURVEY_SHIP;
  case ShipKind::Settler:
    return &SETTLER_SHIP;
  case ShipKind::Guard:
    return &GUARD_SHIP;
  case ShipKind::Freighter:
    return &FREIGHTER_SHIP;
  case ShipKind::PicketBuoy:
    return &PICKET_BUOY;
  case ShipKind::SurveyDrone:
    return &SURVEY_DRONE;
  case ShipKind::Trader:
    return nullptr;
  }
  return nullptr;
}

} // namespace

std::string_view ShipName(ShipKind _kind) noexcept
{
  switch (_kind)
  {
  case ShipKind::Survey:
    return "Survey ship";
  case ShipKind::Settler:
    return "Settler";
  case ShipKind::Guard:
    return "Guard ship";
  case ShipKind::Trader:
    return "Trader's ship";
  case ShipKind::Freighter:
    return "Freighter";
  case ShipKind::PicketBuoy:
    return "Picket buoy";
  case ShipKind::SurveyDrone:
    return "Survey drone";
  }
  return "?";
}

bool IsBuiltAtShipyard(ShipKind _kind) noexcept
{
  return TuningOf(_kind) != nullptr;
}

std::int32_t ShipyardLevelFor(ShipKind _kind) noexcept
{
  const ShipTuning* tuning = TuningOf(_kind);
  return tuning != nullptr ? tuning->shipyardLevel : 0;
}

std::optional<ResearchItem> ResearchNeededFor(ShipKind _kind) noexcept
{
  switch (_kind)
  {
  case ShipKind::Settler:
    return ResearchItem::SettlerShip;
  case ShipKind::Guard:
    return ResearchItem::GuardShip;
  case ShipKind::Freighter:
    return ResearchItem::Freighter;
  case ShipKind::PicketBuoy:
    return ResearchItem::PicketBuoy;
  case ShipKind::SurveyDrone:
    return ResearchItem::SurveyDrone;
  case ShipKind::Survey:
  case ShipKind::Trader:
    break;
  }
  return std::nullopt;
}

bool Surveys(ShipKind _kind) noexcept
{
  return _kind == ShipKind::Survey || SurveysAgain(_kind);
}

bool SurveysAgain(ShipKind _kind) noexcept
{
  return _kind == ShipKind::PicketBuoy || _kind == ShipKind::SurveyDrone;
}

ModuleCost ShipCost(ShipKind _kind) noexcept
{
  const ShipTuning* tuning = TuningOf(_kind);
  return tuning != nullptr ? ModuleCost{tuning->costMaterials * TENTHS_PER_UNIT, tuning->costPropellant * TENTHS_PER_UNIT} : ModuleCost{};
}

SimDuration ShipBuildDuration(ShipKind _kind) noexcept
{
  const ShipTuning* tuning = TuningOf(_kind);
  return tuning != nullptr ? SimDuration::Minutes(tuning->buildMinutes) : SimDuration{};
}

ModuleCost ShipCancelRefund(ShipKind _kind, bool _underWay) noexcept
{
  const ModuleCost cost = ShipCost(_kind);
  if (!_underWay)
  {
    return cost;
  }
  return {cost.materialsTenths * UNDER_WAY_REFUND_PERCENT / PERCENT, cost.propellantTenths * UNDER_WAY_REFUND_PERCENT / PERCENT};
}

std::int32_t PartsBatchSize(std::int32_t _shipyardLevel) noexcept
{
  if (_shipyardLevel < 1 || static_cast<std::size_t>(_shipyardLevel) > PARTS_BATCH.size())
  {
    return 0;
  }
  return PARTS_BATCH[static_cast<std::size_t>(_shipyardLevel) - 1];
}

ModuleCost PartsBatchCost(std::int32_t _parts) noexcept
{
  return {_parts * PARTS_MATERIALS_PER_PART * TENTHS_PER_UNIT, _parts * PARTS_PROPELLANT_PER_PART * TENTHS_PER_UNIT};
}

SimDuration PartsBatchDuration() noexcept
{
  return SimDuration::Minutes(PARTS_BATCH_MINUTES);
}

ModuleCost PartsBatchCancelRefund(std::int32_t _parts, bool _underWay) noexcept
{
  const ModuleCost cost = PartsBatchCost(_parts);
  if (!_underWay)
  {
    return cost;
  }
  return {cost.materialsTenths * UNDER_WAY_REFUND_PERCENT / PERCENT, cost.propellantTenths * UNDER_WAY_REFUND_PERCENT / PERCENT};
}

std::int32_t ShipStrengthPoints(ShipKind _kind) noexcept
{
  const ShipTuning* tuning = TuningOf(_kind);
  return tuning != nullptr ? tuning->strengthPoints : 0;
}

std::int32_t ShipThrustMilliG(ShipKind _kind) noexcept
{
  const ShipTuning* tuning = TuningOf(_kind);
  return tuning != nullptr ? tuning->thrustMilliG : TRADER_SHIP_THRUST_MILLI_G;
}

bool IsSendThrust(std::int32_t _thrustMilliG) noexcept
{
  return _thrustMilliG == OWN_THRUST || std::ranges::find(OPERATION_THRUSTS_MILLI_G, _thrustMilliG) != OPERATION_THRUSTS_MILLI_G.end();
}

std::int32_t SendThrustMilliG(ShipKind _kind, std::int32_t _thrustMilliG) noexcept
{
  return _thrustMilliG == OWN_THRUST ? ShipThrustMilliG(_kind) : _thrustMilliG;
}

std::optional<ResearchItem> DriveNeededFor(ShipKind _kind, std::int32_t _thrustMilliG) noexcept
{
  const std::int32_t own = ShipThrustMilliG(_kind);
  const std::int32_t asked = SendThrustMilliG(_kind, _thrustMilliG);
  if (asked == own)
  {
    return std::nullopt;
  }
  return asked < own ? ResearchItem::LowThrustDrive : ResearchItem::HardBurnDrive;
}

std::int32_t Berths(std::int32_t _commandLevel, std::int32_t _dockLevel) noexcept
{
  if (_commandLevel < 1)
  {
    return 0;
  }
  const bool docked = _dockLevel >= 1 && static_cast<std::size_t>(_dockLevel) <= DOCK_BERTHS.size();
  return COMMAND_BERTHS + (docked ? DOCK_BERTHS[static_cast<std::size_t>(_dockLevel - 1)] : 0);
}

} // namespace CommonLogic
