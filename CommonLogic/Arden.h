#pragma once

#include "StarSystem.h"

namespace CommonLogic
{

/// Arden's gravitational parameter: one solar mass. The design gives Arden no mass; this is the
/// value that, with the orbits below, gives the journey times of section 12 (ADR-004).
inline constexpr double ARDEN_GRAVITATIONAL_PARAMETER_CUBIC_METERS_PER_SECOND_SQUARED = 1.32712440018e20;

/// The system of the scenario (MvpPlan section 12): three bound groups round the star Arden.
///
/// - Home: the moons of the giant Oro, at 5.2 AU. Halla, Brask and Tuve.
/// - Vesper: a cluster of icy rocks at 2.8 AU, in line with Oro at the start of the run, so that
///   the two are 2.4 AU and twenty light-minutes apart. Vesper Works, Vesper Cut and Ashfall.
/// - The Pale: a cluster of dwarf worlds placed five light-hours from both Home and Vesper at the
///   start of the run, which puts it about 36.3 AU from Arden, trailing the other two in their
///   orbits. Pale Harbor and Farpoint.
///
/// Inside each group the bodies hold the separations section 12 lists, about the group's centre.
[[nodiscard]] StarSystem MakeArden();

} // namespace CommonLogic
