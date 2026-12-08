#pragma once

#include "BaseModel.h"
#include "ChamberlainHint.h"
#include "SeatFeed.h"
#include "SimTime.h"

#include <string>
#include <vector>

namespace GameApp
{

// The chamberlain's hints on the rail (D118, SA.7, ADR-042): CommonLogic::ChamberlainHintsAt says
// which are shown and what each points at; this says it in words, in D182's hint style, and turns
// what it points at into the jump a tap on its card makes.

/// The rail item of _hint: its words, and where a tap on it lands. Its clocks read from _startSinceMonday.
[[nodiscard]] RailItem HintRailItem(const CommonLogic::ChamberlainHint& _hint, const SeatFeed& _feed,
                                    CommonLogic::SimDuration _startSinceMonday);

/// The hints shown at _feed's now, as rail items, at most CommonLogic::MAX_SHOWN_HINTS. Their clocks read
/// from the run's start, _startSinceMonday, as the rest of the rail's do.
[[nodiscard]] std::vector<RailItem> ChamberlainRailItems(const SeatFeed& _feed, CommonLogic::SimDuration _startSinceMonday);

} // namespace GameApp
