#include "pch.h"

#include "Valen.h"
#include "Tuning.h"
#include "Units.h"

#include <cmath>

namespace CommonLogic
{

StarSystem MakeValen()
{
  constexpr double MU = VALEN_GRAVITATIONAL_PARAMETER_CUBIC_METERS_PER_SECOND_SQUARED;

  const double hollinRadius = HOLLIN_ORBIT_RADIUS_AU * METERS_PER_AU;

  // Marrow keeps Hollin's radius, so the chord between their centres never changes: the angle
  // between them is the one whose chord is MARROW_FROM_HOLLIN_AU. It trails Hollin, at a negative
  // phase.
  const double marrowPhase = -2.0 * std::asin(MARROW_FROM_HOLLIN_AU / (2.0 * HOLLIN_ORBIT_RADIUS_AU));
  const double tessalyRadius = (HOLLIN_ORBIT_RADIUS_AU + TESSALY_FROM_HOLLIN_AU) * METERS_PER_AU;

  StarSystem valen;
  const GroupId hollin = valen.AddGroup("Hollin", Orbit::Circular(hollinRadius, MU, 0.0));
  const GroupId marrow = valen.AddGroup("Marrow", Orbit::Circular(hollinRadius, MU, marrowPhase));
  const GroupId tessaly = valen.AddGroup("Tessaly", Orbit::Circular(tessalyRadius, MU, 0.0));

  // Cradle and Veil on either side of the giant, so that the pair has its listed separation.
  const double half = CRADLE_VEIL_KILOMETERS * METERS_PER_KILOMETER / 2.0;
  valen.AddBody("Cradle", hollin, {-half, 0.0});
  valen.AddBody("Veil", hollin, {half, 0.0});
  valen.AddBody("Marrow", marrow, {});
  valen.AddBody("Tessaly Reach", tessaly, {});
  return valen;
}

} // namespace CommonLogic
