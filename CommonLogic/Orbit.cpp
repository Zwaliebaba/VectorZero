#include "pch.h"

#include "Orbit.h"

#include <cmath>
#include <numbers>

namespace CommonLogic
{

Orbit Orbit::Circular(double _radiusMeters, double _gravitationalParameterCubicMetersPerSecondSquared, double _phaseAtStartRadians,
                      bool _retrograde) noexcept
{
  const double period =
    2.0 * std::numbers::pi * std::sqrt(_radiusMeters * _radiusMeters * _radiusMeters / _gravitationalParameterCubicMetersPerSecondSquared);
  return {_radiusMeters, _retrograde ? -period : period, _phaseAtStartRadians};
}

Vec2 Orbit::PositionAt(double _timeSeconds) const noexcept
{
  const double angle = phaseAtStartRadians + 2.0 * std::numbers::pi * _timeSeconds / periodSeconds;
  return {radiusMeters * std::cos(angle), radiusMeters * std::sin(angle)};
}

Vec2 Orbit::VelocityAt(double _timeSeconds) const noexcept
{
  const double rate = 2.0 * std::numbers::pi / periodSeconds;
  const double angle = phaseAtStartRadians + rate * _timeSeconds;
  return {-radiusMeters * rate * std::sin(angle), radiusMeters * rate * std::cos(angle)};
}

double Orbit::SpeedMetersPerSecond() const noexcept
{
  return 2.0 * std::numbers::pi * radiusMeters / std::abs(periodSeconds);
}

} // namespace CommonLogic
