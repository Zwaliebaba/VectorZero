#include "pch.h"

#include "SystemCamera.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <numbers>

namespace GameApp
{

double ClampSystemScale(double _metersPerMillimeter, double _widest) noexcept
{
  const double widest = std::max(_widest, SYSTEM_VIEW_CLOSEST_METERS_PER_MILLIMETER);
  if (!(_metersPerMillimeter > 0.0) || !std::isfinite(_metersPerMillimeter))
  {
    return widest;
  }
  return std::clamp(_metersPerMillimeter, SYSTEM_VIEW_CLOSEST_METERS_PER_MILLIMETER, widest);
}

void SystemCamera::FitWidest(double _millimeters) noexcept
{
  m_widestMetersPerMillimeter = _millimeters > 0.0
                                  ? std::max(SYSTEM_VIEW_WIDEST_METERS_PER_MILLIMETER, SYSTEM_VIEW_WIDEST_ACROSS_METERS / _millimeters)
                                  : SYSTEM_VIEW_WIDEST_METERS_PER_MILLIMETER;
  m_metersPerMillimeter = ClampSystemScale(m_metersPerMillimeter, m_widestMetersPerMillimeter);
}

CommonLogic::Vec2 SystemCamera::AnchorAt(const CommonLogic::StarSystem& _system, double _timeSeconds) const
{
  return m_followed.has_value() ? _system.GroupCenterAt(*m_followed, _timeSeconds) : CommonLogic::Vec2{};
}

CommonLogic::Vec2 SystemCamera::FocusAt(const CommonLogic::StarSystem& _system, double _timeSeconds) const
{
  return AnchorAt(_system, _timeSeconds) + m_offsetMeters;
}

void SystemCamera::MoveFocus(CommonLogic::Vec2 _focus, const CommonLogic::StarSystem& _system, double _timeSeconds)
{
  m_offsetMeters = _focus - AnchorAt(_system, _timeSeconds);
  Settle(_system, _timeSeconds);
}

void SystemCamera::Settle(const CommonLogic::StarSystem& _system, double _timeSeconds)
{
  const CommonLogic::Vec2 focus = FocusAt(_system, _timeSeconds);
  std::optional<CommonLogic::GroupId> follow;
  if (m_metersPerMillimeter < SYSTEM_VIEW_FOLLOW_BELOW_METERS_PER_MILLIMETER)
  {
    double nearest = std::numeric_limits<double>::max();
    for (std::size_t index = 0; index < _system.GroupCount(); ++index)
    {
      const CommonLogic::GroupId group{static_cast<std::uint16_t>(index)};
      const double apart = CommonLogic::Distance(focus, _system.GroupCenterAt(group, _timeSeconds));
      if (apart < nearest)
      {
        nearest = apart;
        follow = group;
      }
    }
  }
  if (follow != m_followed)
  {
    m_followed = follow;
    m_offsetMeters = focus - AnchorAt(_system, _timeSeconds);
  }
}

void SystemCamera::Frame(CommonLogic::Vec2 _focus, double _metersPerMillimeter, const CommonLogic::StarSystem& _system, double _timeSeconds)
{
  m_metersPerMillimeter = ClampSystemScale(_metersPerMillimeter, m_widestMetersPerMillimeter);
  MoveFocus(_focus, _system, _timeSeconds);
}

NeuronClient::PerspectiveCamera SystemCamera::CameraAt(const CommonLogic::StarSystem& _system, double _timeSeconds,
                                                       NeuronClient::Size _viewport, double _pixelsPerMillimeter) const
{
  NeuronClient::PerspectiveCamera camera = m_camera;
  const CommonLogic::Vec2 focus = FocusAt(_system, _timeSeconds);
  camera.Frame({focus.x, focus.y, 0.0}, m_metersPerMillimeter / std::max(_pixelsPerMillimeter, 1e-6), _viewport);
  return camera;
}

void SystemCamera::Zoom(double _factor, NeuronClient::Point _pivot, NeuronClient::Size _viewport, double _pixelsPerMillimeter,
                        const CommonLogic::StarSystem& _system, double _timeSeconds)
{
  if (!(_factor > 0.0) || !std::isfinite(_factor))
  {
    return;
  }
  const NeuronClient::PerspectiveCamera before = CameraAt(_system, _timeSeconds, _viewport, _pixelsPerMillimeter);
  const std::optional<NeuronClient::WorldPoint> under = before.ToPlane(_pivot);
  m_metersPerMillimeter = ClampSystemScale(m_metersPerMillimeter / _factor, m_widestMetersPerMillimeter);
  if (!under.has_value())
  {
    return;
  }
  // The point under the pivot, then the focus moved by as much as the pivot's point drifted.
  const NeuronClient::PerspectiveCamera after = CameraAt(_system, _timeSeconds, _viewport, _pixelsPerMillimeter);
  const std::optional<NeuronClient::WorldPoint> drifted = after.ToPlane(_pivot);
  if (drifted.has_value())
  {
    const CommonLogic::Vec2 focus = FocusAt(_system, _timeSeconds);
    MoveFocus(focus + CommonLogic::Vec2{under->x - drifted->x, under->y - drifted->y}, _system, _timeSeconds);
  }
}

void SystemCamera::Wheel(float _notches, NeuronClient::Point _pivot, NeuronClient::Size _viewport, double _pixelsPerMillimeter,
                         const CommonLogic::StarSystem& _system, double _timeSeconds)
{
  Zoom(std::pow(SYSTEM_VIEW_WHEEL_NOTCH_FACTOR, static_cast<double>(_notches)), _pivot, _viewport, _pixelsPerMillimeter, _system,
       _timeSeconds);
}

void SystemCamera::Pan(NeuronClient::Point _from, NeuronClient::Point _deltaPixels, NeuronClient::Size _viewport,
                       double _pixelsPerMillimeter, const CommonLogic::StarSystem& _system, double _timeSeconds)
{
  const NeuronClient::PerspectiveCamera camera = CameraAt(_system, _timeSeconds, _viewport, _pixelsPerMillimeter);
  const std::optional<NeuronClient::WorldPoint> was = camera.ToPlane(_from);
  const std::optional<NeuronClient::WorldPoint> now = camera.ToPlane({_from.x + _deltaPixels.x, _from.y + _deltaPixels.y});
  if (!was.has_value() || !now.has_value())
  {
    return;
  }
  // The plane follows the finger, so the focus moves the other way.
  const CommonLogic::Vec2 focus = FocusAt(_system, _timeSeconds);
  MoveFocus(focus + CommonLogic::Vec2{was->x - now->x, was->y - now->y}, _system, _timeSeconds);
}

void SystemCamera::Turn(double _radians) noexcept
{
  m_camera.SetTurn(m_camera.TurnRadians() + _radians);
}

void SystemCamera::Tilt(double _radians) noexcept
{
  m_camera.SetTilt(m_camera.TiltRadians() + _radians);
}

void SystemCamera::Level() noexcept
{
  m_camera.SetTilt(NeuronClient::PerspectiveCamera::TILT_DEFAULT_DEGREES * std::numbers::pi / 180.0);
  m_camera.SetTurn(0.0);
}

} // namespace GameApp
