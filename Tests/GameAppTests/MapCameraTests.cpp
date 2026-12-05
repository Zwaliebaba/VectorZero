#include "pch.h"

#include "Arden.h"
#include "Camera.h"
#include "Framing.h"
#include "MapCamera.h"
#include "Tuning.h"
#include "Units.h"

#include <cmath>
#include <initializer_list>
#include <numbers>
#include <optional>

using namespace Microsoft::VisualStudio::CppUnitTestFramework;
using GameApp::MapCamera;

namespace GameAppTests
{

namespace
{

constexpr NeuronClient::Size VIEWPORT = {1'600.0f, 1'000.0f};
constexpr NeuronClient::Point MIDDLE = {800.0f, 500.0f};
constexpr double ONE_DAY_SECONDS = 86'400.0;

[[nodiscard]] CommonLogic::BodyId Body(const CommonLogic::StarSystem& _system, const char* _name)
{
  const std::optional<CommonLogic::BodyId> body = _system.FindBody(_name);
  Assert::IsTrue(body.has_value());
  return *body;
}

[[nodiscard]] NeuronClient::Point Drawn(const MapCamera& _camera, const CommonLogic::StarSystem& _system, CommonLogic::Vec2 _world,
                                        double _timeSeconds)
{
  return _camera.CameraAt(_system, _timeSeconds, VIEWPORT).ToScreen({_world.x, _world.y});
}

/// A view _widthMeters wide on _body at _timeSeconds.
[[nodiscard]] MapCamera On(const CommonLogic::StarSystem& _system, CommonLogic::BodyId _body, double _widthMeters, double _timeSeconds)
{
  const CommonLogic::Vec2 at = _system.BodyPositionAt(_body, _timeSeconds);
  MapCamera camera;
  camera.Frame({{at.x, at.y}, _widthMeters}, _system, _timeSeconds);
  return camera;
}

/// MvpPlan S5.2's run, at one camera setting: see ZoomingFromThePaleToHallaIsSmooth.
void ZoomFromThePaleToHalla(bool _flat)
{
  const CommonLogic::StarSystem arden = CommonLogic::MakeArden();
  const CommonLogic::BodyId pale = Body(arden, "Pale Harbor");
  const CommonLogic::BodyId halla = Body(arden, "Halla");
  double time = 2.0 * ONE_DAY_SECONDS;
  constexpr double FRAME_SECONDS = 0.016;
  constexpr float NOTCHES_PER_FRAME = 0.05f;
  constexpr float MOST_PIXELS = 0.05f;

  MapCamera camera = On(arden, pale, CommonLogic::MAP_NARROWEST_VIEW_METERS, time);
  camera.SetFlat(_flat);
  while (camera.WidthMeters() < CommonLogic::MAP_WIDEST_VIEW_METERS)
  {
    time += FRAME_SECONDS;
    camera.Wheel(-NOTCHES_PER_FRAME, MIDDLE, VIEWPORT, arden, time);
    camera.Settle(arden, time);
  }
  const NeuronClient::Point seen = Drawn(camera, arden, arden.BodyPositionAt(halla, time), time);
  camera.Pan({MIDDLE.x - seen.x, MIDDLE.y - seen.y}, VIEWPORT, arden, time);

  std::optional<NeuronClient::Point> last;
  int frames = 0;
  while (camera.WidthMeters() > CommonLogic::MAP_NARROWEST_VIEW_METERS)
  {
    time += FRAME_SECONDS;
    camera.Settle(arden, time);
    const NeuronClient::Point pointer = Drawn(camera, arden, arden.BodyPositionAt(halla, time), time);
    if (last.has_value())
    {
      Assert::AreEqual(last->x, pointer.x, MOST_PIXELS);
      Assert::AreEqual(last->y, pointer.y, MOST_PIXELS);
    }
    camera.Wheel(NOTCHES_PER_FRAME, pointer, VIEWPORT, arden, time);
    camera.Settle(arden, time);
    const NeuronClient::Point after = Drawn(camera, arden, arden.BodyPositionAt(halla, time), time);
    Assert::AreEqual(pointer.x, after.x, MOST_PIXELS);
    Assert::AreEqual(pointer.y, after.y, MOST_PIXELS);
    last = after;
    ++frames;
  }
  // Eight decades of width at a twentieth of a notch of 1.5 a frame: about 900 frames.
  Assert::IsTrue(frames > 800);
  Assert::IsTrue(last.has_value());
  const NeuronClient::Point final = last.value_or(NeuronClient::Point{});
  Assert::AreEqual(MIDDLE.x, final.x, 1.0f);
  Assert::AreEqual(MIDDLE.y, final.y, 1.0f);
  Assert::IsTrue(camera.Followed() == arden.FindGroup("Home"));
}

} // namespace

// MvpPlan S5.2: free zoom from 10^5 m to 10^13 m across the screen.
TEST_CLASS(MapCameraTests)
{
public:
  TEST_METHOD(ZoomStopsAtItsLimits)
  {
    const CommonLogic::StarSystem arden = CommonLogic::MakeArden();
    MapCamera camera;
    camera.Frame(GameApp::FrameFor(GameApp::FramingKind::WholeSystem, arden, 0.0, 1.6), arden, 0.0);
    camera.Wheel(1'000.0f, MIDDLE, VIEWPORT, arden, 0.0);
    Assert::AreEqual(CommonLogic::MAP_NARROWEST_VIEW_METERS, camera.WidthMeters());
    camera.Wheel(-1'000.0f, MIDDLE, VIEWPORT, arden, 0.0);
    Assert::AreEqual(CommonLogic::MAP_WIDEST_VIEW_METERS, camera.WidthMeters());

    Assert::AreEqual(CommonLogic::MAP_NARROWEST_VIEW_METERS, GameApp::ClampViewWidth(1.0));
    Assert::AreEqual(CommonLogic::MAP_NARROWEST_VIEW_METERS, GameApp::ClampViewWidth(-5.0));
    Assert::AreEqual(CommonLogic::MAP_WIDEST_VIEW_METERS, GameApp::ClampViewWidth(1.0e20));
    Assert::AreEqual(3.0e9, GameApp::ClampViewWidth(3.0e9));
  }

  TEST_METHOD(AWheelNotchNarrowsTheViewByItsPercent)
  {
    const CommonLogic::StarSystem arden = CommonLogic::MakeArden();
    MapCamera camera;
    camera.Frame({{0.0, 0.0}, 1.0e12}, arden, 0.0);
    camera.Wheel(1.0f, MIDDLE, VIEWPORT, arden, 0.0);
    Assert::AreEqual(1.0e12 * 100.0 / static_cast<double>(CommonLogic::MAP_WHEEL_NOTCH_ZOOM_PERCENT), camera.WidthMeters(), 1.0);
    camera.Wheel(-0.5f, MIDDLE, VIEWPORT, arden, 0.0);
    camera.Wheel(-0.5f, MIDDLE, VIEWPORT, arden, 0.0);
    Assert::AreEqual(1.0e12, camera.WidthMeters(), 1.0);
  }

  // What is under the finger or the pointer stays there, at the limits too: the point of Arden
  // under it when the zoom began is drawn under it at every step, down to 62 m to the pixel.
  TEST_METHOD(ZoomHoldsThePointUnderThePivot)
  {
    const CommonLogic::StarSystem arden = CommonLogic::MakeArden();
    const CommonLogic::BodyId vesper = Body(arden, "Vesper Works");
    MapCamera camera;
    camera.Frame(GameApp::FrameFor(GameApp::FramingKind::TwoRegions, arden, 0.0, 1.6), arden, 0.0);
    const NeuronClient::Point pivot = Drawn(camera, arden, arden.BodyPositionAt(vesper, 0.0), 0.0);
    const NeuronClient::WorldPoint held = camera.CameraAt(arden, 0.0, VIEWPORT).ToWorld(pivot);
    for (int step = 0; step < 200; ++step)
    {
      camera.Zoom(1.3, pivot, VIEWPORT, arden, 0.0);
      const NeuronClient::Point now = Drawn(camera, arden, {held.x, held.y}, 0.0);
      Assert::AreEqual(pivot.x, now.x, 0.01f);
      Assert::AreEqual(pivot.y, now.y, 0.01f);
    }
    Assert::AreEqual(CommonLogic::MAP_NARROWEST_VIEW_METERS, camera.WidthMeters());
  }

  TEST_METHOD(PanningMovesTheMapWithTheFinger)
  {
    const CommonLogic::StarSystem arden = CommonLogic::MakeArden();
    const CommonLogic::BodyId halla = Body(arden, "Halla");
    MapCamera camera = On(arden, halla, 1.0e6, 0.0);
    camera.Pan({120.0f, -40.0f}, VIEWPORT, arden, 0.0);
    const NeuronClient::Point drawn = Drawn(camera, arden, arden.BodyPositionAt(halla, 0.0), 0.0);
    Assert::AreEqual(920.0f, drawn.x, 0.01f);
    Assert::AreEqual(460.0f, drawn.y, 0.01f);
  }

  // A narrow view moves with the group nearest it, so that a body zoomed in on stays where it was
  // put; a wide one holds still in Arden's frame (ADR-017).
  TEST_METHOD(ANarrowViewMovesWithTheGroupNearestIt)
  {
    const CommonLogic::StarSystem arden = CommonLogic::MakeArden();
    const CommonLogic::BodyId halla = Body(arden, "Halla");
    MapCamera narrow = On(arden, halla, CommonLogic::MAP_NARROWEST_VIEW_METERS, 0.0);
    Assert::IsTrue(narrow.Followed() == arden.FindGroup("Home"));

    // A day later, Halla has moved about a hundred million kilometres round Arden, and is still
    // in the middle of the view, to a hundredth of a pixel, at 62 m to the pixel.
    const NeuronClient::Point drawn = Drawn(narrow, arden, arden.BodyPositionAt(halla, ONE_DAY_SECONDS), ONE_DAY_SECONDS);
    Assert::AreEqual(MIDDLE.x, drawn.x, 0.01f);
    Assert::AreEqual(MIDDLE.y, drawn.y, 0.01f);

    MapCamera wide;
    wide.Frame(GameApp::FrameFor(GameApp::FramingKind::WholeSystem, arden, 0.0, 1.6), arden, 0.0);
    Assert::IsFalse(wide.Followed().has_value());
    Assert::AreEqual(0.0, wide.CenterAt(arden, ONE_DAY_SECONDS).Length(), 1e-3);
  }

  // Crossing the width at which the view starts or stops following a group moves nothing.
  TEST_METHOD(ChangingWhatTheViewFollowsMovesNothing)
  {
    const CommonLogic::StarSystem arden = CommonLogic::MakeArden();
    const CommonLogic::BodyId tuve = Body(arden, "Tuve");
    const double time = 3.0 * ONE_DAY_SECONDS;
    MapCamera camera = On(arden, tuve, CommonLogic::MAP_FOLLOW_GROUP_BELOW_VIEW_METERS * 4.0, time);
    Assert::IsFalse(camera.Followed().has_value());
    const NeuronClient::Point pivot = {1'100.0f, 300.0f};
    const CommonLogic::Vec2 world = [&]
    {
      const NeuronClient::WorldPoint point = camera.CameraAt(arden, time, VIEWPORT).ToWorld(pivot);
      return CommonLogic::Vec2{point.x, point.y};
    }();
    camera.Zoom(8.0, pivot, VIEWPORT, arden, time);
    Assert::IsTrue(camera.Followed().has_value());
    const NeuronClient::Point after = Drawn(camera, arden, world, time);
    Assert::AreEqual(pivot.x, after.x, 0.01f);
    Assert::AreEqual(pivot.y, after.y, 0.01f);
    camera.Zoom(1.0 / 8.0, pivot, VIEWPORT, arden, time);
    Assert::IsFalse(camera.Followed().has_value());
    const NeuronClient::Point back = Drawn(camera, arden, world, time);
    Assert::AreEqual(pivot.x, back.x, 0.01f);
    Assert::AreEqual(pivot.y, back.y, 0.01f);
  }

  // MvpPlan S5.2's run, as a test, tilted and flat (S5.4): out from Pale Harbor to the widest view, a drag that brings
  // Halla to the middle, and in again on Halla, a twentieth of a notch every 16 ms as a precise
  // touchpad sends it, with the pointer kept on Halla. At every frame Halla stays under the pointer
  // through the zoom, and between frames it moves by no more than a twentieth of a pixel.
  TEST_METHOD(ZoomingFromThePaleToHallaIsSmooth)
  {
    ZoomFromThePaleToHalla(false);
    ZoomFromThePaleToHalla(true);
  }

  // MvpPlan S5.4: the map opens tilted, and Flat looks straight down at the same middle and width.
  TEST_METHOD(TheViewOpensTiltedAndFlatKeepsItsMiddle)
  {
    const CommonLogic::StarSystem arden = CommonLogic::MakeArden();
    const CommonLogic::BodyId vesper = Body(arden, "Vesper Works");
    MapCamera camera = On(arden, vesper, 1.0e8, 0.0);
    Assert::IsFalse(camera.Flat());
    Assert::AreEqual(CommonLogic::MAP_TILT_ELEVATION_DEGREES * std::numbers::pi / 180.0, camera.ElevationRadians(), 1e-12);
    Assert::IsFalse(camera.CameraAt(arden, 0.0, VIEWPORT).LooksStraightDown());
    const NeuronClient::Point tilted = Drawn(camera, arden, arden.BodyPositionAt(vesper, 0.0), 0.0);

    camera.SetFlat(true);
    Assert::IsTrue(camera.CameraAt(arden, 0.0, VIEWPORT).LooksStraightDown());
    const NeuronClient::Point flat = Drawn(camera, arden, arden.BodyPositionAt(vesper, 0.0), 0.0);
    Assert::AreEqual(MIDDLE.x, tilted.x, 0.01f);
    Assert::AreEqual(MIDDLE.y, tilted.y, 0.01f);
    Assert::AreEqual(MIDDLE.x, flat.x, 0.01f);
    Assert::AreEqual(MIDDLE.y, flat.y, 0.01f);
    Assert::AreEqual(1.0e8, camera.WidthMeters());
  }

  // At both settings a drag moves the point of the plane under the finger with it, and a zoom keeps
  // the point under the pivot there: taps and gestures work on projected positions (ADR-021).
  TEST_METHOD(PanAndZoomFollowTheFingerAtBothSettings)
  {
    const CommonLogic::StarSystem arden = CommonLogic::MakeArden();
    const CommonLogic::BodyId brask = Body(arden, "Brask");
    for (const bool flat : {false, true})
    {
      MapCamera camera = On(arden, brask, 2.0e9, 0.0);
      camera.SetFlat(flat);
      const NeuronClient::Point finger = {1'000.0f, 300.0f};
      const NeuronClient::WorldPoint under = camera.CameraAt(arden, 0.0, VIEWPORT).ToPlane(finger);
      camera.Pan({-150.0f, 220.0f}, VIEWPORT, arden, 0.0);
      const NeuronClient::Point moved = Drawn(camera, arden, {under.x, under.y}, 0.0);
      Assert::AreEqual(850.0f, moved.x, 0.01f);
      Assert::AreEqual(520.0f, moved.y, 0.01f);

      camera.Zoom(7.0, moved, VIEWPORT, arden, 0.0);
      const NeuronClient::Point held = Drawn(camera, arden, {under.x, under.y}, 0.0);
      Assert::AreEqual(850.0f, held.x, 0.01f);
      Assert::AreEqual(520.0f, held.y, 0.01f);

      camera.CenterOn(arden.BodyPositionAt(brask, 0.0), arden, 0.0);
      const NeuronClient::Point centered = Drawn(camera, arden, arden.BodyPositionAt(brask, 0.0), 0.0);
      Assert::AreEqual(MIDDLE.x, centered.x, 0.01f);
      Assert::AreEqual(MIDDLE.y, centered.y, 0.01f);
    }
  }
};

} // namespace GameAppTests
