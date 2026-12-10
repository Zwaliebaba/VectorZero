#include "pch.h"

#include "MapCaption.h"

#include "LightDelay.h"
#include "SeatText.h"
#include "Sensing.h"
#include "Units.h"

#include <algorithm>
#include <cstdint>
#include <format>
#include <optional>
#include <span>
#include <string>
#include <string_view>

namespace GameApp
{

namespace
{

[[nodiscard]] std::wstring Age(CommonLogic::SimDuration _age)
{
  return DurationText(std::max(_age, CommonLogic::SimDuration{})) + L" old";
}

/// How long, in the one unit a tag has room for: "40 min", "3 h", "2 d".
[[nodiscard]] std::wstring Span(CommonLogic::SimDuration _span)
{
  const double minutes = std::max(_span.InSeconds(), 0.0) / 60.0;
  if (minutes < 60.0)
  {
    return std::format(L"{} min", std::max<std::int64_t>(1, static_cast<std::int64_t>(minutes)));
  }
  const double hours = minutes / 60.0;
  return hours < 48.0 ? std::format(L"{} h", static_cast<std::int64_t>(hours))
                      : std::format(L"{} d", static_cast<std::int64_t>(hours / 24.0));
}

[[nodiscard]] std::wstring_view Burn(CommonLogic::Brightness _brightness) noexcept
{
  switch (_brightness)
  {
  case CommonLogic::Brightness::HardBurn:
    return L"Seen burning hard.";
  case CommonLogic::Brightness::LowBurn:
    return L"Seen burning low.";
  case CommonLogic::Brightness::Coasting:
    break;
  }
  return L"Seen with its drive off.";
}

} // namespace

std::wstring_view StateWords(CommonLogic::TrackState _state) noexcept
{
  switch (_state)
  {
  case CommonLogic::TrackState::Held:
    return L"in sight";
  case CommonLogic::TrackState::OnRails:
    return L"dark, course known";
  case CommonLogic::TrackState::Bounded:
    return L"dark, area known";
  case CommonLogic::TrackState::Lost:
    break;
  }
  return L"lost";
}

MapCaption CaptionForContact(const CommonLogic::Track& _track, const CommonLogic::TrackAssessment& _assessment, CommonLogic::SimTime _now,
                             const CommonLogic::StarSystem& _system, std::span<const CommonLogic::BodyId> _settlements,
                             CommonLogic::SimDuration _startSinceMonday)
{
  const CommonLogic::TrackReading& current = _track.Current();
  const CommonLogic::TrackReport& report = current.report;

  MapCaption caption;
  caption.name = std::format(L"Contact {}", _track.contact.index);
  caption.hasCard = true;
  caption.summary = std::wstring(StateWords(_assessment.state));
  if (_assessment.state == CommonLogic::TrackState::Lost)
  {
    caption.summary += L" since " + ClockText(_assessment.lastSeen, _now, _startSinceMonday);
  }
  if (report.strengthHighPoints > 0)
  {
    caption.summary += std::format(L" · strength {} to {}", report.strengthLowPoints, report.strengthHighPoints);
  }
  caption.summary += L" · seen " + ClockText(report.lightLeft, _now, _startSinceMonday) + L" there";
  caption.age = Age(_now - report.lightLeft);

  std::wstring details;
  switch (_assessment.state)
  {
  case CommonLogic::TrackState::Held:
    if (_assessment.stopTime.has_value() && *_assessment.stopTime > _now)
    {
      details += L"Coming to a stop at " + ClockText(*_assessment.stopTime, _now, _startSinceMonday) + L" on its present course. ";
    }
    break;
  case CommonLogic::TrackState::OnRails:
    details += L"Its drive is off where a sensor would have seen it burn, so it is still on its line. ";
    break;
  case CommonLogic::TrackState::Bounded:
    details += L"Its drive is off; it is somewhere inside the circle drawn. ";
    break;
  case CommonLogic::TrackState::Lost:
    details += L"Out of all sensor cover since " + ClockText(_assessment.lastSeen, _now, _startSinceMonday) +
               L"; it was last seen where the cross is. ";
    break;
  }

  // The earliest of the seat's settlements it could reach and stop at, by the one rule (MvpPlan 3.5).
  std::optional<std::pair<CommonLogic::SimTime, CommonLogic::BodyId>> earliest;
  if (_assessment.state != CommonLogic::TrackState::Lost)
  {
    for (const CommonLogic::BodyId settlement : _settlements)
    {
      const CommonLogic::SimTime arrives = CommonLogic::EarliestArrival(report, _system, settlement);
      if (!earliest.has_value() || arrives < earliest->first)
      {
        earliest = std::pair{arrives, settlement};
      }
    }
  }
  if (earliest.has_value())
  {
    details += earliest->first <= _now ? std::format(L"It could already have reached {}. ", BodyName(_system, earliest->second))
                                       : std::format(L"It could reach {} from {} at the earliest. ", BodyName(_system, earliest->second),
                                                     ClockText(earliest->first, _now, _startSinceMonday));
  }
  // The tag's line (M44): in sight, what it could reach and when; dark, how and for how long.
  switch (_assessment.state)
  {
  case CommonLogic::TrackState::Held:
    caption.tagLine = std::wstring(StateWords(_assessment.state));
    if (earliest.has_value())
    {
      caption.tagLine += earliest->first <= _now ? std::format(L" · could already have reached {}", BodyName(_system, earliest->second))
                                                 : std::format(L" · could reach {} {}", BodyName(_system, earliest->second),
                                                               ClockText(earliest->first, _now, _startSinceMonday));
    }
    break;
  case CommonLogic::TrackState::OnRails:
    caption.tagLine = L"course known · dark " + Span(_now - _assessment.lastSeen);
    break;
  case CommonLogic::TrackState::Bounded:
    caption.tagLine = L"area known · dark " + Span(_now - _assessment.lastSeen);
    break;
  case CommonLogic::TrackState::Lost:
    caption.tagLine = L"lost · dark " + Span(_now - _assessment.lastSeen);
    break;
  }
  details += std::wstring(Burn(report.brightness)) + L" ";
  details += L"Its light left it at " + ClockText(report.lightLeft, _now, _startSinceMonday) + L" and reached you at " +
             ClockText(current.received, _now, _startSinceMonday) + L".";
  caption.details = std::move(details);
  return caption;
}

MapCaption CaptionForForce(std::wstring_view _name, const CommonLogic::ForceReading& _reading, CommonLogic::BodyId _dockedAt,
                           const CommonLogic::Flight* _flight, bool _presumed, CommonLogic::SimTime _now,
                           const CommonLogic::StarSystem& _system, CommonLogic::SimDuration _startSinceMonday)
{
  MapCaption caption;
  caption.name = std::wstring(_name);
  caption.summary = std::format(L"strength {}", _reading.report.strengthPoints);
  caption.summary += _flight != nullptr ? L" · on its way to " + BodyName(_system, _flight->to) : L" · at " + BodyName(_system, _dockedAt);
  if (_presumed)
  {
    caption.summary += L" · not yet confirmed";
  }
  caption.summary += L" · heard " + ClockText(_reading.asOf, _now, _startSinceMonday);
  caption.age = Age(_now - _reading.asOf);

  std::wstring details;
  if (_flight != nullptr)
  {
    details += L"Flying to " + BodyName(_system, _flight->to) + L", arriving " + ClockText(_flight->arrival, _now, _startSinceMonday) +
               L", by the plan last heard of. ";
  }
  if (_presumed)
  {
    details += L"An order to it should have arrived, and you have not heard that it did: it is drawn where its last plan puts it. ";
  }
  details += L"Its last report was as of " + ClockText(_reading.asOf, _now, _startSinceMonday) + L" and reached you at " +
             ClockText(_reading.received, _now, _startSinceMonday) + L".";
  caption.details = std::move(details);
  return caption;
}

MapCaption CaptionForSeat(const CommonLogic::SeatLocation& _seat, CommonLogic::SimTime _now, const CommonLogic::StarSystem& _system,
                          CommonLogic::SimDuration _startSinceMonday)
{
  MapCaption caption;
  caption.name = L"Where you are";
  const bool flying = _seat.flight.has_value() && _now < _seat.flight->arrival;
  caption.summary = flying ? L"aboard, on the way to " + BodyName(_system, _seat.flight->to) : L"at " + BodyName(_system, _seat.body);
  caption.details = flying ? L"You are aboard a ship, arriving " + ClockText(_seat.flight->arrival, _now, _startSinceMonday) +
                               L". Every delay is measured from where the ship is."
                           : L"Every delay is measured from here.";
  return caption;
}

MapCaption CaptionForBody(const CommonLogic::StarSystem& _system, CommonLogic::BodyId _body, const CommonLogic::SeatLocation& _seat,
                          CommonLogic::SimTime _now, std::int32_t _delayScaleHundredths)
{
  MapCaption caption;
  caption.name = BodyName(_system, _body);
  const double seconds = _now.InSeconds();
  const double meters = CommonLogic::Distance(_seat.PositionAt(_system, seconds), _system.BodyPositionAt(_body, seconds));
  const CommonLogic::SimDuration light = CommonLogic::LightDelay(meters, _delayScaleHundredths);
  caption.summary = Widen(_system.GroupAt(_system.BodyAt(_body).group).name) + L" · news takes " + DurationText(light);
  caption.details = L"News from here is " + DurationText(light) + L" old when it reaches you, and an order takes as long to arrive.";
  return caption;
}

} // namespace GameApp
