#pragma once

#include "SimTime.h"
#include "StarSystem.h"
#include "Units.h"
#include "Vec2.h"

#include <cstdint>
#include <optional>

namespace CommonLogic
{

/// How a force flies: its thrust, and whether it burns all the way or coasts in the middle.
struct FlightProfile
{
  std::int32_t thrustMilliG = MILLI_G_PER_G;

  /// How long the drive burns at each end. Empty, the force burns to the midpoint, turns and
  /// brakes. Set, and shorter than that, it burns, coasts dark, and brakes for the same time at the
  /// other end: the profile raiders use to arrive unseen (MvpPlan 3.3).
  std::optional<SimDuration> burnEachEnd;
};

enum class DrivePhase : std::uint8_t
{
  Docked,
  Accelerating,
  Coasting,
  Braking,
  Arrived
};

/// One journey from body to body, planned at departure (MvpPlan 3.3, ADR-004).
///
/// Inside a group its geometry is in the group's frame: between fixed bodies it covers the listed
/// separation and takes the same time on any date; to a body on an orbit round the group's centre
/// (D195) it flies to where that body will be on arrival, so its time depends on the date. Between
/// groups it is a straight line in Arden's frame, from the centre of the group it leaves to where
/// the centre of the destination will be on arrival, or from and to the body itself where it is on
/// such an orbit.
struct Flight
{
  BodyId from;
  BodyId to;
  FlightProfile profile;
  bool insideGroup = false;

  SimTime departure;
  SimTime arrival; // the departure plus the flight, rounded up to the millisecond

  Vec2 startMeters; // inside a group, offsets from its centre; between groups, positions round Arden
  Vec2 endMeters;
  // Inside a group, the velocity of the body it left when that body is on an orbit (D195): the ship
  // keeps it, and burns from rest to rest relative to it. Zero otherwise.
  Vec2 frameVelocityMetersPerSecond;
  double distanceMeters = 0.0;
  double accelerationMetersPerSecondSquared = 0.0;
  double burnSeconds = 0.0;  // at each end
  double coastSeconds = 0.0; // zero for a burn to the midpoint

  [[nodiscard]] double FlightSeconds() const noexcept
  {
    return 2.0 * burnSeconds + coastSeconds;
  }
  /// The line the drive burns along: from the start to the end, less how far the frame it keeps
  /// drifts over the flight. It is the line from start to end when the frame is still.
  [[nodiscard]] Vec2 BurnLineMeters() const noexcept
  {
    return endMeters - frameVelocityMetersPerSecond * (arrival - departure).InSeconds() - startMeters;
  }
  [[nodiscard]] double DeltaVMetersPerSecond() const noexcept
  {
    return 2.0 * accelerationMetersPerSecondSquared * burnSeconds;
  }
  [[nodiscard]] double PeakSpeedMetersPerSecond() const noexcept
  {
    return accelerationMetersPerSecondSquared * burnSeconds;
  }

  [[nodiscard]] DrivePhase PhaseAt(double _timeSeconds) const noexcept;
  [[nodiscard]] double DistanceCoveredMetersAt(double _timeSeconds) const noexcept;
  [[nodiscard]] double SpeedMetersPerSecondAt(double _timeSeconds) const noexcept;

  /// Whether the force is in the approaches: inside a group, for the whole flight; between groups,
  /// for the first and the last APPROACH_DURATION_HOURS of it. Forces meet only at bodies and in
  /// the approaches (D37).
  [[nodiscard]] bool InApproachesAt(SimTime _time) const noexcept;
};

/// Plans a flight that leaves _from at _departure. Empty when there is no such flight: the same
/// body at both ends, a thrust or a burn that is not positive, or, between groups, a peak speed no
/// faster than the destination moves round Arden, for which the arrival time is not unique.
[[nodiscard]] std::optional<Flight> PlanFlight(const StarSystem& _system, BodyId _from, BodyId _to, SimTime _departure,
                                               const FlightProfile& _profile);

/// Where the force is at _timeSeconds: at its start before it leaves, at its end once it arrives.
[[nodiscard]] Vec2 FlightPositionAt(const StarSystem& _system, const Flight& _flight, double _timeSeconds);

/// Where a force is at _timeSeconds that is docked at _docked, or that flies _flight when it has one:
/// at the body it leaves until it leaves, at the body it reaches once it arrives, and on its line
/// between. The truth and every belief about a force place it by this one rule.
[[nodiscard]] Vec2 ForcePositionAt(const StarSystem& _system, BodyId _docked, const std::optional<Flight>& _flight, double _timeSeconds);

/// The propellant the flight costs a force of _strengthPoints, in tenths of a unit, charged on the
/// whole force (MvpPlan 3.3). Between groups it is strength times delta-v over
/// PROPELLANT_UNIT_DELTA_V_METERS_PER_SECOND, rounded to a tenth and never under
/// MINIMUM_PROPELLANT_CHARGE_TENTHS; inside a group it is the listed cost per point.
[[nodiscard]] std::int64_t PropellantChargeTenths(const Flight& _flight, std::int64_t _strengthPoints) noexcept;

} // namespace CommonLogic
