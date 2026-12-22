#pragma once

#include "Ledger.h"
#include "OperationPlan.h"
#include "Order.h"
#include "PlaceView.h"
#include "RunLog.h"
#include "SeatBrief.h"
#include "SeatText.h"
#include "SimTime.h"
#include "StarSystem.h"
#include "Tuning.h"
#include "VisitTracker.h"

#include <cstdint>
#include <functional>
#include <optional>

namespace GameApp
{

/// What the seat screens read on one frame, and nothing else (MvpPlan 3.5, ADR-016): the seat's
/// view, its brief, where it is, the client's own map of Arden and the client's clock. None of it
/// is the truth: the view changes only as messages reach the seat.
struct SeatFeed
{
  const CommonLogic::PlaceView* view = nullptr;
  const CommonLogic::SeatBrief* brief = nullptr;
  const CommonLogic::StarSystem* system = nullptr; // the client's Arden, never the world's (ADR-014)
  CommonLogic::SimTime now;
  CommonLogic::SeatLocation location;
  std::int32_t delayScaleHundredths = CommonLogic::LIGHT_DELAY_SCALE_HUNDREDTHS;
  std::optional<Absence> absence; // the last time the player was away, once back; from VisitTracker
  // When the run starts, counted from the Monday 00:00 of its first day, for every clock the map reads:
  // 07:00 for the Ruler's Desk (MvpPlan 3.2), FIRST_WEEK_START_HOUR for the first week (ADR-035).
  CommonLogic::SimDuration startSinceMonday = CommonLogic::SimDuration::Hours(RUN_START_HOUR);

  [[nodiscard]] bool Ready() const noexcept
  {
    return view != nullptr && brief != nullptr && system != nullptr;
  }

  /// The light between the seat and _region's governor.
  [[nodiscard]] CommonLogic::SeatLink LinkTo(const CommonLogic::BriefRegion& _region) const
  {
    return {location, _region.governor, delayScaleHundredths};
  }
};

/// What the seat screens may do: draft an order, preview an operation, and send either, as the
/// seat, now, saying what prompted it (C-01). Each is the server's, reached through the run host;
/// an empty one does nothing.
struct SeatOrders
{
  std::function<std::optional<CommonLogic::OrderMoments>(const CommonLogic::OrderRequest&)> draft;
  std::function<std::optional<CommonLogic::OperationPreview>(const CommonLogic::OrderRequest&)> preview;
  std::function<std::optional<std::uint64_t>(const CommonLogic::OrderRequest&, CommonLogic::OrderOrigin)> submit;

  [[nodiscard]] std::optional<CommonLogic::OrderMoments> Draft(const CommonLogic::OrderRequest& _request) const
  {
    return draft ? draft(_request) : std::nullopt;
  }
  [[nodiscard]] std::optional<CommonLogic::OperationPreview> Preview(const CommonLogic::OrderRequest& _request) const
  {
    return preview ? preview(_request) : std::nullopt;
  }
  std::optional<std::uint64_t> Submit(const CommonLogic::OrderRequest& _request, CommonLogic::OrderOrigin _origin) const
  {
    return submit ? submit(_request, _origin) : std::nullopt;
  }
};

/// _orders, with what the player would have begun counted as a chamberlain's hint's: sent from a screen
/// the hint opened (C-01, D280). With _which, only the orders it names are; without, every one. An order
/// a card began keeps its card's origin.
[[nodiscard]] inline SeatOrders PromptedByHint(SeatOrders _orders, std::function<bool(const CommonLogic::OrderRequest&)> _which = {})
{
  if (_orders.submit)
  {
    _orders.submit = [submit = std::move(_orders.submit), which = std::move(_which)](const CommonLogic::OrderRequest& _request,
                                                                                     CommonLogic::OrderOrigin _origin)
    {
      const bool prompted = _origin == CommonLogic::OrderOrigin::Player && (!which || which(_request));
      return submit(_request, prompted ? CommonLogic::OrderOrigin::Hint : _origin);
    };
  }
  return _orders;
}

} // namespace GameApp
