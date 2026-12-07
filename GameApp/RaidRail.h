#pragma once

#include "BaseModel.h"
#include "SeatFeed.h"
#include "SimTime.h"

#include <cstdint>
#include <optional>
#include <vector>

namespace GameApp
{

// The rail's threats and answers, read from the seat's Briefing (ADR-036): the model the old
// Briefing reads (ADR-013), worked out from the seat's view and nothing else, so that the rail shows
// no number the rules do not compute and says only what the seat knows (D49). Its clocks read from
// the run's own start, which the base view passes in.

/// The rail's items from the Briefing of _feed:
/// - "Needs you" and "Yours to change": decisions, each jumping to its answer sheet;
/// - "In motion": orders in flight, due when their word is heard;
/// - "Handled for you", a raid that is over and a last transmission: news.
/// "Worth a look" is not on the rail yet (ADR-036).
[[nodiscard]] std::vector<RailItem> RaidRailItems(const SeatFeed& _feed, CommonLogic::SimDuration _startSinceMonday);

/// The answer sheet of the _situation-th situation of _feed's view: open while unanswered and not
/// ended; nothing otherwise.
[[nodiscard]] std::optional<AnswerOffer> AnswerOfferFor(const SeatFeed& _feed, const SeatOrders& _orders, std::uint32_t _situation,
                                                        CommonLogic::SimDuration _startSinceMonday);

/// Fills the answer half of _base: the sheet, the answer and the standing answer, sent as the seat's
/// orders through _orders. _feed's view, brief and system must outlive _base.
void AddAnswerOrders(BaseOrders& _base, const SeatFeed& _feed, const SeatOrders& _orders, CommonLogic::SimDuration _startSinceMonday);

} // namespace GameApp
