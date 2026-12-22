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
    if (base.region == _report.about.region)
    {
      continue;
    }
    for (const ShipReport& ship : base.fleet)
    {
      if (ship.kind != ShipKind::Freighter || !DockedAtItsBase(ship, base, _view))
      {
        continue;
      }
      const std::optional<CargoLimits> limits = CargoLimitsFor(base, ship, _report.body, _system, _now);
      if (!limits.has_value())
      {
        continue;
      }
      // The stage-B model's convoy: up to half a hold of each good, from above the reserves, and the
      // flight paid from the propellant as the server will charge it.
      const std::int64_t half = CONVOY_LOAD_UNITS * TENTHS_PER_UNIT / 2;
      const std::int64_t materialsTenths = std::min(limits->materialsTenths, half);
      const std::int64_t propellantTenths = std::min(limits->propellantTenths, half);
      if (materialsTenths + propellantTenths <= 0)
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

std::optional<CargoLimits> CargoLimitsFor(const OutpostReport& _base, const ShipReport& _ship, BodyId _to, const StarSystem& _system,
                                          SimTime _now)
{
  const StoreReport* materials = _base.Store(Resource::Materials);
  const StoreReport* propellant = _base.Store(Resource::Propellant);
  const std::optional<Flight> flight = PlanFlight(_system, _ship.body, _to, _now, {FREIGHTER_THRUST_MILLI_G, std::nullopt});
  if (materials == nullptr || propellant == nullptr || !flight.has_value())
  {
    return std::nullopt;
  }
  const std::int64_t hold = CONVOY_LOAD_UNITS * TENTHS_PER_UNIT;
  const std::int64_t chargeTenths = PropellantChargeTenths(*flight, std::max(1, ShipStrengthPoints(_ship.kind)));
  const std::int64_t spareFuel = propellant->amountTenths - propellant->reserveTenths - chargeTenths;
  if (spareFuel < 0)
  {
    return std::nullopt; // it could not pay for its flight
  }
  return CargoLimits{std::clamp<std::int64_t>(materials->amountTenths - materials->reserveTenths, 0, hold), std::min(spareFuel, hold)};
}

std::optional<CargoLimits> CargoLimitsFor(const OrderRequest& _order, const PlaceView& _view, const StarSystem& _system, SimTime _now)
{
  for (const OutpostReading& reading : _view.Outposts())
  {
    const auto ship = std::ranges::find(reading.report.fleet, _order.ship, &ShipReport::ship);
    if (reading.report.region == _order.recipient && ship != reading.report.fleet.end())
    {
      return CargoLimitsFor(reading.report, *ship, _order.site, _system, _now);
    }
  }
  return std::nullopt;
}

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
    // The plan the seat last sent, or else the last it heard taken, and the governor's before either:
    // Send keeps every choice the seat made since the request was drafted, as Alter does (ADR-071).
    const PlaceView::PlanKnown known = _view.PlanOf(_report.about.region);
    order.plan = known.sent.value_or(known.confirmed.value_or(_report.plan));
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

RequestStanding StandingOf(const PlaceView& _view, const RequestReport& _report, SimTime _now)
{
  const GovernorRequest& about = _report.about;
  if (about.answer == RequestAnswer::Taken)
  {
    return RequestStanding::Taken;
  }
  if (about.answer == RequestAnswer::Relieved)
  {
    return RequestStanding::Relieved;
  }
  const bool timed = IsTakenUnanswered(about);
  // Another project sent to the colony since is an answer too, as its governor reads it when it lands.
  if (std::ranges::any_of(_view.Orders(),
                          [&](const OrderRecord& _record)
                          {
                            const Order& order = _record.order;
                            return (order.kind == OrderKind::AnswerRequest && order.request == _report.request) ||
                                   (timed && order.kind == OrderKind::SetPlan && order.recipient == about.region && !_record.lapsed &&
                                    order.sent < AnswerUntil(about) && _record.drafted.lands >= about.drafted &&
                                    (order.plan.project != _report.plan.project || order.plan.projectLevel != _report.plan.projectLevel));
                          }))
  {
    return RequestStanding::Answered;
  }
  return timed && _now >= AnswerUntil(about) && _now < about.raidArrives ? RequestStanding::WithGovernor : RequestStanding::Asks;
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
