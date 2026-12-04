#pragma once

#include "SimTime.h"
#include "Units.h"
#include "Vec2.h"

#include <cmath>
#include <concepts>
#include <cstdint>
#include <type_traits>

namespace CommonLogic
{

// The fixed-point iterations below stop when a step changes the delay by less than this: a
// hundredth of the millisecond the answer is rounded to.
inline constexpr double LIGHT_DELAY_TOLERANCE_SECONDS = 1e-5;

// A bound, not an expectation: every receiver in the game moves far slower than light, and the
// iteration settles in a handful of steps (MvpPlan 3.4).
inline constexpr std::int32_t LIGHT_DELAY_MAXIMUM_ITERATIONS = 32;

/// A function of time in seconds since the run began that gives a position in Arden's frame.
template <typename T>
concept PositionOverTime = std::invocable<const T&, double> && std::convertible_to<std::invoke_result_t<const T&, double>, Vec2>;

/// The time light takes to cover _distanceMeters at the run's delay scale: 100 is the real speed of
/// light, 0 is no delay at all, 500 is five times as long (MvpPlan 3.2). Every light delay in the
/// game passes through this function.
[[nodiscard]] constexpr double ScaledLightSeconds(double _distanceMeters, std::int32_t _scaleHundredths) noexcept
{
  return _distanceMeters / SPEED_OF_LIGHT_METERS_PER_SECOND * static_cast<double>(_scaleHundredths) / 100.0;
}

/// The delay over a fixed distance, rounded up to the millisecond.
[[nodiscard]] inline SimDuration LightDelay(double _distanceMeters, std::int32_t _scaleHundredths) noexcept
{
  return SimDuration::SecondsRoundedUp(ScaledLightSeconds(_distanceMeters, _scaleHundredths));
}

struct LightArrival
{
  SimTime arrival;
  std::int32_t iterations = 0;
};

struct LightDeparture
{
  SimTime emitted;   // when the light left, rounded down to the millisecond
  Vec2 sourceMeters; // where the source was when it did: the retarded position
  std::int32_t iterations = 0;
};

/// When light that left _emitterMeters at _emitted reaches a receiver that is moving: the first t
/// with |R(t) - E| = c (t - te), by the iteration t <- te + |R(t) - E| / c, rounded up to the next
/// millisecond (MvpPlan 3.4).
template <PositionOverTime ReceiverAt>
[[nodiscard]] LightArrival ArrivalAtReceiver(Vec2 _emitterMeters, SimTime _emitted, const ReceiverAt& _receiverAt,
                                             std::int32_t _scaleHundredths)
{
  const double emitted = _emitted.InSeconds();
  double delay = ScaledLightSeconds(Distance(_receiverAt(emitted), _emitterMeters), _scaleHundredths);
  std::int32_t iterations = 1;
  while (iterations < LIGHT_DELAY_MAXIMUM_ITERATIONS)
  {
    const double next = ScaledLightSeconds(Distance(_receiverAt(emitted + delay), _emitterMeters), _scaleHundredths);
    ++iterations;
    const bool settled = std::abs(next - delay) < LIGHT_DELAY_TOLERANCE_SECONDS;
    delay = next;
    if (settled)
    {
      break;
    }
  }
  return {_emitted + SimDuration::SecondsRoundedUp(delay), iterations};
}

/// What an observer at _observerMeters sees of a moving source at _observed: the source where it
/// was when its light left, the te with c (t - te) = |O - S(te)|, solved the same way in reverse.
/// A track's age runs from the emission time this returns (MvpPlan 3.4).
template <PositionOverTime SourceAt>
[[nodiscard]] LightDeparture RetardedPosition(Vec2 _observerMeters, SimTime _observed, const SourceAt& _sourceAt,
                                              std::int32_t _scaleHundredths)
{
  const double observed = _observed.InSeconds();
  double delay = ScaledLightSeconds(Distance(_sourceAt(observed), _observerMeters), _scaleHundredths);
  std::int32_t iterations = 1;
  while (iterations < LIGHT_DELAY_MAXIMUM_ITERATIONS)
  {
    const double next = ScaledLightSeconds(Distance(_sourceAt(observed - delay), _observerMeters), _scaleHundredths);
    ++iterations;
    const bool settled = std::abs(next - delay) < LIGHT_DELAY_TOLERANCE_SECONDS;
    delay = next;
    if (settled)
    {
      break;
    }
  }
  return {SimTimeRoundedDown(observed - delay), _sourceAt(observed - delay), iterations};
}

} // namespace CommonLogic
