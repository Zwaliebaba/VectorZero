#include "pch.h"

#include "RequestDraft.h"
#include "Flight.h"
#include "ShipKind.h"
#include "Tuning.h"

#include <algorithm>
#include <cstdint>

namespace CommonLogic
{

namespace
{

/// Whether _ship, of the outpost _base reports, is docked at a base of its region: where a freighter
/// loads, as the server's SendCargo asks.
[[nodiscard]] bool DockedAtItsBase(const ShipReport& _ship, const OutpostReport& _base, const PlaceView& _view)
{
  return _ship.status == ShipStatus::Docked &&
         std::ranges::any_of(_view.Outposts(), [&](const OutpostReading& _other)
                             { return _other.report.region == _base.region && _other.report.body == _ship.body; });
}

[[nodiscard]] std::optional<OrderRequest> DraftReinforcements(const RequestReport& _report, const PlaceView& _view)
{
  for (const OutpostReading& reading : _view.Outposts())
  {
    const OutpostReport& base = reading.report;
    if (base.region == _report.about.region)
    {
      continue;
    }
    for (const ShipReport& ship : base.fleet)
    {
      if (ship.kind == ShipKind::Guard && ship.status == ShipStatus::Docked && ship.body != _report.body)
      {
        OrderRequest order;
        order.kind = OrderKind::SendShip;
        order.recipient = base.region;
        order.ship = ship.ship;
        order.site = _report.body;
        order.errand = ShipErrand::Move;
        return order;
      }
    }
  }
  return std::nullopt;
}

[[nodiscard]] std::optional<OrderRequest> DraftCargo(const RequestReport& _report, const PlaceView& _view, const StarSystem& _system,
                                                     SimTime _now)
{
  for (const OutpostReading& reading : _view.Outposts())
  {
    const OutpostReport& base = reading.report;
    const StoreReport* materials = base.Store(Resource::Materials);
    const StoreReport* propellant = base.Store(Resource::Propellant);
    if (base.region == _report.about.region || materials == nullptr || propellant == nullptr)
    {
      continue;
    }
    for (const ShipReport& ship : base.fleet)
    {
      if (ship.kind != ShipKind::Freighter || !DockedAtItsBase(ship, base, _view))
      {
        continue;
      }
      const std::optional<Flight> flight = PlanFlight(_system, ship.body, _report.body, _now, {FREIGHTER_THRUST_MILLI_G, std::nullopt});
      if (!flight.has_value())
      {
        continue;
      }
      // The stage-B model's convoy: up to half a hold of each good, from above the reserves, and the
      // flight paid from the propellant as the server will charge it.
      const std::int64_t half = CONVOY_LOAD_UNITS * TENTHS_PER_UNIT / 2;
      const std::int64_t chargeTenths = PropellantChargeTenths(*flight, std::max(1, ShipStrengthPoints(ship.kind)));
      const std::int64_t spareMaterials = materials->amountTenths - materials->reserveTenths;
      const std::int64_t spareFuel = propellant->amountTenths - propellant->reserveTenths - chargeTenths;
      const std::int64_t materialsTenths = std::clamp<std::int64_t>(spareMaterials, 0, half);
      const std::int64_t propellantTenths = std::clamp<std::int64_t>(spareFuel, 0, half);
      if (spareFuel < 0 || materialsTenths + propellantTenths <= 0)
      {
        return std::nullopt;
      }
      OrderRequest order;
      order.kind = OrderKind::SendCargo;
      order.recipient = base.region;
      order.ship = ship.ship;
      order.site = _report.body;
      order.cargoMaterialsTenths = static_cast<std::uint32_t>(materialsTenths);
      order.cargoPropellantTenths = static_cast<std::uint32_t>(propellantTenths);
      return order;
    }
  }
  return std::nullopt;
}

} // namespace

std::optional<OrderRequest> DraftedOrderFor(const RequestReport& _report, const PlaceView& _view, const StarSystem& _system, SimTime _now)
{
  switch (_report.about.kind)
  {
  case RequestKind::Reinforcements:
    return DraftReinforcements(_report, _view);
  case RequestKind::Project:
  {
    OrderRequest order;
    order.kind = OrderKind::SetPlan;
    order.recipient = _report.about.region;
    order.plan = _report.plan;
    order.plan.project = _report.about.module;
    order.plan.projectLevel = _report.about.level;
    if (!IsValidPlan(order.plan))
    {
      return std::nullopt;
    }
    return order;
  }
  case RequestKind::Goods:
    return DraftCargo(_report, _view, _system, _now);
  case RequestKind::Found:
    break;
  }
  return std::nullopt;
}

std::optional<OrderRequest> AnswerOrderFor(const RequestReport& _report, RequestAnswer _answer)
{
  if (!AnswerFits(_report.about.kind, _answer))
  {
    return std::nullopt;
  }
  OrderRequest order;
  order.kind = OrderKind::AnswerRequest;
  order.recipient = _report.about.region;
  order.request = _report.request;
  order.answer = _answer;
  return order;
}

} // namespace CommonLogic
