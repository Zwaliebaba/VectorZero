#pragma once

#include "Flight.h"
#include "Ids.h"
#include "OperationPlan.h"
#include "OutpostReport.h"
#include "SimTime.h"
#include "StarSystem.h"

#include <cstdint>
#include <optional>

namespace CommonLogic
{

/// What the seat is shown of a strike its base's guard ships fly together, before it sends it: the
/// moments of the flight, when word of the fight is due, when the ships are home, and what it costs.
/// The server's preview of the same order agrees with it to the millisecond.
struct StrikePreview
{
  SimTime leaves;
  SimTime turnsRound;
  SimTime arrives;
  SimTime wordDue;             // when word of the fight reaches the seat's body
  std::optional<SimTime> home; // when it is home: ReturnByDate, or ReturnAfterEngagement if it fights as it arrives; none for Stay
  std::int64_t propellantTenths = 0;
};

/// Whether _ship, as its base's report has it, can fly a strike that leaves _base at _leaves: a guard
/// ship docked there then. A guard ship that has flown is reported as flying after it has landed, so
/// one whose flight ends at _base by _leaves is docked there. The server's preview reads the seat's
/// report by this.
[[nodiscard]] bool CanStrikeFrom(const ShipReport& _ship, BodyId _base, SimTime _leaves) noexcept;

/// How a strike of _ships flies is its plan's Profile. _from: the base; _seat: the body the seat is at; _strengthPoints: total. Nothing when no such flight can be planned.
[[nodiscard]] std::optional<StrikePreview> PreviewStrike(const StarSystem& _system, BodyId _from, BodyId _target, BodyId _seat,
                                                         std::int32_t _strengthPoints, const FlightProfile& _profile, EndCondition _end,
                                                         SimTime _returnBy, SimTime _leaves);

} // namespace CommonLogic
