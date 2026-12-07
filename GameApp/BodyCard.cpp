#include "pch.h"

#include "BodyCard.h"

#include "LightDelay.h"
#include "SeatText.h"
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
                      std::int32_t _delayScaleHundredths, CommonLogic::GroupId _homeGroup, std::span<const CommonLogic::BodyId> _outposts)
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
  if (card.hasBase)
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
  std::optional<CommonLogic::SimTime> seen;
  const auto newer = [&](CommonLogic::SimTime _at) { seen = seen.has_value() ? std::max(*seen, _at) : _at; };
  for (const CommonLogic::OutpostReading& reading : _view.Outposts())
  {
    if (reading.report.body == _body)
    {
      newer(reading.report.asOf);
    }
  }
  if (survey != nullptr)
  {
    newer(survey->report.surveyed);
  }
  if (const CommonLogic::SettlementReading* settlement = _view.FindSettlement(_body); settlement != nullptr)
  {
    newer(settlement->report.at);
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

  // In stage A a far place is inspected, not acted on (D176); in the home group a ship can be sent.
  card.canSend = !card.isFar;
  return card;
}

} // namespace GameApp
