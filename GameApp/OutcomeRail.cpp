#include "pch.h"

#include "OutcomeRail.h"

#include "BodyCard.h"
#include "OutpostReport.h"
#include "PlaceView.h"
#include "SeatBrief.h"
#include "SeatText.h"
#include "ShipKind.h"
#include "Tuning.h"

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
  if (_report.settledBy.has_value())
  {
    return L"Settled by another power.";
  }
  const bool outsideHome = _report.body.index < _feed.system->BodyCount() && _feed.system->BodyAt(_report.body).group != _homeGroup;
  return outsideHome ? std::wstring(L"Unclaimed.") : FreeSitesText() + L".";
}

} // namespace

std::vector<RailItem> OutcomeRailItems(const SeatFeed& _feed)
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
    item.title = BodyName(*_feed.system, survey.report.body) + L" surveyed";
    item.detail = SurveyFound(_feed, survey.report, homeGroup);
    item.at = survey.received;
    item.jump = {RailJump::Kind::Place, 0, survey.report.body};
    items.push_back(std::move(item));
  }

  // A settler's landing: its report shows it founding at the body, from the moment it landed.
  for (const CommonLogic::OutpostReading& outpost : _feed.view->Outposts())
  {
    for (const CommonLogic::ShipReport& ship : outpost.report.fleet)
    {
      if (ship.kind != CommonLogic::ShipKind::Settler || ship.status != CommonLogic::ShipStatus::Founding || !ship.ends.has_value())
      {
        continue;
      }
      RailItem item;
      item.section = RailSection::News;
      item.title = L"Settler landed at " + BodyName(*_feed.system, ship.body);
      item.at = *ship.ends - CommonLogic::SimDuration::Days(CommonLogic::FOUND_BUILD_DAYS);
      item.jump = {RailJump::Kind::Place, 0, ship.body};
      items.push_back(std::move(item));
    }
  }
  return items;
}

} // namespace GameApp
