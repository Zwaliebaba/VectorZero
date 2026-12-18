#pragma once

#include "StarSystem.h"

namespace CommonLogic
{

/// Valen's gravitational parameter: one solar mass, as Arden's. The design gives Valen no mass;
/// nothing in stage A flies far enough round it for the choice to show (ADR-033).
inline constexpr double VALEN_GRAVITATIONAL_PARAMETER_CUBIC_METERS_PER_SECOND_SQUARED = 1.32712440018e20;

/// Jupiter's gravitational parameter (JPL), the unit Hollin's mass is given in.
inline constexpr double JUPITER_GRAVITATIONAL_PARAMETER_CUBIC_METERS_PER_SECOND_SQUARED = 1.26686534e17;

/// Hollin is a super-Jupiter of eight Jupiter masses (D193), under the deuterium-burning limit of
/// about 13. Its Hill radius at 8.6 AU is 1.175 AU, so Marrow at 0.6 AU (0.51 of it) and the
/// raiders' base at 0.5 AU (0.43) are distant moons inside the retrograde stability limit of about
/// 0.7 Hill radii (Hamilton and Burns 1991), and both orbit it retrograde.
inline constexpr double HOLLIN_MASS_JUPITERS = 8.0;
inline constexpr double HOLLIN_GRAVITATIONAL_PARAMETER_CUBIC_METERS_PER_SECOND_SQUARED =
  HOLLIN_MASS_JUPITERS * JUPITER_GRAVITATIONAL_PARAMETER_CUBIC_METERS_PER_SECOND_SQUARED;

/// The system of the overhaul's first playable (D107, Game/Outpost-Modules.md 3.1): three bound groups, two
/// round the star Valen and one round Hollin, with the working names of D107.
///
/// - Hollin: the home group, a super-Jupiter at 8.6 AU (D193), with two real moons on prograde
///   circles round it (D195): Cradle, the moon the run starts on, at 2.0 million km and a period of
///   6.46 days, and Veil, the near moon, at 2.4 million km and 8.49 days. They start in conjunction
///   on Hollin's sunward side, 400,000 km apart, and are never closer; every 27.0 days they are
///   4.4 million km apart on opposite sides. The giant itself is not a body: no settlement stands on
///   it, as none stands on Arden's Oro.
/// - Marrow: an unclaimed group of one body in stage A's runs, a distant moon of Hollin (D193): a retrograde circle
///   of 0.6 AU round Hollin's centre, straight out from Valen at the start of the run. It keeps
///   0.6 AU from Hollin exactly, and turns about 4 degrees round it in three weeks.
/// - Tessaly: the far group of stage B, with the body Tessaly Reach, 34.8 AU outside Hollin and in
///   line with it at the start of the run. Nothing in stage A goes there.
///
/// The raiders' base, a distant moon of Hollin half an AU out, is not part of the geography: it is
/// a raid plan's lone body (section 14, ADR-014), which the scenario adds (FirstWeek.h).
[[nodiscard]] StarSystem MakeValen();

/// Valen as runs saved before D195 hold it: the same, but with Cradle and Veil at fixed offsets
/// 400,000 km apart either side of Hollin's centre (SystemKind::ValenFixedMoons, ADR-044).
[[nodiscard]] StarSystem MakeValenWithFixedMoons();

/// Valen as stage B's runs hold it (D160, ADR-063): MakeValen's, with Marrow's second body, Splint,
/// a small rock on a prograde circle round Marrow, numbered after Valen's own four bodies. A stage-A
/// run carried into B keeps MakeValen's, without it: its raiders' base is the body Splint would be.
/// The seat is told of MakeValen's until stage B starts (D248, GameLogic::SeatSystemAt).
[[nodiscard]] StarSystem MakeValenWithSplint();

} // namespace CommonLogic
