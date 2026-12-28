#include "pch.h"

#include "ChamberlainRail.h"

#include "BaseModel.h"
#include "BriefingText.h"
#include "Flight.h"
#include "Module.h"
#include "PlaceView.h"
#include "RequestRail.h"
#include "ResearchTree.h"
#include "SeatText.h"
#include "ShipKind.h"
#include "StarSystem.h"
#include "Tuning.h"

#include <algorithm>
#include <cstdint>
#include <cwctype>
#include <format>
#include <optional>
#include <span>
#include <string>
#include <string_view>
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

/// "It flies 3 h 33 and lands Mon 22:34.": the hinted ship's flight from _hint's body to its target,
/// as the flight rules plan it now, so that it follows the map wherever the bodies are (D195).
/// "Settler ship" as "settler ship", for the middle of a sentence.
[[nodiscard]] std::wstring Lower(std::string_view _name)
{
  std::wstring text(_name.begin(), _name.end());
  if (!text.empty())
  {
    text[0] = static_cast<wchar_t>(std::towlower(static_cast<std::wint_t>(text[0])));
  }
  return text;
}

[[nodiscard]] std::wstring FlightLine(const ChamberlainHint& _hint, const SeatFeed& _feed, CommonLogic::SimDuration _startSinceMonday)
{
  if (_feed.system == nullptr || _hint.from == _hint.to)
  {
    return {};
  }
  const std::optional<CommonLogic::Flight> flight =
    CommonLogic::PlanFlight(*_feed.system, _hint.from, _hint.to, _feed.now, {CommonLogic::ShipThrustMilliG(_hint.shipKind), std::nullopt});
  if (!flight.has_value())
  {
    return {};
  }
  const CommonLogic::SimDuration flies = flight->arrival - _feed.now;
  if (_hint.kind == HintKind::SurveyShip || _hint.kind == HintKind::SurveyOnward)
  {
    return std::format(L"Flight {} · Arrives {}", DurationText(flies), DayClockText(flight->arrival, _startSinceMonday));
  }
  return std::format(L"It flies {} and lands {}.", DurationText(flies), DayClockText(_feed.now + flies, _startSinceMonday));
}

[[nodiscard]] RailJump SiteJump(const ChamberlainHint& _hint, const SeatFeed& _feed)
{
  // The Shield takes no site (D131): its level is raised from the walls' sheet, as a tap on them opens it.
  if (_hint.point == HintPoint::Module && !CommonLogic::TakesSite(_hint.module))
  {
    RailJump walls{RailJump::Kind::Site, WALLS, HomeBody(_feed)};
    walls.module = _hint.module;
    return walls;
  }
  if (_hint.site == CommonLogic::NO_SITE)
  {
    return {RailJump::Kind::Queue, 0, HomeBody(_feed)};
  }
  // A hint to build or raise a module opens its site's sheet on that module's next level (C-04).
  RailJump jump{RailJump::Kind::Site, static_cast<std::uint32_t>(_hint.site), HomeBody(_feed)};
  if (_hint.point == HintPoint::Module)
  {
    jump.module = _hint.module;
  }
  return jump;
}

/// A ground's first (C-63): the home's ground, on the field the hint names, where its run, its look or its
/// move is sent from.
[[nodiscard]] RailJump GroundJump(const ChamberlainHint& _hint, const SeatFeed& _feed)
{
  return {RailJump::Kind::Ground, static_cast<std::uint32_t>(std::max(0, _hint.field)), HomeBody(_feed)};
}

/// A module a hint raises because the rules of the queue say what it is for needs it first (D261):
/// Command, for its level, its sites or its staff, or a Habitat, for staff. Nothing for any other.
[[nodiscard]] bool NeededFirst(RailItem& _item, const ChamberlainHint& _hint, std::wstring_view _for)
{
  if (_hint.module != ModuleKind::Command && _hint.module != ModuleKind::Habitat)
  {
    return false;
  }
  _item.title = _hint.waiting ? std::format(L"The {} is being raised", ModuleLabel(_hint.module))
                              : std::format(L"Raise the {} for {}", ModuleLabel(_hint.module), _for);
  _item.detail = _hint.module == ModuleKind::Command ? std::format(L"{} needs a higher Command first.", Capitalized(std::wstring(_for)))
                                                     : std::format(L"{} needs more staff first.", Capitalized(std::wstring(_for)));
  return true;
}

/// The charter's step (D90, D108, SB.11) in words: the research, the Lab or Shipyard it needs, and
/// the settler, built and sent to found, or waiting for the goods its founding takes from home. The words say "the
/// governor's charter" in full (D352): the ruler holds a charter too, told at the arrival.
void CharterText(RailItem& _item, const ChamberlainHint& _hint, const SeatFeed& _feed, CommonLogic::SimDuration _startSinceMonday)
{
  constexpr std::wstring_view WHY = L"The governor's charter lets a settler found a colony in another group, under a governor of its own.";
  switch (_hint.point)
  {
  case HintPoint::Module:
    _item.jump = SiteJump(_hint, _feed);
    if (NeededFirst(_item, _hint, L"the governor's charter"))
    {
      break;
    }
    _item.title = _hint.waiting ? std::format(L"The {} is being raised", ModuleLabel(_hint.module))
                                : std::format(L"Raise the {} for the governor's charter", ModuleLabel(_hint.module));
    _item.detail = _hint.module == ModuleKind::Lab        ? std::wstring(L"Its next level opens the research of the governor's charter.")
                   : _hint.module == ModuleKind::IceWorks ? std::wstring(L"More propellant: the settler and its flight take it from home.")
                                                          : std::wstring(L"A settler needs a higher Shipyard to be built.");
    break;
  case HintPoint::Parts:
    // A level from the fourth up at home needs parts, which the Shipyard makes (D389; C-66).
    _item.title = _hint.waiting ? std::wstring(L"The Shipyard cannot make parts now")
                                : std::format(L"Make parts for the {}", ModuleLabel(_hint.module));
    _item.detail = L"Its next level needs parts, and the Shipyard makes them.";
    _item.jump = SiteJump(_hint, _feed);
    break;
  case HintPoint::Research:
    _item.title = _hint.waiting ? std::format(L"The {} is being researched", Lower(CommonLogic::ResearchName(_hint.research)))
                                : std::format(L"Research the {}", Lower(CommonLogic::ResearchName(_hint.research)));
    _item.detail = _hint.research == CommonLogic::ResearchItem::GovernorsCharter ? std::wstring(WHY)
                   : _hint.research == CommonLogic::ResearchItem::Freighter
                     ? std::wstring(L"Next in Reach, before the governor's charter. It carries goods between groups.")
                     : std::wstring(L"It lets the Shipyard build settlers.");
    _item.jump = SiteJump(_hint, _feed);
    break;
  case HintPoint::Ship:
    _item.title = L"Build a settler";
    _item.detail = std::wstring(L"At the Shipyard. ") + std::wstring(WHY);
    _item.jump = SiteJump(_hint, _feed);
    break;
  case HintPoint::ShipQueue:
    _item.title = L"The settler is being built";
    _item.detail = L"Send it out to found once it is ready.";
    _item.jump = SiteJump(_hint, _feed);
    break;
  case HintPoint::Send:
    if (_hint.waiting)
    {
      _item.title = std::format(L"The settler waits for goods to found at {}", BodyName(_feed, _hint.to));
      _item.detail = std::format(L"Founding takes {} materials and {} propellant from home, above its reserve.",
                                 UnitsText(_hint.materialsTenths), UnitsText(_hint.propellantTenths));
    }
    else
    {
      _item.title = std::format(L"Found a colony at {}", BodyName(_feed, _hint.to));
      // Docked at the site already, it founds where it is and flies nowhere (D447).
      const std::wstring flight = FlightLine(_hint, _feed, _startSinceMonday);
      _item.detail =
        (flight.empty() ? std::wstring(L"It is docked there.") : flight) + L" You choose its governor's temperament as it goes.";
    }
    _item.jump = {RailJump::Kind::Ship, _hint.ship, HomeBody(_feed)};
    _item.jump.to = _hint.to;
    break;
  default:
    break;
  }
}

/// The dug-in hint's step (D135, D136, D261) in words: the walls, the research that raises them past
/// level 1, or the Lab level that research needs.
void DugInText(RailItem& _item, const ChamberlainHint& _hint, const SeatFeed& _feed)
{
  constexpr std::wstring_view WHY = L"Raiders come again, and stronger. Shield 2 holds off two ships on its own.";
  switch (_hint.point)
  {
  case HintPoint::Module:
    if (NeededFirst(_item, _hint, L"the Shield"))
    {
      break;
    }
    if (_hint.module == ModuleKind::Lab)
    {
      _item.title = _hint.waiting ? std::wstring(L"The Lab is being raised") : std::wstring(L"Raise the Lab for the hardened shield");
      _item.detail = L"Its next level opens the research that raises the Shield.";
    }
    else
    {
      _item.title = _hint.waiting ? std::wstring(L"The Shield is being raised") : std::wstring(L"Raise the Shield");
      _item.detail = std::wstring(WHY);
    }
    break;
  case HintPoint::Research:
    _item.title = _hint.waiting ? std::format(L"The {} is being researched", Lower(CommonLogic::ResearchName(_hint.research)))
                                : std::format(L"Research {}", Lower(CommonLogic::ResearchName(_hint.research)));
    _item.detail = _hint.research == CommonLogic::ResearchItem::DugInDefenses
                     ? std::format(L"It lets the Shield rise past level 1. {}", WHY)
                     : std::wstring(L"First in Guard, before the hardened shield.");
    break;
  default:
    break;
  }
  _item.jump = SiteJump(_hint, _feed);
}

} // namespace

RailItem HintRailItem(const ChamberlainHint& _hint, const SeatFeed& _feed, CommonLogic::SimDuration _startSinceMonday)
{
  RailItem item;
  item.section = RailSection::Hint;
  switch (_hint.kind)
  {
  case HintKind::Threat:
  {
    // The first raid answers with a call sign, and the hint calls it by that name, as its card does (D414).
    const std::span<const CommonLogic::SituationReading> situations = _feed.view->Situations();
    const std::optional<CommonLogic::ForceId> contact =
      _hint.situation < situations.size() ? situations[_hint.situation].report.situation.contact : std::nullopt;
    const std::optional<std::wstring> callSign = contact.has_value() ? CallSignOf(_feed, *contact) : std::nullopt;
    item.title = callSign.has_value() ? *callSign + L" is coming" : std::wstring(L"Unknown ships are coming");
    item.detail = std::format(L"Answer {}, or let the standing order act. Tap to see what each answer would do.",
                              callSign.has_value() ? L"it" : L"them");
    item.jump = {RailJump::Kind::Answer, _hint.situation, std::nullopt};
    break;
  }
  case HintKind::OldLight:
    item.title = L"What you see is old light";
    item.detail = L"Those ships were where the map shows them hours ago: their light took that long to get here. They have "
                  L"moved since.";
    item.jump = {RailJump::Kind::Map, 0, std::nullopt};
    break;
  case HintKind::Shield:
    if (!NeededFirst(item, _hint, L"the Shield"))
    {
      item.title = _hint.waiting ? std::wstring(L"The Shield is being raised") : std::wstring(L"Raise the Shield");
      item.detail = L"Shield 1 needs no research. It fights on its own when raiders come, even with no ship at home.";
    }
    item.jump = SiteJump(_hint, _feed);
    break;
  case HintKind::FirstBuild:
    item.title = L"Your first build: a Shipyard";
    item.detail = L"On a free site. It builds ships, starting with a survey ship.";
    // The story's premise is told in the arrival, on every device, and not here (D309, C-19).
    item.jump = SiteJump(_hint, _feed);
    break;
  case HintKind::StandingAnswer:
    item.title = L"Set a standing order for unknown ships";
    item.detail = L"Ships will come while you are away. Say now what your base does when they do.";
    item.jump = {RailJump::Kind::Standing, static_cast<std::uint32_t>(_hint.situationKind), HomeBody(_feed)};
    break;
  case HintKind::SurveyOnward:
  case HintKind::SurveyShip:
    if (_hint.point == HintPoint::Send && _hint.waiting)
    {
      item.title = std::format(L"The survey ship is on its way to {}", BodyName(_feed, _hint.to));
      item.detail = L"It was sent there, not to survey. Send it to survey once it lands.";
      item.jump = {RailJump::Kind::Place, 0, _hint.to};
    }
    else if (_hint.point == HintPoint::Send)
    {
      item.title = std::format(L"Survey {}", BodyName(_feed, _hint.to));
      item.detail = FlightLine(_hint, _feed, _startSinceMonday);
      item.surveyReady = !item.detail.empty();
      item.jump = {RailJump::Kind::Ship, _hint.ship, HomeBody(_feed)};
      item.jump.to = _hint.to;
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
    // D190: the settler ship, then the guard ship queued behind it.
    item.title = _hint.research == CommonLogic::FIRST_SESSION_RESEARCH.front()
                   ? std::format(L"Research the {}", Lower(CommonLogic::ResearchName(_hint.research)))
                   : std::format(L"Queue the {} behind it", Lower(CommonLogic::ResearchName(_hint.research)));
    item.detail = _hint.research == CommonLogic::FIRST_SESSION_RESEARCH.front()
                    ? std::format(L"At the Lab. It takes {}, and lets the Shipyard build settlers.",
                                  DurationText(CommonLogic::ResearchDuration(_hint.research)))
                    : std::format(L"The Lab queues two. A guard ship meets raiders. It takes {} once the first is done.",
                                  DurationText(CommonLogic::ResearchDuration(_hint.research)));
    item.jump = SiteJump(_hint, _feed);
    break;
  case HintKind::Array:
    item.title = L"Next: an Array on a free site";
    item.detail = L"It shows what is out there, and how old that sight is. One crew builds it once the Shipyard stands.";
    item.jump = SiteJump(_hint, _feed);
    break;
  case HintKind::Mine:
    item.title = L"Raise the Mine to level 2";
    item.detail = L"More materials for everything after.";
    item.jump = SiteJump(_hint, _feed);
    break;
  case HintKind::DugIn:
    DugInText(item, _hint, _feed);
    break;
  case HintKind::FirstRun:
    // D378: a works makes nothing once its run has ended; the half-day run pays the most (D376).
    item.title = std::format(L"Set the {} on a run", ModuleLabel(_hint.module));
    item.detail = std::format(L"It makes nothing once its run ends. Half a day lasts {} and pays the most, for two visits a day.",
                              DurationText(CommonLogic::SimDuration::Minutes(CommonLogic::RUN_MINUTES[CommonLogic::FIRST_RUN])));
    item.jump = GroundJump(_hint, _feed);
    break;
  case HintKind::FirstLook:
    item.title = L"Read the ground with the Array";
    item.detail = std::format(L"Field {} has not been read. A look shows its ore and its ice; a worked field thins.", _hint.field + 1);
    item.jump = GroundJump(_hint, _feed);
    break;
  case HintKind::FirstMove:
    item.title = std::format(L"Move the {} to field {}", ModuleLabel(_hint.module), _hint.field + 1);
    item.detail = std::format(L"It was read richer in {} than the field the works stands on. It makes nothing for the {} of its move.",
                              _hint.module == ModuleKind::IceWorks ? L"ice" : L"ore",
                              DurationText(CommonLogic::SimDuration::Minutes(CommonLogic::WORKS_MOVE_MINUTES)));
    item.jump = GroundJump(_hint, _feed);
    break;
  case HintKind::FirstRequest:
  {
    // Kind-neutral: what it asks for is on its card (D114, D243).
    item.title = L"A governor asks you";
    item.detail = std::format(L"{}'s governor has asked for something. Send what it drafted, alter it, or refuse: your answer "
                              L"reaches it at the speed of light.",
                              BodyName(_feed, _hint.to));
    const CommonLogic::RequestReading* reading = _feed.view != nullptr ? _feed.view->FindRequest(_hint.request) : nullptr;
    item.jump = reading != nullptr ? RequestJump(reading->report) : RailJump{RailJump::Kind::Request, _hint.request, std::nullopt};
    break;
  }
  case HintKind::Charter:
    CharterText(item, _hint, _feed, _startSinceMonday);
    break;
  case HintKind::FirstFarReport:
    item.title = std::format(L"{}'s first report", BodyName(_feed, _hint.to));
    item.detail = L"Every report from it is as old as its light. Its governor builds by the plan in force: set yours on its planet "
                  L"screen.";
    item.jump = {RailJump::Kind::Place, 0, _hint.to};
    break;
  case HintKind::FirstConvoy:
    item.title = std::format(L"A freighter is on its way to {}", BodyName(_feed, _hint.to));
    item.detail =
      std::format(L"It lands {} with {} materials and {} propellant.", DayClockText(_hint.at.value_or(_feed.now), _startSinceMonday),
                  UnitsText(_hint.materialsTenths), UnitsText(_hint.propellantTenths));
    item.jump = {RailJump::Kind::Place, 0, _hint.to};
    break;
  }
  item.jump.fromHint = true;
  return item;
}

std::vector<RailItem> ChamberlainRailItems(const SeatFeed& _feed, CommonLogic::SimDuration _startSinceMonday)
{
  std::vector<RailItem> items;
  if (!_feed.Ready())
  {
    return items;
  }
  for (const ChamberlainHint& hint : CommonLogic::ChamberlainHintsAt(*_feed.view, *_feed.system, _feed.now))
  {
    items.push_back(HintRailItem(hint, _feed, _startSinceMonday));
  }
  return items;
}

} // namespace GameApp
