#include "pch.h"

#include "ChamberlainRail.h"

#include "Module.h"
#include "PlaceView.h"
#include "StarSystem.h"

#include <cstdint>
#include <format>
#include <optional>
#include <span>
#include <string>
#include <vector>

namespace GameApp
{

namespace
{

using CommonLogic::ChamberlainHint;
using CommonLogic::HintKind;
using CommonLogic::HintPoint;
using CommonLogic::ModuleKind;

/// The home outpost's body, which a jump to one of its sites lands on.
[[nodiscard]] std::optional<CommonLogic::BodyId> HomeBody(const SeatFeed& _feed)
{
  const std::span<const CommonLogic::OutpostReading> outposts = _feed.view->Outposts();
  return outposts.empty() ? std::nullopt : std::optional<CommonLogic::BodyId>{outposts.front().report.body};
}

[[nodiscard]] std::wstring BodyName(const SeatFeed& _feed, CommonLogic::BodyId _body)
{
  if (_feed.system == nullptr || _body.index >= _feed.system->BodyCount())
  {
    return L"the nearest body";
  }
  const std::string& name = _feed.system->BodyAt(_body).name;
  return std::wstring(name.begin(), name.end());
}

[[nodiscard]] RailJump SiteJump(const ChamberlainHint& _hint, const SeatFeed& _feed)
{
  if (_hint.site == CommonLogic::NO_SITE)
  {
    return {RailJump::Kind::Queue, 0, HomeBody(_feed)};
  }
  return {RailJump::Kind::Site, static_cast<std::uint32_t>(_hint.site), HomeBody(_feed)};
}

} // namespace

RailItem HintRailItem(const ChamberlainHint& _hint, const SeatFeed& _feed)
{
  RailItem item;
  item.section = RailSection::Hint;
  switch (_hint.kind)
  {
  case HintKind::Threat:
    item.title = L"Unknown ships are coming";
    item.detail = L"Answer them, or let the standing order act. Tap to see what each answer would do.";
    item.jump = {RailJump::Kind::Answer, _hint.situation, std::nullopt};
    break;
  case HintKind::OldLight:
    item.title = L"What you see is old light";
    item.detail = L"Those ships were where the map shows them hours ago: their light took that long to get here. They have "
                  L"moved since.";
    item.jump = {RailJump::Kind::Map, 0, std::nullopt};
    break;
  case HintKind::FirstBuild:
    if (_hint.module == ModuleKind::Mine)
    {
      item.title = L"Your first build: Mine 2";
      item.detail = L"More materials for everything after. Then a Shipyard: one crew builds them one after the other.";
    }
    else
    {
      item.title = L"Next: a Shipyard on a free site";
      item.detail = L"It builds ships, starting with a survey ship.";
    }
    item.jump = SiteJump(_hint, _feed);
    break;
  case HintKind::StandingAnswer:
    item.title = L"Set a standing order for unknown ships";
    item.detail = L"Ships will come while you are away. Say now what your base does when they do.";
    item.jump = {RailJump::Kind::Standing, static_cast<std::uint32_t>(_hint.situationKind), HomeBody(_feed)};
    break;
  case HintKind::SurveyShip:
    if (_hint.point == HintPoint::Send)
    {
      item.title = std::format(L"Send the survey ship to {}", BodyName(_feed, _hint.to));
      item.detail = L"The flight takes hours, and what it finds comes back at the speed of light.";
      item.jump = {RailJump::Kind::Ship, _hint.ship, HomeBody(_feed)};
    }
    else if (_hint.point == HintPoint::ShipQueue)
    {
      item.title = L"The survey ship is being built";
      item.detail = L"Send it out once it is ready.";
      item.jump = SiteJump(_hint, _feed);
    }
    else
    {
      item.title = L"Build a survey ship";
      item.detail = L"At the Shipyard. It finds out what the bodies nearby hold.";
      item.jump = SiteJump(_hint, _feed);
    }
    break;
  case HintKind::Lab:
    item.title = L"Build a Lab on a free site";
    item.detail = L"A Lab opens research.";
    item.jump = SiteJump(_hint, _feed);
    break;
  case HintKind::Research:
    item.title = L"Research the settler ship";
    item.detail = L"At the Lab. Research takes hours: it is done tomorrow.";
    item.jump = SiteJump(_hint, _feed);
    break;
  case HintKind::Array:
    item.title = L"Build an Array on a free site";
    item.detail = L"It shows what is out there, and how old that sight is.";
    item.jump = SiteJump(_hint, _feed);
    break;
  }
  return item;
}

std::vector<RailItem> ChamberlainRailItems(const SeatFeed& _feed)
{
  std::vector<RailItem> items;
  if (!_feed.Ready())
  {
    return items;
  }
  for (const ChamberlainHint& hint : CommonLogic::ChamberlainHintsAt(*_feed.view, *_feed.system, _feed.now))
  {
    items.push_back(HintRailItem(hint, _feed));
  }
  return items;
}

} // namespace GameApp
