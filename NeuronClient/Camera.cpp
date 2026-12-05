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

void Camera::SetElevation(double _radians) noexcept
{
  constexpr double LEAST_RADIANS = std::numbers::pi / 1'800.0;
  const double radians = std::isfinite(_radians) ? std::clamp(_radians, LEAST_RADIANS, std::numbers::pi / 2.0) : std::numbers::pi / 2.0;
  m_elevationRadians = radians;
  if (radians == std::numbers::pi / 2.0)
  {
    // Exactly, so that a view straight down is today's map to the last bit.
    m_sinElevation = 1.0;
    m_cosElevation = 0.0;
    return;
  }
  m_sinElevation = std::sin(radians);
  m_cosElevation = std::cos(radians);
}

Camera::PixelPoint Camera::ToPixelPoint(WorldPoint _world) const noexcept
{
  const double right = _world.x - m_center.x;
  const double up = (_world.y - m_center.y) * m_sinElevation + (_world.z - m_center.z) * m_cosElevation;
  return {right * m_pixelsPerUnit + static_cast<double>(m_viewport.width) * 0.5,
          static_cast<double>(m_viewport.height) * 0.5 - up * m_pixelsPerUnit};
}

Point Camera::ToScreen(WorldPoint _world) const noexcept
{
  const PixelPoint pixel = ToPixelPoint(_world);
  return {static_cast<float>(pixel.x), static_cast<float>(pixel.y)};
}

WorldPoint Camera::ToPlane(Point _screen, double _z) const noexcept
{
  const double right = (static_cast<double>(_screen.x) - static_cast<double>(m_viewport.width) * 0.5) / m_pixelsPerUnit;
  const double up = (static_cast<double>(m_viewport.height) * 0.5 - static_cast<double>(_screen.y)) / m_pixelsPerUnit;
  return {m_center.x + right, m_center.y + (up - (_z - m_center.z) * m_cosElevation) / m_sinElevation, _z};
}

double Camera::Depth(WorldPoint _world) const noexcept
{
  return (_world.y - m_center.y) * m_cosElevation - (_world.z - m_center.z) * m_sinElevation;
}

ViewVector Camera::ToView(double _dx, double _dy, double _dz) const noexcept
{
  return {_dx, _dy * m_sinElevation + _dz * m_cosElevation, _dz * m_sinElevation - _dy * m_cosElevation};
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
  // The work is done in the circle's own plane, in pixels before the tilt, about the point of that
  // plane drawn at the middle of the view. There the view is a rectangle as wide as the viewport and
  // taller by the tilt, and the circle is a circle.
  const double halfWidth = static_cast<double>(m_viewport.width) * 0.5;
  const double halfHeight = static_cast<double>(m_viewport.height) * 0.5;
  const double margin = static_cast<double>(_marginPixels);
  const double reach = std::hypot(halfWidth + margin, (halfHeight + margin) / m_sinElevation);
  const double centerAcross = (_center.x - m_center.x) * m_pixelsPerUnit;
  const double centerAlong = ((_center.y - m_center.y) + (_center.z - m_center.z) * m_cosElevation / m_sinElevation) * m_pixelsPerUnit;
  const double apart = std::hypot(centerAcross, centerAlong);

  // Seen only if the circle passes within reach of the middle of the view.
  if (std::abs(apart - radius) > reach)
  {
    return points;
  }

  // Every point that can be seen lies within twice the reach of the point of the circle nearest the
  // middle of the view, and so within this angle of it either way.
  const double nearest = apart > 0.0 ? std::atan2(-centerAlong, -centerAcross) : 0.0;
  const double halfSpan = reach >= radius ? std::numbers::pi : 2.0 * std::asin(reach / radius);
  // A chord over this angle strays from the arc by the tolerance at its middle; the tilt only
  // shortens what it strays by.
  const double tolerance = std::max(static_cast<double>(_tolerancePixels), 1e-3);
  const double step = tolerance >= radius ? std::numbers::pi / 2.0 : 2.0 * std::acos(1.0 - tolerance / radius);
  const int segments = std::clamp(static_cast<int>(std::ceil(2.0 * halfSpan / step)), 2, MOST_CIRCLE_POINTS - 1);

  points.reserve(static_cast<std::size_t>(segments) + 1);
  for (int index = 0; index <= segments; ++index)
  {
    const double angle = nearest - halfSpan + 2.0 * halfSpan * static_cast<double>(index) / static_cast<double>(segments);
    const double across = centerAcross + radius * std::cos(angle);
    const double along = centerAlong + radius * std::sin(angle);
    points.push_back({static_cast<float>(halfWidth + across), static_cast<float>(halfHeight - along * m_sinElevation)});
  }
  return points;
}

} // namespace NeuronClient
