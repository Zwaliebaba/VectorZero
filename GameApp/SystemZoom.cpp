#include "pch.h"

#include "SystemZoom.h"

#include <algorithm>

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
  m_startedMilliseconds = _milliseconds - static_cast<std::int64_t>((1.0 - gone) * static_cast<double>(ZOOM_MILLISECONDS) + 0.5);
}

void SystemZoom::Tick(std::int64_t _milliseconds) noexcept
{
  if (!Gliding() || _milliseconds - m_startedMilliseconds < ZOOM_MILLISECONDS)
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
  return std::clamp(static_cast<double>(_milliseconds - m_startedMilliseconds) / static_cast<double>(ZOOM_MILLISECONDS), 0.0, 1.0);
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

std::optional<std::int64_t> SystemZoom::RemainingMilliseconds(std::int64_t _milliseconds) const noexcept
{
  if (!Gliding())
  {
    return std::nullopt;
  }
  return std::max<std::int64_t>(0, m_startedMilliseconds + ZOOM_MILLISECONDS - _milliseconds);
}

} // namespace GameApp
