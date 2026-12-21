#include "pch.h"

#include "Trip.h"

#include "OperationPlan.h"
#include "SaveArchive.h"

#include <algorithm>
#include <cmath>

namespace CommonLogic
{

namespace
{

/// How long the flight home takes, rest to rest over twice the gap at _acceleration, unrounded.
[[nodiscard]] double HomeSeconds(double _passMeters, double _acceleration) noexcept
{
  return 2.0 * std::sqrt(2.0 * _passMeters / _acceleration);
}

} // namespace

double Trip::OutboundAccelerationMetersPerSecondSquared() const noexcept
{
  const double out = (passes - departure).InSeconds();
  return out > 0.0 ? 2.0 * passMeters / (out * out) : 0.0;
}

TripPhase Trip::PhaseAt(double _timeSeconds) const noexcept
{
  if (_timeSeconds < departure.InSeconds())
  {
    return TripPhase::Docked;
  }
  if (_timeSeconds < passes.InSeconds())
  {
    return TripPhase::Accelerating;
  }
  const double turns = TurnsForHome().InSeconds();
  if (_timeSeconds < turns)
  {
    return TripPhase::Braking;
  }
  if (_timeSeconds >= lands.InSeconds())
  {
    return TripPhase::Landed;
  }
  const double homeSeconds = HomeSeconds(passMeters, HomeAccelerationMetersPerSecondSquared());
  return _timeSeconds - turns < 0.5 * homeSeconds ? TripPhase::HomeAccelerating : TripPhase::HomeBraking;
}

double Trip::DistanceOutMetersAt(double _timeSeconds) const noexcept
{
  const double out = (passes - departure).InSeconds();
  const double elapsed = _timeSeconds - departure.InSeconds();
  if (elapsed <= 0.0 || out <= 0.0)
  {
    return 0.0;
  }
  if (elapsed < out)
  {
    return 0.5 * OutboundAccelerationMetersPerSecondSquared() * elapsed * elapsed;
  }
  if (elapsed < 2.0 * out)
  {
    const double left = 2.0 * out - elapsed;
    return 2.0 * passMeters - 0.5 * OutboundAccelerationMetersPerSecondSquared() * left * left;
  }
  const double acceleration = HomeAccelerationMetersPerSecondSquared();
  const double homeSeconds = HomeSeconds(passMeters, acceleration);
  const double back = elapsed - 2.0 * out;
  if (back < 0.5 * homeSeconds)
  {
    return 2.0 * passMeters - 0.5 * acceleration * back * back;
  }
  if (back < homeSeconds)
  {
    const double left = homeSeconds - back;
    return 0.5 * acceleration * left * left;
  }
  return 0.0;
}

double Trip::SpeedOutMetersPerSecondAt(double _timeSeconds) const noexcept
{
  const double out = (passes - departure).InSeconds();
  const double elapsed = _timeSeconds - departure.InSeconds();
  if (elapsed <= 0.0 || out <= 0.0)
  {
    return 0.0;
  }
  if (elapsed < 2.0 * out)
  {
    return OutboundAccelerationMetersPerSecondSquared() * (elapsed < out ? elapsed : 2.0 * out - elapsed);
  }
  const double acceleration = HomeAccelerationMetersPerSecondSquared();
  const double homeSeconds = HomeSeconds(passMeters, acceleration);
  const double back = elapsed - 2.0 * out;
  if (back >= homeSeconds)
  {
    return 0.0;
  }
  return -acceleration * (back < 0.5 * homeSeconds ? back : homeSeconds - back);
}

double Trip::PeakSpeedMetersPerSecond() const noexcept
{
  const double out = OutboundAccelerationMetersPerSecondSquared() * (passes - departure).InSeconds();
  const double acceleration = HomeAccelerationMetersPerSecondSquared();
  return std::max(out, acceleration * 0.5 * HomeSeconds(passMeters, acceleration));
}

Vec2 Trip::PositionAt(const StarSystem& _system, double _timeSeconds) const
{
  return _system.BodyPositionAt(home, _timeSeconds) + direction * DistanceOutMetersAt(_timeSeconds);
}

void Trip::Serialize(NeuronCore::SaveArchive& _archive)
{
  _archive.Value(kind);
  _archive.Value(subject);
  _archive.Value(home.index);
  departure.Serialize(_archive);
  passes.Serialize(_archive);
  lands.Serialize(_archive);
  _archive.Value(direction.x);
  _archive.Value(direction.y);
  _archive.Value(passMeters);
  _archive.Value(thrustMilliG);
  if (static_cast<std::uint8_t>(kind) >= TRIP_KIND_COUNT || passes <= departure || lands < TurnsForHome() || thrustMilliG <= 0 ||
      !std::isfinite(passMeters) || passMeters < 0.0 || !std::isfinite(direction.x) || !std::isfinite(direction.y))
  {
    _archive.Fail();
  }
}

std::optional<Trip> PlanTrip(const StarSystem& _system, TripKind _kind, std::uint16_t _subject, BodyId _home, SimTime _departure,
                             SimTime _passes, Vec2 _passPointMeters, std::int32_t _thrustMilliG)
{
  if (_home.index >= _system.BodyCount() || _passes <= _departure || _thrustMilliG <= 0)
  {
    return std::nullopt;
  }
  Trip trip;
  trip.kind = _kind;
  trip.subject = _subject;
  trip.home = _home;
  trip.departure = _departure;
  trip.passes = _passes;
  trip.thrustMilliG = _thrustMilliG;

  // The gap from home to the pass point as both are at the pass, as the meeting rule measures it.
  const Vec2 gap = _passPointMeters - _system.BodyPositionAt(_home, _passes.InSeconds());
  const double gapMeters = gap.Length();
  trip.direction = gapMeters > 0.0 ? gap * (1.0 / gapMeters) : Vec2{1.0, 0.0};

  // Never above its thrust: one that could not be there by then passes as far out as it gets.
  const double out = (_passes - _departure).InSeconds();
  const double acceleration = AccelerationMetersPerSecondSquared(_thrustMilliG);
  trip.passMeters = std::min(gapMeters, 0.5 * acceleration * out * out);
  trip.lands = trip.TurnsForHome() + SimDuration::SecondsRoundedUp(HomeSeconds(trip.passMeters, acceleration));
  return trip;
}

std::optional<Trip> PlanScoutTrip(const StarSystem& _system, BodyId _from, BodyId _target, SimTime _departure, std::int32_t _thrustMilliG)
{
  const std::optional<SimTime> passes = ScoutPassesAt(_system, _from, _target, _departure, _thrustMilliG);
  if (!passes.has_value())
  {
    return std::nullopt;
  }
  return PlanTrip(_system, TripKind::Scout, _target.index, _from, _departure, *passes, _system.BodyPositionAt(_target, passes->InSeconds()),
                  _thrustMilliG);
}

} // namespace CommonLogic
