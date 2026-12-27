#pragma once

#include "BaseStation.h"
#include "DrawList.h"
#include "Geometry.h"
#include "MeshLights.h"
#include "MeshView.h"
#include "ModelTable.h"

#include <array>
#include <cstdint>
#include <optional>

namespace GameApp
{

// The arrival (D298, Design/Game/Station.md section 5): at the first launch of a new run, before the run begins, the player's
// small ship closes on the dark station, docks at Command's lock, and the player brings the station up. This is its
// course in time and space, with no drawing in it; ArrivalScreen draws it. It is the client's alone: nothing of it is
// saved, logged or sent (ADR-073).

/// Where the arrival stands.
enum class ArrivalPhase : std::uint8_t
{
  Dark,     // black, then the stars, the limb and the premise come up
  Approach, // the ship flies itself to the lock
  Docked,   // at the lock, the film cut to the whole station: the one control comes up, and waits for the player
  Rising,   // the station brought up: the light climbs; the run has begun
  Done      // the light is up: the base screen takes over
};

/// How long the screen stays black before the stars come up.
inline constexpr std::int64_t ARRIVAL_DARK_MILLISECONDS = 1'200;
/// How long the stars, the limb and the premise take to come up out of the black.
inline constexpr std::int64_t ARRIVAL_FADE_MILLISECONDS = 2'500;
/// The pace the premise is read at: the 29 words it first had in 8 s, some 220 a minute (D309). Each of its three lines
/// stands at least as long as its words take at that pace (D330).
inline constexpr std::int64_t ARRIVAL_PREMISE_READING_MILLISECONDS = 8'000;
inline constexpr std::int64_t ARRIVAL_PREMISE_WORDS = 29;
/// How far the player looks round, about the vertical or up and down, before the premise has faded from it whole.
inline constexpr double ARRIVAL_PREMISE_ASIDE_RADIANS = 0.35;
/// The course (D327, D330; ADR-073), in whole milliseconds and every figure exact in binary. The ship coasts in at
/// ARRIVAL_START_SPEED for ARRIVAL_COAST_MILLISECONDS from 9,617.625 m out, its engine cold, while its core is brought up
/// to temperature. Its main engine then brakes it, tail first, at 10 m/s², about 1 g, what a small ship's engine gives,
/// for ARRIVAL_BURN_MILLISECONDS from ARRIVAL_START_METERS out, and cuts off at ARRIVAL_CUTOFF_SPEED, 25.625 m out. The
/// thrusters then brake it at 0.5125 m/s² to rest at the lock over ARRIVAL_THRUSTERS_MILLISECONDS: they turn it over in
/// its first ARRIVAL_TURN_MILLISECONDS, far enough out that its tail never comes nearer Command's face than it lies when
/// docked, then bring it in belly first. It rests at the lock for ARRIVAL_EMBER_MILLISECONDS while its core cools to the
/// dark, before the film cuts to the whole station and the one control (D351).
inline constexpr std::int64_t ARRIVAL_COAST_MILLISECONDS = 86'000;
inline constexpr double ARRIVAL_START_METERS = 576.875;
inline constexpr double ARRIVAL_START_SPEED_METERS_PER_SECOND = 105.125;
inline constexpr std::int64_t ARRIVAL_BURN_MILLISECONDS = 10'000;
inline constexpr double ARRIVAL_CUTOFF_SPEED_METERS_PER_SECOND = 5.125;
inline constexpr std::int64_t ARRIVAL_THRUSTERS_MILLISECONDS = 10'000;
inline constexpr std::int64_t ARRIVAL_EMBER_MILLISECONDS = 14'500;
/// How long the approach takes, from the stars to the cut to the whole station: with the black, two minutes to the
/// control.
inline constexpr std::int64_t ARRIVAL_APPROACH_MILLISECONDS =
  ARRIVAL_COAST_MILLISECONDS + ARRIVAL_BURN_MILLISECONDS + ARRIVAL_THRUSTERS_MILLISECONDS + ARRIVAL_EMBER_MILLISECONDS;
/// For how long after the cut-off the thrusters turn the ship from flying tail first, its engine braking it, to nose up
/// the spire and belly to the lock (Tools/StationModels/README.md section 4).
inline constexpr std::int64_t ARRIVAL_TURN_MILLISECONDS = 6'000;
/// The turn is the thrusters' (D351): they push the ship into it for this long, let it turn at the rate that gave, and
/// push against it for as long to stop it, nose up the spire. Each push is constant, which is what a thruster gives.
inline constexpr std::int64_t ARRIVAL_TURN_BURST_MILLISECONDS = 1'500;
/// The ship's main engine (C-36, D193): where its bell's exit stands along the hull's +Z, its tail, as
/// Tools/StationModels/MakeExhaust.py measures it from SeatShip.glb. The engine's hot face (StationPart::Exhaust), the
/// core seen through the throat, is placed from there.
inline constexpr float SEAT_SHIP_NOZZLE_EXIT_METERS = 15.0f;
/// Where the ship's sounds after the cut-off come from (D329, ADR-082), on its hull, whose nose is its -Z, its roof its +Y
/// and its beam 14.8 m. Each stands in for an empty SeatShip.glb does not have yet: once the owner's model carries one, the
/// game reads the point from it, as it reads Command's lock.
/// The thrusters, heard from the belly's middle, where they push the ship off from the lock as it closes.
inline constexpr float SEAT_SHIP_THRUSTERS_BELOW_METERS = 5.0f;
/// The two side vents the core's decay heat is let out through, square to the station and balanced (ADR-073): at the beam's
/// edges, half of its 14.8 m either side,
inline constexpr float SEAT_SHIP_VENT_ACROSS_METERS = 7.4f;
/// and aft of the middle, by the engine.
inline constexpr float SEAT_SHIP_VENT_AFT_METERS = 9.0f;
/// The engine's core (C-36): nuclear thermal, burning hydrogen, at 2,700 K at full power (NASA NTRS 20190002787). Its
/// temperature changes no faster than the fuel's thermal stresses allow, about 83 K/s on NERVA's designs, its startup and
/// shutdown transients: it is brought up to temperature before the burn, at a flow too low to brake the ship, and down
/// from the cut-off while the hydrogen carries the decay heat away (D330).
inline constexpr double ARRIVAL_CORE_KELVIN = 2'700.0;
inline constexpr double ARRIVAL_CORE_FALL_KELVIN_PER_SECOND = 83.0;
/// How hard the thrusters are heard: whole while they push the ship into its turn and out of it, firing for the turn as
/// well as the braking, and at this share for the braking alone, between the two pushes and after them.
inline constexpr float ARRIVAL_THRUSTERS_BRAKING_SHARE = 0.6f;

/// What a shot of the arrival shows, and so where its camera stands and what it looks at (D330, Design/Game/Station.md section 5).
enum class ArrivalShotKind : std::uint8_t
{
  Stars,          // 1. the black, then the stars, away from every body
  HollinOverNose, // 2. Hollin, full, over the ship's nose, then down to Cradle's limb
  HollinCrossing, // 3. a ship of the first expedition crosses Hollin's face
  StationAhead,   // 4. the station ahead, a shape that hides stars, from the ship
  EmptyLock,      // 5. on the station side, closing on the dark lock
  IntoTheBell,    // 6. close on the bell, riding ahead of the ship: the core's face warming to white (D333)
  BehindCommand,  // 7. from behind and above Command: the white point of the throat, and the burn
  Side,           // 8. from the side: the turn-over and the docking, the ship small against Command
  UpTheBell,      // 9. docked: the core's face cooling to the dark, seen up the bell
  WholeStation    // the film's last cut (D351): the whole station, dark, the limb at its foot, and the one control
};

/// A camera cut on the film clock. The lens spans the shorter side unless measured up the height.
struct ArrivalShot
{
  ArrivalShotKind kind = ArrivalShotKind::Stars;
  std::int64_t fromMilliseconds = 0;
  double fieldDegrees = 36.0;
  bool fieldUpTheHeight = false;
};

/// Captions and narration share one timeline. A shot can hold more than one line.
inline constexpr std::int64_t ARRIVAL_LINE_FADE_MILLISECONDS = 500;
struct ArrivalCue
{
  std::uint8_t line = 0; // 1 to 3, or 0 for none
  std::int64_t lineFromMilliseconds = 0;
  std::int64_t lineUntilMilliseconds = 0;

  [[nodiscard]] constexpr std::int64_t FadeFrom() const noexcept
  {
    return lineUntilMilliseconds - ARRIVAL_LINE_FADE_MILLISECONDS;
  }
};
inline constexpr std::array<ArrivalCue, 3> ARRIVAL_CUES = {{
  {1, ARRIVAL_DARK_MILLISECONDS, 8'500},
  {2, 26'500, 32'000},
  {3, 34'000, 40'000},
}};

[[nodiscard]] constexpr ArrivalCue ArrivalCueAt(std::int64_t _filmMilliseconds) noexcept
{
  for (const ArrivalCue& cue : ARRIVAL_CUES)
  {
    if (_filmMilliseconds >= cue.lineFromMilliseconds && _filmMilliseconds < cue.lineUntilMilliseconds)
    {
      return cue;
    }
  }
  return {};
}

/// The film's nine shots, in order, on the arrival's clock (D330, D333, D351), and after them the cut to the whole
/// station, where the film ends and the player takes over. The black is the first 1.2 s of the first. The core passes
/// 500 K at 60.7 s and is white from 73.2 s; the burn begins at 87.2 s, cuts off at 97.2 s, the ship docks at 107.2 s,
/// the side shot holds on it for 2 s more, and the film cuts to the whole station at 121.7 s, the core's face dark.
inline constexpr std::size_t ARRIVAL_FILM_SHOTS = 9;
inline constexpr std::array<ArrivalShot, ARRIVAL_FILM_SHOTS + 1> ARRIVAL_SHOTS = {{
  {ArrivalShotKind::Stars, 0, 40.0, false},
  {ArrivalShotKind::HollinOverNose, 9'000, 10.0, false},
  {ArrivalShotKind::HollinCrossing, 26'000, 7.0, false},
  {ArrivalShotKind::StationAhead, 40'000, 6.0, false},
  {ArrivalShotKind::EmptyLock, 51'000, 36.0, false},
  {ArrivalShotKind::IntoTheBell, 64'000, 20.0, false},
  {ArrivalShotKind::BehindCommand, 76'000, 36.0, true},
  {ArrivalShotKind::Side, 95'500, 40.0, false},
  {ArrivalShotKind::UpTheBell, 109'200, 20.0, false},
  {ArrivalShotKind::WholeStation, ARRIVAL_DARK_MILLISECONDS + ARRIVAL_APPROACH_MILLISECONDS, 24.0, true},
}};
/// Where the wreck of the first expedition crosses Hollin's face in shot 3, on the arrival's clock, and how long it takes
/// to cross through the disc's middle. It reaches the disc half a second after the second line has gone (D351).
inline constexpr std::int64_t ARRIVAL_WRECK_CROSSES_MILLISECONDS = 35'000;
inline constexpr std::int64_t ARRIVAL_WRECK_CROSSING_MILLISECONDS = 5'000;
/// How long the whole station stands, dark, after the cut to it before the one control begins to come up, and how long
/// the control takes to come up (D351). Until it has begun to, nothing brings the station up.
inline constexpr std::int64_t ARRIVAL_CONTROL_AFTER_MILLISECONDS = 1'500;
inline constexpr std::int64_t ARRIVAL_CONTROL_FADE_MILLISECONDS = 600;
/// How long the control takes to go once it has been pressed.
inline constexpr std::int64_t ARRIVAL_CONTROL_LEAVES_MILLISECONDS = 250;
/// The station brought up, in the order its power reaches things (D351), from the press. Command's own lamps strike
/// first, at the lock the ship is docked at, over ARRIVAL_FIRST_LIGHT_MILLISECONDS, and stand alone for a beat. From
/// ARRIVAL_CLIMB_FROM_MILLISECONDS the light climbs from Command to the keel and the head of the spire over
/// ARRIVAL_CLIMB_MILLISECONDS, each part's lamps striking as it reaches them.
inline constexpr std::int64_t ARRIVAL_FIRST_LIGHT_MILLISECONDS = 500;
inline constexpr std::int64_t ARRIVAL_CLIMB_FROM_MILLISECONDS = 1'200;
inline constexpr std::int64_t ARRIVAL_CLIMB_MILLISECONDS = 1'400;
/// When the first work on the ice comes on, and how much later each further one does, the nearer first; when the free
/// collars show their outlines; and when the light is all up, has stood a while to be looked at, and the base screen
/// takes over.
inline constexpr std::int64_t ARRIVAL_WORKS_MILLISECONDS = 3'000;
inline constexpr std::int64_t ARRIVAL_WORK_AFTER_MILLISECONDS = 450;
inline constexpr std::int64_t ARRIVAL_COLLARS_MILLISECONDS = 4'000;
inline constexpr std::int64_t ARRIVAL_RISE_MILLISECONDS = 6'500;
/// The dip through black between the arrival and the base screen: the arrival's last frames fade to it, and the base
/// screen's first come up from it, each over this.
inline constexpr std::int64_t ARRIVAL_HANDOFF_MILLISECONDS = 350;

/// The direction the star stands in, from the station, in the station's world (+Y up the spire, away from Cradle) with
/// the station unturned, its lock facing +Z: ahead of the camera as the ship comes in, 20 degrees above the level and to
/// the left, so that the station is lit from behind and is a dark shape against the stars (Design/Game/Station.md section 3).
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

  /// The player skipped what runs: the black and the approach go straight to the ship at the lock, the whole station
  /// in view and the control standing; the beat before the control, straight to the control; the climb of the light,
  /// straight to its end. Nothing once the control stands, or done. It never starts the run.
  void Skip(std::int64_t _nowMilliseconds) noexcept;
  /// The player brought the station up. True when the control stood at the lock for it, and the run begins now (D298);
  /// false at any other moment, when it changes nothing: before the control has begun to come up there is nothing to
  /// press (D351).
  bool BringUp(std::int64_t _nowMilliseconds) noexcept;

  /// How far into the approach the arrival is, from 0 at its start to ARRIVAL_APPROACH_MILLISECONDS at the last cut.
  [[nodiscard]] std::int64_t ApproachMilliseconds(std::int64_t _nowMilliseconds) const noexcept;
  /// How far into the film the arrival is, from its first frame, the black's: ARRIVAL_SHOTS's clock, held at the last
  /// cut, and there from a skip.
  [[nodiscard]] std::int64_t FilmMilliseconds(std::int64_t _nowMilliseconds) const noexcept;
  /// The shot that runs at _nowMilliseconds, from ARRIVAL_SHOTS: the whole station from the last cut on.
  [[nodiscard]] std::size_t ShotIndex(std::int64_t _nowMilliseconds) const noexcept;
  /// When the approach begins, on the clock: after the black, or earlier by however much was skipped.
  [[nodiscard]] std::int64_t ApproachStartMilliseconds() const noexcept
  {
    return ApproachStart();
  }
  /// How far the stars, the limb and the premise have come up out of the black, 0 to 1.
  [[nodiscard]] float SkyShare(std::int64_t _nowMilliseconds) const noexcept;
  /// How far the one control has come up, 0 to 1 (D351): nothing until the whole station has stood for
  /// ARRIVAL_CONTROL_AFTER_MILLISECONDS, whole at once when that beat or the approach was skipped, and nothing again
  /// once it is pressed.
  [[nodiscard]] float ControlShare(std::int64_t _nowMilliseconds) const noexcept;
  /// How long ago the station was brought up; nothing before.
  [[nodiscard]] std::optional<std::int64_t> RisingMilliseconds(std::int64_t _nowMilliseconds) const noexcept;

  /// How far the ship's centre stands out from where it docks, along the lock's face: ARRIVAL_START_METERS at the start,
  /// 0 at the lock, at rest (D327). With v the cut-off speed, R the thrusters' time and s what is left of it, ShipOut =
  /// v s² / 2R after the cut-off; and with r the burn's time left, d = v R / 2 + r (v + 10 m/s² r / 2) before it.
  [[nodiscard]] double ShipOutMeters(std::int64_t _nowMilliseconds) const noexcept;
  /// How far the ship has turned from flying tail first to its pose at the lock, 0 to 1: pushed into the turn, turning
  /// at a steady rate, and pushed out of it (ARRIVAL_TURN_BURST_MILLISECONDS).
  [[nodiscard]] float ShipTurnShare(std::int64_t _nowMilliseconds) const noexcept;
  /// How hard the main engine burns, 0 or 1 (C-36, D327): 1 while it brakes the ship tail first, from the start to the
  /// cut-off; 0 from the cut-off, while the thrusters turn the ship over, at the lock, or skipped there.
  [[nodiscard]] float BurnShare(std::int64_t _nowMilliseconds) const noexcept;
  /// The core's exit temperature against ARRIVAL_CORE_KELVIN (C-36): 1 until the cut-off, then falling at
  /// ARRIVAL_CORE_FALL_KELVIN_PER_SECOND, through the turn and on at the lock, to nothing.
  [[nodiscard]] double CoreHeat(std::int64_t _nowMilliseconds) const noexcept;
  /// How hard the thrusters fire (D329, D351): 1 while they push the ship into its turn after the cut-off and out of it,
  /// ARRIVAL_THRUSTERS_BRAKING_SHARE while they brake it alone, between the two pushes and on to the lock, 0 before the
  /// cut-off, once docked, and in a skipped arrival.
  [[nodiscard]] float ThrustShare(std::int64_t _nowMilliseconds) const noexcept;
  /// How far the core has been brought up toward its full temperature before the burn (D351), 0 to 1: its low flow is
  /// heard from the bell while it warms. 0 once the burn begins, when the engine itself is heard, and in a skipped
  /// arrival.
  [[nodiscard]] float WarmingShare(std::int64_t _nowMilliseconds) const noexcept;
  /// How hard the cooldown vents (D329): the core's heat from the cut-off on, as the hydrogen carries it away, so that they
  /// fall silent as the core goes cold; 0 before the cut-off and in a skipped arrival.
  [[nodiscard]] double VentShare(std::int64_t _nowMilliseconds) const noexcept;
  /// Whether the ship has come to rest at the lock on its course: never in a skipped arrival, whose ship is put there.
  [[nodiscard]] bool DockedOnCourse(std::int64_t _nowMilliseconds) const noexcept;
  /// Whether the player skipped the approach.
  [[nodiscard]] bool Skipped() const noexcept
  {
    return m_skippedAt.has_value();
  }

  /// How far a lamp _heightMeters up the spire is lit, 0 to 1, when the light starts in Command, whose parts stand
  /// _fromMeters up, and climbs both ways over _spanMeters. Command's own lamps strike first, over
  /// ARRIVAL_FIRST_LIGHT_MILLISECONDS; the rest as the light reaches them, from ARRIVAL_CLIMB_FROM_MILLISECONDS over
  /// ARRIVAL_CLIMB_MILLISECONDS. Dark before the station is brought up.
  [[nodiscard]] float LampAt(float _heightMeters, float _fromMeters, float _spanMeters, std::int64_t _nowMilliseconds) const noexcept;
  /// How far the light has climbed, 0 to 1: what the lamps' spill fills the station's shadows by.
  [[nodiscard]] float ClimbShare(std::int64_t _nowMilliseconds) const noexcept;
  /// How far work _work on the ice has come on, 0 to 1, the nearer first, and the collars' outlines.
  [[nodiscard]] float WorkShare(std::size_t _work, std::int64_t _nowMilliseconds) const noexcept;
  [[nodiscard]] float CollarsShare(std::int64_t _nowMilliseconds) const noexcept;
  /// How far toward black the frame is for the handoff to the base screen, 0 to 1: the arrival's last frames, and
  /// once done, the base screen's first.
  [[nodiscard]] float HandoffShade(std::int64_t _nowMilliseconds) const noexcept;
  /// Whether the base screen has come up whole from the dip through black: the arrival has nothing left to draw.
  [[nodiscard]] bool Over(std::int64_t _nowMilliseconds) const noexcept;

  /// Whether anything moves on its own at _nowMilliseconds: the arrival then draws at the display's pace (ADR-072,
  /// D306), and stops when it rests at the lock, the control standing, waiting for the player.
  [[nodiscard]] bool Moving(std::int64_t _nowMilliseconds) const noexcept;

private:
  /// When the approach begins, on the clock: after the black, or earlier by however much was skipped.
  [[nodiscard]] std::int64_t ApproachStart() const noexcept;
  /// When the film cut to the whole station.
  [[nodiscard]] std::int64_t DockedAt() const noexcept;

  std::int64_t m_start = 0;
  std::optional<std::int64_t> m_skippedAt;    // the approach skipped: the ship at the lock from then
  std::optional<std::int64_t> m_controlAt;    // the beat before the control skipped: it stands from then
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
  double nearMeters = 2.0; // the depth the mesh pass draws between
  double farMeters = 6'000.0;
  double widestFieldRadians = 0.0; // fixed star placement through a zoom, zero for a fixed lens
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
  float m_starFocalPixels = 1.0f;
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

/// How far the core's light is drawn (C-46): the bell, 3.4 m from the face's middle to its lip, and no farther than
/// 6 m, which is short of the station through the whole approach: as the ship turns over, the face comes within 7.4 m of
/// Command. The core's light on the station is not drawn (ADR-073).
inline constexpr float ARRIVAL_CORE_LIGHT_REACH_METERS = 6.0f;
/// The least light the core's light is drawn for: what moves a white face a metre off by a level of the frame.
inline constexpr float ARRIVAL_CORE_LIGHT_LEAST = 1.0f / (255.0f * 12.92f);

/// The core's exit face as Shader/MeshGlowPS.hlsl draws it (C-46): how much cooler it is at its rim than in its middle,
/// and a fuel assembly at its edge than in its own middle. Tools/StationModels/Check.py holds the two to the shader's.
inline constexpr double ARRIVAL_CORE_RIM_COOLER = 0.15;
inline constexpr double ARRIVAL_CORE_SEAM_COOLER = 0.12;

/// The light of the whole of the core's exit face, its middle at _kelvin, against a white face under the star: the
/// mean over the face of NeuronClient::MeshGrayBody, the face cooler toward its rim as the square of the radius and each
/// assembly toward its edge as the sixth power of the way there, as the shader draws it (FaceShare).
[[nodiscard]] std::array<double, 3> ArrivalCoreFaceLight(double _kelvin) noexcept;

/// The light the core's exit face gives the bell round it (C-46, D355, ADR-078): one light at the middle of _face, the
/// disc of StationPart::Exhaust, which stands at _exhaust, its middle at _kelvin under a star of _starColor. A disc of
/// radius a and mean radiance L lights a face far off on its axis as a point of L a² at 1 m does, which is this light's
/// strength; and it gives nothing behind it, so the light falls off round the axis as ((1 + cos) / 2)², the widest
/// fall the mesh pass has that gives nothing straight back. It has six shadow views, as a point light has, and while
/// the ship moves (_moves) its maps are made every frame. Nothing while it would not be seen (ARRIVAL_CORE_LIGHT_LEAST).
[[nodiscard]] std::optional<NeuronClient::MeshLight> ArrivalCoreLight(const NeuronClient::MeshTransform& _exhaust,
                                                                      const NeuronClient::ModelPart& _face, double _kelvin,
                                                                      const std::array<float, 4>& _starColor, bool _moves) noexcept;

/// The point the ship's centre docks at: Command's lock, out from its face by the ship's belly (README section 4).
[[nodiscard]] std::array<double, 3> ArrivalDockPoint(double _turnRadians, float _lockHeightMeters,
                                                     const StationGeometry& _geometry) noexcept;

/// The wreck of a ship of the first expedition (D330): a survey ship, dark, in orbit near the station, where shot 3's
/// camera sees it cross Hollin's face. It stands at the lock's height, on the station's own orbit, so that it keeps its
/// place against the station: it is a fixed object of the world, in the film and afterwards in the base view's sky.
[[nodiscard]] std::array<double, 3> ArrivalWreckPlace(double _turnRadians, float _lockHeightMeters,
                                                      const StationGeometry& _geometry) noexcept;
/// Its pose at _milliseconds on any clock: at its place, in one slow tumble about an axis of its own, with nothing to
/// hold it.
[[nodiscard]] NeuronClient::MeshTransform ArrivalWreckPose(double _turnRadians, float _lockHeightMeters, const StationGeometry& _geometry,
                                                           std::int64_t _milliseconds) noexcept;

/// The premise spoken (D356): a voice for each of its three lines, begun on the first frame the line stands, and heard
/// only until the line begins to fade, so that the two go together. Soundscape leaves unspoken a line laid in while the
/// player was away (D370).
struct ArrivalPremiseVoice
{
  std::uint8_t line = 0; // 1 to 3 from that line's laying in until it begins to fade, or 0 for none
};

/// The line of the premise that may be spoken at _nowMilliseconds, from ARRIVAL_CUES on the film's clock: none from a
/// skip, since the film is then held at its last cut.
[[nodiscard]] ArrivalPremiseVoice ArrivalPremiseVoiceAt(const Arrival& _arrival, std::int64_t _nowMilliseconds) noexcept;

/// What the arrival lets the player hear at a moment (ADR-082): the ear is the camera, where it stands and which way it
/// looks; the ship's main engine is heard from its bell's exit, as hard as it burns, and its velocity, metres a second,
/// shifts its pitch. The camera is a point of view and not a body, so its moves shift nothing.
/// Sound is an exception to D193 (D328): in vacuum nothing would carry the engine to the camera.
struct ArrivalHearing
{
  std::array<double, 3> ear = {0.0, 0.0, 0.0};
  std::array<double, 3> earForward = {0.0, 0.0, -1.0};
  std::array<double, 3> earUp = {0.0, 1.0, 0.0};
  std::array<double, 3> engine = {0.0, 0.0, 0.0};
  std::array<double, 3> engineVelocity = {0.0, 0.0, 0.0};
  float burn = 0.0f; // Arrival::BurnShare: 1 while the main engine burns
  // Before the burn (D351): the core brought up to temperature at a low flow, heard from the bell as hot as it is.
  float warming = 0.0f; // Arrival::WarmingShare
  // After the cut-off (D329): the thrusters, heard from the ship's belly as hard as they fire; the two vents, as hard as
  // the core still is hot, with how long until it is cold; and the lock's clamps, once the ship has docked on its course.
  std::array<double, 3> thrusters = {0.0, 0.0, 0.0};
  std::array<double, 3> thrustersVelocity = {0.0, 0.0, 0.0};
  float thrust = 0.0f; // Arrival::ThrustShare
  std::array<std::array<double, 3>, 2> vents = {};
  std::array<double, 3> ventsVelocity = {0.0, 0.0, 0.0};
  float vent = 0.0f;                       // Arrival::VentShare
  std::int64_t ventColdInMilliseconds = 0; // how long until the core is cold and the vents fall silent
  std::array<double, 3> lock = {0.0, 0.0, 0.0};
  bool docked = false; // Arrival::DockedOnCourse
  // How far into the film it is, for its score (D437), while the film runs: none from the last cut, or from a skip.
  std::optional<std::int64_t> filmMilliseconds;
  // The premise spoken (D356), plain, not placed.
  ArrivalPremiseVoice premise;
  // The charter (D370 as amended by D373): due from the moment it comes up with the control at the lock, and on past the
  // press; its voice is heard once.
  bool charter = false;
};

/// What the arrival lets the player hear at _nowMilliseconds, with the camera of ArrivalViewAt for the same arguments.
/// While the screen is still black the ship is held at the approach's start; its velocity is then that of the approach's
/// first moment, so that the engine's pitch does not jump as the ship begins to move.
[[nodiscard]] ArrivalHearing ArrivalHearingAt(const Arrival& _arrival, const StationPlan& _plan, double _turnRadians,
                                              float _lockHeightMeters, double _aspect, double _lookYawRadians, double _lookPitchRadians,
                                              std::int64_t _nowMilliseconds) noexcept;

/// The camera of the arrival at _nowMilliseconds over a frame of _aspect: the camera of the shot that runs, and from the
/// film's last cut the whole of _plan, the limb at its foot. _lookYaw and _lookPitch are the player's free look, turned
/// from there.
[[nodiscard]] ArrivalView ArrivalViewAt(const Arrival& _arrival, const StationPlan& _plan, double _turnRadians, double _aspect,
                                        double _lookYawRadians, double _lookPitchRadians, std::int64_t _nowMilliseconds) noexcept;

} // namespace GameApp
