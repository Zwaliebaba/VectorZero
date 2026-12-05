#include "pch.h"

#include "Arden.h"
#include "Camera.h"
#include "Framing.h"
#include "Units.h"

#include <cmath>
#include <cstddef>
#include <cstdint>
#include <initializer_list>
#include <optional>
#include <stdexcept>
#include <string>

using namespace Microsoft::VisualStudio::CppUnitTestFramework;
using GameApp::Framing;
using GameApp::FramingKind;

namespace GameAppTests
{

namespace
{

constexpr NeuronClient::Size VIEWPORT = {1'600.0f, 1'000.0f};
constexpr double ASPECT = 1.6;
constexpr double ONE_DAY_SECONDS = 86'400.0;

/// True when every body of _group is drawn inside the viewport by a camera on _framing.
[[nodiscard]] bool GroupInView(const CommonLogic::StarSystem& _system, const Framing& _framing, const char* _group, double _timeSeconds)
{
  NeuronClient::Camera camera;
  camera.Frame(_framing.center, _framing.widthMeters, VIEWPORT);
  const std::optional<CommonLogic::GroupId> group = _system.FindGroup(_group);
  if (!group.has_value())
  {
    return false;
  }
  for (std::size_t index = 0; index < _system.BodyCount(); ++index)
  {
    const CommonLogic::BodyId body{static_cast<std::uint16_t>(index)};
    if (_system.BodyAt(body).group != *group)
    {
      continue;
    }
    const CommonLogic::Vec2 position = _system.BodyPositionAt(body, _timeSeconds);
    const NeuronClient::Point point = camera.ToScreen({position.x, position.y});
    if (point.x < 0.0f || point.y < 0.0f || point.x > VIEWPORT.width || point.y > VIEWPORT.height)
    {
      return false;
    }
  }
  return true;
}

} // namespace

// MvpPlan S2.5: three fixed framings of Arden.
TEST_CLASS(FramingTests)
{
public:
  TEST_METHOD(TheNeighborhoodShowsHomeAndNotVesper)
  {
    const CommonLogic::StarSystem arden = CommonLogic::MakeArden();
    const Framing framing = GameApp::FrameFor(FramingKind::Neighborhood, arden, ONE_DAY_SECONDS, ASPECT);
    Assert::IsTrue(GroupInView(arden, framing, "Home", ONE_DAY_SECONDS));
    Assert::IsFalse(GroupInView(arden, framing, "Vesper", ONE_DAY_SECONDS));
    // Brask and Tuve are 900,000 km apart; the view is a little wider than that.
    Assert::IsTrue(framing.widthMeters > 900'000'000.0 && framing.widthMeters < 2'000'000'000.0);
  }

  TEST_METHOD(TwoRegionsShowHomeAndVesper)
  {
    const CommonLogic::StarSystem arden = CommonLogic::MakeArden();
    const Framing framing = GameApp::FrameFor(FramingKind::TwoRegions, arden, 0.0, ASPECT);
    Assert::IsTrue(GroupInView(arden, framing, "Home", 0.0));
    Assert::IsTrue(GroupInView(arden, framing, "Vesper", 0.0));
    Assert::IsFalse(GroupInView(arden, framing, "The Pale", 0.0));
  }

  TEST_METHOD(TheWholeSystemReachesThePale)
  {
    const CommonLogic::StarSystem arden = CommonLogic::MakeArden();
    const Framing framing = GameApp::FrameFor(FramingKind::WholeSystem, arden, 0.0, ASPECT);
    Assert::AreEqual(0.0, framing.center.x, 1.0);
    Assert::AreEqual(0.0, framing.center.y, 1.0);
    // The orbits fill the height; the width follows from the viewport's aspect.
    const double paleOrbitAu = framing.widthMeters / ASPECT / GameApp::FRAMING_MARGIN / 2.0 / CommonLogic::METERS_PER_AU;
    Assert::IsTrue(paleOrbitAu > 36.0 && paleOrbitAu < 36.5);
    for (const char* group : {"Home", "Vesper", "The Pale"})
    {
      Assert::IsTrue(GroupInView(arden, framing, group, ONE_DAY_SECONDS * 30.0));
    }
  }

  TEST_METHOD(AMapIsRedrawnAsOftenAsSomethingVisiblyMoves)
  {
    const CommonLogic::StarSystem arden = CommonLogic::MakeArden();
    const Framing neighborhood = GameApp::FrameFor(FramingKind::Neighborhood, arden, 0.0, ASPECT);
    const double pixelsPerMeter = static_cast<double>(VIEWPORT.width) / neighborhood.widthMeters;
    const double interval = GameApp::RedrawIntervalSeconds(arden, pixelsPerMeter);

    // Vesper is the fastest group; in that time it moves half a pixel.
    const std::optional<CommonLogic::GroupId> vesper = arden.FindGroup("Vesper");
    if (!vesper.has_value())
    {
      throw std::logic_error("Arden has no Vesper.");
    }
    const double vesperSpeed = arden.GroupAt(*vesper).orbit.SpeedMetersPerSecond();
    Assert::AreEqual(GameApp::REDRAW_STEP_PIXELS, vesperSpeed * pixelsPerMeter * interval, 1e-9);

    const Framing whole = GameApp::FrameFor(FramingKind::WholeSystem, arden, 0.0, ASPECT);
    Assert::AreEqual(GameApp::LONGEST_REDRAW_SECONDS,
                     GameApp::RedrawIntervalSeconds(arden, static_cast<double>(VIEWPORT.width) / whole.widthMeters), 1e-12);
    Assert::AreEqual(GameApp::SHORTEST_REDRAW_SECONDS, GameApp::RedrawIntervalSeconds(arden, 1.0), 1e-12);
  }

  // The bar is rounded in the unit it is labelled in; it once said "33.4229 AU".
  TEST_METHOD(AScaleBarIsARoundNumberInItsOwnUnit)
  {
    const GameApp::ScaleBar system = GameApp::ScaleBarFor(133.69 * CommonLogic::METERS_PER_AU);
    Assert::AreEqual(20.0 * CommonLogic::METERS_PER_AU, system.meters, 1.0);
    Assert::IsTrue(system.label == L"20 AU \u00B7 2.77 light-hours");

    const GameApp::ScaleBar regions = GameApp::ScaleBarFor(3.0 * CommonLogic::METERS_PER_AU);
    Assert::IsTrue(regions.label == L"0.5 AU \u00B7 4.16 light-minutes");

    const GameApp::ScaleBar neighborhood = GameApp::ScaleBarFor(1.5e9);
    Assert::AreEqual(2.0e8, neighborhood.meters, 1e-3);
    Assert::IsTrue(neighborhood.label == L"200\u202F000 km \u00B7 667 light-milliseconds");

    Assert::AreEqual(200.0, GameApp::ScaleBarFor(1'000.0).meters, 1e-9);
  }

  TEST_METHOD(AScaleBarIsNeverMoreThanAQuarterOfTheView)
  {
    // Widths from a kilometre to about 10^14 m, each 1.37 times the last.
    for (int step = 0; step < 80; ++step)
    {
      const double width = 1'000.0 * std::pow(1.37, step);
      const double meters = GameApp::ScaleBarFor(width).meters;
      Assert::IsTrue(meters <= width * 0.25 * (1.0 + 1e-12));
      Assert::IsTrue(meters > width * 0.25 / 2.5 * (1.0 - 1e-12));
    }
  }

  // MvpPlan S5.2: the scale bar at both ends of free zoom, in its own unit and in light-time.
  TEST_METHOD(TheScaleBarReadsAtBothEndsOfFreeZoom)
  {
    const GameApp::ScaleBar narrowest = GameApp::ScaleBarFor(1.0e5);
    Assert::AreEqual(20'000.0, narrowest.meters, 1e-6);
    Assert::IsTrue(narrowest.label == L"20 km \u00B7 66.7 light-microseconds");

    const GameApp::ScaleBar widest = GameApp::ScaleBarFor(1.0e13);
    Assert::AreEqual(10.0 * CommonLogic::METERS_PER_AU, widest.meters, 1.0);
    Assert::IsTrue(widest.label == L"10 AU \u00B7 1.39 light-hours");

    // A second of light is the largest unit that gives at least one.
    Assert::IsTrue(GameApp::ScaleBarFor(4.0e9).label == L"1\u202F000\u202F000 km \u00B7 3.34 light-seconds");
  }

  TEST_METHOD(AScaleBarNeverWritesAnExponent)
  {
    for (int step = 0; step < 80; ++step)
    {
      const std::wstring label = GameApp::ScaleBarFor(1'000.0 * std::pow(1.37, step)).label;
      Assert::IsTrue(label.find(L"e+") == std::wstring::npos && label.find(L"e-") == std::wstring::npos);
    }
  }
};

} // namespace GameAppTests
