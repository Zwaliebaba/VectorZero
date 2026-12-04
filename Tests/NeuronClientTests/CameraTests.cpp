#include "pch.h"

#include "Camera.h"

using namespace Microsoft::VisualStudio::CppUnitTestFramework;
using NeuronClient::WorldPoint;

namespace NeuronClientTests
{

namespace
{

constexpr double METERS_PER_AU = 149'597'870'700.0;

} // namespace

// MvpPlan S2.5: a camera that holds its position in double.
TEST_CLASS(CameraTests)
{
public:
  // At 36 AU, with a view 100 km wide, two points a metre apart are drawn apart.
  TEST_METHOD(AMetreIsResolvedAtThirtySixAu)
  {
    NeuronClient::Camera camera;
    const WorldPoint far = {36.0 * METERS_PER_AU, 0.0};
    camera.Frame(far, 100'000.0, {1'000.0f, 800.0f});

    const NeuronClient::Point here = camera.ToScreen(far);
    const NeuronClient::Point metreAway = camera.ToScreen({far.x + 1.0, far.y});
    Assert::IsTrue(metreAway.x > here.x);
    Assert::AreEqual(0.01, static_cast<double>(metreAway.x - here.x), 1e-4);

    // Narrowed to float before the subtraction, the same two points would be one.
    Assert::IsTrue(static_cast<float>(far.x) == static_cast<float>(far.x + 1.0));
  }

  TEST_METHOD(TheCenterIsTheMiddleOfTheViewAndYPointsUp)
  {
    NeuronClient::Camera camera;
    camera.Frame({10.0, 20.0}, 100.0, {1'000.0f, 800.0f});
    Assert::IsTrue(camera.ToScreen({10.0, 20.0}) == NeuronClient::Point{500.0f, 400.0f});
    Assert::IsTrue(camera.ToScreen({20.0, 30.0}) == NeuronClient::Point{600.0f, 300.0f});
    Assert::AreEqual(10.0, camera.PixelsPerUnit(), 1e-12);
    Assert::AreEqual(50.0, static_cast<double>(camera.ToPixels(5.0)), 1e-6);
  }
};

} // namespace NeuronClientTests
