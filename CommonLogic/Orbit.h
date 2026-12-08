#pragma once

#include "Vec2.h"

namespace CommonLogic
{

/// A circular orbit round the star, or round a bound group's centre for a moon (D193, ADR-044),
/// fixed by a radius, a period and the phase at sim time 0. A negative period is a retrograde orbit,
/// one that runs the other way. A position on it is a formula of time, relative to what it orbits;
/// nothing about it is stepped (MvpPlan 3.3, ADR-004).
struct Orbit
{
  double radiusMeters = 0.0;
  double periodSeconds = 0.0;
  double phaseAtStartRadians = 0.0;

  /// The circular orbit of the given radius round a body of the given gravitational parameter
  /// (G times its mass), by Kepler's third law; retrograde, with a negative period, when asked.
  [[nodiscard]] static Orbit Circular(double _radiusMeters, double _gravitationalParameterCubicMetersPerSecondSquared,
                                      double _phaseAtStartRadians, bool _retrograde = false) noexcept;

  [[nodiscard]] Vec2 PositionAt(double _timeSeconds) const noexcept;
  /// The velocity along the circle at _timeSeconds, relative to what it orbits.
  [[nodiscard]] Vec2 VelocityAt(double _timeSeconds) const noexcept;
  [[nodiscard]] double SpeedMetersPerSecond() const noexcept;
};

} // namespace CommonLogic
