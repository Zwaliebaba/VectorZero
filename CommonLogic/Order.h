#pragma once

#include "Ids.h"
#include "SimTime.h"

#include <cstdint>

namespace NeuronCore
{
class SaveArchive;
}

namespace CommonLogic
{

/// What an order asks. The values are saved, so they are never renumbered. Stage 3 has one plain
/// order; stage 4 adds the operations and the rest (section 12).
enum class OrderKind : std::uint8_t
{
  AskForDetail = 0, // a governor, or a force's commander, reports its forces and its stores
};

inline constexpr std::uint8_t ORDER_KIND_COUNT = 1;

/// How long an order takes to carry out once it has landed. A governor answers a request for
/// detail at once.
[[nodiscard]] constexpr SimDuration CarryOutDuration(OrderKind _kind) noexcept
{
  switch (_kind)
  {
  case OrderKind::AskForDetail:
    return SimDuration::Milliseconds(0);
  }
  return SimDuration::Milliseconds(0);
}

/// What the seat wants done, and by whom: a region's governor or a force's commander.
struct OrderRequest
{
  OrderKind kind = OrderKind::AskForDetail;
  PlaceId recipient;
};

/// An order as it was sent: a message that travels to its recipient, is acknowledged when it
/// lands, and is answered when it is done.
struct Order
{
  std::uint64_t id = 0;
  OrderKind kind = OrderKind::AskForDetail;
  SeatId seat;
  PlaceId recipient;
  SimTime sent;

  void Serialize(NeuronCore::SaveArchive& _archive);
};

/// The four named moments of an order's path (MvpPlan 3.5): it lands; its acknowledgement reaches
/// the seat; it is done; the report that it is done reaches the seat.
struct OrderMoments
{
  SimTime lands;
  SimTime acknowledged;
  SimTime done;
  SimTime resultKnown;

  /// Worked out from where the seat believes a moving recipient is, rather than from where a body
  /// must be: the recipient may since have been given other orders.
  bool estimated = false;

  void Serialize(NeuronCore::SaveArchive& _archive);
};

} // namespace CommonLogic
