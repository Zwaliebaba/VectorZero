#include "pch.h"

#include "Arrival.h"

#include "Tuning.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <numbers>
#include <optional>

namespace GameApp
{

namespace
{

using NeuronClient::MeshAxis;
using NeuronClient::MeshTransform;
using NeuronClient::Point;
using NeuronClient::Rect;

constexpr double PI = std::numbers::pi;

/// The camera at the station as the ship comes in (C-36). The core's face, white through the ship's throat, is seen
/// only from within 40.1 degrees of the engine's axis, which points along the course at the lock, so the camera watches
/// from the station's side of the ship. While the ship is far it stands behind the station and above it: the station
/// dark in the foreground, the ship beyond it with the white point of its throat. Between ARRIVAL_CAMERA_MOVE_FROM and
/// _UNTIL into the approach it moves round the station's side, out along the lock's face and down, for the turn-over
/// and the lock: on a wide frame to beside Command's lock and above it; on a tall one, 17 degrees across, 400 m out to
/// the side, by the middle of the turn-over, so that the 30 m ship and Command stand in the frame together. It keeps
/// the ship where the frame has room for it. On a frame taller than wide, at its middle across, the station below it
/// and the premise above it in the sky; as the camera comes round it aims between the ship and Command's middle. On a
/// wider frame, at a third and then a fifth of the way across, the station to the other side. Its places are from the
/// lock's face, out along it, to the camera's side of it, and up.
struct WatchMount
{
  double outMeters;
  double sideMeters;
  double upMeters;
  double shipAcross; // where the ship is held: the frame's half-width, -1 at the left edge
  double shipUp;     // and its half-height, 1 at the top
};
constexpr WatchMount TALL_FAR = {-160.0, 25.0, 100.0, 0.0, 0.0};
constexpr WatchMount WIDE_FAR = {-160.0, 25.0, 100.0, -0.3, 0.0};
constexpr WatchMount TALL_NEAR = {40.0, 400.0, 60.0, 0.0, 0.0};
constexpr WatchMount WIDE_NEAR = {15.0, 60.0, 25.0, -0.4, 0.2};
constexpr double WATCH_FIELD_RADIANS = 36.0 * PI / 180.0;
/// On a tall frame the camera comes round more slowly, to the middle of the turn-over, and aims between the ship and
/// Command, this far above the lock, the middle of Command's core and cap: so that it never loses the station.
constexpr std::int64_t TALL_MOVE_UNTIL_MILLISECONDS = 13'000;
constexpr double COMMAND_MIDDLE_ABOVE_LOCK_METERS = 7.0;

/// Drawn back to the whole station: 24 degrees, the station's height a share of the view, the limb a share of its foot.
constexpr double WIDE_FIELD_RADIANS = 24.0 * PI / 180.0;
constexpr double WIDE_LIMB_SHARE = 0.15;
constexpr double WIDE_HEIGHT_MARGIN = 1.6; // the view's height against the station's
constexpr double WIDE_WIDTH_MARGIN = 3.0;  // the view's width against the reach of its widest part

constexpr double NEAR_METERS = 2.0;
constexpr double FAR_METERS = 6'000.0;

/// How far behind the light's front a lamp is lit whole, as a share of the span it climbs.
constexpr float LAMP_RAMP_SHARE = 0.15f;
/// How long the works on the ice and the collars' outlines take to come on.
constexpr std::int64_t COME_ON_MILLISECONDS = 500;

[[nodiscard]] float Clamp01(double _value) noexcept
{
  return static_cast<float>(std::clamp(_value, 0.0, 1.0));
}

[[nodiscard]] float SmoothStep(float _share) noexcept
{
  const float t = std::clamp(_share, 0.0f, 1.0f);
  return t * t * (3.0f - 2.0f * t);
}

/// How far the ship has turned over, 0 to 1, eased, _approachMilliseconds into the approach.
[[nodiscard]] float TurnShareAt(std::int64_t _approachMilliseconds) noexcept
{
  const std::int64_t turning = _approachMilliseconds - ARRIVAL_BURN_MILLISECONDS;
  return SmoothStep(Clamp01(static_cast<double>(turning) / static_cast<double>(ARRIVAL_TURN_MILLISECONDS)));
}

[[nodiscard]] double Dot(const std::array<double, 3>& _a, const std::array<double, 3>& _b) noexcept
{
  return _a[0] * _b[0] + _a[1] * _b[1] + _a[2] * _b[2];
}

[[nodiscard]] std::array<double, 3> Forward(double _yawRadians, double _pitchRadians) noexcept
{
  return {-std::sin(_yawRadians) * std::cos(_pitchRadians), -std::sin(_pitchRadians), -std::cos(_yawRadians) * std::cos(_pitchRadians)};
}

/// The lock's face, out from the axis: the station's +Z turned with it.
[[nodiscard]] std::array<double, 3> LockFace(double _turnRadians) noexcept
{
  return {std::sin(_turnRadians), 0.0, std::cos(_turnRadians)};
}

} // namespace

double HollinAngularRadiusRadians() noexcept
{
  return std::asin(CommonLogic::HOLLIN_RADIUS_KILOMETERS / CommonLogic::CRADLE_ORBIT_KILOMETERS);
}

std::array<float, 3> ArrivalSunToward(double _turnRadians) noexcept
{
  const double length = std::sqrt(ARRIVAL_SUN_TOWARD[0] * ARRIVAL_SUN_TOWARD[0] + ARRIVAL_SUN_TOWARD[1] * ARRIVAL_SUN_TOWARD[1] +
                                  ARRIVAL_SUN_TOWARD[2] * ARRIVAL_SUN_TOWARD[2]);
  const double x = ARRIVAL_SUN_TOWARD[0] / length;
  const double y = ARRIVAL_SUN_TOWARD[1] / length;
  const double z = ARRIVAL_SUN_TOWARD[2] / length;
  // Turned about Y as MeshTurned turns a point.
  const double cosine = std::cos(_turnRadians);
  const double sine = std::sin(_turnRadians);
  return {static_cast<float>(cosine * x + sine * z), static_cast<float>(y), static_cast<float>(cosine * z - sine * x)};
}

std::int64_t Arrival::ApproachStart() const noexcept
{
  return m_start + ARRIVAL_DARK_MILLISECONDS;
}

std::int64_t Arrival::DockedAt() const noexcept
{
  // A skipped approach is at the lock with its camera drawn back from the moment it was skipped.
  return m_skippedAt.has_value() ? *m_skippedAt - ARRIVAL_DRAW_BACK_MILLISECONDS : ApproachStart() + ARRIVAL_APPROACH_MILLISECONDS;
}

ArrivalPhase Arrival::Phase(std::int64_t _nowMilliseconds) const noexcept
{
  if (m_broughtUpAt.has_value())
  {
    const std::int64_t risen = m_climbSkipped.value_or(*m_broughtUpAt + ARRIVAL_RISE_MILLISECONDS);
    return _nowMilliseconds < risen ? ArrivalPhase::Rising : ArrivalPhase::Done;
  }
  if (m_skippedAt.has_value() && _nowMilliseconds >= *m_skippedAt)
  {
    return ArrivalPhase::Docked;
  }
  if (_nowMilliseconds < ApproachStart())
  {
    return ArrivalPhase::Dark;
  }
  return _nowMilliseconds < DockedAt() ? ArrivalPhase::Approach : ArrivalPhase::Docked;
}

void Arrival::Skip(std::int64_t _nowMilliseconds) noexcept
{
  switch (Phase(_nowMilliseconds))
  {
  case ArrivalPhase::Dark:
  case ArrivalPhase::Approach:
    m_skippedAt = _nowMilliseconds;
    break;
  case ArrivalPhase::Rising:
    m_climbSkipped = _nowMilliseconds;
    break;
  case ArrivalPhase::Docked:
  case ArrivalPhase::Done:
    break;
  }
}

void Arrival::Settle(std::int64_t _nowMilliseconds) noexcept
{
  Skip(_nowMilliseconds);
  if (Phase(_nowMilliseconds) == ArrivalPhase::Docked && DrawBackShare(_nowMilliseconds) < 1.0f)
  {
    m_skippedAt = _nowMilliseconds;
  }
}

bool Arrival::BringUp(std::int64_t _nowMilliseconds) noexcept
{
  if (Phase(_nowMilliseconds) != ArrivalPhase::Docked)
  {
    return false;
  }
  m_broughtUpAt = _nowMilliseconds;
  return true;
}

std::int64_t Arrival::ApproachMilliseconds(std::int64_t _nowMilliseconds) const noexcept
{
  if (m_skippedAt.has_value() && _nowMilliseconds >= *m_skippedAt)
  {
    return ARRIVAL_APPROACH_MILLISECONDS;
  }
  return std::clamp<std::int64_t>(_nowMilliseconds - ApproachStart(), 0, ARRIVAL_APPROACH_MILLISECONDS);
}

float Arrival::SkyShare(std::int64_t _nowMilliseconds) const noexcept
{
  if (m_skippedAt.has_value() && _nowMilliseconds >= *m_skippedAt)
  {
    return 1.0f;
  }
  return SmoothStep(Clamp01(static_cast<double>(_nowMilliseconds - ApproachStart()) / static_cast<double>(ARRIVAL_FADE_MILLISECONDS)));
}

float Arrival::DrawBackShare(std::int64_t _nowMilliseconds) const noexcept
{
  const ArrivalPhase phase = Phase(_nowMilliseconds);
  if (phase == ArrivalPhase::Dark || phase == ArrivalPhase::Approach)
  {
    return 0.0f;
  }
  if (phase != ArrivalPhase::Docked)
  {
    return 1.0f;
  }
  return SmoothStep(Clamp01(static_cast<double>(_nowMilliseconds - DockedAt()) / static_cast<double>(ARRIVAL_DRAW_BACK_MILLISECONDS)));
}

std::optional<std::int64_t> Arrival::RisingMilliseconds(std::int64_t _nowMilliseconds) const noexcept
{
  if (!m_broughtUpAt.has_value())
  {
    return std::nullopt;
  }
  const std::int64_t since = std::max<std::int64_t>(0, _nowMilliseconds - *m_broughtUpAt);
  // A skipped climb is at its end from the moment it was skipped.
  return m_climbSkipped.has_value() && _nowMilliseconds >= *m_climbSkipped ? std::max(since, ARRIVAL_RISE_MILLISECONDS) : since;
}

double Arrival::ShipOutMeters(std::int64_t _nowMilliseconds) const noexcept
{
  // The thrusters: braked at v / R to rest at the lock, s before it. The burn: braked at (v0 - v) / c to v at the cut-off,
  // r before it, where it is the thrusters' distance out, v R / 2. Both are reckoned from whole milliseconds.
  constexpr double THRUSTERS_SECONDS = static_cast<double>(ARRIVAL_APPROACH_MILLISECONDS - ARRIVAL_BURN_MILLISECONDS) / 1000.0;
  constexpr double CUTOFF_OUT_METERS = ARRIVAL_CUTOFF_SPEED_METERS_PER_SECOND * THRUSTERS_SECONDS * 0.5;
  const std::int64_t approach = ApproachMilliseconds(_nowMilliseconds);
  if (approach >= ARRIVAL_BURN_MILLISECONDS)
  {
    const double left = static_cast<double>(ARRIVAL_APPROACH_MILLISECONDS - approach) / 1000.0;
    return ARRIVAL_CUTOFF_SPEED_METERS_PER_SECOND * left * left / (2.0 * THRUSTERS_SECONDS);
  }
  const std::int64_t before = ARRIVAL_BURN_MILLISECONDS - approach;
  const double slowed = (ARRIVAL_START_SPEED_METERS_PER_SECOND - ARRIVAL_CUTOFF_SPEED_METERS_PER_SECOND) * static_cast<double>(before) /
                        (2.0 * static_cast<double>(ARRIVAL_BURN_MILLISECONDS));
  return CUTOFF_OUT_METERS + static_cast<double>(before) / 1000.0 * (ARRIVAL_CUTOFF_SPEED_METERS_PER_SECOND + slowed);
}

float Arrival::ShipTurnShare(std::int64_t _nowMilliseconds) const noexcept
{
  return TurnShareAt(ApproachMilliseconds(_nowMilliseconds));
}

float Arrival::BurnShare(std::int64_t _nowMilliseconds) const noexcept
{
  const ArrivalPhase phase = Phase(_nowMilliseconds);
  if (phase != ArrivalPhase::Dark && phase != ArrivalPhase::Approach)
  {
    return 0.0f;
  }
  return ApproachMilliseconds(_nowMilliseconds) < ARRIVAL_BURN_MILLISECONDS ? 1.0f : 0.0f;
}

double Arrival::CoreHeat(std::int64_t _nowMilliseconds) const noexcept
{
  // Since the cut-off: through the thrusters' turn, and on at the lock once the ship is there.
  std::int64_t since = std::max<std::int64_t>(0, ApproachMilliseconds(_nowMilliseconds) - ARRIVAL_BURN_MILLISECONDS);
  const ArrivalPhase phase = Phase(_nowMilliseconds);
  if (phase != ArrivalPhase::Dark && phase != ArrivalPhase::Approach)
  {
    since += std::max<std::int64_t>(0, _nowMilliseconds - DockedAt());
  }
  const double fallen = ARRIVAL_CORE_FALL_KELVIN_PER_SECOND * static_cast<double>(since) / 1000.0;
  return std::max(0.0, 1.0 - fallen / ARRIVAL_CORE_KELVIN);
}

float Arrival::LampAt(float _heightMeters, float _fromMeters, float _spanMeters, std::int64_t _nowMilliseconds) const noexcept
{
  const std::optional<std::int64_t> rising = RisingMilliseconds(_nowMilliseconds);
  if (!rising.has_value())
  {
    return 0.0f;
  }
  const float span = std::max(1.0f, _spanMeters);
  const float reached = span * (1.0f + LAMP_RAMP_SHARE) * static_cast<float>(*rising) / static_cast<float>(ARRIVAL_CLIMB_MILLISECONDS);
  const float behind = reached - std::abs(_heightMeters - _fromMeters);
  return SmoothStep(behind / (span * LAMP_RAMP_SHARE));
}

float Arrival::WorksShare(std::int64_t _nowMilliseconds) const noexcept
{
  const std::optional<std::int64_t> rising = RisingMilliseconds(_nowMilliseconds);
  return rising.has_value() ? SmoothStep(Clamp01(static_cast<double>(*rising - ARRIVAL_WORKS_MILLISECONDS) / COME_ON_MILLISECONDS)) : 0.0f;
}

float Arrival::CollarsShare(std::int64_t _nowMilliseconds) const noexcept
{
  const std::optional<std::int64_t> rising = RisingMilliseconds(_nowMilliseconds);
  return rising.has_value() ? SmoothStep(Clamp01(static_cast<double>(*rising - ARRIVAL_COLLARS_MILLISECONDS) / COME_ON_MILLISECONDS))
                            : 0.0f;
}

float Arrival::HandoffShade(std::int64_t _nowMilliseconds) const noexcept
{
  if (!m_broughtUpAt.has_value())
  {
    return 0.0f;
  }
  const std::int64_t risen = m_climbSkipped.value_or(*m_broughtUpAt + ARRIVAL_RISE_MILLISECONDS);
  const double from = static_cast<double>(_nowMilliseconds - risen) / static_cast<double>(ARRIVAL_HANDOFF_MILLISECONDS);
  // Down into the black over the handoff's time before the light is all up, and out of it on the base screen after.
  return from < 0.0 ? (m_climbSkipped.has_value() ? 0.0f : Clamp01(1.0 + from)) : Clamp01(1.0 - from);
}

bool Arrival::Over(std::int64_t _nowMilliseconds) const noexcept
{
  return m_broughtUpAt.has_value() &&
         _nowMilliseconds >= m_climbSkipped.value_or(*m_broughtUpAt + ARRIVAL_RISE_MILLISECONDS) + ARRIVAL_HANDOFF_MILLISECONDS;
}

bool Arrival::Moving(std::int64_t _nowMilliseconds) const noexcept
{
  switch (Phase(_nowMilliseconds))
  {
  case ArrivalPhase::Dark:
  case ArrivalPhase::Approach:
  case ArrivalPhase::Rising:
    return true;
  case ArrivalPhase::Docked:
    return _nowMilliseconds < DockedAt() + ARRIVAL_DRAW_BACK_MILLISECONDS;
  case ArrivalPhase::Done:
    return !Over(_nowMilliseconds);
  }
  return false;
}

ArrivalCamera::ArrivalCamera(const ArrivalView& _view, const Rect& _frame) noexcept
  : m_eye(_view.eye),
    m_forward(Forward(_view.yawRadians, _view.pitchRadians)),
    m_right({std::cos(_view.yawRadians), 0.0, -std::sin(_view.yawRadians)}),
    m_middle(_frame.Center())
{
  // Up is right × forward, so that right, up and toward the viewer are the right hand's.
  m_up = {m_right[1] * m_forward[2] - m_right[2] * m_forward[1], m_right[2] * m_forward[0] - m_right[0] * m_forward[2],
          m_right[0] * m_forward[1] - m_right[1] * m_forward[0]};
  const double width = std::max(1.0, static_cast<double>(_frame.Width()));
  const double height = std::max(1.0, static_cast<double>(_frame.Height()));
  m_focalPixels = static_cast<float>(height * 0.5 / std::tan(_view.fieldOfViewRadians * 0.5));
  const std::array<double, 3> target = {m_eye[0] + m_forward[0], m_eye[1] + m_forward[1], m_eye[2] + m_forward[2]};
  m_clip = NeuronClient::MeshLookAt(m_eye, target, {0.0, 1.0, 0.0}, _view.fieldOfViewRadians, width / height, NEAR_METERS, FAR_METERS);
}

std::optional<Point> ArrivalCamera::ScreenAt(const std::array<double, 3>& _point) const noexcept
{
  const std::array<double, 3> from = {_point[0] - m_eye[0], _point[1] - m_eye[1], _point[2] - m_eye[2]};
  const double ahead = Dot(from, m_forward);
  if (ahead <= 0.0)
  {
    return std::nullopt;
  }
  return Point{m_middle.x + m_focalPixels * static_cast<float>(Dot(from, m_right) / ahead),
               m_middle.y - m_focalPixels * static_cast<float>(Dot(from, m_up) / ahead)};
}

std::optional<Point> ArrivalCamera::SkyAt(const std::array<float, 3>& _direction) const noexcept
{
  const std::array<double, 3> direction = {_direction[0], _direction[1], _direction[2]};
  const double ahead = Dot(direction, m_forward);
  if (ahead <= 0.0)
  {
    return std::nullopt;
  }
  return Point{m_middle.x + m_focalPixels * static_cast<float>(Dot(direction, m_right) / ahead),
               m_middle.y - m_focalPixels * static_cast<float>(Dot(direction, m_up) / ahead)};
}

std::array<float, 3> ArrivalCamera::Seen(const std::array<float, 3>& _world) const noexcept
{
  const std::array<double, 3> world = {_world[0], _world[1], _world[2]};
  const std::array<double, 3> seen = {Dot(world, m_right), Dot(world, m_up), -Dot(world, m_forward)};
  const double length = std::sqrt(Dot(seen, seen));
  if (length <= 0.0)
  {
    return {0.0f, 0.0f, 1.0f};
  }
  return {static_cast<float>(seen[0] / length), static_cast<float>(seen[1] / length), static_cast<float>(seen[2] / length)};
}

StationSky ArrivalCamera::Sky() const noexcept
{
  const auto narrow = [](const std::array<double, 3>& _axis)
  { return std::array<float, 3>{static_cast<float>(_axis[0]), static_cast<float>(_axis[1]), static_cast<float>(_axis[2])}; };
  StationSky sky;
  sky.basis.right = narrow(m_right);
  sky.basis.up = narrow(m_up);
  sky.basis.toward = narrow({-m_forward[0], -m_forward[1], -m_forward[2]});
  sky.basis.axisOffsetPixels = {0.0f, 0.0f}; // the camera's axis is the frame's middle
  sky.focalPixels = m_focalPixels;
  return sky;
}

NeuronClient::NearBodyView ArrivalCamera::NearBody() const noexcept
{
  const StationSky sky = Sky();
  NeuronClient::NearBodyView view;
  view.right = sky.basis.right;
  view.up = sky.basis.up;
  view.toward = sky.basis.toward;
  view.axisOffsetPixels = sky.basis.axisOffsetPixels;
  view.focalPixels = sky.focalPixels;
  view.distanceRadii =
    static_cast<float>((STATION_BODY_RADIUS_METERS + STATION_ORBIT_HEIGHT_METERS + m_eye[1]) / STATION_BODY_RADIUS_METERS);
  return view;
}

std::optional<float> ArrivalCamera::HorizonAt(float _x, double _radiusMeters, double _belowMeters) const noexcept
{
  // A pixel's ray is d = forward + a right + b up, a and b at unit distance. It touches the sphere where its angle to the
  // centre C is the sphere's angular radius: (d.C)² = |d|² (|C|² - R²), with d.C > 0. For the column's a that is a
  // quadratic in b, and the upper root is the disc's upper edge.
  const std::array<double, 3> center = {0.0, -_belowMeters, 0.0};
  const double a = static_cast<double>(_x - m_middle.x) / static_cast<double>(m_focalPixels);
  const std::array<double, 3> along = {m_forward[0] + a * m_right[0], m_forward[1] + a * m_right[1], m_forward[2] + a * m_right[2]};
  const double p = Dot(along, center);
  const double u = Dot(m_up, center);
  const double k = _belowMeters * _belowMeters - _radiusMeters * _radiusMeters;
  const double qa = u * u - k;
  const double qb = 2.0 * p * u;
  const double qc = p * p - k * Dot(along, along);
  std::optional<double> upper;
  const auto consider = [&](double _b)
  {
    if (p + _b * u > 0.0 && (!upper.has_value() || _b > *upper))
    {
      upper = _b;
    }
  };
  if (std::abs(qa) < 1e-12)
  {
    if (std::abs(qb) > 1e-12)
    {
      consider(-qc / qb);
    }
  }
  else
  {
    const double discriminant = qb * qb - 4.0 * qa * qc;
    if (discriminant < 0.0)
    {
      return std::nullopt;
    }
    const double root = std::sqrt(discriminant);
    consider((-qb + root) / (2.0 * qa));
    consider((-qb - root) / (2.0 * qa));
  }
  if (!upper.has_value())
  {
    return std::nullopt;
  }
  return m_middle.y - m_focalPixels * static_cast<float>(*upper);
}

std::array<double, 3> ArrivalDockPoint(double _turnRadians, float _lockHeightMeters, const StationGeometry& _geometry) noexcept
{
  // How far the ship's centre stands out from the core's axis when it is docked: the lock's face, and the ship's belly.
  const double out = static_cast<double>(_geometry.lock[2]) + static_cast<double>(SEAT_SHIP_OUT_METERS);
  const std::array<double, 3> face = LockFace(_turnRadians);
  return {face[0] * out, static_cast<double>(_lockHeightMeters), face[2] * out};
}

MeshTransform ArrivalShipPose(const Arrival& _arrival, double _turnRadians, float _lockHeightMeters, const StationGeometry& _geometry,
                              std::int64_t _nowMilliseconds) noexcept
{
  // The hull's nose is its -Z and its belly its -Y (Tools/StationModels/Hulls.py). It comes in tail first, braking on its
  // engine, belly away from the spire: half a turn about X. At the lock it lies nose up the spire and belly to the lock, a
  // quarter turn about X, as Render.py puts it there: the thrusters turn it the other quarter as it closes.
  const double pitch = PI - PI * 0.5 * static_cast<double>(_arrival.ShipTurnShare(_nowMilliseconds));
  const std::array<double, 3> dock = ArrivalDockPoint(_turnRadians, _lockHeightMeters, _geometry);
  const std::array<double, 3> face = LockFace(_turnRadians);
  const double out = _arrival.ShipOutMeters(_nowMilliseconds);
  const MeshTransform turned =
    NeuronClient::MeshThen(NeuronClient::MeshTurned(MeshAxis::X, pitch), NeuronClient::MeshTurned(MeshAxis::Y, _turnRadians));
  return NeuronClient::MeshThen(turned, NeuronClient::MeshMoved(static_cast<float>(dock[0] + face[0] * out), static_cast<float>(dock[1]),
                                                                static_cast<float>(dock[2] + face[2] * out)));
}

MeshTransform ArrivalExhaustPose(const Arrival& _arrival, double _turnRadians, float _lockHeightMeters, const StationGeometry& _geometry,
                                 std::int64_t _nowMilliseconds) noexcept
{
  return NeuronClient::MeshThen(NeuronClient::MeshMoved(0.0f, 0.0f, SEAT_SHIP_NOZZLE_EXIT_METERS),
                                ArrivalShipPose(_arrival, _turnRadians, _lockHeightMeters, _geometry, _nowMilliseconds));
}

ArrivalView ArrivalViewAt(const Arrival& _arrival, const StationPlan& _plan, double _turnRadians, double _aspect, double _lookYawRadians,
                          double _lookPitchRadians, std::int64_t _nowMilliseconds) noexcept
{
  float lockHeight = 0.0f;
  double reach = 1.0;
  for (const StationSection& section : _plan.sections)
  {
    reach = std::max(reach, static_cast<double>(section.reachMeters));
    if (section.kind == StationSectionKind::Module && section.module == ModuleKind::Command)
    {
      lockHeight = section.footMeters + _plan.geometry.lock[1];
    }
  }
  const std::array<double, 3> face = LockFace(_turnRadians);
  const std::array<double, 3> right = {face[2], 0.0, -face[0]}; // the view's right, looking in along the face
  const double out = _arrival.ShipOutMeters(_nowMilliseconds);
  const std::array<double, 3> dock = ArrivalDockPoint(_turnRadians, lockHeight, _plan.geometry);

  // At the station, watching the ship come in: behind and above it while the ship is far, then beside Command's lock.
  ArrivalView chase;
  const bool tall = _aspect < 1.0;
  const WatchMount& distant = tall ? TALL_FAR : WIDE_FAR;
  const WatchMount& close = tall ? TALL_NEAR : WIDE_NEAR;
  const std::int64_t moveUntil = tall ? TALL_MOVE_UNTIL_MILLISECONDS : ARRIVAL_CAMERA_MOVE_UNTIL_MILLISECONDS;
  const double move = static_cast<double>(
    SmoothStep(Clamp01(static_cast<double>(_arrival.ApproachMilliseconds(_nowMilliseconds) - ARRIVAL_CAMERA_MOVE_FROM_MILLISECONDS) /
                       static_cast<double>(moveUntil - ARRIVAL_CAMERA_MOVE_FROM_MILLISECONDS))));
  const auto mix = [move](double _distant, double _close) { return _distant + (_close - _distant) * move; };
  // Out along the face and to the side as it goes, down only late, so that it passes round the station and not through it.
  const double along = mix(distant.outMeters, close.outMeters);
  const double side = mix(distant.sideMeters, close.sideMeters);
  const double up = distant.upMeters + (close.upMeters - distant.upMeters) * move * move;
  const double lockOut = -static_cast<double>(SEAT_SHIP_OUT_METERS); // the lock's face, from the dock point
  chase.eye = {dock[0] + face[0] * (lockOut + along) + right[0] * side, dock[1] + up,
               dock[2] + face[2] * (lockOut + along) + right[2] * side};
  const std::array<double, 3> toShip = {dock[0] + face[0] * out - chase.eye[0], dock[1] - chase.eye[1],
                                        dock[2] + face[2] * out - chase.eye[2]};
  const double halfHeight = WATCH_FIELD_RADIANS * 0.5;
  const double halfWidth = std::atan(std::max(0.1, _aspect) * std::tan(halfHeight));
  // Forward is (-sin yaw, -sin pitch, -cos yaw cos pitch). Turned right by a, the ship stands a to the left; looking down
  // by b more, it stands b higher.
  chase.yawRadians = std::atan2(-toShip[0], -toShip[2]) + mix(distant.shipAcross, close.shipAcross) * halfWidth;
  chase.pitchRadians =
    std::atan2(-toShip[1], std::sqrt(toShip[0] * toShip[0] + toShip[2] * toShip[2])) + mix(distant.shipUp, close.shipUp) * halfHeight;
  if (tall)
  {
    // Between the ship and the middle of Command, the two at once, as the camera comes round.
    const auto unit = [](const std::array<double, 3>& _v)
    {
      const double length = std::max(1e-9, std::sqrt(Dot(_v, _v)));
      return std::array<double, 3>{_v[0] / length, _v[1] / length, _v[2] / length};
    };
    const std::array<double, 3> ship = unit(toShip);
    const std::array<double, 3> middle = unit({-chase.eye[0], dock[1] + COMMAND_MIDDLE_ABOVE_LOCK_METERS - chase.eye[1], -chase.eye[2]});
    const std::array<double, 3> between = unit({ship[0] + middle[0], ship[1] + middle[1], ship[2] + middle[2]});
    const double betweenYaw = std::atan2(-between[0], -between[2]);
    const double betweenPitch = std::asin(std::clamp(-between[1], -1.0, 1.0));
    chase.yawRadians += std::remainder(betweenYaw - chase.yawRadians, 2.0 * PI) * move;
    chase.pitchRadians += (betweenPitch - chase.pitchRadians) * move;
  }
  chase.fieldOfViewRadians = WATCH_FIELD_RADIANS;
  // The draw-back turns the short way round to the station's rest.
  chase.yawRadians = _turnRadians + std::remainder(chase.yawRadians - _turnRadians, 2.0 * PI);

  // Drawn back to the whole station, its middle in the middle of the view and the limb across the view's foot.
  ArrivalView wide;
  const double height = std::max(1.0, static_cast<double>(_plan.heightMeters));
  const double perMeter = 2.0 * std::tan(WIDE_FIELD_RADIANS * 0.5);
  const double distance = std::max(height * WIDE_HEIGHT_MARGIN / perMeter, reach * WIDE_WIDTH_MARGIN / (perMeter * std::max(0.1, _aspect)));
  wide.yawRadians = _turnRadians;
  wide.pitchRadians = HorizonDepressionRadians() - WIDE_FIELD_RADIANS * (0.5 - WIDE_LIMB_SHARE);
  wide.fieldOfViewRadians = WIDE_FIELD_RADIANS;
  const std::array<double, 3> forward = Forward(wide.yawRadians, wide.pitchRadians);
  wide.eye = {-forward[0] * distance, height * 0.5 - forward[1] * distance, -forward[2] * distance};

  const auto lerp = [](double _from, double _to, double _share) { return _from + (_to - _from) * _share; };
  const double share = static_cast<double>(_arrival.DrawBackShare(_nowMilliseconds));
  ArrivalView view;
  for (std::size_t axis = 0; axis < 3; ++axis)
  {
    view.eye[axis] = lerp(chase.eye[axis], wide.eye[axis], share);
  }
  view.yawRadians = lerp(chase.yawRadians, wide.yawRadians, share) + _lookYawRadians;
  view.pitchRadians = lerp(chase.pitchRadians, wide.pitchRadians, share) + _lookPitchRadians;
  view.fieldOfViewRadians = lerp(chase.fieldOfViewRadians, wide.fieldOfViewRadians, share);
  return view;
}

namespace
{

/// The half span over which the arrival's velocities are measured, either side of the moment.
constexpr std::int64_t HEARING_HALF_SPAN_MILLISECONDS = 20;

[[nodiscard]] std::array<double, 3> PlaceOf(const MeshTransform& _pose) noexcept
{
  return {_pose[3], _pose[7], _pose[11]};
}

[[nodiscard]] std::array<double, 3> VelocityOf(const std::array<double, 3>& _before, const std::array<double, 3>& _after) noexcept
{
  constexpr double SPAN_SECONDS = 2.0 * static_cast<double>(HEARING_HALF_SPAN_MILLISECONDS) / 1000.0;
  return {(_after[0] - _before[0]) / SPAN_SECONDS, (_after[1] - _before[1]) / SPAN_SECONDS, (_after[2] - _before[2]) / SPAN_SECONDS};
}

} // namespace

ArrivalHearing ArrivalHearingAt(const Arrival& _arrival, const StationPlan& _plan, double _turnRadians, float _lockHeightMeters,
                                double _aspect, double _lookYawRadians, double _lookPitchRadians, std::int64_t _nowMilliseconds) noexcept
{
  const auto engineAt = [&](std::int64_t _at)
  { return PlaceOf(ArrivalExhaustPose(_arrival, _turnRadians, _lockHeightMeters, _plan.geometry, _at)); };

  const ArrivalCamera camera(ArrivalViewAt(_arrival, _plan, _turnRadians, _aspect, _lookYawRadians, _lookPitchRadians, _nowMilliseconds),
                             Rect{0.0f, 0.0f, 1.0f, 1.0f});
  ArrivalHearing hearing;
  hearing.ear = camera.Eye();
  hearing.earForward = camera.ForwardAxis();
  hearing.earUp = camera.UpAxis();
  hearing.engine = engineAt(_nowMilliseconds);
  hearing.burn = _arrival.BurnShare(_nowMilliseconds);
  // The velocity is measured over a span that lies wholly within the approach, so that the black, where the ship is held
  // at its start, hears the approach's first moment.
  const std::int64_t middle = std::max(_nowMilliseconds, _arrival.ApproachStartMilliseconds() + HEARING_HALF_SPAN_MILLISECONDS);
  const std::int64_t before = middle - HEARING_HALF_SPAN_MILLISECONDS;
  const std::int64_t after = middle + HEARING_HALF_SPAN_MILLISECONDS;
  hearing.engineVelocity = VelocityOf(engineAt(before), engineAt(after));
  return hearing;
}

} // namespace GameApp
