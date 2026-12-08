#include "pch.h"

#include "Flight.h"
#include "Tuning.h"

#include <algorithm>
#include <cmath>
#include <limits>

namespace CommonLogic
{

namespace
{

// Doubling the bracket this many times from the first guess reaches past any journey that could
// be flown; a flight that is still not bracketed is refused rather than looped on.
constexpr int MAXIMUM_BRACKET_DOUBLINGS = 48;
// A flight to a moving body inside a group looks for its first possible arrival at this step,
// then narrows it to the millisecond (D195).
constexpr std::int64_t MOVING_TARGET_STEP_SECONDS = 600;
// Hard caps on the searches, so that no input can keep the planner looping: past them it refuses
// the flight. Steps of 10 minutes reach past 28 days, beyond any flight between two moons; halving
// a span of milliseconds that fits in 64 bits ends within 64 steps.
constexpr int MAXIMUM_MOVING_TARGET_STEPS = 4'096;
constexpr int MAXIMUM_BISECTION_STEPS = 64;

struct Burn
{
  double burnSeconds = 0.0;
  double coastSeconds = 0.0;
};

/// The burn and the coast that cover _distanceMeters, from rest to rest.
[[nodiscard]] Burn BurnFor(double _distanceMeters, double _acceleration, const FlightProfile& _profile) noexcept
{
  const double toMidpoint = std::sqrt(_distanceMeters / _acceleration);
  if (!_profile.burnEachEnd.has_value())
  {
    return {toMidpoint, 0.0};
  }

  const double limit = _profile.burnEachEnd->InSeconds();
  if (limit >= toMidpoint)
  {
    return {toMidpoint, 0.0};
  }
  const double burnDistance = _acceleration * limit * limit;
  return {limit, (_distanceMeters - burnDistance) / (_acceleration * limit)};
}

[[nodiscard]] Flight Assemble(BodyId _from, BodyId _to, const FlightProfile& _profile, bool _insideGroup, SimTime _departure,
                              SimTime _arrival, Vec2 _start, Vec2 _end, double _acceleration, Vec2 _frameVelocity = {})
{
  Flight flight;
  flight.from = _from;
  flight.to = _to;
  flight.profile = _profile;
  flight.insideGroup = _insideGroup;
  flight.departure = _departure;
  flight.arrival = _arrival;
  flight.startMeters = _start;
  flight.endMeters = _end;
  flight.frameVelocityMetersPerSecond = _frameVelocity;
  flight.distanceMeters = flight.BurnLineMeters().Length();
  flight.accelerationMetersPerSecondSquared = _acceleration;
  const Burn burn = BurnFor(flight.distanceMeters, _acceleration, _profile);
  flight.burnSeconds = burn.burnSeconds;
  flight.coastSeconds = burn.coastSeconds;
  return flight;
}

/// A flight inside a group where either end is a body on an orbit round the group's centre (D195).
/// The ship keeps the velocity of the body it leaves, _frameVelocity, and burns from rest to rest
/// relative to it, so a hop between two moons that move together is short. It flies in the group's
/// frame from _start to where the other body will be on arrival, at the first whole millisecond T
/// at which the flight, less the frame's drift over T, takes no longer than T. Lateness need not
/// rise steadily, so its first root is found by stepping forward, then narrowed by bisection.
[[nodiscard]] std::optional<Flight> PlanToMovingBody(const StarSystem& _system, BodyId _from, BodyId _to, SimTime _departure,
                                                     const FlightProfile& _profile, Vec2 _start, Vec2 _frameVelocity, double _acceleration)
{
  const auto lateness = [&](std::int64_t _offsetMilliseconds)
  {
    const SimTime candidate = _departure + SimDuration::Milliseconds(_offsetMilliseconds);
    const double seconds = SimDuration::Milliseconds(_offsetMilliseconds).InSeconds();
    const Vec2 line = _system.BodyOffsetAt(_to, candidate.InSeconds()) - _frameVelocity * seconds - _start;
    const Burn burn = BurnFor(line.Length(), _acceleration, _profile);
    return seconds - (2.0 * burn.burnSeconds + burn.coastSeconds);
  };
  // No flight is longer than T with a T / 2 = sqrt(reach + drift T): the far side of the orbit, and
  // the frame's drift, both covered.
  const std::optional<Orbit>& orbit = _system.BodyAt(_to).orbit;
  const double reach = _start.Length() + (orbit.has_value() ? orbit->radiusMeters : _system.BodyAt(_to).offsetMeters.Length());
  const double drift = _frameVelocity.Length();
  const double longest = 2.0 * (drift + std::sqrt(drift * drift + _acceleration * reach)) / _acceleration;
  const std::int64_t bound =
    SimDuration::SecondsRoundedUp(std::max(longest, 2.0 * std::sqrt(reach / _acceleration)) * 4.0).InMilliseconds() + 1;
  const std::int64_t step = SimDuration::Seconds(MOVING_TARGET_STEP_SECONDS).InMilliseconds();
  std::int64_t early = 0;
  std::int64_t late = std::min(step, bound);
  int steps = 0;
  while (!(lateness(late) >= 0.0))
  {
    if (late >= bound || ++steps > MAXIMUM_MOVING_TARGET_STEPS)
    {
      return std::nullopt;
    }
    early = late;
    late = std::min(late + step, bound);
  }
  for (int halvings = 0; late - early > 1; ++halvings)
  {
    if (halvings >= MAXIMUM_BISECTION_STEPS)
    {
      return std::nullopt;
    }
    const std::int64_t middle = early + (late - early) / 2;
    if (lateness(middle) < 0.0)
    {
      early = middle;
    }
    else
    {
      late = middle;
    }
  }
  const SimTime arrival = _departure + SimDuration::Milliseconds(late);
  return Assemble(_from, _to, _profile, true, _departure, arrival, _start, _system.BodyOffsetAt(_to, arrival.InSeconds()), _acceleration,
                  _frameVelocity);
}

} // namespace

DrivePhase Flight::PhaseAt(double _timeSeconds) const noexcept
{
  const double elapsed = _timeSeconds - departure.InSeconds();
  if (elapsed < 0.0)
  {
    return DrivePhase::Docked;
  }
  if (elapsed < burnSeconds)
  {
    return DrivePhase::Accelerating;
  }
  if (elapsed < burnSeconds + coastSeconds)
  {
    return DrivePhase::Coasting;
  }
  if (elapsed < FlightSeconds())
  {
    return DrivePhase::Braking;
  }
  return DrivePhase::Arrived;
}

double Flight::DistanceCoveredMetersAt(double _timeSeconds) const noexcept
{
  const double a = accelerationMetersPerSecondSquared;
  const double elapsed = std::clamp(_timeSeconds - departure.InSeconds(), 0.0, FlightSeconds());
  if (elapsed <= burnSeconds)
  {
    return 0.5 * a * elapsed * elapsed;
  }
  const double cruise = a * burnSeconds;
  const double afterBurn = 0.5 * a * burnSeconds * burnSeconds;
  if (elapsed <= burnSeconds + coastSeconds)
  {
    return afterBurn + cruise * (elapsed - burnSeconds);
  }
  const double remaining = FlightSeconds() - elapsed;
  return distanceMeters - 0.5 * a * remaining * remaining;
}

double Flight::SpeedMetersPerSecondAt(double _timeSeconds) const noexcept
{
  const double a = accelerationMetersPerSecondSquared;
  const double elapsed = _timeSeconds - departure.InSeconds();
  if (elapsed <= 0.0 || elapsed >= FlightSeconds())
  {
    return 0.0;
  }
  if (elapsed < burnSeconds)
  {
    return a * elapsed;
  }
  if (elapsed < burnSeconds + coastSeconds)
  {
    return a * burnSeconds;
  }
  return a * (FlightSeconds() - elapsed);
}

bool Flight::InApproachesAt(SimTime _time) const noexcept
{
  if (_time < departure || _time > arrival)
  {
    return false;
  }
  if (insideGroup)
  {
    return true;
  }
  const SimDuration approach = SimDuration::Hours(APPROACH_DURATION_HOURS);
  return _time <= departure + approach || _time >= arrival - approach;
}

std::optional<Flight> PlanFlight(const StarSystem& _system, BodyId _from, BodyId _to, SimTime _departure, const FlightProfile& _profile)
{
  if (_from == _to || _profile.thrustMilliG <= 0 || (_profile.burnEachEnd.has_value() && *_profile.burnEachEnd <= SimDuration{}))
  {
    return std::nullopt;
  }
  const double acceleration = AccelerationMetersPerSecondSquared(_profile.thrustMilliG);

  if (_system.SameGroup(_from, _to))
  {
    const Vec2 start = _system.BodyOffsetAt(_from, _departure.InSeconds());
    const std::optional<Orbit>& leaving = _system.BodyAt(_from).orbit;
    if (!leaving.has_value() && !_system.BodyAt(_to).orbit.has_value())
    {
      const Vec2 end = _system.BodyAt(_to).offsetMeters;
      const Burn burn = BurnFor(Distance(start, end), acceleration, _profile);
      const SimTime arrival = _departure + SimDuration::SecondsRoundedUp(2.0 * burn.burnSeconds + burn.coastSeconds);
      return Assemble(_from, _to, _profile, true, _departure, arrival, start, end, acceleration);
    }
    return PlanToMovingBody(_system, _from, _to, _departure, _profile, start,
                            leaving.has_value() ? leaving->VelocityAt(_departure.InSeconds()) : Vec2{}, acceleration);
  }

  // Between groups: find the first whole millisecond T at which a flight from the departure
  // group's centre now to the destination group's centre at T takes no longer than T itself.
  // Lateness(T) = T - t0 - duration(|P(T) - start|) is increasing whenever the peak speed beats
  // the destination's own speed, which is checked once the flight is known, so bisection on it
  // finds the one root. A body on an orbit round its group's centre is flown from and to where
  // it is, not the centre, since it may be millions of km from it (D195).
  const GroupId destination = _system.BodyAt(_to).group;
  const auto endpoint = [&](BodyId _body, double _timeSeconds)
  {
    return _system.BodyAt(_body).orbit.has_value() ? _system.BodyPositionAt(_body, _timeSeconds)
                                                   : _system.GroupCenterAt(_system.BodyAt(_body).group, _timeSeconds);
  };
  const Vec2 start = endpoint(_from, _departure.InSeconds());

  const auto lateness = [&](std::int64_t _offsetMilliseconds)
  {
    const SimTime candidate = _departure + SimDuration::Milliseconds(_offsetMilliseconds);
    const double distance = Distance(endpoint(_to, candidate.InSeconds()), start);
    const Burn burn = BurnFor(distance, acceleration, _profile);
    return SimDuration::Milliseconds(_offsetMilliseconds).InSeconds() - (2.0 * burn.burnSeconds + burn.coastSeconds);
  };

  std::int64_t early = 0;
  std::int64_t late = std::max<std::int64_t>(1, SimDuration::SecondsRoundedUp(-lateness(0)).InMilliseconds());
  int doublings = 0;
  while (lateness(late) < 0.0)
  {
    if (++doublings > MAXIMUM_BRACKET_DOUBLINGS || late > std::numeric_limits<std::int64_t>::max() / 2)
    {
      return std::nullopt;
    }
    early = late;
    late *= 2;
  }
  for (int halvings = 0; late - early > 1; ++halvings)
  {
    if (halvings >= MAXIMUM_BISECTION_STEPS)
    {
      return std::nullopt;
    }
    const std::int64_t middle = early + (late - early) / 2;
    if (lateness(middle) < 0.0)
    {
      early = middle;
    }
    else
    {
      late = middle;
    }
  }

  const SimTime arrival = _departure + SimDuration::Milliseconds(late);
  const Vec2 end = endpoint(_to, arrival.InSeconds());
  Flight flight = Assemble(_from, _to, _profile, false, _departure, arrival, start, end, acceleration);
  const std::optional<Orbit>& moon = _system.BodyAt(_to).orbit;
  if (flight.PeakSpeedMetersPerSecond() <=
      _system.FastestSpeedMetersPerSecond(destination) + (moon.has_value() ? moon->SpeedMetersPerSecond() : 0.0))
  {
    return std::nullopt;
  }
  return flight;
}

Vec2 FlightPositionAt(const StarSystem& _system, const Flight& _flight, double _timeSeconds)
{
  const double fraction = _flight.distanceMeters > 0.0 ? _flight.DistanceCoveredMetersAt(_timeSeconds) / _flight.distanceMeters : 0.0;
  if (!_flight.insideGroup)
  {
    return _flight.startMeters + (_flight.endMeters - _flight.startMeters) * fraction;
  }
  // Inside a group, along the burn line, carried by the frame it keeps (D195).
  const double elapsed = std::clamp(_timeSeconds - _flight.departure.InSeconds(), 0.0, (_flight.arrival - _flight.departure).InSeconds());
  const Vec2 along = _flight.startMeters + _flight.frameVelocityMetersPerSecond * elapsed + _flight.BurnLineMeters() * fraction;
  return _system.GroupCenterAt(_system.BodyAt(_flight.from).group, _timeSeconds) + along;
}

Vec2 ForcePositionAt(const StarSystem& _system, BodyId _docked, const std::optional<Flight>& _flight, double _timeSeconds)
{
  if (!_flight.has_value())
  {
    return _system.BodyPositionAt(_docked, _timeSeconds);
  }
  const Flight& flight = *_flight;
  const DrivePhase phase = flight.PhaseAt(_timeSeconds);
  if (phase == DrivePhase::Docked)
  {
    return _system.BodyPositionAt(flight.from, _timeSeconds);
  }
  if (phase == DrivePhase::Arrived || _timeSeconds >= flight.arrival.InSeconds())
  {
    return _system.BodyPositionAt(flight.to, _timeSeconds);
  }
  return FlightPositionAt(_system, flight, _timeSeconds);
}

std::int64_t PropellantChargeTenths(const Flight& _flight, std::int64_t _strengthPoints) noexcept
{
  if (_strengthPoints <= 0)
  {
    return 0;
  }
  if (_flight.insideGroup)
  {
    const std::int64_t perPoint = _flight.profile.thrustMilliG > LOW_BURN_CEILING_MILLI_G ? IN_GROUP_HARD_BURN_PROPELLANT_TENTHS_PER_POINT
                                                                                          : IN_GROUP_LOW_BURN_PROPELLANT_TENTHS_PER_POINT;
    return _strengthPoints * perPoint;
  }

  const double units = static_cast<double>(_strengthPoints) * _flight.DeltaVMetersPerSecond() / PROPELLANT_UNIT_DELTA_V_METERS_PER_SECOND;
  return std::max(MINIMUM_PROPELLANT_CHARGE_TENTHS, static_cast<std::int64_t>(std::llround(units * 10.0)));
}

} // namespace CommonLogic
