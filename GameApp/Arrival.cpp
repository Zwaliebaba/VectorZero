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

/// Shot 7's camera, C-36's behind Command (D330). The core's face, white through the ship's throat, is seen only from
/// within 40.1 degrees of the engine's axis, which points along the course at the lock, so the camera watches from
/// behind the station and above it. Its place is from the lock's face, out along it, to the camera's side of it, and up.
/// It opens on a long lens, the ship alone in the frame's middle with the white point of its throat, where the cut from
/// the bell left the eye (D351); then the lens widens, slowly, to the shot's own, and the station comes up dark into
/// the foreground, Command's top at the frame's foot, the ship held high. The wreck stands some 10 degrees to the ship's
/// left from here, and the ship is to be the only speck in the frame (D333): so the ship is never held farther from the
/// frame's left edge than WATCH_CLEAR_RADIANS, in the middle while the lens is long and toward the left as it widens.
struct WatchMount
{
  double outMeters;
  double sideMeters;
  double upMeters;
  double shipUp; // where the ship is held once the lens is wide: the frame's half-height, 1 at the top
};
constexpr WatchMount BEHIND_COMMAND = {-160.0, 25.0, 100.0, 0.65};
constexpr double WATCH_OPENS_RADIANS = 9.0 * PI / 180.0; // the long lens, up the frame's height
constexpr double WATCH_CLEAR_RADIANS = 8.0 * PI / 180.0;
/// The lens holds for the first of these, into the shot, and has widened by the second, a second before the burn begins.
constexpr std::int64_t WATCH_WIDENS_FROM_MILLISECONDS = 800;
constexpr std::int64_t WATCH_WIDENS_UNTIL_MILLISECONDS = 10'200;

/// Every shot's camera is operated (D354): what it does over its shot it does as a hand on the camera would, from rest
/// after the cut to rest before the next. A shot's move begins this long into the shot and has ended this long before
/// the shot's end, and its rate eases up and down over these shares of its time.
constexpr std::int64_t MOVE_FROM_MILLISECONDS = 500;
constexpr std::int64_t MOVE_BEFORE_END_MILLISECONDS = 1'000;
constexpr double MOVE_EASES_IN = 0.3;
constexpr double MOVE_EASES_OUT = 0.4;
/// Shot 1: the camera pans this far across the stars, about the vertical, half of it either side of where it looked.
constexpr double STARS_PAN_RADIANS = 9.0 * PI / 180.0;

/// The seat's ship's nose, forward of its centre along its -Z (Tools/StationModels/Hulls.py).
constexpr double SEAT_SHIP_NOSE_METERS = 15.0;
/// Shot 2: the camera closes from the first of these distances behind the ship's nose to the second, on the line that
/// puts the nose this far below Hollin's middle, so that the nose grows against Hollin; and tilts from between the two
/// down to the limb, this far over the horizon, between these moments of the shot.
constexpr double OVER_NOSE_FROM_METERS = 330.0;
constexpr double OVER_NOSE_METERS = 270.0;
constexpr double NOSE_BELOW_HOLLIN_RADIANS = 3.5 * PI / 180.0;
constexpr double LIMB_END_RADIANS = 2.2 * PI / 180.0;
constexpr std::int64_t TILT_FROM_MILLISECONDS = 4'000;
constexpr std::int64_t TILT_BEFORE_END_MILLISECONDS = 3'000;
/// The shares of a move's time its rate eases up and down over: the tilt's, and the widening lens's, which settles longer.
constexpr double TILT_EASES_IN = 0.25;
constexpr double TILT_EASES_OUT = 0.35;
constexpr double WATCH_EASES_IN = 0.25;
constexpr double WATCH_EASES_OUT = 0.4;
/// Shot 3: Hollin this far under the frame's middle, clear of the line above it on a wide frame; and the lens opens this
/// much wider than the shot's own and closes to it over the shot (D354), Hollin and the wreck growing together.
constexpr double CROSSING_HOLLIN_LOW_RADIANS = 0.5 * PI / 180.0;
constexpr double CROSSING_OPENS_WIDER = 1.18;
/// Shot 4 (D351, D354): the camera flies a course of its own behind the ship's, a little off it, and falls back from the
/// first of these distances to the second over the shot while it draws aside: beside the course on a frame wider than
/// tall, above it on a taller one. It looks between the ship and this share of the station's height, nearer the ship as
/// the shot opens and nearer the station as it ends. The ship, lit, stands beside the dark station or under it and
/// clear of it, shrinking as it draws ahead while the station grows toward it.
constexpr double AHEAD_BACK_FROM_METERS = 320.0;
constexpr double AHEAD_BACK_UNTIL_METERS = 460.0;
constexpr double AHEAD_SIDE_FROM_METERS = 14.0;
constexpr double AHEAD_SIDE_UNTIL_METERS = 18.0;
constexpr double AHEAD_UP_FROM_METERS = 22.0;
constexpr double AHEAD_UP_UNTIL_METERS = 28.0;
constexpr double AHEAD_AIM_SHARE = 0.55;
/// The ship's weight in where shot 4 looks, against the station's 1, as the shot opens and as it ends: the ship keeps
/// its place in the frame as the two draw together, and the station comes toward it.
constexpr double AHEAD_SHIP_WEIGHT_FROM = 1.3;
constexpr double AHEAD_SHIP_WEIGHT_UNTIL = 0.8;
/// Shot 7's camera follows the ship as a hand does (D354): it looks where the ship was this long ago, once its lens has
/// widened, so that the ship runs a little ahead of where it is held, the more as it nears, and is gained on at the last
/// as the burn slows it.
constexpr std::int64_t WATCH_LAG_MILLISECONDS = 250;
/// Shot 8: the point the camera looks at, back from the dock point along the lock's face and up, midway between
/// Command's far side and the ship's nose when the shot begins; and how far to the side of it the camera stands, on the
/// side the star lights. The camera closes from the first distance to the second while it goes round the point from
/// the first bearing to the second, outward of square to the course and then inward (D354), and leans toward the ship by
/// this share of how far out it was a moment ago, so that it comes to rest on the lock as the ship does. The move ends
/// this long after the ship has docked.
constexpr double SIDE_AIM_OUT_METERS = -3.4;
constexpr double SIDE_AIM_UP_METERS = 5.0;
constexpr double SIDE_FROM_METERS = 240.0;
constexpr double SIDE_METERS = 145.0;
constexpr double SIDE_BEARING_FROM_RADIANS = 6.0 * PI / 180.0;
constexpr double SIDE_BEARING_UNTIL_RADIANS = -3.0 * PI / 180.0;
constexpr double SIDE_LEAN_SHARE = 0.25;
constexpr std::int64_t SIDE_LEAN_LAG_MILLISECONDS = 300;
constexpr std::int64_t SIDE_SETTLED_AFTER_DOCKING_MILLISECONDS = 800;
/// Shots 6 and 9, the bookends of the core's heat (D333): the camera stands from the first of these distances from the
/// bell's exit to the second, from the first angle off the engine's axis to the second, within the 17.8 degrees from
/// which the whole throat shows; and the throat stands this far up the bell from its exit
/// (Tools/StationModels/MakeExhaust.py). In shot 6 it rides ahead of the ship, off the axis upward, and closes on the
/// bell as the core warms, the bell's wall turning against the throat; in shot 9 it stands below the docked ship, off
/// the axis outward from Command, and draws back the same way as the core goes dark (D354).
constexpr double BELL_FAR_METERS = 34.0;
constexpr double BELL_NEAR_METERS = 27.0;
constexpr double BELL_FAR_OFF_AXIS_RADIANS = 9.0 * PI / 180.0;
constexpr double BELL_NEAR_OFF_AXIS_RADIANS = 14.0 * PI / 180.0;
constexpr double THROAT_IN_BELL_METERS = 2.905;
/// The depth the shots draw between: far enough for the wreck, near enough for what each shot holds close.
constexpr double FILM_FAR_METERS = 20'000.0;

/// The whole station, where the film ends: the station's height a share of the view, the limb a share of its foot.
constexpr double WIDE_LIMB_SHARE = 0.15;
constexpr double WIDE_HEIGHT_MARGIN = 1.6; // the view's height against the station's
constexpr double WIDE_WIDTH_MARGIN = 3.0;  // the view's width against the reach of its widest part
constexpr double WIDE_NEAR_METERS = 2.0;   // the depth it draws between
constexpr double WIDE_FAR_METERS = 6'000.0;

/// How far behind the light's front a lamp is lit whole, as a share of the span it climbs: short, so that each part
/// strikes as the light reaches it.
constexpr float LAMP_RAMP_SHARE = 0.06f;
/// A part whose foot is within this of Command's is Command's own.
constexpr float LAMP_OWN_METERS = 0.5f;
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

/// A move as a hand on the camera makes it (D351), _share of the way through its time: its rate eased up over the first
/// _in of that time, held, and eased down over the last _out. With r the held rate, 1 / (1 - (_in + _out) / 2), the way
/// gone is r _in (x³ - x⁴ / 2) while it eases up, x the share of that ease, and the same from the end as it eases down.
[[nodiscard]] double Operated(double _share, double _in, double _out) noexcept
{
  const double t = std::clamp(_share, 0.0, 1.0);
  const double rate = 1.0 / (1.0 - (_in + _out) * 0.5);
  const auto eased = [](double _x) { return _x * _x * _x * (1.0 - _x * 0.5); };
  if (t < _in)
  {
    return rate * _in * eased(t / _in);
  }
  if (t > 1.0 - _out)
  {
    return 1.0 - rate * _out * eased((1.0 - t) / _out);
  }
  return rate * (t - _in * 0.5);
}

/// A turn as thrusters make it, _share of the way through its time: pushed at a constant rate of change for the first
/// _burst of that time, coasting at the rate that gave, 1 / (1 - _burst), and pushed against for the last _burst.
[[nodiscard]] double Thrusted(double _share, double _burst) noexcept
{
  const double t = std::clamp(_share, 0.0, 1.0);
  const double rate = 1.0 / (1.0 - _burst);
  if (t < _burst)
  {
    return rate * t * t / (2.0 * _burst);
  }
  if (t > 1.0 - _burst)
  {
    return 1.0 - rate * (1.0 - t) * (1.0 - t) / (2.0 * _burst);
  }
  return rate * (t - _burst * 0.5);
}

/// When the burn begins and cuts off, and the ship docks, into the approach.
constexpr std::int64_t BURN_FROM_MILLISECONDS = ARRIVAL_COAST_MILLISECONDS;
constexpr std::int64_t CUTOFF_MILLISECONDS = ARRIVAL_COAST_MILLISECONDS + ARRIVAL_BURN_MILLISECONDS;
constexpr std::int64_t DOCKS_MILLISECONDS = CUTOFF_MILLISECONDS + ARRIVAL_THRUSTERS_MILLISECONDS;

/// How far the ship has turned over, 0 to 1, _approachMilliseconds into the approach.
[[nodiscard]] float TurnShareAt(std::int64_t _approachMilliseconds) noexcept
{
  const std::int64_t turning = _approachMilliseconds - CUTOFF_MILLISECONDS;
  return static_cast<float>(
    Thrusted(static_cast<double>(turning) / static_cast<double>(ARRIVAL_TURN_MILLISECONDS),
             static_cast<double>(ARRIVAL_TURN_BURST_MILLISECONDS) / static_cast<double>(ARRIVAL_TURN_MILLISECONDS)));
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
  // A skipped approach is at the lock with its control standing from the moment it was skipped.
  return m_skippedAt.has_value() ? *m_skippedAt - ARRIVAL_CONTROL_AFTER_MILLISECONDS - ARRIVAL_CONTROL_FADE_MILLISECONDS
                                 : ApproachStart() + ARRIVAL_APPROACH_MILLISECONDS;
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
    if (ControlShare(_nowMilliseconds) < 1.0f)
    {
      m_controlAt = _nowMilliseconds;
    }
    break;
  case ArrivalPhase::Done:
    break;
  }
}

bool Arrival::BringUp(std::int64_t _nowMilliseconds) noexcept
{
  if (ControlShare(_nowMilliseconds) <= 0.0f)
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

float Arrival::ControlShare(std::int64_t _nowMilliseconds) const noexcept
{
  if (Phase(_nowMilliseconds) != ArrivalPhase::Docked)
  {
    return 0.0f;
  }
  if (m_controlAt.has_value() && _nowMilliseconds >= *m_controlAt)
  {
    return 1.0f;
  }
  return Clamp01(static_cast<double>(_nowMilliseconds - DockedAt() - ARRIVAL_CONTROL_AFTER_MILLISECONDS) /
                 static_cast<double>(ARRIVAL_CONTROL_FADE_MILLISECONDS));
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

std::int64_t Arrival::FilmMilliseconds(std::int64_t _nowMilliseconds) const noexcept
{
  if (m_skippedAt.has_value() && _nowMilliseconds >= *m_skippedAt)
  {
    return ARRIVAL_DARK_MILLISECONDS + ARRIVAL_APPROACH_MILLISECONDS;
  }
  return std::clamp<std::int64_t>(_nowMilliseconds - m_start, 0, ARRIVAL_DARK_MILLISECONDS + ARRIVAL_APPROACH_MILLISECONDS);
}

std::size_t Arrival::ShotIndex(std::int64_t _nowMilliseconds) const noexcept
{
  const std::int64_t film = FilmMilliseconds(_nowMilliseconds);
  std::size_t shot = 0;
  while (shot + 1 < ARRIVAL_SHOTS.size() && ARRIVAL_SHOTS[shot + 1].fromMilliseconds <= film)
  {
    ++shot;
  }
  return shot;
}

double Arrival::ShipOutMeters(std::int64_t _nowMilliseconds) const noexcept
{
  // The thrusters: braked at v / R to rest at the lock, s before it. The burn: braked at (v0 - v) / c to v at the cut-off,
  // r before it, where it is the thrusters' distance out, v R / 2. The coast: at v0 to where the burn begins, k before
  // it. All are reckoned from whole milliseconds.
  constexpr double THRUSTERS_SECONDS = static_cast<double>(ARRIVAL_THRUSTERS_MILLISECONDS) / 1000.0;
  constexpr double CUTOFF_OUT_METERS = ARRIVAL_CUTOFF_SPEED_METERS_PER_SECOND * THRUSTERS_SECONDS * 0.5;
  const std::int64_t approach = ApproachMilliseconds(_nowMilliseconds);
  if (approach >= CUTOFF_MILLISECONDS)
  {
    const double left = static_cast<double>(std::max<std::int64_t>(0, DOCKS_MILLISECONDS - approach)) / 1000.0;
    return ARRIVAL_CUTOFF_SPEED_METERS_PER_SECOND * left * left / (2.0 * THRUSTERS_SECONDS);
  }
  if (approach < BURN_FROM_MILLISECONDS)
  {
    return ARRIVAL_START_METERS + ARRIVAL_START_SPEED_METERS_PER_SECOND * static_cast<double>(BURN_FROM_MILLISECONDS - approach) / 1000.0;
  }
  const std::int64_t before = CUTOFF_MILLISECONDS - approach;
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
  const std::int64_t approach = ApproachMilliseconds(_nowMilliseconds);
  return approach >= BURN_FROM_MILLISECONDS && approach < CUTOFF_MILLISECONDS ? 1.0f : 0.0f;
}

float Arrival::ThrustShare(std::int64_t _nowMilliseconds) const noexcept
{
  if (m_skippedAt.has_value() || Phase(_nowMilliseconds) != ArrivalPhase::Approach)
  {
    return 0.0f;
  }
  const std::int64_t approach = ApproachMilliseconds(_nowMilliseconds);
  if (approach < CUTOFF_MILLISECONDS || approach >= DOCKS_MILLISECONDS)
  {
    return 0.0f;
  }
  // The two pushes of the turn: into it from the cut-off, and out of it at its end.
  const std::int64_t turning = approach - CUTOFF_MILLISECONDS;
  const bool pushing = turning < ARRIVAL_TURN_BURST_MILLISECONDS ||
                       (turning >= ARRIVAL_TURN_MILLISECONDS - ARRIVAL_TURN_BURST_MILLISECONDS && turning < ARRIVAL_TURN_MILLISECONDS);
  return pushing ? 1.0f : ARRIVAL_THRUSTERS_BRAKING_SHARE;
}

float Arrival::WarmingShare(std::int64_t _nowMilliseconds) const noexcept
{
  if (m_skippedAt.has_value() || ApproachMilliseconds(_nowMilliseconds) >= BURN_FROM_MILLISECONDS)
  {
    return 0.0f;
  }
  return static_cast<float>(CoreHeat(_nowMilliseconds));
}

double Arrival::VentShare(std::int64_t _nowMilliseconds) const noexcept
{
  if (m_skippedAt.has_value() || ApproachMilliseconds(_nowMilliseconds) < CUTOFF_MILLISECONDS)
  {
    return 0.0;
  }
  return CoreHeat(_nowMilliseconds);
}

bool Arrival::DockedOnCourse(std::int64_t _nowMilliseconds) const noexcept
{
  // At the lock from the thrusters' last moment, while the core cools there before the last cut, and on.
  return !m_skippedAt.has_value() && ApproachMilliseconds(_nowMilliseconds) >= DOCKS_MILLISECONDS;
}

double Arrival::CoreHeat(std::int64_t _nowMilliseconds) const noexcept
{
  // Before the burn, as long as it has yet to reach full temperature; after it, since the cut-off: through the thrusters'
  // turn, the rest at the lock, and on past the last cut. A skipped arrival lands where the course has the control
  // standing, 26.6 s after the cut-off, at the core's temperature there (D193).
  const std::int64_t approach = ApproachMilliseconds(_nowMilliseconds);
  std::int64_t off = std::max<std::int64_t>(0, BURN_FROM_MILLISECONDS - approach);
  if (approach >= CUTOFF_MILLISECONDS)
  {
    off = approach - CUTOFF_MILLISECONDS;
    const ArrivalPhase phase = Phase(_nowMilliseconds);
    if (phase != ArrivalPhase::Dark && phase != ArrivalPhase::Approach)
    {
      off += std::max<std::int64_t>(0, _nowMilliseconds - DockedAt());
    }
  }
  const double fallen = ARRIVAL_CORE_FALL_KELVIN_PER_SECOND * static_cast<double>(off) / 1000.0;
  return std::max(0.0, 1.0 - fallen / ARRIVAL_CORE_KELVIN);
}

float Arrival::LampAt(float _heightMeters, float _fromMeters, float _spanMeters, std::int64_t _nowMilliseconds) const noexcept
{
  const std::optional<std::int64_t> rising = RisingMilliseconds(_nowMilliseconds);
  if (!rising.has_value())
  {
    return 0.0f;
  }
  const float away = std::abs(_heightMeters - _fromMeters);
  if (away <= LAMP_OWN_METERS)
  {
    // Command's own, first: the ship at its lock is what the station wakes from.
    return SmoothStep(static_cast<float>(*rising) / static_cast<float>(ARRIVAL_FIRST_LIGHT_MILLISECONDS));
  }
  // The rest as the light reaches them, at a steady pace: it is power closing along the spire, not a camera's move.
  const float span = std::max(1.0f, _spanMeters);
  const float climbing = static_cast<float>(*rising - ARRIVAL_CLIMB_FROM_MILLISECONDS) / static_cast<float>(ARRIVAL_CLIMB_MILLISECONDS);
  const float behind = span * (1.0f + LAMP_RAMP_SHARE) * climbing - away;
  return SmoothStep(behind / (span * LAMP_RAMP_SHARE));
}

float Arrival::ClimbShare(std::int64_t _nowMilliseconds) const noexcept
{
  const std::optional<std::int64_t> rising = RisingMilliseconds(_nowMilliseconds);
  return rising.has_value()
           ? Clamp01(static_cast<double>(*rising) / static_cast<double>(ARRIVAL_CLIMB_FROM_MILLISECONDS + ARRIVAL_CLIMB_MILLISECONDS))
           : 0.0f;
}

float Arrival::WorkShare(std::size_t _work, std::int64_t _nowMilliseconds) const noexcept
{
  const std::optional<std::int64_t> rising = RisingMilliseconds(_nowMilliseconds);
  if (!rising.has_value())
  {
    return 0.0f;
  }
  const std::int64_t from = ARRIVAL_WORKS_MILLISECONDS + static_cast<std::int64_t>(_work) * ARRIVAL_WORK_AFTER_MILLISECONDS;
  return SmoothStep(Clamp01(static_cast<double>(*rising - from) / COME_ON_MILLISECONDS));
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
    return ControlShare(_nowMilliseconds) < 1.0f;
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
  const auto focal = [height](double _field) { return static_cast<float>(height * 0.5 / std::tan(_field * 0.5)); };
  m_focalPixels = focal(_view.fieldOfViewRadians);
  m_starFocalPixels = _view.widestFieldRadians > 0.0 ? focal(_view.widestFieldRadians) : m_focalPixels;
  const std::array<double, 3> target = {m_eye[0] + m_forward[0], m_eye[1] + m_forward[1], m_eye[2] + m_forward[2]};
  m_clip =
    NeuronClient::MeshLookAt(m_eye, target, {0.0, 1.0, 0.0}, _view.fieldOfViewRadians, width / height, _view.nearMeters, _view.farMeters);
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
  sky.starFocalPixels = m_starFocalPixels;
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

std::array<double, 3> ArrivalCoreFaceLight(double _kelvin) noexcept
{
  // The midpoint rule over two shares of the face's area, each even from 0 to 1: the square of the radius against the
  // rim's, and the square of the way from an assembly's middle to its edge, whose cube is that way's sixth power.
  constexpr int STEPS = 16;
  std::array<double, 3> sum = {};
  for (int rim = 0; rim < STEPS; ++rim)
  {
    const double toRim = 1.0 - ARRIVAL_CORE_RIM_COOLER * (rim + 0.5) / STEPS;
    for (int seam = 0; seam < STEPS; ++seam)
    {
      const double share = (seam + 0.5) / STEPS;
      const std::array<double, 3> body =
        NeuronClient::MeshGrayBody(_kelvin * toRim * (1.0 - ARRIVAL_CORE_SEAM_COOLER * share * share * share));
      for (std::size_t channel = 0; channel < sum.size(); ++channel)
      {
        sum[channel] += body[channel] / (STEPS * STEPS);
      }
    }
  }
  return sum;
}

std::optional<NeuronClient::MeshLight> ArrivalCoreLight(const MeshTransform& _exhaust, const NeuronClient::ModelPart& _face, double _kelvin,
                                                        const std::array<float, 4>& _starColor, bool _moves) noexcept
{
  const std::array<float, 3> middle = {0.5f * (_face.boundsMin[0] + _face.boundsMax[0]), 0.5f * (_face.boundsMin[1] + _face.boundsMax[1]),
                                       0.5f * (_face.boundsMin[2] + _face.boundsMax[2])};
  const double radius = 0.5 * (static_cast<double>(_face.boundsMax[0]) - static_cast<double>(_face.boundsMin[0]));
  const std::array<double, 3> body = ArrivalCoreFaceLight(_kelvin);
  NeuronClient::MeshLight light;
  light.position = NeuronClient::MeshPointAt(_exhaust, middle);
  // The exhaust's +Z, downstream, in the world: its rows' third column.
  light.direction = {_exhaust[2], _exhaust[6], _exhaust[10]};
  light.reachMeters = ARRIVAL_CORE_LIGHT_REACH_METERS;
  float brightest = 0.0f;
  for (std::size_t channel = 0; channel < light.color.size(); ++channel)
  {
    light.color[channel] = static_cast<float>(static_cast<double>(_starColor[channel]) * body[channel] * radius * radius);
    brightest = std::max(brightest, light.color[channel]);
  }
  if (brightest < ARRIVAL_CORE_LIGHT_LEAST)
  {
    return std::nullopt;
  }
  light.coneScale = 0.5f;
  light.coneOffset = 0.5f;
  light.flags = _moves ? NeuronClient::MESH_LIGHT_MOVES : 0u;
  return light;
}

namespace
{

[[nodiscard]] std::array<double, 3> Unit(const std::array<double, 3>& _v) noexcept
{
  const double length = std::max(1e-12, std::sqrt(Dot(_v, _v)));
  return {_v[0] / length, _v[1] / length, _v[2] / length};
}

/// The yaw and pitch that look along _direction.
void LookAlong(ArrivalView& _view, const std::array<double, 3>& _direction) noexcept
{
  const std::array<double, 3> along = Unit(_direction);
  _view.yawRadians = std::atan2(-along[0], -along[2]);
  _view.pitchRadians = std::asin(std::clamp(-along[1], -1.0, 1.0));
}

/// Hollin's direction from the station, opposite the star (D193).
[[nodiscard]] std::array<double, 3> HollinToward(double _turnRadians) noexcept
{
  const std::array<float, 3> sun = ArrivalSunToward(_turnRadians);
  return Unit({-static_cast<double>(sun[0]), -static_cast<double>(sun[1]), -static_cast<double>(sun[2])});
}

/// A direction at the yaw of _horizontal's and _elevationRadians above the level.
[[nodiscard]] std::array<double, 3> AtElevation(const std::array<double, 3>& _horizontal, double _elevationRadians) noexcept
{
  const std::array<double, 3> level = Unit({_horizontal[0], 0.0, _horizontal[2]});
  return {level[0] * std::cos(_elevationRadians), std::sin(_elevationRadians), level[2] * std::cos(_elevationRadians)};
}

/// How far a camera on the course must stand from the wreck for it to cross Hollin's disc, through the middle, in
/// ARRIVAL_WRECK_CROSSING_MILLISECONDS: the ship's speed across the line to Hollin over the rate that crossing asks.
[[nodiscard]] double WreckDistanceMeters(double _turnRadians) noexcept
{
  const std::array<double, 3> hollin = HollinToward(_turnRadians);
  const double along = Dot(hollin, LockFace(_turnRadians));
  const double across = ARRIVAL_START_SPEED_METERS_PER_SECOND * std::sqrt(std::max(0.0, 1.0 - along * along));
  const double rate = 2.0 * HollinAngularRadiusRadians() / (static_cast<double>(ARRIVAL_WRECK_CROSSING_MILLISECONDS) / 1000.0);
  return across / rate;
}

/// The vertical field of a shot's lens over a frame of _aspect.
[[nodiscard]] double FieldUpTheHeight(const ArrivalShot& _shot, double _aspect) noexcept
{
  const double field = _shot.fieldDegrees * PI / 180.0;
  if (_shot.fieldUpTheHeight || _aspect >= 1.0)
  {
    return field;
  }
  return 2.0 * std::atan(std::tan(field * 0.5) / std::max(0.1, _aspect));
}

} // namespace

std::array<double, 3> ArrivalWreckPlace(double _turnRadians, float _lockHeightMeters, const StationGeometry& _geometry) noexcept
{
  // Shot 3's camera rides above the course by what puts the wreck, seen on the line to Hollin, at the lock's height. It
  // is on that line at ARRIVAL_WRECK_CROSSES: there, the wreck is Hollin's direction's level part times the distance on
  // from the ship.
  Arrival arrival(0);
  const double out = arrival.ShipOutMeters(ARRIVAL_WRECK_CROSSES_MILLISECONDS);
  const std::array<double, 3> dock = ArrivalDockPoint(_turnRadians, _lockHeightMeters, _geometry);
  const std::array<double, 3> face = LockFace(_turnRadians);
  const std::array<double, 3> hollin = HollinToward(_turnRadians);
  const double distance = WreckDistanceMeters(_turnRadians);
  return {dock[0] + face[0] * out + hollin[0] * distance, dock[1], dock[2] + face[2] * out + hollin[2] * distance};
}

MeshTransform ArrivalWreckPose(double _turnRadians, float _lockHeightMeters, const StationGeometry& _geometry,
                               std::int64_t _milliseconds) noexcept
{
  // A turn a minute about an axis tipped from the hull's own: slow, and enough to be seen to turn as it crosses (D351).
  constexpr double TUMBLE_MILLISECONDS = 60'000.0;
  constexpr float TIP_RADIANS = 0.6f;
  const double tumble = 2.0 * PI * std::fmod(static_cast<double>(_milliseconds), TUMBLE_MILLISECONDS) / TUMBLE_MILLISECONDS;
  const std::array<double, 3> place = ArrivalWreckPlace(_turnRadians, _lockHeightMeters, _geometry);
  const MeshTransform turned = NeuronClient::MeshThen(NeuronClient::MeshTurned(MeshAxis::X, static_cast<float>(tumble)),
                                                      NeuronClient::MeshTurned(MeshAxis::Z, TIP_RADIANS));
  return NeuronClient::MeshThen(
    turned, NeuronClient::MeshMoved(static_cast<float>(place[0]), static_cast<float>(place[1]), static_cast<float>(place[2])));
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
  const std::array<double, 3> dock = ArrivalDockPoint(_turnRadians, lockHeight, _plan.geometry);
  const std::array<double, 3> hollin = HollinToward(_turnRadians);
  const auto at = [&](const std::array<double, 3>& _from, double _out, double _side, double _up)
  {
    return std::array<double, 3>{_from[0] + face[0] * _out + right[0] * _side, _from[1] + _up,
                                 _from[2] + face[2] * _out + right[2] * _side};
  };
  const auto shipAt = [&](std::int64_t _at) { return at(dock, _arrival.ShipOutMeters(_at), 0.0, 0.0); };

  // The shot that runs (D330): a camera of its own, cut to from the last with nothing between, the whole station's the
  // last (D351).
  const std::size_t index = _arrival.ShotIndex(_nowMilliseconds);
  const ArrivalShot& shot = ARRIVAL_SHOTS[index];
  const std::int64_t film = _arrival.FilmMilliseconds(_nowMilliseconds);
  const std::int64_t shotEnds = index + 1 < ARRIVAL_SHOTS.size() ? ARRIVAL_SHOTS[index + 1].fromMilliseconds
                                                                 : ARRIVAL_DARK_MILLISECONDS + ARRIVAL_APPROACH_MILLISECONDS;
  const std::array<double, 3> ship = shipAt(_nowMilliseconds);
  // How far through its move the shot's camera is (D354). The last shot has no move, and does not read it.
  const double moved =
    Operated(static_cast<double>(film - shot.fromMilliseconds - MOVE_FROM_MILLISECONDS) /
               static_cast<double>(shotEnds - shot.fromMilliseconds - MOVE_FROM_MILLISECONDS - MOVE_BEFORE_END_MILLISECONDS),
             MOVE_EASES_IN, MOVE_EASES_OUT);
  ArrivalView view;
  view.fieldOfViewRadians = FieldUpTheHeight(shot, _aspect);
  view.nearMeters = 10.0;
  view.farMeters = FILM_FAR_METERS;
  switch (shot.kind)
  {
  case ArrivalShotKind::Stars:
    // Beside the ship, up and away from the star, Hollin and the ice: the stars alone, turning slowly as the camera pans.
    view.eye = ship;
    LookAlong(view, {-0.2 * right[0] + 0.4 * face[0], 0.9, -0.2 * right[2] + 0.4 * face[2]});
    view.yawRadians += STARS_PAN_RADIANS * (moved - 0.5);
    break;
  case ArrivalShotKind::HollinOverNose:
  {
    // Back from the nose on the line that puts it under Hollin, riding with the ship and closing on it; the star behind
    // the camera.
    const std::array<double, 3> nose = at(ship, SEAT_SHIP_NOSE_METERS, 0.0, 0.0);
    const double hollinElevation = std::asin(hollin[1]);
    const std::array<double, 3> toNose = AtElevation(hollin, hollinElevation - NOSE_BELOW_HOLLIN_RADIANS);
    const double back = OVER_NOSE_FROM_METERS + (OVER_NOSE_METERS - OVER_NOSE_FROM_METERS) * moved;
    view.eye = {nose[0] - toNose[0] * back, nose[1] - toNose[1] * back, nose[2] - toNose[2] * back};
    const double tilt =
      Operated(static_cast<double>(film - shot.fromMilliseconds - TILT_FROM_MILLISECONDS) /
                 static_cast<double>(shotEnds - shot.fromMilliseconds - TILT_FROM_MILLISECONDS - TILT_BEFORE_END_MILLISECONDS),
               TILT_EASES_IN, TILT_EASES_OUT);
    const double from = hollinElevation - NOSE_BELOW_HOLLIN_RADIANS * 0.5;
    const double to = -HorizonDepressionRadians() + LIMB_END_RADIANS;
    LookAlong(view, AtElevation(hollin, from + (to - from) * tilt));
    view.nearMeters = 20.0;
    break;
  }
  case ArrivalShotKind::HollinCrossing:
  {
    // Above the course by what puts the wreck at the lock's height, moving with the ship: its motion carries the wreck
    // across Hollin's face, while the lens closes on the two.
    const double distance = WreckDistanceMeters(_turnRadians);
    view.eye = at(ship, 0.0, 0.0, -hollin[1] * distance);
    LookAlong(view, AtElevation(hollin, std::asin(hollin[1]) + CROSSING_HOLLIN_LOW_RADIANS));
    // Fix the stars at the opening angle. Only their projection changes as the lens closes.
    const double tangent = std::tan(view.fieldOfViewRadians * 0.5);
    view.widestFieldRadians = 2.0 * std::atan(tangent * CROSSING_OPENS_WIDER);
    view.fieldOfViewRadians = 2.0 * std::atan(tangent * (CROSSING_OPENS_WIDER + (1.0 - CROSSING_OPENS_WIDER) * moved));
    view.nearMeters = 20.0;
    break;
  }
  case ArrivalShotKind::StationAhead:
  {
    // Behind the ship on a course of its own, falling back from it and drawing aside, and looking between it and the
    // station ahead: nearer the ship at first, nearer the station at the last.
    const double back = AHEAD_BACK_FROM_METERS + (AHEAD_BACK_UNTIL_METERS - AHEAD_BACK_FROM_METERS) * moved;
    const double side = AHEAD_SIDE_FROM_METERS + (AHEAD_SIDE_UNTIL_METERS - AHEAD_SIDE_FROM_METERS) * moved;
    const double up = AHEAD_UP_FROM_METERS + (AHEAD_UP_UNTIL_METERS - AHEAD_UP_FROM_METERS) * moved;
    view.eye = _aspect >= 1.0 ? at(ship, back, side, 0.0) : at(ship, back, 0.0, up);
    const std::array<double, 3> toShip = Unit({ship[0] - view.eye[0], ship[1] - view.eye[1], ship[2] - view.eye[2]});
    const std::array<double, 3> toStation =
      Unit({-view.eye[0], static_cast<double>(_plan.heightMeters) * AHEAD_AIM_SHARE - view.eye[1], -view.eye[2]});
    const double weight = AHEAD_SHIP_WEIGHT_FROM + (AHEAD_SHIP_WEIGHT_UNTIL - AHEAD_SHIP_WEIGHT_FROM) * moved;
    LookAlong(view, {toShip[0] * weight + toStation[0], toShip[1] * weight + toStation[1], toShip[2] * weight + toStation[2]});
    view.nearMeters = 20.0;
    break;
  }
  case ArrivalShotKind::EmptyLock:
  {
    // Track along the sunward side of Command. End on the empty collar, centred like the next shot's throat.
    view.eye = at(dock, 95.0 - 30.0 * moved, -125.0 + 35.0 * moved, 16.0 - 14.0 * moved);
    const std::array<double, 3> collar = at(dock, -static_cast<double>(SEAT_SHIP_OUT_METERS), 0.0, 0.0);
    LookAlong(view, {collar[0] - view.eye[0], collar[1] - view.eye[1], collar[2] - view.eye[2]});
    view.nearMeters = 5.0;
    break;
  }
  case ArrivalShotKind::BehindCommand:
  {
    const WatchMount& mount = BEHIND_COMMAND;
    const double lockOut = -static_cast<double>(SEAT_SHIP_OUT_METERS); // the lock's face, from the dock point
    view.eye = at(dock, lockOut + mount.outMeters, mount.sideMeters, mount.upMeters);
    // The lens: long as the shot opens, widened at a steady rate of magnification to the shot's own.
    // The long lens sees a smaller patch of the same sky revealed by the wide lens.
    view.widestFieldRadians = view.fieldOfViewRadians;
    const double wideHalf = view.fieldOfViewRadians * 0.5;
    // Long enough, on a frame wider than 16:9, that the ship stands in the middle of it with the wreck out of it.
    const double openHalf =
      std::min({WATCH_OPENS_RADIANS * 0.5, wideHalf, std::atan(std::tan(WATCH_CLEAR_RADIANS) / std::max(0.1, _aspect))});
    const double widened = Operated(static_cast<double>(film - shot.fromMilliseconds - WATCH_WIDENS_FROM_MILLISECONDS) /
                                      static_cast<double>(WATCH_WIDENS_UNTIL_MILLISECONDS - WATCH_WIDENS_FROM_MILLISECONDS),
                                    WATCH_EASES_IN, WATCH_EASES_OUT);
    const double halfHeight = std::atan(std::tan(openHalf) * std::pow(std::tan(wideHalf) / std::tan(openHalf), widened));
    const double halfWidth = std::atan(std::max(0.1, _aspect) * std::tan(halfHeight));
    view.fieldOfViewRadians = 2.0 * halfHeight;
    // It looks where the ship was a moment ago: on the ship itself at the cut, and behind it by the whole of the lag once
    // the lens is wide.
    const std::array<double, 3> followed =
      shipAt(_nowMilliseconds - static_cast<std::int64_t>(std::llround(static_cast<double>(WATCH_LAG_MILLISECONDS) * widened)));
    const std::array<double, 3> toShip = {followed[0] - view.eye[0], followed[1] - view.eye[1], followed[2] - view.eye[2]};
    // Forward is (-sin yaw, -sin pitch, -cos yaw cos pitch). Turned right by a, the ship stands a to the left; looking down
    // by b more, it stands b higher.
    const double up =
      wideHalf > openHalf ? mount.shipUp * wideHalf * (halfHeight - openHalf) / (wideHalf - openHalf) : mount.shipUp * wideHalf;
    view.yawRadians = std::atan2(-toShip[0], -toShip[2]) - std::max(0.0, halfWidth - WATCH_CLEAR_RADIANS);
    view.pitchRadians = std::atan2(-toShip[1], std::sqrt(toShip[0] * toShip[0] + toShip[2] * toShip[2])) + up;
    break;
  }
  case ArrivalShotKind::Side:
  {
    // To the side the star lights, level with a point between Command and the ship: closing on it and going round it
    // until the ship has docked, and leaning toward the ship as it comes in.
    const double closed =
      Operated(static_cast<double>(film - shot.fromMilliseconds - MOVE_FROM_MILLISECONDS) /
                 static_cast<double>(ARRIVAL_DARK_MILLISECONDS + DOCKS_MILLISECONDS + SIDE_SETTLED_AFTER_DOCKING_MILLISECONDS -
                                     shot.fromMilliseconds - MOVE_FROM_MILLISECONDS),
               MOVE_EASES_IN, MOVE_EASES_OUT);
    const std::array<double, 3> aim = at(dock, SIDE_AIM_OUT_METERS, 0.0, SIDE_AIM_UP_METERS);
    const double away = SIDE_FROM_METERS + (SIDE_METERS - SIDE_FROM_METERS) * closed;
    const double bearing = SIDE_BEARING_FROM_RADIANS + (SIDE_BEARING_UNTIL_RADIANS - SIDE_BEARING_FROM_RADIANS) * closed;
    view.eye = at(aim, away * std::sin(bearing), -away * std::cos(bearing), 0.0);
    const std::array<double, 3> leaned =
      at(aim, SIDE_LEAN_SHARE * _arrival.ShipOutMeters(_nowMilliseconds - SIDE_LEAN_LAG_MILLISECONDS), 0.0, 0.0);
    LookAlong(view, {leaned[0] - view.eye[0], leaned[1] - view.eye[1], leaned[2] - view.eye[2]});
    view.nearMeters = 20.0;
    break;
  }
  case ArrivalShotKind::IntoTheBell:
  case ArrivalShotKind::UpTheBell:
  {
    // Ahead of the coasting ship and riding with it, or below the docked ship: off the engine's axis, looking up the bell
    // at the throat. It closes on the bell and goes farther off its axis as the core warms, and draws back the same way
    // as it cools.
    const bool warming = shot.kind == ArrivalShotKind::IntoTheBell;
    const double closer = warming ? moved : 1.0 - moved;
    const double meters = BELL_FAR_METERS + (BELL_NEAR_METERS - BELL_FAR_METERS) * closer;
    const double offAxis = BELL_FAR_OFF_AXIS_RADIANS + (BELL_NEAR_OFF_AXIS_RADIANS - BELL_FAR_OFF_AXIS_RADIANS) * closer;
    const std::array<double, 3> aside = warming ? std::array<double, 3>{0.0, 1.0, 0.0} : face;
    const MeshTransform exhaust = ArrivalExhaustPose(_arrival, _turnRadians, lockHeight, _plan.geometry, _nowMilliseconds);
    const std::array<double, 3> exit = {exhaust[3], exhaust[7], exhaust[11]};
    const std::array<double, 3> axis = Unit({-exhaust[2], -exhaust[6], -exhaust[10]}); // up the bell: the part's -Z
    const std::array<double, 3> throat = {exit[0] + axis[0] * THROAT_IN_BELL_METERS, exit[1] + axis[1] * THROAT_IN_BELL_METERS,
                                          exit[2] + axis[2] * THROAT_IN_BELL_METERS};
    const double c = std::cos(offAxis);
    const double s = std::sin(offAxis);
    view.eye = {exit[0] + (-axis[0] * c + aside[0] * s) * meters, exit[1] + (-axis[1] * c + aside[1] * s) * meters,
                exit[2] + (-axis[2] * c + aside[2] * s) * meters};
    LookAlong(view, {throat[0] - view.eye[0], throat[1] - view.eye[1], throat[2] - view.eye[2]});
    view.nearMeters = 2.0;
    break;
  }
  case ArrivalShotKind::WholeStation:
  {
    // The whole station, its middle in the middle of the view and the limb across the view's foot, as the base screen
    // stands at rest: the film's last cut is to where the player takes over, and nothing moves there until they do.
    const double height = std::max(1.0, static_cast<double>(_plan.heightMeters));
    const double perMeter = 2.0 * std::tan(view.fieldOfViewRadians * 0.5);
    const double distance =
      std::max(height * WIDE_HEIGHT_MARGIN / perMeter, reach * WIDE_WIDTH_MARGIN / (perMeter * std::max(0.1, _aspect)));
    view.yawRadians = _turnRadians;
    view.pitchRadians = HorizonDepressionRadians() - view.fieldOfViewRadians * (0.5 - WIDE_LIMB_SHARE);
    const std::array<double, 3> forward = Forward(view.yawRadians, view.pitchRadians);
    view.eye = {-forward[0] * distance, height * 0.5 - forward[1] * distance, -forward[2] * distance};
    view.nearMeters = WIDE_NEAR_METERS;
    view.farMeters = WIDE_FAR_METERS;
    break;
  }
  }
  view.yawRadians += _lookYawRadians;
  view.pitchRadians += _lookPitchRadians;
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

ArrivalPremiseVoice ArrivalPremiseVoiceAt(const Arrival& _arrival, std::int64_t _nowMilliseconds) noexcept
{
  const std::int64_t film = _arrival.FilmMilliseconds(_nowMilliseconds);
  const ArrivalCue cue = ArrivalCueAt(film);
  if (cue.line == 0 || film >= cue.FadeFrom())
  {
    return {};
  }
  return {cue.line};
}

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
  hearing.warming = _arrival.WarmingShare(_nowMilliseconds);
  // The velocity is measured over a span that lies wholly within the approach, so that the black, where the ship is held
  // at its start, hears the approach's first moment.
  const std::int64_t middle = std::max(_nowMilliseconds, _arrival.ApproachStartMilliseconds() + HEARING_HALF_SPAN_MILLISECONDS);
  const std::int64_t before = middle - HEARING_HALF_SPAN_MILLISECONDS;
  const std::int64_t after = middle + HEARING_HALF_SPAN_MILLISECONDS;
  hearing.engineVelocity = VelocityOf(engineAt(before), engineAt(after));

  // After the cut-off: the thrusters at the belly, the vents at the beam's edges aft, and the lock (D329).
  const auto shipAt = [&](std::int64_t _at, float _x, float _y, float _z)
  {
    return PlaceOf(NeuronClient::MeshThen(NeuronClient::MeshMoved(_x, _y, _z),
                                          ArrivalShipPose(_arrival, _turnRadians, _lockHeightMeters, _plan.geometry, _at)));
  };
  hearing.thrusters = shipAt(_nowMilliseconds, 0.0f, -SEAT_SHIP_THRUSTERS_BELOW_METERS, 0.0f);
  hearing.thrustersVelocity =
    VelocityOf(shipAt(before, 0.0f, -SEAT_SHIP_THRUSTERS_BELOW_METERS, 0.0f), shipAt(after, 0.0f, -SEAT_SHIP_THRUSTERS_BELOW_METERS, 0.0f));
  hearing.thrust = _arrival.ThrustShare(_nowMilliseconds);
  hearing.vents = {shipAt(_nowMilliseconds, -SEAT_SHIP_VENT_ACROSS_METERS, 0.0f, SEAT_SHIP_VENT_AFT_METERS),
                   shipAt(_nowMilliseconds, SEAT_SHIP_VENT_ACROSS_METERS, 0.0f, SEAT_SHIP_VENT_AFT_METERS)};
  hearing.ventsVelocity =
    VelocityOf(shipAt(before, 0.0f, 0.0f, SEAT_SHIP_VENT_AFT_METERS), shipAt(after, 0.0f, 0.0f, SEAT_SHIP_VENT_AFT_METERS));
  const double heat = _arrival.VentShare(_nowMilliseconds);
  hearing.vent = static_cast<float>(heat);
  // The heat falls in a straight line, so the time left is the heat left at its rate.
  hearing.ventColdInMilliseconds =
    static_cast<std::int64_t>(std::llround(heat * ARRIVAL_CORE_KELVIN / ARRIVAL_CORE_FALL_KELVIN_PER_SECOND * 1000.0));
  hearing.lock = ArrivalDockPoint(_turnRadians, _lockHeightMeters, _plan.geometry);
  hearing.docked = _arrival.DockedOnCourse(_nowMilliseconds);
  if (const std::int64_t film = _arrival.FilmMilliseconds(_nowMilliseconds); film < ARRIVAL_SHOTS.back().fromMilliseconds)
  {
    hearing.filmMilliseconds = film;
  }
  hearing.premise = ArrivalPremiseVoiceAt(_arrival, _nowMilliseconds);
  hearing.charter = _arrival.ControlShare(_nowMilliseconds) > 0.0f || _arrival.RisingMilliseconds(_nowMilliseconds).has_value();
  return hearing;
}

} // namespace GameApp
