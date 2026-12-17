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
/// How long the ship takes from the start of its approach to the lock: with the black, about twenty seconds.
inline constexpr std::int64_t ARRIVAL_APPROACH_MILLISECONDS = 20'000;
/// How far out the ship starts, along the lock's face (D193): 2 km, where the station of D94's start, 130 m tall, is a
/// small dark shape against the stars.
inline constexpr double ARRIVAL_START_METERS = 2'000.0;
/// For how long at the end of the approach the ship turns on its thrusters from flying tail first, its engine braking it,
/// to nose up the spire and belly to the lock (Tools/StationModels/README.md section 4).
inline constexpr std::int64_t ARRIVAL_TURN_MILLISECONDS = 6'000;
/// The ship's main engine (C-36, D193): where its bell's exit stands along the hull's +Z, its tail, as
/// Tools/StationModels/MakeExhaust.py measures it from SeatShip.glb. The exhaust (StationPart::Exhaust) stands there.
inline constexpr float SEAT_SHIP_NOZZLE_EXIT_METERS = 15.0f;
/// How the bell's metal heats and cools (C-36): a radiatively cooled bell of a niobium alloy 1 mm thick, 8,860 kg/m³ and
/// 300 J/(kg K), so 2,658 J/(m² K), radiating from both faces at an emissivity of 0.8. Its temperature T against T₀, its
/// temperature at full thrust, follows du/dt = k (s - u⁴), s the thrust, with k = 2 0.8 σ T₀³ / 2,658 J/(m² K) at T₀ =
/// 1,400 K, the bell's middle: 0.0937 a second.
inline constexpr double ARRIVAL_BELL_RATE_PER_SECOND = 0.0937;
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
  /// The player brought the station up. True when it was waiting at the lock to be, and the run begins now (D298);
  /// false at any other moment, when it changes nothing.
  bool BringUp(std::int64_t _nowMilliseconds) noexcept;

  /// How far into the approach the arrival is, from 0 at its start to ARRIVAL_APPROACH_MILLISECONDS at the lock.
  [[nodiscard]] std::int64_t ApproachMilliseconds(std::int64_t _nowMilliseconds) const noexcept;
  /// How far the stars, the limb and the premise have come up out of the black, 0 to 1.
  [[nodiscard]] float SkyShare(std::int64_t _nowMilliseconds) const noexcept;
  /// How far the camera has drawn back from the ship to the whole station, 0 to 1, eased.
  [[nodiscard]] float DrawBackShare(std::int64_t _nowMilliseconds) const noexcept;
  /// How long ago the station was brought up; nothing before.
  [[nodiscard]] std::optional<std::int64_t> RisingMilliseconds(std::int64_t _nowMilliseconds) const noexcept;

  /// How far the ship's centre stands out from where it docks, along the lock's face: ARRIVAL_START_METERS at the start,
  /// 0 at the lock. Its engine brakes it at a constant 10 m/s², from 200 m/s, which is what a small ship's main engine
  /// gives: ShipOut = ARRIVAL_START_METERS (1 - t / T)².
  [[nodiscard]] double ShipOutMeters(std::int64_t _nowMilliseconds) const noexcept;
  /// How far the ship has turned from flying tail first to its pose at the lock, 0 to 1, eased.
  [[nodiscard]] float ShipTurnShare(std::int64_t _nowMilliseconds) const noexcept;
  /// How hard the main engine burns, 0 to 1 of the 10 m/s² ShipOutMeters brakes by (C-36): all of it while the ship
  /// comes in tail first, its engine along the braking; as the thrusters turn it over, the share of the braking along the
  /// engine's axis, the cosine of its turn; nothing once it is at the lock, or skipped there.
  [[nodiscard]] float BurnShare(std::int64_t _nowMilliseconds) const noexcept;
  /// The bell's temperature against its temperature at full thrust (C-36): at full thrust's from the start, since the
  /// engine was braking before the arrival began, then following BurnShare with the lag of the metal's heat
  /// (ARRIVAL_BELL_RATE_PER_SECOND), and cooling by radiation once the ship is at the lock.
  [[nodiscard]] double BellHeat(std::int64_t _nowMilliseconds) const noexcept;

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

/// The camera of the arrival at _nowMilliseconds over a frame of _aspect: behind the ship and above it as it comes in,
/// looking past it to the station; drawn back once it is docked to the whole of _plan, the limb at its foot. _lookYaw and
/// _lookPitch are the player's free look, turned from there.
[[nodiscard]] ArrivalView ArrivalViewAt(const Arrival& _arrival, const StationPlan& _plan, double _turnRadians, double _aspect,
                                        double _lookYawRadians, double _lookPitchRadians, std::int64_t _nowMilliseconds) noexcept;

} // namespace GameApp
