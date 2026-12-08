#pragma once

#include "StarSystem.h"

namespace CommonLogic
{

/// Valen's gravitational parameter: one solar mass, as Arden's. The design gives Valen no mass;
/// nothing in stage A flies far enough round it for the choice to show (ADR-033).
inline constexpr double VALEN_GRAVITATIONAL_PARAMETER_CUBIC_METERS_PER_SECOND_SQUARED = 1.32712440018e20;

/// The system of the overhaul's first playable (D107, Overhaul.md 3.1): three bound groups round
/// the star Valen, with the working names of D107.
///
/// - Hollin: the home group, a gas giant at 8.6 AU, with Cradle, the moon the run starts on, and
///   Veil, the near moon, 400,000 km apart about its centre. The giant itself is not a body: no
///   settlement stands on it, as none stands on Arden's Oro.
/// - Marrow: an unclaimed group of one body, on an orbit of its own 0.6 AU outside Hollin's and in
///   line with it at the start of the run (D185). No two groups share an orbit. Over the three
///   weeks of A and B the two drift about 19,000 km further apart, so they stay 0.6 AU apart to
///   well under 0.1%.
/// - Tessaly: the far group of stage B, with the body Tessaly Reach, 34.8 AU outside Hollin and in
///   line with it at the start of the run. Nothing in stage A goes there.
///
/// The raiders' base, half an AU from Hollin, is not part of the geography: it is a raid plan's
/// lone body (section 14, ADR-014), which the scenario adds (FirstWeek.h).
[[nodiscard]] StarSystem MakeValen();

} // namespace CommonLogic
