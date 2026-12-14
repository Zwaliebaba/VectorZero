#pragma once

#include "BaseModel.h"
#include "SeatFeed.h"
#include "SimTime.h"

#include <vector>

namespace GameApp
{

// The outcome of an order, told on the rail (P-06, C-07): what a survey ship found, and a settler
// landed. Read from the seat's view alone, as every one of the seat's rail items is.

/// A line in "News" for each survey the seat has heard of a body not its own: "Veil surveyed",
/// "4 build sites, all free". One for each settler the seat's reports show founding: "Settler landed
/// at Marrow", once the light of the landing can have reached the seat, and dated then (D50, D193).
/// A colony's landing says when its first report can come: "First report about Day 22 09:00"
/// (C-03's FirstReportAt). Each jumps to its body; its clock reads from _startSinceMonday.
[[nodiscard]] std::vector<RailItem> OutcomeRailItems(const SeatFeed& _feed, CommonLogic::SimDuration _startSinceMonday);

} // namespace GameApp
