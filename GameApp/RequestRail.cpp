#include "pch.h"

#include "RequestRail.h"

#include "Order.h"
#include "PlaceView.h"
#include "RequestDraft.h"
#include "SeatText.h"
#include "StrikeReport.h"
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

using CommonLogic::RequestStanding;

/// How long the rail keeps the news that a governor took a request, or that home relieved it.
constexpr SimDuration TAKEN_NEWS_FOR = SimDuration::Days(7);

[[nodiscard]] std::wstring StandingText(RequestStanding _standing)
{
  switch (_standing)
  {
  case RequestStanding::Asks:
    return L"Asks you";
  case RequestStanding::Answered:
    return L"Answered";
  case RequestStanding::WithGovernor:
    return L"With its governor";
  case RequestStanding::Taken:
    return L"Answered by its governor";
  case RequestStanding::Relieved:
    return L"Answered by your guard orders";
  }
  return {};
}

/// What a request asks to be built: "Shield 1".
[[nodiscard]] std::wstring Build(const CommonLogic::GovernorRequest& _about)
{
  return std::format(L"{} {}", Widen(CommonLogic::ModuleName(_about.module)), _about.level);
}

/// When word of what the governor did is here: its light crosses back after the seat's last answer could
/// have crossed out, as the request's own light took.
[[nodiscard]] CommonLogic::SimTime WordDue(const CommonLogic::GovernorRequest& _about)
{
  const SimDuration light = _about.heard - _about.drafted;
  return CommonLogic::AnswerUntil(_about) + light + light;
}

/// Whether the seat has sent the colony a plan since its governor took _report's request.
[[nodiscard]] bool ChangedSince(const CommonLogic::PlaceView& _view, const CommonLogic::RequestReport& _report)
{
  return std::ranges::any_of(_view.Orders(),
                             [&](const CommonLogic::OrderRecord& _record)
                             {
                               return _record.order.kind == CommonLogic::OrderKind::SetPlan &&
                                      _record.order.recipient == _report.about.region && _record.drafted.lands >= _report.taken;
                             });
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

/// What home's guard orders did about it: "Home sent 1 guard ship to Marrow" (D433).
[[nodiscard]] std::wstring ReliefTitle(const CommonLogic::RequestReport& _report, const SeatFeed& _feed)
{
  return std::format(L"Home sent {} guard ship{} to {}", _report.relief, _report.relief == 1 ? L"" : L"s",
                     BodyName(*_feed.system, _report.body));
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

[[nodiscard]] std::wstring Note(const CommonLogic::GovernorRequest& _about, RequestStanding _standing, SimDuration _startSinceMonday)
{
  if (_standing == RequestStanding::Taken)
  {
    return L"No answer came in time, so its governor did it. It stands unless you change the plan.";
  }
  if (_standing == RequestStanding::Relieved)
  {
    return L"Your guard orders sent them as the request was heard. They stay there until you send them on.";
  }
  if (_standing == RequestStanding::WithGovernor)
  {
    return std::format(L"No answer went in time. Its governor makes {} the project. Word of it is due {}.", Build(_about),
                       DayClockText(WordDue(_about), _startSinceMonday));
  }
  if (_standing == RequestStanding::Asks && CommonLogic::IsTakenUnanswered(_about))
  {
    return std::format(L"With no answer from you by {}, its governor does it. Refused, it does not.",
                       DayClockText(CommonLogic::AnswerUntil(_about), _startSinceMonday));
  }
  if (_about.kind == RequestKind::Found)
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

std::vector<RailItem> RequestRailItems(const SeatFeed& _feed, SimDuration _startSinceMonday)
{
  std::vector<RailItem> items;
  if (_feed.view == nullptr || _feed.system == nullptr)
  {
    return items;
  }
  for (const CommonLogic::RequestReading& reading : _feed.view->Requests())
  {
    const CommonLogic::GovernorRequest& about = reading.report.about;
    const RequestStanding standing = CommonLogic::StandingOf(*_feed.view, reading.report, _feed.now);
    if (standing == RequestStanding::Answered)
    {
      continue;
    }
    RailItem item;
    if (standing == RequestStanding::WithGovernor)
    {
      // Its time is over, so it is no decision any more: the governor has it, and word is on its way (D431).
      item.section = RailSection::InFlight;
      item.title = BodyName(*_feed.system, reading.report.body) + L"'s governor decides";
      item.detail = std::format(L"No answer went in time. It makes {} the project.", Build(about));
      item.at = WordDue(about);
      item.jump = RequestJump(reading.report);
      items.push_back(std::move(item));
      continue;
    }
    if (standing == RequestStanding::Taken)
    {
      if (_feed.now - reading.told < TAKEN_NEWS_FOR && !ChangedSince(*_feed.view, reading.report))
      {
        item.section = RailSection::News;
        item.title = std::format(L"{}: {} ordered by your governor", BodyName(*_feed.system, reading.report.body), Build(about));
        item.detail = L"Raiders were on their way, and no answer came. Keep it or change it.";
        item.at = reading.told;
        item.headline = _feed.now - reading.told < HEADLINE_FOR;
        item.jump = RequestJump(reading.report);
        items.push_back(std::move(item));
      }
      continue;
    }
    if (standing == RequestStanding::Relieved)
    {
      if (_feed.now - reading.told < TAKEN_NEWS_FOR)
      {
        item.section = RailSection::News;
        item.title = ReliefTitle(reading.report, _feed);
        item.detail = L"It asked for reinforcements, and your guard orders answered.";
        item.at = reading.told;
        item.headline = _feed.now - reading.told < HEADLINE_FOR;
        item.jump = RequestJump(reading.report);
        items.push_back(std::move(item));
      }
      continue;
    }
    // A request is a decision: reinforcements by when the raid could arrive, Defences by when its governor
    // takes it, the rest with no deadline.
    item.section = RailSection::Decision;
    item.title = Title(reading.report, _feed);
    item.detail = Asks(reading.report, _feed, _startSinceMonday);
    if (reading.report.about.kind == RequestKind::Reinforcements)
    {
      item.decideBy = reading.report.about.raidArrives;
    }
    else if (CommonLogic::IsTakenUnanswered(about))
    {
      item.decideBy = CommonLogic::AnswerUntil(about);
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
  const RequestStanding standing = CommonLogic::StandingOf(*_feed.view, report, _feed.now);
  card.note = Note(report.about, standing, _startSinceMonday);
  card.standing = StandingText(standing);
  card.answerable = standing == RequestStanding::Asks;
  card.taken = standing == RequestStanding::Taken;
  if (card.taken)
  {
    card.title = std::format(L"{}: {} ordered by your governor", BodyName(*_feed.system, report.body), Build(report.about));
    card.asks =
      std::format(L"A raid of strength {} could reach {} from {}. It had asked you to change its project.", report.about.raidPoints,
                  BodyName(*_feed.system, report.body), DayClockText(report.about.raidArrives, _startSinceMonday));
    card.offers.clear();
  }
  if (standing == RequestStanding::Relieved)
  {
    card.title = ReliefTitle(report, _feed);
    card.offers.clear();
  }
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
    if (!answer.has_value() || CommonLogic::StandingOf(*_feed.view, reading->report, _feed.now) != RequestStanding::Asks ||
        !_orders.Draft(_order).has_value() || !_orders.Draft(*answer).has_value() ||
        !_orders.Submit(_order, CommonLogic::OrderOrigin::Request).has_value())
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
    return answer.has_value() && CommonLogic::StandingOf(*_feed.view, reading->report, _feed.now) == RequestStanding::Asks &&
           _orders.Submit(*answer, CommonLogic::OrderOrigin::Request).has_value();
  };
}

} // namespace GameApp
