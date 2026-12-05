#include "pch.h"

#include "MapCamera.h"

#include "Tuning.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <numbers>
#include <optional>

namespace GameApp
{

namespace
{

constexpr double PERCENT = 100.0;

/// What a pixel of a map _viewport wide is in metres, at _widthMeters across.
[[nodiscard]] double MetersPerPixel(double _widthMeters, NeuronClient::Size _viewport) noexcept
{
  return _widthMeters / std::max(1.0, static_cast<double>(_viewport.width));
}

/// The offset in the plane, in metres, of the point drawn at _pixel from the point drawn at the middle
/// of _viewport, looking from _sinElevation: a pixel up the screen is further across the plane the
/// lower the view.
[[nodiscard]] CommonLogic::Vec2 FromMiddle(NeuronClient::Point _pixel, NeuronClient::Size _viewport, double _metersPerPixel,
                                           double _sinElevation) noexcept
{
  return {(static_cast<double>(_pixel.x) - static_cast<double>(_viewport.width) * 0.5) * _metersPerPixel,
          (static_cast<double>(_viewport.height) * 0.5 - static_cast<double>(_pixel.y)) * _metersPerPixel / _sinElevation};
}

} // namespace

double MapCamera::ElevationRadians() const noexcept
{
  return m_flat ? std::numbers::pi / 2.0 : CommonLogic::MAP_TILT_ELEVATION_DEGREES * std::numbers::pi / 180.0;
}

double ClampViewWidth(double _widthMeters) noexcept
{
  if (!(_widthMeters > 0.0))
  {
    return CommonLogic::MAP_NARROWEST_VIEW_METERS;
  }
  return std::clamp(_widthMeters, CommonLogic::MAP_NARROWEST_VIEW_METERS, CommonLogic::MAP_WIDEST_VIEW_METERS);
}

CommonLogic::Vec2 MapCamera::AnchorAt(const CommonLogic::StarSystem& _system, double _timeSeconds) const
{
  return m_followed.has_value() ? _system.GroupCenterAt(*m_followed, _timeSeconds) : CommonLogic::Vec2{};
}

CommonLogic::Vec2 MapCamera::CenterAt(const CommonLogic::StarSystem& _system, double _timeSeconds) const
{
  return AnchorAt(_system, _timeSeconds) + m_offsetMeters;
}

void MapCamera::MoveCenter(CommonLogic::Vec2 _center, const CommonLogic::StarSystem& _system, double _timeSeconds)
{
  m_offsetMeters = _center - AnchorAt(_system, _timeSeconds);
  Settle(_system, _timeSeconds);
}

void MapCamera::Settle(const CommonLogic::StarSystem& _system, double _timeSeconds)
{
  const CommonLogic::Vec2 center = CenterAt(_system, _timeSeconds);
  std::optional<CommonLogic::GroupId> follow;
  if (m_widthMeters < CommonLogic::MAP_FOLLOW_GROUP_BELOW_VIEW_METERS)
  {
    double nearest = std::numeric_limits<double>::max();
    for (std::size_t index = 0; index < _system.GroupCount(); ++index)
    {
      const CommonLogic::GroupId group{static_cast<std::uint16_t>(index)};
      const double apart = CommonLogic::Distance(center, _system.GroupCenterAt(group, _timeSeconds));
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
    m_offsetMeters = center - AnchorAt(_system, _timeSeconds);
  }
}

void MapCamera::Frame(const Framing& _framing, const CommonLogic::StarSystem& _system, double _timeSeconds)
{
  m_widthMeters = ClampViewWidth(_framing.widthMeters);
  MoveCenter({_framing.center.x, _framing.center.y}, _system, _timeSeconds);
}

void MapCamera::Zoom(double _factor, NeuronClient::Point _pivot, NeuronClient::Size _viewport, const CommonLogic::StarSystem& _system,
                     double _timeSeconds)
{
  if (!(_factor > 0.0) || !std::isfinite(_factor))
  {
    return;
  }
  const double before = m_widthMeters;
  const double after = ClampViewWidth(before / _factor);
  // The pivot's world position, then the centre the same share of the new width from it.
  const CommonLogic::Vec2 center = CenterAt(_system, _timeSeconds);
  const double sinElevation = std::sin(ElevationRadians());
  const CommonLogic::Vec2 pivot = center + FromMiddle(_pivot, _viewport, MetersPerPixel(before, _viewport), sinElevation);
  m_widthMeters = after;
  MoveCenter(pivot - FromMiddle(_pivot, _viewport, MetersPerPixel(after, _viewport), sinElevation), _system, _timeSeconds);
}

void MapCamera::Wheel(float _notches, NeuronClient::Point _pivot, NeuronClient::Size _viewport, const CommonLogic::StarSystem& _system,
                      double _timeSeconds)
{
  const double perNotch = static_cast<double>(CommonLogic::MAP_WHEEL_NOTCH_ZOOM_PERCENT) / PERCENT;
  Zoom(std::pow(perNotch, static_cast<double>(_notches)), _pivot, _viewport, _system, _timeSeconds);
}

void MapCamera::Pan(NeuronClient::Point _deltaPixels, NeuronClient::Size _viewport, const CommonLogic::StarSystem& _system,
                    double _timeSeconds)
{
  const double metersPerPixel = MetersPerPixel(m_widthMeters, _viewport);
  // The map follows the finger, so the view moves the other way; screen y points down.
  const double sinElevation = std::sin(ElevationRadians());
  const CommonLogic::Vec2 move = {-static_cast<double>(_deltaPixels.x) * metersPerPixel,
                                  static_cast<double>(_deltaPixels.y) * metersPerPixel / sinElevation};
  MoveCenter(CenterAt(_system, _timeSeconds) + move, _system, _timeSeconds);
}

NeuronClient::Camera MapCamera::CameraAt(const CommonLogic::StarSystem& _system, double _timeSeconds, NeuronClient::Size _viewport) const
{
  const CommonLogic::Vec2 center = CenterAt(_system, _timeSeconds);
  NeuronClient::Camera camera;
  camera.Frame({center.x, center.y}, m_widthMeters, _viewport);
  camera.SetElevation(ElevationRadians());
  return camera;
}

} // namespace GameApp
