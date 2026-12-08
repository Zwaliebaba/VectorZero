#include "pch.h"

#include "Framing.h"

#include "Units.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <format>
#include <limits>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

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

/// A scale bar is at most this share of the view's width.
constexpr double SCALE_BAR_SHARE = 0.25;
constexpr double SECONDS_PER_MINUTE = 60.0;
constexpr double SECONDS_PER_HOUR = 3'600.0;
constexpr double MILLISECONDS_PER_SECOND = 1'000.0;
constexpr double MICROSECONDS_PER_SECOND = 1'000'000.0;
constexpr double SECONDS_PER_MILLISECOND = 1.0 / MILLISECONDS_PER_SECOND;

/// The largest of 1, 2 or 5 times a power of ten that is no more than _value, which is positive.
[[nodiscard]] double RoundDown(double _value) noexcept
{
  const double power = std::pow(10.0, std::floor(std::log10(_value)));
  const double leading = _value / power;
  return power * (leading >= 5.0 ? 5.0 : (leading >= 2.0 ? 2.0 : 1.0));
}

/// A whole number with its thousands set apart by a narrow no-break space: "200 000".
[[nodiscard]] std::wstring Grouped(std::int64_t _value)
{
  std::wstring digits = std::to_wstring(_value);
  for (auto at = static_cast<std::ptrdiff_t>(digits.size()) - 3; at > 0; at -= 3)
  {
    digits.insert(static_cast<std::size_t>(at), 1, L'\u202F');
  }
  return digits;
}

/// How long light takes to cross _meters, in the largest of microseconds, milliseconds, seconds,
/// minutes and hours that gives at least one, to three figures.
[[nodiscard]] std::wstring LightTime(double _meters)
{
  const double seconds = _meters / CommonLogic::SPEED_OF_LIGHT_METERS_PER_SECOND;
  double value = seconds;
  std::wstring_view unit = L"light-second";
  if (seconds < SECONDS_PER_MILLISECOND)
  {
    value = seconds * MICROSECONDS_PER_SECOND;
    unit = L"light-microsecond";
  }
  else if (seconds < 1.0)
  {
    value = seconds * MILLISECONDS_PER_SECOND;
    unit = L"light-millisecond";
  }
  else if (seconds >= SECONDS_PER_HOUR)
  {
    value = seconds / SECONDS_PER_HOUR;
    unit = L"light-hour";
  }
  else if (seconds >= SECONDS_PER_MINUTE)
  {
    value = seconds / SECONDS_PER_MINUTE;
    unit = L"light-minute";
  }
  const std::wstring number = std::format(L"{:.3g}", value);
  return std::format(L"{} {}{}", number, unit, number == L"1" ? L"" : L"s");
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
      radius = std::max(radius, _system.FarthestFromStarMeters(CommonLogic::GroupId{static_cast<std::uint16_t>(index)}));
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

Framing FramePoints(std::span<const CommonLogic::Vec2> _points, double _aspect, double _margin)
{
  if (_points.empty())
  {
    return {{}, SMALLEST_WIDTH_METERS};
  }
  Box box;
  for (const auto& point : _points)
  {
    box.Add(point);
  }
  const double width = std::max({box.right - box.left, (box.top - box.bottom) * std::max(_aspect, 0.01), SMALLEST_WIDTH_METERS});
  return {{(box.left + box.right) * 0.5, (box.bottom + box.top) * 0.5}, width * _margin};
}

Framing FrameGroupFor(CommonLogic::GroupId _group, const CommonLogic::StarSystem& _system, double _timeSeconds, double _aspect)
{
  // A group of fixed bodies is framed on them, with as much again round them. One whose bodies are
  // real moons of its parent (D195) is framed on their orbits round its centre, so that each moon is
  // seen where it is on its ring, with a quarter to spare.
  std::vector<CommonLogic::Vec2> points;
  const CommonLogic::Vec2 center = _system.GroupCenterAt(_group, _timeSeconds);
  bool orbits = false;
  for (std::size_t index = 0; index < _system.BodyCount(); ++index)
  {
    const CommonLogic::BodyId body{static_cast<std::uint16_t>(index)};
    const CommonLogic::Body& each = _system.BodyAt(body);
    if (each.group != _group)
    {
      continue;
    }
    points.push_back(_system.BodyPositionAt(body, _timeSeconds));
    if (each.orbit.has_value())
    {
      orbits = true;
      const double radius = each.orbit->radiusMeters;
      for (const CommonLogic::Vec2 edge : {CommonLogic::Vec2{radius, 0.0}, CommonLogic::Vec2{-radius, 0.0}, CommonLogic::Vec2{0.0, radius},
                                           CommonLogic::Vec2{0.0, -radius}})
      {
        points.push_back(center + edge);
      }
    }
  }
  return FramePoints(points, _aspect, orbits ? 1.25 : 2.0);
}

double RedrawIntervalSeconds(const CommonLogic::StarSystem& _system, double _pixelsPerMeter)
{
  double fastest = 0.0;
  for (std::size_t index = 0; index < _system.GroupCount(); ++index)
  {
    fastest = std::max(fastest, _system.FastestSpeedMetersPerSecond(CommonLogic::GroupId{static_cast<std::uint16_t>(index)}));
  }
  const double pixelsPerSecond = fastest * _pixelsPerMeter;
  if (pixelsPerSecond <= 0.0)
  {
    return LONGEST_REDRAW_SECONDS;
  }
  return std::clamp(REDRAW_STEP_PIXELS / pixelsPerSecond, SHORTEST_REDRAW_SECONDS, LONGEST_REDRAW_SECONDS);
}

ScaleBar ScaleBarFor(double _widthMeters)
{
  const double target = std::max(_widthMeters, SMALLEST_WIDTH_METERS) * SCALE_BAR_SHARE;
  ScaleBar bar;
  std::wstring length;
  if (target >= CommonLogic::METERS_PER_AU * 0.5)
  {
    const double au = RoundDown(target / CommonLogic::METERS_PER_AU);
    bar.meters = au * CommonLogic::METERS_PER_AU;
    length = std::format(L"{:g} AU", au);
  }
  else if (target >= CommonLogic::METERS_PER_KILOMETER)
  {
    const double kilometers = RoundDown(target / CommonLogic::METERS_PER_KILOMETER);
    bar.meters = kilometers * CommonLogic::METERS_PER_KILOMETER;
    length = Grouped(std::llround(kilometers)) + L" km";
  }
  else
  {
    bar.meters = RoundDown(target);
    length = Grouped(std::llround(bar.meters)) + L" m";
  }
  bar.label = length + L" \u00B7 " + LightTime(bar.meters);
  return bar;
}

} // namespace GameApp
