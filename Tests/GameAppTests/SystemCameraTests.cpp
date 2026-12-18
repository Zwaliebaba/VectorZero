#include "pch.h"

#include "PerspectiveCamera.h"
#include "SystemCamera.h"
#include "Valen.h"

#include <cmath>
#include <algorithm>
#include <cstdint>
#include <format>
#include <numbers>
#include <optional>
#include <vector>

using namespace Microsoft::VisualStudio::CppUnitTestFramework;
using GameApp::MapAnchor;
using GameApp::MapAnchorKind;
using GameApp::MapPose;
using GameApp::SystemCamera;

namespace GameAppTests
{

namespace
{

constexpr NeuronClient::Size VIEWPORT = {1'920.0f, 1'080.0f};
constexpr double PIXELS_PER_MILLIMETER = 1'920.0 / 508.0;
constexpr double DAY_TWO_SECONDS = 48'360.0; // day 2 at 08:26
constexpr std::int64_t FRAME_MILLISECONDS = 16;
constexpr double STEP = std::numbers::ln2; // a doubling

/// One notch of the wheel, in log scale.
[[nodiscard]] double Notch() noexcept
{
  return std::log(GameApp::SYSTEM_VIEW_WHEEL_NOTCH_FACTOR);
}

[[nodiscard]] SystemCamera MakeCamera(const CommonLogic::StarSystem& _system, double _timeSeconds)
{
  SystemCamera camera;
  camera.SetViewport(VIEWPORT, PIXELS_PER_MILLIMETER);
  static_cast<void>(camera.Advance(0, _system, _timeSeconds)); // the clock starts at 0
  return camera;
}

/// Frames of FRAME_MILLISECONDS from _clock until the view stops; returns how many it took.
int Settle(SystemCamera& _camera, const CommonLogic::StarSystem& _system, double _timeSeconds, std::int64_t& _clock)
{
  int frames = 0;
  while (frames < 1'000 && _camera.Advance(_clock += FRAME_MILLISECONDS, _system, _timeSeconds))
  {
    ++frames;
  }
  return frames;
}

[[nodiscard]] NeuronClient::Projected Drawn(const SystemCamera& _camera, const CommonLogic::StarSystem& _system, double _timeSeconds,
                                            CommonLogic::Vec2 _world)
{
  return _camera.CameraAt(_system, _timeSeconds, VIEWPORT, PIXELS_PER_MILLIMETER).Project({_world.x, _world.y, 0.0});
}

[[nodiscard]] CommonLogic::Vec2 Under(const SystemCamera& _camera, const CommonLogic::StarSystem& _system, double _timeSeconds,
                                      NeuronClient::Point _pixel)
{
  const std::optional<NeuronClient::WorldPoint> at =
    _camera.CameraAt(_system, _timeSeconds, VIEWPORT, PIXELS_PER_MILLIMETER).ToPlane(_pixel);
  Assert::IsTrue(at.has_value(), L"The pixel is on the plane");
  return {at.value_or(NeuronClient::WorldPoint{}).x, at.value_or(NeuronClient::WorldPoint{}).y};
}

[[nodiscard]] double Degrees(double _degrees)
{
  return _degrees * std::numbers::pi / 180.0;
}

} // namespace

// D200, ADR-045, ADR-049, Game/System-Map.md 2.19: the 3D system view's camera.
TEST_CLASS(SystemCameraTests)
{
public:
  TEST_METHOD(TravelUsesElapsedTimeAndDirectInputTakesOver)
  {
    const auto system = CommonLogic::MakeValen();
    SystemCamera camera = MakeCamera(system, 0.0);
    camera.SetAngles(0.0, 0.4);
    auto goal = camera.Shown();
    goal.turnRadians = 1.0;
    camera.TravelTo(goal, 0, 360, system, 0.0);
    Assert::IsTrue(camera.Advance(90, system, 0.0));
    Assert::AreEqual(0.103515625, camera.Shown().turnRadians, 1e-8);
    Assert::IsTrue(camera.Advance(180, system, 0.0));
    Assert::AreEqual(0.5, camera.Shown().turnRadians, 1e-8);
    Assert::IsTrue(camera.Advance(270, system, 0.0));
    Assert::AreEqual(0.896484375, camera.Shown().turnRadians, 1e-8);
    Assert::IsFalse(camera.Advance(360, system, 0.0));
    Assert::AreEqual(1.0, camera.Shown().turnRadians, 1e-8);
    goal.turnRadians = 0.0;
    camera.TravelTo(goal, 360, 360, system, 0.0);
    Assert::IsTrue(camera.Advance(540, system, 0.0));
    camera.Drag({100.0f, 100.0f}, {10.0f, 0.0f}, system, 0.0);
    Assert::IsFalse(camera.Advance(720, system, 0.0));
    Assert::AreEqual(0.5, camera.Shown().turnRadians, 1e-8);
  }

  TEST_METHOD(TheZoomRangeIsFromAMoonToTheWholeSystem)
  {
    const CommonLogic::StarSystem valen = CommonLogic::MakeValen();
    SystemCamera camera = MakeCamera(valen, 0.0);
    camera.Frame({}, 1.0e20, valen, 0.0);
    Assert::AreEqual(camera.WidestMetersPerMillimeter(), camera.MetersPerMillimeter(), 1.0);
    camera.Frame({}, 1.0, valen, 0.0);
    Assert::AreEqual(GameApp::SYSTEM_VIEW_CLOSEST_METERS_PER_MILLIMETER, camera.MetersPerMillimeter(), 1e-3);
    Assert::AreEqual(35'000.0, GameApp::SYSTEM_VIEW_WIDEST_METERS_PER_MILLIMETER / GameApp::SYSTEM_VIEW_CLOSEST_METERS_PER_MILLIMETER,
                     1e-9);
    std::int64_t clock = 0;
    for (int notch = 0; notch < 60; ++notch)
    {
      camera.ZoomBy(-Notch(), std::nullopt);
    }
    Settle(camera, valen, 0.0, clock);
    Assert::AreEqual(camera.WidestMetersPerMillimeter(), camera.MetersPerMillimeter(), 1.0, L"Held at its widest");
  }

  TEST_METHOD(TheWidestViewHoldsTessalysRing)
  {
    const CommonLogic::StarSystem valen = CommonLogic::MakeValen();
    SystemCamera camera = MakeCamera(valen, DAY_TWO_SECONDS);
    camera.Frame({}, GameApp::SYSTEM_VIEW_WIDEST_METERS_PER_MILLIMETER, valen, DAY_TWO_SECONDS);
    const std::optional<CommonLogic::GroupId> tessaly = valen.FindGroup("Tessaly");
    Assert::IsTrue(tessaly.has_value());
    const CommonLogic::Vec2 at = valen.GroupCenterAt(tessaly.value_or(CommonLogic::GroupId{}), DAY_TWO_SECONDS);
    const NeuronClient::Projected drawn = Drawn(camera, valen, DAY_TWO_SECONDS, at);
    Assert::IsTrue(drawn.pixel.x > 0.0f && drawn.pixel.x < VIEWPORT.width, L"Tessaly Reach, at 43 AU, is in view");
  }

  TEST_METHOD(AZoomKeepsWhatIsUnderThePivot)
  {
    const CommonLogic::StarSystem valen = CommonLogic::MakeValen();
    SystemCamera camera = MakeCamera(valen, 0.0);
    camera.Frame({1.2e12, 0.0}, 1.0e9, valen, 0.0);
    const NeuronClient::Point pivot = {1'500.0f, 300.0f};
    const CommonLogic::Vec2 under = Under(camera, valen, 0.0, pivot);
    camera.ZoomBy(std::log(4.0), pivot);
    std::int64_t clock = 0;
    // Every frame of the ease, not only the last, holds the point under the pivot.
    for (int frame = 0; frame < 100 && camera.Advance(clock += FRAME_MILLISECONDS, valen, 0.0); ++frame)
    {
      const NeuronClient::Projected drawn = Drawn(camera, valen, 0.0, under);
      Assert::AreEqual(static_cast<double>(pivot.x), static_cast<double>(drawn.pixel.x), 0.5);
      Assert::AreEqual(static_cast<double>(pivot.y), static_cast<double>(drawn.pixel.y), 0.5);
    }
    Assert::IsFalse(camera.Moving());
    Assert::AreEqual(2.5e8, camera.MetersPerMillimeter(), 1.0);
    const NeuronClient::Projected drawn = Drawn(camera, valen, 0.0, under);
    Assert::AreEqual(static_cast<double>(pivot.x), static_cast<double>(drawn.pixel.x), 0.5);
    Assert::AreEqual(static_cast<double>(pivot.y), static_cast<double>(drawn.pixel.y), 0.5);
  }

  TEST_METHOD(APanMovesThePlaneWithTheFinger)
  {
    const CommonLogic::StarSystem valen = CommonLogic::MakeValen();
    SystemCamera camera = MakeCamera(valen, 0.0);
    camera.Frame({}, 1.0e10, valen, 0.0);
    const NeuronClient::Point from = {700.0f, 600.0f};
    const CommonLogic::Vec2 under = Under(camera, valen, 0.0, from);
    camera.Drag(from, {120.0f, -80.0f}, valen, 0.0);
    Assert::IsFalse(camera.Moving(), L"A gesture is never eased");
    const NeuronClient::Projected drawn = Drawn(camera, valen, 0.0, under);
    Assert::AreEqual(820.0, static_cast<double>(drawn.pixel.x), 0.5);
    Assert::AreEqual(520.0, static_cast<double>(drawn.pixel.y), 0.5);
  }

  TEST_METHOD(ANarrowViewFollowsItsGroup)
  {
    // The focus on Hollin, close in, moves with Hollin, so the group stays put on the screen.
    const CommonLogic::StarSystem valen = CommonLogic::MakeValen();
    const std::optional<CommonLogic::GroupId> hollin = valen.FindGroup("Hollin");
    Assert::IsTrue(hollin.has_value());
    const CommonLogic::GroupId group = hollin.value_or(CommonLogic::GroupId{});
    SystemCamera camera = MakeCamera(valen, 0.0);
    camera.Frame(valen.GroupCenterAt(group, 0.0), 1.4e7, valen, 0.0);
    Assert::IsTrue(camera.Followed() == hollin);
    const CommonLogic::Vec2 later = camera.FocusAt(valen, DAY_TWO_SECONDS);
    const CommonLogic::Vec2 center = valen.GroupCenterAt(group, DAY_TWO_SECONDS);
    Assert::AreEqual(center.x, later.x, 1.0);
    Assert::AreEqual(center.y, later.y, 1.0);
  }

  TEST_METHOD(TurningAndTiltingAreHeld)
  {
    const CommonLogic::StarSystem valen = CommonLogic::MakeValen();
    SystemCamera camera = MakeCamera(valen, 0.0);
    camera.TiltDrag(10.0);
    Assert::AreEqual(Degrees(NeuronClient::PerspectiveCamera::TILT_MOST_DEGREES), camera.TiltRadians(), 1e-12);
    camera.TiltDrag(-10.0);
    Assert::AreEqual(Degrees(NeuronClient::PerspectiveCamera::TILT_LEAST_DEGREES), camera.TiltRadians(), 1e-12);
    camera.Twist(0.5);
    camera.Twist(0.25);
    Assert::AreEqual(0.75, camera.TurnRadians(), 1e-12);
    camera.SetAngles(0.0, Degrees(NeuronClient::PerspectiveCamera::TILT_DEFAULT_DEGREES));
    Assert::AreEqual(Degrees(NeuronClient::PerspectiveCamera::TILT_DEFAULT_DEGREES), camera.TiltRadians(), 1e-12);
    Assert::AreEqual(0.0, camera.TurnRadians(), 1e-12);
    // A press of Q eases the turn there the shorter way round.
    camera.TurnBy(-Degrees(15.0));
    std::int64_t clock = 0;
    static_cast<void>(camera.Advance(clock += FRAME_MILLISECONDS, valen, 0.0));
    Assert::IsTrue(camera.TurnRadians() > Degrees(345.0) && camera.TurnRadians() < Degrees(360.0), L"Through 0, not round");
    Settle(camera, valen, 0.0, clock);
    Assert::AreEqual(Degrees(345.0), camera.TurnRadians(), 1e-12);
  }

  // M5, M10: a button or a key keeps the middle; fractional notches of the wheel sum exactly.
  TEST_METHOD(TheButtonsAndKeysKeepTheMiddle)
  {
    const CommonLogic::StarSystem valen = CommonLogic::MakeValen();
    const std::optional<CommonLogic::GroupId> hollin = valen.FindGroup("Hollin");
    Assert::IsTrue(hollin.has_value());
    const CommonLogic::Vec2 center = valen.GroupCenterAt(hollin.value_or(CommonLogic::GroupId{}), DAY_TWO_SECONDS);
    const NeuronClient::Point middle = {VIEWPORT.width * 0.5f, VIEWPORT.height * 0.5f};
    const std::vector<std::vector<double>> inputs = {{STEP}, {-STEP}, {-STEP, -STEP, -STEP}};
    int checked = 0;
    for (const std::vector<double>& steps : inputs)
    {
      SystemCamera camera = MakeCamera(valen, DAY_TWO_SECONDS);
      camera.Frame(center + CommonLogic::Vec2{3.0e9, -1.0e9}, 2.0e8, valen, DAY_TWO_SECONDS);
      const CommonLogic::Vec2 was = camera.FocusAt(valen, DAY_TWO_SECONDS);
      for (double step : steps)
      {
        camera.ZoomBy(step, std::nullopt);
      }
      std::int64_t clock = 0;
      while (camera.Advance(clock += FRAME_MILLISECONDS, valen, DAY_TWO_SECONDS) && clock < 5'000)
      {
        const NeuronClient::Projected drawn = Drawn(camera, valen, DAY_TWO_SECONDS, was);
        Assert::AreEqual(static_cast<double>(middle.x), static_cast<double>(drawn.pixel.x), 1.0);
        Assert::AreEqual(static_cast<double>(middle.y), static_cast<double>(drawn.pixel.y), 1.0);
        ++checked;
      }
      const NeuronClient::Projected drawn = Drawn(camera, valen, DAY_TWO_SECONDS, was);
      Assert::AreEqual(static_cast<double>(middle.x), static_cast<double>(drawn.pixel.x), 1.0);
      Assert::AreEqual(static_cast<double>(middle.y), static_cast<double>(drawn.pixel.y), 1.0);
    }
    Assert::IsTrue(checked >= 40, L"The ease ran for frames");
    // Eight quarter notches are two notches, in ln s.
    SystemCamera quarters = MakeCamera(valen, 0.0);
    SystemCamera whole = MakeCamera(valen, 0.0);
    quarters.Frame({}, 2.0e9, valen, 0.0);
    whole.Frame({}, 2.0e9, valen, 0.0);
    for (int index = 0; index < 8; ++index)
    {
      quarters.WheelBy(0.25 * Notch(), std::nullopt, valen, 0.0);
    }
    whole.WheelBy(2.0 * Notch(), std::nullopt, valen, 0.0);
    Assert::AreEqual(whole.Target().logScale, quarters.Target().logScale, 1e-12);
  }

  // M10 (D220, D323): the wheel keeps the plane under the cursor in and out, and near the horizon the
  // clamp holds; with no cursor over the map it keeps the middle both ways.
  TEST_METHOD(TheWheelZoomsAboutTheCursorBothWays)
  {
    const CommonLogic::StarSystem valen = CommonLogic::MakeValen();
    const std::optional<CommonLogic::GroupId> tessaly = valen.FindGroup("Tessaly");
    Assert::IsTrue(tessaly.has_value());
    const CommonLogic::Vec2 at = valen.GroupCenterAt(tessaly.value_or(CommonLogic::GroupId{}), DAY_TWO_SECONDS);
    SystemCamera camera = MakeCamera(valen, DAY_TWO_SECONDS);
    camera.Frame({}, 1.0e20, valen, DAY_TWO_SECONDS);
    const NeuronClient::Point cursor = Drawn(camera, valen, DAY_TWO_SECONDS, at).pixel;
    Assert::IsTrue(cursor.x > 0.0f && cursor.x < VIEWPORT.width && cursor.y > 0.0f && cursor.y < VIEWPORT.height, L"Tessaly in view");
    camera.WheelBy(2.0 * Notch(), cursor, valen, DAY_TWO_SECONDS);
    std::int64_t clock = 0;
    Settle(camera, valen, DAY_TWO_SECONDS, clock);
    NeuronClient::Projected drawn = Drawn(camera, valen, DAY_TWO_SECONDS, at);
    Assert::AreEqual(static_cast<double>(cursor.x), static_cast<double>(drawn.pixel.x), 1.0);
    Assert::AreEqual(static_cast<double>(cursor.y), static_cast<double>(drawn.pixel.y), 1.0);
    Assert::AreEqual(std::log(camera.WidestMetersPerMillimeter()) - 2.0 * Notch(), camera.Shown().logScale, 1e-12);
    // Out again about the same cursor, every frame of the ease holds Tessaly under it.
    camera.WheelBy(-Notch(), cursor, valen, DAY_TWO_SECONDS);
    while (camera.Advance(clock += FRAME_MILLISECONDS, valen, DAY_TWO_SECONDS))
    {
      drawn = Drawn(camera, valen, DAY_TWO_SECONDS, at);
      Assert::AreEqual(static_cast<double>(cursor.x), static_cast<double>(drawn.pixel.x), 1.0);
      Assert::AreEqual(static_cast<double>(cursor.y), static_cast<double>(drawn.pixel.y), 1.0);
    }
    Assert::AreEqual(std::log(camera.WidestMetersPerMillimeter()) - Notch(), camera.Shown().logScale, 1e-12);

    // At 75°, the top of the view looks past the horizon: the focus moves at most four camera distances.
    SystemCamera tilted = MakeCamera(valen, DAY_TWO_SECONDS);
    tilted.SetAngles(0.0, Degrees(75.0));
    tilted.Frame({}, 1.0e9, valen, DAY_TWO_SECONDS);
    const double distance = tilted.CameraAt(valen, DAY_TWO_SECONDS, VIEWPORT, PIXELS_PER_MILLIMETER).Distance();
    for (const double notch : {Notch(), -Notch()})
    {
      const CommonLogic::Vec2 before = tilted.FocusAt(valen, DAY_TWO_SECONDS);
      tilted.WheelBy(notch, NeuronClient::Point{VIEWPORT.width * 0.5f, 1.0f}, valen, DAY_TWO_SECONDS);
      Settle(tilted, valen, DAY_TWO_SECONDS, clock);
      const CommonLogic::Vec2 after = tilted.FocusAt(valen, DAY_TWO_SECONDS);
      Assert::IsTrue(std::isfinite(after.x) && std::isfinite(after.y), L"No NaN");
      Assert::IsTrue(CommonLogic::Distance(before, after) <= 4.0 * distance * std::max(1.0, std::exp(-notch)), L"The horizon clamp holds");
    }

    // No cursor over the map: the middle stays, in and out.
    for (const double notch : {Notch(), -Notch()})
    {
      SystemCamera middle = MakeCamera(valen, DAY_TWO_SECONDS);
      middle.Frame({2.0e11, -1.0e11}, 1.0e9, valen, DAY_TWO_SECONDS);
      const CommonLogic::Vec2 was = middle.FocusAt(valen, DAY_TWO_SECONDS);
      middle.WheelBy(notch, std::nullopt, valen, DAY_TWO_SECONDS);
      Settle(middle, valen, DAY_TWO_SECONDS, clock);
      Assert::AreEqual(0.0, CommonLogic::Distance(was, middle.FocusAt(valen, DAY_TWO_SECONDS)), 1e-2);
    }
  }

  // D323: k notches out and k back in, the cursor still, put the view back where it was: off the middle,
  // at three tilts, at 60 and at 144 frames a second, each notch let to settle or the next sent two frames
  // after it, and the way back started once the way out has settled or one or two frames after its last
  // notch. A notch against the wheel's ease under way moves its target, never past the shown scale the old
  // way (M9), so the view never goes further out after the reversal. Notches out that reach the widest are
  // centred, and one the bound moved has lost its pivot: neither can come back exactly, and no run here
  // reaches either.
  TEST_METHOD(AWheelOutAndBackInReturnsToTheStart)
  {
    const CommonLogic::StarSystem valen = CommonLogic::MakeValen();
    const std::optional<CommonLogic::GroupId> hollin = valen.FindGroup("Hollin");
    Assert::IsTrue(hollin.has_value());
    const CommonLogic::Vec2 center = valen.GroupCenterAt(hollin.value_or(CommonLogic::GroupId{}), DAY_TWO_SECONDS);
    const NeuronClient::Point cursor = {1'400.0f, 300.0f};
    double worstFocus = 0.0;
    double worstLog = 0.0;
    double furthest = 0.0; // how far out past where the way back began the view went, in ln s
    int runs = 0;
    for (const double tilt : {Degrees(20.0), Degrees(45.0), Degrees(70.0)})
    {
      for (const std::int64_t frame : {std::int64_t{17}, std::int64_t{7}})
      {
        for (const int notches : {1, 3, 5})
        {
          for (const bool settleEach : {true, false})
          {
            for (const int reverseAfter : {1'000, 1, 2})
            {
              SystemCamera camera = MakeCamera(valen, DAY_TWO_SECONDS);
              camera.SetAngles(Degrees(30.0), tilt);
              camera.Frame(center + CommonLogic::Vec2{3.0e8, -2.0e8}, 2.0e7, valen, DAY_TWO_SECONDS);
              const MapPose start = camera.Target();
              const CommonLogic::Vec2 was = camera.FocusAt(valen, DAY_TWO_SECONDS);
              std::int64_t clock = 0;
              std::optional<double> reversed; // the shown scale when the way back began
              const auto run = [&](int _frames)
              {
                for (int index = 0; index < _frames; ++index)
                {
                  static_cast<void>(camera.Advance(clock += frame, valen, DAY_TWO_SECONDS));
                  furthest = std::max(furthest, camera.Shown().logScale - reversed.value_or(camera.Shown().logScale));
                }
              };
              for (int notch = 0; notch < notches; ++notch)
              {
                camera.WheelBy(-Notch(), cursor, valen, DAY_TWO_SECONDS);
                run(notch + 1 < notches ? (settleEach ? 1'000 : 2) : reverseAfter);
              }
              reversed = camera.Shown().logScale;
              for (int notch = 0; notch < notches; ++notch)
              {
                camera.WheelBy(Notch(), cursor, valen, DAY_TWO_SECONDS);
                run(settleEach ? 1'000 : 2);
              }
              run(1'000);
              Assert::IsFalse(camera.Moving(), L"Settled");
              worstLog = std::max(worstLog, std::abs(camera.Target().logScale - start.logScale));
              worstFocus = std::max(worstFocus, CommonLogic::Distance(was, camera.FocusAt(valen, DAY_TWO_SECONDS)));
              ++runs;
            }
          }
        }
      }
    }
    Logger::WriteMessage(
      std::format("WheelReturn: {} runs, log scale within {:.3g}, focus within {:.3g} m, {:.3g} further out after the reversal\n", runs,
                  worstLog, worstFocus, furthest)
        .c_str());
    Assert::AreEqual(108, runs);
    Assert::AreEqual(0.0, worstLog, 1e-12, L"The scale returns");
    Assert::AreEqual(0.0, worstFocus, 1e-2, L"The focus returns");
    Assert::IsTrue(furthest <= 1e-12, L"Never further out after the reversal (M9)");
  }

  // D323: with time running, a view zoomed out past 10^8 m/mm keeps following its group, so zooming back
  // in finds the group where it was on the screen.
  TEST_METHOD(AWheelOutAndBackInWithTimeRunningKeepsTheGroupInPlace)
  {
    const CommonLogic::StarSystem valen = CommonLogic::MakeValen();
    const std::optional<CommonLogic::GroupId> hollin = valen.FindGroup("Hollin");
    Assert::IsTrue(hollin.has_value());
    const CommonLogic::GroupId group = hollin.value_or(CommonLogic::GroupId{});
    const NeuronClient::Point cursor = {1'300.0f, 700.0f};
    constexpr double SIM_SECONDS_PER_MILLISECOND = 7.2; // two hours of sim time a second
    double worst = 0.0;
    double crossed = 0.0;
    for (const std::int64_t frame : {std::int64_t{17}, std::int64_t{7}})
    {
      for (const bool settleEach : {true, false})
      {
        double seconds = DAY_TWO_SECONDS;
        SystemCamera camera = MakeCamera(valen, seconds);
        camera.Frame(valen.GroupCenterAt(group, seconds) + CommonLogic::Vec2{2.0e8, 1.0e8}, 3.0e7, valen, seconds);
        Assert::IsTrue(camera.Followed() == group, L"It follows Hollin");
        const NeuronClient::Point before = Drawn(camera, valen, seconds, valen.GroupCenterAt(group, seconds)).pixel;
        std::int64_t clock = 0;
        const auto run = [&](int _frames)
        {
          for (int index = 0; index < _frames; ++index)
          {
            seconds += SIM_SECONDS_PER_MILLISECOND * static_cast<double>(frame);
            static_cast<void>(camera.Advance(clock += frame, valen, seconds));
            crossed = std::max(crossed, camera.MetersPerMillimeter());
          }
        };
        for (const double way : {-1.0, 1.0})
        {
          for (int notch = 0; notch < 4; ++notch)
          {
            camera.WheelBy(way * Notch(), cursor, valen, seconds);
            run(settleEach ? 200 : 2);
          }
          run(200);
        }
        const NeuronClient::Point after = Drawn(camera, valen, seconds, valen.GroupCenterAt(group, seconds)).pixel;
        worst = std::max(worst, std::hypot(static_cast<double>(after.x - before.x), static_cast<double>(after.y - before.y)));
        Assert::IsTrue(camera.Followed() == group, L"It still follows Hollin");
      }
    }
    Logger::WriteMessage(std::format("WheelReturnRunning: widest {:.3g} m/mm, Hollin within {:.3g} px\n", crossed, worst).c_str());
    Assert::IsTrue(crossed > GameApp::SYSTEM_VIEW_FOLLOW_BELOW_METERS_PER_MILLIMETER, L"The way out crossed 10^8 m/mm");
    Assert::AreEqual(0.0, worst, 1.0, L"Hollin is back where it was on the screen");
  }

  // D323, M7: the notch out that reaches the widest lands on the full system, centred on the star, and
  // a notch more does nothing; the buttons and keys at the widest still change nothing.
  TEST_METHOD(TheWidestNotchCentersTheSystem)
  {
    const CommonLogic::StarSystem valen = CommonLogic::MakeValen();
    const std::optional<CommonLogic::GroupId> hollin = valen.FindGroup("Hollin");
    Assert::IsTrue(hollin.has_value());
    const CommonLogic::Vec2 center = valen.GroupCenterAt(hollin.value_or(CommonLogic::GroupId{}), DAY_TWO_SECONDS);
    const NeuronClient::Point cursor = {1'500.0f, 250.0f};
    const MapAnchor star;
    const auto centered = [&](const SystemCamera& _camera)
    {
      const MapPose& target = _camera.Target();
      return target.logScale == std::log(_camera.WidestMetersPerMillimeter()) && target.anchor == star &&
             target.offsetMeters == CommonLogic::Vec2{};
    };
    SystemCamera camera = MakeCamera(valen, DAY_TWO_SECONDS);
    camera.Frame(center + CommonLogic::Vec2{3.0e8, -2.0e8}, 2.0e7, valen, DAY_TWO_SECONDS);
    std::int64_t clock = 0;
    int notches = 0;
    while (!centered(camera) && notches < 60)
    {
      camera.WheelBy(-Notch(), cursor, valen, DAY_TWO_SECONDS);
      Settle(camera, valen, DAY_TWO_SECONDS, clock);
      ++notches;
    }
    Assert::IsTrue(centered(camera), L"The widest notch centres the system");
    Assert::IsTrue(camera.Shown() == camera.Target(), L"Eased onto it");
    Assert::AreEqual(0.0, camera.FocusAt(valen, DAY_TWO_SECONDS).Length(), 1e-2, L"On the star");
    const MapPose widest = camera.Target();
    camera.WheelBy(-Notch(), cursor, valen, DAY_TWO_SECONDS);
    Assert::IsTrue(camera.Target() == widest && !camera.Moving(), L"A notch more does nothing (M7)");

    // At the widest but panned off the star, a notch out centres; a key out does not.
    camera.PanBy({200.0f, 0.0f}, valen, DAY_TWO_SECONDS);
    Settle(camera, valen, DAY_TWO_SECONDS, clock);
    const MapPose panned = camera.Target();
    Assert::IsFalse(centered(camera));
    camera.ZoomBy(-STEP, std::nullopt);
    Assert::IsTrue(camera.Target() == panned, L"A key at the widest changes nothing (M7)");
    camera.WheelBy(-Notch(), cursor, valen, DAY_TWO_SECONDS);
    Assert::IsTrue(centered(camera), L"A notch out centres it");

    // A notch that only partly reaches the widest centres too.
    SystemCamera partly = MakeCamera(valen, DAY_TWO_SECONDS);
    partly.Frame(center, partly.WidestMetersPerMillimeter() / std::sqrt(GameApp::SYSTEM_VIEW_WHEEL_NOTCH_FACTOR), valen, DAY_TWO_SECONDS);
    partly.WheelBy(-Notch(), cursor, valen, DAY_TWO_SECONDS);
    Assert::IsTrue(centered(partly), L"Half a notch from the widest, a notch out centres");
  }

  // D323, M12: a view zoomed out keeps its group until a pan moves it 2 mm, or an arrow steps it; then it
  // is on the star, and the re-anchor moves nothing.
  TEST_METHOD(AWideViewKeepsItsGroupUntilAPan)
  {
    const CommonLogic::StarSystem valen = CommonLogic::MakeValen();
    const std::optional<CommonLogic::GroupId> hollin = valen.FindGroup("Hollin");
    Assert::IsTrue(hollin.has_value());
    const CommonLogic::GroupId group = hollin.value_or(CommonLogic::GroupId{});
    const auto wide = [&]()
    {
      SystemCamera camera = MakeCamera(valen, DAY_TWO_SECONDS);
      camera.Frame(valen.GroupCenterAt(group, DAY_TWO_SECONDS) + CommonLogic::Vec2{1.0e8, 0.0}, 3.0e7, valen, DAY_TWO_SECONDS);
      for (int notch = 0; notch < 5; ++notch)
      {
        camera.WheelBy(-Notch(), std::nullopt, valen, DAY_TWO_SECONDS);
      }
      std::int64_t clock = 0;
      Settle(camera, valen, DAY_TWO_SECONDS, clock);
      Assert::IsTrue(camera.MetersPerMillimeter() > GameApp::SYSTEM_VIEW_FOLLOW_BELOW_METERS_PER_MILLIMETER);
      Assert::IsTrue(camera.Followed() == group, L"Wide, it follows Hollin still");
      return camera;
    };
    SystemCamera dragged = wide();
    const NeuronClient::Point from = {900.0f, 500.0f};
    dragged.Drag(from, {3.0f, 0.0f}, valen, DAY_TWO_SECONDS); // under a millimetre
    Assert::IsTrue(dragged.Followed() == group, L"Under 2 mm, still Hollin");
    const NeuronClient::Point finger = {from.x + 3.0f, from.y};
    const CommonLogic::Vec2 under = Under(dragged, valen, DAY_TWO_SECONDS, finger);
    dragged.Drag(finger, {5.0f, 0.0f}, valen, DAY_TWO_SECONDS);
    Assert::IsTrue(dragged.Shown().anchor == MapAnchor{}, L"Past 2 mm, on the star");
    const double pixel = dragged.MetersPerMillimeter() / PIXELS_PER_MILLIMETER;
    Assert::AreEqual(0.0, CommonLogic::Distance(under, Under(dragged, valen, DAY_TWO_SECONDS, {finger.x + 5.0f, finger.y})), 0.01 * pixel,
                     L"The plane still follows the finger");

    SystemCamera stepped = wide();
    const CommonLogic::Vec2 before = stepped.FocusAt(valen, DAY_TWO_SECONDS);
    stepped.PanBy({100.0f, 0.0f}, valen, DAY_TWO_SECONDS);
    Assert::IsTrue(stepped.Target().anchor == MapAnchor{}, L"An arrow's step puts it on the star");
    Assert::AreEqual(0.0, CommonLogic::Distance(before, stepped.FocusAt(valen, DAY_TWO_SECONDS)), 1e-2, L"The re-anchor moves nothing");
  }

  // M6, M10: a pinch keeps the plane under the fingers, and split events compose to one.
  TEST_METHOD(APinchKeepsThePointUnderTheFingers)
  {
    const CommonLogic::StarSystem valen = CommonLogic::MakeValen();
    const NeuronClient::Point centroid = {VIEWPORT.width * 0.3f, VIEWPORT.height * 0.7f};
    const NeuronClient::Point delta = {40.0f, -25.0f};
    SystemCamera one = MakeCamera(valen, 0.0);
    one.Frame({4.0e11, 2.0e11}, 3.0e9, valen, 0.0);
    SystemCamera split = one;
    const CommonLogic::Vec2 under = Under(one, valen, 0.0, {centroid.x - delta.x, centroid.y - delta.y});
    one.Pinch(centroid, delta, 1.5, valen, 0.0);
    const NeuronClient::Projected drawn = Drawn(one, valen, 0.0, under);
    Assert::AreEqual(static_cast<double>(centroid.x), static_cast<double>(drawn.pixel.x), 1.0);
    Assert::AreEqual(static_cast<double>(centroid.y), static_cast<double>(drawn.pixel.y), 1.0);
    Assert::AreEqual(std::log(3.0e9) - std::log(1.5), one.Shown().logScale, 1e-12);
    constexpr int PARTS = 5;
    for (int part = 1; part <= PARTS; ++part)
    {
      const float share = static_cast<float>(PARTS - part) / static_cast<float>(PARTS);
      const NeuronClient::Point at = {centroid.x - delta.x * share, centroid.y - delta.y * share};
      split.Pinch(at, {delta.x / static_cast<float>(PARTS), delta.y / static_cast<float>(PARTS)}, std::pow(1.5, 1.0 / PARTS), valen, 0.0);
    }
    Assert::AreEqual(one.Shown().logScale, split.Shown().logScale, 1e-9);
    const NeuronClient::Projected splitDrawn = Drawn(split, valen, 0.0, under);
    Assert::AreEqual(static_cast<double>(drawn.pixel.x), static_cast<double>(splitDrawn.pixel.x), 0.01);
    Assert::AreEqual(static_cast<double>(drawn.pixel.y), static_cast<double>(splitDrawn.pixel.y), 0.01);

    // At 75°, fingers at the top of the view: the clamp holds and nothing is NaN.
    SystemCamera tilted = MakeCamera(valen, 0.0);
    tilted.SetAngles(0.0, Degrees(75.0));
    tilted.Frame({}, 1.0e9, valen, 0.0);
    const double distance = tilted.CameraAt(valen, 0.0, VIEWPORT, PIXELS_PER_MILLIMETER).Distance();
    tilted.Pinch({VIEWPORT.width * 0.5f, 2.0f}, {0.0f, 0.0f}, 1.25, valen, 0.0);
    const CommonLogic::Vec2 focus = tilted.FocusAt(valen, 0.0);
    Assert::IsTrue(std::isfinite(focus.x) && std::isfinite(focus.y), L"No NaN");
    Assert::IsTrue(focus.Length() <= 4.0 * distance, L"The horizon clamp holds");
  }

  // M9: a step against the zoom under way starts from where the view is, and never goes further in.
  TEST_METHOD(AReversalRebases)
  {
    const CommonLogic::StarSystem valen = CommonLogic::MakeValen();
    SystemCamera camera = MakeCamera(valen, 0.0);
    camera.Frame({}, 1.0e9, valen, 0.0);
    camera.ZoomBy(3.0 * Notch(), std::nullopt);
    std::int64_t clock = 0;
    while (clock < 48)
    {
      static_cast<void>(camera.Advance(clock += FRAME_MILLISECONDS, valen, 0.0));
    }
    const double reversed = camera.Shown().logScale;
    Assert::IsTrue(reversed < std::log(1.0e9), L"Partway in");
    camera.ZoomBy(-3.0 * Notch(), std::nullopt);
    Assert::AreEqual(reversed + 3.0 * Notch(), camera.Target().logScale, 1e-12);
    double last = reversed;
    while (camera.Advance(clock += FRAME_MILLISECONDS, valen, 0.0) && clock < 5'000)
    {
      Assert::IsTrue(camera.Shown().logScale >= last, L"Never further in after the reversal");
      last = camera.Shown().logScale;
    }
    Assert::AreEqual(reversed + 3.0 * Notch(), camera.Shown().logScale, 1e-12);
  }

  // M7: at either clamp the overflow is discarded, so the reverse step moves at once.
  TEST_METHOD(BothClampsDiscardOverflow)
  {
    const CommonLogic::StarSystem valen = CommonLogic::MakeValen();
    SystemCamera camera = MakeCamera(valen, 0.0);
    camera.Frame({}, 1.0e20, valen, 0.0);
    const double widest = std::log(camera.WidestMetersPerMillimeter());
    for (int press = 0; press < 4; ++press)
    {
      camera.ZoomBy(-STEP, std::nullopt);
    }
    camera.ZoomBy(STEP, std::nullopt);
    Assert::AreEqual(widest - STEP, camera.Target().logScale, 1e-12);
    camera.Frame({}, 1.0, valen, 0.0);
    const double closest = std::log(GameApp::SYSTEM_VIEW_CLOSEST_METERS_PER_MILLIMETER);
    for (int press = 0; press < 4; ++press)
    {
      camera.ZoomBy(STEP, std::nullopt);
    }
    camera.ZoomBy(-STEP, std::nullopt);
    Assert::AreEqual(closest + STEP, camera.Target().logScale, 1e-12);
  }

  // M8, M9: input applied at its own time settles on the same pose at any frame rate.
  TEST_METHOD(SameSettledPoseAt30_60_144Fps)
  {
    const CommonLogic::StarSystem valen = CommonLogic::MakeValen();
    struct Run
    {
      MapPose settled;
      MapPose at200;
    };
    const auto run = [&](double _framesPerSecond)
    {
      SystemCamera camera = MakeCamera(valen, 0.0);
      camera.Frame({2.0e11, 0.0}, 5.0e9, valen, 0.0);
      Run out;
      bool sampled = false;
      bool panned = false;
      bool widened = false;
      camera.ZoomBy(2.0 * Notch(), NeuronClient::Point{1'400.0f, 300.0f});
      for (int frame = 1; frame < 2'000; ++frame)
      {
        const auto now = static_cast<std::int64_t>(std::llround(frame * 1000.0 / _framesPerSecond));
        if (!sampled && now >= 200)
        {
          static_cast<void>(camera.Advance(200, valen, 0.0));
          out.at200 = camera.Shown();
          sampled = true;
        }
        if (!panned && now >= 120)
        {
          static_cast<void>(camera.Advance(120, valen, 0.0));
          camera.Drag({960.0f, 540.0f}, {200.0f, 0.0f}, valen, 0.0);
          panned = true;
        }
        if (!widened && now >= 250)
        {
          static_cast<void>(camera.Advance(250, valen, 0.0));
          camera.ZoomBy(-3.0 * Notch(), std::nullopt);
          widened = true;
        }
        if (!camera.Advance(now, valen, 0.0) && widened)
        {
          break;
        }
      }
      out.settled = camera.Shown();
      return out;
    };
    const Run at30 = run(30.0);
    for (double rate : {60.0, 144.0})
    {
      const Run other = run(rate);
      Assert::IsTrue(other.settled.anchor == at30.settled.anchor);
      Assert::AreEqual(at30.settled.logScale, other.settled.logScale, 1e-12);
      Assert::AreEqual(at30.settled.offsetMeters.x, other.settled.offsetMeters.x, 1.0);
      Assert::AreEqual(at30.settled.offsetMeters.y, other.settled.offsetMeters.y, 1.0);
      Assert::AreEqual(at30.settled.turnRadians, other.settled.turnRadians);
      Assert::AreEqual(at30.settled.tiltRadians, other.settled.tiltRadians);
      Assert::AreEqual(at30.at200.logScale, other.at200.logScale, 1e-9);
    }
  }

  // M8: 95% of a press within 250 ms, and snapped by a second.
  TEST_METHOD(NinetyFivePercentWithin250Ms)
  {
    const CommonLogic::StarSystem valen = CommonLogic::MakeValen();
    SystemCamera camera = MakeCamera(valen, 0.0);
    camera.Frame({}, 1.0e9, valen, 0.0);
    const double from = camera.Shown().logScale;
    camera.ZoomBy(STEP, std::nullopt);
    std::int64_t clock = 0;
    while (clock < 250)
    {
      static_cast<void>(camera.Advance(clock += 10, valen, 0.0));
    }
    Assert::IsTrue((from - camera.Shown().logScale) / STEP >= 0.95, L"95% by 250 ms");
    while (clock < 1'000)
    {
      static_cast<void>(camera.Advance(clock += 10, valen, 0.0));
    }
    Assert::IsFalse(camera.Moving(), L"Snapped by 1 s");
    Assert::AreEqual(from - STEP, camera.Shown().logScale, 1e-12);
  }

  // M33, M34: the motion ends; a step back changes nothing; a long step lands.
  TEST_METHOD(MotionEndsAndTheClockIsSafe)
  {
    const CommonLogic::StarSystem valen = CommonLogic::MakeValen();
    SystemCamera camera = MakeCamera(valen, 0.0);
    camera.Frame({}, 1.0e9, valen, 0.0);
    camera.ZoomBy(STEP, std::nullopt);
    Assert::IsTrue(camera.Advance(16, valen, 0.0), L"Moving while it eases");
    const MapPose was = camera.Shown();
    Assert::IsTrue(camera.Advance(16 - 5'000, valen, 0.0), L"Still moving");
    Assert::IsTrue(camera.Shown() == was, L"A step back changes nothing");
    Assert::IsFalse(camera.Advance(16 + 600'000, valen, 0.0), L"A long step lands");
    Assert::AreEqual(camera.Target().logScale, camera.Shown().logScale);
    Assert::IsTrue(std::isfinite(camera.Shown().offsetMeters.x) && std::isfinite(camera.Shown().offsetMeters.y), L"No NaN");
    std::int64_t clock = 16 + 600'000;
    Assert::AreEqual(0, Settle(camera, valen, 0.0, clock), L"Nothing more to draw");
  }

  // M33: the camera eases with the sim paused, and the bodies stay still.
  TEST_METHOD(APausedSimStillEases)
  {
    const CommonLogic::StarSystem valen = CommonLogic::MakeValen();
    const std::optional<CommonLogic::BodyId> cradle = valen.FindBody("Cradle");
    Assert::IsTrue(cradle.has_value());
    const CommonLogic::Vec2 at = valen.BodyPositionAt(cradle.value_or(CommonLogic::BodyId{}), DAY_TWO_SECONDS);
    SystemCamera camera = MakeCamera(valen, DAY_TWO_SECONDS);
    camera.Frame(at, 1.0e8, valen, DAY_TWO_SECONDS);
    camera.ZoomBy(STEP, std::nullopt);
    std::int64_t clock = 0;
    Assert::IsTrue(Settle(camera, valen, DAY_TWO_SECONDS, clock) > 5, L"It eased over frames");
    Assert::AreEqual(std::log(5.0e7), camera.Shown().logScale, 1e-12);
    // Closest on Cradle, followed: a sim minute a frame for an hour, Cradle stays put.
    MapPose pose = camera.Shown();
    pose.anchor = {MapAnchorKind::Body, cradle.value_or(CommonLogic::BodyId{}).index};
    pose.offsetMeters = {};
    pose.logScale = std::log(GameApp::SYSTEM_VIEW_CLOSEST_METERS_PER_MILLIMETER);
    camera.Place(pose);
    const NeuronClient::Point first = Drawn(camera, valen, DAY_TWO_SECONDS, at).pixel;
    for (int frame = 1; frame <= 60; ++frame)
    {
      const double seconds = DAY_TWO_SECONDS + 60.0 * frame;
      static_cast<void>(camera.Advance(clock += FRAME_MILLISECONDS, valen, seconds));
      const NeuronClient::Point now =
        Drawn(camera, valen, seconds, valen.BodyPositionAt(cradle.value_or(CommonLogic::BodyId{}), seconds)).pixel;
      Assert::AreEqual(static_cast<double>(first.x), static_cast<double>(now.x), 0.5);
      Assert::AreEqual(static_cast<double>(first.y), static_cast<double>(now.y), 0.5);
    }
  }

  // M12, M21: a glide onto a body follows it, with the scale, turn and tilt it was asked for.
  TEST_METHOD(RecenterFollowsTheBody)
  {
    const CommonLogic::StarSystem valen = CommonLogic::MakeValen();
    const std::optional<CommonLogic::BodyId> cradle = valen.FindBody("Cradle");
    Assert::IsTrue(cradle.has_value());
    const CommonLogic::BodyId body = cradle.value_or(CommonLogic::BodyId{});
    SystemCamera camera = MakeCamera(valen, DAY_TWO_SECONDS);
    camera.Frame({}, 3.0e9, valen, DAY_TWO_SECONDS);
    camera.Twist(0.4);
    MapPose pose = camera.Shown();
    pose.anchor = {MapAnchorKind::Body, body.index};
    pose.offsetMeters = {};
    camera.EaseTo(pose, valen, DAY_TWO_SECONDS);
    std::int64_t clock = 0;
    Settle(camera, valen, DAY_TWO_SECONDS, clock);
    Assert::AreEqual(pose.logScale, camera.Shown().logScale);
    Assert::AreEqual(pose.turnRadians, camera.Shown().turnRadians);
    Assert::AreEqual(pose.tiltRadians, camera.Shown().tiltRadians);
    const NeuronClient::Point middle = {VIEWPORT.width * 0.5f, VIEWPORT.height * 0.5f};
    for (int minute = 0; minute <= 10; ++minute)
    {
      const double seconds = DAY_TWO_SECONDS + 60.0 * minute;
      static_cast<void>(camera.Advance(clock += FRAME_MILLISECONDS, valen, seconds));
      const NeuronClient::Point drawn = Drawn(camera, valen, seconds, valen.BodyPositionAt(body, seconds)).pixel;
      Assert::AreEqual(static_cast<double>(middle.x), static_cast<double>(drawn.x), 1.0);
      Assert::AreEqual(static_cast<double>(middle.y), static_cast<double>(drawn.y), 1.0);
    }
  }

  // M23: a glide to a target off the view arcs out until both ends fit, gently at each end, and
  // lands on the target exactly.
  TEST_METHOD(AnArcToATargetOffTheViewIsGentleAndLandsExactly)
  {
    const CommonLogic::StarSystem valen = CommonLogic::MakeValen();
    const std::optional<CommonLogic::BodyId> cradle = valen.FindBody("Cradle");
    const std::optional<CommonLogic::BodyId> tessaly = valen.FindBody("Tessaly Reach");
    Assert::IsTrue(cradle.has_value() && tessaly.has_value());
    SystemCamera camera = MakeCamera(valen, DAY_TWO_SECONDS);
    camera.Frame(valen.BodyPositionAt(cradle.value_or(CommonLogic::BodyId{}), DAY_TWO_SECONDS), 3.0e7, valen, DAY_TWO_SECONDS);
    MapPose pose = camera.Shown();
    pose.anchor = {MapAnchorKind::Body, tessaly.value_or(CommonLogic::BodyId{}).index};
    pose.offsetMeters = {};
    std::int64_t clock = 0;
    camera.ArcTo(pose, clock, valen, DAY_TWO_SECONDS);
    const std::optional<std::int64_t> duration = camera.ArcMilliseconds();
    Assert::IsTrue(duration.has_value());
    Assert::IsTrue(*duration >= GameApp::SYSTEM_VIEW_ARC_LEAST_MILLISECONDS && *duration <= GameApp::SYSTEM_VIEW_ARC_MOST_MILLISECONDS);
    Assert::IsTrue(camera.ArcPeakLogScale().value_or(0.0) > pose.logScale + 5.0, L"It widens far past both ends");
    double widest = camera.Shown().logScale;
    double last = camera.Shown().logScale;
    for (std::int64_t at = FRAME_MILLISECONDS; at <= *duration + FRAME_MILLISECONDS; at += FRAME_MILLISECONDS)
    {
      static_cast<void>(camera.Advance(clock = at, valen, DAY_TWO_SECONDS));
      const double rate = std::abs(camera.Shown().logScale - last) / (static_cast<double>(FRAME_MILLISECONDS) / 1000.0);
      if (at <= GameApp::SYSTEM_VIEW_ARC_GENTLE_MILLISECONDS ||
          at >= *duration - GameApp::SYSTEM_VIEW_ARC_GENTLE_MILLISECONDS + FRAME_MILLISECONDS)
      {
        Assert::IsTrue(rate <= GameApp::SYSTEM_VIEW_ARC_GENTLE_LOG_PER_SECOND * 1.05, L"Gentle at each end");
      }
      widest = std::max(widest, camera.Shown().logScale);
      last = camera.Shown().logScale;
    }
    Assert::IsFalse(camera.Moving());
    Assert::IsTrue(camera.Shown() == camera.Target());
    Assert::IsTrue(camera.Shown().anchor == pose.anchor);
    Assert::AreEqual(pose.logScale, camera.Shown().logScale, 1e-12, L"Back at the scale it left");
    Assert::AreEqual(0.0, camera.Shown().offsetMeters.Length(), 1e-6, L"On the target");
    Assert::IsTrue(widest > pose.logScale + 5.0);
  }

  // M23: any input during an arc stops it where the view is.
  TEST_METHOD(InputStopsAnArcWhereTheViewIs)
  {
    const CommonLogic::StarSystem valen = CommonLogic::MakeValen();
    const std::optional<CommonLogic::BodyId> tessaly = valen.FindBody("Tessaly Reach");
    SystemCamera camera = MakeCamera(valen, DAY_TWO_SECONDS);
    camera.Frame({}, 3.0e7, valen, DAY_TWO_SECONDS);
    MapPose pose = camera.Shown();
    pose.anchor = {MapAnchorKind::Body, tessaly.value_or(CommonLogic::BodyId{}).index};
    pose.offsetMeters = {};
    camera.ArcTo(pose, 0, valen, DAY_TWO_SECONDS);
    static_cast<void>(camera.Advance(200, valen, DAY_TWO_SECONDS));
    const MapPose shown = camera.Shown();
    camera.Twist(0.1);
    Assert::IsFalse(camera.ArcMilliseconds().has_value());
    Assert::AreEqual(shown.logScale, camera.Shown().logScale, 1e-12);
    std::int64_t clock = 200;
    Settle(camera, valen, DAY_TWO_SECONDS, clock);
    Assert::AreEqual(shown.logScale, camera.Shown().logScale, 1e-12, L"Nothing carries on to the target");
  }

  // M12: changing what the view follows moves nothing.
  TEST_METHOD(ReanchoringIsInvisible)
  {
    const CommonLogic::StarSystem valen = CommonLogic::MakeValen();
    const std::optional<CommonLogic::GroupId> hollin = valen.FindGroup("Hollin");
    const std::optional<CommonLogic::BodyId> cradle = valen.FindBody("Cradle");
    Assert::IsTrue(hollin.has_value() && cradle.has_value());
    // Star to group, zooming in through 10^8 m/mm about the middle, and back out.
    SystemCamera camera = MakeCamera(valen, DAY_TWO_SECONDS);
    camera.Frame(valen.GroupCenterAt(hollin.value_or(CommonLogic::GroupId{}), DAY_TWO_SECONDS) + CommonLogic::Vec2{2.0e8, 0.0}, 1.6e8,
                 valen, DAY_TWO_SECONDS);
    Assert::IsTrue(camera.Shown().anchor.kind == MapAnchorKind::Star);
    const CommonLogic::Vec2 focus = camera.FocusAt(valen, DAY_TWO_SECONDS);
    int changes = 0;
    MapAnchor last = camera.Shown().anchor;
    std::int64_t clock = 0;
    for (double step : {STEP, -STEP})
    {
      camera.ZoomBy(step, std::nullopt);
      while (camera.Advance(clock += FRAME_MILLISECONDS, valen, DAY_TWO_SECONDS) && clock < 10'000)
      {
        const CommonLogic::Vec2 now = camera.FocusAt(valen, DAY_TWO_SECONDS);
        Assert::AreEqual(0.0, CommonLogic::Distance(focus, now), 1e-2);
        changes += camera.Shown().anchor == last ? 0 : 1;
        last = camera.Shown().anchor;
      }
      changes += camera.Shown().anchor == last ? 0 : 1;
      last = camera.Shown().anchor;
    }
    Assert::AreEqual(1, changes, L"The group on the way in, and kept on the way out (D323)");
    Assert::IsTrue(camera.Shown().anchor.kind == MapAnchorKind::Group, L"Wide again, the view still follows the group");
    Assert::AreEqual(0.0, CommonLogic::Distance(focus, camera.FocusAt(valen, DAY_TWO_SECONDS)), 1e-2);

    // Body to group: a drag of more than 2 mm frees the view, and the plane still follows the finger.
    MapPose pose = camera.Shown();
    pose.anchor = {MapAnchorKind::Body, cradle.value_or(CommonLogic::BodyId{}).index};
    pose.offsetMeters = {};
    pose.logScale = std::log(2.0e7);
    camera.Place(pose);
    const NeuronClient::Point from = {900.0f, 500.0f};
    const CommonLogic::Vec2 under = Under(camera, valen, DAY_TWO_SECONDS, from);
    NeuronClient::Point finger = from;
    for (int part = 0; part < 4; ++part)
    {
      camera.Drag(finger, {3.0f, 2.0f}, valen, DAY_TWO_SECONDS);
      finger = {finger.x + 3.0f, finger.y + 2.0f};
    }
    Assert::IsTrue(camera.Shown().anchor.kind == MapAnchorKind::Group, L"Freed from Cradle onto its group");
    const NeuronClient::Projected drawn = Drawn(camera, valen, DAY_TWO_SECONDS, under);
    Assert::AreEqual(static_cast<double>(finger.x), static_cast<double>(drawn.pixel.x), 0.5);
    Assert::AreEqual(static_cast<double>(finger.y), static_cast<double>(drawn.pixel.y), 0.5);
  }

  // M13: a new size keeps the scale, the anchor and the offset.
  TEST_METHOD(AResizeKeepsThePose)
  {
    const CommonLogic::StarSystem valen = CommonLogic::MakeValen();
    SystemCamera camera = MakeCamera(valen, 0.0);
    camera.Frame({3.0e11, 1.0e11}, 4.0e9, valen, 0.0);
    camera.ZoomBy(STEP, NeuronClient::Point{1'500.0f, 200.0f});
    std::int64_t clock = 0;
    static_cast<void>(camera.Advance(clock += FRAME_MILLISECONDS, valen, 0.0));
    const MapPose target = camera.Target();
    camera.SetViewport({1'080.0f, 1'920.0f}, PIXELS_PER_MILLIMETER);
    Assert::IsTrue(camera.Target() == target, L"The ease still ends where it was going");
    Settle(camera, valen, 0.0, clock);
    Assert::IsTrue(camera.Shown() == target);
    Assert::IsTrue(std::isfinite(camera.Shown().offsetMeters.x), L"No NaN");
  }
};

} // namespace GameAppTests
