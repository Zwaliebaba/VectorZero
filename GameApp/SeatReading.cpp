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
