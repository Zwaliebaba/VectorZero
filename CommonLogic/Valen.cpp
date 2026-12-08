#include "pch.h"

#include "Valen.h"
#include "Tuning.h"
#include "Units.h"

namespace CommonLogic
{

StarSystem MakeValen()
{
  constexpr double MU = VALEN_GRAVITATIONAL_PARAMETER_CUBIC_METERS_PER_SECOND_SQUARED;

  const double hollinRadius = HOLLIN_ORBIT_RADIUS_AU * METERS_PER_AU;

  // Marrow and Tessaly each have an orbit of their own outside Hollin's (D185), in line with it at
  // the start of the run.
  const double marrowRadius = (HOLLIN_ORBIT_RADIUS_AU + MARROW_FROM_HOLLIN_AU) * METERS_PER_AU;
  const double tessalyRadius = (HOLLIN_ORBIT_RADIUS_AU + TESSALY_FROM_HOLLIN_AU) * METERS_PER_AU;

  StarSystem valen;
  const GroupId hollin = valen.AddGroup("Hollin", Orbit::Circular(hollinRadius, MU, 0.0));
  const GroupId marrow = valen.AddGroup("Marrow", Orbit::Circular(marrowRadius, MU, 0.0));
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
