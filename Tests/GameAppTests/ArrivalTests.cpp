#include "pch.h"

#include "Arrival.h"
#include "ArrivalScreen.h"
#include "BaseArt.h"
#include "BaseFixture.h"
#include "BaseStation.h"
#include "DrawList.h"
#include "Input.h"
#include "RunFile.h"
#include "RunMarks.h"
#include "Module.h"
#include "SimTime.h"
#include "StationParts.h"
#include "StarSystem.h"
#include "StationTable.h"
#include "SystemBench.h"
#include "Tuning.h"
#include "Ui.h"
#include "WallClock.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <ranges>
#include <string_view>
#include <utility>
#include <vector>

using namespace Microsoft::VisualStudio::CppUnitTestFramework;
using GameApp::Arrival;
using GameApp::ArrivalPhase;

namespace GameAppTests
{

namespace
{

constexpr std::int64_t START = 5'000'000; // the arrival's start, on the monotonic clock
// The course's moments (D327, D330): the approach's start after the black, the burn's start, the cut-off, the ship at
// the lock, and the camera drawing back to the control.
constexpr std::int64_t FROM = START + GameApp::ARRIVAL_DARK_MILLISECONDS;
constexpr std::int64_t BURN = FROM + GameApp::ARRIVAL_COAST_MILLISECONDS;
constexpr std::int64_t CUT_OFF = BURN + GameApp::ARRIVAL_BURN_MILLISECONDS;
constexpr std::int64_t DOCKS = CUT_OFF + GameApp::ARRIVAL_THRUSTERS_MILLISECONDS;
constexpr std::int64_t AT_LOCK = START + GameApp::ARRIVAL_DARK_MILLISECONDS + GameApp::ARRIVAL_APPROACH_MILLISECONDS;
constexpr std::int64_t DRAWN_BACK = AT_LOCK + GameApp::ARRIVAL_DRAW_BACK_MILLISECONDS;
constexpr std::int64_t FRAME_MILLISECONDS = 16;

constexpr std::wstring_view PREMISE =
  L"You are not the first to come to Valen. An expedition came before you and never sent word home. Its "
  L"ships are still out there, dark, where they stopped.";
/// Its three lines, one to a shot (D330), and how many words each has.
constexpr std::array<std::wstring_view, 3> LINES = {L"You are not the first to come to Valen.",
                                                    L"An expedition came before you and never sent word home.",
                                                    L"Its ships are still out there, dark, where they stopped."};
constexpr std::array<std::int64_t, 3> LINE_WORDS = {9, 10, 10};

/// MeshGlowPS.hlsl's GreyBody at _kelvin against a white face under the star, red, green and blue, in linear light.
[[nodiscard]] std::array<double, 3> GrayBody(double _kelvin)
{
  constexpr std::array<double, 3> C2_OVER_WAVELENGTH = {23'586.5, 26'159.6, 30'941.4};
  std::array<double, 3> light = {};
  for (std::size_t channel = 0; channel < light.size(); ++channel)
  {
    light[channel] =
      0.85 * 3'496'588.0 * std::expm1(C2_OVER_WAVELENGTH[channel] / 5'772.0) / std::expm1(C2_OVER_WAVELENGTH[channel] / _kelvin);
  }
  return light;
}

/// When shot _index begins and ends on the arrival's clock, from its start.
[[nodiscard]] std::int64_t ShotFrom(std::size_t _index)
{
  return START + GameApp::ARRIVAL_SHOTS[_index].fromMilliseconds;
}
[[nodiscard]] std::int64_t ShotUntil(std::size_t _index)
{
  return _index + 1 < GameApp::ARRIVAL_SHOTS.size() ? ShotFrom(_index + 1) : AT_LOCK;
}
/// The shot of _kind's place in the list.
[[nodiscard]] std::size_t ShotOf(GameApp::ArrivalShotKind _kind)
{
  for (std::size_t index = 0; index < GameApp::ARRIVAL_SHOTS.size(); ++index)
  {
    if (GameApp::ARRIVAL_SHOTS[index].kind == _kind)
    {
      return index;
    }
  }
  return GameApp::ARRIVAL_SHOTS.size();
}

/// D94's start as the arrival draws it, and the height of Command's lock up its spire.
struct StartStation
{
  GameApp::StationPlan plan =
    GameApp::PlanStation(GameApp::BaseFixture(GameApp::BaseFixture::Moment::Start).Snapshot(), GameApp::StationGeometryOf(&StationTable()));
  float lock = LockHeight(plan);

  [[nodiscard]] static float LockHeight(const GameApp::StationPlan& _plan)
  {
    for (const GameApp::StationSection& section : _plan.sections)
    {
      if (section.kind == GameApp::StationSectionKind::Module && section.module == GameApp::ModuleKind::Command)
      {
        return section.footMeters + _plan.geometry.lock[1];
      }
    }
    return 0.0f;
  }
};

/// The camera of the arrival at _at over a frame of _size, with no look round.
[[nodiscard]] GameApp::ArrivalCamera CameraAt(const Arrival& _arrival, const StartStation& _station, NeuronClient::Size _size,
                                              std::int64_t _at)
{
  const double aspect = static_cast<double>(_size.width) / static_cast<double>(_size.height);
  return GameApp::ArrivalCamera(GameApp::ArrivalViewAt(_arrival, _station.plan, GameApp::STATION_REST_RADIANS, aspect, 0.0, 0.0, _at),
                                {0.0f, 0.0f, _size.width, _size.height});
}

/// The corners of the wreck's hull at _at, in the world.
[[nodiscard]] std::array<std::array<double, 3>, 8> WreckCorners(const StartStation& _station, std::int64_t _at)
{
  const std::optional<std::size_t> found = StationTable().Find(static_cast<std::uint32_t>(NeuronClient::StationPart::SurveyShip));
  const NeuronClient::ModelPart& part = StationTable().parts[found.value_or(0)];
  const NeuronClient::MeshTransform pose =
    GameApp::ArrivalWreckPose(GameApp::STATION_REST_RADIANS, _station.lock, _station.plan.geometry, _at);
  std::array<std::array<double, 3>, 8> corners = {};
  for (std::size_t corner = 0; corner < corners.size(); ++corner)
  {
    const std::array<float, 3> local = {(corner & 1) != 0 ? part.boundsMax[0] : part.boundsMin[0],
                                        (corner & 2) != 0 ? part.boundsMax[1] : part.boundsMin[1],
                                        (corner & 4) != 0 ? part.boundsMax[2] : part.boundsMin[2]};
    const std::array<float, 3> world = NeuronClient::MeshPointAt(pose, local);
    corners[corner] = {world[0], world[1], world[2]};
  }
  return corners;
}

/// The arrival's screen over D94's base, drawn as the client draws it, on a clock the test moves.
class ArrivalBench
{
public:
  explicit ArrivalBench(NeuronClient::Size _viewport = SYSTEM_TABLET)
    : screen(START),
      m_ui(HalfEmMeasure),
      m_viewport(_viewport),
      m_base(GameApp::BaseFixture(GameApp::BaseFixture::Moment::Start).Snapshot())
  {
    screen.SetStation(&StationTable());
  }

  GameApp::ArrivalResult Frame(const std::vector<NeuronClient::InputEvent>& _input = {})
  {
    m_draw.Clear();
    m_ui.Begin({m_viewport, {PIXELS_PER_MILLIMETER, true, NeuronClient::InteractionMode::Touch}, _input, now, reducedMotion}, m_draw);
    const GameApp::ArrivalResult result = screen.Show(m_ui, m_ui.Bounds(), m_base, now);
    m_ui.End();
    return result;
  }

  /// Frames at the display's pace up to _until, as the client draws while the arrival asks; what each asked, in order.
  std::vector<GameApp::ArrivalResult> RunTo(std::int64_t _until)
  {
    std::vector<GameApp::ArrivalResult> results;
    while (now < _until)
    {
      now = std::min(_until, now + FRAME_MILLISECONDS);
      results.push_back(Frame());
    }
    return results;
  }

  GameApp::ArrivalResult TapAt(NeuronClient::Point _point)
  {
    NeuronClient::InputEvent tap;
    tap.kind = NeuronClient::InputKind::Tap;
    tap.position = _point;
    return Frame({tap});
  }

  /// A drag of _dx, _dy pixels from the middle of the frame, in one frame.
  void Drag(float _dx, float _dy)
  {
    const NeuronClient::Point middle = {m_viewport.width * 0.5f, m_viewport.height * 0.5f};
    NeuronClient::InputEvent start;
    start.kind = NeuronClient::InputKind::PanStart;
    start.position = middle;
    NeuronClient::InputEvent pan;
    pan.kind = NeuronClient::InputKind::Pan;
    pan.position = {middle.x + _dx, middle.y + _dy};
    pan.delta = {_dx, _dy};
    NeuronClient::InputEvent end = pan;
    end.kind = NeuronClient::InputKind::PanEnd;
    end.delta = {0.0f, 0.0f};
    static_cast<void>(Frame({start, pan, end}));
  }

  [[nodiscard]] bool Shows(std::wstring_view _text) const
  {
    return std::ranges::any_of(m_draw.Texts(), [_text](const NeuronClient::TextItem& _item) { return _item.text == _text; });
  }
  [[nodiscard]] const NeuronClient::DrawList& Draw() const noexcept
  {
    return m_draw;
  }

  bool reducedMotion = false;
  GameApp::ArrivalScreen screen;
  std::int64_t now = START;

private:
  NeuronClient::Ui m_ui;
  NeuronClient::DrawList m_draw;
  NeuronClient::Size m_viewport;
  GameApp::BaseSnapshot m_base;
};

/// The server's half of a run as the client drives it, standing in for the universe: a run whose events fall due at
/// fixed moments, fires each once it is caught up past it, and saves the events it fired and where it stands. A catch-up
/// to a moment already passed fires nothing, and how finely it is caught up changes nothing, as HostedRun::CatchUp.
class ServerHalf
{
public:
  void CatchUp(CommonLogic::SimTime _to)
  {
    ++m_calls;
    if (_to.InMilliseconds() <= m_reached)
    {
      return;
    }
    m_reached = _to.InMilliseconds();
    for (const std::int64_t due : DUE_MILLISECONDS)
    {
      if (due <= m_reached && !std::ranges::contains(m_fired, due))
      {
        m_fired.push_back(due);
      }
    }
  }
  [[nodiscard]] std::vector<std::byte> SaveBytes() const
  {
    std::vector<std::byte> bytes;
    const auto put = [&](std::int64_t _value)
    {
      for (std::size_t shift = 0; shift < 64; shift += 8)
      {
        bytes.push_back(static_cast<std::byte>((_value >> shift) & 0xFF));
      }
    };
    put(m_reached);
    for (const std::int64_t fired : m_fired)
    {
      put(fired);
    }
    return bytes;
  }

  /// How many times the client has caught it up.
  [[nodiscard]] std::size_t Calls() const noexcept
  {
    return m_calls;
  }

private:
  // The outpost's first report at the first millisecond, and two later events of the first minute.
  static constexpr std::array<std::int64_t, 3> DUE_MILLISECONDS = {1, 400, 30'000};
  std::int64_t m_reached = 0;
  std::vector<std::int64_t> m_fired;
  std::size_t m_calls = 0;
};

} // namespace

// The arrival's course (C-19, D298; Design/Game/Station.md section 5).
TEST_CLASS(ArrivalTests)
{
public:
  TEST_METHOD(TheArrivalIsBlackThenAFilmOfAboutTwoMinutesThenTheLock)
  {
    const Arrival arrival(START);
    Assert::IsTrue(arrival.Phase(START) == ArrivalPhase::Dark);
    Assert::AreEqual(0.0f, arrival.SkyShare(START + GameApp::ARRIVAL_DARK_MILLISECONDS - 1), L"Black first");
    Assert::IsTrue(arrival.Phase(START + GameApp::ARRIVAL_DARK_MILLISECONDS) == ArrivalPhase::Approach);
    Assert::AreEqual(1.0f, arrival.SkyShare(START + GameApp::ARRIVAL_DARK_MILLISECONDS + GameApp::ARRIVAL_FADE_MILLISECONDS),
                     L"Then the stars, the limb and the premise");
    Assert::IsTrue(arrival.Phase(AT_LOCK - 1) == ArrivalPhase::Approach);
    Assert::IsTrue(arrival.Phase(AT_LOCK) == ArrivalPhase::Docked);
    const double seconds = static_cast<double>(AT_LOCK - START) / 1000.0;
    Assert::IsTrue(seconds >= 110.0 && seconds <= 130.0, L"About two minutes from the first frame to the one control (D330)");
    // It waits at the lock for the player, however long.
    Assert::IsTrue(arrival.Phase(AT_LOCK + 3'600'000) == ArrivalPhase::Docked);
  }

  TEST_METHOD(TheShipIsBrakedByItsEngineAtAboutOneGThenByItsThrustersToRestAtTheLock)
  {
    // D193, D327 and D330: true scale; the ship coasts at 105.125 m/s, the main engine brakes it at 10 m/s² to the
    // cut-off, then the thrusters at 0.5125 m/s² to rest at the lock, where it stays.
    const Arrival arrival(START);
    const auto speed = [&](std::int64_t _at)
    { return (arrival.ShipOutMeters(_at) - arrival.ShipOutMeters(_at + 100)) / 0.1; }; // m/s, closing
    for (std::int64_t at = FROM; at + 100 <= BURN; at += 1'000)
    {
      Assert::AreEqual(GameApp::ARRIVAL_START_SPEED_METERS_PER_SECOND, speed(at), 1e-6, L"Coasting at 105.125 m/s");
    }
    for (std::int64_t at = BURN; at + 1'100 <= CUT_OFF; at += 1'000)
    {
      Assert::AreEqual(10.0, (speed(at) - speed(at + 1'000)) / 1.0, 1e-6, L"10 m/s² while the engine burns");
    }
    for (std::int64_t at = CUT_OFF; at + 1'100 < DOCKS; at += 1'000)
    {
      Assert::AreEqual(0.5125, (speed(at) - speed(at + 1'000)) / 1.0, 1e-6, L"0.5125 m/s² on the thrusters");
    }
    Assert::IsTrue(speed(DOCKS - 100) < 0.03, L"At rest at the lock");
    for (std::int64_t at = DOCKS; at <= AT_LOCK; at += 500)
    {
      Assert::AreEqual(0.0, arrival.ShipOutMeters(at), L"And there while the core cools");
    }
  }

  TEST_METHOD(TheShipDocksAtCommandsLockNoseUpTheSpireBellyToTheLock)
  {
    // Tools/StationModels/README.md section 4 and Render.py: the lock at (0, 15, 36) of Command's core, the ship's
    // centre 2.4 m out from it, its nose (its -Z) up the spire and its belly (its -Y) to the lock.
    const Arrival arrival(START);
    constexpr float LOCK = 101.0f;
    const NeuronClient::MeshTransform docked = GameApp::ArrivalShipPose(arrival, 0.0, LOCK, GameApp::StationGeometry{}, AT_LOCK);
    Assert::AreEqual(0.0f, docked[3], 1e-3f);
    Assert::AreEqual(LOCK, docked[7], 1e-3f);
    Assert::AreEqual(38.4f, docked[11], 1e-3f);
    const std::array<float, 3> nose = NeuronClient::MeshPointAt(docked, {0.0f, 0.0f, -1.0f});
    Assert::AreEqual(LOCK + 1.0f, nose[1], 1e-3f, L"Nose up");
    const std::array<float, 3> belly = NeuronClient::MeshPointAt(docked, {0.0f, -1.0f, 0.0f});
    Assert::AreEqual(37.4f, belly[2], 1e-3f, L"Belly to the lock");
    // Coming in, tail first along the lock's face, braking on its engine.
    const NeuronClient::MeshTransform coming = GameApp::ArrivalShipPose(arrival, 0.0, LOCK, GameApp::StationGeometry{}, START + 5'000);
    const std::array<float, 3> tail = NeuronClient::MeshPointAt(coming, {0.0f, 0.0f, 1.0f});
    Assert::IsTrue(tail[2] < coming[11], L"Its tail toward the station");
    Assert::IsTrue(coming[11] > 200.0f);
  }

  TEST_METHOD(TheCourseIsInClosedForm)
  {
    // D327 and D330: the figures, each exact in binary and in whole milliseconds, and the ship's place at the start, at
    // the burn, at the cut-off and at the lock, to the bit; its place and its speed run on through the burn's start and
    // the cut-off without a jump.
    Assert::AreEqual(std::int64_t{86'000}, GameApp::ARRIVAL_COAST_MILLISECONDS);
    Assert::AreEqual(std::int64_t{10'000}, GameApp::ARRIVAL_BURN_MILLISECONDS);
    Assert::AreEqual(std::int64_t{10'000}, GameApp::ARRIVAL_THRUSTERS_MILLISECONDS);
    Assert::AreEqual(std::int64_t{6'000}, GameApp::ARRIVAL_TURN_MILLISECONDS);
    Assert::AreEqual(std::int64_t{13'000}, GameApp::ARRIVAL_EMBER_MILLISECONDS);
    Assert::AreEqual(std::int64_t{119'000}, GameApp::ARRIVAL_APPROACH_MILLISECONDS);
    Assert::AreEqual(576.875, GameApp::ARRIVAL_START_METERS);
    Assert::AreEqual(105.125, GameApp::ARRIVAL_START_SPEED_METERS_PER_SECOND);
    Assert::AreEqual(5.125, GameApp::ARRIVAL_CUTOFF_SPEED_METERS_PER_SECOND);
    const Arrival arrival(START);
    Assert::AreEqual(9'617.625, arrival.ShipOutMeters(START), L"Held at its start through the black");
    Assert::AreEqual(9'617.625, arrival.ShipOutMeters(FROM), L"576.875 m and 86 s at 105.125 m/s");
    Assert::AreEqual(576.875, arrival.ShipOutMeters(BURN));
    Assert::AreEqual(25.625, arrival.ShipOutMeters(CUT_OFF), L"5.125 m/s over the thrusters' 10 s, halved");
    Assert::AreEqual(0.0, arrival.ShipOutMeters(DOCKS));
    Assert::AreEqual(0.0, arrival.ShipOutMeters(AT_LOCK));
    // Across the burn's start and the cut-off: a millisecond either side moves it by its speed's millisecond.
    Assert::AreEqual(0.105125, arrival.ShipOutMeters(BURN - 1) - arrival.ShipOutMeters(BURN), 1e-9);
    Assert::AreEqual(0.105125, arrival.ShipOutMeters(BURN) - arrival.ShipOutMeters(BURN + 1), 1e-5);
    Assert::AreEqual(0.005125, arrival.ShipOutMeters(CUT_OFF - 1) - arrival.ShipOutMeters(CUT_OFF), 1e-5);
    Assert::AreEqual(0.005125, arrival.ShipOutMeters(CUT_OFF) - arrival.ShipOutMeters(CUT_OFF + 1), 1e-5);
    // It turns over in the 6 s after the cut-off, then comes in belly first.
    Assert::AreEqual(0.0f, arrival.ShipTurnShare(CUT_OFF));
    Assert::AreEqual(0.5f, arrival.ShipTurnShare(CUT_OFF + GameApp::ARRIVAL_TURN_MILLISECONDS / 2));
    Assert::AreEqual(1.0f, arrival.ShipTurnShare(CUT_OFF + GameApp::ARRIVAL_TURN_MILLISECONDS));
  }

  TEST_METHOD(TheMainEngineBurnsUntilTheCutOffAndNeverWhileTheShipTurnsOver)
  {
    // C-36, D193: the engine burns while it brakes the ship tail first, its nose along the braking, and is out from the
    // cut-off, before the thrusters turn its axis away.
    Arrival arrival(START);
    constexpr float LOCK = 101.0f;
    for (std::int64_t at = START; at < AT_LOCK + 1'000; at += 100)
    {
      const bool burning = at >= BURN && at < CUT_OFF;
      Assert::AreEqual(burning ? 1.0f : 0.0f, arrival.BurnShare(at));
      if (burning)
      {
        const NeuronClient::MeshTransform pose = GameApp::ArrivalShipPose(arrival, 0.0, LOCK, GameApp::StationGeometry{}, at);
        const std::array<float, 3> nose = NeuronClient::MeshPointAt(pose, {0.0f, 0.0f, -1.0f});
        Assert::AreEqual(1.0f, nose[2] - pose[11], 1e-5f, L"Its nose along the braking, out from the station");
      }
    }
    Assert::IsTrue(arrival.BringUp(DRAWN_BACK));
    Assert::AreEqual(0.0f, arrival.BurnShare(DRAWN_BACK + 1'000), L"Nor as the station comes up");
    Arrival skipped(START);
    Assert::AreEqual(1.0f, skipped.BurnShare(BURN + 4'999));
    skipped.Skip(BURN + 5'000);
    Assert::AreEqual(0.0f, skipped.BurnShare(BURN + 5'000), L"Skipped to the lock, out");
  }

  TEST_METHOD(TheCoresTemperatureRisesBeforeTheBurnAndFallsFromTheCutOffAtTheTransientsPace)
  {
    // D327 and D333: 83 K/s up to 2,700 K at the burn's start, at a flow too low to brake the ship; 2,700 K through the
    // burn; from the cut-off, 83 K/s down, through the turn, the rest at the lock, and on.
    Arrival arrival(START);
    Assert::AreEqual(0.0, arrival.CoreHeat(START), L"Cold in the black");
    Assert::AreEqual(0.0, arrival.CoreHeat(BURN - 32'531), L"Cold 32.5 s before the burn");
    Assert::AreEqual(500.0 / 2'700.0, arrival.CoreHeat(BURN - 26'506), 1e-4, L"500 K 26.5 s before");
    Assert::AreEqual(1.0 - 83.0 / 2'700.0, arrival.CoreHeat(BURN - 1'000), 1e-12);
    Assert::AreEqual(1.0, arrival.CoreHeat(BURN));
    Assert::AreEqual(1.0, arrival.CoreHeat(CUT_OFF));
    Assert::AreEqual(1.0 - 83.0 / 2'700.0, arrival.CoreHeat(CUT_OFF + 1'000), 1e-12);
    Assert::AreEqual(1.0 - 830.0 / 2'700.0, arrival.CoreHeat(DOCKS), 1e-12, L"1,870 K at the lock");
    Assert::AreEqual(1.0 - 83.0 * 23.0 / 2'700.0, arrival.CoreHeat(AT_LOCK), 1e-12, L"791 K as the camera draws back");
    Assert::AreEqual(1.0 - 83.0 * 28.0 / 2'700.0, arrival.CoreHeat(AT_LOCK + 5'000), 1e-12, L"And on, docked");
    Assert::AreEqual(0.0, arrival.CoreHeat(AT_LOCK + 60'000));
    // Skipped, or settled by reduced motion, it lands where the course has the camera drawn back, 25.5 s after the
    // cut-off, at the core's temperature there: 583.5 K, whose grey body is under a half level of 255 in every channel,
    // so no ember shows; and under 500 K, where it is no longer drawn, 1.01 s on.
    Arrival skipped(START);
    skipped.Skip(BURN + 5'000);
    const double landed = 1.0 - 83.0 * 25.5 / 2'700.0;
    Assert::AreEqual(landed, skipped.CoreHeat(BURN + 5'000), 1e-12, L"Skipped: the course's temperature at the draw-back");
    for (const double light : GrayBody(landed * 2'700.0))
    {
      Assert::IsTrue(light < 0.5 / 255.0 / 12.92, L"Too cool to give light the eye sees");
    }
    Assert::IsTrue(skipped.CoreHeat(BURN + 6'010) * 2'700.0 < 500.0, L"And not drawn a second on");
  }

  TEST_METHOD(TheEnginesBellNeverComesNearerCommandsFaceThanWhenDocked)
  {
    // D327: the turn is far enough out that the tail swings clear. The bell's outer edge, SeatShip.glb's, at its exit
    // (1.949 m round at 15 m aft) and at its throat end (1.364 m at 12.095 m), stands off the lock's face never less than
    // it does docked, through the whole approach.
    const Arrival arrival(START);
    constexpr float LOCK = 101.0f;
    const GameApp::StationGeometry geometry{};
    const auto nearest = [&](std::int64_t _at)
    {
      const NeuronClient::MeshTransform pose = GameApp::ArrivalShipPose(arrival, 0.0, LOCK, geometry, _at);
      float least = 1.0e9f;
      for (const auto& [radius, aft] : {std::pair{1.949f, 15.0f}, std::pair{1.364f, 12.095f}})
      {
        for (int k = 0; k < 64; ++k)
        {
          const float angle = 6.2831853f * static_cast<float>(k) / 64.0f;
          const std::array<float, 3> point = NeuronClient::MeshPointAt(pose, {radius * std::cos(angle), radius * std::sin(angle), aft});
          least = std::min(least, point[2] - geometry.lock[2]);
        }
      }
      return least;
    };
    const float docked = nearest(AT_LOCK);
    Assert::IsTrue(docked > 0.0f, L"Docked, clear of the face");
    for (std::int64_t at = START; at < AT_LOCK; at += 20)
    {
      Assert::IsTrue(nearest(at) >= docked - 1e-3f, L"Never nearer than docked");
    }
  }

  TEST_METHOD(TheStationIsBroughtUpOnlyAtTheLockAndOnce)
  {
    Arrival arrival(START);
    Assert::IsFalse(arrival.BringUp(START + 5'000), L"Not while the ship comes in");
    Assert::IsTrue(arrival.Phase(START + 5'000) == ArrivalPhase::Approach, L"Which changed nothing");
    Assert::IsTrue(arrival.BringUp(AT_LOCK + 100));
    Assert::IsTrue(arrival.Phase(AT_LOCK + 100) == ArrivalPhase::Rising);
    Assert::IsFalse(arrival.BringUp(AT_LOCK + 200), L"Once");
    Assert::IsTrue(arrival.Phase(AT_LOCK + 100 + GameApp::ARRIVAL_RISE_MILLISECONDS) == ArrivalPhase::Done);
    Assert::IsTrue(arrival.Over(AT_LOCK + 100 + GameApp::ARRIVAL_RISE_MILLISECONDS + GameApp::ARRIVAL_HANDOFF_MILLISECONDS));
  }

  TEST_METHOD(SkippingGoesToTheLockDrawnBackAndThenToTheEndOfTheClimb)
  {
    Arrival arrival(START);
    arrival.Skip(START + 3'000);
    Assert::IsTrue(arrival.Phase(START + 3'000) == ArrivalPhase::Docked);
    Assert::AreEqual(1.0f, arrival.DrawBackShare(START + 3'000));
    Assert::AreEqual(0.0, arrival.ShipOutMeters(START + 3'000), 1e-9);
    Assert::IsFalse(arrival.Moving(START + 3'000), L"At rest, waiting for the player");
    Assert::IsTrue(arrival.BringUp(START + 4'000));
    arrival.Skip(START + 4'500);
    Assert::IsTrue(arrival.Phase(START + 4'500) == ArrivalPhase::Done);
    Assert::AreEqual(1.0f, arrival.LampAt(0.0f, 101.0f, 101.0f, START + 4'500), L"Every lamp lit");
  }

  TEST_METHOD(TheLightClimbsFromCommandToTheKeelAndTheHead)
  {
    Arrival arrival(START);
    constexpr float LOCK = 101.0f;
    constexpr float SPAN = 101.0f;
    Assert::AreEqual(0.0f, arrival.LampAt(LOCK, LOCK, SPAN, DRAWN_BACK), L"Dark until it is brought up");
    Assert::IsTrue(arrival.BringUp(DRAWN_BACK));
    const std::int64_t early = DRAWN_BACK + GameApp::ARRIVAL_CLIMB_MILLISECONDS / 3;
    Assert::IsTrue(arrival.LampAt(LOCK, LOCK, SPAN, early) > arrival.LampAt(0.0f, LOCK, SPAN, early), L"Command before the keel");
    Assert::IsTrue(arrival.LampAt(110.0f, LOCK, SPAN, early) > arrival.LampAt(0.0f, LOCK, SPAN, early), L"The head before the keel");
    Assert::AreEqual(1.0f, arrival.LampAt(0.0f, LOCK, SPAN, DRAWN_BACK + GameApp::ARRIVAL_CLIMB_MILLISECONDS), L"The keel at the end");
    Assert::AreEqual(0.0f, arrival.WorksShare(early), L"The works after the climb");
    Assert::AreEqual(1.0f, arrival.WorksShare(DRAWN_BACK + GameApp::ARRIVAL_RISE_MILLISECONDS));
    Assert::AreEqual(1.0f, arrival.CollarsShare(DRAWN_BACK + GameApp::ARRIVAL_RISE_MILLISECONDS));
  }

  TEST_METHOD(TheArrivalsStationIsD94sStartFromTheSharedRules)
  {
    // The arrival reads nothing of the run, which has not begun: its station is D94's start from CommonLogic's starting
    // levels and CommandSites, at the body the seat is docked at, and it is the station the base screen then draws.
    const CommonLogic::StarSystem valen = CommonLogic::MakeSystem(CommonLogic::SystemKind::Valen);
    GameApp::SeatFeed feed;
    feed.system = &valen;
    feed.location = {valen.FindBody("Cradle").value_or(CommonLogic::BodyId{}), std::nullopt};
    const GameApp::BaseSnapshot base = GameApp::ArrivalBase(feed);
    Assert::AreEqual(std::wstring(L"Cradle"), base.place);
    Assert::AreEqual(static_cast<std::size_t>(CommonLogic::CommandSites(CommonLogic::START_COMMAND_LEVEL)), base.sites.size());
    const GameApp::StationPlan arriving = GameApp::PlanStation(base, GameApp::StationGeometryOf(&StationTable()));
    const GameApp::StationPlan fixture = GameApp::PlanStation(GameApp::BaseFixture(GameApp::BaseFixture::Moment::Start).Snapshot(),
                                                              GameApp::StationGeometryOf(&StationTable()));
    Assert::AreEqual(fixture.sections.size(), arriving.sections.size());
    for (std::size_t section = 0; section < fixture.sections.size(); ++section)
    {
      Assert::IsTrue(arriving.sections[section].kind == fixture.sections[section].kind);
      Assert::IsTrue(arriving.sections[section].module == fixture.sections[section].module);
      Assert::AreEqual(fixture.sections[section].heightMeters, arriving.sections[section].heightMeters);
    }
    Assert::AreEqual(std::size_t{2}, arriving.works.size(), L"The Mine and the Ice works on the ice");
    Assert::AreEqual(fixture.heightMeters, arriving.heightMeters);
  }

  TEST_METHOD(OnlyANewRunOpensOnTheArrival)
  {
    // D298: a run's first launch opens on the arrival; a later launch, which restores the run from its save, opens on
    // the lit station; a client with no server to run beside has no run to arrive at.
    Assert::IsTrue(GameApp::OpensOnArrival(false, true));
    Assert::IsFalse(GameApp::OpensOnArrival(true, true), L"A later launch opens on the lit station");
    Assert::IsFalse(GameApp::OpensOnArrival(false, false));
  }

  TEST_METHOD(HollinIsFullAndOppositeTheStar)
  {
    // D193: at the run's start Cradle is in conjunction on Hollin's sunward side, so Hollin is opposite the star, 4.5
    // degrees across.
    Assert::AreEqual(2.25, GameApp::HollinAngularRadiusRadians() * 180.0 / 3.141592653589793, 0.01);
    const std::array<float, 3> sun = GameApp::ArrivalSunToward(0.0);
    Assert::AreEqual(1.0f, std::sqrt(sun[0] * sun[0] + sun[1] * sun[1] + sun[2] * sun[2]), 1e-5f);
    Assert::IsTrue(sun[2] < -0.5f && sun[1] > 0.0f, L"Ahead of the ship coming in, above the level: the station lit from behind");
  }
};

// The arrival on screen (C-19).
TEST_CLASS(ArrivalScreenTests)
{
public:
  TEST_METHOD(ThePremiseIsToldInThreeLinesOneToAShotOnEveryDevice)
  {
    // D309 and D330: the premise is told in the arrival on every device, as its three sentences, one to a quiet shot, at
    // the top under "Skip"; and never the whole of it at once while the film runs.
    for (const NeuronClient::Size size : {SYSTEM_PHONE, SYSTEM_TABLET, SYSTEM_DESKTOP})
    {
      ArrivalBench bench(size);
      static_cast<void>(bench.RunTo(START + 500));
      Assert::IsFalse(bench.Shows(LINES[0]), L"Black first");
      for (std::size_t index = 0; index < GameApp::ARRIVAL_SHOTS.size(); ++index)
      {
        const GameApp::ArrivalShot& shot = GameApp::ARRIVAL_SHOTS[index];
        if (shot.line == 0)
        {
          continue;
        }
        static_cast<void>(bench.RunTo(START + (shot.lineFromMilliseconds + shot.lineUntilMilliseconds) / 2));
        for (std::size_t line = 0; line < LINES.size(); ++line)
        {
          Assert::AreEqual(line + 1 == shot.line, bench.Shows(LINES[line]), L"The shot's own line, and no other");
        }
        Assert::IsFalse(bench.Shows(PREMISE));
        Assert::IsTrue(bench.Shows(L"Skip"));
        Assert::IsFalse(bench.Shows(L"Bring the station up"), L"No control while the ship flies itself");
        const auto& layout = bench.screen.Layout();
        Assert::IsTrue(layout.premise.has_value() && layout.premise->left >= 0.0f && layout.premise->right <= size.width);
        static_cast<void>(bench.RunTo(START + shot.lineUntilMilliseconds + FRAME_MILLISECONDS));
        Assert::IsFalse(bench.Shows(LINES[shot.line - 1]), L"Gone before the cut");
      }
    }
  }

  TEST_METHOD(EachLineStandsAsLongAsItsWordsTakeToReadAndNeverOverACut)
  {
    // D330: each line stands, whole, at least as long as its words take at the pace the 29 words had in 8 s, besides its
    // fades in and out, and within its shot; each of the three is told once, in order.
    std::uint8_t told = 0;
    for (std::size_t index = 0; index < GameApp::ARRIVAL_SHOTS.size(); ++index)
    {
      const GameApp::ArrivalShot& shot = GameApp::ARRIVAL_SHOTS[index];
      if (shot.line == 0)
      {
        continue;
      }
      Assert::AreEqual(static_cast<std::uint8_t>(told + 1), shot.line, L"In order, once each");
      told = shot.line;
      const std::int64_t reading = LINE_WORDS[shot.line - 1] * 8'000 / 29;
      const std::int64_t whole = shot.lineUntilMilliseconds - shot.lineFromMilliseconds - 2 * GameApp::ARRIVAL_LINE_FADE_MILLISECONDS;
      Assert::IsTrue(whole >= reading, L"Long enough to read");
      Assert::IsTrue(START + shot.lineFromMilliseconds >= ShotFrom(index) && START + shot.lineUntilMilliseconds <= ShotUntil(index),
                     L"Never over a cut");
    }
    Assert::AreEqual(std::uint8_t{3}, told);
    Assert::AreEqual(std::int64_t{29}, LINE_WORDS[0] + LINE_WORDS[1] + LINE_WORDS[2]);
  }

  TEST_METHOD(TheShotsCoverTheFilmInOrderWithoutAGap)
  {
    // D330 and D333: the film is told in its nine shots, eight of them in ARRIVAL_SHOTS and the draw-back to the control
    // after: one shot at every moment from the first frame to the draw-back, each after the last, and in D333's order.
    using Kind = GameApp::ArrivalShotKind;
    constexpr std::array<Kind, 8> ORDER = {Kind::Stars,       Kind::HollinOverNose, Kind::HollinCrossing, Kind::StationAhead,
                                           Kind::IntoTheBell, Kind::BehindCommand,  Kind::Side,           Kind::UpTheBell};
    Assert::AreEqual(ORDER.size(), GameApp::ARRIVAL_SHOTS.size());
    Assert::AreEqual(std::int64_t{0}, GameApp::ARRIVAL_SHOTS.front().fromMilliseconds, L"From the first frame");
    for (std::size_t index = 0; index < ORDER.size(); ++index)
    {
      Assert::IsTrue(GameApp::ARRIVAL_SHOTS[index].kind == ORDER[index]);
      Assert::IsTrue(ShotUntil(index) > ShotFrom(index), L"Each runs a while");
    }
    const Arrival arrival(START);
    std::size_t last = 0;
    for (std::int64_t at = START; at <= AT_LOCK + 1'000; at += 10)
    {
      const std::size_t shot = arrival.ShotIndex(at);
      Assert::IsTrue(shot == last || shot == last + 1, L"In order, none left out");
      Assert::IsTrue(at >= ShotFrom(shot) && (at < ShotUntil(shot) || shot + 1 == GameApp::ARRIVAL_SHOTS.size()));
      last = shot;
    }
    Assert::AreEqual(GameApp::ARRIVAL_SHOTS.size() - 1, last, L"The last holds through the draw-back");
    // The warm-up has its shot before the burn, and the burn is seen from behind Command (D333).
    Assert::IsTrue(ShotFrom(ShotOf(Kind::BehindCommand)) < BURN && ShotUntil(ShotOf(Kind::IntoTheBell)) < BURN);
    Assert::IsTrue(ShotFrom(ShotOf(Kind::UpTheBell)) >= DOCKS, L"The ember once docked");
  }

  TEST_METHOD(TheWreckCrossesHollinsFaceInTheThirdShotOnEverySize)
  {
    // D330: the camera's own motion along the course carries the wreck across Hollin's full disc, in 4 to 6 s, in the
    // frame; far enough off that it is a small part of the disc.
    const StartStation station;
    const Arrival arrival(START);
    const std::size_t crossing = ShotOf(GameApp::ArrivalShotKind::HollinCrossing);
    for (const NeuronClient::Size size : {SYSTEM_PHONE, SYSTEM_TABLET, SYSTEM_DESKTOP})
    {
      std::optional<std::int64_t> first;
      std::int64_t last = 0;
      for (std::int64_t at = ShotFrom(crossing); at < ShotUntil(crossing); at += 10)
      {
        const GameApp::ArrivalCamera camera = CameraAt(arrival, station, size, at);
        const std::array<float, 3> sun = GameApp::ArrivalSunToward(GameApp::STATION_REST_RADIANS);
        const std::optional<NeuronClient::Point> seenHollin = camera.SkyAt({-sun[0], -sun[1], -sun[2]});
        Assert::IsTrue(seenHollin.has_value() && NeuronClient::Rect{0.0f, 0.0f, size.width, size.height}.Contains(*seenHollin));
        const NeuronClient::Point hollin = seenHollin.value_or(NeuronClient::Point{});
        const float radius = camera.FocalPixels() * static_cast<float>(std::tan(GameApp::HollinAngularRadiusRadians()));
        float least = 1.0e9f;
        float most = -1.0e9f;
        bool inside = true;
        for (const std::array<double, 3>& corner : WreckCorners(station, at))
        {
          const std::optional<NeuronClient::Point> point = camera.ScreenAt(corner);
          const NeuronClient::Point seen = point.value_or(NeuronClient::Point{-1.0e9f, -1.0e9f});
          const float away = std::hypot(seen.x - hollin.x, seen.y - hollin.y);
          inside = inside && away < radius;
          least = std::min(least, seen.x);
          most = std::max(most, seen.x);
        }
        if (inside)
        {
          first = first.value_or(at);
          last = at;
          Assert::IsTrue(most - least < radius * 0.5f, L"A small part of the disc");
        }
      }
      Assert::IsTrue(first.has_value(), L"It crosses the disc");
      const double seconds = static_cast<double>(last - first.value_or(last)) / 1000.0;
      Assert::IsTrue(seconds >= 4.0 && seconds <= 6.0, L"In 4 to 6 s");
    }
  }

  TEST_METHOD(TheWreckIsNeverInTheFrameBehindCommand)
  {
    // D333: from behind Command the hero ship is the only speck: no corner of the wreck's hull is in the frame, nor near
    // its edge, at any moment of the shot on any size.
    const StartStation station;
    const Arrival arrival(START);
    const std::size_t behind = ShotOf(GameApp::ArrivalShotKind::BehindCommand);
    for (const NeuronClient::Size size : {SYSTEM_PHONE, SYSTEM_TABLET, SYSTEM_DESKTOP})
    {
      const NeuronClient::Rect around = {-size.width * 0.02f, -size.height * 0.02f, size.width * 1.02f, size.height * 1.02f};
      for (std::int64_t at = ShotFrom(behind); at < ShotUntil(behind); at += FRAME_MILLISECONDS)
      {
        const GameApp::ArrivalCamera camera = CameraAt(arrival, station, size, at);
        for (const std::array<double, 3>& corner : WreckCorners(station, at))
        {
          const std::optional<NeuronClient::Point> point = camera.ScreenAt(corner);
          Assert::IsFalse(point.has_value() && around.Contains(*point), L"The wreck out of the frame");
        }
      }
    }
  }

  TEST_METHOD(TheThroatIsSeenWholeAndUnhiddenUpTheBellBeforeTheBurnAndDocked)
  {
    // D333: in the warm-up's shot and the ember's, the bookends, the camera stands within 17.8 degrees of the engine's
    // axis, from which the core's face shows whole through the throat; outside every part of the station, and with none
    // of them between it and the throat; and the throat in the middle of the frame, a disc a good part of it.
    const StartStation station;
    const Arrival arrival(START);
    std::vector<NeuronClient::MeshInstance> parts = GameApp::StationInstances(StationTable(), station.plan, GameApp::STATION_REST_RADIANS);
    const auto inside = [](const NeuronClient::MeshInstance& _instance, const std::array<double, 3>& _point)
    {
      // The point in the part's own space: its rows' rotation undone, as they are rigid.
      const NeuronClient::MeshTransform& world = _instance.world;
      const std::array<double, 3> from = {_point[0] - world[3], _point[1] - world[7], _point[2] - world[11]};
      const NeuronClient::ModelPart& part = StationTable().parts[_instance.part];
      for (std::size_t axis = 0; axis < 3; ++axis)
      {
        const double local = from[0] * world[axis] + from[1] * world[4 + axis] + from[2] * world[8 + axis];
        if (local < part.boundsMin[axis] || local > part.boundsMax[axis])
        {
          return false;
        }
      }
      return true;
    };
    for (const GameApp::ArrivalShotKind kind : {GameApp::ArrivalShotKind::IntoTheBell, GameApp::ArrivalShotKind::UpTheBell})
    {
      const std::size_t shot = ShotOf(kind);
      for (const NeuronClient::Size size : {SYSTEM_PHONE, SYSTEM_TABLET, SYSTEM_DESKTOP})
      {
        for (std::int64_t at = ShotFrom(shot); at < ShotUntil(shot); at += 250)
        {
          const GameApp::ArrivalCamera camera = CameraAt(arrival, station, size, at);
          const NeuronClient::MeshTransform exit =
            GameApp::ArrivalExhaustPose(arrival, GameApp::STATION_REST_RADIANS, station.lock, station.plan.geometry, at);
          const std::array<float, 3> face = NeuronClient::MeshPointAt(exit, {0.0f, 0.0f, -2.905f});
          const std::array<float, 3> rim = NeuronClient::MeshPointAt(exit, {0.756f, 0.0f, -2.905f});
          const std::array<double, 3> throat = {face[0], face[1], face[2]};
          const std::array<double, 3> axis = {exit[3] - throat[0], exit[7] - throat[1], exit[11] - throat[2]};
          const std::array<double, 3>& eye = camera.Eye();
          const std::array<double, 3> toEye = {eye[0] - throat[0], eye[1] - throat[1], eye[2] - throat[2]};
          const double cosine = (axis[0] * toEye[0] + axis[1] * toEye[1] + axis[2] * toEye[2]) /
                                (std::hypot(axis[0], axis[1], axis[2]) * std::hypot(toEye[0], toEye[1], toEye[2]));
          Assert::IsTrue(std::acos(cosine) * 180.0 / 3.14159265358979 < 17.8, L"The core's face whole");
          const std::optional<NeuronClient::Point> middle = camera.ScreenAt(throat);
          const std::optional<NeuronClient::Point> edge = camera.ScreenAt({rim[0], rim[1], rim[2]});
          Assert::IsTrue(middle.has_value() && edge.has_value());
          const NeuronClient::Point center = middle.value_or(NeuronClient::Point{});
          Assert::AreEqual(size.width * 0.5f, center.x, 1.0f, L"In the middle of the frame");
          Assert::AreEqual(size.height * 0.5f, center.y, 1.0f);
          const NeuronClient::Point onRim = edge.value_or(NeuronClient::Point{});
          Assert::IsTrue(std::hypot(onRim.x - center.x, onRim.y - center.y) > std::min(size.width, size.height) * 0.04f,
                         L"A disc a good part of the frame");
          for (const NeuronClient::MeshInstance& part : parts)
          {
            for (int step = 0; step <= 200; ++step)
            {
              const double share = static_cast<double>(step) / 200.0;
              const std::array<double, 3> point = {eye[0] + (throat[0] - eye[0]) * share, eye[1] + (throat[1] - eye[1]) * share,
                                                   eye[2] + (throat[2] - eye[2]) * share};
              Assert::IsFalse(inside(part, point), L"Nothing of the station in the way, nor round the camera");
            }
          }
        }
      }
    }
  }

  TEST_METHOD(TheStationAndTheSeatsShipAreDrawnFromTheTable)
  {
    ArrivalBench bench;
    static_cast<void>(bench.RunTo(START + 8'000));
    Assert::AreEqual(std::size_t{1}, bench.Draw().MeshPasses().size());
    const auto& meshes = bench.Draw().Meshes();
    const std::optional<std::size_t> ship = StationTable().Find(static_cast<std::uint32_t>(NeuronClient::StationPart::SeatShip));
    Assert::IsTrue(ship.has_value());
    const auto hull = std::ranges::find_if(meshes, [&](const NeuronClient::MeshInstance& _mesh) { return _mesh.part == *ship; });
    Assert::IsTrue(hull != meshes.end(), L"The seat's own ship (D302)");
    Assert::AreEqual(1.0f, hull->lamp, L"Its running lights lit");
    // While the station is dark, its only light is reflected sunlight (D193): no lamp and no ambient.
    const std::optional<std::size_t> exhaust = StationTable().Find(static_cast<std::uint32_t>(NeuronClient::StationPart::Exhaust));
    for (const NeuronClient::MeshInstance& mesh : meshes)
    {
      if (mesh.part != *ship && (!exhaust.has_value() || mesh.part != *exhaust))
      {
        Assert::AreEqual(0.0f, mesh.lamp, L"No lamp on the dark station");
      }
    }
    const NeuronClient::MeshScene& scene = bench.Draw().MeshPasses().front().scene;
    Assert::AreEqual(0.0f, scene.ambient[0] + scene.ambient[1] + scene.ambient[2]);
    Assert::IsTrue(scene.starColor == GameApp::LinearFromDisplay(GameApp::STATION_STAR_COLOR),
                   L"The star's light, at the body's exposure, decoded to light (C-25)");
  }

  TEST_METHOD(TheCoreGlowsThroughTheThroatAndCoolsAfterTheCutOff)
  {
    // C-36, D333: the core's face, seen through the throat, on the ship's engine: warming before the burn, at the core's
    // temperature through it, then cooling as the core's power comes down, and gone while it is too cool to give light
    // the eye sees.
    ArrivalBench bench;
    const std::optional<std::size_t> hot = StationTable().Find(static_cast<std::uint32_t>(NeuronClient::StationPart::Exhaust));
    const std::optional<std::size_t> ship = StationTable().Find(static_cast<std::uint32_t>(NeuronClient::StationPart::SeatShip));
    Assert::IsTrue(hot.has_value() && ship.has_value());
    const auto find = [&](std::optional<std::size_t> _part) -> std::optional<NeuronClient::MeshInstance>
    {
      const auto& meshes = bench.Draw().Meshes();
      const auto found = std::ranges::find_if(meshes, [&](const NeuronClient::MeshInstance& _mesh) { return _mesh.part == *_part; });
      return found == meshes.end() ? std::nullopt : std::optional<NeuronClient::MeshInstance>(*found);
    };
    const GameApp::Arrival course(START);
    static_cast<void>(bench.RunTo(BURN - 27'000));
    Assert::IsFalse(find(hot).has_value(), L"Under 500 K before the warm-up: not drawn");
    for (const std::int64_t until : {BURN - 10'000, CUT_OFF - 3'000, DOCKS + 1'000, AT_LOCK + 1'000})
    {
      static_cast<void>(bench.RunTo(until));
      const std::optional<NeuronClient::MeshInstance> foundCore = find(hot);
      const std::optional<NeuronClient::MeshInstance> foundHull = find(ship);
      Assert::IsTrue(foundCore.has_value() && foundHull.has_value());
      const NeuronClient::MeshInstance core = foundCore.value_or(NeuronClient::MeshInstance{});
      const NeuronClient::MeshInstance hull = foundHull.value_or(NeuronClient::MeshInstance{});
      Assert::AreEqual(static_cast<float>(course.CoreHeat(until)), core.lamp);
      Assert::IsTrue((core.flags & NeuronClient::MESH_INSTANCE_HOT) != 0);
      const std::array<float, 3> exit = NeuronClient::MeshPointAt(hull.world, {0.0f, 0.0f, GameApp::SEAT_SHIP_NOZZLE_EXIT_METERS});
      Assert::AreEqual(exit[2], core.world[11], 1e-3f, L"At the bell's exit");
    }
    bench.now = AT_LOCK + 20'000;
    static_cast<void>(bench.Frame());
    Assert::IsFalse(find(hot).has_value(), L"Under 500 K 26.5 s after the cut-off: not drawn");
  }

  TEST_METHOD(TheEngineIsHeardFromTheBellsExitWhileItBurnsAndFromAheadOfTheEar)
  {
    // ADR-082, D328: the ear is the camera, and the engine is heard from where the core's face is drawn, its bell's exit,
    // while it burns: from the burn's start to the cut-off, and never before or after. It is ahead of the ear all the way,
    // so that it is heard from where it is seen.
    for (const NeuronClient::Size size : {SYSTEM_PHONE, SYSTEM_TABLET, SYSTEM_DESKTOP})
    {
      ArrivalBench bench(size);
      const std::optional<std::size_t> hot = StationTable().Find(static_cast<std::uint32_t>(NeuronClient::StationPart::Exhaust));
      Assert::IsTrue(hot.has_value());
      const std::int64_t cutOff = CUT_OFF;
      static_cast<void>(bench.RunTo(BURN - 100));
      Assert::AreEqual(0.0f, bench.screen.Hearing().burn, L"Not while the ship coasts and the core warms");
      std::size_t sampled = 0;
      for (std::int64_t until = BURN + 100; until < cutOff; until += 500)
      {
        static_cast<void>(bench.RunTo(until));
        const GameApp::ArrivalHearing& hearing = bench.screen.Hearing();
        Assert::AreEqual(1.0f, hearing.burn, L"It burns from the burn's start to the cut-off");
        const auto& meshes = bench.Draw().Meshes();
        const auto core = std::ranges::find_if(meshes, [&](const NeuronClient::MeshInstance& _mesh) { return _mesh.part == *hot; });
        Assert::IsTrue(core != meshes.end());
        Assert::AreEqual(static_cast<double>(core->world[3]), hearing.engine[0], 1e-3, L"Heard from the bell's exit");
        Assert::AreEqual(static_cast<double>(core->world[7]), hearing.engine[1], 1e-3);
        Assert::AreEqual(static_cast<double>(core->world[11]), hearing.engine[2], 1e-3);
        const std::array<double, 3> toward = {hearing.engine[0] - hearing.ear[0], hearing.engine[1] - hearing.ear[1],
                                              hearing.engine[2] - hearing.ear[2]};
        const double distance = std::hypot(toward[0], toward[1], toward[2]);
        const double ahead =
          (toward[0] * hearing.earForward[0] + toward[1] * hearing.earForward[1] + toward[2] * hearing.earForward[2]) / distance;
        Assert::IsTrue(ahead > 0.9, L"Ahead of the ear");
        Assert::AreEqual(1.0, std::hypot(hearing.earForward[0], hearing.earForward[1], hearing.earForward[2]), 1e-9);
        Assert::AreEqual(0.0,
                         hearing.earForward[0] * hearing.earUp[0] + hearing.earForward[1] * hearing.earUp[1] +
                           hearing.earForward[2] * hearing.earUp[2],
                         1e-9, L"Up is square to forward");
        ++sampled;
      }
      Assert::AreEqual<std::size_t>(20, sampled);
      static_cast<void>(bench.RunTo(cutOff + 1));
      Assert::AreEqual(0.0f, bench.screen.Hearing().burn, L"Cut off");
      static_cast<void>(bench.RunTo(AT_LOCK + 1'000));
      Assert::AreEqual(0.0f, bench.screen.Hearing().burn, L"Docked");
    }
  }

  TEST_METHOD(TheEnginesVelocityIsTheCoursesAndTheBlackHearsItsFirstMoment)
  {
    // ADR-082: the engine's pitch follows the ship's own speed, from the course's closed form (D327, D330): 105.125 m/s
    // through the coast, less 10 m/s² for each second of the burn. In the black the ship is held at its start, and is heard
    // at the approach's first moment, so that the pitch does not jump as the stars come up.
    ArrivalBench bench;
    const auto speed = [&](std::int64_t _at)
    {
      bench.now = _at;
      static_cast<void>(bench.Frame());
      const std::array<double, 3>& velocity = bench.screen.Hearing().engineVelocity;
      return std::hypot(velocity[0], velocity[1], velocity[2]);
    };
    // A central difference over 40 ms either side of a moment in the approach: exact for the burn's quadratic.
    Assert::AreEqual(105.125, speed(START + 100), 0.01, L"In the black: the approach's first moment");
    Assert::AreEqual(105.125, speed(FROM - 1), 0.01);
    Assert::AreEqual(105.125, speed(FROM + 40'000), 0.01, L"Coasting");
    Assert::AreEqual(105.125 - 10.0 * 2.0, speed(BURN + 2'000), 0.01);
    Assert::AreEqual(105.125 - 10.0 * 7.5, speed(BURN + 7'500), 0.01);
    Assert::AreEqual(0.0, speed(AT_LOCK + 1'000), 1e-6, L"At rest at the lock");
  }

  TEST_METHOD(ASkippedArrivalHearsNoEngine)
  {
    // ADR-082: skipped from the black or the approach, the ship is at the lock and its engine has cut off.
    ArrivalBench bench;
    static_cast<void>(bench.RunTo(BURN + 3'000));
    Assert::AreEqual(1.0f, bench.screen.Hearing().burn);
    NeuronClient::InputEvent escape;
    escape.kind = NeuronClient::InputKind::KeyDown;
    escape.key = NeuronClient::Key::Escape;
    static_cast<void>(bench.Frame({escape}));
    static_cast<void>(bench.RunTo(BURN + 3'100));
    Assert::AreEqual(0.0f, bench.screen.Hearing().burn);
  }

  TEST_METHOD(ThePremiseNeverCoversTheStationTheShipOrTheWreckWhileItStands)
  {
    // C-36, D330: each line stands near the top under "Skip", in the sky above what its shot shows. At every half second a
    // line stands, on every size, it covers neither the station's box nor the ship's where they are wholly in front of
    // the camera, nor the wreck's middle.
    for (const NeuronClient::Size size : {SYSTEM_PHONE, SYSTEM_TABLET, SYSTEM_DESKTOP})
    {
      ArrivalBench bench(size);
      std::size_t sampled = 0;
      for (std::int64_t at = FROM + 500; at < AT_LOCK; at += 500)
      {
        static_cast<void>(bench.RunTo(at));
        const GameApp::ArrivalLayout& layout = bench.screen.Layout();
        if (!layout.premise.has_value())
        {
          continue;
        }
        ++sampled;
        const NeuronClient::Rect& premise = *layout.premise;
        Assert::IsTrue(premise.bottom < size.height * 0.4f, L"Near the top");
        for (const std::optional<NeuronClient::Rect>& found : {layout.shipBox, layout.stationBox})
        {
          if (!found.has_value())
          {
            continue;
          }
          const NeuronClient::Rect box = *found;
          const bool covers = premise.left < box.right && box.left < premise.right && premise.top < box.bottom && box.top < premise.bottom;
          Assert::IsFalse(covers, L"The premise clear of the station and the ship");
        }
        Assert::IsFalse(layout.wreck.has_value() && premise.Contains(layout.wreck.value_or(NeuronClient::Point{})), L"And of the wreck");
      }
      Assert::IsTrue(sampled >= 60, L"Its three lines stand some 32 s in all");
    }
  }

  TEST_METHOD(FromTheSideTheShipDocksSmallWithCommandsLockInTheFrameOnEverySize)
  {
    // C-36's phone rule in D330's side shot: Command's lock stays in the frame, and the whole ship is in it with room round
    // it, no wider than half of it, through the turn-over and the docking, on every size.
    ArrivalBench bench(SYSTEM_PHONE);
    const StartStation station;
    const Arrival course(START);
    const std::size_t side = ShotOf(GameApp::ArrivalShotKind::Side);
    Assert::IsTrue(ShotFrom(side) <= CUT_OFF && ShotUntil(side) > DOCKS, L"The turn-over and the docking in the shot");
    for (const NeuronClient::Size size : {SYSTEM_PHONE, SYSTEM_TABLET, SYSTEM_DESKTOP})
    {
      ArrivalBench sized(size);
      const NeuronClient::Rect frame = {0.0f, 0.0f, size.width, size.height};
      const float margin = size.width * 0.05f;
      for (std::int64_t at = ShotFrom(side); at < ShotUntil(side); at += 250)
      {
        static_cast<void>(sized.RunTo(at));
        const std::optional<NeuronClient::Rect>& found = sized.screen.Layout().shipBox;
        Assert::IsTrue(found.has_value(), L"The ship wholly in front of the camera");
        const NeuronClient::Rect ship = found.value_or(NeuronClient::Rect{});
        Assert::IsTrue(ship.left >= margin && ship.top >= margin && ship.right <= frame.right - margin &&
                         ship.bottom <= frame.bottom - margin,
                       L"The whole ship in the frame, with room round it");
        Assert::IsTrue(ship.Width() <= frame.Width() * 0.5f, L"No wider than half the frame");
        const double out = static_cast<double>(station.plan.geometry.lock[2]);
        const std::optional<NeuronClient::Point> face =
          CameraAt(course, station, size, at)
            .ScreenAt({std::sin(GameApp::STATION_REST_RADIANS) * out, station.lock, std::cos(GameApp::STATION_REST_RADIANS) * out});
        Assert::IsTrue(face.has_value() && frame.Contains(*face), L"Command's lock in the frame");
      }
    }
  }

  TEST_METHOD(TheCoresFaceIsSeenFromBehindCommandWhileTheShipBrakesAndHiddenOnceItTurns)
  {
    // C-36: the bell shows the core's face whole within 17.8 degrees of the engine's axis and none of it past 40.1. From
    // behind Command the camera is within the first while the ship is far, within the second to the shot's end, and the
    // side shot's camera is past the second as the ship turns over.
    const StartStation station;
    const Arrival arrival(START);
    const auto offAxisDegrees = [&](double _aspect, std::int64_t _at)
    {
      const GameApp::ArrivalView view =
        GameApp::ArrivalViewAt(arrival, station.plan, GameApp::STATION_REST_RADIANS, _aspect, 0.0, 0.0, _at);
      const NeuronClient::MeshTransform exit =
        GameApp::ArrivalExhaustPose(arrival, GameApp::STATION_REST_RADIANS, station.lock, station.plan.geometry, _at);
      const std::array<float, 3> downstream = NeuronClient::MeshPointAt(exit, {0.0f, 0.0f, 1.0f});
      const std::array<double, 3> axis = {downstream[0] - exit[3], downstream[1] - exit[7], downstream[2] - exit[11]};
      const std::array<double, 3> toEye = {view.eye[0] - exit[3], view.eye[1] - exit[7], view.eye[2] - exit[11]};
      const double length = std::sqrt(toEye[0] * toEye[0] + toEye[1] * toEye[1] + toEye[2] * toEye[2]);
      return std::acos((axis[0] * toEye[0] + axis[1] * toEye[1] + axis[2] * toEye[2]) / length) * 180.0 / 3.14159265358979;
    };
    const std::size_t behind = ShotOf(GameApp::ArrivalShotKind::BehindCommand);
    for (const NeuronClient::Size size : {SYSTEM_PHONE, SYSTEM_TABLET, SYSTEM_DESKTOP})
    {
      const double aspect = static_cast<double>(size.width) / static_cast<double>(size.height);
      for (std::int64_t at = ShotFrom(behind); at < ShotUntil(behind); at += 500)
      {
        Assert::IsTrue(offAxisDegrees(aspect, at) < (at <= BURN + 4'500 ? 17.8 : 40.1), L"The core's face whole far out, then some of it");
      }
      Assert::IsTrue(offAxisDegrees(aspect, CUT_OFF + GameApp::ARRIVAL_TURN_MILLISECONDS / 2) > 40.1, L"None of it as the ship turns over");
    }
  }

  TEST_METHOD(ReducedMotionWaitsAtTheLockForAnExplicitStart)
  {
    ArrivalBench bench(SYSTEM_PHONE);
    bench.reducedMotion = true;
    const auto first = bench.Frame();
    Assert::IsFalse(first.begun);
    // Settled at the lock at the course's moment there: the core 583.5 K, too cool to show (D193).
    const std::optional<std::size_t> hot = StationTable().Find(static_cast<std::uint32_t>(NeuronClient::StationPart::Exhaust));
    for (const NeuronClient::MeshInstance& mesh : bench.Draw().Meshes())
    {
      if (hot.has_value() && mesh.part == *hot)
      {
        for (const double light : GrayBody(static_cast<double>(mesh.lamp) * 2'700.0))
        {
          Assert::IsTrue(light < 0.5 / 255.0 / 12.92, L"No ember shows");
        }
      }
    }
    Assert::IsFalse(first.redrawAfterMilliseconds.has_value());
    Assert::IsTrue(bench.Shows(PREMISE));
    Assert::IsTrue(bench.Shows(L"Bring the station up"));
    Assert::IsFalse(bench.Shows(L"Skip"));
    bench.now += 60'000;
    Assert::IsFalse(bench.Frame().begun);
    NeuronClient::InputEvent enter;
    enter.kind = NeuronClient::InputKind::KeyDown;
    enter.key = NeuronClient::Key::Enter;
    const auto started = bench.Frame({enter});
    Assert::IsTrue(started.begun);
    Assert::IsTrue(bench.Shows(L"Bring the station up"), L"The last arrival frame still carries its control");
    Assert::IsTrue(started.redrawAfterMilliseconds == 0);
    Assert::IsFalse(bench.screen.Covers(bench.now));
    Assert::IsFalse(bench.Frame({enter}).begun);
  }

  TEST_METHOD(TheOneControlBringsTheStationUpAndTheRunBeginsOnce)
  {
    ArrivalBench bench;
    std::vector<GameApp::ArrivalResult> results = bench.RunTo(DRAWN_BACK + 100);
    Assert::IsFalse(std::ranges::any_of(results, [](const GameApp::ArrivalResult& _result) { return _result.begun; }));
    Assert::IsTrue(bench.Shows(L"Bring the station up"));
    Assert::IsFalse(bench.Shows(PREMISE), L"The premise has gone as the camera drew back");
    const std::optional<NeuronClient::Rect> control = bench.screen.Layout().bringUp;
    Assert::IsTrue(control.has_value());
    const GameApp::ArrivalResult pressed = bench.TapAt(control.value_or(NeuronClient::Rect{}).Center());
    Assert::IsTrue(pressed.begun, L"The run begins at this moment (D298)");
    Assert::IsTrue(bench.screen.Phase(bench.now) == ArrivalPhase::Rising);
    results = bench.RunTo(bench.now + GameApp::ARRIVAL_RISE_MILLISECONDS + GameApp::ARRIVAL_HANDOFF_MILLISECONDS);
    Assert::IsFalse(std::ranges::any_of(results, [](const GameApp::ArrivalResult& _result) { return _result.begun; }), L"Once");
    Assert::IsFalse(bench.screen.Covers(bench.now), L"The base screen takes over");
  }

  TEST_METHOD(EnterBringsTheStationUpAndEscapeSkips)
  {
    // The desktop works everything from the keys (MvpPlan 3.10), and so does the application's smoke test.
    ArrivalBench bench;
    static_cast<void>(bench.RunTo(START + 2'000));
    NeuronClient::InputEvent escape;
    escape.kind = NeuronClient::InputKind::KeyDown;
    escape.key = NeuronClient::Key::Escape;
    static_cast<void>(bench.Frame({escape}));
    Assert::IsTrue(bench.screen.Phase(bench.now) == ArrivalPhase::Docked);
    NeuronClient::InputEvent enter;
    enter.kind = NeuronClient::InputKind::KeyDown;
    enter.key = NeuronClient::Key::Enter;
    bench.now += FRAME_MILLISECONDS;
    Assert::IsTrue(bench.Frame({enter}).begun);
  }

  TEST_METHOD(ALookRoundMovesALineAsideOnceItHasBeenRead)
  {
    // A line is not moved before its words have been read; after, a look round fades it aside so that it hides nothing
    // the player turns to find (C-36, D330). The third line's shot: let go before it is laid in, the view has eased home,
    // STATION_HOLD and STATION_EASE on, before it has been read.
    const GameApp::ArrivalShot& shot = GameApp::ARRIVAL_SHOTS[ShotOf(GameApp::ArrivalShotKind::StationAhead)];
    const std::int64_t laid = START + shot.lineFromMilliseconds;
    const std::int64_t read = laid + LINE_WORDS[2] * 8'000 / 29;
    {
      ArrivalBench bench(SYSTEM_PHONE);
      static_cast<void>(bench.RunTo(laid + 600));
      bench.Drag(500.0f, 0.0f);
      Assert::IsTrue(bench.Shows(LINES[2]), L"Not before it has been read");
    }
    ArrivalBench bench(SYSTEM_PHONE);
    static_cast<void>(bench.RunTo(read - GameApp::STATION_HOLD_MILLISECONDS - GameApp::STATION_EASE_MILLISECONDS - 300));
    bench.Drag(500.0f, 0.0f);
    static_cast<void>(bench.RunTo(read + 100));
    Assert::IsTrue(bench.Shows(LINES[2]), L"Eased home, and read");
    bench.Drag(500.0f, 0.0f);
    Assert::IsFalse(bench.Shows(LINES[2]), L"Aside for the look round");
  }

  TEST_METHOD(ACutBringsTheFreeLookHome)
  {
    // D330, the leader's reading: a drag turns the camera within a shot, and the next shot opens on its own camera.
    ArrivalBench bench;
    const std::size_t nose = ShotOf(GameApp::ArrivalShotKind::HollinOverNose);
    static_cast<void>(bench.RunTo(ShotUntil(nose) - 1'000));
    bench.Drag(600.0f, 0.0f);
    Assert::IsTrue(bench.screen.LookYawRadians() > 0.3, L"Looking round");
    static_cast<void>(bench.RunTo(ShotUntil(nose) + FRAME_MILLISECONDS));
    Assert::AreEqual(0.0, bench.screen.LookYawRadians(), L"Home at the cut");
    Assert::AreEqual(0.0, bench.screen.LookPitchRadians());
  }

  TEST_METHOD(NoFrameOfTheFilmBeginsTheRunButTheOneControl)
  {
    // D298 and D330: the run begins, and with it the music, only when the station is brought up: no frame of the film
    // begins it, nor a skip, nor the draw-back. The client starts the background on that frame's result (ADR-082).
    for (const bool skip : {false, true})
    {
      ArrivalBench bench;
      if (skip)
      {
        static_cast<void>(bench.RunTo(BURN));
        NeuronClient::InputEvent escape;
        escape.kind = NeuronClient::InputKind::KeyDown;
        escape.key = NeuronClient::Key::Escape;
        Assert::IsFalse(bench.Frame({escape}).begun);
      }
      const std::vector<GameApp::ArrivalResult> results = bench.RunTo(DRAWN_BACK + 1'000);
      Assert::IsFalse(std::ranges::any_of(results, [](const GameApp::ArrivalResult& _result) { return _result.begun; }));
      const GameApp::ArrivalResult pressed = bench.TapAt(bench.screen.Layout().bringUp.value_or(NeuronClient::Rect{}).Center());
      Assert::IsTrue(pressed.begun, L"The lights, and the music with them");
    }
  }

  TEST_METHOD(EveryFrameOfTheArrivalDrawsText)
  {
    // The application's smoke test fails a frame with no glyphs, and presses Escape, Enter and Escape from an empty run
    // folder: every frame the arrival draws, the frames those keys land on among them, carries text.
    ArrivalBench bench;
    const auto key = [&](NeuronClient::Key _key)
    {
      NeuronClient::InputEvent down;
      down.kind = NeuronClient::InputKind::KeyDown;
      down.key = _key;
      bench.now += FRAME_MILLISECONDS;
      static_cast<void>(bench.Frame({down}));
      Assert::IsFalse(bench.Draw().Texts().empty());
    };
    for (std::int64_t at = START; at < START + 2'000; at += FRAME_MILLISECONDS)
    {
      bench.now = at;
      static_cast<void>(bench.Frame());
      Assert::IsFalse(bench.Draw().Texts().empty(), L"The black carries Skip");
    }
    key(NeuronClient::Key::Escape);
    key(NeuronClient::Key::Enter);
    for (int frame = 0; frame < 20; ++frame)
    {
      bench.now += FRAME_MILLISECONDS;
      static_cast<void>(bench.Frame());
      Assert::IsFalse(bench.Draw().Texts().empty(), L"The climb carries Skip");
    }
    key(NeuronClient::Key::Escape);
    Assert::IsFalse(bench.screen.Covers(bench.now), L"The base screen draws the next frame");
  }

  TEST_METHOD(TheSkipButtonSkipsTheApproach)
  {
    ArrivalBench bench(SYSTEM_PHONE);
    static_cast<void>(bench.RunTo(START + 4'000));
    const std::optional<NeuronClient::Rect> skip = bench.screen.Layout().skip;
    Assert::IsTrue(skip.has_value());
    static_cast<void>(bench.TapAt(skip.value_or(NeuronClient::Rect{}).Center()));
    Assert::IsTrue(bench.screen.Phase(bench.now) == ArrivalPhase::Docked);
    static_cast<void>(bench.Frame());
    Assert::IsTrue(bench.Shows(L"Bring the station up"));
  }

  TEST_METHOD(TheArrivalDrawsAtTheDisplaysPaceAndStopsWhenItRests)
  {
    // D306, ADR-072: it animates, so it asks for every frame the display gives while it runs, and for none once it
    // rests at the lock waiting for the player.
    ArrivalBench bench;
    for (const GameApp::ArrivalResult& result : bench.RunTo(DRAWN_BACK - 1))
    {
      Assert::IsTrue(result.redrawAfterMilliseconds == GameApp::STATION_FRAME_MILLISECONDS);
    }
    static_cast<void>(bench.RunTo(DRAWN_BACK + 200));
    Assert::IsFalse(bench.Frame().redrawAfterMilliseconds.has_value(), L"At rest");
    const GameApp::ArrivalResult pressed = bench.TapAt(bench.screen.Layout().bringUp.value_or(NeuronClient::Rect{}).Center());
    Assert::IsTrue(pressed.redrawAfterMilliseconds == GameApp::STATION_FRAME_MILLISECONDS, L"The climb moves");
  }

  TEST_METHOD(TheFreeLookTurnsTheCameraAndTheSkyWithItAndTheShipFliesOn)
  {
    // The player may drag to look round; it moves the camera, so the sky, Hollin and the light go round together; the
    // ship flies itself.
    ArrivalBench looked;
    ArrivalBench still;
    static_cast<void>(looked.RunTo(START + 6'000));
    static_cast<void>(still.RunTo(START + 6'000));
    looked.Drag(600.0f, 0.0f);
    static_cast<void>(still.Frame());
    Assert::IsTrue(looked.screen.LookYawRadians() > 0.3, L"A drag to the right turns the view to the left");
    const auto basis = [](const ArrivalBench& _bench)
    {
      for (const NeuronClient::ShapeInstance& shape : _bench.Draw().Shapes())
      {
        if (shape.kind == NeuronClient::ShapeKind::Backdrop)
        {
          return true;
        }
      }
      return false;
    };
    Assert::IsTrue(basis(looked) && basis(still), L"The sky is drawn in both");
    Assert::IsFalse(looked.Draw().Meshes().empty());
    // The same moment of the approach, the ship at the same place in the world.
    const auto ship = [](const ArrivalBench& _bench)
    {
      const std::optional<std::size_t> part = StationTable().Find(static_cast<std::uint32_t>(NeuronClient::StationPart::SeatShip));
      const auto& meshes = _bench.Draw().Meshes();
      return std::ranges::find_if(meshes, [&](const NeuronClient::MeshInstance& _mesh) { return _mesh.part == *part; })->world;
    };
    Assert::IsTrue(ship(looked) == ship(still));
    Assert::IsFalse(looked.Draw().MeshPasses().front().scene.clip == still.Draw().MeshPasses().front().scene.clip, L"The camera turned");
    // Let go, it eases back to the ship's own view.
    static_cast<void>(looked.RunTo(looked.now + GameApp::STATION_HOLD_MILLISECONDS + GameApp::STATION_EASE_MILLISECONDS + 100));
    Assert::AreEqual(0.0, looked.screen.LookYawRadians(), 1e-9);
  }
};

// The light on the ice and off it (C-19 review; ADR-041, ADR-072): the ground lit from its own normal, and the fill
// the ice gives the station.
TEST_CLASS(IceLightTests)
{
public:
  /// The star's angle above the ground's own level where the ray of the middle column, _depressionDegrees below the level,
  /// meets Cradle, looking along _yawRadians; nothing past the horizon.
  [[nodiscard]] static std::optional<double> SunOverGround(double _yawRadians, double _depressionDegrees)
  {
    constexpr double PITCH = 12.0 * 3.141592653589793 / 180.0;
    const GameApp::ArrivalView view{{0.0, 0.0, 0.0}, _yawRadians, PITCH, 36.0 * 3.141592653589793 / 180.0};
    const NeuronClient::Rect frame = {0.0f, 0.0f, 1'000.0f, 1'000.0f};
    const GameApp::ArrivalCamera camera(view, frame);
    const GameApp::LitNearBody ice = {camera.NearBody(), camera.Seen(GameApp::ArrivalSunToward(0.0)), {1'000.0f, 1'000.0f}};
    const double below = _depressionDegrees * 3.141592653589793 / 180.0 - PITCH;
    const NeuronClient::Point pixel = {500.0f, 500.0f + camera.FocalPixels() * static_cast<float>(std::tan(below))};
    const std::optional<float> facing = GameApp::NearBodyFacing(ice, pixel);
    return facing.has_value() ? std::optional<double>{std::asin(*facing) * 180.0 / 3.141592653589793} : std::nullopt;
  }

  TEST_METHOD(TurnedFromTheStarTheIceDimsToASharpTerminatorAndANightBandAtTheHorizon)
  {
    // With the star 20 degrees up, looking straight away from it: the ice at the foot of the arrival's frame, 30 degrees
    // down, sees it some 4.4 degrees up, 40 degrees down some 11; the terminator lies 27.6 degrees down, and from there to
    // the horizon at 26.5 is night.
    const std::array<float, 3> sun = GameApp::ArrivalSunToward(0.0);
    const double away = std::atan2(sun[0], sun[2]); // the yaw whose forward is the star's bearing turned half round
    Assert::AreEqual(4.4, SunOverGround(away, 30.0).value_or(-90.0), 0.2);
    Assert::AreEqual(10.9, SunOverGround(away, 40.0).value_or(-90.0), 0.2);
    Assert::IsTrue(SunOverGround(away, 27.8).value_or(-90.0) > 0.0, L"Day just below the terminator");
    Assert::IsTrue(SunOverGround(away, 27.4).value_or(90.0) < 0.0, L"Night just above it");
    Assert::IsTrue(SunOverGround(away, 26.0) == std::nullopt, L"Past the horizon, 26.5 degrees down");
    // A ray of the frame that meets lit ice looking toward the star meets the night when the camera turns from it.
    const double toward = away + 3.141592653589793;
    Assert::IsTrue(SunOverGround(toward, 27.0).value_or(-90.0) > 25.0, L"Lit, looking sunward");
    Assert::IsTrue(SunOverGround(away, 27.0).value_or(90.0) < 0.0, L"Night, turned away");
  }

  TEST_METHOD(TheIceFillsTheStationWithTheStarsLightOffTheIce)
  {
    // A face looking straight down sees the ice fill (R / (R + h))^2 of its hemisphere, lit at the star's height over it;
    // the light is the star's off the ice's colour, warm and never blue; a wall takes 0.274 of it and a roof nothing.
    const std::array<float, 3> sun = GameApp::ArrivalSunToward(0.0);
    const GameApp::StationFill fill = GameApp::StationIceFill({sun[0], sun[1], sun[2], 0.0f});
    const double share = (1'700.0 / 1'900.0) * (1'700.0 / 1'900.0);
    for (std::size_t channel = 0; channel < 3; ++channel)
    {
      Assert::AreEqual(static_cast<double>(NeuronClient::LinearFromDisplay(GameApp::STATION_STAR_COLOR[channel]) *
                                           NeuronClient::LinearFromDisplay(GameApp::ICE_MEAN_COLOR[channel])) *
                         sun[1] * share,
                       static_cast<double>(fill.color[channel]), 1e-5);
    }
    Assert::IsTrue(fill.color[0] > fill.color[2], L"Warm white off the ice");
    Assert::AreEqual(-1.0f, fill.toward[1]);
    const auto onFace = [&](float _down)
    {
      const float linear = fill.toward[3];
      const float square = fill.color[3];
      return std::clamp(1.0f - linear - square + linear * _down + square * _down * _down, 0.0f, 1.0f);
    };
    Assert::AreEqual(1.0f, onFace(1.0f), 1e-6f, L"A face looking straight down");
    Assert::AreEqual(0.274f, onFace(0.0f), 0.002f, L"A wall: the integral's 0.282, to the fit's 0.015");
    Assert::AreEqual(0.0f, onFace(-1.0f), L"A roof");
    // Nothing from ice in the night.
    const GameApp::StationFill night = GameApp::StationIceFill({0.0f, -0.2f, -0.98f, 0.0f});
    Assert::AreEqual(0.0f, night.color[0] + night.color[1] + night.color[2]);
  }

  TEST_METHOD(TheBaseScreensStarHasTheMapsBearingAndTheOrbitsHeight)
  {
    // D189: the map gives the star's bearing; the orbit, at the arrival's moment, its height over the level.
    const GameApp::StationPlan plan = GameApp::PlanStation(GameApp::BaseFixture(GameApp::BaseFixture::Moment::Start).Snapshot(),
                                                           GameApp::StationGeometryOf(&StationTable()));
    const GameApp::StationCamera camera(plan, {100.0f, 100.0f, 700.0f, 900.0f}, {0.0f, 0.0f, 800.0f, 1'000.0f});
    const std::array<float, 3> seen = GameApp::StationStarSeen(camera, {-1.0f, 0.0f, 0.0f});
    const std::array<float, 4> world = camera.WorldToward(seen);
    Assert::AreEqual(GameApp::STATION_STAR_ELEVATION_DEGREES, std::asin(world[1]) * 180.0 / 3.141592653589793, 1e-3);
    const std::array<float, 4> bearing = camera.WorldToward({-1.0f, 0.0f, 0.0f});
    const double across = std::hypot(bearing[0], bearing[2]);
    Assert::AreEqual(1.0, (world[0] * bearing[0] + world[2] * bearing[2]) / (std::hypot(world[0], world[2]) * across), 1e-5,
                     L"The map's bearing kept");
  }
};

// The arrival changes no rule (D298, Design/Game/Station.md section 5; ADR-073): nothing of it is saved, logged or sent.
TEST_CLASS(ArrivalSaveTests)
{
public:
  TEST_METHOD(TheRunsFirstSaveAfterTheArrivalIsTheSaveWithoutItByteForByte)
  {
    // The client's run as Client.cpp drives it, once without the arrival, as a launch was before C-19, and once with it.
    // Both runs begin at the same wall moment: without the arrival that is the launch, where a new WallClock anchors the
    // run; with it, the moment the station is brought up. Each frame the client catches the server up to its clock once
    // the run has begun; the first save is a minute on. The arrival runs whole between, with a look round, frame by frame.
    constexpr std::int64_t BEGINS_WALL = 1'800'000'000'000;
    constexpr std::int64_t SAVED_WALL = BEGINS_WALL + 60'000;
    const auto save = [](const GameApp::ClockAnchor& _anchor, const ServerHalf& _server)
    { return GameApp::RunFile{_server.SaveBytes(), _anchor, GameApp::RunMarks{}}.Encode().Bytes(); };
    const auto play = [](GameApp::ClockAnchor& _anchor, ServerHalf& _server, std::int64_t _fromWall)
    {
      for (std::int64_t wall = _fromWall; wall <= SAVED_WALL; wall += 250)
      {
        _server.CatchUp(_anchor.SimAt(wall));
      }
    };

    // Without the arrival: the run begins at launch.
    GameApp::ClockAnchor without = GameApp::RunStartsAt(BEGINS_WALL);
    ServerHalf plain;
    play(without, plain, BEGINS_WALL);

    // With it: launched three minutes earlier, the server not stepped at all while the arrival's two minutes play
    // (Client::Run steps it only once the run has begun), and begun when the control is pressed.
    ArrivalBench bench;
    const std::int64_t launchWall = BEGINS_WALL - 180'000;
    const std::int64_t wallFromMonotonic = launchWall - START;
    GameApp::ClockAnchor with = GameApp::RunStartsAt(launchWall); // the clock the client made at launch
    ServerHalf arrived;
    bool begun = false;
    static_cast<void>(bench.RunTo(START + 6'000));
    bench.Drag(400.0f, -120.0f);
    static_cast<void>(bench.RunTo(DRAWN_BACK + 500));
    while (bench.now + wallFromMonotonic < BEGINS_WALL)
    {
      bench.now += FRAME_MILLISECONDS;
      static_cast<void>(bench.Frame());
    }
    bench.now = BEGINS_WALL - wallFromMonotonic;
    const GameApp::ArrivalResult pressed = bench.TapAt(bench.screen.Layout().bringUp.value_or(NeuronClient::Rect{}).Center());
    begun = pressed.begun;
    Assert::IsTrue(begun);
    Assert::AreEqual(std::size_t{0}, arrived.Calls(), L"Nothing reached the server before the press");
    with = GameApp::RunStartsAt(bench.now + wallFromMonotonic); // Client::BeginRun
    play(with, arrived, BEGINS_WALL);

    Assert::IsTrue(save(with, arrived) == save(without, plain), L"The first save is byte for byte the save without the arrival");
    // And it would not be, had the clock run from the launch.
    GameApp::ClockAnchor fromLaunch = GameApp::RunStartsAt(launchWall);
    ServerHalf early;
    play(fromLaunch, early, launchWall);
    Assert::IsFalse(save(fromLaunch, early) == save(without, plain));
  }

  TEST_METHOD(ANewClockAnchorsTheRunAsTheArrivalDoes)
  {
    // WallClock() anchors by RunStartsAt at the moment it is made, so the two are one rule.
    const std::int64_t before = GameApp::WallClock::WallNow();
    const GameApp::WallClock clock;
    const std::int64_t after = GameApp::WallClock::WallNow();
    const std::int64_t anchored = clock.Anchor().WallAt(CommonLogic::SimTime::Start());
    Assert::IsTrue(anchored >= before && anchored <= after);
    Assert::AreEqual(std::int64_t{1}, clock.Anchor().SpeedFactor());
    const GameApp::ClockAnchor rule = GameApp::RunStartsAt(anchored);
    Assert::IsTrue(GameApp::RunFile{{}, rule, {}}.Encode().Bytes() == GameApp::RunFile{{}, clock.Anchor(), {}}.Encode().Bytes());
  }
};

// C-40 (D329): the ship's sounds after the cut-off, on the film's course and from where they are.
TEST_CLASS(ArrivalSoundsTests)
{
public:
  TEST_METHOD(TheThrustersFireFromTheCutOffToTheLockWholeForTheTurn)
  {
    // On the film's clock: the cut-off at 97.2 s, the turn over by 103.2 s, the ship at rest at the lock at 107.2 s.
    Assert::AreEqual<std::int64_t>(97'200, CUT_OFF - START);
    Assert::AreEqual<std::int64_t>(107'200, DOCKS - START);
    const GameApp::Arrival arrival(START);
    Assert::AreEqual(0.0f, arrival.ThrustShare(CUT_OFF - 1), L"Not while the engine burns");
    Assert::AreEqual(1.0f, arrival.ThrustShare(CUT_OFF), L"From the cut-off");
    Assert::AreEqual(1.0f, arrival.ThrustShare(CUT_OFF + GameApp::ARRIVAL_TURN_MILLISECONDS - 1), L"Whole through the turn");
    Assert::AreEqual(GameApp::ARRIVAL_THRUSTERS_BRAKING_SHARE, arrival.ThrustShare(CUT_OFF + GameApp::ARRIVAL_TURN_MILLISECONDS),
                     L"Then the braking alone");
    Assert::AreEqual(GameApp::ARRIVAL_THRUSTERS_BRAKING_SHARE, arrival.ThrustShare(DOCKS - 1));
    Assert::AreEqual(0.0f, arrival.ThrustShare(DOCKS), L"At rest at the lock");
    Assert::AreEqual(0.0f, arrival.ThrustShare(START + 100), L"Nor in the black");
  }

  TEST_METHOD(TheVentsFollowTheCoresHeatFromTheCutOffUntilItIsCold)
  {
    const GameApp::Arrival arrival(START);
    Assert::AreEqual(0.0, arrival.VentShare(CUT_OFF - 1), L"Not before the cut-off, while the core warms");
    Assert::AreEqual(1.0, arrival.VentShare(CUT_OFF), 1e-12);
    Assert::AreEqual(1.0 - 830.0 / 2'700.0, arrival.VentShare(DOCKS), 1e-9, L"At 83 K/s, 830 K down at the lock");
    // The level is the core's temperature as a share of its burn's, in a straight line: half at 1,350 K, 16.265 s on.
    Assert::AreEqual(0.5, arrival.VentShare(CUT_OFF + 16'265), 1e-4, L"Half its level at half its burn's temperature");
    Assert::AreEqual(arrival.CoreHeat(AT_LOCK + 5'000), arrival.VentShare(AT_LOCK + 5'000), 1e-12, L"On after the draw-back");
    // Cold 2,700 / 83 = 32.53 s after the cut-off: 129.73 s on the film's clock.
    Assert::IsTrue(arrival.VentShare(CUT_OFF + 32'530) > 0.0);
    Assert::AreEqual(0.0, arrival.VentShare(CUT_OFF + 32'531), L"Silent once the core is cold");
  }

  TEST_METHOD(TheShipDocksOnItsCourseAtTheThrustersLastMoment)
  {
    GameApp::Arrival arrival(START);
    Assert::IsFalse(arrival.DockedOnCourse(DOCKS - 1));
    Assert::IsTrue(arrival.DockedOnCourse(DOCKS), L"At rest at the lock, before the ember and the draw-back");
    Assert::IsTrue(arrival.DockedOnCourse(DRAWN_BACK + 60'000));
    Assert::IsTrue(arrival.BringUp(DRAWN_BACK + 60'000));
    Assert::IsTrue(arrival.DockedOnCourse(DRAWN_BACK + 61'000), L"And on as the light climbs");
  }

  TEST_METHOD(ASkippedArrivalHearsNoThrustersNoVentsAndNoClamps)
  {
    GameApp::Arrival arrival(START);
    arrival.Skip(CUT_OFF + 2'000);
    for (const std::int64_t at : {CUT_OFF + 2'000, DOCKS, AT_LOCK, DRAWN_BACK + 1'000})
    {
      Assert::AreEqual(0.0f, arrival.ThrustShare(at));
      Assert::AreEqual(0.0, arrival.VentShare(at));
      Assert::IsFalse(arrival.DockedOnCourse(at), L"The ship was put at the lock, not docked: no clamps");
    }
  }

  TEST_METHOD(TheyAreHeardFromTheBellyTheSideVentsAndTheLock)
  {
    // Docked, the ship's centre is the dock point, its nose up the spire and its belly to the lock: the thrusters are 5 m
    // nearer the spire's axis than the lock, the vents 9 m down the spire and 7.4 m either side, square to the station.
    ArrivalBench bench;
    bench.now = AT_LOCK - 1'000;
    static_cast<void>(bench.Frame());
    const GameApp::ArrivalHearing& hearing = bench.screen.Hearing();
    Assert::IsTrue(hearing.docked);
    Assert::AreEqual(0.0f, hearing.thrust);
    const auto distance = [](const std::array<double, 3>& _a, const std::array<double, 3>& _b)
    { return std::hypot(_a[0] - _b[0], _a[1] - _b[1], _a[2] - _b[2]); };
    const auto fromAxis = [](const std::array<double, 3>& _p) { return std::hypot(_p[0], _p[2]); };
    Assert::AreEqual(5.0, distance(hearing.thrusters, hearing.lock), 1e-3);
    Assert::AreEqual(fromAxis(hearing.lock) - 5.0, fromAxis(hearing.thrusters), 1e-3, L"On the belly, toward the lock");
    Assert::AreEqual(hearing.lock[1], hearing.thrusters[1], 1e-3);
    Assert::AreEqual(14.8, distance(hearing.vents[0], hearing.vents[1]), 1e-3, L"Across the beam");
    for (const std::array<double, 3>& vent : hearing.vents)
    {
      Assert::AreEqual(hearing.lock[1] - 9.0, vent[1], 1e-3, L"Aft, down the spire");
      Assert::AreEqual(std::hypot(fromAxis(hearing.lock), 7.4), fromAxis(vent), 1e-3, L"Square to the station, either side");
    }
    Assert::AreEqual(0.0, std::hypot(hearing.ventsVelocity[0], hearing.ventsVelocity[1], hearing.ventsVelocity[2]), 1e-6, L"At rest");
    // How long until the core is cold, 1 s before the draw-back: 32.53 s from the cut-off.
    Assert::AreEqual<std::int64_t>(32'530 - (AT_LOCK - 1'000 - CUT_OFF), hearing.ventColdInMilliseconds);
  }

  TEST_METHOD(TheThrustersMoveWithTheShipThroughTheTurn)
  {
    // In the turn the belly swings from away from the spire to toward it: the thrusters, 5 m off the centre, go with it.
    ArrivalBench bench;
    bench.now = CUT_OFF + 1;
    static_cast<void>(bench.Frame());
    const GameApp::ArrivalHearing atCutOff = bench.screen.Hearing();
    bench.now = DOCKS - 1;
    static_cast<void>(bench.Frame());
    const GameApp::ArrivalHearing nearLock = bench.screen.Hearing();
    Assert::AreEqual(1.0f, atCutOff.thrust);
    Assert::AreEqual(GameApp::ARRIVAL_THRUSTERS_BRAKING_SHARE, nearLock.thrust);
    // Rigidly on the hull: from the thrusters to between the vents is always 5 m down and 9 m aft, 10.3 m.
    for (const GameApp::ArrivalHearing& hearing : {atCutOff, nearLock})
    {
      const std::array<double, 3> between = {(hearing.vents[0][0] + hearing.vents[1][0]) * 0.5,
                                             (hearing.vents[0][1] + hearing.vents[1][1]) * 0.5,
                                             (hearing.vents[0][2] + hearing.vents[1][2]) * 0.5};
      Assert::AreEqual(std::hypot(5.0, 9.0),
                       std::hypot(hearing.thrusters[0] - between[0], hearing.thrusters[1] - between[1], hearing.thrusters[2] - between[2]),
                       1e-3);
    }
    const auto fromAxis = [](const std::array<double, 3>& _p) { return std::hypot(_p[0], _p[2]); };
    Assert::IsTrue(fromAxis(atCutOff.thrusters) > fromAxis(atCutOff.lock) + 20.0, L"25.6 m out at the cut-off");
    Assert::IsTrue(fromAxis(nearLock.thrusters) < fromAxis(nearLock.lock) - 4.9, L"Belly first at the lock");
    const double speed = std::hypot(nearLock.thrustersVelocity[0], nearLock.thrustersVelocity[1], nearLock.thrustersVelocity[2]);
    Assert::IsTrue(speed < 0.1, L"All but at rest as it touches");
  }
};

} // namespace GameAppTests
