#pragma once

#include "Vec2.h"

namespace CommonLogic
{

/// A circular orbit round Arden, fixed by a radius, a period and the phase at sim time 0. A
/// position on it is a formula of time; nothing about it is stepped (MvpPlan 3.3, ADR-004).
struct Orbit
{
  double radiusMeters = 0.0;
  double periodSeconds = 0.0;
  double phaseAtStartRadians = 0.0;

  /// The circular orbit of the given radius round a body of the given gravitational parameter
  /// (G times its mass), by Kepler's third law.
  [[nodiscard]] static Orbit Circular(double _radiusMeters, double _gravitationalParameterCubicMetersPerSecondSquared,
                                      double _phaseAtStartRadians) noexcept;

  [[nodiscard]] Vec2 PositionAt(double _timeSeconds) const noexcept;
  [[nodiscard]] double SpeedMetersPerSecond() const noexcept;
};

} // namespace CommonLogic
