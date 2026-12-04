#include "pch.h"

#include "Framing.h"

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <optional>
#include <string_view>

namespace GameApp
{

namespace
{

/// A view never narrower than this, so that a framing of one point still has a size.
constexpr double SMALLEST_WIDTH_METERS = 1'000.0;

struct Box
{
  double left = std::numeric_limits<double>::max();
  double bottom = std::numeric_limits<double>::max();
  double right = std::numeric_limits<double>::lowest();
  double top = std::numeric_limits<double>::lowest();

  void Add(CommonLogic::Vec2 _point) noexcept
  {
    left = std::min(left, _point.x);
    right = std::max(right, _point.x);
    bottom = std::min(bottom, _point.y);
    top = std::max(top, _point.y);
  }
};

void AddGroupBodies(Box& _box, const CommonLogic::StarSystem& _system, std::string_view _group, double _timeSeconds)
{
  const std::optional<CommonLogic::GroupId> group = _system.FindGroup(_group);
  if (!group.has_value())
  {
    return;
  }
  for (std::size_t index = 0; index < _system.BodyCount(); ++index)
  {
    const CommonLogic::BodyId body{static_cast<std::uint16_t>(index)};
    if (_system.BodyAt(body).group == *group)
    {
      _box.Add(_system.BodyPositionAt(body, _timeSeconds));
    }
  }
}

} // namespace

Framing FrameFor(FramingKind _kind, const CommonLogic::StarSystem& _system, double _timeSeconds, double _aspect)
{
  Box box;
  switch (_kind)
  {
  case FramingKind::Neighborhood:
    AddGroupBodies(box, _system, "Home", _timeSeconds);
    break;
  case FramingKind::TwoRegions:
    AddGroupBodies(box, _system, "Home", _timeSeconds);
    AddGroupBodies(box, _system, "Vesper", _timeSeconds);
    break;
  case FramingKind::WholeSystem:
  {
    double radius = 0.0;
    for (std::size_t index = 0; index < _system.GroupCount(); ++index)
    {
      radius = std::max(radius, _system.GroupAt(CommonLogic::GroupId{static_cast<std::uint16_t>(index)}).orbit.radiusMeters);
    }
    box.Add({-radius, -radius});
    box.Add({radius, radius});
    break;
  }
  }

  if (box.right < box.left)
  {
    return {{0.0, 0.0}, SMALLEST_WIDTH_METERS};
  }
  const double aspect = _aspect > 0.0 ? _aspect : 1.0;
  const double width = std::max({box.right - box.left, (box.top - box.bottom) * aspect, SMALLEST_WIDTH_METERS}) * FRAMING_MARGIN;
  return {{(box.left + box.right) * 0.5, (box.bottom + box.top) * 0.5}, width};
}

double RedrawIntervalSeconds(const CommonLogic::StarSystem& _system, double _pixelsPerMeter)
{
  double fastest = 0.0;
  for (std::size_t index = 0; index < _system.GroupCount(); ++index)
  {
    fastest = std::max(fastest, _system.GroupAt(CommonLogic::GroupId{static_cast<std::uint16_t>(index)}).orbit.SpeedMetersPerSecond());
  }
  const double pixelsPerSecond = fastest * _pixelsPerMeter;
  if (pixelsPerSecond <= 0.0)
  {
    return LONGEST_REDRAW_SECONDS;
  }
  return std::clamp(REDRAW_STEP_PIXELS / pixelsPerSecond, SHORTEST_REDRAW_SECONDS, LONGEST_REDRAW_SECONDS);
}

} // namespace GameApp
