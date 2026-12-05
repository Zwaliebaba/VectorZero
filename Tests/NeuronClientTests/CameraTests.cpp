#include "pch.h"

#include "Camera.h"

#include <numbers>
#include <initializer_list>
#include <cmath>
#include <cstddef>
#include <optional>
#include <utility>
#include <vector>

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
    const WorldPoint distant = {36.0 * METERS_PER_AU, 0.0};
    camera.Frame(distant, 100'000.0, {1'000.0f, 800.0f});

    const NeuronClient::Point here = camera.ToScreen(distant);
    const NeuronClient::Point meterAway = camera.ToScreen({distant.x + 1.0, distant.y});
    Assert::IsTrue(meterAway.x > here.x);
    Assert::AreEqual(0.01, static_cast<double>(meterAway.x - here.x), 1e-4);

    // Narrowed to float before the subtraction, the same two points would be one.
    Assert::IsTrue(static_cast<float>(distant.x) == static_cast<float>(distant.x + 1.0));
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

  TEST_METHOD(ToWorldUndoesToScreen)
  {
    NeuronClient::Camera camera;
    const WorldPoint center = {36.0 * METERS_PER_AU, -12.0 * METERS_PER_AU};
    camera.Frame(center, 100'000.0, {1'000.0f, 800.0f});
    const WorldPoint world = camera.ToWorld({250.0f, 600.0f});
    Assert::AreEqual(center.x - 25'000.0, world.x, 1e-3);
    Assert::AreEqual(center.y - 20'000.0, world.y, 1e-3);
  }

  // MvpPlan S5.2: a line whose ends are 10^11 pixels away is clipped in double and still lands on
  // the right pixels.
  TEST_METHOD(ALineFarBeyondTheScreenIsClippedInDouble)
  {
    NeuronClient::Camera camera;
    const WorldPoint center = {36.0 * METERS_PER_AU, 0.0};
    camera.Frame(center, 100'000.0, {1'000.0f, 800.0f});
    // From Arden to 72 AU out, along the x axis through the middle of the view, 10 m above it.
    const auto clipped = camera.ClipSegment({0.0, 10.0}, {72.0 * METERS_PER_AU, 10.0}, 2.0f);
    Assert::IsTrue(clipped.has_value());
    const auto [from, to] = clipped.value_or(std::pair<NeuronClient::Point, NeuronClient::Point>{});
    Assert::AreEqual(-2.0f, from.x, 1e-3f);
    Assert::AreEqual(1'002.0f, to.x, 1e-3f);
    Assert::AreEqual(399.9f, from.y, 1e-3f);
    Assert::AreEqual(399.9f, to.y, 1e-3f);

    // A line that passes above the view is not drawn at all.
    Assert::IsFalse(camera.ClipSegment({0.0, 1.0e6}, {72.0 * METERS_PER_AU, 1.0e6}, 2.0f).has_value());
  }

  TEST_METHOD(ALineInsideTheViewIsKeptWhole)
  {
    NeuronClient::Camera camera;
    camera.Frame({0.0, 0.0}, 1'000.0, {1'000.0f, 800.0f});
    const auto clipped = camera.ClipSegment({-100.0, 0.0}, {100.0, 50.0}, 0.0f);
    Assert::IsTrue(clipped.has_value());
    const auto [from, to] = clipped.value_or(std::pair<NeuronClient::Point, NeuronClient::Point>{});
    Assert::IsTrue(from == NeuronClient::Point{400.0f, 400.0f});
    Assert::IsTrue(to == NeuronClient::Point{600.0f, 350.0f});

    const auto inRect = NeuronClient::ClipToRect({-50.0f, 10.0f}, {150.0f, 10.0f}, {0.0f, 0.0f, 100.0f, 100.0f});
    Assert::IsTrue(inRect.has_value());
    const auto [left, right] = inRect.value_or(std::pair<NeuronClient::Point, NeuronClient::Point>{});
    Assert::IsTrue(left == NeuronClient::Point{0.0f, 10.0f});
    Assert::IsTrue(right == NeuronClient::Point{100.0f, 10.0f});
  }

  // MvpPlan S5.2: the Pale's orbit, 36 AU in radius, seen 100 km wide where it crosses the view: a
  // short run of points on the circle, every one within a quarter of a pixel of it.
  TEST_METHOD(AHugeCircleIsTheArcInView)
  {
    const double radius = 36.0 * METERS_PER_AU;
    NeuronClient::Camera camera;
    camera.Frame({radius, 0.0}, 100'000.0, {1'000.0f, 800.0f});
    const std::vector<NeuronClient::Point> points = camera.CirclePolyline({0.0, 0.0}, radius, 2.0f, 0.25f);
    Assert::IsTrue(points.size() >= 3);
    Assert::IsTrue(points.size() <= static_cast<std::size_t>(NeuronClient::Camera::MOST_CIRCLE_POINTS));
    // The arc is vertical through the middle of the view, and covers it from top to bottom.
    bool coversTop = false;
    bool coversBottom = false;
    for (const NeuronClient::Point& point : points)
    {
      Assert::AreEqual(500.0f, point.x, 0.25f);
      coversTop = coversTop || point.y < 0.0f;
      coversBottom = coversBottom || point.y > 800.0f;
    }
    Assert::IsTrue(coversTop && coversBottom);

    // Seen from inside it, far from its edge, no part of it shows.
    camera.Frame({radius * 0.5, 0.0}, 100'000.0, {1'000.0f, 800.0f});
    Assert::IsTrue(camera.CirclePolyline({0.0, 0.0}, radius, 2.0f, 0.25f).empty());
  }

  TEST_METHOD(ASmallCircleIsDrawnRoundWithinTheTolerance)
  {
    NeuronClient::Camera camera;
    camera.Frame({0.0, 0.0}, 1'000.0, {1'000.0f, 800.0f});
    const std::vector<NeuronClient::Point> points = camera.CirclePolyline({0.0, 0.0}, 100.0, 0.0f, 0.25f);
    Assert::IsTrue(points.size() > 8);
    for (std::size_t index = 1; index < points.size(); ++index)
    {
      const NeuronClient::Point& a = points[index - 1];
      const NeuronClient::Point& b = points[index];
      Assert::AreEqual(100.0, std::hypot(static_cast<double>(a.x) - 500.0, static_cast<double>(a.y) - 400.0), 1e-3);
      const double middleX = (static_cast<double>(a.x) + b.x) * 0.5 - 500.0;
      const double middleY = (static_cast<double>(a.y) + b.y) * 0.5 - 400.0;
      Assert::IsTrue(100.0 - std::hypot(middleX, middleY) <= 0.25 + 1e-3);
    }
  }

  // MvpPlan S5.4 (ADR-021): tilted, a point is drawn by the orthographic projection, and a touch
  // finds it again, on the plane and above it.
  TEST_METHOD(ATiltedViewProjectsAndFindsAPointAgain)
  {
    NeuronClient::Camera camera;
    const WorldPoint center = {36.0 * METERS_PER_AU, -12.0 * METERS_PER_AU};
    camera.Frame(center, 100'000.0, {1'000.0f, 800.0f});
    const double elevation = 35.0 * std::numbers::pi / 180.0;
    camera.SetElevation(elevation);

    // 10 km east and 20 km north on the plane: 100 px right, and 20 km × sin 35° up the screen.
    const NeuronClient::Point drawn = camera.ToScreen({center.x + 10'000.0, center.y + 20'000.0});
    Assert::AreEqual(600.0f, drawn.x, 1e-3f);
    Assert::AreEqual(static_cast<float>(400.0 - 200.0 * std::sin(elevation)), drawn.y, 1e-3f);

    for (const double z : {0.0, 3'000.0, -7'500.0})
    {
      const WorldPoint point = {center.x - 4'321.0, center.y + 12'345.0, z};
      const WorldPoint found = camera.ToPlane(camera.ToScreen(point), z);
      Assert::AreEqual(point.x, found.x, 0.05);
      Assert::AreEqual(point.y, found.y, 0.05);
      Assert::AreEqual(z, found.z, 0.0);
    }
  }

  // Further north on the plane is further from the viewer; above the plane is nearer. Straight
  // down, depth is how far below the middle a point is, which is nothing on the plane.
  TEST_METHOD(DepthRunsAwayFromTheViewer)
  {
    NeuronClient::Camera camera;
    camera.Frame({0.0, 0.0}, 1'000.0, {1'000.0f, 800.0f});
    Assert::AreEqual(0.0, camera.Depth({0.0, 500.0}), 0.0);
    Assert::IsTrue(camera.LooksStraightDown());

    camera.SetElevation(35.0 * std::numbers::pi / 180.0);
    Assert::IsFalse(camera.LooksStraightDown());
    Assert::IsTrue(camera.Depth({0.0, 500.0}) > 0.0);
    Assert::IsTrue(camera.Depth({0.0, -500.0}) < 0.0);
    Assert::IsTrue(camera.Depth({0.0, 0.0, 100.0}) < 0.0);
    Assert::AreEqual(0.0, camera.Depth({250.0, 0.0}), 1e-12);

    // A light straight overhead is seen coming down and towards the viewer.
    const NeuronClient::ViewVector overhead = camera.ToView(0.0, 0.0, 1.0);
    Assert::AreEqual(std::cos(35.0 * std::numbers::pi / 180.0), overhead.up, 1e-12);
    Assert::AreEqual(std::sin(35.0 * std::numbers::pi / 180.0), overhead.toward, 1e-12);

    camera.SetElevation(-1.0);
    Assert::IsTrue(camera.ElevationRadians() > 0.0);
    camera.SetElevation(4.0);
    Assert::IsTrue(camera.LooksStraightDown());
  }

  // Tilted, a circle in the plane is drawn as the ellipse it projects to, as wide as the circle and
  // as tall as the sine of the tilt makes it; and an orbit 36 AU out seen 100 km wide is still a
  // short run of the right pixels.
  TEST_METHOD(ATiltedCircleIsItsEllipse)
  {
    const double elevation = 35.0 * std::numbers::pi / 180.0;
    NeuronClient::Camera camera;
    camera.Frame({0.0, 0.0}, 1'000.0, {1'000.0f, 800.0f});
    camera.SetElevation(elevation);
    const std::vector<NeuronClient::Point> points = camera.CirclePolyline({0.0, 0.0}, 200.0, 0.0f, 0.25f);
    Assert::IsTrue(points.size() > 8);
    for (const NeuronClient::Point& point : points)
    {
      const double across = (static_cast<double>(point.x) - 500.0) / 200.0;
      const double along = (400.0 - static_cast<double>(point.y)) / (200.0 * std::sin(elevation));
      Assert::AreEqual(1.0, across * across + along * along, 1e-4);
    }

    const double radius = 36.0 * METERS_PER_AU;
    camera.Frame({0.0, radius}, 100'000.0, {1'000.0f, 800.0f});
    const std::vector<NeuronClient::Point> arc = camera.CirclePolyline({0.0, 0.0}, radius, 2.0f, 0.25f);
    Assert::IsTrue(arc.size() >= 3);
    bool coversLeft = false;
    bool coversRight = false;
    for (const NeuronClient::Point& point : arc)
    {
      Assert::AreEqual(400.0f, point.y, 0.25f);
      coversLeft = coversLeft || point.x < 0.0f;
      coversRight = coversRight || point.x > 1'000.0f;
    }
    Assert::IsTrue(coversLeft && coversRight);
  }
};

} // namespace NeuronClientTests
