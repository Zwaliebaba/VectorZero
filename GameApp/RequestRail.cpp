#include "pch.h"

#include "RequestRail.h"

#include "Order.h"
#include "PlaceView.h"
#include "RequestDraft.h"
#include "SeatText.h"
#include "Tuning.h"

#include <algorithm>
#include <cstdint>
#include <format>
#include <optional>
#include <string>
#include <vector>

namespace GameApp
{

namespace
{

using CommonLogic::RequestAnswer;
using CommonLogic::RequestKind;
using CommonLogic::SimDuration;

/// Whether the seat has answered _request: it answers once, and its order record says so.
[[nodiscard]] bool Answered(const CommonLogic::PlaceView& _view, std::uint32_t _request)
{
  return std::ranges::any_of(_view.Orders(), [_request](const CommonLogic::OrderRecord& _record)
                             { return _record.order.kind == CommonLogic::OrderKind::AnswerRequest && _record.order.request == _request; });
}

/// Who asks, and for what: "Marrow asks for reinforcements".
[[nodiscard]] std::wstring Title(const CommonLogic::RequestReport& _report, const SeatFeed& _feed)
{
  const std::wstring colony = BodyName(*_feed.system, _report.body);
  switch (_report.about.kind)
  {
  case RequestKind::Reinforcements:
    return colony + L" asks for reinforcements";
  case RequestKind::Project:
    return colony + L" asks for a new project";
  case RequestKind::Goods:
    return colony + L" asks for goods";
  case RequestKind::Found:
    return colony + L" asks to found";
  }
  return colony + L" asks";
}

/// Why it asks, as the governor put it.
[[nodiscard]] std::wstring Asks(const CommonLogic::RequestReport& _report, const SeatFeed& _feed, SimDuration _startSinceMonday)
{
  const CommonLogic::GovernorRequest& about = _report.about;
  const std::wstring colony = BodyName(*_feed.system, _report.body);
  switch (about.kind)
  {
  case RequestKind::Reinforcements:
    return std::format(L"A raid of strength {} could reach {} from {}.", about.raidPoints, colony,
                       DayClockText(about.raidArrives, _startSinceMonday));
  case RequestKind::Project:
    return std::format(L"Its governor would build {} {} next.", Widen(CommonLogic::ModuleName(about.module)), about.level);
  case RequestKind::Goods:
    return std::format(L"Its store of {} is below its reserve.", ResourceName(about.good));
  case RequestKind::Found:
    return std::format(L"Its governor would found a settlement in {}'s group.", colony);
  }
  return {};
}

/// The drafted order, in a few words, or why there is none.
[[nodiscard]] std::wstring Offers(const CommonLogic::RequestReport& _report, const std::optional<CommonLogic::OrderRequest>& _drafted,
                                  const SeatFeed& _feed)
{
  const std::wstring colony = BodyName(*_feed.system, _report.body);
  if (!_drafted.has_value())
  {
    switch (_report.about.kind)
    {
    case RequestKind::Reinforcements:
      return L"No guard ship is docked at a base to send.";
    case RequestKind::Goods:
      return L"No freighter is docked at a base with goods to spare.";
    case RequestKind::Found:
      return L"Grant its governor leave to found.";
    case RequestKind::Project:
      break;
    }
    return {};
  }
  const CommonLogic::OrderRequest& order = *_drafted;
  switch (order.kind)
  {
  case CommonLogic::OrderKind::SendShip:
    return std::format(L"Send a guard ship to {}.", colony);
  case CommonLogic::OrderKind::SetPlan:
    return std::format(L"Change {}'s project to {} {}.", colony, Widen(CommonLogic::ModuleName(order.plan.project)),
                       order.plan.projectLevel);
  case CommonLogic::OrderKind::SendCargo:
    return std::format(L"Send a freighter to {} with {} materials and {} propellant.", colony, UnitsText(order.cargoMaterialsTenths),
                       UnitsText(order.cargoPropellantTenths));
  default:
    break;
  }
  return {};
}

[[nodiscard]] std::wstring Note(RequestKind _kind)
{
  if (_kind == RequestKind::Found)
  {
    return L"Granted, the governor builds a settler at its own Shipyard and founds there. Refused, it does not ask again.";
  }
  return L"Sent, the order goes to whoever carries it out, and the governor hears your answer by light. Refused, it asks again "
         L"only once the request's reason clears.";
}

} // namespace

RailJump RequestJump(const CommonLogic::RequestReport& _report)
{
  RailJump jump{RailJump::Kind::Request, _report.request};
  if (_report.about.kind == RequestKind::Project)
  {
    // A project is altered on its colony's plan sheet (SB.9), so its sheet opens on the colony's planet screen.
    jump.body = _report.body;
  }
  return jump;
}

std::vector<RailItem> RequestRailItems(const SeatFeed& _feed)
{
  std::vector<RailItem> items;
  if (_feed.view == nullptr || _feed.system == nullptr)
  {
    return items;
  }
  for (const CommonLogic::RequestReading& reading : _feed.view->Requests())
  {
    if (Answered(*_feed.view, reading.report.request))
    {
      continue;
    }
    // A request is a decision: reinforcements by when the raid could arrive, the rest with no deadline.
    RailItem item;
    item.section = RailSection::Decision;
    item.title = Title(reading.report, _feed);
    item.detail = Asks(reading.report, _feed, _feed.startSinceMonday);
    if (reading.report.about.kind == RequestKind::Reinforcements)
    {
      item.decideBy = reading.report.about.raidArrives;
    }
    item.lightLeft = reading.report.about.drafted;
    item.jump = RequestJump(reading.report);
    items.push_back(std::move(item));
  }
  return items;
}

std::optional<RequestCard> RequestCardFor(const SeatFeed& _feed, const SeatOrders& _orders, std::uint32_t _request,
                                          SimDuration _startSinceMonday, const CommonLogic::OutpostReport* _here)
{
  if (_feed.view == nullptr || _feed.system == nullptr)
  {
    return std::nullopt;
  }
  const CommonLogic::RequestReading* reading = _feed.view->FindRequest(_request);
  if (reading == nullptr)
  {
    return std::nullopt;
  }
  const CommonLogic::RequestReport& report = reading->report;
  RequestCard card;
  card.request = _request;
  card.kind = report.about.kind;
  card.title = Title(report, _feed);
  card.asks = Asks(report, _feed, _startSinceMonday);
  card.drafted = CommonLogic::DraftedOrderFor(report, *_feed.view, *_feed.system, _feed.now);
  card.offers = Offers(report, card.drafted, _feed);
  card.note = Note(report.about.kind);
  card.answerable = !Answered(*_feed.view, _request);
  if (card.drafted.has_value() && card.drafted->kind == CommonLogic::OrderKind::SendCargo)
  {
    card.alterable = true;
  }
  else if (card.drafted.has_value() && card.drafted->kind == CommonLogic::OrderKind::SetPlan && _here != nullptr)
  {
    // A project is altered on the plan sheet, which only the colony's own planet screen has (SB.9).
    card.alterable = _here->region == card.drafted->recipient;
  }
  else if (card.drafted.has_value() && card.drafted->kind == CommonLogic::OrderKind::SendShip && _here != nullptr &&
           _here->region == card.drafted->recipient)
  {
    const std::uint32_t ship = card.drafted->ship;
    card.alterable = std::ranges::any_of(_here->fleet, [ship](const CommonLogic::ShipReport& _ship) { return _ship.ship == ship; });
  }
  if (card.drafted.has_value() && card.drafted->kind == CommonLogic::OrderKind::SendCargo)
  {
    if (const std::optional<CommonLogic::CargoLimits> limits =
          CommonLogic::CargoLimitsFor(*card.drafted, *_feed.view, *_feed.system, _feed.now))
    {
      card.mostMaterialsTenths = limits->materialsTenths;
      card.mostPropellantTenths = limits->propellantTenths;
    }
  }
  if (const std::optional<CommonLogic::OrderRequest> answer = CommonLogic::AnswerOrderFor(report, RequestAnswer::Refused);
      answer.has_value())
  {
    if (const std::optional<CommonLogic::OrderMoments> moments = _orders.Draft(*answer); moments.has_value())
    {
      card.lands = std::format(L"Your answer reaches its governor {}.", ClockText(moments->lands, _feed.now, _startSinceMonday));
    }
  }
  return card;
}

void AddRequestOrders(BaseOrders& _base, const SeatFeed& _feed, const SeatOrders& _orders, SimDuration _startSinceMonday,
                      const CommonLogic::OutpostReport* _here)
{
  _base.requestCard = [_feed, _orders, _startSinceMonday, _here](std::uint32_t _request)
  { return RequestCardFor(_feed, _orders, _request, _startSinceMonday, _here); };
  _base.sendForRequest = [_feed, _orders](std::uint32_t _request, const CommonLogic::OrderRequest& _order)
  {
    const CommonLogic::RequestReading* reading = _feed.view != nullptr ? _feed.view->FindRequest(_request) : nullptr;
    const std::optional<CommonLogic::OrderRequest> answer =
      reading != nullptr ? CommonLogic::AnswerOrderFor(reading->report, RequestAnswer::Sent) : std::nullopt;
    // Both are drafted before either is sent, so that a taken order is not left with its answer refused.
    if (!answer.has_value() || Answered(*_feed.view, _request) || !_orders.Draft(_order).has_value() ||
        !_orders.Draft(*answer).has_value() || !_orders.Submit(_order, CommonLogic::OrderOrigin::Request).has_value())
    {
      return false;
    }
    return _orders.Submit(*answer, CommonLogic::OrderOrigin::Request).has_value();
  };
  _base.answerRequest = [_feed, _orders](std::uint32_t _request, RequestAnswer _answer)
  {
    const CommonLogic::RequestReading* reading = _feed.view != nullptr ? _feed.view->FindRequest(_request) : nullptr;
    const std::optional<CommonLogic::OrderRequest> answer =
      reading != nullptr ? CommonLogic::AnswerOrderFor(reading->report, _answer) : std::nullopt;
    return answer.has_value() && !Answered(*_feed.view, _request) && _orders.Submit(*answer, CommonLogic::OrderOrigin::Request).has_value();
  };
}

} // namespace GameApp
