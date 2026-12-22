#include "pch.h"

#include "SeatText.h"

#include "BriefingText.h"
#include "Sensing.h"
#include "Units.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cwctype>
#include <format>
#include <optional>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace GameApp
{

namespace
{

[[nodiscard]] std::string ClockOf(CommonLogic::SimTime _time)
{
  return CommonLogic::FormatClock(_time, CommonLogic::SimDuration::Hours(RUN_START_HOUR));
}

/// What a row is about, after "before" in "still in reach: 14 h 28 min before Farpoint can fall".
[[nodiscard]] std::wstring BeforeText(CommonLogic::LedgerEvent _event, const std::wstring& _subject)
{
  switch (_event)
  {
  case CommonLogic::LedgerEvent::Opened:
    return L"it was raised";
  case CommonLogic::LedgerEvent::Answered:
    return L"doctrine answers it";
  case CommonLogic::LedgerEvent::Ended:
    return L"it ends";
  case CommonLogic::LedgerEvent::Arrived:
    return L"they can arrive";
  case CommonLogic::LedgerEvent::AssaultAnswered:
    return L"doctrine answers the assault";
  case CommonLogic::LedgerEvent::OrderLands:
  case CommonLogic::LedgerEvent::ResultKnown:
    return L"its result";
  case CommonLogic::LedgerEvent::Falls:
    return _subject + L" can fall";
  }
  return {};
}

[[nodiscard]] std::wstring WhatText(const CommonLogic::LedgerRow& _row, const std::wstring& _subject)
{
  switch (_row.event)
  {
  case CommonLogic::LedgerEvent::Opened:
    if (_row.rangeMeters.has_value())
    {
      const std::wstring drives = _row.brightness == CommonLogic::Brightness::HardBurn
                                    ? L"burning hard"
                                    : (_row.brightness == CommonLogic::Brightness::LowBurn ? L"burning low" : L"drives off");
      const auto kilometers = static_cast<std::int64_t>(std::llround(*_row.rangeMeters / CommonLogic::METERS_PER_KILOMETER));
      return std::format(L"Contacts at {} km, {}", GroupedText(kilometers), drives);
    }
    return L"Raised";
  case CommonLogic::LedgerEvent::Answered:
    if (_row.response.has_value())
    {
      return std::format(L"{}: {}", _row.byOrder ? L"Your order" : L"Standing orders",
                         Capitalized(std::wstring(AnswerName(*_row.response))));
    }
    return L"Standing orders act";
  case CommonLogic::LedgerEvent::Ended:
    return L"It ended unanswered";
  case CommonLogic::LedgerEvent::Arrived:
    return _row.earliest ? L"They can have arrived" : L"They arrived";
  case CommonLogic::LedgerEvent::AssaultAnswered:
    return L"Standing orders answer the siege";
  case CommonLogic::LedgerEvent::OrderLands:
    return L"An order sent now lands";
  case CommonLogic::LedgerEvent::ResultKnown:
    return L"Earliest its result can be known";
  case CommonLogic::LedgerEvent::Falls:
    return _row.earliest ? std::format(L"Earliest {} can fall, and be heard to have fallen", _subject) : std::format(L"{} fell", _subject);
  }
  return {};
}

} // namespace

std::wstring Widen(std::string_view _text)
{
  return {_text.begin(), _text.end()};
}

std::wstring Capitalized(std::wstring _text)
{
  if (!_text.empty())
  {
    _text[0] = static_cast<wchar_t>(std::towupper(static_cast<wint_t>(_text[0])));
  }
  return _text;
}

std::wstring ClockText(CommonLogic::SimTime _time, CommonLogic::SimTime _now)
{
  const std::string clock = ClockOf(_time);
  const std::string today = ClockOf(_now);
  // "Tue 12:05": the day is the first three letters.
  if (clock.size() > 4 && today.size() > 4 && clock.compare(0, 3, today, 0, 3) == 0 && (_time - _now).InDays() < 1.0 &&
      (_now - _time).InDays() < 1.0)
  {
    return Widen(std::string_view(clock).substr(4));
  }
  return Widen(clock);
}

std::int64_t RunDay(CommonLogic::SimTime _time, CommonLogic::SimDuration _startSinceMonday) noexcept
{
  return static_cast<std::int64_t>(std::floor(((_time - CommonLogic::SimTime{}) + _startSinceMonday).InDays())) + 1;
}

std::wstring ClockText(CommonLogic::SimTime _time, CommonLogic::SimTime _now, CommonLogic::SimDuration _startSinceMonday)
{
  if (RunDay(_time, _startSinceMonday) == RunDay(_now, _startSinceMonday))
  {
    // FormatClock reads "Mon 07:00": the time alone after its space.
    const std::string clock = CommonLogic::FormatClock(_time, _startSinceMonday);
    return Widen(std::string_view(clock).substr(clock.rfind(' ') + 1));
  }
  return DayClockText(_time, _startSinceMonday);
}

std::wstring DayClockText(CommonLogic::SimTime _time)
{
  return Widen(ClockOf(_time));
}

std::wstring DayClockText(CommonLogic::SimTime _time, CommonLogic::SimDuration _startSinceMonday)
{
  // The day of the run, as the top bar counts it, and not FormatClock's weekday: the first week
  // gives day numbers, and its days fall on whatever weekday the player started (ADR-035).
  const std::string clock = CommonLogic::FormatClock(_time, _startSinceMonday);
  return std::format(L"Day {} {}", RunDay(_time, _startSinceMonday), Widen(std::string_view(clock).substr(clock.rfind(' ') + 1)));
}

std::wstring DurationText(CommonLogic::SimDuration _duration)
{
  return Widen(CommonLogic::FormatDuration(_duration));
}

std::wstring TenthsText(std::int64_t _tenths)
{
  const std::int64_t magnitude = _tenths < 0 ? -_tenths : _tenths;
  return std::format(L"{}{}.{}", _tenths < 0 ? L"-" : L"", GroupedText(magnitude / 10), magnitude % 10);
}

std::wstring GroupedText(std::int64_t _value)
{
  const std::wstring digits = std::to_wstring(_value < 0 ? -_value : _value);
  std::wstring grouped;
  for (std::size_t index = 0; index < digits.size(); ++index)
  {
    if (index > 0 && (digits.size() - index) % 3 == 0)
    {
      grouped += L',';
    }
    grouped += digits[index];
  }
  return _value < 0 ? L"-" + grouped : grouped;
}

std::wstring ThrustText(std::int32_t _thrustMilliG)
{
  if (_thrustMilliG % CommonLogic::MILLI_G_PER_G == 0)
  {
    return std::format(L"{} g", _thrustMilliG / CommonLogic::MILLI_G_PER_G);
  }
  std::wstring fraction = std::format(L"{:03}", _thrustMilliG % CommonLogic::MILLI_G_PER_G);
  while (!fraction.empty() && fraction.back() == L'0')
  {
    fraction.pop_back();
  }
  return std::format(L"{}.{} g", _thrustMilliG / CommonLogic::MILLI_G_PER_G, fraction);
}

std::wstring_view ResponseName(CommonLogic::Response _response) noexcept
{
  switch (_response)
  {
  case CommonLogic::Response::StandTo:
    return L"stand to";
  case CommonLogic::Response::Shadow:
    return L"shadow";
  case CommonLogic::Response::CoverTheApproach:
    return L"cover the approach";
  case CommonLogic::Response::Hold:
    return L"hold";
  case CommonLogic::Response::EvacuateAndScuttle:
    return L"evacuate and scuttle";
  case CommonLogic::Response::BuyThemOff:
    return L"buy them off";
  case CommonLogic::Response::RelieveWhenTheClockStarts:
    return L"relieve when the clock starts";
  case CommonLogic::Response::RelieveAtOnce:
    return L"relieve at once";
  case CommonLogic::Response::Stay:
    return L"stay";
  case CommonLogic::Response::PressOn:
    return L"press on";
  case CommonLogic::Response::StandOff:
    return L"stand off";
  case CommonLogic::Response::TurnBack:
    return L"turn back";
  case CommonLogic::Response::Ration:
    return L"ration";
  case CommonLogic::Response::EmergencyRun:
    return L"emergency run";
  case CommonLogic::Response::Buy:
    return L"buy";
  }
  return L"?";
}

std::wstring_view SituationName(CommonLogic::SituationKind _kind) noexcept
{
  switch (_kind)
  {
  case CommonLogic::SituationKind::UnknownContactInbound:
    return L"unknown contact inbound";
  case CommonLogic::SituationKind::SettlementUnderAssault:
    return L"settlement under assault";
  case CommonLogic::SituationKind::SettlementThreatened:
    return L"settlement threatened";
  case CommonLogic::SituationKind::ConvoyThreatened:
    return L"convoy threatened";
  case CommonLogic::SituationKind::SupplyLow:
    return L"supply low";
  }
  return L"?";
}

std::wstring_view OddsName(CommonLogic::AcceptedOdds _odds) noexcept
{
  switch (_odds)
  {
  case CommonLogic::AcceptedOdds::Evens:
    return L"evens";
  case CommonLogic::AcceptedOdds::ThreeToTwo:
    return L"3:2";
  case CommonLogic::AcceptedOdds::TwoToOne:
    return L"2:1";
  case CommonLogic::AcceptedOdds::Any:
    return L"any";
  }
  return L"?";
}

std::wstring_view AimName(CommonLogic::Aim _aim) noexcept
{
  switch (_aim)
  {
  case CommonLogic::Aim::Reinforce:
    return L"Reinforce";
  case CommonLogic::Aim::Strike:
    return L"Strike";
  case CommonLogic::Aim::Scout:
    return L"Scout";
  case CommonLogic::Aim::Found:
    return L"Found an outpost";
  case CommonLogic::Aim::Escort:
    return L"Escort a convoy";
  case CommonLogic::Aim::MoveTheSeat:
    return L"Move the seat";
  }
  return L"?";
}

std::wstring_view EndName(CommonLogic::EndCondition _end) noexcept
{
  switch (_end)
  {
  case CommonLogic::EndCondition::Stay:
    return L"Stay there";
  case CommonLogic::EndCondition::ReturnByDate:
    return L"Return by a date";
  case CommonLogic::EndCondition::ReturnAfterEngagement:
    return L"Return after its first engagement";
  }
  return L"?";
}

std::wstring_view MomentName(CommonLogic::OperationMoment _moment) noexcept
{
  switch (_moment)
  {
  case CommonLogic::OperationMoment::Leaves:
    return L"leaves";
  case CommonLogic::OperationMoment::TurnsRound:
    return L"turns round";
  case CommonLogic::OperationMoment::Arrives:
    return L"arrives";
  case CommonLogic::OperationMoment::Acts:
    return L"acts";
  case CommonLogic::OperationMoment::Returns:
    return L"is back";
  }
  return L"?";
}

std::wstring_view ResourceName(CommonLogic::Resource _resource) noexcept
{
  return _resource == CommonLogic::Resource::Materials ? L"materials" : L"propellant";
}

std::wstring_view OrderKindName(CommonLogic::OrderKind _kind) noexcept
{
  switch (_kind)
  {
  case CommonLogic::OrderKind::AskForDetail:
    return L"a request for detail";
  case CommonLogic::OrderKind::SetStandingAnswer:
    return L"a doctrine change";
  case CommonLogic::OrderKind::SetAcceptedOdds:
    return L"a change of odds";
  case CommonLogic::OrderKind::Answer:
    return L"an answer";
  case CommonLogic::OrderKind::Operation:
    return L"an operation";
  case CommonLogic::OrderKind::HoldConvoy:
    return L"a convoy order";
  case CommonLogic::OrderKind::SendFreighter:
    return L"a freighter";
  case CommonLogic::OrderKind::BuildStrength:
    return L"a build";
  case CommonLogic::OrderKind::BuildSensor:
    return L"a sensor";
  case CommonLogic::OrderKind::PointArray:
    return L"the array";
  case CommonLogic::OrderKind::Build:
    return L"a module build";
  case CommonLogic::OrderKind::CancelBuild:
    return L"a canceled build";
  case CommonLogic::OrderKind::BuildShip:
    return L"a ship's build";
  case CommonLogic::OrderKind::CancelShip:
    return L"a canceled ship";
  case CommonLogic::OrderKind::SendShip:
    return L"a ship sent";
  case CommonLogic::OrderKind::TakeOpportunity:
    return L"an offer taken";
  case CommonLogic::OrderKind::DeclineOpportunity:
    return L"an offer declined";
  case CommonLogic::OrderKind::StartResearch:
    return L"research started";
  case CommonLogic::OrderKind::CancelResearch:
    return L"research canceled";
  case CommonLogic::OrderKind::SetPlan:
    return L"a plan";
  case CommonLogic::OrderKind::SetSupplyRule:
    return L"a supply rule";
  case CommonLogic::OrderKind::AnswerRequest:
    return L"an answer to a request";
  case CommonLogic::OrderKind::SendCargo:
    return L"a cargo";
  case CommonLogic::OrderKind::MoveWorks:
    return L"a works moved";
  case CommonLogic::OrderKind::MoveFoot:
    return L"the foot moved";
  case CommonLogic::OrderKind::SetGuardOrders:
    return L"guard orders";
  case CommonLogic::OrderKind::SetRun:
    return L"a run set";
  case CommonLogic::OrderKind::Prospect:
    return L"a field prospected";
  case CommonLogic::OrderKind::BuildParts:
    return L"parts ordered";
  }
  return L"an order";
}

std::wstring BudgetText(const CommonLogic::ResponseBudget& _budget)
{
  switch (_budget.line)
  {
  case CommonLogic::ResponseLine::HoldsWithoutYou:
    return L"holds without you";
  case CommonLogic::ResponseLine::InReach:
    return _budget.help.has_value() ? std::format(L"in reach: help {}", DurationText(*_budget.help)) : std::wstring(L"in reach");
  case CommonLogic::ResponseLine::CannotBeRelieved:
    return _budget.help.has_value() ? std::format(L"cannot be relieved: help {}", DurationText(*_budget.help))
                                    : std::wstring(L"cannot be relieved");
  }
  return {};
}

std::wstring BodyName(const CommonLogic::StarSystem& _system, CommonLogic::BodyId _body)
{
  if (_body.index >= _system.BodyCount())
  {
    return L"somewhere unknown";
  }
  return Widen(_system.BodyAt(_body).name);
}

std::wstring ConvoyName(const CommonLogic::PlaceView& _view, const CommonLogic::StarSystem& _system, std::uint32_t _convoy)
{
  // Every convoy the view knows a passage of, by its index: the last report of each.
  std::vector<std::pair<std::uint32_t, CommonLogic::ConvoyPassage>> known;
  for (const CommonLogic::SituationReading& reading : _view.Situations())
  {
    const CommonLogic::Situation& situation = reading.report.situation;
    if (situation.about.kind != CommonLogic::SituationKind::ConvoyThreatened || !situation.convoy.has_value())
    {
      continue;
    }
    const auto same = std::ranges::find(known, situation.about.subject, &std::pair<std::uint32_t, CommonLogic::ConvoyPassage>::first);
    if (same != known.end())
    {
      same->second = *situation.convoy;
    }
    else
    {
      known.emplace_back(situation.about.subject, *situation.convoy);
    }
  }
  const auto mine = std::ranges::find(known, _convoy, &std::pair<std::uint32_t, CommonLogic::ConvoyPassage>::first);
  if (mine == known.end())
  {
    return std::format(L"convoy {}", _convoy);
  }
  const CommonLogic::ConvoyPassage& passage = mine->second;
  std::wstring name = std::format(L"the {}–{} convoy", BodyName(_system, passage.from), BodyName(_system, passage.to));
  const bool shared =
    std::ranges::any_of(known, [&](const std::pair<std::uint32_t, CommonLogic::ConvoyPassage>& _other)
                        { return _other.first != _convoy && _other.second.from == passage.from && _other.second.to == passage.to; });
  if (shared)
  {
    name += L" of " + DayClockText(passage.departure);
  }
  return name;
}

std::wstring SubjectText(const CommonLogic::StarSystem& _system, const CommonLogic::SituationSubject& _subject,
                         const CommonLogic::PlaceView* _view)
{
  if (CommonLogic::IsAboutSettlement(_subject.kind))
  {
    return BodyName(_system, CommonLogic::BodyId{static_cast<std::uint16_t>(_subject.subject)});
  }
  if (_subject.kind == CommonLogic::SituationKind::ConvoyThreatened)
  {
    return _view != nullptr ? ConvoyName(*_view, _system, _subject.subject) : std::format(L"convoy {}", _subject.subject);
  }
  return std::format(L"store {}", _subject.subject);
}

std::vector<LedgerRowText> LedgerText(const CommonLogic::Ledger& _ledger, CommonLogic::SimTime _now, const std::wstring& _subject)
{
  std::vector<LedgerRowText> rows;
  rows.reserve(_ledger.rows.size());
  for (std::size_t index = 0; index < _ledger.rows.size(); ++index)
  {
    const CommonLogic::LedgerRow& row = _ledger.rows[index];
    const std::wstring from = row.earliest ? L"from " : L"";
    LedgerRowText text;
    if (row.there.has_value())
    {
      text.there = std::format(L"{}{}", from, ClockText(*row.there, _now));
    }
    text.here = std::format(L"{}{}", row.event == CommonLogic::LedgerEvent::OrderLands ? L"sent " : from, ClockText(row.here, _now));
    text.what = WhatText(row, _subject);
    switch (row.mark)
    {
    case CommonLogic::LedgerMark::Known:
      text.mark = L"known";
      break;
    case CommonLogic::LedgerMark::NotYetHeard:
      text.mark = L"not yet heard";
      break;
    case CommonLogic::LedgerMark::Ahead:
      break;
    case CommonLogic::LedgerMark::NoSiegeHeard:
      text.mark = L"Watch: no siege heard";
      break;
    }
    if (row.event == CommonLogic::LedgerEvent::OrderLands)
    {
      const std::optional<CommonLogic::SimDuration> margin = _ledger.Margin();
      if (_ledger.reaches.has_value() && *_ledger.reaches < _ledger.rows.size() && margin.has_value())
      {
        text.mark =
          std::format(L"still in reach: {} before {}", DurationText(*margin), BeforeText(_ledger.rows[*_ledger.reaches].event, _subject));
      }
      else if (std::ranges::any_of(_ledger.rows,
                                   [](const CommonLogic::LedgerRow& _row) { return _row.mark == CommonLogic::LedgerMark::NoSiegeHeard; }))
      {
        // Nothing is known to have begun for an order to reach: it is not too late, and standing
        // orders hold (the owner's decision of 5 December 2026).
        text.mark = L"Watch: no siege heard";
      }
      else
      {
        text.mark = L"too late";
      }
    }
    rows.push_back(std::move(text));
  }
  return rows;
}

} // namespace GameApp
