#pragma once

#include "Ids.h"
#include "PlaceView.h"
#include "RunLog.h"
#include "SimTime.h"

#include <cstddef>
#include <optional>
#include <string>
#include <vector>

namespace GameLogic
{

class Universe;

/// D50's first session asks for this many things in flight, beside a standing answer (SA.10).
inline constexpr std::size_t FIRST_SESSION_THINGS_IN_FLIGHT = 3;

/// One thing the player has set going and that has not yet come back: what it is, and when it is
/// due, where the run knows yet.
struct InFlight
{
  std::string what; // "Mine 2", "Research: survey ship", "Survey ship built", "Settler flying to Veil", "Derelict taken"
  std::optional<CommonLogic::SimTime> due; // nothing while it waits its turn
};

/// What _empire has in flight at _now (SA.10, ADR-038): each build in its outposts' queues, under way
/// or waiting; each item of its research, under way or waiting; each ship ordered at its Shipyards;
/// each of its ships flying; and each opportunity its seat took whose outcome is still pending (C-41):
/// the answer on its way to the region that carries it out, or a trader's call whose ship has yet to
/// dock. A trader's ship is the trader's, not the player's doing, and is not counted as a ship: its
/// call is the opportunity's. In the order of that list, each in its queue's order.
[[nodiscard]] std::vector<InFlight> ThingsInFlight(const Universe& _universe, CommonLogic::EmpireId _empire, CommonLogic::SimTime _now);

/// What the first survey leads to (D192, amended): while the empire's survey ship flies to its first
/// survey and the seat has heard none, "then: survey ship on to Marrow, after Veil is heard", its next
/// body chosen by the hints' rule (CommonLogic::NextSurveyTarget). Nothing otherwise.
[[nodiscard]] std::optional<std::string> OnwardSurvey(const Universe& _universe, CommonLogic::SeatId _seat, CommonLogic::EmpireId _empire,
                                                      CommonLogic::SimTime _now);

/// When the seat whose view is _view first sent a change of standing answer, if it has: what D50
/// means by setting one, which measures what the player did, not when the order landed.
[[nodiscard]] std::optional<CommonLogic::SimTime> StandingAnswerFirstSent(const CommonLogic::PlaceView& _view) noexcept;

/// The row of Milestones.csv for D50's first session, if _seat's empire has reached it at _now: at
/// least FIRST_SESSION_THINGS_IN_FLIGHT things in flight, and a standing answer sent. Its detail
/// names each thing and when it is due, from _now, so the spread D50 asks for can be read.
[[nodiscard]] std::optional<CommonLogic::MilestoneRecord> FirstSessionAt(const Universe& _universe, CommonLogic::SeatId _seat,
                                                                         CommonLogic::EmpireId _empire, CommonLogic::SimTime _now);

} // namespace GameLogic
