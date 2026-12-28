#include "pch.h"

#include "OutcomeRail.h"

#include "BodyCard.h"
#include "DiscoverySheet.h"
#include "FirstReport.h"
#include "KnownSystem.h"
#include "Ledger.h"
#include "LightDelay.h"
#include "OutpostReport.h"
#include "PlaceView.h"
#include "RaidRail.h"
#include "SeatBrief.h"
#include "SeatText.h"
#include "ShipKind.h"
#include "StrikeReport.h"
#include "Tuning.h"

#include <algorithm>
#include <format>
#include <optional>
#include <span>
#include <string>
#include <vector>

namespace GameApp
{

namespace
{

/// The home group: the home base's, or before any base, the seat's (as the system screen reads it).
[[nodiscard]] std::optional<CommonLogic::GroupId> HomeGroup(const SeatFeed& _feed)
{
  const std::span<const CommonLogic::OutpostReading> outposts = _feed.view->Outposts();
  const CommonLogic::BodyId home = !outposts.empty() ? outposts.front().report.body : _feed.location.body;
  if (home.index >= _feed.system->BodyCount())
  {
    return std::nullopt;
  }
  return _feed.system->BodyAt(home).group;
}

/// What a survey found, in words: a body another power holds, a far body unclaimed, or a body of the
/// home group with its sites free (BodyCard's words).
[[nodiscard]] std::wstring SurveyFound(const SeatFeed& _feed, const CommonLogic::SurveyReport& _report,
                                       std::optional<CommonLogic::GroupId> _homeGroup)
{
  if (_report.by != CommonLogic::Surveyor::Ship && _feed.view->FindRaidSource(_report.body) != nullptr)
  {
    return _report.by == CommonLogic::Surveyor::Drone ? L"Your survey drone counted them." : L"Your buoy tells you when it changes.";
  }
  // Elsewhere a drone or a buoy finds what a survey ship does, and only the ship is one to lose.
  std::wstring lost = _report.guardPoints.has_value() && _report.by != CommonLogic::Surveyor::Ship
                        ? std::format(L"Raiders are there: {}.", *_report.guardPoints)
                      : _report.guardPoints.has_value() ? std::format(L"Guard {}. They destroyed the survey ship.", *_report.guardPoints)
                                                        : std::wstring{};
  if (_feed.view->FindRaidSource(_report.body) != nullptr)
  {
    return lost.empty() ? std::wstring(L"The raiders fly from here. No guard.") : L"The raiders fly from here. " + lost;
  }
  if (!lost.empty())
  {
    return lost;
  }
  if (_report.settledBy.has_value())
  {
    return L"Settled by another power.";
  }
  const bool outsideHome = _report.body.index < _feed.system->BodyCount() && _feed.system->BodyAt(_report.body).group != _homeGroup;
  return outsideHome ? std::wstring(L"Unclaimed.") : FreeSitesText() + L".";
}

/// When news of a landing at _body at _landed reaches the seat: the light from the body then, to
/// the seat where it is when the light gets there (MvpPlan 3.4).
[[nodiscard]] CommonLogic::SimTime LandingHeard(const SeatFeed& _feed, CommonLogic::BodyId _body, CommonLogic::SimTime _landed)
{
  if (_body.index >= _feed.system->BodyCount())
  {
    return _landed;
  }
  const CommonLogic::Vec2 from = _feed.system->BodyPositionAt(_body, _landed.InSeconds());
  const auto seatAt = [&](double _seconds) { return _feed.location.PositionAt(*_feed.system, _seconds); };
  return CommonLogic::ArrivalAtReceiver(from, _landed, seatAt, _feed.delayScaleHundredths).arrival;
}

} // namespace

std::vector<RailItem> OutcomeRailItems(const SeatFeed& _feed, CommonLogic::SimDuration _startSinceMonday)
{
  std::vector<RailItem> items;
  if (!_feed.Ready())
  {
    return items;
  }
  const std::optional<CommonLogic::GroupId> homeGroup = HomeGroup(_feed);
  const std::span<const CommonLogic::SurveyReading> surveys = _feed.view->Surveys();
  std::size_t landings = 0;
  for (const CommonLogic::OutpostReading& outpost : _feed.view->Outposts())
  {
    landings += outpost.report.fleet.size();
  }
  items.reserve(surveys.size() + landings);

  // A refusal belongs to the order, even if the ship or the sending base has since gone.
  for (const CommonLogic::OrderRecord& record : _feed.view->Orders())
  {
    const bool strike = record.order.kind == CommonLogic::OrderKind::Operation && record.order.operation.FliesTogether();
    if (!record.resultKnown || !record.sendRefusal || (!strike && record.order.kind != CommonLogic::OrderKind::SendShip))
    {
      continue;
    }
    SendOption refused;
    refused.refusal = record.sendRefusal;
    refused.errand = record.order.errand;
    refused.to = strike ? record.order.operation.target : record.order.site;
    refused.toPlace = refused.to.index < _feed.system->BodyCount() ? BodyName(*_feed.system, refused.to) : L"the destination";
    RailItem item;
    item.orderId = record.order.id;
    // A settler refused while an enemy is there is docked at the site already (D447).
    const std::wstring_view what = strike                                                           ? L"Strike not sent to "
                                   : *record.sendRefusal == CommonLogic::SendRefusal::HostilesThere ? L"Colony not founded at "
                                                                                                    : L"Ship not sent to ";
    item.title = std::wstring(what) + refused.toPlace;
    item.detail = *record.sendRefusal == CommonLogic::SendRefusal::GoodsShort ? L"Not enough goods above the reserve."
                  : strike && *record.sendRefusal == CommonLogic::SendRefusal::NotDocked
                    ? L"A ship of it was not docked, and none leaves alone."
                    : SendRefusalText(refused);
    item.at = record.resultKnown;
    if (refused.to.index < _feed.system->BodyCount())
    {
      item.jump = {RailJump::Kind::Place, 0, refused.to};
    }
    items.push_back(std::move(item));
  }

  // A survey's result, when its light reached the seat. A body the seat's own empire holds tells it
  // nothing new.
  for (const CommonLogic::SurveyReading& survey : surveys)
  {
    if (survey.report.settledBy == _feed.brief->empire)
    {
      continue;
    }
    RailItem item;
    item.section = RailSection::News;
    const bool raiders = _feed.view->FindRaidSource(survey.report.body) != nullptr;
    const std::wstring name = BodyName(*_feed.system, survey.report.body);
    item.title = !raiders                                          ? name + L" surveyed"
                 : survey.report.by == CommonLogic::Surveyor::Ship ? Widen(RAIDER_BASE_NAME) + L" found"
                 : survey.report.guardPoints.has_value()           ? std::format(L"{}: guard {}", name, *survey.report.guardPoints)
                                                                   : name + L": no guard";
    item.detail = SurveyFound(_feed, survey.report, homeGroup);
    item.at = survey.received;
    item.jump = {RailJump::Kind::Place, 0, survey.report.body};
    items.push_back(std::move(item));
  }

  AppendStrikeNews(items, _feed, _startSinceMonday);
  AppendFightNews(items, _feed);
  AppendDiscoveryNews(items, _feed);

  // Where raiders were seen to fly from (D418), from the day the map shows it: stage B's first.
  const CommonLogic::SimTime stageB = CommonLogic::SimTime::Start() + CommonLogic::SimDuration::Days(CommonLogic::STAGE_B_FROM_DAYS);
  for (const CommonLogic::RaidSourceReading& source : _feed.view->RaidSources())
  {
    if (_feed.now < stageB || source.report.body.index >= _feed.system->BodyCount())
    {
      continue;
    }
    RailItem item;
    item.section = RailSection::News;
    item.title = L"Raid source traced";
    const bool first = &source == _feed.view->RaidSources().data();
    item.detail = std::wstring(first ? L"Raiders lit their drives there." : L"Raiders lit their drives at a new place.") +
                  L" A survey ship can tell what it is, but may not come back.";
    item.at = std::max(source.received, stageB);
    item.headline = !first && _feed.now - source.received < HEADLINE_FOR;
    item.jump = {RailJump::Kind::Place, 0, source.report.body};
    items.push_back(std::move(item));
  }

  // A settler's landing: its report shows it founding at the body. The news is dated when it could
  // reach the seat, the light from the body at the landing, as a survey's is (D50, D193); until then
  // it is not news.
  for (const CommonLogic::OutpostReading& outpost : _feed.view->Outposts())
  {
    for (const CommonLogic::ShipReport& ship : outpost.report.fleet)
    {
      if (ship.kind != CommonLogic::ShipKind::Settler || ship.status != CommonLogic::ShipStatus::Founding || !ship.ends.has_value())
      {
        continue;
      }
      const CommonLogic::SimTime heard =
        LandingHeard(_feed, ship.body, *ship.ends - CommonLogic::SimDuration::Days(CommonLogic::FOUND_BUILD_DAYS));
      if (heard > _feed.now)
      {
        continue;
      }
      RailItem item;
      item.section = RailSection::News;
      item.title = L"Settler landed at " + BodyName(*_feed.system, ship.body);
      item.at = heard;
      // The colony's first report, by the one hour Next news gives it (C-03); the home group's founding
      // joins the home's region and has none.
      if (const std::optional<CommonLogic::SimTime> first = FirstReportAt(_feed, ship.body); first.has_value())
      {
        item.detail = L"First report about " + DayClockText(*first, _startSinceMonday) + L".";
      }
      item.jump = {RailJump::Kind::Place, 0, ship.body};
      items.push_back(std::move(item));
    }
  }
  return items;
}

} // namespace GameApp
