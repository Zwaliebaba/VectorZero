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
#include <format>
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
// The course's moments (D327, D330, D351): the approach's start after the black, the burn's start, the cut-off, the ship
// at the lock, the film's last cut, to the whole station, and the one control standing.
constexpr std::int64_t FROM = START + GameApp::ARRIVAL_DARK_MILLISECONDS;
constexpr std::int64_t BURN = FROM + GameApp::ARRIVAL_COAST_MILLISECONDS;
constexpr std::int64_t CUT_OFF = BURN + GameApp::ARRIVAL_BURN_MILLISECONDS;
constexpr std::int64_t DOCKS = CUT_OFF + GameApp::ARRIVAL_THRUSTERS_MILLISECONDS;
constexpr std::int64_t AT_LOCK = START + GameApp::ARRIVAL_DARK_MILLISECONDS + GameApp::ARRIVAL_APPROACH_MILLISECONDS;
constexpr std::int64_t CONTROL = AT_LOCK + GameApp::ARRIVAL_CONTROL_AFTER_MILLISECONDS + GameApp::ARRIVAL_CONTROL_FADE_MILLISECONDS;
constexpr std::int64_t FRAME_MILLISECONDS = 16;
constexpr std::int64_t STALLED_FRAME_MILLISECONDS = 250;

constexpr std::wstring_view PREMISE =
  L"You are not the first to come to Valen. StarWatch sent an expedition before you, and it never sent word home. Its "
  L"ships are still out there, dark, where they stopped.";
/// Its three lines, one to a shot (D330), and how many words each has; the second names who sent the expedition (D352)
/// and breaks at its comma (D353).
constexpr std::array<std::wstring_view, 3> LINES = {L"You are not the first to come to Valen.",
                                                    L"StarWatch sent an expedition before you,\nand it never sent word home.",
                                                    L"Its ships are still out there, dark, where they stopped."};
constexpr std::array<std::int64_t, 3> LINE_WORDS = {9, 12, 10};
/// What stands over the one control (D352).
constexpr std::wstring_view CHARTER = L"Your charter: restore the outpost.";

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

/// The frames the film is held to: the three size classes, and frames taller and wider than any of them, a folded phone's
/// 9:21 and a 32:9 desk.
constexpr std::array<NeuronClient::Size, 5> FRAMES = {SYSTEM_PHONE, SYSTEM_TABLET, SYSTEM_DESKTOP, NeuronClient::Size{900.0f, 2'100.0f},
                                                      NeuronClient::Size{5'120.0f, 1'440.0f}};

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

  /// Frames four a second up to _until, the last of them at _until, for a test whose subject is that moment or begins
  /// there: what the film draws, where it lays its words and what it lets be heard are functions of the clock alone
  /// (TheFilmIsTheSameAtAnyFramePace), so the frames on the way need not be the display's.
  void StallTo(std::int64_t _until)
  {
    while (now < _until)
    {
      now = std::min(_until, now + STALLED_FRAME_MILLISECONDS);
      static_cast<void>(Frame());
    }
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
  /// A line of the premise is shown when each of its parts is drawn (D353).
  [[nodiscard]] bool ShowsLine(std::wstring_view _line) const
  {
    for (std::wstring_view rest = _line; !rest.empty();)
    {
      const std::wstring_view part = rest.substr(0, rest.find(L'\n'));
      if (!Shows(part))
      {
        return false;
      }
      rest.remove_prefix(std::min(part.size() + 1, rest.size()));
    }
    return true;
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

  TEST_METHOD(TheOneControlComesUpOnceTheWholeStationHasStoodAMoment)
  {
    // D351: the film's last cut is to the whole station, and the control is not there yet: it comes up after a beat, so
    // that nothing can be pressed that is not on the screen, and no press cuts a camera's move short.
    Arrival arrival(START);
    Assert::AreEqual(0.0f, arrival.ControlShare(AT_LOCK - 1), L"Not while the film runs");
    Assert::AreEqual(0.0f, arrival.ControlShare(AT_LOCK), L"Not at the cut");
    Assert::AreEqual(0.0f, arrival.ControlShare(AT_LOCK + GameApp::ARRIVAL_CONTROL_AFTER_MILLISECONDS), L"Nor for a beat after it");
    Assert::AreEqual(0.5f, arrival.ControlShare(CONTROL - GameApp::ARRIVAL_CONTROL_FADE_MILLISECONDS / 2), 1e-6f, L"Then it comes up");
    Assert::AreEqual(1.0f, arrival.ControlShare(CONTROL));
    Assert::IsTrue(GameApp::ARRIVAL_CONTROL_AFTER_MILLISECONDS >= 1'000, L"A beat a viewer has time to see the station in");
    Assert::IsTrue(arrival.Moving(CONTROL - 1), L"Drawn while it comes up");
    Assert::IsFalse(arrival.Moving(CONTROL), L"And at rest once it stands");
    Assert::IsFalse(arrival.BringUp(AT_LOCK + GameApp::ARRIVAL_CONTROL_AFTER_MILLISECONDS), L"Nothing to press before it is there");
    Assert::IsTrue(arrival.Phase(AT_LOCK + GameApp::ARRIVAL_CONTROL_AFTER_MILLISECONDS) == ArrivalPhase::Docked, L"Which changed nothing");
    Assert::IsTrue(arrival.BringUp(AT_LOCK + GameApp::ARRIVAL_CONTROL_AFTER_MILLISECONDS + 1), L"Pressed as soon as it shows");
    Assert::AreEqual(0.0f, arrival.ControlShare(CONTROL), L"And gone once pressed");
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
    Assert::AreEqual(std::int64_t{14'500}, GameApp::ARRIVAL_EMBER_MILLISECONDS);
    Assert::AreEqual(std::int64_t{120'500}, GameApp::ARRIVAL_APPROACH_MILLISECONDS);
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

  TEST_METHOD(TheThrustersPushTheShipIntoItsTurnLetItTurnAndPushItOut)
  {
    // D351: the turn is flown, not eased. A constant push for 1.5 s, the rate it gave held for 3 s, 20 degrees a second,
    // and the same push against it for 1.5 s: the rate never jumps, and it is steady between the two pushes.
    const Arrival arrival(START);
    Assert::AreEqual(std::int64_t{1'500}, GameApp::ARRIVAL_TURN_BURST_MILLISECONDS);
    const auto degrees = [&](std::int64_t _into) { return 90.0 * static_cast<double>(arrival.ShipTurnShare(CUT_OFF + _into)); };
    const auto rate = [&](std::int64_t _into) { return (degrees(_into + 50) - degrees(_into - 50)) / 0.1; }; // degrees a second
    Assert::AreEqual(15.0, degrees(1'500), 1e-4, L"15 degrees by the end of the first push");
    Assert::AreEqual(75.0, degrees(4'500), 1e-4, L"75 when the second begins");
    for (std::int64_t into = 1'600; into <= 4'400; into += 200)
    {
      Assert::AreEqual(20.0, rate(into), 1e-3, L"A steady 20 degrees a second between the pushes");
    }
    for (std::int64_t into = 100; into <= 1'400; into += 100)
    {
      Assert::AreEqual(20.0 * static_cast<double>(into) / 1'500.0, rate(into), 1e-3, L"The rate grows evenly under the first push");
      Assert::AreEqual(rate(into), rate(6'000 - into), 1e-3, L"And falls as evenly under the second");
    }
    // The thrusters are heard whole in the two pushes and at the braking's share between them and after.
    for (std::int64_t into = 0; into < GameApp::ARRIVAL_THRUSTERS_MILLISECONDS; into += 100)
    {
      const bool pushing = into < 1'500 || (into >= 4'500 && into < 6'000);
      Assert::AreEqual(pushing ? 1.0f : GameApp::ARRIVAL_THRUSTERS_BRAKING_SHARE, arrival.ThrustShare(CUT_OFF + into));
    }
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
    Assert::IsTrue(arrival.BringUp(CONTROL));
    Assert::AreEqual(0.0f, arrival.BurnShare(CONTROL + 1'000), L"Nor as the station comes up");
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
    Assert::AreEqual(1.0 - 83.0 * 24.5 / 2'700.0, arrival.CoreHeat(AT_LOCK), 1e-12, L"666.5 K at the film's last cut");
    Assert::AreEqual(1.0 - 83.0 * 29.5 / 2'700.0, arrival.CoreHeat(AT_LOCK + 5'000), 1e-12, L"And on, docked");
    Assert::AreEqual(0.0, arrival.CoreHeat(AT_LOCK + 60'000));
    // D351: the film holds on the core's face until it is dark, and a while longer, before it cuts away. Its grey body is
    // under a half level of 255 in every channel, which no display shows, from 22.3 s after the cut-off: 2.2 s before the
    // cut.
    const auto dark = [&](std::int64_t _at)
    { return std::ranges::all_of(GrayBody(arrival.CoreHeat(_at) * 2'700.0), [](double _light) { return _light < 0.5 / 255.0 / 12.92; }); };
    Assert::IsFalse(dark(CUT_OFF + 22'200), L"Still an ember 22.2 s after the cut-off");
    Assert::IsTrue(dark(CUT_OFF + 22'300), L"Dark from 22.3 s");
    Assert::IsTrue(AT_LOCK - (CUT_OFF + 22'300) >= 2'000, L"The dark core is held for 2 s before the cut");
    // Skipped, or settled by reduced motion, it lands where the course has the control standing, 26.6 s after the cut-off,
    // at the core's temperature there: 492.2 K, under the 500 K it is drawn from.
    Arrival skipped(START);
    skipped.Skip(BURN + 5'000);
    const double landed = 1.0 - 83.0 * 26.6 / 2'700.0;
    Assert::AreEqual(landed, skipped.CoreHeat(BURN + 5'000), 1e-12, L"Skipped: the course's temperature once the control stands");
    Assert::IsTrue(landed * 2'700.0 < 500.0, L"Too cool to be drawn");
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
    Assert::IsFalse(arrival.BringUp(AT_LOCK + 100), L"Nor at the lock before the control has come up (D351)");
    Assert::IsTrue(arrival.Phase(AT_LOCK + 100) == ArrivalPhase::Docked, L"Which changed nothing either");
    Assert::IsTrue(arrival.BringUp(CONTROL + 100));
    Assert::IsTrue(arrival.Phase(CONTROL + 100) == ArrivalPhase::Rising);
    Assert::IsFalse(arrival.BringUp(CONTROL + 200), L"Once");
    Assert::IsTrue(arrival.Phase(CONTROL + 100 + GameApp::ARRIVAL_RISE_MILLISECONDS) == ArrivalPhase::Done);
    Assert::IsTrue(arrival.Over(CONTROL + 100 + GameApp::ARRIVAL_RISE_MILLISECONDS + GameApp::ARRIVAL_HANDOFF_MILLISECONDS));
  }

  TEST_METHOD(SkippingGoesToTheLockWithTheControlStandingAndThenToTheEndOfTheClimb)
  {
    Arrival arrival(START);
    arrival.Skip(START + 3'000);
    Assert::IsTrue(arrival.Phase(START + 3'000) == ArrivalPhase::Docked);
    Assert::AreEqual(1.0f, arrival.ControlShare(START + 3'000), L"No beat to wait out: the player asked for the control");
    Assert::AreEqual(GameApp::ARRIVAL_SHOTS.size() - 1, arrival.ShotIndex(START + 3'000), L"On the whole station");
    Assert::AreEqual(0.0, arrival.ShipOutMeters(START + 3'000), 1e-9);
    Assert::IsFalse(arrival.Moving(START + 3'000), L"At rest, waiting for the player");
    Assert::IsTrue(arrival.BringUp(START + 4'000));
    arrival.Skip(START + 4'500);
    Assert::IsTrue(arrival.Phase(START + 4'500) == ArrivalPhase::Done);
    Assert::AreEqual(1.0f, arrival.LampAt(0.0f, 101.0f, 101.0f, START + 4'500), L"Every lamp lit");
    Assert::AreEqual(1.0f, arrival.WorkShare(1, START + 4'500), L"And every work");
  }

  TEST_METHOD(TheStationWakesFromCommandInTheOrderItsPowerReachesThings)
  {
    // D351: Command's own lamps first, where the ship is docked, alone for a beat; then the light climbs both ways, each
    // part striking as it is reached; then the works on the ice, the nearer first; then the collars' outlines; and the
    // whole stands lit a while before the base screen takes over.
    Arrival arrival(START);
    constexpr float COMMAND = 86.0f; // where Command's parts stand, up the spire
    constexpr float SPAN = 86.0f;
    constexpr float HEAD = 120.0f; // 34 m above them
    Assert::AreEqual(0.0f, arrival.LampAt(COMMAND, COMMAND, SPAN, CONTROL), L"Dark until it is brought up");
    Assert::IsTrue(arrival.BringUp(CONTROL));
    const auto after = [](std::int64_t _milliseconds) { return CONTROL + _milliseconds; };
    Assert::AreEqual(1.0f, arrival.LampAt(COMMAND, COMMAND, SPAN, after(GameApp::ARRIVAL_FIRST_LIGHT_MILLISECONDS)), L"Command first");
    for (std::int64_t into = 0; into <= GameApp::ARRIVAL_CLIMB_FROM_MILLISECONDS; into += 100)
    {
      Assert::AreEqual(0.0f, arrival.LampAt(HEAD, COMMAND, SPAN, after(into)), L"Alone for a beat: nothing else yet");
      Assert::AreEqual(0.0f, arrival.LampAt(0.0f, COMMAND, SPAN, after(into)));
    }
    Assert::IsTrue(GameApp::ARRIVAL_CLIMB_FROM_MILLISECONDS - GameApp::ARRIVAL_FIRST_LIGHT_MILLISECONDS >= 500,
                   L"A beat long enough to see");
    // The light reaches a part 34 m off in 34 / 86 of the climb's time, and it strikes within a quarter second.
    const std::int64_t reached = GameApp::ARRIVAL_CLIMB_FROM_MILLISECONDS + GameApp::ARRIVAL_CLIMB_MILLISECONDS * 34 / 86;
    Assert::AreEqual(0.0f, arrival.LampAt(HEAD, COMMAND, SPAN, after(reached - 250)), L"Dark until the light reaches it");
    Assert::AreEqual(1.0f, arrival.LampAt(HEAD, COMMAND, SPAN, after(reached + 250)), L"Then lit at a stroke");
    Assert::AreEqual(0.0f, arrival.LampAt(0.0f, COMMAND, SPAN, after(reached + 250)), L"The head before the keel");
    const std::int64_t climbed = GameApp::ARRIVAL_CLIMB_FROM_MILLISECONDS + GameApp::ARRIVAL_CLIMB_MILLISECONDS;
    Assert::AreEqual(1.0f, arrival.LampAt(0.0f, COMMAND, SPAN, after(climbed)), L"The keel at the climb's end");
    Assert::AreEqual(1.0f, arrival.ClimbShare(after(climbed)));
    Assert::IsTrue(arrival.ClimbShare(after(climbed / 2)) > 0.0f && arrival.ClimbShare(after(climbed / 2)) < 1.0f);
    // The works after the climb, one after the other; the collars after the works.
    Assert::AreEqual(0.0f, arrival.WorkShare(0, after(climbed)), L"The works after the climb");
    Assert::IsTrue(arrival.WorkShare(0, after(GameApp::ARRIVAL_WORKS_MILLISECONDS + 300)) > 0.0f, L"The first work");
    Assert::AreEqual(0.0f, arrival.WorkShare(1, after(GameApp::ARRIVAL_WORKS_MILLISECONDS + 300)), L"The second after it");
    Assert::AreEqual(0.0f, arrival.CollarsShare(after(GameApp::ARRIVAL_WORKS_MILLISECONDS + GameApp::ARRIVAL_WORK_AFTER_MILLISECONDS)));
    const std::int64_t allUp = GameApp::ARRIVAL_COLLARS_MILLISECONDS + 500;
    Assert::AreEqual(1.0f, arrival.WorkShare(0, after(allUp)));
    Assert::AreEqual(1.0f, arrival.WorkShare(1, after(allUp)));
    Assert::AreEqual(1.0f, arrival.CollarsShare(after(allUp)));
    // Nothing waits long on the last: the keel answers Command within two seconds, and each thing after it within one.
    Assert::IsTrue(
      climbed - GameApp::ARRIVAL_FIRST_LIGHT_MILLISECONDS <= 2'200 && GameApp::ARRIVAL_WORKS_MILLISECONDS - climbed <= 1'000 &&
        GameApp::ARRIVAL_COLLARS_MILLISECONDS - GameApp::ARRIVAL_WORKS_MILLISECONDS - GameApp::ARRIVAL_WORK_AFTER_MILLISECONDS <= 1'000,
      L"No dead stretch in the waking");
    // The lit station stands to be looked at before the dip to the base screen begins.
    Assert::IsTrue(GameApp::ARRIVAL_RISE_MILLISECONDS - GameApp::ARRIVAL_HANDOFF_MILLISECONDS - allUp >= 1'500, L"Lit and whole for 1.5 s");
    Assert::AreEqual(0.0f, arrival.HandoffShade(after(allUp + 1'500)), L"No dip yet");
    Assert::IsTrue(arrival.Phase(after(GameApp::ARRIVAL_RISE_MILLISECONDS - 1)) == ArrivalPhase::Rising);
    Assert::IsTrue(arrival.Phase(after(GameApp::ARRIVAL_RISE_MILLISECONDS)) == ArrivalPhase::Done);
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
    // D309 and D330: the premise is told in the arrival on every device, as its three sentences, in separate intervals, at
    // the top under "Skip"; and never the whole of it at once while the film runs.
    for (const NeuronClient::Size size : {SYSTEM_PHONE, SYSTEM_TABLET, SYSTEM_DESKTOP})
    {
      ArrivalBench bench(size);
      bench.StallTo(START + 500);
      Assert::IsFalse(bench.ShowsLine(LINES[0]), L"Black first");
      for (const GameApp::ArrivalCue& cue : GameApp::ARRIVAL_CUES)
      {
        bench.StallTo(START + (cue.lineFromMilliseconds + cue.lineUntilMilliseconds) / 2);
        for (std::size_t line = 0; line < LINES.size(); ++line)
        {
          Assert::AreEqual(line + 1 == cue.line, bench.ShowsLine(LINES[line]), L"The active cue alone");
        }
        Assert::IsFalse(bench.Shows(PREMISE));
        Assert::IsTrue(bench.Shows(L"Skip"));
        Assert::IsFalse(bench.Shows(L"Bring the station up"), L"No control while the ship flies itself");
        const auto& layout = bench.screen.Layout();
        Assert::IsTrue(layout.premise.has_value() && layout.premise->left >= 0.0f && layout.premise->right <= size.width);
        bench.StallTo(START + cue.lineUntilMilliseconds + FRAME_MILLISECONDS);
        Assert::IsFalse(bench.ShowsLine(LINES[cue.line - 1]), L"Gone before the cut");
      }
    }
  }

  TEST_METHOD(TheSecondLineBreaksAtItsCommaAndItsPartsStandOneUnderTheOther)
  {
    // D353: the second line breaks after "before you," on every size, where its sense does and not where its width runs
    // out. Each part is drawn on its own, the second under the first in the same column, and the break is never drawn.
    constexpr std::wstring_view FIRST = L"StarWatch sent an expedition before you,";
    constexpr std::wstring_view SECOND = L"and it never sent word home.";
    const GameApp::ArrivalCue& cue = GameApp::ARRIVAL_CUES[1];
    Assert::AreEqual(std::uint8_t{2}, cue.line);
    for (const NeuronClient::Size size : {SYSTEM_PHONE, SYSTEM_TABLET, SYSTEM_DESKTOP})
    {
      ArrivalBench bench(size);
      bench.StallTo(START + (cue.lineFromMilliseconds + cue.lineUntilMilliseconds) / 2);
      const auto& texts = bench.Draw().Texts();
      const auto first = std::ranges::find(texts, FIRST, &NeuronClient::TextItem::text);
      const auto second = std::ranges::find(texts, SECOND, &NeuronClient::TextItem::text);
      Assert::IsTrue(first != texts.end() && second != texts.end(), L"Each part is drawn on its own");
      Assert::IsTrue(std::ranges::none_of(texts, [](const NeuronClient::TextItem& _item) { return _item.text.contains(L'\n'); }),
                     L"The break is never drawn");
      Assert::AreEqual(first->bounds.left, second->bounds.left, 0.01f, L"One column");
      Assert::AreEqual(first->bounds.right, second->bounds.right, 0.01f, L"One column");
      Assert::AreEqual(first->bounds.bottom, second->bounds.top, 0.01f, L"The second part under the first");
      const NeuronClient::Rect place = bench.screen.Layout().premise.value_or(NeuronClient::Rect{});
      Assert::AreEqual(first->bounds.top, place.top, 0.01f, L"The line's place is both parts'");
      Assert::AreEqual(second->bounds.bottom, place.bottom, 0.01f, L"The line's place is both parts'");
    }
  }

  TEST_METHOD(EachLineStandsAsLongAsItsWordsTakeToReadAndNeverOverACut)
  {
    // D330: each line stands, whole, at least as long as its words take at the pace the 29 words had in 8 s, besides its
    // fades in and out, and within its shot; each of the three is told once, in order. D352's second line has two words
    // more, and the pace is still D309's.
    std::uint8_t told = 0;
    for (const GameApp::ArrivalCue& cue : GameApp::ARRIVAL_CUES)
    {
      Assert::AreEqual(static_cast<std::uint8_t>(told + 1), cue.line, L"In order, once each");
      told = cue.line;
      const std::int64_t reading = LINE_WORDS[cue.line - 1] * 8'000 / 29;
      const std::int64_t whole = cue.lineUntilMilliseconds - cue.lineFromMilliseconds - 2 * GameApp::ARRIVAL_LINE_FADE_MILLISECONDS;
      Assert::IsTrue(whole >= reading, L"Long enough to read");
      const std::size_t index = Arrival(START).ShotIndex(START + cue.lineFromMilliseconds);
      Assert::IsTrue(START + cue.lineFromMilliseconds >= ShotFrom(index) && START + cue.lineUntilMilliseconds <= ShotUntil(index),
                     L"Never over a cut");
    }
    Assert::AreEqual(std::uint8_t{3}, told);
    Assert::AreEqual(std::int64_t{31}, LINE_WORDS[0] + LINE_WORDS[1] + LINE_WORDS[2]);
  }

  TEST_METHOD(TheShotsCoverTheFilmInOrderWithoutAGap)
  {
    // D330, D333 and D351: the film is told in nine shots, and its last cut is to the whole station, where the control
    // comes up: one shot at every moment from the first frame on, each after the last, and in D333's order.
    using Kind = GameApp::ArrivalShotKind;
    constexpr std::array<Kind, 10> ORDER = {Kind::Stars,     Kind::HollinOverNose, Kind::HollinCrossing, Kind::StationAhead,
                                            Kind::EmptyLock, Kind::IntoTheBell,    Kind::BehindCommand,  Kind::Side,
                                            Kind::UpTheBell, Kind::WholeStation};
    Assert::AreEqual(ORDER.size(), GameApp::ARRIVAL_SHOTS.size());
    Assert::AreEqual(std::size_t{9}, GameApp::ARRIVAL_FILM_SHOTS, L"Nine shots of film");
    Assert::AreEqual(AT_LOCK, ShotFrom(GameApp::ARRIVAL_FILM_SHOTS), L"And the cut to the whole station ends it");
    Assert::AreEqual(std::int64_t{0}, GameApp::ARRIVAL_SHOTS.front().fromMilliseconds, L"From the first frame");
    for (std::size_t index = 0; index < ORDER.size(); ++index)
    {
      Assert::IsTrue(GameApp::ARRIVAL_SHOTS[index].kind == ORDER[index]);
      Assert::IsTrue(index == GameApp::ARRIVAL_FILM_SHOTS || ShotUntil(index) >= ShotFrom(index) + 9'000, L"Each runs a while");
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
    Assert::AreEqual(GameApp::ARRIVAL_SHOTS.size() - 1, last, L"The whole station holds from the last cut on");
    // The warm-up has its shot before the burn, and the burn is seen from behind Command (D333).
    Assert::IsTrue(ShotFrom(ShotOf(Kind::BehindCommand)) < BURN && ShotUntil(ShotOf(Kind::IntoTheBell)) < BURN);
    // D351: the side shot holds on the docked ship for 2 s, the clamps' time, before the cut to the ember.
    Assert::AreEqual(DOCKS + 2'000, ShotFrom(ShotOf(Kind::UpTheBell)), L"The ember 2 s after the ship docks");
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
      // D351: the second line has gone before the wreck is on the disc, and the crossing ends within the shot.
      Assert::IsTrue(first.value_or(0) >= START + GameApp::ARRIVAL_CUES[1].lineUntilMilliseconds, L"The line gone first");
      Assert::IsTrue(last + 1'000 <= ShotUntil(crossing), L"And the crossing over a second before the cut");
      // And it is large enough to be known for a ship: its 45 m hull at least 6 mm long on every size, mid-crossing.
      const std::int64_t middle = START + GameApp::ARRIVAL_WRECK_CROSSES_MILLISECONDS;
      const GameApp::ArrivalCamera camera = CameraAt(arrival, station, size, middle);
      const std::array<double, 3> place = GameApp::ArrivalWreckPlace(GameApp::STATION_REST_RADIANS, station.lock, station.plan.geometry);
      const double away = std::hypot(place[0] - camera.Eye()[0], place[1] - camera.Eye()[1], place[2] - camera.Eye()[2]);
      Assert::IsTrue(static_cast<double>(camera.FocalPixels()) * 45.0 / away >= 6.0 * PIXELS_PER_MILLIMETER, L"6 mm of hull");
    }
  }

  TEST_METHOD(BothZoomsKeepTheStarGridFixedWhileChangingTheProjection)
  {
    using Kind = GameApp::ArrivalShotKind;
    for (const NeuronClient::Size size : FRAMES)
    {
      for (const Kind kind : {Kind::HollinCrossing, Kind::BehindCommand})
      {
        ArrivalBench bench(size);
        const std::size_t shot = ShotOf(kind);
        float grid = 0.0f;
        float first = 0.0f;
        float last = 0.0f;
        const std::int64_t from = ShotFrom(shot);
        const std::int64_t until = ShotUntil(shot);
        for (const std::int64_t at : {from, from + 1'000, (from + until) / 2, until - 1})
        {
          bench.StallTo(at);
          const auto& shapes = bench.Draw().Shapes();
          const auto sky = std::ranges::find(shapes, NeuronClient::ShapeKind::Backdrop, &NeuronClient::ShapeInstance::kind);
          Assert::IsTrue(sky != shapes.end());
          if (at == from)
          {
            first = sky->radius;
            grid = sky->padding;
          }
          Assert::AreEqual(grid, sky->padding, 0.0f, L"The placement lens stays fixed");
          last = sky->radius;
        }
        Assert::AreEqual(std::min(first, last), grid, 0.01f, L"The grid is anchored to the wide end");
        Assert::IsTrue(std::abs(last - first) > 1.0f, L"The projection still zooms");
      }
    }
  }

  TEST_METHOD(TheWreckIsNeverInTheFrameBehindCommand)
  {
    // D333: from behind Command the hero ship is the only speck: no corner of the wreck's hull is in the frame, nor near
    // its edge, at any moment of the shot on any frame, through the widening of its lens (D351).
    const StartStation station;
    const Arrival arrival(START);
    const std::size_t behind = ShotOf(GameApp::ArrivalShotKind::BehindCommand);
    for (const NeuronClient::Size size : FRAMES)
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

  TEST_METHOD(TheCutFromTheBellFindsTheShipWhereTheEyeWasThenTheLensWidensAndIsStillForTheBurn)
  {
    // D351: the warm-up's shot ends on the white core in the frame's middle, and the cut behind Command opens on a
    // 9 degree lens with the ship in the middle too, large enough to be seen for a ship. The lens then widens to the
    // shot's 36 degrees, the ship held never farther than 8 degrees from the frame's left edge, and it is still from a
    // second before the burn, so that the braking is seen against a frame that does not move.
    const StartStation station;
    const Arrival arrival(START);
    const std::size_t behind = ShotOf(GameApp::ArrivalShotKind::BehindCommand);
    const auto lens = [&](NeuronClient::Size _size, std::int64_t _at)
    {
      const double aspect = static_cast<double>(_size.width) / static_cast<double>(_size.height);
      return GameApp::ArrivalViewAt(arrival, station.plan, GameApp::STATION_REST_RADIANS, aspect, 0.0, 0.0, _at).fieldOfViewRadians *
             180.0 / 3.14159265358979;
    };
    const auto shipAt = [&](NeuronClient::Size _size, std::int64_t _at)
    {
      const NeuronClient::MeshTransform pose =
        GameApp::ArrivalShipPose(arrival, GameApp::STATION_REST_RADIANS, station.lock, station.plan.geometry, _at);
      return CameraAt(arrival, station, _size, _at).ScreenAt({pose[3], pose[7], pose[11]}).value_or(NeuronClient::Point{-1.0e9f, -1.0e9f});
    };
    for (const NeuronClient::Size size : FRAMES)
    {
      const std::int64_t cut = ShotFrom(behind);
      // 9 degrees up the frame's height, and longer on a frame wider than 16:9, where 9 would let the wreck in beside a
      // ship in the middle: there, 8 degrees from the middle to the frame's side.
      const double aspect = static_cast<double>(size.width) / static_cast<double>(size.height);
      const double long9 = std::min(9.0, 2.0 * std::atan(std::tan(8.0 * 3.14159265358979 / 180.0) / aspect) * 180.0 / 3.14159265358979);
      Assert::AreEqual(long9, lens(size, cut), 1e-6, L"A long lens at the cut");
      Assert::AreEqual(long9, lens(size, cut + 800), 1e-6, L"Held for 0.8 s before it widens");
      const NeuronClient::Point opens = shipAt(size, cut);
      Assert::AreEqual(size.width * 0.5f, opens.x, 1.0f, L"The ship where the core was: the middle");
      Assert::AreEqual(size.height * 0.5f, opens.y, 1.0f);
      const GameApp::ArrivalCamera camera = CameraAt(arrival, station, size, cut);
      const double away = std::hypot(camera.Eye()[0] - station.plan.geometry.lock[0], 100.0, arrival.ShipOutMeters(cut) + 160.0);
      Assert::IsTrue(static_cast<double>(camera.FocalPixels()) * 14.8 / away >= 5.0 * PIXELS_PER_MILLIMETER, L"Its beam 5 mm across");
      double last = lens(size, cut);
      double fastest = 0.0;
      for (std::int64_t at = cut + FRAME_MILLISECONDS; at < ShotUntil(behind); at += FRAME_MILLISECONDS)
      {
        const double now = lens(size, at);
        Assert::IsTrue(now >= last - 1e-9, L"It only widens");
        fastest = std::max(fastest, std::log(now / last) / (static_cast<double>(FRAME_MILLISECONDS) / 1000.0));
        last = now;
        // Held within 8 degrees of the left edge, as the camera's yaw has it, and in the frame: but for what the camera's
        // lag lets it slip (D354), under a fiftieth of the frame's width.
        const NeuronClient::Point ship = shipAt(size, at);
        Assert::IsTrue(ship.x > 0.0f && ship.x <= size.width * 0.52f && ship.y > 0.0f && ship.y <= size.height * 0.5f + 1.0f,
                       L"The ship in the frame, in its upper left quarter or its middle");
      }
      // The longer lens of a frame wider than 16:9 has farther to widen in the same time.
      Assert::IsTrue(fastest < (aspect > 1.78 ? 0.35 : 0.25), L"Never faster than a quarter of its width a second, a third on the widest");
      Assert::AreEqual(36.0, lens(size, BURN - 1'000), 1e-6, L"Wide and still a second before the burn");
      Assert::AreEqual(36.0, lens(size, ShotUntil(behind) - 1), 1e-6);
    }
  }

  TEST_METHOD(TheFilmsLastCutIsToTheWholeStationWhereNothingMovesAndNoPressMovesIt)
  {
    // D351: nothing draws the camera back. From the docking to the control, on every frame, the ship or the station is in
    // the picture: the side shot's ship, the ember's throat in the middle, then at the cut the whole station, its middle
    // where the throat's was. From the cut on the camera is still: the same before the control, as it comes up, a minute
    // on, and across the press.
    const StartStation station;
    for (const NeuronClient::Size size : FRAMES)
    {
      const Arrival arrival(START);
      const NeuronClient::Rect frame = {0.0f, 0.0f, size.width, size.height};
      // The frame before the cut: the throat in the middle.
      const NeuronClient::MeshTransform exit =
        GameApp::ArrivalExhaustPose(arrival, GameApp::STATION_REST_RADIANS, station.lock, station.plan.geometry, AT_LOCK - 1);
      const std::array<float, 3> throat = NeuronClient::MeshPointAt(exit, {0.0f, 0.0f, -2.905f});
      const NeuronClient::Point before =
        CameraAt(arrival, station, size, AT_LOCK - 1).ScreenAt({throat[0], throat[1], throat[2]}).value_or(NeuronClient::Point{});
      Assert::AreEqual(size.width * 0.5f, before.x, 1.0f);
      Assert::AreEqual(size.height * 0.5f, before.y, 1.0f);
      // The cut: the whole station in the frame, its middle within a tenth of the frame of where the eye was.
      const GameApp::ArrivalCamera wide = CameraAt(arrival, station, size, AT_LOCK);
      double reach = 1.0;
      for (const GameApp::StationSection& section : station.plan.sections)
      {
        reach = std::max(reach, static_cast<double>(section.reachMeters));
      }
      for (int corner = 0; corner < 8; ++corner)
      {
        const std::optional<NeuronClient::Point> seen =
          wide.ScreenAt({(corner & 1) != 0 ? reach : -reach, (corner & 2) != 0 ? static_cast<double>(station.plan.heightMeters) : 0.0,
                         (corner & 4) != 0 ? reach : -reach});
        Assert::IsTrue(seen.has_value() && frame.Contains(*seen), L"The whole station in the frame at the cut");
      }
      const NeuronClient::Point middle =
        wide.ScreenAt({0.0, static_cast<double>(station.plan.heightMeters) * 0.5, 0.0}).value_or(NeuronClient::Point{});
      Assert::AreEqual(size.width * 0.5f, middle.x, size.width * 0.1f, L"The station where the throat was");
      Assert::AreEqual(size.height * 0.5f, middle.y, size.height * 0.1f);
      // Still from the cut on, and across the press.
      const double aspect = static_cast<double>(size.width) / static_cast<double>(size.height);
      const auto view = [&](const Arrival& _arrival, std::int64_t _at)
      { return GameApp::ArrivalViewAt(_arrival, station.plan, GameApp::STATION_REST_RADIANS, aspect, 0.0, 0.0, _at); };
      const auto same = [](const GameApp::ArrivalView& _a, const GameApp::ArrivalView& _b)
      {
        return _a.eye == _b.eye && _a.yawRadians == _b.yawRadians && _a.pitchRadians == _b.pitchRadians &&
               _a.fieldOfViewRadians == _b.fieldOfViewRadians;
      };
      const GameApp::ArrivalView cut = view(arrival, AT_LOCK);
      for (const std::int64_t at :
           {AT_LOCK + 16, AT_LOCK + GameApp::ARRIVAL_CONTROL_AFTER_MILLISECONDS, CONTROL - 1, CONTROL, CONTROL + 60'000})
      {
        Assert::IsTrue(same(cut, view(arrival, at)), L"Still from the cut on");
      }
      for (const std::int64_t press : {AT_LOCK + GameApp::ARRIVAL_CONTROL_AFTER_MILLISECONDS + 1, CONTROL, CONTROL + 60'000})
      {
        Arrival pressed(START);
        Assert::IsTrue(pressed.BringUp(press));
        for (std::int64_t at = press; at <= press + GameApp::ARRIVAL_RISE_MILLISECONDS + GameApp::ARRIVAL_HANDOFF_MILLISECONDS; at += 50)
        {
          Assert::IsTrue(same(cut, view(pressed, at)), L"No press moves the camera, early or late");
        }
      }
      // A skip from any shot lands on the same camera.
      for (std::size_t shot = 0; shot < GameApp::ARRIVAL_FILM_SHOTS; ++shot)
      {
        Arrival skipped(START);
        const std::int64_t at = (ShotFrom(shot) + ShotUntil(shot)) / 2;
        skipped.Skip(at);
        Assert::IsTrue(same(cut, view(skipped, at)), L"A skip lands on the whole station");
        Assert::AreEqual(1.0f, skipped.ControlShare(at), L"With the control standing");
        Assert::IsFalse(skipped.Moving(at));
      }
    }
  }

  TEST_METHOD(AheadTheLitShipStandsClearOfTheDarkStationAndClosesOnIt)
  {
    // D351: the camera flies a course of its own behind the ship, falling back from it and drawing aside, so the ship,
    // in the frame whole, shrinks while the station grows, and the gap between their boxes narrows without the ship ever
    // covering the station.
    const StartStation station;
    const std::size_t ahead = ShotOf(GameApp::ArrivalShotKind::StationAhead);
    for (const NeuronClient::Size size : FRAMES)
    {
      ArrivalBench bench(size);
      const NeuronClient::Rect frame = {0.0f, 0.0f, size.width, size.height};
      float shipWas = 1.0e9f;
      float stationWas = 0.0f;
      float gapWas = 1.0e9f;
      for (std::int64_t at = ShotFrom(ahead) + 100; at < ShotUntil(ahead); at += 1'000)
      {
        bench.StallTo(at);
        const GameApp::ArrivalLayout& layout = bench.screen.Layout();
        Assert::IsTrue(layout.shipBox.has_value() && layout.stationBox.has_value());
        const NeuronClient::Rect ship = layout.shipBox.value_or(NeuronClient::Rect{});
        const NeuronClient::Rect base = layout.stationBox.value_or(NeuronClient::Rect{});
        Assert::IsTrue(ship.left >= frame.left && ship.right <= frame.right && ship.top >= frame.top && ship.bottom <= frame.bottom,
                       L"The whole ship in the frame");
        Assert::IsTrue(base.left >= frame.left && base.right <= frame.right && base.top >= frame.top && base.bottom <= frame.bottom,
                       L"And the whole station");
        const float gap =
          std::max(std::max(base.left - ship.right, ship.left - base.right), std::max(base.top - ship.bottom, ship.top - base.bottom));
        Assert::IsTrue(gap <= gapWas + 0.5f, L"The gap narrows");
        Assert::IsTrue(ship.Width() < shipWas && base.Height() > stationWas, L"The ship shrinks as the station grows");
        shipWas = ship.Width();
        stationWas = base.Height();
        gapWas = gap;
      }
      Assert::IsTrue(gapWas > 0.0f, L"The ship never over the station");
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
    const auto wreck = StationTable().Find(static_cast<std::uint32_t>(NeuronClient::StationPart::SurveyShip));
    Assert::IsTrue(wreck.has_value());
    for (const NeuronClient::MeshInstance& mesh : meshes)
    {
      const bool reflective = mesh.part != *wreck && !StationTable().parts[mesh.part].glow;
      Assert::IsTrue(((mesh.flags & NeuronClient::MESH_INSTANCE_HIGHLIGHTS) != 0) == reflective);
    }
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
    bench.StallTo(BURN - 27'000);
    Assert::IsFalse(find(hot).has_value(), L"Under 500 K before the warm-up: not drawn");
    for (const std::int64_t until : {BURN - 10'000, CUT_OFF - 3'000, DOCKS + 1'000, AT_LOCK + 1'000})
    {
      bench.StallTo(until);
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

  TEST_METHOD(TheCoresFaceLightsTheBellFromItsMiddleAlongTheEnginesAxis)
  {
    // C-46, D355: the core's face lights the bell round it by one light at the face's middle, along the engine's axis,
    // as strong as a disc of the face's size and mean light is from far off, with six shadow views, which are made
    // every frame only while the ship moves. It lights the ship it stands on. None while the face gives no light a face
    // would show.
    ArrivalBench bench;
    const std::optional<std::size_t> hot = StationTable().Find(static_cast<std::uint32_t>(NeuronClient::StationPart::Exhaust));
    const std::optional<std::size_t> ship = StationTable().Find(static_cast<std::uint32_t>(NeuronClient::StationPart::SeatShip));
    Assert::IsTrue(hot.has_value() && ship.has_value());
    const NeuronClient::ModelPart& face = StationTable().parts[hot.value_or(0)];
    const std::array<float, 3> middle = {0.5f * (face.boundsMin[0] + face.boundsMax[0]), 0.5f * (face.boundsMin[1] + face.boundsMax[1]),
                                         0.5f * (face.boundsMin[2] + face.boundsMax[2])};
    const double radius = 0.5 * (static_cast<double>(face.boundsMax[0]) - static_cast<double>(face.boundsMin[0]));
    const auto find = [&](std::optional<std::size_t> _part) -> std::optional<NeuronClient::MeshInstance>
    {
      const auto& meshes = bench.Draw().Meshes();
      const auto found = std::ranges::find_if(meshes, [&](const NeuronClient::MeshInstance& _mesh) { return _mesh.part == *_part; });
      return found == meshes.end() ? std::nullopt : std::optional<NeuronClient::MeshInstance>(*found);
    };
    // The core's light is the one light with a cone that is not a spot; with it, its place among the pass's lights.
    const auto coreLight = [&]() -> std::optional<std::pair<NeuronClient::MeshLight, std::uint32_t>>
    {
      const auto& lights = bench.Draw().MeshLights();
      for (std::size_t at = 0; at < lights.size(); ++at)
      {
        if ((lights[at].flags & NeuronClient::MESH_LIGHT_SPOT) == 0 && lights[at].coneScale > 0.0f)
        {
          return std::pair{lights[at], static_cast<std::uint32_t>(at)};
        }
      }
      return std::nullopt;
    };
    const GameApp::Arrival course(START);
    bench.StallTo(BURN - 27'000);
    Assert::IsFalse(coreLight().has_value(), L"A cold core lights nothing");
    bench.StallTo(BURN - 25'000);
    Assert::IsTrue(find(hot).has_value(), L"At 625 K the face is drawn");
    Assert::IsFalse(coreLight().has_value(), L"and gives no light a face would show");
    for (const std::int64_t until : {BURN - 10'000, CUT_OFF - 3'000, DOCKS + 1'000})
    {
      bench.StallTo(until);
      const std::optional<NeuronClient::MeshInstance> foundCore = find(hot);
      const std::optional<NeuronClient::MeshInstance> foundHull = find(ship);
      const auto foundLight = coreLight();
      Assert::IsTrue(foundCore.has_value() && foundHull.has_value() && foundLight.has_value());
      const NeuronClient::MeshInstance core = foundCore.value_or(NeuronClient::MeshInstance{});
      const NeuronClient::MeshInstance hull = foundHull.value_or(NeuronClient::MeshInstance{});
      const auto [light, index] = foundLight.value_or(std::pair{NeuronClient::MeshLight{}, std::uint32_t{0}});
      const std::array<float, 3> place = NeuronClient::MeshPointAt(core.world, middle);
      const std::array<float, 3> downstream = {core.world[2], core.world[6], core.world[10]};
      for (std::size_t axis = 0; axis < 3; ++axis)
      {
        Assert::AreEqual(place[axis], light.position[axis], 1e-3f, L"At the face's middle");
        Assert::AreEqual(downstream[axis], light.direction[axis], 1e-6f, L"Along the engine's axis, downstream");
      }
      Assert::AreEqual(GameApp::ARRIVAL_CORE_LIGHT_REACH_METERS, light.reachMeters);
      Assert::AreEqual(0.5f, light.coneScale, L"((1 + cos) / 2)^2 round the axis");
      Assert::AreEqual(0.5f, light.coneOffset, L"and nothing straight back");
      Assert::AreEqual(until < DOCKS ? NeuronClient::MESH_LIGHT_MOVES : 0u, light.flags,
                       L"Its maps are made every frame while the ship moves");
      const std::array<double, 3> whole = GameApp::ArrivalCoreFaceLight(course.CoreHeat(until) * GameApp::ARRIVAL_CORE_KELVIN);
      const std::array<float, 4> star = GameApp::LinearFromDisplay(GameApp::STATION_STAR_COLOR);
      for (std::size_t channel = 0; channel < 3; ++channel)
      {
        const double expected = static_cast<double>(star[channel]) * whole[channel] * radius * radius;
        Assert::AreEqual(expected, static_cast<double>(light.color[channel]), expected * 1e-5,
                         L"A disc's light from far off: L a^2 at 1 m");
      }
      // The ship is lit by it.
      const NeuronClient::MeshPass& pass = bench.Draw().MeshPasses().front();
      const auto& indices = bench.Draw().MeshLightIndices();
      bool lit = false;
      for (std::uint32_t at = 0; at < hull.lightCount; ++at)
      {
        lit = lit || indices[pass.firstLightIndex + hull.lightFirst + at] == index;
      }
      Assert::IsTrue(lit, L"The ship is lit by its own core");
    }
    bench.now = AT_LOCK + 20'000;
    static_cast<void>(bench.Frame());
    Assert::IsFalse(coreLight().has_value(), L"None once the core is cold");
  }

  TEST_METHOD(TheCoresLightIsTheMeanOfAFaceCoolerAtItsRimAndItsSeams)
  {
    // C-46: the face is cooler toward its rim and toward each assembly's edge, and Planck's law is steep, so the whole
    // face gives much less than its middle's light would: 0.41 of it in the red at the burn's 2,700 K, and less the
    // cooler it is. The 16 x 16 sum is held to one sixteen times as fine.
    const auto fine = [](double _kelvin)
    {
      constexpr int STEPS = 256;
      std::array<double, 3> sum = {};
      for (int rim = 0; rim < STEPS; ++rim)
      {
        for (int seam = 0; seam < STEPS; ++seam)
        {
          const double share = (seam + 0.5) / STEPS;
          const double kelvin = _kelvin * (1.0 - GameApp::ARRIVAL_CORE_RIM_COOLER * (rim + 0.5) / STEPS) *
                                (1.0 - GameApp::ARRIVAL_CORE_SEAM_COOLER * share * share * share);
          const std::array<double, 3> body = kelvin < 500.0 ? std::array<double, 3>{} : GrayBody(kelvin);
          for (std::size_t channel = 0; channel < sum.size(); ++channel)
          {
            sum[channel] += body[channel] / (STEPS * STEPS);
          }
        }
      }
      return sum;
    };
    double redShareBefore = 0.0;
    for (const double kelvin : {900.0, 1'300.0, 1'800.0, 2'700.0})
    {
      const std::array<double, 3> whole = GameApp::ArrivalCoreFaceLight(kelvin);
      const std::array<double, 3> expected = fine(kelvin);
      const std::array<double, 3> middle = GrayBody(kelvin);
      for (std::size_t channel = 0; channel < whole.size(); ++channel)
      {
        Assert::AreEqual(expected[channel], whole[channel], expected[channel] * 5e-3);
        Assert::IsTrue(whole[channel] < middle[channel], L"Less than its middle's light");
      }
      Assert::IsTrue(whole[0] / middle[0] > redShareBefore, L"A hotter face is more even");
      redShareBefore = whole[0] / middle[0];
    }
    Assert::AreEqual(0.415, redShareBefore, 0.005, L"Two fifths of its middle's red at 2,700 K");
    const std::array<double, 3> cold = GameApp::ArrivalCoreFaceLight(499.0);
    Assert::AreEqual(0.0, cold[0] + cold[1] + cold[2], L"No light under 500 K");
  }

  TEST_METHOD(TheCoresLightOnTheBellsWallIsADiscsToWithinThreeQuarters)
  {
    // C-46: what one light can do for a disc. The bell's inner wall is MakeExhaust.py's measure of SeatShip.glb, two
    // cones from the throat, and the face stands at the back of the chamber behind the throat (D366), 4 cm down from
    // its back plate and 0.56 m up from the throat. Along the wall, MeshPS.hlsl's LampLight for a light of
    // ArrivalCoreLight's strength and fall is held to what a disc of the face's radius and even light gives, summed
    // over the disc: between 0.75 and 1.75 of it from 20 cm down the wall to the lip. With the face 4 cm down the throat
    // it was 0.92 to 1.36; deeper, the one light leans more on the wall near the throat than the disc does. The chamber's
    // own wall hides next to nothing of the disc from the bell's wall, so neither sum takes it (ADR-073).
    constexpr double FACE_RADIUS = 0.7415;
    constexpr double FACE_DOWN = -0.56;
    constexpr double PI = 3.14159265358979323846;
    struct WallPoint
    {
      double radius = 0.0;
      double along = 0.0;   // from the face's plane, downstream
      double inward = 0.0;  // the wall's normal: toward the axis,
      double forward = 0.0; // and downstream
    };
    const auto wallAt = [](double _fromThroat)
    {
      constexpr double THROAT = 0.756, KNEE_AT = 2.4, KNEE = 1.545, LIP_AT = 2.905, LIP = 1.686;
      const bool first = _fromThroat <= KNEE_AT;
      const double slope = first ? (KNEE - THROAT) / KNEE_AT : (LIP - KNEE) / (LIP_AT - KNEE_AT);
      const double length = std::sqrt(1.0 + slope * slope);
      return WallPoint{first ? THROAT + slope * _fromThroat : KNEE + slope * (_fromThroat - KNEE_AT), _fromThroat - FACE_DOWN, 1.0 / length,
                       slope / length};
    };
    // A face at _point as white as paper under an even disc of light 1: the sum over the disc of the two cosines over
    // pi d^2.
    const auto disc = [&](const WallPoint& _point)
    {
      constexpr int RINGS = 96, SPOKES = 192;
      double sum = 0.0;
      for (int ring = 0; ring < RINGS; ++ring)
      {
        const double from = FACE_RADIUS * (ring + 0.5) / RINGS;
        for (int spoke = 0; spoke < SPOKES; ++spoke)
        {
          const double turn = 2.0 * PI * (spoke + 0.5) / SPOKES;
          const double x = _point.radius - from * std::cos(turn);
          const double y = -from * std::sin(turn);
          const double squared = x * x + y * y + _point.along * _point.along;
          const double leaves = _point.along / std::sqrt(squared);
          const double meets = (x * _point.inward - _point.along * _point.forward) / std::sqrt(squared);
          if (leaves > 0.0 && meets > 0.0)
          {
            sum += leaves * meets / (PI * squared) * from * (FACE_RADIUS / RINGS) * (2.0 * PI / SPOKES);
          }
        }
      }
      return sum;
    };
    // MeshPS.hlsl's LampLight for the one light at the disc's middle, of light a^2 at 1 m.
    const auto light = [&](const WallPoint& _point)
    {
      const double squared = _point.radius * _point.radius + _point.along * _point.along;
      const double meters = std::sqrt(squared);
      const double facing = (_point.radius * _point.inward - _point.along * _point.forward) / meters;
      const double share = meters / GameApp::ARRIVAL_CORE_LIGHT_REACH_METERS;
      const double window = 1.0 - share * share * share * share;
      const double cone = 0.5 * (_point.along / meters) + 0.5;
      return FACE_RADIUS * FACE_RADIUS * window * window * cone * cone * facing / squared;
    };
    double least = 10.0;
    double most = 0.0;
    for (int tenths = 2; tenths <= 29; ++tenths)
    {
      const WallPoint point = wallAt(0.1 * tenths);
      const double share = light(point) / disc(point);
      least = std::min(least, share);
      most = std::max(most, share);
    }
    Assert::IsTrue(least > 0.75 && most < 1.75,
                   std::format(L"The light against the disc along the wall: {:.3f} to {:.3f}", least, most).c_str());
  }

  TEST_METHOD(TheBurnIsSeenAsAPlumeFromTheBellsExitAndOnlyWhileTheEngineBurns)
  {
    // C-46, D355: by the owner's choice the burn is seen, the second stated exception to D193. The plume is drawn in
    // the frame of the bell's exit, where the core's face is, at full strength from the burn's first frame to its last
    // and never before or after; and the pass is told where the camera stands, which the plume's light is summed from.
    ArrivalBench bench;
    const std::optional<std::size_t> dust = StationTable().Find(static_cast<std::uint32_t>(NeuronClient::StationPart::Plume));
    const std::optional<std::size_t> hot = StationTable().Find(static_cast<std::uint32_t>(NeuronClient::StationPart::Exhaust));
    Assert::IsTrue(dust.has_value() && hot.has_value());
    const auto find = [&](std::optional<std::size_t> _part) -> std::optional<NeuronClient::MeshInstance>
    {
      const auto& meshes = bench.Draw().Meshes();
      const auto found = std::ranges::find_if(meshes, [&](const NeuronClient::MeshInstance& _mesh) { return _mesh.part == *_part; });
      return found == meshes.end() ? std::nullopt : std::optional<NeuronClient::MeshInstance>(*found);
    };
    const StartStation station;
    const GameApp::Arrival course(START);
    for (const std::int64_t before : {BURN - 10'000, BURN - 1})
    {
      bench.StallTo(before);
      Assert::IsFalse(find(dust).has_value(), L"No plume before the burn");
    }
    for (const std::int64_t until : {BURN, BURN + 5'000, CUT_OFF - 1})
    {
      bench.StallTo(until);
      const std::optional<NeuronClient::MeshInstance> foundPlume = find(dust);
      const std::optional<NeuronClient::MeshInstance> foundCore = find(hot);
      Assert::IsTrue(foundPlume.has_value() && foundCore.has_value(), L"A plume while the engine burns");
      const NeuronClient::MeshInstance plume = foundPlume.value_or(NeuronClient::MeshInstance{});
      Assert::IsTrue(plume.world == foundCore.value_or(NeuronClient::MeshInstance{}).world, L"In the frame of the bell's exit");
      Assert::AreEqual(1.0f, plume.lamp);
      Assert::IsTrue((plume.flags & NeuronClient::MESH_INSTANCE_PLUME) != 0);
      const NeuronClient::Size size = SYSTEM_TABLET;
      const GameApp::ArrivalView view =
        GameApp::ArrivalViewAt(course, station.plan, GameApp::STATION_REST_RADIANS,
                               static_cast<double>(size.width) / static_cast<double>(size.height), 0.0, 0.0, until);
      const NeuronClient::MeshScene& scene = bench.Draw().MeshPasses().front().scene;
      for (std::size_t axis = 0; axis < 3; ++axis)
      {
        Assert::AreEqual(static_cast<float>(view.eye[axis]), scene.eye[axis], L"The pass is told where the camera stands");
      }
    }
    for (const std::int64_t after : {CUT_OFF, CUT_OFF + 5'000, AT_LOCK + 1'000})
    {
      bench.StallTo(after);
      Assert::IsFalse(find(dust).has_value(), L"None from the cut-off");
    }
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
      bench.StallTo(BURN - 100);
      Assert::AreEqual(0.0f, bench.screen.Hearing().burn, L"Not while the ship coasts and the core warms");
      std::size_t sampled = 0;
      for (std::int64_t until = BURN + 100; until < cutOff; until += 500)
      {
        bench.StallTo(until);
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
      bench.StallTo(cutOff + 1);
      Assert::AreEqual(0.0f, bench.screen.Hearing().burn, L"Cut off");
      bench.StallTo(AT_LOCK + 1'000);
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
    bench.StallTo(BURN + 3'000);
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
      for (std::int64_t at = FROM + 500; at < AT_LOCK; at += 500)
      {
        bench.StallTo(at);
        const GameApp::ArrivalLayout& layout = bench.screen.Layout();
        const GameApp::ArrivalCue cue = GameApp::ArrivalCueAt(at - START);
        Assert::AreEqual(cue.line != 0 && at > START + cue.lineFromMilliseconds, layout.premise.has_value());
        if (!layout.premise.has_value())
        {
          continue;
        }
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
    Assert::IsTrue(ShotFrom(side) <= CUT_OFF && ShotUntil(side) >= DOCKS + 2'000, L"The turn-over, the docking and the clamps in the shot");
    for (const NeuronClient::Size size : {SYSTEM_PHONE, SYSTEM_TABLET, SYSTEM_DESKTOP})
    {
      ArrivalBench sized(size);
      const NeuronClient::Rect frame = {0.0f, 0.0f, size.width, size.height};
      const float margin = size.width * 0.05f;
      for (std::int64_t at = ShotFrom(side); at < ShotUntil(side); at += 250)
      {
        sized.StallTo(at);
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

  TEST_METHOD(EveryShotsCameraIsOperatedFromRestToRest)
  {
    // D354: no shot of the film is a still, and none moves at a steady rate. Each shot's camera does one thing over its
    // shot, measured here by one figure a shot: it pans across the stars, closes on the nose, closes its lens on Hollin,
    // falls back from the ship, closes on the bell, closes on the docking, and draws back from the ember. It is at rest
    // for the shot's first half second and its last second, it only goes one way, and its rate comes up from nothing
    // and goes down to nothing without a jump. Shot 7's camera stands on the station and follows the ship: it has a
    // test of its own.
    const StartStation station;
    const Arrival arrival(START);
    using Kind = GameApp::ArrivalShotKind;
    const std::array<double, 3> dock = GameApp::ArrivalDockPoint(GameApp::STATION_REST_RADIANS, station.lock, station.plan.geometry);
    const std::array<double, 3> face = {std::sin(GameApp::STATION_REST_RADIANS), 0.0, std::cos(GameApp::STATION_REST_RADIANS)};
    const auto figure = [&](Kind _kind, double _aspect, std::int64_t _at)
    {
      const GameApp::ArrivalView view =
        GameApp::ArrivalViewAt(arrival, station.plan, GameApp::STATION_REST_RADIANS, _aspect, 0.0, 0.0, _at);
      const auto away = [&](const std::array<double, 3>& _from)
      { return std::hypot(view.eye[0] - _from[0], view.eye[1] - _from[1], view.eye[2] - _from[2]); };
      // The ship's middle on its course, and its nose, 15 m outward of it while it flies tail first.
      const double out = arrival.ShipOutMeters(_at);
      const NeuronClient::MeshTransform exit =
        GameApp::ArrivalExhaustPose(arrival, GameApp::STATION_REST_RADIANS, station.lock, station.plan.geometry, _at);
      switch (_kind)
      {
      case Kind::Stars:
        return view.yawRadians * 180.0 / 3.14159265358979; // the pan, in degrees
      case Kind::HollinOverNose:
        return away({dock[0] + face[0] * (out + 15.0), dock[1], dock[2] + face[2] * (out + 15.0)}); // from the nose
      case Kind::HollinCrossing:
        return std::tan(view.fieldOfViewRadians * 0.5); // the lens
      case Kind::IntoTheBell:
      case Kind::UpTheBell:
        return away({exit[3], exit[7], exit[11]}); // from the bell's exit
      case Kind::EmptyLock:
      case Kind::Side:
        return away(dock); // from where the ship docks
      default:
        return away({dock[0] + face[0] * out, dock[1], dock[2] + face[2] * out}); // from the ship
      }
    };
    struct Move
    {
      Kind kind;
      double from;  // the figure as the shot opens
      double until; // and as it ends
      double within;
    };
    // In metres. The camera falls back from 320 to 460 m behind the ship while it draws 14 to 18 m aside or 22 to 28 m
    // above, and stands 240 and then 145 m from the point it looks at, 3.4 m and 5 m from where the ship docks.
    constexpr std::array<Move, 6> MOVES = {{{Kind::HollinOverNose, 330.0, 270.0, 1e-6},
                                            {Kind::StationAhead, 320.5, 460.6, 0.3},
                                            {Kind::EmptyLock, 157.82, 111.04, 0.02},
                                            {Kind::IntoTheBell, 34.0, 27.0, 1e-6},
                                            {Kind::Side, 239.72, 145.30, 0.01},
                                            {Kind::UpTheBell, 27.0, 34.0, 1e-6}}};
    for (const NeuronClient::Size size : FRAMES)
    {
      const double aspect = static_cast<double>(size.width) / static_cast<double>(size.height);
      for (std::size_t shot = 0; shot < GameApp::ARRIVAL_FILM_SHOTS; ++shot)
      {
        const Kind kind = GameApp::ARRIVAL_SHOTS[shot].kind;
        if (kind == Kind::BehindCommand)
        {
          continue;
        }
        const std::int64_t from = ShotFrom(shot);
        const std::int64_t until = ShotUntil(shot);
        const double opens = figure(kind, aspect, from);
        const double ends = figure(kind, aspect, until - 1);
        Assert::AreEqual(opens, figure(kind, aspect, from + 500), 1e-6, L"At rest for half a second after the cut");
        Assert::AreEqual(ends, figure(kind, aspect, until - 1'000), 1e-6, L"And for a second before the next");
        if (kind == Kind::Stars)
        {
          Assert::AreEqual(9.0, std::abs(ends - opens), 1e-9, L"A pan of 9 degrees");
        }
        if (kind == Kind::HollinCrossing)
        {
          Assert::AreEqual(1.18, opens / ends, 1e-9, L"The lens closes from 1.18 of the shot's own");
        }
        for (const Move& move : MOVES)
        {
          if (move.kind == kind)
          {
            Assert::AreEqual(move.from, opens, move.within);
            Assert::AreEqual(move.until, ends, move.within);
          }
        }
        const double way = ends > opens ? 1.0 : -1.0;
        std::vector<double> steps;
        double was = opens;
        for (std::int64_t at = from + FRAME_MILLISECONDS; at < until; at += FRAME_MILLISECONDS)
        {
          const double now = figure(kind, aspect, at);
          steps.push_back((now - was) * way);
          was = now;
        }
        const double peak = *std::ranges::max_element(steps);
        Assert::IsTrue(peak > 0.0, L"No shot is a still");
        for (std::size_t step = 0; step < steps.size(); ++step)
        {
          Assert::IsTrue(steps[step] > -peak * 1e-6, L"It only goes one way");
          Assert::IsTrue(step == 0 || std::abs(steps[step] - steps[step - 1]) < peak * 0.05, L"Its rate never jumps");
        }
        // A steady move's greatest step is its mean one; an eased move's is well over it, and it starts and stops at
        // next to nothing.
        const double mean = std::abs(ends - opens) / static_cast<double>(steps.size());
        Assert::IsTrue(peak > mean * 1.3, L"Not at a steady rate");
        const std::size_t first = static_cast<std::size_t>(500 / FRAME_MILLISECONDS) + 2;
        const std::size_t last = steps.size() - static_cast<std::size_t>(1'000 / FRAME_MILLISECONDS) - 2;
        Assert::IsTrue(steps[first] < peak * 0.02 && steps[last] < peak * 0.02, L"From rest, to rest");
      }
    }
  }

  TEST_METHOD(TheBellsShotsGoRoundTheThroatAsTheyCloseAndDrawBack)
  {
    // D354: closing on the bell as the core warms, the camera goes from 9 degrees off the engine's axis to 14, so that the
    // bell's wall turns against the throat; drawing back from the ember it returns the same way. Both stay within the
    // 17.8 degrees from which the whole throat shows (TheThroatIsSeenWholeAndUnhiddenUpTheBellBeforeTheBurnAndDocked).
    const StartStation station;
    const Arrival arrival(START);
    const auto offAxisDegrees = [&](std::int64_t _at)
    {
      const GameApp::ArrivalView view = GameApp::ArrivalViewAt(arrival, station.plan, GameApp::STATION_REST_RADIANS, 1.6, 0.0, 0.0, _at);
      const NeuronClient::MeshTransform exit =
        GameApp::ArrivalExhaustPose(arrival, GameApp::STATION_REST_RADIANS, station.lock, station.plan.geometry, _at);
      const std::array<float, 3> downstream = NeuronClient::MeshPointAt(exit, {0.0f, 0.0f, 1.0f});
      const std::array<double, 3> axis = {downstream[0] - exit[3], downstream[1] - exit[7], downstream[2] - exit[11]};
      const std::array<double, 3> toEye = {view.eye[0] - exit[3], view.eye[1] - exit[7], view.eye[2] - exit[11]};
      return std::acos((axis[0] * toEye[0] + axis[1] * toEye[1] + axis[2] * toEye[2]) / std::hypot(toEye[0], toEye[1], toEye[2])) * 180.0 /
             3.14159265358979;
    };
    const std::size_t warming = ShotOf(GameApp::ArrivalShotKind::IntoTheBell);
    const std::size_t ember = ShotOf(GameApp::ArrivalShotKind::UpTheBell);
    // To a twentieth of a degree: the axis is taken from two points of the part's pose, a metre apart, in floats.
    Assert::AreEqual(9.0, offAxisDegrees(ShotFrom(warming)), 0.05);
    Assert::AreEqual(14.0, offAxisDegrees(ShotUntil(warming) - 1), 0.05);
    Assert::AreEqual(14.0, offAxisDegrees(ShotFrom(ember)), 0.05);
    Assert::AreEqual(9.0, offAxisDegrees(ShotUntil(ember) - 1), 0.05);
  }

  TEST_METHOD(BehindCommandTheCameraFollowsTheShipAMomentBehind)
  {
    // D354: shot 7's camera stands still on the station and turns to follow the ship as a hand does. Once its lens is
    // wide it looks, by a turn and a tilt that do not change, at where the ship was 250 ms before; so the ship itself
    // slips from there as it sweeps faster across the view through the burn, by a little, and never out of its part of
    // the frame (TheCutFromTheBellFindsTheShipWhereTheEyeWasThenTheLensWidensAndIsStillForTheBurn).
    const StartStation station;
    const Arrival arrival(START);
    const std::size_t behind = ShotOf(GameApp::ArrivalShotKind::BehindCommand);
    const std::array<double, 3> dock = GameApp::ArrivalDockPoint(GameApp::STATION_REST_RADIANS, station.lock, station.plan.geometry);
    const std::array<double, 3> face = {std::sin(GameApp::STATION_REST_RADIANS), 0.0, std::cos(GameApp::STATION_REST_RADIANS)};
    const auto shipAt = [&](std::int64_t _at)
    {
      const double out = arrival.ShipOutMeters(_at);
      return std::array<double, 3>{dock[0] + face[0] * out, dock[1], dock[2] + face[2] * out};
    };
    for (const NeuronClient::Size size : FRAMES)
    {
      const double aspect = static_cast<double>(size.width) / static_cast<double>(size.height);
      const auto view = [&](std::int64_t _at)
      { return GameApp::ArrivalViewAt(arrival, station.plan, GameApp::STATION_REST_RADIANS, aspect, 0.0, 0.0, _at); };
      // The view's turn and tilt from the line to where the ship was 250 ms before.
      const auto offsets = [&](std::int64_t _at)
      {
        const GameApp::ArrivalView now = view(_at);
        const std::array<double, 3> was = shipAt(_at - 250);
        const std::array<double, 3> to = {was[0] - now.eye[0], was[1] - now.eye[1], was[2] - now.eye[2]};
        return std::pair<double, double>{now.yawRadians - std::atan2(-to[0], -to[2]),
                                         now.pitchRadians - std::atan2(-to[1], std::hypot(to[0], to[2]))};
      };
      const auto slip = [&](std::int64_t _at)
      {
        const GameApp::ArrivalCamera camera = CameraAt(arrival, station, size, _at);
        const NeuronClient::Point is = camera.ScreenAt(shipAt(_at)).value_or(NeuronClient::Point{});
        const NeuronClient::Point was = camera.ScreenAt(shipAt(_at - 250)).value_or(NeuronClient::Point{});
        return std::hypot(is.x - was.x, is.y - was.y);
      };
      const std::array<double, 3> stands = view(ShotFrom(behind)).eye;
      const std::int64_t wide = ShotFrom(behind) + 10'200;
      const std::pair<double, double> held = offsets(wide);
      float most = 0.0f;
      for (std::int64_t at = ShotFrom(behind); at < ShotUntil(behind); at += FRAME_MILLISECONDS)
      {
        Assert::IsTrue(view(at).eye == stands, L"It stands where it stood");
        if (at >= wide)
        {
          const std::pair<double, double> now = offsets(at);
          Assert::AreEqual(held.first, now.first, 1e-9, L"Its turn from where the ship was does not change");
          Assert::AreEqual(held.second, now.second, 1e-9, L"Nor its tilt");
          most = std::max(most, slip(at));
        }
      }
      Assert::IsTrue(slip(BURN + 5'000) > slip(BURN - 1'000) * 2.0f, L"The slip grows as the ship sweeps faster");
      Assert::IsTrue(most > size.height * 0.004f && most < size.height * 0.03f, L"A little: 0.4 to 3 percent of the frame's height");
    }
  }

  TEST_METHOD(FromTheSideTheCameraGoesRoundTheDockingAndComesToRestWithTheShip)
  {
    // D354: the side shot's camera closes on the lock and goes round it, from 6 degrees outward of square to the course
    // to 3 degrees inward, while it leans toward the ship by a quarter of how far out the ship was a moment before. It
    // has come to rest 0.8 s after the ship docks, looking at the point between Command and the ship, and is still to
    // the cut.
    const StartStation station;
    const Arrival arrival(START);
    const std::size_t side = ShotOf(GameApp::ArrivalShotKind::Side);
    const std::array<double, 3> dock = GameApp::ArrivalDockPoint(GameApp::STATION_REST_RADIANS, station.lock, station.plan.geometry);
    const std::array<double, 3> face = {std::sin(GameApp::STATION_REST_RADIANS), 0.0, std::cos(GameApp::STATION_REST_RADIANS)};
    const std::array<double, 3> aim = {dock[0] - face[0] * 3.4, dock[1] + 5.0, dock[2] - face[2] * 3.4};
    const auto bearingDegrees = [&](std::int64_t _at)
    {
      const GameApp::ArrivalView view = GameApp::ArrivalViewAt(arrival, station.plan, GameApp::STATION_REST_RADIANS, 1.6, 0.0, 0.0, _at);
      const std::array<double, 3> from = {view.eye[0] - aim[0], 0.0, view.eye[2] - aim[2]};
      const double outward = from[0] * face[0] + from[2] * face[2];
      return std::asin(outward / std::hypot(from[0], from[2])) * 180.0 / 3.14159265358979;
    };
    Assert::AreEqual(6.0, bearingDegrees(ShotFrom(side)), 1e-6, L"Outward of square as the shot opens");
    Assert::AreEqual(-3.0, bearingDegrees(ShotUntil(side) - 1), 1e-6, L"Inward as it ends");
    for (const NeuronClient::Size size : FRAMES)
    {
      const double aspect = static_cast<double>(size.width) / static_cast<double>(size.height);
      const auto view = [&](std::int64_t _at)
      { return GameApp::ArrivalViewAt(arrival, station.plan, GameApp::STATION_REST_RADIANS, aspect, 0.0, 0.0, _at); };
      const auto aimed = [&](std::int64_t _at)
      { return CameraAt(arrival, station, size, _at).ScreenAt(aim).value_or(NeuronClient::Point{}); };
      // Leaning toward the ship as the shot opens: the point is off the frame's middle, toward Command's side.
      Assert::IsTrue(std::abs(aimed(ShotFrom(side)).x - size.width * 0.5f) > size.width * 0.01f, L"It leans toward the ship");
      const GameApp::ArrivalView rests = view(DOCKS + 800);
      const NeuronClient::Point settled = aimed(DOCKS + 800);
      Assert::AreEqual(size.width * 0.5f, settled.x, 1.0f, L"At rest on the point between Command and the ship");
      Assert::AreEqual(size.height * 0.5f, settled.y, 1.0f);
      for (std::int64_t at = DOCKS + 800; at < ShotUntil(side); at += FRAME_MILLISECONDS)
      {
        const GameApp::ArrivalView now = view(at);
        Assert::IsTrue(now.eye == rests.eye && now.yawRadians == rests.yawRadians && now.pitchRadians == rests.pitchRadians,
                       L"Still from 0.8 s after the docking to the cut");
      }
    }
  }

  TEST_METHOD(ReducedMotionWaitsAtTheLockForAnExplicitStart)
  {
    ArrivalBench bench(SYSTEM_PHONE);
    bench.reducedMotion = true;
    const auto first = bench.Frame();
    Assert::IsFalse(first.begun);
    // Settled at the lock at the course's moment there: the core 492.2 K, too cool to show or to be drawn (D193).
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
    const GameApp::ArrivalLayout& layout = bench.screen.Layout();
    Assert::IsTrue(layout.premise.has_value() && layout.charter.has_value() && layout.premise->bottom < layout.charter->top,
                   L"The full paragraph clears the charter on the narrow frame");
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
    // The film to its last second is NoFrameOfTheFilmBeginsTheRunButTheOneControl's; from there, frame by frame.
    ArrivalBench bench;
    bench.StallTo(AT_LOCK - 1'000);
    std::vector<GameApp::ArrivalResult> results = bench.RunTo(AT_LOCK + GameApp::ARRIVAL_CONTROL_AFTER_MILLISECONDS);
    Assert::IsFalse(bench.Shows(L"Bring the station up"), L"Not at the cut, nor for a beat after it (D351)");
    Assert::IsFalse(bench.screen.Layout().bringUp.has_value());
    Assert::IsTrue(bench.Shows(L"Skip"), L"Skip stands through the beat");
    const std::vector<GameApp::ArrivalResult> rest = bench.RunTo(CONTROL + 100);
    results.insert(results.end(), rest.begin(), rest.end());
    Assert::IsFalse(std::ranges::any_of(results, [](const GameApp::ArrivalResult& _result) { return _result.begun; }));
    Assert::IsTrue(bench.Shows(L"Bring the station up"));
    Assert::IsFalse(bench.Shows(L"Skip"), L"Skip has given way to it");
    Assert::IsFalse(bench.Shows(PREMISE), L"The premise is the film's, and has gone");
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

  TEST_METHOD(NothingBringsTheStationUpBeforeTheControlIsOnTheScreen)
  {
    // D351: through the film, the cut and the beat after it, Enter and a tap where the control will stand do nothing;
    // Escape in the beat brings the control at once and starts nothing; then the first press of it begins the run.
    ArrivalBench bench(SYSTEM_PHONE);
    NeuronClient::InputEvent enter;
    enter.kind = NeuronClient::InputKind::KeyDown;
    enter.key = NeuronClient::Key::Enter;
    NeuronClient::InputEvent escape = enter;
    escape.key = NeuronClient::Key::Escape;
    const NeuronClient::Point where = {SYSTEM_PHONE.width * 0.5f, SYSTEM_PHONE.height - 100.0f};
    for (const std::int64_t at : {START + 30'000, DOCKS + 500, AT_LOCK - 16, AT_LOCK, AT_LOCK + 700})
    {
      bench.StallTo(at);
      bench.now += FRAME_MILLISECONDS;
      Assert::IsFalse(bench.Frame({enter}).begun, L"Enter before the control");
      bench.now += FRAME_MILLISECONDS;
      Assert::IsFalse(bench.TapAt(where).begun, L"A tap where it will stand");
      Assert::IsFalse(bench.screen.Phase(bench.now) == ArrivalPhase::Rising);
    }
    Assert::IsFalse(bench.Shows(L"Bring the station up"));
    bench.now += FRAME_MILLISECONDS;
    Assert::IsFalse(bench.Frame({escape}).begun, L"Escape in the beat starts nothing");
    bench.now += FRAME_MILLISECONDS;
    static_cast<void>(bench.Frame());
    Assert::IsTrue(bench.Shows(L"Bring the station up"), L"And brings the control at once");
    const NeuronClient::Rect control = bench.screen.Layout().bringUp.value_or(NeuronClient::Rect{});
    Assert::IsTrue(control.Contains(where), L"Where the taps fell");
    Assert::IsFalse(bench.Frame().redrawAfterMilliseconds.has_value(), L"At rest");
    bench.now += FRAME_MILLISECONDS;
    Assert::IsTrue(bench.TapAt(where).begun);
  }

  TEST_METHOD(TheControlLeavesAsItIsPressedAndAnswersNothingMore)
  {
    ArrivalBench bench;
    bench.StallTo(CONTROL + 100);
    const NeuronClient::Point where = bench.screen.Layout().bringUp.value_or(NeuronClient::Rect{}).Center();
    Assert::IsTrue(bench.TapAt(where).begun);
    bench.now += GameApp::ARRIVAL_CONTROL_LEAVES_MILLISECONDS / 2;
    Assert::IsFalse(bench.TapAt(where).begun, L"Drawn as it goes, and dead");
    Assert::IsTrue(bench.Shows(L"Bring the station up"));
    Assert::IsFalse(bench.screen.Layout().bringUp.has_value());
    bench.now += GameApp::ARRIVAL_CONTROL_LEAVES_MILLISECONDS;
    static_cast<void>(bench.Frame());
    Assert::IsFalse(bench.Shows(L"Bring the station up"), L"Gone within a quarter second");
    Assert::IsTrue(bench.Shows(L"Skip"), L"The climb carries Skip");
  }

  TEST_METHOD(TheCharterStandsOverTheControlAndComesAndGoesWithIt)
  {
    // D352: "Your charter: restore the outpost." is words over the one control. It is not in the film, nor in the moment
    // before the control; it stands whole in the frame over the control, on every size; it answers nothing; and it goes
    // with the control when that is pressed.
    for (const NeuronClient::Size size : FRAMES)
    {
      ArrivalBench bench(size);
      for (std::size_t shot = 0; shot < GameApp::ARRIVAL_FILM_SHOTS; ++shot)
      {
        bench.StallTo(ShotFrom(shot) + 400);
        Assert::IsFalse(bench.Shows(CHARTER), L"Not in the film");
      }
      bench.StallTo(AT_LOCK + GameApp::ARRIVAL_CONTROL_AFTER_MILLISECONDS - FRAME_MILLISECONDS);
      Assert::IsFalse(bench.Shows(CHARTER) || bench.screen.Layout().charter.has_value(), L"Nor before the control");
      static_cast<void>(bench.RunTo(CONTROL + 100));
      Assert::IsTrue(bench.Shows(CHARTER) && bench.Shows(L"Bring the station up"));
      const NeuronClient::Rect charter = bench.screen.Layout().charter.value_or(NeuronClient::Rect{});
      const NeuronClient::Rect control = bench.screen.Layout().bringUp.value_or(NeuronClient::Rect{});
      Assert::IsTrue(charter.Width() > 0.0f && charter.left >= 0.0f && charter.right <= size.width && charter.top >= 0.0f,
                     L"Whole in the frame");
      Assert::IsTrue(charter.bottom <= control.top, L"Over the control, and clear of it");
      Assert::AreEqual(control.Center().x, charter.Center().x, 0.5f, L"Centred on it");
      Assert::IsFalse(bench.TapAt(charter.Center()).begun, L"Words, not a control");
      Assert::IsTrue(bench.screen.Phase(bench.now) == ArrivalPhase::Docked);
      Assert::IsTrue(bench.TapAt(control.Center()).begun);
      bench.now += GameApp::ARRIVAL_CONTROL_LEAVES_MILLISECONDS + FRAME_MILLISECONDS;
      static_cast<void>(bench.Frame());
      Assert::IsFalse(bench.Shows(CHARTER) || bench.Shows(L"Bring the station up"), L"Gone with the control");
    }
    // Landed by a skip, it stands with the control at once.
    ArrivalBench skipped;
    skipped.StallTo(START + 30'000);
    Assert::IsFalse(skipped.TapAt(skipped.screen.Layout().skip.value_or(NeuronClient::Rect{}).Center()).begun);
    skipped.now += FRAME_MILLISECONDS;
    static_cast<void>(skipped.Frame());
    Assert::IsTrue(skipped.Shows(CHARTER) && skipped.Shows(L"Bring the station up"));
  }

  TEST_METHOD(ReducedMotionTurnedOnInAnyShotLandsAtTheLockWithTheControlAndThePremise)
  {
    for (std::size_t shot = 0; shot < GameApp::ARRIVAL_SHOTS.size(); ++shot)
    {
      ArrivalBench bench(SYSTEM_PHONE);
      bench.StallTo(ShotFrom(shot));
      static_cast<void>(bench.RunTo(ShotFrom(shot) + 400));
      bench.reducedMotion = true;
      bench.now += FRAME_MILLISECONDS;
      const GameApp::ArrivalResult landed = bench.Frame();
      Assert::IsFalse(landed.begun, L"Landing never starts the run");
      Assert::IsTrue(bench.screen.Phase(bench.now) == ArrivalPhase::Docked);
      Assert::IsTrue(bench.Shows(L"Bring the station up") && bench.Shows(PREMISE) && !bench.Shows(L"Skip"));
      Assert::IsTrue(bench.Shows(CHARTER), L"The charter with the control");
      Assert::IsFalse(landed.redrawAfterMilliseconds.has_value(), L"At rest at once");
    }
  }

  TEST_METHOD(TheFilmIsTheSameAtAnyFramePace)
  {
    // What the film draws, where it lays its words and what it lets be heard are functions of the clock alone. A display at
    // 60 Hz, one that stalls to four frames a second, and one that stalls and then runs at 240 Hz for the three seconds
    // into each moment draw the same meshes with the same camera, the same words in the same places, and sound the same,
    // at the same moment; and each reaches the control. The moments: each line as it stands, a shot with no line and the
    // wreck's crossing between them, a second after the cut behind Command, the burn, the turn on the thrusters, the
    // lock, and the control once it is up. The three seconds into the last hold the last cut, the beat after it and the
    // control's coming; those into the burn's and the lock's hold the burn's start and the docking. StallTo rests on this.
    static constexpr std::array<std::int64_t, 10> MOMENTS = {START + 5'000,  START + 20'000, START + 29'000, START + 35'000,
                                                             START + 58'000, START + 77'000, BURN + 3'000,   CUT_OFF + 3'000,
                                                             DOCKS + 1'000,  CONTROL + 500};
    constexpr std::int64_t FAST_FRAME_MILLISECONDS = 4;
    constexpr std::int64_t RUN_IN_MILLISECONDS = 3'000;
    struct Drawn
    {
      NeuronClient::ClipTransform clip;
      std::vector<NeuronClient::MeshInstance> meshes;
      std::vector<NeuronClient::TextItem> texts;
      GameApp::ArrivalLayout layout;
      GameApp::ArrivalHearing hearing;
    };
    // One showing of the film with a frame at each of the moments exactly: a frame every _step, from _runIn before each
    // moment where one is given, and four a second until then.
    const auto drawnAt = [](std::int64_t _step, std::optional<std::int64_t> _runIn = std::nullopt)
    {
      ArrivalBench bench;
      std::vector<Drawn> drawn;
      drawn.reserve(MOMENTS.size());
      for (const std::int64_t at : MOMENTS)
      {
        if (_runIn.has_value())
        {
          bench.StallTo(at - *_runIn);
        }
        while (bench.now + _step < at)
        {
          bench.now += _step;
          static_cast<void>(bench.Frame());
        }
        bench.now = at;
        static_cast<void>(bench.Frame());
        drawn.push_back({bench.Draw().MeshPasses().front().scene.clip, bench.Draw().Meshes(), bench.Draw().Texts(), bench.screen.Layout(),
                         bench.screen.Hearing()});
      }
      return drawn;
    };
    const std::vector<Drawn> reference = drawnAt(FRAME_MILLISECONDS);
    Assert::IsTrue(reference[0].layout.premise.has_value() && reference[2].layout.premise.has_value() &&
                     reference[3].layout.premise.has_value() && !reference[4].layout.premise.has_value() &&
                     reference.back().layout.charter.has_value() && reference[6].hearing.burn == 1.0f &&
                     reference[7].hearing.thrust > 0.0f && reference[8].hearing.docked,
                   L"The three lines, the burn, the thrusters, the lock and the control among the moments");
    for (const std::vector<Drawn>& other : {drawnAt(STALLED_FRAME_MILLISECONDS), drawnAt(FAST_FRAME_MILLISECONDS, RUN_IN_MILLISECONDS)})
    {
      for (std::size_t moment = 0; moment < MOMENTS.size(); ++moment)
      {
        const Drawn& first = reference[moment];
        const Drawn& second = other[moment];
        Assert::IsTrue(first.clip == second.clip, L"The same camera");
        Assert::AreEqual(first.meshes.size(), second.meshes.size());
        for (std::size_t mesh = 0; mesh < first.meshes.size(); ++mesh)
        {
          Assert::IsTrue(first.meshes[mesh].world == second.meshes[mesh].world && first.meshes[mesh].lamp == second.meshes[mesh].lamp);
        }
        Assert::AreEqual(first.texts.size(), second.texts.size());
        for (std::size_t text = 0; text < first.texts.size(); ++text)
        {
          Assert::IsTrue(first.texts[text].text == second.texts[text].text && first.texts[text].style == second.texts[text].style &&
                           first.texts[text].bounds == second.texts[text].bounds && first.texts[text].color == second.texts[text].color,
                         L"The same words, in the same place, as far through their fade");
        }
        Assert::IsTrue(first.layout.premise == second.layout.premise && first.layout.skip == second.layout.skip &&
                         first.layout.bringUp == second.layout.bringUp && first.layout.charter == second.layout.charter &&
                         first.layout.ship == second.layout.ship && first.layout.shipBox == second.layout.shipBox &&
                         first.layout.stationBox == second.layout.stationBox && first.layout.wreck == second.layout.wreck,
                       L"The same places");
        const GameApp::ArrivalHearing& heard = first.hearing;
        const GameApp::ArrivalHearing& again = second.hearing;
        Assert::IsTrue(
          heard.ear == again.ear && heard.earForward == again.earForward && heard.earUp == again.earUp && heard.engine == again.engine &&
            heard.engineVelocity == again.engineVelocity && heard.burn == again.burn && heard.warming == again.warming &&
            heard.thrusters == again.thrusters && heard.thrustersVelocity == again.thrustersVelocity && heard.thrust == again.thrust &&
            heard.vents == again.vents && heard.ventsVelocity == again.ventsVelocity && heard.vent == again.vent &&
            heard.ventColdInMilliseconds == again.ventColdInMilliseconds && heard.lock == again.lock && heard.docked == again.docked,
          L"The same sounds from the same places");
      }
    }
    // At four frames a second the beat is not jumped: a frame falls in it, with no control, before one that has it.
    ArrivalBench slow;
    bool beat = false;
    while (slow.now < CONTROL + 250)
    {
      slow.now += 250;
      const GameApp::ArrivalResult result = slow.Frame();
      Assert::IsFalse(result.begun);
      beat = beat || (slow.now >= AT_LOCK && !slow.Shows(L"Bring the station up"));
    }
    Assert::IsTrue(beat && slow.Shows(L"Bring the station up"));
  }

  TEST_METHOD(TheLastCutBringsTheFreeLookHomeAndTheWholeStationCanBeLookedRound)
  {
    // D330, D351: a look round held up to the last cut is home on the whole station, as at any cut; and there a drag
    // still turns the camera, eases home, and starts nothing.
    ArrivalBench bench;
    bench.StallTo(AT_LOCK - 400);
    bench.Drag(600.0f, 120.0f);
    Assert::IsTrue(bench.screen.LookYawRadians() > 0.3);
    static_cast<void>(bench.RunTo(AT_LOCK + FRAME_MILLISECONDS));
    Assert::AreEqual(0.0, bench.screen.LookYawRadians(), L"Home at the cut");
    Assert::AreEqual(0.0, bench.screen.LookPitchRadians());
    static_cast<void>(bench.RunTo(CONTROL + 100));
    const auto clip = bench.Draw().MeshPasses().front().scene.clip;
    bench.Drag(600.0f, 0.0f);
    Assert::IsFalse(bench.Draw().MeshPasses().front().scene.clip == clip, L"The whole station looked round");
    Assert::IsTrue(bench.screen.Phase(bench.now) == ArrivalPhase::Docked, L"Which starts nothing");
    static_cast<void>(bench.RunTo(bench.now + GameApp::STATION_HOLD_MILLISECONDS + GameApp::STATION_EASE_MILLISECONDS + 100));
    Assert::IsTrue(bench.Draw().MeshPasses().front().scene.clip == clip, L"And home again");
    Assert::IsTrue(bench.Shows(L"Bring the station up"));
  }

  TEST_METHOD(ALookRoundMovesALineAsideOnceItHasBeenRead)
  {
    // A line is not moved before its words have been read; after, a look round fades it aside so that it hides nothing
    // the player turns to find (C-36, D330). The third line's shot: let go before it is laid in, the view has eased home,
    // STATION_HOLD and STATION_EASE on, before it has been read.
    const GameApp::ArrivalCue& cue = GameApp::ARRIVAL_CUES[2];
    const std::int64_t laid = START + cue.lineFromMilliseconds;
    const std::int64_t read = laid + LINE_WORDS[2] * 8'000 / 29;
    {
      ArrivalBench bench(SYSTEM_PHONE);
      bench.StallTo(laid + 600);
      bench.Drag(500.0f, 0.0f);
      Assert::IsTrue(bench.ShowsLine(LINES[2]), L"Not before it has been read");
    }
    ArrivalBench bench(SYSTEM_PHONE);
    bench.StallTo(read - GameApp::STATION_HOLD_MILLISECONDS - GameApp::STATION_EASE_MILLISECONDS - 300);
    bench.Drag(500.0f, 0.0f);
    static_cast<void>(bench.RunTo(read + 100));
    Assert::IsTrue(bench.ShowsLine(LINES[2]), L"Eased home, and read");
    bench.Drag(500.0f, 0.0f);
    Assert::IsFalse(bench.ShowsLine(LINES[2]), L"Aside for the look round");
  }

  TEST_METHOD(ACutBringsTheFreeLookHome)
  {
    // D330, the leader's reading: a drag turns the camera within a shot, and the next shot opens on its own camera.
    ArrivalBench bench;
    const std::size_t nose = ShotOf(GameApp::ArrivalShotKind::HollinOverNose);
    bench.StallTo(ShotUntil(nose) - 1'000);
    bench.Drag(600.0f, 0.0f);
    Assert::IsTrue(bench.screen.LookYawRadians() > 0.3, L"Looking round");
    static_cast<void>(bench.RunTo(ShotUntil(nose) + FRAME_MILLISECONDS));
    Assert::AreEqual(0.0, bench.screen.LookYawRadians(), L"Home at the cut");
    Assert::AreEqual(0.0, bench.screen.LookPitchRadians());
  }

  TEST_METHOD(NoFrameOfTheFilmBeginsTheRunButTheOneControl)
  {
    // D298 and D330: the run begins, and with it the music, only when the station is brought up: no frame of the film
    // begins it, nor a skip, nor the last cut. The client starts the background on that frame's result (ADR-082).
    for (const bool skip : {false, true})
    {
      ArrivalBench bench;
      if (skip)
      {
        // The film to the burn is the first showing's, frame by frame; this one is skipped there.
        bench.StallTo(BURN);
        NeuronClient::InputEvent escape;
        escape.kind = NeuronClient::InputKind::KeyDown;
        escape.key = NeuronClient::Key::Escape;
        Assert::IsFalse(bench.Frame({escape}).begun);
      }
      const std::vector<GameApp::ArrivalResult> results = bench.RunTo(CONTROL + 1'000);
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

  TEST_METHOD(ASkipInAnyShotLandsOnTheWholeStationWithTheControlAndThePressBeginsTheRun)
  {
    // The brief's matrix: skipped in every shot and in the moment before the control, by the button on a phone and by
    // Escape on a desktop, the film lands on the whole station with the control standing, starts nothing, and the control
    // then begins the run once.
    NeuronClient::InputEvent escape;
    escape.kind = NeuronClient::InputKind::KeyDown;
    escape.key = NeuronClient::Key::Escape;
    for (std::size_t shot = 0; shot < GameApp::ARRIVAL_SHOTS.size(); ++shot)
    {
      for (const bool byKey : {false, true})
      {
        ArrivalBench bench(byKey ? SYSTEM_DESKTOP : SYSTEM_PHONE);
        bench.StallTo(ShotFrom(shot));
        static_cast<void>(bench.RunTo(ShotFrom(shot) + 400));
        if (byKey)
        {
          bench.now += FRAME_MILLISECONDS;
          Assert::IsFalse(bench.Frame({escape}).begun, L"Skipping never starts the run");
        }
        else
        {
          const std::optional<NeuronClient::Rect> skip = bench.screen.Layout().skip;
          Assert::IsTrue(skip.has_value(), L"Skip is offered in every shot and before the control");
          Assert::IsFalse(bench.TapAt(skip.value_or(NeuronClient::Rect{}).Center()).begun);
        }
        Assert::IsTrue(bench.screen.Phase(bench.now) == ArrivalPhase::Docked);
        bench.now += FRAME_MILLISECONDS;
        static_cast<void>(bench.Frame());
        Assert::IsTrue(bench.Shows(L"Bring the station up") && !bench.Shows(L"Skip"), L"The control alone, standing");
        const std::optional<NeuronClient::Rect> control = bench.screen.Layout().bringUp;
        Assert::IsTrue(control.has_value());
        Assert::IsTrue(bench.TapAt(control.value_or(NeuronClient::Rect{}).Center()).begun, L"And it begins the run");
      }
    }
  }

  TEST_METHOD(TheArrivalDrawsAtTheDisplaysPaceAndStopsWhenItRests)
  {
    // D306, ADR-072: it animates, so it asks for every frame the display gives while it runs, and for none once it
    // rests at the lock waiting for the player.
    ArrivalBench bench;
    for (const GameApp::ArrivalResult& result : bench.RunTo(CONTROL - 1))
    {
      Assert::IsTrue(result.redrawAfterMilliseconds == GameApp::STATION_FRAME_MILLISECONDS);
    }
    static_cast<void>(bench.RunTo(CONTROL + 200));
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
    // the run has begun; the first save is a minute on. The arrival runs whole between, with a look round, at four frames
    // a second: no frame of it reaches the server, whatever the display's pace.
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
    bench.StallTo(START + 6'000);
    bench.Drag(400.0f, -120.0f);
    bench.StallTo(BEGINS_WALL - wallFromMonotonic);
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
  TEST_METHOD(EachLineOfThePremiseMayBeSpokenFromItsLayingInUntilItFades)
  {
    // D356: line 1 is laid in at 1.2 s and fades from 8.0 s, line 2 from 26.5 s to 31.5 s, line 3 from 34.0 s to 39.5 s.
    const GameApp::Arrival arrival(START);
    const auto at = [&](std::int64_t _film) { return GameApp::ArrivalPremiseVoiceAt(arrival, START + _film); };
    Assert::AreEqual<int>(0, at(0).line, L"Nothing in the black");
    Assert::AreEqual<int>(0, at(1'199).line);
    Assert::AreEqual<int>(1, at(1'200).line, L"As the first line is laid in");
    Assert::AreEqual<int>(1, at(7'999).line, L"Still heard while the line stands");
    Assert::AreEqual<int>(0, at(8'000).line, L"Gone as the line fades");
    Assert::AreEqual<int>(0, at(20'000).line, L"Nothing over Hollin");
    Assert::AreEqual<int>(2, at(26'500).line);
    Assert::AreEqual<int>(2, at(31'499).line);
    Assert::AreEqual<int>(0, at(31'500).line);
    Assert::AreEqual<int>(3, at(34'000).line);
    Assert::AreEqual<int>(3, at(39'499).line);
    Assert::AreEqual<int>(0, at(39'500).line);
    Assert::AreEqual<int>(0, at(AT_LOCK - START).line, L"Nothing at the lock");
  }

  TEST_METHOD(TheCrossingCarriesTwoDistinctLinesWithSilenceBetweenThem)
  {
    const GameApp::Arrival arrival(START);
    for (const GameApp::ArrivalCue& cue : GameApp::ARRIVAL_CUES)
    {
      for (const std::int64_t edge : {cue.lineFromMilliseconds, cue.FadeFrom(), cue.lineUntilMilliseconds})
      {
        for (std::int64_t film = edge - 1; film <= edge + 1; ++film)
        {
          const bool visible = film >= cue.lineFromMilliseconds && film < cue.lineUntilMilliseconds;
          const bool spoken = visible && film < cue.FadeFrom();
          Assert::AreEqual<int>(visible ? cue.line : 0, GameApp::ArrivalCueAt(film).line);
          Assert::AreEqual<int>(spoken ? cue.line : 0, GameApp::ArrivalPremiseVoiceAt(arrival, START + film).line);
        }
      }
    }
    Assert::AreEqual<int>(0, GameApp::ArrivalCueAt(33'000).line);
    Assert::AreEqual<int>(3, GameApp::ArrivalCueAt(GameApp::ARRIVAL_WRECK_CROSSES_MILLISECONDS).line);
    Assert::AreEqual<int>(0, GameApp::ArrivalCueAt(41'000).line);
  }

  TEST_METHOD(ASkippedArrivalSpeaksNoMoreOfThePremise)
  {
    GameApp::Arrival arrival(START);
    Assert::AreEqual<int>(1, GameApp::ArrivalPremiseVoiceAt(arrival, START + 3'000).line);
    arrival.Skip(START + 3'000);
    Assert::AreEqual<int>(0, GameApp::ArrivalPremiseVoiceAt(arrival, START + 3'000).line, L"The skip ends the line's voice");
    Assert::AreEqual<int>(0, GameApp::ArrivalPremiseVoiceAt(arrival, START + 27'000).line, L"And no later line is spoken");
  }

  TEST_METHOD(TheScoreHasTheFilmsTimeUntilTheLastCutOrASkip)
  {
    // D437: the score is in time with the film from its first frame, and is gone at the last cut, before the control.
    ArrivalBench bench;
    bench.now = START + 5'000;
    static_cast<void>(bench.Frame());
    Assert::IsTrue(bench.screen.Hearing().filmMilliseconds == std::optional<std::int64_t>{5'000});
    bench.now = AT_LOCK - 1;
    static_cast<void>(bench.Frame());
    Assert::IsTrue(bench.screen.Hearing().filmMilliseconds.has_value());
    bench.now = AT_LOCK;
    static_cast<void>(bench.Frame());
    Assert::IsFalse(bench.screen.Hearing().filmMilliseconds.has_value(), L"None from the cut to the whole station");

    ArrivalBench skipped;
    skipped.now = START + 5'000;
    static_cast<void>(skipped.Frame());
    NeuronClient::InputEvent escape;
    escape.kind = NeuronClient::InputKind::KeyDown;
    escape.key = NeuronClient::Key::Escape;
    static_cast<void>(skipped.Frame({escape}));
    Assert::IsFalse(skipped.screen.Hearing().filmMilliseconds.has_value(), L"Nor from a skip");
  }

  TEST_METHOD(TheCharterIsHeardFromItsComingUpPastThePress)
  {
    // D373: the charter's voice is due on the frame the charter is first drawn with the control at the lock, not before,
    // and on past the press that brings the light.
    ArrivalBench bench;
    bench.StallTo(AT_LOCK - 1'000);
    Assert::IsFalse(bench.screen.Hearing().charter, L"Not in the film");
    static_cast<void>(bench.RunTo(AT_LOCK + GameApp::ARRIVAL_CONTROL_AFTER_MILLISECONDS));
    Assert::IsFalse(bench.Shows(CHARTER));
    Assert::IsFalse(bench.screen.Hearing().charter, L"Nor before the charter shows");
    static_cast<void>(bench.RunTo(bench.now + FRAME_MILLISECONDS));
    Assert::IsTrue(bench.Shows(CHARTER));
    Assert::IsTrue(bench.screen.Hearing().charter, L"With it, on its first frame");
    static_cast<void>(bench.RunTo(CONTROL + 100));
    const std::optional<NeuronClient::Rect> control = bench.screen.Layout().bringUp;
    Assert::IsTrue(control.has_value());
    Assert::IsTrue(bench.TapAt(control.value_or(NeuronClient::Rect{}).Center()).begun);
    Assert::IsTrue(bench.screen.Hearing().charter, L"On the press's own frame");
    static_cast<void>(bench.RunTo(bench.now + 5'000));
    Assert::IsTrue(bench.screen.Hearing().charter, L"And on");
  }

  TEST_METHOD(ASkippedArrivalHearsTheCharterAtOnce)
  {
    // D373: after a skip the control stands at once, and the charter with it.
    ArrivalBench bench;
    static_cast<void>(bench.RunTo(START + 2'000));
    NeuronClient::InputEvent escape;
    escape.kind = NeuronClient::InputKind::KeyDown;
    escape.key = NeuronClient::Key::Escape;
    Assert::IsFalse(bench.screen.Hearing().charter, L"Not in the premise");
    static_cast<void>(bench.Frame({escape}));
    Assert::IsTrue(bench.screen.Hearing().charter, L"At the lock");
  }

  TEST_METHOD(AnArrivalStartedAtItsFirstFrameOpensOnTheBlack)
  {
    // D370: a launch can take seconds after its arrival is made before it draws; the client starts the film at the
    // first frame drawn, so the black and the first line are not spent while it cannot draw.
    ArrivalBench bench;
    bench.now = START + 5'000;
    bench.screen.StartAt(bench.now);
    static_cast<void>(bench.Frame());
    Assert::IsTrue(bench.screen.Phase(bench.now) == ArrivalPhase::Dark);
    Assert::AreEqual<int>(0, bench.screen.Hearing().premise.line, L"Still the black");
    bench.StallTo(START + 5'000 + 1'200);
    Assert::AreEqual<int>(1, bench.screen.Hearing().premise.line, L"The first line 1.2 s after the first frame");
  }

  TEST_METHOD(TheThrustersFireFromTheCutOffToTheLockWholeForTheTurnsTwoPushes)
  {
    // On the film's clock: the cut-off at 97.2 s, the turn over by 103.2 s, the ship at rest at the lock at 107.2 s. The
    // turn's two pushes, into it and out of it (D351), are heard whole; the braking alone between them and after.
    Assert::AreEqual<std::int64_t>(97'200, CUT_OFF - START);
    Assert::AreEqual<std::int64_t>(107'200, DOCKS - START);
    const GameApp::Arrival arrival(START);
    Assert::AreEqual(0.0f, arrival.ThrustShare(CUT_OFF - 1), L"Not while the engine burns");
    Assert::AreEqual(1.0f, arrival.ThrustShare(CUT_OFF), L"From the cut-off: the push into the turn");
    Assert::AreEqual(1.0f, arrival.ThrustShare(CUT_OFF + GameApp::ARRIVAL_TURN_BURST_MILLISECONDS - 1));
    Assert::AreEqual(GameApp::ARRIVAL_THRUSTERS_BRAKING_SHARE, arrival.ThrustShare(CUT_OFF + GameApp::ARRIVAL_TURN_BURST_MILLISECONDS),
                     L"The braking alone while it turns at its rate");
    Assert::AreEqual(1.0f, arrival.ThrustShare(CUT_OFF + GameApp::ARRIVAL_TURN_MILLISECONDS - GameApp::ARRIVAL_TURN_BURST_MILLISECONDS),
                     L"The push out of the turn");
    Assert::AreEqual(1.0f, arrival.ThrustShare(CUT_OFF + GameApp::ARRIVAL_TURN_MILLISECONDS - 1));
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
    Assert::AreEqual(arrival.CoreHeat(AT_LOCK + 5'000), arrival.VentShare(AT_LOCK + 5'000), 1e-12, L"On after the last cut");
    // Cold 2,700 / 83 = 32.53 s after the cut-off: 129.73 s on the film's clock.
    Assert::IsTrue(arrival.VentShare(CUT_OFF + 32'530) > 0.0);
    Assert::AreEqual(0.0, arrival.VentShare(CUT_OFF + 32'531), L"Silent once the core is cold");
  }

  TEST_METHOD(TheShipDocksOnItsCourseAtTheThrustersLastMoment)
  {
    GameApp::Arrival arrival(START);
    Assert::IsFalse(arrival.DockedOnCourse(DOCKS - 1));
    Assert::IsTrue(arrival.DockedOnCourse(DOCKS), L"At rest at the lock, before the ember and the last cut");
    Assert::IsTrue(arrival.DockedOnCourse(CONTROL + 60'000));
    Assert::IsTrue(arrival.BringUp(CONTROL + 60'000));
    Assert::IsTrue(arrival.DockedOnCourse(CONTROL + 61'000), L"And on as the light climbs");
    // Escape in the beat before the control brings the control and no more: the ship still docked on its course, the
    // vents still letting the core's heat out.
    GameApp::Arrival hurried(START);
    hurried.Skip(AT_LOCK + 300);
    Assert::AreEqual(1.0f, hurried.ControlShare(AT_LOCK + 300));
    Assert::IsTrue(hurried.DockedOnCourse(AT_LOCK + 300) && !hurried.Skipped());
    Assert::AreEqual(arrival.VentShare(AT_LOCK + 300), hurried.VentShare(AT_LOCK + 300));
  }

  TEST_METHOD(TheCoresLowFlowIsHeardWhileItWarmsAndNotOnceItBurns)
  {
    // D351: before the burn the core is brought up to temperature at a flow too low to brake the ship, and that flow is
    // heard from the bell as hot as the core is: nothing for the film's first 54.7 s, then rising to the burn, when the
    // engine itself takes over.
    GameApp::Arrival arrival(START);
    Assert::AreEqual(0.0f, arrival.WarmingShare(START), L"Silent in the black");
    Assert::AreEqual(0.0f, arrival.WarmingShare(BURN - 32'531), L"And until the core begins to warm, 54.7 s in");
    Assert::IsTrue(arrival.WarmingShare(BURN - 32'000) > 0.0f);
    Assert::AreEqual(static_cast<float>(arrival.CoreHeat(BURN - 10'000)), arrival.WarmingShare(BURN - 10'000), L"As hot as the core is");
    Assert::IsTrue(arrival.WarmingShare(BURN - 1) > 0.99f);
    Assert::AreEqual(0.0f, arrival.WarmingShare(BURN), L"The engine's own sound from the burn");
    Assert::AreEqual(0.0f, arrival.WarmingShare(CUT_OFF + 1'000));
    ArrivalBench bench;
    bench.now = BURN - 10'000;
    static_cast<void>(bench.Frame());
    Assert::AreEqual(arrival.WarmingShare(BURN - 10'000), bench.screen.Hearing().warming, L"What the screen lets be heard");
    arrival.Skip(BURN - 5'000);
    Assert::AreEqual(0.0f, arrival.WarmingShare(BURN - 5'000), L"Nor in a skipped arrival");
  }

  TEST_METHOD(ASkippedArrivalHearsNoThrustersNoVentsAndNoClamps)
  {
    GameApp::Arrival arrival(START);
    arrival.Skip(CUT_OFF + 2'000);
    for (const std::int64_t at : {CUT_OFF + 2'000, DOCKS, AT_LOCK, CONTROL + 1'000})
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
    // How long until the core is cold, 1 s before the last cut: 32.53 s from the cut-off.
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
