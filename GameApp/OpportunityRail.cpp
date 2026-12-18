#include "pch.h"

#include "OpportunityRail.h"

#include "OpportunityOffer.h"
#include "Order.h"
#include "PlaceView.h"
#include "SeatText.h"
#include "Tuning.h"

#include <cstdint>
#include <format>
#include <optional>
#include <string>
#include <vector>

namespace GameApp
{

namespace
{

using CommonLogic::OpportunityKind;
using CommonLogic::OpportunityState;
using CommonLogic::SimDuration;
using CommonLogic::SimTime;

/// "5 materials and 1 propellant", from whole units; empty for none.
[[nodiscard]] std::wstring GoodsText(std::int64_t _materialsTenths, std::int64_t _propellantTenths)
{
  std::wstring text;
  if (_materialsTenths > 0)
  {
    text = UnitsText(_materialsTenths) + (_materialsTenths == CommonLogic::TENTHS_PER_UNIT ? L" material" : L" materials");
  }
  if (_propellantTenths > 0)
  {
    text += (text.empty() ? L"" : L" and ") + UnitsText(_propellantTenths) + L" propellant";
  }
  return text;
}

[[nodiscard]] bool IsTrader(OpportunityKind _kind) noexcept
{
  return _kind == OpportunityKind::TraderOffersPropellant || _kind == OpportunityKind::TraderOffersMaterials;
}

/// What it is, in a few words: "A derelict near Marrow".
[[nodiscard]] std::wstring Title(const CommonLogic::OpportunityReport& _report, const SeatFeed& _feed)
{
  const std::wstring origin = BodyName(*_feed.system, _report.offer.origin);
  switch (_report.offer.kind)
  {
  case OpportunityKind::SurveyFind:
    return std::format(L"A survey find near {}", origin);
  case OpportunityKind::TraderOffersPropellant:
    return L"A trader offers propellant";
  case OpportunityKind::TraderOffersMaterials:
    return L"A trader offers materials";
  case OpportunityKind::Derelict:
    return std::format(L"A derelict near {}", origin);
  case OpportunityKind::BodyWorthClaiming:
    return std::format(L"{}: worth claiming", origin);
  }
  return L"An opportunity";
}

/// What it gives, by the stream's figures (Game/Outpost-Modules.md 3.1).
[[nodiscard]] std::wstring Gives(const CommonLogic::OpportunityReport& _report, const SeatFeed& _feed)
{
  const CommonLogic::OpportunityTuning& tuning = CommonLogic::TuningOf(_report.offer.kind);
  switch (_report.offer.kind)
  {
  case OpportunityKind::SurveyFind:
    return std::format(L"{} hours off the research under way", tuning.researchHours);
  case OpportunityKind::BodyWorthClaiming:
    return std::format(L"a claim on {}, kept for later", BodyName(*_feed.system, _report.offer.origin));
  case OpportunityKind::TraderOffersPropellant:
  case OpportunityKind::TraderOffersMaterials:
  case OpportunityKind::Derelict:
    break;
  }
  return GoodsText(tuning.gainMaterials * CommonLogic::TENTHS_PER_UNIT, tuning.gainPropellant * CommonLogic::TENTHS_PER_UNIT);
}

[[nodiscard]] std::wstring Costs(const CommonLogic::OpportunityReport& _report)
{
  const CommonLogic::OpportunityTuning& tuning = CommonLogic::TuningOf(_report.offer.kind);
  const std::wstring costs =
    GoodsText(tuning.costMaterials * CommonLogic::TENTHS_PER_UNIT, tuning.costPropellant * CommonLogic::TENTHS_PER_UNIT);
  return costs.empty() ? std::wstring(L"Nothing") : costs;
}

/// Whether the seat has sent an answer to _opportunity whose word has not yet come back.
[[nodiscard]] bool Answering(const CommonLogic::PlaceView& _view, std::uint32_t _opportunity)
{
  for (const CommonLogic::OrderRecord& record : _view.Orders())
  {
    if ((record.order.kind == CommonLogic::OrderKind::TakeOpportunity || record.order.kind == CommonLogic::OrderKind::DeclineOpportunity) &&
        record.order.opportunity == _opportunity && !record.resultKnown.has_value())
    {
      return true;
    }
  }
  return false;
}

[[nodiscard]] bool IsOpen(const CommonLogic::OpportunityReading& _reading, const SeatFeed& _feed)
{
  return _reading.report.offer.state == OpportunityState::Open && _feed.now < _reading.report.offer.expires &&
         !Answering(*_feed.view, _reading.report.opportunity);
}

/// What came of one taken, as news; nothing while there is none to tell.
[[nodiscard]] std::optional<RailItem> NewsOf(const CommonLogic::OpportunityReading& _reading, const SeatFeed& _feed)
{
  const CommonLogic::OpportunityReport& report = _reading.report;
  RailItem item;
  item.section = RailSection::News;
  item.at = _reading.received;
  if (report.trade.has_value())
  {
    // D140: the trade is news when the trader's ship docks.
    const CommonLogic::TradeOutcome& trade = *report.trade;
    item.title = L"The trader's ship docked";
    item.detail = trade.traded ? std::format(L"It brought {} and took {}.", GoodsText(trade.gotMaterialsTenths, trade.gotPropellantTenths),
                                             GoodsText(trade.gaveMaterialsTenths, trade.gavePropellantTenths))
                               : std::wstring(L"The stores could not pay above their reserves: nothing changed hands.");
    item.at = trade.docked;
    return item;
  }
  switch (report.offer.state)
  {
  case OpportunityState::Taken:
    item.title = Title(report, _feed) + L": taken";
    item.detail = IsTrader(report.offer.kind) ? std::wstring(L"The trader's ship is on its way. The goods change hands when it docks.")
                                              : Gives(report, _feed) + L".";
    return item;
  case OpportunityState::Lapsed:
    item.title = Title(report, _feed) + L": lapsed";
    item.detail = IsTrader(report.offer.kind) ? std::wstring(L"No trader's ship could be sent.")
                                              : std::wstring(L"The stores could not pay above their reserves when your answer landed.");
    return item;
  case OpportunityState::OnItsWay:
  case OpportunityState::Open:
  case OpportunityState::Taking:
  case OpportunityState::Declined:
  case OpportunityState::Expired:
    break;
  }
  return std::nullopt;
}

} // namespace

void ReadTrader(const SeatFeed& _feed, bool _home, BaseSnapshot& _base)
{
  _base.traderDocked.reset();
  if (!_home || !_feed.Ready())
  {
    return;
  }
  for (const CommonLogic::OpportunityReading& reading : _feed.view->Opportunities())
  {
    const std::optional<CommonLogic::TradeOutcome>& trade = reading.report.trade;
    if (trade.has_value() && trade->docked <= _feed.now && (!_base.traderDocked.has_value() || trade->docked > *_base.traderDocked))
    {
      _base.traderDocked = trade->docked;
    }
  }
}

std::vector<CommonLogic::BodyId> OpenOfferPlaces(const SeatFeed& _feed)
{
  std::vector<CommonLogic::BodyId> places;
  if (_feed.view == nullptr || _feed.system == nullptr)
  {
    return places;
  }
  for (const CommonLogic::OpportunityReading& reading : _feed.view->Opportunities())
  {
    if (IsOpen(reading, _feed))
    {
      places.push_back(reading.report.offer.origin);
    }
  }
  return places;
}

std::vector<RailItem> OpportunityRailItems(const SeatFeed& _feed)
{
  std::vector<RailItem> items;
  if (_feed.view == nullptr || _feed.system == nullptr)
  {
    return items;
  }
  for (const CommonLogic::OpportunityReading& reading : _feed.view->Opportunities())
  {
    if (IsOpen(reading, _feed))
    {
      // An open offer is a decision, decided by when it expires (D120; ADR-033 records the choice).
      RailItem item;
      item.section = RailSection::Offer;
      item.title = Title(reading.report, _feed);
      item.detail = std::format(L"Gives {}. Costs {}.", Gives(reading.report, _feed), Costs(reading.report));
      item.decideBy = reading.report.offer.expires;
      item.expires = true;
      item.jump = {RailJump::Kind::Opportunity, reading.report.opportunity};
      items.push_back(std::move(item));
    }
    else if (std::optional<RailItem> news = NewsOf(reading, _feed); news.has_value())
    {
      items.push_back(std::move(*news));
    }
  }
  return items;
}

std::optional<OpportunityCard> OpportunityCardFor(const SeatFeed& _feed, const SeatOrders& _orders, std::uint32_t _opportunity,
                                                  SimDuration _startSinceMonday)
{
  if (_feed.view == nullptr || _feed.system == nullptr)
  {
    return std::nullopt;
  }
  const CommonLogic::OpportunityReading* reading = _feed.view->FindOpportunity(_opportunity);
  if (reading == nullptr)
  {
    return std::nullopt;
  }
  const CommonLogic::OpportunityReport& report = reading->report;
  OpportunityCard card;
  card.opportunity = _opportunity;
  card.title = Title(report, _feed);
  card.gives = Gives(report, _feed);
  card.costs = Costs(report);
  card.expires = report.offer.expires;
  card.answerable = IsOpen(*reading, _feed);
  card.note = IsTrader(report.offer.kind)
                ? std::wstring(L"Taken, a trader's ship comes to the base, hours later. The goods change hands when it docks, if the "
                               L"stores can pay above their reserves then.")
                : std::wstring(L"Paid from the stores above their reserves when your answer lands. If they cannot pay, it lapses.");
  CommonLogic::OrderRequest request;
  request.kind = CommonLogic::OrderKind::TakeOpportunity;
  request.recipient = report.region;
  request.opportunity = _opportunity;
  if (const std::optional<CommonLogic::OrderMoments> moments = _orders.Draft(request); moments.has_value())
  {
    card.lands = std::format(L"Arrives there {}. You hear the result from {}.", ClockText(moments->lands, _feed.now, _startSinceMonday),
                             ClockText(moments->resultKnown, _feed.now, _startSinceMonday));
  }
  return card;
}

void AddOpportunityOrders(BaseOrders& _base, const SeatFeed& _feed, const SeatOrders& _orders, SimDuration _startSinceMonday)
{
  _base.opportunityCard = [_feed, _orders, _startSinceMonday](std::uint32_t _opportunity)
  { return OpportunityCardFor(_feed, _orders, _opportunity, _startSinceMonday); };
  _base.answerOpportunity = [_feed, _orders](std::uint32_t _opportunity, bool _take)
  {
    const CommonLogic::OpportunityReading* reading = _feed.view != nullptr ? _feed.view->FindOpportunity(_opportunity) : nullptr;
    if (reading == nullptr || !IsOpen(*reading, _feed))
    {
      return false;
    }
    CommonLogic::OrderRequest request;
    request.kind = _take ? CommonLogic::OrderKind::TakeOpportunity : CommonLogic::OrderKind::DeclineOpportunity;
    request.recipient = reading->report.region;
    request.opportunity = _opportunity;
    return _orders.Submit(request, CommonLogic::OrderOrigin::Offer).has_value();
  };
}

} // namespace GameApp
