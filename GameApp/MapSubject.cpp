#include "pch.h"

#include "MapSubject.h"

#include <algorithm>
#include <cmath>
#include <span>

namespace GameApp
{

bool FramingHolds(const Framing& _framing, std::span<const CommonLogic::Vec2> _points, double _aspect) noexcept
{
  const double halfWidth = _framing.widthMeters * 0.5;
  const double halfHeight = halfWidth / (_aspect > 0.0 ? _aspect : 1.0);
  return std::ranges::all_of(
    _points, [&](const CommonLogic::Vec2& _point)
    { return std::abs(_point.x - _framing.center.x) <= halfWidth && std::abs(_point.y - _framing.center.y) <= halfHeight; });
}

FramingKind NarrowestFramingHolding(std::span<const CommonLogic::Vec2> _points, const CommonLogic::StarSystem& _system, double _timeSeconds,
                                    double _aspect)
{
  for (const FramingKind kind : FRAMINGS_NARROWEST_FIRST)
  {
    if (FramingHolds(FrameFor(kind, _system, _timeSeconds, _aspect), _points, _aspect))
    {
      return kind;
    }
  }
  return FramingKind::WholeSystem;
}

} // namespace GameApp
