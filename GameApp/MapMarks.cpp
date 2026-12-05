#include "pch.h"

#include "MapMarks.h"

#include "Framing.h"
#include "Tuning.h"
#include "Units.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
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

/// Times and spans are ASCII.
[[nodiscard]] std::wstring Widen(std::string_view _text)
{
  return {_text.begin(), _text.end()};
}

} // namespace

std::vector<std::size_t> MarksUnder(std::span<const MapMark> _marks, NeuronClient::Point _point, float _targetPixels)
{
  const float half = _targetPixels * 0.5f;
  std::vector<std::size_t> under;
  for (std::size_t index = 0; index < _marks.size(); ++index)
  {
    const NeuronClient::Point center = _marks[index].center;
    if (std::abs(_point.x - center.x) <= half && std::abs(_point.y - center.y) <= half)
    {
      under.push_back(index);
    }
  }
  std::ranges::stable_sort(under,
                           [&](std::size_t _a, std::size_t _b)
                           {
                             const float a = NeuronClient::Distance(_marks[_a].center, _point);
                             const float b = NeuronClient::Distance(_marks[_b].center, _point);
                             return a < b || (a == b && _a > _b);
                           });
  return under;
}

TrackLook LookOf(CommonLogic::TrackState _state) noexcept
{
  switch (_state)
  {
  case CommonLogic::TrackState::Held:
    return {MarkShape::Disc, true, false, false, L"Held"};
  case CommonLogic::TrackState::OnRails:
    return {MarkShape::Ring, false, true, false, L"On rails"};
  case CommonLogic::TrackState::Bounded:
    return {MarkShape::Dotted, false, false, true, L"Bounded"};
  case CommonLogic::TrackState::Lost:
    return {MarkShape::Cross, false, false, false, L"Lost"};
  }
  return {MarkShape::Cross, false, false, false, L"Lost"};
}

std::wstring TrackCaption(const CommonLogic::TrackAssessment& _assessment, CommonLogic::SimTime _now,
                          CommonLogic::SimDuration _startSinceMonday)
{
  const TrackLook look = LookOf(_assessment.state);
  const std::wstring age = Widen(CommonLogic::FormatDuration(std::max(_now - _assessment.lastSeen, CommonLogic::SimDuration{})));
  switch (_assessment.state)
  {
  case CommonLogic::TrackState::Held:
    if (_assessment.stopTime.has_value() && *_assessment.stopTime > _now)
    {
      return std::format(L"{} · stops {}", look.word, Widen(CommonLogic::FormatClock(*_assessment.stopTime, _startSinceMonday)));
    }
    return std::format(L"{} · seen {} ago", look.word, age);
  case CommonLogic::TrackState::OnRails:
  case CommonLogic::TrackState::Bounded:
    return std::format(L"{} · dark {}", look.word, age);
  case CommonLogic::TrackState::Lost:
    break;
  }
  return std::format(L"{} since {}", look.word, Widen(CommonLogic::FormatClock(_assessment.lastSeen, _startSinceMonday)));
}

bool IsPresumed(CommonLogic::PlaceId _command, std::span<const CommonLogic::OrderRecord> _orders, CommonLogic::SimTime _now)
{
  return std::ranges::any_of(_orders,
                             [&](const CommonLogic::OrderRecord& _record)
                             {
                               return _record.order.recipient == _command && _record.drafted.lands <= _now &&
                                      !_record.acknowledged.has_value() && !_record.resultKnown.has_value() && !_record.lapsed;
                             });
}

FlightEnds EndsOf(const CommonLogic::Flight& _flight, const CommonLogic::StarSystem& _system, double _timeSeconds)
{
  if (!_flight.insideGroup)
  {
    return {_flight.startMeters, _flight.endMeters};
  }
  const CommonLogic::Vec2 group = _system.GroupCenterAt(_system.BodyAt(_flight.from).group, _timeSeconds);
  return {group + _flight.startMeters, group + _flight.endMeters};
}

OwnForcePlace PlaceOwnForce(const CommonLogic::ForceReading& _reading, std::optional<CommonLogic::PlaceId> _command,
                            std::span<const CommonLogic::OrderRecord> _orders, const CommonLogic::StarSystem& _system,
                            CommonLogic::SimTime _now)
{
  const CommonLogic::ForceReport& report = _reading.report;
  std::optional<CommonLogic::Flight> flight;
  if (report.flight.has_value())
  {
    flight = CommonLogic::PlanFlight(_system, report.body, report.flight->to, report.flight->departure, report.flight->profile);
  }

  OwnForcePlace place;
  place.positionMeters = CommonLogic::ForcePositionAt(_system, report.body, flight, _now.InSeconds());
  place.dockedAt = report.body;
  if (flight.has_value() && _now < flight->arrival)
  {
    place.flight = flight;
  }
  else if (flight.has_value())
  {
    place.dockedAt = flight->to;
  }
  place.presumed = _command.has_value() && IsPresumed(*_command, _orders, _now);
  return place;
}

double MapRedrawSeconds(double _fastestMetersPerSecond, double _pixelsPerMeter) noexcept
{
  const double pixelsPerSecond = _fastestMetersPerSecond * _pixelsPerMeter;
  if (!(pixelsPerSecond > 0.0))
  {
    return LONGEST_REDRAW_SECONDS;
  }
  return std::clamp(REDRAW_STEP_PIXELS / pixelsPerSecond, SHORTEST_REDRAW_SECONDS, LONGEST_REDRAW_SECONDS);
}

double TrackSpeedMetersPerSecond(const CommonLogic::TrackReport& _report, const CommonLogic::TrackAssessment& _assessment,
                                 CommonLogic::SimTime _now) noexcept
{
  const double age = std::max(0.0, (_now - _report.lightLeft).InSeconds());
  const double speed = _report.velocityMetersPerSecond.Length();
  switch (_assessment.state)
  {
  case CommonLogic::TrackState::Held:
    return speed + _report.accelerationMetersPerSecondSquared.Length() * age;
  case CommonLogic::TrackState::OnRails:
    return speed + _report.accelerationMetersPerSecondSquared.Length() * static_cast<double>(CommonLogic::SENSOR_SWEEP_SECONDS);
  case CommonLogic::TrackState::Bounded:
    return speed + CommonLogic::AccelerationMetersPerSecondSquared(CommonLogic::LOW_BURN_CEILING_MILLI_G) * age;
  case CommonLogic::TrackState::Lost:
    break;
  }
  return 0.0;
}

} // namespace GameApp
