#pragma once

#include "BaseModel.h"
#include "SeatFeed.h"
#include "SimTime.h"

#include <cstdint>
#include <optional>
#include <vector>

namespace GameApp
{

// The rail's opportunities (D120, ADR-033), read from the seat's reports of the stream and nothing
// else: an open offer is a decision whose decide-by is when it expires; what came of one taken, and
// a trade when the trader's ship docks (D140), are news. The sheet's clocks read from the run's own start.

/// The rail's items from the opportunities _feed's view has heard of.
[[nodiscard]] std::vector<RailItem> OpportunityRailItems(const SeatFeed& _feed);

/// The places where an offer is open now: each open offer's origin (M44).
[[nodiscard]] std::vector<CommonLogic::BodyId> OpenOfferPlaces(const SeatFeed& _feed);

/// The offer sheet of the stream's _opportunity-th opportunity, as the seat has heard of it.
[[nodiscard]] std::optional<OpportunityCard> OpportunityCardFor(const SeatFeed& _feed, const SeatOrders& _orders,
                                                                std::uint32_t _opportunity, CommonLogic::SimDuration _startSinceMonday);

/// Fills the opportunity half of _base: the offer sheet, and taking or declining, sent as the seat's
/// orders through _orders. _feed's view and system must outlive _base.
/// When the trader's ship last docked at the home base, as the seat heard it (D125, D140): it calls at home alone. The
/// station shows it at a berth for a while after (C-18). Nothing for any other base, or before it first calls.
void ReadTrader(const SeatFeed& _feed, bool _home, BaseSnapshot& _base);

void AddOpportunityOrders(BaseOrders& _base, const SeatFeed& _feed, const SeatOrders& _orders, CommonLogic::SimDuration _startSinceMonday);

} // namespace GameApp
