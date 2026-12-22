#include "pch.h"

#include "Operation.h"

#include "LightDelay.h"
#include "SaveArchive.h"
#include "StrikePlan.h"
#include "Trip.h"
#include "Tuning.h"
#include "Universe.h"

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <span>
#include <utility>
#include <vector>

namespace GameLogic
{

using CommonLogic::Aim;
using CommonLogic::BodyId;
using CommonLogic::EndCondition;
using CommonLogic::ForceId;
using CommonLogic::OperationMoment;
using CommonLogic::SimDuration;
using CommonLogic::SimTime;
using CommonLogic::Vec2;

namespace
{

constexpr std::int64_t TENTHS = 10;

[[nodiscard]] bool Contains(std::span<const ForceId> _forces, ForceId _force) noexcept
{
  return std::ranges::find(_forces, _force) != _forces.end();
}

void SerializeOptionalHandle(NeuronCore::SaveArchive& _archive, std::optional<EventHandle>& _handle)
{
  bool present = _handle.has_value();
  _archive.Value(present);
  if (_archive.IsReading())
  {
    _handle.reset();
    if (present && _archive.IsGood())
    {
      _handle.emplace();
    }
  }
  if (_handle.has_value())
  {
    _handle->Serialize(_archive);
  }
}

} // namespace

std::optional<CommonLogic::OperationPreview> Operation::Preview(const Universe& _universe, CommonLogic::SeatId _seat,
                                                                const CommonLogic::OrderRequest& _request)
{
  const World& world = _universe.m_world;
  const CommonLogic::StarSystem& system = world.System();
  const CommonLogic::OperationPlan& plan = _request.operation;
  if (_request.kind != CommonLogic::OrderKind::Operation || !CommonLogic::IsThrustChoice(plan.thrustMilliG) || !plan.HasValidProfile() ||
      plan.target.index >= system.BodyCount())
  {
    return std::nullopt;
  }
  const std::optional<CommonLogic::OrderMoments> moments = world.Draft(_seat, _request, _universe.m_now, _universe.m_delayScaleHundredths);
  if (!moments.has_value())
  {
    return std::nullopt;
  }
  const CommonLogic::PlaceId seatPlace = world.SeatPlace(_seat);
  const Place& recipient = world.PlaceAt(_request.recipient);
  const CommonLogic::EmpireId empire = recipient.empire;

  struct Mark
  {
    OperationMoment moment;
    SimTime at;
    Vec2 fromMeters;
  };
  std::vector<Mark> marks;
  const auto bodyAt = [&](BodyId _body, SimTime _at) { return system.BodyPositionAt(_body, _at.InSeconds()); };
  const auto ownSettlement = [&](BodyId _body)
  {
    const std::optional<SettlementId> settlement = world.SettlementAtBody(_body);
    return settlement.has_value() && world.SettlementAt(*settlement).empire == empire;
  };
  CommonLogic::OperationPreview preview;

  // Where the seat is when each word reaches it: where it knows itself to be, or, aboard the force
  // the operation flies, on the operation's own plan.
  std::optional<BodyId> seatOrigin;
  std::optional<CommonLogic::Flight> seatOutbound;
  std::optional<CommonLogic::Flight> seatReturn;
  const auto seatAt = [&](double _timeSeconds)
  {
    if (seatReturn.has_value() && _timeSeconds >= seatReturn->departure.InSeconds())
    {
      return CommonLogic::ForcePositionAt(system, seatReturn->from, seatReturn, _timeSeconds);
    }
    if (seatOutbound.has_value() && seatOrigin.has_value() && _timeSeconds >= seatOutbound->departure.InSeconds())
    {
      return CommonLogic::ForcePositionAt(system, *seatOrigin, seatOutbound, _timeSeconds);
    }
    return world.PlacePositionAt(seatPlace, _timeSeconds);
  };

  if (plan.aim == Aim::Found)
  {
    // The seat knows its own settlements: a site that holds one cannot be founded.
    const BodyId origin = recipient.body;
    const std::optional<CommonLogic::Flight> flight =
      CommonLogic::PlanFlight(system, origin, plan.target, moments->lands, {plan.thrustMilliG, std::nullopt});
    if (world.SettlementAtBody(plan.target).has_value() || !flight.has_value())
    {
      return std::nullopt;
    }
    const SimTime turns = CommonLogic::TurnsRoundAt(*flight);
    const SimTime founded = flight->arrival + SimDuration::Days(CommonLogic::FOUND_BUILD_DAYS);
    marks = {{OperationMoment::Leaves, moments->lands, bodyAt(origin, moments->lands)},
             {OperationMoment::TurnsRound, turns, CommonLogic::FlightPositionAt(system, *flight, turns.InSeconds())},
             {OperationMoment::Arrives, flight->arrival, bodyAt(plan.target, flight->arrival)},
             {OperationMoment::Acts, founded, bodyAt(plan.target, founded)}};
    preview.materialsTenths = CommonLogic::FOUND_COST_MATERIALS * TENTHS;
  }
  else
  {
    const std::optional<ForceId> force = recipient.aboard;
    std::int32_t strengthPoints = 0;
    BodyId origin;
    SimTime departure = moments->lands;
    if (plan.FliesTogether())
    {
      // A base's ships together are where the seat's last report of the base has them: every one a
      // guard ship docked at the base as the order lands, when they leave.
      const CommonLogic::OutpostReading* base = world.PlaceAt(seatPlace).view.FindOutpost(_request.outpost);
      if (!plan.HasValidShips() || base == nullptr || base->report.region != _request.recipient)
      {
        return std::nullopt;
      }
      for (const std::uint32_t ship : plan.ships)
      {
        const auto known = std::ranges::find(base->report.fleet, ship, &CommonLogic::ShipReport::ship);
        if (known == base->report.fleet.end() || !CommonLogic::CanStrikeFrom(*known, base->report.body, departure))
        {
          return std::nullopt;
        }
        strengthPoints += CommonLogic::ShipStrengthPoints(known->kind);
      }
      origin = base->report.body;
    }
    else
    {
      // The force is where the seat last heard it was, on the plan it last heard of. One still on its
      // way leaves once it is there.
      if (!force.has_value())
      {
        return std::nullopt;
      }
      const CommonLogic::ForceReading* reading = world.PlaceAt(seatPlace).view.FindForce(*force);
      if (reading == nullptr || reading->report.strengthPoints <= 0)
      {
        return std::nullopt;
      }
      strengthPoints = reading->report.strengthPoints;
      origin = reading->report.body;
      if (const std::optional<CommonLogic::FlightPlan>& believed = reading->report.flight; believed.has_value())
      {
        const std::optional<CommonLogic::Flight> flight =
          CommonLogic::PlanFlight(system, origin, believed->to, believed->departure, believed->profile);
        if (!flight.has_value())
        {
          return std::nullopt;
        }
        origin = believed->to;
        departure = std::max(departure, flight->arrival);
      }
    }

    BodyId target = plan.target;
    CommonLogic::FlightProfile profile = plan.Profile();
    switch (plan.aim)
    {
    case Aim::Escort:
    {
      if (plan.convoy >= _universe.m_convoys.size())
      {
        return std::nullopt;
      }
      const Convoy& convoy = _universe.m_convoys[plan.convoy];
      if (convoy.empire != empire || convoy.state != ConvoyState::Waiting || convoy.from != origin || convoy.departure < departure)
      {
        return std::nullopt;
      }
      target = convoy.to;
      profile.thrustMilliG = convoy.thrustMilliG;
      departure = convoy.departure;
      break;
    }
    case Aim::Reinforce:
      if (!ownSettlement(target))
      {
        return std::nullopt;
      }
      break;
    case Aim::MoveTheSeat:
      if (!ownSettlement(target) || !force.has_value() || world.PlaceAt(seatPlace).aboard != force)
      {
        return std::nullopt;
      }
      break;
    case Aim::Strike:
      if (ownSettlement(target))
      {
        return std::nullopt;
      }
      break;
    case Aim::Scout:
    case Aim::Found:
      break;
    }
    if (origin == target)
    {
      return std::nullopt;
    }
    const std::optional<CommonLogic::Flight> flight = CommonLogic::PlanFlight(system, origin, target, departure, profile);
    if (!flight.has_value())
    {
      return std::nullopt;
    }
    preview.propellantTenths = CommonLogic::OperationChargeTenths(*flight, strengthPoints, plan.Returns());

    if (plan.aim == Aim::Scout)
    {
      // Out past the target and home again, on the trip it will fly (D415).
      const std::optional<CommonLogic::Trip> trip = CommonLogic::PlanScoutTrip(system, origin, target, departure, plan.thrustMilliG);
      if (!trip.has_value())
      {
        return std::nullopt;
      }
      marks = {{OperationMoment::Leaves, departure, bodyAt(origin, departure)},
               {OperationMoment::Acts, trip->passes, bodyAt(target, trip->passes)},
               {OperationMoment::Returns, trip->lands, bodyAt(origin, trip->lands)}};
    }
    else
    {
      const SimTime turns = CommonLogic::TurnsRoundAt(*flight);
      marks = {{OperationMoment::Leaves, departure, bodyAt(origin, departure)},
               {OperationMoment::TurnsRound, turns, CommonLogic::FlightPositionAt(system, *flight, turns.InSeconds())},
               {OperationMoment::Arrives, flight->arrival, bodyAt(target, flight->arrival)}};
      if (plan.aim == Aim::Strike)
      {
        marks.push_back({OperationMoment::Acts, flight->arrival, bodyAt(target, flight->arrival)});
      }
      if (plan.end == EndCondition::ReturnByDate)
      {
        const std::optional<CommonLogic::Flight> home =
          CommonLogic::PlanReturn(system, target, origin, flight->arrival, plan.returnBy, profile);
        if (!home.has_value())
        {
          return std::nullopt;
        }
        marks.push_back({OperationMoment::Returns, home->arrival, bodyAt(origin, home->arrival)});
        seatReturn = home;
      }
      if (force.has_value() && world.PlaceAt(seatPlace).aboard == force)
      {
        seatOrigin = origin;
        seatOutbound = flight;
      }
      else
      {
        seatReturn.reset();
      }
    }
  }

  for (const Mark& mark : marks)
  {
    const SimTime due = CommonLogic::ArrivalAtReceiver(mark.fromMeters, mark.at, seatAt, _universe.m_delayScaleHundredths).arrival;
    preview.expected.push_back({mark.moment, mark.at, due, std::nullopt, false});
  }
  return preview;
}

std::optional<Operation> Operation::Begin(Universe& _universe, const CommonLogic::Order& _order, std::uint32_t _index)
{
  World& world = _universe.m_world;
  const CommonLogic::StarSystem& system = world.System();
  const SimTime now = _universe.m_now;
  const std::int32_t delay = _universe.m_delayScaleHundredths;

  Operation operation;
  operation.m_order = _order.id;
  operation.m_index = _index;
  operation.m_seat = _order.seat;
  operation.m_commander = _order.recipient;
  operation.m_plan = _order.operation;
  CommonLogic::OperationPlan& plan = operation.m_plan;
  const Place& commander = world.PlaceAt(_order.recipient);
  const CommonLogic::EmpireId empire = commander.empire;
  const auto lapse = [&]
  {
    world.ReportResult(_order.recipient, _order, true, now, delay, _universe.m_queue);
    return std::nullopt;
  };
  if (plan.FliesTogether())
  {
    return BeginTogether(_universe, _order, _index);
  }
  if (!CommonLogic::IsThrustChoice(plan.thrustMilliG) || plan.target.index >= system.BodyCount())
  {
    return lapse();
  }

  if (plan.aim == Aim::Found)
  {
    // The governor pays from its region's materials above their reserve, and the outpost will feed
    // its propellant.
    const std::optional<std::uint32_t> materials = _universe.StoreNear(empire, commander.body, CommonLogic::Resource::Materials);
    const std::optional<std::uint32_t> propellant = _universe.StoreNear(empire, commander.body, CommonLogic::Resource::Propellant);
    const std::int64_t price = CommonLogic::FOUND_COST_MATERIALS * TENTHS;
    const std::optional<CommonLogic::Flight> flight =
      CommonLogic::PlanFlight(system, commander.body, plan.target, now, {plan.thrustMilliG, std::nullopt});
    if (commander.kind != PlaceKind::Region || world.SettlementAtBody(plan.target).has_value() || !materials.has_value() ||
        !propellant.has_value() || !_universe.CanPayAboveReserve(*materials, price) || !flight.has_value())
    {
      return lapse();
    }
    world.ReportResult(_order.recipient, _order, false, now, delay, _universe.m_queue);
    _universe.Deliver(*materials, -price);
    operation.m_origin = commander.body;
    operation.m_phase = OperationPhase::Outbound;
    operation.m_legDeparture = now;
    operation.m_legArrival = flight->arrival;
    operation.Report(_universe, OperationMoment::Leaves, plan.target, system.BodyPositionAt(commander.body, now.InSeconds()), false, false);
    operation.Schedule(_universe, CommonLogic::TurnsRoundAt(*flight), OperationStep::TurnsRound);
    return operation;
  }

  if (commander.kind != PlaceKind::Command || !commander.aboard.has_value())
  {
    return lapse();
  }
  const ForceId force = *commander.aboard;
  operation.m_force = force;
  const GameLogic::Force& truth = world.ForceAt(force);
  const auto ownSettlement = [&](BodyId _body)
  {
    const std::optional<SettlementId> settlement = world.SettlementAtBody(_body);
    return settlement.has_value() && world.SettlementAt(*settlement).empire == empire;
  };

  // Where it leaves from: where it is docked, or where the flight it is on ends.
  const std::optional<BodyId> docked = world.DockedAt(force, now);
  const bool onItsWay = !docked.has_value() && truth.flight.has_value() && truth.flight->arrival > now &&
                        !truth.scoutingUntil.has_value() && !truth.shadowing.has_value();
  if (truth.strengthPoints <= 0 || (!docked.has_value() && !onItsWay))
  {
    return lapse();
  }
  operation.m_origin = docked.has_value() ? *docked : truth.flight->to;

  bool valid = true;
  switch (plan.aim)
  {
  case Aim::Escort:
    // An empire that keeps a research record escorts once Convoy escort is researched (D149, D340).
    if (plan.convoy >= _universe.m_convoys.size() ||
        (_universe.ResearchOf(empire) != nullptr && !_universe.IsUnlocked(empire, CommonLogic::ResearchItem::ConvoyEscort)))
    {
      valid = false;
      break;
    }
    plan.target = _universe.m_convoys[plan.convoy].to;
    valid = _universe.m_convoys[plan.convoy].empire == empire && _universe.m_convoys[plan.convoy].state == ConvoyState::Waiting &&
            _universe.m_convoys[plan.convoy].from == operation.m_origin;
    break;
  case Aim::Reinforce:
    valid = ownSettlement(plan.target);
    break;
  case Aim::MoveTheSeat:
    valid = false;
    for (std::size_t seat = 0; seat < world.SeatCount(); ++seat)
    {
      const CommonLogic::PlaceId place = world.SeatPlace(CommonLogic::SeatId{static_cast<std::uint16_t>(seat)});
      valid = valid || (ownSettlement(plan.target) && world.PlaceAt(place).aboard == force);
    }
    break;
  case Aim::Strike:
    valid = !ownSettlement(plan.target);
    break;
  case Aim::Scout:
  case Aim::Found:
    break;
  }
  if (!valid || operation.m_origin == plan.target)
  {
    return lapse();
  }
  world.ReportResult(_order.recipient, _order, false, now, delay, _universe.m_queue);

  // A force carries one operation: a new one replaces the one it had.
  for (Operation& other : _universe.m_operations)
  {
    if (other.m_force == force && other.m_phase != OperationPhase::Ended)
    {
      other.Supersede(_universe);
    }
    other.Release(_universe, force);
  }

  if (plan.aim == Aim::Escort)
  {
    operation.m_phase = OperationPhase::Waiting; // it leaves with its convoy
  }
  else if (docked.has_value())
  {
    operation.Depart(_universe);
  }
  else
  {
    operation.m_phase = OperationPhase::Waiting;
    operation.Schedule(_universe, truth.flight->arrival, OperationStep::Leaves);
  }
  return operation;
}

std::optional<Operation> Operation::BeginTogether(Universe& _universe, const CommonLogic::Order& _order, std::uint32_t _index)
{
  using CommonLogic::SendRefusal;
  World& world = _universe.m_world;
  const CommonLogic::StarSystem& system = world.System();
  const SimTime now = _universe.m_now;
  const std::int32_t delay = _universe.m_delayScaleHundredths;

  Operation operation;
  operation.m_order = _order.id;
  operation.m_index = _index;
  operation.m_seat = _order.seat;
  operation.m_commander = _order.recipient;
  operation.m_plan = _order.operation;
  const CommonLogic::OperationPlan& plan = operation.m_plan;
  const Place& governor = world.PlaceAt(_order.recipient);
  const auto refuse = [&](SendRefusal _why)
  {
    world.ReportResult(_order.recipient, _order, true, now, delay, _universe.m_queue, std::nullopt, std::nullopt, _why);
    return std::nullopt;
  };

  // Every ship is a guard ship of the order's base, alive and docked there: nobody leaves alone.
  if (!plan.HasValidShips() || !plan.HasValidProfile() || governor.kind != PlaceKind::Region ||
      _order.outpost >= _universe.m_outposts.size() || _universe.RegionOf(_universe.m_outposts[_order.outpost]) != _order.recipient)
  {
    return refuse(SendRefusal::NoSuchShip);
  }
  const BodyId base = world.SettlementAt(_universe.m_outposts[_order.outpost].SettlementOf()).body;
  std::vector<ForceId> forces;
  std::int32_t strengthPoints = 0;
  for (const std::uint32_t index : plan.ships)
  {
    if (index >= _universe.m_ships.size() || _universe.m_ships[index].outpost != _order.outpost || _universe.IsShipLost(index))
    {
      return refuse(SendRefusal::NoSuchShip);
    }
    const Ship& ship = _universe.m_ships[index];
    if (ship.kind != CommonLogic::ShipKind::Guard || !ship.force.has_value())
    {
      return refuse(SendRefusal::WrongKind);
    }
    if (world.DockedAt(*ship.force, now) != base)
    {
      return refuse(SendRefusal::NotDocked);
    }
    forces.push_back(*ship.force);
    strengthPoints += world.ForceAt(*ship.force).strengthPoints;
  }
  if (plan.target.index >= system.BodyCount())
  {
    return refuse(SendRefusal::NoSuchBody);
  }
  if (plan.target == base)
  {
    return refuse(SendRefusal::AlreadyThere);
  }
  if (const std::optional<SettlementId> settled = world.SettlementAtBody(plan.target);
      settled.has_value() && world.SettlementAt(*settled).empire == governor.empire)
  {
    return refuse(SendRefusal::Settled); // a strike goes to a place that is not its own
  }
  // The same drives as a ship sent alone needs (D425).
  if (const std::optional<CommonLogic::ResearchItem> drive = CommonLogic::DriveNeededFor(CommonLogic::ShipKind::Guard, plan.thrustMilliG);
      drive.has_value() && !_universe.IsUnlocked(governor.empire, *drive))
  {
    return refuse(SendRefusal::DriveNeeded);
  }
  if (plan.runsDark && !_universe.IsUnlocked(governor.empire, CommonLogic::ResearchItem::RunningDark))
  {
    return refuse(SendRefusal::DriveNeeded);
  }
  const CommonLogic::FlightProfile profile = plan.Profile();
  const std::optional<CommonLogic::Flight> flight =
    CommonLogic::IsThrustChoice(plan.thrustMilliG) ? CommonLogic::PlanFlight(system, base, plan.target, now, profile) : std::nullopt;
  if (!flight.has_value())
  {
    return refuse(SendRefusal::NoFlight);
  }
  // Both legs for one that comes back, over the strength of them all, from what the base's region
  // holds above its reserve, as a ship sent is paid.
  const CommonLogic::ModuleCost charge{0, CommonLogic::OperationChargeTenths(*flight, strengthPoints, plan.Returns())};
  const SimTime arrival = flight->arrival;
  const SimTime turnsRound = CommonLogic::TurnsRoundAt(*flight);
  if (!_universe.CanPayAboveReserves(_order.recipient, charge))
  {
    return refuse(SendRefusal::GoodsShort);
  }
  world.ReportResult(_order.recipient, _order, false, now, delay, _universe.m_queue);

  // A force carries one operation: this one replaces what each ship had.
  for (const ForceId force : forces)
  {
    for (Operation& other : _universe.m_operations)
    {
      if (other.m_force == force && other.m_phase != OperationPhase::Ended)
      {
        other.Supersede(_universe);
      }
      other.Release(_universe, force);
    }
  }

  // They leave at the same moment on the same flight.
  for (const ForceId force : forces)
  {
    static_cast<void>(world.Dispatch(force, plan.target, profile, now, delay, _universe.m_queue));
    world.SetOperationOdds(force, plan.odds);
  }
  _universe.Exchange(_order.recipient, charge, {});
  operation.m_origin = base;
  operation.m_legDeparture = now;
  operation.m_legArrival = arrival;
  operation.m_phase = OperationPhase::Outbound;
  operation.Schedule(_universe, turnsRound, OperationStep::TurnsRound);
  operation.Report(_universe, OperationMoment::Leaves, plan.target, system.BodyPositionAt(base, now.InSeconds()), false, false);
  _universe.ReportOutposts(_order.recipient); // the base's ships left (ADR-034)
  return operation;
}

std::vector<ForceId> Operation::Members(const Universe& _universe) const
{
  const World& world = _universe.m_world;
  std::vector<ForceId> members;
  if (m_force.has_value() && world.ForceAt(*m_force).strengthPoints > 0)
  {
    members.push_back(*m_force);
  }
  for (const std::uint32_t ship : m_plan.ships)
  {
    if (ship >= _universe.m_ships.size())
    {
      continue;
    }
    const std::optional<ForceId>& force = _universe.m_ships[ship].force;
    if (force.has_value() && world.ForceAt(*force).strengthPoints > 0)
    {
      members.push_back(*force);
    }
  }
  return members;
}

bool Operation::Flies(const Universe& _universe, ForceId _force) const
{
  return m_force == _force || std::ranges::any_of(m_plan.ships, [&](std::uint32_t _ship)
                                                  { return _ship < _universe.m_ships.size() && _universe.m_ships[_ship].force == _force; });
}

bool Operation::HasLanded(const Universe& _universe, ForceId _force, SimTime _arrival) const
{
  return m_plan.FliesTogether() && _arrival == m_legArrival && m_phase != OperationPhase::Outbound &&
         m_phase != OperationPhase::Returning && Flies(_universe, _force);
}

void Operation::Release(Universe& _universe, ForceId _force)
{
  if (!m_plan.FliesTogether() || m_phase == OperationPhase::Ended || !Flies(_universe, _force))
  {
    return;
  }
  const std::vector<ForceId> members = Members(_universe);
  if (std::ranges::all_of(members, [&](ForceId _member) { return _member == _force; }))
  {
    End(_universe); // it was the last
    return;
  }
  _universe.m_world.SetOperationOdds(_force, std::nullopt);
  std::erase_if(m_plan.ships, [&](std::uint32_t _ship) { return _universe.m_ships[_ship].force == _force; });
}

CommonLogic::FlightProfile Operation::Profile(const Universe& _universe) const
{
  if (m_plan.aim == Aim::Escort && m_plan.convoy < _universe.m_convoys.size())
  {
    return {_universe.m_convoys[m_plan.convoy].thrustMilliG, std::nullopt};
  }
  return m_plan.Profile();
}

std::optional<CommonLogic::Flight> Operation::ShipFlight(const Universe& _universe) const
{
  return CommonLogic::PlanFlight(_universe.m_world.System(), m_origin, m_plan.target, m_legDeparture, Profile(_universe));
}

void Operation::Depart(Universe& _universe)
{
  World& world = _universe.m_world;
  const CommonLogic::StarSystem& system = world.System();
  const SimTime now = _universe.m_now;
  const std::optional<BodyId> docked = m_force.has_value() ? world.DockedAt(*m_force, now) : std::nullopt;
  if (!m_force.has_value() || !docked.has_value())
  {
    TakenByTheEngine(_universe, OperationMoment::Leaves); // destroyed, or taken elsewhere on its way
    return;
  }
  const ForceId force = *m_force;
  m_origin = *docked;
  const Vec2 here = system.BodyPositionAt(m_origin, now.InSeconds());
  if (m_plan.aim == Aim::Escort && (m_plan.convoy >= _universe.m_convoys.size() || _universe.m_convoys[m_plan.convoy].from != m_origin))
  {
    Fail(_universe, OperationMoment::Leaves, m_plan.target, here);
    return;
  }

  // It pays both legs as it leaves, if it is to come back, from the store of the region it leaves.
  const CommonLogic::FlightProfile profile = Profile(_universe);
  const std::optional<CommonLogic::Flight> flight = CommonLogic::PlanFlight(system, m_origin, m_plan.target, now, profile);
  const std::optional<CommonLogic::Trip> trip =
    m_plan.aim == Aim::Scout ? CommonLogic::PlanScoutTrip(system, m_origin, m_plan.target, now, profile.thrustMilliG) : std::nullopt;
  if (m_origin == m_plan.target || !flight.has_value() || (m_plan.aim == Aim::Scout && !trip.has_value()))
  {
    Fail(_universe, OperationMoment::Leaves, m_plan.target, here);
    return;
  }
  const GameLogic::Force& truth = world.ForceAt(force);
  const std::int64_t charge = CommonLogic::OperationChargeTenths(*flight, truth.strengthPoints, m_plan.Returns());
  const std::optional<std::uint32_t> store = _universe.StoreNear(truth.empire, m_origin, CommonLogic::Resource::Propellant);
  if (store.has_value() && _universe.PoolAmountTenths(*store) < charge)
  {
    Fail(_universe, OperationMoment::Leaves, m_plan.target, here);
    return;
  }

  m_legDeparture = now;
  if (trip.has_value()) // a scout, back when its trip lands (D415)
  {
    if (!world.SendScout(force, *trip, now, _universe.m_delayScaleHundredths, _universe.m_queue))
    {
      Fail(_universe, OperationMoment::Leaves, m_plan.target, here);
      return;
    }
    m_legArrival = trip->lands;
    m_phase = OperationPhase::Away;
    Schedule(_universe, trip->passes, OperationStep::Passes);
  }
  else
  {
    if (!world.Dispatch(force, m_plan.target, profile, now, _universe.m_delayScaleHundredths, _universe.m_queue))
    {
      Fail(_universe, OperationMoment::Leaves, m_plan.target, here);
      return;
    }
    m_legArrival = flight->arrival;
    m_phase = OperationPhase::Outbound;
    Schedule(_universe, CommonLogic::TurnsRoundAt(*flight), OperationStep::TurnsRound);
  }
  if (store.has_value())
  {
    _universe.Deliver(*store, -charge);
  }
  world.SetOperationOdds(force, m_plan.odds);
  Report(_universe, OperationMoment::Leaves, m_plan.target, here, false, false);
}

void Operation::Step(Universe& _universe, OperationStep _step, EventHandle _handle)
{
  if (m_step != _handle)
  {
    return;
  }
  m_step.reset();

  World& world = _universe.m_world;
  const CommonLogic::StarSystem& system = world.System();
  const SimTime now = _universe.m_now;
  const auto at = [&](BodyId _body) { return system.BodyPositionAt(_body, now.InSeconds()); };
  const CommonLogic::EmpireId empire = world.PlaceAt(m_commander).empire;

  switch (_step)
  {
  case OperationStep::Leaves:
    if (m_phase == OperationPhase::Waiting)
    {
      Depart(_universe);
    }
    return;
  case OperationStep::TurnsRound:
    if (m_plan.aim == Aim::Found)
    {
      if (const std::optional<CommonLogic::Flight> ship = ShipFlight(_universe); ship.has_value())
      {
        Report(_universe, OperationMoment::TurnsRound, m_plan.target, CommonLogic::FlightPositionAt(system, *ship, now.InSeconds()), false,
               false);
        Schedule(_universe, ship->arrival, OperationStep::ShipArrives);
      }
      return;
    }
    if (const std::vector<ForceId> members = Members(_universe); !members.empty())
    {
      // The ships of a strike flown together are on one flight: the first that is left speaks for them.
      const std::optional<CommonLogic::Flight>& flight = world.ForceAt(members.front()).flight;
      if (m_phase == OperationPhase::Outbound && flight.has_value() && flight->arrival == m_legArrival && flight->to == m_plan.target)
      {
        Report(_universe, OperationMoment::TurnsRound, m_plan.target, CommonLogic::FlightPositionAt(system, *flight, now.InSeconds()),
               false, false);
      }
    }
    return;
  case OperationStep::ShipArrives:
    // A founding ship is met only where it arrives, as a convoy is.
    if (!world.HostilesAt(m_plan.target, empire, now).empty())
    {
      Fail(_universe, OperationMoment::Arrives, m_plan.target, at(m_plan.target));
      return;
    }
    Report(_universe, OperationMoment::Arrives, m_plan.target, at(m_plan.target), false, false);
    m_phase = OperationPhase::There;
    Schedule(_universe, now + SimDuration::Days(CommonLogic::FOUND_BUILD_DAYS), OperationStep::Founded);
    return;
  case OperationStep::Founded:
  {
    const std::optional<std::uint32_t> propellant =
      _universe.StoreNear(empire, world.PlaceAt(m_commander).body, CommonLogic::Resource::Propellant);
    std::optional<SettlementId> founded;
    if (propellant.has_value() && world.HostilesAt(m_plan.target, empire, now).empty())
    {
      founded = _universe.AddSettlement(empire, m_plan.target, m_commander, CommonLogic::SettlementKind::Outpost,
                                        {{*propellant, CommonLogic::FOUNDED_OUTPOST_PROPELLANT_PER_DAY * TENTHS}});
    }
    if (!founded.has_value())
    {
      Fail(_universe, OperationMoment::Acts, m_plan.target, at(m_plan.target));
      return;
    }
    Report(_universe, OperationMoment::Acts, m_plan.target, at(m_plan.target), false, false);
    End(_universe);
    return;
  }
  case OperationStep::Passes:
    Report(_universe, OperationMoment::Acts, m_plan.target, at(m_plan.target), false, false, world.LookAt(m_plan.target, empire, now));
    Schedule(_universe, m_legArrival, OperationStep::ScoutBack);
    return;
  case OperationStep::ScoutBack:
    if (!m_force.has_value())
    {
      End(_universe);
      return;
    }
    world.ScoutReturns(*m_force, now, _universe.m_delayScaleHundredths, _universe.m_queue, _universe.m_random);
    if (world.ForceAt(*m_force).strengthPoints > 0)
    {
      Report(_universe, OperationMoment::Returns, m_origin, at(m_origin), false, false);
    }
    End(_universe);
    return;
  case OperationStep::ReturnLeaves:
    GoHome(_universe);
    return;
  case OperationStep::SilentAtLanding:
  case OperationStep::SilentThere:
  case OperationStep::SilentAtHome:
  {
    CommonLogic::OperationReport report;
    report.order = m_order;
    report.moment = _step == OperationStep::SilentAtLanding ? OperationMoment::Arrives
                    : _step == OperationStep::SilentThere   ? OperationMoment::Acts
                                                            : OperationMoment::Returns;
    report.at = now;
    report.body = m_plan.target;
    report.failed = true;
    report.lost = true;
    const Vec2 region = at(world.PlaceAt(m_commander).body);
    world.Tell(m_commander, region, m_seat, report, now, _universe.m_delayScaleHundredths, _universe.m_queue);
    SendShips(_universe, region);
    return;
  }
  }
}

void Operation::Arrived(Universe& _universe, SimTime _arrival, std::span<const ForceId> _engaged, std::span<const Clash> _clashes)
{
  if ((m_phase != OperationPhase::Outbound && m_phase != OperationPhase::Returning) || (!m_force.has_value() && !m_plan.FliesTogether()) ||
      _arrival != m_legArrival)
  {
    return;
  }
  World& world = _universe.m_world;
  const SimTime now = _universe.m_now;
  const CommonLogic::StarSystem& system = world.System();
  // The ships of a strike flown together land at one moment: the first to arrive is here for them
  // all, and those that are left carry on.
  const std::vector<ForceId> members = Members(_universe);
  if (members.empty())
  {
    // Destroyed where it arrived: no word comes, and the seat reads the silence.
    FallSilent(_universe, m_phase == OperationPhase::Returning ? OperationStep::SilentAtHome : OperationStep::SilentAtLanding);
    return;
  }
  const bool fought = std::ranges::any_of(members, [&](ForceId _member) { return Contains(_engaged, _member); });
  if (m_phase == OperationPhase::Returning)
  {
    Report(_universe, OperationMoment::Returns, m_origin, system.BodyPositionAt(m_origin, now.InSeconds()), fought, false);
    End(_universe);
    return;
  }

  const Vec2 there = system.BodyPositionAt(m_plan.target, now.InSeconds());
  Report(_universe, OperationMoment::Arrives, m_plan.target, there, fought, false);
  if (m_plan.aim == Aim::Strike)
  {
    Report(_universe, OperationMoment::Acts, m_plan.target, there, fought, false, {}, BattleIn(_universe, _clashes));
  }
  if (std::ranges::any_of(members, [&](ForceId _member) { return world.DockedAt(_member, now) != m_plan.target; }))
  {
    // It fell back or withdrew, and is the engine's now: it will not come back as it was sent, or
    // could not stay.
    TakenByTheEngine(_universe, m_plan.Returns() ? OperationMoment::Returns : OperationMoment::Acts);
    return;
  }
  m_phase = OperationPhase::There;
  if (m_plan.end == EndCondition::ReturnByDate)
  {
    const std::optional<CommonLogic::Flight> home =
      CommonLogic::PlanReturn(system, m_plan.target, m_origin, now, m_plan.returnBy, Profile(_universe));
    if (home.has_value())
    {
      Schedule(_universe, home->departure, OperationStep::ReturnLeaves);
    }
  }
}

void Operation::Engagements(Universe& _universe, std::span<const ForceId> _engaged, std::span<const Clash> _clashes)
{
  if (m_phase == OperationPhase::There && m_plan.FliesTogether() && Members(_universe).empty())
  {
    FallSilent(_universe, OperationStep::SilentThere);
    return;
  }
  if (m_phase != OperationPhase::There ||
      std::ranges::none_of(Members(_universe), [&](ForceId _member) { return Contains(_engaged, _member); }))
  {
    return;
  }
  m_engaged = true;
  if (m_plan.FliesTogether() && m_legArrival != _universe.m_now)
  {
    // The raiders came to ships that were there already: this fight is no part of their landing's word.
    const std::vector<ForceId> members = Members(_universe);
    const Vec2 there = _universe.m_world.System().BodyPositionAt(m_plan.target, _universe.m_now.InSeconds());
    const std::optional<CommonLogic::BattleReport> battle = BattleIn(_universe, _clashes);
    Report(_universe, OperationMoment::Acts, m_plan.target, there, battle.has_value() && battle->fought, false, {}, battle);
    if (std::ranges::any_of(members,
                            [&](ForceId _member) { return _universe.m_world.DockedAt(_member, _universe.m_now) != m_plan.target; }))
    {
      TakenByTheEngine(_universe, OperationMoment::Returns); // thrown back, or they refused battle
      return;
    }
  }
  if (m_plan.end == EndCondition::ReturnAfterEngagement)
  {
    GoHome(_universe);
  }
}

void Operation::ConvoyLeaves(Universe& _universe, bool _convoyLeft)
{
  if (m_phase != OperationPhase::Waiting || m_plan.aim != Aim::Escort)
  {
    return;
  }
  if (!_convoyLeft)
  {
    Fail(_universe, OperationMoment::Leaves, m_plan.target,
         _universe.m_world.System().BodyPositionAt(m_origin, _universe.m_now.InSeconds()));
    return;
  }
  Depart(_universe);
}

void Operation::GoHome(Universe& _universe)
{
  World& world = _universe.m_world;
  const SimTime now = _universe.m_now;
  if (m_step.has_value())
  {
    static_cast<void>(_universe.m_queue.Cancel(*m_step));
    m_step.reset();
  }
  const std::vector<ForceId> members = Members(_universe);
  if (members.empty() || std::ranges::any_of(members, [&](ForceId _member) { return world.DockedAt(_member, now) != m_plan.target; }) ||
      !std::ranges::all_of(
        members, [&](ForceId _member)
        { return world.Dispatch(_member, m_origin, Profile(_universe), now, _universe.m_delayScaleHundredths, _universe.m_queue); }))
  {
    TakenByTheEngine(_universe, OperationMoment::Returns); // it is no longer where it was sent: the engine moved it
    return;
  }
  const std::optional<CommonLogic::Flight>& home = world.ForceAt(members.front()).flight;
  m_legDeparture = now;
  m_legArrival = home.has_value() ? home->arrival : now;
  m_phase = OperationPhase::Returning;
  TellShips(_universe, world.System().BodyPositionAt(m_plan.target, now.InSeconds())); // they are on their way home
}

void Operation::Supersede(Universe& _universe)
{
  End(_universe);
}

void Operation::Report(Universe& _universe, OperationMoment _moment, BodyId _body, Vec2 _fromMeters, bool _fought, bool _failed,
                       std::vector<CommonLogic::Identification> _seen, std::optional<CommonLogic::BattleReport> _battle)
{
  World& world = _universe.m_world;
  CommonLogic::OperationReport report;
  report.order = m_order;
  report.moment = _moment;
  report.at = _universe.m_now;
  report.body = _body;
  if (m_force.has_value())
  {
    report.force = world.ForceReportOf(*m_force);
  }
  else if (const std::vector<ForceId> members = Members(_universe); !members.empty())
  {
    // The ships of a strike flown together report as one: the first that is left, with the strength
    // of them all.
    report.force = world.ForceReportOf(members.front());
    report.force->strengthPoints = world.StrengthOf(members);
  }
  report.fought = _fought;
  report.failed = _failed;
  report.seen = std::move(_seen);
  report.battle = _battle;
  world.Tell(m_commander, _fromMeters, m_seat, report, _universe.m_now, _universe.m_delayScaleHundredths, _universe.m_queue);
  TellShips(_universe, _fromMeters);
}

void Operation::TellShips(Universe& _universe, Vec2 _fromMeters)
{
  if (!m_plan.FliesTogether() || Members(_universe).empty())
  {
    return; // with none left, no word comes
  }
  SendShips(_universe, _fromMeters);
}

void Operation::SendShips(Universe& _universe, Vec2 _fromMeters)
{
  World& world = _universe.m_world;
  CommonLogic::DetailReport report;
  report.order = m_order;
  report.asOf = _universe.m_now;
  for (const std::uint32_t ship : m_plan.ships)
  {
    if (const std::optional<ForceId>& force = _universe.m_ships.at(ship).force; force.has_value())
    {
      report.forces.push_back(world.ForceReportOf(*force));
    }
  }
  world.Tell(m_commander, _fromMeters, m_seat, report, _universe.m_now, _universe.m_delayScaleHundredths, _universe.m_queue);
}

std::optional<CommonLogic::BattleReport> Operation::BattleIn(const Universe& _universe, std::span<const Clash> _clashes) const
{
  std::optional<CommonLogic::BattleReport> battle;
  for (const Clash& clash : _clashes)
  {
    const auto mine = [&](ForceId _force) { return Flies(_universe, _force); };
    const bool first = std::ranges::any_of(clash.first, mine);
    if (!first && std::ranges::none_of(clash.second, mine))
    {
      continue;
    }
    // Against more than one enemy in turn: the sums of theirs, and its own from the first to the last.
    if (!battle.has_value())
    {
      battle.emplace().ownPoints = first ? clash.firstPoints : clash.secondPoints;
    }
    battle->ownLeft = first ? clash.firstLeft : clash.secondLeft;
    const std::int32_t counted = first ? clash.secondCounted : clash.firstCounted;
    battle->enemyPoints += !clash.fought ? counted : first ? clash.secondPoints : clash.firstPoints;
    battle->enemyLeft += !clash.fought ? counted : first ? clash.secondLeft : clash.firstLeft;
    battle->fought = battle->fought || clash.fought;
    battle->held = clash.firstHolds == first;
    if (battle->held)
    {
      battle->materialsTenths += clash.materialsTenths;
      battle->propellantTenths += clash.propellantTenths;
    }
  }
  return battle;
}

void Operation::FallSilent(Universe& _universe, OperationStep _step)
{
  const World& world = _universe.m_world;
  const SimTime now = _universe.m_now;
  const BodyId where = _step == OperationStep::SilentAtHome ? m_origin : m_plan.target;
  End(_universe);
  if (!m_plan.FliesTogether())
  {
    return;
  }
  const BodyId region = world.PlaceAt(m_commander).body;
  const auto regionAt = [&](double _seconds) { return world.System().BodyPositionAt(region, _seconds); };
  const SimTime due =
    CommonLogic::ArrivalAtReceiver(world.System().BodyPositionAt(where, now.InSeconds()), now, regionAt, _universe.m_delayScaleHundredths)
      .arrival;
  Schedule(_universe, due + SimDuration::Minutes(CommonLogic::STRIKE_SILENCE_MINUTES), _step);
}

void Operation::Fail(Universe& _universe, OperationMoment _moment, BodyId _body, Vec2 _fromMeters)
{
  Report(_universe, _moment, _body, _fromMeters, false, true);
  End(_universe);
}

void Operation::TakenByTheEngine(Universe& _universe, OperationMoment _moment)
{
  const World& world = _universe.m_world;
  const std::vector<ForceId> members = Members(_universe);
  if (members.empty())
  {
    End(_universe);
    return;
  }
  const GameLogic::Force& force = world.ForceAt(members.front());
  const BodyId bound = force.flight.has_value() ? force.flight->to : force.body;
  Fail(_universe, _moment, bound, world.ForcePositionAt(members.front(), _universe.m_now.InSeconds()));
}

void Operation::End(Universe& _universe)
{
  if (m_step.has_value())
  {
    static_cast<void>(_universe.m_queue.Cancel(*m_step));
    m_step.reset();
  }
  if (m_force.has_value() && m_phase != OperationPhase::Ended)
  {
    _universe.m_world.SetOperationOdds(*m_force, std::nullopt);
  }
  if (m_phase != OperationPhase::Ended)
  {
    for (const std::uint32_t ship : m_plan.ships)
    {
      if (ship >= _universe.m_ships.size())
      {
        continue;
      }
      if (const std::optional<ForceId>& force = _universe.m_ships[ship].force; force.has_value())
      {
        _universe.m_world.SetOperationOdds(*force, std::nullopt);
      }
    }
  }
  m_phase = OperationPhase::Ended;
}

void Operation::Schedule(Universe& _universe, SimTime _time, OperationStep _step)
{
  m_step = _universe.m_queue.Schedule(_universe.m_now, std::max(_time, _universe.m_now), EventKind::OperationStep, m_index,
                                      static_cast<std::int64_t>(_step));
}

void Operation::Serialize(NeuronCore::SaveArchive& _archive)
{
  _archive.Value(m_order);
  _archive.Value(m_index);
  _archive.Value(m_seat.index);
  _archive.Value(m_commander.index);
  m_plan.Serialize(_archive);
  bool hasForce = m_force.has_value();
  _archive.Value(hasForce);
  if (_archive.IsReading())
  {
    m_force.reset();
    if (hasForce && _archive.IsGood())
    {
      m_force.emplace();
    }
  }
  if (m_force.has_value())
  {
    _archive.Value(m_force->index);
  }
  _archive.Value(m_origin.index);
  _archive.Value(m_phase);
  m_legDeparture.Serialize(_archive);
  m_legArrival.Serialize(_archive);
  _archive.Value(m_engaged);
  SerializeOptionalHandle(_archive, m_step);
  if (m_phase > OperationPhase::Ended)
  {
    _archive.Fail();
  }
}

bool Operation::IsConsistent(const Universe& _universe) const
{
  const World& world = _universe.m_world;
  const std::size_t bodies = world.System().BodyCount();
  if (m_index >= _universe.m_operations.size() || &_universe.m_operations[m_index] != this || m_seat.index >= world.SeatCount() ||
      m_commander.index >= world.PlaceCount() || m_origin.index >= bodies || m_plan.target.index >= bodies ||
      (m_force.has_value() && m_force->index >= world.ForceCount()) ||
      (!m_force.has_value() && m_plan.aim != Aim::Found && !m_plan.FliesTogether()) || m_legDeparture > _universe.m_now ||
      (m_plan.aim == Aim::Escort && m_plan.convoy >= _universe.m_convoys.size()))
  {
    return false;
  }

  // The ships of a strike flown together are guard ships, sent to a governor, and it has no force of
  // its own.
  if (m_plan.FliesTogether() && (!m_plan.HasValidShips() || m_force.has_value() || world.PlaceAt(m_commander).kind != PlaceKind::Region ||
                                 !std::ranges::all_of(m_plan.ships,
                                                      [&](std::uint32_t _ship)
                                                      {
                                                        return _ship < _universe.m_ships.size() &&
                                                               _universe.m_ships[_ship].kind == CommonLogic::ShipKind::Guard &&
                                                               _universe.m_ships[_ship].force.has_value();
                                                      })))
  {
    return false;
  }

  // Its one pending step is its own; a scout away is away on it, and an operation still under way
  // has what moves it on next pending.
  if (m_step.has_value())
  {
    const std::optional<Event> event = _universe.m_queue.Find(*m_step);
    if (!event.has_value() || event->kind != EventKind::OperationStep || event->subject != m_index ||
        event->value >= OPERATION_STEP_COUNT || event->value < 0)
    {
      return false;
    }
  }
  if (m_phase == OperationPhase::Away &&
      (!m_force.has_value() || !world.ForceAt(*m_force).scoutingUntil.has_value() || !m_step.has_value()))
  {
    return false;
  }
  return true;
}

} // namespace GameLogic
