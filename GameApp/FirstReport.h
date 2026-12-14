#pragma once

#include "Ids.h"
#include "SeatFeed.h"
#include "SimTime.h"

#include <optional>

namespace GameApp
{

/// When the seat's settler founds, or founded, a colony on _body (C-03): the end of the founding its
/// home base's report gives, while the settler is founding there or flying there to found; or else
/// the founding the seat's own record of the send planned, its flight from home landing and then
/// FOUND_BUILD_DAYS, as the hints read it. Nothing when the seat sent no settler there to found.
[[nodiscard]] std::optional<CommonLogic::SimTime> FoundedAt(const SeatFeed& _feed, CommonLogic::BodyId _body);

/// When the first report of the colony founded on _body can reach the seat (C-03, D51): a governed
/// colony in another group reports by its daily summary, the first sent on the first whole
/// SUMMARY_INTERVAL_HOURS of the run after the founding (CommonLogic::NextOnTheHour), heard after the
/// light from the colony to where the seat is. Nothing once a report of a base there has reached the
/// seat, for a founding in the home group, which joins the home's region, or with no founding there.
[[nodiscard]] std::optional<CommonLogic::SimTime> FirstReportAt(const SeatFeed& _feed, CommonLogic::BodyId _body);

} // namespace GameApp
