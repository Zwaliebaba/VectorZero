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

namespace
{

constexpr double RADIANS_PER_DEGREE = std::numbers::pi / 180.0;
constexpr double FULL_TURN_RADIANS = 2.0 * std::numbers::pi;

/// _radians in [0, two pi), as the engine's camera keeps a turn.
[[nodiscard]] double WrapTurn(double _radians) noexcept
{
  if (!std::isfinite(_radians))
  {
    return 0.0;
  }
  const double wrapped = std::fmod(_radians, FULL_TURN_RADIANS);
  return wrapped < 0.0 ? wrapped + FULL_TURN_RADIANS : wrapped;
}

/// _radians in (−pi, pi]: the shorter way round.
[[nodiscard]] double ShorterWay(double _radians) noexcept
{
  double wrapped = WrapTurn(_radians);
  if (wrapped > std::numbers::pi)
  {
    wrapped -= FULL_TURN_RADIANS;
  }
  return wrapped;
}

[[nodiscard]] double ClampTilt(double _radians) noexcept
{
  const double least = NeuronClient::PerspectiveCamera::TILT_LEAST_DEGREES * RADIANS_PER_DEGREE;
  const double most = NeuronClient::PerspectiveCamera::TILT_MOST_DEGREES * RADIANS_PER_DEGREE;
  return std::isfinite(_radians) ? std::clamp(_radians, least, most)
                                 : NeuronClient::PerspectiveCamera::TILT_DEFAULT_DEGREES * RADIANS_PER_DEGREE;
}

} // namespace

double ClampSystemScale(double _metersPerMillimeter, double _widest) noexcept
{
  const double widest = std::max(_widest, SYSTEM_VIEW_CLOSEST_METERS_PER_MILLIMETER);
  if (!(_metersPerMillimeter > 0.0) || !std::isfinite(_metersPerMillimeter))
  {
    return widest;
  }
  return std::clamp(_metersPerMillimeter, SYSTEM_VIEW_CLOSEST_METERS_PER_MILLIMETER, widest);
}

CommonLogic::Vec2 MapAnchorAt(MapAnchor _anchor, const CommonLogic::StarSystem& _system, double _timeSeconds)
{
  switch (_anchor.kind)
  {
  case MapAnchorKind::Group:
    if (_anchor.index < _system.GroupCount())
    {
      return _system.GroupCenterAt(CommonLogic::GroupId{_anchor.index}, _timeSeconds);
    }
    break;
  case MapAnchorKind::Body:
    if (_anchor.index < _system.BodyCount())
    {
      return _system.BodyPositionAt(CommonLogic::BodyId{_anchor.index}, _timeSeconds);
    }
    break;
  case MapAnchorKind::Star:
    break;
  }
  return {};
}

Framing FramingOf(const MapPose& _pose, double _millimetersAcross, const CommonLogic::StarSystem& _system, double _timeSeconds)
{
  const CommonLogic::Vec2 focus = MapAnchorAt(_pose.anchor, _system, _timeSeconds) + _pose.offsetMeters;
  return {{focus.x, focus.y, 0.0}, std::exp(_pose.logScale) * _millimetersAcross};
}

SystemCamera::SystemCamera() noexcept
{
  m_shown.logScale = std::log(SYSTEM_VIEW_WIDEST_METERS_PER_MILLIMETER);
  m_target = m_shown;
}

double SystemCamera::ClampLogScale(double _logScale) const noexcept
{
  const double least = std::log(SYSTEM_VIEW_CLOSEST_METERS_PER_MILLIMETER);
  const double most = std::log(std::max(m_widestMetersPerMillimeter, SYSTEM_VIEW_CLOSEST_METERS_PER_MILLIMETER));
  return std::isfinite(_logScale) ? std::clamp(_logScale, least, most) : most;
}

void SystemCamera::SetViewport(NeuronClient::Size _viewport, double _pixelsPerMillimeter) noexcept
{
  const NeuronClient::Size viewport = {std::max(_viewport.width, 1.0f), std::max(_viewport.height, 1.0f)};
  const double perMillimeter = _pixelsPerMillimeter > 0.0 && std::isfinite(_pixelsPerMillimeter) ? _pixelsPerMillimeter : 1.0;
  if (viewport == m_viewport && perMillimeter == m_pixelsPerMillimeter)
  {
    return;
  }
  // A zoom about a pixel ends where it was going: the pixel means something else in the new view (M13).
  DropPivot();
  m_viewport = viewport;
  m_pixelsPerMillimeter = perMillimeter;
  const double millimeters = static_cast<double>(viewport.width) / perMillimeter;
  m_widestMetersPerMillimeter = std::max(SYSTEM_VIEW_WIDEST_METERS_PER_MILLIMETER, SYSTEM_VIEW_WIDEST_ACROSS_METERS / millimeters);
  m_shown.logScale = ClampLogScale(m_shown.logScale);
  m_target.logScale = ClampLogScale(m_target.logScale);
}

void SystemCamera::Frame(CommonLogic::Vec2 _focus, double _metersPerMillimeter, const CommonLogic::StarSystem& _system, double _timeSeconds)
{
  m_shown.logScale = std::log(ClampSystemScale(_metersPerMillimeter, m_widestMetersPerMillimeter));
  m_shown.anchor = {};
  m_shown.offsetMeters = _focus;
  m_target = m_shown;
  m_pivot.reset();
  m_dragMillimeters = 0.0;
  Follow(_system, _timeSeconds);
}

void SystemCamera::SetAngles(double _turnRadians, double _tiltRadians) noexcept
{
  Hold();
  m_shown.turnRadians = WrapTurn(_turnRadians);
  m_shown.tiltRadians = ClampTilt(_tiltRadians);
  m_target = m_shown;
}

void SystemCamera::Place(const MapPose& _pose) noexcept
{
  m_shown = _pose;
  m_shown.logScale = ClampLogScale(_pose.logScale);
  m_shown.turnRadians = WrapTurn(_pose.turnRadians);
  m_shown.tiltRadians = ClampTilt(_pose.tiltRadians);
  m_target = m_shown;
  m_pivot.reset();
  m_dragMillimeters = 0.0;
}

void SystemCamera::Hold() noexcept
{
  m_target = m_shown;
  m_pivot.reset();
}

CommonLogic::Vec2 SystemCamera::UnderPixel(NeuronClient::Point _pixel, const MapPose& _pose) const noexcept
{
  // ToPlane(p) − focus does not depend on the focus, and grows with the scale: work it at the
  // origin, at one metre a millimetre.
  NeuronClient::PerspectiveCamera camera;
  camera.SetTilt(_pose.tiltRadians);
  camera.SetTurn(_pose.turnRadians);
  camera.Frame({}, 1.0 / m_pixelsPerMillimeter, m_viewport);
  const double reach = SYSTEM_VIEW_PIVOT_REACH_DISTANCES * camera.Distance();
  const std::optional<NeuronClient::WorldPoint> hit = camera.ToPlane(_pixel);
  if (hit.has_value())
  {
    const double length = std::hypot(hit->x, hit->y);
    if (length <= reach)
    {
      return {hit->x, hit->y};
    }
    return {hit->x / length * reach, hit->y / length * reach};
  }
  // A ray over the horizon: the plane as far as the reach, the way the pixel is from the middle.
  const double across = static_cast<double>(_pixel.x) - static_cast<double>(m_viewport.width) * 0.5;
  const double upward = static_cast<double>(m_viewport.height) * 0.5 - static_cast<double>(_pixel.y);
  const NeuronClient::WorldVector right = camera.Right();
  const NeuronClient::WorldVector toward = camera.Toward();
  const double ahead = std::max(std::hypot(toward.x, toward.y), 1e-12);
  const double x = right.x * across - toward.x / ahead * upward;
  const double y = right.y * across - toward.y / ahead * upward;
  const double length = std::hypot(x, y);
  if (!(length > 0.0))
  {
    return {};
  }
  return {x / length * reach, y / length * reach};
}

void SystemCamera::ResolvePivot() noexcept
{
  if (m_pivot.has_value())
  {
    m_target.offsetMeters = m_pivot->pointMeters - UnderPixel(m_pivot->pixel, m_target) * std::exp(m_target.logScale);
  }
}

void SystemCamera::DropPivot() noexcept
{
  // The target's offset is already where the pivot puts it; the shown offset eases to it from here.
  m_pivot.reset();
}

void SystemCamera::ZoomBy(double _logDelta, std::optional<NeuronClient::Point> _pivot) noexcept
{
  if (!std::isfinite(_logDelta) || _logDelta == 0.0)
  {
    return;
  }
  // A step against the zoom still under way starts from where the view is (M9).
  const double pending = m_shown.logScale - m_target.logScale; // positive while zooming in
  if (pending != 0.0 && (pending > 0.0) != (_logDelta > 0.0))
  {
    Hold();
  }
  const double logScale = ClampLogScale(m_target.logScale - _logDelta);
  if (logScale == m_target.logScale)
  {
    return; // at the clamp, the overflow is discarded (M7)
  }
  if (_pivot.has_value())
  {
    m_pivot = Pivot{*_pivot, m_shown.offsetMeters + UnderPixel(*_pivot, m_shown) * std::exp(m_shown.logScale)};
    m_target.logScale = logScale;
    ResolvePivot();
  }
  else
  {
    DropPivot();
    m_target.logScale = logScale;
  }
}

void SystemCamera::TurnBy(double _radians) noexcept
{
  if (!std::isfinite(_radians))
  {
    return;
  }
  DropPivot();
  m_target.turnRadians = WrapTurn(m_target.turnRadians + _radians);
}

void SystemCamera::TiltBy(double _radians) noexcept
{
  if (!std::isfinite(_radians))
  {
    return;
  }
  DropPivot();
  m_target.tiltRadians = ClampTilt(m_target.tiltRadians + _radians);
}

void SystemCamera::PanBy(NeuronClient::Point _deltaPixels, const CommonLogic::StarSystem& _system, double _timeSeconds)
{
  DropPivot();
  const NeuronClient::Point middle = {m_viewport.width * 0.5f, m_viewport.height * 0.5f};
  const CommonLogic::Vec2 was = UnderPixel(middle, m_target);
  const CommonLogic::Vec2 now = UnderPixel({middle.x + _deltaPixels.x, middle.y + _deltaPixels.y}, m_target);
  m_target.offsetMeters = m_target.offsetMeters + (was - now) * std::exp(m_target.logScale);
  Bound(m_target, _system, _timeSeconds);
}

void SystemCamera::EaseTo(const MapPose& _pose, const CommonLogic::StarSystem& _system, double _timeSeconds)
{
  m_pivot.reset();
  Rebase(_pose.anchor, _system, _timeSeconds);
  m_target = _pose;
  m_target.logScale = ClampLogScale(_pose.logScale);
  m_target.turnRadians = WrapTurn(_pose.turnRadians);
  m_target.tiltRadians = ClampTilt(_pose.tiltRadians);
  m_dragMillimeters = 0.0;
}

void SystemCamera::Drag(NeuronClient::Point _from, NeuronClient::Point _deltaPixels, const CommonLogic::StarSystem& _system,
                        double _timeSeconds)
{
  Hold();
  const double scale = std::exp(m_shown.logScale);
  const CommonLogic::Vec2 was = UnderPixel(_from, m_shown);
  const CommonLogic::Vec2 now = UnderPixel({_from.x + _deltaPixels.x, _from.y + _deltaPixels.y}, m_shown);
  // The plane follows the finger, so the focus moves the other way, by no more than the cap (M11).
  CommonLogic::Vec2 move = (was - now) * scale;
  const double millimeters = std::hypot(static_cast<double>(_deltaPixels.x), static_cast<double>(_deltaPixels.y)) / m_pixelsPerMillimeter;
  const double most = SYSTEM_VIEW_PAN_GAIN_MOST * millimeters * scale;
  const double length = move.Length();
  if (length > most && length > 0.0)
  {
    move = move * (most / length);
  }
  m_shown.offsetMeters = m_shown.offsetMeters + move;
  Bound(m_shown, _system, _timeSeconds);
  m_target = m_shown;
  if (m_shown.anchor.kind == MapAnchorKind::Body)
  {
    m_dragMillimeters += millimeters;
    if (m_dragMillimeters >= SYSTEM_VIEW_RELEASE_BODY_MILLIMETERS)
    {
      // Dragged off the body: the view keeps where it is, and follows what is round it (M12).
      Rebase({}, _system, _timeSeconds);
      m_dragMillimeters = 0.0;
      Follow(_system, _timeSeconds);
    }
  }
}

void SystemCamera::Pinch(NeuronClient::Point _centroid, NeuronClient::Point _deltaPixels, double _pinchScale,
                         const CommonLogic::StarSystem& _system, double _timeSeconds)
{
  if (!(_pinchScale > 0.0) || !std::isfinite(_pinchScale))
  {
    return;
  }
  Hold();
  // The point under the fingers where they were, then the scale, then the offset that puts that
  // point under them where they are (M6, M10).
  const NeuronClient::Point from = {_centroid.x - _deltaPixels.x, _centroid.y - _deltaPixels.y};
  const CommonLogic::Vec2 under = m_shown.offsetMeters + UnderPixel(from, m_shown) * std::exp(m_shown.logScale);
  m_shown.logScale = ClampLogScale(m_shown.logScale - std::log(_pinchScale));
  m_shown.offsetMeters = under - UnderPixel(_centroid, m_shown) * std::exp(m_shown.logScale);
  Bound(m_shown, _system, _timeSeconds);
  m_target = m_shown;
}

void SystemCamera::Twist(double _radians) noexcept
{
  if (!std::isfinite(_radians))
  {
    return;
  }
  Hold();
  m_shown.turnRadians = WrapTurn(m_shown.turnRadians + _radians);
  m_target = m_shown;
}

void SystemCamera::TiltDrag(double _radians) noexcept
{
  if (!std::isfinite(_radians))
  {
    return;
  }
  Hold();
  m_shown.tiltRadians = ClampTilt(m_shown.tiltRadians + _radians);
  m_target = m_shown;
}

bool SystemCamera::Advance(std::int64_t _milliseconds, const CommonLogic::StarSystem& _system, double _timeSeconds)
{
  if (!m_clockMilliseconds.has_value())
  {
    m_clockMilliseconds = _milliseconds;
  }
  const std::int64_t step = _milliseconds - *m_clockMilliseconds;
  if (step > 0)
  {
    m_clockMilliseconds = _milliseconds;
    if (step > SYSTEM_VIEW_LONGEST_STEP_MILLISECONDS)
    {
      Land();
    }
    else
    {
      const double share = 1.0 - std::exp(-static_cast<double>(step) / SYSTEM_VIEW_EASE_MILLISECONDS);
      m_shown.logScale += (m_target.logScale - m_shown.logScale) * share;
      m_shown.turnRadians = WrapTurn(m_shown.turnRadians + ShorterWay(m_target.turnRadians - m_shown.turnRadians) * share);
      m_shown.tiltRadians += (m_target.tiltRadians - m_shown.tiltRadians) * share;
      if (m_pivot.has_value())
      {
        m_shown.offsetMeters = m_pivot->pointMeters - UnderPixel(m_pivot->pixel, m_shown) * std::exp(m_shown.logScale);
      }
      else
      {
        m_shown.offsetMeters = m_shown.offsetMeters + (m_target.offsetMeters - m_shown.offsetMeters) * share;
      }
      const double pixels = (m_target.offsetMeters - m_shown.offsetMeters).Length() / std::exp(m_shown.logScale) * m_pixelsPerMillimeter;
      if (std::abs(m_target.logScale - m_shown.logScale) < SYSTEM_VIEW_SNAP_LOG_SCALE && pixels < SYSTEM_VIEW_SNAP_PIXELS &&
          std::abs(ShorterWay(m_target.turnRadians - m_shown.turnRadians)) < SYSTEM_VIEW_SNAP_RADIANS &&
          std::abs(m_target.tiltRadians - m_shown.tiltRadians) < SYSTEM_VIEW_SNAP_RADIANS)
      {
        Land();
      }
    }
  }
  Follow(_system, _timeSeconds);
  return Moving();
}

void SystemCamera::Land() noexcept
{
  m_shown = m_target;
  m_pivot.reset();
}

bool SystemCamera::Moving() const noexcept
{
  return !(m_shown == m_target);
}

void SystemCamera::Rebase(MapAnchor _anchor, const CommonLogic::StarSystem& _system, double _timeSeconds)
{
  if (_anchor == m_shown.anchor && _anchor == m_target.anchor)
  {
    return;
  }
  const CommonLogic::Vec2 to = MapAnchorAt(_anchor, _system, _timeSeconds);
  const CommonLogic::Vec2 shownShift = MapAnchorAt(m_shown.anchor, _system, _timeSeconds) - to;
  const CommonLogic::Vec2 targetShift = MapAnchorAt(m_target.anchor, _system, _timeSeconds) - to;
  m_shown.offsetMeters = m_shown.offsetMeters + shownShift;
  m_shown.anchor = _anchor;
  m_target.offsetMeters = m_target.offsetMeters + targetShift;
  m_target.anchor = _anchor;
  if (m_pivot.has_value())
  {
    m_pivot->pointMeters = m_pivot->pointMeters + shownShift;
  }
}

void SystemCamera::Follow(const CommonLogic::StarSystem& _system, double _timeSeconds)
{
  if (m_shown.anchor.kind == MapAnchorKind::Body && m_shown.anchor.index < _system.BodyCount())
  {
    if (m_target.anchor != m_shown.anchor)
    {
      Rebase(m_shown.anchor, _system, _timeSeconds);
    }
    return; // a body is followed until a drag frees the view (M12)
  }
  MapAnchor follow;
  if (std::exp(m_shown.logScale) < SYSTEM_VIEW_FOLLOW_BELOW_METERS_PER_MILLIMETER)
  {
    const CommonLogic::Vec2 focus = FocusAt(_system, _timeSeconds);
    double nearest = std::numeric_limits<double>::max();
    for (std::size_t index = 0; index < _system.GroupCount(); ++index)
    {
      const CommonLogic::GroupId group{static_cast<std::uint16_t>(index)};
      const double apart = CommonLogic::Distance(focus, _system.GroupCenterAt(group, _timeSeconds));
      if (apart < nearest)
      {
        nearest = apart;
        follow = {MapAnchorKind::Group, group.index};
      }
    }
  }
  Rebase(follow, _system, _timeSeconds);
}

void SystemCamera::Bound(MapPose& _pose, const CommonLogic::StarSystem& _system, double _timeSeconds) const
{
  double farthest = 0.0;
  for (std::size_t index = 0; index < _system.GroupCount(); ++index)
  {
    farthest = std::max(farthest, _system.FarthestFromStarMeters(CommonLogic::GroupId{static_cast<std::uint16_t>(index)}));
  }
  const double bound = farthest * SYSTEM_VIEW_FOCUS_BOUND_MARGIN;
  if (!(bound > 0.0))
  {
    return;
  }
  const CommonLogic::Vec2 anchor = MapAnchorAt(_pose.anchor, _system, _timeSeconds);
  const CommonLogic::Vec2 focus = anchor + _pose.offsetMeters;
  const double length = focus.Length();
  if (length > bound)
  {
    _pose.offsetMeters = focus * (bound / length) - anchor;
  }
}

CommonLogic::Vec2 SystemCamera::FocusAt(const CommonLogic::StarSystem& _system, double _timeSeconds) const
{
  return MapAnchorAt(m_shown.anchor, _system, _timeSeconds) + m_shown.offsetMeters;
}

double SystemCamera::MetersPerMillimeter() const noexcept
{
  return std::exp(m_shown.logScale);
}

std::optional<CommonLogic::GroupId> SystemCamera::Followed() const noexcept
{
  return m_shown.anchor.kind == MapAnchorKind::Group ? std::optional<CommonLogic::GroupId>{CommonLogic::GroupId{m_shown.anchor.index}}
                                                     : std::nullopt;
}

NeuronClient::PerspectiveCamera SystemCamera::CameraAt(const CommonLogic::StarSystem& _system, double _timeSeconds,
                                                       NeuronClient::Size _viewport, double _pixelsPerMillimeter) const
{
  NeuronClient::PerspectiveCamera camera;
  camera.SetTilt(m_shown.tiltRadians);
  camera.SetTurn(m_shown.turnRadians);
  const CommonLogic::Vec2 focus = FocusAt(_system, _timeSeconds);
  camera.Frame({focus.x, focus.y, 0.0}, MetersPerMillimeter() / std::max(_pixelsPerMillimeter, 1e-6), _viewport);
  return camera;
}

} // namespace GameApp
