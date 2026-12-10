#include "pch.h"

#include "SeatReading.h"

#include "Catalogue.h"
#include "OperationPlan.h"
#include "SeatText.h"
#include "Tuning.h"

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <format>
#include <optional>
#include <span>
#include <string>
#include <utility>
#include <vector>

namespace GameApp
{

const CommonLogic::BriefRegion* FindRegion(const CommonLogic::SeatBrief& _brief, CommonLogic::PlaceId _region) noexcept
{
  const auto found = std::ranges::find(_brief.regions, _region, &CommonLogic::BriefRegion::region);
  return found == _brief.regions.end() ? nullptr : &*found;
}

const CommonLogic::BriefForce* FindForce(const CommonLogic::SeatBrief& _brief, CommonLogic::ForceId _force) noexcept
{
  const auto found = std::ranges::find(_brief.forces, _force, &CommonLogic::BriefForce::force);
  return found == _brief.forces.end() ? nullptr : &*found;
}

const CommonLogic::BriefForce* ForceByCommand(const CommonLogic::SeatBrief& _brief, CommonLogic::PlaceId _command) noexcept
{
  const auto found = std::ranges::find(_brief.forces, _command, &CommonLogic::BriefForce::command);
  return found == _brief.forces.end() ? nullptr : &*found;
}

std::wstring RecipientName(const CommonLogic::SeatBrief& _brief, CommonLogic::PlaceId _recipient)
{
  if (const CommonLogic::BriefRegion* region = FindRegion(_brief, _recipient); region != nullptr)
  {
    return Widen(region->name);
  }
  if (const CommonLogic::BriefForce* force = ForceByCommand(_brief, _recipient); force != nullptr)
  {
    return Widen(force->name);
  }
  return std::format(L"place {}", _recipient.index);
}

CommonLogic::Desk ReadSeatDesk(const SeatFeed& _feed)
{
  if (!_feed.Ready())
  {
    return {};
  }
  std::vector<CommonLogic::DeskRegion> regions;
  regions.reserve(_feed.brief->regions.size());
  for (const CommonLogic::BriefRegion& region : _feed.brief->regions)
  {
    regions.push_back({region.region, region.governor});
  }
  const std::vector<CommonLogic::InMotion> inMotion = CommonLogic::OperationsInMotion(*_feed.view);
  CommonLogic::DeskInputs inputs;
  inputs.now = _feed.now;
  inputs.seat = _feed.location;
  inputs.delayScaleHundredths = _feed.delayScaleHundredths;
  inputs.regions = regions;
  inputs.inMotion = inMotion;
  return CommonLogic::ReadDesk(*_feed.view, *_feed.system, inputs);
}

CommonLogic::Briefing ReadSeatBriefing(const SeatFeed& _feed)
{
  if (!_feed.Ready())
  {
    return {};
  }
  std::vector<CommonLogic::DeskRegion> regions;
  regions.reserve(_feed.brief->regions.size());
  for (const CommonLogic::BriefRegion& region : _feed.brief->regions)
  {
    regions.push_back({region.region, region.governor});
  }
  const std::vector<CommonLogic::InMotion> inMotion = CommonLogic::OperationsInMotion(*_feed.view);
  CommonLogic::DeskInputs inputs;
  inputs.now = _feed.now;
  inputs.seat = _feed.location;
  inputs.delayScaleHundredths = _feed.delayScaleHundredths;
  inputs.regions = regions;
  inputs.inMotion = inMotion;
  return CommonLogic::ReadBriefing(*_feed.view, *_feed.system, inputs);
}

std::vector<CommonLogic::TimelineItem> ReadSeatTimeline(const SeatFeed& _feed)
{
  if (!_feed.Ready())
  {
    return {};
  }
  std::vector<CommonLogic::TimelineItem> timeline =
    CommonLogic::ReadTimeline(*_feed.view, *_feed.system, ReadSeatBriefing(_feed), _feed.now);
  std::vector<CommonLogic::DeskRegion> regions;
  regions.reserve(_feed.brief->regions.size());
  for (const CommonLogic::BriefRegion& region : _feed.brief->regions)
  {
    regions.push_back({region.region, region.governor});
  }
  CommonLogic::DeskInputs inputs;
  inputs.now = _feed.now;
  inputs.seat = _feed.location;
  inputs.delayScaleHundredths = _feed.delayScaleHundredths;
  inputs.regions = regions;
  CommonLogic::HearHere(timeline, *_feed.system, inputs);
  return timeline;
}

KnownDoctrine KnownDoctrineOf(const CommonLogic::BriefRegion& _region, const CommonLogic::PlaceView& _view)
{
  KnownDoctrine known;
  known.doctrine = _region.doctrine;
  known.odds = _region.odds;
  for (const CommonLogic::OrderRecord& record : _view.Orders())
  {
    const CommonLogic::Order& order = record.order;
    if (order.recipient != _region.region || record.lapsed ||
        (order.kind != CommonLogic::OrderKind::SetStandingAnswer && order.kind != CommonLogic::OrderKind::SetAcceptedOdds))
    {
      continue;
    }
    if (record.acknowledged.has_value())
    {
      if (order.kind == CommonLogic::OrderKind::SetStandingAnswer)
      {
        known.doctrine.Stand(order.response);
      }
      else
      {
        known.odds = order.odds;
      }
      continue;
    }
    known.inFlight.push_back({order.id, order.kind, order.response, order.odds, record.drafted.lands, record.drafted.acknowledged});
  }
  return known;
}

std::wstring ChangeText(const DoctrineChange& _change, CommonLogic::SimTime _now)
{
  const std::wstring what = _change.kind == CommonLogic::OrderKind::SetStandingAnswer
                              ? std::format(L"{}: {}", Capitalized(std::wstring(SituationName(CommonLogic::SituationOf(_change.response)))),
                                            ResponseName(_change.response))
                              : std::format(L"Accepted odds: {}", OddsName(_change.odds));
  return std::format(L"{} — in force there {}, confirmed here {}", what, ClockText(_change.inForceThere, _now),
                     ClockText(_change.confirmedHere, _now));
}

std::vector<CommonLogic::BodyId> DockedHelpers(const CommonLogic::PlaceView& _view, std::optional<CommonLogic::ForceId> _without)
{
  std::vector<CommonLogic::BodyId> helpers;
  for (const CommonLogic::ForceReading& reading : _view.OwnForces())
  {
    if (reading.report.flight.has_value() || reading.report.strengthPoints <= 0 ||
        (_without.has_value() && reading.report.force == *_without))
    {
      continue;
    }
    helpers.push_back(reading.report.body);
  }
  return helpers;
}

CommonLogic::ResponseBudget BudgetOf(const SeatFeed& _feed, const CommonLogic::BriefRegion& _region,
                                     const CommonLogic::BriefSettlement& _settlement, std::span<const CommonLogic::BodyId> _helpers)
{
  CommonLogic::ResponseInputs inputs;
  inputs.settlement = _settlement.body;
  inputs.kind = _settlement.kind;
  inputs.governor = _region.governor;
  inputs.cover = _feed.view->Cover();
  inputs.helpers = _helpers;
  inputs.seatMeters = _feed.location.PositionAt(*_feed.system, _feed.now.InSeconds());
  return CommonLogic::AssessResponse(*_feed.system, inputs, _feed.now, _feed.delayScaleHundredths);
}

std::vector<ExpectedItem> ExpectedItems(const SeatFeed& _feed)
{
  std::vector<ExpectedItem> items;
  if (!_feed.Ready())
  {
    return items;
  }
  const CommonLogic::SeatBrief& brief = *_feed.brief;
  for (const CommonLogic::OrderRecord& record : _feed.view->Orders())
  {
    if (record.lapsed)
    {
      continue;
    }
    const CommonLogic::Order& order = record.order;
    const std::wstring recipient = RecipientName(brief, order.recipient);
    if (order.kind == CommonLogic::OrderKind::Operation)
    {
      for (const CommonLogic::Expectation& mark : record.expected)
      {
        if (mark.heard.has_value())
        {
          continue;
        }
        items.push_back({mark.due,
                         std::format(L"Word that {} {} ({} there, {})", recipient, MomentName(mark.moment), ClockText(mark.at, _feed.now),
                                     BodyName(*_feed.system, order.operation.target)),
                         mark.due < _feed.now, record.LastWord()});
      }
      continue;
    }
    if (!record.acknowledged.has_value())
    {
      items.push_back({record.drafted.acknowledged,
                       std::format(L"{} confirms {} (lands there {})", Capitalized(recipient), OrderKindName(order.kind),
                                   ClockText(record.drafted.lands, _feed.now)),
                       record.drafted.acknowledged < _feed.now, record.LastWord()});
    }
    if (!record.resultKnown.has_value() && record.drafted.resultKnown > record.drafted.acknowledged)
    {
      items.push_back({record.drafted.resultKnown, std::format(L"{} reports {} done", Capitalized(recipient), OrderKindName(order.kind)),
                       record.drafted.resultKnown < _feed.now, record.LastWord()});
    }
  }
  std::ranges::stable_sort(items, {}, &ExpectedItem::due);
  return items;
}

std::int64_t DayOf(CommonLogic::SimTime _time) noexcept
{
  const std::int64_t sinceMonday = _time.InMilliseconds() + RUN_START_HOUR * CommonLogic::MILLISECONDS_PER_HOUR;
  const std::int64_t days = sinceMonday / CommonLogic::MILLISECONDS_PER_DAY;
  return sinceMonday < 0 && sinceMonday % CommonLogic::MILLISECONDS_PER_DAY != 0 ? days - 1 : days;
}

std::uint32_t ReportsLanded(const CommonLogic::PlaceView& _view, CommonLogic::SimTime _after, CommonLogic::SimTime _upTo)
{
  std::uint32_t landed = 0;
  for (const CommonLogic::OrderRecord& record : _view.Orders())
  {
    for (const CommonLogic::Expectation& mark : record.expected)
    {
      if (mark.heard.has_value() && *mark.heard > _after && *mark.heard <= _upTo)
      {
        ++landed;
      }
    }
  }
  return landed;
}

std::uint32_t DecisionsSent(const CommonLogic::PlaceView& _view, CommonLogic::SimTime _from, CommonLogic::SimTime _upTo)
{
  std::uint32_t sent = 0;
  for (const CommonLogic::OrderRecord& record : _view.Orders())
  {
    if (record.order.kind != CommonLogic::OrderKind::AskForDetail && record.order.sent >= _from && record.order.sent <= _upTo)
    {
      ++sent;
    }
  }
  return sent;
}

} // namespace GameApp
