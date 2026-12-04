#pragma once

#include "RulersDesk.h"
#include "Universe.h"

#include <cstdint>

namespace GameLogic
{

// The loads MvpPlan S3.8 measures. Both are stand-ins for what stage 4 makes real, and are built
// for measuring, not for play.

inline constexpr CommonLogic::EmpireId COMPACT_EMPIRE{2};
inline constexpr CommonLogic::EmpireId LANTERN_EMPIRE{3};

inline constexpr std::uint8_t NEIGHBORHOOD_EMPIRES = 20;
inline constexpr int NEIGHBORHOOD_SENSORS_EACH = 10;
inline constexpr int NEIGHBORHOOD_SHIPS_EACH = 30;

/// Adds to the Ruler's desk a fortnight of the foreign traffic section 14 describes, drawn from
/// _seed: a raider base with a guard and a sensor of Pale Harbor's class, and a raid every two days
/// at a random thrust, some of them coasting dark; Compact ships between Brask and Tuve at low burn;
/// and a Lantern Line freighter leaving every three days, Vesper Works to Halla and back in turn. Section 14's base
/// lies off every body Arden has yet, so here it is at Ashfall.
void AddFortnightOfTraffic(RulersDesk& _desk, std::uint64_t _seed, std::uint64_t _stream);

/// Twenty empires on Arden, each with a region and a seat at a random body, ten sensors, and thirty
/// ships, two in three of them flying between random bodies with departures spread over the
/// fortnight before and the fortnight after the start.
[[nodiscard]] Universe MakeNeighborhood(std::uint64_t _seed, std::uint64_t _stream);

} // namespace GameLogic
