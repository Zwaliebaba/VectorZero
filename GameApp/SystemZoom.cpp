#include "pch.h"

#include "SystemZoom.h"

#include <algorithm>
#include <cmath>

namespace GameApp
{

void SystemZoom::Open(CommonLogic::BodyId _body) noexcept
{
  m_stage = ZoomStage::Planet;
  m_subject = _body;
  m_hasBase = true;
}

bool SystemZoom::ZoomInto(CommonLogic::BodyId _body, bool _hasBase, std::int64_t _wallMilliseconds) noexcept
{
  if (Gliding() || (m_subject == _body && m_stage != ZoomStage::Map))
  {
    return false;
  }
  m_stage = ZoomStage::ZoomingIn;
  m_subject = _body;
  m_hasBase = _hasBase;
  m_startedWallMilliseconds = _wallMilliseconds;
  return true;
}

bool SystemZoom::ZoomOut(std::int64_t _wallMilliseconds) noexcept
{
  if (m_stage != ZoomStage::Planet && m_stage != ZoomStage::Body)
  {
    return false;
  }
  m_stage = ZoomStage::ZoomingOut;
  m_startedWallMilliseconds = _wallMilliseconds;
  return true;
}

void SystemZoom::Tick(std::int64_t _wallMilliseconds) noexcept
{
  if (!Gliding() || _wallMilliseconds - m_startedWallMilliseconds < ZOOM_MILLISECONDS)
  {
    return;
  }
  if (m_stage == ZoomStage::ZoomingIn)
  {
    m_stage = m_hasBase ? ZoomStage::Planet : ZoomStage::Body;
  }
  else
  {
    m_stage = ZoomStage::Map;
    m_subject.reset();
  }
}

double SystemZoom::Closeness(std::int64_t _wallMilliseconds) const noexcept
{
  switch (m_stage)
  {
  case ZoomStage::Map:
    return 0.0;
  case ZoomStage::Planet:
  case ZoomStage::Body:
    return 1.0;
  case ZoomStage::ZoomingIn:
  case ZoomStage::ZoomingOut:
    break;
  }
  const double share =
    std::clamp(static_cast<double>(_wallMilliseconds - m_startedWallMilliseconds) / static_cast<double>(ZOOM_MILLISECONDS), 0.0, 1.0);
  // Smoothstep: it leaves gently and arrives gently.
  const double eased = share * share * (3.0 - 2.0 * share);
  return m_stage == ZoomStage::ZoomingIn ? eased : 1.0 - eased;
}

std::optional<std::int64_t> SystemZoom::RemainingMilliseconds(std::int64_t _wallMilliseconds) const noexcept
{
  if (!Gliding())
  {
    return std::nullopt;
  }
  return std::max<std::int64_t>(0, m_startedWallMilliseconds + ZOOM_MILLISECONDS - _wallMilliseconds);
}

Framing ViewBetween(const Framing& _from, const Framing& _to, double _closeness) noexcept
{
  const double share = std::clamp(_closeness, 0.0, 1.0);
  Framing view;
  if (!(_from.widthMeters > 0.0) || !(_to.widthMeters > 0.0) || _from.widthMeters == _to.widthMeters)
  {
    view.widthMeters = _from.widthMeters + (_to.widthMeters - _from.widthMeters) * share;
    view.center = {_from.center.x + (_to.center.x - _from.center.x) * share, _from.center.y + (_to.center.y - _from.center.y) * share};
    return view;
  }
  view.widthMeters = _from.widthMeters * std::pow(_to.widthMeters / _from.widthMeters, share);
  // The centre's distance from _to shrinks with the width's distance from _to's width, so the body
  // being zoomed onto drifts to the middle as the view closes on it, and never races across a narrow
  // view at the end.
  const double away = (view.widthMeters - _to.widthMeters) / (_from.widthMeters - _to.widthMeters);
  view.center = {_to.center.x + (_from.center.x - _to.center.x) * away, _to.center.y + (_from.center.y - _to.center.y) * away};
  return view;
}

} // namespace GameApp
