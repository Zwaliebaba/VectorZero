#include "pch.h"

#include "Orbit.h"

#include <cmath>
#include <numbers>

namespace CommonLogic
{

Orbit Orbit::Circular(double _radiusMeters, double _gravitationalParameterCubicMetersPerSecondSquared, double _phaseAtStartRadians) noexcept
{
  const double period =
    2.0 * std::numbers::pi * std::sqrt(_radiusMeters * _radiusMeters * _radiusMeters / _gravitationalParameterCubicMetersPerSecondSquared);
  return {_radiusMeters, period, _phaseAtStartRadians};
}

Vec2 Orbit::PositionAt(double _timeSeconds) const noexcept
{
  const double angle = phaseAtStartRadians + 2.0 * std::numbers::pi * _timeSeconds / periodSeconds;
  return {radiusMeters * std::cos(angle), radiusMeters * std::sin(angle)};
}

double Orbit::SpeedMetersPerSecond() const noexcept
{
  return 2.0 * std::numbers::pi * radiusMeters / periodSeconds;
}

} // namespace CommonLogic
