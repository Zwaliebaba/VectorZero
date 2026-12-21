#pragma once

#include "Ids.h"
#include "SimTime.h"
#include "StarSystem.h"
#include "Units.h"
#include "Vec2.h"

#include <cstdint>
#include <optional>

namespace NeuronCore
{
class SaveArchive;
}

namespace CommonLogic
{

/// What a trip out and back is for (D415). The values are saved, so they are never renumbered.
enum class TripKind : std::uint8_t
{
  Shadow = 0, // split off a guard to look at a contact (section 13)
  Scout = 1   // an operation's scout, passing its target (S4.6)
};

inline constexpr std::uint8_t TRIP_KIND_COUNT = 2;

/// Where a trip is in its four burns: out, burning at the pass point and then braking to rest beyond
/// it; home, burning to the midpoint and then braking to rest at home.
enum class TripPhase : std::uint8_t
{
  Docked, // before it leaves
  Accelerating,
  Braking,
  HomeAccelerating,
  HomeBraking,
  Landed
};

/// A shadow's or a scout's flight out past a point and back home, planned once as it leaves (D415,
/// ADR-088). Its frame is its home body as that body moves: at a time t it is at the body's position
/// then plus `direction` times its distance out, so that the gap the meeting rule and ScoutPassesAt
/// measure is the gap it flies.
///
/// Out, it burns at the pass point from rest, passes it at full speed at `passes`, turns over and
/// brakes to rest at twice the gap, at twice the time out. Home, it flies rest to rest along the same
/// line at its full thrust, turning at the midpoint, and lands at `lands`. While it is away it is
/// unseen and untouchable, as a shadow and a scout always were: it is not a Flight.
struct Trip
{
  TripKind kind = TripKind::Shadow;
  std::uint16_t subject = 0; // a shadow's contact, a scout's target: a ForceId's or a BodyId's index
  BodyId home;               // where it leaves from and lands
  SimTime departure;
  SimTime passes;                            // when it passes the pass point at full speed and turns over to brake
  SimTime lands;                             // when it is home: the time at rest beyond, plus the flight home rounded up to the millisecond
  Vec2 direction;                            // a unit vector, from home towards the pass point at `passes`
  double passMeters = 0.0;                   // how far out the pass point is; at rest beyond it, twice this
  std::int32_t thrustMilliG = MILLI_G_PER_G; // the flight home's, and the most the flight out may burn at

  /// When it is at rest beyond the pass point and turns for home: twice the time out.
  [[nodiscard]] SimTime TurnsForHome() const noexcept
  {
    return departure + (passes - departure) * std::int64_t{2};
  }

  /// The acceleration out that passes the point exactly at `passes`: twice the gap over the square of the time.
  [[nodiscard]] double OutboundAccelerationMetersPerSecondSquared() const noexcept;
  [[nodiscard]] double HomeAccelerationMetersPerSecondSquared() const noexcept
  {
    return AccelerationMetersPerSecondSquared(thrustMilliG);
  }

  [[nodiscard]] TripPhase PhaseAt(double _timeSeconds) const noexcept;

  /// How far out from home it is at _timeSeconds, along `direction`.
  [[nodiscard]] double DistanceOutMetersAt(double _timeSeconds) const noexcept;

  /// How fast it moves along its line at _timeSeconds, relative to home: positive outward.
  [[nodiscard]] double SpeedOutMetersPerSecondAt(double _timeSeconds) const noexcept;

  /// The fastest it moves relative to home: at the pass point, or the midpoint home.
  [[nodiscard]] double PeakSpeedMetersPerSecond() const noexcept;

  /// Where it is at _timeSeconds, round the star: home's position then, plus its distance out.
  [[nodiscard]] Vec2 PositionAt(const StarSystem& _system, double _timeSeconds) const;

  /// 57 bytes: the kind, the subject and home, the three times, the direction and the gap as doubles,
  /// and the thrust (ADR-006). A save that is not a trip fails the archive.
  void Serialize(NeuronCore::SaveArchive& _archive);

  [[nodiscard]] friend bool operator==(const Trip&, const Trip&) noexcept = default;
};

/// Plans a trip of _kind about _subject that leaves _home at _departure and passes _passPointMeters
/// (round the star) at _passes, out at the acceleration that puts it there then, never above
/// _thrustMilliG: one that could not reach the point by then passes as far towards it as that thrust
/// takes it. Nothing for a home that is no body, a pass that is not after the departure, or a thrust
/// that is not positive.
[[nodiscard]] std::optional<Trip> PlanTrip(const StarSystem& _system, TripKind _kind, std::uint16_t _subject, BodyId _home,
                                           SimTime _departure, SimTime _passes, Vec2 _passPointMeters, std::int32_t _thrustMilliG);

/// A scout's trip from _from past _target at _thrustMilliG, leaving at _departure: it passes the
/// target where the target is at ScoutPassesAt. Nothing when ScoutPassesAt gives nothing.
[[nodiscard]] std::optional<Trip> PlanScoutTrip(const StarSystem& _system, BodyId _from, BodyId _target, SimTime _departure,
                                                std::int32_t _thrustMilliG);

} // namespace CommonLogic
