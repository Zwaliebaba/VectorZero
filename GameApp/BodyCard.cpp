#include "pch.h"

#include "BodyCard.h"

#include "DiscoverySheet.h"
#include "Flight.h"
#include "LightDelay.h"
#include "Module.h"
#include "OutpostState.h"
#include "SeatText.h"
#include "StrikeReport.h"
#include "Tuning.h"
#include "Units.h"

#include <algorithm>
#include <cmath>
#include <format>
#include <optional>
#include <string>

namespace GameApp
{

namespace
{

/// From a hundredth of an astronomical unit, a distance is given in them.
constexpr double SMALLEST_AU_SHOWN = 0.01;

} // namespace

std::wstring FreeSitesText()
{
  return std::format(L"{} build sites, all free", CommonLogic::CommandSites(1) - CommonLogic::OUTPOST_FEWER_SITES);
}

std::optional<CommonLogic::SimTime> NewestReportOf(const CommonLogic::PlaceView& _view, CommonLogic::BodyId _body)
{
  std::optional<CommonLogic::SimTime> seen;
  const auto newer = [&](CommonLogic::SimTime _at) { seen = seen.has_value() ? std::max(*seen, _at) : _at; };
  for (const CommonLogic::OutpostReading& reading : _view.Outposts())
  {
    if (reading.report.body == _body)
    {
      newer(reading.report.asOf);
    }
  }
  if (const CommonLogic::SurveyReading* survey = _view.FindSurvey(_body); survey != nullptr)
  {
    newer(survey->report.surveyed);
  }
  if (const CommonLogic::SettlementReading* settlement = _view.FindSettlement(_body); settlement != nullptr)
  {
    newer(settlement->report.at);
  }
  if (const CommonLogic::RaidSourceReading* source = _view.FindRaidSource(_body); source != nullptr)
  {
    newer(source->report.lit);
    if (const std::optional<GuardHeard> guard = GuardHeardAt(_view, _body); guard.has_value())
    {
      newer(guard->at);
    }
  }
  return seen;
}

std::wstring DistanceText(double _meters)
{
  const double au = _meters / CommonLogic::METERS_PER_AU;
  if (au >= SMALLEST_AU_SHOWN)
  {
    return au >= 10.0 ? std::format(L"{:.1f} AU", au) : std::format(L"{:.2f} AU", au);
  }
  return GroupedText(std::llround(_meters / CommonLogic::METERS_PER_KILOMETER)) + L" km";
}

BodyCard ReadBodyCard(const CommonLogic::StarSystem& _system, CommonLogic::BodyId _body, const CommonLogic::PlaceView& _view,
                      const CommonLogic::SeatBrief& _brief, const CommonLogic::SeatLocation& _seat, CommonLogic::SimTime _now,
                      std::int32_t _delayScaleHundredths, CommonLogic::GroupId _homeGroup, std::span<const CommonLogic::BodyId> _outposts,
                      CommonLogic::SimDuration _startSinceMonday)
{
  BodyCard card;
  card.body = _body;
  card.name = BodyName(_system, _body);
  if (_body.index >= _system.BodyCount())
  {
    return card;
  }
  const CommonLogic::GroupId group = _system.BodyAt(_body).group;
  const std::wstring groupName = Widen(_system.GroupAt(group).name);
  card.isFar = group != _homeGroup;

  // Distance and light from where the seat is, on the client's system: geometry, not a report.
  const double seconds = _now.InSeconds();
  const double meters = CommonLogic::Distance(_seat.PositionAt(_system, seconds), _system.BodyPositionAt(_body, seconds));
  card.distance = DistanceText(meters);
  card.light = DurationText(CommonLogic::LightDelay(meters, _delayScaleHundredths));

  // What it is, as far as the seat was told.
  const auto base = std::ranges::find(_outposts, _body);
  card.hasBase = base != _outposts.end();
  const CommonLogic::SurveyReading* survey = _view.FindSurvey(_body);
  const bool raidSource = _view.FindRaidSource(_body) != nullptr;
  if (raidSource)
  {
    // Where raiders fly from (D418): what it is, and its guard, only a survey says.
    const std::optional<GuardHeard> guard = GuardHeardAt(_view, _body);
    card.kind = BaseFellAt(_view, _body) ? std::wstring(L"The raiders' base until your strike")
                : survey == nullptr || !guard.has_value()
                  ? std::wstring(L"Raiders lit their drives here · not surveyed")
                  : (guard->points > 0 ? std::format(L"Guard {}", guard->points) : std::wstring(L"No guard")) +
                      (WatchedUntil(_view, _body, _now).has_value() ? L" · your buoy is watching"
                       : guard->byStrike                            ? L" after your strike"
                                                                    : L" when surveyed");
    if (const CommonLogic::OrderRecord* const last = LastStrikeOn(_view, _body); last != nullptr)
    {
      card.lastStrike = last->order.id;
    }
  }
  else if (card.hasBase)
  {
    card.kind = (base == _outposts.begin() ? L"Home base · " : L"Base · ") + groupName;
  }
  else if (survey != nullptr && survey->report.settledBy.has_value())
  {
    card.kind = (*survey->report.settledBy == _brief.empire ? L"Settled by you · " : L"Settled by another power · ") + groupName;
  }
  else if (card.isFar)
  {
    card.kind = survey != nullptr ? L"Far group · unclaimed when surveyed" : L"Far group · not surveyed";
  }
  else
  {
    card.kind = groupName + (survey != nullptr ? L"'s group · surveyed" : L"'s group · not surveyed");
  }

  // How old the newest report of it is: what it saw, not when it arrived.
  std::optional<CommonLogic::SimTime> seen = NewestReportOf(_view, _body);
  if (WatchedUntil(_view, _body, _now).has_value())
  {
    // A buoy says what changes, so what it last said is as old as its light (D432).
    seen = _now - CommonLogic::LightDelay(meters, _delayScaleHundredths);
  }
  card.live = !_seat.flight.has_value() && _seat.body == _body;
  if (card.live)
  {
    card.report = L"Live";
  }
  else if (seen.has_value())
  {
    card.report = DurationText(std::max(CommonLogic::SimDuration{}, _now - *seen)) + L" old";
  }
  else
  {
    card.report = L"No report yet";
  }

  // The map's label says the one thing that matters most: how old a far place's report is, what a
  // near one is.
  if (card.isFar)
  {
    card.mapLine = card.report;
  }
  else
  {
    card.mapLine = card.hasBase ? (base == _outposts.begin() ? L"Home base" : L"Base") : survey != nullptr ? L"Surveyed" : L"Not surveyed";
    if (card.live)
    {
      card.mapLine += L" · live";
    }
  }

  card.look = DiscoveryLabel(_view, _brief.system, _body);
  if (const std::optional<CommonLogic::DiscoveryRecord> site = KnownSiteAt(_view, _brief.system, _body); !card.hasBase && site.has_value())
  {
    card.mapLine += *site == CommonLogic::DiscoveryRecord::Hull        ? L" · dark hull"
                    : *site == CommonLogic::DiscoveryRecord::Threshold ? L" · a door"
                    : *site == CommonLogic::DiscoveryRecord::Notebook  ? L" · a shelter"
                                                                       : L" · signal heard";
  }

  // What the survey found, for a surveyed body of the home group: its sites, how many are free, and
  // the survey's own facts. A base's sites are its report's; a body with none would have the sites a
  // founding follows the rules to (ADR-032).
  if (survey != nullptr && !card.isFar)
  {
    const std::optional<CommonLogic::EmpireId>& settledBy = survey->report.settledBy;
    const std::wstring who = !settledBy.has_value()        ? std::wstring(L"unclaimed")
                             : *settledBy == _brief.empire ? std::wstring(L"settled by you")
                                                           : std::wstring(L"settled by another power");
    card.surveyLine = L"Surveyed " + DayClockText(survey->report.surveyed, _startSinceMonday) + L" · " + who;
    const auto outpost =
      std::ranges::find_if(_view.Outposts(), [&](const CommonLogic::OutpostReading& _reading) { return _reading.report.body == _body; });
    if (outpost != _view.Outposts().end())
    {
      const CommonLogic::OutpostState& state = outpost->report.state;
      card.sitesLine = std::format(L"{} build sites · {} free", state.Sites(), state.Sites() - state.SitesUsed());
    }
    else
    {
      card.sitesLine = std::format(L"{} · Command up to {}", FreeSitesText(), CommonLogic::OUTPOST_COMMAND_HIGHEST_LEVEL);
    }
  }

  // A ship can be sent anywhere: to a far place to survey it or to move there, as the rules allow;
  // the send sheet says why a founding there waits (D224). A far place's card gives how long a flight
  // at 1 g takes there from the seat's place, or from the home base while the seat is aboard a ship.
  card.canSend = !raidSource || survey == nullptr;
  card.canStrike = raidSource && survey != nullptr && !BaseFellAt(_view, _body);
  if (raidSource && survey != nullptr)
  {
    for (const CommonLogic::OutpostReading& reading : _view.Outposts())
    {
      const auto ready =
        std::ranges::find_if(reading.report.fleet, [](const CommonLogic::ShipReport& _ship)
                             { return CommonLogic::SurveysAgain(_ship.kind) && _ship.status == CommonLogic::ShipStatus::Docked; });
      if (ready != reading.report.fleet.end())
      {
        card.countAgain = ready->kind == CommonLogic::ShipKind::PicketBuoy ? L"Send a buoy to watch" : L"Send a drone to count";
        break;
      }
    }
  }
  if (card.isFar)
  {
    const std::optional<CommonLogic::BodyId> from = !_seat.flight.has_value() ? std::optional<CommonLogic::BodyId>{_seat.body}
                                                    : !_outposts.empty()      ? std::optional<CommonLogic::BodyId>{_outposts.front()}
                                                                              : std::nullopt;
    if (from.has_value() && from->index < _system.BodyCount() && *from != _body)
    {
      if (const std::optional<CommonLogic::Flight> flight =
            CommonLogic::PlanFlight(_system, *from, _body, _now, {CommonLogic::MILLI_G_PER_G, std::nullopt});
          flight.has_value())
      {
        card.flight = L"Flight at 1 g: " + DurationText(flight->arrival - flight->departure);
      }
    }
  }
  return card;
}

namespace
{

/// The distance and light from the seat to _worldMeters, and the age of what the seat sees of it:
/// as old as its light, unless _live.
void PlaceOnCard(BodyCard& _card, CommonLogic::Vec2 _worldMeters, bool _live, const CommonLogic::StarSystem& _system,
                 const CommonLogic::SeatLocation& _seat, CommonLogic::SimTime _now, std::int32_t _delayScaleHundredths)
{
  const double meters = CommonLogic::Distance(_seat.PositionAt(_system, _now.InSeconds()), _worldMeters);
  const CommonLogic::SimDuration light = CommonLogic::LightDelay(meters, _delayScaleHundredths);
  _card.distance = DistanceText(meters);
  _card.light = DurationText(light);
  _card.live = _live;
  _card.report = _live ? std::wstring(L"Live") : DurationText(light) + L" old";
}

} // namespace

BodyCard ReadPrimaryCard(const CommonLogic::StarSystem& _system, CommonLogic::GroupId _group, const CommonLogic::SeatLocation& _seat,
                         CommonLogic::SimTime _now, std::int32_t _delayScaleHundredths, CommonLogic::GroupId _homeGroup)
{
  BodyCard card;
  card.subject = CardSubject::Primary;
  card.index = _group.index;
  if (_group.index >= _system.GroupCount())
  {
    return card;
  }
  card.name = Widen(_system.GroupAt(_group).name);
  card.isFar = _group != _homeGroup;
  // Only a giant is modelled at a group's centre (D199): Hollin.
  card.kind = card.isFar ? L"Giant planet · centre of its group" : L"Giant planet · centre of the home group";
  const bool docked = !_seat.flight.has_value() && _seat.body.index < _system.BodyCount() && _system.BodyAt(_seat.body).group == _group;
  PlaceOnCard(card, _system.GroupCenterAt(_group, _now.InSeconds()), docked, _system, _seat, _now, _delayScaleHundredths);
  card.mapLine = card.report;
  return card;
}

BodyCard ReadStarCard(std::wstring_view _starName, const CommonLogic::StarSystem& _system, const CommonLogic::SeatLocation& _seat,
                      CommonLogic::SimTime _now, std::int32_t _delayScaleHundredths)
{
  BodyCard card;
  card.subject = CardSubject::Star;
  card.name = std::wstring(_starName);
  card.kind = L"The star";
  card.isFar = true;
  PlaceOnCard(card, {}, false, _system, _seat, _now, _delayScaleHundredths);
  card.mapLine = card.report;
  return card;
}

BodyCard ReadMarkCard(CardSubject _subject, std::uint32_t _force, std::wstring_view _name, std::wstring_view _line,
                      CommonLogic::Vec2 _worldMeters, const CommonLogic::StarSystem& _system, const CommonLogic::SeatLocation& _seat,
                      CommonLogic::SimTime _now, std::int32_t _delayScaleHundredths)
{
  BodyCard card;
  card.subject = _subject;
  card.index = _force;
  card.name = std::wstring(_name);
  card.kind = (_subject == CardSubject::Contact ? std::wstring(L"Contact · ") : std::wstring(L"Your ship · ")) + std::wstring(_line);
  PlaceOnCard(card, _worldMeters, false, _system, _seat, _now, _delayScaleHundredths);
  card.mapLine = std::wstring(_line);
  return card;
}

} // namespace GameApp
