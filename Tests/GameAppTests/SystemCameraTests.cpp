#include "pch.h"

#include "PerspectiveCamera.h"
#include "SystemCamera.h"
#include "Valen.h"

#include <cmath>
#include <numbers>
#include <optional>

using namespace Microsoft::VisualStudio::CppUnitTestFramework;
using GameApp::SystemCamera;

namespace GameAppTests
{

namespace
{

constexpr NeuronClient::Size VIEWPORT = {1'920.0f, 1'080.0f};
constexpr double PIXELS_PER_MILLIMETER = 1'920.0 / 508.0;
constexpr double DAY_TWO_SECONDS = 48'360.0; // day 2 at 08:26

} // namespace

// D200, ADR-045: the 3D system view's camera state.
TEST_CLASS(SystemCameraTests)
{
public:
  TEST_METHOD(TheZoomRangeIsFromAMoonToTheWholeSystem)
  {
    const CommonLogic::StarSystem valen = CommonLogic::MakeValen();
    SystemCamera camera;
    camera.Frame({}, 1.0e20, valen, 0.0);
    Assert::AreEqual(GameApp::SYSTEM_VIEW_WIDEST_METERS_PER_MILLIMETER, camera.MetersPerMillimeter());
    camera.Frame({}, 1.0, valen, 0.0);
    Assert::AreEqual(GameApp::SYSTEM_VIEW_CLOSEST_METERS_PER_MILLIMETER, camera.MetersPerMillimeter());
    Assert::AreEqual(35'000.0, GameApp::SYSTEM_VIEW_WIDEST_METERS_PER_MILLIMETER / GameApp::SYSTEM_VIEW_CLOSEST_METERS_PER_MILLIMETER,
                     1e-9);
    for (int notch = 0; notch < 60; ++notch)
    {
      camera.Wheel(-1.0f, {960.0f, 540.0f}, VIEWPORT, PIXELS_PER_MILLIMETER, valen, 0.0);
    }
    Assert::AreEqual(GameApp::SYSTEM_VIEW_WIDEST_METERS_PER_MILLIMETER, camera.MetersPerMillimeter(), 1.0, L"Held at its widest");
  }

  TEST_METHOD(TheWidestViewHoldsTessalysRing)
  {
    const CommonLogic::StarSystem valen = CommonLogic::MakeValen();
    SystemCamera camera;
    camera.Frame({}, GameApp::SYSTEM_VIEW_WIDEST_METERS_PER_MILLIMETER, valen, DAY_TWO_SECONDS);
    const NeuronClient::PerspectiveCamera view = camera.CameraAt(valen, DAY_TWO_SECONDS, VIEWPORT, PIXELS_PER_MILLIMETER);
    const std::optional<CommonLogic::GroupId> tessaly = valen.FindGroup("Tessaly");
    Assert::IsTrue(tessaly.has_value());
    const CommonLogic::Vec2 at = valen.GroupCenterAt(tessaly.value_or(CommonLogic::GroupId{}), DAY_TWO_SECONDS);
    const NeuronClient::Projected drawn = view.Project({at.x, at.y, 0.0});
    Assert::IsTrue(drawn.pixel.x > 0.0f && drawn.pixel.x < VIEWPORT.width, L"Tessaly Reach, at 43 AU, is in view");
  }

  TEST_METHOD(AZoomKeepsWhatIsUnderThePivot)
  {
    const CommonLogic::StarSystem valen = CommonLogic::MakeValen();
    SystemCamera camera;
    camera.Frame({1.2e12, 0.0}, 1.0e9, valen, 0.0);
    const NeuronClient::Point pivot = {1'500.0f, 300.0f};
    const std::optional<NeuronClient::WorldPoint> before = camera.CameraAt(valen, 0.0, VIEWPORT, PIXELS_PER_MILLIMETER).ToPlane(pivot);
    camera.Zoom(4.0, pivot, VIEWPORT, PIXELS_PER_MILLIMETER, valen, 0.0);
    Assert::AreEqual(2.5e8, camera.MetersPerMillimeter(), 1.0);
    const std::optional<NeuronClient::WorldPoint> after = camera.CameraAt(valen, 0.0, VIEWPORT, PIXELS_PER_MILLIMETER).ToPlane(pivot);
    Assert::IsTrue(before.has_value() && after.has_value());
    const NeuronClient::WorldPoint was = before.value_or(NeuronClient::WorldPoint{});
    const NeuronClient::WorldPoint now = after.value_or(NeuronClient::WorldPoint{});
    Assert::AreEqual(was.x, now.x, 1.0e4);
    Assert::AreEqual(was.y, now.y, 1.0e4);
  }

  TEST_METHOD(APanMovesThePlaneWithTheFinger)
  {
    const CommonLogic::StarSystem valen = CommonLogic::MakeValen();
    SystemCamera camera;
    camera.Frame({}, 1.0e10, valen, 0.0);
    const NeuronClient::Point from = {700.0f, 600.0f};
    const std::optional<NeuronClient::WorldPoint> under = camera.CameraAt(valen, 0.0, VIEWPORT, PIXELS_PER_MILLIMETER).ToPlane(from);
    camera.Pan(from, {120.0f, -80.0f}, VIEWPORT, PIXELS_PER_MILLIMETER, valen, 0.0);
    const NeuronClient::Projected drawn =
      camera.CameraAt(valen, 0.0, VIEWPORT, PIXELS_PER_MILLIMETER).Project(under.value_or(NeuronClient::WorldPoint{}));
    Assert::IsTrue(under.has_value());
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
    SystemCamera camera;
    camera.Frame(valen.GroupCenterAt(group, 0.0), 1.4e7, valen, 0.0);
    Assert::IsTrue(camera.Followed() == hollin);
    const CommonLogic::Vec2 later = camera.FocusAt(valen, DAY_TWO_SECONDS);
    const CommonLogic::Vec2 center = valen.GroupCenterAt(group, DAY_TWO_SECONDS);
    Assert::AreEqual(center.x, later.x, 1.0);
    Assert::AreEqual(center.y, later.y, 1.0);
  }

  TEST_METHOD(TurningAndTiltingAreHeldAndLevelled)
  {
    SystemCamera camera;
    camera.Tilt(10.0);
    Assert::AreEqual(NeuronClient::PerspectiveCamera::TILT_MOST_DEGREES * std::numbers::pi / 180.0, camera.TiltRadians(), 1e-12);
    camera.Tilt(-10.0);
    Assert::AreEqual(NeuronClient::PerspectiveCamera::TILT_LEAST_DEGREES * std::numbers::pi / 180.0, camera.TiltRadians(), 1e-12);
    camera.Turn(0.5);
    camera.Turn(0.25);
    Assert::AreEqual(0.75, camera.TurnRadians(), 1e-12);
    camera.Level();
    Assert::AreEqual(NeuronClient::PerspectiveCamera::TILT_DEFAULT_DEGREES * std::numbers::pi / 180.0, camera.TiltRadians(), 1e-12);
    Assert::AreEqual(0.0, camera.TurnRadians(), 1e-12);
  }
};

} // namespace GameAppTests
