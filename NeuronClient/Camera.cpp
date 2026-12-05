#include "pch.h"

#include "Camera.h"

#include <algorithm>
#include <array>
#include <cstddef>
#include <cmath>
#include <numbers>
#include <optional>
#include <utility>
#include <vector>

namespace NeuronClient
{

void Camera::Frame(WorldPoint _center, double _widthUnits, Size _viewportPixels) noexcept
{
  m_center = _center;
  m_viewport = _viewportPixels;
  m_pixelsPerUnit = _widthUnits > 0.0 ? static_cast<double>(_viewportPixels.width) / _widthUnits : 1.0;
}

Camera::PixelPoint Camera::ToPixelPoint(WorldPoint _world) const noexcept
{
  return {(_world.x - m_center.x) * m_pixelsPerUnit + static_cast<double>(m_viewport.width) * 0.5,
          (m_center.y - _world.y) * m_pixelsPerUnit + static_cast<double>(m_viewport.height) * 0.5};
}

Point Camera::ToScreen(WorldPoint _world) const noexcept
{
  const PixelPoint pixel = ToPixelPoint(_world);
  return {static_cast<float>(pixel.x), static_cast<float>(pixel.y)};
}

WorldPoint Camera::ToWorld(Point _screen) const noexcept
{
  return {m_center.x + (static_cast<double>(_screen.x) - static_cast<double>(m_viewport.width) * 0.5) / m_pixelsPerUnit,
          m_center.y - (static_cast<double>(_screen.y) - static_cast<double>(m_viewport.height) * 0.5) / m_pixelsPerUnit};
}

namespace
{

/// Liang and Barsky's clip of the line from (_fromX, _fromY) to (_toX, _toY) against the rectangle
/// from (_left, _top) to (_right, _bottom), in double.
[[nodiscard]] std::optional<std::pair<Point, Point>> Clip(double _fromX, double _fromY, double _toX, double _toY, double _left, double _top,
                                                          double _right, double _bottom) noexcept
{
  const double dx = _toX - _fromX;
  const double dy = _toY - _fromY;
  const std::array<double, 4> along = {-dx, dx, -dy, dy};
  const std::array<double, 4> room = {_fromX - _left, _right - _fromX, _fromY - _top, _bottom - _fromY};
  double enter = 0.0;
  double leave = 1.0;
  for (std::size_t edge = 0; edge < along.size(); ++edge)
  {
    if (along[edge] == 0.0)
    {
      if (room[edge] < 0.0)
      {
        return std::nullopt; // parallel to this edge, and beyond it
      }
      continue;
    }
    const double t = room[edge] / along[edge];
    if (along[edge] < 0.0)
    {
      enter = std::max(enter, t);
    }
    else
    {
      leave = std::min(leave, t);
    }
  }
  if (enter > leave)
  {
    return std::nullopt;
  }
  const Point a = {static_cast<float>(_fromX + dx * enter), static_cast<float>(_fromY + dy * enter)};
  const Point b = {static_cast<float>(_fromX + dx * leave), static_cast<float>(_fromY + dy * leave)};
  return std::pair{a, b};
}

} // namespace

std::optional<std::pair<Point, Point>> Camera::ClipSegment(WorldPoint _from, WorldPoint _to, float _marginPixels) const noexcept
{
  const PixelPoint from = ToPixelPoint(_from);
  const PixelPoint to = ToPixelPoint(_to);
  const double margin = static_cast<double>(_marginPixels);
  return Clip(from.x, from.y, to.x, to.y, -margin, -margin, static_cast<double>(m_viewport.width) + margin,
              static_cast<double>(m_viewport.height) + margin);
}

std::optional<std::pair<Point, Point>> ClipToRect(Point _from, Point _to, const Rect& _rect) noexcept
{
  return Clip(_from.x, _from.y, _to.x, _to.y, _rect.left, _rect.top, _rect.right, _rect.bottom);
}

std::vector<Point> Camera::CirclePolyline(WorldPoint _center, double _radiusUnits, float _marginPixels, float _tolerancePixels) const
{
  std::vector<Point> points;
  const double radius = _radiusUnits * m_pixelsPerUnit;
  if (!(radius > 0.0))
  {
    return points;
  }
  const PixelPoint center = ToPixelPoint(_center);
  const double middleX = static_cast<double>(m_viewport.width) * 0.5;
  const double middleY = static_cast<double>(m_viewport.height) * 0.5;
  const double reach = std::hypot(middleX, middleY) + static_cast<double>(_marginPixels);
  const double toMiddleX = middleX - center.x;
  const double toMiddleY = middleY - center.y;
  const double apart = std::hypot(toMiddleX, toMiddleY);

  // Seen only if the circle passes within reach of the middle of the view.
  if (std::abs(apart - radius) > reach)
  {
    return points;
  }

  // Every point that can be seen lies within twice the reach of the point of the circle nearest the
  // middle of the view, and so within this angle of it either way.
  const double nearest = apart > 0.0 ? std::atan2(toMiddleY, toMiddleX) : 0.0;
  const double halfSpan = reach >= radius ? std::numbers::pi : 2.0 * std::asin(reach / radius);
  // A chord over this angle strays from the arc by the tolerance at its middle.
  const double tolerance = std::max(static_cast<double>(_tolerancePixels), 1e-3);
  const double step = tolerance >= radius ? std::numbers::pi / 2.0 : 2.0 * std::acos(1.0 - tolerance / radius);
  const int segments = std::clamp(static_cast<int>(std::ceil(2.0 * halfSpan / step)), 2, MOST_CIRCLE_POINTS - 1);

  points.reserve(static_cast<std::size_t>(segments) + 1);
  for (int index = 0; index <= segments; ++index)
  {
    const double angle = nearest - halfSpan + 2.0 * halfSpan * static_cast<double>(index) / static_cast<double>(segments);
    points.push_back({static_cast<float>(center.x + radius * std::cos(angle)), static_cast<float>(center.y + radius * std::sin(angle))});
  }
  return points;
}

} // namespace NeuronClient
