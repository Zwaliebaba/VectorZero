#include "pch.h"

#include "PerspectiveCamera.h"

#include <algorithm>
#include <cmath>
#include <numbers>

namespace NeuronClient
{

namespace
{

constexpr double RADIANS_PER_DEGREE = std::numbers::pi / 180.0;

[[nodiscard]] double Dot(const WorldVector& _a, double _x, double _y, double _z) noexcept
{
  return _a.x * _x + _a.y * _y + _a.z * _z;
}

} // namespace

void PerspectiveCamera::Frame(WorldPoint _focus, double _unitsPerPixel, Size _viewportPixels) noexcept
{
  m_focus = _focus;
  m_unitsPerPixel = _unitsPerPixel > 0.0 && std::isfinite(_unitsPerPixel) ? _unitsPerPixel : 1.0;
  m_viewport = {std::max(_viewportPixels.width, 1.0f), std::max(_viewportPixels.height, 1.0f)};
  Update();
}

void PerspectiveCamera::SetTilt(double _radians) noexcept
{
  const double least = TILT_LEAST_DEGREES * RADIANS_PER_DEGREE;
  const double most = TILT_MOST_DEGREES * RADIANS_PER_DEGREE;
  m_tiltRadians = std::isfinite(_radians) ? std::clamp(_radians, least, most) : TILT_DEFAULT_DEGREES * RADIANS_PER_DEGREE;
  Update();
}

void PerspectiveCamera::SetTurn(double _radians) noexcept
{
  const double turn = 2.0 * std::numbers::pi;
  const double wrapped = std::isfinite(_radians) ? std::fmod(_radians, turn) : 0.0;
  m_turnRadians = wrapped < 0.0 ? wrapped + turn : wrapped;
  Update();
}

void PerspectiveCamera::Update() noexcept
{
  m_focalPixels = static_cast<double>(m_viewport.height) * 0.5 / std::tan(FIELD_OF_VIEW_DEGREES * RADIANS_PER_DEGREE * 0.5);
  m_distance = m_focalPixels * m_unitsPerPixel;
  const double sinTilt = std::sin(m_tiltRadians);
  const double cosTilt = std::cos(m_tiltRadians);
  const double sinTurn = std::sin(m_turnRadians);
  const double cosTurn = std::cos(m_turnRadians);
  // From the focus to the camera: back from the turn's direction, and up by the tilt.
  m_toward = {-sinTilt * sinTurn, -sinTilt * cosTurn, cosTilt};
  // Right is level, across the turn's direction; up is the rest of the screen's frame.
  m_right = {cosTurn, -sinTurn, 0.0};
  m_up = {cosTilt * sinTurn, cosTilt * cosTurn, sinTilt};
}

Projected PerspectiveCamera::Project(WorldPoint _world) const noexcept
{
  // Relative to the camera, in double: the focus first, then the camera's offset from it.
  const double x = _world.x - m_focus.x - m_toward.x * m_distance;
  const double y = _world.y - m_focus.y - m_toward.y * m_distance;
  const double z = _world.z - m_focus.z - m_toward.z * m_distance;
  const double across = Dot(m_right, x, y, z);
  const double upward = Dot(m_up, x, y, z);
  const double depth = -Dot(m_toward, x, y, z);
  if (!(depth > 0.0))
  {
    return {{0.0f, 0.0f}, depth};
  }
  const double scale = m_focalPixels / depth;
  return {{static_cast<float>(static_cast<double>(m_viewport.width) * 0.5 + across * scale),
           static_cast<float>(static_cast<double>(m_viewport.height) * 0.5 - upward * scale)},
          depth};
}

std::optional<WorldPoint> PerspectiveCamera::ToPlane(Point _pixel) const noexcept
{
  const double across = (static_cast<double>(_pixel.x) - static_cast<double>(m_viewport.width) * 0.5) / m_focalPixels;
  const double upward = (static_cast<double>(m_viewport.height) * 0.5 - static_cast<double>(_pixel.y)) / m_focalPixels;
  // The ray's direction: forward, which is away from the toward vector, and across and up by the pixel.
  const double dx = -m_toward.x + m_right.x * across + m_up.x * upward;
  const double dy = -m_toward.y + m_right.y * across + m_up.y * upward;
  const double dz = -m_toward.z + m_right.z * across + m_up.z * upward;
  const double height = m_focus.z + m_toward.z * m_distance;
  if (!(dz < 0.0))
  {
    return std::nullopt;
  }
  const double along = -height / dz;
  return WorldPoint{m_focus.x + m_toward.x * m_distance + dx * along, m_focus.y + m_toward.y * m_distance + dy * along, 0.0};
}

double PerspectiveCamera::PixelsPerUnitAt(double _depth) const noexcept
{
  return _depth > 0.0 ? m_focalPixels / _depth : 0.0;
}

ViewVector PerspectiveCamera::ToView(double _dx, double _dy, double _dz) const noexcept
{
  return {Dot(m_right, _dx, _dy, _dz), Dot(m_up, _dx, _dy, _dz), Dot(m_toward, _dx, _dy, _dz)};
}

} // namespace NeuronClient
