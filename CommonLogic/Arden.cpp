#include "pch.h"

#include "Arden.h"
#include "Units.h"

#include <array>
#include <cmath>

namespace CommonLogic
{

namespace
{

constexpr double HOME_ORBIT_RADIUS_AU = 5.2;
constexpr double VESPER_ORBIT_RADIUS_AU = 2.8;
constexpr double PALE_LIGHT_HOURS_FROM_HOME_AND_VESPER = 5.0;

constexpr double HALLA_BRASK_KILOMETERS = 400'000.0;
constexpr double HALLA_TUVE_KILOMETERS = 650'000.0;
constexpr double BRASK_TUVE_KILOMETERS = 900'000.0;
constexpr double VESPER_WORKS_TO_EACH_ROCK_KILOMETERS = 300'000.0;
constexpr double PALE_HARBOR_FARPOINT_KILOMETERS = 300'000.0;

constexpr double SECONDS_PER_HOUR = 3'600.0;

/// Three points with the given side lengths, the first at the origin and the second on the x axis,
/// then moved so that their centroid is at the origin.
[[nodiscard]] std::array<Vec2, 3> Triangle(double _abMeters, double _acMeters, double _bcMeters) noexcept
{
  const double cx = (_abMeters * _abMeters + _acMeters * _acMeters - _bcMeters * _bcMeters) / (2.0 * _abMeters);
  const double cy = std::sqrt(_acMeters * _acMeters - cx * cx);
  const Vec2 centroid{(_abMeters + cx) / 3.0, cy / 3.0};
  return {Vec2{} - centroid, Vec2{_abMeters, 0.0} - centroid, Vec2{cx, cy} - centroid};
}

} // namespace

StarSystem MakeArden()
{
  constexpr double MU = ARDEN_GRAVITATIONAL_PARAMETER_CUBIC_METERS_PER_SECOND_SQUARED;
  constexpr double KM = METERS_PER_KILOMETER;

  const double homeRadius = HOME_ORBIT_RADIUS_AU * METERS_PER_AU;
  const double vesperRadius = VESPER_ORBIT_RADIUS_AU * METERS_PER_AU;

  // The Pale sits on the perpendicular bisector of Home and Vesper, which start on the x axis, at
  // five light-hours from each, and behind them in their direction of travel (a negative phase).
  // Behind, its own slower motion shortens the long journeys out to it; ahead, it lengthens them,
  // and Home to the Pale at 0.3 g would take 31.35 days, not the 31.3 that section 12 lists.
  const double paleDistance = PALE_LIGHT_HOURS_FROM_HOME_AND_VESPER * SECONDS_PER_HOUR * SPEED_OF_LIGHT_METERS_PER_SECOND;
  const double paleX = (homeRadius + vesperRadius) / 2.0;
  const double paleY = -std::sqrt(paleDistance * paleDistance - (homeRadius - paleX) * (homeRadius - paleX));

  StarSystem arden;
  const GroupId home = arden.AddGroup("Home", Orbit::Circular(homeRadius, MU, 0.0));
  const GroupId vesper = arden.AddGroup("Vesper", Orbit::Circular(vesperRadius, MU, 0.0));
  const GroupId pale = arden.AddGroup("The Pale", Orbit::Circular(std::hypot(paleX, paleY), MU, std::atan2(paleY, paleX)));

  const auto homeBodies = Triangle(HALLA_BRASK_KILOMETERS * KM, HALLA_TUVE_KILOMETERS * KM, BRASK_TUVE_KILOMETERS * KM);
  arden.AddBody("Halla", home, homeBodies[0]);
  arden.AddBody("Brask", home, homeBodies[1]);
  arden.AddBody("Tuve", home, homeBodies[2]);

  // Vesper Works with a rock on each of two perpendicular arms; only the pairs with the Works are
  // listed, so the third side is whatever this shape makes it.
  const double arm = VESPER_WORKS_TO_EACH_ROCK_KILOMETERS * KM;
  const auto vesperBodies = Triangle(arm, arm, std::sqrt(2.0) * arm);
  arden.AddBody("Vesper Works", vesper, vesperBodies[0]);
  arden.AddBody("Vesper Cut", vesper, vesperBodies[1]);
  arden.AddBody("Ashfall", vesper, vesperBodies[2]);

  const double half = PALE_HARBOR_FARPOINT_KILOMETERS * KM / 2.0;
  arden.AddBody("Pale Harbor", pale, {-half, 0.0});
  arden.AddBody("Farpoint", pale, {half, 0.0});

  return arden;
}

} // namespace CommonLogic
