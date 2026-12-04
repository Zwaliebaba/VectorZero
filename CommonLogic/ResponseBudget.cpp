#include "pch.h"

#include "ResponseBudget.h"

#include "Flight.h"
#include "LightDelay.h"
#include "Units.h"

#include <algorithm>
#include <cmath>

namespace CommonLogic
{

SimDuration ShortestWarning(const StarSystem& _system, BodyId _settlement, std::span<const SensorCover> _cover, SimTime _now)
{
  const double nowSeconds = _now.InSeconds();
  const Vec2 settlementMeters = _system.BodyPositionAt(_settlement, nowSeconds);
  SimDuration longest;
  for (const SensorCover& sensor : _cover)
  {
    const double marginMeters =
      ReachMeters(sensor.reach, Brightness::Coasting) - Distance(_system.BodyPositionAt(sensor.body, nowSeconds), settlementMeters);
    if (marginMeters > 0.0)
    {
      longest =
        std::max(longest, SimDuration::SecondsRoundedUp(std::sqrt(2.0 * marginMeters / ACCELERATION_PER_G_METERS_PER_SECOND_SQUARED)));
    }
  }
  return longest;
}

ResponseBudget AssessResponse(const StarSystem& _system, const ResponseInputs& _inputs, SimTime _now, std::int32_t _delayScaleHundredths)
{
  const double nowSeconds = _now.InSeconds();
  const auto at = [&](BodyId _body) { return _system.BodyPositionAt(_body, nowSeconds); };
  const Vec2 settlementMeters = at(_inputs.settlement);
  const FlightProfile oneG{MILLI_G_PER_G, std::nullopt};
  const auto flightTime = [&](BodyId _from) -> std::optional<SimDuration>
  {
    const std::optional<Flight> flight = PlanFlight(_system, _from, _inputs.settlement, _now, oneG);
    if (!flight.has_value())
    {
      return std::nullopt;
    }
    return flight->arrival - _now;
  };

  ResponseBudget budget;
  budget.shortestWarning = ShortestWarning(_system, _inputs.settlement, _inputs.cover, _now);
  budget.clock = SiegeClock(_inputs.kind);

  const GroupId group = _system.BodyAt(_inputs.settlement).group;
  const Vec2 governorMeters = at(_inputs.governor);
  const SimDuration toGovernor = LightDelay(Distance(settlementMeters, governorMeters), _delayScaleHundredths);
  const SimDuration toSeat = LightDelay(Distance(settlementMeters, _inputs.seatMeters), _delayScaleHundredths);
  bool holds = false;
  for (const BodyId helper : _inputs.helpers)
  {
    if (helper == _inputs.settlement)
    {
      continue;
    }
    const std::optional<SimDuration> flight = flightTime(helper);
    if (!flight.has_value())
    {
      continue;
    }
    const Vec2 helperMeters = at(helper);
    if (_system.BodyAt(helper).group == group &&
        toGovernor + LightDelay(Distance(governorMeters, helperMeters), _delayScaleHundredths) + *flight <= budget.clock)
    {
      holds = true;
    }
    const SimDuration help = toSeat + LightDelay(Distance(_inputs.seatMeters, helperMeters), _delayScaleHundredths) + *flight;
    if (!budget.help.has_value() || help < *budget.help)
    {
      budget.help = help;
    }
  }

  if (holds)
  {
    budget.line = ResponseLine::HoldsWithoutYou;
  }
  else if (budget.help.has_value() && *budget.help <= budget.shortestWarning + budget.clock)
  {
    budget.line = ResponseLine::InReach;
  }
  else
  {
    budget.line = ResponseLine::CannotBeRelieved;
  }
  return budget;
}

} // namespace CommonLogic
