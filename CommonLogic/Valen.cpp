#include "pch.h"

#include "Valen.h"
#include "Tuning.h"
#include "Units.h"

#include <numbers>
#include <optional>
#include <utility>

namespace CommonLogic
{

namespace
{

/// Valen's groups, Hollin, Marrow and Tessaly, without the bodies in Hollin's group.
struct ValenGroups
{
  StarSystem system;
  GroupId hollin;
  GroupId marrow;
  GroupId tessaly;
};

[[nodiscard]] ValenGroups MakeValenGroups()
{
  constexpr double MU = VALEN_GRAVITATIONAL_PARAMETER_CUBIC_METERS_PER_SECOND_SQUARED;
  const double hollinRadius = HOLLIN_ORBIT_RADIUS_AU * METERS_PER_AU;
  const double tessalyRadius = (HOLLIN_ORBIT_RADIUS_AU + TESSALY_FROM_HOLLIN_AU) * METERS_PER_AU;

  ValenGroups valen;
  valen.hollin = valen.system.AddGroup("Hollin", Orbit::Circular(hollinRadius, MU, 0.0));
  // Marrow is a distant moon of Hollin, retrograde, straight out from Valen at the start (D193).
  valen.marrow = valen.system.AddGroup(
    "Marrow",
    Orbit::Circular(MARROW_FROM_HOLLIN_AU * METERS_PER_AU, HOLLIN_GRAVITATIONAL_PARAMETER_CUBIC_METERS_PER_SECOND_SQUARED, 0.0, true),
    valen.hollin);
  valen.tessaly = valen.system.AddGroup("Tessaly", Orbit::Circular(tessalyRadius, MU, 0.0));
  valen.system.SetStarRadius(VALEN_RADIUS_KILOMETERS);
  valen.system.SetPrimaryRadius(valen.hollin, HOLLIN_RADIUS_KILOMETERS);
  return valen;
}

/// The far bodies, added after Hollin's moons so that every layout numbers its bodies alike.
[[nodiscard]] StarSystem WithFarBodies(ValenGroups _valen)
{
  _valen.system.SetBodyRadius(_valen.system.AddBody("Marrow", _valen.marrow, Vec2{}), MARROW_RADIUS_KILOMETERS);
  _valen.system.SetBodyRadius(_valen.system.AddBody("Tessaly Reach", _valen.tessaly, Vec2{}), TESSALY_REACH_RADIUS_KILOMETERS);
  return std::move(_valen.system);
}

} // namespace

StarSystem MakeValen()
{
  // Cradle and Veil are real moons of Hollin, prograde, in conjunction on its sunward side at the
  // start of the run, so that they are as close as they ever come (D195).
  constexpr double MU = HOLLIN_GRAVITATIONAL_PARAMETER_CUBIC_METERS_PER_SECOND_SQUARED;
  constexpr double PHASE = MOONS_START_PHASE_DEGREES * std::numbers::pi / 180.0;
  ValenGroups valen = MakeValenGroups();
  const BodyId cradle =
    valen.system.AddOrbitingBody("Cradle", valen.hollin, Orbit::Circular(CRADLE_ORBIT_KILOMETERS * METERS_PER_KILOMETER, MU, PHASE));
  const BodyId veil =
    valen.system.AddOrbitingBody("Veil", valen.hollin, Orbit::Circular(VEIL_ORBIT_KILOMETERS * METERS_PER_KILOMETER, MU, PHASE));
  valen.system.SetBodyRadius(cradle, CRADLE_RADIUS_KILOMETERS);
  valen.system.SetBodyRadius(veil, VEIL_RADIUS_KILOMETERS);
  return WithFarBodies(std::move(valen));
}

StarSystem MakeValenWithSplint()
{
  StarSystem valen = MakeValen();
  const std::optional<GroupId> marrow = valen.FindGroup("Marrow");
  const std::optional<BodyId> marrowBody = valen.FindBody("Marrow");
  if (!marrow.has_value() || !marrowBody.has_value())
  {
    return valen;
  }
  // Marrow's mass from its radius at a Triton-like density; Splint circles it, prograde.
  const double marrowRadiusMeters = MARROW_RADIUS_KILOMETERS * METERS_PER_KILOMETER;
  const double marrowMu = GRAVITATIONAL_CONSTANT_CUBIC_METERS_PER_KILOGRAM_SECOND_SQUARED * MARROW_DENSITY_KILOGRAMS_PER_CUBIC_METER * 4.0 /
                          3.0 * std::numbers::pi * marrowRadiusMeters * marrowRadiusMeters * marrowRadiusMeters;
  const BodyId splint =
    valen.AddOrbitingBody("Splint", *marrow, Orbit::Circular(SPLINT_ORBIT_KILOMETERS * METERS_PER_KILOMETER, marrowMu, 0.0));
  valen.SetBodyRadius(splint, SPLINT_RADIUS_KILOMETERS);
  return valen;
}

StarSystem MakeValenWithFixedMoons()
{
  // Cradle and Veil on either side of the giant, so that the pair has its listed separation.
  ValenGroups valen = MakeValenGroups();
  const double half = CRADLE_VEIL_KILOMETERS * METERS_PER_KILOMETER / 2.0;
  valen.system.SetBodyRadius(valen.system.AddBody("Cradle", valen.hollin, Vec2{-half, 0.0}), CRADLE_RADIUS_KILOMETERS);
  valen.system.SetBodyRadius(valen.system.AddBody("Veil", valen.hollin, Vec2{half, 0.0}), VEIL_RADIUS_KILOMETERS);
  return WithFarBodies(std::move(valen));
}

} // namespace CommonLogic
