#pragma once

#include "BaseModel.h"
#include "SeatFeed.h"
#include "SimTime.h"

#include <cstdint>
#include <optional>
#include <vector>

namespace GameApp
{

// The rail's requests (D114, SB.6, ADR-062), read from the requests the seat has heard of and its own
// orders: each request it has not answered is a decision, which its sheet sends as drafted, alters
// in the seat's editor, or refuses (D243). The drafts are CommonLogic's, from the seat's view (ADR-061).

/// The rail's items for the requests _feed's view has heard of and not answered.
[[nodiscard]] std::vector<RailItem> RequestRailItems(const SeatFeed& _feed);

/// The request sheet of the universe's _request-th request, as the seat has heard of it.
[[nodiscard]] std::optional<RequestCard> RequestCardFor(const SeatFeed& _feed, const SeatOrders& _orders, std::uint32_t _request,
                                                        CommonLogic::SimDuration _startSinceMonday);

/// Fills the request half of _base: the request sheet, and sending or answering, as the seat's orders
/// through _orders. _feed's view and system must outlive _base.
void AddRequestOrders(BaseOrders& _base, const SeatFeed& _feed, const SeatOrders& _orders, CommonLogic::SimDuration _startSinceMonday);

} // namespace GameApp
