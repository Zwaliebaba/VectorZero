#pragma once

#include "Sensing.h"
#include "SimTime.h"
#include "StarSystem.h"
#include "Tuning.h"
#include "Vec2.h"

#include <cstdint>
#include <optional>
#include <span>

namespace CommonLogic
{

/// What a settlement is, which sets its siege clock (section 13). The values are saved.
enum class SettlementKind : std::uint8_t
{
  Outpost = 0,   // falls after OUTPOST_SIEGE_CLOCK_HOURS
  Developed = 1, // after DEVELOPED_SIEGE_CLOCK_HOURS
  Home = 2       // cannot fall: plundered after HOME_PLUNDER_CLOCK_DAYS, and the clock restarts
};

[[nodiscard]] constexpr SimDuration SiegeClock(SettlementKind _kind) noexcept
{
  switch (_kind)
  {
  case SettlementKind::Outpost:
    return SimDuration::Hours(OUTPOST_SIEGE_CLOCK_HOURS);
  case SettlementKind::Developed:
    return SimDuration::Hours(DEVELOPED_SIEGE_CLOCK_HOURS);
  case SettlementKind::Home:
    return SimDuration::Days(HOME_PLUNDER_CLOCK_DAYS);
  }
  return {};
}

/// The one line the desk and the regions screen reduce a settlement's budget to (section 13). The
/// values are saved.
enum class ResponseLine : std::uint8_t
{
  HoldsWithoutYou = 0,  // a force of its region can reach it within its clock, on the governor's word
  InReach = 1,          // help sent on the ruler's word arrives within the warning and the clock
  CannotBeRelieved = 2, // nothing the ruler can send arrives in time
};

/// A settlement's response budget (S4.3, D42): the shortest warning a dark approach could give, its
/// clock, and how long help needs, counting the report's flight to the seat and the order's flight
/// back.
struct ResponseBudget
{
  SimDuration shortestWarning;
  SimDuration clock;
  std::optional<SimDuration> help; // nothing when no force can be sent
  ResponseLine line = ResponseLine::CannotBeRelieved;
};

/// The shortest warning a dark approach to _settlement could give at _now: the longest, over the
/// sensors of _cover, of the time a contact coasting in from the edge of a sensor's coasting reach
/// needs to brake to the settlement at 1 g. A sensor at a distance d from the settlement, with a
/// coasting reach r greater than d, gives the square root of 2 (r - d) / g; one that does not reach
/// the settlement gives none.
[[nodiscard]] SimDuration ShortestWarning(const StarSystem& _system, BodyId _settlement, std::span<const SensorCover> _cover, SimTime _now);

/// What a reader knows that the budget is worked out from: the settlement, its kind, its region's
/// governor, the reader's sensors, where the reader's seat is, and where each of its forces that
/// is docked is docked. A force in flight cannot be sent, so it is not among _helpers.
struct ResponseInputs
{
  BodyId settlement;
  SettlementKind kind = SettlementKind::Outpost;
  BodyId governor; // the body of the region's governor, who sends its own forces without the seat
  std::span<const SensorCover> cover;
  std::span<const BodyId> helpers;
  Vec2 seatMeters;
};

/// The budget at _now. Help is the soonest any helper not at the settlement could arrive at 1 g
/// after the settlement's report has reached the seat and the order has reached the helper. The
/// line is "holds without you" when a helper in the settlement's group, not at the settlement,
/// arrives within the clock on the governor's word; "in reach" when help is no longer than the
/// warning and the clock together; and "cannot be relieved" otherwise.
[[nodiscard]] ResponseBudget AssessResponse(const StarSystem& _system, const ResponseInputs& _inputs, SimTime _now,
                                            std::int32_t _delayScaleHundredths);

} // namespace CommonLogic
