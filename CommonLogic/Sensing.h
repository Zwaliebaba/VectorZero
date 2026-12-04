#pragma once

#include "StarSystem.h"
#include "Tuning.h"

#include <algorithm>
#include <cstdint>

namespace CommonLogic
{

/// How bright a ship is, which is how far it can be seen (MvpPlan 3.4). The values are saved.
enum class Brightness : std::uint8_t
{
  Coasting = 0, // the drive is off
  LowBurn = 1,  // LOW_BURN_CEILING_MILLI_G or less
  HardBurn = 2  // more than that
};

[[nodiscard]] constexpr Brightness BrightnessOf(std::int32_t _thrustMilliG) noexcept
{
  if (_thrustMilliG <= 0)
  {
    return Brightness::Coasting;
  }
  return _thrustMilliG <= LOW_BURN_CEILING_MILLI_G ? Brightness::LowBurn : Brightness::HardBurn;
}

/// The farthest a sensor sees a contact at each level of brightness, as section 12 lists them.
struct SensorReach
{
  double hardBurnMeters = 0.0;
  double lowBurnMeters = 0.0;
  double coastingMeters = 0.0;
};

/// The farthest a sensor sees a contact of _brightness. A brighter contact is seen at least as far
/// as a dimmer one, so a sensor listed with no reach for a burn, as Farpoint is, still sees a
/// burning contact as far as it sees a dark one.
[[nodiscard]] constexpr double ReachMeters(const SensorReach& _reach, Brightness _brightness) noexcept
{
  switch (_brightness)
  {
  case Brightness::HardBurn:
    return std::max({_reach.hardBurnMeters, _reach.lowBurnMeters, _reach.coastingMeters});
  case Brightness::LowBurn:
    return std::max(_reach.lowBurnMeters, _reach.coastingMeters);
  case Brightness::Coasting:
    return _reach.coastingMeters;
  }
  return 0.0;
}

/// A sensor as its own empire knows it: where it is, and how far it sees. A track's state is
/// worked out against the cover of its empire's sensors (MvpPlan 3.5).
struct SensorCover
{
  BodyId body;
  SensorReach reach;
};

} // namespace CommonLogic
