#pragma once

#include <cstdint>

namespace CommonLogic
{

// Physical constants and the units the simulation is written in (ADR-004). These are facts, not
// tuning: a value a playtest may change lives in Tuning.h.

inline constexpr double SPEED_OF_LIGHT_METERS_PER_SECOND = 299'792'458.0;
inline constexpr double METERS_PER_KILOMETER = 1'000.0;
inline constexpr double METERS_PER_AU = 149'597'870'700.0;

/// One g, as the design defines it (GameDesign.md, glossary). Not the standard 9.80665: every
/// journey time and propellant figure in section 12 of the plan is worked out with 9.81.
inline constexpr double ACCELERATION_PER_G_METERS_PER_SECOND_SQUARED = 9.81;

/// Thrust is held as a whole number of thousandths of a g, so that "more than 0.3 g" is an integer
/// comparison and not a question about the last bit of a double.
inline constexpr std::int32_t MILLI_G_PER_G = 1'000;

[[nodiscard]] constexpr double AccelerationMetersPerSecondSquared(std::int32_t _thrustMilliG) noexcept
{
  return static_cast<double>(_thrustMilliG) * ACCELERATION_PER_G_METERS_PER_SECOND_SQUARED / static_cast<double>(MILLI_G_PER_G);
}

} // namespace CommonLogic
