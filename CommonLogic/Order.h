#pragma once

#include "Catalogue.h"
#include "Fight.h"
#include "Ids.h"
#include "Situation.h"
#include "SimTime.h"

#include <cstdint>

namespace NeuronCore
{
class SaveArchive;
}

namespace CommonLogic
{

/// What an order asks. The values are saved, so they are never renumbered. Stage 4 adds the
/// operations and the plain orders of section 12 after these.
enum class OrderKind : std::uint8_t
{
  AskForDetail = 0,      // a governor, or a force's commander, reports its forces and its stores
  SetStandingAnswer = 1, // a governor: the response becomes the region's standing answer to its situation
  SetAcceptedOdds = 2,   // a governor: the odds become the region's
  Answer = 3             // a governor: the response answers the situation of the premise, if it still stands
};

inline constexpr std::uint8_t ORDER_KIND_COUNT = 4;

/// Whether only a region's governor can be sent an order of _kind.
[[nodiscard]] constexpr bool IsForGovernors(OrderKind _kind) noexcept
{
  return _kind != OrderKind::AskForDetail;
}

/// How long an order takes to carry out once it has landed. A governor answers a request for
/// detail, and takes a change of doctrine or an answer, at once.
[[nodiscard]] constexpr SimDuration CarryOutDuration(OrderKind /*_kind*/) noexcept
{
  return SimDuration::Milliseconds(0);
}

/// What the seat wants done, and by whom: a region's governor or a force's commander. The fields
/// after the recipient are read only by the kinds that need them.
struct OrderRequest
{
  OrderKind kind = OrderKind::AskForDetail;
  PlaceId recipient;
  Response response = Response::StandTo;     // SetStandingAnswer, Answer
  AcceptedOdds odds = DEFAULT_ACCEPTED_ODDS; // SetAcceptedOdds
  SituationSubject premise{};                // Answer: what it answers; it lapses without it (D41)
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
  Response response = Response::StandTo;
  AcceptedOdds odds = DEFAULT_ACCEPTED_ODDS;
  SituationSubject premise{};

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
