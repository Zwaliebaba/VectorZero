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

/// The camera behind the ship as it comes in: back along its course, above it and to its right, so that the ship, 30 m
/// long, is some 9 degrees across, below and to the left of the station it closes on rather than in front of it. 36 degrees from the top of the view to the bottom, looking 12 degrees
/// down: the station near the top third, the ship below it, and Cradle's limb, 26.5 degrees below the level, across the
/// foot of the view.
constexpr double CHASE_BACK_METERS = 190.0;
constexpr double CHASE_UP_METERS = 40.0;
constexpr double CHASE_RIGHT_METERS = 22.0;
constexpr double CHASE_FIELD_RADIANS = 36.0 * PI / 180.0;
constexpr double CHASE_PITCH_RADIANS = 12.0 * PI / 180.0;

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
  const std::int64_t turning = _approachMilliseconds - (ARRIVAL_APPROACH_MILLISECONDS - ARRIVAL_TURN_MILLISECONDS);
  return SmoothStep(Clamp01(static_cast<double>(turning) / static_cast<double>(ARRIVAL_TURN_MILLISECONDS)));
}

/// The main engine's thrust _approachMilliseconds into the approach, while the ship comes in: the share of the braking
/// along its axis, which the turn takes from along the braking to across it.
[[nodiscard]] double ThrustAt(std::int64_t _approachMilliseconds) noexcept
{
  return std::max(0.0, std::cos(PI * 0.5 * static_cast<double>(TurnShareAt(_approachMilliseconds))));
}

/// The tick BellHeat steps the bell's heat by through the approach.
constexpr std::int64_t BELL_TICK_MILLISECONDS = 50;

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
  const double left =
    1.0 - static_cast<double>(ApproachMilliseconds(_nowMilliseconds)) / static_cast<double>(ARRIVAL_APPROACH_MILLISECONDS);
  return ARRIVAL_START_METERS * left * left;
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
  return static_cast<float>(ThrustAt(ApproachMilliseconds(_nowMilliseconds)));
}

double Arrival::BellHeat(std::int64_t _nowMilliseconds) const noexcept
{
  // Through the approach, by the midpoint rule a tick at a time, the thrust at each tick's middle; at the lock the burn
  // is over, and du/dt = -k u⁴ has its own answer: u = (u₀⁻³ + 3 k t)^(-1/3).
  const double rate = ARRIVAL_BELL_RATE_PER_SECOND * static_cast<double>(BELL_TICK_MILLISECONDS) / 1000.0;
  const std::int64_t approach = ApproachMilliseconds(_nowMilliseconds);
  double heat = 1.0;
  for (std::int64_t tick = 0; tick < approach; tick += BELL_TICK_MILLISECONDS)
  {
    const std::int64_t length = std::min(BELL_TICK_MILLISECONDS, approach - tick);
    const double share = rate * static_cast<double>(length) / static_cast<double>(BELL_TICK_MILLISECONDS);
    const double thrust = ThrustAt(tick + length / 2);
    const double half = heat + 0.5 * share * (thrust - heat * heat * heat * heat);
    heat += share * (thrust - half * half * half * half);
  }
  const ArrivalPhase phase = Phase(_nowMilliseconds);
  if (phase == ArrivalPhase::Dark || phase == ArrivalPhase::Approach)
  {
    return heat;
  }
  const double cooling = static_cast<double>(std::max<std::int64_t>(0, _nowMilliseconds - DockedAt())) / 1000.0;
  return std::pow(1.0 / (heat * heat * heat) + 3.0 * ARRIVAL_BELL_RATE_PER_SECOND * cooling, -1.0 / 3.0);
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

  // Behind the ship as it comes in, looking in along the lock's face.
  ArrivalView chase;
  const double back = out + CHASE_BACK_METERS;
  chase.eye = {dock[0] + face[0] * back + right[0] * CHASE_RIGHT_METERS, dock[1] + CHASE_UP_METERS,
               dock[2] + face[2] * back + right[2] * CHASE_RIGHT_METERS};
  chase.yawRadians = _turnRadians;
  chase.pitchRadians = CHASE_PITCH_RADIANS;
  chase.fieldOfViewRadians = CHASE_FIELD_RADIANS;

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

} // namespace GameApp
