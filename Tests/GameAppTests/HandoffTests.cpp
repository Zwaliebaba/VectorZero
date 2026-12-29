#include "pch.h"

#include "BaseFixture.h"
#include "BaseScreen.h"
#include "BaseStation.h"
#include "DrawList.h"
#include "StationTable.h"
#include "SystemBench.h"
#include "SystemScreen.h"
#include "SystemView.h"
#include "SystemZoom.h"
#include "Ui.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <numbers>
#include <optional>
#include <vector>

using namespace Microsoft::VisualStudio::CppUnitTestFramework;
using GameApp::ZoomStage;

namespace GameAppTests
{

namespace
{

/// How far the sub-solar point's direction on the screen may turn in a tenth of the approach: a few degrees (measured at most
/// 6.1, where the body fills the view and its middle is near the view's edge).
constexpr double LIT_TURN_DEGREES = 8.0;

/// Where the map's leg hands over to the station's, as a share of the handoff's time.
constexpr double SWITCH = static_cast<double>(GameApp::HANDOFF_MAP_MILLISECONDS) / static_cast<double>(GameApp::HANDOFF_MILLISECONDS);

/// The sky as a frame drew it: its basis and its focal length, from the backdrop's shape and batch.
struct DrawnSky
{
  NeuronClient::ViewBasis basis;
  float focalPixels = 0.0f;
};

[[nodiscard]] std::optional<DrawnSky> SkyOf(const NeuronClient::DrawList& _draw)
{
  for (const NeuronClient::Batch& batch : _draw.Batches())
  {
    if (batch.kind != NeuronClient::BatchKind::Backdrop)
    {
      continue;
    }
    return DrawnSky{_draw.BasisAt(batch.basis), _draw.Shapes()[batch.first].radius};
  }
  return std::nullopt;
}

/// A body's disc as a frame drew it: its middle, radius and basis.
struct DrawnDisc
{
  NeuronClient::Point center;
  float radiusPixels = 0.0f;
  NeuronClient::ViewBasis basis;
  std::array<float, 2> light = {}; // the light's right and up, as the disc's shape carries them
  bool front = true;               // the light on the viewer's side
};

[[nodiscard]] std::vector<DrawnDisc> DiscsOf(const NeuronClient::DrawList& _draw)
{
  std::vector<DrawnDisc> discs;
  for (const NeuronClient::Batch& batch : _draw.Batches())
  {
    if (batch.kind != NeuronClient::BatchKind::Surfaces)
    {
      continue;
    }
    for (std::size_t index = batch.first; index < batch.first + batch.count; ++index)
    {
      const NeuronClient::ShapeInstance& shape = _draw.Shapes()[index];
      if (shape.kind == NeuronClient::ShapeKind::SurfaceFront || shape.kind == NeuronClient::ShapeKind::SurfaceBehind)
      {
        discs.push_back({{(shape.x0 + shape.x1) * 0.5f, (shape.y0 + shape.y1) * 0.5f},
                         (shape.x1 - shape.x0) * 0.5f,
                         _draw.BasisAt(batch.basis),
                         {shape.thickness, shape.padding},
                         shape.kind == NeuronClient::ShapeKind::SurfaceFront});
      }
    }
  }
  return discs;
}

void AreClose(const std::array<float, 3>& _expected, const std::array<float, 3>& _actual, float _tolerance, const wchar_t* _what)
{
  for (std::size_t axis = 0; axis < 3; ++axis)
  {
    Assert::AreEqual(_expected[axis], _actual[axis], _tolerance, _what);
  }
}

[[nodiscard]] float Dot(const std::array<float, 3>& _a, const std::array<float, 3>& _b) noexcept
{
  return _a[0] * _b[0] + _a[1] * _b[1] + _a[2] * _b[2];
}

/// The map's view of Cradle in _bench, where a glide from the map's pose now ends, in the station's frame.
struct Switch
{
  GameApp::MapHandoff handoff;
  GameApp::StationFrame frame;
  GameApp::StationApproach approach;
};

[[nodiscard]] Switch SwitchOf(SystemBench& _bench)
{
  GameApp::SystemView map = _bench.screen.Map();
  Switch at;
  at.handoff =
    map.HandoffOnto(_bench.cradle, _bench.screen.Map().Camera().Shown(), _bench.Feed(), _bench.screen.Layout().map, PIXELS_PER_MILLIMETER);
  at.frame = GameApp::StationFrameOn(at.handoff.right, at.handoff.up, at.handoff.toward, at.handoff.star);
  at.approach.right = at.frame.Local(at.handoff.right);
  at.approach.up = at.frame.Local(at.handoff.up);
  at.approach.toward = at.frame.Local(at.handoff.toward);
  at.approach.focalPixels = at.handoff.focalPixels;
  at.approach.axis = at.handoff.axis;
  at.approach.body = at.handoff.body;
  at.approach.bodyRadiusPixels = at.handoff.bodyRadiusPixels;
  return at;
}

/// Where _camera draws the point _local of the station's frame, from its own axes and focal length: the screen's
/// offset from its axis, y down.
[[nodiscard]] std::array<double, 2> Drawn(const GameApp::StationCamera& _camera, const std::array<double, 3>& _local)
{
  const GameApp::StationSky sky = _camera.Sky(0.0);
  const std::array<double, 3>& eye = _camera.Eye();
  const std::array<double, 3> v = {_local[0] - eye[0], _local[1] - eye[1], _local[2] - eye[2]};
  const auto dot = [&](const std::array<float, 3>& _axis) { return v[0] * _axis[0] + v[1] * _axis[1] + v[2] * _axis[2]; };
  const double depth = -dot(sky.basis.toward);
  return {sky.focalPixels * dot(sky.basis.right) / depth, -sky.focalPixels * dot(sky.basis.up) / depth};
}

/// Cradle's planet screen, drawn alone on _viewport as the system screen's pane draws it.
class StationBench
{
public:
  explicit StationBench(NeuronClient::Size _viewport, CommonLogic::BodyId _body)
    : m_ui(HalfEmMeasure),
      m_viewport(_viewport),
      m_fixture(GameApp::BaseFixture::Moment::Start),
      m_screen(_body)
  {
    m_screen.OfferSystem(true);
    m_screen.SetStation(&StationTable());
  }

  GameApp::BaseScreen& Screen() noexcept
  {
    return m_screen;
  }

  const NeuronClient::DrawList& Frame()
  {
    m_draw.Clear();
    m_ui.Begin({m_viewport, {PIXELS_PER_MILLIMETER, true}, {}}, m_draw);
    const GameApp::BaseSnapshot snapshot = m_fixture.Snapshot();
    GameApp::BaseOrders orders = m_fixture.Orders();
    static_cast<void>(m_screen.Show(m_ui, m_ui.Bounds(), snapshot, orders));
    m_ui.End();
    return m_draw;
  }

  [[nodiscard]] const NeuronClient::Ui& Interface() const noexcept
  {
    return m_ui;
  }

private:
  NeuronClient::DrawList m_draw;
  NeuronClient::Ui m_ui;
  NeuronClient::Size m_viewport;
  GameApp::BaseFixture m_fixture;
  GameApp::BaseScreen m_screen;
};

} // namespace

// C-20 (ADR-050): the map's glide onto a base goes on to its station, at its true place on its body's limb, fixed to the
// star; the station's camera takes over from the map's where the map's view ends, and going out is the reverse.
TEST_CLASS(HandoffTests)
{
public:
  TEST_METHOD(AtTheSwitchTheStationsCameraIsTheMapsCamera)
  {
    for (const NeuronClient::Size viewport : {SYSTEM_PHONE, SYSTEM_TABLET})
    {
      SystemBench bench(viewport);
      bench.OnTheMap();
      const GameApp::MapPose left = bench.screen.Map().Camera().Shown();
      bench.screen.ChooseBody(bench.cradle);
      static_cast<void>(bench.Frame());
      static_cast<void>(bench.Tap(L"View base ↗"));
      Assert::IsTrue(bench.screen.Zoom().Stage() == ZoomStage::Entering);

      // Half way, the map's leg ends on the body's disc: the map's last frame.
      static_cast<void>(bench.Wait(GameApp::HANDOFF_MAP_MILLISECONDS));
      Assert::AreEqual(SWITCH, bench.screen.Zoom().Progress(bench.wallMilliseconds), 1e-9);
      GameApp::SystemView map = bench.screen.Map();
      const GameApp::MapHandoff handoff =
        map.HandoffOnto(bench.cradle, left, bench.Feed(), bench.screen.Layout().map, PIXELS_PER_MILLIMETER);
      const DrawnSky mapSky = SkyOf(bench.Drawn()).value_or(DrawnSky{});
      Assert::IsTrue(mapSky.focalPixels > 0.0f, L"The map is drawn");
      AreClose(handoff.right, mapSky.basis.right, 1e-5f, L"The map draws the handoff's camera: right");
      AreClose(handoff.up, mapSky.basis.up, 1e-5f, L"Up");
      AreClose(handoff.toward, mapSky.basis.toward, 1e-5f, L"Toward");
      Assert::AreEqual(handoff.focalPixels, mapSky.focalPixels, handoff.focalPixels * 1e-5f, L"Its focal length");
      const std::vector<DrawnDisc> mapDiscs = DiscsOf(bench.Drawn());
      Assert::IsTrue(std::ranges::any_of(mapDiscs,
                                         [&](const DrawnDisc& _disc)
                                         {
                                           return std::abs(_disc.center.x - handoff.body.x) < 0.01f &&
                                                  std::abs(_disc.center.y - handoff.body.y) < 0.01f &&
                                                  std::abs(_disc.radiusPixels - handoff.bodyRadiusPixels) < 0.01f;
                                         }),
                     L"The map draws Cradle's disc where the handoff has it");

      // The station's camera at the start of its leg: the same direction and sky, and the body's disc within a pixel.
      const GameApp::StationFrame frame = GameApp::StationFrameOn(handoff.right, handoff.up, handoff.toward, handoff.star);
      StationBench station(viewport, bench.cradle);
      station.Screen().SetStationFrame(frame);
      GameApp::MapHandoff start = handoff;
      start.share = 0.0f;
      station.Screen().SetHandoff(start);
      const NeuronClient::DrawList& drawn = station.Frame();
      const DrawnSky sky = SkyOf(drawn).value_or(DrawnSky{});
      Assert::IsTrue(sky.focalPixels > 0.0f, L"The station's sky is drawn");
      AreClose(mapSky.basis.right, sky.basis.right, 1e-4f, L"The same sky: right");
      AreClose(mapSky.basis.up, sky.basis.up, 1e-4f, L"Up");
      AreClose(mapSky.basis.toward, sky.basis.toward, 1e-4f, L"Toward");
      Assert::AreEqual(mapSky.basis.axisOffsetPixels[0], sky.basis.axisOffsetPixels[0], 0.01f, L"About the same middle");
      Assert::AreEqual(mapSky.basis.axisOffsetPixels[1], sky.basis.axisOffsetPixels[1], 0.01f);
      Assert::AreEqual(mapSky.focalPixels, sky.focalPixels, mapSky.focalPixels * 1e-4f, L"The same focal length");
      const std::vector<DrawnDisc> discs = DiscsOf(drawn);
      Assert::IsFalse(discs.empty(), L"The body as the map's disc");
      for (const DrawnDisc& disc : discs)
      {
        Assert::AreEqual(handoff.body.x, disc.center.x, 1.0f, L"The body where the map has it, and nothing else");
        Assert::AreEqual(handoff.body.y, disc.center.y, 1.0f);
        Assert::AreEqual(handoff.bodyRadiusPixels, disc.radiusPixels, 1.0f, L"And as large, within a pixel");
        AreClose(handoff.bodyBasis.right, disc.basis.right, 1e-3f, L"Its surface laid as the map lays it");
        AreClose(handoff.bodyBasis.up, disc.basis.up, 1e-3f, L"Its surface laid as the map lays it");
        Assert::AreEqual(handoff.light[0], disc.light[0], 1e-3f, L"And lit as the map lights it");
        Assert::AreEqual(handoff.light[1], disc.light[1], 1e-3f);
        Assert::AreEqual(handoff.light[2] >= 0.0f, disc.front);
      }
      // The star stands 20 degrees over the station's level.
      Assert::AreEqual(GameApp::STATION_STAR_ELEVATION_DEGREES, std::asin(Dot(frame.star, frame.y)) * 180.0 / std::numbers::pi, 1e-3,
                       L"The star's height at the switch");
    }
  }

  TEST_METHOD(TheApproachEndsOnTheStationAtRestAndClosesAllTheWay)
  {
    SystemBench bench(SYSTEM_TABLET);
    bench.OnTheMap();
    GameApp::SystemView map = bench.screen.Map();
    const GameApp::MapHandoff handoff =
      map.HandoffOnto(bench.cradle, bench.screen.Map().Camera().Shown(), bench.Feed(), bench.screen.Layout().map, PIXELS_PER_MILLIMETER);
    const GameApp::StationFrame frame = GameApp::StationFrameOn(handoff.right, handoff.up, handoff.toward, handoff.star);
    const GameApp::BaseFixture fixture(GameApp::BaseFixture::Moment::Start);
    GameApp::StationPlan plan = GameApp::PlanStation(fixture.Snapshot(), GameApp::StationGeometryOf(&StationTable()));
    const NeuronClient::Rect box = {900.0f, 300.0f, 1800.0f, 1500.0f};
    const NeuronClient::Rect whole = {0.0f, 0.0f, SYSTEM_TABLET.width, SYSTEM_TABLET.height};
    // Upright, as on a phone, and leaning, as on a wider screen (D455).
    for (const std::optional<GameApp::StationLean>& lean : {std::optional<GameApp::StationLean>{}, std::optional(GameApp::STATION_LEAN)})
    {
      plan.lean = lean;
      const GameApp::StationCamera rest(plan, box, whole);
      GameApp::StationApproach approach;
      approach.right = frame.Local(handoff.right);
      approach.up = frame.Local(handoff.up);
      approach.toward = frame.Local(handoff.toward);
      approach.focalPixels = handoff.focalPixels;
      approach.axis = handoff.axis;
      approach.body = handoff.body;
      approach.bodyRadiusPixels = handoff.bodyRadiusPixels;

      // Every step nearer the station than the last, and the body larger.
      double last = 1e300;
      float lastRadius = 0.0f;
      for (int step = 0; step <= 20; ++step)
      {
        approach.share = static_cast<float>(step) / 20.0f;
        const GameApp::StationCamera camera(plan, box, whole, std::nullopt, approach);
        const std::array<double, 3>& eye = camera.Eye();
        const double toStation = std::hypot(eye[0], eye[1] - static_cast<double>(plan.heightMeters) * 0.5, eye[2]);
        Assert::IsTrue(toStation <= last, L"The eye closes on the station");
        last = toStation;
        const float radius = camera.FocalPixels() * std::tan(std::asin(1.0f / camera.NearBody().distanceRadii));
        // The leaning view is wider than the map's, so the body, never farther, draws in a little as the lens opens.
        Assert::IsTrue(lean.has_value() || radius >= lastRadius, L"The body grows");
        lastRadius = radius;
      }
      approach.share = 1.0f;
      const GameApp::StationCamera arrived(plan, box, whole, std::nullopt, approach);
      for (std::size_t index = 0; index < 16; ++index)
      {
        Assert::AreEqual(rest.Clip()[index], arrived.Clip()[index], 1e-6f, L"At share 1 it is the rest camera");
      }
    }
  }

  TEST_METHOD(GoingBackOutTheStationGoesFirstAndTheMapAfter)
  {
    SystemBench bench(SYSTEM_TABLET);
    static_cast<void>(bench.Frame());
    Assert::IsTrue(bench.screen.Zoom().Stage() == ZoomStage::Outpost);
    Assert::IsFalse(bench.Drawn().MeshPasses().empty(), L"The station is drawn");
    bench.screen.ZoomOut();
    static_cast<void>(bench.Frame());
    Assert::IsTrue(bench.screen.Zoom().Stage() == ZoomStage::Leaving);
    // The first half of the way out is the station's camera going back up to the map's view of the body, which it
    // reaches far off, as the map's disc.
    static_cast<void>(bench.Wait(GameApp::HANDOFF_MILLISECONDS / 4));
    Assert::IsTrue(bench.screen.Zoom().Progress(bench.wallMilliseconds) > SWITCH);
    Assert::IsFalse(bench.Drawn().MeshPasses().empty(), L"Still the station's leg");
    // Just short of the switch: 1% of the approach's time left.
    static_cast<void>(
      bench.Wait(GameApp::HANDOFF_MILLISECONDS - GameApp::HANDOFF_MAP_MILLISECONDS - 5 - GameApp::HANDOFF_MILLISECONDS / 4));
    const double progress = bench.screen.Zoom().Progress(bench.wallMilliseconds);
    Assert::IsTrue(progress > SWITCH && progress < SWITCH + 0.02, L"Near the switch");
    Assert::IsTrue(std::ranges::any_of(bench.Drawn().Shapes(),
                                       [](const NeuronClient::ShapeInstance& _shape) {
                                         return _shape.kind == NeuronClient::ShapeKind::SurfaceFront ||
                                                _shape.kind == NeuronClient::ShapeKind::SurfaceBehind;
                                       }),
                   L"The body is the map's disc again, far off");
    // The second half is the map's.
    static_cast<void>(bench.Wait(GameApp::HANDOFF_MAP_MILLISECONDS / 2));
    Assert::IsTrue(bench.screen.Zoom().Progress(bench.wallMilliseconds) < SWITCH);
    Assert::IsTrue(bench.Drawn().MeshPasses().empty(), L"The map's leg draws no station");
    static_cast<void>(bench.Wait(GameApp::HANDOFF_MILLISECONDS));
    Assert::IsTrue(bench.screen.Zoom().Stage() == ZoomStage::Map);
  }

  TEST_METHOD(TheStationStandsWhereTheStarIsTwentyDegreesUpOrAsNearAsTheLimbAllows)
  {
    constexpr std::array<float, 3> RIGHT = {1.0f, 0.0f, 0.0f};
    constexpr std::array<float, 3> UP = {0.0f, 1.0f, 0.0f};
    constexpr std::array<float, 3> TOWARD = {0.0f, 0.0f, 1.0f};
    const double wanted = GameApp::STATION_STAR_ELEVATION_DEGREES;
    const auto height = [](const GameApp::StationFrame& _frame)
    { return std::asin(Dot(_frame.star, _frame.y)) * 180.0 / std::numbers::pi; };

    // The star off to the right, across the view: 20 degrees up, on the right of the top.
    const GameApp::StationFrame across = GameApp::StationFrameOn(RIGHT, UP, TOWARD, {1.0f, 0.0f, 0.0f});
    Assert::AreEqual(wanted, height(across), 1e-3);
    Assert::IsTrue(across.y[0] > 0.0f && across.y[1] > 0.0f, L"On the star's side of the top");
    Assert::AreEqual(0.0f, across.y[2], 1e-6f, L"On the limb");
    // Its axes are a right-handed frame, z toward the map's camera.
    AreClose(TOWARD, across.z, 1e-6f, L"z toward the camera");
    AreClose(across.z,
             std::array<float, 3>{across.x[1] * across.y[2] - across.x[2] * across.y[1],
                                  across.x[2] * across.y[0] - across.x[0] * across.y[2],
                                  across.x[0] * across.y[1] - across.x[1] * across.y[0]},
             1e-5f, L"Right-handed");

    // The star behind the body, a little off the line of sight: the limb's best is lower than 20 degrees, and taken.
    const float off = 0.2f;
    const GameApp::StationFrame behind = GameApp::StationFrameOn(RIGHT, UP, TOWARD, {0.0f, off, -std::sqrt(1.0f - off * off)});
    Assert::AreEqual(std::asin(static_cast<double>(off)) * 180.0 / std::numbers::pi, height(behind), 1e-3, L"As high as it gets");
    AreClose(UP, behind.y, 1e-5f, L"Under the star, at the top");

    // Straight along the line of sight: the top of the disc, the star on the level.
    const GameApp::StationFrame along = GameApp::StationFrameOn(RIGHT, UP, TOWARD, TOWARD);
    AreClose(UP, along.y, 1e-6f, L"The top");
    Assert::AreEqual(0.0, height(along), 1e-4);
  }

  TEST_METHOD(TheLitSideMovesSmoothlyThroughTheGlide)
  {
    // D193: the sub-solar point is where the star truly is. On the screen its direction from the disc's middle starts
    // where the map's light puts it, and turns by no more than a few degrees each tenth of the approach.
    SystemBench bench(SYSTEM_TABLET);
    bench.OnTheMap();
    Switch at = SwitchOf(bench);
    const GameApp::BaseFixture fixture(GameApp::BaseFixture::Moment::Start);
    const GameApp::StationPlan plan = GameApp::PlanStation(fixture.Snapshot(), GameApp::StationGeometryOf(&StationTable()));
    const NeuronClient::Rect box = {900.0f, 300.0f, 1800.0f, 1500.0f};
    const NeuronClient::Rect whole = {0.0f, 0.0f, SYSTEM_TABLET.width, SYSTEM_TABLET.height};
    const std::array<float, 3> star = at.frame.Local(at.frame.star);
    const auto direction = [&](float _share)
    {
      at.approach.share = _share;
      const GameApp::StationCamera camera(plan, box, whole, std::nullopt, at.approach);
      const std::array<double, 3> middle = camera.BodyCenter();
      const double step = GameApp::STATION_BODY_RADIUS_METERS * 0.05;
      const std::array<double, 2> from = Drawn(camera, middle);
      const std::array<double, 2> to = Drawn(camera, {middle[0] + step * star[0], middle[1] + step * star[1], middle[2] + step * star[2]});
      return std::atan2(to[1] - from[1], to[0] - from[0]) * 180.0 / std::numbers::pi;
    };
    const auto turned = [](double _a, double _b) { return std::abs(std::remainder(_a - _b, 360.0)); };
    // The map's own: its light as its camera sees it, right and up, on a screen whose y is down.
    const double map = std::atan2(-at.handoff.light[1], at.handoff.light[0]) * 180.0 / std::numbers::pi;
    Assert::IsTrue(turned(map, direction(0.0f)) < 1.0, L"At the switch, where the map lights it");
    double last = direction(0.0f);
    for (int step = 1; step <= 10; ++step)
    {
      const double now = direction(static_cast<float>(step) / 10.0f);
      Assert::IsTrue(turned(last, now) < LIT_TURN_DEGREES, L"A few degrees a tenth at the most");
      last = now;
    }
  }

  TEST_METHOD(TheGlideKeepsItsSpeedAcrossTheSwitchAndTheStationGrowsOverItsLastTwoFifths)
  {
    SystemBench bench(SYSTEM_TABLET);
    bench.OnTheMap();
    Switch at = SwitchOf(bench);
    const GameApp::BaseFixture fixture(GameApp::BaseFixture::Moment::Start);
    const GameApp::StationPlan plan = GameApp::PlanStation(fixture.Snapshot(), GameApp::StationGeometryOf(&StationTable()));
    const NeuronClient::Rect box = {900.0f, 300.0f, 1800.0f, 1500.0f};
    const NeuronClient::Rect whole = {0.0f, 0.0f, SYSTEM_TABLET.width, SYSTEM_TABLET.height};
    const GameApp::StationCamera rest(plan, box, whole);

    // The map's log-scale speed as its leg ends, and the eye's log-distance speed as the approach starts, per ms.
    const double mapSpan = std::abs(at.handoff.poseLogScale - at.handoff.mapLogScale);
    const double arrive =
      GameApp::ApproachStartSpeed(GameApp::ApproachLogSpanOf(at.handoff, GameApp::STATION_BODY_RADIUS_METERS, rest.Distance()));
    const double total = static_cast<double>(GameApp::HANDOFF_MILLISECONDS);
    const double nudge = 1e-4;
    const double mapSpeed = (GameApp::HandoffLegsAt(SWITCH, false, mapSpan, 0.0, arrive).map -
                             GameApp::HandoffLegsAt(SWITCH - nudge, false, mapSpan, 0.0, arrive).map) *
                            mapSpan / (nudge * total);
    const auto logDistance = [&](float _share)
    {
      at.approach.share = _share;
      const GameApp::StationCamera camera(plan, box, whole, std::nullopt, at.approach);
      return std::log(camera.Distance());
    };
    const double approachTime = total - static_cast<double>(GameApp::HANDOFF_MAP_MILLISECONDS);
    const auto little = static_cast<float>(nudge);
    const double stationSpeed = (logDistance(0.0f) - logDistance(little)) / (static_cast<double>(little) * approachTime);
    Assert::AreEqual(1.0, mapSpeed / stationSpeed, 0.1, L"The same speed either side of the switch, within 10%");

    // From 60% of the approach on, the station is drawn at least a tenth of its height at rest.
    const auto height = [&](const GameApp::StationCamera& _camera)
    { return std::abs(_camera.ScreenAt({0.0f, plan.heightMeters, 0.0f}).y - _camera.ScreenAt({0.0f, 0.0f, 0.0f}).y); };
    const float full = height(rest);
    for (int step = 6; step <= 10; ++step)
    {
      at.approach.share = static_cast<float>(step) / 10.0f;
      Assert::IsTrue(height(GameApp::StationCamera(plan, box, whole, std::nullopt, at.approach)) >= 0.1f * full,
                     L"A tenth of its height or more");
    }
    at.approach.share = 0.4f;
    Assert::IsTrue(height(GameApp::StationCamera(plan, box, whole, std::nullopt, at.approach)) < 0.1f * full,
                   L"And it grows from there over the last two fifths");
  }
};

namespace
{

/// The home's report heard now, with a settler of its fleet founding on _body until _ends.
void HearSettlerFounding(SystemBench& _bench, CommonLogic::BodyId _body, CommonLogic::SimTime _ends)
{
  const GameApp::BaseFixture fixture(GameApp::BaseFixture::Moment::Start);
  CommonLogic::OutpostReport report = fixture.Report();
  report.body = _bench.cradle;
  report.region = CommonLogic::PlaceId{0};
  report.outpost = 0;
  CommonLogic::ShipReport settler;
  settler.ship = 9;
  settler.kind = CommonLogic::ShipKind::Settler;
  settler.status = CommonLogic::ShipStatus::Founding;
  settler.body = _body;
  settler.ends = _ends;
  report.fleet.push_back(settler);
  report.asOf = _bench.now;
  _bench.Hear(report, _bench.now);
}

/// How many of the station's parts a frame drew with their lamps full on.
[[nodiscard]] std::size_t LampsOn(const NeuronClient::DrawList& _draw)
{
  return static_cast<std::size_t>(
    std::ranges::count_if(_draw.Meshes(), [](const NeuronClient::MeshInstance& _instance) { return _instance.lamp > 0.99f; }));
}

/// Out to the map, and the base on _body viewed from its card, until the glide onto it has ended.
void ViewBase(SystemBench& _bench, CommonLogic::BodyId _body)
{
  _bench.screen.ChooseBody(_body);
  static_cast<void>(_bench.Frame());
  static_cast<void>(_bench.Tap(L"View base ↗"));
  static_cast<void>(_bench.Wait(GameApp::HANDOFF_MILLISECONDS));
  static_cast<void>(_bench.Frame());
}

} // namespace

// C-20: while a settler founds, its body's planet screen is the station dark, with nothing to order; and a base founded
// less than a day ago has its light climb, once, the first time a launch draws it.
TEST_CLASS(FoundingViewTests)
{
public:
  TEST_METHOD(AFoundingBaseIsItsStationDarkAndNothingCanBeOrderedThere)
  {
    for (const NeuronClient::Size viewport : {SYSTEM_PHONE, SYSTEM_TABLET})
    {
      SystemBench bench(viewport);
      HearSettlerFounding(bench, bench.veil, bench.now + CommonLogic::SimDuration::Hours(26));
      bench.OnTheMap();
      ViewBase(bench, bench.veil);
      Assert::IsTrue(bench.screen.Zoom().Stage() == ZoomStage::Outpost && bench.screen.Zoom().Subject() == bench.veil, L"Veil's is viewed");
      const GameApp::BaseScreen* planet = bench.screen.PlanetScreen(bench.veil);
      Assert::IsTrue(planet != nullptr);

      // Dark: Command 1 alone, no lamp lit.
      Assert::IsFalse(bench.Drawn().Meshes().empty(), L"The station is drawn");
      Assert::IsTrue(
        std::ranges::all_of(bench.Drawn().Meshes(), [](const NeuronClient::MeshInstance& _instance) { return _instance.lamp == 0.0f; }),
        L"Dark");
      // Command's callout alone, and the frame's bar and rail, and when the founding ends where the stats are.
      const GameApp::BaseLayout& layout = planet->Layout();
      Assert::AreEqual(std::size_t{1}, layout.siteMarks.size(), L"Command's site alone");
      Assert::IsTrue(layout.siteMarks.front().Width() > 0.0f, L"Command's callout");
      Assert::AreEqual(0.0f, layout.walls.Width(), L"No walls' callout");
      Assert::AreEqual(0.0f, layout.queue.Width(), L"No queue");
      Assert::IsFalse(layout.ships.has_value(), L"No ships");
      Assert::IsTrue(bench.ShowsStarting(L"Founding · ends Day 2"), L"When the founding ends");
      Assert::IsFalse(bench.Shows(L"+ Queue construction"));
      Assert::IsTrue(bench.Shows(L"System map"), L"The frame's bar");

      // No order path: Command's mark opens nothing.
      static_cast<void>(bench.TapAt(layout.siteMarks.front().Center()));
      static_cast<void>(bench.Frame());
      Assert::IsFalse(bench.screen.PlanetScreen(bench.veil)->Layout().sheet.has_value(), L"No sheet");
      Assert::IsFalse(bench.Shows(L"Add to build queue"));
    }
  }

  TEST_METHOD(AFreshOutpostsLightClimbsOnceAndAfterThatItIsLit)
  {
    SystemBench bench(SYSTEM_TABLET, true);
    // Founded two hours ago, as the home's report, not yet caught up, still has its settler.
    HearSettlerFounding(bench, bench.veil, bench.now - CommonLogic::SimDuration::Hours(2));
    bench.OnTheMap();
    ViewBase(bench, bench.veil);
    Assert::IsTrue(bench.screen.Zoom().Subject() == bench.veil);
    const std::size_t climbing = LampsOn(bench.Drawn());
    for (int step = 0; step < 60; ++step)
    {
      static_cast<void>(bench.Wait(100));
    }
    const std::size_t lit = LampsOn(bench.Drawn());
    Assert::IsTrue(climbing < lit, L"The light climbs");

    // Out and back: lit at once, with no climb.
    bench.screen.ZoomOut();
    static_cast<void>(bench.Frame());
    static_cast<void>(bench.Wait(GameApp::HANDOFF_MILLISECONDS));
    static_cast<void>(bench.Frame());
    ViewBase(bench, bench.veil);
    Assert::AreEqual(lit, LampsOn(bench.Drawn()), L"Once");

    // A base founded more than a day ago never climbs.
    SystemBench later(SYSTEM_TABLET, true);
    HearSettlerFounding(later, later.veil, later.now - CommonLogic::SimDuration::Hours(30));
    later.OnTheMap();
    ViewBase(later, later.veil);
    Assert::AreEqual(lit, LampsOn(later.Drawn()), L"Simply lit");
  }
};

} // namespace GameAppTests
