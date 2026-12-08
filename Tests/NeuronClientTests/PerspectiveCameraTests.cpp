#include "pch.h"

#include "PerspectiveCamera.h"

#include <cmath>
#include <numbers>
#include <optional>

using namespace Microsoft::VisualStudio::CppUnitTestFramework;
using NeuronClient::PerspectiveCamera;

namespace NeuronClientTests
{

namespace
{

constexpr NeuronClient::Size VIEWPORT = {1'920.0f, 1'080.0f};
constexpr double RADIANS_PER_DEGREE = std::numbers::pi / 180.0;

} // namespace

// D200, ADR-045: the 3D system view's camera.
TEST_CLASS(PerspectiveCameraTests)
{
public:
  TEST_METHOD(TheFocusIsDrawnInTheMiddleAtItsScale)
  {
    PerspectiveCamera camera;
    camera.Frame({5.0e11, -2.0e11, 0.0}, 1.0e7, VIEWPORT);
    const NeuronClient::Projected focus = camera.Project({5.0e11, -2.0e11, 0.0});
    Assert::AreEqual(960.0, static_cast<double>(focus.pixel.x), 1e-3);
    Assert::AreEqual(540.0, static_cast<double>(focus.pixel.y), 1e-3);
    Assert::AreEqual(camera.Distance(), focus.depth, camera.Distance() * 1e-12);
    Assert::AreEqual(1.0 / 1.0e7, camera.PixelsPerUnitAt(focus.depth), 1e-18, L"A pixel is the scale at the focus");
  }

  TEST_METHOD(APointOfThePlaneComesBackFromItsPixel)
  {
    PerspectiveCamera camera;
    camera.SetTurn(0.7);
    camera.Frame({1.2865e12, 4.9e8, 0.0}, 2.0e7, VIEWPORT);
    for (const NeuronClient::Point pixel : {NeuronClient::Point{10, 20}, NeuronClient::Point{960, 540}, NeuronClient::Point{1'900, 1'070}})
    {
      const std::optional<NeuronClient::WorldPoint> plane = camera.ToPlane(pixel);
      Assert::IsTrue(plane.has_value());
      const NeuronClient::Projected back = camera.Project(plane.value_or(NeuronClient::WorldPoint{}));
      Assert::AreEqual(static_cast<double>(pixel.x), static_cast<double>(back.pixel.x), 1e-2);
      Assert::AreEqual(static_cast<double>(pixel.y), static_cast<double>(back.pixel.y), 1e-2);
    }
  }

  TEST_METHOD(TheTiltIsHeldToItsRange)
  {
    PerspectiveCamera camera;
    Assert::AreEqual(PerspectiveCamera::TILT_DEFAULT_DEGREES * RADIANS_PER_DEGREE, camera.TiltRadians(), 1e-12, L"55 degrees at first");
    camera.SetTilt(0.0);
    Assert::AreEqual(PerspectiveCamera::TILT_LEAST_DEGREES * RADIANS_PER_DEGREE, camera.TiltRadians(), 1e-12);
    camera.SetTilt(std::numbers::pi / 2.0);
    Assert::AreEqual(PerspectiveCamera::TILT_MOST_DEGREES * RADIANS_PER_DEGREE, camera.TiltRadians(), 1e-12);
    camera.SetTilt(40.0 * RADIANS_PER_DEGREE);
    Assert::AreEqual(40.0 * RADIANS_PER_DEGREE, camera.TiltRadians(), 1e-12);
    Assert::AreEqual(20.0, PerspectiveCamera::TILT_LEAST_DEGREES);
    Assert::AreEqual(75.0, PerspectiveCamera::TILT_MOST_DEGREES);
  }

  TEST_METHOD(TheTurnGoesAllTheWayRound)
  {
    PerspectiveCamera camera;
    camera.SetTurn(-std::numbers::pi / 2.0);
    Assert::AreEqual(1.5 * std::numbers::pi, camera.TurnRadians(), 1e-12);
    camera.SetTurn(5.0 * std::numbers::pi);
    Assert::AreEqual(std::numbers::pi, camera.TurnRadians(), 1e-9);
  }

  TEST_METHOD(TheFarSideIsHigherAndSmaller)
  {
    // Tilted, a point beyond the focus is drawn higher up the screen and a unit there is smaller.
    PerspectiveCamera camera;
    camera.Frame({0.0, 0.0, 0.0}, 1.0e8, VIEWPORT);
    const NeuronClient::Projected closer = camera.Project({0.0, -2.0e10, 0.0});
    const NeuronClient::Projected farther = camera.Project({0.0, 2.0e10, 0.0});
    Assert::IsTrue(farther.pixel.y < closer.pixel.y);
    Assert::IsTrue(camera.PixelsPerUnitAt(farther.depth) < camera.PixelsPerUnitAt(closer.depth));
  }

  TEST_METHOD(AMoonFarFromTheOriginLandsOnItsPixel)
  {
    // Double relative to the focus: 2 million km from Hollin at 8.6 AU is drawn where the scale puts it.
    PerspectiveCamera camera;
    camera.SetTilt(PerspectiveCamera::TILT_LEAST_DEGREES * RADIANS_PER_DEGREE);
    camera.Frame({1.286542e12, 4.911681e8, 0.0}, 1.0e7, VIEWPORT);
    const NeuronClient::Projected moon = camera.Project({1.286542e12 + 2.0e9, 4.911681e8, 0.0});
    const double expected = 960.0 + 2.0e9 * camera.FocalPixels() / moon.depth;
    Assert::AreEqual(expected, static_cast<double>(moon.pixel.x), 0.01);
  }

  TEST_METHOD(TheBasisIsAnOrthonormalFrame)
  {
    PerspectiveCamera camera;
    camera.SetTurn(1.1);
    camera.SetTilt(0.6);
    const NeuronClient::WorldVector r = camera.Right();
    const NeuronClient::WorldVector u = camera.Up();
    const NeuronClient::WorldVector t = camera.Toward();
    Assert::AreEqual(0.0, r.x * u.x + r.y * u.y + r.z * u.z, 1e-12);
    Assert::AreEqual(0.0, r.x * t.x + r.y * t.y + r.z * t.z, 1e-12);
    Assert::AreEqual(0.0, u.x * t.x + u.y * t.y + u.z * t.z, 1e-12);
    Assert::AreEqual(1.0, t.x * t.x + t.y * t.y + t.z * t.z, 1e-12);
    Assert::AreEqual(0.0, r.z, 1e-12, L"Right is level");
    const NeuronClient::ViewVector up = camera.ToView(0.0, 0.0, 1.0);
    Assert::AreEqual(std::cos(0.6), up.toward, 1e-12, L"The normal leans toward the viewer by the tilt");
  }
};

} // namespace NeuronClientTests
