#include "pch.h"

#include "SystemCamera.h"

#include "Input.h"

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

[[nodiscard]] double ShorterWay(double _radians) noexcept
{
  double wrapped = WrapTurn(_radians);
  if (wrapped > std::numbers::pi)
  {
    wrapped -= FULL_TURN_RADIANS;
  }
  return wrapped;
}

[[nodiscard]] double Smoothstep(double _share) noexcept
{
  const double share = std::clamp(_share, 0.0, 1.0);
  return share * share * (3.0 - 2.0 * share);
}

/// The most an arc whose legs climb _outLog and _inLog in _durationMilliseconds, at _sharpness,
/// changes the scale per second in its first and last SYSTEM_VIEW_ARC_GENTLE_MILLISECONDS.
[[nodiscard]] double GentlestRate(double _outLog, double _inLog, std::int64_t _durationMilliseconds, int _sharpness) noexcept
{
  const double half = static_cast<double>(_durationMilliseconds) * 0.5;
  const double gentle = std::min(static_cast<double>(SYSTEM_VIEW_ARC_GENTLE_MILLISECONDS), half);
  constexpr int SAMPLES = 60;
  double most = 0.0;
  for (int sample = 0; sample < SAMPLES; ++sample)
  {
    // A leg's rate at a time into it, by a difference over a millisecond, and the same at its end.
    const double at = gentle * static_cast<double>(sample) / SAMPLES;
    const double rise = ArcLeg((at + 1.0) / half, _sharpness) - ArcLeg(at / half, _sharpness);
    most = std::max(most, std::max(_outLog, _inLog) * rise * 1000.0);
  }
  return most;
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

double ShorterTurn(double _radians) noexcept
{
  return ShorterWay(_radians);
}

double ArcLeg(double _share, int _sharpness) noexcept
{
  return std::pow(Smoothstep(_share), static_cast<double>(std::max(_sharpness, 1)));
}

MapPose PoseBetween(const MapPose& _from, const MapPose& _to, double _closeness, const CommonLogic::StarSystem& _system,
                    double _timeSeconds)
{
  if (!(_closeness > 0.0))
  {
    return _from;
  }
  if (_closeness >= 1.0)
  {
    return _to;
  }
  MapPose pose = _to;
  pose.logScale = _from.logScale + (_to.logScale - _from.logScale) * _closeness;
  const CommonLogic::Vec2 anchor = MapAnchorAt(_to.anchor, _system, _timeSeconds);
  const CommonLogic::Vec2 from = MapAnchorAt(_from.anchor, _system, _timeSeconds) + _from.offsetMeters;
  const CommonLogic::Vec2 to = anchor + _to.offsetMeters;
  const double fromWidth = std::exp(_from.logScale);
  const double toWidth = std::exp(_to.logScale);
  // The focus's distance from _to's shrinks with the width's distance from _to's width; between two
  // views of one width it moves straight.
  const double away =
    std::abs(fromWidth - toWidth) > toWidth * 1e-12 ? (std::exp(pose.logScale) - toWidth) / (fromWidth - toWidth) : 1.0 - _closeness;
  pose.offsetMeters = to + (from - to) * away - anchor;
  pose.turnRadians = WrapTurn(_from.turnRadians + ShorterWay(_to.turnRadians - _from.turnRadians) * _closeness);
  pose.tiltRadians = _from.tiltRadians + (_to.tiltRadians - _from.tiltRadians) * _closeness;
  return pose;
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
  UpdateWidest();
}

void SystemCamera::SetReach(double _farthestMeters) noexcept
{
  const double reach = _farthestMeters > 0.0 && std::isfinite(_farthestMeters) ? _farthestMeters : 0.0;
  if (reach == m_reachMeters)
  {
    return;
  }
  m_reachMeters = reach;
  UpdateWidest();
}

void SystemCamera::UpdateWidest() noexcept
{
  const double wide = static_cast<double>(m_viewport.width) / m_pixelsPerMillimeter;
  const double deep = static_cast<double>(m_viewport.height) / m_pixelsPerMillimeter;
  if (m_reachMeters > 0.0)
  {
    // The farthest orbit × the margin across the width, and across the height as the least tilt
    // foreshortens it (M43).
    const double across = 2.0 * m_reachMeters * SYSTEM_VIEW_WIDEST_REACH_MARGIN;
    const double leastTilt = NeuronClient::PerspectiveCamera::TILT_LEAST_DEGREES * std::numbers::pi / 180.0;
    m_widestMetersPerMillimeter = std::max({across / wide, across * std::cos(leastTilt) / deep, SYSTEM_VIEW_CLOSEST_METERS_PER_MILLIMETER});
  }
  else
  {
    m_widestMetersPerMillimeter = std::max(SYSTEM_VIEW_WIDEST_METERS_PER_MILLIMETER, SYSTEM_VIEW_WIDEST_ACROSS_METERS / wide);
  }
  m_shown.logScale = ClampLogScale(m_shown.logScale);
  m_target.logScale = ClampLogScale(m_target.logScale);
}

double FarthestKnownMeters(const CommonLogic::StarSystem& _system)
{
  double farthest = 0.0;
  for (std::size_t index = 0; index < _system.GroupCount(); ++index)
  {
    farthest = std::max(farthest, _system.FarthestFromStarMeters(CommonLogic::GroupId{static_cast<std::uint16_t>(index)}));
  }
  return farthest;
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
  m_arc.reset();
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
  m_arc.reset();
  m_target = m_shown;
  m_pivot.reset();
}

void SystemCamera::StopArc() noexcept
{
  if (m_arc.has_value())
  {
    m_arc.reset();
    m_target = m_shown;
  }
}

MapPose SystemCamera::ArcPose(const Arc& _arc, std::int64_t _elapsedMilliseconds) noexcept
{
  const double duration = static_cast<double>(std::max<std::int64_t>(_arc.durationMilliseconds, 1));
  const double share = std::clamp(static_cast<double>(_elapsedMilliseconds) / duration, 0.0, 1.0);
  MapPose pose = _arc.to;
  // Out to the peak in the first half, back in over the second, the focus crossing as the width
  // grows and shrinks, so that it moves least where the view is narrowest.
  const double peakWidth = std::exp(_arc.peakLogScale);
  double across = 0.0;
  if (share < 0.5)
  {
    pose.logScale = _arc.from.logScale + (_arc.peakLogScale - _arc.from.logScale) * ArcLeg(share * 2.0, _arc.sharpness);
    const double fromWidth = std::exp(_arc.from.logScale);
    across = peakWidth - fromWidth > fromWidth * 1e-9 ? 0.5 * (std::exp(pose.logScale) - fromWidth) / (peakWidth - fromWidth)
                                                      : 0.5 * Smoothstep(share * 2.0);
  }
  else
  {
    pose.logScale = _arc.to.logScale + (_arc.peakLogScale - _arc.to.logScale) * ArcLeg((1.0 - share) * 2.0, _arc.sharpness);
    const double toWidth = std::exp(_arc.to.logScale);
    across = peakWidth - toWidth > toWidth * 1e-9 ? 1.0 - 0.5 * (std::exp(pose.logScale) - toWidth) / (peakWidth - toWidth)
                                                  : 0.5 + 0.5 * Smoothstep(share * 2.0 - 1.0);
  }
  pose.offsetMeters = _arc.from.offsetMeters + (_arc.to.offsetMeters - _arc.from.offsetMeters) * across;
  const double turning = Smoothstep(share);
  pose.turnRadians = WrapTurn(_arc.from.turnRadians + ShorterWay(_arc.to.turnRadians - _arc.from.turnRadians) * turning);
  pose.tiltRadians = _arc.from.tiltRadians + (_arc.to.tiltRadians - _arc.from.tiltRadians) * turning;
  return pose;
}

void SystemCamera::TravelTo(const MapPose& _pose, std::int64_t _milliseconds, std::int64_t _duration,
                            const CommonLogic::StarSystem& _system, double _timeSeconds)
{
  const bool retarget = Moving();
  EaseTo(_pose, _system, _timeSeconds);
  if (retarget)
  {
    return;
  }
  const double pixels = (m_target.offsetMeters - m_shown.offsetMeters).Length() / std::exp(m_shown.logScale) * m_pixelsPerMillimeter;
  if (_duration <= 0 || (pixels < SYSTEM_VIEW_SNAP_PIXELS && std::abs(m_target.logScale - m_shown.logScale) < SYSTEM_VIEW_SNAP_LOG_SCALE &&
                         std::abs(ShorterWay(m_target.turnRadians - m_shown.turnRadians)) < SYSTEM_VIEW_SNAP_RADIANS &&
                         std::abs(m_target.tiltRadians - m_shown.tiltRadians) < SYSTEM_VIEW_SNAP_RADIANS))
  {
    Land();
    return;
  }
  Arc path;
  path.from = m_shown;
  path.to = m_target;
  path.startMilliseconds = _milliseconds;
  path.durationMilliseconds = _duration;
  path.travel = true;
  m_arc = path;
}

void SystemCamera::ArcTo(const MapPose& _pose, std::int64_t _milliseconds, const CommonLogic::StarSystem& _system, double _timeSeconds)
{
  EaseTo(_pose, _system, _timeSeconds);
  // Both ends on the destination's anchor, from where the view is.
  Arc arc;
  arc.from = m_shown;
  arc.to = m_target;
  const CommonLogic::Vec2 apart = arc.to.offsetMeters - arc.from.offsetMeters;
  // Wide enough that both ends fit the view's shorter side, its depth foreshortened, with the margin.
  const double wide = static_cast<double>(m_viewport.width) / m_pixelsPerMillimeter;
  const double deep = static_cast<double>(m_viewport.height) / m_pixelsPerMillimeter * std::max(std::cos(arc.to.tiltRadians), 0.2);
  const double fits = apart.Length() * SYSTEM_VIEW_ARC_MARGIN / std::max(std::min(wide, deep), 1e-6);
  arc.peakLogScale = ClampLogScale(std::max({arc.from.logScale, arc.to.logScale, fits > 0.0 ? std::log(fits) : arc.from.logScale}));
  const double outLog = arc.peakLogScale - arc.from.logScale;
  const double inLog = arc.peakLogScale - arc.to.logScale;
  arc.durationMilliseconds = std::clamp(SYSTEM_VIEW_ARC_LEAST_MILLISECONDS +
                                          static_cast<std::int64_t>(std::lround((outLog + inLog) * SYSTEM_VIEW_ARC_MILLISECONDS_PER_LOG)),
                                        SYSTEM_VIEW_ARC_LEAST_MILLISECONDS, SYSTEM_VIEW_ARC_MOST_MILLISECONDS);
  // As gentle at each end as M23 asks: a sharper leg leaves and arrives more slowly.
  constexpr int SHARPEST = 24;
  while (arc.sharpness < SHARPEST &&
         GentlestRate(outLog, inLog, arc.durationMilliseconds, arc.sharpness) > SYSTEM_VIEW_ARC_GENTLE_LOG_PER_SECOND)
  {
    ++arc.sharpness;
  }
  arc.startMilliseconds = _milliseconds;
  m_arc = arc;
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
  StopArc();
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
  ZoomTo(logScale, _pivot);
}

void SystemCamera::ZoomTo(double _logScale, std::optional<NeuronClient::Point> _pivot) noexcept
{
  if (_pivot.has_value())
  {
    m_pivot = Pivot{*_pivot, m_shown.offsetMeters + UnderPixel(*_pivot, m_shown) * std::exp(m_shown.logScale)};
    m_target.logScale = _logScale;
    ResolvePivot();
  }
  else
  {
    DropPivot();
    m_target.logScale = _logScale;
  }
}

void SystemCamera::WheelBy(double _logDelta, std::optional<NeuronClient::Point> _pivot, const CommonLogic::StarSystem& _system,
                           double _timeSeconds)
{
  if (!std::isfinite(_logDelta) || _logDelta == 0.0)
  {
    return;
  }
  const double widest = ClampLogScale(std::numeric_limits<double>::infinity());
  if (_logDelta < 0.0 && ClampLogScale(m_target.logScale - _logDelta) == widest)
  {
    // A step out that reaches the widest lands on the full system, centred on the star (D323); at the
    // widest and centred already, it is discarded (M7).
    const MapAnchor star;
    if (m_target.logScale == widest && m_target.anchor == star && m_target.offsetMeters == CommonLogic::Vec2{})
    {
      return;
    }
    StopArc();
    DropPivot();
    m_flick.reset();
    Rebase(star, _system, _timeSeconds);
    m_target.logScale = widest;
    m_target.offsetMeters = {};
    return;
  }
  StopArc();
  // A notch against the ease under way moves its target by the notch, but never past where the view is
  // the old way (M9, D323). What the notches ask beyond that is kept while the wheel turns on, so that a
  // flick out and back lands where it started, and the view never goes on the old way.
  const bool in = _logDelta > 0.0;
  const std::int64_t now = m_clockMilliseconds.value_or(0);
  const auto ask = [&](double _asked, double _limit)
  {
    if (in ? _asked <= _limit : _asked >= _limit)
    {
      m_flick.reset();
      ZoomTo(_asked, _pivot);
      return;
    }
    m_flick = Flick{_asked, _limit, in, now};
    ZoomTo(_limit, _pivot);
  };
  const double pending = m_shown.logScale - m_target.logScale; // positive while zooming in
  if (m_flick.has_value() && m_flick->in == in && m_target.logScale == m_flick->limit &&
      now - m_flick->atMilliseconds <= NeuronClient::WHEEL_GESTURE_QUIET_MILLISECONDS)
  {
    ask(ClampLogScale(m_flick->asked - _logDelta), m_flick->limit);
  }
  else if (pending != 0.0 && (pending > 0.0) != in)
  {
    ask(ClampLogScale(m_target.logScale - _logDelta), m_shown.logScale);
  }
  else
  {
    m_flick.reset();
    ZoomBy(_logDelta, _pivot);
  }
  if (_logDelta < 0.0 && m_pivot.has_value())
  {
    // Out about the cursor, the focus is held inside the known system as a pan's is (M11). Where the
    // bound moves it, the cursor's point cannot stay put: the view eases to the bound instead.
    const CommonLogic::Vec2 solved = m_target.offsetMeters;
    Bound(m_target, _system, _timeSeconds);
    if (!(m_target.offsetMeters == solved))
    {
      DropPivot();
    }
  }
}

void SystemCamera::TurnBy(double _radians) noexcept
{
  if (!std::isfinite(_radians))
  {
    return;
  }
  StopArc();
  DropPivot();
  m_target.turnRadians = WrapTurn(m_target.turnRadians + _radians);
}

void SystemCamera::TiltBy(double _radians) noexcept
{
  if (!std::isfinite(_radians))
  {
    return;
  }
  StopArc();
  DropPivot();
  m_target.tiltRadians = ClampTilt(m_target.tiltRadians + _radians);
}

void SystemCamera::PanBy(NeuronClient::Point _deltaPixels, const CommonLogic::StarSystem& _system, double _timeSeconds)
{
  StopArc();
  DropPivot();
  if (Wide() && m_target.anchor.kind == MapAnchorKind::Group)
  {
    Rebase({}, _system, _timeSeconds); // a step of the arrows is a pan: a wide view is put on the star (D323, M12)
  }
  const NeuronClient::Point middle = {m_viewport.width * 0.5f, m_viewport.height * 0.5f};
  const CommonLogic::Vec2 was = UnderPixel(middle, m_target);
  const CommonLogic::Vec2 now = UnderPixel({middle.x + _deltaPixels.x, middle.y + _deltaPixels.y}, m_target);
  m_target.offsetMeters = m_target.offsetMeters + (was - now) * std::exp(m_target.logScale);
  Bound(m_target, _system, _timeSeconds);
}

void SystemCamera::EaseTo(const MapPose& _pose, const CommonLogic::StarSystem& _system, double _timeSeconds)
{
  StopArc();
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
  if (m_shown.anchor.kind == MapAnchorKind::Body || (m_shown.anchor.kind == MapAnchorKind::Group && Wide()))
  {
    m_dragMillimeters += millimeters;
    if (m_dragMillimeters >= SYSTEM_VIEW_RELEASE_BODY_MILLIMETERS)
    {
      // Dragged off the body, or a wide view off its group: the view keeps where it is, and follows what
      // is round it, the star when wide (M12, D323).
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
  if (m_arc.has_value())
  {
    // An arc runs on its own time and ends on its destination exactly (M23).
    if (step > 0)
    {
      m_clockMilliseconds = _milliseconds;
    }
    const std::int64_t elapsed = *m_clockMilliseconds - m_arc->startMilliseconds;
    if (elapsed >= m_arc->durationMilliseconds || step > SYSTEM_VIEW_LONGEST_STEP_MILLISECONDS)
    {
      m_shown = m_arc->to;
      m_target = m_arc->to;
      m_arc.reset();
      Follow(_system, _timeSeconds);
      return Moving();
    }
    if (m_arc->travel)
    {
      const double u = std::clamp(static_cast<double>(elapsed) / static_cast<double>(m_arc->durationMilliseconds), 0.0, 1.0);
      const double t = u * u * u * (10.0 + u * (6.0 * u - 15.0));
      const MapPose& from = m_arc->from;
      const MapPose& to = m_arc->to;
      m_shown = from;
      m_shown.offsetMeters = from.offsetMeters + (to.offsetMeters - from.offsetMeters) * t;
      m_shown.logScale = std::lerp(from.logScale, to.logScale, t);
      m_shown.tiltRadians = std::lerp(from.tiltRadians, to.tiltRadians, t);
      if (from.turnRadians != to.turnRadians)
      {
        m_shown.turnRadians = WrapTurn(from.turnRadians + ShorterWay(to.turnRadians - from.turnRadians) * t);
      }
      return true;
    }
    m_shown = ArcPose(*m_arc, elapsed);
    return true;
  }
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
  return m_arc.has_value() || !(m_shown == m_target);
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
  if (Wide())
  {
    // Wide, the view keeps what it follows: a group's orbit carries it, and zooming back in finds the
    // group where it is now (D323).
    if (m_target.anchor != m_shown.anchor)
    {
      Rebase(m_shown.anchor, _system, _timeSeconds);
    }
    return;
  }
  MapAnchor follow;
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
  Rebase(follow, _system, _timeSeconds);
}

bool SystemCamera::Wide() const noexcept
{
  return std::exp(std::max(m_shown.logScale, m_target.logScale)) >= SYSTEM_VIEW_FOLLOW_BELOW_METERS_PER_MILLIMETER;
}

void SystemCamera::Bound(MapPose& _pose, const CommonLogic::StarSystem& _system, double _timeSeconds) const
{
  const double bound = FarthestKnownMeters(_system) * SYSTEM_VIEW_FOCUS_BOUND_MARGIN;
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
