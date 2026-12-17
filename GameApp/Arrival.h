#pragma once

#include "BaseStation.h"
#include "DrawList.h"
#include "Geometry.h"
#include "MeshView.h"

#include <array>
#include <cstdint>
#include <optional>

namespace GameApp
{

// The arrival (D298, Design/3DPlan.md section 5): at the first launch of a new run, before the run begins, the player's
// small ship closes on the dark station, docks at Command's lock, and the player brings the station up. This is its
// course in time and space, with no drawing in it; ArrivalScreen draws it. It is the client's alone: nothing of it is
// saved, logged or sent (ADR-073).

/// Where the arrival stands.
enum class ArrivalPhase : std::uint8_t
{
  Dark,     // black, then the stars, the limb and the premise come up
  Approach, // the ship flies itself to the lock
  Docked,   // at the lock, the camera drawn back to the whole station: one control, waiting for the player
  Rising,   // the station brought up: the light climbs; the run has begun
  Done      // the light is up: the base screen takes over
};

/// How long the screen stays black before the stars come up.
inline constexpr std::int64_t ARRIVAL_DARK_MILLISECONDS = 1'200;
/// How long the stars, the limb and the premise take to come up out of the black.
inline constexpr std::int64_t ARRIVAL_FADE_MILLISECONDS = 2'500;
/// How long the premise stands before a look round may move it aside: its 29 words at some 230 a minute, from when the
/// stars begin to come up.
inline constexpr std::int64_t ARRIVAL_PREMISE_READING_MILLISECONDS = 8'000;
/// How far the player looks round, about the vertical or up and down, before the premise has faded from it whole.
inline constexpr double ARRIVAL_PREMISE_ASIDE_RADIANS = 0.35;
/// How long the ship takes from the start of its approach to the lock: its main engine's burn, then its thrusters' (D327);
/// with the black, about twenty seconds.
inline constexpr std::int64_t ARRIVAL_APPROACH_MILLISECONDS = 20'000;
/// The course (D327, ADR-073 amended for C-36), every figure exact in binary. The main engine brakes the ship, tail first,
/// from ARRIVAL_START_SPEED at 10 m/s², about 1 g, what a small ship's engine gives, for ARRIVAL_BURN_MILLISECONDS, and
/// cuts off at ARRIVAL_CUTOFF_SPEED, 25.625 m out. The thrusters then brake it at 0.5125 m/s² to rest at the lock over
/// the rest of the approach: they turn it over in its first ARRIVAL_TURN_MILLISECONDS, far enough out that its tail
/// never comes nearer Command's face than it lies when docked, then bring it in belly first. It starts 576.875 m out.
inline constexpr double ARRIVAL_START_METERS = 576.875;
inline constexpr double ARRIVAL_START_SPEED_METERS_PER_SECOND = 105.125;
inline constexpr std::int64_t ARRIVAL_BURN_MILLISECONDS = 10'000;
inline constexpr double ARRIVAL_CUTOFF_SPEED_METERS_PER_SECOND = 5.125;
/// For how long after the cut-off the thrusters turn the ship from flying tail first, its engine braking it, to nose up
/// the spire and belly to the lock (Tools/StationModels/README.md section 4).
inline constexpr std::int64_t ARRIVAL_TURN_MILLISECONDS = 6'000;
/// The ship's main engine (C-36, D193): where its bell's exit stands along the hull's +Z, its tail, as
/// Tools/StationModels/MakeExhaust.py measures it from SeatShip.glb. The engine's hot face (StationPart::Exhaust), the
/// core seen through the throat, is placed from there.
inline constexpr float SEAT_SHIP_NOZZLE_EXIT_METERS = 15.0f;
/// The engine's core (C-36): nuclear thermal, burning hydrogen, at 2,700 K at full power (NASA NTRS 20190002787). At the
/// cut-off its power is brought down and its exit temperature with it, no faster than the fuel's thermal stresses allow,
/// about 83 K/s on NERVA's designs (its startup and shutdown transients), while the hydrogen flow carries the decay heat
/// away.
inline constexpr double ARRIVAL_CORE_KELVIN = 2'700.0;
inline constexpr double ARRIVAL_CORE_FALL_KELVIN_PER_SECOND = 83.0;
/// When the camera, watching from behind the station while the ship is far, moves round to beside Command's lock (C-36):
/// before the ship comes so near that the station would hide it, and the premise fades as it begins to.
inline constexpr std::int64_t ARRIVAL_CAMERA_MOVE_FROM_MILLISECONDS = 8'300;
inline constexpr std::int64_t ARRIVAL_CAMERA_MOVE_UNTIL_MILLISECONDS = 10'500;
/// How long the camera takes to draw back from the ship to the whole station once it is docked.
inline constexpr std::int64_t ARRIVAL_DRAW_BACK_MILLISECONDS = 2'500;
/// How long the light takes to climb from Command to the keel and the head of the spire.
inline constexpr std::int64_t ARRIVAL_CLIMB_MILLISECONDS = 2'600;
/// When the two works on the ice come on, and when the free collars show their outlines, after the station is brought
/// up; and when the light is all up and the base screen takes over.
inline constexpr std::int64_t ARRIVAL_WORKS_MILLISECONDS = 2'800;
inline constexpr std::int64_t ARRIVAL_COLLARS_MILLISECONDS = 3'300;
inline constexpr std::int64_t ARRIVAL_RISE_MILLISECONDS = 4'400;
/// The dip through black between the arrival and the base screen: the arrival's last frames fade to it, and the base
/// screen's first come up from it, each over this.
inline constexpr std::int64_t ARRIVAL_HANDOFF_MILLISECONDS = 350;

/// The direction the star stands in, from the station, in the station's world (+Y up the spire, away from Cradle) with
/// the station unturned, its lock facing +Z: ahead of the camera as the ship comes in, 20 degrees above the level and to
/// the left, so that the station is lit from behind and is a dark shape against the stars (Design/3DPlan.md section 3).
/// It is a moment of the orbit's: the station passes into the moon's shadow and out again, and the arrival is on the day
/// side. ArrivalSunToward turns it with the station.
inline constexpr std::array<float, 3> ARRIVAL_SUN_TOWARD = {-0.43f, 0.34f, -0.84f};
[[nodiscard]] std::array<float, 3> ArrivalSunToward(double _turnRadians) noexcept;

/// Hollin seen from Cradle (D193): 78,600 km across its radius at 2,000,000 km, 2.25 degrees, opposite the star, since
/// the run starts with Cradle in conjunction on Hollin's sunward side (MOONS_START_PHASE_DEGREES): full, and behind the
/// player as the ship comes in. The free look finds it.
[[nodiscard]] double HollinAngularRadiusRadians() noexcept;

/// The arrival's course on the monotonic clock, in milliseconds. It reads no clock: each call is told the time.
class Arrival
{
public:
  /// The arrival began at _startMilliseconds.
  explicit Arrival(std::int64_t _startMilliseconds) noexcept
    : m_start(_startMilliseconds)
  {
  }

  [[nodiscard]] ArrivalPhase Phase(std::int64_t _nowMilliseconds) const noexcept;

  /// The player skipped what runs: the black and the approach go straight to the ship at the lock, its camera drawn
  /// back; the climb of the light goes straight to its end. Nothing while docked or done.
  void Skip(std::int64_t _nowMilliseconds) noexcept;
  /// Land a moving camera at rest, including a pullback already under way. Never start the run.
  void Settle(std::int64_t _nowMilliseconds) noexcept;
  /// The player brought the station up. True when it was waiting at the lock to be, and the run begins now (D298);
  /// false at any other moment, when it changes nothing.
  bool BringUp(std::int64_t _nowMilliseconds) noexcept;

  /// How far into the approach the arrival is, from 0 at its start to ARRIVAL_APPROACH_MILLISECONDS at the lock.
  [[nodiscard]] std::int64_t ApproachMilliseconds(std::int64_t _nowMilliseconds) const noexcept;
  /// When the approach begins, on the clock: after the black, or earlier by however much was skipped.
  [[nodiscard]] std::int64_t ApproachStartMilliseconds() const noexcept
  {
    return ApproachStart();
  }
  /// How far the stars, the limb and the premise have come up out of the black, 0 to 1.
  [[nodiscard]] float SkyShare(std::int64_t _nowMilliseconds) const noexcept;
  /// How far the camera has drawn back from the ship to the whole station, 0 to 1, eased.
  [[nodiscard]] float DrawBackShare(std::int64_t _nowMilliseconds) const noexcept;
  /// How long ago the station was brought up; nothing before.
  [[nodiscard]] std::optional<std::int64_t> RisingMilliseconds(std::int64_t _nowMilliseconds) const noexcept;

  /// How far the ship's centre stands out from where it docks, along the lock's face: ARRIVAL_START_METERS at the start,
  /// 0 at the lock, at rest (D327). With v the cut-off speed, R the thrusters' time and s what is left of it, ShipOut =
  /// v s² / 2R after the cut-off; and with r the burn's time left, d = v R / 2 + r (v + 10 m/s² r / 2) before it.
  [[nodiscard]] double ShipOutMeters(std::int64_t _nowMilliseconds) const noexcept;
  /// How far the ship has turned from flying tail first to its pose at the lock, 0 to 1, eased.
  [[nodiscard]] float ShipTurnShare(std::int64_t _nowMilliseconds) const noexcept;
  /// How hard the main engine burns, 0 or 1 (C-36, D327): 1 while it brakes the ship tail first, from the start to the
  /// cut-off; 0 from the cut-off, while the thrusters turn the ship over, at the lock, or skipped there.
  [[nodiscard]] float BurnShare(std::int64_t _nowMilliseconds) const noexcept;
  /// The core's exit temperature against ARRIVAL_CORE_KELVIN (C-36): 1 until the cut-off, then falling at
  /// ARRIVAL_CORE_FALL_KELVIN_PER_SECOND, through the turn and on at the lock, to nothing.
  [[nodiscard]] double CoreHeat(std::int64_t _nowMilliseconds) const noexcept;

  /// How far a lamp _heightMeters up the spire is lit, 0 to 1, when the light started at _fromMeters, Command's lock,
  /// and climbs both ways at the pace that takes it over _spanMeters in ARRIVAL_CLIMB_MILLISECONDS. Dark before the
  /// station is brought up.
  [[nodiscard]] float LampAt(float _heightMeters, float _fromMeters, float _spanMeters, std::int64_t _nowMilliseconds) const noexcept;
  /// How far the works on the ice and the collars' outlines have come on, 0 to 1.
  [[nodiscard]] float WorksShare(std::int64_t _nowMilliseconds) const noexcept;
  [[nodiscard]] float CollarsShare(std::int64_t _nowMilliseconds) const noexcept;
  /// How far toward black the frame is for the handoff to the base screen, 0 to 1: the arrival's last frames, and
  /// once done, the base screen's first.
  [[nodiscard]] float HandoffShade(std::int64_t _nowMilliseconds) const noexcept;
  /// Whether the base screen has come up whole from the dip through black: the arrival has nothing left to draw.
  [[nodiscard]] bool Over(std::int64_t _nowMilliseconds) const noexcept;

  /// Whether anything moves on its own at _nowMilliseconds: the arrival then draws at the display's pace (ADR-072,
  /// D306), and stops when it rests at the lock waiting for the player.
  [[nodiscard]] bool Moving(std::int64_t _nowMilliseconds) const noexcept;

private:
  /// When the approach begins, on the clock: after the black, or earlier by however much was skipped.
  [[nodiscard]] std::int64_t ApproachStart() const noexcept;
  /// When the ship reached the lock.
  [[nodiscard]] std::int64_t DockedAt() const noexcept;

  std::int64_t m_start = 0;
  std::optional<std::int64_t> m_skippedAt;    // the approach skipped: the ship at the lock from then
  std::optional<std::int64_t> m_broughtUpAt;  // the station brought up: the run begins
  std::optional<std::int64_t> m_climbSkipped; // the climb skipped: the light all up from then
};

/// A camera of the arrival's: where it stands, which way it looks, and how wide it sees, over the whole frame.
struct ArrivalView
{
  std::array<double, 3> eye = {0.0, 0.0, 0.0};
  double yawRadians = 0.0;   // about +Y, from looking along -Z, counter-clockwise seen from above
  double pitchRadians = 0.0; // down from the level
  double fieldOfViewRadians = 0.6;
};

/// The arrival's camera on a frame (ADR-072): the clip transform the mesh pass draws with, where a point of the world is
/// drawn, the sky laid on it (D307), and where Cradle's horizon crosses the screen.
class ArrivalCamera
{
public:
  ArrivalCamera(const ArrivalView& _view, const NeuronClient::Rect& _frame) noexcept;

  [[nodiscard]] const NeuronClient::ClipTransform& Clip() const noexcept
  {
    return m_clip;
  }
  /// Where the world point _point is drawn, in the frame's pixels; nothing while it is behind the camera.
  [[nodiscard]] std::optional<NeuronClient::Point> ScreenAt(const std::array<double, 3>& _point) const noexcept;
  /// Where a direction of the sky is drawn; nothing while it is behind the camera.
  [[nodiscard]] std::optional<NeuronClient::Point> SkyAt(const std::array<float, 3>& _direction) const noexcept;
  /// A direction of the world as the view sees it: right, up and toward the viewer, unit length.
  [[nodiscard]] std::array<float, 3> Seen(const std::array<float, 3>& _world) const noexcept;
  /// The sky laid on this camera (D307), at full brightness: the caller dims it.
  [[nodiscard]] StationSky Sky() const noexcept;
  /// Cradle below as this camera sees it from the orbit, for its ground lit from its own normal (ADR-041).
  [[nodiscard]] NeuronClient::NearBodyView NearBody() const noexcept;
  /// How many pixels of the screen a radian is at the middle of the view.
  [[nodiscard]] float FocalPixels() const noexcept
  {
    return m_focalPixels;
  }
  [[nodiscard]] const std::array<double, 3>& Eye() const noexcept
  {
    return m_eye;
  }
  /// Which way the camera looks, and its up, square to it: unit length, in the world.
  [[nodiscard]] const std::array<double, 3>& ForwardAxis() const noexcept
  {
    return m_forward;
  }
  [[nodiscard]] const std::array<double, 3>& UpAxis() const noexcept
  {
    return m_up;
  }
  /// Where the horizon of a body of _radiusMeters, its centre _belowMeters straight down from the camera, crosses the
  /// screen's column _x, in the frame's pixels: the upper edge of its disc. Nothing where the column misses the body.
  [[nodiscard]] std::optional<float> HorizonAt(float _x, double _radiusMeters, double _belowMeters) const noexcept;

private:
  NeuronClient::ClipTransform m_clip = {};
  std::array<double, 3> m_eye = {0.0, 0.0, 0.0};
  std::array<double, 3> m_forward = {0.0, 0.0, -1.0};
  std::array<double, 3> m_right = {1.0, 0.0, 0.0};
  std::array<double, 3> m_up = {0.0, 1.0, 0.0};
  NeuronClient::Point m_middle;
  float m_focalPixels = 1.0f;
};

/// The pose of the seat's ship (D302: "it is the small ship of the arrival") on the arrival's course: where its part
/// stands in the world, about the station turned _turnRadians, with Command's lock _lockHeightMeters up the spire and
/// _geometry.lock out from its axis.
[[nodiscard]] NeuronClient::MeshTransform ArrivalShipPose(const Arrival& _arrival, double _turnRadians, float _lockHeightMeters,
                                                          const StationGeometry& _geometry, std::int64_t _nowMilliseconds) noexcept;

/// Where the ship's exhaust (StationPart::Exhaust) stands in the world at _nowMilliseconds: at its bell's exit on its
/// pose, its +Z downstream, out of the tail.
[[nodiscard]] NeuronClient::MeshTransform ArrivalExhaustPose(const Arrival& _arrival, double _turnRadians, float _lockHeightMeters,
                                                             const StationGeometry& _geometry, std::int64_t _nowMilliseconds) noexcept;

/// The point the ship's centre docks at: Command's lock, out from its face by the ship's belly (README section 4).
[[nodiscard]] std::array<double, 3> ArrivalDockPoint(double _turnRadians, float _lockHeightMeters,
                                                     const StationGeometry& _geometry) noexcept;

/// What the arrival lets the player hear at a moment (ADR-082): the ear is the camera, where it stands and which way it
/// looks; the ship's main engine is heard from its bell's exit, as hard as it burns, and its velocity, metres a second,
/// shifts its pitch. The camera is a point of view and not a body, so its moves shift nothing: on a wide frame its crane
/// move closes on the ship at up to 128 m/s in the burn's last second, which would raise the pitch the braking has lowered.
/// Sound is the one exception to D193 (D328): in vacuum nothing would carry the engine to the camera.
struct ArrivalHearing
{
  std::array<double, 3> ear = {0.0, 0.0, 0.0};
  std::array<double, 3> earForward = {0.0, 0.0, -1.0};
  std::array<double, 3> earUp = {0.0, 1.0, 0.0};
  std::array<double, 3> engine = {0.0, 0.0, 0.0};
  std::array<double, 3> engineVelocity = {0.0, 0.0, 0.0};
  float burn = 0.0f; // Arrival::BurnShare: 1 while the main engine burns
};

/// What the arrival lets the player hear at _nowMilliseconds, with the camera of ArrivalViewAt for the same arguments.
/// While the screen is still black the ship is held at the approach's start; its velocity is then that of the approach's
/// first moment, so that the engine's pitch does not jump as the ship begins to move.
[[nodiscard]] ArrivalHearing ArrivalHearingAt(const Arrival& _arrival, const StationPlan& _plan, double _turnRadians,
                                              float _lockHeightMeters, double _aspect, double _lookYawRadians, double _lookPitchRadians,
                                              std::int64_t _nowMilliseconds) noexcept;

/// The camera of the arrival at _nowMilliseconds over a frame of _aspect: behind the ship and above it as it comes in,
/// looking past it to the station; drawn back once it is docked to the whole of _plan, the limb at its foot. _lookYaw and
/// _lookPitch are the player's free look, turned from there.
[[nodiscard]] ArrivalView ArrivalViewAt(const Arrival& _arrival, const StationPlan& _plan, double _turnRadians, double _aspect,
                                        double _lookYawRadians, double _lookPitchRadians, std::int64_t _nowMilliseconds) noexcept;

} // namespace GameApp
