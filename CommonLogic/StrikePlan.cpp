#include "pch.h"

#include "StrikePlan.h"

#include "Flight.h"
#include "LightDelay.h"
#include "ShipKind.h"
#include "Tuning.h"

#include <cstddef>
#include <cstdint>
#include <optional>

namespace CommonLogic
{

bool CanStrikeFrom(const ShipReport& _ship, BodyId _base, SimTime _leaves) noexcept
{
  if (_ship.kind != ShipKind::Guard)
  {
    return false;
  }
  if (_ship.status == ShipStatus::Flying)
  {
    return _ship.to == _base && _ship.ends.has_value() && *_ship.ends <= _leaves;
  }
  return _ship.status == ShipStatus::Docked && _ship.body == _base;
}

std::optional<StrikePreview> PreviewStrike(const StarSystem& _system, BodyId _from, BodyId _target, BodyId _seat,
                                           std::int32_t _strengthPoints, std::int32_t _thrustMilliG, EndCondition _end, SimTime _returnBy,
                                           SimTime _leaves)
{
  const std::size_t bodies = _system.BodyCount();
  if (_from.index >= bodies || _target.index >= bodies || _seat.index >= bodies || _from == _target || _strengthPoints <= 0 ||
      !IsThrustChoice(_thrustMilliG) || static_cast<std::uint8_t>(_end) >= END_CONDITION_COUNT)
  {
    return std::nullopt;
  }
  const FlightProfile profile{_thrustMilliG, std::nullopt};
  const std::optional<Flight> flight = PlanFlight(_system, _from, _target, _leaves, profile);
  if (!flight.has_value())
  {
    return std::nullopt;
  }

  StrikePreview preview;
  preview.leaves = _leaves;
  preview.turnsRound = TurnsRoundAt(*flight);
  preview.arrives = flight->arrival;
  const auto seatAt = [&](double _timeSeconds) { return _system.BodyPositionAt(_seat, _timeSeconds); };
  preview.wordDue =
    ArrivalAtReceiver(_system.BodyPositionAt(_target, flight->arrival.InSeconds()), flight->arrival, seatAt, LIGHT_DELAY_SCALE_HUNDREDTHS)
      .arrival;
  if (_end != EndCondition::Stay)
  {
    // By its date it leaves as late as still has it home; after an engagement, as it arrives.
    const std::optional<Flight> home = _end == EndCondition::ReturnByDate
                                         ? PlanReturn(_system, _target, _from, flight->arrival, _returnBy, profile)
                                         : PlanFlight(_system, _target, _from, flight->arrival, profile);
    if (!home.has_value())
    {
      return std::nullopt;
    }
    preview.home = home->arrival;
  }
  preview.propellantTenths = OperationChargeTenths(*flight, _strengthPoints, _end != EndCondition::Stay);
  return preview;
}

} // namespace CommonLogic
