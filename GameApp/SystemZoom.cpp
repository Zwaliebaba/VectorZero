#include "pch.h"

#include "SystemZoom.h"

#include <algorithm>
#include <cmath>

namespace GameApp
{

void SystemZoom::Open(CommonLogic::BodyId _body) noexcept
{
  m_stage = ZoomStage::Outpost;
  m_subject = _body;
  m_from.reset();
}

bool SystemZoom::Enter(CommonLogic::BodyId _body, std::int64_t _milliseconds) noexcept
{
  switch (m_stage)
  {
  case ZoomStage::Map:
    m_from.reset();
    break;
  case ZoomStage::Outpost:
    if (m_subject == _body)
    {
      return false;
    }
    m_from = m_subject; // body to body
    break;
  case ZoomStage::Leaving:
    if (m_subject != _body)
    {
      return false;
    }
    Reverse(ZoomStage::Entering, _milliseconds);
    return true;
  case ZoomStage::Entering:
    return false;
  }
  m_stage = ZoomStage::Entering;
  m_subject = _body;
  m_startedMilliseconds = _milliseconds;
  return true;
}

bool SystemZoom::Leave(std::int64_t _milliseconds) noexcept
{
  switch (m_stage)
  {
  case ZoomStage::Outpost:
    m_stage = ZoomStage::Leaving;
    m_from.reset();
    m_startedMilliseconds = _milliseconds;
    return true;
  case ZoomStage::Entering:
    Reverse(ZoomStage::Leaving, _milliseconds);
    return true;
  case ZoomStage::Map:
  case ZoomStage::Leaving:
    break;
  }
  return false;
}

void SystemZoom::Lose() noexcept
{
  *this = SystemZoom{};
}

void SystemZoom::Reverse(ZoomStage _to, std::int64_t _milliseconds) noexcept
{
  // Smoothstep is symmetric, s(1 − x) = 1 − s(x): starting the other way at 1 − x of its time keeps
  // the closeness where it is.
  const double gone = Share(_milliseconds);
  m_stage = _to;
  m_from.reset();
  m_startedMilliseconds = _milliseconds - std::llround((1.0 - gone) * static_cast<double>(HANDOFF_MILLISECONDS));
}

void SystemZoom::Tick(std::int64_t _milliseconds) noexcept
{
  if (!Gliding() || _milliseconds - m_startedMilliseconds < HANDOFF_MILLISECONDS)
  {
    return;
  }
  if (m_stage == ZoomStage::Entering)
  {
    m_stage = ZoomStage::Outpost;
    m_from.reset();
  }
  else
  {
    m_stage = ZoomStage::Map;
    m_subject.reset();
  }
}

double SystemZoom::Share(std::int64_t _milliseconds) const noexcept
{
  return std::clamp(static_cast<double>(_milliseconds - m_startedMilliseconds) / static_cast<double>(HANDOFF_MILLISECONDS), 0.0, 1.0);
}

double SystemZoom::Closeness(std::int64_t _milliseconds) const noexcept
{
  switch (m_stage)
  {
  case ZoomStage::Map:
    return 0.0;
  case ZoomStage::Outpost:
    return 1.0;
  case ZoomStage::Entering:
  case ZoomStage::Leaving:
    break;
  }
  const double share = Share(_milliseconds);
  // Smoothstep: it leaves gently and arrives gently, and is exactly 0 and 1 at its ends.
  const double eased = share * share * (3.0 - 2.0 * share);
  return m_stage == ZoomStage::Entering ? eased : 1.0 - eased;
}

double SystemZoom::Progress(std::int64_t _milliseconds) const noexcept
{
  switch (m_stage)
  {
  case ZoomStage::Map:
    return 0.0;
  case ZoomStage::Outpost:
    return 1.0;
  case ZoomStage::Entering:
  case ZoomStage::Leaving:
    break;
  }
  const double share = Share(_milliseconds);
  return m_stage == ZoomStage::Entering ? share : 1.0 - share;
}

namespace
{

/// The map's leg, 0 to 1 over its time _share, leaving the map's pose from rest (_startSlope 0) or a station at
/// _startSlope, and coming to the body's disc at _endSlope, both in its own units: a cubic where it is monotone, and
/// otherwise a power that starts from rest.
[[nodiscard]] double MapLeg(double _share, double _startSlope, double _endSlope) noexcept
{
  const double t = std::clamp(_share, 0.0, 1.0);
  double a = std::max(0.0, _startSlope);
  double b = std::max(0.0, _endSlope);
  if (a == 0.0 && b > 2.0)
  {
    return std::pow(t, std::min(b, 12.0));
  }
  // A cubic Hermite from 0 to 1 is monotone while a^2 + b^2 <= 9 (Fritsch and Carlson).
  const double reach = std::hypot(a, b);
  if (reach > 3.0)
  {
    a *= 3.0 / reach;
    b *= 3.0 / reach;
  }
  return (a + b - 2.0) * t * t * t + (3.0 - 2.0 * a - b) * t * t + a * t;
}

} // namespace

HandoffLegs HandoffLegsAt(double _progress, bool _bodyToBody, double _mapLogSpan, double _leaveSpeed, double _arriveSpeed) noexcept
{
  const double progress = std::clamp(_progress, 0.0, 1.0);
  const auto total = static_cast<double>(HANDOFF_MILLISECONDS);
  const double mapTime = _bodyToBody ? total / 3.0 : static_cast<double>(HANDOFF_MAP_MILLISECONDS);
  const double stationTime = _bodyToBody ? total / 3.0 : total - mapTime;
  const double mapStart = _bodyToBody ? 1.0 / 3.0 : 0.0;
  const double mapEnd = mapStart + mapTime / total;
  // A station's log-distance speed, per its leg's time, as the map's scale's per the map's: in the map leg's own units.
  const double toMap = mapTime / stationTime / std::max(_mapLogSpan, 1e-3);
  HandoffLegs legs;
  if (_bodyToBody && progress < mapStart)
  {
    legs.leaving = 1.0 - progress / mapStart;
  }
  else if (progress <= mapEnd)
  {
    legs.map = MapLeg((progress - mapStart) / (mapEnd - mapStart), _bodyToBody ? _leaveSpeed * toMap : 0.0, _arriveSpeed * toMap);
  }
  else
  {
    legs.map = 1.0;
    legs.arriving = (progress - mapEnd) / (1.0 - mapEnd);
  }
  return legs;
}

std::optional<std::int64_t> SystemZoom::RemainingMilliseconds(std::int64_t _milliseconds) const noexcept
{
  if (!Gliding())
  {
    return std::nullopt;
  }
  return std::max<std::int64_t>(0, m_startedMilliseconds + HANDOFF_MILLISECONDS - _milliseconds);
}

} // namespace GameApp
